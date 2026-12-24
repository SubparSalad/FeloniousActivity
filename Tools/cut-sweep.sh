#!/usr/bin/env bash
# Plays the grower's cut (the preset GrowersCut) for two weeks with each kind of simulated player, and
# shows how the design's two targets for "the price follows the bud" stand: the careful player takes
# clearly more money than the shortcut player, and a careless first week still pays the rent.
#
# It changes numbers only on scratch copies of Data/, never the real tables, and plays every week with
# the week playthrough test's own code. Writes docs/balance/grower-cut.md. Takes a few minutes.
# Needs a C++ compiler and Python 3 (on CachyOS: sudo pacman -S --needed base-devel python).
#
# Usage:
#   bash Tools/cut-sweep.sh                       the report, into docs/balance/grower-cut.md
#   bash Tools/cut-sweep.sh --try Loud=68 --try GradeLoudMin=66
#                                                 try numbers: prints the report, writes nothing.
#                                                 A grade's name sets the score where its price is paid
#                                                 (AtScore); anything else is a column of the GrowersCut
#                                                 plant rules
#   bash Tools/cut-sweep.sh --weeks 20            fewer runs for each player (default 100): prints, writes nothing
#   bash Tools/cut-sweep.sh --quick               checks that it all runs, writes nothing
#   bash Tools/cut-sweep.sh --rows on careful+capful+second+dial=planting careless
#                                                 one line of JSON for each run of each player named, on
#                                                 the tables with everything on ("on") or as they ship
#                                                 ("ships"): rents, money, first sales, every cut, cash at
#                                                 bed by day. A player is careful, casual, careless, slow
#                                                 or shortcut, with habits joined by "+": second (plants
#                                                 the second packet), dial=planting|hairs|never, tonight
#                                                 (cuts the first plant the night of day 4), capful,
#                                                 nofood, cut=resin|hairs|morning, best, picks. Mistakes
#                                                 with the bottle: capful=2 (two when the leaves pale),
#                                                 capful=can (one in the can as well), capful=start (two
#                                                 on every seedling as well). No loupe: count=12 (cuts 12
#                                                 hours after first seeing every hair brown), count2=23
#                                                 (the same for the second packet's strain).
#                                                 Also without the loupe: flower=48 (cuts 48 hours after first
#                                                 seeing flower). With it: cloudy=97 (cuts once 97% of the
#                                                 resin is cloudy)
#                                                 docs/balance/week-two.md was measured with it

set -euo pipefail

REPO_ROOT="$(git -C "$(dirname "${BASH_SOURCE[0]}")" rev-parse --show-toplevel)"
SIM="$REPO_ROOT/Plugins/FeloniousSim"

WEEKS=100
WRITE=1
QUICK=0
ROWS=""
PLAYERS=()
TRIES=()
while [[ $# -gt 0 ]]; do
  case "$1" in
    --try)
      [[ $# -ge 2 && "$2" == *=* ]] || { echo "--try needs a NAME=VALUE" >&2; exit 2; }
      TRIES+=("$2")
      WRITE=0
      shift 2
      ;;
    --weeks)
      [[ $# -ge 2 && "$2" =~ ^[1-9][0-9]*$ ]] || { echo "--weeks needs a number, 1 or more" >&2; exit 2; }
      WEEKS="$2"
      WRITE=0
      shift 2
      ;;
    --quick)
      QUICK=1
      WEEKS=3
      WRITE=0
      shift
      ;;
    --rows)
      [[ $# -ge 3 && ( "$2" == "on" || "$2" == "ships" ) ]] || { echo "--rows needs on or ships, then one player or more" >&2; exit 2; }
      ROWS="$2"
      WRITE=0
      shift 2
      PLAYERS=("$@")
      break
      ;;
    *)
      echo "Unknown option $1. The options are --try NAME=VALUE, --weeks N, --quick and --rows on|ships PLAYER..." >&2
      exit 2
      ;;
  esac
done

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

# The two scenarios, each with its own copy of Data/ in the build's folder. "All eight on" is the
# slice's rules with everything that waits for its screen switched on: buds cut wet, a bag that isn't
# safe turned away at the door, hunger and the loupe, and the Demo row's night rules.
python3 -I - "$REPO_ROOT/Data" "$BUILD_DIR/ships" "$BUILD_DIR/all-on" "$SIM/Tests/PlantData.h" ${TRIES[@]+"${TRIES[@]}"} <<'PYTHON'
import csv
import re
import shutil
import sys

data, ships, all_on, plant_header, *tries = sys.argv[1:]


def read(folder, table):
    with open(f"{folder}/Data/{table}", newline="", encoding="utf-8") as handle:
        return list(csv.reader(handle))


def value(folder, table, row, column):
    head, *rows = read(folder, table)
    for cells in rows:
        if cells[0] == row and column in head:
            return cells[head.index(column)]
    sys.exit(f"cut-sweep: {table} has no row {row} with a column {column}")


def change(folder, table, row, column, new):
    value(folder, table, row, column)  # stops here if there's no such cell
    head, *rows = read(folder, table)
    for cells in rows:
        if cells[0] == row:
            cells[head.index(column)] = new
    with open(f"{folder}/Data/{table}", "w", newline="", encoding="utf-8") as handle:
        csv.writer(handle, lineterminator="\n").writerows([head] + rows)


PLANT = "Growing/DT_PlantRules.csv"
GAME = "Core/DT_GameRules.csv"
GRADES = "Economy/DT_GradePrices.csv"

for folder in (ships, all_on):
    shutil.copytree(data, f"{folder}/Data")
rules = value(ships, "Core/DT_GameRules.csv", "GrowersCut", "PlantRules")
change(all_on, PLANT, rules, "WetMoisture", value(all_on, PLANT, "Demo", "WetMoisture"))
# The door turns away a bag below this safety. The page half of drying sets it
# (docs/proposals/perfect-weed-simulator.md, slices 2 and 3); a row that already has a line keeps it.
if float(value(all_on, GAME, "GrowersCut", "RefuseBelowSafety")) == 0:
    change(all_on, GAME, "GrowersCut", "RefuseBelowSafety", "70")
# Hunger and the loupe: their numbers wait in the tests' WithFeedingAndLoupe until the page has the
# feed bottle and the loupe, so they are read from there and never typed twice. Once they have moved
# into the table that function is gone, and the row already holds them.
with open(plant_header, encoding="utf-8") as handle:
    waiting = re.search(r"WithFeedingAndLoupe\(PlantSim::FRules Rules\)\s*\{(.*?)return Rules;", handle.read(), re.S)
for column, number in re.findall(r"Rules\.(\w+) = ([0-9.]+?)\.?f?;", waiting.group(1) if waiting else ""):
    change(all_on, PLANT, rules, column, number)
for column in ("BrokenNightsToMaleFlowers", "UnstableStrainNightShare", "GoodNightFade", "MaleFlowersOpenGameDays"):
    change(all_on, PLANT, rules, column, value(all_on, PLANT, "Demo", column))

grades = [cells[0] for cells in read(ships, GRADES)[1:]]
for attempt in tries:
    name, new = attempt.split("=", 1)
    for folder in (ships, all_on):
        if name in grades:
            change(folder, GRADES, name, "AtScore", new)
        else:
            change(folder, PLANT, rules, name, new)
PYTHON

# Built as Tools/test-sim.sh builds the tests: the models as Unreal builds them, the sweep like a test
# file. Tools/sim-files.sh finds the models, so this script holds no list of them.
MODEL_FLAGS=(-std=c++20 -O2 -ffp-contract=off -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wundef -Werror -fno-exceptions -fno-rtti)
TEST_FLAGS=(-std=c++20 -O2 -ffp-contract=off -Wall -Wextra -Werror)
INCLUDES=(-I "$SIM/Source/FeloniousSim/Public" -I "$SIM/Tests")

# shellcheck source=sim-files.sh
source "$REPO_ROOT/Tools/sim-files.sh"
mapfile -t MODELS < <(sim_models "$REPO_ROOT")

echo "Building the cut sweep with $("$CXX" --version | head -n 1)..." >&2
OBJECTS=()
for Model in "${MODELS[@]}"; do
  mkdir -p "$BUILD_DIR/$(dirname "$Model")"
  OBJECTS+=("$BUILD_DIR/$Model.o")
done
# One compiler for each processor core, with the sweep beside them, as Tools/balance-sweep.sh does it.
printf '%s\n' "${MODELS[@]}" \
  | xargs -P "$(nproc)" -I{} "$CXX" "${MODEL_FLAGS[@]}" "${INCLUDES[@]}" -c "$SIM/Source/FeloniousSim/Private/{}.cpp" -o "$BUILD_DIR/{}.o" \
  | "$CXX" "${TEST_FLAGS[@]}" "${INCLUDES[@]}" -c "$REPO_ROOT/Tools/balance/CutSweep.cpp" -o "$BUILD_DIR/CutSweep.o"
"$CXX" "${OBJECTS[@]}" "$BUILD_DIR/CutSweep.o" -o "$BUILD_DIR/cut-sweep"

if [[ -n "$ROWS" ]]; then
  SCENARIO="all-on"
  [[ "$ROWS" == "ships" ]] && SCENARIO="ships"
  echo "Playing 14 days, $WEEKS runs for each player..." >&2
  SIM_REPO_ROOT="$REPO_ROOT" "$BUILD_DIR/cut-sweep" rows GrowersCut 14 "$WEEKS" "$BUILD_DIR/$SCENARIO" "${PLAYERS[@]}"
  exit
fi

echo "Playing two scenarios, $WEEKS runs for each player..." >&2
SIM_REPO_ROOT="$REPO_ROOT" "$BUILD_DIR/cut-sweep" "$WEEKS" "$BUILD_DIR/ships" "$BUILD_DIR/all-on" > "$BUILD_DIR/report.md"
if [[ $WRITE -eq 1 ]]; then
  cp "$BUILD_DIR/report.md" "$REPO_ROOT/docs/balance/grower-cut.md"
  echo "Wrote docs/balance/grower-cut.md" >&2
elif [[ $QUICK -eq 1 ]]; then
  echo "It all runs. Nothing was written." >&2
else
  cat "$BUILD_DIR/report.md"
fi
