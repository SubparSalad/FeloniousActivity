#!/usr/bin/env bash
# Plays the whole game for eleven months at a time, as six kinds of player, and
# reports where its economy breaks: money, rungs of the ladder, arrests, and which
# systems matter. It uses the game's own code where that exists and numbers from
# the design pages where it doesn't (Tools/balance/long-game.csv says which).
#
# It changes numbers only on scratch copies of Data/, never the real tables.
# Writes docs/balance/long-game.json and the tables in docs/balance/long-game.md.
# Takes about two minutes. Needs a C++ compiler and Python 3
# (on CachyOS: sudo pacman -S --needed base-devel python).
#
# Usage:
#   bash Tools/long-game.sh                       everything
#   bash Tools/long-game.sh --only BiggerDown     one line of Tools/balance/long-game-tries.csv; writes nothing
#   bash Tools/long-game.sh --quick               checks that it all runs (GitHub does this)

set -euo pipefail

REPO_ROOT="$(git -C "$(dirname "${BASH_SOURCE[0]}")" rev-parse --show-toplevel)"
SIM="$REPO_ROOT/Plugins/FeloniousSim"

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
if ! command -v python3 >/dev/null 2>&1; then
  echo "Python 3 not found. On CachyOS: sudo pacman -S --needed python" >&2
  exit 1
fi

BUILD_DIR="$(mktemp -d)"
trap 'rm -rf "$BUILD_DIR"' EXIT

# Built as Tools/test-sim.sh builds the tests: the models as Unreal builds them,
# the playthrough like a test file.
MODEL_FLAGS=(-std=c++20 -O2 -ffp-contract=off -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wundef -Werror -fno-exceptions -fno-rtti)
TEST_FLAGS=(-std=c++20 -O2 -ffp-contract=off -Wall -Wextra -Werror)
INCLUDES=(-I "$SIM/Source/FeloniousSim/Public" -I "$SIM/Tests")

echo "Building the playthrough with $("$CXX" --version | head -n 1)..." >&2
MODELS=(Growing/PlantModel Growing/GrowLights Growing/StrainGenetics Growing/GrowRoom Growing/GrowProblems Crafting/CraftModel Economy/EconomyModel Economy/Haggle Economy/OfferLess Economy/BiggerBags Economy/RegularsModel Heat/HeatModel \
  Laundering/LaunderingModel Crew/CrewModel Case/CaseModel Road/RoadModel Road/RoadCase Property/PropertyModel Property/PropertyMoney \
  Progression/SkillModel Progression/SkillHooks Progression/Carryover)
OBJECTS=()
for Model in "${MODELS[@]}"; do
  mkdir -p "$BUILD_DIR/$(dirname "$Model")"
  OBJECTS+=("$BUILD_DIR/$Model.o")
done
# The models are built one for each processor core at a time, as Tools/test-sim.sh builds them, with
# the playthrough beside them: the last pipe carries nothing, it is there to run both at once.
# Nothing is started with "&". A program started that way ignores Ctrl-C, and the compilers used to
# run on after the script had been stopped.
printf '%s\n' "${MODELS[@]}" \
  | xargs -P "$(nproc)" -I{} "$CXX" "${MODEL_FLAGS[@]}" "${INCLUDES[@]}" -c "$SIM/Source/FeloniousSim/Private/{}.cpp" -o "$BUILD_DIR/{}.o" \
  | "$CXX" "${TEST_FLAGS[@]}" "${INCLUDES[@]}" -c "$REPO_ROOT/Tools/balance/LongGame.cpp" -o "$BUILD_DIR/LongGame.o"
"$CXX" "${OBJECTS[@]}" "$BUILD_DIR/LongGame.o" -o "$BUILD_DIR/long-game"

# The scratch copies of Data/ that the script plays on go into the build's folder, which is removed
# however this ends, also when nothing could tidy up: `kill -9`, or a machine out of memory.
# A closed terminal stops the Python part, which tidies up as it goes. This script waits for it: without
# this line it removed the folder at once, under the copies still being written, and left the folder behind.
trap ':' HUP
TMPDIR="$BUILD_DIR" python3 "$REPO_ROOT/Tools/long-game.py" --binary "$BUILD_DIR/long-game" "$@"
