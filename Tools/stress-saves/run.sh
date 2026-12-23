#!/usr/bin/env bash
# Stress-tests the save files and the session log. README.md beside this says what it does.
#   bash Tools/stress-saves/run.sh suite              every simulation test, under Clang's memory and number checks
#   bash Tools/stress-saves/run.sh damage [seconds]   damaged saves, read and then played on from
#   bash Tools/stress-saves/run.sh store [times]      the random save and run tests, many times over with new seeds
#   bash Tools/stress-saves/run.sh log [seconds]      damaged session logs, read and played again
#   bash Tools/stress-saves/run.sh fuzz [seconds]     damaged saves again, steered towards code not reached yet
#   bash Tools/stress-saves/run.sh compilers          every simulation test in twelve compiler builds
# Says what it found and ends with an error if there is anything. GitHub runs the first one.
# Needs clang with its sanitizer libraries, and g++ for the last one. Builds in /tmp/felonious-stress.

set -euo pipefail

cd "$(git rev-parse --show-toplevel)"
export SIM_REPO_ROOT="$PWD"
work=${STRESS_BUILD:-/tmp/felonious-stress}
what=${1:-damage}
amount=${2:-}
seconds=${amount:-40}
export UBSAN_OPTIONS=print_stacktrace=1 ASAN_OPTIONS=detect_leaks=0
export STRESS_OUT="$work/found/$what"
rm -rf "$STRESS_OUT" "$work/$what"-*.log
mkdir -p "$STRESS_OUT" "$work/seeds" "$work/new-seeds" "$work/logs"

build() { make -s -j"$(nproc)" -C Tools/stress-saves "$@"; }

# What the logs of a loop and $STRESS_OUT hold, in short. Fails if that is anything.
report() {
  local trouble
  grep -hE "^[0-9]+ (saves|logs), " "$@" || true
  trouble=$(cat "$@" | grep -E "runtime error|ERROR: AddressSanitizer" | sed -E 's/.*\/(Private|Tests)\///; s/ -?[0-9.e+]+ [-+*] -?[0-9.e+]+ cannot/ cannot/' | sort -u || true)
  if [ -z "$trouble" ] && [ -z "$(ls "$STRESS_OUT")" ]; then
    echo "Nothing found."
    return 0
  fi
  echo "$trouble"
  echo "Kept in $STRESS_OUT (what did it, and what happened):"
  ls "$STRESS_OUT"
  return 1
}

# Two at once, each with its own seed: loop <program> <folder it starts from>
loop() {
  local job pids=()
  for job in 1 2; do
    "$1" "$2" "$seconds" "$RANDOM" > "$work/$what-$job.log" 2>&1 &
    pids+=($!)
  done
  for job in "${pids[@]}"; do
    wait "$job" || echo "stopped early: see $work/$what-*.log" | tee "$STRESS_OUT/stopped-early.txt"
  done
  report "$work/$what"-*.log
}

case $what in
  suite)
    # Each core picks up the next test, the long playthroughs at the end of the list first.
    # The first thing found in a test stops that test, and its output has the place it happened.
    build B="$work/suite" F="-O2 -g1 -fno-omit-frame-pointer -fsanitize=address,undefined,float-divide-by-zero -fno-sanitize-recover=all" "$work/suite/sim-tests"
    count=$("$work/suite/sim-tests" --count)
    echo "Built. Running $count tests." # the time beside this line in GitHub's log splits building from testing
    rm -rf "$work/suite/out"
    mkdir -p "$work/suite/out"
    export ASAN_OPTIONS=detect_leaks=1
    seq "$count" -1 1 | xargs -P "$(nproc)" -I{} sh -c '"$1/sim-tests" "$2" > "$1/out/$2.log" 2>&1 || cp "$1/out/$2.log" "$STRESS_OUT/test-$2.txt"' sh "$work/suite" {}
    passed=$(cat "$work"/suite/out/*.log | grep -c '^1 of 1 tests passed' || true)
    echo "$passed of $count tests passed under the memory and number checks."
    if [ "$passed" != "$count" ]; then
      cat "$STRESS_OUT"/*.txt
      exit 1
    fi
    ;;
  damage)
    build B="$work/checked" "$work/checked/make_seeds" "$work/checked/loop_sections"
    rm -f "$work"/seeds/*
    "$work/checked/make_seeds" "$work/seeds"
    loop "$work/checked/loop_sections" "$work/seeds"
    ;;
  store)
    build B="$work/checked" "$work/checked/random-tests"
    pids=()
    for job in 1 2 3; do
      (
        export SIM_STRESS_SEED=$RANDOM$job SIM_STRESS_TIMES=${amount:-5}
        "$work/checked/random-tests" > "$work/store-$job.log" 2>&1 || echo failed > "$STRESS_OUT/SIM_STRESS_SEED=$SIM_STRESS_SEED"
        cat "$work/store-$job.log"
      ) &
      pids+=($!)
    done
    wait "${pids[@]}"
    report "$work"/store-*.log
    ;;
  log)
    build B="$work/checked" "$work/checked/loop_log" "$work/checked/replay-session"
    for player in careful casual careless impatient pushy; do
      "$work/checked/replay-session" --example $player "$work/logs/$player.log"
    done
    loop "$work/checked/loop_log" "$work/logs"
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
    sed -n '2,12p' "$0"
    exit 1
    ;;
esac
