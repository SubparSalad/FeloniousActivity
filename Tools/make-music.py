#!/usr/bin/env python3
"""Make the demo's music from code, for free.

Two kinds of music, both written for this game and played by small synthesizers
in this file: no samples, no recordings, no paid service and no AI generator.

- Music in the world: the song your neighbor in 4C plays every evening, heard
  through the wall, and what the radio plays, as it sounds from a small speaker.
- The score: a few short cues and quiet beds nobody in the room can hear.

The score is built on one idea, the Halcyon theme: four notes that step up,
reach high and step back (C D A G). It never lands. Every cue leaves it
hanging, except the moving-up ending, which finally takes it home to F, and the
eviction, which lets it fall to D.

What plays when is not decided here: that is Data/Audio/DT_Soundscape.csv, and
docs/audio/README.md explains it.

Run it from the repository root (it works in fish too):

    python Tools/make-music.py
    python Tools/make-music.py Radio        (only the files with Radio in their name)

It needs numpy: sudo pacman -S python-numpy

It writes 48 kHz, 16-bit WAV files under SourceArt/Audio/Music/. The songs and
beds repeat without a seam, on the bar. Everything averages the same loudness;
how loud each one plays in the game is the Volume column of the table.
"""

from __future__ import annotations

import re
import sys

import numpy as np

from soundkit import (SR, band, drift, even, filtered, in_space, lay, loop_noise, loop_tones, make_backgrounds, noise,
                      samples, shaped, slope, tail_response, time_axis)

TOOL_NAME = "Tools/make-music.py"
RECIPE_VERSION = "1"        # bump when a recipe changes, so the asset log shows it
RECIPE_DATE = "2026-12-21"  # the date this recipe version was written

STEP = {"C": 0, "D": 2, "E": 4, "F": 5, "G": 7, "A": 9, "B": 11}


def pitch(name: str | int) -> int:
    """'Bb2' to its number on the piano (middle C, C4, is 60). A number passes straight through."""
    if isinstance(name, int):
        return name
    letter, sign, octave = re.fullmatch(r"([A-G])([b#]?)(\d)", name).groups()
    return 12 * (int(octave) + 1) + STEP[letter] + {"b": -1, "#": 1, "": 0}[sign]


def hz(note: float) -> float:
    return 440.0 * 2 ** ((note - 69) / 12)


# ---------------------------------------------------------------------------
# The instruments: each plays one note and returns it as mono sound
# ---------------------------------------------------------------------------

def release(x: np.ndarray, held_s: float, fade_s: float) -> np.ndarray:
    """Let go of the key after held_s."""
    t = np.arange(len(x)) / SR
    return x * np.where(t < held_s, 1.0, np.exp(-(t - held_s) / (fade_s / 4)))


def felt_piano(rng, note, held, loud=0.6):
    """An upright piano with felt over the strings, played late at night: soft, woody, close."""
    f0 = hz(note)
    ring = held + 0.9
    t = time_axis(ring)
    slow = 3.6 * 2 ** (-(note - 60) / 22)
    out = np.zeros_like(t)
    for n in range(1, 15):
        f = n * f0 * np.sqrt(1 + 0.0005 * n * n)
        if f > 5200:
            break
        amp = np.exp(-(n - 1) * (0.72 - 0.34 * loud)) / (1 + (f / 2600) ** 2)
        tau = slow / (1 + 0.4 * (n - 1))
        for cents in (-0.7, 0.8):                       # two strings, never quite in tune
            out += 0.5 * amp * (0.62 * np.exp(-t / (tau * 0.35)) + 0.38 * np.exp(-t / tau)) \
                * np.sin(2 * np.pi * f * 2 ** (cents / 1200) * t + rng.uniform(0, 2 * np.pi))
    out *= np.clip(t / 0.006, 0, 1)
    knock = noise(rng, 0.05, 90, 750) * np.exp(-time_axis(0.05) / 0.01)
    out[:len(knock)] += 0.09 * loud * knock
    return release(out, held, 0.5) * loud


def electric_piano(rng, note, held, loud=0.6):
    """An old electric piano: a round bell that barks a little when hit harder."""
    f = hz(note)
    t = time_axis(held + 0.5)
    body = np.sin(2 * np.pi * f * t + (0.35 + 1.5 * loud) * np.exp(-t / 0.55) * np.sin(2 * np.pi * f * t))
    tine = np.sin(2 * np.pi * f * t + 0.5 * loud * np.exp(-t / 0.09) * np.sin(2 * np.pi * 14 * f * t)) if f * 15 < 16000 else 0
    out = (0.8 * body + 0.25 * tine) * np.exp(-t / (2.4 * 2 ** (-(note - 60) / 30))) * np.clip(t / 0.003, 0, 1)
    return release(np.tanh((0.8 + loud) * out), held, 0.25) * loud


def bass(rng, note, held, loud=0.7):
    """An electric bass, thumb rather than pick."""
    f = hz(note)
    t = time_axis(held + 0.12)
    out = sum(a * np.exp(-t / d) * np.sin(2 * np.pi * n * f * t) for n, a, d in
              [(1, 1.0, 1.6), (2, 0.5, 0.7), (3, 0.24, 0.4), (4, 0.12, 0.25), (5, 0.06, 0.15)])
    return release(np.tanh(1.3 * out) * np.clip(t / 0.006, 0, 1), held, 0.08) * loud


def upright_bass(rng, note, held, loud=0.7):
    """A double bass plucked with the finger: a thump, then a note that sags a hair."""
    f = hz(note)
    t = time_axis(held + 0.16)
    phase = 2 * np.pi * np.cumsum(f * (1 + 0.012 * np.exp(-t / 0.03))) / SR
    out = sum(a * np.exp(-t / d) * np.sin(n * phase) for n, a, d in
              [(1, 1.0, 0.8), (2, 0.7, 0.45), (3, 0.4, 0.28), (4, 0.22, 0.18), (6, 0.1, 0.1)])
    thump = noise(rng, 0.05, 90, 700) * np.exp(-time_axis(0.05) / 0.012)
    out[:len(thump)] += 0.35 * thump
    return release(out * np.clip(t / 0.004, 0, 1), held, 0.12) * loud


def organ(rng, note, held, loud=0.5):
    """A small organ with a slow rotating speaker."""
    f = hz(note)
    t = time_axis(held + 0.2)
    sway = 0.0022 * np.sin(2 * np.pi * 0.9 * t + rng.uniform(0, 6.28))
    phase = 2 * np.pi * np.cumsum(f * (1 + sway)) / SR
    out = sum(a * np.sin(n * phase) for n, a in [(0.5, 0.4), (1, 1.0), (1.5, 0.35), (2, 0.5), (3, 0.22), (4, 0.14)])
    return release(out * np.clip(t / 0.03, 0, 1), held, 0.2) * loud * 0.6


def horn(rng, note, held, loud=0.5):
    """A muted trumpet across the room: slow to speak, a little vibrato once it's there."""
    f = hz(note)
    t = time_axis(held + 0.15)
    shake = 0.006 * np.clip((t - 0.25) / 0.4, 0, 1) * np.sin(2 * np.pi * 5.1 * t)
    scoop = -0.022 * np.exp(-t / 0.045)
    phase = 2 * np.pi * np.cumsum(f * (1 + shake + scoop)) / SR
    out = np.zeros_like(t)
    for n in range(1, 12):
        if n * f > 7000:
            break
        speak = 1 - np.exp(-t / (0.018 + 0.012 * n))
        nasal = 1 / (1 + ((n * f - 1500) / 900) ** 2) + 0.25 / n
        out += nasal * speak * np.sin(n * phase)
    breath = noise(rng, held + 0.15, 900, 4500)[:len(t)] * 0.03
    return release((out + breath) * np.clip(t / 0.03, 0, 1), held, 0.12) * loud * 0.5


def strings(rng, note, held, loud=0.5, attack=1.2, let_go=1.6, bright=1800.0):
    """A few bowed strings a long way back: a soft bed under a cue."""
    f0 = hz(note)
    t = time_axis(held + let_go)
    out = np.zeros_like(t)
    for cents in (-9, -4, 3, 8):
        f = f0 * 2 ** (cents / 1200)
        wander = 1 + 0.0012 * np.sin(2 * np.pi * rng.uniform(3.5, 5.0) * t + rng.uniform(0, 6.28))
        phase = 2 * np.pi * np.cumsum(f * wander) / SR
        for n in range(1, int(min(14, 5000 / f0)) + 1):
            out += np.sin(n * phase + rng.uniform(0, 6.28)) / n / (1 + (n * f0 / bright) ** 2)
    swell = np.clip(t / attack, 0, 1) ** 1.4 * np.clip((held + let_go - t) / let_go, 0, 1) ** 1.4
    return out * swell * loud * 0.4


def glass(rng, note, held, loud=0.4):
    """A wet finger on the rim of a glass: no start, no end, slightly wrong."""
    f = hz(note)
    t = time_axis(held)
    shape = np.sin(np.pi * t / held) ** 1.6
    beat = 1 + 0.25 * np.sin(2 * np.pi * rng.uniform(0.6, 1.7) * t)
    tone = sum(a * np.sin(2 * np.pi * f * n * t + rng.uniform(0, 6.28)) for n, a in [(1, 1.0), (1.003, 0.7), (2.76, 0.07)])
    return tone * shape * beat * loud


def kick(rng, loud=0.9):
    t = time_axis(0.35)
    phase = 2 * np.pi * np.cumsum(47 + 85 * np.exp(-t / 0.028)) / SR
    out = np.sin(phase) * np.exp(-t / 0.11)
    out[:samples(0.004)] += 0.25 * noise(rng, 0.004, 800, 4000)
    return out * loud


def snare(rng, loud=0.6):
    t = time_axis(0.3)
    rattle = noise(rng, 0.3, 1100, 7500) * np.exp(-t / 0.07)
    drum = (np.sin(2 * np.pi * 188 * t) + 0.6 * np.sin(2 * np.pi * 331 * t)) * np.exp(-t / 0.05)
    return (0.5 * rattle + 0.6 * drum) * loud


def hat(rng, loud=0.3, open_s=0.03):
    length = min(0.5, open_s * 7)
    return noise(rng, length, 6500, None) * np.exp(-time_axis(length) / open_s) * loud * 0.5


def ride(rng, loud=0.3):
    t = time_axis(0.9)
    ping = sum(np.sin(2 * np.pi * f * t + rng.uniform(0, 6.28)) for f in (3120, 4230, 5410, 6870, 8120)) / 5
    return (ping * np.exp(-t / 0.22) + 0.35 * noise(rng, 0.9, 5000, 12000) * np.exp(-t / 0.12)) * loud


def brush(rng, seconds, loud=0.3):
    """One swirl of a wire brush on the snare."""
    t = time_axis(seconds)
    return noise(rng, seconds, 1400, 6500) * np.sin(np.pi * t / seconds) ** 1.3 * loud * 0.4


# ---------------------------------------------------------------------------
# The band: a track is measured in beats, and a loop's last notes ring into its first bar
# ---------------------------------------------------------------------------

class Track:
    """A piece of music being played: a length in beats, a speed, and room for every part."""

    def __init__(self, rng, beats: float, tempo: float, loop: bool, tail_s: float = 0.0):
        self.rng, self.loop = rng, loop
        self.beat = SR * 60 / tempo                     # samples in one beat
        self.n = int(round(beats * self.beat)) + samples(tail_s)
        self.parts: dict[str, np.ndarray] = {}

    def add(self, part: str, clip: np.ndarray, beat: float, pan: float = 0.0, human_s: float = 0.0) -> None:
        """Lay a clip on a part. pan runs from -1 (left) to 1 (right)."""
        bus = self.parts.setdefault(part, np.zeros((self.n, 2)))
        angle = (pan + 1) * np.pi / 4
        start = int(round(beat * self.beat + self.rng.normal(0, human_s) * SR)) if human_s else int(round(beat * self.beat))
        if not self.loop:
            start = max(0, start)
        lay(bus, clip, start, (np.cos(angle) * 2 ** 0.5, np.sin(angle) * 2 ** 0.5), wrap=self.loop)

    def play(self, part: str, instrument, notes, loud: float = 0.6, pan: float = 0.0, human_s: float = 0.006) -> None:
        """Play a list of (beat, 'C4' or ['C4', 'E4'], beats held[, loudness 0 to 1])."""
        for beat, names, held, *how in notes:
            names = names if isinstance(names, list) else [names]
            strength = loud * (how[0] if how else 1.0) * self.rng.uniform(0.92, 1.05)
            for i, name in enumerate(names):
                clip = instrument(self.rng, pitch(name), held * self.beat / SR, strength)
                self.add(part, clip, beat + 0.012 * i * (len(names) > 2), pan, human_s)

    def mix(self, levels: dict[str, float], echo_s: float, wet: float, dry_parts=(), warmth: float = 0.8) -> np.ndarray:
        """Balance the parts (each first brought to the same average level), add a room, and glue it together."""
        wet_bus, dry_bus = np.zeros((self.n, 2)), np.zeros((self.n, 2))
        for name, part in self.parts.items():
            busy = part[np.max(np.abs(part), axis=1) > 1e-4]
            part = part / (np.sqrt(np.mean(busy ** 2)) + 1e-12) * levels[name]
            (dry_bus if name in dry_parts else wet_bus)[:] += part
        room = tail_response(self.rng, echo_s, 180, 5200, 0.015, channels=2)
        out = in_space(wet_bus, room, wet, self.loop)[:self.n if self.loop else None]
        out[:self.n] += dry_bus
        out /= np.sqrt(np.mean(out ** 2)) * 4
        return np.tanh(warmth * out) / warmth


def cue(x: np.ndarray, quiet_db: float = -62.0) -> np.ndarray:
    """End a one-time cue where its last echo has died away."""
    loud = np.max(np.abs(x), axis=1)
    last = np.nonzero(loud > np.max(loud) * 10 ** (quiet_db / 20))[0][-1]
    return x[:min(len(x), last + samples(0.1))]


# ---------------------------------------------------------------------------
# The score
# ---------------------------------------------------------------------------

def calm_day(rng) -> np.ndarray:
    """An ordinary day: felt piano with a lot of air in it. The theme passes by twice and doesn't insist."""
    track = Track(rng, 64, 72, loop=True)
    left = [["F2", "C3", "A3", "E4"], ["A2", "E3", "G3", "C4"], ["Bb2", "F3", "A3", "D4"], ["C3", "G3", "Bb3", "F4"],
            ["A2", "F3", "C4"], ["D2", "A2", "F3", "E4"], ["G2", "D3", "Bb3", "F4"], ["C3", "G3", "Bb3", "D4"],
            ["F2", "C3", "A3", "G4"], ["D2", "A2", "F3", "C4"], ["Bb2", "F3", "D4"], ["A2", "E3", "C4"],
            ["G2", "D3", "F3", "Bb3"], ["Bb2", "F3", "C4", "D4"], ["C3", "G3", "Bb3", "D4"], ["C3", "G3", "C4", "E4"]]
    for bar, chord in enumerate(left):
        spread = [0, 1, 2, 2.5] if bar % 4 != 3 else [0, 0.5, 1.5, 3]
        for at, name in zip(spread, chord):
            track.play("piano", felt_piano, [(4 * bar + at, name, 3.6 - at, 0.75)], 0.5, -0.15, 0.012)
    track.play("tune", felt_piano, [
        (2, "C5", 1), (3, "D5", 1), (4, "A5", 3), (7, "G5", 3), (13, "E5", 1), (14, "F5", 1), (15, "E5", 2),
        (18, "C5", 1), (19, "D5", 1), (20, "A5", 2), (22, "F5", 2), (25, "D5", 1), (26, "F5", 1.5), (28, "C5", 3),
        (37, "A4", 1), (38, "C5", 1), (39, "D5", 1), (40, "F5", 3), (45, "E5", 1), (46, "C5", 2),
        (50, "Bb4", 1), (51, "D5", 1), (52, "F5", 2), (54, "E5", 2), (57, "D5", 1), (58, "C5", 1), (60, "G4", 3.5)],
        0.55, 0.18, 0.012)
    held = [["A3", "C4"], ["F3", "D4"], ["F3", "C4"], ["D3", "Bb3"], ["A3", "C4"], ["G3", "C4"], ["F3", "D4"], ["G3", "C4"]]
    for pair, chord in enumerate(held):                 # two notes that both bars of the pair agree on
        for i, name in enumerate(chord):
            track.play("bed", strings, [(8 * pair, name, 7)], 0.5, -0.5 + i, 0)
    return track.mix({"piano": 1.0, "tune": 0.9, "bed": 0.22}, 2.2, 0.4)


def tense_low(rng) -> np.ndarray:
    """Tense night, layer 1: a low D that breathes, and now and then the note right beside it."""
    seconds = 32
    n = samples(seconds)
    out = np.zeros((n, 2))
    for side in (0, 1):
        saw = loop_tones(rng, seconds, [(hz(26) * 2 * k * (1 + 0.0009 * (side - 0.5)), 1 / k / (1 + (k * 73 / 260) ** 2)) for k in range(1, 12)])
        sub = loop_tones(rng, seconds, [(hz(26), 0.5), (hz(33) * 2, 0.28), (hz(33) * 2 + 1 / 8, 0.2)])
        breath = loop_noise(rng, seconds, band(140, 480, 2)) * drift(rng, seconds, 0.25, 5.0)
        out[:, side] = (saw + sub) * drift(rng, seconds, 0.2, 2.5) + 0.22 * breath
    for start, name in ((9.0, "Eb3"), (24.0, "Eb3")):
        lay(out, strings(rng, pitch(name), 3.5, 0.55, 2.4, 2.8, 700), samples(start), (1.0, 0.8))
    return in_space(even(out), tail_response(rng, 2.6, 60, 1500, 0.05, channels=2), 0.3, loop=True)


def tense_pulse(rng) -> np.ndarray:
    """Tense night, layer 2: a muted low string struck three, three and two, like someone trying to stay calm."""
    track = Track(rng, 24, 60, loop=True)
    for bar in range(6):
        for at, loud in ((0, 1.0), (0.75, 0.55), (1.5, 0.75), (2.25, 0.5), (3, 0.65), (3.5, 0.4)):
            note = "D2" if bar not in (2, 5) or at < 3 else "Eb2"
            track.play("string", felt_piano, [(4 * bar + at, note, 0.22, loud)], 0.8, -0.1, 0.004)
        track.add("skin", filtered(kick(rng, 0.7), band(None, 160, 1)), 4 * bar)
        track.add("skin", filtered(kick(rng, 0.4), band(None, 160, 1)), 4 * bar + 0.28)
    return track.mix({"string": 0.9, "skin": 0.8}, 1.6, 0.35)


def tense_high(rng) -> np.ndarray:
    """Tense night, layer 3: glass that won't hold still, and the theme far away, a half step from safe."""
    track = Track(rng, 40, 60, loop=True)
    for at, name, held, pan in [(0, "A5", 9, -0.6), (5, "Bb5", 8, 0.5), (12, "E6", 7, 0.1), (17, "A5", 10, 0.6),
                                (22, "Eb6", 6, -0.4), (27, "Bb5", 9, -0.2), (33, "A5", 9, 0.4)]:
        track.play("glass", glass, [(at, name, held)], 0.5, pan, 0)
    track.play("far", felt_piano, [(13, "A4", 1), (14, "Bb4", 1), (15, "F5", 3), (18, "E5", 4)], 0.45, 0.25, 0.01)
    return track.mix({"glass": 0.5, "far": 0.55}, 3.4, 0.9)


def knock_sting(rng) -> np.ndarray:
    """That isn't a customer. One hit for the police knock and nothing else in the game."""
    track = Track(rng, 5, 60, loop=False, tail_s=2.0)
    track.play("piano", felt_piano, [(0, ["D1", "Eb1", "A1", "D2"], 3.5)], 1.0, -0.1, 0)
    track.add("skin", kick(rng, 1.0), 0)
    track.add("skin", filtered(noise(rng, 0.5, 60, 900) * np.exp(-time_axis(0.5) / 0.09), band(60, 900, 1)), 0)
    track.play("glass", glass, [(0.02, "Eb6", 3.4), (0.02, "D6", 3.0)], 0.5, 0.4, 0)
    track.play("bow", strings, [(0.05, ["D3", "Eb3"], 2.2)], 0.6, 0.0, 0)
    return cue(track.mix({"piano": 1.0, "skin": 1.0, "glass": 0.22, "bow": 0.4}, 2.4, 0.4))


def day_summary(rng) -> np.ndarray:
    """The day's numbers come up: the theme on an electric piano, one shrug of a chord. Good day or bad, same tune."""
    track = Track(rng, 14, 96, loop=False, tail_s=1.5)
    track.play("keys", electric_piano, [(0, ["F3", "A3", "E4"], 3.6), (4, ["Bb2", "A3", "D4"], 3.6), (8, ["C3", "Bb3", "F4"], 5.5)], 0.5, -0.2)
    track.play("tune", electric_piano, [(1, "C5", 1), (2, "D5", 1), (3, "A5", 2.4), (5.5, "G5", 2.2), (8, "F5", 0.5), (8.5, "G5", 5)], 0.62, 0.2)
    track.play("bass", bass, [(0, "F2", 3), (3.5, "A2", 0.4), (4, "Bb2", 3), (7.5, "B2", 0.4), (8, "C3", 4.5)], 0.6)
    return cue(track.mix({"keys": 0.7, "tune": 1.0, "bass": 0.8}, 1.5, 0.3))


def closing(rng) -> np.ndarray:
    """The closing scene (#278): the whole theme at last, piano first, then everyone, and it still won't say how it ends."""
    track = Track(rng, 48, 80, loop=False, tail_s=3.5)
    chords = [["F2", "C3", "A3"], ["D2", "A2", "F3"], ["Bb2", "F3", "D4"], ["C3", "G3", "E4"],
              ["F2", "C3", "A3"], ["A2", "E3", "C4"], ["Bb2", "F3", "D4"], ["C3", "G3", "Bb3"],
              ["D2", "A2", "F3"], ["Bb2", "F3", "D4"], ["Bb2", "F3", "C4"]]
    for bar, chord in enumerate(chords):
        steps = [0, 1, 2, 3] if bar < 10 else [0, 0.5, 1]
        pattern = chord + [chord[1]] if bar < 10 else chord
        for at, name in zip(steps, pattern):
            track.play("piano", felt_piano, [(4 * bar + at, name, 3.8 - at + (5 if bar == 10 else 0), 0.8)], 0.55, -0.15, 0.01)
        if bar >= 4:
            for i, name in enumerate(chord[1:]):
                track.play("bed", strings, [(4 * bar, name, 3.6 if bar < 10 else 7, 0.6 + 0.05 * bar)], 0.6, -0.5 + i, 0)
    theme = [(0, "C5", 1), (1, "D5", 1), (2, "A5", 3), (5, "G5", 2.5)]
    track.play("tune", felt_piano, [(b + 1, n, h) for b, n, h in theme] + [(9, "F5", 1), (10, "D5", 1), (11, "E5", 1), (12, "G5", 3)]
               + [(b + 17, n, h) for b, n, h in theme] + [(25, "F5", 1), (26, "G5", 1), (27, "A5", 1), (28, "Bb5", 2), (30, "G5", 2)]
               + [(32, "A5", 3), (35, "F5", 1), (36, "D5", 2), (38, "F5", 2), (40, "C5", 1), (41, "D5", 1), (42, "A5", 1.5), (43.5, "G5", 6)],
               0.7, 0.15, 0.01)
    return cue(track.mix({"piano": 0.9, "tune": 1.0, "bed": 0.42}, 2.6, 0.4))


def ending_moved_up(rng) -> np.ndarray:
    """Two rooms and a basement on Calder Street: the theme with a band behind it, and it finally lands."""
    track = Track(rng, 40, 84, loop=False, tail_s=2.5)
    chords = [["F3", "A3", "C4", "E4"], ["D3", "F3", "A3", "C4"], ["D3", "F3", "A3", "C4"], ["E3", "G3", "Bb3", "C4"],
              ["F3", "A3", "C4", "E4"], ["E3", "G3", "A3", "C4"], ["D3", "F3", "Bb3", "C4"], ["E3", "G3", "Bb3", "D4"]]
    roots = ["F2", "D2", "Bb1", "C2", "F2", "A1", "Bb1", "C2"]
    for bar, (chord, root) in enumerate(zip(chords, roots)):
        track.play("keys", electric_piano, [(4 * bar, chord, 1.4), (4 * bar + 1.5, chord, 0.4, 0.6), (4 * bar + 2.5, chord, 1.3, 0.8)], 0.45, -0.25)
        track.play("bass", bass, [(4 * bar, root, 1.4), (4 * bar + 1.5, root, 0.4, 0.7), (4 * bar + 3, root, 0.9, 0.85)], 0.7)
        for beat in (0, 2.5):
            track.add("drums", kick(rng, 0.8), 4 * bar + beat)
        for beat in (1, 3):
            track.add("drums", snare(rng, 0.42), 4 * bar + beat, 0.05)
        for half in range(8):
            track.add("drums", hat(rng, 0.32 if half % 2 else 0.2), 4 * bar + half / 2 + (0.06 if half % 2 else 0), 0.3)
    track.add("drums", kick(rng, 0.8), 32)
    track.play("keys", electric_piano, [(32, ["F3", "A3", "C4", "G4"], 7)], 0.5, -0.25)
    track.play("bass", bass, [(32, "F2", 6)], 0.75)
    track.play("tune", electric_piano, [
        (0, "C5", 1), (1, "D5", 1), (2, "A5", 3), (5, "G5", 2.5), (9, "F5", 0.5), (9.5, "G5", 0.5), (10, "A5", 1.5), (12, "G5", 3),
        (16, "C5", 1), (17, "D5", 1), (18, "A5", 3), (21, "G5", 1), (22, "C6", 2), (25, "Bb5", 1), (26, "A5", 1), (27, "G5", 1),
        (28, "D5", 1), (29, "E5", 1), (30, "G5", 2), (32, "F5", 7)], 0.7, 0.2)
    for bar, chord in [(b, chords[b][1:]) for b in range(4, 8)] + [(8, ["A3", "C4", "F4"])]:
        for i, name in enumerate(chord):
            track.play("bed", strings, [(4 * bar, name, 3.6 if bar < 8 else 6)], 0.5, -0.6 + 0.6 * i, 0)
    return cue(track.mix({"keys": 0.6, "tune": 0.95, "bass": 0.9, "drums": 0.55, "bed": 0.3}, 1.6, 0.25))


def ending_evicted(rng) -> np.ndarray:
    """The room is empty and so is the arrangement: one piano, the theme in minor, and it falls."""
    track = Track(rng, 24, 60, loop=False, tail_s=3.0)
    track.play("low", felt_piano, [(1, ["D2", "A2"], 6), (8, ["Bb1", "F2"], 5.5), (14, ["G1", "D2"], 4), (18, ["D2", "A2"], 6)], 0.5, -0.2)
    track.play("tune", felt_piano, [(2, "A4", 1.2), (3.2, "Bb4", 1.2), (4.5, "F5", 3), (7.6, "E5", 3.4),
                                    (12, "D5", 1), (13, "C5", 1), (14.2, "Bb4", 2.4), (17, "A4", 1.6), (19, "F4", 1), (20.3, "D4", 4)], 0.62, 0.15, 0.015)
    return cue(track.mix({"low": 0.75, "tune": 1.0}, 3.0, 0.5))


def ending_caught(rng) -> np.ndarray:
    """What gave you away, one line at a time: the low D from every tense night, and the theme played by something heavy."""
    track = Track(rng, 20, 60, loop=False, tail_s=2.5)
    track.play("bed", strings, [(0, ["D2", "A2"], 9), (9, ["Bb1", "F2"], 4.5), (13.5, ["D2", "A2"], 5)], 0.7, 0.0, 0)
    track.play("low", felt_piano, [(1, "A2", 1.2), (2.2, "Bb2", 1.2), (3.6, "F3", 3), (6.8, "E3", 2.2), (9, "D3", 3),
                                   (13.5, ["D1", "D2"], 6)], 0.95, -0.1, 0.01)
    track.play("glass", glass, [(5, "A5", 7), (12, "Eb6", 5)], 0.4, 0.5, 0)
    return cue(track.mix({"bed": 0.6, "low": 1.0, "glass": 0.16}, 2.8, 0.45))


# ---------------------------------------------------------------------------
# Music in the world
# ---------------------------------------------------------------------------

def mono(x: np.ndarray) -> np.ndarray:
    return x.mean(axis=1)


def small_speaker(x: np.ndarray, loop: bool = True) -> np.ndarray:
    """What a kitchen radio does to a song: no lows, no highs, a boxy middle and a little strain."""
    y = filtered(even(x), shaped(band(190, None, 2), band(None, 4300, 2)), circular=loop)
    box = filtered(y, band(500, 900, 2), circular=loop)
    return np.tanh(0.55 * (y + 0.5 * box)) / 0.55


def wow(x: np.ndarray, seconds_per_turn: float = 1.8, depth: float = 0.0011) -> np.ndarray:
    """A record that isn't quite round: the pitch leans in and out once a turn, a whole number of times per loop."""
    n = len(x)
    turns = max(1, round(n / SR / seconds_per_turn))
    t = np.arange(n)
    lean = depth * n / (2 * np.pi * turns) * np.sin(2 * np.pi * turns * t / n)
    return np.interp(t + lean, np.arange(-samples(0.1), n + samples(0.1)), np.concatenate([x[-samples(0.1):], x, x[:samples(0.1)]]))


def dust(rng, seconds: float) -> np.ndarray:
    """Vinyl: a soft surface hiss and a pop here and there."""
    n = samples(seconds)
    pops = np.zeros(n)
    pops[rng.integers(0, n, int(seconds * 7))] = rng.lognormal(-0.4, 0.7, int(seconds * 7)) * rng.choice([-1, 1], int(seconds * 7))
    return 0.7 * filtered(pops, band(700, 5000, 1), circular=True) * 6 + 0.02 * loop_noise(rng, seconds, slope(-2, 400))


SOUL_CHORDS = [["G3", "Bb3", "D4", "F4"], ["F3", "Bb3", "D4"], ["G3", "C4", "Eb4"], ["F3", "Cb4", "Eb4"],
               ["G3", "Bb3", "D4", "F4"], ["G3", "Bb3", "Eb4"], ["Eb3", "Ab3", "C4", "G4"], ["Ab3", "C4", "Eb4"],
               ["G3", "C4", "Eb4"], ["F3", "Bb3", "D4"], ["Eb3", "Ab3", "C4"], ["D3", "G3", "Bb3", "F4"],
               ["G3", "C4", "Eb4"], ["F3", "Cb4", "Eb4"], ["Eb3", "Ab3", "C4", "G4"], ["Ab3", "C4", "D4"]]
SOUL_ROOTS = ["Eb2", "G2", "Ab2", "Db2", "Eb2", "C2", "F2", "Bb1", "Ab2", "G2", "F2", "Eb2", "Ab2", "Db2", "F2", "Bb1"]


def slow_soul(rng) -> np.ndarray:
    """"Calder Street, After Rain": a slow soul record in E flat, organ, electric piano, a muted horn. 4C's favorite."""
    track = Track(rng, 64, 72, loop=True)
    third = 1 / 3
    for bar, (chord, root) in enumerate(zip(SOUL_CHORDS, SOUL_ROOTS)):
        at = 4 * bar
        track.play("organ", organ, [(at, chord, 3.9)], 0.4, -0.3)
        track.play("keys", electric_piano, [(at + 1, chord[1:], 0.5, 0.7), (at + 1 + 2 * third, chord[1:], 0.9, 0.5), (at + 3, chord[1:], 0.7, 0.8)], 0.5, 0.3)
        above = pitch(root) + 7 if pitch(root) < pitch("E2") else pitch(root) - 5     # the fifth, whichever side is lower
        track.play("bass", bass, [(at, root, 1.5), (at + 1 + 2 * third, above, 0.3, 0.6), (at + 2, root, 1.2, 0.85), (at + 3 + 2 * third, root, 0.3, 0.6)], 0.8)
        track.add("drums", kick(rng, 0.9), at)
        track.add("drums", kick(rng, 0.6), at + 1 + 2 * third)
        track.add("drums", kick(rng, 0.75), at + 2)
        for beat in (1, 3):
            track.add("drums", snare(rng, 0.5), at + beat, 0, 0.004)
        for beat in range(4):
            for k, loud in ((0, 0.3), (third, 0.12), (2 * third, 0.2)):
                track.add("drums", hat(rng, loud), at + beat + k, 0.35, 0.003)
    track.play("horn", horn, [
        (0, "Bb4", 1.6), (1 + 2 * third, "C5", 0.3), (2, "D5", 1.6), (4, "F5", 1), (5, "D5", 0.6), (5 + 2 * third, "C5", 0.3), (6, "Bb4", 1.8),
        (9, "C5", 0.6), (9 + 2 * third, "Eb5", 0.3), (10, "G5", 1.5), (12, "F5", 2.6), (15, "Eb5", 0.8),
        (17, "D5", 0.6), (17 + 2 * third, "Eb5", 0.3), (18, "F5", 1.6), (20, "Eb5", 1), (21, "C5", 0.6), (22, "Bb4", 1.6),
        (25, "Bb4", 0.6), (25 + 2 * third, "C5", 0.3), (26, "Eb5", 1.7), (28, "D5", 3),
        (48, "Eb5", 1), (49, "C5", 0.6), (50, "Eb5", 0.6), (50 + 2 * third, "G5", 0.3), (51, "Ab5", 1), (52, "F5", 1.4), (54, "Eb5", 1.6),
        (57, "C5", 0.6), (57 + 2 * third, "D5", 0.3), (58, "Eb5", 1.5), (60, "C5", 1), (61, "D5", 2.4)], 0.6, 0.1)
    track.play("answer", electric_piano, [
        (33, "Eb5", 0.5), (33 + 2 * third, "G5", 0.3), (34, "C6", 1.5), (37, "Bb5", 0.6), (38, "F5", 1.5),
        (41, "Ab5", 0.6), (41 + 2 * third, "G5", 0.3), (42, "Eb5", 1.5), (44, "F5", 0.6), (44 + 2 * third, "G5", 2.6)], 0.6, 0.2)
    return track.mix({"organ": 0.4, "keys": 0.45, "bass": 0.95, "drums": 0.6, "horn": 0.75, "answer": 0.6}, 1.5, 0.22)


def late_beat(rng) -> np.ndarray:
    """"Rent Is Due": a dusty instrumental beat in D minor, four bars going round, nobody in a hurry."""
    track = Track(rng, 64, 80, loop=True)
    chords = [["F3", "A3", "C4", "E4"], ["F3", "B3", "E4"], ["E3", "G3", "B3", "D4"], ["E3", "G3", "C#4", "Bb3"]]
    roots = ["D2", "G1", "C2", "A1"]
    swing = 0.07
    for bar in range(16):
        at, chord, root = 4 * bar, chords[bar % 4], roots[bar % 4]
        track.play("keys", electric_piano, [(at, chord, 1.7), (at + 1.75 + swing, chord, 0.5, 0.55), (at + 2.5, chord, 1.3, 0.75)], 0.5, -0.2, 0.01)
        track.play("bass", bass, [(at, root, 1.2), (at + 1.75 + swing, root, 0.25, 0.6), (at + 2.5, root, 0.9, 0.85)], 0.8)
        sit_out = bar in (7, 15)
        for beat, loud in ((0, 0.9), (1.75 + swing, 0.5), (2.5, 0.8)):
            if not (sit_out and beat > 0):
                track.add("drums", kick(rng, loud), at + beat)
        for beat in (1, 3):
            track.add("drums", snare(rng, 0.55), at + beat + 0.03, 0.05)
        for k in range(8):
            if not (sit_out and k > 3):
                track.add("drums", hat(rng, 0.28 if k % 2 == 0 else 0.17, 0.05 if k == 7 else 0.025), at + k / 2 + (swing if k % 2 else 0), 0.3, 0.004)
    lick = [(2.5, "E5", 0.5), (3, "D5", 0.4), (3.5, "C5", 0.4), (4, "B4", 1.5), (6.5, "A4", 0.5), (7, "B4", 0.8), (8, "G4", 2),
            (11, "B4", 0.4), (11.5, "D5", 0.4), (12, "C#5", 1.4), (14.5, "Bb4", 0.4), (15, "G4", 0.8)]
    turn = [(1, "A5", 0.4), (1.5, "G5", 0.4), (2, "E5", 1.4), (5, "F5", 0.4), (5.5, "E5", 0.4), (6, "D5", 1.5),
            (9, "E5", 0.4), (9.5, "G5", 0.4), (10, "B4", 1.6), (13, "G5", 0.4), (13.5, "E5", 0.4), (14, "C#5", 1.6)]
    for start, phrase in ((0, lick), (16, turn), (32, lick), (48, lick[:7] + turn[-3:])):
        track.play("tune", electric_piano, [(start + b + (swing if b % 1 else 0), n, h) for b, n, h in phrase], 0.6, 0.25, 0.012)
    mixed = track.mix({"keys": 0.6, "bass": 0.95, "drums": 0.75, "tune": 0.6}, 1.1, 0.18)
    return np.stack([wow(mixed[:, c]) for c in (0, 1)], axis=1) + 0.05 * dust(rng, 48)[:, None]


def night_trio(rng) -> np.ndarray:
    """"Third Shift": piano, bass and brushes, a minor blues in B flat for whoever is still up."""
    track = Track(rng, 96, 120, loop=True)
    long = 2 / 3                                        # swung eighths: long, short
    minor, four, six, five = "Bbm", "Ebm", "Gb7", "F7"
    form = [minor, four, minor, minor, four, four, minor, minor, six, five, minor, five]
    walk = {"Bbm": ["Bb1", "Db2", "F2", "Ab2"], "Ebm": ["Eb2", "Gb2", "Bb2", "Db3"], "Gb7": ["Gb2", "Bb2", "Db3", "E3"], "F7": ["F2", "A2", "C3", "Eb3"]}
    shell = {"Bbm": ["Db4", "Ab4", "C5"], "Ebm": ["Db4", "Gb4", "Bb4"], "Gb7": ["E4", "Bb4", "Eb5"], "F7": ["Eb4", "A4", "Db5"]}
    for chorus in range(2):
        for i, chord in enumerate(form):
            at = 4 * (12 * chorus + i)
            tones = walk[chord]
            after = walk[form[(i + 1) % 12]][0]
            up = [0, 1, 2] if (i + chorus) % 2 == 0 else [0, 2, 1]
            line = [tones[k] for k in up]
            for beat, name in enumerate(line):
                track.play("bass", upright_bass, [(at + beat, name, 0.92, 1.0 if beat % 2 == 0 else 0.85)], 0.75, 0, 0.005)
            lead_in = pitch(after) + (1 if (i + chorus) % 2 else -1)     # a half step from the next chord
            track.add("bass", upright_bass(rng, lead_in, 0.9 * track.beat / SR, 0.62), at + 3)
            for beat in ((1 + long, 0.35), (3, 0.6)) if (i + chorus) % 2 else ((0, 0.7), (2 + long, 0.35)):
                track.play("comp", felt_piano, [(at + beat[0], shell[chord], beat[1])], 0.5, -0.3)
            for beat in range(4):
                track.add("drums", ride(rng, 0.34 if beat % 2 else 0.26), at + beat, 0.35, 0.004)
                if beat % 2:
                    track.add("drums", ride(rng, 0.16), at + beat + long, 0.35, 0.004)
                    track.add("drums", hat(rng, 0.2, 0.02), at + beat, -0.3)
            for half in (0, 2):
                track.add("brushes", brush(rng, 2.1 * track.beat / SR, 0.4), at + half, -0.15)
    head = [(1, "F5", long), (1 + long, "E5", 0.3), (2, "Eb5", 0.6), (3, "Db5", 0.6), (3 + long, "Bb4", 1.6),
            (9, "Bb4", long), (9 + long, "Db5", 0.3), (10, "Eb5", 0.6), (10 + long, "E5", 0.3), (11, "F5", 2.4),
            (17, "Gb5", long), (17 + long, "F5", 0.3), (18, "Eb5", 0.6), (19, "Db5", 0.6), (19 + long, "Eb5", 2.2),
            (25, "F5", long), (25 + long, "Ab5", 0.3), (26, "F5", 0.6), (27, "Eb5", 0.4), (27 + long, "Db5", 2.0),
            (32, "Bb5", 1.2), (33 + long, "Ab5", 0.3), (34, "Gb5", 1.2), (36, "A5", 0.6), (36 + long, "F5", 0.3), (37, "Eb5", 0.6), (38, "C5", 1.4),
            (40, "Bb4", 2.6)]
    track.play("solo", felt_piano, head, 0.8, 0.15, 0.008)
    scale = ["Bb4", "Db5", "Eb5", "E5", "F5", "Ab5", "Bb5", "Db6"]
    where, spot = 48.0, 3
    while where < 92:                                   # the second time round, a solo that wanders the blues scale by small steps
        for _ in range(int(rng.integers(3, 8))):
            spot = int(np.clip(spot + rng.choice([-2, -1, -1, 1, 1, 2]), 0, len(scale) - 1))
            name = "A5" if scale[spot] == "Ab5" and form[int((where - 48) // 4) % 12] == five else scale[spot]
            swing_long = abs(where % 1) < 0.01
            track.play("solo", felt_piano, [(where, name, 0.6 if swing_long else 0.3, 1.0 if swing_long else 0.8)], 0.78, 0.15, 0.008)
            where += long if swing_long else 1 - long
            if where >= 93:
                break
        where = np.ceil(where) + rng.choice([1.0, 1.0, 2.0])
    return track.mix({"bass": 0.9, "comp": 0.4, "drums": 0.28, "brushes": 0.22, "solo": 0.85}, 1.3, 0.25)


def news_bed(rng, angry: bool) -> np.ndarray:
    """The music under the news: ticking, important, over nothing in particular. The angrier station plays the
    same tune faster, lower and with more drums."""
    tempo = 125 if angry else 100
    track = Track(rng, 32, tempo, loop=True)
    chords = [["D3", "A3", "D4", "F4"], ["Bb2", "F3", "D4", "F4"], ["G2", "D3", "Bb3", "D4"], ["A2", "E3", "A3", "D4"]]
    if angry:
        chords = [["D3", "Ab3", "D4", "F4"], ["Bb2", "F3", "Ab3", "D4"], ["Eb3", "Bb3", "Eb4", "G4"], ["A2", "E3", "Bb3", "C#4"]]
    for bar in range(8):
        at, chord = 4 * bar, chords[bar % 4]
        track.play("stabs", horn, [(at, chord, 0.5), (at + 1.5, chord, 0.3, 0.7)] + ([(at + 3, chord, 0.3, 0.9), (at + 3.5, chord, 0.3, 0.9)] if angry else []), 0.7, 0)
        track.play("bed", strings, [(at, chord[1:], 3.6)], 0.6, 0, 0)
        for k in range(16):
            name = chord[1 + k % 3]
            track.play("tick", electric_piano, [(at + k / 4, name[:-1] + str(int(name[-1]) + 2), 0.12, 1.0 if k % 4 == 0 else 0.55)], 0.5, 0.2, 0.001)
        for half in range(8):
            track.play("bass", bass, [(at + half / 2, chord[0][:-1] + str(int(chord[0][-1]) - 1), 0.4, 1.0 if half == 0 else 0.7)], 0.7, 0, 0.002)
        for beat in ((0, 1, 2, 3) if angry else (0, 2)):
            track.add("drums", kick(rng, 0.9), at + beat)
        for beat in ((1, 1.75, 3, 3.25, 3.5, 3.75) if angry and bar % 4 == 3 else (1, 3) if angry else ()):
            track.add("drums", snare(rng, 0.6), at + beat)
    levels = {"stabs": 0.8, "bed": 0.35, "tick": 0.45, "bass": 0.7}
    levels["drums"] = 0.8 if angry else 0.5
    return track.mix(levels, 1.2, 0.2)


def on_the_radio(song):
    return lambda rng: small_speaker(mono(song(rng)))


def through_the_wall(rng) -> np.ndarray:
    """4C's record from this side of the wall."""
    return behind_the_wall(even(mono(slow_soul(rng))), rng)


def behind_the_wall(song: np.ndarray, rng) -> np.ndarray:
    """Any looping song through the wall: the bass and the kick, the shape of the tune, and none of the words.
    Tools/wall-song.py puts recorded songs through it too."""
    heard = filtered(song, shaped(band(None, 210, 1), band(None, 620, 2), band(42, None, 1)), circular=True)
    rattle = 0.05 * filtered(np.tanh(3 * even(heard)), band(240, 620, 2), circular=True)       # something on their shelf buzzes along
    return in_space(even(heard) + rattle, tail_response(rng, 0.5, 60, 1200, 0.01), 0.4, loop=True)


# ---------------------------------------------------------------------------
# What to make
# ---------------------------------------------------------------------------

def catalog() -> list[dict]:
    items = []

    def add(name, maker, seed, notes, what, loop=False, fade_out=0.6):
        items.append({"path": f"Audio/Music/{name}{'_Loop' if loop else ''}.wav", "maker": maker, "seed": seed, "loop": loop,
                      "average": True, "fade_out": fade_out, "kind": "Music", "what": what, "notes": notes, "tool": TOOL_NAME,
                      "recipe": RECIPE_VERSION, "date": RECIPE_DATE})

    soul = 3000                                         # the same seed twice: 4C and the radio play the very same record
    add("SW_Music_Neighbor4C", through_the_wall, soul, "Version 1. The Halcyon in the evening", "4C's slow soul record through the wall", loop=True)
    add("SW_Music_Radio_SlowSoul", on_the_radio(slow_soul), soul, "Version 5. The radio (#170)", "Calder Street, After Rain: slow soul from a small speaker", loop=True)
    add("SW_Music_Radio_LateBeat", on_the_radio(late_beat), 3001, "Version 5. The radio (#170)", "Rent Is Due: a dusty instrumental beat from a small speaker", loop=True)
    add("SW_Music_Radio_NightTrio", on_the_radio(night_trio), 3002, "Version 5. The radio (#170)", "Third Shift: a piano trio's minor blues from a small speaker", loop=True)
    add("SW_Music_Radio_News", on_the_radio(lambda rng: news_bed(rng, False)), 3003, "Version 5. The radio (#170)", "The bed under the news station's bulletin", loop=True)
    add("SW_Music_Radio_NewsAngrier", on_the_radio(lambda rng: news_bed(rng, True)), 3004, "Version 5. The radio (#170)", "The bed under the angrier news station's bulletin", loop=True)

    add("SW_Score_TenseLow", tense_low, 3100, "Version 2. Tense night, layer 1", "A low D that breathes", loop=True)
    add("SW_Score_TensePulse", tense_pulse, 3101, "Version 2. Tense night, layer 2", "A muted low string, three, three and two", loop=True)
    add("SW_Score_TenseHigh", tense_high, 3102, "Version 2. Tense night, layer 3", "Glass, and the theme far away", loop=True)
    add("SW_Score_KnockSting", knock_sting, 3103, "Version 2. The police knock (#273)", "One low hit for the police knock")
    add("SW_Score_Ending_Caught", ending_caught, 3104, "Version 2. The caught ending (#274)", "The theme played by something heavy", fade_out=1.0)
    add("SW_Score_CalmDay", calm_day, 3110, "Version 5. A room that feels lived in", "Felt piano for an ordinary day", loop=True)
    add("SW_Score_DaySummary", day_summary, 3111, "Version 5. The day's summary (#230)", "The theme with a shrug, for the day's numbers")
    add("SW_Score_Closing", closing, 3120, "Version 6. The closing scene (#278)", "The whole theme, left hanging", fade_out=1.0)
    add("SW_Score_Ending_MovedUp", ending_moved_up, 3121, "Version 6. The moving-up ending (#304)", "The theme with a band, landing at last", fade_out=1.0)
    add("SW_Score_Ending_Evicted", ending_evicted, 3122, "Version 6. The eviction ending (#304)", "The theme in minor on one piano, falling", fade_out=1.0)
    return items


if __name__ == "__main__":
    make_backgrounds(catalog(), TOOL_NAME, sys.argv[1] if len(sys.argv) > 1 else None)
