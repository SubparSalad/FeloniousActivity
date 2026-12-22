#!/usr/bin/env bash
# Baseline build of the untouched simulation, in parallel, objects kept for reuse.
set -euo pipefail
SIM="$1"; OUT="$2"; CXX="${3:-g++}"; OPT="${4:--O2}"
mkdir -p "$OUT"
{
  for f in Growing/PlantModel Crafting/CraftModel Economy/EconomyModel Economy/RegularsModel Heat/HeatModel \
    Laundering/LaunderingModel Crew/CrewModel Case/CaseModel Hallway/HallwayModel Hallway/HallwayEconomy \
    Progression/SkillModel Progression/SkillHooks Progression/Carryover Saving/SaveFields Saving/SaveStore Saving/SaveSections \
    Saving/EconomySaveSections Saving/HeatSaveSections Saving/ProductSaveSections Saving/RegularsSave Playtest/SessionLog; do
    echo "$CXX -std=c++20 $OPT -fno-exceptions -fno-rtti -w -I $SIM/Source/FeloniousSim/Public -I $SIM/Tests -c $SIM/Source/FeloniousSim/Private/$f.cpp -o $OUT/$(basename $f).o"
  done
  for t in ${TESTS:-PlantModelTests SaveTests HeatModelTests HeatSaveTests ProductSaveTests EconomyModelTests EconomySaveTests CraftModelTests LaunderingModelTests RegularsModelTests CaseModelTests HallwayModelTests SkillModelTests CrewModelTests SessionLogTests WeekPlaythroughTests TestMain}; do
    echo "$CXX -std=c++20 $OPT -w -I $SIM/Source/FeloniousSim/Public -I $SIM/Tests -c $SIM/Tests/$t.cpp -o $OUT/$t.o"
  done
} | xargs -P 4 -I{} bash -c '{}'
