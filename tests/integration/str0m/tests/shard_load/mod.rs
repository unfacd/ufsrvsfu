// This module is run explicitly by the multi-shard fixture.
use super::{assert_exact_rtp, connect_all, ExpectedRtp};
use sfu_e2e::*;
use std::time::Duration;
use str0m::media::MediaKind;
use str0m::rtp::Ssrc;

const USERS: usize = 100;
const ROUNDS: u16 = 6;
const DEFAULT_SEED: u64 = 42;

struct Random(u64);

impl Random {
    fn below(&mut self, upper: usize) -> usize {
        // SplitMix64 keeps the planned workload reproducible across platforms.
        self.0 = self.0.wrapping_add(0x9e3779b97f4a7c15);
        let mut value = self.0;
        value = (value ^ (value >> 30)).wrapping_mul(0xbf58476d1ce4e5b9);
        value = (value ^ (value >> 27)).wrapping_mul(0x94d049bb133111eb);
        ((value ^ (value >> 31)) % upper as u64) as usize
    }
}

struct Room {
    id: u64,
    shard: u32,
    users: Vec<usize>,
}

struct Route {
    from: usize,
    to: usize,
    output: Option<Ssrc>,
    offset: u16,
}

struct Workload {
    rooms: Vec<Room>,
    room_of: [usize; USERS],
    peers: Vec<Option<Peer>>,
    sources: [Option<Ssrc>; USERS],
    publishes: [bool; USERS],
    routes: Vec<Route>,
}

impl Workload {
    fn new(shards: u32, seed: u64) -> Self {
        let mut random = Random(seed);
        let mut identities: Vec<_> = (0..USERS).collect();
        for index in (1..identities.len()).rev() {
            identities.swap(index, random.below(index + 1));
        }
        let room_count = (shards as usize).max(10);
        let mut workload = Self {
            rooms: Vec::new(),
            room_of: [0; USERS],
            peers: (0..USERS).map(|_| None).collect(),
            sources: [None; USERS],
            publishes: [false; USERS],
            routes: Vec::new(),
        };

        let base_room = room_id();
        for number in 0..room_count {
            let start = number * USERS / room_count;
            let end = (number + 1) * USERS / room_count;
            let users = &identities[start..end];
            for (position, &id) in users.iter().enumerate() {
                workload.room_of[id] = number;
                workload.publishes[id] = position < 2 || (position > 3 && random.below(2) == 0);
            }
            for (from_pos, &from) in users.iter().enumerate() {
                if !workload.publishes[from] {
                    continue;
                }
                for (to_pos, &to) in users.iter().enumerate() {
                    // Each room has a bidirectional pair and another participant
                    // receiving both feeds. Random edges vary the remaining fan-out.
                    let required = from_pos < 2 && to_pos < 3;
                    if from != to && (required || random.below(3) == 0) {
                        workload.routes.push(Route {
                            from,
                            to,
                            output: None,
                            offset: 100 + (from * USERS + to) as u16,
                        });
                    }
                }
            }
            let room = Room {
                id: base_room + number as u64,
                shard: number as u32 % shards,
                users: users.to_vec(),
            };
            provision(
                "/v1/sfu/room",
                &format!("shard={}&room_id={}", room.shard, room.id),
            );
            workload.rooms.push(room);
        }
        workload
    }

    fn admit(&mut self, id: usize, transports: &[Transport]) {
        let room = &self.rooms[self.room_of[id]];
        let (shard, room_id) = (room.shard, room.id);
        let mut peer = Peer::new(
            &format!("load{id}"),
            &transports[shard as usize],
            MediaKind::Video,
        );
        peer.register(shard, room_id);
        provision(
            "/v1/sfu/join",
            &format!("shard={shard}&room_id={room_id}&ufrag={}", peer.ufrag),
        );
        if self.publishes[id] {
            let ssrc = next_ssrc();
            peer.declare_tx(ssrc);
            provision(
                "/v1/sfu/track",
                &format!(
                    "shard={shard}&room_id={room_id}&ufrag={}&ssrc={}&kind=video&clock_rate=90000",
                    peer.ufrag, *ssrc,
                ),
            );
            self.sources[id] = Some(ssrc);
        }
        self.peers[id] = Some(peer);
    }

    fn bind_routes(&mut self) {
        for route in &mut self.routes {
            if route.output.is_some() {
                continue;
            }
            let (Some(source), Some(subscriber)) =
                (self.sources[route.from], &mut self.peers[route.to])
            else {
                continue;
            };
            let room = &self.rooms[self.room_of[route.to]];
            let output = next_ssrc();
            subscriber.expect_rx(output);
            provision(
                "/v1/sfu/subscribe",
                &format!(
                    "shard={}&room_id={}&ufrag={}&publisher_ssrc={}&out_ssrc={}&seq_offset={}",
                    room.shard, room.id, subscriber.ufrag, *source, *output, route.offset,
                ),
            );
            route.output = Some(output);
        }
    }

    fn remove(&mut self, id: usize) {
        drop(self.peers[id].take().expect("live user"));
        self.sources[id] = None;
        for route in &mut self.routes {
            if route.from == id || route.to == id {
                route.output = None;
            }
        }
    }

    fn exercise(&mut self, phase: u16, shards: u32) {
        let before: Vec<_> = (0..shards).map(shard_description).collect();
        let mut expected: [Vec<ExpectedRtp>; USERS] = std::array::from_fn(|_| Vec::new());
        let mut received_per_shard = vec![0_u64; shards as usize];
        let mut sent_per_shard = vec![0_u64; shards as usize];
        let mut peers_per_shard = vec![0_u64; shards as usize];
        let mut rooms_per_shard = vec![0_u64; shards as usize];
        for room in &self.rooms {
            rooms_per_shard[room.shard as usize] += 1;
        }
        for (id, peer) in self.peers.iter_mut().enumerate() {
            if let Some(peer) = peer {
                peer.rtp.clear();
                peer.wire_rtp = Some(Vec::new());
                peers_per_shard[self.rooms[self.room_of[id]].shard as usize] += 1;
            }
        }
        let mut live: Vec<_> = self.peers.iter_mut().flatten().collect();
        let live_count = live.len();
        assert!(
            connect_all(&mut live),
            "phase {phase}: ICE/DTLS failed for {:?}",
            live.iter()
                .filter(|p| !p.connected)
                .map(|p| &p.name)
                .collect::<Vec<_>>()
        );

        for round in 0..ROUNDS {
            let step = phase * ROUNDS + round;
            let sequence = 1000 + step;
            let timestamp = 90_000 + u32::from(step) * 3000;
            for (id, ssrc) in self.sources.iter().enumerate() {
                let Some(ssrc) = ssrc else { continue };
                let room = self.room_of[id];
                let shard = self.rooms[room].shard as usize;
                let mut payload = [0x5a; 200];
                payload[..4].copy_from_slice(&[phase as u8, room as u8, id as u8, round as u8]);
                self.peers[id]
                    .as_mut()
                    .unwrap()
                    .write_rtp(*ssrc, 96, sequence, timestamp, &payload);
                sent_per_shard[shard] += 1;
                for route in self.routes.iter().filter(|route| route.from == id) {
                    if let Some(out) = route.output {
                        expected[route.to]
                            .push(((*out, sequence + route.offset, timestamp), payload.to_vec()));
                        received_per_shard[shard] += 1;
                    }
                }
            }
            pump_for(
                &mut self.peers.iter_mut().flatten().collect::<Vec<_>>(),
                Duration::from_millis(35),
            );
        }
        let counts: Vec<_> = self
            .peers
            .iter()
            .enumerate()
            .filter(|(_, peer)| peer.is_some())
            .map(|(id, _)| expected[id].len())
            .collect();
        let mut live: Vec<_> = self.peers.iter_mut().flatten().collect();
        pump_until(&mut live, Duration::from_secs(3), |peers| {
            peers
                .iter()
                .zip(&counts)
                .all(|(peer, count)| peer.rtp.len() >= *count)
        });
        pump_for(&mut live, Duration::from_millis(200));
        for (peer, expected) in self.peers.iter().zip(expected) {
            if let Some(peer) = peer {
                assert_exact_rtp(peer, expected);
            }
        }

        for shard in 0..shards {
            let index = shard as usize;
            let after = shard_description(shard);
            assert_eq!(counter(&after, "peer_count"), peers_per_shard[index]);
            assert_eq!(counter(&after, "rooms"), rooms_per_shard[index]);
            assert!(
                sent_per_shard[index] > 0 && received_per_shard[index] > 0,
                "empty shard {shard}"
            );
            for (key, expected) in [
                ("rx_rtp", sent_per_shard[index]),
                ("media_fanned_out", received_per_shard[index]),
            ] {
                assert_eq!(
                    counter(&after, key) - counter(&before[index], key),
                    expected,
                    "phase {phase}, shard {shard}, {key}"
                );
            }
            for key in [
                "srtp_unprotect_failures",
                "srtp_protect_failures",
                "drops_send",
            ] {
                assert_eq!(
                    counter(&after, key),
                    counter(&before[index], key),
                    "phase {phase}, shard {shard}, {key}"
                );
            }
            println!(
                "phase={phase} shard={shard} peers={} rooms={} rx_rtp={} fanout={}",
                peers_per_shard[index],
                rooms_per_shard[index],
                sent_per_shard[index],
                received_per_shard[index]
            );
        }
        println!("phase={phase} active_users={live_count}");
    }
}

fn counter(snapshot: &serde_json::Value, key: &str) -> u64 {
    snapshot[key]
        .as_u64()
        .unwrap_or_else(|| panic!("missing shard counter {key}"))
}

#[test]
#[ignore = "run with str0m/run.sh --load"]
fn seeded_100_users_across_every_shard() {
    let shards: u32 = std::env::var("SFU_SHARDS")
        .expect("configure the multi-shard runner")
        .parse()
        .unwrap();
    assert!(
        (2..=25).contains(&shards),
        "100 users require at least four per room"
    );
    let seed = std::env::var("SFU_LOAD_SEED")
        .map_or(DEFAULT_SEED, |value| value.parse().expect("integer seed"));
    println!("seed={seed} shards={shards} users={USERS}");
    let transports: Vec<_> = (0..shards).map(transport).collect();
    assert_eq!(
        rest("GET", &format!("/v1/sfu/transport/{shards}"), None).0,
        400,
        "fixture has untested shards"
    );
    let baseline: Vec<_> = (0..shards).map(shard_description).collect();
    let mut test = Workload::new(shards, seed);
    let late: Vec<_> = test.rooms.iter().map(|room| room.users[3]).collect();
    let changing: Vec<_> = test.rooms.iter().map(|room| room.users[0]).collect();

    for id in (0..USERS).filter(|id| !late.contains(id)) {
        test.admit(id, &transports);
    }
    test.bind_routes();
    test.exercise(0, shards);

    for id in late {
        test.admit(id, &transports);
    }
    test.bind_routes();
    test.exercise(1, shards);

    for &id in &changing {
        test.remove(id);
    }
    test.exercise(2, shards);

    for &id in &changing {
        test.admit(id, &transports);
    }
    test.bind_routes();
    test.exercise(3, shards);

    drop(test);
    for shard in 0..shards {
        let index = shard as usize;
        let after = shard_description(shard);
        for key in ["peer_count", "rooms", "ssrc_count"] {
            assert_eq!(
                counter(&after, key),
                counter(&baseline[index], key),
                "shard {shard} leaked {key}"
            );
        }
        let connections = counter(&after, "dtls_handshakes_completed")
            - counter(&baseline[index], "dtls_handshakes_completed");
        let releases =
            counter(&after, "peers_released") - counter(&baseline[index], "peers_released");
        assert_eq!(
            connections, releases,
            "shard {shard}: unreleased associations"
        );
        println!("shard={shard} connections={connections} releases={releases}");
    }
}
