#!/usr/bin/env bash
# Full crawl of a 40-page local site. Needs python3 and a throwaway MongoDB:
#   MONGODB_URI=mongodb://localhost:27017 tests/crawl_test.sh build/spyder
set -euo pipefail

SPYDER="$(realpath "$1")"
PORT=8097
REPO="$(realpath "$(dirname "$0")/..")"
cd "$(mktemp -d)" # spyder writes crawler_stats.csv where it runs
python3 "$REPO/bench/server.py" "$PORT" 20 40 &
SERVER=$!
trap 'kill $SERVER' EXIT
sleep 1

crawl() { # <pages to ask for> <pages expected>
    if timeout 30 "$SPYDER" "$1" "http://127.0.0.1:$PORT/wiki/P0" 0 | grep -qx "pages crawled: $2"; then
        echo "ok: asked for $1, got $2"
    else
        echo "FAILED: asked for $1, expected $2"
        exit 1
    fi
}

crawl 1000 40 # stops when site runs out of pages
crawl 15 15   # stops at exactly the requested number
