"""Two-seat test conference backed by the SFU's REST signaling API."""
import argparse
import http.client
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import json
from pathlib import Path
import re
import secrets
import signal
import ssl
import threading

HERE = Path(__file__).resolve().parent
ROOT = "/v1/sfu/signaling"
ASSETS = {"/": ("index.html", "text/html; charset=utf-8"), "/call.js": ("call.js", "application/javascript")}


def serve(args):
    upstream_tls = ssl.create_default_context(cafile=args.sfu_ca)
    seats = {secrets.token_urlsafe(24): name for name in ("Alice", "Bob")}
    sessions = {}
    publications = {}
    gate = threading.Lock()

    def upstream(method, path, body=None, grant=None):
        conn = http.client.HTTPSConnection(args.sfu_host, args.sfu_port, context=upstream_tls, timeout=10)
        headers = {"Connection": "close"}
        if grant:
            headers["Authorization"] = f"Bearer {grant}"
        if body is not None:
            headers["Content-Type"] = "application/json"
        try:
            conn.request(method, path, body, headers)
            reply = conn.getresponse()
            return reply.status, reply.read()
        finally:
            conn.close()

    code, payload = upstream("POST", "/v1/sfu/signalling/grant")
    if code != 200:
        raise RuntimeError(f"SFU grant endpoint returned {code}")
    invitation = json.loads(payload)
    grant = invitation["grant"]
    conference = f"{ROOT}/conferences/{invitation['conferenceId']}"

    def sfu(method, path, body=None):
        return upstream(method, path, body, grant)

    def list_publications():
        code, payload = sfu("GET", conference + "/publications")
        if code != 200:
            raise RuntimeError(f"SFU publication listing returned {code}")
        return json.loads(payload)["publications"]

    def answer_for_browser(payload):
        if not (args.media_address or args.media_port):
            return payload
        answer = json.loads(payload)

        def candidate(match):
            prefix, address, port = match.groups()
            return f"{prefix}{args.media_address or address} {args.media_port or port}"

        answer["sdp"] = re.sub(r"^(a=candidate:\S+ 1 udp \d+ )(\S+) (\d+)(?= typ host)",
                               candidate, answer["sdp"], flags=re.MULTILINE | re.IGNORECASE)
        return json.dumps(answer).encode()

    class Handler(BaseHTTPRequestHandler):
        def reply(self, code, content=b"", kind="application/json"):
            self.send_response(code)
            self.send_header("Cache-Control", "no-store")
            if code != 204:
                self.send_header("Content-Type", kind)
                self.send_header("Content-Length", str(len(content)))
            self.end_headers()
            if content:
                self.wfile.write(content)

        def error(self, code, error):
            self.reply(code, json.dumps({"error": error}).encode())

        def dispatch(self):
            try:
                self.route()
            except (OSError, ValueError, RuntimeError, http.client.HTTPException) as error:
                self.error(502, str(error))

        def route(self):
            if self.command == "GET" and self.path in ASSETS:
                file, kind = ASSETS[self.path]
                self.reply(200, (HERE / file).read_bytes(), kind)
                return
            seat = seats.get(self.headers.get("X-Conference-Seat"))
            if not seat:
                self.error(401, "Open the invitation link for your seat.")
                return
            if self.command == "GET" and self.path == "/api/seat":
                self.reply(200, json.dumps({"name": seat}).encode())
                return

            length = int(self.headers.get("Content-Length", "0"))
            if not 0 <= length <= 262144:
                self.error(413, "Invalid request size.")
                return
            payload = self.rfile.read(length) if length else None
            with gate:
                if self.command == "POST" and self.path == "/api/sessions":
                    data = json.loads(payload or b"{}")
                    role = data.get("role") if isinstance(data, dict) else None
                    if role not in ("publisher", "subscriber"):
                        self.error(400, "Invalid session role.")
                        return
                    if (seat, role) in sessions.values():
                        self.error(409, f"This seat already has a {role} session.")
                        return
                    code, result = sfu("POST", conference + "/sessions", json.dumps({
                        "role": role, "idempotencyKey": secrets.token_hex(16),
                    }).encode())
                    if code == 201:
                        sessions[json.loads(result)["sessionId"]] = (seat, role)
                    self.reply(code, result)
                    return

                if self.command == "GET" and self.path == "/api/publications":
                    remote = [item for owner, items in publications.values() if owner != seat for item in items]
                    self.reply(200, json.dumps({"publications": remote}).encode())
                    return

                match = re.fullmatch(r"/api/sessions/([a-f0-9]{32})(/offers)?", self.path)
                if not match:
                    self.error(404, "Unknown conference route.")
                    return
                session, offer = match.groups()
                owner, role = sessions.get(session, (None, None))
                if owner != seat:
                    self.error(404, "Unknown session.")
                    return

                if offer and self.command == "POST":
                    # Both seats share the test grant's subject. Serialize publisher
                    # negotiation and associate the new publications with the correct seat.
                    before = set()
                    if role == "publisher" and session not in publications:
                        before = {item["publicationId"] for _, items in publications.values() for item in items}
                    code, result = sfu("POST", f"{ROOT}/sessions/{session}/offers", payload)
                    if code == 200:
                        if role == "publisher" and session not in publications:
                            fresh = [item for item in list_publications() if item["publicationId"] not in before]
                            publications[session] = (seat, fresh)
                        result = answer_for_browser(result)
                    self.reply(code, result)
                    return

                if not offer and self.command == "DELETE":
                    code, result = sfu("DELETE", f"{ROOT}/sessions/{session}")
                    if code in (204, 404):
                        sessions.pop(session)
                        publications.pop(session, None)
                    self.reply(code, result)
                    return
                self.error(405, "Method not allowed.")

        do_GET = do_POST = do_DELETE = dispatch

    with ThreadingHTTPServer((args.bind, args.port), Handler) as server:
        if args.web_cert:
            site_tls = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
            site_tls.load_cert_chain(args.web_cert, args.web_key)
            server.socket = site_tls.wrap_socket(server.socket, server_side=True)
        for token, seat in seats.items():
            print(f"{seat}: {args.origin.rstrip('/')}/#{token}", flush=True)
        signal.signal(signal.SIGTERM, lambda *_: threading.Thread(target=server.shutdown, daemon=True).start())
        try:
            server.serve_forever()
        except KeyboardInterrupt:
            pass
        finally:
            with gate:
                for session in sessions:
                    try:
                        sfu("DELETE", f"{ROOT}/sessions/{session}")
                    except OSError:
                        pass


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--bind", default="127.0.0.1")
    parser.add_argument("--port", type=int, default=8767)
    parser.add_argument("--origin", help="Browser-facing origin for the printed invitation links")
    parser.add_argument("--web-cert", help="PEM certificate chain for the conference page")
    parser.add_argument("--web-key", help="PEM private key for the conference page")
    parser.add_argument("--sfu-host", default="localhost")
    parser.add_argument("--sfu-port", type=int, default=8080)
    parser.add_argument("--sfu-ca", type=Path, default=HERE.parents[2] / "etc/deploy/ssl/ufsrvsfu_rest_certificate.pem")
    parser.add_argument("--media-address", help="Browser-reachable SFU candidate address, e.g. WSL IPv4 address")
    parser.add_argument("--media-port", type=int, help="Published SFU UDP port")
    args = parser.parse_args()
    if bool(args.web_cert) != bool(args.web_key):
        parser.error("--web-cert and --web-key must be supplied together")
    if args.bind != "127.0.0.1" and not (args.web_cert and args.origin and args.origin.startswith("https://")):
        parser.error("A non-loopback listener requires --web-cert, --web-key and an HTTPS --origin")
    if args.media_address and not re.fullmatch(r"[0-9A-Fa-f:.]+", args.media_address):
        parser.error("--media-address must be an IP address")
    args.origin = args.origin or f"{'https' if args.web_cert else 'http'}://localhost:{args.port}"
    serve(args)
