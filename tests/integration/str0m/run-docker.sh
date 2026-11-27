#!/usr/bin/env bash
# Run the str0m load case against an existing Docker SFU. No server is started.
set -euo pipefail

here=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
repo=$(cd -- "$here/../../.." && pwd)
container=ufsrvsfu
rest_port=8080
rest_url=
console=
udp_address=
ca="$repo/etc/deploy/ssl/ufsrvsfu_rest_certificate.pem"
probe=0

usage() {
    cat <<'HELP'
Usage: run-docker.sh [options]
  --container NAME        running container (default: ufsrvsfu)
  --rest-port N            container HTTPS port to look up (default: 8080)
  --rest-url HTTPS_URL    override the published HTTPS REST origin
  --ca-file FILE          CA or deployed test certificate for REST verification
  --console HOST:PORT     override the TLS console (default: container IP:19700)
  --udp-address IP        reachable address for shard UDP ports (default: container IP)
  --probe                 verify endpoints and report shards without provisioning peers
  --help                  show this help
Set SFU_LOAD_SEED to reproduce a workload (default: 42).
HELP
}

die() { printf 'str0m-docker: %s\n' "$*" >&2; exit 2; }

while (($#)); do
    case "$1" in
        --probe) probe=1 ;;
        -h|--help) usage; exit 0 ;;
        --container|--rest-port|--rest-url|--ca-file|--console|--udp-address)
            (($# >= 2)) || die "$1 needs a value"
            case "$1" in
                --container) container=$2 ;;
                --rest-port) rest_port=$2 ;;
                --rest-url) rest_url=$2 ;;
                --ca-file) ca=$2 ;;
                --console) console=$2 ;;
                --udp-address) udp_address=$2 ;;
            esac
            shift ;;
        *) die "unknown option $1" ;;
    esac
    shift
done

[[ -r $ca ]] || die "cannot read REST certificate or CA: $ca"
ca=$(realpath "$ca")
running=$(docker inspect --format '{{.State.Running}}' "$container") || die "cannot inspect $container"
[[ $running == true ]] || die "$container is not running"

if [[ -z $console || -z $udp_address ]]; then
    addresses=$(docker inspect --format '{{range .NetworkSettings.Networks}}{{if .IPAddress}}{{println .IPAddress}}{{end}}{{end}}' "$container")
    read -ra addresses <<< "${addresses//$'\n'/ }"
    (("${#addresses[@]}" == 1)) || die "set --console and --udp-address when the container has multiple or no IPv4 addresses"
    console=${console:-${addresses[0]}:19700}
    udp_address=${udp_address:-${addresses[0]}}
fi
if [[ -z $rest_url ]]; then
    binding=$(docker port "$container" "$rest_port/tcp") || die "container REST port $rest_port is not published"
    binding=${binding%%$'\n'*}
    rest_url="https://localhost:${binding##*:}"
fi
[[ $rest_url == https://* ]] || die "--rest-url must use HTTPS"
rest_url=${rest_url%/}

work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
shards=0
while ((shards <= 25)); do
    code=$(curl --silent --show-error --noproxy '*' --cacert "$ca" --max-time 5 \
        --output "$work/transport.json" --write-out '%{http_code}' "$rest_url/v1/sfu/transport/$shards") ||
        die "could not reach verified HTTPS REST at $rest_url"
    case "$code" in
        200)
            port=$(python3 -c 'import json,sys; i=int(sys.argv[1]); d=json.load(sys.stdin); assert d["shard"] == i; print(d["port"])' "$shards" < "$work/transport.json") ||
                die "invalid transport document from shard $shards"
            printf 'shard %s UDP %s:%s\n' "$shards" "$udp_address" "$port"
            ((shards+=1)) ;;
        400)
            ((shards > 0)) || die "shard 0 is unavailable"
            break ;;
        *) die "transport request for shard $shards returned HTTP $code" ;;
    esac
done

((probe == 1 || (shards >= 2 && shards <= 25))) || die "the load case requires 2–25 running shards (found $shards)"

for ((shard=0; shard<shards; shard++)); do
    printf 'GET /server/shard/%s\n' "$shard" |
        timeout 5s openssl s_client -connect "$console" -quiet -verify_quiet > "$work/console.txt" 2>/dev/null || true
    python3 - "$shard" "$probe" "$work/console.txt" <<'PY' || die "console preflight failed at $console for shard $shard"
import json
from pathlib import Path
import sys

shard, probe, path = sys.argv[1:]
text = Path(path).read_text()
start = text.find("{")
if start < 0:
    raise SystemExit("Console returned no shard snapshot.")
snapshot, _ = json.JSONDecoder().raw_decode(text[start:])
peers, rooms = snapshot["peer_count"], snapshot["rooms"]
print(f"shard {shard} console peers={peers} rooms={rooms}")
if probe == "0" and (peers or rooms):
    raise SystemExit("The load oracle requires an idle fixture.")
PY
done

printf 'Docker SFU %s: %s shards, REST %s, console %s\n' "$container" "$shards" "$rest_url" "$console"
((probe == 0)) || exit 0

export SFU_REST_HTTPS="$rest_url" SFU_REST_CA="$ca"
export SFU_CONSOLE="$console" SFU_SHARD_ADDR="$udp_address" SFU_SHARDS="$shards"
cd "$here"
cargo test --test harness -- --test-threads=1 --ignored --exact shard_load::seeded_100_users_across_every_shard --nocapture
