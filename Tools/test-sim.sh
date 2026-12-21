#!/usr/bin/env bash
# Builds and runs the simulation's automated tests: the plant model grown for
# hundreds of in-game days against the real data tables in Data/, and saving and
# loading, crashes included. No Unreal needed, only a C++ compiler
# (on CachyOS: sudo pacman -S --needed base-devel).
# hundreds of in-game days, and the heat model played through whole demo runs,
# against the real data tables in Data/. No Unreal
# needed, only a C++ compiler (on CachyOS: sudo pacman -S --needed base-devel).
# hundreds of in-game days, and the selling and money model played for weeks,
# against the real data tables in Data/. No Unreal needed, only a C++ compiler
# (on CachyOS: sudo pacman -S --needed base-devel).
# Takes a few seconds. GitHub runs it too, on every push and pull request.
# Usage: bash Tools/test-sim.sh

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

BUILD_DIR="$(mktemp -d)"
trap 'rm -rf "$BUILD_DIR"' EXIT

# The model is built with stricter warnings than Unreal uses, and without
# exceptions or RTTI as Unreal builds it, so problems show up here first.
MODEL_FLAGS=(-std=c++20 -O2 -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wundef -Werror -fno-exceptions -fno-rtti)
TEST_FLAGS=(-std=c++20 -O2 -Wall -Wextra -Werror)
INCLUDES=(-I "$SIM/Source/FeloniousSim/Public" -I "$SIM/Tests")

echo "Building with $("$CXX" --version | head -n 1)..."
"$CXX" "${MODEL_FLAGS[@]}" "${INCLUDES[@]}" -c "$SIM/Source/FeloniousSim/Private/Growing/PlantModel.cpp" -o "$BUILD_DIR/PlantModel.o"
# The save code, also built exactly as Unreal builds it.
SAVE_OBJECTS=()
for source in SaveFields SaveStore SaveSections; do
  "$CXX" "${MODEL_FLAGS[@]}" "${INCLUDES[@]}" -c "$SIM/Source/FeloniousSim/Private/Saving/$source.cpp" -o "$BUILD_DIR/$source.o"
  SAVE_OBJECTS+=("$BUILD_DIR/$source.o")
done
"$CXX" "${MODEL_FLAGS[@]}" "${INCLUDES[@]}" -c "$SIM/Source/FeloniousSim/Private/Economy/EconomyModel.cpp" -o "$BUILD_DIR/EconomyModel.o"
# The column checks are shared with Unreal too, so they get the strict build as well.
printf '%s\n' '#include "Growing/PlantModelColumns.h"' '#include "Heat/HeatModel.h"' \
  'int main() { int N = 0; const auto Count = [&N](const char*, const char*) { ++N; };' \
  '  PlantSim::ValidateRules(PlantSim::FRules{}, Count); PlantSim::ValidateStrain(PlantSim::FStrain{}, Count);' \
  '  HeatSim::ValidateData(HeatSim::FData{}, Count); return N > 0 ? 0 : 1; }' \
  > "$BUILD_DIR/ColumnsCheck.cpp"
"$CXX" "${MODEL_FLAGS[@]}" "${INCLUDES[@]}" -fsyntax-only "$BUILD_DIR/ColumnsCheck.cpp"
"$CXX" "${TEST_FLAGS[@]}" "${INCLUDES[@]}" -c "$SIM/Tests/PlantModelTests.cpp" -o "$BUILD_DIR/PlantModelTests.o"
"$CXX" "${TEST_FLAGS[@]}" "${INCLUDES[@]}" -c "$SIM/Tests/SaveTests.cpp" -o "$BUILD_DIR/SaveTests.o"
"$CXX" "$BUILD_DIR/PlantModel.o" "${SAVE_OBJECTS[@]}" "$BUILD_DIR/PlantModelTests.o" "$BUILD_DIR/SaveTests.o" -o "$BUILD_DIR/sim-tests"
"$CXX" "${MODEL_FLAGS[@]}" "${INCLUDES[@]}" -c "$SIM/Source/FeloniousSim/Private/Heat/HeatModel.cpp" -o "$BUILD_DIR/HeatModel.o"
# The two test files are the slow part of the build, so they compile side by side.
"$CXX" "${TEST_FLAGS[@]}" "${INCLUDES[@]}" -c "$SIM/Tests/PlantModelTests.cpp" -o "$BUILD_DIR/PlantModelTests.o" &
plant_tests=$!
"$CXX" "${TEST_FLAGS[@]}" "${INCLUDES[@]}" -c "$SIM/Tests/HeatModelTests.cpp" -o "$BUILD_DIR/HeatModelTests.o" &
heat_tests=$!
wait "$plant_tests"
wait "$heat_tests"
"$CXX" "$BUILD_DIR/PlantModel.o" "$BUILD_DIR/HeatModel.o" "$BUILD_DIR/PlantModelTests.o" "$BUILD_DIR/HeatModelTests.o" -o "$BUILD_DIR/sim-tests"
"$CXX" "${TEST_FLAGS[@]}" "${INCLUDES[@]}" -c "$SIM/Tests/EconomyModelTests.cpp" -o "$BUILD_DIR/EconomyModelTests.o"
"$CXX" "$BUILD_DIR/PlantModel.o" "$BUILD_DIR/EconomyModel.o" "$BUILD_DIR/PlantModelTests.o" "$BUILD_DIR/EconomyModelTests.o" -o "$BUILD_DIR/plant-tests"

echo
SIM_REPO_ROOT="$REPO_ROOT" "$BUILD_DIR/sim-tests"
