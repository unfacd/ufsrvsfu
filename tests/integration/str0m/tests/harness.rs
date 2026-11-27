//! The suite: each test drives the live container through its REST control
//! plane and asserts on what an independent WebRTC stack observes.
//!
//! Rooms and peers are unique per test, so `cargo test -- --test-threads=1`
//! runs them in sequence without interference.

use std::net::UdpSocket;
use std::time::Duration;

use sfu_e2e::*;
use str0m::ice::{StunMessage, TransId};
use str0m::media::{MediaKind, Mid};

const SHARD: u32 = 0;
const CONNECT: Duration = Duration::from_secs(15);

fn room_with(peers: &mut [&mut Peer]) -> u64 {
    let room = room_id();
    provision("/v1/sfu/room", &format!("shard={SHARD}&room_id={room}"));
    for peer in peers.iter_mut() {
        peer.register(SHARD, room);
        provision(
            "/v1/sfu/join",
            &format!("shard={SHARD}&room_id={room}&ufrag={}", peer.ufrag),
        );
    }
    room
}

fn connect_all(peers: &mut [&mut Peer]) -> bool {
    pump_until(peers, CONNECT, |peers| peers.iter().all(|p| p.connected))
}

type ExpectedRtp = ((u32, u16, u32), Vec<u8>);

fn assert_exact_rtp(peer: &Peer, mut expected: Vec<ExpectedRtp>) {
    expected.sort_unstable();
    let mut received: Vec<_> = peer
        .rtp
        .iter()
        .map(|packet| ((packet.ssrc, packet.seq, packet.time), packet.payload.clone()))
        .collect();
    received.sort_unstable();
    assert_eq!(received, expected, "{} authenticated RTP", peer.name);

    let mut wire = peer.wire_rtp.clone().expect("RTP capture enabled");
    wire.sort_unstable();
    let expected_headers: Vec<_> = expected.into_iter().map(|(header, _)| header).collect();
    assert_eq!(wire, expected_headers, "{} RTP datagrams at the socket", peer.name);
}

#[test]
fn ice_restart_moves_only_the_nominated_subscriber_during_traffic() {
    const ROUNDS: u16 = 3;
    const RESTART_UFRAG: &str = "restartConcurrent";
    const RESTART_PASSWORD: &str = "restartConcurrentPassword01";
    let transport = transport(SHARD);
    let mut participants = ["Apub", "Amoving", "Astaying", "Bpub", "Bsub"]
        .map(|name| Peer::new(name, &transport, MediaKind::Video));
    let [a_pub, moving, staying, b_pub, b_sub] = &mut participants;
    let room_a = room_with(&mut [a_pub, moving, staying]);
    let room_b = room_with(&mut [b_pub, b_sub]);
    let mut peers: Vec<_> = participants.iter_mut().collect();
    let a_ssrc = next_ssrc();
    let b_ssrc = next_ssrc();
    for (source, room, ssrc) in [(0, room_a, a_ssrc), (3, room_b, b_ssrc)] {
        let publisher = &mut peers[source];
        publisher.declare_tx(ssrc);
        provision(
            "/v1/sfu/track",
            &format!(
                "shard={SHARD}&room_id={room}&ufrag={}&ssrc={}&kind=video&clock_rate=90000",
                publisher.ufrag, *ssrc
            ),
        );
    }
    let routes = [
        (0, 1, room_a, a_ssrc, next_ssrc(), 0x0100),
        (0, 2, room_a, a_ssrc, next_ssrc(), 0x0200),
        (3, 4, room_b, b_ssrc, next_ssrc(), 0x0300),
    ];
    for (_, destination, room, ssrc, out_ssrc, offset) in routes {
        let subscriber = &mut peers[destination];
        subscriber.expect_rx(out_ssrc);
        provision(
            "/v1/sfu/subscribe",
            &format!(
                "shard={SHARD}&room_id={room}&ufrag={}&publisher_ssrc={}&out_ssrc={}&seq_offset={offset}",
                subscriber.ufrag, *ssrc, *out_ssrc
            ),
        );
    }
    assert!(connect_all(&mut peers), "all five transports must connect");
    let drive = |peers: &mut [&mut Peer], phase: u16| {
        let mut expected: [Vec<ExpectedRtp>; 5] = Default::default();
        for peer in peers.iter_mut() {
            peer.rtp.clear();
            peer.wire_rtp = Some(Vec::new());
        }
        for round in 0..ROUNDS {
            let step = phase * ROUNDS + round;
            let seq = 6000 + step;
            let timestamp = 540_000 + u32::from(step) * 3000;
            for (source, ssrc, room) in [(0, a_ssrc, b'A'), (3, b_ssrc, b'B')] {
                let mut payload = vec![0xa5; 200];
                payload[..3].copy_from_slice(&[room, phase as u8, round as u8]);
                peers[source].write_rtp(ssrc, 96, seq, timestamp, &payload);
                for &(publisher, destination, _, _, out_ssrc, offset) in &routes {
                    if source == publisher {
                        expected[destination].push(((*out_ssrc, seq + offset, timestamp), payload.clone()));
                    }
                }
            }
            pump_for(peers, Duration::from_millis(20));
        }
        pump_until(peers, Duration::from_secs(3), |peers| {
            peers.iter().zip(&expected).all(|(peer, packets)| peer.rtp.len() >= packets.len())
        });
        pump_for(peers, Duration::from_millis(250));
        for (peer, packets) in peers.iter().zip(expected) {
            assert_exact_rtp(peer, packets);
        }
    };
    drive(&mut peers, 0);

    let before = shard_description(SHARD);
    let nominated = before["ice_nominated"].as_u64().expect("ice_nominated");
    let handshakes = before["dtls_handshakes_completed"].as_u64().expect("DTLS handshakes");
    let reply = provision(
        "/v1/sfu/ice-restart",
        &format!(
            "shard={SHARD}&ufrag={}&remote_ufrag={RESTART_UFRAG}&remote_password={RESTART_PASSWORD}",
            peers[1].ufrag
        ),
    );
    let credentials: serde_json::Value = serde_json::from_str(&reply).expect("restart credentials");
    let username = format!("{}:{RESTART_UFRAG}", credentials["ice_ufrag"].as_str().expect("ufrag"));
    let password = credentials["ice_pwd"].as_str().expect("password").as_bytes();
    let new_socket = UdpSocket::bind("127.0.0.1:0").expect("restart socket");
    let new_address = new_socket.local_addr().unwrap();
    assert_ne!(new_address, peers[1].socket.local_addr().unwrap());
    let shard = format!("{}:{}", shard_address(), transport.port);
    let crypto = str0m::crypto::from_feature_flags();
    let hmac = |key: &[u8], chunks: &[&[u8]]| crypto.sha1_hmac_provider.sha1_hmac(key, chunks);
    let check = |use_candidate| {
        new_socket.set_nonblocking(false).unwrap();
        new_socket.set_read_timeout(Some(Duration::from_secs(2))).unwrap();
        let id = TransId::new();
        let request = StunMessage::binding_request(&username, id, true, 1, 2_130_706_431, use_candidate);
        let mut buffer = [0; 1500];
        let length = request.to_bytes(Some(password), &mut buffer, hmac).expect("serialize ICE check");
        new_socket.send_to(&buffer[..length], &shard).expect("send ICE check");
        let (length, _) = new_socket.recv_from(&mut buffer).expect("Binding Success from shard");
        let response = StunMessage::parse(&buffer[..length]).expect("parse Binding Success");
        assert!(response.is_successful_binding_response());
        assert_eq!(response.trans_id(), id);
        assert!(response.verify(password, hmac), "Binding Success must authenticate");
        assert_eq!(response.mapped_address(), Some(new_address));
        new_socket.set_nonblocking(true).unwrap();
    };
    let assert_quiet = |socket: &UdpSocket| {
        let mut buffer = [0; 1500];
        loop {
            match socket.recv_from(&mut buffer) {
                Ok((length, _)) => {
                    assert!(
                        length < 12 || buffer[0] >> 6 != 2 || (64..=95).contains(&(buffer[1] & 0x7f)),
                        "unexpected RTP on UDP socket {}", socket.local_addr().unwrap()
                    );
                }
                Err(error) if error.kind() == std::io::ErrorKind::WouldBlock => break,
                Err(error) => panic!("read inactive UDP socket: {error}"),
            }
        }
    };

    check(false);
    assert_eq!(shard_description(SHARD)["ice_nominated"].as_u64(), Some(nominated));
    drive(&mut peers, 1);
    assert_quiet(&new_socket);

    check(true);
    let old_socket = std::mem::replace(&mut peers[1].socket, new_socket);
    drive(&mut peers, 2);
    assert_quiet(&old_socket);
    let after = shard_description(SHARD);
    assert_eq!(after["ice_nominated"].as_u64(), Some(nominated + 1));
    assert_eq!(after["dtls_handshakes_completed"].as_u64(), Some(handshakes));
}

#[test]
fn late_join_and_ssrc_reuse_preserve_other_room_routes() {
    const ROUNDS: u16 = 3;
    const A1: usize = 0;
    const A2: usize = 1;
    const A3: usize = 2;
    const B1: usize = 3;
    const B2: usize = 4;
    const A4: usize = 5;
    let transport = transport(SHARD);
    let [a1, a2, a3, b1, b2] = ["A1", "A2", "A3", "B1", "B2"]
        .map(|name| Some(Peer::new(name, &transport, MediaKind::Video)));
    let mut peers = [a1, a2, a3, b1, b2, None];
    let [a1, a2, a3, b1, b2, _] = &mut peers;
    let room_a = room_with(&mut [a1.as_mut().unwrap(), a2.as_mut().unwrap(), a3.as_mut().unwrap()]);
    let room_b = room_with(&mut [b1.as_mut().unwrap(), b2.as_mut().unwrap()]);
    let sources = [A1, A2, B1];
    let source_ssrcs = sources.map(|_| next_ssrc());
    let source_ssrc = |source| source_ssrcs[sources.iter().position(|&slot| slot == source).unwrap()];
    let publish = |peer: &mut Peer, room, ssrc: str0m::rtp::Ssrc| {
        peer.declare_tx(ssrc);
        provision(
            "/v1/sfu/track",
            &format!(
                "shard={SHARD}&room_id={room}&ufrag={}&ssrc={}&kind=video&clock_rate=90000",
                peer.ufrag, *ssrc
            ),
        );
    };
    let join = |peer: &mut Peer| {
        peer.register(SHARD, room_a);
        provision("/v1/sfu/join", &format!("shard={SHARD}&room_id={room_a}&ufrag={}", peer.ufrag));
    };
    let offset = |source: usize, destination: usize| 0x0100 + (source * 16 + destination) as u16;
    let subscribe = |peers: &mut [Option<Peer>; 6], source, destination: usize| {
        let out_ssrc = next_ssrc();
        let subscriber = peers[destination].as_mut().unwrap();
        let room = if destination == B2 { room_b } else { room_a };
        subscriber.expect_rx(out_ssrc);
        let seq_offset = offset(source, destination);
        provision(
            "/v1/sfu/subscribe",
            &format!(
                "shard={SHARD}&room_id={room}&ufrag={}&publisher_ssrc={}&out_ssrc={}&seq_offset={seq_offset}",
                subscriber.ufrag, *source_ssrc(source), *out_ssrc
            ),
        );
        (source, destination, *out_ssrc)
    };
    let drive = |peers: &mut [Option<Peer>; 6], phase: u16, senders: &[usize], routes: &[(usize, usize, u32)]| {
        let mut expected: [Vec<ExpectedRtp>; 6] = Default::default();
        for peer in peers.iter_mut().flatten() {
            peer.rtp.clear();
            peer.wire_rtp = Some(Vec::new());
        }
        for round in 0..ROUNDS {
            let step = phase * ROUNDS + round;
            let sequence = 5000 + step;
            let timestamp = 360_000 + u32::from(step) * 3000;
            for &source in senders {
                let mut payload = vec![0xa5; 200];
                payload[..3].copy_from_slice(&[phase as u8, source as u8, round as u8]);
                peers[source].as_mut().unwrap().write_rtp(source_ssrc(source), 96, sequence, timestamp, &payload);
                for &(publisher, destination, out_ssrc) in routes {
                    if publisher == source {
                        expected[destination].push((
                            (out_ssrc, sequence + offset(source, destination), timestamp),
                            payload.clone(),
                        ));
                    }
                }
            }
            pump_for(&mut peers.iter_mut().flatten().collect::<Vec<_>>(), Duration::from_millis(20));
        }
        let mut live: Vec<_> = peers.iter_mut().flatten().collect();
        pump_for(&mut live, Duration::from_millis(250));
        for (peer, packets) in peers.iter().zip(expected) {
            if let Some(peer) = peer {
                assert_exact_rtp(peer, packets);
            }
        }
    };

    for source in sources {
        let room = if source == B1 { room_b } else { room_a };
        publish(peers[source].as_mut().unwrap(), room, source_ssrc(source));
    }
    let a1_to_a3 = subscribe(&mut peers, A1, A3);
    let a2_to_a3 = subscribe(&mut peers, A2, A3);
    let b1_to_b2 = subscribe(&mut peers, B1, B2);
    assert!(connect_all(&mut peers.iter_mut().flatten().collect::<Vec<_>>()));
    let baseline = [a1_to_a3, a2_to_a3, b1_to_b2];
    drive(&mut peers, 0, &sources, &baseline);

    peers[A4] = Some(Peer::new("A4", &transport, MediaKind::Video));
    join(peers[A4].as_mut().unwrap());
    drive(&mut peers, 1, &sources, &baseline);
    assert!(connect_all(&mut peers.iter_mut().flatten().collect::<Vec<_>>()));
    let a1_to_a4 = subscribe(&mut peers, A1, A4);
    let a2_to_a4 = subscribe(&mut peers, A2, A4);
    let _ = shard_description(SHARD);
    let with_late_subscriber = [a1_to_a3, a2_to_a3, b1_to_b2, a1_to_a4, a2_to_a4];
    drive(&mut peers, 2, &sources, &with_late_subscriber);

    let before_leave = shard_description(SHARD);
    let released = before_leave["peers_released"].as_u64().expect("peers_released");
    let tracks = before_leave["tracks_added"].as_u64().expect("tracks_added");
    drop(peers[A1].take().unwrap());
    assert_eq!(shard_description(SHARD)["peers_released"].as_u64(), Some(released + 1));
    let mut replacement = Peer::new("A1replacement", &transport, MediaKind::Video);
    join(&mut replacement);
    publish(&mut replacement, room_a, source_ssrc(A1));
    peers[A1] = Some(replacement);
    let surviving = [a2_to_a3, b1_to_b2, a2_to_a4];
    drive(&mut peers, 3, &[A2, B1], &surviving);
    assert!(connect_all(&mut peers.iter_mut().flatten().collect::<Vec<_>>()));
    let before_reuse = shard_description(SHARD);
    assert_eq!(before_reuse["tracks_added"].as_u64(), Some(tracks + 1));
    drive(&mut peers, 4, &sources, &surviving);
    let received_before = before_reuse["rx_rtp"].as_u64().expect("rx_rtp");
    assert_eq!(
        shard_description(SHARD)["rx_rtp"].as_u64(),
        Some(received_before + u64::from(ROUNDS) * 3),
        "the shard must receive all nine RTP inputs during the reuse phase"
    );

    let replacement_to_a3 = subscribe(&mut peers, A1, A3);
    let replacement_to_a4 = subscribe(&mut peers, A1, A4);
    let _ = shard_description(SHARD);
    let with_replacement = [replacement_to_a3, a2_to_a3, b1_to_b2, replacement_to_a4, a2_to_a4];
    drive(&mut peers, 5, &sources, &with_replacement);
}

#[test]
fn rejects_cross_room_subscription_and_delivers_valid_subscription() {
    const ROUNDS: u16 = 5;
    const OFFSET: u16 = 0x0200;
    let transport = transport(SHARD);
    let mut peers = ["Apub", "Asub", "Bpub", "Bsub"].map(|name| Peer::new(name, &transport, MediaKind::Video));
    let [a_pub, a_sub, b_pub, b_sub] = &mut peers;
    let rooms = [room_with(&mut [a_pub, a_sub]), room_with(&mut [b_pub, b_sub])];
    let sources = [next_ssrc(), next_ssrc()];
    let destinations = [next_ssrc(), next_ssrc()];
    let rejected = next_ssrc();

    for room in 0..2 {
        let publisher = &mut peers[room * 2];
        publisher.declare_tx(sources[room]);
        provision(
            "/v1/sfu/track",
            &format!(
                "shard={SHARD}&room_id={}&ufrag={}&ssrc={}&kind=video&clock_rate=90000",
                rooms[room], publisher.ufrag, *sources[room]
            ),
        );
        peers[room * 2 + 1].expect_rx(destinations[room]);
    }
    peers[3].expect_rx(rejected);
    let mut peers: Vec<_> = peers.iter_mut().collect();
    assert!(connect_all(&mut peers), "all four transports must connect");

    let subscribe = |room, subscriber: &Peer, source: u32, destination: u32| {
        provision(
            "/v1/sfu/subscribe",
            &format!(
                "shard={SHARD}&room_id={room}&ufrag={}&publisher_ssrc={source}&out_ssrc={destination}&seq_offset={OFFSET}",
                subscriber.ufrag
            ),
        );
    };
    let counters = || {
        let state = shard_description(SHARD);
        (
            state["subscriptions_added"].as_u64().expect("subscriptions_added"),
            state["subscription_failures"].as_u64().expect("subscription_failures"),
        )
    };

    // The REST acknowledgement means the command was queued. A shard snapshot
    // taken after that response observes the applied command on the same shard.
    let (added, failures) = counters();
    subscribe(rooms[1], peers[3], *sources[0], *rejected);
    assert_eq!(counters(), (added, failures + 1), "cross-room subscription");
    subscribe(rooms[1], peers[3], *sources[1], *destinations[1]);
    assert_eq!(counters(), (added + 1, failures + 1), "valid Room B subscription");
    subscribe(rooms[0], peers[1], *sources[0], *destinations[0]);
    assert_eq!(counters(), (added + 2, failures + 1), "valid Room A subscription");

    let mut expected: [Vec<ExpectedRtp>; 4] = Default::default();
    for peer in &mut peers {
        peer.wire_rtp = Some(Vec::new());
    }
    for round in 0..ROUNDS {
        let sequence = 4000 + round;
        let timestamp = 270_000 + u32::from(round) * 3000;
        for room in 0..2 {
            let mut payload = vec![0xa5; 200];
            payload[..2].copy_from_slice(&[b'A' + room as u8, round as u8]);
            peers[room * 2].write_rtp(sources[room], 96, sequence, timestamp, &payload);
            expected[room * 2 + 1].push(((*destinations[room], sequence + OFFSET, timestamp), payload));
        }
        pump_for(&mut peers, Duration::from_millis(20));
    }
    pump_until(&mut peers, Duration::from_secs(3), |peers| {
        peers[1].rtp.len() >= usize::from(ROUNDS) && peers[3].rtp.len() >= usize::from(ROUNDS)
    });
    pump_for(&mut peers, Duration::from_millis(250));

    for (peer, packets) in peers.iter().zip(expected) {
        assert!(peer.rtc.is_connected(), "{} disconnected", peer.name);
        assert_exact_rtp(peer, packets);
    }
}

#[test]
fn selective_fan_out_and_fan_in_across_two_rooms() {
    const ROUNDS: u16 = 5;
    const ROUTES: [(usize, usize, u16); 4] = [
        (0, 0, 0x0100), // A1 -> A3
        (1, 0, 0x0200), // A2 -> A3
        (0, 1, 0x0300), // A1 -> A4
        (2, 2, 0x0400), // B1 -> B2
    ];
    let transport = transport(SHARD);
    let mut publishers = ["A1", "A2", "B1"].map(|name| Peer::new(name, &transport, MediaKind::Video));
    let mut subscribers = ["A3", "A4", "B2"].map(|name| Peer::new(name, &transport, MediaKind::Video));
    let [a1, a2, b1] = &mut publishers;
    let [a3, a4, b2] = &mut subscribers;
    let room_a = room_with(&mut [a1, a2, a3, a4]);
    let room_b = room_with(&mut [b1, b2]);

    let publisher_ssrcs = [next_ssrc(), next_ssrc(), next_ssrc()];
    for (source, publisher) in publishers.iter_mut().enumerate() {
        let ssrc = publisher_ssrcs[source];
        publisher.declare_tx(ssrc);
        let room = if source == 2 { room_b } else { room_a };
        provision(
            "/v1/sfu/track",
            &format!(
                "shard={SHARD}&room_id={room}&ufrag={}&ssrc={}&kind=video&clock_rate=90000",
                publisher.ufrag, *ssrc
            ),
        );
    }

    let payload = |source: usize, round: u16| {
        let mut bytes = vec![0xa5; 200];
        bytes[..3].copy_from_slice(&[if source == 2 { b'B' } else { b'A' }, source as u8, round as u8]);
        bytes
    };
    let mut expected: [Vec<_>; 3] = Default::default();
    for (source, destination, offset) in ROUTES {
        let out_ssrc = next_ssrc();
        let subscriber = &mut subscribers[destination];
        subscriber.expect_rx(out_ssrc);
        let room = if destination == 2 { room_b } else { room_a };
        provision(
            "/v1/sfu/subscribe",
            &format!(
                "shard={SHARD}&room_id={room}&ufrag={}&publisher_ssrc={}&out_ssrc={}&seq_offset={offset}",
                subscriber.ufrag, *publisher_ssrcs[source], *out_ssrc
            ),
        );
        for round in 0..ROUNDS {
            expected[destination].push((
                (*out_ssrc, 1000 + round + offset, 90_000 + u32::from(round) * 3000),
                payload(source, round),
            ));
        }
    }

    let mut peers: Vec<_> = publishers.iter_mut().chain(subscribers.iter_mut()).collect();
    assert!(connect_all(&mut peers), "all six transports must connect");
    for peer in &mut peers {
        peer.wire_rtp = Some(Vec::new());
    }
    for round in 0..ROUNDS {
        for (source, ssrc) in publisher_ssrcs.iter().enumerate() {
            peers[source].write_rtp(
                *ssrc,
                96,
                1000 + round,
                90_000 + u32::from(round) * 3000,
                &payload(source, round),
            );
        }
        pump_for(&mut peers, Duration::from_millis(20));
    }
    pump_until(&mut peers, Duration::from_secs(3), |peers| {
        peers[3..].iter().zip(&expected).all(|(peer, packets)| peer.rtp.len() >= packets.len())
    });
    pump_for(&mut peers, Duration::from_millis(250));

    for publisher in &peers[..3] {
        assert!(publisher.wire_rtp.as_ref().unwrap().is_empty(), "{} received unsolicited RTP", publisher.name);
    }
    for (subscriber, packets) in peers[3..].iter().zip(expected) {
        assert_exact_rtp(subscriber, packets);
    }
}

#[test]
fn participants_publish_and_subscribe_in_both_rooms() {
    const ROUNDS: u16 = 5;
    const ROUTES: [(usize, usize, u16); 4] = [
        (0, 1, 0x0100), // A1 -> A2
        (1, 0, 0x0200), // A2 -> A1
        (3, 4, 0x0300), // B1 -> B2
        (4, 3, 0x0400), // B2 -> B1
    ];
    let transport = transport(SHARD);
    let mut participants = ["A1", "A2", "A3", "B1", "B2", "B3"]
        .map(|name| Peer::new(name, &transport, MediaKind::Video));
    let [a1, a2, a3, b1, b2, b3] = &mut participants;
    let room_a = room_with(&mut [a1, a2, a3]);
    let room_b = room_with(&mut [b1, b2, b3]);
    let publisher_ssrcs = [next_ssrc(), next_ssrc(), next_ssrc(), next_ssrc()];
    let sources = [0, 1, 3, 4];

    for (source, ssrc) in sources.into_iter().zip(publisher_ssrcs) {
        let peer = &mut participants[source];
        peer.declare_tx(ssrc);
        let room = if source < 3 { room_a } else { room_b };
        provision(
            "/v1/sfu/track",
            &format!(
                "shard={SHARD}&room_id={room}&ufrag={}&ssrc={}&kind=video&clock_rate=90000",
                peer.ufrag, *ssrc
            ),
        );
    }

    let packet = |source: usize, round: u16| {
        let mut payload = vec![0xa5; 200];
        payload[..3].copy_from_slice(&[
            if source < 3 { b'A' } else { b'B' },
            b'1' + (source % 3) as u8,
            round as u8,
        ]);
        (2000 + round, 180_000 + u32::from(round) * 3000, payload)
    };
    let mut expected: [Vec<ExpectedRtp>; 6] = Default::default();
    for ((source, destination, offset), publisher_ssrc) in ROUTES.into_iter().zip(publisher_ssrcs) {
        let out_ssrc = next_ssrc();
        let peer = &mut participants[destination];
        peer.expect_rx(out_ssrc);
        let room = if destination < 3 { room_a } else { room_b };
        provision(
            "/v1/sfu/subscribe",
            &format!(
                "shard={SHARD}&room_id={room}&ufrag={}&publisher_ssrc={}&out_ssrc={}&seq_offset={offset}",
                peer.ufrag, *publisher_ssrc, *out_ssrc
            ),
        );
        for round in 0..ROUNDS {
            let (sequence, timestamp, payload) = packet(source, round);
            expected[destination].push(((*out_ssrc, sequence + offset, timestamp), payload));
        }
    }

    let mut peers: Vec<_> = participants.iter_mut().collect();
    assert!(connect_all(&mut peers), "all six transports must connect");
    for peer in &mut peers {
        peer.wire_rtp = Some(Vec::new());
    }
    for round in 0..ROUNDS {
        for (source, ssrc) in sources.into_iter().zip(publisher_ssrcs) {
            let (sequence, timestamp, payload) = packet(source, round);
            peers[source].write_rtp(ssrc, 96, sequence, timestamp, &payload);
        }
        pump_for(&mut peers, Duration::from_millis(20));
    }
    pump_until(&mut peers, Duration::from_secs(3), |peers| {
        peers.iter().zip(&expected).all(|(peer, packets)| peer.rtp.len() >= packets.len())
    });
    pump_for(&mut peers, Duration::from_millis(250));

    for (peer, packets) in peers.iter().zip(expected) {
        assert!(peer.rtc.is_connected(), "{} disconnected during the traffic window", peer.name);
        assert_exact_rtp(peer, packets);
    }
}

#[test]
fn selects_audio_and_video_tracks_independently_in_both_rooms() {
    const PROBE: u16 = 5;
    let transport = transport(SHARD);
    let audio_mid = Mid::from("audio");
    let mut rooms = ["A", "B"].map(|name| {
        [
            Peer::new(&format!("{name}pub"), &transport, MediaKind::Video),
            Peer::new(&format!("{name}both"), &transport, MediaKind::Video),
            Peer::new(&format!("{name}audio"), &transport, MediaKind::Audio),
            Peer::new(&format!("{name}video"), &transport, MediaKind::Video),
        ]
    });
    let packet = |room: usize, audio: bool, round: u16| {
        let mut payload = vec![0xa5; if audio { 80 } else { 200 }];
        payload[..3].copy_from_slice(&[b'A' + room as u8, if audio { b'a' } else { b'v' }, round as u8]);
        let timestamp = 90_000 + u32::from(round) * if audio { 960 } else { 3000 };
        (3000 + round, timestamp, payload)
    };
    let mut expected: [Vec<ExpectedRtp>; 8] = Default::default();
    let mut expected_reports: [Vec<u32>; 8] = Default::default();
    let mut sources = Vec::new();
    for (room_index, [publisher, both, audio_only, video_only]) in rooms.iter_mut().enumerate() {
        let room = room_with(&mut [publisher, both, audio_only, video_only]);
        for peer in [&mut *publisher, &mut *both] {
            peer.mutate(|api| { api.declare_media(audio_mid, MediaKind::Audio); });
        }
        for audio in [true, false] {
            let ssrc = next_ssrc();
            let mid = if audio { audio_mid } else { publisher.mid };
            publisher.mutate(|api| { api.declare_stream_tx(ssrc, None, mid, None); });
            let (kind, clock_rate) = if audio { ("audio", 48_000) } else { ("video", 90_000) };
            provision(
                "/v1/sfu/track",
                &format!(
                    "shard={SHARD}&room_id={room}&ufrag={}&ssrc={}&kind={kind}&clock_rate={clock_rate}",
                    publisher.ufrag, *ssrc
                ),
            );
            sources.push((room_index, audio, ssrc));

            let (slot, only) = if audio { (2, &mut *audio_only) } else { (3, &mut *video_only) };
            let only_mid = only.mid;
            let both_mid = if audio { audio_mid } else { both.mid };
            let base_offset = if audio { 0x0100 } else { 0x0300 };
            for (destination, subscriber, mid, offset) in
                [(1, &mut *both, both_mid, base_offset), (slot, only, only_mid, base_offset + 0x0100)]
            {
                let out_ssrc = next_ssrc();
                subscriber.mutate(|api| { api.expect_stream_rx(out_ssrc, None, mid, None); });
                provision(
                    "/v1/sfu/subscribe",
                    &format!(
                        "shard={SHARD}&room_id={room}&ufrag={}&publisher_ssrc={}&out_ssrc={}&seq_offset={offset}",
                        subscriber.ufrag, *ssrc, *out_ssrc
                    ),
                );
                let peer_index = room_index * 4 + destination;
                expected_reports[peer_index].push(*out_ssrc);
                for round in 0..=PROBE {
                    let (sequence, timestamp, payload) = packet(room_index, audio, round);
                    expected[peer_index].push(((*out_ssrc, sequence + offset, timestamp), payload));
                }
            }
        }
    }

    let mut peers: Vec<_> = rooms.iter_mut().flatten().collect();
    assert!(connect_all(&mut peers), "all eight transports must connect");
    for peer in &mut peers {
        peer.wire_rtp = Some(Vec::new());
        peer.wire_sr = Some(Vec::new());
    }
    let send_round = |peers: &mut [&mut Peer], round| {
        for &(room, audio, ssrc) in &sources {
            let (sequence, timestamp, payload) = packet(room, audio, round);
            peers[room * 4].write_rtp(ssrc, if audio { 111 } else { 96 }, sequence, timestamp, &payload);
        }
        pump_for(peers, Duration::from_millis(20));
    };
    for round in 0..PROBE {
        send_round(&mut peers, round);
    }
    pump_until(&mut peers, Duration::from_secs(12), |peers| {
        peers.iter().zip(&expected_reports).all(|(peer, expected)| {
            let captured = peer.wire_sr.as_ref().unwrap();
            expected.iter().all(|ssrc| captured.contains(ssrc))
        })
    });
    send_round(&mut peers, PROBE);
    pump_until(&mut peers, Duration::from_secs(3), |peers| {
        peers.iter().zip(&expected).all(|(peer, packets)| peer.rtp.len() >= packets.len())
    });
    pump_for(&mut peers, Duration::from_millis(250));

    for ((peer, packets), mut reports) in peers.iter().zip(expected).zip(expected_reports) {
        let mut actual_reports = peer.wire_sr.clone().unwrap();
        actual_reports.sort_unstable();
        actual_reports.dedup();
        reports.sort_unstable();
        assert_eq!(actual_reports, reports, "{} SRTCP sender SSRCs", peer.name);
        for ssrc in reports {
            assert!(
                peer.rtp.iter().any(|packet| packet.ssrc == ssrc && packet.sender_info
                    && packet.payload.get(2) == Some(&(PROBE as u8))),
                "{} did not authenticate a sender report for SSRC {ssrc}",
                peer.name
            );
        }
        assert_exact_rtp(peer, packets);
    }
}

/// ICE with the shard's own credentials, DTLS 1.2 against its published
/// fingerprint, and the SRTP exporter: the handshake an independent stack
/// either completes or does not.
#[test]
fn ice_dtls_and_fingerprint() {
    let transport = transport(SHARD);
    let mut publisher = Peer::new("pub", &transport, MediaKind::Video);
    room_with(&mut [&mut publisher]);

    assert!(
        connect_all(&mut [&mut publisher]),
        "peer never connected: {}",
        describe(&publisher)
    );
    assert!(publisher.connected);
}

#[test]
fn restart_rest_returns_new_credentials_for_an_existing_peer() {
    let transport = transport(SHARD);
    let mut peer = Peer::new("restart", &transport, MediaKind::Video);
    room_with(&mut [&mut peer]);
    assert!(connect_all(&mut [&mut peer]));

    let form = format!(
        "shard={SHARD}&ufrag={}&remote_ufrag=nextUfrag&remote_password=nextPassword012345678901234",
        peer.ufrag
    );
    let reply = provision("/v1/sfu/ice-restart", &form);
    let credentials: serde_json::Value = serde_json::from_str(&reply).expect("restart credentials");
    let local_ufrag = credentials["ice_ufrag"].as_str().expect("restart ufrag");
    let local_password = credentials["ice_pwd"].as_str().expect("restart password");
    assert_ne!(local_ufrag, transport.ice_ufrag);
    assert_ne!(local_password, transport.ice_pwd);
    assert_eq!(provision("/v1/sfu/ice-restart", &form), reply);
}

#[test]
fn registration_reports_shard_rejections() {
    // The loopback runner loads the sample config with 256 peer slots.
    const CAPACITY: usize = 256;
    let form = |index| format!("shard={SHARD}&ufrag=capacity{index}&password=testPassword");
    let response = provision("/v1/sfu/peer", &form(0));
    let body: serde_json::Value = serde_json::from_str(&response).expect("registration reply");
    assert_eq!(body["registered"].as_bool(), Some(true));
    let duplicate = rest("POST", "/v1/sfu/peer", Some(&form(0)));
    for index in 1..CAPACITY {
        provision("/v1/sfu/peer", &form(index));
    }

    let full = rest("POST", "/v1/sfu/peer", Some(&form(CAPACITY)));

    for index in (0..CAPACITY).rev() {
        provision("/v1/sfu/leave", &format!("shard={SHARD}&ufrag=capacity{index}"));
    }
    for (status, response) in [full, duplicate] {
        assert_eq!(status, 400, "{response}");
        let body: serde_json::Value = serde_json::from_str(&response).expect("registration error");
        assert_eq!(body["error"].as_str(), Some("registration rejected"));
        assert!(body.get("registered").is_none());
    }
}

const CONFIG_ICE_PASSWORD: &str = "configTestPassword0123456789";

fn submit_peer_config(peer: &mut Peer, room: u64, revision: u64, media: &serde_json::Value) -> (u16, String) {
    let encoded: String = media.to_string().bytes().map(|b| format!("%{b:02X}")).collect();
    let fingerprint = peer.fingerprint_hex();
    let form = format!(
        "schema_version=1&shard={SHARD}&room_id={room}&revision={revision}&ufrag={}&remote_ufrag={}&remote_password={CONFIG_ICE_PASSWORD}&fingerprint={fingerprint}&media={encoded}",
        peer.ufrag, peer.name
    );
    rest("POST", "/v1/sfu/peer-config", Some(&form))
}

fn apply_peer_config(peer: &mut Peer, room: u64, revision: u64, media: &serde_json::Value) {
    let (status, body) = submit_peer_config(peer, room, revision, media);
    assert_eq!(status, 200, "{body}");
    assert_eq!(
        serde_json::from_str::<serde_json::Value>(&body).unwrap(),
        serde_json::json!({"applied": true, "schema_version": 1, "revision": revision.to_string()})
    );
}

fn configure_peer_config_ice(peer: &mut Peer) {
    let ufrag = peer.name.clone();
    peer.mutate(|api| {
        api.set_local_ice_credentials(str0m::IceCreds { ufrag, pass: CONFIG_ICE_PASSWORD.to_string() });
    });
}

#[test]
fn peer_config_applies_atomically_and_preserves_a_live_route() {
    use serde_json::json;
    let transport = transport(SHARD);
    let mut publisher = Peer::new("configPub", &transport, MediaKind::Video);
    let mut subscriber = Peer::new("configSub", &transport, MediaKind::Video);
    let mut other = Peer::new("configOther", &transport, MediaKind::Video);
    let room = room_with(&mut []);
    let other_room = room_with(&mut []);

    for peer in [&mut publisher, &mut subscriber, &mut other] {
        // Deliberately use a different stable key and on-wire ICE ufrag.
        peer.ufrag = format!("key{}", peer.name);
        configure_peer_config_ice(peer);
    }

    let ssrc = next_ssrc();
    let other_ssrc = next_ssrc();
    let outbound = next_ssrc();
    let publication = |ssrc| json!([{
        "mid": "0", "kind": "video", "direction": "sendonly",
        "clock_rate": 90000, "payload_type": 96, "mid_extension_id": 4,
        "publisher_ssrc": ssrc
    }]);
    let receive = |source: &Peer| json!({
        "mid": "0", "kind": "video", "direction": "recvonly",
        "clock_rate": 90000, "payload_type": 96, "mid_extension_id": 4,
        "publisher_ufrag": source.ufrag, "publisher_mid": "0", "outbound_ssrc": *outbound
    });
    let active = json!([receive(&publisher)]);
    let inactive = json!([{"mid": "0", "kind": "video", "direction": "inactive"}]);
    let mut cross_room = receive(&other);
    cross_room["mid"] = json!("1");
    cross_room["outbound_ssrc"] = json!(*next_ssrc());

    publisher.declare_tx(ssrc);
    subscriber.expect_rx(outbound);
    apply_peer_config(&mut publisher, room, 1, &publication(*ssrc));
    apply_peer_config(&mut other, other_room, 1, &publication(*other_ssrc));
    let mut collision = publication(*other_ssrc);
    collision[0]["mid"] = json!("1");
    assert_eq!(
        submit_peer_config(&mut publisher, room, 2, &json!([publication(*ssrc)[0], collision[0]])).0,
        400,
        "a second, conflicting publication must reject the whole revision"
    );
    let admitted = shard_description(SHARD)["peers_admitted"].as_u64().unwrap();
    assert_eq!(submit_peer_config(&mut subscriber, room, 1, &json!([cross_room])).0, 400);
    assert_eq!(shard_description(SHARD)["peers_admitted"].as_u64(), Some(admitted));
    apply_peer_config(&mut subscriber, room, 1, &active);
    assert!(connect_all(&mut [&mut publisher, &mut subscriber, &mut other]));

    let drive = |publisher: &mut Peer, subscriber: &mut Peer, seq: u16, delivers| {
        let time = u32::from(seq) * 3000;
        let payload = vec![seq as u8; 200];
        subscriber.rtp.clear();
        subscriber.wire_rtp = Some(Vec::new());
        publisher.write_rtp(ssrc, 96, seq, time, &payload);
        if delivers {
            assert!(pump_until(
                &mut [publisher, subscriber],
                Duration::from_secs(2),
                |peers| !peers[1].rtp.is_empty()
            ));
        }
        pump_for(&mut [publisher, subscriber], Duration::from_millis(200));
        let expected = if delivers {
            vec![((*outbound, seq, time), payload)]
        } else {
            vec![]
        };
        assert_exact_rtp(subscriber, expected);
    };

    drive(&mut publisher, &mut subscriber, 8100, true);
    assert_eq!(
        submit_peer_config(&mut subscriber, room, 2, &json!([inactive[0], cross_room])).0,
        400,
        "the first change would disable media if applied before rejecting the second"
    );
    apply_peer_config(&mut subscriber, room, 1, &active);
    assert_eq!(submit_peer_config(&mut subscriber, room, 1, &inactive).0, 409);
    drive(&mut publisher, &mut subscriber, 8101, true);

    let mut changed_ssrc = active.clone();
    changed_ssrc[0]["outbound_ssrc"] = json!(*next_ssrc());
    assert_eq!(submit_peer_config(&mut subscriber, room, 2, &changed_ssrc).0, 400);
    let extra = json!([active[0], {"mid": "1", "kind": "audio", "direction": "inactive"}]);
    apply_peer_config(&mut subscriber, room, 2, &extra);
    apply_peer_config(&mut subscriber, room, 2, &extra);
    assert_eq!(submit_peer_config(&mut subscriber, room, 1, &active).0, 409);
    drive(&mut publisher, &mut subscriber, 8102, true);

    let disabled = json!([inactive[0], extra[1]]);
    apply_peer_config(&mut subscriber, room, 3, &disabled);
    let authenticated = shard_description(SHARD)["srtp_unprotect_ok"].as_u64().unwrap();
    drive(&mut publisher, &mut subscriber, 8103, false);
    assert_eq!(
        shard_description(SHARD)["srtp_unprotect_ok"].as_u64(),
        Some(authenticated + 1),
        "the shard received the publisher packet while the subscriber was inactive"
    );
}

#[test]
fn negotiated_rtp_learns_mid_and_retransmits_with_the_original_mapping() {
    use serde_json::json;
    use str0m::format::{Codec, FormatParams};
    use str0m::media::Frequency;
    use str0m::rtp::Extension;
    use str0m::Rtc;

    let transport = transport(SHARD);
    let make_peer = |name, mid, id| {
        let mut config = Rtc::builder()
            .clear_codecs()
            .enable_opus(true, false)
            .enable_vp8(true)
            .clear_extension_map()
            .set_extension(id, Extension::RtpMid);
        for pt in [120, 121, 122] {
            config.codec_config().add_config(
                pt.into(), None, Codec::Vp8, Frequency::NINETY_KHZ, None, FormatParams::default(),
            );
        }
        Peer::with_config(name, &transport, MediaKind::Video, Mid::from(mid), config)
    };
    let mut publisher = make_peer("midPub", "camera", 16);
    let mut first = make_peer("midFirst", "view", 7);
    let mut second = make_peer("midSecond", "preview", 15);
    let mut other = make_peer("midOther", "other", 4);
    let room = room_with(&mut []);
    let other_room = room_with(&mut []);
    for peer in [&mut publisher, &mut first, &mut second, &mut other] {
        configure_peer_config_ice(peer);
    }
    let video = next_ssrc();
    let audio = next_ssrc();
    let first_video = next_ssrc();
    let second_video = next_ssrc();
    let second_audio = next_ssrc();
    publisher.declare_tx(video);
    let mic = Mid::from("mic");
    publisher.mutate(|api| {
        api.declare_media(mic, MediaKind::Audio);
    });
    publisher.mutate(|api| {
        api.declare_stream_tx(audio, None, mic, None);
    });
    first.expect_rx(first_video);
    second.expect_rx(second_video);
    let speaker = Mid::from("speaker");
    second.mutate(|api| {
        api.declare_media(speaker, MediaKind::Audio);
    });
    second.mutate(|api| {
        api.expect_stream_rx(second_audio, None, speaker, None);
    });
    // A different SRTP association will send a valid MID for its own section
    // with the already-bound video SSRC.
    other.declare_tx(video);

    let publication = |mid, kind, clock, pt, extension| json!({
        "mid": mid, "kind": kind, "clock_rate": clock, "payload_type": pt,
        "mid_extension_id": extension, "direction": "sendonly"
    });
    let subscription = |mid, kind, clock, pt, extension, source, out_ssrc| json!({
        "mid": mid, "kind": kind, "clock_rate": clock, "payload_type": pt,
        "mid_extension_id": extension, "direction": "recvonly",
        "publisher_ufrag": publisher.ufrag, "publisher_mid": source, "outbound_ssrc": out_ssrc
    });
    let publisher_config = json!([
        publication("camera", "video", 90000, 96, 16),
        publication("mic", "audio", 48000, 111, 16)
    ]);
    let mut first_config = json!([subscription("view", "video", 90000, 120, 7, "camera", *first_video)]);
    let second_config = json!([
        subscription("preview", "video", 90000, 121, 15, "camera", *second_video),
        subscription("speaker", "audio", 48000, 111, 15, "mic", *second_audio)
    ]);
    apply_peer_config(&mut publisher, room, 1, &publisher_config);
    apply_peer_config(&mut first, room, 1, &first_config);
    apply_peer_config(&mut second, room, 1, &second_config);
    apply_peer_config(&mut other, other_room, 1, &json!([publication("other", "video", 90000, 96, 4)]));
    assert!(connect_all(&mut [&mut publisher, &mut first, &mut second, &mut other]));
    first.wire_srtp = Some(Vec::new());
    second.wire_srtp = Some(Vec::new());

    let before = shard_description(SHARD);
    let tracks = before["tracks_added"].as_u64().unwrap();
    let bad = before["srtp_bad_packets"].as_u64().unwrap();
    publisher.write_rtp(video, 120, 8999, 87_000, &[0x19; 200]);
    pump_for(&mut [&mut publisher, &mut first, &mut second, &mut other], Duration::from_millis(200));
    let wrong_pt = shard_description(SHARD);
    assert_eq!(wrong_pt["srtp_bad_packets"].as_u64(), Some(bad + 1));
    assert_eq!(wrong_pt["tracks_added"].as_u64(), Some(tracks));
    assert!(first.rtp.is_empty() && second.rtp.is_empty());

    publisher.write_rtp(video, 96, 9000, 90_000, &[0x20; 200]);
    publisher.write_rtp(audio, 111, 300, 48_000, &[0x30; 200]);
    let learned = pump_until(
        &mut [&mut publisher, &mut first, &mut second, &mut other],
        Duration::from_secs(2),
        |peers| peers[1].rtp.len() == 1 && peers[2].rtp.len() == 2,
    );
    if !learned {
        let state = shard_description(SHARD);
        panic!("learned routes: first {}, second {}; wire {:?}; tracks {}, bad RTP {}, rx RTP {}",
            describe(&first), describe(&second),
            [&first, &second].map(|peer| peer.wire_srtp.as_ref().unwrap().iter().map(|p| p[..p.len().min(28)].to_vec()).collect::<Vec<_>>()),
            state["tracks_added"], state["srtp_bad_packets"], state["rx_rtp"]);
    }
    // The negotiated publications keep their learned SSRCs on a newer revision.
    apply_peer_config(
        &mut publisher, room, 2,
        &json!([publisher_config[0], publisher_config[1],
                {"mid": "spare", "kind": "video", "direction": "inactive"}]),
    );
    other.write_rtp(video, 96, 1, 90_000, &[0xee; 200]);
    pump_for(&mut [&mut publisher, &mut first, &mut second, &mut other], Duration::from_millis(200));
    let spoof = shard_description(SHARD);
    assert_eq!(spoof["srtp_bad_packets"].as_u64(), Some(bad + 2));
    assert_eq!(spoof["tracks_added"].as_u64(), Some(tracks + 2));

    // Drop exactly one packet before changing PT. There is no sequence gap at
    // the receiver until after the revision, so it can only NACK afterward.
    first.drop_large_nth = Some(1);
    publisher.write_rtp(video, 96, 9001, 93_000, &[0x21; 200]);
    assert!(pump_until(&mut [&mut publisher, &mut first, &mut second, &mut other],
                       Duration::from_secs(2), |peers| peers[1].dropped == Some(1) && peers[2].rtp.len() == 3));
    first_config[0]["payload_type"] = json!(122);
    apply_peer_config(&mut first, room, 2, &first_config);
    publisher.write_rtp(video, 96, 9002, 96_000, &[0x22; 200]);
    publisher.write_rtp(video, 96, 9003, 99_000, &[0x23; 200]);
    assert!(pump_until(&mut [&mut publisher, &mut first, &mut second, &mut other],
                       Duration::from_secs(4), |peers| peers[1].rtp.len() >= 4 && peers[2].rtp.len() >= 5),
            "translated retransmission: first {}, second {}", describe(&first), describe(&second));

    let check = |peer: &Peer, mut expected: Vec<(u32, u16, u8, Mid, u32, u8)>| {
        let mut actual: Vec<_> = peer.rtp.iter().map(|p| {
            assert_eq!(p.payload, vec![p.payload[0]; 200]);
            (p.ssrc, p.seq, p.pt, p.mid.unwrap(), p.time, p.payload[0])
        }).collect();
        actual.sort_unstable();
        expected.sort_unstable();
        assert_eq!(actual, expected, "authenticated RTP for {}", peer.name);
    };
    let video_packets = |ssrc, mid, old_pt, new_pt| (0..4u16).map(|i| {
        (ssrc, 9000 + i, if i < 2 { old_pt } else { new_pt }, Mid::from(mid),
         90_000 + 3000 * u32::from(i), 0x20 + i as u8)
    }).collect::<Vec<_>>();
    check(&first, video_packets(*first_video, "view", 120, 122));
    let mut expected = video_packets(*second_video, "preview", 121, 121);
    expected.push((*second_audio, 300, 111, speaker, 48_000, 0x30));
    check(&second, expected);

    let first_wire = first.wire_srtp.as_ref().unwrap();
    let second_wire = second.wire_srtp.as_ref().unwrap();
    assert_eq!(first_wire.len(), 5);
    assert_eq!(second_wire.len(), 5);
    for packet in first_wire {
        assert_eq!(&packet[12..16], &[0xbe, 0xde, 0, 2]);
        assert_eq!(&packet[16..21], b"sview"); // ID 7, MID length 4.
    }
    for packet in second_wire {
        assert_eq!(&packet[12..18], &[0x10, 0, 0, 3, 15, 7]);
        let value = if packet[1] & 0x7f == 111 { b"speaker" } else { b"preview" };
        assert_eq!(&packet[18..25], value);
    }
    let retried: Vec<_> = first_wire.iter().filter(|p| p[2..4] == 9001u16.to_be_bytes()).collect();
    assert_eq!(retried.len(), 2);
    assert_eq!(retried[0], retried[1], "NACK must repeat the original authenticated datagram");
    assert_eq!(retried[1][1] & 0x7f, 120);

    apply_peer_config(&mut first, room, 3, &json!([{"mid": "view", "kind": "video", "direction": "inactive"}]));
    assert_eq!(
        submit_peer_config(&mut first, room, 4, &first_config).0,
        400,
        "a new binding cannot recycle an outbound SSRC used by this SRTP session"
    );
}

/// A peer whose registered fingerprint does not match its certificate never
/// gets media forwarded: the shard completes the handshake, then refuses to
/// install SRTP because the fingerprint gate fails. The client's own
/// `Connected` is not the verdict - str0m sees its side of the handshake finish
/// either way - so the observable is the subscriber receiving nothing.
#[test]
fn a_wrong_fingerprint_never_delivers_media() {
    let transport = transport(SHARD);
    let mut impostor = Peer::new("bad", &transport, MediaKind::Video);
    let mut subscriber = Peer::new("sub", &transport, MediaKind::Video);

    let pub_ssrc = next_ssrc();
    let out_ssrc = next_ssrc();
    impostor.declare_tx(pub_ssrc);
    subscriber.expect_rx(out_ssrc);

    let room = room_id();
    provision("/v1/sfu/room", &format!("shard={SHARD}&room_id={room}"));

    let mut wrong = impostor.fingerprint_hex();
    let first = if &wrong[0..2] == "ff" { "00" } else { "ff" };
    wrong.replace_range(0..2, first);
    impostor.register_with_fingerprint(SHARD, &wrong);
    provision(
        "/v1/sfu/join",
        &format!("shard={SHARD}&room_id={room}&ufrag={}", impostor.ufrag),
    );

    subscriber.register(SHARD, room);
    provision(
        "/v1/sfu/join",
        &format!("shard={SHARD}&room_id={room}&ufrag={}", subscriber.ufrag),
    );

    provision(
        "/v1/sfu/track",
        &format!(
            "shard={SHARD}&room_id={room}&ufrag={}&ssrc={}&kind=video&clock_rate=90000",
            impostor.ufrag, *pub_ssrc
        ),
    );
    provision(
        "/v1/sfu/subscribe",
        &format!(
            "shard={SHARD}&room_id={room}&ufrag={}&publisher_ssrc={}&out_ssrc={}&seq_offset=0",
            subscriber.ufrag, *pub_ssrc, *out_ssrc
        ),
    );

    let _ = pump_until(&mut [&mut impostor, &mut subscriber], Duration::from_secs(10), |peers| {
        peers[1].connected
    });

    for step in 0..10u16 {
        let payload: Vec<u8> = (0..200u32).map(|byte| byte as u8 ^ step as u8).collect();
        impostor.write_rtp(pub_ssrc, 96, 4000 + step, 90_000 + step as u32 * 3000, &payload);
    }
    pump_for(&mut [&mut impostor, &mut subscriber], Duration::from_secs(3));

    assert!(
        subscriber.rtp.is_empty(),
        "a peer with a mismatched fingerprint had {} packets forwarded",
        subscriber.rtp.len()
    );
}

/// Packets written by one peer arrive at the other under its own SSRC and
/// sequence, with payload and timestamp untouched.
#[test]
fn rtp_is_forwarded_with_ssrc_and_sequence_rewrite() {
    let transport = transport(SHARD);
    let mut publisher = Peer::new("pub", &transport, MediaKind::Video);
    let mut subscriber = Peer::new("sub", &transport, MediaKind::Video);

    let pub_ssrc = next_ssrc();
    let out_ssrc = next_ssrc();
    let offset: u16 = 0x0100;

    publisher.declare_tx(pub_ssrc);
    subscriber.expect_rx(out_ssrc);

    let room = room_with(&mut [&mut publisher, &mut subscriber]);
    provision(
        "/v1/sfu/track",
        &format!(
            "shard={SHARD}&room_id={room}&ufrag={}&ssrc={}&kind=video&clock_rate=90000",
            publisher.ufrag, *pub_ssrc
        ),
    );
    provision(
        "/v1/sfu/subscribe",
        &format!(
            "shard={SHARD}&room_id={room}&ufrag={}&publisher_ssrc={}&out_ssrc={}&seq_offset={offset}",
            subscriber.ufrag, *pub_ssrc, *out_ssrc
        ),
    );

    assert!(connect_all(&mut [&mut publisher, &mut subscriber]), "no connection");
    warm_up(&mut publisher, &mut subscriber, pub_ssrc);

    for step in 0..10u32 {
        let payload: Vec<u8> = (0..200u32).map(|byte| (byte as u8).wrapping_add(step as u8)).collect();
        publisher.write_rtp(pub_ssrc, 96, 1000 + step as u16, 90_000 + step * 3000, &payload);
    }

    let delivered = pump_until(&mut [&mut publisher, &mut subscriber], Duration::from_secs(5), |peers| {
        peers[1].rtp.len() >= 10
    });
    assert!(delivered, "subscriber got {} packets", subscriber.rtp.len());

    for (index, packet) in subscriber.rtp.iter().enumerate() {
        assert_eq!(packet.seq, 1000 + index as u16 + offset, "sequence rewritten by the offset");
        assert_eq!(packet.time, 90_000 + index as u32 * 3000, "timestamp passes through");
        let expected: Vec<u8> = (0..200u32)
            .map(|byte| (byte as u8).wrapping_add(index as u8))
            .collect();
        assert_eq!(packet.payload, expected, "payload untouched");
    }
}

#[test]
fn a_subscription_ends_when_its_publisher_leaves() {
    let transport = transport(SHARD);
    let mut publisher = Peer::new("pub", &transport, MediaKind::Video);
    let mut subscriber = Peer::new("sub", &transport, MediaKind::Video);
    let mut replacement = Peer::new("replacement", &transport, MediaKind::Video);
    let pub_ssrc = next_ssrc();
    let out_ssrc = next_ssrc();

    publisher.declare_tx(pub_ssrc);
    replacement.declare_tx(pub_ssrc);
    subscriber.expect_rx(out_ssrc);
    let room = room_with(&mut [&mut publisher, &mut subscriber, &mut replacement]);
    let publish = |peer: &Peer| {
        provision(
            "/v1/sfu/track",
            &format!(
                "shard={SHARD}&room_id={room}&ufrag={}&ssrc={}&kind=video&clock_rate=90000",
                peer.ufrag, *pub_ssrc
            ),
        );
    };
    publish(&publisher);
    provision(
        "/v1/sfu/subscribe",
        &format!(
            "shard={SHARD}&room_id={room}&ufrag={}&publisher_ssrc={}&out_ssrc={}&seq_offset=0",
            subscriber.ufrag, *pub_ssrc, *out_ssrc
        ),
    );
    assert!(connect_all(&mut [&mut publisher, &mut subscriber, &mut replacement]));
    warm_up(&mut publisher, &mut subscriber, pub_ssrc);
    drop(publisher);
    publish(&replacement);

    replacement.write_rtp(pub_ssrc, 96, 600, 90_000, &[7; 200]);
    assert!(
        !pump_until(&mut [&mut replacement, &mut subscriber], Duration::from_millis(500), |peers| {
            peers[1].rtp.iter().any(|packet| packet.seq == 600)
        }),
        "the old subscription followed the reused SSRC"
    );
}

/// A lost datagram is recovered by str0m's own NACK against the shard's
/// retention ring, which is the whole point of the ring.
#[test]
fn a_lost_packet_is_recovered_by_nack() {
    let transport = transport(SHARD);
    let mut publisher = Peer::new("pub", &transport, MediaKind::Video);
    let mut subscriber = Peer::new("sub", &transport, MediaKind::Video);

    let pub_ssrc = next_ssrc();
    let out_ssrc = next_ssrc();

    publisher.declare_tx(pub_ssrc);
    subscriber.expect_rx(out_ssrc);

    let room = room_with(&mut [&mut publisher, &mut subscriber]);
    provision(
        "/v1/sfu/track",
        &format!(
            "shard={SHARD}&room_id={room}&ufrag={}&ssrc={}&kind=video&clock_rate=90000",
            publisher.ufrag, *pub_ssrc
        ),
    );
    provision(
        "/v1/sfu/subscribe",
        &format!(
            "shard={SHARD}&room_id={room}&ufrag={}&publisher_ssrc={}&out_ssrc={}&seq_offset=0",
            subscriber.ufrag, *pub_ssrc, *out_ssrc
        ),
    );
    assert!(connect_all(&mut [&mut publisher, &mut subscriber]), "no connection");

    // Prove the fan-out is live before arming the drop, otherwise a packet lost
    // to a not-yet-applied subscription would look like a NACK failure.
    warm_up(&mut publisher, &mut subscriber, pub_ssrc);

    // Media is 200 bytes, so only a media datagram clears the threshold: ICE
    // and RTCP are far smaller. Drop the fourth after arming - never the first,
    // because the jitter buffer initialises on whatever it hears first and
    // would not report a gap before it.
    subscriber.drop_large_nth = Some(4);

    for step in 0..10u16 {
        let payload: Vec<u8> = (0..200u32).map(|byte| (byte as u8).wrapping_add(step as u8)).collect();
        publisher.write_rtp(pub_ssrc, 96, 2000 + step, 90_000 + step as u32 * 3000, &payload);
    }

    // Ten measured packets, one of them dropped and retransmitted: ten entries
    // in all, and ten distinct sequences once deduplicated.
    let recovered = pump_until(&mut [&mut publisher, &mut subscriber], Duration::from_secs(6), |peers| {
        peers[1].rtp.len() >= 10
    });
    assert!(subscriber.dropped.is_some(), "nothing was dropped, the test proved nothing");
    assert!(
        recovered,
        "after the drop only {} packets arrived: {}",
        subscriber.rtp.len(),
        describe(&subscriber)
    );

    let mut sequences: Vec<u16> = subscriber.rtp.iter().map(|packet| packet.seq).collect();
    sequences.sort_unstable();
    sequences.dedup();
    assert_eq!(sequences, (2000..2010).collect::<Vec<_>>(), "every sequence delivered");
}

/// Three joins inside one throttle window produce one keyframe request, not
/// three: the shard coalesces them per publisher.
#[test]
fn joins_inside_the_window_coalesce_into_one_pli() {
    let transport = transport(SHARD);
    let mut publisher = Peer::new("pub", &transport, MediaKind::Video);
    let mut first = Peer::new("sub1", &transport, MediaKind::Video);
    let mut second = Peer::new("sub2", &transport, MediaKind::Video);
    let mut third = Peer::new("sub3", &transport, MediaKind::Video);

    let pub_ssrc = next_ssrc();
    publisher.declare_tx(pub_ssrc);
    first.expect_rx(next_ssrc());
    second.expect_rx(next_ssrc());
    third.expect_rx(next_ssrc());

    let room = room_with(&mut [&mut publisher, &mut first, &mut second, &mut third]);
    provision(
        "/v1/sfu/track",
        &format!(
            "shard={SHARD}&room_id={room}&ufrag={}&ssrc={}&kind=video&clock_rate=90000",
            publisher.ufrag, *pub_ssrc
        ),
    );
    assert!(
        connect_all(&mut [&mut publisher, &mut first, &mut second, &mut third]),
        "no connection"
    );

    // Three subscriptions, milliseconds apart: one window.
    for (index, (subscriber, out_ssrc)) in [
        (&mut first, *next_ssrc()),
        (&mut second, *next_ssrc()),
        (&mut third, *next_ssrc()),
    ]
    .into_iter()
    .enumerate()
    {
        let _ = index;
        provision(
            "/v1/sfu/subscribe",
            &format!(
                "shard={SHARD}&room_id={room}&ufrag={}&publisher_ssrc={}&out_ssrc={out_ssrc}&seq_offset=0",
                subscriber.ufrag, *pub_ssrc
            ),
        );
    }

    pump_for(
        &mut [&mut publisher, &mut first, &mut second, &mut third],
        Duration::from_secs(2),
    );

    assert_eq!(
        publisher.keyframe_requests, 1,
        "expected one coalesced PLI, saw {}",
        publisher.keyframe_requests
    );
}

/// The NTP/RTP mapping a subscriber needs comes from the publisher's sender
/// report, relayed under the subscriber's own SSRC.
#[test]
fn a_sender_report_reaches_the_subscriber() {
    let transport = transport(SHARD);
    let mut publisher = Peer::new("pub", &transport, MediaKind::Video);
    let mut subscriber = Peer::new("sub", &transport, MediaKind::Video);

    let pub_ssrc = next_ssrc();
    let out_ssrc = next_ssrc();
    publisher.declare_tx(pub_ssrc);
    subscriber.expect_rx(out_ssrc);

    let room = room_with(&mut [&mut publisher, &mut subscriber]);
    provision(
        "/v1/sfu/track",
        &format!(
            "shard={SHARD}&room_id={room}&ufrag={}&ssrc={}&kind=video&clock_rate=90000",
            publisher.ufrag, *pub_ssrc
        ),
    );
    provision(
        "/v1/sfu/subscribe",
        &format!(
            "shard={SHARD}&room_id={room}&ufrag={}&publisher_ssrc={}&out_ssrc={}&seq_offset=0",
            subscriber.ufrag, *pub_ssrc, *out_ssrc
        ),
    );
    assert!(connect_all(&mut [&mut publisher, &mut subscriber]), "no connection");
    warm_up(&mut publisher, &mut subscriber, pub_ssrc);

    // Keep the stream alive for long enough that the publisher emits an SR.
    let deadline = std::time::Instant::now() + Duration::from_secs(12);
    let mut seq = 3000u16;
    while std::time::Instant::now() < deadline {
        let payload: Vec<u8> = (0..200u32).map(|byte| (byte as u8) ^ (seq as u8)).collect();
        publisher.write_rtp(pub_ssrc, 96, seq, 90_000 + seq as u32 * 3000, &payload);
        seq += 1;
        pump_for(&mut [&mut publisher, &mut subscriber], Duration::from_millis(100));
        if subscriber.rtp.iter().any(|packet| packet.sender_info) {
            return;
        }
    }
    panic!(
        "no sender report reached the subscriber: {}",
        describe(&subscriber)
    );
}

#[test]
fn negotiated_config_rejection_does_not_prepare_ice_or_leak_room() {
    use serde_json::json;
    let transport = transport(SHARD);
    let mut publisher = Peer::new("managedPub", &transport, MediaKind::Video);
    let room = room_id();
    let fingerprint = publisher.fingerprint_hex();
    let submit = |revision, remote, password, media: &serde_json::Value| {
        let encoded: String = media.to_string().bytes().map(|byte| format!("%{byte:02X}")).collect();
        let form = format!(
            "schema_version=1&negotiated=1&shard={SHARD}&room_id={room}&revision={revision}&ufrag={}&remote_ufrag={remote}&remote_password={password}&fingerprint={fingerprint}&media={encoded}",
            publisher.ufrag
        );
        rest("POST", "/v1/sfu/peer-config", Some(&form))
    };
    let valid = json!([{
        "mid": "0", "kind": "video", "direction": "sendonly",
        "clock_rate": 90000, "payload_type": 96, "mid_extension_id": 4
    }]);
    let invalid = json!([valid[0], {
        "mid": "1", "kind": "video", "direction": "recvonly",
        "clock_rate": 90000, "payload_type": 96, "mid_extension_id": 4,
        "publisher_ufrag": "missingPublisher", "publisher_mid": "0", "outbound_ssrc": *next_ssrc()
    }]);
    let rooms = shard_description(SHARD)["rooms"].clone();
    assert_eq!(submit(1, "managedInitial", CONFIG_ICE_PASSWORD, &invalid).0, 400);
    assert_eq!(shard_description(SHARD)["rooms"], rooms);

    let (status, body) = submit(1, "managedInitial", CONFIG_ICE_PASSWORD, &valid);
    assert_eq!(status, 200, "{body}");
    let initial: serde_json::Value = serde_json::from_str(&body).unwrap();
    assert_eq!(initial["ice"]["ice_ufrag"], transport.ice_ufrag);
    assert_eq!(submit(2, "discardedRestart", "discardedRestartPassword01", &invalid).0, 400);

    let retry = || submit(2, "correctedRestart", "correctedRestartPassword01", &valid);
    let (status, body) = retry();
    assert_eq!(status, 200, "{body}");
    let restarted: serde_json::Value = serde_json::from_str(&body).unwrap();
    assert_ne!(restarted["ice"]["ice_ufrag"], initial["ice"]["ice_ufrag"]);
    assert_eq!(retry(), (200, body));

    let target = format!("shard={SHARD}&ufrag={}", publisher.ufrag);
    provision("/v1/sfu/peer-release", &target);
    assert_eq!(shard_description(SHARD)["rooms"], rooms);
    let (status, body) = rest("POST", "/v1/sfu/peer-status", Some(&target));
    assert_eq!(status, 200);
    assert_eq!(serde_json::from_str::<serde_json::Value>(&body).unwrap(), json!({"present": false}));
}

mod shard_load;

mod dominant_speaker;
