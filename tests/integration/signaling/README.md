# C SFU signaling integration tests

Build `ufsrvsfu` against the matching installed `ufsrvcorelib`, then run with
Node 22+, OpenSSL, Python with `cryptography`, and Chrome Headless Shell or compatible Chromium.

```sh
CHROME=/path/to/chrome-headless-shell tests/integration/signaling/run.sh
```

The runner starts the C REST server and TLS shard console on ephemeral local
ports. It configures a temporary Ed25519 issuer key and gives Alice and Bob
separate grants for one conference. Chromium creates WebRTC offers and applies the answers returned by the C API. Canvas and Web Audio supply
VP8 and Opus without a camera or microphone.

The probe covers publication discovery and cross-conference rejection,
subscriber MID and payload-type rewriting, revision retries, removal and
restoration of audio, ICE restart, and acknowledged teardown. It confirms
that video keeps its SSRC while audio is removed and during ICE restart.
The shard must record two admissions, three nominations, two DTLS
handshakes, and zero remaining peers, rooms, or publisher SSRCs after
teardown. See the [recorded baseline](BASELINE.md).

## Publisher-only probe

To exercise the temporary grant endpoint with the test configuration, run:

```sh
SIGNAL_C_PUBLISHER_TEST=1 CHROME=/path/to/chrome-headless-shell \
  tests/integration/signaling/run.sh
```

This probe obtains a grant, opens a publisher session, submits a gathered
Opus and VP8 offer, and verifies that the shard learns both SSRCs.

## Temporary conference grants

Send `POST /v1/sfu/signalling/grant` with an empty body. The endpoint reads
`grant_issuer`, `grant_audience`, `grant_origin_url`, and the Ed25519 PEM
from `ufsrvsfu.sfu_signalling`. Store the PEM as the encrypted
`jwt_grant_key` value. Startup loads the instance credential used to
decrypt the PEM, and the verifier derives the corresponding public key.

The response contains `conferenceId`, `sfuUrl`, and `grant`. Send the grant
as `Authorization: Bearer <grant>` on each signaling request. It expires
after five minutes.
