import argparse
import http.client
import ipaddress
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import json
from pathlib import Path
import re
import os
import shutil
import signal
import ssl
import subprocess
import tempfile
import threading

base = Path(__file__).parent
parser = argparse.ArgumentParser(description="Run a local viewer and headless SFU test publisher")
parser.add_argument("--sfu-host", default="localhost", help="HTTPS hostname on the SFU certificate")
parser.add_argument("--sfu-port", type=int, default=8080)
parser.add_argument("--ca-file", type=Path, default=base.parents[2] / "etc/deploy/ssl/ufsrvsfu_rest_certificate.pem")
parser.add_argument("--viewer-port", type=int, default=8765)
parser.add_argument("--chrome", default=os.environ.get("CHROME", "chrome-headless-shell"))
parser.add_argument("--media-address", type=ipaddress.IPv4Address, help="IPv4 address reachable by the viewer for the SFU's published UDP port")
parser.add_argument("--media-port", type=int, help="Override the advertised UDP port for the viewer")
args = parser.parse_args()
for port in (args.sfu_port, args.viewer_port, args.media_port):
    if port is not None and not 1 <= port <= 65535:
        parser.error("ports must be between 1 and 65535")
if not shutil.which(args.chrome):
    parser.error("set --chrome or CHROME to an executable Chromium headless shell")

context = ssl.create_default_context(cafile=args.ca_file)
root = "/v1/sfu/signaling"
grant = None
sessions = {}
lock = threading.Lock()
publisher = {"state": "starting"}

def request(method, path, body=None):
    con = http.client.HTTPSConnection(args.sfu_host, args.sfu_port, context=context, timeout=15)
    headers = {"Connection": "close"}
    if grant:
        headers["Authorization"] = f"Bearer {grant}"
    if body:
        headers["Content-Type"] = "application/json"
    try:
        con.request(method, path, body, headers)
        response = con.getresponse()
        return response.status, response.read()
    finally:
        con.close()

status, body = request("POST", "/v1/sfu/signalling/grant")
if status != 200:
    raise RuntimeError(f"Grant endpoint returned {status}")
data = json.loads(body)
grant = data["grant"]
conference = data["conferenceId"]

class Handler(BaseHTTPRequestHandler):
    def reply(self, status, content, kind="application/json"):
        self.send_response(status)
        self.send_header("Content-Type", kind)
        if status != 204:
            self.send_header("Content-Length", str(len(content)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        if content:
            self.wfile.write(content)

    def handle_request(self):
        if self.command == "GET" and self.path in ("/", "/publisher"):
            self.reply(200, (base / "page.html").read_bytes(), "text/html; charset=utf-8")
            return
        if self.command == "GET" and self.path == "/demo.js":
            self.reply(200, (base / "demo.js").read_bytes(), "application/javascript")
            return
        if self.command == "GET" and self.path == "/publisher-status":
            with lock:
                body = json.dumps(publisher).encode()
            self.reply(200, body)
            return
        length = int(self.headers.get("Content-Length", "0"))
        if not 0 <= length <= 262144:
            self.reply(413, b'{"error":"invalid_body_size"}')
            return
        body = self.rfile.read(length) if length else None
        if self.command == "POST" and self.path == "/publisher-status":
            with lock:
                publisher.update(json.loads(body))
            self.reply(204, b"")
            return
        if self.command == "POST" and self.path == "/api/sessions":
            target = f"{root}/conferences/{conference}/sessions"
            status, result = request(self.command, target, body)
            if status == 201:
                with lock:
                    sessions[json.loads(result)["sessionId"]] = json.loads(body)["role"]
            self.reply(status, result)
            return
        if self.command == "GET" and self.path == "/api/publications":
            self.reply(*request(self.command, f"{root}/conferences/{conference}/publications"))
            return
        match = re.fullmatch(r"/api/sessions/([a-f0-9]{32})(/offers)?", self.path)
        if match:
            session, offer = match.groups()
            with lock:
                role = sessions.get(session)
            if role and ((offer and self.command == "POST") or (not offer and self.command == "DELETE")):
                status, result = request(self.command, f"{root}/sessions/{session}" + (offer or ""), body)
                if status == 200 and offer and role == "subscriber" and (args.media_address or args.media_port):
                    answer = json.loads(result)
                    # Only change UDP host candidates on the viewer's copy of the answer.
                    def published_candidate(match):
                        prefix, address, port = match.groups()
                        return f"{prefix}{args.media_address or address} {args.media_port or port}"

                    answer["sdp"] = re.sub(
                        r"^(a=candidate:\S+ 1 [Uu][Dd][Pp] \d+ )(\S+) (\d+)(?= typ host)",
                        published_candidate, answer["sdp"], flags=re.MULTILINE,
                    )
                    result = json.dumps(answer).encode()
                self.reply(status, result)
                return
        self.reply(404, b'{"error":"not_found"}')

    def dispatch(self):
        try:
            self.handle_request()
        except (OSError, ValueError, http.client.HTTPException) as error:
            try:
                self.reply(502, json.dumps({"error":str(error)}).encode())
            except OSError:
                pass

    do_GET = do_POST = do_DELETE = dispatch

server = ThreadingHTTPServer(("127.0.0.1", args.viewer_port), Handler)
viewer_url = f"http://127.0.0.1:{args.viewer_port}"
print(f"Viewer URL {viewer_url}/", flush=True)
signal.signal(signal.SIGTERM, lambda *_: threading.Thread(target=server.shutdown, daemon=True).start())
with tempfile.TemporaryDirectory(prefix="sfu-human-chrome-") as profile:
    browser = subprocess.Popen([
        args.chrome, "--headless", "--disable-gpu", "--autoplay-policy=no-user-gesture-required",
        "--disable-background-timer-throttling", f"--user-data-dir={profile}",
        f"{viewer_url}/publisher",
    ])
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass
    finally:
        browser.terminate()
        try:
            browser.wait(timeout=5)
        except subprocess.TimeoutExpired:
            browser.kill()
            browser.wait()
        with lock:
            remaining = tuple(sessions)
        for session in remaining:
            try:
                request("DELETE", f"{root}/sessions/{session}")
            except OSError:
                pass
        server.server_close()
