# str0m end-to-end harness

An independent client for the SFU: `str0m`, a sans-I/O WebRTC implementation,
plays the peer, and the harness provisions the session over the server's REST
control plane. Nothing links against the engine, so the test exercises the wire
and the control plane exactly as a signalling server plus a browser would.

```text
tests/integration/str0m/
├── run.sh              the runner: build, configure, start, test, report, tear down
├── BASELINE.txt        recorded output of a passing run
├── Cargo.toml          the harness crate (str0m + serde_json)
├── Cargo.lock          pinned dependency graph
├── src/lib.rs          REST client, Peer (Rtc + UDP socket), pump, helpers
└── tests/harness.rs    the test cases
```

## What the runner does

`./run.sh [preset] [options]`

1. **Build** (`--skip-build` to skip): runs `build_install_verify.sh <preset>
   --bypass-local` in the repository root, so the binary matches the installed
   corelib. Fails with exit 2 if the binary is absent.
2. **Scratch configuration**: a temporary root under `$TMPDIR` gets the sample
   config, the generated `etc/lua` artefacts from the build tree, a throw-away
   EC certificate for the admin console, an extra `rest` listener and the
   console port patched in. Nothing in the repository is touched.
3. **Free ports**: the REST port, console port and shard UDP base port are
   allocated by binding an ephemeral socket, so parallel runs do not collide.
   `--rest-port`, `--console-port` and `--base-port` override them.
4. **Server**: started on the scratch root with `--base-port`; the runner waits
   for `GET /v1/sfu/transport/0` to answer before continuing, and aborts with
   the server log if the process dies first.
5. **Suite**: `cargo test --test harness -- --test-threads=1` with
   `SFU_REST=127.0.0.1:<rest>` and `SFU_SHARD_ADDR=127.0.0.1`. Single-threaded
   because every case owns room ids and console state.
6. **Counters**: after the suite, `GET /server/shard/0` is read over the TLS
   console and the interesting counters are printed - throughput, fan-out,
   NACK, PLI, SR, DTLS, and error counters. The runner reports these counters
   for diagnosis. The exit status comes from the Rust assertions.
7. **Teardown**: the server is killed and the scratch root removed unless
   `--keep` is given, which prints the pid and paths for debugging.

Exit status is the suite's: 0 pass, 1 a failing case, 2 setup failure.

`--baseline FILE` writes the whole report (header, suite output, counters) to
`FILE`; the committed `BASELINE.txt` is such a run.

`--test NAME` selects one regular case by its exact Rust test name.
`--timings` runs each regular case separately against the fixture and records
the elapsed time reported by libtest for each one.

## The cases

| Case | Proves |
|---|---|
| `ice_dtls_and_fingerprint` | ICE using the shard's own credentials from the transport document, DTLS 1.2 with the published certificate fingerprint verified by str0m and the client's verified by the shard, SRTP keyed by the exporter |
| `restart_rest_returns_new_credentials_for_an_existing_peer` | REST issues new ICE credentials for a connected peer and returns the same credentials on retry |
| `ice_restart_moves_only_the_nominated_subscriber_during_traffic` | a subscriber moves to a new UDP socket on nomination while its same-room peer and Room B keep receiving |
| `peer_config_applies_atomically_and_preserves_a_live_route` | applying and retrying revisions, rejecting stale and conflicting revisions, and preserving live RTP through a rejected update |
| `negotiated_config_rejection_does_not_prepare_ice_or_leak_room` | a rejected admission leaves room count unchanged, a rejected restart allows a different valid configuration at the same revision, identical retries return the same ICE credentials, and acknowledged release removes the peer |
| `negotiated_rtp_learns_mid_and_retransmits_with_the_original_mapping` | bundled SSRC learning, per-subscriber RTP mapping, and a byte-identical retransmission across a revision |
| `registration_reports_shard_rejections` | REST rejects duplicate peer registration and reports a full shard instead of acknowledging registration |
| `rtp_is_forwarded_with_ssrc_and_sequence_rewrite` | forwarded media carries the subscriber's SSRC, its sequence plus the offset, and the publisher's timestamp and payload unchanged |
| `selective_fan_out_and_fan_in_across_two_rooms` | three publishers send concurrently across two rooms on one shard, with exactly the four allowed routes |
| `participants_publish_and_subscribe_in_both_rooms` | two peers in each room send and receive on the same association while a connected observer receives no RTP |
| `selects_audio_and_video_tracks_independently_in_both_rooms` | audio-only, video-only, and dual-track subscriptions receive the selected RTP and matching sender reports in both rooms |
| `rejects_cross_room_subscription_and_delivers_valid_subscription` | the shard rejects a queued cross-room request and delivers media on valid routes in both rooms |
| `late_join_and_ssrc_reuse_preserve_other_room_routes` | active routes survive a late join, publisher departure, and reuse of its SSRC by a new peer |
| `a_subscription_ends_when_its_publisher_leaves` | reusing a departed publisher's SSRC does not inherit its subscription |
| `a_lost_packet_is_recovered_by_nack` | str0m's own NACK, answered from the retention ring on the primary SSRC (no RTX) |
| `joins_inside_the_window_coalesce_into_one_pli` | three joins in one throttle window produce one keyframe request and two suppressions |
| `a_sender_report_reaches_the_subscriber` | the relayed SR gives str0m sender info, i.e. the NTP/RTP mapping is present |
| `a_wrong_fingerprint_never_delivers_media` | a mismatched registered fingerprint yields no media: the shard completes the handshake then refuses to install SRTP |

Each case allocates unique room ids and SSRCs (the shard's SSRC index is per
shard, not per room) and releases its peers on drop, so reruns are independent.

### Selective fan-out and fan-in oracle

Room A has publishers A1 and A2 and subscribers A3 and A4. A3 subscribes to both publishers. A4 subscribes only to A1. Room B has an active publisher and subscriber. A3 receives A1 and A2 on distinct outbound SSRCs, A4 receives only A1, and B receives only its own publisher. Verify payload, outbound SSRC, sequence offset, and timestamp for every received packet.

All six str0m peers connect to shard 0 before the traffic window. In each of
five rounds, A1, A2, and B1 each send one PT 96 packet with sequence number
`1000 + round` and RTP timestamp `90000 + 3000 × round`. Rounds start at zero.
Each 200-byte payload starts with the ASCII room letter, the source index
(A1 = 0, A2 = 1, B1 = 2), and the round byte. The remaining bytes are `0xA5`.

| Room | Route | Sequence offset | Expected packets |
|---|---|---:|---:|
| A | A1 → A3 | `0x0100` | 5 |
| A | A2 → A3 | `0x0200` | 5 |
| A | A1 → A4 | `0x0300` | 5 |
| B | B1 → B2 | `0x0400` | 5 |

The test compares exact packet sets at each subscriber, irrespective of
arrival order. Each expected packet uses the outbound SSRC assigned to its
route, the sequence with that route's offset, and the original timestamp and
payload. A3 must receive 10 packets, A4 and B2 must receive five each, and the
three publishers must receive zero RTP. The socket-level check also detects
unexpected RTP that str0m would discard before emitting a packet event.

### Reciprocal publishing and subscribing oracle

Rooms A and B each contain two peers that publish and subscribe using one
ICE/DTLS-SRTP association apiece. A3 and B3 join their rooms and connect
without publishing or subscribing. In each of five rounds, A1, A2, B1, and
B2 each send one PT 96 packet with sequence `2000 + round` and timestamp
`180000 + 3000 × round`. The first three payload bytes are the ASCII room
letter, the ASCII sender digit, and the zero-based round. The remaining 197
bytes are `0xA5`.

| Route | Sequence offset | Expected packets |
|---|---:|---:|
| A1 → A2 | `0x0100` | 5 |
| A2 → A1 | `0x0200` | 5 |
| B1 → B2 | `0x0300` | 5 |
| B2 → B1 | `0x0400` | 5 |
| A3 and B3 | — | 0 each |

The exact authenticated RTP and socket-level packet lists must match these
routes, including the outbound SSRC, offset sequence, original timestamp,
and payload. This catches self-echo and cross-room delivery, including RTP
under an undeclared SSRC. The test checks that all six associations are
connected before and after the traffic window.

### Track selection oracle

Each of two rooms on shard 0 has one publisher with separate audio and video
MIDs and three subscribers. The publisher sends five rounds with one packet
per track, then sends a sixth round after the subscribers receive their
sender reports. Input sequence numbers are `3000 + round`, with rounds numbered
0 to 5. Audio uses PT 111 and `90000 + 960 × round` timestamps. Video uses
PT 96 and `90000 + 3000 × round` timestamps. Payloads are 80 bytes for audio
and 200 for video, starting with the ASCII room letter, `a` or `v`, and
the round byte. Remaining bytes are `0xA5`.

| Subscriber in each room | Track | Sequence offset | Expected RTP packets |
|---|---|---:|---:|
| Both | Audio | `0x0100` | 6 |
| Audio only | Audio | `0x0200` | 6 |
| Both | Video | `0x0300` | 6 |
| Video only | Video | `0x0400` | 6 |

Each subscriber must receive the exact RTP list at its socket and in str0m.
The publisher receives zero RTP and zero sender reports. The set of clear
SRTCP sender-report SSRCs must match the subscriber's outbound track SSRCs.
Report counts depend on RTCP scheduling. The final RTP packet on each selected
track must carry sender information accepted by str0m.

### Cross-room subscription oracle

Both rooms share shard 0 and have one connected publisher and subscriber
each. Room B's subscriber first requests Room A's track under a separate
outbound SSRC. The REST response acknowledges enqueueing. The shard's
`subscription_failures` must increase by one and `subscriptions_added` must
stay unchanged. Each subsequent same-room request must add one subscription
with no further failures. The test reads these counters through the TLS
console specified by `SFU_CONSOLE`, which the runner supplies.

Both publishers send five PT 96 packets, numbered `4000 + round`, with
timestamps `270000 + 3000 × round`. The 200-byte payload starts with the ASCII
room letter and the zero-based round byte. The remaining bytes are `0xA5`.
Each subscriber must receive exactly its room's five packets with its assigned
outbound SSRC and sequence offset `0x0200`. The publishers receive zero RTP.
The socket capture checks for cross-room RTP, including under the rejected SSRC.

### Late join, leave, and SSRC reuse oracle

Both rooms share shard 0. A1 and A2 initially publish to A3, and B1
publishes to B2 throughout. Each listed source sends three PT 96 packets per
phase. The expected values below are packet counts.

| Phase | Senders | A3 | A4 | B2 |
|---|---|---|---|---|
| 0. Baseline | A1, A2, B1 | 3 each from A1 and A2 | Absent | 3 from B1 |
| 1. A4 joins | A1, A2, B1 | 3 each from A1 and A2 | 0 | 3 from B1 |
| 2. A4 subscribes | A1, A2, B1 | 3 each from A1 and A2 | 3 each from A1 and A2 | 3 from B1 |
| 3. A1 leaves and its replacement connects | A2, B1 | 3 from A2 | 3 from A2 | 3 from B1 |
| 4. Replacement publishes with A1's SSRC | Replacement, A2, B1 | 3 from A2 | 3 from A2 | 3 from B1 |
| 5. A3 and A4 explicitly subscribe again | Replacement, A2, B1 | 3 each from replacement and A2 | 3 each from replacement and A2 | 3 from B1 |

The shard counters confirm A1's release, acceptance of the replacement
track, and arrival of all nine RTP inputs in phase 4. For each packet,
`step = 3 × phase + round`. The input
sequence is `5000 + step` and timestamp is `360000 + 3000 × step`. The 200-byte
payload starts with the phase, source slot (A1 or replacement = 0, A2 = 1,
B1 = 3), and zero-based round. Remaining bytes are `0xA5`. Sequence offsets
for A1 or its replacement → A3/A4 are `0x0102`/`0x0105`, for A2 → A3/A4
are `0x0112`/`0x0115`, and for B1 → B2 are `0x0134`.

The test compares exact RTP at the socket and after authentication in every
phase, including zero inbound RTP at the publishers. Surviving subscriptions
keep their outbound SSRCs. The explicit replacement subscriptions use fresh
outbound SSRCs.

### ICE restart with concurrent traffic oracle

Both rooms share shard 0. Room A has one publisher and two subscribers,
one moving and one staying. Room B has a publisher and subscriber. Each
publisher sends three PT 96 packets per phase.

| Phase | Moving subscriber | Staying subscriber | Room B subscriber |
|---|---|---|---|
| 0. Original ICE generation | 3 on old socket | 3 | 3 |
| 1. New socket's authenticated check without nomination | 3 on old socket, 0 on new socket | 3 | 3 |
| 2. New socket's authenticated check with nomination | 3 on new socket, 0 on old socket | 3 | 3 |

Input sequences are `6000 + step` and timestamps are `540000 + 3000 × step`,
where `step = 3 × phase + round` and the round starts at zero. The 200-byte
payload starts with the ASCII room letter, phase byte, and round byte.
Remaining bytes are `0xA5`. The moving, staying, and Room B subscribers keep
their outbound SSRCs and offsets `0x0100`, `0x0200`, and `0x0300` respectively.

The harness uses str0m's STUN codec to send the two checks separately and
verify the signed replies and mapped address. It hands the new socket to the
same str0m receiver after nomination and checks exact authenticated RTP and
socket-level headers. The shard must record one new nomination and zero
additional DTLS handshakes.

### Atomic peer configuration oracle

Room A has a publisher and subscriber, and Room B has a second publisher.
All three peers use different stable signaling keys and on-wire ICE ufrags.
The versioned endpoint provisions them against existing rooms.

| Operation | Expected REST result | Room A subscriber RTP |
|---|---|---|
| Publisher adds a second track that collides with Room B's SSRC | 400 | Original publication remains available |
| Subscriber first requests a cross-room source | 400, no peer admitted | No route |
| Subscriber applies revision 1 | 200 | Sequence 8100 |
| Revision 2 disables the existing section and adds a cross-room source | 400 | Sequence 8101 on the existing route |
| Repeat the original revision 1 and then submit a conflicting revision 1 | 200, then 409 | Existing route retained |
| Revision 2 tries to change the outbound SSRC of the surviving binding | 400 | Existing route retained |
| Revision 2 appends an inactive section, then is retried | 200 both times | Sequence 8102 with the same outbound SSRC |
| Submit superseded revision 1 | 409 | Existing route retained |
| Revision 3 marks the subscription inactive | 200 | No packet for input sequence 8103 |

The RTP oracle compares authenticated payloads and socket headers using the
configured outbound SSRC, a zero sequence offset, and timestamps of 3000 times
the input sequence. The shard also authenticates the final input after the
subscription is inactive. This case requires a companion exporting
`SfuServerApplyPeerConfigV1` and uses an explicit publisher SSRC.

### Negotiated RTP oracle

The Room A publisher sends bundled video and audio on MIDs `camera` and
`mic`, using two-byte MID ID 16. The shard learns both SSRCs from authenticated
RTP. A packet carrying the video MID with the wrong PT leaves the publication
unbound. A Room B peer sending the learned video SSRC under its own valid MID
is rejected. Both probes increment the shard's bad-RTP counter.

| Subscriber route | MID ID and value | Authenticated sequence and payload type |
|---|---|---|
| First subscriber, video | One-byte ID 7, `view` | 9000–9001 at PT 120, 9002–9003 at PT 122 |
| Second subscriber, video | Two-byte ID 15, `preview` | 9000–9003 at PT 121 |
| Second subscriber, audio | Two-byte ID 15, `speaker` | 300 at PT 111 |

Each route retains its assigned outbound SSRC. The test drops sequence 9001
at the first subscriber before applying the PT change. Sequence 9002 then
reveals the gap. The original and recovered SRTP datagrams for 9001 must be
byte-identical, including the original PT 120 and authentication tag. The test
also checks the complete authenticated payload bytes and that an outbound SSRC
already used by the SRTP session cannot be recycled for a new binding.

## Environmental prerequisites

| Requirement | Detail | Why |
|---|---|---|
| Server binary | Build with `./build_install_verify.sh <preset> --bypass-local` in the repository root. The runner builds the host when `--skip-build` is absent, but it never builds or installs corelib. | The binary links the corelib installed under `/usr/local`; a stale install means testing the wrong engine. |
| corelib | The version installed must match the checkout: `ldd build/<preset>/src/ufsrvsfu \| grep ufsrvcorelib`, and `grep -E '_(DIR)' build/<preset>/CMakeCache.txt` must resolve under `/usr/local`. | A cached `*_DIR` from a scratch prefix silently shadows the install. |
| Rust | A current stable toolchain: `cargo` and `rustc` in `PATH`, or in `~/.cargo/bin` (the runner adds it). Tested with `cargo 1.100.0` / `rustc 1.100.0`; the crate is edition 2021 and str0m 0.26 needs a recent compiler. | The harness is a Rust crate. |
| C toolchain | `cc` plus `cmake` where the backend's build requires it, because str0m's default crypto backend (`aws-lc-rs`) compiles C. Without them, the alternative is `str0m` with the `rust-crypto` feature — a different dependency graph from the committed `Cargo.lock`. | The default backend is not pure Rust. |
| Network | `static.crates.io` reachable on the first `cargo test`: the graph is fetched and compiled once (~30 s here once the registry is warm). `Cargo.lock` pins it afterwards, and the runner itself needs no network. | Dependency resolution is not vendored. |
| Shell tools | `openssl` (generates the console certificate and queries the TLS console), `timeout` (bounds console reads in the test), `curl` (waits for REST), `python3` (picks ports, patches config, formats counters). | Used by the runner and the cross-room test. |
| Host facilities | Loopback TCP and UDP, since REST, console and the shard all bind `127.0.0.1` on ports the runner allocates; and a writable `$TMPDIR` for the scratch config, logs and console certificate. No root is required. | Nothing here may touch the repository or require privilege. |
| Ports | Allocated per run by binding ephemeral sockets, so an existing local server does not collide; `--rest-port`, `--console-port`, `--base-port` override them when a fixed port is needed. | Parallel or repeated runs. |

Quick preflight:

```sh
command -v cargo || export PATH="$HOME/.cargo/bin:$PATH"
cargo --version && rustc --version
[ -x build/release/src/ufsrvsfu ] || ./build_install_verify.sh release --bypass-local
ldd build/release/src/ufsrvsfu | grep ufsrvcorelib      # the installed engine it will test
```

## What it does not cover

No SDP, so no `a=rtpmap`/`extmap`/`rtcp-rsize` negotiation; synthetic RTP
payloads rather than real codecs; one shard on loopback; one dropped packet and
no reordering or sustained loss; simulcast, RTX, and SDP renegotiation
are out of scope. The ICE restart tests cover credential issuance and
nomination-gated socket migration on an existing DTLS-SRTP association.
`nack_misses` in the counters is expected to be
non-zero: str0m NACKs sequences the shard never retained (packets from before a
subscription existed), and the engine counts every miss rather than hiding it.

## Seeded 100-user load case

```sh
tests/integration/str0m/run.sh release --load --shards 4
SFU_LOAD_SEED=20261127 tests/integration/str0m/run.sh release --skip-build --load --shards 3
```

`--load` runs the load case by itself against a fresh SFU. It defaults to four
shards and accepts 2–25. The fixture assigns rooms round-robin across every
shard through the REST shard-control endpoints. The seed defaults to 42 and
determines room membership, additional publishers, and optional subscriptions.
Every room has a pair publishing and subscribing to each other plus a third
participant receiving both feeds. Publishers send labeled video RTP over real
ICE/DTLS-SRTP associations. This case exercises the shard control API.

The four traffic windows cover initial routes, a late join in each room
bringing the active population to 100, a publisher departure from each room,
and those publishers rejoining with new transport and SSRC identities. Routes
unaffected by churn stay installed. For every recipient, the test checks the
exact authenticated RTP payloads and wire headers, including the rewritten SSRC,
sequence number, and timestamp. A delivery outside the expected subscriptions
fails the test, including delivery across rooms or to a peer with no routes.

Shard snapshots must match the expected room and peer counts and exact RTP
ingress and fan-out deltas in every window. Each shard must carry media in each
window. The test checks for new SRTP failures and send drops, then verifies that
peer, room, and SSRC counts return to baseline and that every completed transport
association has been released.

[LOAD_BASELINE.txt](LOAD_BASELINE.txt) records the four-shard run's per-phase
oracles and teardown counts. Supply `--baseline FILE` for a complete runner
report. The regular str0m suite skips the load case.

## Run the load case against Docker

Run from the Docker host with access to the container bridge network:

```sh
tests/integration/str0m/run-docker.sh --probe
tests/integration/str0m/run-docker.sh
```

The wrapper targets the existing `ufsrvsfu` container. It discovers the host
mapping for container REST port `8080`, verifies HTTPS using the repository's
test certificate, and enumerates active shards. Console and UDP default to
the container's bridge IPv4 address. UDP ports come from the shard transport
documents. The wrapper starts no SFU process and changes no container settings.

Use `--container`, `--rest-port`, `--rest-url`, `--ca-file`, `--console`,
or `--udp-address` to override discovery. If using a published UDP address,
publish each shard on the same port it advertises. The REST certificate
must match the hostname in the REST URL. `--probe` reads transport and
console state without admitting peers. The load case requires an idle
test container with 2–25 configured shards because it asserts exact
per-shard counter deltas. `SFU_LOAD_SEED` selects the workload.

The Rust client uses `SFU_REST_HTTPS` and `SFU_REST_CA` for this HTTPS
target. The local fixture continues to use `SFU_REST` with plain HTTP.
