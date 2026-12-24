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
MODELS=(Growing/PlantModel Growing/StrainGenetics Growing/GrowRoom Growing/GrowProblems Growing/GrowLights Day/DayModel Crafting/CraftModel Crafting/RecipeLearning Crafting/RecipeNotebook Nerve/NerveModel Economy/EconomyModel Economy/Haggle Economy/OfferLess Economy/BiggerBags Economy/RegularsModel Heat/HeatModel \
  Progression/SkillModel Progression/SkillHooks Progression/Carryover Progression/RunEnd Gear/GearModel \
  Saving/SaveFields Saving/SaveStore Saving/SaveSections Saving/EconomySaveSections Saving/HaggleSave Saving/ProductSaveSections Saving/GrowRoomSaveSections Saving/RegularsSave Saving/PlayerSaveSections Playtest/SessionLog)
OBJECTS=()
for Model in "${MODELS[@]}"; do
  mkdir -p "$BUILD_DIR/$(dirname "$Model")"
  OBJECTS+=("$BUILD_DIR/$Model.o")
done
# The models are built one for each processor core at a time, as Tools/test-sim.sh builds them, with
# the week program beside them: the last pipe carries nothing, it is there to run both at once.
# Nothing is started with "&". A program started that way ignores Ctrl-C, and the compilers used to
# run on after the script had been stopped.
printf '%s\n' "${MODELS[@]}" \
  | xargs -P "$(nproc)" -I{} "$CXX" "${MODEL_FLAGS[@]}" "${INCLUDES[@]}" -c "$SIM/Source/FeloniousSim/Private/{}.cpp" -o "$BUILD_DIR/{}.o" \
  | "$CXX" "${TEST_FLAGS[@]}" "${INCLUDES[@]}" -c "$REPO_ROOT/Tools/balance/WeekSweep.cpp" -o "$BUILD_DIR/WeekSweep.o"
"$CXX" "${OBJECTS[@]}" "$BUILD_DIR/WeekSweep.o" -o "$BUILD_DIR/week-sweep"

# The scratch copies of Data/ that the script plays on go into the build's folder, which is removed
# however this ends, also when nothing could tidy up: `kill -9`, or a machine out of memory.
# A closed terminal stops the Python part, which tidies up as it goes. This script waits for it: without
# this line it removed the folder at once, under the copies still being written, and left the folder behind.
trap ':' HUP
TMPDIR="$BUILD_DIR" python3 "$REPO_ROOT/Tools/balance-sweep.py" --binary "$BUILD_DIR/week-sweep" "$@"
