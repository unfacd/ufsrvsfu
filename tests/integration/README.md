# tests/integration — local SFU flow

Two C tools and one runner that drive a locally started `ufsrvsfu` and report
what it does with the traffic:

| Path | Purpose |
|---|---|
| `test_client.c` | one peer: STUN → DTLS → DTLS-SRTP → RTP |
| `run_local_flow.sh` | starts the server on the build tree, runs the subscriber then the publisher, prints all three logs |
| `CMakeLists.txt` | builds `sfu_test_client`; skipped with a STATUS line when libsrtp v3 is absent |

## Build

The probe is part of the normal build (`UFSRV_BUILD_SFU_TEST_CLIENT`, default
ON) and lands at `build/<preset>/tests/integration/sfu_test_client`. It needs
OpenSSL and the libsrtp v3 API (`<srtp3/srtp.h>`, `libsrtp3`).

```bash
build_install_verify.sh dev            # builds the server and the probe
```

## Run

```bash
tests/integration/run_local_flow.sh release 40000 10
```

Arguments are preset, first router port and packet count. The runner starts the
server itself, has the probe provision its peer through the TLS command console
(`PUT /server/peer/<shard>/<ufrag>/<pwd>/<sha256-hex>`), then runs STUN, DTLS and
DTLS-SRTP and checks that every encrypted RTP packet is echoed back and decrypts
with the server-write keys. Logs land in `$SFU_FLOW_LOG_DIR` (default: a fresh
`mktemp -d`); exit 0 means echoed == requested.

The console is the provisioning seam until signalling exists: set
`SFU_FLOW_CONSOLE` to override the endpoint parsed from the config, or
`SFU_FLOW_CONFIG_DIR` to run against a different configuration tree (the engine
fixture under `build/engine-etc` is the natural choice).

The same run by hand, two terminals. The config root must hold both the
schemas (`etc/lua`) and the config; `engine_fixture.sh` writes exactly that:

```bash
tests/integration/engine_fixture.sh release
build/release/src/ufsrvsfu -C build/engine-etc -c ufsrvsfu.config-1.lua -m terminal -i 1
build/release/tests/integration/sfu_test_client --recv --verbose
build/release/tests/integration/sfu_test_client --send --verbose
```

The server resolves its configuration file under `<config dir>/etc`, so `-c`
takes the bare name (`ufsrvsfu.config-1.lua`), not a path. The build tree stages
only `etc/lua`; the sample config lives in the repository at `etc/`.

## What the probe checks

1. **STUN** — binding request with USERNAME `<sfu-ufrag>:<local-ufrag>`,
   PRIORITY, USE-CANDIDATE, ICE-CONTROLLING, MESSAGE-INTEGRITY (HMAC-SHA1) and
   FINGERPRINT (CRC-32). The response must carry the request's transaction id;
   an error response is decoded and printed.
2. **DTLS** — DTLS 1.2 client handshake with an ephemeral self-signed
   certificate, `use_srtp` offering `SRTP_AES128_CM_SHA1_80`. A completed
   handshake without a negotiated SRTP profile fails the stage.
3. **DTLS-SRTP** — the 60 exported octets split as RFC 5764 §4.2 requires:
   `client key | server key | client salt | server salt`. The publisher keys the
   client-write half, the subscriber keys the server-write half.
4. **RTP** — 20 ms-paced Opus packets with an RFC 8285 one-byte audio-level
   extension. The publisher protects, the subscriber unprotects and prints the
   SSRC, sequence and timestamp it recovered.

Every datagram in both directions is counted and classified as
STUN/DTLS/RTP/RTCP/OTHER; `--verbose` dumps the first 32 bytes of each one, and
the final `summary:` line gives the per-direction totals. That is the packet
trap: it is taken from the peer's own socket, so it shows exactly what the
server sent back.

`--selftest` runs stage 1 construction/verification, a complete in-process
DTLS handshake and an SRTP protect/unprotect/tamper round-trip, without a
socket. Use it to separate a broken client from a server that answers nothing.

## Exit codes

| Code | Meaning |
|---|---|
| 0 | success |
| 1 | bad command line |
| 2 | a protocol stage failed |
| 3 | no datagram received in the collection window |

## Engine differential mode (`sfu_harness.py --scenarios engine`)

The raw mode proves only that the client's socket sent. The engine mode drives
the ingest path and then reads the shard's own counters from the command
console, so each check is an exact delta plus the invariants the engine claims:

| Exercise | Assertion |
|---|---|
| quiet shard | no datagrams read, no batch fetched (the poll loop does not spin) |
| RFC 7983 demux, class boundaries | one delta per class; `rx_stun+rx_dtls+rx_rtp+rx_rtcp+rx_other == rx_datagrams` (an 8-byte RTCP RR is RTCP, PT 63 is RTP, PT 64 is RTCP) |
| truncation | 1501/60000/65507-byte datagrams counted, `drops_truncated` exactly 3 |
| batch and slab | batch depth respected, slab high-water reaches `recv_batch`, every packet returns to the pool |
| admission bounds | free slots admitted exactly, surplus dropped, `peer_count == flow_size == capacity` |
| idle expiry | every idle peer expires; the survivor behind a freed slot still resolves and is **not** re-admitted |
| shard isolation | a burst on one shard never moves the other shard's `rx_datagrams` |
| process identity | the described `pid` is the server the harness launched; SIGTERM exits 0 |

Materialise the fixture once (small deterministic geometry plus a self-signed
console certificate, all under `build/engine-etc`):

```bash
tests/integration/engine_fixture.sh release
```

Then run it; `--launch` waits for the console and stops the server at the end:

```bash
python3 sfu_harness.py --scenarios engine --console tls://127.0.1.1:19701 \
  --launch "build/release/src/ufsrvsfu -c ufsrvsfu.config-1.lua -C build/engine-etc -m terminal -i 1"
```

`--engine-shard N` selects the shard under test, `--raw-target HOST:PORT`
overrides the port the probe sends to, and `--report`/`--junit` write the usual
artefacts. The scenario takes about twenty seconds because one step waits out a
real idle timeout.

### IPv6 / dual-stack

`engine_fixture.sh` also emits `build/engine-etc/etc/ufsrvsfu-v6.lua`, which binds
`::` with `IPV6_V6ONLY=0` (ports 42001/42002, console 19702). Run the same suite
with `--engine-v6`; it additionally checks that the socket is `AF_INET6`, that one
v6 binding admits exactly one peer, and that a repeat binding resolves in the v6
table without re-admission. The IPv4 steps in the same run exercise the
v4-mapped path on the dual-stack socket, which must key into the IPv4 table.

```bash
python3 sfu_harness.py --scenarios engine --console tls://127.0.1.1:19702 --engine-v6 \
  --launch "build/release/src/ufsrvsfu -c ufsrvsfu-v6.lua -C build/engine-etc -m terminal -i 1"
```
