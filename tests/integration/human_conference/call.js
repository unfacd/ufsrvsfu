"use strict";

const seat = location.hash.slice(1);
const el = id => document.getElementById(id);
const status = el("status");
const controls = ["mic", "camera", "leave"].map(el);
let localStream, publisher, subscriber, monitor;
let active = false;
const pause = ms => new Promise(resolve => setTimeout(resolve, ms));

async function api(path, method = "GET", body) {
    const headers = {"X-Conference-Seat": seat};
    if (body !== undefined) headers["Content-Type"] = "application/json";
    const response = await fetch(path, {
        method, headers, body: body === undefined ? undefined : JSON.stringify(body),
        signal: AbortSignal.timeout(12000),
    });
    const result = response.status === 204 ? null : await response.json();
    if (!response.ok) throw new Error(result?.error || `${path} returned ${response.status}`);
    return result;
}

async function release(session) {
    if (!session) return;
    session.peer.close();
    await api(`/api/sessions/${session.id}`, "DELETE");
}

async function negotiate(role, prepare) {
    const {sessionId: id} = await api("/api/sessions", "POST", {role});
    const peer = new RTCPeerConnection({bundlePolicy: "max-bundle"});
    const session = {peer, id};
    try {
        const bindings = prepare(peer);
        await peer.setLocalDescription(await peer.createOffer());
        for (let i = 0; ; ++i) {
            if (peer.iceGatheringState === "complete" &&
                /^a=candidate:.* udp /mi.test(peer.localDescription.sdp)) break;
            if (i >= 100) throw new Error("ICE candidate gathering timed out.");
            await pause(100);
        }
        const answer = await api(`/api/sessions/${id}/offers`, "POST", {
            type: "offer", revision: 1, sdp: peer.localDescription.sdp,
            subscriptions: Object.fromEntries(bindings.map(([t, id]) => [t.mid, id])),
        });
        await peer.setRemoteDescription({type: answer.type, sdp: answer.sdp});
        return session;
    } catch (error) {
        await release(session).catch(() => {});
        throw error;
    }
}

async function showRemote() {
    try {
        await el("remote").play();
        el("play").hidden = true;
    } catch {
        el("play").hidden = false;
    }
}

async function watchPublications() {
    let selection = "";
    while (active) {
        const {publications} = await api("/api/publications");
        if (!active) break;
        const next = publications.map(p => p.publicationId).sort().join(",");
        if (next !== selection) {
            await release(subscriber);
            subscriber = null;
            el("remote").srcObject = null;
            if (next && active) {
                const stream = new MediaStream();
                el("remote").srcObject = stream;
                subscriber = await negotiate("subscriber", peer => {
                    peer.ontrack = ({track}) => {
                        stream.addTrack(track);
                        track.onunmute = showRemote;
                    };
                    return publications.map(p => [peer.addTransceiver(p.kind, {direction: "recvonly"}), p.publicationId]);
                });
            }
            selection = next;
        }

        const outbound = publisher.peer.connectionState;
        const inbound = subscriber?.peer.connectionState;
        status.textContent = inbound ? `Sending: ${outbound} · Receiving: ${inbound}` :
            `Sending: ${outbound} · Waiting for the other participant`;
        await pause(500);
    }
}

function stopCamera() {
    for (const track of localStream?.getTracks() || []) track.stop();
    localStream = null;
    el("local").srcObject = null;
}

function setTrack(kind, button, enabledLabel, disabledLabel) {
    const track = localStream?.getTracks().find(t => t.kind === kind);
    if (!track) return;
    track.enabled = !track.enabled;
    button.textContent = track.enabled ? enabledLabel : disabledLabel;
}

el("join").onclick = async () => {
    el("join").disabled = true;
    status.textContent = "Opening camera and microphone…";
    try {
        if (!navigator.mediaDevices) throw new Error("Camera and microphone require localhost or trusted HTTPS.");
        localStream = await navigator.mediaDevices.getUserMedia({audio: true, video: true});
        el("local").srcObject = localStream;
        publisher = await negotiate("publisher", peer => {
            for (const track of localStream.getTracks()) peer.addTransceiver(track, {direction: "sendonly"});
            return [];
        });
        el("mic").textContent = "Mute microphone";
        el("camera").textContent = "Turn camera off";
        controls.forEach(button => { button.disabled = false; });
        active = true;
        monitor = watchPublications().catch(error => { status.textContent = error.message; });
    } catch (error) {
        stopCamera();
        status.textContent = error.message;
        el("join").disabled = false;
    }
};

el("mic").onclick = () => setTrack("audio", el("mic"), "Mute microphone", "Unmute microphone");
el("camera").onclick = () => setTrack("video", el("camera"), "Turn camera off", "Turn camera on");
el("play").onclick = showRemote;
el("leave").onclick = async () => {
    active = false;
    controls.forEach(button => { button.disabled = true; });
    stopCamera();
    status.textContent = "Leaving…";
    await monitor;
    const results = await Promise.allSettled([release(publisher), release(subscriber)]);
    publisher = subscriber = null;
    el("remote").srcObject = null;
    el("play").hidden = true;
    const failure = results.find(result => result.status === "rejected");
    status.textContent = failure ? `Left locally. SFU release: ${failure.reason.message}` : "Left conference";
    el("join").disabled = false;
};

api("/api/seat").then(({name}) => {
    status.textContent = `Joining as ${name}`;
    el("join").disabled = false;
}).catch(error => { status.textContent = error.message; });
