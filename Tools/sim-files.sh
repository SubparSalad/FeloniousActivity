#!/usr/bin/env bash
# Finds the simulation's files, so that no script has to keep a list of them. Every pull
# request with a new model or a new test file used to add its name to one long line in
# Tools/test-sim.sh, and any two of them collided there.
#
# Another script reads this one:  source "$REPO_ROOT/Tools/sim-files.sh"
#   sim_models "$REPO_ROOT"       every model and save file that builds without Unreal, such as Growing/PlantModel
#   sim_test_files "$REPO_ROOT"   every test file, in the order its tests are run and shown, such as PlantModelTests
#   sim_columns_check "$REPO_ROOT"    a C++ file that calls every column check in the headers
#   sim_save_list "$REPO_ROOT" FILE   writes the list of Tests/SaveSystems/ to FILE, which is named SaveSystemList.h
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

# Every header's `int ValidateX(const FType& Row, TReport&& Report)` is called, so that test-sim.sh
# builds these templates with the strict warnings too, and a new data-driven system needs no line anywhere.
sim_columns_check() {
  local Public="$1/Plugins/FeloniousSim/Source/FeloniousSim/Public" Headers
  mapfile -t Headers < <(cd "$Public" && find . -name '*.h' | sed 's|^\./||' | LC_ALL=C sort)
  (cd "$Public" && awk '
    FNR == 1 { Space = "" }
    /^namespace [A-Za-z0-9_]/ { Space = $2 }
    /^[^\/]*(^|[ \t])int Validate[A-Za-z0-9_]*[ \t]*\(/ {
      if (Space == "" || $0 !~ /^[ \t]*int Validate[A-Za-z0-9_]*\(const F[A-Za-z0-9_]+& [A-Za-z0-9_]+, TReport&& Report\)[ \t\r]*$/) {
        print "Tools/sim-files.sh cannot read the column check at " FILENAME ":" FNR ", so it would go unchecked." > "/dev/stderr"
        Bad = 1
        exit 1
      }
      Name = $2; sub(/\(.*/, "", Name)
      Type = $3; sub(/&$/, "", Type)
      if (!(FILENAME in Included)) { Included[FILENAME] = 1; print "#include \"" FILENAME "\"" }
      Calls = Calls "\t" Space "::" Name "(" Space "::" Type "{}, Count);\n"
    }
    END {
      if (Bad) exit 1
      if (Calls == "") { print "Tools/sim-files.sh found no column checks at all." > "/dev/stderr"; exit 1 }
      printf "int main()\n{\n\tint N = 0;\n\tconst auto Count = [&N](const char*, const char*) { ++N; };\n%s\treturn N > 0 ? 0 : 1;\n}\n", Calls
    }
  ' "${Headers[@]}")
}

# A save system can have a file of its own in Tests/SaveSystems/ instead of lines in the save lists.
# This writes the list that SaveExamples.h and the stress tools include, only when it changed. Anything
# in the folder that would be left out stops the build.
sim_save_list() {
  local Folder="$1/Plugins/FeloniousSim/Tests/SaveSystems" Out="$2" Path Name Text
  local Includes="" Calls=""
  for Path in "$Folder"/*; do
    [[ -e "$Path" && "${Path##*/}" != README.md ]] || continue
    Name="${Path##*/}"
    Name="${Name%.h}"
    if [[ ! -f "$Path" || "$Path" != *.h || ! "$Name" =~ ^[A-Z][A-Za-z0-9]*$ ]]; then
      echo "$Path would be left out: a save system is a file such as PhoneTexts.h, right in that folder." >&2
      return 1
    fi
    Includes+="#include \"SaveSystems/$Name.h\""$'\n'
    Calls+=" X($Name)"
  done
  Text="// Made by Tools/sim-files.sh from the files in Tests/SaveSystems/.
#pragma once
$Includes#define SIM_SAVE_SYSTEMS(X)$Calls"
  if [[ ! -f "$Out" || "$(< "$Out")" != "$Text" ]]; then
    printf '%s\n' "$Text" > "$Out"
  fi
}

if [[ "${BASH_SOURCE[0]}" == "$0" ]]; then
  set -euo pipefail
  REPO_ROOT="$(git -C "$(dirname "${BASH_SOURCE[0]}")" rev-parse --show-toplevel)"
  echo "Models and save code built without Unreal:"
  sim_models "$REPO_ROOT" | sed 's/^/  /'
  echo "Test files, in the order their tests run:"
  sim_test_files "$REPO_ROOT" | sed 's/^/  /'
fi
