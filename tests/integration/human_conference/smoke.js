"use strict";

window.runProbe = async () => {
    const waitFor = async (check, label) => {
        for (let i = 0; i < 200; ++i) {
            const result = await check();
            if (result) return result;
            await new Promise(resolve => setTimeout(resolve, 100));
        }
        throw new Error(`${label}: ${document.querySelector("#status").textContent}`);
    };

    const join = document.querySelector("#join");
    await waitFor(() => !join.disabled, "Invitation");
    const seat = document.querySelector("#status").textContent;
    const start = performance.now();
    join.click();
    const media = await waitFor(async () => {
        if (publisher?.peer.connectionState !== "connected" || subscriber?.peer.connectionState !== "connected") return;
        const received = [...(await subscriber.peer.getStats()).values()];
        const sent = [...(await publisher.peer.getStats()).values()];
        const audio = received.find(r => r.type === "inbound-rtp" && r.kind === "audio");
        const video = received.find(r => r.type === "inbound-rtp" && r.kind === "video");
        const sending = ["audio", "video"].every(kind =>
            sent.some(r => r.type === "outbound-rtp" && r.kind === kind && r.packetsSent > 5));
        if (sending && audio?.packetsReceived > 5 && video?.framesDecoded > 2) {
            return {audioPackets: audio.packetsReceived, framesDecoded: video.framesDecoded};
        }
    }, "Bidirectional media");
    const readyMs = Math.round(performance.now() - start);

    // Give the other probe time to check its incoming video before releasing ours.
    await new Promise(resolve => setTimeout(resolve, 1700));
    const leave = performance.now();
    document.querySelector("#leave").click();
    await waitFor(() => document.querySelector("#status").textContent === "Left conference", "Release");
    return {status: "PASS", seat, media, readyMs, releaseMs: Math.round(performance.now() - leave)};
};
