# Two-person SFU conference

Two people open separate invitations in their browsers and use their real cameras and microphones. Each browser has a send-only publisher connection and a receive-only subscriber connection to the same SFU conference. Both participants see their own muted preview and hear and see the other person.

## Run on the local host

Requirements are Python 3, a running SFU with HTTPS signaling and the temporary grant endpoint enabled, and two browsers with access to cameras and microphones.

```sh
python3 tests/integration/human_conference/server.py
```

The harness verifies SFU HTTPS at `https://localhost:8080` against the repository's test certificate. Use `--sfu-host`, `--sfu-port`, and `--sfu-ca` for a different listener. The hostname must match its certificate.

1. Open the printed **Alice** and **Bob** links in separate browser windows. Use headphones if both people are in the same room.
2. Click **Join with camera and microphone** on both pages and allow browser access. If audio autoplay is blocked, click **Play remote media**.
3. Confirm both pages show sending and receiving as connected. Speak on each side and check that the other side hears and sees you. Use **Mute microphone** and **Turn camera off** to check each direction.
4. Click **Leave** on each page. The page stops camera and microphone capture and releases both SFU sessions. Stop the harness with **Ctrl+C**.

The harness mints one five-minute grant for its test conference. The two invitation links identify the seats inside the harness. Start a fresh harness for a new grant. Leave before expiry to verify acknowledged release.

### Browser outside WSL or on another machine

When Docker is inside WSL and the SFU advertises a Docker bridge address, point the answers at a browser-reachable host address and the published SFU UDP port:

```sh
wsl_ip=$(ip -4 -o addr show dev eth0 | awk '{split($4,a,"/"); print a[1]; exit}')
python3 tests/integration/human_conference/server.py --media-address "$wsl_ip" --media-port 40000
```

Both browsers must be able to reach the address used in the answer. A browser on a different machine also needs trusted HTTPS for camera and microphone access. Serve the conference page using a certificate for its browser-facing hostname and share one printed link with each participant:

```sh
python3 tests/integration/human_conference/server.py \
  --bind 0.0.0.0 --port 8767 --origin https://sfu-test.example:8767 \
  --web-cert /path/to/chain.pem --web-key /path/to/key.pem \
  --media-address 192.0.2.10 --media-port 40000
```

Replace the example hostname and media address with values reachable by both participants. The page server forwards signaling over verified HTTPS. Media travels directly between each browser and the SFU.

## Components

- `server.py` hosts the conference page and manages the two invitations, the test grant, and publication ownership.
- `index.html` provides the previews, media controls, and status.
- `call.js` captures camera and microphone media, negotiates the publisher and subscriber connections, and releases them on leave.

## Verification baseline

On 27 November 2026, two Chromium instances using simulated cameras and microphones completed the call against the running SFU. Both sent and received audio and video, decoded remote video frames, and received acknowledgment when releasing their sessions.

To repeat the automated check, set `CHROME` to the headless shell and run:

```sh
tests/integration/human_conference/smoke.sh --port 8767
```

The smoke runner accepts the same arguments as `server.py`. It reports each
seat's time from clicking Join to bidirectional media and from clicking Leave
to acknowledged release.
