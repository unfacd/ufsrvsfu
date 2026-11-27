"use strict";

window.runProbe = async settings => {
    function assert(condition, message) {
        if (!condition) throw new Error(message);
    }

    async function post(path, status, body, grant) {
        const headers = {};
        if (grant !== undefined) headers.Authorization = `Bearer ${grant}`;
        if (body !== undefined) headers["Content-Type"] = "application/json";
        const response = await fetch(path, {
            method: "POST", headers, signal: AbortSignal.timeout(8000),
            body: body === undefined ? undefined : JSON.stringify(body),
        }).catch(error => { throw new Error(`${path}: ${error.message}`); });
        const result = await response.json();
        assert(response.status === status, `${path} returned ${response.status}, expected ${status}: ${result.error}`);
        return result;
    }

    async function waitFor(probe, label) {
        const deadline = performance.now() + 12000;
        while (performance.now() < deadline) {
            const result = await probe();
            if (result) return result;
            await new Promise(resolve => setTimeout(resolve, 100));
        }
        throw new Error(`Timed out during ${label}`);
    }

    const { conferenceId, grant, sfuUrl } = await post("/v1/sfu/signalling/grant", 200);
    const payload = grant.split(".")[1].replace(/-/g, "+").replace(/_/g, "/");
    const claims = JSON.parse(atob(payload));
    assert(sfuUrl === settings.origin && claims.iss === settings.issuer && claims.aud === settings.audience,
        "Grant did not use configured issuer, audience and origin");
    const create = { role: "publisher", idempotencyKey: crypto.randomUUID() };
    const sessions = `/v1/sfu/signaling/conferences/${conferenceId}/sessions`;
    const { sessionId, nextRevision } = await post(sessions, 201, create, grant);
    assert(nextRevision === 1, "Expected initial revision 1");
    const path = `/v1/sfu/signaling/sessions/${sessionId}/offers`;
    const peer = new RTCPeerConnection({ bundlePolicy: "max-bundle" });
    const audio = new AudioContext();
    const oscillator = audio.createOscillator();
    const destination = audio.createMediaStreamDestination();
    oscillator.connect(destination);
    oscillator.start();
    const canvas = document.createElement("canvas");
    canvas.width = 320;
    canvas.height = 180;
    const context = canvas.getContext("2d");
    let frame = 0;
    const timer = setInterval(() => {
        context.fillStyle = frame++ % 2 ? "#173e62" : "#1c6953";
        context.fillRect(0, 0, 320, 180);
    }, 66);
    const video = canvas.captureStream(15).getVideoTracks()[0];

    try {
        await audio.resume();
        const mic = peer.addTransceiver(destination.stream.getAudioTracks()[0], { direction: "sendonly" });
        const camera = peer.addTransceiver(video, { direction: "sendonly" });
        await peer.setLocalDescription(await peer.createOffer());
        await waitFor(() => peer.iceGatheringState === "complete" &&
            /^a=candidate:/m.test(peer.localDescription.sdp), "ICE gathering");

        const body = { type: "offer", revision: 1, sdp: peer.localDescription.sdp, subscriptions: {} };
        await post(path, 401, body);
        const { grant: otherGrant } = await post("/v1/sfu/signalling/grant", 200);
        await post(path, 404, body, otherGrant);
        await post(path, 400, { ...body, subscriptions: { [camera.mid]: "invalid" } }, grant);
        await post(path, 400, { ...body, sdp: body.sdp.replace(/^a=candidate:.*\r?\n/gm, "") }, grant);
        await post(path, 400, { ...body, sdp: body.sdp.replace("a=sendonly", "a=sendrecv") }, grant);
        await post(path, 400, { ...body, sdp: body.sdp.replace(/^a=rtcp-mux\r?\n/m, "") }, grant);
        await post(path, 409, { ...body, revision: 2 }, grant);

        const [answer, retry] = await Promise.all([post(path, 200, body, grant), post(path, 200, body, grant)]);
        assert(answer.type === "answer" && answer.revision === 1 && retry.sdp === answer.sdp, "Answer retry changed");
        assert(answer.sdp.includes(`a=group:BUNDLE ${mic.mid} ${camera.mid}\r\n`), "BUNDLE MID order changed");
        assert((answer.sdp.match(/^a=recvonly\r?$/gm) || []).length === 2, "Both sections must receive");
        assert(/^a=ice-lite\r?$/m.test(answer.sdp), "ICE-lite missing");
        const offeredVideo = body.sdp.match(/^a=rtpmap:(\d+) VP8\/90000\r?$/mi)?.[1];
        const answeredVideo = answer.sdp.match(/^a=rtpmap:(\d+) VP8\/90000\r?$/mi)?.[1];
        assert(offeredVideo && answeredVideo === offeredVideo, "VP8 payload type changed");
        const audioLevel = sdp => sdp.match(/^a=extmap:(\d+)(?:\/\w+)? urn:ietf:params:rtp-hdrext:ssrc-audio-level(?:[ \t][^\r\n]*)?\r?$/m)?.[1];
        const offeredLevelId = audioLevel(body.sdp);
        assert(offeredLevelId && audioLevel(answer.sdp) === offeredLevelId, "Answer lost the publisher audio-level mapping");
        const mixed = /^a=extmap-allow-mixed\r?$/m;
        assert(!mixed.test(body.sdp) || mixed.test(answer.sdp), "Answer lost the offered mixed extension support");

        await peer.setRemoteDescription({ type: answer.type, sdp: answer.sdp });
        await waitFor(() => peer.connectionState === "connected", "ICE and DTLS");
        const sent = await waitFor(async () => {
            const reports = [...(await peer.getStats()).values()];
            const audio = reports.find(r => r.type === "outbound-rtp" && r.kind === "audio" && r.packetsSent > 5);
            const video = reports.find(r => r.type === "outbound-rtp" && r.kind === "video" && r.packetsSent > 5);
            return audio && video && { audio: audio.packetsSent, video: video.packetsSent };
        }, "Opus and VP8 RTP");
        await post(path, 409, { ...body, sdp: body.sdp.replace("s=-", "s=changed") }, grant);
        await post(path, 404, body, otherGrant);
        return { status: "PASS", mids: [mic.mid, camera.mid], videoPt: Number(answeredVideo),
            audioLevelExtensionId: Number(offeredLevelId), sent };
    } finally {
        clearInterval(timer);
        video.stop();
        oscillator.stop();
        peer.close();
        await audio.close();
    }
};
