#!/usr/bin/env python3
"""Makes the browser game's sounds, Tools/prototype/web/sounds/, from the files in SourceArt/.

    python3 Tools/prototype/listen/make-sounds.py            all of them
    python3 Tools/prototype/listen/make-sounds.py Seal Tap   only these, to try something

It downloads nothing. The recordings are in SourceArt/Audio/Recorded/ (every one is CC0: free for a
commercial game and a public repository, no credit owed) and the designed sounds are the project's own,
made by the other scripts in Tools/. Needs numpy, ffmpeg and "git lfs pull".

One file holds every take of one sound, end to end, each starting on an even step of time. The page
plays one take at a time and never the same one twice running. The loudness rule is the project's own
(docs/audio/README.md): the loudest moment of a take sits at -20 LUFS, a loop averages -23, and nothing
peaks above -1 dB. How loud a sound is in the game is `loud` in web/sound-picks.js, never here.

It also writes web/sound-takes.js (where each take starts), web/sounds/CREDITS.md and its own rows of
SourceArt/asset-log.csv.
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

SOURCE = ROOT / "SourceArt"
RECORDED = SOURCE / "Audio" / "Recorded"
OUT = ROOT / "Tools" / "prototype" / "web" / "sounds"
SR = kit.SR
LEAD = 0.02   # silence before each take, so a fade never eats its first moment
REST = 0.10   # silence after the longest take, more than an MP3 can slide
LOOP_SPARE = 0.25  # how much of a loop's beginning is repeated after its end

FREESOUND = "https://freesound.org/people/{}/sounds/{}/"
BIG = "https://bigsoundbank.com/{}.html"
OGA = "https://opengameart.org/content/{}"

# Where every recording came from. Each page said CC0 1.0 on 23 December 2026.
RECORDINGS = {
    "knock-1": ("Knocking on Door", "Fabrizio84", FREESOUND.format("Fabrizio84", 458007)),
    "knock-2": ("Knocking on Door", "Fabrizio84", FREESOUND.format("Fabrizio84", 458007)),
    "buzz-wood": ("cell phone vibrate wood table_loopable", "mobaudio", FREESOUND.format("mobaudio", 384485)),
    "zip-pouch": ("Zipper", "husky70", FREESOUND.format("husky70", 157289)),
    "tap-click": ("Interface Sounds: click_002", "Kenney", OGA.format("interface-sounds")),
    "refuse-low": ("Interface Sounds: error_005", "Kenney", OGA.format("interface-sounds")),
    "done-chime": ("Interface Sounds: confirmation_001", "Kenney", OGA.format("interface-sounds")),
    "creak-short": ("100 CC0 SFX: door_02", "rubberduck", OGA.format("100-cc0-sfx")),
    "creak-long": ("100 CC0 SFX: door_01", "rubberduck", OGA.format("100-cc0-sfx")),
    "shut-thud": ("100 CC0 SFX: door_close_04", "rubberduck", OGA.format("100-cc0-sfx")),
    "shut-latch": ("100 CC0 SFX: door_close_02", "rubberduck", OGA.format("100-cc0-sfx")),
    "paper-1": ("100 CC0 SFX: paper_01", "rubberduck", OGA.format("100-cc0-sfx")),
    "paper-2": ("100 CC0 SFX: paper_02", "rubberduck", OGA.format("100-cc0-sfx")),
    "cash-count": ("Manual banknote counting", "sounds-mp3", FREESOUND.format("sounds-mp3", 538771)),
    "chain": ("Medium chain 1", "DenisChardonnet", BIG.format("medium-chain-1-s0360")),
    "jar-open": ("Glass jar", "RSSC", FREESOUND.format("RSSC", 838144)),
    "lock": ("Interior door lock", "BigSoundBank", BIG.format("interior-door-lock-s0037")),
    "marker": ("Marker, indelible marker", "BigSoundBank", BIG.format("marker-indelible-marker-s0220")),
    "paper": ("Paper", "BigSoundBank", BIG.format("paper-s0785")),
    "pot-down": ("Pot", "wobesound", FREESOUND.format("wobesound", 488396)),
    "pour-1": ("Watering plant", "om.satalkar", FREESOUND.format("om.satalkar", 739415)),
    "pour-2": ("Watering plant", "om.satalkar", FREESOUND.format("om.satalkar", 739415)),
    "soil-bag": ("Trowel in potting soil", "dhallcomposer", FREESOUND.format("dhallcomposer", 696531)),
    "steps-wood": ("Man footsteps on the wooden floor", "DavidGreck", BIG.format("man-footsteps-on-the-wooden-floor-s0165")),
    "switch": ("Switch, desk lamp", "BigSoundBank", BIG.format("switch-desk-lamp-s0036")),
    "text-ping": ("Message 1", "BigSoundBank", BIG.format("message-1-s1111")),
    "yawn": ("Male yawn", "aldenroth2", FREESOUND.format("aldenroth2", 272030)),
    "lamp-hum": ("Neon or transformer 1", "BigSoundBank", BIG.format("neon-or-transformer-1-s2118")),
    "fridge": ("Old Maytag fridge", "HECKFRICKER", FREESOUND.format("HECKFRICKER", 753296)),
    "neighbors-wall": ("Walla, group, averages, discussions", "BigSoundBank", BIG.format("walla-group-averages-discussions-s0684")),
    "night-room": ("Apartment, closed window", "BigSoundBank", BIG.format("apartment-closed-window-s2387")),
    "siren-far": ("Distant siren, Toronto rooftops", "TRP", FREESOUND.format("TRP", 568814)),
    "steps-hallway": ("Step, wooden staircase 1", "BigSoundBank", BIG.format("step-wooden-staircase-1-s3212")),
    "zipbag-rustle": ("Ziploc bag", "buzzatsea", FREESOUND.format("buzzatsea", 431220)),
    "zipbag-seal": ("Ziploc", "bcimmet", FREESOUND.format("bcimmet", 215546)),
}


# ---- Reading and shaping

_held: dict[str, np.ndarray] = {}


def raw(name: str) -> np.ndarray:
    """A whole source file, mono. "chain" is a recording, "Growing/SW_Snip_01" is one of ours."""
    if name not in _held:
        path = next(RECORDED.glob(f"{name}.*")) if name in RECORDINGS else SOURCE / f"{name}.wav"
        if path.stat().st_size < 1000:
            sys.exit(f"{path.relative_to(ROOT)} is a Git LFS placeholder. Run: git lfs pull")
        data = subprocess.run(["ffmpeg", "-v", "error", "-i", str(path), "-ac", "1", "-ar", str(SR), "-f", "f32le", "-"],
                              capture_output=True, check=True).stdout
        _held[name] = np.frombuffer(data, "<f4").astype(float)
    return _held[name]


def clip(name: str, start: float = 0.0, end: float | None = None, *, speed: float = 1.0, low: float = 90,
         high: float | None = None, bright: float = 0.0, out: float = 0.03) -> np.ndarray:
    """A piece of a source: cut, played faster or slower, filtered, its ends faded.

    low and high cut what is under and over them, in Hz. bright lifts everything over 700 Hz by that
    many dB, for sounds that live too low for a phone's speaker.
    """
    whole = raw(name)
    x = whole[int(start * SR):int(end * SR) if end else None].copy()
    if speed != 1.0:
        at = np.arange(0, len(x) - 1, speed)
        x = np.interp(at, np.arange(len(x)), x)
    wide = np.concatenate([x, np.zeros(SR // 10)])
    wide = kit.filtered(wide, kit.band(low, high))
    if bright:
        lift = 10 ** (bright / 20) - 1
        wide = wide + lift * kit.filtered(wide, kit.band(700, None))
    return kit.fade(wide[:len(x)], 0.0015, min(out, len(x) / SR / 2))


def mix(*layers: tuple[np.ndarray, float, float]) -> np.ndarray:
    """Puts sounds on top of each other: (sound, seconds in, how strong). Each is made even first."""
    long = max(int(at * SR) + len(x) for x, at, _ in layers)
    out = np.zeros(long)
    for x, at, strong in layers:
        first = int(at * SR)
        out[first:first + len(x)] += x / (np.max(np.abs(x)) + 1e-9) * strong
    return out


def drive(x: np.ndarray, amount: float) -> np.ndarray:
    """Adds overtones to a low sound, so that a small speaker lets you hear it too."""
    return np.tanh(x / np.max(np.abs(x)) * amount)


def held(x: np.ndarray) -> np.ndarray:
    """Brings a take up to the loudness rule. A sharp click would hit the ceiling first, so its peaks are
    held down for a few thousandths of a second, by 8 dB at the most."""
    short = kit.trim_silence(x, -60, 0.004)
    want = 10 ** ((kit.TARGET_LUFS - kit.max_momentary_lufs(short)) / 20)
    ceiling = 10 ** ((kit.PEAK_CEILING_DB - 0.6) / 20)
    y = short * min(want, 10 ** (8 / 20) * ceiling / np.max(np.abs(short)))
    reach = SR // 400
    near = np.lib.stride_tricks.sliding_window_view(np.pad(np.abs(y), reach), 2 * reach + 1).max(axis=1)
    turn = np.minimum(1, ceiling / np.maximum(near, 1e-9))
    soft = np.hanning(reach + 2)[1:-1]
    return y * np.convolve(np.pad(turn, reach, mode="edge"), soft / soft.sum(), mode="same")[reach:-reach]


def note(pitch: float, long: float, soft: float = 0.004, overtones=(1.0, 0.25, 0.08)) -> np.ndarray:
    """One struck note, like a small wooden bar."""
    t = kit.time_axis(long)
    x = sum(level * np.sin(2 * math.pi * pitch * (1, 3.93, 9.2)[i] * t) * np.exp(-t * (1 + 2.2 * i) * 5 / long)
            for i, level in enumerate(overtones))
    return kit.fade(x, soft, long / 4)


def hits(name: str, count: int, long: float, apart: float) -> list[float]:
    """Where the hardest separate hits in a recording begin, in seconds."""
    x = np.abs(kit.filtered(raw(name), kit.band(1500, None)))
    step = SR // 500
    level = x[:len(x) // step * step].reshape(-1, step).max(axis=1)
    found: list[int] = []
    for i in np.argsort(level)[::-1]:
        if all(abs(i - j) * step > apart * SR for j in found) and i * step + long * SR < len(x):
            found.append(int(i))
        if len(found) == count:
            break
    return sorted(max(0.0, i * step / SR - 0.004) for i in found)


def loop(x: np.ndarray, blend: float) -> np.ndarray:
    """Folds a sound's end over its beginning, so it runs on without a seam."""
    n = int(blend * SR)
    fade_in = np.sin(np.linspace(0, math.pi / 2, n))
    body = x[:-n].copy()
    body[:n] = body[:n] * fade_in + x[-n:] * fade_in[::-1]
    return body


# ---- The sounds. Each entry makes the list of its takes.

AMBIENCE, SPOT = "Audio/Ambience/SW_Amb_", "Audio/Spots/SW_Spot_"
STUDIO, GROW, SCALE, CASH = "Environment/Studio/SW_", "Growing/SW_", "Products/SW_", "Economy/SW_"


def buzz(first: int, speed: float) -> np.ndarray:
    pulses = [(0.0, 0.30), (0.415, 0.715)]
    one, two = pulses[first], pulses[1 - first]
    sound = lambda p: clip("buzz-wood", *p, speed=speed, low=140, bright=9)  # noqa: E731
    return mix((sound(one), 0, 1), (sound(two), 0.42, 0.95))


def two_steps(first: float, second: float) -> np.ndarray:
    step = lambda at: clip("steps-wood", at, at + 0.24, low=130, bright=8)  # noqa: E731
    return mix((step(first), 0, 1), (step(second), 0.29, 0.8))


def counted(steps: tuple[float, ...], speed: float) -> np.ndarray:
    """The jar's sum climbing: the four rising blips the director chose to keep, with some wood in them."""
    return mix(*((note(880 * 2 ** (n / 12) * speed, 0.11, 0.002, (1, 0.12, 0.03)), i * 0.09, 0.8 + 0.07 * i) for i, n in enumerate(steps)))


def leaves(first: float, notes: tuple[float, ...]) -> np.ndarray:
    """The plant grew: leaves brushing upward and three warm notes under them."""
    brush = clip(GROW + "LeafWipe_01", first, first + 0.5, low=900, out=0.2)
    return mix((brush, 0, 0.42), *((note(p, 0.75, 0.012, (1, 0.10, 0.02)), i * 0.13, 0.5 + 0.1 * i) for i, p in enumerate(notes)))


SOUNDS: dict[str, tuple[str, object]] = {
    # What wants an answer
    "Knock": ("One knock on the door. The page plays it in each visitor's rhythm", lambda: [
        clip("knock-1", 0, 0.26, bright=3), clip("knock-2", 0, 0.34, bright=3),
        clip("knock-1", 0, 0.26, speed=0.93, bright=4), clip("knock-2", 0, 0.34, speed=1.06, bright=2)]),
    "PhoneBuzz": ("The phone on the table", lambda: [buzz(0, 1), buzz(1, 0.98), buzz(0, 1.03), buzz(1, 1.015)]),
    "TextPing": ("A text while the phone is in your hand", lambda: [clip("text-ping", 0, 1.3, out=0.3)]),
    # The hands
    "Soil": ("Filling the pot", lambda: [
        mix((clip("soil-bag", 0.05, 0.75, bright=5), 0, 1), (clip("soil-bag", 0.95, 1.75, bright=5), 0.6, 0.9)),
        mix((clip("soil-bag", 0.95, 1.75, bright=5), 0, 1), (clip("soil-bag", 0.05, 0.75, bright=5), 0.68, 0.85))]),
    "Pat": ("Patting the seed in", lambda: [clip(GROW + "SeedPat_01"), clip(GROW + "SeedPat_02")]),
    "Pouring": ("Water into soil, for as long as you pour", lambda: loop(np.concatenate([
        loop(clip("pour-1", 0.05, 2.9, low=180), 0.1)[:int(2.5 * SR)], clip("pour-2", 0.05, 2.3, low=180)]), 0.35)),
    "PotDrips": ("Water dripping under the pot", lambda: [clip(GROW + "OverflowDrip", 0, 1.3), clip(GROW + "OverflowDrip", 0.5, 1.9)]),
    "Sprout": ("The seedling breaks the soil", lambda: [
        mix((clip(GROW + "SproutCrack"), 0, 1), (note(587, 0.5, 0.01, (1, 0.1, 0.02)), 0.09, 0.4), (note(880, 0.6, 0.01, (1, 0.1, 0.02)), 0.2, 0.42))]),
    "Grow": ("The plant is taller, or in a new stage", lambda: [
        leaves(0.0, (523.25, 659.26, 783.99)), leaves(0.3, (587.33, 739.99, 880.0)), leaves(0.15, (523.25, 698.46, 880.0))]),
    "ChainTick": ("The lamp's chain, one notch", lambda: [
        clip("chain", at, at + 0.07, low=400, high=7000, out=0.04) for at in hits("chain", 4, 0.08, 0.05)]),
    "PickUp": ("Something soft in your hand", lambda: [
        clip("zipbag-rustle", 0.0, 0.16, high=2600), clip("zipbag-rustle", 0.17, 0.36, high=2400),
        clip("paper", 0.05, 0.22, high=2200), clip("paper", 0.3, 0.48, high=2500)]),
    "GrabSoil": ("Lifting the soil bag", lambda: [clip(GROW + "SoilBagSlump", bright=6), clip(GROW + "SoilBagSlump", speed=1.08, bright=6)]),
    "GrabSeeds": ("The seed packet", lambda: [clip(GROW + "SeedPacketRattle"), clip(GROW + "SeedPacketRattle", speed=0.95)]),
    "GrabCan": ("The watering can, with some water in it", lambda: [
        mix((clip("pot-down", 0.0, 0.2, speed=1.3), 0, 0.7), (clip(GROW + "PourWater_Stop", 0.0, 0.55, low=250), 0.06, 0.5)),
        mix((clip("pot-down", 0.0, 0.2, speed=1.22), 0, 0.7), (clip(GROW + "PourWater_Stop", 0.3, 0.9, low=250), 0.05, 0.5))]),
    "GrabJar": ("The stash jar", lambda: [clip("jar-open", 0, 0.45), clip("jar-open", 0, 0.45, speed=0.96)]),
    "GrabBag": ("A bag of the product", lambda: [
        clip("zipbag-rustle", 0.0, 0.40), clip("zipbag-rustle", 0.0, 0.40, speed=0.92),
        clip("zipbag-rustle", 0.12, 0.42, speed=1.07), clip("zipbag-rustle", 0.08, 0.40, speed=0.98)]),
    "PutDown": ("Setting something down", lambda: [
        clip("pot-down", 0, 0.26, speed=s, bright=2) for s in (1.0, 0.92, 1.08)] + [clip("pot-down", 0, 0.26, speed=0.85, bright=4)]),
    "Paper": ("Paper", lambda: [clip("paper-1", 0, 0.42), clip("paper-2", 0, 0.53), clip("paper", 0.0, 0.6), clip("paper", 0.0, 0.6, speed=1.08)]),
    "Buds": ("A bud on the scale", lambda: [clip(SCALE + f"Scale_Tap_0{n}") for n in (1, 2, 3)] + [clip(SCALE + "Scale_Tap_02", speed=0.93)]),
    # The director kept the made-up beep over the recorded one. A real scale beeps the same every time,
    # so its takes differ only in the plate under the bud.
    "ScaleBeep": ("The scale has settled", lambda: [
        mix((clip(SCALE + "Scale_Beep"), 0, 1), (clip(SCALE + f"Scale_Tap_0{n}", speed=s, high=4000), 0, 0.16)) for n, s in ((1, 1), (2, 1), (3, 1), (1, 0.9))]),
    "ScaleOpen": ("Sitting down at the scale", lambda: [clip(SCALE + "Scale_WeightDown"), clip(SCALE + "Scale_WeightDown", speed=0.94)]),
    "Seal": ("Sealing a bag", lambda: [
        mix((clip("zip-pouch", 0.04, 0.47, speed=s), 0, 1), (clip("zipbag-seal", a, b, low=500), at, 0.45))
        for s, a, b, at in ((1.0, 1.70, 1.96, 0.24), (0.95, 1.20, 1.45, 0.2), (1.05, 0.77, 0.95, 0.27), (0.98, 1.40, 1.64, 0.22))]),
    # The scissors too: the director chose the made-up snip over the recorded ones.
    "Snip": ("One leaf off", lambda: [clip(GROW + f"Snip_0{n}") for n in (1, 2, 3, 4)]),
    "Nick": ("The blade nicks the bud", lambda: [
        clip(GROW + "Stem_Snap_01"), clip(GROW + "Stem_Snap_02"), clip(GROW + "Stem_Snap_01", speed=0.9), clip(GROW + "Stem_Snap_02", speed=1.1)]),
    "Harvest": ("Taking the plant down", lambda: [
        mix((clip(GROW + "Stem_Snap_02", speed=0.85), 0, 1), (clip(GROW + "LeafWipe_02", 0, 0.85, low=600), 0.07, 0.55)),
        mix((clip(GROW + "Stem_Snap_01", speed=0.85), 0, 1), (clip(GROW + "LeafWipe_01", 0, 0.85, low=600), 0.07, 0.55))]),
    "Marker": ("Writing the name on the label", lambda: [clip("marker", 0, 1.22, low=300), clip("marker", 0.35, 1.76, low=300)]),
    # The doors
    "Creak": ("The closet door", lambda: [
        clip("creak-short", 0, 0.79), clip("creak-long", 0.05, 0.9, speed=1.08), clip("creak-short", 0, 0.79, speed=0.94), clip("creak-long", 0.1, 0.95, speed=0.97)]),
    "DoorOpen": ("The lock and the front door", lambda: [
        mix((clip("lock", 0, 0.6), 0, 0.8), (clip(creak, 0.02, 0.75, speed=s), 0.3, 0.75))
        for creak, s in (("creak-long", 1.0), ("creak-short", 0.9), ("creak-long", 0.93), ("creak-short", 1.0))]),
    "DoorClose": ("The front door shuts", lambda: [
        clip("shut-thud", 0.03, 0.4, bright=4), clip("shut-latch", 0.02, 0.52, bright=1),
        clip("shut-thud", 0.03, 0.4, speed=0.93, bright=4), clip("shut-latch", 0.02, 0.52, speed=1.05, bright=1)]),
    "Chain": ("The chain on the front door", lambda: [clip("chain", 0, 0.64, high=9000), clip(STUDIO + "DoorChain_Clank")]),
    "Step": ("Walking to another part of the room", lambda: [two_steps(0.0, 0.73), two_steps(0.73, 1.35), two_steps(1.35, 1.96), two_steps(1.96, 2.57)]),
    # Money
    "Cash": ("Counting notes", lambda: [clip("cash-count", a, a + 0.62) for a in (0.47, 1.10, 1.66, 2.32)]),
    "Tally": ("The jar's sum climbing", lambda: [counted((0, 2, 4, 7), 1), counted((0, 2, 5, 7), 1), counted((0, 4, 5, 7), 1), counted((0, 2, 4, 9), 1)]),
    "Offer": ("A caller holds out less than you asked", lambda: [
        mix((clip("cash-count", 3.70, 3.95), 0, 0.8), (clip(CASH + "CashNote_01"), 0.14, 0.6)),
        mix((clip(CASH + "CashNote_02"), 0, 0.7), (clip("cash-count", 0.05, 0.39), 0.12, 0.7))]),
    "RentPaid": ("The week's rent goes under the door", lambda: [mix(
        (clip("cash-count", 0.47, 2.0), 0, 0.55), (clip(CASH + "CashBrick_Set_01", bright=3), 1.5, 1.0), (clip(STUDIO + "PaperUnderDoor_01"), 1.85, 0.5),
        (clip("shut-thud", 0.03, 0.4, speed=0.9), 2.6, 0.6),
        (note(196.0, 1.8, 0.02, (1, 0.2, 0.03)), 2.62, 0.30), (note(293.66, 1.8, 0.02, (1, 0.2, 0.03)), 2.66, 0.26), (note(392.0, 1.8, 0.02, (1, 0.2, 0.03)), 2.7, 0.22))]),
    "Evicted": ("Out. The lock turns behind you", lambda: [mix(
        (clip("steps-wood", 0.0, 1.55, low=110, bright=8), 0, 0.45), (clip("shut-thud", 0.03, 0.45, speed=0.72, bright=9), 1.7, 1.0),
        (clip("lock", 0, 0.7, speed=0.9), 2.35, 0.65),
        (note(146.83, 3.2, 0.03, (1, 0.35, 0.05)), 1.72, 0.34), (note(174.61, 3.2, 0.03, (1, 0.35, 0.05)), 1.74, 0.28))]),
    # The day
    "Start": ("You come in and lock the door behind you", lambda: [mix(
        (clip("shut-latch", 0.02, 0.52), 0, 0.9), (clip("lock", 0, 0.7), 0.55, 0.6))]),
    "LightsOut": ("The light goes off and you lie down", lambda: [mix(
        (clip("switch", 0.0, 0.32), 0, 1), (clip(STUDIO + "Mattress_Shift", bright=3), 0.4, 0.5))]),
    "DayEnd": ("The day's page", lambda: [clip(STUDIO + "Notebook_Page_01"), clip(STUDIO + "Notebook_Page_02")]),
    "Wake": ("Morning: the blinds and the light", lambda: [mix(
        (clip(STUDIO + "Blinds_Open", 0, 1.1), 0, 0.55), (clip("switch", 0.0, 0.32), 0.85, 0.9))]),
    "Yawn": ("You're tired", lambda: [clip("yawn", 0, 1.5, low=130, bright=3, out=0.3), clip("yawn", 0, 1.5, speed=0.94, low=130, bright=3, out=0.3)]),
    # The page itself
    "Tap": ("A button", lambda: [clip("tap-click", 0, 0.09, speed=s) for s in (1.0, 0.95, 1.05, 0.9)]),
    "Refuse": ("Not now", lambda: [
        kit.filtered(drive(clip("refuse-low", 0.02, 0.2, speed=s, low=70), 9), kit.band(230, 2500)) for s in (1.0, 0.94, 1.06, 0.97)]),
    "StepDone": ("A step ticked off", lambda: [clip("done-chime", 0, 0.28, speed=s) for s in (1.0, 1.06, 0.95, 1.12)]),
    # What runs on, by the place you stand in. All a little brighter than recorded, for a phone's speaker.
    "LampHum": ("The closet: the grow lamp", lambda: loop(clip("lamp-hum", 0, None, low=100, bright=3), 0.5)),
    "Fridge": ("The table: the old fridge beside it", lambda: loop(clip("fridge", 2, 15, low=90, bright=6), 1.5)),
    "Hall": ("The door: the tube lights in the hall", lambda: loop(clip(AMBIENCE + "Hallway_Loop", 0, 13.5, low=110, bright=4), 1.5)),
    "Neighbors": ("The door, in the evening: voices through the wall", lambda: loop(clip("neighbors-wall", 6, 23, low=110, bright=2), 2.0)),
    "StreetDay": ("The bed: the street by day, through the window", lambda: loop(clip(AMBIENCE + "StreetDay_Loop", 4, 20, low=100, bright=5), 2.0)),
    "StreetNight": ("The bed: the street at night, through the window", lambda: loop(clip("night-room", 6, 21, low=100, bright=5), 2.0)),
    # What comes and goes by itself
    "Leaves": ("The plant, when you stand still beside it", lambda: [
        clip(GROW + "LeafWipe_01", 0.0, 0.8, low=700, out=0.3), clip(GROW + "LeafWipe_02", 0.0, 0.8, low=700, out=0.3),
        clip(GROW + "LeafWipe_01", 0.1, 0.8, speed=0.9, low=700, out=0.3), clip(GROW + "LeafWipe_02", 0.1, 0.85, speed=1.1, low=700, out=0.3)]),
    "HallSteps": ("Somebody on the stairs", lambda: [
        clip("steps-hallway", 0.7, 3.0, low=110, bright=3, out=0.3), clip("steps-hallway", 3.2, 5.9, low=110, bright=3, out=0.3)]),
    "DoorDownHall": ("A door down the hall", lambda: [drive(clip(SPOT + f"DoorDownHall_0{n}", bright=3), 3) for n in (1, 2)]),
    "StepsOverhead": ("The upstairs neighbor", lambda: [drive(clip(SPOT + f"StepsOverhead_0{n}", 0, 3.0, bright=8, out=0.4), 5) for n in (1, 2)]),
    "Pipes": ("Somebody ran a bath", lambda: [clip(SPOT + f"Pipes_0{n}", 0, 2.6, bright=3, out=0.4) for n in (1, 2)]),
    "HouseCreak": ("An old building cooling down", lambda: [clip(SPOT + f"Creak_0{n}", bright=3) for n in (1, 2, 3)]),
    "CarPass": ("A car on the street at night", lambda: [kit.fade(clip("night-room", 35.5, 44.8, low=90, bright=5), 1.2, 1.5)]),
    "SirenFar": ("Somebody else's night", lambda: [kit.fade(clip("siren-far", 1.0, 9.5, low=200), 1.5, 2.0)]),
}
LOOPS = {"Pouring", "LampHum", "Fridge", "Hall", "Neighbors", "StreetDay", "StreetNight"}
FAR = ("-ar", "24000", "-b:a", "24k")  # dull and quiet, so it can be small
QUALITY = {"Pouring": ("-b:a", "48k")} | {name: FAR for name in (
    "LampHum", "Fridge", "Hall", "Neighbors", "StreetDay", "StreetNight", "HallSteps", "DoorDownHall", "StepsOverhead", "Pipes", "HouseCreak", "CarPass", "SirenFar")}


# ---- Writing them down

def file_of(name: str) -> str:
    return "".join(f"-{c.lower()}" if c.isupper() else c for c in name).lstrip("-") + ".mp3"


def sources_of(name: str) -> list[str]:
    """Which recordings a sound is made of, seen by making it with a clean slate."""
    kept = dict(_held)
    _held.clear()
    SOUNDS[name][1]()
    used = list(_held)
    _held.update(kept)
    return used


def write(name: str) -> tuple[dict, str]:
    made = SOUNDS[name][1]()
    target = OUT / file_of(name)
    if name in LOOPS:
        x, loud, peak, _ = kit.level(made, loop=True, average=True)
        entry = {"takes": 1, "every": 0, "loop": round(len(x) / SR, 4)}
        spare = int(LOOP_SPARE * SR)
        track = np.concatenate([x, x[:spare]])
        said = f"{loud:.1f} LUFS on average, peak {peak:.1f}"
    else:
        takes, notes = [], []
        for x in made:
            y, loud, peak, limited = kit.level(held(x))
            heard = kit.max_momentary_lufs(kit.filtered(np.concatenate([y, np.zeros(SR // 2)]), kit.band(300, None, 4)))
            takes.append(y)
            notes.append(f"{loud:.0f}/{heard:.0f}{'*' if limited else ''}")
        every = math.ceil((max(len(t) for t in takes) / SR + LEAD + REST) * 10) / 10
        track = np.zeros(int(every * SR) * len(takes))
        for i, take in enumerate(takes):
            first = int((i * every + LEAD) * SR)
            track[first:first + len(take)] = take
        entry = {"takes": len(takes), "every": every}
        said = " ".join(notes)
    command = ["ffmpeg", "-v", "error", "-y", "-f", "f32le", "-ar", str(SR), "-ac", "1", "-i", "-",
               *QUALITY.get(name, ("-q:a", "6")), "-map_metadata", "-1", str(target)]
    subprocess.run(command, input=track.astype("<f4").tobytes(), check=True)
    print(f"{name:10} {len(track) / SR:5.2f} s {target.stat().st_size / 1024:5.1f} KB  {said}")
    return entry, target.name


def main() -> None:
    OUT.mkdir(parents=True, exist_ok=True)
    only = sys.argv[1:]
    if only:
        for name in only:
            write(name)
        print("Only tried: sound-takes.js, CREDITS.md and the asset log are as they were.")
        return
    print("Loudest moment of each take, in LUFS: whole / what a phone's speaker plays (* held back by its peak)")
    entries, credits, rows = {}, [], []
    for name, (what, _) in SOUNDS.items():
        entry, file = write(name)
        entries[name] = {"file": file, **entry}
        used = sources_of(name)
        parts = [f"[{RECORDINGS[u][0]}]({RECORDINGS[u][2]}) by {RECORDINGS[u][1]}" if u in RECORDINGS else f"our own `{u}`" for u in used]
        parts = list(dict.fromkeys(parts)) or ["our own notes"]
        credits.append(f"| `{file}` | {what} | {'; '.join(parts)} |")
        recorded = [f"{RECORDINGS[u][0]}, by {RECORDINGS[u][1]} ({RECORDINGS[u][2]})" for u in used if u in RECORDINGS]
        rows.append({
            "File": (OUT / file).relative_to(ROOT).as_posix(), "Kind": "Sound (browser prototype)",
            "Tool": "Tools/prototype/listen/make-sounds.py", "Model": "Procedural synthesis, no AI service" if not recorded else "Cut from recordings",
            "Prompt": what, "Settings": "CC0 1.0: " + "; ".join(dict.fromkeys(recorded)) if recorded else "Our own sounds",
            "Date": "2026-12-23", "Plan": "Free", "GenerationId": "", "Status": "Placeholder", "Notes": f"{entry['takes']} take{'s' if entry['takes'] > 1 else ''}",
        })
    for key, (title, author, page) in RECORDINGS.items():
        rows.append({
            "File": next(RECORDED.glob(f"{key}.*")).relative_to(ROOT).as_posix(), "Kind": "Sound (source recording)", "Tool": "Downloaded",
            "Model": f"{title}, by {author}", "Prompt": "Not generated: a sound somebody recorded and gives away",
            "Settings": f"CC0 1.0; from {page}", "Date": "2026-12-23", "Plan": "Free", "GenerationId": "", "Status": "Placeholder",
            "Notes": "Cut and used by Tools/prototype/listen/make-sounds.py",
        })
    for old in OUT.glob("*.mp3"):
        if old.name not in {entry["file"] for entry in entries.values()}:
            old.unlink()
    lines = [f"  {name}: {{ {', '.join(f'{k}: {v!r}' for k, v in entry.items())} }}," for name, entry in entries.items()]
    (OUT.parent / "sound-takes.js").write_text("\n".join([
        "// Written by Tools/prototype/listen/make-sounds.py: don't edit it. What is in each sound file: how many",
        "// takes, and how many seconds from the start of one to the start of the next. loop is where a loop turns.",
        "export const TAKES = {", *lines, "};", ""]), encoding="utf-8")
    (OUT / "CREDITS.md").write_text("\n".join([
        "# The browser game's sounds", "",
        "Made by [make-sounds.py](../../listen/make-sounds.py) from the recordings in [SourceArt/Audio/Recorded](../../../../SourceArt/Audio/Recorded) "
        "and the project's own designed sounds. Every recording's page said CC0 1.0 (public domain) on 23 December 2026, so all may be used in a "
        "commercial game and sit in this public repository, with no credit owed. Freesound files are the site's public preview MP3s, because the "
        "originals need an account.", "",
        "| File | For | Made from |", "| --- | --- | --- |", *credits, ""]), encoding="utf-8")
    # The rows of files that are gone go too.
    mine = ("Tools/prototype/web/sounds/", "SourceArt/Audio/Recorded/")
    assetlog.write_rows([row for row in assetlog.read_rows() if not row["File"].startswith(mine)] + rows)
    total = sum(path.stat().st_size for path in OUT.glob("*.mp3"))
    print(f"{len(entries)} sounds, {sum(e['takes'] for e in entries.values())} takes, {total / 1024:.0f} KB")


if __name__ == "__main__":
    main()
