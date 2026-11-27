# Headless Chromium signaling baseline

The first two runs below record the retired signaling prototype. The C
server runs are the current regression baseline.

Captured on 2026-11-25 from a successful run of `run.sh` using Chrome
Headless Shell 158.0.8127.88 on Linux x86-64, Node.js v24.18.0, and the
`ufsrvsfu` release build 0.1.0.46 with system `ufsrvcorelib` 2.0.0.30.
The runner exited with status 0.

## Observed output

The browser result and subsequent shard counter query are two JSON records.

```text
{
  "status": "PASS",
  "publisherVideo": {
    "mid": "1",
    "pt": 96
  },
  "subscriberVideo": {
    "mid": "0",
    "pt": 125,
    "ssrc": 3294937314
  },
  "subscriberAudio": {
    "mid": "1",
    "originalSsrc": 2503688786,
    "resumedSsrc": 225411350
  },
  "revisions": [
    1,
    2,
    3,
    4
  ],
  "rejectedRevisionKeptMedia": true,
  "iceRestartKeptMedia": true
}
{"ice_nominated": 3, "dtls_handshakes_completed": 2}
```

## Comparison

| Check | Baseline |
|---|---|
| Bundled video decode and audio RTP | Both observed on the same subscriber PeerConnection |
| VP8 mapping | Publisher MID `1`, PT 96. Subscriber MID `0`, PT 125 in this Chrome build |
| Revision flow | 1 initial, 2 audio inactive, 3 audio restored, 4 ICE restart |
| Retry and rejection | Identical revision 1 retry returns identical SDP. A rejected revision 2 leaves video advancing, and the corrected revision 2 succeeds |
| SSRC continuity | The video SSRC survives the accepted revisions and restart. Restored audio gets a different SSRC |
| Transport counters | Exactly 3 ICE nominations and 2 completed DTLS handshakes |

Compare exact state transitions, revision numbers, and counters. The
numeric SSRC values are per-run allocations. Across Chromium versions,
the native publisher PT may change. The probe requires the subscriber's
negotiated PT and MID to differ from the publisher's.

## Authenticated HTTPS baseline

Captured on 2026-11-26 using Chrome Headless Shell 156.0.8078.47, Node.js
v24.18.0, nginx 1.24.0, the release build 0.1.0.48, and system corelib
2.0.0.30 with the negotiated configuration and peer lifecycle changes.
`SIGNAL_PUBLIC_TEST=1` exited 0.

| Check | Observed |
|---|---|
| Private route isolation | Every private provisioning route returned 404 at the public origin for GET and POST |
| Cross-origin preflight | Configured app origin returned 204. Foreign origin returned 403 |
| Grant and ownership enforcement | Requests with a missing, tampered, expired, wrong-issuer, or wrong-audience grant were rejected. Wrong conference, wrong owner and missing scope were rejected, including on an accepted offer retry |
| Cross-conference subscription | Another conference could neither discover nor subscribe to the publisher's actual publication ID |
| Publication lifecycle | Explicit release returned 204 on retry and removed discovery entries. A separate idle peer expired and its publication disappeared |
| Revision/media | Revisions 1–4 succeeded. Conflicting and invalid revisions preserved live video. Audio resumed on a fresh SSRC |
| Video mapping | Publisher MID `1` and PT 96. Subscriber MID `0`, PT 125, SSRC 2402865675 across the restart |
| Audio mapping | Subscriber MID `1`, initial SSRC 3903765909, resumed SSRC 1844188834 |
| Transport counters | Exactly 3 ICE nominations and 2 completed DTLS handshakes |

SSRCs are allocated per run. This baseline records the local HTTPS test with
a test issuer. Native Android interoperability and staged HTTPS deployment
have separate acceptance criteria.

## C publisher offer baseline

Chrome Headless Shell 156.0.8078.47 exercised the C REST listener directly
over loopback HTTP on 2026-11-26. The release builds were ufsrvsfu 0.1.0.48
and ufsrvcorelib 2.0.0.31.

The answer preserved BUNDLE MIDs `0` and `1` and VP8 PT 96. The browser
observed 17 audio and 6 video packets sent when it sampled WebRTC stats.
The shard recorded 27 RTP packets, two learned SSRCs, one admission, one
ICE nomination, one DTLS handshake, and zero SRTP unprotect failures.
Packet counts vary with timing. Concurrent identical offers returned the
same answer, and a conflicting offer at revision 1 returned HTTP 409.

## C subscriber offer baseline

Chrome Headless Shell 156.0.8078.47 exercised the C REST listener over
loopback HTTP on 2026-11-26. The release builds were ufsrvsfu 0.1.0.49 and
ufsrvcorelib 2.0.0.32.

Alice's video used MID `1` and PT 96. Bob's video used MID `0` and PT 125.
At the successful playback check Bob had received seven audio packets and
decoded one video frame. The shard recorded two admissions, two ICE
nominations, two DTLS handshakes, two learned publisher SSRCs, 53 inbound
RTP packets, 10 forwarded packets, and zero SRTP unprotect failures.
Packet and frame counts vary with timing.

## C session teardown baseline

The C subscriber probe closed both connected sessions over loopback HTTP.
The owner received a bodyless 204 after release and on an identical retry.
Missing grants received 401 and a different subject or conference received
404. Alice's publication disappeared from discovery after release.

The shard recorded two initial admissions and zero remaining peers, rooms,
and publisher SSRCs after both closes. The run recorded 89 inbound RTP
packets, 19 forwarded packets, and zero SRTP unprotect failures.

## C renegotiation and ICE restart baseline

On 2026-11-26, Chrome Headless Shell 156.0.8078.47 completed revisions 1–4
through the C REST server over loopback HTTP. The probe rejected an unknown
publication and a partial ICE credential change, removed and restored
audio with a fresh outbound SSRC, and retained the video SSRC through
renegotiation and restart. The restarted ICE generation was nominated.
Identical retries returned identical answers and a stale revision returned
409. Both peers were released with 204.

The shard recorded two admissions, three nominations, two DTLS handshakes,
176 inbound RTP packets, 73 forwarded packets, zero SRTP unprotect failures,
and zero remaining peers, rooms, or publisher SSRCs. Media counters vary
with timing.
