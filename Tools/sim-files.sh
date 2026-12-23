#!/usr/bin/env bash
# Finds the simulation's files, so that no script has to keep a list of them. Every pull
# request with a new model or a new test file used to add its name to one long line in
# Tools/test-sim.sh, and any two of them collided there.
#
# Another script reads this one:  source "$REPO_ROOT/Tools/sim-files.sh"
#   sim_models "$REPO_ROOT"       every model and save file that builds without Unreal, such as Growing/PlantModel
#   sim_test_files "$REPO_ROOT"   every test file, in the order its tests are run and shown, such as PlantModelTests
# To look at what they find:      bash Tools/sim-files.sh

# A file under Private/ belongs to Unreal, and is left out, when it or the header with the
# same name includes one of Unreal's own headers. The rest is plain C++, built and tested here.
SIM_UNREAL_INCLUDE='#include "(CoreMinimal|Modules/ModuleManager|[A-Za-z0-9_/]+\.generated)\.h"'

# The long tests come last, in this order. The tests are run from the end of the list, so the
# longest start first and no processor core waits for one of them at the end. Every other test
# file is found by itself and goes before these, by the alphabet: a new one needs no line here.
SIM_LONG_TESTS=(SaveStressTests SessionLogTests WeekPlaythroughTests DemoPlaythroughTests WholeGameTests)

sim_models() {
  local Source="$1/Plugins/FeloniousSim/Source/FeloniousSim" File
  while IFS= read -r File; do
    # Not every file has a header, and grep counts a missing file as an error, so each is looked at by itself.
    if grep -qE "$SIM_UNREAL_INCLUDE" "$Source/Private/$File.cpp"; then
      continue
    fi
    if [[ -f "$Source/Public/$File.h" ]] && grep -qE "$SIM_UNREAL_INCLUDE" "$Source/Public/$File.h"; then
      continue
    fi
    echo "$File"
  done < <(cd "$Source/Private" && find . -name '*.cpp' | sed -e 's|^\./||' -e 's|\.cpp$||' | LC_ALL=C sort)
}

sim_test_files() {
  local Tests="$1/Plugins/FeloniousSim/Tests" Name
  local Last=("${SIM_LONG_TESTS[@]}" TestMain)
  for Name in "${Last[@]}"; do
    if [[ ! -f "$Tests/$Name.cpp" ]]; then
      echo "Tools/sim-files.sh names $Name, but $Tests/$Name.cpp isn't there. Was it renamed?" >&2
      return 1
    fi
  done
  (cd "$Tests" && find . -maxdepth 1 -name '*.cpp' | sed -e 's|^\./||' -e 's|\.cpp$||' | LC_ALL=C sort) \
    | { grep -vxF "$(printf '%s\n' "${Last[@]}")" || true; }
  printf '%s\n' "${Last[@]}"
}

if [[ "${BASH_SOURCE[0]}" == "$0" ]]; then
  set -euo pipefail
  REPO_ROOT="$(git -C "$(dirname "${BASH_SOURCE[0]}")" rev-parse --show-toplevel)"
  echo "Models and save code built without Unreal:"
  sim_models "$REPO_ROOT" | sed 's/^/  /'
  echo "Test files, in the order their tests run:"
  sim_test_files "$REPO_ROOT" | sed 's/^/  /'
fi
