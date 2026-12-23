#!/usr/bin/env bash
# Stands in for g++, clang++ or c++ on GitHub, under that name, and compiles through ccache (action.yml sets it up).
#
# ccache compares a file after its macros are filled in. A few warnings depend on how the code was written before
# that, such as an "if" with misleading spaces, so by itself it could hand back an old file where the compiler
# would now stop with a warning. So it's told to compare the file and its headers as they are written as well.

set -euo pipefail

Real="$(< "$0.real")" # action.yml wrote down where the real one is

# The same command, asking only which files it would read. Without -c this is no compile, and nothing is kept.
All=()
Ask=()
Compiles=
while (($#)); do
  All+=("$1")
  case "$1" in
    -c) Compiles=yes ;;
    -o) All+=("$2"); shift ;;
    -MMD | -MD | -MP) ;;
    *) Ask+=("$1") ;;
  esac
  shift
done
if [[ -z "$Compiles" ]] || ! Files="$("$Real" -MM "${Ask[@]}" 2>/dev/null)"; then
  exec "$Real" "${All[@]}" # the compiler says itself what is wrong
fi
Files="${Files#*:}"
read -ra Files <<< "${Files//\\$'\n'/ }"
CCACHE_EXTRAFILES="$(IFS=:; echo "${Files[*]}")" exec ccache "$Real" "${All[@]}"
