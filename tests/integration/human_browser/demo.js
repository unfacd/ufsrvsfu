"use strict";
const view = document.querySelector("video");
const status = document.querySelector("#status");
const [join, audioButton, restart, leave] = ["join","audio","restart","leave"].map(id => document.getElementById(id));
const pause = ms => new Promise(resolve => setTimeout(resolve, ms));
let peer, session, revision = 0, subscriptions, heartbeat;
async function api(path, method = "GET", payload) {
    const r = await fetch(path, {
        method, signal: AbortSignal.timeout(15000),
        headers: payload ? {"Content-Type":"application/json"} : {},
        body: payload ? JSON.stringify(payload) : undefined,
    });
    const body = r.status === 204 ? null : await r.json();
    if (!r.ok) throw new Error(`${path}: ${r.status} ${body?.error || ""}`);
    return body;
}
async function open(role) {
    ({sessionId: session} = await api("/api/sessions", "POST", {role, idempotencyKey: crypto.randomUUID()}));
    peer = new RTCPeerConnection({bundlePolicy:"max-bundle"});
}
async function offer(iceRestart = false) {
    await peer.setLocalDescription(await peer.createOffer({iceRestart}));
    for (let i = 0; ; ++i) {
        const gathered = peer.localDescription.sdp;
        if (peer.iceGatheringState === "complete" && /^a=candidate:.* udp /mi.test(gathered)) break;
        if (i >= 100) throw new Error("ICE gathering timed out");
        await pause(100);
    }
    const next = revision + 1;
    const answer = await api(`/api/sessions/${session}/offers`, "POST", {
        type:"offer", sdp:peer.localDescription.sdp, revision:next,
        subscriptions:Object.fromEntries((subscriptions || []).map(([track, pub]) => [track.mid,pub])),
    });
    await peer.setRemoteDescription({type:"answer", sdp:answer.sdp});
    revision = next;
}
async function publish() {
    await open("publisher");
    const canvas = document.createElement("canvas");
    canvas.width = 960; canvas.height = 540;
    const draw = canvas.getContext("2d");
    let frame = 0;
    const paint = () => {
        frame++;
        draw.fillStyle = "#132c45"; draw.fillRect(0,0,960,540);
        const x = 48 + ((frame * 9) % 820);
        draw.fillStyle = "#41e1c2"; draw.fillRect(x,340,90,120);
        draw.fillStyle = "#fff"; draw.font = "bold 64px sans-serif";
        draw.fillText("SFU live feed",48,125);
        draw.font = "42px monospace";
        draw.fillText(new Date().toISOString().slice(11,23) + " UTC",48,212);
        draw.fillText(`Frame ${frame}`,48,283);
    };
    paint(); setInterval(paint, 66);
    const audio = new AudioContext();
    await audio.resume();
    const osc = audio.createOscillator();
    osc.frequency.value = 440;
    const gain = audio.createGain(); gain.gain.value = 0.035;
    const out = audio.createMediaStreamDestination();
    osc.connect(gain).connect(out); osc.start();
    peer.addTransceiver(out.stream.getAudioTracks()[0], {direction:"sendonly"});
    peer.addTransceiver(canvas.captureStream(15).getVideoTracks()[0], {direction:"sendonly"});
    await offer();
    for (;;) {
        const stats = [...(await peer.getStats()).values()].filter(s => s.type === "outbound-rtp");
        await api("/publisher-status", "POST", {state:peer.connectionState, frame, packets:Object.fromEntries(stats.map(s => [s.kind,s.packetsSent]))});
        await pause(1000);
    }
}
async function showStats() {
    if (!peer) return;
    const stats = [...(await peer.getStats()).values()].filter(s => s.type === "inbound-rtp");
    status.textContent = `Connection ${peer.connectionState} · revision ${revision}` +
      stats.map(s => `\n${s.kind}: ${s.packetsReceived} packets${s.framesDecoded === undefined ? "" : `, ${s.framesDecoded} frames`}`).join("");
}
async function release() {
    clearInterval(heartbeat);
    if (peer) peer.close();
    peer = null;
    view.srcObject = null;
    const active = session;
    session = null;
    revision = 0;
    restart.disabled = leave.disabled = audioButton.disabled = true;
    if (active) await api(`/api/sessions/${active}`, "DELETE");
    join.disabled = false;
}
join.onclick = async () => {
    join.disabled = true;
    status.textContent = "Joining…";
    try {
        const {publications} = await api("/api/publications");
        if (!publications.some(p => p.kind === "video")) throw new Error("Publisher isn't ready yet.");
        await open("subscriber");
        const stream = new MediaStream();
        view.srcObject = stream;
        peer.ontrack = ({track}) => {stream.addTrack(track); view.play().catch(() => {});};
        subscriptions = publications.map(p => [peer.addTransceiver(p.kind,{direction:"recvonly"}),p.publicationId]);
        await offer();
        await showStats();
        heartbeat = setInterval(showStats, 500);
        restart.disabled = leave.disabled = audioButton.disabled = false;
    } catch (error) {
        await release().catch(() => {});
        status.textContent = error.message;
        join.disabled = false;
    }
};
audioButton.onclick = () => {
    view.muted = !view.muted;
    audioButton.textContent = view.muted ? "Unmute tone" : "Mute tone";
    view.play().catch(() => {});
};
restart.onclick = async () => {
    restart.disabled = leave.disabled = true;
    try {
        await offer(true);
        await showStats();
    } catch (error) {
        if (peer.signalingState === "have-local-offer") await peer.setLocalDescription({type:"rollback"}).catch(() => {});
        status.textContent = error.message;
    }
    finally { restart.disabled = leave.disabled = false; }
};
leave.onclick = async () => {
    try { await release(); status.textContent = "Left conference"; }
    catch (error) {status.textContent = error.message; join.disabled = false;}
};
if (location.pathname === "/publisher") publish().catch(error => api("/publisher-status", "POST", {state:"error",error:error.message}));
