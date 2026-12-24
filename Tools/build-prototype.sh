#!/usr/bin/env bash
# Builds the browser prototype: compiles the game core and the simulation for the
# browser, and puts them with the touch screens into one folder that is a whole web page.
#
#   sim.mjs        the game, as WebAssembly, with the data tables inside
#   sim-js.mjs     the same game as plain JavaScript, for a page that isn't allowed WebAssembly
#   report.mjs, report-js.mjs   the playtest report of Tools/replay-session.sh, both ways
#
# core.js picks between them. The folder is Saved/Prototype/web unless you name another.
# To play it on this PC, serve the folder and open http://localhost:8000 in a browser:
#   python3 -m http.server 8000 --directory Saved/Prototype/web
#
# Needs Emscripten: Tools/prototype/build/emsdk-env.sh says how to install it.
# Usage: bash Tools/build-prototype.sh [folder]

set -euo pipefail

REPO_ROOT="$(git -C "$(dirname "${BASH_SOURCE[0]}")" rev-parse --show-toplevel)"
source "$REPO_ROOT/Tools/prototype/build/emsdk-env.sh"
PROTOTYPE_OPTIMIZE=-Oz # smallest: a phone downloads it before the game starts
source "$REPO_ROOT/Tools/prototype/build/compile.sh"
# shellcheck source=prototype/build/run-node.sh
source "$REPO_ROOT/Tools/prototype/build/run-node.sh"
OUT="$(realpath -m "${1:-$REPO_ROOT/Saved/Prototype/web}")"

BUILD_DIR="$(mktemp -d)"
trap 'rm -rf "$BUILD_DIR"' EXIT

echo "Compiling with Emscripten $EMSDK_VERSION..."
REPLAY="$REPO_ROOT/Tools/playtest/ReplaySession.cpp"
compile_all em++ "$BUILD_DIR/objects" "$REPLAY"

# A folder on somebody's PC often holds their name, and the page may be handed on.
if grep -laF -e "$REPO_ROOT" -e "$EMSDK_ROOT" "$BUILD_DIR"/objects/*.o >&2; then
  echo "The files above name a folder of this PC, and so would the page. Tools/prototype/build/compile.sh should keep it out." >&2
  exit 1
fi

# The tables the page reads, laid out as in the repository. A phone downloads them all before
# the game opens, so the rest stays out. One that the code starts to read comes along by itself.
TABLES="$BUILD_DIR/tables"
python3 "$REPO_ROOT/Tools/prototype/build/page-tables.py" "$TABLES" "$BUILD_DIR/objects"

LINK_FLAGS=("$OPTIMIZE" -sMODULARIZE=1 -sEXPORT_ES6=1 -sSINGLE_FILE=1 -sENVIRONMENT=web,worker,node
  -sALLOW_MEMORY_GROWTH=1 -sSTACK_SIZE=8MB -sDYNAMIC_EXECUTION=0 --embed-file "$TABLES@/")
SIM_FLAGS=(-sEXPORTED_FUNCTIONS=_proto_call -sEXPORTED_RUNTIME_METHODS=ccall,FS --no-entry)
REPORT_FLAGS=(-sEXPORTED_RUNTIME_METHODS=callMain,FS)

echo "Linking the game and the playtest report, each as WebAssembly and as JavaScript..."
MADE="$BUILD_DIR/made"
mkdir -p "$MADE"
objects "$BUILD_DIR/objects" "${MODELS[@]}" "${CORE_FILES[@]}"
SIM_OBJECTS=("${OBJECTS[@]}")
objects "$BUILD_DIR/objects" "${MODELS[@]}" "$REPLAY"
REPORT_OBJECTS=("${OBJECTS[@]}")
PIDS=()
em++ "${LINK_FLAGS[@]}" "${SIM_FLAGS[@]}" "${SIM_OBJECTS[@]}" -o "$MADE/sim.mjs" &
PIDS+=($!)
em++ "${LINK_FLAGS[@]}" "${REPORT_FLAGS[@]}" "${REPORT_OBJECTS[@]}" -o "$MADE/report.mjs" &
PIDS+=($!)
em++ "${LINK_FLAGS[@]}" "${SIM_FLAGS[@]}" -sWASM=0 -Wno-deprecated "${SIM_OBJECTS[@]}" -o "$MADE/sim-js.mjs" &
PIDS+=($!)
em++ "${LINK_FLAGS[@]}" "${REPORT_FLAGS[@]}" -sWASM=0 -Wno-deprecated "${REPORT_OBJECTS[@]}" -o "$MADE/report-js.mjs" &
PIDS+=($!)
for Pid in "${PIDS[@]}"; do
  wait "$Pid"
done

# Only now touch the folder, so a build that failed leaves the last good one alone.
mkdir -p "$OUT"
rm -rf "$OUT/parts" # a part that was renamed or removed must not stay in the list
if [[ -d "$REPO_ROOT/Tools/prototype/web" ]]; then
  cp -r "$REPO_ROOT/Tools/prototype/web/." "$OUT/"
else
  echo "The touch screens aren't in this branch yet, so this is the game without a page."
fi
cp "$CORE"/*.js "$MADE"/*.mjs "$OUT/"
# The page that walks through a playtest, which the PC's report uses too.
cp "$REPO_ROOT/Tools/playtest/walk/walk.js" "$REPO_ROOT/Tools/playtest/walk/walk.css" "$OUT/"
# The list of the screens and features that plug themselves in (web/registry.js).
if [[ -d "$OUT/parts" ]]; then
  python3 "$REPO_ROOT/Tools/prototype/build/parts.py" "$OUT"
fi
# A phone is told about every script at once, instead of finding each after the last.
if [[ -f "$OUT/index.html" ]]; then
  python3 "$REPO_ROOT/Tools/prototype/build/preload.py" "$OUT"
fi
# A phone downloads the page before the game starts: the comments stay here, the lines stay numbered.
run_node "$REPO_ROOT/Tools/prototype/build/lean.mjs" "$OUT"
echo
echo "Built $OUT:"
(cd "$OUT" && du -h --apparent-size -- *.mjs core.js numbers.js | sed 's/^/  /')

# Sounds, pictures, music and fonts come through Git LFS. Where they weren't fetched, each is a
# small text file in place of the real one: no browser can play it, and the page quietly writes in
# the phone's own font. Said last, where it is seen, and only as a warning: GitHub's checks build
# without them.
python3 "$REPO_ROOT/Tools/prototype/build/never-downloaded.py" "$OUT"
