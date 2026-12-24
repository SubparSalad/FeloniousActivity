#!/usr/bin/env python3
"""Make version one's placeholder sounds from code, for free.

Version one of the one-room demo needs seven sounds (idea #277): the phone
buzz, pouring water, snipping, the scale, sealing a bag, the knock and counting
cash. This script builds each one from small physical models instead of
recordings or a paid generator: a motor rattling a phone on a table, water
bubbles, metal and wood that ring when struck, and paper that snaps. The
results cost nothing, belong to the project, and come out the same every run.

They are placeholders for the fun check. Better takes can come from ElevenLabs
later, with the prompts in SourceArt/prompts/version-one-sounds.md.

Run it from the repository root (it works in fish too):

    python Tools/make-placeholder-sounds.py
    python Tools/make-placeholder-sounds.py Knock     (only the files with Knock in their name)

It needs numpy: sudo pacman -S python-numpy

It writes 48 kHz, 16-bit mono WAV files under SourceArt/, in folders that match
Content/FeloniousActivity/, levels them all to the same loudness, prints a
table of what it made, and updates its rows in SourceArt/asset-log.csv.
"""

from __future__ import annotations

import sys

import numpy as np

from soundkit import (SR, band, bill_flick, bubble, bubbles, convolve, creak, door_knock, fade, filtered,
                      formant_filter, grains, in_room, latch_click, make_effects, metal_tick, noise, place,
                      ringing, rung, samples, smooth_curve, soft_pulse, time_axis, trim_silence, unit)

RECIPE_VERSION = "1"        # bump when a recipe changes, so the asset log shows it
RECIPE_DATE = "2026-12-21"  # the date this recipe version was written
TOOL_NAME = "Tools/make-placeholder-sounds.py"


# ---------------------------------------------------------------------------
# The sounds
# ---------------------------------------------------------------------------

def phone_buzz(rng: np.random.Generator) -> np.ndarray:
    """A phone vibrating on a wooden table: two buzzes, like a text arriving.

    A small motor spins up, rattles the phone against the table once per turn,
    and spins down. The table and the phone's case ring with each rattle.
    """
    motor_hz = 182 * rng.uniform(0.97, 1.03)
    first = rng.uniform(0.38, 0.44)
    gap = rng.uniform(0.22, 0.28)
    pattern = [(0.02, first), (0.02 + first + gap, first)]
    seconds = pattern[-1][0] + first + 0.25
    t = time_axis(seconds)

    speed = np.zeros_like(t)
    for start, length in pattern:
        local = t - start
        spin_up = np.clip(local / 0.045, 0, 1)
        spin_down = np.clip(1 - (local - length) / 0.08, 0, 1)
        speed = np.maximum(speed, np.where(local < 0, 0, np.minimum(spin_up, spin_down)))

    wobble = 1 + 0.012 * filtered(rng.standard_normal(len(t)), band(None, 12, 1)) / 0.1
    freq = motor_hz * (0.55 + 0.45 * speed) * np.clip(wobble, 0.95, 1.05)
    phase = 2 * np.pi * np.cumsum(freq) / SR
    strength = speed ** 1.5

    hum = strength * (np.sin(phase) + 0.4 * np.sin(2 * phase + 0.5) + 0.2 * np.sin(3 * phase + 1.3))
    hum = np.tanh(1.6 * hum)

    turns = np.nonzero(np.diff(np.floor(phase / (2 * np.pi))) > 0)[0]
    taps = np.zeros_like(t)
    taps[turns] = strength[turns] * rng.uniform(0.6, 1.3, len(turns))
    table = ringing([121, 243, 402, 617, 948, 1490, 2310, 3420],
                    [0.05, 0.045, 0.035, 0.028, 0.02, 0.014, 0.009, 0.006],
                    [1.0, 0.85, 0.7, 0.55, 0.45, 0.35, 0.25, 0.18], 0.12, rng)
    case = ringing([1870, 2760, 4120, 5630], [0.006, 0.005, 0.004, 0.003],
                   [0.8, 0.6, 0.45, 0.3], 0.12, rng)
    rattle = convolve(taps, table + 0.7 * case)[: len(t)]

    mix = 0.25 * hum / (np.max(np.abs(hum)) + 1e-9) + rattle / (np.max(np.abs(rattle)) + 1e-9)
    return fade(trim_silence(in_room(mix, rng, wet=0.1, rt60=0.25)), 0.001, 0.03)


def pour_loop(rng: np.random.Generator) -> np.ndarray:
    """Water pouring steadily from a can into a pot: plays on a loop while the button is held.

    Built to loop without a seam: the noise is filtered around the loop,
    the wobble repeats exactly, and bubbles near the end wrap to the start.
    """
    seconds = 4.0
    t = time_axis(seconds)
    stream = filtered(rng.standard_normal(len(t)), band(380, 5200, 1), circular=True)
    stream /= np.sqrt(np.mean(stream ** 2))
    wobble = np.ones_like(t)
    for cycles in (13, 19, 29, 37):                   # whole cycles per loop, so it repeats exactly
        wobble += 0.12 * np.sin(2 * np.pi * cycles / seconds * t + rng.uniform(0, 2 * np.pi))
    stream *= wobble

    water = np.zeros_like(t)
    bubbles(rng, water, rate=95, start_s=0, end_s=seconds, wrap=True)
    water /= np.sqrt(np.mean(water ** 2)) + 1e-12

    soil = filtered(rng.standard_normal(len(t)), band(150, 700, 1), circular=True)
    soil /= np.sqrt(np.mean(soil ** 2))

    mix = 0.45 * stream + 0.75 * water + 0.25 * soil
    return in_room(mix, rng, wet=0.08, rt60=0.25, loop=True)


def pour_start(rng: np.random.Generator) -> np.ndarray:
    """The first splash when the stream hits the soil. Plays on top of the loop as it fades in."""
    seconds = 0.6
    t = time_axis(seconds)
    track = np.zeros_like(t)
    splash = noise(rng, 0.05, 200, 2500) * np.exp(-time_axis(0.05) / 0.012)
    place(track, splash, 0.0, 0.6)
    bubbles(rng, track, rate=260, start_s=0.0, end_s=0.25, radius=(2.0, 6.5), rise=(0.2, 0.9))
    track *= np.exp(-t / 0.28)
    return fade(trim_silence(in_room(track, rng, wet=0.1, rt60=0.25)), 0.0005, 0.05)


def pour_stop(rng: np.random.Generator) -> np.ndarray:
    """The last drips after the stream stops. Plays as the loop fades out."""
    seconds = 1.3
    t = time_axis(seconds)
    track = np.zeros_like(t)
    tail = noise(rng, 0.2, 380, 5200) * np.linspace(1, 0, samples(0.2)) ** 2
    place(track, tail, 0.0, 0.35)
    bubbles(rng, track, rate=120, start_s=0.0, end_s=0.15, gain=0.6)
    when = 0.18
    for i in range(int(rng.integers(4, 7))):
        drip = bubble(rng, rng.uniform(1.4, 2.6), rng.uniform(1.0, 2.2), 1.0 - 0.12 * i)
        place(track, drip, when)
        when += rng.uniform(0.12, 0.22) * (1 + 0.25 * i)
        if when > seconds - 0.12:
            break
    return fade(trim_silence(in_room(track, rng, wet=0.1, rt60=0.25)), 0.0005, 0.05)


def snip(rng: np.random.Generator) -> np.ndarray:
    """Small trimming scissors cutting a plant stem: a blade slide, a soft crunch, a metal click."""
    seconds = 0.3
    t = time_axis(seconds)
    close_at = rng.uniform(0.055, 0.08)
    track = np.zeros_like(t)

    slide_len = rng.uniform(0.035, 0.05)
    slide = noise(rng, slide_len, 2600, 9500) * np.linspace(0, 1, samples(slide_len)) ** 2
    place(track, slide, close_at - slide_len, 0.22)

    crunch_len = 0.012
    crunch = noise(rng, crunch_len, 700, 3800) * np.hanning(samples(crunch_len))
    place(track, crunch, close_at - crunch_len, 0.45)
    for _ in range(int(rng.integers(3, 7))):
        tick = noise(rng, 0.0015, 1500, 7000) * np.hanning(samples(0.0015))
        place(track, tick, close_at - rng.uniform(0.0, crunch_len), rng.uniform(0.2, 0.5))

    spread = rng.uniform(0.97, 1.03)
    metal = ringing([2950 * spread, 4420 * spread, 6080 * spread, 7930 * spread, 10300 * spread],
                    [0.032, 0.024, 0.017, 0.012, 0.008], [0.55, 1.0, 0.75, 0.5, 0.3], 0.15, rng)
    click = noise(rng, 0.001, 3000, None) * np.hanning(samples(0.001))
    place(track, metal, close_at, 0.5)
    place(track, click, close_at, 0.8)
    return fade(trim_silence(in_room(track, rng, wet=0.07, rt60=0.22)), 0.001, 0.02)


def scale_tap(rng: np.random.Generator) -> np.ndarray:
    """Buds set down on a pocket scale's metal platform: a light tap and a dry rustle."""
    track = np.zeros(samples(0.25))
    hit = soft_pulse(rng.uniform(0.004, 0.007))
    spread = rng.uniform(0.96, 1.04)
    plate = ringing([540 * spread, 1210 * spread, 2080 * spread, 3350 * spread, 4900 * spread],
                    [0.018, 0.013, 0.009, 0.006, 0.004], [0.8, 1.0, 0.7, 0.45, 0.25], 0.1, rng)
    place(track, unit(convolve(hit, plate)), 0.005)
    rustle_len = rng.uniform(0.03, 0.05)
    rustle = noise(rng, rustle_len, 1500, 6500) * np.exp(-time_axis(rustle_len) / 0.012)
    place(track, rustle, 0.004, 0.35)
    return fade(trim_silence(in_room(track, rng, wet=0.06, rt60=0.22)), 0.0005, 0.02)


def scale_beep(rng: np.random.Generator) -> np.ndarray:
    """The scale's short electronic beep, for the tare button or a settled reading."""
    seconds = 0.11
    t = time_axis(seconds)
    f = 2900.0
    tone = np.sin(2 * np.pi * f * t) + 0.22 * np.sin(2 * np.pi * 3 * f * t) + 0.08 * np.sin(2 * np.pi * 5 * f * t)
    tone = fade(tone, 0.003, 0.012)
    return fade(trim_silence(in_room(np.pad(tone, (samples(0.003), 0)), rng, wet=0.05, rt60=0.2)), 0.0005, 0.01)


def bag_seal(rng: np.random.Generator) -> np.ndarray:
    """Fingers running along a zip bag's seal: a quick run of tiny plastic clicks."""
    run = rng.uniform(0.38, 0.55)
    seconds = run + 0.2
    t = time_axis(seconds)
    peak_rate = rng.uniform(260, 380)
    rate = peak_rate * np.clip(np.sin(np.pi * np.clip(t / run, 0, 1)), 0, 1) ** 0.6
    clicks = np.nonzero(np.diff(np.floor(np.cumsum(rate) / SR)) > 0)[0]
    taps = np.zeros_like(t)
    taps[clicks] = rng.uniform(0.35, 1.0, len(clicks)) * (0.6 + 0.4 * rate[clicks] / peak_rate)
    tooth = ringing([2600, 4300, 6900], [0.0018, 0.0012, 0.0008], [0.7, 1.0, 0.6], 0.012, rng)
    zipper = convolve(taps, tooth)[: len(t)]

    friction = noise(rng, seconds, 800, 4200) * np.clip(np.sin(np.pi * np.clip(t / run, 0, 1)), 0, 1) ** 0.5
    crinkle = np.zeros_like(t)
    for when in rng.uniform(0, run, rng.poisson(30 * run)):
        length = rng.uniform(0.002, 0.005)
        place(crinkle, noise(rng, length, 1000, 7000) * np.hanning(samples(length)), when, rng.uniform(0.2, 0.6))
    finish = ringing([2400, 3900, 6100], [0.004, 0.003, 0.002], [1.0, 0.8, 0.5], 0.02, rng)
    place(zipper, finish, run, 0.9)

    mix = zipper / (np.max(np.abs(zipper)) + 1e-9) + 0.06 * friction + 0.35 * crinkle
    return fade(trim_silence(in_room(mix, rng, wet=0.07, rt60=0.22)), 0.001, 0.03)


# Each regular knocks their own way (from the demo script). Times in seconds, strength 0 to 1.
KNOCKS = {
    # "Knock knock. Knock." Lenny's signature knock: heavy and unhurried.
    "Lenny": {"hits": [(0.0, 0.85), (0.17, 0.8), (0.6, 1.0)], "jitter": 0.012, "contact": 0.0042},
    # "i'll knock like a normal person": three quick ones, a little rushed.
    "Kai": {"hits": [(0.0, 0.72), (0.145, 0.76), (0.285, 0.82)], "jitter": 0.012, "contact": 0.0032},
    # Exactly on time, checking her watch: three crisp knocks, evenly spaced.
    "Nadia": {"hits": [(0.0, 0.68), (0.26, 0.68), (0.52, 0.68)], "jitter": 0.002, "contact": 0.0024},
    # Anyone without a knock of their own.
    "Generic": {"hits": [(0.0, 0.75), (0.2, 0.75), (0.4, 0.8)], "jitter": 0.01, "contact": 0.0033},
}


def knock(rng: np.random.Generator, who: str) -> np.ndarray:
    """Knuckles on a hollow apartment door, heard from inside the studio."""
    return door_knock(rng, **KNOCKS[who])


def cash_count(rng: np.random.Generator) -> np.ndarray:
    """Counting a short stack of bills by hand, then squaring the stack on the table."""
    bills = int(rng.integers(7, 11))
    track = np.zeros(samples(0.2 * bills + 0.6))
    when = 0.02
    for i in range(bills):
        place(track, bill_flick(rng, rng.uniform(0.75, 1.0)), when)
        when += rng.uniform(0.13, 0.19) * (1 - 0.015 * i)
    tap = unit(convolve(soft_pulse(0.006), ringing([140, 320, 650], [0.03, 0.02, 0.01], [1.0, 0.6, 0.3], 0.1, rng)))
    place(track, tap, when + 0.12, 0.8)
    place(track, noise(rng, 0.03, 800, 5000) * np.hanning(samples(0.03)), when + 0.115, 0.15)
    return fade(trim_silence(in_room(track, rng, wet=0.08, rt60=0.25)), 0.001, 0.03)


def cash_take(rng: np.random.Generator) -> np.ndarray:
    """Taking folded cash through the door gap: a short paper rustle."""
    seconds = rng.uniform(0.35, 0.5)
    t = time_axis(seconds)
    shape = np.sin(np.pi * t / seconds) ** 1.5
    track = np.zeros_like(t)
    for when in rng.uniform(0, seconds, rng.poisson(160 * seconds)):
        length = rng.uniform(0.002, 0.008)
        grain = noise(rng, length, 900, 7000) * np.hanning(samples(length))
        place(track, grain, when, rng.uniform(0.2, 1.0) * shape[min(len(t) - 1, samples(when))])
    track += 0.08 * noise(rng, seconds, 500, 3000) * shape
    return fade(trim_silence(in_room(track, rng, wet=0.08, rt60=0.25)), 0.002, 0.04)


# --- The first ten minutes (docs/demo/first-ten-minutes.md): the closet, planting, the sprout,
# --- the overflow, the door chain, the front door and Ash's yawn.

def closet_creak(rng: np.random.Generator, seconds: float) -> np.ndarray:
    """The closet door creaking open. The short one is the nudge; the long one is a full swing."""
    track = np.zeros(samples(seconds + 0.4))
    place(track, creak(rng, seconds, (55, 160 if seconds > 0.8 else 120)), 0.01)
    if seconds > 0.8:                                               # a full swing ends against its stop
        stop = unit(convolve(soft_pulse(0.006), rung([120, 210, 340], [0.05, 0.035, 0.02], [1.0, 0.6, 0.35], rng)))
        place(track, stop, seconds + 0.01, 0.35)
    return fade(trim_silence(in_room(track, rng, wet=0.14, rt60=0.3)), 0.002, 0.04)


def soil_pour(rng: np.random.Generator) -> np.ndarray:
    """Potting mix poured from the bag into the pot: a rush of soil, then a couple of shakes."""
    seconds = 1.9
    t = time_axis(seconds)
    flow = np.clip(t / 0.25, 0, 1) * np.clip((1.35 - t) / 0.3, 0, 1)
    flow *= 1 + 0.3 * smooth_curve(rng, seconds, 4)
    flow = np.clip(flow, 0, None)
    rush = grains(rng, seconds, 2600, flow, 250, 4200)
    thump = noise(rng, seconds, 60, 350) * flow                       # soil landing on soil
    track = unit(rush) + 0.35 * unit(thump)
    for when in (1.48, 1.66):                                         # two shakes of the nearly empty bag
        shake = np.exp(-time_axis(0.12) / 0.03)
        place(track, unit(grains(rng, 0.12, 2200, shake, 300, 4500)), when, 0.5)
    crinkle = np.zeros_like(t)
    for when in rng.uniform(0.0, 1.8, 18):
        length = rng.uniform(0.002, 0.006)
        place(crinkle, noise(rng, length, 1200, 7000) * np.hanning(samples(length)), when, rng.uniform(0.1, 0.35))
    return fade(trim_silence(in_room(track + crinkle, rng, wet=0.1, rt60=0.25)), 0.01, 0.05)


def soil_bag_slump(rng: np.random.Generator) -> np.ndarray:
    """The soil bag slumping over on the shelf: a soft thump and a settling of soil (a nudge)."""
    track = np.zeros(samples(0.6))
    thump = unit(convolve(soft_pulse(0.018), rung([85, 150, 260], [0.04, 0.03, 0.02], [1.0, 0.5, 0.25], rng)))
    place(track, thump, 0.02, 1.0)
    settle = np.exp(-time_axis(0.35) / 0.08)
    place(track, unit(grains(rng, 0.35, 1500, settle, 250, 3500)), 0.03, 0.4)
    for when in rng.uniform(0.0, 0.25, 6):
        place(track, noise(rng, 0.004, 1200, 6000) * np.hanning(samples(0.004)), when, 0.2)
    return fade(trim_silence(in_room(track, rng, wet=0.1, rt60=0.25)), 0.002, 0.04)


def seed_pat(rng: np.random.Generator) -> np.ndarray:
    """A fingertip pressing a seed in and patting the soil over it: two soft pats."""
    track = np.zeros(samples(0.6))
    for when, strength in ((0.02, 1.0), (0.2 + rng.uniform(-0.02, 0.02), 0.7)):
        pat = noise(rng, 0.06, 50, 600) * np.exp(-time_axis(0.06) / 0.012)
        crumble = unit(grains(rng, 0.05, 1800, np.exp(-time_axis(0.05) / 0.015), 500, 4000))
        place(track, unit(pat), when, strength)
        place(track, crumble, when + 0.002, 0.25 * strength)
    return fade(trim_silence(in_room(track, rng, wet=0.08, rt60=0.25)), 0.002, 0.04)


def seed_packet_rattle(rng: np.random.Generator) -> np.ndarray:
    """The seed packet sliding on the shelf and rattling (a nudge)."""
    seconds = 0.55
    t = time_axis(seconds)
    slide = noise(rng, 0.25, 900, 5000) * np.sin(np.pi * time_axis(0.25) / 0.25) ** 2
    track = np.zeros_like(t)
    place(track, slide, 0.0, 0.3)
    shake = np.zeros_like(t)
    for start in (0.04, 0.2, 0.33):                                   # three little jolts of seeds
        local = np.clip((t - start) / 0.004, 0, 1) * np.exp(-np.clip(t - start, 0, None) / 0.035)
        shake = np.maximum(shake, local)
    seeds = grains(rng, seconds, 700, shake, 2500, 9000)
    return fade(trim_silence(in_room(track + unit(seeds), rng, wet=0.08, rt60=0.25)), 0.002, 0.04)


def sprout_crack(rng: np.random.Generator) -> np.ndarray:
    """Two leaves pushing up through the soil: a few small cracks and a crumble."""
    track = np.zeros(samples(0.6))
    when = 0.02
    for i in range(int(rng.integers(3, 6))):
        length = rng.uniform(0.003, 0.008)
        crack = noise(rng, length, 900, 6500) * np.exp(-time_axis(length) / (length / 3))
        place(track, crack, when, 1.0 - 0.12 * i)
        when += rng.uniform(0.025, 0.06) * (1 - 0.1 * i)
    crumble = unit(grains(rng, 0.25, 1200, np.exp(-time_axis(0.25) / 0.07), 400, 3500))
    place(track, crumble, 0.03, 0.35)
    lift = unit(noise(rng, 0.05, 80, 400) * np.hanning(samples(0.05)))
    place(track, lift, 0.02, 0.25)
    return fade(trim_silence(in_room(track, rng, wet=0.08, rt60=0.25)), 0.001, 0.04)


def drip(rng: np.random.Generator, into_puddle: bool) -> np.ndarray:
    """One drop of water: a plink as it hits water, or a small splat on a hard floor."""
    track = np.zeros(samples(0.15))
    place(track, bubble(rng, rng.uniform(1.3, 2.4), rng.uniform(1.2, 2.4), 1.0), 0.003)
    splat = noise(rng, 0.004, 2000, 8000) * np.hanning(samples(0.004))
    place(track, splat, 0.0, 0.35 if into_puddle else 0.8)
    return track


def overflow_drip(rng: np.random.Generator) -> np.ndarray:
    """Water running out of the bottom of a full pot and dripping into a puddle on the closet floor."""
    seconds = 2.4
    track = np.zeros(samples(seconds))
    trickle = noise(rng, 0.8, 500, 4000) * np.linspace(1, 0, samples(0.8)) ** 1.5
    place(track, trickle, 0.0, 0.1)
    bubbles(rng, track, rate=40, start_s=0.0, end_s=0.6, radius=(1.0, 2.5), rise=(0.5, 1.5), gain=0.35)
    when, gap = 0.05, 0.12
    while when < seconds - 0.2:
        place(track, drip(rng, into_puddle=when > 0.3), when, rng.uniform(0.6, 1.0))
        when += gap * rng.uniform(0.8, 1.25)
        gap *= 1.35                                                   # slowing as the pot stops draining
    return fade(trim_silence(in_room(track, rng, wet=0.12, rt60=0.25)), 0.002, 0.05)


def can_drip(rng: np.random.Generator) -> np.ndarray:
    """A single drop falling from the watering can's spout: plink (a nudge)."""
    track = np.zeros(samples(0.3))
    place(track, drip(rng, into_puddle=True), 0.01)
    return fade(trim_silence(in_room(track, rng, wet=0.12, rt60=0.25)), 0.001, 0.03)


def chain_clank(rng: np.random.Generator) -> np.ndarray:
    """The front door yanked open until the chain stops it: links rattle, then a hard clank."""
    track = np.zeros(samples(0.9))
    for when in np.sort(rng.uniform(0.0, 0.09, 7)):                   # the slack chain lifting
        place(track, metal_tick(rng, rng.uniform(0.9, 1.15)), when, rng.uniform(0.15, 0.45))
    taut = 0.11
    clank = rung([1180, 2060, 3420, 5150, 7900], [0.09, 0.07, 0.05, 0.03, 0.02], [0.7, 1.0, 0.85, 0.6, 0.35], rng)
    place(track, unit(convolve(soft_pulse(0.0012), clank)), taut, 1.0)
    door = unit(convolve(soft_pulse(0.004), rung([78, 131, 187, 246, 334], [0.07, 0.06, 0.05, 0.04, 0.03],
                                                 [1.0, 0.8, 0.7, 0.5, 0.4], rng)))
    place(track, door, taut, 0.55)
    for when in taut + np.sort(rng.uniform(0.04, 0.22, 4)):           # the links settling
        place(track, metal_tick(rng), when, rng.uniform(0.08, 0.2))
    return fade(trim_silence(in_room(track, rng, wet=0.15, rt60=0.35)), 0.001, 0.05)


def lamp_chain_notch(rng: np.random.Generator) -> np.ndarray:
    """The lamp moved one notch on its chain: links sliding over the hook, one seating with a click,
    and the lamp's metal shade ringing faintly as it settles."""
    track = np.zeros(samples(1.0))
    slide_end = rng.uniform(0.05, 0.08)
    for when in np.sort(rng.uniform(0.0, slide_end, int(rng.integers(3, 6)))):
        place(track, metal_tick(rng, rng.uniform(1.0, 1.25)), when, rng.uniform(0.1, 0.25))
    place(track, metal_tick(rng, 0.8), slide_end + 0.01, 1.0)
    shade = rung([410, 690, 1130, 1720], [0.12, 0.09, 0.06, 0.04], [1.0, 0.7, 0.45, 0.3], rng)
    place(track, unit(convolve(soft_pulse(0.002), shade)), slide_end + 0.012, 0.18)
    return fade(trim_silence(in_room(track, rng, wet=0.1, rt60=0.25)), 0.001, 0.04)


def door_open(rng: np.random.Generator) -> np.ndarray:
    """The front door opening: the handle and latch, a little air, and a short hinge creak."""
    track = np.zeros(samples(1.0))
    place(track, latch_click(rng), 0.02, 0.8)
    air = noise(rng, 0.45, 90, 900) * np.sin(np.pi * time_axis(0.45) / 0.45) ** 2
    place(track, air, 0.12, 0.25)
    place(track, creak(rng, 0.4, (70, 140)), 0.16, 0.45)
    return fade(trim_silence(in_room(track, rng, wet=0.15, rt60=0.35)), 0.001, 0.05)


def door_rattle(rng: np.random.Generator) -> np.ndarray:
    """The front door shaking in its frame after a hard knock: the loose latch chatters in its plate.

    The bolt bounces like a dropped coin: each tick a little softer and a little sooner than the last.
    """
    track = np.zeros(samples(0.5))
    panel = unit(convolve(soft_pulse(0.008), rung([78, 131, 187, 246], [0.05, 0.04, 0.035, 0.03],
                                                  [1.0, 0.7, 0.5, 0.35], rng)))
    place(track, panel, 0.0, 0.35)
    when, gap, strength = 0.004, rng.uniform(0.03, 0.042), 1.0
    for _ in range(int(rng.integers(6, 9))):
        place(track, metal_tick(rng, rng.uniform(0.55, 0.65)), when, strength)
        wood = noise(rng, 0.003, 300, 2500) * np.hanning(samples(0.003))
        place(track, wood, when, 0.4 * strength)
        when += gap * rng.uniform(0.85, 1.15)
        gap *= 0.82
        strength *= rng.uniform(0.65, 0.78)
    return fade(trim_silence(in_room(track, rng, wet=0.18, rt60=0.4)), 0.001, 0.04)


def door_close(rng: np.random.Generator) -> np.ndarray:
    """The front door closing: a push of air, the slab meeting the frame, and the latch catching."""
    track = np.zeros(samples(1.0))
    air = noise(rng, 0.3, 80, 700) * np.linspace(0, 1, samples(0.3)) ** 2
    place(track, air, 0.0, 0.3)
    shut = 0.3
    slab = rung([62, 98, 131, 187, 246, 334, 455], [0.08, 0.07, 0.06, 0.05, 0.04, 0.03, 0.02],
                [1.0, 0.9, 0.8, 0.7, 0.5, 0.4, 0.3], rng)
    place(track, unit(convolve(soft_pulse(0.006), slab)), shut, 1.0)
    place(track, latch_click(rng), shut + 0.004, 0.45)
    return fade(trim_silence(in_room(track, rng, wet=0.18, rt60=0.4)), 0.001, 0.05)


def yawn(rng: np.random.Generator) -> np.ndarray:
    """Ash yawning: a long breath in with the mouth wide open, then a voiced sigh that falls away.

    A rough voice model: a buzzing source (the voice) and breath noise, shaped by three
    moving mouth resonances, from a wide-open "aah" closing to a soft "mm". Ash has no
    set gender, so the pitch sits in the middle of adult voices.
    """
    seconds = 2.3
    t = time_axis(seconds)
    inhale_end = rng.uniform(0.8, 0.95)
    out = np.clip((t - inhale_end) / (seconds - inhale_end), 0, 1)   # 0 to 1 across the sigh

    pitch = np.where(t < inhale_end, 0.0, 255 - 105 * out ** 0.8) * (1 + 0.015 * smooth_curve(rng, seconds, 5))
    phase = np.cumsum(pitch) / SR
    voice = 2 * (phase % 1.0) - 1                                     # a buzz, softened below
    voice = filtered(voice, band(None, 1800, 1))
    fall = (1 - out) * np.clip((1 - out) / 0.2, 0, 1) ** 0.5           # the sigh trails off, no hard stop
    voiced = np.where(t < inhale_end, 0.0, np.sin(np.pi * np.clip(out / 0.12, 0, 1) / 2) * fall)

    breath = noise(rng, seconds, 300, 7000)
    breath_level = np.where(t < inhale_end,
                            np.sin(np.pi / 2 * np.clip(t / inhale_end, 0, 1)) ** 1.5,
                            0.55 * (1 - out) ** 2)
    source = 0.6 * voice * voiced + 0.45 * breath * breath_level

    open_mouth = np.where(t < inhale_end, np.clip(t / 0.4, 0, 1), 1 - np.clip((out - 0.55) / 0.45, 0, 1))
    f1 = 330 + 520 * open_mouth
    f2 = 1500 - 300 * open_mouth
    f3 = 2600 - 100 * open_mouth
    shaped = (formant_filter(source, f1, np.full_like(t, 110))
              + 0.6 * formant_filter(source, f2, np.full_like(t, 140))
              + 0.3 * formant_filter(source, f3, np.full_like(t, 200)))
    shaped += 0.05 * breath * breath_level                            # a little air on top
    return fade(trim_silence(in_room(unit(shaped), rng, wet=0.08, rt60=0.25)), 0.03, 0.15)


# ---------------------------------------------------------------------------
# What to make: file, how, seed, the feature it serves, and a short description for the asset log
# ---------------------------------------------------------------------------

def catalog():
    items = []

    def add(folder, name, maker, seed, feature, what, loop=False):
        items.append({"path": f"{folder}/{name}.wav", "maker": maker, "seed": seed,
                      "feature": feature, "what": what, "loop": loop})

    for i in range(3):
        add("UI", f"SW_PhoneBuzz_{i + 1:02d}", phone_buzz, 1100 + i, "11. The phone buzzes with orders (#22)",
            "Phone vibrating twice on a wooden table")
    add("Growing", "SW_PourWater_Start", pour_start, 1200, "6. Watering by hand (#254)",
        "First splash of water into the pot (plays over the loop)")
    add("Growing", "SW_PourWater_Loop", pour_loop, 1201, "6. Watering by hand (#254)",
        "Steady pour into the pot, seamless loop while the button is held", loop=True)
    add("Growing", "SW_PourWater_Stop", pour_stop, 1202, "6. Watering by hand (#254)",
        "Last drips after pouring stops (plays as the loop fades)")
    for i in range(4):
        add("Growing", f"SW_Snip_{i + 1:02d}", snip, 1300 + i, "8. Harvest and trim by hand (#195)",
            "Trimming scissors cutting a stem")
    for i in range(3):
        add("Products", f"SW_Scale_Tap_{i + 1:02d}", scale_tap, 1400 + i, "9. The scale and the bags (#68)",
            "Buds set down on the scale's platform")
    add("Products", "SW_Scale_Beep", scale_beep, 1410, "9. The scale and the bags (#68)",
        "The scale's short beep")
    for i in range(3):
        add("Products", f"SW_BagSeal_{i + 1:02d}", bag_seal, 1500 + i, "9. The scale and the bags (#195)",
            "Pressing a zip bag closed")
    for who in KNOCKS:
        for i in range(2):
            add("Environment/Studio", f"SW_Knock_{who}_{i + 1:02d}", lambda rng, w=who: knock(rng, w),
                1600 + 10 * list(KNOCKS).index(who) + i, "12. Three regulars at the door (#256)",
                f"{who}'s knock on the front door, heard from inside")
    for i in range(3):
        add("Economy", f"SW_CashCount_{i + 1:02d}", cash_count, 1700 + i, "14. The cash jar (#258)",
            "Counting a short stack of bills")
    for i in range(2):
        add("Economy", f"SW_CashTake_{i + 1:02d}", cash_take, 1710 + i, "12. Three regulars at the door (#258)",
            "Taking folded cash through the door gap")

    # The first ten minutes: first-time feedback and the nudges for a player who stalls.
    ten = "Feedback in docs/demo/first-ten-minutes.md"
    nudge = "Nudge in docs/demo/first-ten-minutes.md"
    add("Environment/Studio", "SW_ClosetCreak_Short", lambda rng: closet_creak(rng, 0.55), 1800, f"{nudge}: the closet",
        "The closet door creaking open a few centimetres")
    add("Environment/Studio", "SW_ClosetCreak_Long", lambda rng: closet_creak(rng, 1.25), 1801, f"{ten}, beat 3",
        "The closet door swinging fully open")
    add("Growing", "SW_SoilPour", soil_pour, 1810, f"{ten}, beat 4", "Potting mix poured from the bag into the pot")
    add("Growing", "SW_SoilBagSlump", soil_bag_slump, 1811, f"{nudge}: fill the pot",
        "The soil bag slumping on the shelf")
    for i in range(2):
        add("Growing", f"SW_SeedPat_{i + 1:02d}", seed_pat, 1820 + i, f"{ten}, beat 5",
            "A fingertip patting soil over a seed")
    add("Growing", "SW_SeedPacketRattle", seed_packet_rattle, 1822, f"{nudge}: plant a seed",
        "The seed packet sliding on the shelf and rattling")
    for i in range(2):
        add("Growing", f"SW_LampChain_Notch_{i + 1:02d}", lamp_chain_notch, 1845 + i, f"{ten}, beat 7",
            "The grow lamp moved one notch up or down its chain")
    add("Growing", "SW_SproutCrack", sprout_crack, 1830, f"{ten}, beat 8",
        "Two leaves cracking up through the soil")
    add("Growing", "SW_OverflowDrip", overflow_drip, 1840, f"{ten}, beat 6",
        "Water dripping out of a full pot into a puddle")
    add("Growing", "SW_CanDrip", can_drip, 1841, f"{nudge}: first watering",
        "One drop from the watering can's spout")
    add("Environment/Studio", "SW_DoorChain_Clank", chain_clank, 1850, f"{ten}, beat S6",
        "The front door stopped by its chain")
    for i in range(2):
        add("Environment/Studio", f"SW_FrontDoor_Rattle_{i + 1:02d}", door_rattle, 1853 + i, f"{ten}, beat S5",
            "The front door's latch rattling in its frame after a hard knock")
    add("Environment/Studio", "SW_FrontDoor_Open", door_open, 1851, "1. The studio and its closet (#260)",
        "The front door's latch and a short swing open")
    add("Environment/Studio", "SW_FrontDoor_Close", door_close, 1852, "1. The studio and its closet (#260)",
        "The front door closing and latching")
    for i in range(2):
        add("Characters/Player", f"SW_Yawn_{i + 1:02d}", yawn, 1860 + i, f"{nudge}: sleep",
            "Ash yawning: a long breath in, then a falling sigh")
    return items


def main() -> None:
    make_effects(catalog(), TOOL_NAME, RECIPE_VERSION, RECIPE_DATE, sys.argv[1] if len(sys.argv) > 1 else None)


if __name__ == "__main__":
    main()
