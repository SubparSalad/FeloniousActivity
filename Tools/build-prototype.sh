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
# The line and jar screens are built but not in the game yet (Tools/prototype/hands/), so a phone
# doesn't download them. The slice that puts them in takes this line out.
rm -f "$OUT"/line.js "$OUT"/line.css "$OUT"/jars.js "$OUT"/jars.css "$OUT"/handsounds.js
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
echo
echo "Built $OUT:"
(cd "$OUT" && du -h --apparent-size -- *.mjs core.js numbers.js | sed 's/^/  /')

# Sounds come through Git LFS. Where they weren't fetched, each is a small text file in place of
# the sound, which no browser can play. Said last, where it is seen, and only as a warning:
# GitHub's checks build without the sounds.
POINTERS=0
for Sound in "$OUT"/sounds/*; do
  First=""
  if [[ -f "$Sound" ]]; then
    IFS= read -r -n 23 First < "$Sound" || true
  fi
  if [[ "$First" == "version https://git-lfs" ]]; then
    POINTERS=$((POINTERS + 1))
  fi
done
if ((POINTERS > 0)); then
  echo >&2
  echo "WARNING: $POINTERS of the sounds were never downloaded, so this page plays made-up tones in their place. To get them, run: git lfs pull  (then build again)" >&2
fi
