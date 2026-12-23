#!/usr/bin/env python3
"""Makes the recorded sounds in Tools/prototype/web/sounds/ from free downloads.

    python3 Tools/prototype/listen/make-sounds.py

Every source is CC0 (free for a commercial game and a public repository, no credit owed). Each one's
own page is checked for that before anything is taken from it. Each clip is cut short and set to the
loudness of the tone it can replace, so swapping one for another keeps the level. The script also
writes sounds/CREDITS.md and its own rows of SourceArt/asset-log.csv. Needs ffmpeg.
"""

from __future__ import annotations

import array
import io
import math
import re
import subprocess
import sys
import tempfile
import urllib.request
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT / "Tools"))
import assetlog  # noqa: E402

OUT = ROOT / "Tools" / "prototype" / "web" / "sounds"
RATE = 44100
CC0 = "creativecommons.org/publicdomain/zero/1.0"
FREESOUND = "https://freesound.org/people/{user}/sounds/{id}/"
OGA = "https://opengameart.org/content/{}"

# Freesound: its public preview MP3, because the original file needs an account.
FREE = {
    "knock": ("Fabrizio84", 458007, "Knocking on Door"),
    "wood": ("mobaudio", 384485, "cell phone vibrate wood table_loopable"),
    "buzz": ("Breviceps", 515295, "Phone vibration"),
    "snips": ("Hanbaal", 178669, "scissor snips"),
    "notes": ("Walter_Odington", 18623, "money count"),
    "beep": ("razor2988", 172875, "digital beep"),
    "zip": ("husky70", 157289, "Zipper"),
    "can": ("Garuda1982", 576579, "Fill plastic watering can with water"),
    "room": ("BenDrain", 488045, "Room_Tone_01"),
}
# Packs: page, the zip its page links to, title, author.
PACKS = {
    "interface": ("interface-sounds", "kenney_interfaceSounds.zip", "Interface Sounds", "Kenney"),
    "ui": ("51-ui-sound-effects-buttons-switches-and-clicks", "UI_SFX_Set.zip", "UI SFX Set", "Kenney"),
    "sfx": ("100-cc0-sfx", "100-CC0-SFX_0.zip", "100 CC0 SFX", "rubberduck"),
}

# How loud each tone in web/sound.js is, measured in Chromium with every slider at 100: the loudest
# 50 ms with the deep bass taken off (200 Hz), which is about what a phone speaker plays.
KNOCK, BUZZ, SNIP, CASH, BEEP, SEAL = 0.056, 0.049, 0.0155, 0.015, 0.033, 0.029
TAP, REFUSE, DONE, TALLY, CREAK, SHUT, PAPER = 0.0084, 0.0116, 0.016, 0.010, 0.0155, 0.057, 0.019
ONLY_LISTEN = 0.03

# name, source (a key above, or pack:file), parts as (from, seconds, placed at), loudness, what for, filters
CLIPS = [
    ("knock-1", "knock", [(7.105, 0.42, 0)], KNOCK, "Door knock", ""),
    ("knock-2", "knock", [(4.305, 0.42, 0)], KNOCK, "Door knock", ""),
    ("buzz-wood", "wood", [(0.0, 0.30, 0), (1.015, 0.30, 0.42)], BUZZ, "Phone buzz", ""),
    ("buzz-phone", "buzz", [(0.0, 1.06, 0)], BUZZ, "Phone buzz", ""),
    ("snip-1", "snips", [(1.21, 0.13, 0)], SNIP, "Scissor snip", ""),
    ("snip-2", "snips", [(1.775, 0.17, 0)], SNIP, "Scissor snip", ""),
    ("snip-3", "snips", [(1.995, 0.15, 0)], SNIP, "Scissor snip", ""),
    ("cash-notes", "notes", [(4.12, 0.66, 0)], CASH, "Counting cash", "highpass=f=150"),
    ("beep-digital", "beep", [(0.0, 0.085, 0)], BEEP, "Scale beep", "highpass=f=150"),
    # husky70 slowed it by 31%, so it is played back at its first speed.
    ("zip-pouch", "zip", [(1.75, 0.70, 0)], SEAL, "Bag seal", "asetrate=44100*1.45,aresample=44100,highpass=f=200"),
    ("can-filling", "can", [(3.55, 5.0, 0)], ONLY_LISTEN, "Filling the can (not in the browser game)", ""),
    ("room-fridges", "room", [(2.0, 6.0, 0)], ONLY_LISTEN, "Room tone (not in the browser game)", ""),
    ("tap-click", "interface:click_002.ogg", [(0, 0.2, 0)], TAP, "Button tap", ""),
    ("tap-switch", "ui:click1.wav", [(0, 0.2, 0)], TAP, "Button tap", ""),
    ("refuse-low", "interface:error_005.ogg", [(0, 0.3, 0)], REFUSE, "Not allowed", ""),
    ("refuse-error", "interface:error_006.ogg", [(0, 0.3, 0)], REFUSE, "Not allowed", ""),
    ("done-chime", "interface:confirmation_001.ogg", [(0, 0.5, 0)], DONE, "Step ticked off", ""),
    ("done-bright", "interface:confirmation_002.ogg", [(0, 0.5, 0)], DONE, "Step ticked off", ""),
    ("tally-rise", "interface:maximize_006.ogg", [(0, 0.6, 0)], TALLY, "Money counting up", ""),
    ("tally-pluck", "interface:pluck_001.ogg", [(0, 0.6, 0)], TALLY, "Money counting up", ""),
    ("creak-long", "sfx:door_01.ogg", [(0.55, 1.0, 0)], CREAK, "Door creak", ""),
    ("creak-short", "sfx:door_02.ogg", [(0.25, 0.8, 0)], CREAK, "Door creak", ""),
    ("shut-thud", "sfx:door_close_04.ogg", [(0, 0.5, 0)], SHUT, "Door closing", ""),
    ("shut-latch", "sfx:door_close_02.ogg", [(0, 0.6, 0)], SHUT, "Door closing", ""),
    ("paper-1", "sfx:paper_01.ogg", [(0, 0.6, 0)], PAPER, "Paper", ""),
    ("paper-2", "sfx:paper_02.ogg", [(0, 0.6, 0)], PAPER, "Paper", ""),
]


def get(url: str) -> bytes:
    request = urllib.request.Request(url, headers={"User-Agent": "make-sounds"})
    with urllib.request.urlopen(request, timeout=90) as answer:
        return answer.read()


def checked_page(url: str) -> str:
    page = get(url).decode("utf-8", "replace")
    licenses = set(re.findall(r"creativecommons\.org/(?:publicdomain|licenses)/[a-z-]+/[0-9.]+", page))
    if licenses != {CC0}:
        sys.exit(f"{url} no longer says CC0 and nothing else: {sorted(licenses)}. Nothing was made.")
    return page


def fetch(folder: Path) -> dict[str, tuple[Path | zipfile.ZipFile, str, str, str]]:
    """Each source as (file or zip, page, title, author)."""
    got = {}
    for key, (user, number, title) in FREE.items():
        url = FREESOUND.format(user=user, id=number)
        preview = re.search(rf"https://cdn\.freesound\.org/previews/\d+/{number}_\d+-hq\.mp3", checked_page(url))
        if not preview:
            sys.exit(f"{url} shows no preview file. Nothing was made.")
        path = folder / f"{key}.mp3"
        path.write_bytes(get(preview.group(0)))
        got[key] = (path, url, title, user)
    for key, (slug, file, title, author) in PACKS.items():
        url = OGA.format(slug)
        link = re.search(rf"https://opengameart\.org/sites/default/files/{re.escape(file)}", checked_page(url))
        if not link:
            sys.exit(f"{url} no longer links {file}. Nothing was made.")
        got[key] = (zipfile.ZipFile(io.BytesIO(get(link.group(0)))), url, title, author)
    return got


def decode(path: Path, filters: str) -> array.array:
    chain = ",".join(filter(None, [f"aresample={RATE}", filters]))
    raw = subprocess.run(["ffmpeg", "-v", "error", "-i", str(path), "-ac", "1", "-af", chain, "-f", "f32le", "-"],
                         capture_output=True, check=True).stdout
    return array.array("f", raw)


def cut(path: Path, parts: list, filters: str) -> list[float]:
    # Cut first, then filter, so the times above are times in the downloaded file.
    plain = decode(path, "")
    out: list[float] = []
    for start, seconds, at in parts:
        piece = list(plain[int(start * RATE):int((start + seconds) * RATE)])
        fade_in, fade_out = min(len(piece), RATE // 300), min(len(piece), RATE // 25)
        for i in range(fade_in):
            piece[i] *= i / fade_in
        for i in range(fade_out):
            piece[-1 - i] *= i / fade_out
        first = int(at * RATE)
        out += [0.0] * (first + len(piece) - len(out))
        for i, value in enumerate(piece):
            out[first + i] += value
    if not filters:
        return out
    raw = subprocess.run(["ffmpeg", "-v", "error", "-f", "f32le", "-ar", str(RATE), "-ac", "1", "-i", "-",
                          "-af", filters, "-f", "f32le", "-"],
                         input=array.array("f", out).tobytes(), capture_output=True, check=True).stdout
    return list(array.array("f", raw))


def loudest(samples: list[float]) -> float:
    """The RMS of the loudest 50 ms above 200 Hz, the same measure used on the tones."""
    turn = 2 * math.pi * 200 / RATE
    alpha, cos = math.sin(turn) / math.sqrt(2), math.cos(turn)
    b0, a1, a2 = (1 + cos) / 2 / (1 + alpha), -2 * cos / (1 + alpha), (1 - alpha) / (1 + alpha)
    heard, x1, x2, y1, y2 = [], 0.0, 0.0, 0.0, 0.0
    for x in samples:
        y = b0 * (x - 2 * x1 + x2) - a1 * y1 - a2 * y2
        x2, x1, y2, y1 = x1, x, y1, y
        heard.append(y)
    samples = heard
    window, best, total = RATE // 20, 0.0, 0.0
    for i, value in enumerate(samples):
        total += value * value
        if i >= window:
            total -= samples[i - window] ** 2
        best = max(best, total / window)
    return math.sqrt(best)


def main() -> None:
    OUT.mkdir(parents=True, exist_ok=True)
    credits, rows = [], []
    with tempfile.TemporaryDirectory() as temp:
        folder = Path(temp)
        sources = fetch(folder)
        for name, source, parts, level, what, filters in CLIPS:
            key, _, member = source.partition(":")
            held, page, title, author = sources[key]
            if member:
                inside = next(n for n in held.namelist() if n.rsplit("/", 1)[-1] == member)
                held_file = folder / f"{name}{Path(member).suffix}"
                held_file.write_bytes(held.read(inside))
                title = f"{title}: {member}"
            else:
                held_file = held
            samples = cut(held_file, parts, filters)
            # A few milliseconds makes an MP3 too short for some players to read, so it gets silence after.
            samples += [0.0] * (RATE // 5 - len(samples))
            peak = max(abs(v) for v in samples)
            gain = min(level / loudest(samples), 0.98 / peak)
            data = array.array("f", (v * gain for v in samples)).tobytes()
            target = OUT / f"{name}.mp3"
            subprocess.run(["ffmpeg", "-v", "error", "-y", "-f", "f32le", "-ar", str(RATE), "-ac", "1", "-i", "-",
                            "-b:a", "96k", "-map_metadata", "-1", str(target)], input=data, check=True)
            short = " (quieter than asked: it would clip)" if gain < level / loudest(samples) * 0.99 else ""
            print(f"{target.name}: {len(samples) / RATE:.2f} s, {target.stat().st_size // 1024} KB{short}")
            credits.append(f"| `{target.name}` | {what} | [{title}]({page}) | {author} | CC0 1.0 |")
            rows.append({
                "File": target.relative_to(ROOT).as_posix(), "Kind": "Sound (browser prototype)", "Tool": "Downloaded",
                "Model": f"{title}, by {author}", "Prompt": "Not generated: a sound somebody recorded and gives away",
                "Settings": f"CC0 1.0; from {page}; cut by Tools/prototype/listen/make-sounds.py",
                "Date": "2026-12-23", "Plan": "Free", "GenerationId": "", "Status": "Placeholder", "Notes": what,
            })
    (OUT / "CREDITS.md").write_text("\n".join([
        "# Recorded sounds",
        "",
        "Made by [make-sounds.py](../../listen/make-sounds.py). Every source's own page said CC0 1.0 (public domain) "
        "on 23 December 2026, so all may be used in a commercial game and sit in this public repository, with no "
        "credit owed. Freesound files are the site's public preview MP3s, because the originals need an account.",
        "",
        "| File | For | Source | By | License |",
        "| --- | --- | --- | --- | --- |",
        *credits, "",
    ]), encoding="utf-8")
    mine = {row["File"] for row in rows}
    assetlog.write_rows([row for row in assetlog.read_rows() if row["File"] not in mine] + rows)


if __name__ == "__main__":
    main()
