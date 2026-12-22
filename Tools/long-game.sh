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
OBJECTS=()
PIDS=()
for Model in Growing/PlantModel Growing/StrainGenetics Growing/GrowRoom Growing/GrowProblems Crafting/CraftModel Economy/EconomyModel Economy/RegularsModel Heat/HeatModel \
  Laundering/LaunderingModel Crew/CrewModel Case/CaseModel Road/RoadModel Road/RoadCase Property/PropertyModel Property/PropertyMoney \
  Progression/SkillModel Progression/SkillHooks Progression/Carryover; do
  "$CXX" "${MODEL_FLAGS[@]}" "${INCLUDES[@]}" -c "$SIM/Source/FeloniousSim/Private/$Model.cpp" -o "$BUILD_DIR/$(basename "$Model").o" &
  PIDS+=($!)
  OBJECTS+=("$BUILD_DIR/$(basename "$Model").o")
done
"$CXX" "${TEST_FLAGS[@]}" "${INCLUDES[@]}" -c "$REPO_ROOT/Tools/balance/LongGame.cpp" -o "$BUILD_DIR/LongGame.o" &
PIDS+=($!)
for Pid in "${PIDS[@]}"; do
  wait "$Pid"
done
"$CXX" "${OBJECTS[@]}" "$BUILD_DIR/LongGame.o" -o "$BUILD_DIR/long-game"

python3 "$REPO_ROOT/Tools/long-game.py" --binary "$BUILD_DIR/long-game" "$@"
