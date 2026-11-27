# Human-browser SFU test

A headless Chromium publisher sends a moving test pattern from a 960×540 canvas with a UTC clock and frame counter, plus a quiet 440 Hz tone. A person joins the same test conference in a regular browser. Both peers negotiate through the running SFU and send or receive WebRTC media over UDP.

## Run

Requirements are Python 3, a Chromium headless shell, and a running SFU with the HTTPS REST listener, signaling, and the test grant endpoint enabled. The SFU's UDP media port must be reachable by both browsers.

From the repository root:

```sh
export CHROME=/path/to/chrome-headless-shell
python3 tests/integration/human_browser/server.py
```

The harness connects to `https://localhost:8080` and verifies the certificate using `etc/deploy/ssl/ufsrvsfu_rest_certificate.pem`. Set `--sfu-host`, `--sfu-port`, and `--ca-file` for a different listener or certificate. The SFU hostname must match its certificate. Use `--viewer-port` if port `8765` is in use. Run `server.py --help` for all options.

Open [the viewer](http://127.0.0.1:8765/) and click **Join**. The viewer runs on loopback HTTP and proxies signaling to the SFU over verified HTTPS. The browser's media connection goes directly to the SFU. To check publisher readiness, open [publisher status](http://127.0.0.1:8765/publisher-status) and look for `state: connected` and increasing packet counters.

### Windows browser with Docker inside WSL

If the browser can reach the viewer page but ICE fails, check the address in the SFU answer. A Docker bridge address may be reachable from Chromium inside WSL and unreachable from a Windows browser. Use the WSL IPv4 address and Docker's published UDP port for the subscriber's copy of the answer. This setting applies only inside this harness.

For a WSL distribution with an `eth0` address and UDP port `40000` published:

```sh
wsl_ip=$(ip -4 -o addr show dev eth0 | awk '{split($4,a,"/"); print a[1]; exit}')
python3 tests/integration/human_browser/server.py --media-address "$wsl_ip" --media-port 40000
```

Use the published host port if it differs from the container port. The publisher keeps the original SFU ICE candidate.

## What to check

1. Click **Join**. The clock and frame counter should advance while the viewer shows a connected state and increasing receive counters.
2. Click **Unmute tone** to hear the test audio.
3. Click **Restart ICE**. The viewer should reach revision 2, reconnect, and continue rendering. The harness waits for the new ICE generation to finish gathering before submitting its offer.
4. Click **Leave** to release the subscriber. Stop the harness with **Ctrl+C** to stop Chromium and release any session still tracked by the harness.

The demo uses one grant minted by the SFU's test endpoint for both roles. It expires five minutes after launch, so restart the harness if you need more time to join or renegotiate. Stop it before expiration if you want it to release sessions through signaling.

## Automated smoke check

With the harness running, run the same viewer flow in a second headless Chromium instance. This also requires Node.js with built-in `fetch` and `WebSocket`.

```sh
node tests/integration/signaling/browser.mjs \
  http://127.0.0.1:8765/ tests/integration/human_browser/smoke.js
```

The probe checks inbound audio packets, decoded video frames, playback after revision 2, stable video SSRC, and acknowledged release. The JSON result includes the selected remote UDP address and port.

On 27 November 2026 the probe passed against SFU 0.1.0.50 with corelib 2.0.0.36. Chromium selected the WSL host's published UDP port 40000, decoded video at 640×360, kept the video SSRC through ICE restart, and released the subscriber.

## Components

- `server.py` serves the loopback UI, mints a test grant, proxies REST signaling, tracks sessions, and supervises headless Chromium.
- `page.html` provides the viewer controls and displays media and connection status.
- `demo.js` implements the test media publisher and the viewer's session, ICE restart, and teardown flows.
- `smoke.js` runs the viewer through playback, restart, and release using the shared Chromium driver in `../signaling/browser.mjs`.
