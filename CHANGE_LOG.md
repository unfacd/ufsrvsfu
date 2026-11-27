# Change Log — ufsrvsfu

## Release-261127 — 0.2.0
`710061c` → `af7772f` · 2026-11-21 → 2026-11-27

### New
- **REST control plane** — `/v1/sfu/*` endpoints for peer registration, typed peer configuration, subscriptions, shard revision application and ICE restart.
- **Shards and console** — shards onboarded from the host and exposed on the command console.
- **Signalling** — the WebRTC signalling workflow served from C REST, with an independent `str0m` client, a loopback signalling shim and multi-shard load coverage as the reference tests
- **Events** — an event publish back framework (webhooks, unix_sockets, tcp_stream)

### Fixes


### Deprecated
- (none)

### Removed
