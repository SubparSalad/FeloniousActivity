#!/usr/bin/env bash
# Checks that the simulation gives the same answers in a browser as on a PC.
# Builds the playtest replay twice, for this PC and as WebAssembly, has each of the
# five simulated players play a week in both, and compares the session logs and the
# reports. Every byte has to match.
#
# So far this covers the simulation alone. The browser prototype's own core joins it
# once it exists, with one list of commands sent to both builds.
#
# What can differ is the math library: the last digit of a log2, log10 or pow depends
# on the library, and even on the PC's processor (about 1 log10 in 130). The models
# keep those results as 4 byte numbers, which rounds the difference away. A model that
# keeps one as a double, or compares it exactly, is the first thing to suspect here.
#
# Needs a C++ compiler (on CachyOS: sudo pacman -S --needed base-devel) and Emscripten:
# Tools/prototype/build/emsdk-env.sh says how to install it. Changes no files.
# Usage: bash Tools/test-prototype.sh

set -euo pipefail

REPO_ROOT="$(git -C "$(dirname "${BASH_SOURCE[0]}")" rev-parse --show-toplevel)"
SIM="$REPO_ROOT/Plugins/FeloniousSim"
source "$REPO_ROOT/Tools/prototype/build/emsdk-env.sh"

CXX="${CXX:-}"
if [[ -z "$CXX" ]]; then
  for candidate in c++ g++ clang++; do
    if command -v "$candidate" >/dev/null 2>&1; then
      CXX="$candidate"
      break
    fi
  done
fi
if [[ -z "$CXX" ]]; then
  echo "No C++ compiler found. On CachyOS: sudo pacman -S --needed base-devel" >&2
  exit 1
fi

BUILD_DIR="$(mktemp -d)"
trap 'rm -rf "$BUILD_DIR"' EXIT

# Built as Tools/replay-session.sh builds it: the models as Unreal builds them, the
# program like a test file.
MODEL_FLAGS=(-std=c++20 -O2 -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wundef -Werror -fno-exceptions -fno-rtti)
TEST_FLAGS=(-std=c++20 -O1 -Wall -Wextra -Werror)
INCLUDES=(-I "$SIM/Source/FeloniousSim/Public" -I "$SIM/Tests")
# Every model, which is every source file that isn't Unreal's side of the plugin.
mapfile -t MODELS < <(find "$SIM/Source/FeloniousSim/Private" -name '*.cpp' \
  ! -name '*DataRows.cpp' ! -name '*Component.cpp' ! -name '*Subsystem.cpp' ! -name '*Module.cpp' | sort)

# build <compiler> <folder> <program> [link flags]
build() {
  local Compiler="$1" Out="$2" Program="$3" Source Pid
  shift 3
  mkdir -p "$Out"
  local Objects=("$Out/ReplaySession.o") Pids=()
  "$Compiler" "${TEST_FLAGS[@]}" "${INCLUDES[@]}" -c "$REPO_ROOT/Tools/playtest/ReplaySession.cpp" -o "$Out/ReplaySession.o" &
  Pids+=($!)
  for Source in "${MODELS[@]}"; do
    "$Compiler" "${MODEL_FLAGS[@]}" "${INCLUDES[@]}" -c "$Source" -o "$Out/$(basename "$Source" .cpp).o" &
    Pids+=($!)
    Objects+=("$Out/$(basename "$Source" .cpp).o")
  done
  for Pid in "${Pids[@]}"; do
    wait "$Pid"
  done
  "$Compiler" -O2 "${Objects[@]}" -o "$Out/$Program" "$@"
}

echo "Building for this PC with $("$CXX" --version | head -n 1)..."
build "$CXX" "$BUILD_DIR/pc" replay
echo "Building for the browser with Emscripten $EMSDK_VERSION..."
build em++ "$BUILD_DIR/browser" replay.js -sNODERAWFS=1 -sALLOW_MEMORY_GROWTH=1 -sSTACK_SIZE=8MB -sEXIT_RUNTIME=1

export SIM_REPO_ROOT="$REPO_ROOT"
echo
FAILED=0
for Player in careful casual careless impatient pushy; do
  Log="$BUILD_DIR/$Player.log"
  "$BUILD_DIR/pc/replay" --example "$Player" "$Log"
  "$NODE" "$BUILD_DIR/browser/replay.js" --example "$Player" "$Log.browser"
  "$BUILD_DIR/pc/replay" "$Log" >"$Log.report"
  "$NODE" "$BUILD_DIR/browser/replay.js" "$Log" >"$Log.browser.report"
  if cmp -s "$Log" "$Log.browser" && cmp -s "$Log.report" "$Log.browser.report"; then
    echo "  ✓ The $Player player's week is the same in both, all $(wc -l <"$Log") lines of its log"
  else
    echo "  ✗ The $Player player's week differs. The first lines that do (< this PC, > the browser):"
    { diff "$Log" "$Log.browser" || true; diff "$Log.report" "$Log.browser.report" || true; } | cut -c1-200 | sed -n '1,8s/^/      /p'
    FAILED=$((FAILED + 1))
  fi
done

echo
if [[ $FAILED -gt 0 ]]; then
  echo "$FAILED of 5 weeks differ between this PC and the browser."
  exit 1
fi
echo "All 5 weeks match, byte for byte."
