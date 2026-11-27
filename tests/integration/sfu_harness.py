#!/usr/bin/env python3
"""
sfu_harness.py - end-to-end WebRTC test harness for an SFU.

Spins up many real WebRTC participants (aiortc) that join rooms through your
signaling channel, publish synthetic audio/video/data, subscribe to everyone
else, and then *verify the media content that actually arrives*:

  * every participant publishes a unique audio tone (FFT-detected on receive)
    and a unique video colour (classified on receive), so the harness knows
    exactly WHO each received stream came from - no dependence on SDP/msid
    conventions.
  * room isolation, late join, leave, mute, abrupt disconnect/rejoin, churn,
    negative/garbage signaling and load scenarios.

Signaling model (default, easy to change - see PROTOCOL below / Signaling class):
  JSON text frames over one WebSocket per participant, two PeerConnections per
  participant (publisher: client offers; subscriber: server offers).

    C->S {"type":"join","room":R,"peer_id":P}
    S->C {"type":"joined","peers":[{"peer_id":..}, ...]}
    C->S {"type":"publisher_offer","sdp":...}   S->C {"type":"publisher_answer","sdp":...}
    S->C {"type":"subscriber_offer","sdp":...}  C->S {"type":"subscriber_answer","sdp":...}
    either {"type":"candidate","target":"publisher|subscriber","candidate":{...}}
    S->C {"type":"peer_joined","peer_id":..}  {"type":"peer_left","peer_id":..}
    C->S {"type":"mute","kind":"audio","muted":true}   C->S {"type":"leave"}
    S->C {"type":"error","message":..}

Adapting to your server: override message names with --protocol-file (JSON
mapping of the keys in DEFAULT_PROTO), or subclass Signaling.encode/decode and
Participant._send_* methods for different payload shapes.

Notes
  * aiortc gathers ICE candidates up-front (no trickle out); inbound trickled
    candidates from the server are supported.
  * aiortc has no simulcast/SVC, ICE-restart offers or TWCC-driven BWE, so those
    can't be exercised from this client.
  * Everything runs in one Python process; use --no-video for big load runs.

Raw UDP mode (--raw-packets): hand-built RTP (real Opus payloads), malformed datagrams and bursts are sent
  straight to a UDP socket - no ICE/DTLS/SRTP. Use it against a plain-RTP ingest port, or run the harness
  against itself with --raw-listen for a loopback self-test.

Usage
  pip install aiortc websockets numpy
  python sfu_harness.py --url ws://localhost:8080/ws -n 3 --rooms 2
  python sfu_harness.py --url ws://host/ws?room={room}&peer={peer} --scenarios basic,leave
"""
from __future__ import annotations

import argparse
import asyncio
import collections
import fractions
import json
import logging
import math
import os
import shlex
import socket
import ssl
import struct
import subprocess
import sys
import time
import uuid
import xml.etree.ElementTree as ET
from dataclasses import dataclass, field

WEBRTC_IMPORT_ERROR = None
try:  # The engine and raw scenarios need only the standard library.
    import numpy as np
    import websockets
    from aiortc import RTCConfiguration, RTCIceServer, RTCPeerConnection, RTCSessionDescription
    from aiortc.mediastreams import MediaStreamError, MediaStreamTrack, VideoStreamTrack
    from aiortc.sdp import candidate_from_sdp
    from av import AudioFrame, VideoFrame
except ImportError as _exc:  # pragma: no cover - exercised by bare environments
    WEBRTC_IMPORT_ERROR = _exc
    np = None
    websockets = None

    class _Unavailable:
        def __init__(self, *args, **kwargs):
            raise RuntimeError(f"WebRTC scenario needs aiortc/av/numpy: {WEBRTC_IMPORT_ERROR}")

    MediaStreamTrack = VideoStreamTrack = _Unavailable
    RTCConfiguration = RTCIceServer = RTCPeerConnection = RTCSessionDescription = _Unavailable
    AudioFrame = VideoFrame = candidate_from_sdp = _Unavailable
    MediaStreamError = Exception

log = logging.getLogger("sfu-harness")

# ----------------------------------------------------------------------------
# PROTOCOL: message "type" names. Override with --protocol-file.
# ----------------------------------------------------------------------------
DEFAULT_PROTO = {
    "join": "join",
    "joined": "joined",
    "leave": "leave",
    "pub_offer": "publisher_offer",
    "pub_answer": "publisher_answer",
    "sub_offer": "subscriber_offer",
    "sub_answer": "subscriber_answer",
    "candidate": "candidate",
    "peer_joined": "peer_joined",
    "peer_left": "peer_left",
    "mute": "mute",
    "error": "error",
    "ping": "ping",
    "pong": "pong",
}

PALETTE = [(220, 40, 40), (40, 200, 60), (50, 80, 230), (230, 220, 40),
           (40, 210, 220), (210, 50, 210), (240, 240, 240), (240, 130, 30)]
AUDIO_SR = 48000
FREQ_TOL = 15.0


# ----------------------------------------------------------------------------
# Reporting
# ----------------------------------------------------------------------------
@dataclass
class Check:
    scenario: str
    name: str
    ok: bool
    detail: str = ""


class Report:
    def __init__(self):
        self.checks: list[Check] = []
        self.metrics: dict[str, list[float]] = collections.defaultdict(list)
        self.durations: dict[str, float] = {}

    def add(self, scenario, name, ok, detail=""):
        self.checks.append(Check(scenario, name, bool(ok), detail))
        tag = "PASS" if ok else "FAIL"
        print(f"  [{tag}] {name}" + (f"  ({detail})" if detail and not ok else ""), flush=True)
        return ok

    def metric(self, name, value):
        self.metrics[name].append(float(value))

    @staticmethod
    def pct(vals, p):
        s = sorted(vals)
        return s[min(len(s) - 1, int(math.ceil(p / 100 * len(s))) - 1)]

    def summary(self) -> int:
        failed = [c for c in self.checks if not c.ok]
        print("\n" + "=" * 70)
        print(f"{len(self.checks) - len(failed)} passed, {len(failed)} failed, {len(self.checks)} checks")
        if self.metrics:
            print("\nMetrics (n / p50 / p95 / max):")
            for k, v in sorted(self.metrics.items()):
                print(f"  {k:32s} {len(v):4d}  {self.pct(v, 50):10.2f} {self.pct(v, 95):10.2f} {max(v):10.2f}")
        for c in failed:
            print(f"  FAILED {c.scenario} :: {c.name} :: {c.detail}")
        return 1 if failed else 0

    def write_json(self, path):
        data = {
            "checks": [c.__dict__ for c in self.checks],
            "metrics": {k: {"n": len(v), "p50": self.pct(v, 50), "p95": self.pct(v, 95), "max": max(v)}
                        for k, v in self.metrics.items()},
            "durations": self.durations,
        }
        with open(path, "w") as f:
            json.dump(data, f, indent=2)

    def write_junit(self, path):
        root = ET.Element("testsuites")
        for sc in dict.fromkeys(c.scenario for c in self.checks):
            cs = [c for c in self.checks if c.scenario == sc]
            ts = ET.SubElement(root, "testsuite", name=sc, tests=str(len(cs)),
                               failures=str(sum(not c.ok for c in cs)),
                               time=f"{self.durations.get(sc, 0):.2f}")
            for c in cs:
                tc = ET.SubElement(ts, "testcase", classname=sc, name=c.name)
                if not c.ok:
                    ET.SubElement(tc, "failure", message=c.detail or "failed")
        ET.ElementTree(root).write(path, encoding="utf-8", xml_declaration=True)


# ----------------------------------------------------------------------------
# Command console: the engine's own view of a shard. It is the oracle for the
# differential checks: stimulus first, then an exact counter delta.
# ----------------------------------------------------------------------------
class ConsoleError(RuntimeError):
    pass


class ConsoleClient:
    """Minimal GET client for the SFU command console (TLS unless the scheme says otherwise)."""

    def __init__(self, endpoint: str):
        scheme, _, rest = endpoint.partition("://")
        if not rest:
            scheme, rest = "tls", endpoint
        host, _, port = rest.rpartition(":")
        self.host = host or "127.0.0.1"
        self.port = int(port)
        self.tls = scheme in ("tls", "ssl", "https")

    def _connection(self):
        raw = socket.create_connection((self.host, self.port), timeout=10.0)
        if not self.tls:
            return raw
        context = ssl.create_default_context()
        context.check_hostname = False
        context.verify_mode = ssl.CERT_NONE
        return context.wrap_socket(raw, server_hostname=self.host)

    def _request(self, method: str, path: str):
        with self._connection() as sock:
            sock.settimeout(10.0)
            sock.sendall(f"{method} {path}\n".encode())
            data = b""
            while True:
                try:
                    chunk = sock.recv(65536)
                except socket.timeout:
                    break
                if not chunk:
                    break
                data += chunk
                if data.rstrip().endswith((b"}", b"]")):
                    break
        text = data.decode(errors="replace")
        starts = [index for index in (text.find("{"), text.find("[")) if index >= 0]
        if not starts:
            raise ConsoleError(f"console returned no JSON for {path}: {text[:160]!r}")
        try:
            return json.loads(text[min(starts):])
        except json.JSONDecodeError as exc:
            raise ConsoleError(f"console returned invalid JSON for {path}: {exc}")

    def get(self, path: str):
        return self._request("GET", path)

    def put(self, path: str):
        return self._request("PUT", path)

    def shard(self, index: int) -> dict:
        return self.get(f"/server/shard/{index}")

    def shards(self):
        return self.get("/server/shards")


class ServerProcess:
    """A server the harness launched itself, so a pass cannot come from a stale instance."""

    def __init__(self, command: str):
        self.argv = shlex.split(command)
        self.proc = subprocess.Popen(self.argv, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)

    def alive(self) -> bool:
        return self.proc.poll() is None

    def stop(self, timeout: float = 10.0) -> int:
        if self.proc.poll() is None:
            self.proc.terminate()
            try:
                self.proc.wait(timeout)
            except subprocess.TimeoutExpired:
                self.proc.kill()
                self.proc.wait(timeout)
        return self.proc.returncode


async def wait_for_console(cfg, server: ServerProcess | None, timeout: float = 20.0) -> bool:
    if not cfg.console:
        return False
    client = ConsoleClient(cfg.console)
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        if server and not server.alive():
            return False
        try:
            await asyncio.to_thread(client.shard, cfg.engine_shard)
            return True
        except Exception:
            await asyncio.sleep(0.2)
    return False


async def wait_for_udp(server: ServerProcess | None, target: str, timeout: float = 15.0) -> bool:
    """Wait until somebody else owns the UDP port: the server launched above.

    A second bind fails with EADDRINUSE even though the server set SO_REUSEPORT,
    because this probe does not, which makes it a cheap readiness test.
    """
    host, port = parse_hostport(target)
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        if server and not server.alive():
            return False
        probe = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        try:
            probe.bind((host, port))
        except OSError:
            return True
        finally:
            probe.close()
        await asyncio.sleep(0.1)
    return False


# ----------------------------------------------------------------------------
# Synthetic media
# ----------------------------------------------------------------------------
class ToneAudioTrack(MediaStreamTrack):
    """48 kHz stereo sine at a fixed frequency; paced in real time."""
    kind = "audio"

    def __init__(self, freq: float):
        super().__init__()
        self.freq, self.muted = freq, False
        self._n, self._t0 = 0, None
        self.samples = 960  # 20 ms

    async def recv(self):
        if self.readyState != "live":
            raise MediaStreamError
        if self._t0 is None:
            self._t0 = time.time()
        wait = self._t0 + self._n / AUDIO_SR - time.time()
        if wait > 0:
            await asyncio.sleep(wait)
        t = (np.arange(self.samples) + self._n) / AUDIO_SR
        mono = (np.sin(2 * np.pi * self.freq * t) * 0.3 * 32767).astype(np.int16)
        if self.muted:
            mono[:] = 0
        packed = np.repeat(mono[:, None], 2, axis=1).reshape(1, -1)
        frame = AudioFrame.from_ndarray(packed, format="s16", layout="stereo")
        frame.sample_rate = AUDIO_SR
        frame.pts = self._n
        frame.time_base = fractions.Fraction(1, AUDIO_SR)
        self._n += self.samples
        return frame


class ColorVideoTrack(VideoStreamTrack):
    """Solid colour frame (identity) with a moving black bar (so it isn't static)."""

    def __init__(self, color_idx: int, w=320, h=240):
        super().__init__()
        self.color, self.w, self.h, self._i = PALETTE[color_idx % len(PALETTE)], w, h, 0

    async def recv(self):
        pts, tb = await self.next_timestamp()
        img = np.empty((self.h, self.w, 3), np.uint8)
        img[:] = self.color
        x = (self._i * 6) % (self.w - 40)
        img[self.h // 2 - 20:self.h // 2 + 20, x:x + 40] = 0
        self._i += 1
        f = VideoFrame.from_ndarray(img, format="rgb24")
        f.pts, f.time_base = pts, tb
        return f


class Sink:
    """Consumes one received track and extracts identity/continuity info."""
    AUDIO_WIN = 24000  # samples (~0.5 s) per FFT window

    def __init__(self, owner: "Participant", track):
        self.owner, self.track, self.kind = owner, track, track.kind
        self.frames, self.t_first, self.t_last, self.max_gap = 0, None, None, 0.0
        self.ended, self.size = False, None
        self._buf, self._n = [], 0
        self.task = asyncio.create_task(self._run())

    async def _run(self):
        try:
            while True:
                f = await self.track.recv()
                now = time.monotonic()
                if self.t_first is None:
                    self.t_first = now
                    self.owner.on_first_frame(self)
                elif self.t_last:
                    self.max_gap = max(self.max_gap, now - self.t_last)
                self.t_last = now
                self.frames += 1
                (self._audio if self.kind == "audio" else self._video)(f, now)
        except (MediaStreamError, asyncio.CancelledError):
            pass
        except Exception:
            log.exception("sink error")
        finally:
            self.ended = True

    def _audio(self, f, now):
        arr = f.to_ndarray()
        ch = len(f.layout.channels)
        x = arr[0] if f.format.is_planar else arr.reshape(-1, ch)[:, 0]
        x = x.astype(np.float32)
        if x.dtype.kind == "i" or np.abs(x).max() > 2:
            x = x / 32768.0
        self._buf.append(x)
        self._n += len(x)
        if self._n < self.AUDIO_WIN:
            return
        x = np.concatenate(self._buf)
        self._buf, self._n = [], 0
        rms = float(np.sqrt(np.mean(x ** 2)))
        self.owner.last_rms = rms
        if rms < 0.02:
            return
        x = x - x.mean()
        spec = np.abs(np.fft.rfft(x * np.hanning(len(x))))
        freq = int(spec.argmax()) * f.sample_rate / len(x)
        self.owner.on_tone(freq, now)

    def _video(self, f, now):
        if self.frames % 5 != 1:
            return
        arr = f.to_ndarray(format="rgb24")
        h, w, _ = arr.shape
        self.size = (w, h)
        mean = arr[: h // 4].reshape(-1, 3).mean(0)
        idx = int(np.argmin([np.linalg.norm(mean - np.array(c)) for c in PALETTE]))
        self.owner.video_seen[idx] = now


# ----------------------------------------------------------------------------
# Signaling
# ----------------------------------------------------------------------------
class SignalingError(Exception):
    pass


class Signaling:
    def __init__(self, url: str, proto: dict, timeout: float):
        self.url, self.P, self.timeout = url, proto, timeout
        self.ws = None
        self.closed = asyncio.Event()
        self._inbox: list[dict] = []
        self._cv = asyncio.Condition()
        self._handlers: dict[str, callable] = {}
        self._tasks: set[asyncio.Task] = set()
        self.history: list[dict] = []
        self.handler_errors: list[str] = []
        self._reader = None

    # --- override these for a different wire format ---
    def encode(self, msg: dict):
        return json.dumps(msg)

    def decode(self, raw) -> dict:
        return json.loads(raw)
    # --------------------------------------------------

    async def connect(self):
        self.ws = await asyncio.wait_for(
            websockets.connect(self.url, max_size=None, open_timeout=self.timeout), self.timeout)
        self._reader = asyncio.create_task(self._read_loop())

    def on(self, mtype, handler):
        self._handlers[mtype] = handler

    async def send(self, mtype, **fields):
        await self.ws.send(self.encode({"type": mtype, **fields}))

    async def send_raw(self, data):
        await self.ws.send(data)

    async def _read_loop(self):
        try:
            async for raw in self.ws:
                try:
                    msg = self.decode(raw)
                    assert isinstance(msg, dict)
                except Exception:
                    log.debug("undecodable frame from server: %r", raw)
                    continue
                self.history.append(msg)
                h = self._handlers.get(msg.get("type"))
                if h:
                    t = asyncio.create_task(self._run_handler(h, msg))
                    self._tasks.add(t)
                    t.add_done_callback(self._tasks.discard)
                else:
                    async with self._cv:
                        self._inbox.append(msg)
                        self._cv.notify_all()
        except Exception as e:
            log.debug("signaling read loop ended: %r", e)
        finally:
            self.closed.set()
            async with self._cv:
                self._cv.notify_all()

    async def _run_handler(self, h, msg):
        try:
            await h(msg)
        except Exception as e:
            self.handler_errors.append(f"{msg.get('type')}: {e!r}")
            log.exception("handler error for %s", msg.get("type"))

    async def expect(self, mtype, timeout=None, pred=None):
        deadline = time.monotonic() + (timeout or self.timeout)
        async with self._cv:
            while True:
                for m in self._inbox:
                    if m.get("type") == mtype and (pred is None or pred(m)):
                        self._inbox.remove(m)
                        return m
                for m in self._inbox:
                    if m.get("type") == self.P["error"]:
                        self._inbox.remove(m)
                        raise SignalingError(f"server error while waiting for {mtype}: {m}")
                if self.closed.is_set():
                    raise SignalingError(f"signaling closed while waiting for {mtype}")
                remaining = deadline - time.monotonic()
                if remaining <= 0:
                    raise asyncio.TimeoutError(f"timeout waiting for '{mtype}'")
                try:
                    await asyncio.wait_for(self._cv.wait(), remaining)
                except asyncio.TimeoutError:
                    pass

    async def wait_any(self, timeout):
        """For negative tests: first of (inbound message | close | timeout)."""
        deadline = time.monotonic() + timeout
        async with self._cv:
            while True:
                if self._inbox:
                    return "msg", self._inbox.pop(0)
                if self.closed.is_set():
                    return "closed", None
                remaining = deadline - time.monotonic()
                if remaining <= 0:
                    return "timeout", None
                try:
                    await asyncio.wait_for(self._cv.wait(), remaining)
                except asyncio.TimeoutError:
                    pass

    def abort(self):
        try:
            self.ws.transport.abort()
        except Exception:
            pass

    async def close(self):
        try:
            if self.ws:
                await asyncio.wait_for(self.ws.close(), 2)
        except Exception:
            pass
        if self._reader:
            self._reader.cancel()
        for t in list(self._tasks):
            t.cancel()


# ----------------------------------------------------------------------------
# Participant
# ----------------------------------------------------------------------------
class Participant:
    def __init__(self, ctx: "Ctx", room: str, index: int):
        self.ctx, self.cfg, self.P = ctx, ctx.cfg, ctx.P
        self.room, self.index = room, index
        self.peer_id = f"{room}-p{index}-{uuid.uuid4().hex[:4]}"
        self.name = f"{self.peer_id}"
        self.freq = 300 + 40 * (index % 70)
        self.color_idx = index % len(PALETTE)
        self._reset()

    def _reset(self):
        self.sig: Signaling | None = None
        self.pub_pc = self.sub_pc = None
        self.audio = self.video = None
        self.dcs: list = []
        self.sinks: list[Sink] = []
        self.audio_heard: dict[str, float] = {}      # peer_id -> last seen (monotonic)
        self.video_seen: dict[int, float] = {}       # colour idx -> last seen
        self.last_rms = 0.0
        self.data_rx: list[dict] = []
        self.events: list[tuple[float, str, str]] = []
        self.joined_peers: set[str] = set()
        self.pending_cands = {"publisher": [], "subscriber": []}
        self.pc_ready = {"publisher": asyncio.Event(), "subscriber": asyncio.Event()}
        self.pc_states: dict[str, list[str]] = {"publisher": [], "subscriber": []}
        self._sub_lock = asyncio.Lock()
        self.t_join0 = None
        self.joined = False

    # ----- callbacks from sinks -----
    def on_first_frame(self, sink: Sink):
        if self.t_join0:
            self.ctx.report.metric(f"time_to_first_{sink.kind}_frame_ms", (sink.t_first - self.t_join0) * 1000)

    def on_tone(self, freq: float, now: float):
        pid = self.ctx.resolve_freq(freq)
        if pid:
            self.audio_heard[pid] = now

    # ----- helpers -----
    def _rtc_config(self):
        servers = [RTCIceServer(urls=u) for u in self.cfg.stun]
        return RTCConfiguration(iceServers=servers)

    def _url(self):
        return self.cfg.url.replace("{room}", self.room).replace("{peer}", self.peer_id)

    def _watch(self, pc, name):
        @pc.on("connectionstatechange")
        async def _():
            st = pc.connectionState
            self.pc_states[name].append(st)
            log.debug("%s %s pc -> %s", self.peer_id, name, st)
            if st == "connected":
                self.pc_ready[name].set()

        @pc.on("datachannel")
        def _dc(ch):
            self._wire_dc(ch)

    def _wire_dc(self, ch):
        self.dcs.append(ch)

        @ch.on("message")
        def _m(data):
            try:
                self.data_rx.append(json.loads(data))
            except Exception:
                self.data_rx.append({"raw": str(data)[:100]})

    async def _apply_candidates(self, target):
        pc = self.pub_pc if target == "publisher" else self.sub_pc
        if pc is None or pc.remoteDescription is None:
            return
        pend, self.pending_cands[target] = self.pending_cands[target], []
        for c in pend:
            try:
                await pc.addIceCandidate(c)
            except Exception as e:
                log.debug("addIceCandidate failed: %r", e)

    # ----- signaling handlers -----
    async def _on_sub_offer(self, msg):
        async with self._sub_lock:
            if self.sub_pc is None:
                self.sub_pc = RTCPeerConnection(self._rtc_config())
                self._watch(self.sub_pc, "subscriber")

                @self.sub_pc.on("track")
                def _t(track):
                    self.sinks.append(Sink(self, track))
            pc = self.sub_pc
            await pc.setRemoteDescription(RTCSessionDescription(sdp=msg["sdp"], type="offer"))
            await self._apply_candidates("subscriber")
            await pc.setLocalDescription(await pc.createAnswer())
            await self.sig.send(self.P["sub_answer"], sdp=pc.localDescription.sdp)

    async def _on_candidate(self, msg):
        target = msg.get("target", "subscriber")
        c = msg.get("candidate") or {}
        s = c.get("candidate") if isinstance(c, dict) else c
        if not s:
            return
        cand = candidate_from_sdp(s.split(":", 1)[1] if s.startswith("candidate:") else s)
        cand.sdpMid = c.get("sdpMid") if isinstance(c, dict) else None
        cand.sdpMLineIndex = c.get("sdpMLineIndex", 0) if isinstance(c, dict) else 0
        self.pending_cands[target].append(cand)
        await self._apply_candidates(target)

    async def _on_peer_joined(self, msg):
        self.events.append((time.monotonic(), "peer_joined", msg.get("peer_id", "?")))

    async def _on_peer_left(self, msg):
        self.events.append((time.monotonic(), "peer_left", msg.get("peer_id", "?")))

    # ----- lifecycle -----
    async def join(self):
        self.t_join0 = time.monotonic()
        self.sig = Signaling(self._url(), self.P, self.cfg.timeout)
        await self.sig.connect()
        self.sig.on(self.P["sub_offer"], self._on_sub_offer)
        self.sig.on(self.P["candidate"], self._on_candidate)
        self.sig.on(self.P["peer_joined"], self._on_peer_joined)
        self.sig.on(self.P["peer_left"], self._on_peer_left)
        fields = {"room": self.room, "peer_id": self.peer_id}
        if self.cfg.token:
            fields["token"] = self.cfg.token
        await self.sig.send(self.P["join"], **fields)
        msg = await self.sig.expect(self.P["joined"])
        self.joined = True
        for p in msg.get("peers", []) or []:
            self.joined_peers.add(p.get("peer_id") if isinstance(p, dict) else str(p))
        self.ctx.report.metric("join_ms", (time.monotonic() - self.t_join0) * 1000)

    async def publish(self):
        pc = self.pub_pc = RTCPeerConnection(self._rtc_config())
        self._watch(pc, "publisher")
        if not self.cfg.no_audio:
            self.audio = ToneAudioTrack(self.freq)
            pc.addTrack(self.audio)
        if not self.cfg.no_video:
            self.video = ColorVideoTrack(self.color_idx)
            pc.addTrack(self.video)
        if not self.cfg.no_data:
            self._wire_dc(pc.createDataChannel(self.cfg.dc_label))
        t0 = time.monotonic()
        await pc.setLocalDescription(await pc.createOffer())
        await self.sig.send(self.P["pub_offer"], sdp=pc.localDescription.sdp)
        ans = await self.sig.expect(self.P["pub_answer"])
        await pc.setRemoteDescription(RTCSessionDescription(sdp=ans["sdp"], type="answer"))
        await self._apply_candidates("publisher")
        await asyncio.wait_for(self.pc_ready["publisher"].wait(), self.cfg.timeout)
        self.ctx.report.metric("publisher_connect_ms", (time.monotonic() - t0) * 1000)

    async def wait_subscriber_connected(self, timeout=None):
        await asyncio.wait_for(self.pc_ready["subscriber"].wait(), timeout or self.cfg.timeout)

    async def send_data(self, n=5) -> bool:
        ch = next((c for c in self.dcs if c.readyState == "open"), None)
        if ch is None:
            return False
        for i in range(n):
            ch.send(json.dumps({"from": self.peer_id, "room": self.room, "seq": i, "ts": time.time()}))
            await asyncio.sleep(0.02)
        return True

    async def set_mute(self, muted: bool):
        if self.audio:
            self.audio.muted = muted
        if self.cfg.mute_signal:
            await self.sig.send(self.P["mute"], kind="audio", muted=muted)

    async def ping_rtt(self) -> float:
        t = time.monotonic()
        await self.sig.send(self.P["ping"], id=uuid.uuid4().hex)
        await self.sig.expect(self.P["pong"], timeout=5)
        return (time.monotonic() - t) * 1000

    async def stats(self) -> dict:
        out = {"out": {}, "in": {}, "rtt_ms": None}
        if self.pub_pc:
            for s in (await self.pub_pc.getStats()).values():
                if s.type == "outbound-rtp":
                    out["out"][s.kind] = {"packets": getattr(s, "packetsSent", 0), "bytes": getattr(s, "bytesSent", 0)}
                elif s.type == "remote-inbound-rtp":
                    rtt = getattr(s, "roundTripTime", None)
                    if rtt is not None:
                        out["rtt_ms"] = rtt * 1000
        if self.sub_pc:
            for s in (await self.sub_pc.getStats()).values():
                if s.type == "inbound-rtp":
                    d = out["in"].setdefault(s.kind, {"packets": 0, "lost": 0, "jitter": 0.0})
                    d["packets"] += getattr(s, "packetsReceived", 0)
                    d["lost"] += getattr(s, "packetsLost", 0)
                    # aiortc reports jitter in RTP clock ticks; convert to seconds
                    clock = 48000.0 if s.kind == "audio" else 90000.0
                    d["jitter"] = max(d["jitter"], (getattr(s, "jitter", 0) or 0) / clock)
        return out

    async def close(self, graceful=True):
        if self.sig and not self.sig.closed.is_set():
            if graceful and self.joined:
                try:
                    await self.sig.send(self.P["leave"])
                    await asyncio.sleep(0.1)
                except Exception:
                    pass
            if not graceful:
                self.sig.abort()
        for s in self.sinks:
            s.task.cancel()
        for pc in (self.pub_pc, self.sub_pc):
            if pc:
                try:
                    await asyncio.wait_for(pc.close(), 3)
                except Exception:
                    pass
        for t in (self.audio, self.video):
            if t:
                t.stop()
        if self.sig:
            await self.sig.close()
        self._reset()

    async def rejoin(self, graceful=False, delay=1.0):
        await self.close(graceful=graceful)
        await asyncio.sleep(delay)
        await self.join()
        await self.publish()

    # ----- queries -----
    def diag(self) -> str:
        sinks = [f"{s.kind}:{s.frames}f{'/ended' if s.ended else ''}{'/'+str(s.size) if s.size else ''}" for s in self.sinks]
        return f"sinks={sinks} colors_seen={sorted(self.video_seen)} tones_from={len(self.audio_heard)}"

    def heard(self, peer_id, within=None):
        t = self.audio_heard.get(peer_id)
        return t is not None and (within is None or time.monotonic() - t <= within)

    def saw_color(self, idx, within=None):
        t = self.video_seen.get(idx)
        return t is not None and (within is None or time.monotonic() - t <= within)

    def saw_event(self, kind, peer_id, since=0.0):
        return any(k == kind and p == peer_id and t >= since for t, k, p in self.events)


# ----------------------------------------------------------------------------
# Context + helpers
# ----------------------------------------------------------------------------
class Ctx:
    def __init__(self, cfg, proto):
        self.cfg, self.P, self.report = cfg, proto, Report()
        self.run_id = uuid.uuid4().hex[:6]
        self.all: list[Participant] = []
        self._n = 0
        self.by_freq: dict[int, Participant] = {}

    def room_name(self, tag):
        return f"{self.cfg.room_prefix}-{self.run_id}-{tag}"

    def new_participant(self, room) -> Participant:
        p = Participant(self, room, self._n)
        self._n += 1
        self.all.append(p)
        self.by_freq[p.freq] = p
        return p

    def resolve_freq(self, f):
        for kf, p in self.by_freq.items():
            if abs(kf - f) <= FREQ_TOL:
                return p.peer_id
        return None

    async def cleanup(self):
        await asyncio.gather(*(p.close() for p in self.all), return_exceptions=True)
        self.all.clear()
        self.by_freq.clear()


async def wait_until(pred, timeout, interval=0.1):
    end = time.monotonic() + timeout
    while time.monotonic() < end:
        if pred():
            return True
        await asyncio.sleep(interval)
    return pred()


async def spin_up(ctx: Ctx, room, n, publish=True):
    ps = [ctx.new_participant(room) for _ in range(n)]
    await asyncio.gather(*(p.join() for p in ps))
    if publish:
        await asyncio.gather(*(p.publish() for p in ps))
    return ps


async def verify_media(ctx: Ctx, sc, p: Participant, expected: list[Participant], timeout=None):
    timeout = timeout or ctx.cfg.timeout
    R, cfg = ctx.report, ctx.cfg
    if not cfg.no_audio:
        await wait_until(lambda: all(p.heard(q.peer_id) for q in expected), timeout)
        miss = [q.peer_id for q in expected if not p.heard(q.peer_id)]
        R.add(sc, f"{p.name}: receives audio from all {len(expected)} other publisher(s)", not miss, f"missing {miss}; {p.diag()}")
    if not cfg.no_video:
        await wait_until(lambda: all(p.saw_color(q.color_idx) for q in expected), timeout)
        miss = [q.peer_id for q in expected if not p.saw_color(q.color_idx)]
        R.add(sc, f"{p.name}: receives video from all {len(expected)} other publisher(s)", not miss,
              f"missing {miss} (colour idx {[q.color_idx for q in expected if not p.saw_color(q.color_idx)]}); {p.diag()}")


def check_no_foreign(ctx: Ctx, sc, p: Participant, allowed: list[Participant], label="room isolation"):
    ok_ids = {q.peer_id for q in allowed}
    bad = [k for k in p.audio_heard if k not in ok_ids]
    ctx.report.add(sc, f"{p.name}: {label} (no audio from outside/self)", not bad, f"unexpected audio from {bad}")
    if not ctx.cfg.no_video:
        ok_c = {q.color_idx for q in allowed}
        # colours repeat modulo palette; only flag if the colour can't belong to anyone allowed
        bad_c = [c for c in p.video_seen if c not in ok_c]
        ctx.report.add(sc, f"{p.name}: {label} (no video from outside/self)", not bad_c, f"unexpected colours {bad_c}")


async def check_stats(ctx: Ctx, sc, p: Participant, expect_in=True):
    s = await p.stats()
    R = ctx.report
    for kind, off in (("audio", ctx.cfg.no_audio), ("video", ctx.cfg.no_video)):
        if off:
            continue
        R.add(sc, f"{p.name}: publisher sends {kind} (outbound packets > 0)", s["out"].get(kind, {}).get("packets", 0) > 0,
              str(s["out"]))
        if expect_in:
            R.add(sc, f"{p.name}: subscriber receives {kind} (inbound packets > 0)", s["in"].get(kind, {}).get("packets", 0) > 0,
                  str(s["in"]))
            d = s["in"].get(kind)
            if d:
                R.metric(f"{kind}_jitter_ms", d["jitter"] * 1000)
                R.metric(f"{kind}_packets_lost", d["lost"])
    if s["rtt_ms"] is not None:
        R.metric("publisher_rtt_ms", s["rtt_ms"])


async def check_data(ctx: Ctx, sc, group: list[Participant], other_rooms: list[Participant] = ()):
    if ctx.cfg.no_data or not ctx.cfg.data_relay:
        return
    sent = await asyncio.gather(*(p.send_data(5) for p in group))
    ctx.report.add(sc, "data channels open on all publishers", all(sent), f"{sent}")
    for p in group:
        others = {q.peer_id for q in group if q is not p}
        await wait_until(lambda: others <= {m.get("from") for m in p.data_rx}, ctx.cfg.timeout)
        got = {m.get("from") for m in p.data_rx}
        ctx.report.add(sc, f"{p.name}: data from all {len(others)} peers relayed", others <= got, f"missing {others - got}")
        foreign = {m.get("from") for m in p.data_rx} - others
        ctx.report.add(sc, f"{p.name}: no data from outside group / self-echo", not foreign, f"{foreign}")


def check_peer_events(ctx: Ctx, sc, p: Participant, others: list[Participant]):
    if not ctx.cfg.peer_events:
        return
    seen = set(p.joined_peers) | {pid for _, k, pid in p.events if k == "peer_joined"}
    miss = {q.peer_id for q in others} - seen
    ctx.report.add(sc, f"{p.name}: learned about all peers via joined/peer_joined", not miss, f"missing {miss}")


async def hold_and_check_stability(ctx: Ctx, sc, group: list[Participant], seconds):
    if seconds <= 0:
        return
    await asyncio.sleep(seconds)
    for p in group:
        stalled = [(s.kind, round(time.monotonic() - s.t_last, 1)) for s in p.sinks
                   if not s.ended and s.t_last and time.monotonic() - s.t_last > 1.5]
        ctx.report.add(sc, f"{p.name}: no stalled receive tracks after {seconds:.0f}s", not stalled, str(stalled))
        gaps = [(s.kind, round(s.max_gap, 2)) for s in p.sinks if s.kind == "audio" and s.max_gap > 1.5]
        ctx.report.add(sc, f"{p.name}: no audio gap > 1.5s", not gaps, str(gaps))
        errs = p.sig.handler_errors if p.sig else []
        ctx.report.add(sc, f"{p.name}: no signaling handler errors", not errs, str(errs))


# ----------------------------------------------------------------------------
# Scenarios
# ----------------------------------------------------------------------------
async def sc_basic(ctx: Ctx):
    """One room, N participants: full-mesh media/data, stats, stability."""
    sc = "basic"
    ps = await spin_up(ctx, ctx.room_name("basic"), ctx.cfg.participants)
    ctx.report.add(sc, f"{len(ps)} participants joined and published", True)
    for p in ps:
        await verify_media(ctx, sc, p, [q for q in ps if q is not p])
        check_peer_events(ctx, sc, p, [q for q in ps if q is not p])
        check_no_foreign(ctx, sc, p, [q for q in ps if q is not p], "no self-echo")
    await check_data(ctx, sc, ps)
    await hold_and_check_stability(ctx, sc, ps, ctx.cfg.duration)
    for p in ps:
        await check_stats(ctx, sc, p, expect_in=len(ps) > 1)
    if ctx.cfg.ping:
        rtts = [await p.ping_rtt() for p in ps]
        ctx.report.add(sc, "signaling ping/pong works", True)
        for r in rtts:
            ctx.report.metric("signaling_rtt_ms", r)


async def sc_isolation(ctx: Ctx):
    """Several rooms concurrently: nothing may cross room boundaries."""
    sc = "isolation"
    rooms = max(2, ctx.cfg.rooms)
    groups = await asyncio.gather(*(spin_up(ctx, ctx.room_name(f"iso{i}"), ctx.cfg.participants) for i in range(rooms)))
    for g in groups:
        for p in g:
            others = [q for q in g if q is not p]
            await verify_media(ctx, sc, p, others)
    await asyncio.sleep(max(2.0, ctx.cfg.duration))   # give leaks time to show up
    for g in groups:
        for p in g:
            check_no_foreign(ctx, sc, p, [q for q in g if q is not p])
        await check_data(ctx, sc, g)
    # same peer_id in two different rooms must be legal (if server scopes ids per room)
    if ctx.cfg.same_peer_id_across_rooms:
        a, b = ctx.new_participant(ctx.room_name("dupA")), ctx.new_participant(ctx.room_name("dupB"))
        b.peer_id = a.peer_id
        try:
            await asyncio.gather(a.join(), b.join())
            ctx.report.add(sc, "same peer_id allowed in different rooms", True)
        except Exception as e:
            ctx.report.add(sc, "same peer_id allowed in different rooms", False, repr(e))


async def sc_late_join(ctx: Ctx):
    """Late joiner gets existing streams; existing peers get the late joiner's."""
    sc = "late_join"
    room = ctx.room_name("late")
    early = await spin_up(ctx, room, max(1, ctx.cfg.participants - 1))
    await asyncio.sleep(3)
    late = ctx.new_participant(room)
    await late.join()
    await late.publish()
    everyone = early + [late]
    for p in everyone:
        await verify_media(ctx, sc, p, [q for q in everyone if q is not p])
    # subscribe-only late joiner (no publish)
    viewer = ctx.new_participant(room)
    await viewer.join()
    await verify_media(ctx, sc, viewer, everyone)
    ctx.report.add(sc, "subscribe-only participant receives all", True)
    await asyncio.sleep(1)
    for p in everyone:
        ctx.report.add(sc, f"{p.name}: subscribe-only viewer not echoed back as publisher",
                       not p.heard(viewer.peer_id) and not p.saw_event("peer_left", viewer.peer_id), "")


async def sc_leave(ctx: Ctx):
    """Graceful leave: peers notified, tracks stop, room keeps working, rejoin works."""
    sc = "leave"
    room = ctx.room_name("leave")
    ps = await spin_up(ctx, room, max(3, ctx.cfg.participants))
    for p in ps:
        await verify_media(ctx, sc, p, [q for q in ps if q is not p])
    leaver, rest = ps[0], ps[1:]
    t = time.monotonic()
    await leaver.close(graceful=True)
    if ctx.cfg.peer_events:
        for p in rest:
            ok = await wait_until(lambda: p.saw_event("peer_left", leaver.peer_id, t), ctx.cfg.timeout)
            ctx.report.add(sc, f"{p.name}: gets peer_left for leaver", ok, str(p.events[-3:]))
    await asyncio.sleep(3)
    for p in rest:
        ctx.report.add(sc, f"{p.name}: leaver's audio stopped", not p.heard(leaver.peer_id, within=2.0), "")
        for q in rest:
            if q is not p and not ctx.cfg.no_audio:
                ctx.report.add(sc, f"{p.name}: still hears {q.name}", p.heard(q.peer_id, within=2.0), "")
    # newcomer after leave
    newbie = ctx.new_participant(room)
    await newbie.join()
    await newbie.publish()
    for p in rest + [newbie]:
        await verify_media(ctx, sc, p, [q for q in rest + [newbie] if q is not p])
    # everyone leaves; a fresh join into the now-empty room must work
    await asyncio.gather(*(p.close() for p in rest + [newbie]))
    await asyncio.sleep(1)
    again = ctx.new_participant(room)
    await again.join()
    ctx.report.add(sc, "can join room after it emptied", True)


async def sc_mute(ctx: Ctx):
    """Muting stops audible audio at subscribers; unmuting restores it."""
    sc = "mute"
    if ctx.cfg.no_audio:
        return
    ps = await spin_up(ctx, ctx.room_name("mute"), max(2, ctx.cfg.participants))
    for p in ps:
        await verify_media(ctx, sc, p, [q for q in ps if q is not p])
    m, rest = ps[0], ps[1:]
    await m.set_mute(True)
    await asyncio.sleep(3)
    for p in rest:
        ctx.report.add(sc, f"{p.name}: muted peer no longer audible", not p.heard(m.peer_id, within=1.5), "")
        ctx.report.add(sc, f"{p.name}: other peers unaffected by mute", all(p.heard(q.peer_id, within=1.5) for q in rest if q is not p), "")
    await m.set_mute(False)
    for p in rest:
        ok = await wait_until(lambda: p.heard(m.peer_id, within=1.5), ctx.cfg.timeout)
        ctx.report.add(sc, f"{p.name}: unmuted peer audible again", ok, "")


async def sc_reconnect(ctx: Ctx):
    """Abrupt disconnect (no 'leave'): server must clean up; same peer can rejoin."""
    sc = "reconnect"
    room = ctx.room_name("recon")
    ps = await spin_up(ctx, room, max(3, ctx.cfg.participants))
    for p in ps:
        await verify_media(ctx, sc, p, [q for q in ps if q is not p])
    victim, rest = ps[1], [p for i, p in enumerate(ps) if i != 1]
    t = time.monotonic()
    await victim.close(graceful=False)
    if ctx.cfg.peer_events:
        for p in rest:
            ok = await wait_until(lambda: p.saw_event("peer_left", victim.peer_id, t), ctx.cfg.disconnect_timeout)
            ctx.report.add(sc, f"{p.name}: server detects abrupt disconnect (peer_left within {ctx.cfg.disconnect_timeout:.0f}s)", ok, "")
    await asyncio.sleep(1)
    try:
        await victim.join()
        await victim.publish()
        ctx.report.add(sc, "same peer_id can rejoin after abrupt drop", True)
    except Exception as e:
        ctx.report.add(sc, "same peer_id can rejoin after abrupt drop", False, repr(e))
        return
    for p in ps:
        await verify_media(ctx, sc, p, [q for q in ps if q is not p])
    for p in rest:
        ok = await wait_until(lambda: p.heard(victim.peer_id, within=1.5), ctx.cfg.timeout)
        ctx.report.add(sc, f"{p.name}: receives rejoined peer's fresh audio", ok, "")


async def sc_churn(ctx: Ctx):
    """Rapid join/publish/leave cycles against one stable participant."""
    sc = "churn"
    room = ctx.room_name("churn")
    stable = (await spin_up(ctx, room, 1))[0]
    fails = 0
    for i in range(ctx.cfg.churn):
        p = ctx.new_participant(room)
        try:
            await p.join()
            await p.publish()
            if i % 2 == 0:
                await asyncio.sleep(0.5)
        except Exception as e:
            fails += 1
            log.warning("churn iteration %d failed: %r", i, e)
        finally:
            await p.close(graceful=(i % 3 != 0))   # every third one is abrupt
            ctx.by_freq.pop(p.freq, None) if p.freq != stable.freq else None
    ctx.report.add(sc, f"{ctx.cfg.churn} join/publish/leave cycles", fails == 0, f"{fails} failed")
    await asyncio.sleep(2)
    final = ctx.new_participant(room)
    await final.join()
    await final.publish()
    await verify_media(ctx, sc, stable, [final])
    await verify_media(ctx, sc, final, [stable])
    ctx.report.add(sc, "room healthy after churn", True)


async def sc_negative(ctx: Ctx):
    """Garbage / protocol-violating input must not crash or wedge the server."""
    sc = "negative"
    P = ctx.P
    room = ctx.room_name("neg")

    async def probe(name, frames, must_reject):
        sig = Signaling(ctx.cfg.url.replace("{room}", room).replace("{peer}", "neg"), P, ctx.cfg.timeout)
        try:
            await sig.connect()
            for fr in frames:
                if isinstance(fr, dict):
                    await sig.send(fr.pop("type"), **fr)
                else:
                    await sig.send_raw(fr)
                await asyncio.sleep(0.05)
            kind, m = await sig.wait_any(3.0)
            if kind == "msg":
                outcome = "error" if m.get("type") == P["error"] else f"reply:{m.get('type')}"
            else:
                outcome = kind
            rejected = outcome in ("error", "closed")
            ok = rejected or not must_reject
            ctx.report.add(sc, f"{name} -> {outcome}", ok, "server accepted invalid input" if not ok else "")
        except Exception as e:
            ctx.report.add(sc, f"{name} -> connection error", not must_reject, repr(e))
        finally:
            await sig.close()

    await probe("invalid JSON", ["{not json"], False)
    await probe("binary garbage", [b"\x00\xff\x13\x37" * 16], False)
    await probe("JSON non-object", ["[1,2,3]"], False)
    await probe("unknown message type", [{"type": "definitely_not_a_message"}], False)
    await probe("join without room", [{"type": P["join"], "peer_id": "x"}], True)
    await probe("offer before join", [{"type": P["pub_offer"], "sdp": "v=0\r\n"}], True)
    await probe("join then garbage SDP",
                [{"type": P["join"], "room": room, "peer_id": f"neg-{ctx.run_id}"},
                 {"type": P["pub_offer"], "sdp": "this is not sdp"}], False)
    await probe("oversized field", [{"type": P["join"], "room": "R" * 100000, "peer_id": "x"}], False)
    # duplicate join on one connection
    p = ctx.new_participant(room)
    await p.join()
    await p.sig.send(P["join"], room=room, peer_id=p.peer_id)
    kind, m = await p.sig.wait_any(2.0)
    ctx.report.add(sc, f"duplicate join on same socket -> {kind}", True)
    # server must still serve a normal participant afterwards
    ok = True
    try:
        a, b = await spin_up(ctx, ctx.room_name("neg-health"), 2)
        await verify_media(ctx, sc, a, [b])
    except Exception as e:
        ok = False
        ctx.report.add(sc, "server healthy after abuse", False, repr(e))
    if ok:
        ctx.report.add(sc, "server healthy after abuse", True)


async def sc_load(ctx: Ctx):
    """R rooms x N participants (ramped). Reports latency distributions & delivery ratio."""
    sc = "load"
    R, N = ctx.cfg.rooms, ctx.cfg.participants
    sem = asyncio.Semaphore(ctx.cfg.ramp)
    groups: list[list[Participant]] = []
    fails = []

    async def one(p):
        async with sem:
            try:
                await p.join()
                await p.publish()
            except Exception as e:
                fails.append((p.peer_id, repr(e)))

    t0 = time.monotonic()
    for r in range(R):
        room = ctx.room_name(f"load{r}")
        groups.append([ctx.new_participant(room) for _ in range(N)])
    await asyncio.gather(*(one(p) for g in groups for p in g))
    ctx.report.add(sc, f"{R * N} participants connected in {time.monotonic() - t0:.1f}s", not fails, f"{len(fails)} failed: {fails[:3]}")
    await asyncio.sleep(max(ctx.cfg.duration, 5))
    got = want = 0
    for g in groups:
        live = [p for p in g if p.joined]
        for p in live:
            for q in live:
                if q is not p:
                    want += 1
                    got += p.heard(q.peer_id, within=3.0)
    ratio = got / want if want else 1.0
    ctx.report.add(sc, f"audio delivery mesh {got}/{want} ({ratio:.1%}) >= {ctx.cfg.load_min_delivery:.0%}",
                   ratio >= ctx.cfg.load_min_delivery, "")


# ----------------------------------------------------------------------------
# Raw UDP / RTP (--raw-packets): bypass ICE/DTLS/SRTP and hit a UDP socket directly
# (e.g. a plain-RTP ingest port, mediasoup PlainTransport style, or any UDP listener)
# ----------------------------------------------------------------------------
def parse_hostport(v: str):
    host, _, port = v.rpartition(":")
    return (host or "127.0.0.1", int(port))


def rtp_packet(seq, ts, ssrc, pt=111, payload=b"", marker=False, csrc=(), ext=None, pad=0):
    b0 = 0x80 | (0x20 if pad else 0) | (0x10 if ext is not None else 0) | len(csrc)
    hdr = struct.pack("!BBHII", b0, (0x80 if marker else 0) | (pt & 0x7F), seq & 0xFFFF, ts & 0xFFFFFFFF, ssrc & 0xFFFFFFFF)
    hdr += b"".join(struct.pack("!I", c) for c in csrc)
    if ext is not None:
        hdr += struct.pack("!HH", 0xBEDE, len(ext) // 4) + ext
    body = payload + (bytes(pad - 1) + bytes([pad]) if pad else b"")
    return hdr + body


class RawUdpListener(asyncio.DatagramProtocol):
    """Counts and sanity-checks whatever RTP arrives (loopback self-test, or SFU forwarding back)."""

    def __init__(self):
        self.rx = self.bytes = self.valid_rtp = self.non_rtp = 0
        self.ssrcs: collections.Counter = collections.Counter()
        self.last_seq: dict[int, int] = {}
        self.lost = self.reordered = 0
        self.transport = None

    @classmethod
    async def start(cls, host, port):
        loop = asyncio.get_running_loop()
        _, proto = await loop.create_datagram_endpoint(cls, local_addr=(host, port))
        return proto

    def connection_made(self, transport):
        self.transport = transport

    def datagram_received(self, data, addr):
        self.rx += 1
        self.bytes += len(data)
        if len(data) < 12 or data[0] >> 6 != 2:
            self.non_rtp += 1
            return
        _, _, seq, _, ssrc = struct.unpack("!BBHII", data[:12])
        self.valid_rtp += 1
        self.ssrcs[ssrc] += 1
        if ssrc in self.last_seq:
            gap = (seq - self.last_seq[ssrc]) & 0xFFFF
            if gap == 1:
                pass
            elif 1 < gap < 0x8000:
                self.lost += gap - 1
            else:
                self.reordered += 1
                return
        self.last_seq[ssrc] = seq

    def close(self):
        if self.transport:
            self.transport.close()


class _SendProto(asyncio.DatagramProtocol):
    def __init__(self):
        self.errors = 0
        self.last_error = ""

    def error_received(self, exc):          # e.g. ConnectionRefusedError from ICMP port-unreachable
        self.errors += 1
        self.last_error = repr(exc)


class RawRtpSender:
    def __init__(self, host, port, ssrc=None, pt=111, freq=440.0, opus=True):
        self.host, self.port, self.pt = host, port, pt
        self.ssrc = ssrc if ssrc is not None else int.from_bytes(os.urandom(4), "big")
        self.freq, self.seq, self.ts = freq, int.from_bytes(os.urandom(2), "big"), int.from_bytes(os.urandom(4), "big")
        self.sent = self.sent_bytes = self.send_failures = 0
        self.proto = None
        self.transport = None
        self._enc = None
        self._n = 0
        if opus:
            try:
                from aiortc.codecs.opus import OpusEncoder
                self._enc = OpusEncoder()
            except Exception as e:
                log.warning("real Opus payloads unavailable (%r); using filler payload", e)

    async def open(self):
        loop = asyncio.get_running_loop()
        self.transport, self.proto = await loop.create_datagram_endpoint(
            _SendProto, remote_addr=(self.host, self.port))

    @property
    def errors(self):
        return self.proto.errors if self.proto else 0

    def _payload(self) -> bytes:
        if self._enc is not None:
            try:
                t = (np.arange(960) + self._n * 960) / AUDIO_SR
                mono = (np.sin(2 * np.pi * self.freq * t) * 0.3 * 32767).astype(np.int16)
                fr = AudioFrame.from_ndarray(np.repeat(mono[:, None], 2, axis=1).reshape(1, -1), format="s16", layout="stereo")
                fr.sample_rate, fr.pts, fr.time_base = AUDIO_SR, self._n * 960, fractions.Fraction(1, AUDIO_SR)
                payloads, _ = self._enc.encode(fr)
                if payloads:
                    return payloads[0]
            except Exception:
                self._enc = None
        return os.urandom(80)

    def send_raw(self, data: bytes) -> bool:
        try:
            self.transport.sendto(data)
            self.sent += 1
            self.sent_bytes += len(data)
            return True
        except Exception as e:
            self.send_failures += 1
            log.debug("raw send failed (%d bytes): %r", len(data), e)
            return False

    def next_packet(self, marker=False) -> bytes:
        pkt = rtp_packet(self.seq, self.ts, self.ssrc, self.pt, self._payload(), marker=marker)
        self.seq = (self.seq + 1) & 0xFFFF
        self.ts = (self.ts + 960) & 0xFFFFFFFF
        self._n += 1
        return pkt

    async def stream(self, count, pps) -> float:
        """Send `count` RTP packets paced at `pps`; returns achieved pps."""
        t0 = time.monotonic()
        for i in range(count):
            self.send_raw(self.next_packet(marker=(i == 0)))
            wait = t0 + (i + 1) / pps - time.monotonic()
            await asyncio.sleep(wait if wait > 0 else 0)
        return count / max(time.monotonic() - t0, 1e-6)

    def burst(self, count) -> int:
        ok = 0
        for _ in range(count):
            ok += self.send_raw(self.next_packet())
        return ok

    def fuzz_cases(self):
        ss, sq, ts = self.ssrc, self.seq, self.ts
        good = rtp_packet(sq, ts, ss, self.pt, os.urandom(60))
        yield "empty datagram", b""
        yield "1-byte datagram", b"\x80"
        yield "truncated header (11 bytes)", good[:11]
        yield "RTP version 0", bytes([good[0] & 0x3F]) + good[1:]
        yield "RTP version 1", bytes([0x40 | (good[0] & 0x3F)]) + good[1:]
        yield "RTP version 3", bytes([0xC0 | (good[0] & 0x3F)]) + good[1:]
        yield "CSRC count 15 but no CSRC data", bytes([good[0] | 0x0F]) + good[1:16]
        yield "extension bit, truncated extension", bytes([good[0] | 0x10]) + good[1:14]
        yield "padding bit, pad length > packet", rtp_packet(sq, ts, ss, self.pt, b"x" * 4) [:12] + b"\x00\x00\xff"
        yield "payload type 127 / unknown", rtp_packet(sq, ts, ss, 127, os.urandom(40))
        yield "SSRC 0", rtp_packet(sq, ts, 0, self.pt, os.urandom(40))
        yield "header only, no payload", rtp_packet(sq, ts, ss, self.pt, b"")
        yield "random garbage 1200B", os.urandom(1200)
        yield "all-zero 1500B", bytes(1500)
        yield "RTCP SR, truncated", bytes([0x80, 200, 0, 6]) + os.urandom(8)
        yield "RTCP BYE garbage", bytes([0x81, 203, 0xFF, 0xFF]) + os.urandom(20)
        yield "oversized RTP (60000B)", rtp_packet(sq, ts, ss, self.pt, os.urandom(60000))
        yield "seq wrap + big timestamp jump", rtp_packet(0xFFFF, (ts + 2 ** 31) & 0xFFFFFFFF, ss, self.pt, os.urandom(60))
        yield "duplicate of previous packet", good
        yield "duplicate of previous packet", good
        yield "STUN-looking binding request", b"\x00\x01\x00\x00\x21\x12\xa4\x42" + os.urandom(12)
        yield "DTLS-looking record", b"\x16\xfe\xfd" + os.urandom(40)


async def sc_raw(ctx: Ctx):
    """Raw RTP and malformed datagrams sent directly to a UDP socket (no ICE/DTLS)."""
    sc, cfg, R = "raw", ctx.cfg, ctx.report
    listener = None
    listen_addr = parse_hostport(cfg.raw_listen) if cfg.raw_listen else None
    if listen_addr:
        listener = await RawUdpListener.start(*listen_addr)
    target = parse_hostport(cfg.raw_target) if cfg.raw_target else listen_addr
    if not target:
        R.add(sc, "raw target configured", False, "pass --raw-target HOST:PORT and/or --raw-listen HOST:PORT")
        return
    loopback = bool(listener) and target == listen_addr
    sender = RawRtpSender(target[0], target[1], ssrc=cfg.raw_ssrc, pt=cfg.raw_pt, opus=not cfg.raw_filler)
    await sender.open()
    try:
        # 1. reachability: an ICMP port-unreachable surfaces as a socket error on a connected UDP socket
        sender.send_raw(sender.next_packet())
        await asyncio.sleep(0.3)
        sender.send_raw(sender.next_packet())
        await asyncio.sleep(0.3)
        R.add(sc, f"UDP {target[0]}:{target[1]} reachable (no ICMP port-unreachable)", sender.errors == 0, sender.proto.last_error)

        # 2. paced valid RTP stream
        base_rx, base_sent = (listener.valid_rtp if listener else 0), sender.sent
        pps = await sender.stream(cfg.raw_count, cfg.raw_pps)
        R.metric("raw_send_pps", pps)
        n = sender.sent - base_sent
        R.add(sc, f"sent {n}/{cfg.raw_count} paced RTP packets (~{pps:.0f} pps vs {cfg.raw_pps} requested)",
              n == cfg.raw_count and pps >= 0.8 * cfg.raw_pps, f"send_failures={sender.send_failures}")
        await asyncio.sleep(cfg.raw_settle)
        if listener and (loopback or cfg.raw_expect_forward):
            got = listener.valid_rtp - base_rx
            ratio = got / max(n, 1)
            what = "loopback" if loopback else "forwarded by SFU"
            R.add(sc, f"{what}: received {got}/{n} RTP packets ({ratio:.0%} >= {cfg.raw_min_delivery:.0%})",
                  ratio >= cfg.raw_min_delivery, f"non_rtp={listener.non_rtp}")
            R.add(sc, f"{what}: no loss/reordering inside received stream", listener.lost == 0 and listener.reordered == 0,
                  f"lost={listener.lost} reordered={listener.reordered}")
            if loopback:
                R.add(sc, "loopback: SSRC preserved", sender.ssrc in listener.ssrcs, f"saw {list(listener.ssrcs)[:3]}")
            elif cfg.raw_ssrc is not None:
                R.add(sc, "forwarded stream carries the expected SSRC", cfg.raw_ssrc in listener.ssrcs, f"saw {list(listener.ssrcs)[:3]}")

        # 3. malformed datagrams
        if cfg.raw_fuzz:
            errs0, total, skipped = sender.errors, 0, []
            for name, pkt in sender.fuzz_cases():
                if sender.send_raw(pkt):
                    total += 1
                else:
                    skipped.append(name)
                await asyncio.sleep(0.02)
            await asyncio.sleep(0.5)
            R.add(sc, f"{total} malformed datagrams delivered to socket without refusal", sender.errors == errs0,
                  f"{sender.errors - errs0} ICMP errors (listener died?); {sender.proto.last_error}")
            if skipped:
                log.info("fuzz cases the OS wouldn't send: %s", skipped)

        # 4. burst
        if cfg.raw_burst:
            t0, errs0 = time.monotonic(), sender.errors
            ok = sender.burst(cfg.raw_burst)
            dt = time.monotonic() - t0
            await asyncio.sleep(0.5)
            R.metric("raw_burst_pps", ok / max(dt, 1e-6))
            R.add(sc, f"burst of {cfg.raw_burst} packets ({ok / max(dt, 1e-6):.0f} pps) handled without socket errors",
                  sender.errors == errs0, sender.proto.last_error)

        # 5. is the SFU still healthy for normal WebRTC clients after the abuse?
        if cfg.url:
            try:
                a, b = await spin_up(ctx, ctx.room_name("raw-health"), 2)
                await verify_media(ctx, sc, a, [b])
                await verify_media(ctx, sc, b, [a])
                R.add(sc, "SFU still serves WebRTC participants after raw UDP traffic", True)
            except Exception as e:
                R.add(sc, "SFU still serves WebRTC participants after raw UDP traffic", False, repr(e))
    finally:
        sender.transport.close()
        if listener:
            listener.close()


# ----------------------------------------------------------------------------
# Engine differential scenario: every stimulus is followed by a console read and
# the check is the exact counter delta, plus the invariants the engine claims.
# No protocol layer is involved: only datagrams the ingest path can classify.
# ----------------------------------------------------------------------------
def stun_binding(cookie: int = 0x2112A442) -> bytes:
    return struct.pack("!HHI", 0x0001, 0, cookie) + os.urandom(12)


def make_rtp(seq, ts, ssrc, pt, payload=b"", marker=False) -> bytes:
    header = struct.pack("!BBHII", 0x80, (0x80 if marker else 0) | (pt & 0x7F), seq & 0xFFFF,
                         ts & 0xFFFFFFFF, ssrc & 0xFFFFFFFF)
    return header + payload


def make_rtcp(pt: int, payload: bytes = b"\x00" * 4) -> bytes:
    return struct.pack("!BBH", 0x80, pt & 0xFF, (len(payload) + 4) // 4 - 1) + payload


def make_nack(media_ssrc: int, pid: int, blp: int = 0, sender_ssrc: int = 0x99999999) -> bytes:
    """One RTPFB NACK: FMT 1, the target SSRC and one PID/BLP entry."""
    payload = struct.pack("!IIHH", sender_ssrc & 0xFFFFFFFF, media_ssrc & 0xFFFFFFFF, pid & 0xFFFF, blp & 0xFFFF)
    return struct.pack("!BBH", 0x81, 205, (len(payload) + 4) // 4 - 1) + payload


async def sc_engine(ctx: Ctx):
    """Black-box differential checks of the I/O engine: exact counter deltas and invariants."""
    sc, cfg, R = "engine", ctx.cfg, ctx.report
    if not cfg.console:
        R.add(sc, "console endpoint configured", False, "pass --console tls://host:port")
        return

    console = ConsoleClient(cfg.console)
    shard = cfg.engine_shard

    async def snapshot():
        return await asyncio.to_thread(console.shard, shard)

    try:
        state = await snapshot()
    except Exception as exc:
        R.add(sc, f"console {cfg.console} reachable", False, repr(exc))
        return

    required = ("pid index shards port peer_capacity peer_count flow_size free_packets slab_packets "
                "recv_batch poll_ms peers_idle_timeout_seconds rx_datagrams rx_stun rx_dtls rx_rtp "
                "rx_rtcp rx_batches drops_truncated drops_no_peer peers_admitted peers_dropped "
                "peers_expired peer_misses tx_datagrams ice_unknown_ufrag ice_consent_timeout_seconds "
                "rtcp_packets_parsed rtcp_auth_fail rtcp_malformed rr_sent pli_forwarded sr_relayed "
                "nack_received nack_requests nack_retransmits nack_misses nack_dropped nack_rate_limited "
                "nack_retention_refused nack_retransmit_per_second").split()
    missing = [key for key in required if key not in state]
    R.add(sc, "describe carries the engine counters", not missing, f"missing={missing}")
    if missing:
        return
    R.add(sc, "unclassified datagrams are counted", "rx_other" in state,
          "no rx_other counter: classes do not sum to rx_datagrams")

    capacity = int(state["peer_capacity"])
    batch = int(state["recv_batch"])
    idle_seconds = float(state["peers_idle_timeout_seconds"])
    port = int(state["port"])
    target = parse_hostport(cfg.raw_target) if cfg.raw_target else ("127.0.0.1", port)
    R.add(sc, "probe target matches the described shard", target[1] == port,
          f"target={target} port={port}")
    R.add(sc, "ICE consent window is reported", state.get("ice_consent_timeout_seconds", 0) >= 1,
          f"ice_consent_timeout_seconds={state.get('ice_consent_timeout_seconds')}")

    def delta(before, after, field):
        return int(after.get(field, 0)) - int(before.get(field, 0))

    def expect(name, before, after, field, want):
        got = delta(before, after, field)
        return R.add(sc, name, got == want, f"{field}: delta={got} expected={want}")

    def invariant(label, after):
        problems = []
        if after["peer_count"] > after["peer_capacity"]:
            problems.append(f"peer_count {after['peer_count']} > capacity {after['peer_capacity']}")
        if after["peer_count"] != after["flow_size"]:
            problems.append(f"peer_count {after['peer_count']} != flow_size {after['flow_size']}")
        if not 0 <= after["free_packets"] <= after["slab_packets"]:
            problems.append(f"free_packets {after['free_packets']} outside [0, {after['slab_packets']}]")
        if "rx_other" in after:
            classes = sum(after.get(key, 0) for key in ("rx_stun", "rx_dtls", "rx_rtp", "rx_rtcp", "rx_other"))
            if classes != after["rx_datagrams"]:
                problems.append(f"class sum {classes} != rx_datagrams {after['rx_datagrams']}")
        return R.add(sc, f"invariants hold: {label}", not problems, "; ".join(problems))

    def open_socket():
        sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        sock.setblocking(False)
        sock.connect(target)
        return sock

    # 1. A quiet shard must not read, fetch or spin.
    before = await snapshot()
    await asyncio.sleep(0.5)
    after = await snapshot()
    expect("idle: quiet shard reads nothing", before, after, "rx_datagrams", 0)
    expect("idle: quiet shard fetches no batches", before, after, "rx_batches", 0)

    # 2. RFC 7983 demux, including the class boundaries.
    peer = open_socket()
    datagrams = [
        ("STUN binding", stun_binding()),
        ("STUN with a wrong magic cookie", stun_binding(cookie=0x2112A443)),
        ("DTLS record", b"\x16\xfe\xfd" + os.urandom(40)),
        ("RTP PT 111", make_rtp(1, 0, 0x1111, 111, b"a" * 40)),
        ("RTP PT 96", make_rtp(2, 960, 0x1111, 96, b"b" * 40)),
        ("RTP PT 63", make_rtp(3, 1920, 0x1111, 63, b"c" * 40)),
        ("RTCP SR", make_rtcp(200)),
        ("RTCP PT 95", make_rtcp(95)),
        ("RTCP PT 64", make_rtcp(64)),
        ("unknown class zeroed", b"\x00" * 40),
        ("unknown class version 1", b"\x7f" + os.urandom(40)),
    ]
    before = await snapshot()
    for _, datagram in datagrams:
        peer.send(datagram)
    await asyncio.sleep(0.5)
    after = await snapshot()
    expect("demux: one STUN binding", before, after, "rx_stun", 1)
    expect("demux: one DTLS record", before, after, "rx_dtls", 1)
    expect("demux: PT 111/96/63 are RTP", before, after, "rx_rtp", 3)
    expect("demux: PT 200/95/64 are RTCP", before, after, "rx_rtcp", 3)
    # RTCP from an unregistered source is demuxed, then dropped before the peer
    # lookup, so nothing authenticates and nothing is generated in reply.
    expect("rtcp: no auth attempt without a peer", before, after, "rtcp_auth_fail", 0)
    expect("rtcp: nothing is parsed without a peer", before, after, "rtcp_packets_parsed", 0)
    expect("rtcp: no receiver reports without a track", before, after, "rr_sent", 0)
    expect("rtcp: no PLI forwarding without a subscription", before, after, "pli_forwarded", 0)
    expect("rtcp: no sender report relay without a room", before, after, "sr_relayed", 0)
    expect("demux: every datagram read once", before, after, "rx_datagrams", len(datagrams))
    expect("demux: an unauthenticated binding admits nothing", before, after, "peers_admitted", 0)
    expect("demux: the binding reaches the ICE responder", before, after, "ice_requests", 1)
    expect("demux: nothing resolves without a registered peer", before, after, "rx_resolved", 0)
    if "rx_other" in after:
        expect("demux: three datagrams are unclassified", before, after, "rx_other", 3)
    invariant("after demux", after)

    # 3. NACKs from a source with no peer: demuxed as RTCP, never parsed, and
    #    nothing is retained, matched, refused or answered.
    before = await snapshot()
    for sequence in (1, 2, 3):
        peer.send(make_nack(0x1111, sequence))
    await asyncio.sleep(0.5)
    after = await snapshot()
    expect("nack: unresolved feedback is demuxed as RTCP", before, after, "rx_rtcp", 3)
    expect("nack: nothing is parsed without a peer", before, after, "rtcp_packets_parsed", 0)
    expect("nack: no request is counted", before, after, "nack_requests", 0)
    expect("nack: no packet is retransmitted", before, after, "nack_retransmits", 0)
    expect("nack: no miss is counted", before, after, "nack_misses", 0)
    expect("nack: no drop is counted before the peer lookup", before, after, "nack_dropped", 0)
    expect("nack: no budget is spent", before, after, "nack_rate_limited", 0)
    R.add(sc, "nack: the retransmit budget is reported", int(after["nack_retransmit_per_second"]) >= 0,
          f"nack_retransmit_per_second={after['nack_retransmit_per_second']}")
    invariant("after unresolved NACKs", after)

    # 4. A datagram larger than the packet capacity is truncated and dropped.
    before = await snapshot()
    for size in (1500, 1501, 60000, 65507):
        peer.send(make_rtp(7, 100, 0x2222, 111, bytes(size - 12)))
    await asyncio.sleep(0.5)
    after = await snapshot()
    expect("truncation: over-capacity datagrams dropped", before, after, "drops_truncated", 3)
    expect("truncation: all four datagrams read", before, after, "rx_datagrams", 4)

    # 4. A burst is fetched in batches and every packet returns to the pool.
    await asyncio.sleep(0.3)
    before = await snapshot()
    flood = open_socket()
    for index in range(batch * 5):
        flood.send(make_rtp(index, index * 960, 0x3333, 111, b"x" * 80))
    await asyncio.sleep(0.6)
    after = await snapshot()
    expect("batch: every datagram read", before, after, "rx_datagrams", batch * 5)
    batches = delta(before, after, "rx_batches")
    R.add(sc, "batch: fetched in batches no deeper than recv_batch", 1 <= batches <= batch * 5,
          f"batches={batches} recv_batch={batch}")
    R.add(sc, "batch: slab high-water reaches the batch depth", after["slab_high_water"] == batch,
          f"high_water={after['slab_high_water']} recv_batch={batch}")
    R.add(sc, "batch: every packet returned to the pool", after["free_packets"] == after["slab_packets"],
          f"free={after['free_packets']}/{after['slab_packets']}")
    invariant("after a burst", after)

    # 5. Admission is control-plane only: unauthenticated STUN never allocates a
    #    peer, however many sources send it.
    before = await snapshot()
    for _ in range(capacity + 2):
        open_socket().send(stun_binding())
    await asyncio.sleep(0.5)
    after = await snapshot()
    expect("admission: unauthenticated bindings add no peers", before, after, "peers_admitted", 0)
    R.add(sc, "admission: the peer table stays empty", after["peer_count"] == 0 and after["flow_size"] == 0,
          f"peer_count={after['peer_count']} flow_size={after['flow_size']}")
    invariant("after unauthenticated bindings", after)

    # 6. No peer state exists, so the sweep has nothing to expire: expiry is
    #    covered end-to-end by the ICE suite, which can provision a peer.
    before = await snapshot()
    await asyncio.sleep(idle_seconds + 1.0)
    after = await snapshot()
    expect("expiry: no unregistered peer expires", before, after, "peers_expired", 0)
    R.add(sc, "expiry: the table is still empty", after["peer_count"] == 0 and after["flow_size"] == 0,
          f"peer_count={after['peer_count']} flow_size={after['flow_size']}")

    # 7. Shard isolation: one shard's traffic never moves another's counters.
    if int(state["shards"]) > 1:
        other = (shard + 1) % int(state["shards"])
        other_before = await asyncio.to_thread(console.shard, other)
        blast = open_socket()
        for index in range(20):
            blast.send(make_rtp(index, index, 0x4444, 111, b"y" * 60))
        await asyncio.sleep(0.4)
        other_after = await asyncio.to_thread(console.shard, other)
        expect("isolation: traffic stays on its own shard", other_before, other_after, "rx_datagrams", 0)

    # 8. IPv6: a dual-stack shard admits and resolves a v6 peer in its own table.
    if cfg.engine_v6:
        family = int(state.get("family", -1))
        R.add(sc, "shard socket is dual-stack (AF_INET6)", family == socket.AF_INET6, f"family={family}")
        if family == socket.AF_INET6:
            v6_peer = socket.socket(socket.AF_INET6, socket.SOCK_DGRAM)
            v6_peer.setblocking(False)
            v6_peer.connect(("::1", port))

            before = await snapshot()
            v6_peer.send(stun_binding())
            await asyncio.sleep(0.4)
            after = await snapshot()
            expect("ipv6: an unauthenticated binding admits nothing", before, after, "peers_admitted", 0)
            expect("ipv6: no table entry is created", before, after, "flow_size", 0)
            expect("ipv6: the binding reaches the ICE responder", before, after, "ice_requests", 1)
            invariant("after the first ipv6 binding", after)

            before = await snapshot()
            v6_peer.send(stun_binding())
            await asyncio.sleep(0.4)
            after = await snapshot()
            expect("ipv6: a repeat binding admits nothing", before, after, "peers_admitted", 0)
            expect("ipv6: a repeat binding creates no entry", before, after, "flow_size", 0)
            invariant("after the second ipv6 binding", after)

    # 9. The description must come from the process the harness started.
    server_pid = getattr(cfg, "server_pid", None)
    if server_pid:
        R.add(sc, "describe pid is the launched server", int(state["pid"]) == server_pid,
              f"describe={state['pid']} child={server_pid}")


async def sc_rooms(ctx: Ctx):
    """The room index past the old pool: 100 rooms created over the console."""
    sc, cfg, R = "rooms", ctx.cfg, ctx.report
    if not cfg.console:
        R.add(sc, "console endpoint configured", False, "pass --console tls://host:port")
        return

    console = ConsoleClient(cfg.console)
    shard = cfg.engine_shard
    try:
        before = await asyncio.to_thread(console.shard, shard)
    except Exception as exc:
        R.add(sc, f"console {cfg.console} reachable", False, repr(exc))
        return

    wanted = max(cfg.rooms, 100)
    created = 0
    for offset in range(wanted):
        room_id = 700000 + offset
        try:
            reply = await asyncio.to_thread(console.put, f"/server/room/{shard}/{room_id}")
        except Exception as exc:
            R.add(sc, "room create is accepted", False, repr(exc))
            return
        if reply.get("created"):
            created += 1
    R.add(sc, f"{wanted} rooms are created beyond the old 64-room pool", created == wanted,
          f"created={created}")

    after = await asyncio.to_thread(console.shard, shard)
    R.add(sc, "the shard counts every room", after.get("rooms") == wanted,
          f"rooms={after.get('rooms')} wanted={wanted}")
    R.add(sc, "the bound is the configured rooms.max", after.get("room_limit", 0) >= wanted,
          f"room_limit={after.get('room_limit')}")
    R.add(sc, "no room was refused", after.get("room_failures", 0) == before.get("room_failures", 0),
          f"failures={before.get('room_failures')} -> {after.get('room_failures')}")


SCENARIOS = {
    "rooms": sc_rooms,
    "basic": sc_basic, "isolation": sc_isolation, "late_join": sc_late_join, "leave": sc_leave,
    "mute": sc_mute, "reconnect": sc_reconnect, "churn": sc_churn, "negative": sc_negative, "load": sc_load,
    "raw": sc_raw, "engine": sc_engine,
}
DEFAULT_SET = ["basic", "isolation", "late_join", "leave", "mute", "reconnect", "churn", "negative"]


async def run(cfg):
    proto = dict(DEFAULT_PROTO)
    if cfg.protocol_file:
        proto.update(json.load(open(cfg.protocol_file)))
    names = DEFAULT_SET if cfg.scenarios == "all" else [s.strip() for s in cfg.scenarios.split(",")]
    if cfg.raw_packets and "raw" not in names:
        names.append("raw")
    unknown = [n for n in names if n not in SCENARIOS]
    if unknown:
        print(f"unknown scenarios: {unknown}; available: {list(SCENARIOS)}")
        return 2
    if not cfg.url and any(n not in ("raw", "engine", "rooms") for n in names):
        print("--url is required for WebRTC scenarios")
        return 2
    if any(n not in ("engine", "rooms") for n in names) and WEBRTC_IMPORT_ERROR is not None:
        print(f"--url scenarios need aiortc/av/numpy: {WEBRTC_IMPORT_ERROR}")
        return 2

    server = None
    if cfg.launch:
        server = ServerProcess(cfg.launch)
        cfg.server_pid = server.proc.pid
        if cfg.console:
            ready = await wait_for_console(cfg, server)
        elif cfg.raw_target:
            ready = await wait_for_udp(server, cfg.raw_target)
        else:
            await asyncio.sleep(0.5)
            ready = server.alive()
        if not ready:
            where = f"console {cfg.console}" if cfg.console else f"udp {cfg.raw_target or 'target'}"
            print(f"launched server did not answer on the {where}: {cfg.launch}")
            print(f"server exit code: {server.stop()}")
            return 2

    ctx = Ctx(cfg, proto)
    try:
        for name in names:
            print(f"\n=== {name}: {SCENARIOS[name].__doc__.strip().splitlines()[0]}", flush=True)
            t0 = time.monotonic()
            try:
                await asyncio.wait_for(SCENARIOS[name](ctx), cfg.scenario_timeout)
            except Exception as e:
                ctx.report.add(name, "scenario ran to completion", False, f"{type(e).__name__}: {e}")
                log.debug("scenario exception", exc_info=True)
            finally:
                ctx.report.durations[name] = time.monotonic() - t0
                await ctx.cleanup()
                await asyncio.sleep(cfg.cooldown)
    finally:
        if server:
            code = server.stop()
            label = "engine" if "engine" in names else (names[0] if names else "server")
            ctx.report.add(label, "server exits 0 on SIGTERM", code == 0, f"exit={code}")
    code = ctx.report.summary()
    if cfg.report:
        ctx.report.write_json(cfg.report)
    if cfg.junit:
        ctx.report.write_junit(cfg.junit)
    return code


def main():
    ap = argparse.ArgumentParser(description="End-to-end WebRTC test harness for an SFU",
                                 formatter_class=argparse.ArgumentDefaultsHelpFormatter)
    ap.add_argument("--url", help="signaling WebSocket URL; {room} and {peer} are substituted")
    ap.add_argument("--token", help="auth token included in the join message")
    ap.add_argument("-n", "--participants", type=int, default=3, help="participants per room")
    ap.add_argument("--rooms", type=int, default=2, help="rooms for isolation/load scenarios")
    ap.add_argument("--scenarios", default="all", help=f"comma list from {list(SCENARIOS)} or 'all'")
    ap.add_argument("--duration", type=float, default=5, help="seconds to hold media for stability checks")
    ap.add_argument("--timeout", type=float, default=20, help="per-step timeout (s)")
    ap.add_argument("--scenario-timeout", type=float, default=180)
    ap.add_argument("--disconnect-timeout", type=float, default=20, help="max time server may take to notice abrupt disconnect")
    ap.add_argument("--cooldown", type=float, default=1.0)
    ap.add_argument("--churn", type=int, default=8, help="iterations for churn scenario")
    ap.add_argument("--ramp", type=int, default=8, help="max concurrent joins in load scenario")
    ap.add_argument("--load-min-delivery", type=float, default=0.95)
    ap.add_argument("--stun", action="append", default=[], help="STUN/TURN URL (repeatable)")
    ap.add_argument("--room-prefix", default="sfutest")
    ap.add_argument("--protocol-file", help="JSON overriding message type names")
    ap.add_argument("--dc-label", default="chat")
    ap.add_argument("--no-video", action="store_true")
    ap.add_argument("--no-audio", action="store_true")
    ap.add_argument("--no-data", action="store_true", help="don't create a data channel")
    ap.add_argument("--no-data-relay", dest="data_relay", action="store_false", help="don't expect SFU to relay data channel messages")
    ap.add_argument("--no-peer-events", dest="peer_events", action="store_false", help="server doesn't send joined.peers/peer_joined/peer_left")
    ap.add_argument("--no-mute-signal", dest="mute_signal", action="store_false")
    ap.add_argument("--no-same-peer-id-test", dest="same_peer_id_across_rooms", action="store_false")
    g = ap.add_argument_group("raw UDP/RTP mode (no ICE/DTLS: packets go straight to a UDP socket)")
    g.add_argument("--raw-packets", action="store_true", help="also run the 'raw' scenario (or use --scenarios raw)")
    g.add_argument("--raw-target", metavar="HOST:PORT", help="UDP socket to send to (e.g. SFU plain-RTP ingest port)")
    g.add_argument("--raw-listen", metavar="HOST:PORT", help="open a local UDP listener; with no --raw-target it is also the "
                                                             "target (loopback self-test); otherwise it receives what the SFU forwards back")
    g.add_argument("--raw-expect-forward", action="store_true", help="require the listener to receive the stream back from the SFU")
    g.add_argument("--raw-count", type=int, default=200, help="paced RTP packets to send")
    g.add_argument("--raw-pps", type=int, default=50, help="packets per second (50 = 20 ms Opus frames)")
    g.add_argument("--raw-pt", type=int, default=111, help="RTP payload type")
    g.add_argument("--raw-ssrc", type=lambda v: int(v, 0), help="fixed SSRC (default random)")
    g.add_argument("--raw-filler", action="store_true", help="random filler payload instead of real Opus-encoded audio")
    g.add_argument("--raw-burst", type=int, default=2000, help="back-to-back burst size (0 = skip)")
    g.add_argument("--raw-settle", type=float, default=1.0, help="seconds to wait for forwarded packets")
    g.add_argument("--raw-min-delivery", type=float, default=0.95)
    g.add_argument("--no-raw-fuzz", dest="raw_fuzz", action="store_false", help="skip malformed-datagram tests")
    e = ap.add_argument_group("engine differential mode (console counters as the oracle)")
    e.add_argument("--console", metavar="ENDPOINT", help="command console, e.g. tls://127.0.1.1:19701")
    e.add_argument("--engine-shard", type=int, default=0, help="shard index the differential checks drive")
    e.add_argument("--launch", metavar="CMD", help="start the SFU with CMD; the harness waits for --console "
                                                    "and SIGTERMs it at the end")
    e.add_argument("--engine-v6", action="store_true", help="also drive the IPv6 path (needs a dual-stack fixture)")
    ap.add_argument("--ping", action="store_true", help="also test ping/pong signaling")
    ap.add_argument("--report", help="write JSON report here")
    ap.add_argument("--junit", help="write JUnit XML here")
    ap.add_argument("-v", "--verbose", action="count", default=0)
    cfg = ap.parse_args()
    logging.basicConfig(level=[logging.WARNING, logging.INFO, logging.DEBUG][min(cfg.verbose, 2)],
                        format="%(asctime)s %(name)s %(levelname)s %(message)s")
    if cfg.verbose < 2:
        logging.getLogger("aioice").setLevel(logging.ERROR)
        logging.getLogger("aiortc").setLevel(logging.ERROR)
    sys.exit(asyncio.run(run(cfg)))


if __name__ == "__main__":
    main()