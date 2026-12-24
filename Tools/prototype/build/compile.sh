#!/usr/bin/env bash
# How the browser prototype's C++ is compiled, for this PC and for the browser alike, so
# the test compares the same code built the same way. Only how hard it's squeezed differs:
# the browser's is built to be small (-Oz), because a phone downloads it before the game
# starts. That changes no sum, and the test checks that the two still agree byte for byte.
# Not meant to be run by itself: Tools/build-prototype.sh and Tools/test-prototype.sh read
# it. Expects REPO_ROOT.

SIM="$REPO_ROOT/Plugins/FeloniousSim"
CORE="$REPO_ROOT/Tools/prototype/core"

# A check names the file it's in. With this the name starts at the project's folder, so the
# page says nothing about the PC that built it, and is the same whichever folder it was built in.
FILE_NAMES="-ffile-prefix-map=$REPO_ROOT/="

# The models as Unreal builds them. The core and the programs around it are built like
# the simulation's tests, whose table loaders they use (Tools/test-sim.sh).
OPTIMIZE="${PROTOTYPE_OPTIMIZE:--O2}"
MODEL_FLAGS=(-std=c++20 "$OPTIMIZE" -ffp-contract=off -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wundef -Werror -fno-exceptions -fno-rtti "$FILE_NAMES")
TEST_FLAGS=(-std=c++20 "$OPTIMIZE" -ffp-contract=off -Wall -Wextra -Werror "$FILE_NAMES")
INCLUDES=(-I "$SIM/Source/FeloniousSim/Public" -I "$SIM/Tests" -I "$CORE")

# Every model, which is every source file that isn't Unreal's side of the plugin.
mapfile -t MODELS < <(find "$SIM/Source/FeloniousSim/Private" -name '*.cpp' \
  ! -name '*Rows.cpp' ! -name '*Component.cpp' ! -name '*Subsystem.cpp' ! -name '*Module.cpp' \
  ! -path '*/Private/Debug/*' | sort)  # Debug/ is the Unreal console commands, not a model
mapfile -t CORE_FILES < <(find "$CORE" -name '*.cpp' ! -name NativeMain.cpp | sort)

# compile_all <compiler> <folder> [more test-style source files]
# Leaves one .o per source file in the folder, and stops at the first that fails. Beside the
# core's and the other test-style files it leaves a .d, which lists the files each is made from.
compile_all() {
  local Compiler="$1" Out="$2" Source Pid Pids=()
  shift 2
  mkdir -p "$Out"
  # The slow files first, and no more at once than the PC has cores.
  for Source in "$@" "${CORE_FILES[@]}" "${MODELS[@]}"; do
    if [[ ${#Pids[@]} -ge $(nproc) ]]; then
      wait "${Pids[0]}"
      Pids=("${Pids[@]:1}")
    fi
    if [[ "$Source" == "$SIM/Source/"* ]]; then
      "$Compiler" "${MODEL_FLAGS[@]}" "${INCLUDES[@]}" -c "$Source" -o "$Out/$(basename "$Source" .cpp).o" &
    else
      "$Compiler" "${TEST_FLAGS[@]}" "${INCLUDES[@]}" -MMD -c "$Source" -o "$Out/$(basename "$Source" .cpp).o" &
    fi
    Pids+=($!)
  done
  for Pid in "${Pids[@]}"; do
    wait "$Pid"
  done
}

# objects <folder> <source files>: fills OBJECTS with their compiled files.
objects() {
  local Folder="$1" Source
  shift
  OBJECTS=()
  for Source in "$@"; do
    OBJECTS+=("$Folder/$(basename "$Source" .cpp).o")
  done
}
