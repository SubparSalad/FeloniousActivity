#!/usr/bin/env bash
# Tests the Display settings on a real window, on a screen that doesn't exist: KDE's window manager runs a second time
# with a virtual screen, and settings and a message bus of its own, so nothing opens on your desktop or changes there.
# Two starts of the game: the first changes the window, the second checks that it came back the same.
# Build first (bash Tools/build-editor.sh), then: bash Tools/window-test.sh
set -euo pipefail
source "$(dirname "$(realpath "${BASH_SOURCE[0]}")")/unreal-env.sh"
need_current_build "the game would run the old code" "there is nothing to run"
command -v kwin_wayland dbus-run-session >/dev/null || { echo "This needs KDE's kwin_wayland and dbus-run-session." >&2; exit 1; }

OUT="$REPO_ROOT/Saved/WindowTest"
rm -rf "$OUT"
mkdir -p "$OUT/config" "$OUT/cache"
ROOM="$(mktemp -d)" # the virtual screen's socket. Its path has to be short
chmod 700 "$ROOM"
trap 'rm -rf "$ROOM"' EXIT
# The tests' own save and settings. The window's settings are in a file of their own (window.ini).
rm -rf "$REPO_ROOT/Saved/SaveGames/FeloniousTests" "$REPO_ROOT/Saved/SaveGames/SettingsTests.sav"

run() {
  env -u DISPLAY -u WAYLAND_DISPLAY XDG_RUNTIME_DIR="$ROOM" XDG_CONFIG_HOME="$OUT/config" XDG_CACHE_HOME="$OUT/cache" \
    SDL_AUDIODRIVER=dummy timeout -k 10 300 nice -n 19 dbus-run-session -- \
    kwin_wayland --virtual --width 1920 --height 1080 --socket window-test --no-lockscreen --no-global-shortcuts --exit-with-session \
    "$OUT/game-$1.sh" >"$OUT/screen-$1.log" 2>&1 || true
  python3 - "$OUT/report-$1/index.json" <<'PY'
import json, pathlib, sys
report = pathlib.Path(sys.argv[1])
if not report.exists():
    sys.exit("Failed: the game left no report. See Saved/WindowTest")
result = json.loads(report.read_text(encoding="utf-8-sig"))
for test in result["tests"]:
    for entry in test.get("entries", []):
        if entry["event"]["type"] == "Error" or "steps left" in entry["event"]["message"]:
            print("  ", entry["event"]["message"])
if result["failed"] or result["notRun"] or not result["succeeded"] + result["succeededWithWarnings"]:
    sys.exit("Failed: the window test")
PY
}

for half in 1 2; do
  cat >"$OUT/game-$half.sh" <<SH
#!/usr/bin/env bash
exec "$UE_ROOT/Engine/Binaries/Linux/UnrealEditor-Cmd" "$PROJECT_FILE" /Game/FeloniousActivity/Maps/L_Studio -game -TestSaves -RealWindow \\
  -unattended -nosplash -traceautostart=0 -notraceserver -notracethreading -GameUserSettingsINI="$OUT/window.ini" \\
  -ExecCmds="Automation RunTests FeloniousActivity.RealWindow.$half;Quit" -ReportExportPath="$OUT/report-$half" -abslog="$OUT/game-$half.log"
SH
  chmod +x "$OUT/game-$half.sh"
  run "$half"
done
echo "Passed: the window took the size asked for, stayed as it was dragged, went back when nobody said yes, and was the same after a restart"
