#!/usr/bin/env python3
"""Make the studio's background sound from code, for free.

Makes what you hear when nobody is doing anything: the room itself, the lamp's
hum, the building through the walls by day, evening and night, the street and
the weather at the window, and the odd sounds a run-down building makes (pipes,
footsteps overhead, a door down the hall, a dog, a siren far away). Everything
is built from small physical models, like the sound effects made by
make-placeholder-sounds.py. No recordings, no paid service, no AI generator.

What plays when is not decided here: that is Data/Audio/DT_Soundscape.csv, and
docs/audio/README.md explains it.

Run it from the repository root (it works in fish too):

    python Tools/make-ambience.py
    python Tools/make-ambience.py Rain      (only the files with Rain in their name)

It needs numpy: sudo pacman -S python-numpy

It writes 48 kHz, 16-bit WAV files under SourceArt/Audio/. Loops (names ending
in _Loop) repeat without a seam and all average the same loudness; one-shots
(SW_Spot_) are matched on their loudest moment. How loud each one plays in the
game is the Volume column of the table.
"""

from __future__ import annotations

import sys

import numpy as np

from soundkit import (SR, band, convolve_circular, drift, even, filtered, in_space, lay, loop_noise, loop_tones,
                      make_backgrounds, noise, ringing, samples, shaped, slope, soft_pulse, tail_response, time_axis,
                      trim_silence, unit)

TOOL_NAME = "Tools/make-ambience.py"
RECIPE_VERSION = "1"        # bump when a recipe changes, so the asset log shows it
RECIPE_DATE = "2026-12-21"  # the date this recipe version was written


# ---------------------------------------------------------------------------
# Walls and windows: what's left of a sound after it has come through them
# ---------------------------------------------------------------------------

def wall(cutoff: float = 380.0):
    """A thin apartment wall lets the lows through and swallows the rest."""
    return shaped(band(None, cutoff, 1), band(None, cutoff * 2.2, 2), band(38, None, 1))


def window(cutoff: float = 750.0):
    """A shut single-pane window: softer highs, but you still hear what it is."""
    return shaped(band(None, cutoff, 1), band(35, 5000, 1))


def through(x: np.ndarray, rng: np.random.Generator, barrier, loop: bool, wet: float = 0.45,
            rt60: float = 0.45) -> np.ndarray:
    """Push a sound through a wall or window, then let the studio answer it."""
    out = filtered(x, barrier, circular=loop)
    return in_space(out, tail_response(rng, rt60, 60, 1800, 0.01), wet, loop)


# ---------------------------------------------------------------------------
# Voices without words, for neighbors and radios
# ---------------------------------------------------------------------------

# The three strongest resonances of the mouth for seven vowels, in Hz.
VOWELS = [(730, 1090, 2440), (530, 1840, 2480), (270, 2290, 3010), (570, 840, 2410),
          (300, 870, 2240), (660, 1720, 2410), (490, 1350, 1690)]


def syllable(rng: np.random.Generator, start_hz: float, end_hz: float, seconds: float, top_hz: float) -> np.ndarray:
    """One hummed vowel. It has the shape of speech and never becomes a word."""
    t = time_axis(seconds)
    pitch = np.linspace(start_hz, end_hz, len(t)) * (1 + 0.008 * np.sin(2 * np.pi * rng.uniform(4, 6) * t))
    phase = 2 * np.pi * np.cumsum(pitch) / SR
    mouth = VOWELS[rng.integers(len(VOWELS))]
    middle = 0.5 * (start_hz + end_hz)
    out = np.zeros_like(t)
    for h in range(1, int(top_hz / middle) + 1):
        f = h * middle
        shape = sum(strength / (1 + ((f - center) / width) ** 2)
                    for center, width, strength in zip(mouth, (90, 120, 160), (1.0, 0.6, 0.35)))
        out += (shape + 0.03) / h ** 0.6 * np.sin(h * phase + rng.uniform(0, 2 * np.pi))
    attack, release = min(0.03, seconds / 4), min(0.06, seconds / 3)
    return out * np.clip(t / attack, 0, 1) * np.clip((seconds - t) / release, 0, 1)


def talk(rng: np.random.Generator, seconds: float, pitch_hz: float, syllables_per_s: float = 4.6,
         phrase=(1.2, 3.4), pause=(0.35, 1.3), top_hz: float = 2600.0, lively: float = 1.0) -> np.ndarray:
    """Somebody talking, with no words: phrases that fall in pitch, then a breath."""
    track = np.zeros(samples(seconds))
    when = rng.uniform(0, 0.5)
    while when < seconds - 0.8:
        length = min(rng.uniform(*phrase), seconds - 0.3 - when)
        lift = 1 + 0.16 * lively * rng.uniform(0.4, 1.2)
        at = 0.0
        while at < length:
            size = rng.uniform(0.6, 1.5) / syllables_per_s
            fall = lift - (lift - 0.86) * at / length
            start = pitch_hz * fall * rng.uniform(1 - 0.05 * lively, 1 + 0.08 * lively)
            clip = syllable(rng, start, start * rng.uniform(0.88, 1.04), size * 0.92, top_hz)
            lay(track, clip, samples(when + at), rng.uniform(0.55, 1.0), wrap=False)
            if rng.random() < 0.3:                      # an s or a t between vowels
                hiss = noise(rng, 0.06, 2500, 7000) * np.hanning(samples(0.06))
                lay(track, hiss, samples(when + at + size * 0.9), 0.15, wrap=False)
            at += size
        when += length + rng.uniform(*pause)
    return even(track)


def police_radio_voice(rng: np.random.Generator, seconds: float, pitch_hz: float) -> np.ndarray:
    """A two-way radio: squashed, narrow and unreadable, with the click and hiss of the button."""
    voice = talk(rng, seconds, pitch_hz, 5.4, phrase=(seconds, seconds), top_hz=3000, lively=0.5)
    voice = np.tanh(2.2 * filtered(voice, band(480, 2600, 3)))
    t = time_axis(seconds + 0.24)
    out = 0.16 * noise(rng, seconds + 0.24, 700, 3800)
    lay(out, voice, samples(0.07), 0.8, wrap=False)
    burst = noise(rng, 0.13, 900, 5000) * np.linspace(1, 0.5, samples(0.13))
    lay(out, burst, len(out) - len(burst), 0.6, wrap=False)
    return out * np.clip(t / 0.004, 0, 1)


# ---------------------------------------------------------------------------
# The studio and its machines
# ---------------------------------------------------------------------------

def room_tone(rng: np.random.Generator) -> np.ndarray:
    """The studio with nothing happening: still air and a trace of house current. Wide, all around you."""
    seconds = 40
    air = np.stack([loop_noise(rng, seconds, slope(-5, 110), band(40, 2400, 1)) for _ in range(2)], axis=1)
    air *= drift(rng, seconds, 0.2, 0.8)[:, None]
    current = loop_tones(rng, seconds, [(60, 0.5), (120, 0.4), (180, 0.16), (240, 0.08)])
    return air + 0.16 * current[:, None]


def outage(rng: np.random.Generator) -> np.ndarray:
    """The same room with the power out: the hum you stopped noticing is gone, and only air is left."""
    seconds = 32
    air = np.stack([loop_noise(rng, seconds, slope(-7, 90), band(32, 1300, 1)) for _ in range(2)], axis=1)
    return air * drift(rng, seconds, 0.12, 1.6)[:, None]


def lamp_hum(rng: np.random.Generator) -> np.ndarray:
    """The starter grow lamp: a cheap driver humming at twice the mains, with a thin electric edge."""
    seconds = 12
    t = time_axis(seconds)
    tones = []
    for h, amp in [(1, 1.0), (2, 0.62), (3, 0.3), (4, 0.34), (5, 0.12), (6, 0.16), (8, 0.08), (10, 0.05)]:
        tones += [(120 * h, amp), (120 * h + 1 / seconds, amp * 0.22)]     # two close tones beat slowly, so it lives
    hum = loop_tones(rng, seconds, tones)
    edge = loop_tones(rng, seconds, [(7180, 0.6), (7300, 0.5), (7420, 0.4)]) * (1 + 0.5 * np.sin(2 * np.pi * 120 * t))
    return hum + 0.02 * edge + 0.05 * loop_noise(rng, seconds, band(300, 4000, 1))


def fan_hum(rng: np.random.Generator) -> np.ndarray:
    """A small clip fan left running: a soft rush of air with the blades and the motor inside it."""
    seconds = 16
    t = time_axis(seconds)
    shaft, blades = 37.5, 7
    rush = loop_noise(rng, seconds, slope(-3, 260), band(160, 3600, 1))
    rush *= 1 + 0.18 * np.sin(2 * np.pi * shaft * blades * t) + 0.12 * np.sin(2 * np.pi * shaft * t)
    motor = loop_tones(rng, seconds, [(shaft, 0.35), (shaft * 2, 0.25), (120, 0.8), (240, 0.35),
                                      (shaft * blades, 0.6), (shaft * blades * 2, 0.22)])
    return (rush + 0.42 * motor) * drift(rng, seconds, 0.25, 0.5)


def fridge(rng: np.random.Generator) -> np.ndarray:
    """An old fridge with its compressor running: a low, slightly uneven drone and a rare gurgle."""
    seconds = 20
    turn = 58.5
    drone = loop_tones(rng, seconds, [(turn, 1.0), (turn * 2, 0.75), (turn * 3, 0.3), (turn * 4, 0.36),
                                      (turn * 5, 0.14), (turn * 6, 0.18), (120, 0.45), (240, 0.16)])
    drone *= drift(rng, seconds, 0.5, 0.7)
    panel = loop_noise(rng, seconds, band(180, 700, 1))
    out = drone + 0.3 * panel
    for when in (4.1, 4.5, 4.8, 13.2, 13.5):
        t = time_axis(0.14)
        gurgle = np.sin(2 * np.pi * np.cumsum(rng.uniform(210, 320) * (1 + 1.6 * t / 0.14)) / SR) * np.hanning(len(t))
        lay(out, gurgle, samples(when + rng.uniform(-0.1, 0.1)), 0.3)
    return filtered(out, band(None, 1100, 1), circular=True)


def hallway(rng: np.random.Generator) -> np.ndarray:
    """The fourth-floor hallway: an old tube light buzzing in a long, hard, empty space."""
    seconds = 24
    buzz = loop_tones(rng, seconds, [(120 * h, (1.9 if 4 <= h <= 9 else 1.0) / h ** 0.9) for h in range(1, 24)])
    buzz *= drift(rng, seconds, 1.2, 0.7)
    air = loop_noise(rng, seconds, slope(-4, 120), band(45, 1500, 1)) * drift(rng, seconds, 0.2, 1.2)
    mix = 0.24 * even(buzz) + air
    return in_space(mix, tail_response(rng, 1.5, 120, 2800, 0.03), 0.5, loop=True)


# ---------------------------------------------------------------------------
# The building through the walls
# ---------------------------------------------------------------------------

def swells(rng: np.random.Generator, seconds: float, spans) -> np.ndarray:
    """An envelope that rises and falls a few times: (start, length) in seconds."""
    out = np.zeros(samples(seconds))
    for start, length in spans:
        n = samples(length)
        edge = np.minimum(np.linspace(0, 6, n), np.linspace(6, 0, n))
        lay(out, np.clip(edge, 0, 1) ** 1.5, samples(start), rng.uniform(0.6, 1.0))
    return out


def building_day(rng: np.random.Generator) -> np.ndarray:
    """Midday: most people are out. A vent, water running somewhere below, one far voice now and then."""
    seconds = 44
    vent = loop_noise(rng, seconds, slope(-4, 90), band(50, 620, 1)) * drift(rng, seconds, 0.15, 1.2)
    water = loop_noise(rng, seconds, band(260, 1100, 2)) * swells(rng, seconds, [(5, 9), (27, 7)])
    voice = talk(rng, seconds, 118, 4.2, phrase=(0.8, 2.2), pause=(3.5, 9.0))
    mix = vent + 0.5 * water + 0.16 * filtered(voice, wall(300), circular=True) / 0.5
    return through(mix, rng, wall(700), loop=True, wet=0.3)


def building_evening(rng: np.random.Generator) -> np.ndarray:
    """After work: a TV on one side, two people talking on the other, somebody's dishes."""
    seconds = 56
    hum = loop_noise(rng, seconds, slope(-4, 90), band(50, 500, 1)) * drift(rng, seconds, 0.15, 1.0)
    tv_host = talk(rng, seconds, 126, 5.2, phrase=(1.5, 4.0), pause=(0.25, 0.8))
    tv_guest = talk(rng, seconds, 208, 5.0, phrase=(0.8, 2.4), pause=(2.5, 6.0))
    couple = talk(rng, seconds, 104, 4.3, phrase=(0.7, 2.6), pause=(1.5, 5.0), lively=0.7)
    crowd = loop_noise(rng, seconds, band(300, 1400, 2)) * swells(rng, seconds, [(14, 3.5), (38, 4.5)])  # TV applause
    people = 0.8 * tv_host + 0.6 * tv_guest + 0.7 * couple + 0.8 * crowd
    dishes = np.zeros(samples(seconds))
    for start in (8.0, 9.1, 23.4, 24.0, 25.7, 45.2):
        modes = [rng.uniform(900, 1300), rng.uniform(1700, 2300), rng.uniform(2900, 3600)]
        lay(dishes, ringing(modes, [0.05, 0.035, 0.02], [1.0, 0.7, 0.4], 0.3, rng),
            samples(start + rng.uniform(-0.3, 0.3)), rng.uniform(0.4, 1.0))
    mix = 0.55 * hum + 0.75 * even(filtered(people, wall(360), circular=True))
    mix += 0.14 * filtered(dishes, band(None, 1500, 1), circular=True)
    return through(mix, rng, wall(900), loop=True, wet=0.4)


def building_night(rng: np.random.Generator) -> np.ndarray:
    """Three in the morning: the building's own low note, and air moving in the pipes."""
    seconds = 40
    note = loop_tones(rng, seconds, [(46.8, 0.8), (60, 0.5), (93.6, 0.35), (120, 0.28), (140.4, 0.12)])
    note *= drift(rng, seconds, 0.15, 1.8)
    air = loop_noise(rng, seconds, slope(-6, 80), band(40, 420, 1)) * drift(rng, seconds, 0.1, 2.0)
    pipe = loop_noise(rng, seconds, band(420, 560, 3)) * drift(rng, seconds, 0.12, 5.0)
    return through(0.35 * note + air + 0.1 * pipe, rng, wall(800), loop=True, wet=0.35)


def doreen_podcast(rng: np.random.Generator) -> np.ndarray:
    """Doreen's true-crime podcast from 4A: one calm voice telling it slowly, over a low worried chord.
    There are no words in it, so nothing needs translating or captioning line by line."""
    seconds = 52
    host = talk(rng, seconds, 172, 3.9, phrase=(2.2, 4.6), pause=(0.7, 1.9), lively=0.75)
    chord = loop_tones(rng, seconds, [(110, 0.7), (130.8, 0.6), (164.8, 0.5), (220, 0.35), (311.1, 0.12)])
    chord *= drift(rng, seconds, 0.12, 4.0)
    mix = filtered(host, wall(620), circular=True) / 0.5 + 0.6 * even(chord)
    hall = tail_response(rng, 0.9, 100, 1800, 0.02)
    return in_space(filtered(mix, wall(1000), circular=True), hall, 0.5, loop=True)


# ---------------------------------------------------------------------------
# The street and the weather, four floors down behind shut glass
# ---------------------------------------------------------------------------

def car_passes(rng: np.random.Generator, seconds: float, count: int, width=(0.8, 1.7), high: float = 1500.0) -> np.ndarray:
    """Cars going by: tires and engine swelling and fading as each one comes and goes."""
    out = np.zeros(samples(seconds))
    for i in range(count):
        w = rng.uniform(*width)
        length = min(11 * w, seconds * 0.9)
        t = time_axis(length) - length / 2
        shape = (1 + (t / w) ** 2) ** -1.1 * np.hanning(len(t)) ** 0.5
        tires = noise(rng, length, 260, rng.uniform(0.7, 1.2) * high)
        engine = noise(rng, length, 48, 130)
        clip = shape * (tires * rng.uniform(0.6, 1.0) + engine * rng.uniform(0.4, 1.2))
        lay(out, clip, samples((i + rng.uniform(0.1, 0.9)) * seconds / count - length / 2), rng.uniform(0.35, 1.0))
    return out


def street_day(rng: np.random.Generator) -> np.ndarray:
    """The street by day: steady traffic wash, cars going by, a few sparrows on the wires."""
    seconds = 48
    wash = loop_noise(rng, seconds, slope(-4.5, 90), band(40, 1800, 1)) * drift(rng, seconds, 0.12, 1.6)
    out = 0.7 * wash + 0.75 * car_passes(rng, seconds, 13)
    for start in rng.uniform(0, seconds, 9):
        base = rng.uniform(2900, 4200)
        for k in range(int(rng.integers(2, 6))):
            t = time_axis(rng.uniform(0.045, 0.08))
            sweep = base * (1 + 0.16 * np.sin(np.pi * t / t[-1]) * rng.choice([-1, 1]))
            chirp = np.sin(2 * np.pi * np.cumsum(sweep) / SR) * np.hanning(len(t))
            lay(out, chirp, samples(start + 0.14 * k), 0.4 * rng.uniform(0.4, 1.0))
    return through(out, rng, window(800), loop=True, wet=0.25, rt60=0.35)


def street_night(rng: np.random.Generator) -> np.ndarray:
    """The street at night: a far highway, and now and then one car that you follow with your ears."""
    seconds = 48
    highway = loop_noise(rng, seconds, slope(-6, 80), band(38, 700, 1)) * drift(rng, seconds, 0.08, 2.2)
    cars = car_passes(rng, seconds, 4, width=(1.2, 2.1), high=1000)
    return through(0.8 * highway + 0.55 * cars, rng, window(520), loop=True, wet=0.3, rt60=0.4)


def drops(rng: np.random.Generator, seconds: float, per_second: float, brightness: float) -> np.ndarray:
    """Raindrops hitting glass: thousands of tiny ticks, no two the same size."""
    n = samples(seconds)
    out = np.zeros(n)
    for _ in range(8):                                  # eight kinds of drop, each falling many times
        hits = np.zeros(n)
        count = rng.poisson(per_second * seconds / 8)
        np.add.at(hits, rng.integers(0, n, count), rng.lognormal(-0.6, 0.5, count))
        base = rng.uniform(900, 2100) * brightness
        tick = ringing([base * 0.45, base, base * 1.7, base * 2.6], np.array([0.006, 0.0045, 0.003, 0.002]) * rng.uniform(0.7, 1.4),
                       [0.6, 1.0, 0.7, 0.4], 0.04, rng)
        out += convolve_circular(hits, tick)
    return np.tanh(0.5 * even(out)) / 0.5               # the glass gives a little under the biggest drops


def rain_light(rng: np.random.Generator) -> np.ndarray:
    """Light rain on the window: soft hiss outside, separate drops on the glass, a drip on the sill."""
    seconds = 36
    outside = filtered(loop_noise(rng, seconds, slope(-2, 500), band(300, 6500, 1)), window(1600), circular=True)
    outside = even(outside) * drift(rng, seconds, 0.15, 1.5)
    out = 0.7 * outside + 0.4 * drops(rng, seconds, 34, 1.0)
    when = 0.4
    while when < seconds - 0.4:                         # water collecting and falling on the metal sill
        lay(out, ringing([rng.uniform(820, 900), 1730, 2950], [0.03, 0.018, 0.01], [1.0, 0.5, 0.3], 0.2, rng),
            samples(when), rng.uniform(0.35, 0.9))
        when += rng.uniform(0.9, 2.6)
    return in_space(out, tail_response(rng, 0.35, 100, 4500, 0.008), 0.2, loop=True)


def rain_heavy(rng: np.random.Generator) -> np.ndarray:
    """A downpour: the glass never stops ticking, the street roars and a gutter runs over."""
    seconds = 36
    roar = loop_noise(rng, seconds, slope(-3, 250), band(120, 7000, 1)) * drift(rng, seconds, 0.2, 1.8)
    gutter = loop_noise(rng, seconds, band(260, 900, 2)) * drift(rng, seconds, 6.0, 3.0)
    out = 0.8 * roar + 0.45 * drops(rng, seconds, 190, 0.9) + 0.35 * gutter
    return in_space(out, tail_response(rng, 0.35, 100, 4500, 0.008), 0.2, loop=True)


def wind(rng: np.random.Generator) -> np.ndarray:
    """Wind finding the gap in an old window frame: gusts, and a low whistle that slides with them."""
    seconds = 44
    gust = drift(rng, seconds, 0.14, 4.5)
    pitch = np.log(330) + 0.34 * np.log(gust) / np.log(10 ** (4.5 / 20)) * 0.5
    whistle = np.zeros(samples(seconds))
    for f in np.geomspace(150, 1050, 18):               # a bank of narrow bands; the gust picks which ones sound
        near = np.exp(-((np.log(f) - pitch) / 0.17) ** 2)
        whistle += near * loop_noise(rng, seconds, band(f / 1.07, f * 1.07, 4))
    body = loop_noise(rng, seconds, slope(-5, 70), band(40, 900, 1))
    return (body + 0.4 * even(whistle)) * gust


def engine(rng: np.random.Generator, turns_per_s: np.ndarray, roughness: float) -> np.ndarray:
    """A big car engine from its speed over time: eight cylinders, so four pushes a turn."""
    phase = 2 * np.pi * np.cumsum(turns_per_s) / SR
    out = np.zeros_like(phase)
    for order, amp in [(0.5, 0.16), (1, 0.2), (1.5, 0.18), (2, 0.4), (3, 0.2), (4, 1.0), (6, 0.24), (8, 0.5), (12, 0.2)]:
        out += amp * np.sin(order * phase + rng.uniform(0, 2 * np.pi))
    pushes = 0.5 + 0.5 * np.sin(4 * phase)
    exhaust = filtered(rng.standard_normal(len(phase)), band(90, 500, 1), circular=True)
    return out + roughness * even(exhaust) * pushes


def patrol_idle(rng: np.random.Generator) -> np.ndarray:
    """A car parked across the road with its engine running. Every so often its radio talks to nobody."""
    seconds = 24
    speed = np.full(samples(seconds), 11.0)             # 660 turns a minute: a whole number in 24 s
    out = 0.8 * even(engine(rng, speed, 0.5)) * drift(rng, seconds, 0.4, 0.8)
    for start, length, pitch in [(5.0, 1.3, 125), (6.9, 0.8, 190), (17.5, 1.7, 125)]:
        lay(out, police_radio_voice(rng, length, pitch), samples(start), 0.5)
    return through(out, rng, window(700), loop=True, wet=0.3)


# ---------------------------------------------------------------------------
# One-shots: the things a building does when it feels like it
# ---------------------------------------------------------------------------

def finish(x: np.ndarray, lead_s: float = 0.0) -> np.ndarray:
    return trim_silence(np.concatenate([np.zeros(samples(lead_s)), x]), -60.0, 0.05)


def pipes(rng: np.random.Generator) -> np.ndarray:
    """Someone shuts a tap and the pipes in the wall knock, then settle."""
    out = np.zeros(samples(5.0))
    rush_len = rng.uniform(1.6, 2.8)
    rush = noise(rng, rush_len, 300, 1300) * np.sin(np.pi * time_axis(rush_len) / rush_len) ** 0.7
    lay(out, rush, 0, 0.16, wrap=False)
    when = rush_len - 0.15
    base = rng.uniform(170, 240)
    for i in range(int(rng.integers(3, 6))):
        knock = ringing([base, base * 2.32, base * 3.9, base * 5.8], [0.16, 0.12, 0.07, 0.04], [1.0, 0.8, 0.5, 0.3], 0.7, rng)
        lay(out, knock, samples(when), 0.8 ** i * rng.uniform(0.7, 1.0), wrap=False)
        when += rng.uniform(0.09, 0.26) * (1 + 0.2 * i)
    return finish(through(out, rng, wall(900), loop=False, wet=0.5))


def steps_overhead(rng: np.random.Generator) -> np.ndarray:
    """Somebody upstairs crosses their floor, heel then toe, and stops."""
    count = int(rng.integers(5, 10))
    out = np.zeros(samples(count * 0.62 + 1.0))
    when = 0.05
    for i in range(count):
        near = 0.45 + 0.55 * np.sin(np.pi * (i + 0.7) / (count + 0.4))
        for offset, strength in ((0.0, 1.0), (rng.uniform(0.09, 0.13), 0.42)):
            thud = ringing([64, 103, 158, 236, 352], [0.08, 0.07, 0.055, 0.04, 0.025],
                           np.array([0.8, 1.0, 0.9, 0.7, 0.5]) * rng.uniform(0.8, 1.2, 5), 0.4, rng)
            push = np.convolve(soft_pulse(0.005), thud)
            lay(out, unit(push), samples(when + offset), near * strength * rng.uniform(0.85, 1.1), wrap=False)
        when += rng.uniform(0.5, 0.6)
    return finish(through(out, rng, wall(480), loop=False, wet=0.35))


def door_down_hall(rng: np.random.Generator) -> np.ndarray:
    """A neighbor's door shuts down the hall: latch, slam, and the hallway holding on to it."""
    out = np.zeros(samples(1.2))
    latch = ringing([1450, 2300, 3300], [0.02, 0.014, 0.008], [1.0, 0.7, 0.4], 0.15, rng)
    lay(out, latch, samples(0.03), 0.16, wrap=False)
    slam = ringing([61, 97, 148, 226, 340, 520], [0.16, 0.13, 0.1, 0.07, 0.045, 0.03], [1.0, 0.95, 0.7, 0.5, 0.35, 0.2], 0.9, rng)
    lay(out, unit(np.convolve(soft_pulse(rng.uniform(0.0022, 0.0034)), slam)), samples(rng.uniform(0.09, 0.14)), 1.0, wrap=False)
    lay(out, latch, samples(0.17), 0.12, wrap=False)
    hall = in_space(out, tail_response(rng, rng.uniform(1.3, 1.7), 80, 2200, 0.02), 0.65, loop=False)
    return finish(filtered(hall, wall(950)))


def creak(rng: np.random.Generator) -> np.ndarray:
    """The old building settling at night: wood that sticks and slips, slowly."""
    seconds = rng.uniform(0.7, 1.4)
    t = time_axis(seconds)
    rate = rng.uniform(24, 34) * (1 + rng.uniform(0.4, 1.1) * np.sin(np.pi * t / seconds)) * (1 + 0.1 * np.sin(2 * np.pi * 3.1 * t))
    slips = np.nonzero(np.diff(np.floor(np.cumsum(rate) / SR)) > 0)[0]
    hits = np.zeros_like(t)
    hits[slips] = rng.uniform(0.4, 1.0, len(slips)) * np.sin(np.pi * t[slips] / seconds) ** 0.6
    base = rng.uniform(260, 380)
    wood = ringing([base, base * 1.72, base * 2.6, base * 4.1], [0.02, 0.014, 0.01, 0.006], [1.0, 0.8, 0.55, 0.3], 0.1, rng)
    out = np.convolve(hits, wood)
    return finish(through(out, rng, band(90, 2200, 1), loop=False, wet=0.5, rt60=0.5))


def dog_far(rng: np.random.Generator) -> np.ndarray:
    """A dog barking a few streets away."""
    out = np.zeros(samples(4.5))
    when, base = 0.05, rng.uniform(360, 470)
    for _ in range(int(rng.integers(3, 6))):
        length = rng.uniform(0.13, 0.19)
        t = time_axis(length)
        pitch = base * (1.25 - 0.55 * t / length) * rng.uniform(0.96, 1.05)
        phase = 2 * np.pi * np.cumsum(pitch) / SR
        voice = sum(a * np.sin(h * phase) for h, a in [(1, 1.0), (2, 0.8), (3, 0.6), (4, 0.35), (5, 0.2)])
        bark = (voice + 0.5 * noise(rng, length, 500, 2500)) * np.sin(np.pi * np.sqrt(t / length)) ** 1.2
        lay(out, bark, samples(when), rng.uniform(0.7, 1.0), wrap=False)
        when += rng.choice([rng.uniform(0.28, 0.4), rng.uniform(0.7, 1.0)])
    for delay, gain in ((0.13, 0.35), (0.24, 0.25), (0.39, 0.15)):      # off the buildings across the street
        lay(out, out.copy(), samples(delay), gain, wrap=False)
    street = in_space(out, tail_response(rng, 1.4, 200, 1800, 0.05), 0.5, loop=False)
    return finish(filtered(street, window(700)))


def siren_far(rng: np.random.Generator) -> np.ndarray:
    """A siren crossing the city a long way off. It isn't coming here. This time."""
    seconds = rng.uniform(13, 17)
    t = time_axis(seconds)
    period = rng.uniform(4.2, 5.0)
    sweep = 0.5 - 0.5 * np.cos(2 * np.pi * t / period)
    pitch = 560 + 640 * sweep ** 0.8
    phase = 2 * np.pi * np.cumsum(pitch) / SR
    horn = np.sin(phase) + 0.35 * np.sin(2 * phase) + 0.25 * np.sin(3 * phase)
    air = 10 ** (3.0 * np.interp(t, np.linspace(0, seconds, 40), rng.standard_normal(40)) / 20)   # the wind carries it
    horn *= np.sin(np.pi * t / seconds) ** 1.6 * air
    city = in_space(horn, tail_response(rng, 2.6, 250, 1300, 0.15), 0.9, loop=False)
    return finish(filtered(city, window(520)))


def thunder_far(rng: np.random.Generator) -> np.ndarray:
    """Thunder on the far side of town, rolling."""
    seconds = 9.0
    out = np.zeros(samples(seconds))
    for i in range(int(rng.integers(6, 10))):
        length = rng.uniform(1.4, 3.6)
        t = time_axis(length)
        roll = noise(rng, length, 28, rng.uniform(80, 190), 2) * np.clip(t / rng.uniform(0.08, 0.5), 0, 1) * np.exp(-t / (length / 3.2))
        lay(out, roll, samples(0.05 if i == 0 else rng.uniform(0.2, 4.2)), rng.uniform(0.4, 1.0), wrap=False)
    return finish(filtered(out, shaped(window(420), band(30, None, 2))))


def patrol_pass(rng: np.random.Generator) -> np.ndarray:
    """The first close call (#217): a car comes up the street, slows, waits under the window, and moves on."""
    seconds = 17.0
    t = time_axis(seconds)
    wait = rng.uniform(8.2, 9.4)
    speed = np.interp(t, [0, 3.0, 5.0, 5.6, wait, wait + 1.4, wait + 1.9, seconds], [24, 19, 12, 11, 11, 25, 19, 30])
    near = np.interp(t, [0, 2.5, 4.8, 5.6, wait, wait + 2.0, wait + 5.0, seconds], [0.0, 0.25, 0.9, 1.0, 1.0, 0.7, 0.16, 0.0])
    motor = even(engine(rng, speed, 0.6)) * near
    rolling = np.interp(t, [0, 3.2, 5.2, 5.6, wait + 0.4, wait + 2.0, wait + 5.0, seconds], [0, 0.55, 0.3, 0, 0, 0.5, 0.15, 0])
    out = motor + 0.7 * noise(rng, seconds, 260, 1500) * rolling
    lay(out, police_radio_voice(rng, rng.uniform(0.9, 1.4), rng.choice([120.0, 185.0])), samples(6.3), 0.55, wrap=False)
    return finish(through(out, rng, window(800), loop=False, wet=0.3))


def police_radio(rng: np.random.Generator) -> np.ndarray:
    """A police radio on the other side of your door. Nothing it says can be made out."""
    voice = police_radio_voice(rng, rng.uniform(0.9, 1.7), rng.uniform(110, 200))
    hall = in_space(voice, tail_response(rng, 1.1, 200, 3000, 0.02), 0.4, loop=False)
    return finish(filtered(hall, band(200, 2200, 1)))


# ---------------------------------------------------------------------------
# What to make
# ---------------------------------------------------------------------------

def catalog() -> list[dict]:
    items = []

    def add(name, maker, seed, notes, what, loop=False):
        folder = "Audio/Ambience" if loop else "Audio/Spots"
        items.append({"path": f"{folder}/{name}.wav", "maker": maker, "seed": seed, "loop": loop, "average": loop,
                      "kind": "Ambience" if loop else "Sound", "what": what, "notes": notes, "tool": TOOL_NAME,
                      "recipe": RECIPE_VERSION, "date": RECIPE_DATE})

    def loops(name, maker, seed, notes, what):
        add(f"SW_Amb_{name}_Loop", maker, seed, notes, what, loop=True)

    def takes(name, count, maker, seed, notes, what):
        for i in range(count):
            add(f"SW_Spot_{name}_{i + 1:02d}", maker, seed + i, notes, what)

    loops("RoomTone", room_tone, 2000, "Version 1. The studio (#260)", "The studio with nothing happening: still air, a trace of mains")
    loops("LampHum", lamp_hum, 2001, "Version 1. The lamp (#267), the first ten minutes", "The starter grow lamp's driver humming")
    loops("Hallway", hallway, 2002, "Version 1. The hallway outside 4B (#256)", "Tube light buzzing in the fourth-floor hallway")
    loops("BuildingDay", building_day, 2003, "Version 1. The Halcyon by day (#263)", "The building by day: a vent, water below, one far voice")
    loops("BuildingEvening", building_evening, 2004, "Version 1. The Halcyon in the evening (#263)", "Neighbors in the evening: a TV, two people talking, dishes, all through walls")
    loops("BuildingNight", building_night, 2005, "Version 1. The Halcyon at night (#263)", "The building at 3 a.m.: its low note and air in the pipes")
    loops("StreetDay", street_day, 2006, "Version 1. The window by day (#263)", "Traffic, passing cars and sparrows through a shut window")
    loops("StreetNight", street_night, 2007, "Version 1. The window at night (#263)", "A far highway and a rare car through a shut window")
    loops("DoreenPodcast", doreen_podcast, 2010, "Version 2. The neighbor (#165)", "Doreen's podcast through her door: a calm voice with no words in it")
    loops("FanHum", fan_hum, 2011, "Version 2. The small fan (#14)", "A small clip fan running")
    loops("PatrolIdle", patrol_idle, 2012, "Version 2. A patrol car across the road (#257)", "A parked car idling below the window, its radio unreadable")
    loops("Fridge", fridge, 2020, "Version 5. The fridge (#168)", "An old fridge with its compressor running")
    loops("RainLight", rain_light, 2021, "Version 5. The street outside (#264)", "Light rain on the window, drops on the sill")
    loops("RainHeavy", rain_heavy, 2022, "Version 5. The street outside (#264)", "A downpour on the window, a gutter running over")
    loops("Wind", wind, 2023, "Version 5. The street outside (#264)", "Wind in the gap of an old window frame")
    loops("Outage", outage, 2024, "Version 5. A power outage (#298)", "The studio with the power out: the hum is gone")

    takes("Pipes", 3, pipes, 2100, "Version 1. The Halcyon", "Pipes knocking in the wall after a tap shuts")
    takes("StepsOverhead", 3, steps_overhead, 2110, "Version 1. The Halcyon", "Somebody upstairs crossing their floor")
    takes("DoorDownHall", 2, door_down_hall, 2120, "Version 1. The Halcyon", "A neighbor's door shutting down the hall")
    takes("Creak", 3, creak, 2130, "Version 1. The Halcyon", "The old building settling at night")
    takes("DogFar", 2, dog_far, 2140, "Version 1. The street", "A dog barking a few streets away")
    takes("PatrolPass", 2, patrol_pass, 2150, "Version 2. The first close call (#217)", "A patrol car slows under the window, waits, and moves on")
    takes("PoliceRadio", 2, police_radio, 2160, "Version 2. The police knock (#273)", "A police radio crackling outside the door, unreadable")
    takes("SirenFar", 2, siren_far, 2170, "Version 5. The street outside (#264)", "A siren a long way off, crossing the city")
    takes("ThunderFar", 3, thunder_far, 2180, "Version 5. The street outside (#264)", "Thunder on the far side of town")
    return items


if __name__ == "__main__":
    make_backgrounds(catalog(), TOOL_NAME, sys.argv[1] if len(sys.argv) > 1 else None)
