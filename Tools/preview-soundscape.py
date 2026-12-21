#!/usr/bin/env python3
"""Hear a day of the game without opening Unreal.

Plays Data/Audio/DT_Soundscape.csv the way the game will: every hum, neighbor and
piece of music at its hour, weather, heat and volume, squeezed so a whole day fits
in about two and a half minutes. Change a volume or an hour in the table, run this
again and listen.

    python Tools/preview-soundscape.py                                    an ordinary day in version one
    python Tools/preview-soundscape.py --version 2 --tension 3 --from 21 --to 29 --event Heat.Patrol.Slowed@22.5
    python Tools/preview-soundscape.py --version 5 --weather Storm --from 18 --to 26

Hours past midnight keep counting: 29 is 5 in the morning. An outage lasts to the end. You are sitting at the
table facing the front door, so the window is behind you and 4C is on your left.
The game's hands-on sounds (snips, pours, knocks) aren't in it: this is only what's
behind them. It's brought up to a comfortable level, and the first lines it prints
say by how much, because in the game the background sits far under everything else.

Writes a WAV to Saved/SoundPreview/, which git ignores. Needs numpy
(python -m pip install --user numpy, or the python-numpy package on CachyOS).
"""

from __future__ import annotations

import argparse
import csv
import sys
import wave
from pathlib import Path

import numpy as np

from soundkit import ROOT, SR, average_lufs, lay, samples, write_wav

TABLE = ROOT / "Data" / "Audio" / "DT_Soundscape.csv"
RULES = ROOT / "Data" / "Core" / "DT_GameRules.csv"
LAYOUT = ROOT / "docs" / "level" / "studio-layout.csv"
SOURCES = ROOT / "SourceArt" / "Audio"
SEAT_X = 40                     # the table, in the layout's centimeters
LISTENING_LUFS = -20.0


def read_csv(path: Path) -> list[dict]:
    with path.open(newline="", encoding="utf-8") as f:
        return list(csv.DictReader(f))


def read_wav(path: Path) -> np.ndarray:
    """A sound file as numbers from -1 to 1, one column per channel."""
    try:
        with wave.open(str(path), "rb") as f:
            x = np.frombuffer(f.readframes(f.getnframes()), "<i2").reshape(-1, f.getnchannels()) / 32768
    except wave.Error:
        sys.exit(f"{path.relative_to(ROOT)} hasn't been downloaded yet. Run: git lfs pull")
    return x


def takes_of(row: dict) -> list[Path]:
    asset, takes = row["Sound"].rpartition(".")[2], int(row["Takes"])
    names = [asset] if takes == 1 else [f"SW_{asset.partition('_')[2]}_{k:02d}" for k in range(1, takes + 1)]
    return [next(SOURCES.rglob(f"{name}.wav")) for name in names]


def is_on(row: dict, hour: float) -> bool:
    start, end, hour = float(row["FromHour"]), float(row["ToHour"]), hour % 24
    return start <= hour < end if start < end else hour >= start or hour < end


def fits(row: dict, weather: str, tension: int) -> bool:
    return row["Weather"] in ("Any", weather) and int(row["MinTension"]) <= tension <= int(row["MaxTension"])


def smooth(gate: np.ndarray, seconds: float) -> np.ndarray:
    """Turn an on and off switch into fades of this length."""
    n = max(1, samples(seconds))
    padded = np.concatenate([np.full(n, gate[0]), gate])
    total = np.cumsum(padded)
    return (total[n:] - total[:-n]) / n


def main() -> None:
    parser = argparse.ArgumentParser(description="Hear a day of the game's background sound and music.")
    parser.add_argument("--version", type=int, default=1, help="demo version, 1 to 6 (default 1)")
    parser.add_argument("--from", dest="start", type=float, default=7, help="first hour (default 7)")
    parser.add_argument("--to", dest="end", type=float, default=31, help="last hour, past midnight keeps counting (default 31)")
    parser.add_argument("--tension", type=int, default=0, choices=range(4), help="0 calm to 3 a patrol has slowed (default 0)")
    parser.add_argument("--weather", default="Dry", choices=["Dry", "Rain", "Storm"])
    parser.add_argument("--event", action="append", default=[], metavar="NAME@HOUR", help="something that happens, such as Heat.Knock.Police@23.5")
    parser.add_argument("--seconds-per-hour", type=float, default=6, help="how long a game hour lasts here (default 6; the game's is 37.5 in version one)")
    parser.add_argument("--seed", type=int, default=1, help="another number deals the one-shots differently")
    parser.add_argument("--out", type=Path, help="where to write the WAV")
    args = parser.parse_args()
    if not args.start < args.end:
        sys.exit("--to must be later than --from. For after midnight, keep counting: 29 is 5 in the morning.")

    real_hour = 60 * float(read_csv(RULES)[0]["RealMinutesPerGameDay"]) / 24
    squeeze = args.seconds_per_hour / real_hour
    events = []
    for event in args.event:
        name, _, at = event.partition("@")
        events.append((name, float(at or args.start)))
    rows = [r for r in read_csv(TABLE) if int(r["Version"]) <= args.version and fits(r, args.weather, args.tension)]
    known = {r[c] for r in rows for c in ("StartsOn", "HushedBy")} - {"None"}
    for name, _ in events:
        if not any(name == k or name.startswith(k + ".") for k in known):
            sys.exit(f"Nothing in version {args.version} starts on {name}. It knows: {', '.join(sorted(known)) or 'no events'}.")
    dark_from = min((at for name, at in events if name == "Power.Outage"), default=np.inf)
    where = {r["Name"]: float(r["X"]) for r in read_csv(LAYOUT)}

    n = samples((args.end - args.start) * args.seconds_per_hour)
    hours = args.start + np.arange(n) / SR / args.seconds_per_hour
    checks = np.arange(0, n, SR // 20)                  # on or off, looked at 20 times a second
    rng = np.random.default_rng(args.seed)
    mix = np.zeros((n, 2))
    report = []
    for row in rows:
        kind, volume = row["Kind"], float(row["Volume"])
        starts = [at for name, at in events if name == row["StartsOn"]]
        if row["StartsOn"] != "None" and not starts:
            continue
        pan = 0.0 if row["Place"] == "Room" else float(np.clip((SEAT_X - where[row["Place"]]) / 300, -0.8, 0.8))
        sides = np.array([np.cos((pan + 1) * np.pi / 4), np.sin((pan + 1) * np.pi / 4)])
        clips = [volume * (x if x.shape[1] == 2 else x * sides) for x in map(read_wav, takes_of(row))]
        heard = 0
        if kind == "Loop":
            on = np.array([is_on(row, h) and (not starts or h >= min(starts)) for h in hours[checks]], dtype=float)
            if on.any():
                gate = smooth(np.repeat(on, SR // 20)[:n], min(float(row["FadeSeconds"]), 0.75 * args.seconds_per_hour))
                for name, at in events:
                    if name == row["HushedBy"] or name.startswith(row["HushedBy"] + "."):
                        off = max(1.0, float(row["HushSeconds"]) * squeeze) / args.seconds_per_hour
                        gate *= smooth(((hours < at) | (hours > at + off)).astype(float), 0.4)
                if row["bNeedsPower"] == "True":
                    gate *= smooth((hours < dark_from).astype(float), 0.05)
                offset = int(rng.integers(len(clips[0])))
                mix += np.take(clips[0], np.arange(offset, offset + n), axis=0, mode="wrap") * gate[:, None]
                heard = 1
        elif kind == "Cue":
            for at in starts:
                if args.start <= at < args.end:
                    lay(mix, clips[int(rng.integers(len(clips)))], samples((at - args.start) * args.seconds_per_hour), wrap=False)
                    heard += 1
        else:
            low, high = float(row["MinGapSeconds"]) * squeeze, float(row["MaxGapSeconds"]) * squeeze
            at, last = rng.uniform(0, high), -1
            while at * SR < n:
                if is_on(row, args.start + at / args.seconds_per_hour):
                    take = int(rng.choice([k for k in range(len(clips)) if k != last or len(clips) == 1]))
                    lay(mix, clips[take], samples(at), wrap=False)
                    last, heard = take, heard + 1
                at += rng.uniform(low, high)
        if heard:
            level = 20 * np.log10(volume) + (-23 if kind != "Spot" and "_Spot_" not in row["Sound"] else -20)
            when = "all day" if (row["FromHour"], row["ToHour"]) == ("0", "24") else f"{row['FromHour']} to {row['ToHour']}"
            report.append((row["SoundGroup"], row["Name"], when, level, heard if kind != "Loop" else None))

    real = average_lufs(mix)
    lift = LISTENING_LUFS - real
    lift = min(lift, -1 - 20 * np.log10(np.max(np.abs(mix)) + 1e-12))
    out = args.out or ROOT / "Saved" / "SoundPreview" / f"v{args.version}_{args.start:g}-{args.end:g}_tension{args.tension}_{args.weather}.wav"
    edge = np.minimum(1, np.minimum(np.arange(n), np.arange(n)[::-1]) / samples(1.0))
    write_wav(out, mix * edge[:, None] * 10 ** (lift / 20))

    print(f"In the game all of this together averages {real:.0f} LUFS; a hand sound peaks near -20. Raised {lift:.0f} dB so you can listen.\n")
    for group, name, when, level, times in sorted(report, key=lambda r: (r[0], -r[3])):
        print(f"  {group:11} {name:18} {when:9} {level:6.1f} LUFS" + (f"   heard {times}x" if times else ""))
    print(f"\nWrote {out} ({n / SR:.0f} seconds).")


if __name__ == "__main__":
    main()
