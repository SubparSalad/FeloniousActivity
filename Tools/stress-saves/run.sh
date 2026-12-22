#!/usr/bin/env bash
# Stress-tests the save files. README.md beside this says what it does and what it has found.
#   bash Tools/stress-saves/run.sh failing            the tests for bugs found and not fixed yet
#   bash Tools/stress-saves/run.sh damage [seconds]   damaged saves, read and then played on from
#   bash Tools/stress-saves/run.sh fuzz [seconds]     the same, steered towards code not reached yet
#   bash Tools/stress-saves/run.sh compilers          the whole test suite in twelve compiler builds
# Needs clang with its sanitizer libraries, and g++ for the last one. Builds in /tmp/felonious-stress.

set -euo pipefail

cd "$(git rev-parse --show-toplevel)"
export SIM_REPO_ROOT="$PWD"
work=${STRESS_BUILD:-/tmp/felonious-stress}
what=${1:-damage}
seconds=${2:-40}
export STRESS_OUT="$work/found" UBSAN_OPTIONS=print_stacktrace=1 ASAN_OPTIONS=detect_leaks=0
mkdir -p "$STRESS_OUT" "$work/seeds" "$work/new-seeds"

build() { make -s -j"$(nproc)" -C Tools/stress-saves "$@"; }

case $what in
  failing)
    build B="$work/checked" "$work/checked/failing-tests"
    "$work/checked/failing-tests"
    ;;
  damage)
    build B="$work/checked" "$work/checked/make_seeds" "$work/checked/loop_sections"
    "$work/checked/make_seeds" "$work/seeds"
    for job in 1 2; do
      "$work/checked/loop_sections" "$work/seeds" "$seconds" "$RANDOM" > "$work/damage-$job.log" 2>&1 &
    done
    wait || true
    echo "Number trouble, by place:"
    cat "$work"/damage-*.log | grep "runtime error" | sed 's/.*Private\///; s/ -\?[0-9.e+]* [+-] -\?[0-9.e+]* cannot/ cannot/' | sort -u || true
    echo "Kept in $STRESS_OUT (the save that did it, and what happened):"
    ls "$STRESS_OUT"
    ;;
  fuzz)
    build B="$work/steered" F="-O1 -g -fno-omit-frame-pointer -fsanitize=address,undefined,fuzzer-no-link -fsanitize-recover=undefined" "$work/steered/fuzz_sections"
    [ -n "$(ls "$work/seeds")" ] || { echo "Run 'damage' once first: it makes the saves this starts from."; exit 1; }
    "$work/steered/fuzz_sections" -max_total_time="$seconds" -timeout=5 -rss_limit_mb=1500 -artifact_prefix="$STRESS_OUT/" "$work/new-seeds" "$work/seeds"
    ;;
  compilers)
    first=""
    for compiler in clang++ g++; do
      for flags in "-O2 -ffp-contract=off" "-O2 -ffp-contract=fast" "-O2 -mfma -ffp-contract=off" "-O2 -mfma -ffp-contract=fast" "-O0 -ffp-contract=off" "-O0 -mfma -ffp-contract=fast"; do
        name="$compiler${flags// /}"
        name="${name//=/-}" # make reads a target with an = in it as a setting
        out="$work/$name.txt"
        build B="$work/$name" CXX="$compiler" F="$flags" "$work/$name/sim-tests"
        "$work/$name/sim-tests" | sed -E 's/[0-9.]+ (s|ms)\b/TIME/g' > "$out" || true # a failed test shows below
        [ -s "$out" ] || { echo "$name printed nothing, so it wasn't compared."; exit 1; }
        first="${first:-$out}"
        echo "$name: $(tail -1 "$out") Same output as the first build: $(cmp -s "$first" "$out" && echo yes || echo NO)"
      done
    done
    ;;
  *)
    sed -n '2,7p' "$0"
    exit 1
    ;;
esac
