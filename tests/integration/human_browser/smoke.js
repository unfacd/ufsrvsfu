"use strict";

window.runProbe = async settings => {
    const view = document.querySelector("video");
    const waitFor = async (check, label) => {
        for (let i = 0; i < 120; ++i) {
            const result = await check();
            if (result) return result;
            await new Promise(resolve => setTimeout(resolve, 100));
        }
        throw new Error(`${label}: ${document.querySelector("#status").textContent}`);
    };

    async function inbound() {
        if (!peer || peer.connectionState !== "connected") return;
        const stats = await peer.getStats();
        const reports = [...stats.values()];
        const audio = reports.find(r => r.type === "inbound-rtp" && r.kind === "audio");
        const video = reports.find(r => r.type === "inbound-rtp" && r.kind === "video");
        if (!audio?.packetsReceived || !video?.framesDecoded) return;
        const transport = reports.find(r => r.type === "transport" && r.selectedCandidatePairId);
        const pair = stats.get(transport?.selectedCandidatePairId);
        return {audio, video, candidate: stats.get(pair?.remoteCandidateId)};
    }

    document.querySelector("#join").click();
    try {
        const first = await waitFor(inbound, "Initial playback");
        const before = view.currentTime;
        document.querySelector("#restart").click();
        const after = await waitFor(async () => {
            if (revision !== 2 || view.currentTime <= before + 0.25) return;
            return inbound();
        }, "Playback after ICE restart");
        if (after.video.ssrc !== first.video.ssrc) throw new Error("Video SSRC changed during ICE restart");
        if (settings?.mediaAddress && after.candidate?.address !== settings.mediaAddress)
            throw new Error(`Unexpected selected candidate ${after.candidate?.address}`);

        document.querySelector("#leave").click();
        await waitFor(() => document.querySelector("#status").textContent === "Left conference", "Release");
        return {status: "PASS", revisions: [1, 2], width: first.video.frameWidth, height: first.video.frameHeight,
            remote: after.candidate?.address, port: after.candidate?.port, videoSsrcPreserved: true,
            released: true};
    } finally {
        if (session) await release().catch(() => {});
    }
};
