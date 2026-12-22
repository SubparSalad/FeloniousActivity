#!/usr/bin/env bash
# Sweeps version one's main numbers (starting cash, rent, prices, yield, grow
# speed and more) and shows what each does to the first week, for each kind of
# simulated player. The levers are listed in Tools/balance/levers.csv.
#
# It changes numbers only on scratch copies of Data/, never the real tables, and
# plays every week with the week playthrough test's own code.
# Writes docs/balance/week-one.md (the report) and Saved/Balance/week-one.html
# (the interactive page; open it in a browser). Takes about a minute.
# Needs a C++ compiler and Python 3 (on CachyOS: sudo pacman -S --needed base-devel python).
#
# Usage:
#   bash Tools/balance-sweep.sh                         the full sweep, every pair of levers too
#   bash Tools/balance-sweep.sh --no-pairs              one lever at a time only (a few seconds)
#   bash Tools/balance-sweep.sh --try GrowSpeed=24 --try FirstText=4
#                                                       try a combination; prints the difference, writes nothing
#   bash Tools/balance-sweep.sh --quick                 checks that it all runs (GitHub does this)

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
# the week program like a test file.
MODEL_FLAGS=(-std=c++20 -O2 -ffp-contract=off -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wundef -Werror -fno-exceptions -fno-rtti)
TEST_FLAGS=(-std=c++20 -O2 -ffp-contract=off -Wall -Wextra -Werror)
INCLUDES=(-I "$SIM/Source/FeloniousSim/Public" -I "$SIM/Tests")

echo "Building the week program with $("$CXX" --version | head -n 1)..." >&2
OBJECTS=()
PIDS=()
for Model in Growing/PlantModel Growing/GrowRoom Growing/GrowProblems Crafting/CraftModel Crafting/RecipeLearning Crafting/RecipeNotebook Nerve/NerveModel Economy/EconomyModel Economy/RegularsModel Heat/HeatModel \
  Progression/SkillModel Progression/SkillHooks Progression/Carryover Gear/GearModel \
  Saving/SaveFields Saving/SaveStore Saving/SaveSections Saving/EconomySaveSections Saving/ProductSaveSections Saving/GrowRoomSaveSections Saving/RegularsSave Saving/PlayerSaveSections Playtest/SessionLog; do
  "$CXX" "${MODEL_FLAGS[@]}" "${INCLUDES[@]}" -c "$SIM/Source/FeloniousSim/Private/$Model.cpp" -o "$BUILD_DIR/$(basename "$Model").o" &
  PIDS+=($!)
  OBJECTS+=("$BUILD_DIR/$(basename "$Model").o")
done
"$CXX" "${TEST_FLAGS[@]}" "${INCLUDES[@]}" -c "$REPO_ROOT/Tools/balance/WeekSweep.cpp" -o "$BUILD_DIR/WeekSweep.o" &
PIDS+=($!)
for Pid in "${PIDS[@]}"; do
  wait "$Pid"
done
"$CXX" "${OBJECTS[@]}" "$BUILD_DIR/WeekSweep.o" -o "$BUILD_DIR/week-sweep"

python3 "$REPO_ROOT/Tools/balance-sweep.py" --binary "$BUILD_DIR/week-sweep" "$@"
