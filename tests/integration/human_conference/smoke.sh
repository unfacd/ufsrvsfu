#!/usr/bin/env bash
set -euo pipefail

here=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
work=$(mktemp -d)
server=
cleanup() {
    if [[ -n $server ]]; then
        kill "$server" 2>/dev/null || true
        wait "$server" || true
    fi
    rm -rf "$work"
}
trap cleanup EXIT

REAL_CHROME=$(command -v "${CHROME:-chrome-headless-shell}") || { echo "Set CHROME to the headless Chromium executable." >&2; exit 2; }
export REAL_CHROME
cat > "$work/chromium" <<'BROWSER'
#!/bin/sh
exec "$REAL_CHROME" --use-fake-device-for-media-stream --use-fake-ui-for-media-stream "$@"
BROWSER
chmod +x "$work/chromium"
export CHROME="$work/chromium"

python3 "$here/server.py" "$@" > "$work/server.log" 2>&1 &
server=$!
for _ in {1..50}; do
    if grep -q '^Bob:' "$work/server.log"; then break; fi
    kill -0 "$server" 2>/dev/null || { cat "$work/server.log" >&2; exit 2; }
    sleep .2
done
alice=$(awk '/^Alice:/{print $2; exit}' "$work/server.log")
bob=$(awk '/^Bob:/{print $2; exit}' "$work/server.log")
[[ -n $alice && -n $bob ]] || { echo "Conference invitations were not ready." >&2; exit 2; }

node "$here/../signaling/browser.mjs" "$alice" "$here/smoke.js" > "$work/alice.log" 2>&1 &
a=$!
node "$here/../signaling/browser.mjs" "$bob" "$here/smoke.js" > "$work/bob.log" 2>&1 &
b=$!
status=0
wait "$a" || status=1
wait "$b" || status=1
cat "$work/alice.log" "$work/bob.log"
if ((status)); then
    sed '/^Alice:\|^Bob:/d' "$work/server.log" >&2
fi
exit "$status"
