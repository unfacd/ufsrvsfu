#!/usr/bin/env bash
#
# Stand up one ufsrvsfu instance, run the str0m end-to-end suite against it,
# report the result, and tear everything down again.
#
# The suite treats the server as a peer would: it reads the transport document
# from the REST listener, provisions a session over REST, and then talks ICE,
# DTLS, SRTP and RTCP with str0m - an independent WebRTC implementation. Nothing
# here links against the engine; the only contract is the wire plus the REST
# control plane.
#
# Usage: run.sh [preset] [options]
#
#   preset                 build preset whose binary is used (default: release)
#
#   --skip-build           do not build; fail if the binary is missing
#   --load                 run the seeded 100-user multi-shard case
#   --shards N             load fixture shard count (default: 4)
#   --test NAME            run one regular case by its exact Rust test name
#   --timings              run regular cases individually to report each duration
#   --keep                 leave the server running and the scratch config in place
#   --rest-port N          REST listener port (default: a free port)
#   --console-port N       admin console port (default: a free port)
#   --base-port N          shard UDP base port (default: a free port)
#   --baseline FILE        write the observed output to FILE as well as stdout
#
# Exit status: 0 when every str0m test passes, 1 when a test fails, 2 when the
# environment could not be prepared.

set -uo pipefail

script_dir=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
repo_dir=$(cd -- "$script_dir/../../.." && pwd)

preset="release"
skip_build=0
keep=0
rest_port=""
console_port=""
base_port=""
baseline=""
load=0
shards=""
case_name=""
timings=0

while [ $# -gt 0 ]; do
    case "$1" in
        --skip-build)   skip_build=1 ;;
        --load)         load=1 ;;
        --shards)       shards="$2"; shift ;;
        --test)         case_name="$2"; shift ;;
        --timings)      timings=1 ;;
        --keep)         keep=1 ;;
        --rest-port)    rest_port="$2"; shift ;;
        --console-port) console_port="$2"; shift ;;
        --base-port)    base_port="$2"; shift ;;
        --baseline)     baseline="$2"; shift ;;
        -h|--help)      sed -n '2,30p' "$0"; exit 0 ;;
        -*)             echo "run.sh: unknown option '$1'" >&2; exit 2 ;;
        *)              preset="$1" ;;
    esac
    shift
done

build_dir="$repo_dir/build/$preset"
server="$build_dir/src/ufsrvsfu"

die() { printf 'str0m-run: %s\n' "$1" >&2; exit 2; }

if [ "$load" -eq 1 ]; then
    [ -z "$case_name" ] && [ "$timings" -eq 0 ] || die "--load selects its own case"
    shards=${shards:-4}
    [[ "$shards" =~ ^([2-9]|1[0-9]|2[0-5])$ ]] || die "--shards expects 2 through 25 for --load"
else
    [ -z "$shards" ] || die "--shards requires --load"
    shards=1
fi
[ -z "$case_name" ] || [ "$timings" -eq 0 ] || die "choose --test or --timings"

free_port() {
    python3 - "$1" "${2:-1}" <<'PY'
import socket, sys
kind = socket.SOCK_DGRAM if sys.argv[1] == "udp" else socket.SOCK_STREAM
from contextlib import ExitStack

count = int(sys.argv[2])
for _ in range(100):
    with ExitStack() as sockets:
        first = sockets.enter_context(socket.socket(socket.AF_INET, kind))
        first.bind(("127.0.0.1", 0))
        base = first.getsockname()[1]
        if base + count - 1 > 65535:
            continue
        try:
            for port in range(base + 1, base + count):
                extra = sockets.enter_context(socket.socket(socket.AF_INET, kind))
                extra.bind(("127.0.0.1", port))
        except OSError:
            continue
        print(base)
        break
else:
    raise SystemExit("could not reserve a consecutive port range")
PY
}

[ -n "$rest_port" ]    || rest_port=$(free_port tcp)    || die "could not pick a REST port"
[ -n "$console_port" ] || console_port=$(free_port tcp) || die "could not pick a console port"
[ -n "$base_port" ]    || base_port=$(free_port udp "$shards")    || die "could not pick a shard port"

# --- build -----------------------------------------------------------------
if [ "$skip_build" -eq 0 ]; then
    printf 'str0m-run: building preset %s (corelib must already be installed)\n' "$preset"
    if ! (cd "$repo_dir" && ./build_install_verify.sh "$preset" --bypass-local >"${TMPDIR:-/tmp}/str0m-run-build.log" 2>&1); then
        printf 'str0m-run: build failed; see %s\n' "${TMPDIR:-/tmp}/str0m-run-build.log" >&2
        exit 2
    fi
fi
[ -x "$server" ] || die "no server at $server - run build_install_verify.sh $preset"

# --- scratch config --------------------------------------------------------
work=$(mktemp -d "${TMPDIR:-/tmp}/str0m-run.XXXXXX") || die "mktemp failed"
config_dir="$work/config"
log_dir="$work/logs"
cleanup() {
    if [ "$keep" -eq 1 ]; then
        printf 'str0m-run: kept server pid %s, config %s, logs %s\n' "${server_pid:-none}" "$config_dir" "$log_dir"
        return
    fi
    [ -n "${server_pid:-}" ] && kill "$server_pid" 2>/dev/null
    wait "${server_pid:-}" 2>/dev/null
    rm -rf "$work"
}
trap cleanup EXIT

mkdir -p "$config_dir/etc" "$log_dir"
cp "$repo_dir/etc/ufsrvsfu.config-1.lua" "$config_dir/etc/"
cp -R "$build_dir/etc/lua" "$config_dir/etc/lua" || die "no generated config artefacts under $build_dir/etc/lua"

# The console needs TLS, so give it a throw-away certificate.
openssl req -x509 -newkey ec -pkeyopt ec_paramgen_curve:prime256v1 -nodes \
    -keyout "$config_dir/etc/ufsrv_console.key" \
    -out "$config_dir/etc/ufsrv_console_certificate.pem" \
    -days 2 -subj "/CN=localhost" >/dev/null 2>&1 || die "could not create the console certificate"

python3 - "$config_dir/etc/ufsrvsfu.config-1.lua" "$rest_port" "$console_port" "$shards" <<'PY' || die "could not patch the config"
import re, sys
path, rest_port, console_port, shards = sys.argv[1:]
text = open(path).read()
text = text.replace(
    '{ name = "sfu", protocol = "sfu", address = "127.0.0.1", port = 40000 },',
    '{ name = "sfu", protocol = "sfu", address = "127.0.0.1", port = 40000 },\n'
    '            { name = "rest", protocol = "rest", address = "127.0.0.1", port = %s },' % rest_port,
)
text = text.replace('command_console_port = 19700,', 'command_console_port = %s,' % console_port)
for group, enabled in (("ssl_command_console", "true"), ("sfu_signalling", "false"), ("tls", "false")):
    text, count = re.subn(r"(" + group + r"\s*=\s*\{\s*is_enabled\s*=\s*)(true|false)",
                          lambda match: match[1] + enabled, text, count=1)
    if count != 1:
        raise SystemExit(f"missing configuration group {group}")
text, count = re.subn(r"(router_count\s*=\s*)\d+", lambda match: match[1] + shards, text, count=1)
if count != 1:
    raise SystemExit("missing router_count")
open(path, 'w').write(text)
PY

# --- start the server ------------------------------------------------------
"$server" -C "$config_dir" -c ufsrvsfu.config-1.lua --base-port "$base_port" >"$log_dir/server.log" 2>&1 &
server_pid=$!

rest_ready=0
for _ in $(seq 1 100); do
    if curl -fsS -m 1 "http://127.0.0.1:$rest_port/v1/sfu/transport/0" >/dev/null 2>&1; then
        rest_ready=1
        break
    fi
    if ! kill -0 "$server_pid" 2>/dev/null; then
        printf 'str0m-run: server exited during start-up\n' >&2
        sed 's/^/  /' "$log_dir/server.log" >&2
        exit 2
    fi
    sleep 0.1
done
[ "$rest_ready" -eq 1 ] || die "REST listener never answered on 127.0.0.1:$rest_port"

transport=$(curl -fsS "http://127.0.0.1:$rest_port/v1/sfu/transport/0") || die "transport document unavailable"

# --- run the suite ---------------------------------------------------------
if ! command -v cargo >/dev/null 2>&1; then
    [ -x "$HOME/.cargo/bin/cargo" ] || die "cargo not found; install the Rust toolchain (rustup)"
    export PATH="$HOME/.cargo/bin:$PATH"
fi

report="$work/report.txt"
{
    printf 'str0m harness against ufsrvsfu\n'
    printf 'preset:        %s\n' "$preset"
    printf 'server:        %s\n' "$server"
    printf 'rest:          127.0.0.1:%s\n' "$rest_port"
    printf 'console:       127.0.0.1:%s\n' "$console_port"
    printf 'shard udp:     127.0.0.1:%s (shards: %s)\n' "$base_port" "$shards"
    printf 'transport:     %s\n\n' "$transport"
} | tee "$report"

set -o pipefail
test_args=(--test-threads=1)
if [ "$load" -eq 1 ]; then
    test_args+=(--ignored --exact shard_load::seeded_100_users_across_every_shard --nocapture)
fi
(
    cd "$script_dir" || exit 2
    export SFU_REST="127.0.0.1:$rest_port" SFU_CONSOLE="127.0.0.1:$console_port" SFU_SHARD_ADDR=127.0.0.1 SFU_SHARDS="$shards"
    if [ "$timings" -eq 1 ] || [ -n "$case_name" ]; then
        listing=$(cargo test --test harness -- --list --skip shard_load::) || exit 2
        mapfile -t cases < <(printf '%s\n' "$listing" | sed -n 's/: test$//p')
        if [ -n "$case_name" ]; then
            printf '%s\n' "${cases[@]}" | grep -Fxq -- "$case_name" || die "unknown regular test: $case_name"
            cases=("$case_name")
        fi
        [ "${#cases[@]}" -gt 0 ] || die "no regular tests found"
        status=0
        for name in "${cases[@]}"; do
            printf '\ncase timing: %s\n' "$name"
            cargo test --test harness -- --exact "$name" --test-threads=1 || status=1
        done
        exit "$status"
    fi
    cargo test --test harness -- "${test_args[@]}"
) 2>&1 | tee -a "$report"
suite_status=${PIPESTATUS[0]}

# --- counters --------------------------------------------------------------
{
    printf '\nshard counters\n'
    printf 'GET /server/shard/0\n' |
        openssl s_client -connect "127.0.0.1:$console_port" -quiet -verify_quiet 2>/dev/null |
        python3 -c '
import json, sys
raw = sys.stdin.read()
start = raw.find("{")
if start < 0:
    print("  (console did not answer)")
    raise SystemExit
d = json.loads(raw[start:])
keys = ("peer_count", "rooms", "rx_datagrams", "rx_rtp", "rx_rtcp", "media_fanned_out",
        "fanout_skipped", "nack_received", "nack_retransmits", "nack_misses",
        "pli_forwarded", "pli_suppressed", "sr_relayed", "dtls_handshakes_completed",
        "dtls_fingerprint_mismatches", "rtcp_unknown_type", "rtcp_malformed",
        "rtcp_auth_fail", "srtp_unprotect_failures", "srtp_protect_failures", "drops_send")
print("  " + "\n  ".join("%-28s %s" % (k, d.get(k)) for k in keys if d.get(k) is not None))
'
} | tee -a "$report"

if [ -n "$baseline" ]; then
    cp "$report" "$baseline"
    printf '\nstr0m-run: baseline written to %s\n' "$baseline"
fi

if [ "$suite_status" -eq 0 ]; then
    printf '\nstr0m-run: PASS\n'
else
    printf '\nstr0m-run: FAIL (suite exit %s)\n' "$suite_status"
fi
exit "$suite_status"
