#!/usr/bin/env bash
#
# Copyright (c) 2015-2026 unfacd works
#
# This program is free software: you can redistribute it and/or modify
# it under the terms of the GNU Affero General Public License as published by
# the Free Software Foundation, either version 3 of the License, or
# (at your option) any later version.
#
# Drive one publisher through a locally started ufsrvsfu and report what the
# server did with the flow. The probe provisions its peer through the TLS
# command console (signalling is not wired yet), completes STUN, DTLS and
# DTLS-SRTP, sends encrypted RTP and decrypts the echo. The config root is
# assembled from the repository sample (etc/ufsrvsfu.config-1.lua) and the
# schemas staged in build/<preset>/etc/lua, and its log is part of the report,
# so a silent server is visible instead of being inferred from the client alone.
#
#   tests/integration/run_local_flow.sh [preset] [port] [packets]
#
#   preset   build profile holding src/ufsrvsfu (default: dev)
#   port     first router UDP port (default: 40000)
#   packets  RTP packets for the publisher and the subscriber expectation
#            (default: 10)
#
# Environment:
#   SFU_FLOW_CONFIG_DIR  config root holding etc/ (default: assembled per run)
#   SFU_FLOW_CONSOLE     console HOST:PORT (default: parsed from the config)
#   SFU_FLOW_TIMEOUT     per-stage timeout in seconds
#
# Exit: 0 the publisher decrypted every echoed packet, 1 the flow did not
# complete, 2 the run could not be set up.

set -euo pipefail

script_dir=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
repo_dir=$(cd -- "$script_dir/../.." && pwd)

preset=${1:-dev}
port=${2:-40000}
packets=${3:-10}
timeout_seconds=${SFU_FLOW_TIMEOUT:-5}

build_dir="$repo_dir/build/$preset"
config_dir="${SFU_FLOW_CONFIG_DIR:-}"
owns_config_dir=0
if [ -z "$config_dir" ]; then
    config_dir=$(mktemp -d "${TMPDIR:-/tmp}/sfu_cfg.XXXXXX")
    owns_config_dir=1
fi
server="$build_dir/src/ufsrvsfu"
client="$build_dir/tests/integration/sfu_test_client"
log_dir="${SFU_FLOW_LOG_DIR:-$(mktemp -d "${TMPDIR:-/tmp}/sfu_flow.XXXXXX")}"
mkdir -p "$log_dir"

if [ ! -x "$server" ]; then
    printf 'no server at %s — run build_install_verify.sh %s\n' "$server" "$preset" >&2
    exit 2
fi
if [ ! -x "$client" ]; then
    printf 'no flow probe at %s — configure with -DUFSRV_BUILD_SFU_TEST_CLIENT=ON\n' "$client" >&2
    exit 2
fi

if [ "$owns_config_dir" -eq 1 ]; then
    mkdir -p "$config_dir/etc"
    cp "$repo_dir/etc/ufsrvsfu.config-1.lua" "$config_dir/etc/"
    cp -R "$build_dir/etc/lua" "$config_dir/etc/lua"
fi

console="${SFU_FLOW_CONSOLE:-}"
if [ -z "$console" ] && [ -f "$config_dir/etc/ufsrvsfu.config-1.lua" ]; then
    console_host=$(sed -n 's/.*command_console_address[[:space:]]*=[[:space:]]*"\([^"]*\)".*/\1/p' \
        "$config_dir/etc/ufsrvsfu.config-1.lua" | head -n 1)
    console_port=$(sed -n 's/.*command_console_port[[:space:]]*=[[:space:]]*\([0-9]*\).*/\1/p' \
        "$config_dir/etc/ufsrvsfu.config-1.lua" | head -n 1)
    if [ -n "$console_host" ] && [ -n "$console_port" ]; then
        console="$console_host:$console_port"
    fi
fi
console="${console:-127.0.1.1:19700}"
printf 'provisioning console: %s\n' "$console"

"$server" -C "$config_dir" -c ufsrvsfu.config-1.lua --base-port "$port" >"$log_dir/server.log" 2>&1 &
server_pid=$!
cleanup()
{
    kill "$server_pid" 2>/dev/null || true
    wait "$server_pid" 2>/dev/null || true
    if [ "$owns_config_dir" -eq 1 ]; then rm -rf "$config_dir"; fi
}
trap cleanup EXIT

for _ in $(seq 1 50); do
    if ss -lunH "sport = :$port" 2>/dev/null | grep -q .; then
        break
    fi
    sleep 0.1
done
if ! ss -lunH "sport = :$port" 2>/dev/null | grep -q .; then
    printf 'server did not bind UDP %s\n' "$port" >&2
    sed 's/^/  /' "$log_dir/server.log" >&2
    exit 2
fi
if grep -q 'Could not start command console' "$log_dir/server.log"; then
    printf 'server could not bind its command console (%s)\n' "$console" >&2
    sed 's/^/  /' "$log_dir/server.log" >&2
    exit 2
fi

rooms=${SFU_FLOW_ROOMS:-100}
rooms_status=0
if [ "$rooms" -gt 0 ]; then
    printf -- '--- rooms (%s)\n' "$rooms"
    if python3 "$script_dir/sfu_harness.py" --console "tls://$console" --scenarios rooms \
        --engine-shard 0 --rooms "$rooms" >"$log_dir/rooms.log" 2>&1; then
        sed 's/^/  /' "$log_dir/rooms.log"
        printf 'rooms: PASS\n'
    else
        rooms_status=$?
        sed 's/^/  /' "$log_dir/rooms.log"
        printf 'rooms: FAIL (exit %s)\n' "$rooms_status"
    fi
fi

publisher_status=0
"$client" --send --port "$port" --console "$console" --shard 0 --count "$packets" \
    --timeout "$timeout_seconds" --verbose >"$log_dir/publisher.log" 2>&1 || publisher_status=$?

printf -- '--- publisher (exit %s)\n' "$publisher_status"
sed 's/^/  /' "$log_dir/publisher.log"
printf -- '--- server\n'
sed 's/^/  /' "$log_dir/server.log"

echoed=$(sed -n 's/.*echoed media decrypted end to end (\([0-9]*\)\/\([0-9]*\)).*/\1/p' \
    "$log_dir/publisher.log" | tail -n 1)
echoed=${echoed:-0}
printf '\nflow: echoed=%s/%s, logs in %s\n' "$echoed" "$packets" "$log_dir"

if [ "$rooms_status" -ne 0 ]; then
    printf 'flow: FAIL (room index)\n'
    exit 1
fi
if [ "$publisher_status" -eq 0 ] && [ "$echoed" -ge "$packets" ]; then
    printf 'flow: PASS\n'
    exit 0
fi

printf 'flow: FAIL (publisher exit %s, echoed %s/%s)\n' "$publisher_status" "$echoed" "$packets"
exit 1
