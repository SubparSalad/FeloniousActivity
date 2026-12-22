#!/usr/bin/env bash
# Turns the session logs of a playtest into a page of facts: how long each first
# step took, how the plant was looked after, how the bags and the haggling went,
# and how much of the time had nothing in it to do. It plays each session again
# through the real simulation, so it also says if the log and the game disagree.
# How the log works: docs/playtest/session-log.md. Changes no files.
# Needs a C++ compiler (on CachyOS: sudo pacman -S --needed base-devel).
#
# Usage:
#   bash Tools/replay-session.sh F1.log F2.log F3.log   report on these sessions, side by side
#   bash Tools/replay-session.sh --example casual       see what a report looks like, from a simulated player's log
#                                                       (careful, casual, careless, impatient or pushy)
#   bash Tools/replay-session.sh --tables a1b2c3d F1.log
#                                                       play it with the data tables of an older commit

set -euo pipefail

REPO_ROOT="$(git -C "$(dirname "${BASH_SOURCE[0]}")" rev-parse --show-toplevel)"
SIM="$REPO_ROOT/Plugins/FeloniousSim"

usage() {
  sed -n '9,17s/^# \{0,1\}//p' "${BASH_SOURCE[0]}"
}

EXAMPLE=""
TABLES=""
LOGS=()
while [[ $# -gt 0 ]]; do
  case "$1" in
    --example)
      EXAMPLE="${2:-casual}"
      shift
      ;;
    --tables)
      TABLES="${2:-}"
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
OBJECTS=()
PIDS=()
for Model in Growing/PlantModel Crafting/CraftModel Economy/EconomyModel Economy/RegularsModel Heat/HeatModel \
  Progression/SkillModel Progression/SkillHooks Progression/Carryover \
  Saving/SaveFields Saving/SaveStore Saving/SaveSections Saving/EconomySaveSections Saving/ProductSaveSections Saving/RegularsSave Saving/PlayerSaveSections Playtest/SessionLog; do
  "$CXX" "${MODEL_FLAGS[@]}" "${INCLUDES[@]}" -c "$SIM/Source/FeloniousSim/Private/$Model.cpp" -o "$BUILD_DIR/$(basename "$Model").o" &
  PIDS+=($!)
  OBJECTS+=("$BUILD_DIR/$(basename "$Model").o")
done
"$CXX" "${TEST_FLAGS[@]}" "${INCLUDES[@]}" -c "$REPO_ROOT/Tools/playtest/ReplaySession.cpp" -o "$BUILD_DIR/ReplaySession.o" &
PIDS+=($!)
for Pid in "${PIDS[@]}"; do
  wait "$Pid"
done
"$CXX" "${OBJECTS[@]}" "$BUILD_DIR/ReplaySession.o" -o "$BUILD_DIR/replay-session"

# The tables of an older commit, in a scratch copy, so the real ones never change.
DATA_ROOT="$REPO_ROOT"
if [[ -n "$TABLES" ]]; then
  DATA_ROOT="$BUILD_DIR/older"
  mkdir -p "$DATA_ROOT/Tools"
  if ! git -C "$REPO_ROOT" archive "$TABLES" Data | tar -x -C "$DATA_ROOT"; then
    echo "Can't read the data tables of commit $TABLES" >&2
    exit 2
  fi
  cp -r "$REPO_ROOT/Tools/playtest" "$DATA_ROOT/Tools/playtest"
fi

if [[ -n "$EXAMPLE" ]]; then
  SIM_REPO_ROOT="$DATA_ROOT" "$BUILD_DIR/replay-session" --example "$EXAMPLE" "$BUILD_DIR/example.log"
  LOGS=("$BUILD_DIR/example.log" "${LOGS[@]}")
fi
echo >&2
SIM_REPO_ROOT="$DATA_ROOT" "$BUILD_DIR/replay-session" "${LOGS[@]}"
