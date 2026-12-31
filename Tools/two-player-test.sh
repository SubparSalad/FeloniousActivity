#!/usr/bin/env bash
# The two-player test with no windows: one game hosts the studio, a second one joins it, checks what
# it sees, carries the watering can, weighs and bags from the stash jar and sells the bag to Kai at the front door. Then
# the can's holder and place are compared on both sides. Last, it reads the host's texts on the phone and accepts an
# order, and both sleep through a night. The cash jar must be as full on both sides, and the second player can't add to it. The host has its pause menu up
# until the night, which must not stop the room, and each keeps their own settings. Build first (bash Tools/build-editor.sh), then: bash Tools/two-player-test.sh
# Set PORT if 17777 is taken.
set -euo pipefail
source "$(dirname "$(realpath "${BASH_SOURCE[0]}")")/unreal-env.sh"

need_current_build "the two games would run the old code" "there is nothing to run"

PORT="${PORT:-17777}"
OUT="$REPO_ROOT/Saved/TwoPlayerTest"
EDITOR="$UE_ROOT/Engine/Binaries/Linux/UnrealEditor-Cmd"
# Without Unreal's profiler, whose thread now and then crashes in the first second and leaves the game hanging.
QUIET=(-game -nullrhi -nosound -unattended -traceautostart=0 -notraceserver -notracethreading)
rm -rf "$OUT"
# A new run every time: one an earlier test left would be carried on, bags and all, until the rent evicts the host.
# This is the tests' own save folder, never the one you play in.
rm -rf "$REPO_ROOT/Saved/SaveGames/FeloniousTests" "$REPO_ROOT/Saved/SaveGames/SettingsTests.sav"
mkdir -p "$OUT"

env -u DISPLAY -u WAYLAND_DISPLAY timeout -k 10 900 nice -n 19 "$EDITOR" "$PROJECT_FILE" \
  "/Game/FeloniousActivity/Maps/L_Studio?listen" "${QUIET[@]}" -port="$PORT" -TestSaves -TwoPlayerPhone -TwoPlayerJar -TwoPlayerSleep -TwoPlayerSettings -TwoPlayerSounds -abslog="$OUT/host.log" >/dev/null 2>&1 &
HOST=$!
trap 'kill "$HOST" 2>/dev/null || true; wait "$HOST" 2>/dev/null || true' EXIT

for _ in $(seq 180); do
  grep -qs "listening on port $PORT" "$OUT/host.log" && break
  kill -0 "$HOST" 2>/dev/null || break
  sleep 1
done
if ! grep -qs "listening on port $PORT" "$OUT/host.log"; then
  echo "The host never started listening on port $PORT. See $OUT/host.log" >&2
  exit 1
fi

env -u DISPLAY -u WAYLAND_DISPLAY timeout -k 10 600 nice -n 19 "$EDITOR" "$PROJECT_FILE" \
  "127.0.0.1:$PORT" "${QUIET[@]}" -ReportExportPath="$OUT/report" -abslog="$OUT/guest.log" \
  -ExecCmds="Automation RunTests FeloniousActivity.TwoPlayer;Quit" >/dev/null 2>&1 || true

# The host writes its log a little behind.
for _ in $(seq 10); do
  grep -qs "LogHoldable: WateringCan change 4:" "$OUT/host.log" && break
  sleep 0.5
done

python3 - "$OUT/report/index.json" "$OUT/host.log" "$OUT/guest.log" <<'EOF'
import json, pathlib, re, sys
report = pathlib.Path(sys.argv[1])
if not report.exists():
    sys.exit("Failed: the second player's game left no report. See Saved/TwoPlayerTest/guest.log")
result = json.loads(report.read_text(encoding="utf-8-sig"))
for test in result["tests"]:
    for entry in test.get("entries", []):
        if entry["event"]["type"] == "Error":
            print("  ", entry["event"]["message"])
passed = result["succeeded"] + result["succeededWithWarnings"]
if result["failed"] or result["notRun"] or result.get("inProcess") or not passed:
    sys.exit("Failed: the two-player test")


def changes(log, start):
    """What one game showed after each change of the can: who holds it, or where it stands."""
    found = {}
    text = pathlib.Path(log).read_text(encoding="utf-8-sig", errors="replace")
    for number, holder, *place in re.findall(
            start + r"WateringCan change (\d+): (?:held by player (-?\d+)|stands at (\S+) (\S+) (\S+))", text):
        found[int(number)] = holder or [float(part) for part in place]
    return found


host, guest = changes(sys.argv[2], "LogHoldable: "), changes(sys.argv[3], "Guest sees ")
print("   the can on the host's side:", host)
print("   the can on the guest's side:", guest)
# The guest skips the third: it had put the can down again before the answer to its pick-up came.
if sorted(host) != [1, 2, 3, 4] or sorted(guest) != [1, 2, 4]:
    sys.exit("Failed: the can didn't change hands as often as it should have")
if [number for number in host if isinstance(host[number], str)] != [1, 3] or not isinstance(guest[1], str):
    sys.exit("Failed: the can should be in a hand after the first and third change, and only then")
for number, seen in guest.items():
    real = host[number]
    same = real == seen if isinstance(real, str) or isinstance(seen, str) else all(abs(a - b) <= 1 for a, b in zip(real, seen))
    if not same:
        sys.exit(f"Failed: after change {number} the two sides don't agree about the can")


def levels(log, who):
    """The cents and the fill one game's cash jar showed, each time they changed."""
    text = pathlib.Path(log).read_text(encoding="utf-8-sig", errors="replace")
    return [(int(cents), full) for cents, full in re.findall(r"LogCashJar: (?:Display: )?" + who + r": (-?\d+) cents, ([\d.]+) full", text)]


host, guest = levels(sys.argv[2], "server"), levels(sys.argv[3], "guest")
print("   the cash jar on the host's side:", host)
print("   the cash jar on the guest's side:", guest)
# The host puts the cash back to $60 as the guest joins, and Kai's sale raises it. Before the night there is rent money too.
if not guest or guest[0][0] != 6000 or guest[-1][0] <= 6000 or float(guest[-1][1]) <= float(guest[0][1]):
    sys.exit("Failed: the guest's cash jar should start at $60 and be fuller after the sale")
if any(level not in host for level in guest) or guest[-1] != host[-1]:
    sys.exit("Failed: the two sides don't agree about the cash jar")

# The host had its menu up from before the second player came: the room stood still until then, and never after.
menu = re.findall(r"LogSettingsTest: host text (\d+), menu (\w+), room (\w+), players (\d+)",
                  pathlib.Path(sys.argv[2]).read_text(encoding="utf-8-sig", errors="replace"))
# The day summary closes the menu later on. After the second player left, the host is alone again, and a game without a picture doesn't notice that. Not counted.
joined = next((number for number, m in enumerate(menu) if m[3] == "2"), len(menu))
alone, together = menu[:joined], [m for m in menu if m[3] == "2"]
print(f"   the host's menu: {len(alone)} seconds alone, {len(together)} with company")
if not alone or not together or alone[-1][1:3] != ("up", "stopped") or together[0][1] != "up" or any(m[2] != "running" for m in together):
    sys.exit("Failed: the host's pause menu should stay up when a friend joins, and stop the room only while the host is alone in it")
if any(m[0] != "130" for m in menu):
    sys.exit("Failed: the second player's text size changed the host's")
print("Passed: a second player joined, saw the whole room, used the light switch and the front door, "
      "was refused the can once, carried it, watered with it and put it down the same on both sides, "
      "weighed and bagged from the stash jar, sold the bag to Kai at the door, "
      "accepted an order on the host's phone, slept through a night with the host, and saw the cash jar fill as the host's did without being able to add to it. "
      "The host's pause menu stopped nothing for them, and each kept their own settings")
EOF
