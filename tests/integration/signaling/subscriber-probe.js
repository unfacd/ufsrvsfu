"use strict";

window.runProbe = async grants => {
    function assert(condition, message) {
        if (!condition) throw new Error(message);
    }

    async function request(path, expected, grant, body) {
        const headers = grant ? { Authorization: `Bearer ${grant}` } : {};
        if (body !== undefined) headers["Content-Type"] = "application/json";
        const response = await fetch(path, {
            method: body === undefined ? "GET" : "POST",
            headers, body: body === undefined ? undefined : JSON.stringify(body),
        });
        const result = await response.json();
        assert(response.status === expected, `${path} returned ${response.status}, expected ${expected}: ${result.error}`);
        return result;
    }

    async function closeSession(id, expected, grant) {
        const headers = grant ? { Authorization: `Bearer ${grant}` } : {};
        const response = await fetch(`/v1/sfu/signaling/sessions/${id}`, { method: "DELETE", headers });
        assert(response.status === expected, `DELETE returned ${response.status}, expected ${expected}`);
        if (expected === 204) {
            assert(await response.text() === "", "204 included a response body");
            assert(!response.headers.has("Content-Length") && !response.headers.has("Transfer-Encoding"),
                "204 included framing headers");
        }
    }

    async function waitFor(check, label) {
        const deadline = performance.now() + 12000;
        while (performance.now() < deadline) {
            const result = await check();
            if (result) return result;
            await new Promise(resolve => setTimeout(resolve, 100));
        }
        throw new Error(`Timed out during ${label}`);
    }

    async function prepare(peer, adjust = sdp => sdp, options = {}) {
        const offer = await peer.createOffer(options);
        await peer.setLocalDescription({ type: "offer", sdp: adjust(offer.sdp) });
        await waitFor(() => peer.iceGatheringState === "complete" &&
            /^a=candidate:/m.test(peer.localDescription.sdp), "ICE gathering");
        return { type: "offer", revision: 1, sdp: peer.localDescription.sdp, subscriptions: {} };
    }

    function videoPt(sdp) {
        return sdp.match(/^a=rtpmap:(\d+) VP8\/90000\r?$/mi)?.[1];
    }

    const root = "/v1/sfu/signaling";
    const conference = `${root}/conferences/public-probe`;
    const other = `${root}/conferences/other-room`;
    const session = (base, role, key, grant) =>
        request(`${base}/sessions`, 201, grant, { role, idempotencyKey: key });
    const offerPath = id => `${root}/sessions/${id}/offers`;
    const { sessionId: aliceId } = await session(conference, "publisher", "alice", grants.valid);
    const { sessionId: bobId } = await session(conference, "subscriber", "bob", grants.join);
    assert((await session(conference, "subscriber", "bob", grants.join)).sessionId === bobId, "subscriber retry changed");
    await request(`${conference}/sessions`, 409, grants.valid, { role: "subscriber", idempotencyKey: "alice" });
    await request(`${conference}/sessions`, 403, grants.join, { role: "publisher", idempotencyKey: "bob-publish" });
    const { sessionId: bobPublisher } = await session(conference, "publisher", "bob-publish", grants.joinPublisher);
    assert(bobPublisher !== bobId, "Bob's publishing session must be separate");
    await request(`${conference}/publications`, 403, grants.limited);
    assert((await request(`${conference}/publications`, 200, grants.join)).publications.length === 0,
        "Publication became visible before shard admission");

    const alice = new RTCPeerConnection({ bundlePolicy: "max-bundle" });
    const bob = new RTCPeerConnection({ bundlePolicy: "max-bundle" });
    const audio = new AudioContext();
    const oscillator = audio.createOscillator();
    const audioStream = audio.createMediaStreamDestination();
    oscillator.connect(audioStream);
    oscillator.start();
    const canvas = document.createElement("canvas");
    canvas.width = 320;
    canvas.height = 180;
    const drawing = canvas.getContext("2d");
    let frame = 0;
    const timer = setInterval(() => {
        drawing.fillStyle = frame++ % 2 ? "#173e62" : "#1c6953";
        drawing.fillRect(0, 0, 320, 180);
    }, 66);
    const video = canvas.captureStream(15).getVideoTracks()[0];

    try {
        await audio.resume();
        const mic = alice.addTransceiver(audioStream.stream.getAudioTracks()[0], { direction: "sendonly" });
        const camera = alice.addTransceiver(video, { direction: "sendonly" });
        const aliceOffer = await prepare(alice);
        const aliceAnswer = await request(offerPath(aliceId), 200, grants.valid, aliceOffer);
        await alice.setRemoteDescription({ type: aliceAnswer.type, sdp: aliceAnswer.sdp });

        const { publications } = await request(`${conference}/publications`, 200, grants.join);
        const audioPublication = publications.find(p => p.kind === "audio");
        const videoPublication = publications.find(p => p.kind === "video");
        assert(publications.length === 2 && audioPublication && videoPublication &&
            publications.every(p => p.publisherId === "test-user"), "Discovery did not identify Alice's two tracks");
        assert(audioPublication.publicationId !== videoPublication.publicationId, "Publication IDs collided");
        assert(JSON.stringify(publications) === JSON.stringify((await request(
            `${conference}/publications`, 200, grants.join)).publications), "Publication IDs changed on retry");

        const screen = bob.addTransceiver("video", { direction: "recvonly" });
        const speaker = bob.addTransceiver("audio", { direction: "recvonly" });
        // Offer only VP8 and give it a different PT to verify the subscriber rewrite.
        screen.setCodecPreferences(RTCRtpReceiver.getCapabilities("video").codecs.filter(c =>
            c.mimeType.toLowerCase() === "video/vp8"));
        const publisherPt = Number(videoPt(aliceAnswer.sdp));
        const subscriberPt = publisherPt === 125 ? 126 : 125;
        const rewriteVideo = sdp => {
            const old = videoPt(sdp);
            return sdp.split(/(?=^m=)/m).map(section => {
                if (!section.startsWith("m=video ")) return section;
                return section.replace(/^m=video .*$/m, line => {
                    const fields = line.trimEnd().split(" ");
                    return fields.map((field, i) => i >= 3 && field === old ? subscriberPt : field).join(" ");
                }).replace(new RegExp(`^a=(rtpmap|fmtp|rtcp-fb):${old}(?= )`, "gm"), `a=$1:${subscriberPt}`);
            }).join("");
        };
        const bobOffer = await prepare(bob, rewriteVideo);
        bobOffer.subscriptions = { [screen.mid]: videoPublication.publicationId, [speaker.mid]: audioPublication.publicationId };

        const { sessionId: foreign } = await session(other, "subscriber", "foreign", grants.otherRoom);
        assert((await request(`${other}/publications`, 200, grants.otherRoom)).publications.length === 0, "Cross-room discovery");
        await request(offerPath(foreign), 404, grants.otherRoom, bobOffer);
        await request(offerPath(bobId), 404, grants.valid, bobOffer);
        await request(offerPath(bobId), 400, grants.join, { ...bobOffer, subscriptions: {} });
        await request(offerPath(bobId), 400, grants.join, { ...bobOffer,
            subscriptions: { [screen.mid]: audioPublication.publicationId, [speaker.mid]: videoPublication.publicationId } });

        const answer = await request(offerPath(bobId), 200, grants.join, bobOffer);
        const reordered = { ...bobOffer, subscriptions: { [speaker.mid]: audioPublication.publicationId,
            [screen.mid]: videoPublication.publicationId } };
        assert((await request(offerPath(bobId), 200, grants.join, reordered)).sdp === answer.sdp, "Answer retry changed");
        await request(offerPath(bobId), 409, grants.join, { ...bobOffer, subscriptions: {} });
        assert(answer.type === "answer" && answer.revision === 1 && Number(videoPt(answer.sdp)) === subscriberPt,
            "Incorrect subscriber answer");
        assert(screen.mid !== camera.mid && mic.mid !== speaker.mid, "Probe requires different MIDs");
        assert((answer.sdp.match(/^a=sendonly\r?$/gm) || []).length === 2, "SFU must send both selected tracks");
        const result = new MediaStream();
        bob.ontrack = event => result.addTrack(event.track);
        const element = document.createElement("video");
        element.srcObject = result;
        element.autoplay = true;
        element.muted = true;
        document.body.append(element);
        await bob.setRemoteDescription({ type: answer.type, sdp: answer.sdp });
        await waitFor(() => alice.connectionState === "connected" && bob.connectionState === "connected", "ICE and DTLS");
        const received = await waitFor(async () => {
            const stats = [...(await bob.getStats()).values()];
            const a = stats.find(r => r.type === "inbound-rtp" && r.kind === "audio" && r.packetsReceived > 5);
            const v = stats.find(r => r.type === "inbound-rtp" && r.kind === "video" && r.framesDecoded > 0);
            return a && v && { audioPackets: a.packetsReceived, videoFrames: v.framesDecoded };
        }, "Bob's selected audio and video");

        async function inbound(kind) {
            const reports = [...(await bob.getStats()).values()];
            return reports.filter(report => report.type === "inbound-rtp" && report.kind === kind)
                .sort((a, b) => b.packetsReceived - a.packetsReceived);
        }

        async function selectedIce() {
            const stats = await bob.getStats();
            const transport = [...stats.values()].find(report => report.type === "transport" && report.selectedCandidatePairId);
            const pair = stats.get(transport?.selectedCandidatePairId);
            return { id: pair?.id, state: pair?.state, ufrag: stats.get(pair?.remoteCandidateId)?.usernameFragment };
        }

        async function negotiate(revision, subscriptions, options) {
            const offer = await prepare(bob, rewriteVideo, options);
            offer.revision = revision;
            offer.subscriptions = subscriptions;
            let response;
            try {
                response = await request(offerPath(bobId), 200, grants.join, offer);
            } catch (error) {
                const shape = offer.sdp.split(/\r?\n/).filter(line =>
                    /^(m=|a=(group:BUNDLE|mid:|extmap:|sendonly|recvonly|inactive|rtcp-mux|setup:))/.test(line));
                throw new Error(`Revision ${revision}: ${error.message}\n${shape.join("\n")}`);
            }
            assert(response.revision === revision, "Answer revision mismatch");
            assert((await request(offerPath(bobId), 200, grants.join, offer)).sdp === response.sdp,
                "Revision retry returned a different answer");
            await bob.setRemoteDescription({ type: response.type, sdp: response.sdp });
            return response.sdp;
        }

        const originalVideo = (await inbound("video"))[0];
        const originalAudio = (await inbound("audio"))[0];
        const checkVideo = async packets => waitFor(async () => {
            const video = (await inbound("video"))[0];
            return video?.ssrc === originalVideo.ssrc && video.packetsReceived > packets && video;
        }, "video on its original SSRC");
        const audioOnlyInactive = { [screen.mid]: videoPublication.publicationId };

        await request(offerPath(bobId), 404, grants.join, { ...bobOffer, revision: 2,
            subscriptions: { ...bobOffer.subscriptions, [screen.mid]: "0".repeat(32) } });
        await request(offerPath(bobId), 400, grants.join, { ...bobOffer, revision: 2,
            sdp: bobOffer.sdp.replace(/^a=ice-ufrag:[^\r\n]+/gm, "a=ice-ufrag:changedOnly") });
        const afterRejection = await checkVideo(originalVideo.packetsReceived);

        speaker.direction = "inactive";
        const removed = await negotiate(2, audioOnlyInactive);
        assert(/^a=inactive\r?$/m.test(removed), "Audio section did not become inactive");
        const anchor = await checkVideo(afterRejection.packetsReceived);
        const quiet = (await inbound("audio"))[0]?.packetsReceived;
        await checkVideo(anchor.packetsReceived + 8);
        assert((await inbound("audio"))[0]?.packetsReceived === quiet, "Inactive audio continued to receive RTP");
        await request(offerPath(bobId), 409, grants.join, bobOffer);

        speaker.direction = "recvonly";
        await negotiate(3, bobOffer.subscriptions);
        await waitFor(async () => (await inbound("audio")).find(report =>
            report.ssrc !== originalAudio.ssrc && report.packetsReceived > 0), "restored audio on a fresh SSRC");
        const beforeRestart = await checkVideo(anchor.packetsReceived);
        const previousIce = await selectedIce();
        const restart = await negotiate(4, bobOffer.subscriptions, { iceRestart: true });
        const iceUfrag = sdp => sdp.match(/^a=ice-ufrag:(\S+)\r?$/m)?.[1];
        assert(iceUfrag(restart) && iceUfrag(restart) !== iceUfrag(removed), "ICE credentials did not change");
        await waitFor(async () => {
            const ice = await selectedIce();
            return ice.state === "succeeded" && (ice.ufrag === iceUfrag(restart) || ice.id !== previousIce.id);
        }, "nomination of the restarted ICE generation");
        await checkVideo(beforeRestart.packetsReceived);

        await closeSession(aliceId, 401);
        await closeSession(aliceId, 404, grants.join);
        await closeSession(aliceId, 404, grants.otherRoom);
        assert((await request(`${conference}/publications`, 200, grants.join)).publications.length === 2,
            "Unauthorized release changed discovery");
        await Promise.all([closeSession(aliceId, 204, grants.valid), closeSession(aliceId, 204, grants.valid)]);
        assert((await request(`${conference}/publications`, 200, grants.join)).publications.length === 0,
            "Released publisher was still discoverable");
        await request(offerPath(aliceId), 404, grants.valid, aliceOffer);
        await closeSession(aliceId, 404, grants.join);

        await closeSession(bobId, 204, grants.join);
        await closeSession(bobId, 204, grants.join);
        await closeSession(bobPublisher, 204, grants.joinPublisher);
        await closeSession(foreign, 204, grants.otherRoom);
        await request(`${conference}/publications`, 404, grants.join);

        return { status: "PASS", acknowledgedTeardown: true, revisions: [1, 2, 3, 4],
            iceRestartKeptVideoSsrc: true, publisherVideo: { mid: camera.mid, pt: publisherPt },
            subscriberVideo: { mid: screen.mid, pt: subscriberPt }, received };
    } finally {
        clearInterval(timer);
        video.stop();
        oscillator.stop();
        bob.close();
        alice.close();
        await audio.close();
    }
};
