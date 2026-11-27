use super::{
    apply_peer_config, assert_exact_rtp, configure_peer_config_ice, connect_all, room_with,
    ExpectedRtp, SHARD,
};
use serde_json::json;
use sfu_e2e::*;
use std::time::Duration;
use str0m::media::{MediaKind, Mid};
use str0m::rtp::{Extension, ExtensionSerializer, ExtensionValues};
use str0m::Rtc;

#[derive(Debug)]
struct TestAudioLevel;

impl ExtensionSerializer for TestAudioLevel {
    fn write_to(&self, buffer: &mut [u8], ext: &ExtensionValues) -> usize {
        let Some(level) = ext.audio_level else {
            return 0;
        };
        buffer[0] = 0x80 | level.unsigned_abs();
        if level == -126 {
            buffer[1] = 0;
            return 2; // Authenticated but not a valid RFC 6464 value.
        }
        1
    }

    fn parse_value(&self, _: &[u8], _: &mut ExtensionValues) -> bool {
        false
    }
    fn is_audio(&self) -> bool {
        true
    }
    fn is_video(&self) -> bool {
        true
    }
}

#[test]
fn dominant_speaker_tracks_negotiated_audio_levels_in_live_fanout() {
    const SAMPLE: Duration = Duration::from_millis(25);
    let tr = transport(SHARD);
    let publisher = |name, level_id| {
        let config = Rtc::builder()
            .clear_extension_map()
            .set_extension(4, Extension::RtpMid)
            .set_extension(
                level_id,
                Extension::with_serializer(
                    "urn:ietf:params:rtp-hdrext:ssrc-audio-level",
                    TestAudioLevel,
                ),
            );
        Peer::with_config(name, &tr, MediaKind::Audio, Mid::from("mic"), config)
    };
    let mut a = publisher("levelA", 3);
    let mut b = publisher("levelB", 16);
    let mut x = Peer::new("levelX", &tr, MediaKind::Audio);
    let mut y = Peer::new("levelY", &tr, MediaKind::Audio);
    let room = room_with(&mut []);
    let room_path = format!("/server/room/{SHARD}/{room}");
    let audio_ssrc = [next_ssrc(), next_ssrc()];
    let video_ssrc = next_ssrc();
    for peer in [&mut a, &mut b, &mut x, &mut y] {
        configure_peer_config_ice(peer);
    }
    a.declare_tx(audio_ssrc[0]);
    b.declare_tx(audio_ssrc[1]);
    let camera = Mid::from("camera");
    a.mutate(|api| {
        api.declare_media(camera, MediaKind::Video);
    });
    a.mutate(|api| {
        api.declare_stream_tx(video_ssrc, None, camera, None);
    });

    let mut a_config = json!([
        {"mid":"mic","kind":"audio","clock_rate":48000,"payload_type":111,"mid_extension_id":4,
            "direction":"sendonly","audio_level_extension_id":3,"publisher_ssrc":*audio_ssrc[0]},
        {"mid":"camera","kind":"video","clock_rate":90000,"payload_type":96,"mid_extension_id":4,
            "direction":"sendonly","publisher_ssrc":*video_ssrc}
    ]);
    let b_config = json!([{"mid":"mic","kind":"audio","clock_rate":48000,"payload_type":111,
        "mid_extension_id":4,"direction":"sendonly","audio_level_extension_id":16,"publisher_ssrc":*audio_ssrc[1]}]);
    apply_peer_config(&mut a, room, 1, &a_config);
    apply_peer_config(&mut b, room, 1, &b_config);

    let output = [[next_ssrc(), next_ssrc()], [next_ssrc(), next_ssrc()]];
    for (index, peer) in [&mut x, &mut y].into_iter().enumerate() {
        let second = Mid::from("1");
        peer.mutate(|api| {
            api.declare_media(second, MediaKind::Audio);
        });
        peer.expect_rx(output[index][0]);
        let ssrc = output[index][1];
        peer.mutate(|api| {
            api.expect_stream_rx(ssrc, None, second, None);
        });
        let binding = |mid, source: &Peer, ssrc: u32| {
            json!({
                "mid":mid,"kind":"audio","clock_rate":48000,"payload_type":111,"mid_extension_id":4,
                "direction":"recvonly","publisher_ufrag":source.ufrag,"publisher_mid":"mic","outbound_ssrc":ssrc
            })
        };
        apply_peer_config(
            peer,
            room,
            1,
            &json!([
                binding("0", &a, *output[index][0]),
                binding("1", &b, *output[index][1])
            ]),
        );
        peer.wire_rtp = Some(Vec::new());
    }
    assert!(connect_all(&mut [&mut a, &mut b, &mut x, &mut y]));
    let state = shard_description(SHARD);
    let counter = |key: &str| state[key].as_u64().unwrap();
    let updates = counter("audio_level_updates");
    let changes = counter("dominant_speaker_changes");
    let check = |speaker: Option<u32>, levels, switches| {
        let room = console_get(&room_path);
        let expected = speaker
            .map(|s| json!({"publisher_ssrc":s}))
            .unwrap_or(serde_json::Value::Null);
        assert_eq!(room.get("dominant_speaker"), Some(&expected), "{room}");
        let after = shard_description(SHARD);
        assert_eq!(
            after["audio_level_updates"].as_u64(),
            Some(updates + levels)
        );
        assert_eq!(
            after["dominant_speaker_changes"].as_u64(),
            Some(changes + switches)
        );
        after
    };
    check(None, 0, 0);
    let mut seq = 1000u16;
    let mut expected: [Vec<ExpectedRtp>; 2] = Default::default();
    // The negotiated sequence translator chooses an offset per subscription.
    // Learn it from the first authenticated packet, then assert it stays fixed.
    let mut offset = [[None; 2]; 2];
    let mut written = Vec::new();
    let step = |peers: [&mut Peer; 4],
                seq: &mut u16,
                written: &mut Vec<_>,
                levels: [Option<i8>; 2],
                tamper: bool| {
        let [a, b, x, y] = peers;
        b.tamper_next_rtp = tamper;
        for (source, peer) in [&mut *a, &mut *b].into_iter().enumerate() {
            let timestamp = 48000 + u32::from(*seq - 1000) * 960;
            let mut payload = vec![0x3c; 200];
            payload[..3].copy_from_slice(&[source as u8, (*seq >> 8) as u8, *seq as u8]);
            peer.write_rtp_with_extensions(
                audio_ssrc[source],
                111,
                *seq,
                timestamp,
                &payload,
                ExtensionValues {
                    audio_level: levels[source],
                    ..Default::default()
                },
            );
            if source == 0 || !tamper {
                written.push((source, *seq, timestamp, payload));
            }
        }
        *seq += 1;
        pump_for(&mut [a, b, x, y], SAMPLE);
    };
    macro_rules! step {
        ($a:expr, $b:expr) => {
            step(
                [&mut a, &mut b, &mut x, &mut y],
                &mut seq,
                &mut written,
                [$a, $b],
                false,
            )
        };
    }

    for _ in 0..8 {
        step!(Some(-35), None);
    }
    check(Some(*audio_ssrc[0]), 8, 1);
    for _ in 0..24 {
        step!(Some(-35), Some(-33));
    }
    let before_negatives = check(Some(*audio_ssrc[0]), 56, 1);

    // The level on a video track, malformed audio, missing audio and
    // unauthenticated RTP are all excluded from the sample counter.
    a.write_rtp_with_extensions(
        video_ssrc,
        96,
        100,
        90_000,
        &[0x7a; 200],
        ExtensionValues {
            audio_level: Some(-5),
            ..Default::default()
        },
    );
    step(
        [&mut a, &mut b, &mut x, &mut y],
        &mut seq,
        &mut written,
        [Some(-126), Some(-1)],
        true,
    );
    step!(None, None);
    let after_negatives = check(Some(*audio_ssrc[0]), 56, 1);
    assert_eq!(
        after_negatives["rx_rtp"].as_u64(),
        Some(before_negatives["rx_rtp"].as_u64().unwrap() + 5)
    );
    assert_eq!(
        after_negatives["srtp_unprotect_failures"].as_u64(),
        Some(counter("srtp_unprotect_failures") + 1)
    );

    for _ in 0..8 {
        step!(Some(-35), Some(-12));
    }
    check(Some(*audio_ssrc[0]), 72, 1);
    for _ in 0..28 {
        step!(Some(-35), Some(-12));
    }
    check(Some(*audio_ssrc[1]), 128, 2);

    for _ in 0..46 {
        step!(Some(-35), None);
    }
    check(Some(*audio_ssrc[0]), 174, 3);
    for _ in 0..46 {
        step!(Some(-127), None);
    }
    check(None, 220, 4);

    // A mapping revision clears samples and stops interpreting the old ID.
    for _ in 0..8 {
        step!(Some(-20), None);
    }
    check(Some(*audio_ssrc[0]), 228, 5);
    a_config[0]["audio_level_extension_id"] = json!(6);
    apply_peer_config(&mut a, room, 2, &a_config);
    for _ in 0..4 {
        step!(Some(-20), None);
    }
    check(None, 228, 6);
    pump_for(
        &mut [&mut a, &mut b, &mut x, &mut y],
        Duration::from_millis(200),
    );

    for (index, subscriber) in [&x, &y].into_iter().enumerate() {
        for source in 0..2 {
            let first = subscriber
                .rtp
                .iter()
                .find(|packet| packet.ssrc == *output[index][source])
                .unwrap();
            offset[index][source] = Some(first.seq.wrapping_sub(1000));
        }
        for (source, sequence, timestamp, payload) in &written {
            expected[index].push((
                (
                    *output[index][*source],
                    sequence.wrapping_add(offset[index][*source].unwrap()),
                    *timestamp,
                ),
                payload.clone(),
            ));
        }
        assert_exact_rtp(subscriber, std::mem::take(&mut expected[index]));
    }
    println!(
        "audio_level_updates=228 dominant_speaker_changes=6 exact_audio_packets_per_subscriber={}",
        written.len()
    );
}
