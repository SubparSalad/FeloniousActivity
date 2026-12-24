#!/usr/bin/env bash
# Puts the try-out page together in one flat folder, ready to open or publish.
#   bash Tools/prototype/tryout-loupe-feed/build.sh [folder]
set -euo pipefail

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
WEB="$HERE/../web"
OUT="${1:-$HERE/../../../Saved/TryOut/loupe-feed}"

mkdir -p "$OUT"
cp "$WEB/kit.css" "$WEB/style.css" "$OUT/"
cp "$HERE"/{index.html,shell.js,shell.css,loupe.js,loupe.css,loupe-stand.js,feed.js,feed.css,feed-stand.js} "$OUT/"
echo "Built $(cd "$OUT" && pwd)"
