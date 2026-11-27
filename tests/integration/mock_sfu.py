#!/usr/bin/env python3
"""
mock_sfu.py - tiny reference SFU speaking the sfu_harness default protocol.

Purpose: validate the harness itself (`python mock_sfu.py` then run the harness
against ws://localhost:8080/ws). Uses aiortc MediaRelay; not production code.
"""
import argparse
import asyncio
import json
import logging

import websockets
from aiortc import RTCConfiguration, RTCPeerConnection, RTCSessionDescription
from aiortc.contrib.media import MediaRelay

log = logging.getLogger("mock-sfu")
relay = MediaRelay()
rooms: dict[str, dict[str, "Peer"]] = {}
room_locks: dict[str, asyncio.Lock] = {}


def room_lock(room):
    return room_locks.setdefault(room, asyncio.Lock())


class Peer:
    def __init__(self, ws, room, pid):
        self.ws, self.room, self.pid = ws, room, pid
        self.pub = None
        self.sub = RTCPeerConnection(RTCConfiguration(iceServers=[]))
        self.dc_out = self.sub.createDataChannel("relay")   # always gives the sub PC something to offer
        self.tracks = []
        self.neg_lock = asyncio.Lock()
        self.answer_fut = None
        self.pending_tracks = []

    async def send(self, **m):
        try:
            await self.ws.send(json.dumps(m))
        except Exception:
            pass

    async def renegotiate(self, initial=False):
        async with self.neg_lock:
            if not initial:
                # aiortc doesn't start senders added while the transport is still connecting
                for _ in range(300):
                    if self.sub.connectionState == "connected":
                        break
                    await asyncio.sleep(0.05)
            for t in self.pending_tracks:
                # addTransceiver (not addTrack): addTrack would recycle the m-line of a departed peer's ended track
                self.sub.addTransceiver(relay.subscribe(t), direction="sendonly")
            self.pending_tracks = []
            await self.sub.setLocalDescription(await self.sub.createOffer())
            self.answer_fut = asyncio.get_running_loop().create_future()
            await self.send(type="subscriber_offer", sdp=self.sub.localDescription.sdp)
            sdp = await asyncio.wait_for(self.answer_fut, 15)
            await self.sub.setRemoteDescription(RTCSessionDescription(sdp=sdp, type="answer"))

    async def close(self):
        for pc in (self.pub, self.sub):
            if pc:
                await pc.close()


async def broadcast(room, exclude, **m):
    for p in list(rooms.get(room, {}).values()):
        if p is not exclude:
            await p.send(**m)


async def leave(peer: Peer):
    r = rooms.get(peer.room, {})
    if r.get(peer.pid) is peer:
        del r[peer.pid]
        await broadcast(peer.room, peer, type="peer_left", peer_id=peer.pid)
        if not r:
            rooms.pop(peer.room, None)
    await peer.close()


async def handler(ws):
    peer = None
    queue: asyncio.Queue = asyncio.Queue()

    async def reader():
        # subscriber answers are resolved here so a handler awaiting one can't deadlock the loop
        try:
            async for raw in ws:
                try:
                    m = json.loads(raw)
                    if (isinstance(m, dict) and m.get("type") == "subscriber_answer" and peer
                            and peer.answer_fut and not peer.answer_fut.done()):
                        peer.answer_fut.set_result(m["sdp"])
                        continue
                except Exception:
                    pass
                queue.put_nowait(raw)
        except Exception:
            pass          # abrupt disconnect
        finally:
            queue.put_nowait(None)

    async def raws():
        while (raw := await queue.get()) is not None:
            yield raw

    rd = asyncio.create_task(reader())
    try:
        async for raw in raws():
            try:
                msg = json.loads(raw)
                assert isinstance(msg, dict)
            except Exception:
                await ws.send(json.dumps({"type": "error", "message": "bad json"}))
                continue
            t = msg.get("type")
            try:
                if t == "join":
                    if peer:
                        await peer.send(type="error", message="already joined")
                        continue
                    room, pid = msg.get("room"), msg.get("peer_id")
                    if not isinstance(room, str) or not isinstance(pid, str) or not room or len(room) > 256:
                        await ws.send(json.dumps({"type": "error", "message": "bad room/peer_id"}))
                        continue
                    if pid in rooms.get(room, {}):
                        await ws.send(json.dumps({"type": "error", "message": "duplicate peer_id"}))
                        continue
                    peer = Peer(ws, room, pid)
                    async with room_lock(room):
                        existing = list(rooms.setdefault(room, {}).values())
                        peer.pending_tracks = [t for p in existing for t in p.tracks]
                        rooms[room][pid] = peer
                        await peer.send(type="joined", peer_id=pid, peers=[{"peer_id": p.pid} for p in existing])
                        await broadcast(room, peer, type="peer_joined", peer_id=pid)
                        await peer.renegotiate(initial=True)
                elif peer is None:
                    await ws.send(json.dumps({"type": "error", "message": "join first"}))
                elif t == "publisher_offer":
                    peer.pub = pc = RTCPeerConnection(RTCConfiguration(iceServers=[]))

                    @pc.on("track")
                    def on_track(track, peer=peer):
                        peer.tracks.append(track)
                        for other in rooms.get(peer.room, {}).values():
                            if other is not peer:
                                other.pending_tracks.append(track)

                    @pc.on("datachannel")
                    def on_dc(ch, peer=peer):
                        @ch.on("message")
                        def on_msg(data):
                            for other in rooms.get(peer.room, {}).values():
                                if other is not peer and other.dc_out.readyState == "open":
                                    other.dc_out.send(data)

                    async with room_lock(peer.room):
                        await pc.setRemoteDescription(RTCSessionDescription(sdp=msg["sdp"], type="offer"))
                        await pc.setLocalDescription(await pc.createAnswer())
                        await peer.send(type="publisher_answer", sdp=pc.localDescription.sdp)
                        for other in list(rooms.get(peer.room, {}).values()):
                            if other is not peer and other.pending_tracks:
                                await other.renegotiate()
                elif t == "subscriber_answer":
                    if peer.answer_fut and not peer.answer_fut.done():
                        peer.answer_fut.set_result(msg["sdp"])
                elif t == "leave":
                    await leave(peer)
                    peer = None
                elif t == "ping":
                    await peer.send(type="pong", id=msg.get("id"))
                elif t in ("mute", "candidate"):
                    pass
                else:
                    await peer.send(type="error", message=f"unknown type {t}")
            except Exception as e:
                log.exception("handler error")
                await ws.send(json.dumps({"type": "error", "message": str(e)}))
    finally:
        rd.cancel()
        if peer:
            await leave(peer)


async def main(host, port):
    async with websockets.serve(handler, host, port, max_size=2 ** 20):
        log.warning("mock SFU on ws://%s:%d/ws", host, port)
        await asyncio.Future()


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("--host", default="127.0.0.1")
    ap.add_argument("--port", type=int, default=8080)
    a = ap.parse_args()
    logging.basicConfig(level=logging.WARNING)
    logging.getLogger("aioice").setLevel(logging.ERROR)
    logging.getLogger("aiortc").setLevel(logging.ERROR)
    asyncio.run(main(a.host, a.port))
