#!/usr/bin/env bash
# Builds the browser game and starts the room program, so that PCs and phones on your home
# network can play in one room. Nothing goes on the internet. Press Ctrl+C to stop.
# Needs Node and Emscripten: docs/guides/friends-at-home.md.
# Usage: bash Tools/play-with-friends.sh [--port 8787]

set -euo pipefail

REPO_ROOT="$(git -C "$(dirname "${BASH_SOURCE[0]}")" rev-parse --show-toplevel)"
WEB="$REPO_ROOT/Saved/Prototype/web"

bash "$REPO_ROOT/Tools/build-prototype.sh" "$WEB"
source "$REPO_ROOT/Tools/prototype/build/emsdk-env.sh" # for its Node, where the PC has none
exec "${NODE:-node}" "$REPO_ROOT/Tools/prototype/room-program/server.mjs" "$WEB" "$@"
