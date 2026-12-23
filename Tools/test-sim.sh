#!/usr/bin/env bash
# Builds and runs the simulation's automated tests against the real data tables
# in Data/: the plant model grown for hundreds of in-game days, thousands of
# seeds, clones and crosses bred, a closet's air with every pest and mold in it, saving and
# loading with crashes, full disks and held files included, the heat model played through whole demo runs,
# weeks of selling, trimming and bagging thousands of times, crafts that go wrong and
# who hears them, a stash built, filled and searched, cash banded into bricks and
# counted, pre-rolls rolled and sold, a thousand rough weeks of close calls,
# months of money washing, a hundred days of running a laundromat,
# the police case file fed by heat and money signals, the people outside
# the door planned against the selling code's own knocks, years of practice in every
# skill, years of a crew working, stealing and talking, weeks of deliveries and
# traffic stops on the real town map, months beside a rival crew, the deputy's
# hour played in every order, a whole first week of demo version one played by
# simulated players of different skill, those weeks played again from their session logs,
# and the full demo's 14 days with two grows.
# No Unreal needed, only a C++ compiler (on CachyOS: sudo pacman -S --needed base-devel).
# Takes a minute or two. GitHub runs it too, on every push and pull request.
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
#
# -ffp-contract=off keeps "multiply, then add" as two steps, which is how Unreal
# builds for Linux. A compiler set up for newer processors joins them into one,
# which moves the last digit of a height or a weight, and then a week played in the
# game doesn't replay the same here. Every script that builds the models uses it.
MODEL_FLAGS=(-std=c++20 -O2 -ffp-contract=off -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wundef -Werror -fno-exceptions -fno-rtti)
# The tests themselves are built without optimizing (-O0). Optimized, they take ten times as
# long to build as the models do, which was most of the time this took.
TEST_FLAGS=(-std=c++20 -O0 -ffp-contract=off -Wall -Wextra -Werror)
INCLUDES=(-I "$SIM/Source/FeloniousSim/Public" -I "$SIM/Tests")
CORES="$(nproc)"

# build <folder> <flags>: builds every file it is given a name for, one for each processor core at a time.
build() {
  local Folder="$1"
  shift
  xargs -P "$CORES" -I{} "$CXX" "$@" "${INCLUDES[@]}" -c "$Folder/{}.cpp" -o "$BUILD_DIR/{}.o"
}

echo "Building with $("$CXX" --version | head -n 1)..."
# The models and the save code, built exactly as Unreal builds them.
MODELS=()
for Model in Growing/PlantModel Growing/StrainGenetics Growing/GrowRoom Growing/GrowProblems Crafting/CraftModel Crafting/CraftTrail Crafting/RecipeLearning Crafting/RecipeNotebook Storage/StashModel Nerve/NerveModel Economy/CashBricks Economy/PreRolls Economy/EconomyModel Economy/RegularsModel Heat/HeatModel \
  Laundering/LaunderingModel Crew/CrewModel Case/CaseModel Custody/CustodyModel Custody/CustodyPast Custody/CaughtKeeps Road/RoadModel Road/RoadCase Rivals/RivalModel Rivals/RivalStreet Property/PropertyModel Property/PropertyMoney Fronts/FrontModel Deputy/DeputyModel \
  Hallway/HallwayModel Hallway/HallwayEconomy Naming/ProductName \
  Progression/SkillModel Progression/SkillHooks Progression/Carryover Gear/GearModel \
  Saving/SaveFields Saving/SaveStore Saving/SaveSections Saving/EconomySaveSections Saving/HeatSaveSections Saving/GrowRoomSaveSections \
  Saving/ProductSaveSections Saving/RegularsSave Saving/PlayerSaveSections Saving/GearSaveSections \
  Saving/BankSaveSections Saving/BrickSaveSections Saving/PreRollSaveSections Saving/CaseSaveSections Saving/CrewSaveSections Saving/CustodySaveSections Saving/RoadSaveSections Saving/RivalSaveSections Saving/PropertySaveSections Saving/FrontSaveSections Saving/DeputySaveSections Playtest/SessionLog; do
  MODELS+=("$Model")
  mkdir -p "$BUILD_DIR/$(dirname "$Model")"
done
printf '%s\n' "${MODELS[@]}" | build "$SIM/Source/FeloniousSim/Private" "${MODEL_FLAGS[@]}"
# The column checks are shared with Unreal too, so they get the strict build as well.
printf '%s\n' '#include "Growing/PlantModelColumns.h"' '#include "Growing/StrainGeneticsColumns.h"' '#include "Growing/GrowRoomColumns.h"' '#include "Crafting/CraftModelColumns.h"' '#include "Heat/HeatModel.h"' \
  '#include "Case/CaseModel.h"' '#include "Crew/CrewModel.h"' '#include "Custody/CustodyModel.h"' '#include "Road/RoadModel.h"' '#include "Rivals/RivalModel.h"' '#include "Property/PropertyModel.h"' '#include "Fronts/FrontModel.h"' '#include "Deputy/DeputyModel.h"' '#include "Progression/SkillModelColumns.h"' '#include "Gear/GearModelColumns.h"' \
  '#include "Storage/StashModelColumns.h"' '#include "Nerve/NerveModelColumns.h"' '#include "Economy/CashBricksColumns.h"' '#include "Economy/PreRollsColumns.h"' \
  'int main() { int N = 0; const auto Count = [&N](const char*, const char*) { ++N; };' \
  '  PlantSim::ValidateRules(PlantSim::FRules{}, Count); PlantSim::ValidateStrain(PlantSim::FStrain{}, Count);' \
  '  PlantSim::ValidateGeneticsRules(PlantSim::FGeneticsRules{}, Count);' \
  '  PlantSim::ValidateRoomRules(PlantSim::FRoomRules{}, Count); PlantSim::ValidateProblem(PlantSim::FProblemRule{}, Count); PlantSim::ValidateRemedy(PlantSim::FRemedy{}, Count);' \
  '  CraftSim::ValidateRules(CraftSim::FRules{}, Count); CraftSim::ValidateRecipe(CraftSim::FRecipe{}, Count);' \
  '  SkillSim::ValidateRules(SkillSim::FRules{}, Count); GearSim::ValidateWear(GearSim::FWear{}, Count); StashSim::ValidateData(StashSim::FData{}, Count); NerveSim::ValidateData(NerveSim::FData{}, Count); CashSim::ValidateData(CashSim::FData{}, Count); PreRollSim::ValidateData(PreRollSim::FData{}, Count);' \
  '  HeatSim::ValidateData(HeatSim::FData{}, Count); CaseSim::ValidateData(CaseSim::FData{}, Count); CrewSim::ValidateData(CrewSim::FData{}, Count);' \
  '  CustodySim::ValidateData(CustodySim::FData{}, Count); RoadSim::ValidateData(RoadSim::FData{}, Count); RivalSim::ValidateData(RivalSim::FData{}, Count); PropertySim::ValidateData(PropertySim::FData{}, Count); FrontSim::ValidateData(FrontSim::FData{}, Count); DeputySim::ValidateData(DeputySim::FData{}, Count); return N > 0 ? 0 : 1; }' \
  > "$BUILD_DIR/ColumnsCheck.cpp"
"$CXX" "${MODEL_FLAGS[@]}" "${INCLUDES[@]}" -fsyntax-only "$BUILD_DIR/ColumnsCheck.cpp"
# They link in this order, which is the order they are shown in: each model's own tests
# first, then the playthroughs of version one's week and the full demo's 14 days.
TEST_FILES=(PlantModelTests DebugGrowerTests StrainGeneticsTests GrowRoomTests SaveTests SaveFaultTests GrowRoomSaveTests HeatModelTests HeatSaveTests ProductSaveTests PlayerSaveTests GearSaveTests BankSaveTests BrickSaveTests PreRollSaveTests CaseSaveTests CrewSaveTests CustodySaveTests RoadSaveTests RivalSaveTests PropertySaveTests FrontSaveTests DeputySaveTests SaveCoverageTests SaveRangesTests SaveFixtureTests EconomyModelTests EconomySaveTests CraftModelTests CraftTrailTests RecipeLearningTests RecipeNotebookTests StashModelTests NerveModelTests CashBricksTests PreRollTests LaunderingModelTests RegularsModelTests CaseModelTests HallwayModelTests SkillModelTests GearModelTests HomemadeGearTests ScaleDriftTests ProductNameTests CrewModelTests CustodyModelTests CaughtKeepsTests RoadModelTests RivalModelTests PropertyModelTests FrontModelTests DeputyModelTests SaveStressTests SessionLogTests WeekPlaythroughTests DemoPlaythroughTests WholeGameTests FuzzGrowTests FuzzSellTests TestMain)
printf '%s\n' "${TEST_FILES[@]}" | build "$SIM/Tests" "${TEST_FLAGS[@]}"
OBJECTS=()
for Name in "${MODELS[@]}" "${TEST_FILES[@]}"; do
  OBJECTS+=("$BUILD_DIR/$Name.o")
done
"$CXX" "${OBJECTS[@]}" -o "$BUILD_DIR/sim-tests"

# Each core picks up the next test, the long playthroughs at the end of the list first.
# What they print is kept, and shown in the list's order.
export SIM_REPO_ROOT="$REPO_ROOT"
COUNT="$("$BUILD_DIR/sim-tests" --count)"
echo "Running $COUNT tests..."
mkdir "$BUILD_DIR/out"
seq "$COUNT" -1 1 | xargs -P "$CORES" -I{} sh -c '"$1/sim-tests" "$2" > "$1/out/$2.txt" 2>&1 || true' sh "$BUILD_DIR" {}

echo
PASSED=0
FAILED=()
for ((Number = 1; Number <= COUNT; ++Number)); do
  Printed="$(< "$BUILD_DIR/out/$Number.txt")"
  echo "${Printed%$'\n\n'? of 1 tests passed.}"
  if [[ "$Printed" == *$'\n1 of 1 tests passed.' ]]; then
    PASSED=$((PASSED + 1))
  else
    [[ "$Printed" == *$'\n0 of 1 tests passed.' ]] || echo "  CRASHED before its end"
    FAILED+=("${Printed%%$'\n'*}")
  fi
done

echo
if [[ "$PASSED" != "$COUNT" ]]; then
  echo "These failed. What they found is above, under the same words:"
  printf '  %s\n' "${FAILED[@]}"
fi
echo "$PASSED of $COUNT tests passed."
[[ "$PASSED" == "$COUNT" ]]
