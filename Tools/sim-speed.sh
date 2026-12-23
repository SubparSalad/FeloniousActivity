#!/usr/bin/env bash
# Checks that no change made the simulation much slower. It plays each part of the game at
# the size it grows to (the whole town as customers, a full crew, a warehouse of plants, and
# more), counts the steps of work that takes, and compares them with the numbers recorded in
# Tools/speed/simulation.csv. A count is the same on every PC, however busy it is.
#
# How to read it, and what to do when it fails: docs/guides/simulation-speed.md.
# Takes under a minute. Needs g++ and Python 3 (on CachyOS: sudo pacman -S --needed base-devel python).
# GitHub runs it too, on every push and pull request.
#
# Usage:
#   bash Tools/sim-speed.sh                  check everything
#   bash Tools/sim-speed.sh Town Save        check only these rows of the table
#   bash Tools/sim-speed.sh --record Town    write new numbers for a row, after a change that is meant to cost more
#   bash Tools/sim-speed.sh --time           show real milliseconds on this PC instead, and judge nothing

set -euo pipefail

REPO_ROOT="$(git -C "$(dirname "${BASH_SOURCE[0]}")" rev-parse --show-toplevel)"
SIM="$REPO_ROOT/Plugins/FeloniousSim"

# Counting: g++ puts a call at every step (Tools/speed/StepCounter.cpp has it), and every copy
# of a block of memory stays a call that can be counted. Optimized only a little (-Og),
# because then two versions of g++ make nearly the same steps, which a fully optimized build
# doesn't. Another compiler counts something else altogether.
COUNTED=(-std=c++20 -Og -ffp-contract=off -fno-exceptions -fno-rtti -fsanitize-coverage=trace-pc -mstringop-strategy=libcall)
COUNTED_LINK=(-Wl,--wrap=memcpy,--wrap=memmove,--wrap=memset -T "$REPO_ROOT/Tools/speed/library-bytes.ld")
if [[ "${1:-}" == --flags ]]; then # for Tools/tests/test_sim_speed.py
  printf '%s\n' "${COUNTED[*]}" "${COUNTED_LINK[*]}"
  exit
fi

# The models are found as Tools/test-sim.sh finds them, so a new one is built here too.
source "$REPO_ROOT/Tools/sim-files.sh"
mapfile -t MODELS < <(sim_models "$REPO_ROOT")
if [[ "${1:-}" == --models ]]; then # for the same tests
  printf '%s\n' "${MODELS[@]}"
  exit
fi

CXX=g++
MODEL_FLAGS=("${COUNTED[@]}")
LINK_FLAGS=("${COUNTED_LINK[@]}")
COUNTER_FLAGS=(-DSIM_SPEED_COUNTS)
for Argument in "$@"; do
  if [[ "$Argument" == --time ]]; then
    # As the game is built: optimized, and with Clang where there is one.
    command -v clang++ >/dev/null 2>&1 && CXX=clang++
    MODEL_FLAGS=(-std=c++20 -O2 -ffp-contract=off -fno-exceptions -fno-rtti)
    LINK_FLAGS=()
    COUNTER_FLAGS=()
  fi
done
for Needed in "$CXX" python3; do
  if ! command -v "$Needed" >/dev/null 2>&1; then
    echo "$Needed not found. On CachyOS: sudo pacman -S --needed base-devel python" >&2
    exit 1
  fi
done

BUILD_DIR="$(mktemp -d)"
trap 'rm -rf "$BUILD_DIR"' EXIT
INCLUDES=(-I "$SIM/Source/FeloniousSim/Public" -I "$SIM/Tests" -I "$BUILD_DIR")
sim_save_list "$REPO_ROOT" "$BUILD_DIR/SaveSystemList.h" # SimSpeed.cpp writes and reads every section

echo "Building with $("$CXX" --version | head -n 1)..." >&2
OBJECTS=()
for Model in "${MODELS[@]}"; do
  mkdir -p "$BUILD_DIR/$(dirname "$Model")"
  OBJECTS+=("$BUILD_DIR/$Model.o")
done
"$CXX" -std=c++20 -O1 -ffp-contract=off -Wall -Wextra -Werror "${INCLUDES[@]}" -c "$REPO_ROOT/Tools/speed/SimSpeed.cpp" -o "$BUILD_DIR/SimSpeed.o" &
Players=$!
"$CXX" -std=c++20 -O2 -Wall -Wextra -Werror "${COUNTER_FLAGS[@]}" -c "$REPO_ROOT/Tools/speed/StepCounter.cpp" -o "$BUILD_DIR/StepCounter.o"
printf '%s\n' "${MODELS[@]}" | xargs -P "$(nproc)" -I{} "$CXX" "${MODEL_FLAGS[@]}" "${INCLUDES[@]}" -c "$SIM/Source/FeloniousSim/Private/{}.cpp" -o "$BUILD_DIR/{}.o"
wait "$Players"
# The models come first: what they share with the players of the benchmarks (lists growing, for
# one) is then taken from them, and counted.
"$CXX" "${OBJECTS[@]}" "$BUILD_DIR/SimSpeed.o" "$BUILD_DIR/StepCounter.o" "${LINK_FLAGS[@]}" -o "$BUILD_DIR/sim-speed"

SIM_REPO_ROOT="$REPO_ROOT" python3 "$REPO_ROOT/Tools/sim-speed.py" --program "$BUILD_DIR/sim-speed" \
  --compiler "$CXX $("$CXX" -dumpversion | cut -d. -f1)" "$@"
