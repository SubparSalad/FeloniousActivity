#!/usr/bin/env bash
# Checks that the browser prototype plays the same game in a browser as on a PC, and that
# its session logs tell the truth.
#
#   1. A robot plays five weeks as five kinds of player, one of them pressing everything at
#      random, on the WebAssembly build. The same lines go to the plain JavaScript build and
#      to a program built for this PC. Every answer has to match, byte for byte. Two more weeks
#      have every slider of the Sandbox at one end, then at the other. The PC plays
#      those by tables that the balance sweep's code has changed, not the page's.
#      Some days the player comes back after a real day away ('back'), so a text that
#      comes before its time and a regular's hello are compared as well. An eighth
#      week is played at the phone's pace, by the Phone row of DT_GameRules
#      (docs/mobile-game.md, "The phone's pace"). It is closed and opened again twice, with
#      the PC demo's row loaded in between, so its save has to bring its own row back.
#   2. Each sitting's session log is played again from its text alone, by the row of
#      DT_GameRules that its first line names. The replay may not differ anywhere, and has
#      to end with the same plant, trays, bags, money and rent.
#   3. The moments a normal week skips go as the design says: staying up too late, losing the
#      flat, a dead plant, a light bag, a customer nobody answered, a save opened halfway
#      through a sale. At the phone's pace: the first knock of a run comes about two game
#      hours after the first text and inside four real minutes, the next customer knocks in
#      the evening as before, a customer waits the same 75 real seconds at the door, a saved
#      run keeps the pace it started with, and the report plays a run by the row its log
#      names. Then the goal strip's line is checked at each step of a first day, and every
#      way to press Add at the scale: by finger, mouse and keyboard, tapped and held.
#      And the phone's clock is set every which way, and the run quit, reloaded and pasted
#      back: none of it may pay or lose a run (Tools/prototype/build/away.test.mjs).
#   4. The simulated players of Tools/test-sim.sh play a week in the page's playtest report and
#      in the PC's. The logs and the reports have to match, byte for byte, on the robot's logs too.
#   5. The page that walks through a playtest says what the log says, in the right order and with
#      the right marks, on every one of those logs.
#   6. The page stays quick to arrive: what a phone downloads before the title screen, how long
#      that takes on a slow one, and how much the pictures and sounds weigh stay within the
#      budgets at the top of Tools/prototype/build/budget.mjs. The time needs Chrome or Chromium.
#
# Two things can make the last digit of a number differ between builds:
#   - The compiler may join "multiply, then add" into one step, if it is set up for newer
#     processors. The flag -ffp-contract=off stops it, and Tools/test-sim.sh says why.
#   - The math library: the last digit of a log2, log10 or pow depends on the library, and
#     even on the PC's processor (about 1 log10 in 130). The models keep those results as
#     4 byte numbers, which rounds the difference away. A model that keeps one as a double,
#     or compares it exactly, is the first thing to suspect here.
#
# Needs a C++ compiler (on CachyOS: sudo pacman -S --needed base-devel) and Emscripten:
# Tools/prototype/build/emsdk-env.sh says how to install it. Takes about a minute.
# Usage: bash Tools/test-prototype.sh            changes no files
#        bash Tools/test-prototype.sh --keep     leaves the built page in Saved/Prototype/web

set -euo pipefail

REPO_ROOT="$(git -C "$(dirname "${BASH_SOURCE[0]}")" rev-parse --show-toplevel)"
BUILD="$REPO_ROOT/Tools/prototype/build"
source "$BUILD/emsdk-env.sh"
source "$BUILD/compile.sh"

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
WEB="$BUILD_DIR/web"
PLAYED="$BUILD_DIR/played"
mkdir -p "$PLAYED"
if [[ "${1:-}" == "--keep" ]]; then
  WEB="$REPO_ROOT/Saved/Prototype/web"
fi

bash "$REPO_ROOT/Tools/build-prototype.sh" "$WEB"
echo
echo "Building the same for this PC with $("$CXX" --version | head -n 1)..."
REPLAY="$REPO_ROOT/Tools/playtest/ReplaySession.cpp"
PC="$BUILD_DIR/pc"
compile_all "$CXX" "$PC" "$REPLAY" "$BUILD/LogCheck.cpp" "$CORE/NativeMain.cpp"
objects "$PC" "${MODELS[@]}" "${CORE_FILES[@]}" "$CORE/NativeMain.cpp"
"$CXX" "${OBJECTS[@]}" -o "$PC/game"
objects "$PC" "${MODELS[@]}" "$BUILD/LogCheck.cpp"
"$CXX" "${OBJECTS[@]}" -o "$PC/log-check"
objects "$PC" "${MODELS[@]}" "$REPLAY"
"$CXX" "${OBJECTS[@]}" -o "$PC/replay"
export SIM_REPO_ROOT="$REPO_ROOT"

# tables_for <a week or a sitting, without its ending>: the folder with the tables it was
# played by, which is the project itself unless it has its own numbers beside it.
tables_for() {
  local Numbers Folder
  if [[ ! -f "$1.numbers" ]]; then
    echo "$REPO_ROOT"
    return
  fi
  read -r -a Numbers <"$1.numbers"
  Folder="$BUILD_DIR/tables,${Numbers[*]}"
  if [[ ! -d "$Folder" ]]; then
    python3 "$BUILD/changed-tables.py" "$Folder" "${Numbers[@]}"
  fi
  echo "$Folder"
}

FAILED=0
# same <what> <this PC's file> <the browser's file>
same() {
  if cmp -s "$2" "$3"; then
    echo "  ✓ $1"
  else
    echo "  ✗ $1: they differ. The first lines that do (< this PC, > the browser):"
    { diff "$2" "$3" || true; } | cut -c1-200 | sed -n '1,8s/^/      /p'
    FAILED=$((FAILED + 1))
  fi
}

echo
echo "The robot's weeks:"
"$NODE" "$BUILD/robot.mjs" play "$WEB" "$PLAYED"
"$NODE" "$BUILD/robot.mjs" answer "$WEB" "$PLAYED"
echo
echo "The same answers in every build:"
for Lines in "$PLAYED"/*.lines; do
  Week="${Lines%.lines}"
  SIM_REPO_ROOT="$(tables_for "$Week")" "$PC/game" <"$Lines" >"$Week.pc"
  same "$(basename "$Week"), WebAssembly" "$Week.pc" "$Week.wasm"
  same "$(basename "$Week"), JavaScript" "$Week.pc" "$Week.js"
done

echo
echo "The session logs, played again:"
for State in "$PLAYED"/*.state; do
  Sitting="${State%.state}"
  SIM_REPO_ROOT="$(tables_for "$Sitting")" "$PC/log-check" "$Sitting" || FAILED=$((FAILED + 1))
done

echo
echo "The moments a week skips:"
"$NODE" "$BUILD/scenarios.mjs" "$WEB" || FAILED=$((FAILED + 1))

echo
echo "The goal strip's line, step by step:"
"$NODE" "$BUILD/goals.test.mjs" "$WEB" || FAILED=$((FAILED + 1))

echo
echo "Bedtime and the morning after:"
"$NODE" "$BUILD/morning.test.mjs" "$WEB" || FAILED=$((FAILED + 1))

echo
echo "The phone's clock, and coming back:"
"$NODE" "$BUILD/away.test.mjs" "$WEB" || FAILED=$((FAILED + 1))
echo "The sticker book:"
"$NODE" "$BUILD/stickers.test.mjs" "$WEB" || FAILED=$((FAILED + 1))

echo "The sounds:"
"$NODE" "$BUILD/sound.test.mjs" "$WEB" || FAILED=$((FAILED + 1))

echo
"$NODE" "$BUILD/personal.test.mjs" "$WEB" || FAILED=$((FAILED + 1))

echo
echo "Tapping and holding Add at the scale:"
"$NODE" "$BUILD/repeat.test.mjs" "$WEB" || FAILED=$((FAILED + 1))

echo
echo "The card at the end of a run:"
"$NODE" "$BUILD/resultcard.test.mjs" "$WEB" || FAILED=$((FAILED + 1))

echo
echo "What a bud tells about its grow, and the price that follows it:"
"$NODE" "$BUILD/bud.test.mjs" "$WEB" || FAILED=$((FAILED + 1))

echo
"$NODE" "$BUILD/friends.test.mjs" "$WEB" || FAILED=$((FAILED + 1))

echo
"$NODE" "$BUILD/handover.test.mjs" "$WEB" || FAILED=$((FAILED + 1))

echo
"$NODE" "$BUILD/seats.test.mjs" "$WEB" || FAILED=$((FAILED + 1))

echo
echo "The close-up drawings:"
"$NODE" "$BUILD/closeups.test.mjs" "$WEB" || FAILED=$((FAILED + 1))

echo
echo "The rendered pictures: their light, the plant's shape and their lists:"
"$NODE" "$BUILD/pictures.test.mjs" "$WEB" || FAILED=$((FAILED + 1))

echo
echo "The playtest report:"
"$NODE" "$BUILD/robot.mjs" report "$WEB" "$PLAYED"
cd "$PLAYED" # the report prints the log's path, so both have to read it by the same one
for Player in careful casual careless impatient pushy; do
  "$PC/replay" --example "$Player" "$BUILD_DIR/$Player.log"
  same "the $Player simulated player's week" "$BUILD_DIR/$Player.log" "$Player.log"
done
for Log in *.log; do
  Tables="$(tables_for "${Log%.log}")"
  SIM_REPO_ROOT="$Tables" "$PC/replay" "$Log" >"$BUILD_DIR/$Log.report" 2>&1
  same "the report on $Log" "$BUILD_DIR/$Log.report" "$Log.report"
  SIM_REPO_ROOT="$Tables" "$PC/replay" --steps "$Log" >"$BUILD_DIR/$Log.steps" 2>&1
  same "the same log, step by step" "$BUILD_DIR/$Log.steps" "$Log.steps"
done

echo
echo "The page that walks through a playtest:"
"$NODE" "$REPO_ROOT/Tools/playtest/walk/walk.test.mjs" "$WEB" *.log.steps || FAILED=$((FAILED + 1))

echo
echo "Quick to arrive on a phone:"
"$NODE" "$BUILD/budget.mjs" "$WEB" || FAILED=$((FAILED + 1))

echo
if [[ $FAILED -gt 0 ]]; then
  echo "$FAILED checks failed."
  exit 1
fi
echo "Everything matches."
