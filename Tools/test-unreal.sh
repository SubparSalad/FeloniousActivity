#!/usr/bin/env bash
# Runs the game's automated tests inside Unreal, without opening the editor's window, and
# says which ones failed and why. The same tests are in the editor under
# Tools > Test Automation, under FeloniousActivity.
#
# Usage:
#   bash Tools/test-unreal.sh                          every test of ours
#   bash Tools/test-unreal.sh FeloniousActivity.Save   only the ones whose name starts like this
#
# Build first when the C++ changed: bash Tools/build-editor.sh. It stops and says so if you forget.
# The simulation's own tests don't need Unreal: bash Tools/test-sim.sh
# The guide is docs/guides/tests-in-unreal.md.

set -euo pipefail

NAME="${1:-FeloniousActivity}"
case "$NAME" in
  -h | --help)
    sed -n '6,8s/^# \{0,1\}//p' "${BASH_SOURCE[0]}"
    exit 0
    ;;
  -*)
    echo "Unknown option: $NAME" >&2
    exit 2
    ;;
esac

# realpath finds the script itself when it was started through a link.
source "$(dirname "$(realpath "${BASH_SOURCE[0]}")")/unreal-env.sh"

if ! command -v python3 >/dev/null 2>&1; then
  echo "Python 3 is needed to read the results. Install it with: sudo pacman -S python" >&2
  exit 1
fi
if pgrep -f "^(/.*/)?UnrealEditor .*$PROJECT_NAME\.uproject" >/dev/null; then
  echo "Note: the editor is open. Whatever you haven't saved there (Ctrl+Shift+S) isn't tested."
fi

need_current_build "these tests would check the old code" "there is nothing to test"

# The last run's results go first, so an old pass can't be taken for a new one.
RESULTS="$REPO_ROOT/Saved/TestResults"
rm -rf "$RESULTS"
mkdir -p "$RESULTS"
LOG="$RESULTS/unreal.log"

echo "Running the tests under $NAME in Unreal. The first time takes a few minutes, because Unreal starts up without a window..."
status=0
# Unreal's profiler starts with it, on a thread of its own that now and then crashes in the first second. What is left
# then waits forever. -notracethreading keeps that thread from starting, and nothing waits longer than LIMIT.
LIMIT="${LIMIT:-20m}"
timeout --foreground -k 10 "$LIMIT" "$UE_ROOT/Engine/Binaries/Linux/UnrealEditor" "$PROJECT_FILE" -traceautostart=0 -notraceserver -notracethreading \
  -ExecCmds="Automation RunTest $NAME;Quit" -ReportExportPath="$RESULTS" \
  -unattended -nopause -nosplash -nullrhi -nosound -stdout > "$LOG" 2>&1 || status=$?

if [[ $status == 124 || $status == 137 ]]; then
  echo "Unreal was stopped after $LIMIT: it hung, or the tests need longer (LIMIT=40m bash Tools/test-unreal.sh)." >&2
fi
exec python3 "$REPO_ROOT/Tools/unreal-test-results.py" "$RESULTS" --name "$NAME" --unreal-said "$status"
