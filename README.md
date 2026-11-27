# ufsrvsfu

The selective forwarding unit for the ufsrv platform: a WebRTC media server that
terminates ICE, DTLS-SRTP and RTP/RTCP on per-room shards and forwards media
between publishers and subscribers.

It is the application side of the SFU introduced in `ufsrvcorelib` 2.0.0 — the
library owns the shard model, the transports and the codecs; this repository owns
the host, the control plane and the deployment.

## What it provides

- **REST control plane** — `/v1/sfu/*` endpoints for peer registration, typed peer
  configuration, subscriptions, shard configuration revisions and ICE restart,
  with an auth factory and optional direct HTTPS.
- **Signalling plane** - /v1/sfu/signalling
- **Shards** — one protocol slot per shard, onboarded from the host and exposed on
  the command console, with configurable room capacity, ICE consent window, peer
  idle timeout and RTCP cadence.
- **Events** — an event catalogue whose flags resolve into one transport mode per
  server, carried in `SfuServerSpec.events`.

## Requirements

- CMake 3.25 or newer
- `ufsrvcorelib` (SFU support) and `uflib`
- OpenSSL, and the system `libsrtp`/DTLS dependencies the core library probes at
  configure time

## Build

```bash
cmake --preset debug && cmake --build --preset debug
```

## Licence

No licence file is present in this repository yet.
