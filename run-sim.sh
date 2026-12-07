#!/usr/bin/env bash
# Serve the local FM-1 WASM simulator with the newest REDOUTABLE firmware package.
set -e
cd "$(dirname "$0")"
PORT="${1:-8766}"
if [ ! -f web-sim/redoutable-current.fwsc ]; then
    echo "No web-sim/redoutable-current.fwsc yet; run ./build.sh first."
    exit 1
fi
echo "REDOUTABLE FM-1 WASM Simulator -> http://localhost:${PORT}/?fw=redoutable"
exec python3 -m http.server "$PORT" --bind 127.0.0.1 -d web-sim
