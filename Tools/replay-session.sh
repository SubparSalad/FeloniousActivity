#!/usr/bin/env bash
# Turns the session logs of a playtest into a page of facts: how long each first
# step took, how the plant was looked after, how the bags and the haggling went,
# and how much of the time had nothing in it to do. It plays each session again
# through the real simulation, so it also says if the log and the game disagree.
# With --walk it makes a web page for each log instead, which goes through that session
# one moment at a time. The page is one file, works offline and sends nothing.
# How the log works: docs/playtest/session-log.md. Never changes a log or a data table.
# Needs a C++ compiler (on CachyOS: sudo pacman -S --needed base-devel).
#
# Usage:
#   bash Tools/replay-session.sh F1.log F2.log F3.log   report on these sessions, side by side
#   bash Tools/replay-session.sh --walk F1.log          step through this session in the browser. The page is saved
#                                                       beside the log, as F1.walk.html
#   bash Tools/replay-session.sh --example casual       see what a report looks like, from a simulated player's log
#                                                       (careful, casual, careless, impatient or pushy). Its log
#                                                       is kept in Saved/Playtest/examples
#   bash Tools/replay-session.sh --walk --example casual
#                                                       see what the page looks like. It goes beside the example's log
#   bash Tools/replay-session.sh --tables a1b2c3d F1.log
#                                                       play it with the data tables of an older commit

set -euo pipefail

REPO_ROOT="$(git -C "$(dirname "${BASH_SOURCE[0]}")" rev-parse --show-toplevel)"
SIM="$REPO_ROOT/Plugins/FeloniousSim"

usage() {
  sed -n '/^# Usage:/,/^$/s/^# \{0,1\}//p' "${BASH_SOURCE[0]}"
}

EXAMPLE=""
TABLES=""
WALK=0
LOGS=()
while [[ $# -gt 0 ]]; do
  case "$1" in
    --example)
      EXAMPLE="${2:-casual}"
      shift
      ;;
    --walk)
      WALK=1
      ;;
    --tables)
      TABLES="${2:-}"
      if [[ -z "$TABLES" || "$TABLES" == -* ]]; then
        echo "--tables needs a commit after it, such as a1b2c3d" >&2
        exit 2
      fi
      shift
      ;;
    -h | --help)
      usage
      exit 0
      ;;
    -*)
      echo "Unknown option: $1" >&2
      usage >&2
      exit 2
      ;;
    *) LOGS+=("$1") ;;
  esac
  [[ $# -gt 0 ]] && shift
done
if [[ -z "$EXAMPLE" && ${#LOGS[@]} -eq 0 ]]; then
  usage
  exit 2
fi
for Log in "${LOGS[@]}"; do
  if [[ ! -r "$Log" ]]; then
    echo "Can't open $Log" >&2
    exit 2
  fi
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

BUILD_DIR="$(mktemp -d)"
trap 'rm -rf "$BUILD_DIR"' EXIT

# Built as Tools/test-sim.sh builds the tests: the models as Unreal builds them,
# this program like a test file.
MODEL_FLAGS=(-std=c++20 -O2 -ffp-contract=off -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wundef -Werror -fno-exceptions -fno-rtti)
TEST_FLAGS=(-std=c++20 -O1 -ffp-contract=off -Wall -Wextra -Werror)
INCLUDES=(-I "$SIM/Source/FeloniousSim/Public" -I "$SIM/Tests")

echo "Building the replay..." >&2
MODELS=(Growing/PlantModel Growing/StrainGenetics Growing/GrowRoom Growing/GrowProblems Growing/GrowLights Day/DayModel Crafting/CraftModel Crafting/RecipeLearning Crafting/RecipeNotebook Nerve/NerveModel Economy/EconomyModel Economy/Haggle Economy/OfferLess Economy/BiggerBags Economy/RegularsModel Heat/HeatModel \
  Progression/SkillModel Progression/SkillHooks Progression/Carryover Progression/RunEnd Gear/GearModel \
  Saving/SaveFields Saving/SaveStore Saving/SaveSections Saving/EconomySaveSections Saving/HaggleSave Saving/ProductSaveSections Saving/GrowRoomSaveSections Saving/RegularsSave Saving/PlayerSaveSections Playtest/SessionLog)
OBJECTS=()
for Model in "${MODELS[@]}"; do
  mkdir -p "$BUILD_DIR/$(dirname "$Model")"
  OBJECTS+=("$BUILD_DIR/$Model.o")
done
# The models are built one for each processor core at a time, as Tools/test-sim.sh builds them, with
# the replay beside them: the last pipe carries nothing, it is there to run both at once.
# Nothing is started with "&". A program started that way ignores Ctrl-C, and the compilers used to
# run on after the script had been stopped.
printf '%s\n' "${MODELS[@]}" \
  | xargs -P "$(nproc)" -I{} "$CXX" "${MODEL_FLAGS[@]}" "${INCLUDES[@]}" -c "$SIM/Source/FeloniousSim/Private/{}.cpp" -o "$BUILD_DIR/{}.o" \
  | "$CXX" "${TEST_FLAGS[@]}" "${INCLUDES[@]}" -c "$REPO_ROOT/Tools/playtest/ReplaySession.cpp" -o "$BUILD_DIR/ReplaySession.o"
"$CXX" "${OBJECTS[@]}" "$BUILD_DIR/ReplaySession.o" -o "$BUILD_DIR/replay-session"

# page_parts <a scratch folder of tables>: what --walk needs there besides the tables.
page_parts() {
  mkdir -p "$1/Tools/playtest" "$1/Tools/prototype/web"
  cp -r "$REPO_ROOT/Tools/playtest/." "$1/Tools/playtest/"
  cp "$REPO_ROOT/Tools/prototype/web/plant.js" "$1/Tools/prototype/web/" # the drawing of the plant
}

# The tables of an older commit, in a scratch copy, so the real ones never change.
DATA_ROOT="$REPO_ROOT"
if [[ -n "$TABLES" ]]; then
  DATA_ROOT="$BUILD_DIR/older"
  mkdir -p "$DATA_ROOT"
  if ! git -C "$REPO_ROOT" archive "$TABLES" Data | tar -x -C "$DATA_ROOT"; then
    echo "Can't read the data tables of commit $TABLES" >&2
    exit 2
  fi
  # Tables from before recipes had to be learned: play them with today's list, where
  # trimming and bagging are known from the start, or nobody could bag anything.
  LEARNING="Data/Crafting/DT_RecipeLearning.csv"
  if [[ -d "$DATA_ROOT/Data/Crafting" && ! -e "$DATA_ROOT/$LEARNING" ]]; then
    cp "$REPO_ROOT/$LEARNING" "$DATA_ROOT/$LEARNING"
  fi
  page_parts "$DATA_ROOT"
fi

export SIM_REPO_ROOT="$DATA_ROOT"
if [[ -n "$EXAMPLE" ]]; then
  # The example's log is kept, so that the file the report names is still there afterwards. It gets a
  # folder of its own, away from the logs of real sessions.
  mkdir -p "$REPO_ROOT/Saved/Playtest/examples" # Git ignores Saved
  EXAMPLE_LOG="$REPO_ROOT/Saved/Playtest/examples/$EXAMPLE.log"
  "$BUILD_DIR/replay-session" --example "$EXAMPLE" "$EXAMPLE_LOG"
  LOGS=("$EXAMPLE_LOG" "${LOGS[@]}")
fi
echo >&2

# A run from the browser prototype's Sandbox plays by other numbers than the game's. The first line
# of its log then says which, such as "# numbers Rent=200", and here it's played by those too.
# Changed numbers at phone pace are a set of their own: the heading says the pace, and "the game's" number differs.
NUMBERS=()       # what each log says, or "own" for the game's own numbers, then " phone" for changed ones at phone pace
SETS=()          # the different ones, in the order the logs bring them
declare -A ROOTS # and the folder with the tables of each
for Log in "${LOGS[@]}"; do
  Numbers="$(sed -n '1{s/\r$//;s/^# numbers //p;q}' "$Log")"
  Numbers="${Numbers:-own}"
  if [[ "$Numbers" != own && ! "$Numbers" =~ ^[A-Za-z]+=[0-9.]+(\ [A-Za-z]+=[0-9.]+)*$ ]]; then
    echo "Can't read the numbers in the first line of $Log. It has to look like this: # numbers Rent=200 DayLength=20" >&2
    exit 2
  fi
  # The first line that isn't a comment is the log's header, which names the rules it was played by.
  Set="$Numbers"
  if [[ "$Numbers" != own && -n "$(sed -n -E '/^#/d;/ rules=Phone( |\r?$)/p;q' "$Log")" ]]; then
    Set="$Numbers phone"
  fi
  NUMBERS+=("$Set")
  if [[ -n "${ROOTS[$Set]:-}" ]]; then
    continue
  fi
  SETS+=("$Set")
  ROOTS[$Set]="$DATA_ROOT"
  if [[ "$Numbers" != own ]]; then
    ROOTS[$Set]="$BUILD_DIR/numbers-${#SETS[@]}"
    read -r -a Changes <<<"$Numbers"
    python3 "$REPO_ROOT/Tools/prototype/build/changed-tables.py" "${ROOTS[$Set]}" "${Changes[@]}" || exit 2
    page_parts "${ROOTS[$Set]}"
  fi
done

# The report. Runs that changed numbers are reported apart, under what they changed.
if [[ $WALK -eq 0 ]]; then
  EXIT=0
  for Set in "${SETS[@]}"; do
    Alike=()
    for Index in "${!LOGS[@]}"; do
      if [[ "${NUMBERS[$Index]}" == "$Set" ]]; then
        Alike+=("${LOGS[$Index]}")
      fi
    done
    if [[ "$Set" != own ]]; then
      echo "Played in the Sandbox"
      sed -n '1d;/^# /!q;s/\r$//;s/^# //p' "${Alike[0]}"
      echo
    elif [[ ${#SETS[@]} -gt 1 ]]; then
      echo "Played by the game's own numbers"
      echo
    fi
    Status=0
    SIM_REPO_ROOT="${ROOTS[$Set]}" "$BUILD_DIR/replay-session" "${Alike[@]}" || Status=$?
    EXIT=$((Status > EXIT ? Status : EXIT))
    if [[ "$Set" != "${SETS[-1]}" ]]; then
      echo
    fi
  done
  exit "$EXIT"
fi

# A page for each log.
EXIT=0
PAGES=()
for Index in "${!LOGS[@]}"; do
  Log="${LOGS[$Index]}"
  Folder="$(realpath -s "$(dirname "$Log")")"
  Name="$(basename "$Log")"
  Page="$Folder/${Name%.*}.walk.html"
  if [[ -z "${Name%.*}" || " ${PAGES[*]} " == *" $Page "* ]]; then
    Page="$Folder/$Name.walk.html" # F1.log and F1.txt each keep a page of their own
  fi
  Count=2
  while [[ " ${PAGES[*]} " == *" $Page "* ]]; do
    Page="$Folder/$Name-$Count.walk.html" # and so do F1.log and F1, or one log given twice
    Count=$((Count + 1))
  done
  Status=0
  SIM_REPO_ROOT="${ROOTS[${NUMBERS[$Index]}]}" "$BUILD_DIR/replay-session" --walk "$Page" "$Log" || Status=$?
  if [[ $Status -gt 1 ]]; then
    exit "$Status"
  elif [[ $Status -eq 1 ]]; then
    echo "$Log can't be played again. The page says why: $Page"
    EXIT=1
  else
    echo "Step through it here: $Page"
  fi
  PAGES+=("$Page")
done
# On a desktop, open the first one. The others are a double-click away.
if [[ -n "${DISPLAY:-}${WAYLAND_DISPLAY:-}" ]] && command -v xdg-open >/dev/null 2>&1; then
  xdg-open "${PAGES[0]}" >/dev/null 2>&1 || true
fi
exit "$EXIT"
