import { spawn } from "node:child_process";
import { mkdtemp, readFile, rm } from "node:fs/promises";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { once } from "node:events";

const url = process.argv[2];
if (!url || !process.argv[3]) throw new Error("Usage: node browser.mjs URL PROBE_SCRIPT");
const program = await readFile(process.argv[3], "utf8");
const grants = process.env.GRANTS_FILE ? JSON.parse(await readFile(process.env.GRANTS_FILE, "utf8")) : null;
const profile = await mkdtemp(join(tmpdir(), "sfu-chrome-"));
const chrome = spawn(process.env.CHROME || "chrome-headless-shell", [
    "--headless", "--disable-gpu", "--autoplay-policy=no-user-gesture-required",
    "--remote-debugging-port=0", `--user-data-dir=${profile}`, "about:blank",
], { stdio: ["ignore", "ignore", "pipe"] });

let socket;
try {
    const debuggerUrl = await new Promise((resolve, reject) => {
        let stderr = "";
        chrome.on("error", reject);
        chrome.on("exit", code => reject(new Error(`Chrome exited ${code}\n${stderr}`)));
        chrome.stderr.on("data", bytes => {
            stderr = (stderr + bytes).slice(-8000);
            const match = stderr.match(/DevTools listening on (ws:\/\/\S+)/);
            if (match) resolve(new URL(match[1]));
        });
    });
    const tabs = await (await fetch(`http://${debuggerUrl.host}/json/list`)).json();
    const page = tabs.find(tab => tab.type === "page" && tab.url === "about:blank") || tabs.find(tab => tab.type === "page");
    if (!page) throw new Error("Chrome did not open a page");
    socket = new WebSocket(page.webSocketDebuggerUrl);
    await once(socket, "open");
    let id = 0;
    const call = (method, params) => new Promise((resolve, reject) => {
        const current = ++id;
        const timer = setTimeout(() => {
            socket.removeEventListener("message", receive);
            reject(new Error(`Debugger timeout for ${method}`));
        }, 90000);
        function receive(event) {
            const reply = JSON.parse(event.data);
            if (reply.id !== current) return;
            clearTimeout(timer);
            socket.removeEventListener("message", receive);
            if (reply.error) reject(new Error(JSON.stringify(reply.error)));
            else resolve(reply.result);
        }
        socket.addEventListener("message", receive);
        socket.send(JSON.stringify({ id: current, method, params }));
    });
    const navigation = await call("Page.navigate", { url });
    if (navigation.errorText) throw new Error(navigation.errorText);
    const evaluate = expression => call("Runtime.evaluate", {
        expression, awaitPromise: true, returnByValue: true, userGesture: true,
    });
    for (let i = 0; ; i++) {
        const ready = await evaluate(`location.href === ${JSON.stringify(url)} && document.readyState === "complete"`);
        if (ready.result.value === true) {
            const loaded = await evaluate(program);
            if (loaded.exceptionDetails) throw new Error(loaded.exceptionDetails.text);
            break;
        }
        if (i >= 30) {
            const page = await evaluate("({href: location.href, text: document.body?.innerText})");
            throw new Error(`Probe page did not load: ${JSON.stringify(page.result.value)}`);
        }
        await new Promise(resolve => setTimeout(resolve, 100));
    }
    const result = await evaluate(`window.runProbe(${JSON.stringify(grants)})`);
    if (result.exceptionDetails) {
        throw new Error(result.exceptionDetails.exception?.description || result.exceptionDetails.text);
    }
    if (result.result.value?.status !== "PASS") throw new Error(JSON.stringify(result));
    console.log(JSON.stringify(result.result.value, null, 2));
} finally {
    socket?.close();
    if (chrome.pid && chrome.exitCode === null) {
        const exited = once(chrome, "exit");
        chrome.kill();
        await exited;
    }
    await rm(profile, { recursive: true, force: true });
}
