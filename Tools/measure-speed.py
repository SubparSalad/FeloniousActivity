#!/usr/bin/env python3
"""Plays a packaged build while MangoHud records its speed, then says whether it was fast enough.

It works on any build, Shipping too, where Unreal's own stat commands are gone.
What the numbers mean and what to do about them: docs/guides/measuring-speed.md.

Usage:
  python3 Tools/measure-speed.py ~/Dev/Builds/0.1.0      play this build, record, and judge it
  python3 Tools/measure-speed.py some-log.csv            judge a log recorded before
  python3 Tools/measure-speed.py --target Deck log.csv   judge a log recorded on a Steam Deck

While it plays, tap Left Shift + F2 to record one minute. The logs stay in the build's
Speed folder, so two builds can be compared later. The targets are in
Tools/speed/targets.csv. Needs MangoHud (sudo pacman -S mangohud); reading a log needs
only Python. Its tests are in Tools/tests/.
"""

import argparse
import csv
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
TARGETS = ROOT / "Tools/speed/targets.csv"
SECONDS_TO_RECORD = 60
SHORTEST_SECONDS = 30
BUSY = 90  # percent: a graphics card this busy is what holds the frame rate back
LIMITS = (30, 40, 60, 120)  # the game's own frame rate limits, from Data/UI/DT_SettingOptions.csv


class NotALog(Exception):
    pass


def read_log(path):
    """The PC a log was made on, and its columns: {"frametime": [10.1, ...]}."""
    lines = path.read_text(encoding="utf-8", errors="replace").splitlines()
    start = next((number for number, line in enumerate(lines) if line.startswith("fps,frametime,")), None)
    if start is None:
        raise NotALog(f"{path} isn't a log MangoHud wrote.")
    names = lines[start].split(",")
    system = next((dict(zip(lines[number].split(","), lines[number + 1].split(",")))
                   for number in range(start) if lines[number].startswith("os,cpu,gpu,")), {})
    rows = [line.split(",") for line in lines[start + 1:]]
    # The last line is cut short when the game quits while recording.
    rows = [row for row in rows if len(row) == len(names) and row[-1]]
    if not rows:
        raise NotALog(f"{path} has no frames in it.")
    return system, {name: [float(row[index]) for row in rows] for index, name in enumerate(names)}


def peak(columns, name):
    """The highest value of a column, or None if this log doesn't have it. MangoHud writes 0 for unknown."""
    return max(columns.get(name, [0])) or None


def judge(path, target):
    """Prints the report for one log. True if it met every target."""
    system, columns = read_log(path)
    frames = columns["frametime"]
    seconds = sum(frames) / 1000
    print(f"{path.name}: {len(frames):,} frames in {seconds:.0f} seconds"
          + (f", on {system['gpu']}" if system.get("gpu") else ""))
    if seconds < SHORTEST_SECONDS:
        print(f"  ✗ {seconds:.0f} seconds is too short to judge. Record at least {SHORTEST_SECONDS}. A second tap of "
              "Left Shift + F2 stops the recording, and so does holding the keys down.")
        return False

    average = len(frames) / seconds
    slow = 1000 / sorted(frames)[min(len(frames) - 1, int(len(frames) * 0.99))]
    freeze_ms = float(target["FreezeMs"])
    freezes = [time for time in frames if time > freeze_ms]
    lines = [
        ("Average", f"{average:.0f} fps", f"{target['AverageFps']} fps or more", average >= float(target["AverageFps"])),
        ("Slowest 1 in 100 frames", f"{slow:.0f} fps", f"{target['SlowFps']} fps or more",
         slow >= float(target["SlowFps"])),
        ("Freezes", f"{len(freezes)}, the longest {max(freezes):.0f} ms" if freezes else "none",
         f"none over {freeze_ms:.0f} ms", not freezes),
    ]
    for label, column, limit in (("Video memory", "gpu_vram_used", target["VideoMemoryGB"]),
                                 ("Game's memory", "process_rss", target["GameMemoryGB"])):
        used = peak(columns, column)
        if used and limit:
            lines.append((label, f"{used:.1f} GB", f"{limit} GB or less", used <= float(limit)))
    for label, measured, wanted, met in lines:
        print(f"  {'✓' if met else '✗'} {label + ':':<25}{measured:<24}(target: {wanted})")

    load = columns.get("gpu_load", [0])
    load = sum(load) / len(load)
    capped = next((limit for limit in LIMITS if abs(average - limit) < 0.5), None)
    if capped and load < BUSY:
        print(f"  This looks like a {capped} fps limit, not the game's own speed. In the game's settings, set Frame "
              "rate limit to No limit and turn off Match the screen's refresh, then record again.")
    elif load >= BUSY:
        print(f"  The graphics card was busy {load:.0f}% of the time, so it decides the speed: light, shadows, "
              "resolution.")
    elif load:
        print(f"  The processor decides the speed: the graphics card was busy only {load:.0f}% of the time. Look at "
              "Blueprints that run every frame, and at how many separate objects are drawn.")
    return all(met for *_, met in lines)


def find_game(folder):
    """The .sh that starts the build, in the build's folder or in the Linux folder inside it."""
    for place in (folder / "Linux", folder):
        scripts = sorted(place.glob("*.sh"))
        if scripts:
            return scripts[0].resolve()
    return None


def play(folder):
    """Plays a build under MangoHud and returns the logs recorded meanwhile."""
    speed = (folder / "Speed").resolve()
    speed.mkdir(exist_ok=True)
    before = set(speed.iterdir())
    settings = [f"output_folder={speed}", f"log_duration={SECONDS_TO_RECORD}", "toggle_logging=Shift_L+F2",
                "procmem", "vsync=1", "gl_vsync=0"]  # The last two are MangoHud's words for "off".
    with tempfile.NamedTemporaryFile("w", suffix=".conf", encoding="utf-8") as config:
        config.write("\n".join(settings) + "\n")
        config.flush()
        print(f"Walk to the spot, then tap Left Shift + F2. It records {SECONDS_TO_RECORD} seconds and stops by "
              "itself. Quit the game when you're done.", flush=True)
        subprocess.run(["mangohud", find_game(folder)], check=False,
                       env={**os.environ, "MANGOHUD_CONFIGFILE": config.name})
    return sorted(path for path in set(speed.iterdir()) - before
                  if path.suffix == ".csv" and not path.stem.endswith("_summary"))


def main():
    with open(TARGETS, encoding="utf-8", newline="") as file:
        targets = {row["Name"]: row for row in csv.DictReader(file)}
    parser = argparse.ArgumentParser(description="Records how fast a packaged build runs, and judges it.")
    parser.add_argument("what", nargs="+", type=Path, metavar="build-or-log",
                        help="a packaged build's folder, or logs recorded before")
    parser.add_argument("--target", choices=targets, default="ThisPC", help="which targets to judge by")
    wanted = parser.parse_args()
    target = targets[wanted.target]

    logs = []
    for item in wanted.what:
        if item.is_file():
            logs.append(item)
        elif not item.is_dir() or not find_game(item):
            print(f"There's no packaged game and no log at {item}.", file=sys.stderr)
            return 2
        elif not shutil.which("mangohud"):
            print("MangoHud isn't installed. Install it with: sudo pacman -S mangohud", file=sys.stderr)
            return 2
        else:
            recorded = play(item)
            if not recorded:
                print("Nothing was recorded. Tap Left Shift + F2 while the game has the screen. If the key does "
                      "nothing, put SDL_VIDEODRIVER=x11 in front of the command and try again.")
                return 1
            logs += recorded

    print(f"\nTargets for {target['For']} ({target['Settings']}):\n")
    passed = True
    for path in logs:
        try:
            passed = judge(path, target) and passed
        except NotALog as problem:
            print(problem, file=sys.stderr)
            return 2
        print()
    return 0 if passed else 1


if __name__ == "__main__":
    sys.exit(main())
