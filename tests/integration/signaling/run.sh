#!/usr/bin/env bash
set -euo pipefail

here=$(cd -- "$(dirname -- "$0")" && pwd)
repo=$(cd -- "$here/../../.." && pwd)
build="$repo/build/${1:-release}"
server="$build/src/ufsrvsfu"
[[ -x "$server" ]] || { echo "Build ufsrvsfu first with build_install_verify.sh." >&2; exit 2; }
work=$(mktemp -d)
sfu_pid=
cleanup() {
    [[ -z "$sfu_pid" ]] || kill "$sfu_pid" 2>/dev/null || true
    wait 2>/dev/null || true
    rm -rf "$work"
}
trap cleanup EXIT
python3 "$here/grants.py" "$work"
export GRANTS_FILE="$work/grants.json" CREDENTIALS_DIRECTORY="$work"
mkdir -p "$work/etc"
cp -R "$build/etc/lua" "$work/etc/lua"
openssl req -x509 -newkey ec -pkeyopt ec_paramgen_curve:prime256v1 -nodes \
    -keyout "$work/etc/ufsrv_console.key" -out "$work/etc/ufsrv_console_certificate.pem" \
    -days 2 -subj /CN=localhost >/dev/null 2>&1
ports=$(python3 - "$repo/etc/ufsrvsfu.config-1.lua" "$work/etc/ufsrvsfu.config-1.lua" "$work/signalling.json" <<'PY'
from pathlib import Path
import json
import re
import socket
import sys

with socket.socket() as http, socket.socket() as console, socket.socket(type=socket.SOCK_DGRAM) as udp:
    http.bind(("127.0.0.1", 0))
    console.bind(("127.0.0.1", 0))
    udp.bind(("127.0.0.1", 0))
    rest, admin, shard = http.getsockname()[1], console.getsockname()[1], udp.getsockname()[1]
config = Path(sys.argv[1]).read_text()
needle = '{ name = "sfu", protocol = "sfu", address = "127.0.0.1", port = 40000 },'
if config.count(needle) != 1:
    raise SystemExit("sample SFU listener changed")
config = config.replace(needle, needle + f'\n            {{ name = "rest", protocol = "rest", address = "127.0.0.1", port = {rest} }},')
config = config.replace("command_console_port = 19700,", f"command_console_port = {admin},")
# Chromium may keep idle HTTP/1.1 connections open while racing offer retries.
config, count = re.subn(r"(workers_pool\s*=\s*)\d+", r"\g<1>8", config, count=1)
assert count == 1, "missing REST worker count"
for group, enabled in (("ssl_command_console", "true"), ("tls", "false")):
    config, count = re.subn(r"(" + group + r"\s*=\s*\{\s*is_enabled\s*=\s*)(true|false)",
                            lambda match: match[1] + enabled, config, count=1)
    assert count == 1, f"missing configuration group {group}"
config = config.replace("idle_timeout_seconds = 60,", "idle_timeout_seconds = 5,")
for field, value in json.loads(Path(sys.argv[3]).read_text()).items():
    config, replaced = re.subn(rf'(?m)^([ \t]*){field}\s*=\s*"[^"]*"',
                               lambda match: f'{match[1]}{field} = {json.dumps(value)}', config)
    assert replaced == 1, f"expected one configured {field}"
Path(sys.argv[2]).write_text(config)
print(rest, admin, shard)
PY
)
read -r rest_port console_port shard_port <<<"$ports"

"$server" -C "$work" -c ufsrvsfu.config-1.lua --base-port "$shard_port" >"$work/sfu.log" 2>&1 &
sfu_pid=$!
for _ in {1..80}; do
    if curl -fsS --max-time 1 "http://127.0.0.1:$rest_port/v1/sfu/transport/0" >/dev/null 2>&1; then break; fi
    if ! kill -0 "$sfu_pid" 2>/dev/null; then cat "$work/sfu.log" >&2; exit 2; fi
    sleep .1
done
probe=subscriber-probe.js
expected_peers=2
if [[ ${SIGNAL_C_PUBLISHER_TEST:-0} == 1 ]]; then
    probe=publisher-probe.js
    expected_peers=1
fi
if ! node "$here/browser.mjs" "http://127.0.0.1:$rest_port/v1/sfu/transport/0" "$here/$probe"; then
    tail -30 "$work/sfu.log" >&2
    exit 1
fi
printf 'GET /server/shard/0\n' |
    timeout 5s openssl s_client -connect "127.0.0.1:$console_port" -quiet -verify_quiet 2>/dev/null |
    python3 -c '
import json, sys
body = sys.stdin.read()
counters, _ = json.JSONDecoder().raw_decode(body[body.index("{"):])
observed = {key: counters[key] for key in ("ice_nominated", "dtls_handshakes_completed", "peers_admitted",
                                       "ssrc_count", "rx_rtp", "media_fanned_out", "srtp_unprotect_failures", "peer_count", "rooms",
                                       "audio_level_updates")}
peers = int(sys.argv[1])
assert observed["dtls_handshakes_completed"] == observed["peers_admitted"] == peers, observed
assert observed["ice_nominated"] == (3 if peers == 2 else 1), observed
assert observed["rx_rtp"] > 0 and observed["srtp_unprotect_failures"] == 0, observed
if int(sys.argv[1]) == 2:
    assert observed["media_fanned_out"] > 0, observed
    assert observed["ssrc_count"] == observed["peer_count"] == observed["rooms"] == 0, observed
else:
    assert observed["ssrc_count"] == 2, observed
    assert observed["audio_level_updates"] > 0, observed
print(json.dumps(observed))
' "$expected_peers"
