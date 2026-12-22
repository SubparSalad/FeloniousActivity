#!/usr/bin/env bash
# Builds and runs the simulation's automated tests against the real data tables
# in Data/: the plant model grown for hundreds of in-game days, thousands of
# seeds, clones and crosses bred, a closet's air with every pest and mold in it, saving and
# loading with crashes, full disks and held files included, the heat model played through whole demo runs,
# weeks of selling, trimming and bagging thousands of times, crafts that go wrong and
# who hears them, a stash built, filled and searched, cash banded into bricks and
# counted, pre-rolls rolled and sold, a thousand rough weeks of close calls,
# months of money washing,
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
TEST_FLAGS=(-std=c++20 -O2 -ffp-contract=off -Wall -Wextra -Werror)
INCLUDES=(-I "$SIM/Source/FeloniousSim/Public" -I "$SIM/Tests")

echo "Building with $("$CXX" --version | head -n 1)..."
# The models and the save code, built exactly as Unreal builds them.
MODEL_OBJECTS=()
for Model in Growing/PlantModel Growing/StrainGenetics Growing/GrowRoom Growing/GrowProblems Crafting/CraftModel Crafting/CraftTrail Crafting/RecipeLearning Crafting/RecipeNotebook Storage/StashModel Nerve/NerveModel Economy/CashBricks Economy/PreRolls Economy/EconomyModel Economy/RegularsModel Heat/HeatModel \
  Laundering/LaunderingModel Crew/CrewModel Case/CaseModel Custody/CustodyModel Custody/CustodyPast Custody/CaughtKeeps Road/RoadModel Road/RoadCase Rivals/RivalModel Rivals/RivalStreet Property/PropertyModel Property/PropertyMoney Deputy/DeputyModel \
  Hallway/HallwayModel Hallway/HallwayEconomy \
  Progression/SkillModel Progression/SkillHooks Progression/Carryover Gear/GearModel \
  Saving/SaveFields Saving/SaveStore Saving/SaveSections Saving/EconomySaveSections Saving/HeatSaveSections Saving/GrowRoomSaveSections \
  Saving/ProductSaveSections Saving/RegularsSave Saving/PlayerSaveSections Saving/GearSaveSections \
  Saving/BankSaveSections Saving/BrickSaveSections Saving/PreRollSaveSections Saving/CaseSaveSections Saving/CrewSaveSections Saving/CustodySaveSections Saving/RoadSaveSections Saving/RivalSaveSections Saving/PropertySaveSections Saving/DeputySaveSections Playtest/SessionLog; do
  "$CXX" "${MODEL_FLAGS[@]}" "${INCLUDES[@]}" -c "$SIM/Source/FeloniousSim/Private/$Model.cpp" -o "$BUILD_DIR/$(basename "$Model").o"
  MODEL_OBJECTS+=("$BUILD_DIR/$(basename "$Model").o")
done
# The column checks are shared with Unreal too, so they get the strict build as well.
printf '%s\n' '#include "Growing/PlantModelColumns.h"' '#include "Growing/StrainGeneticsColumns.h"' '#include "Growing/GrowRoomColumns.h"' '#include "Crafting/CraftModelColumns.h"' '#include "Heat/HeatModel.h"' \
  '#include "Case/CaseModel.h"' '#include "Crew/CrewModel.h"' '#include "Custody/CustodyModel.h"' '#include "Road/RoadModel.h"' '#include "Rivals/RivalModel.h"' '#include "Property/PropertyModel.h"' '#include "Deputy/DeputyModel.h"' '#include "Progression/SkillModelColumns.h"' '#include "Gear/GearModelColumns.h"' \
  '#include "Storage/StashModelColumns.h"' '#include "Nerve/NerveModelColumns.h"' '#include "Economy/CashBricksColumns.h"' '#include "Economy/PreRollsColumns.h"' \
  'int main() { int N = 0; const auto Count = [&N](const char*, const char*) { ++N; };' \
  '  PlantSim::ValidateRules(PlantSim::FRules{}, Count); PlantSim::ValidateStrain(PlantSim::FStrain{}, Count);' \
  '  PlantSim::ValidateGeneticsRules(PlantSim::FGeneticsRules{}, Count);' \
  '  PlantSim::ValidateRoomRules(PlantSim::FRoomRules{}, Count); PlantSim::ValidateProblem(PlantSim::FProblemRule{}, Count); PlantSim::ValidateRemedy(PlantSim::FRemedy{}, Count);' \
  '  CraftSim::ValidateRules(CraftSim::FRules{}, Count); CraftSim::ValidateRecipe(CraftSim::FRecipe{}, Count);' \
  '  SkillSim::ValidateRules(SkillSim::FRules{}, Count); GearSim::ValidateWear(GearSim::FWear{}, Count); StashSim::ValidateData(StashSim::FData{}, Count); NerveSim::ValidateData(NerveSim::FData{}, Count); CashSim::ValidateData(CashSim::FData{}, Count); PreRollSim::ValidateData(PreRollSim::FData{}, Count);' \
  '  HeatSim::ValidateData(HeatSim::FData{}, Count); CaseSim::ValidateData(CaseSim::FData{}, Count); CrewSim::ValidateData(CrewSim::FData{}, Count);' \
  '  CustodySim::ValidateData(CustodySim::FData{}, Count); RoadSim::ValidateData(RoadSim::FData{}, Count); RivalSim::ValidateData(RivalSim::FData{}, Count); PropertySim::ValidateData(PropertySim::FData{}, Count); DeputySim::ValidateData(DeputySim::FData{}, Count); return N > 0 ? 0 : 1; }' \
  > "$BUILD_DIR/ColumnsCheck.cpp"
"$CXX" "${MODEL_FLAGS[@]}" "${INCLUDES[@]}" -fsyntax-only "$BUILD_DIR/ColumnsCheck.cpp"
# The test files are the slow part of the build, so they compile side by side.
# They link in this order, which is the order they run: each model's own tests
# first, then the playthroughs of version one's week and the full demo's 14 days.
TEST_FILES=(PlantModelTests StrainGeneticsTests GrowRoomTests SaveTests SaveFaultTests GrowRoomSaveTests HeatModelTests HeatSaveTests ProductSaveTests PlayerSaveTests GearSaveTests BankSaveTests BrickSaveTests PreRollSaveTests CaseSaveTests CrewSaveTests CustodySaveTests RoadSaveTests RivalSaveTests PropertySaveTests DeputySaveTests SaveCoverageTests SaveRangesTests SaveFixtureTests EconomyModelTests EconomySaveTests CraftModelTests CraftTrailTests RecipeLearningTests RecipeNotebookTests StashModelTests NerveModelTests CashBricksTests PreRollTests LaunderingModelTests RegularsModelTests CaseModelTests HallwayModelTests SkillModelTests GearModelTests HomemadeGearTests ScaleDriftTests CrewModelTests CustodyModelTests CaughtKeepsTests RoadModelTests RivalModelTests PropertyModelTests DeputyModelTests SaveStressTests SessionLogTests WeekPlaythroughTests DemoPlaythroughTests WholeGameTests TestMain)
PIDS=()
for Tests in "${TEST_FILES[@]}"; do
  "$CXX" "${TEST_FLAGS[@]}" "${INCLUDES[@]}" -c "$SIM/Tests/$Tests.cpp" -o "$BUILD_DIR/$Tests.o" &
  PIDS+=($!)
done
for Pid in "${PIDS[@]}"; do
  wait "$Pid"
done
TEST_OBJECTS=()
for Tests in "${TEST_FILES[@]}"; do
  TEST_OBJECTS+=("$BUILD_DIR/$Tests.o")
done
"$CXX" "${MODEL_OBJECTS[@]}" "${TEST_OBJECTS[@]}" -o "$BUILD_DIR/sim-tests"

echo
SIM_REPO_ROOT="$REPO_ROOT" "$BUILD_DIR/sim-tests"
