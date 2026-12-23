#!/usr/bin/env python3
"""Makes the browser game's music, Tools/prototype/web/music/, from our own songs in SourceArt/Audio/Music/.

    python3 Tools/prototype/listen/make-music.py

It downloads nothing and every song is the project's own (made by Tools/make-music.py). Needs numpy,
ffmpeg and "git lfs pull".

Each piece is mono MP3 at 32 kHz and loops on a whole number of bars. As in make-sounds.py, the file
repeats its beginning after its end, so the page turns from 0.1 to 0.1 + loop and never meets the
silence an MP3 puts at its ends. Each piece averages -23 LUFS and peaks under -1 dB
(docs/audio/README.md). How loud it is in the game is the page's business, never here.

It also writes web/music-takes.js (length and loop of each file, in seconds), web/music/CREDITS.md and
its own rows of SourceArt/asset-log.csv.
"""

from __future__ import annotations

import math
import subprocess
import sys
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT / "Tools"))
import assetlog  # noqa: E402
import soundkit as kit  # noqa: E402

SOURCE = ROOT / "SourceArt" / "Audio" / "Music"
OUT = ROOT / "Tools" / "prototype" / "web" / "music"
TOOL = "Tools/prototype/listen/make-music.py"
SR = kit.SR          # the songs are made, and measured, at this rate
RATE = 32_000        # the rate of the MP3s
BITRATE = "64k"
SPARE = 0.25         # how much of the beginning is repeated after the end
BLEND = 4.0          # seconds over which a drone cut short of its own length is folded onto itself


def song(name: str) -> np.ndarray:
    """A whole song, mono."""
    path = SOURCE / f"SW_{name}.wav"
    if path.stat().st_size < 1000:
        sys.exit(f"{path.relative_to(ROOT)} is a Git LFS placeholder. Run: git lfs pull")
    data = subprocess.run(["ffmpeg", "-v", "error", "-i", str(path), "-ac", "1", "-ar", str(SR), "-f", "f32le", "-"],
                          capture_output=True, check=True).stdout
    return np.frombuffer(data, "<f4").astype(float)


def rent() -> np.ndarray:
    """Twelve bars: the muted string twice through (6 bars each), over the low D. The drone is 8 bars long,
    so it is carried on to 12 and its end folded over its beginning."""
    long = 48 * SR
    pulse = np.tile(song("Score_TensePulse_Loop"), 2)
    low = np.resize(song("Score_TenseLow_Loop"), long + int(BLEND * SR))
    n = len(low) - long
    rise = np.sin(np.linspace(0, math.pi / 2, n))
    drone = low[:long].copy()
    drone[:n] = drone[:n] * rise + low[long:] * rise[::-1]
    assert len(pulse) == long, "the pulse is no longer 24 seconds: check the bars"
    # The two layers as strong against each other as Data/Audio/DT_Soundscape.csv has them.
    x = drone * 0.14 + pulse * 0.12
    # It lives very low, where a phone's speaker plays little, so everything over 300 Hz is lifted 6 dB.
    return x + (10 ** (6 / 20) - 1) * kit.filtered(x, kit.band(300, None), circular=True)


# name: how it is made, what it is for, its sources, bars, beats per minute
PIECES = {
    "day": (lambda: song("Score_CalmDay_Loop"), "An ordinary day", ["Score_CalmDay_Loop"], 16, 72),
    "night": (lambda: song("Music_Radio_NightTrio_Loop"), "Night", ["Music_Radio_NightTrio_Loop"], 24, 120),
    "rent": (rent, "Rent day", ["Score_TenseLow_Loop", "Score_TensePulse_Loop"], 12, 60),
    "neighbor": (lambda: song("Music_Neighbor4C_Loop"), "4C's record through the wall", ["Music_Neighbor4C_Loop"], 16, 72),
}


def resampled(x: np.ndarray, n: int) -> np.ndarray:
    """A loop at another number of samples. It is done on the whole circle, so the seam stays whole."""
    spectrum = np.fft.rfft(x)[:n // 2 + 1]
    return np.fft.irfft(spectrum, n) * (n / len(x))


def encode(track: np.ndarray, target: Path) -> np.ndarray:
    """Writes the MP3 and gives back what a player decodes from it."""
    subprocess.run(["ffmpeg", "-v", "error", "-y", "-f", "f32le", "-ar", str(RATE), "-ac", "1", "-i", "-",
                    "-b:a", BITRATE, "-map_metadata", "-1", str(target)],
                   input=track.astype("<f4").tobytes(), check=True)
    data = subprocess.run(["ffmpeg", "-v", "error", "-i", str(target), "-f", "f32le", "-"],
                          capture_output=True, check=True).stdout
    return np.frombuffer(data, "<f4").astype(float)


def measured(heard: np.ndarray, n: int) -> tuple[float, float]:
    """Loudness and peak of one time round a decoded loop."""
    first = int(0.1 * RATE)
    turn = resampled(heard[first:first + n], n * SR // RATE)
    return kit.average_lufs(turn, loop=True), kit.true_peak_db(turn)


def main() -> None:
    OUT.mkdir(parents=True, exist_ok=True)
    entries, credits, rows = {}, [], []
    for name, (make, what, sources, bars, tempo) in PIECES.items():
        x = make()
        loop = bars * 4 * 60 / tempo
        assert abs(len(x) / SR - loop) < 0.001, f"{name}: {len(x) / SR:.3f} s is not {bars} bars at {tempo}"
        short = resampled(kit.level(x, loop=True, average=True)[0], round(loop * RATE))
        track = np.concatenate([short, short[:int(SPARE * RATE)]])
        target = OUT / f"{name}.mp3"
        # The encoder turns everything down a little, so what comes out is measured and made up for.
        loud, peak = measured(encode(track, target), len(short))
        gain = min(kit.LOOP_LUFS - loud, kit.PEAK_CEILING_DB - 0.1 - peak)
        loud, peak = measured(encode(track * 10 ** (gain / 20), target), len(short))
        entries[name] = {"file": target.name, "length": round(len(track) / RATE, 6), "loop": round(len(short) / RATE, 6)}
        used = ", ".join(f"`SW_{s}`" for s in sources)
        credits.append(f"| `{target.name}` | {what} | {used} | {bars} bars at {tempo} |")
        rows.append({
            "File": target.relative_to(ROOT).as_posix(), "Kind": "Music (browser prototype)", "Tool": TOOL,
            "Model": "Procedural synthesis, no AI service", "Prompt": what,
            "Settings": f"32 kHz mono MP3 at {BITRATE}, averages -23 LUFS, peaks under -1 dB", "Date": "2026-12-23",
            "Plan": "Free", "GenerationId": "", "Status": "Placeholder",
            "Notes": "Cut from " + " and ".join(f"SW_{s}" for s in sources),
        })
        print(f"{name:9} loop {loop:7.3f} s  {target.stat().st_size / 1024:5.0f} KB  {loud:6.1f} LUFS  "
              f"peak {peak:5.1f} dB")
    lines = [f"  {name}: {{ {', '.join(f'{k}: {v!r}' for k, v in entry.items())} }}," for name, entry in entries.items()]
    (OUT.parent / "music-takes.js").write_text("\n".join([
        "// Written by Tools/prototype/listen/make-music.py: don't edit it. Each music file, its length in seconds,",
        "// and how long one time round is. The file repeats its beginning after that: loop from 0.1 to 0.1 + loop.",
        "export const MUSIC = {", *lines, "};", ""]), encoding="utf-8")
    (OUT / "CREDITS.md").write_text("\n".join([
        "# The browser game's music", "",
        "Cut by [make-music.py](../../listen/make-music.py) from the project's own songs in "
        "[SourceArt/Audio/Music](../../../../SourceArt/Audio/Music), which [Tools/make-music.py](../../../make-music.py) "
        "makes from code. No recordings, no samples, no credit owed.", "",
        "| File | For | Made from | Loop |", "| --- | --- | --- | --- |", *credits, ""]), encoding="utf-8")
    assetlog.write_rows([row for row in assetlog.read_rows() if row.get("Tool") != TOOL] + rows)
    total = sum(path.stat().st_size for path in OUT.glob("*.mp3"))
    print(f"all music {total / 1024:.0f} KB")


if __name__ == "__main__":
    main()
