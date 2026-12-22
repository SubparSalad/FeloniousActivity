#!/usr/bin/env python3
"""Make the placeholder sounds of demo versions two to five from code, for free.

Version one's sounds come from make-placeholder-sounds.py. This script adds
what the later versions of the one-room demo do with your hands and hear at the
door: the police knock and the paper under the door (version 2), banding cash
(3), cleaning the scissors, calibrating the scale and curing jars (4), home
repairs, homemade gear and the room's own switches and drawers (5).

They are made the same way as version one's: small physical models of wood,
metal, paper, plastic and water. No recordings, no paid service, no AI
generator. They cost nothing, belong to the project, and come out the same
every run.

Run it from the repository root (it works in fish too):

    python Tools/make-later-sounds.py
    python Tools/make-later-sounds.py Knock     (only the files with Knock in their name)

It needs numpy: sudo pacman -S python-numpy

It writes 48 kHz, 16-bit mono WAV files under SourceArt/, in folders that match
Content/FeloniousActivity/, and updates its rows in SourceArt/asset-log.csv.
Which file plays when is listed in SourceArt/README.md. Background sound and
music for these versions are in make-ambience.py and make-music.py.
"""

from __future__ import annotations

import sys

import numpy as np

from soundkit import (SR, band, bill_flick, bubble, bubbles, convolve, creak, door_knock, drift, even, fade, filtered,
                      formant_filter, grains, in_room, in_space, latch_click, loop_noise, loop_tones, make_effects,
                      metal_tick, noise, place, rung, samples, shaped, slope, smooth_curve, soft_pulse, tail_response,
                      time_axis, trim_silence, unit)

RECIPE_VERSION = "1"        # bump when a recipe changes, so the asset log shows it
RECIPE_DATE = "2026-12-22"  # the date this recipe version was written
TOOL_NAME = "Tools/make-later-sounds.py"


# ---------------------------------------------------------------------------
# Building blocks
# ---------------------------------------------------------------------------

def silence(seconds: float) -> np.ndarray:
    return np.zeros(samples(seconds))


def finish(track: np.ndarray, rng: np.random.Generator, wet: float = 0.08, rt60: float = 0.25,
           fade_out: float = 0.04) -> np.ndarray:
    """Put a sound in the studio and cut the silence after it."""
    return fade(trim_silence(in_room(track, rng, wet=wet, rt60=rt60)), 0.001, fade_out)


def hump(seconds: float, power: float = 1.0) -> np.ndarray:
    """An envelope that rises to the middle and falls again."""
    t = time_axis(seconds)
    return np.sin(np.pi * t / seconds) ** power


def dying(seconds: float, tau: float) -> np.ndarray:
    return np.exp(-time_axis(seconds) / tau)


def struck(rng: np.random.Generator, freqs, longest: float, contact: float = 0.002, spread: float = 0.04) -> np.ndarray:
    """An object hit once. freqs are its tones, low to high; longest is how long the lowest rings.
    A short contact is a hard hit, a long one is soft. No two hits are quite the same."""
    freqs = np.asarray(freqs, dtype=float) * rng.uniform(1 - spread, 1 + spread)
    decays = longest * (freqs[0] / freqs) ** 0.7
    amps = np.linspace(1.0, 0.35, len(freqs)) * rng.uniform(0.7, 1.2, len(freqs))
    return unit(convolve(soft_pulse(contact), rung(freqs, decays, amps, rng)))


WOOD = (140, 320, 650, 1120, 1900)              # a table or a floorboard
HOLLOW = (92, 171, 268, 415, 690)               # a box, or the space under the floor
PLASTIC = (880, 1650, 2700, 4100, 6200)         # a small case or a switch
SMALL_METAL = (1500, 2650, 4100, 6300, 8900)    # a screw, a weight, a bolt
SHEET_METAL = (190, 430, 760, 1290, 2150, 3400) # a lid, a toolbox
GLASS = (2150, 3870, 5640, 7900)                # a jar or a tumbler


def crinkle(rng: np.random.Generator, seconds: float, rate: float, shape: np.ndarray, low: float = 1200,
            high: float = 7000, size=(0.001, 0.005)) -> np.ndarray:
    """Paper, foil or plastic film moving: lots of tiny folds snapping, thicker where shape is high."""
    track = silence(seconds)
    for when in rng.uniform(0, seconds, rng.poisson(rate * seconds)):
        length = rng.uniform(*size)
        strength = shape[min(len(shape) - 1, samples(when))]
        place(track, noise(rng, length, low, high) * np.hanning(samples(length)), when, strength * rng.uniform(0.2, 1.0))
    return unit(track)


def rub(rng: np.random.Generator, strokes, low: float, high: float) -> np.ndarray:
    """Something soft or rough pushed along a surface. strokes is a list of (start, seconds, strength)."""
    track = silence(strokes[-1][0] + strokes[-1][1] + 0.1)
    for start, seconds, strength in strokes:
        place(track, noise(rng, seconds, low, high) * hump(seconds, 0.8), start, strength * rng.uniform(0.85, 1.1))
    return unit(track)


def tape_rip(rng: np.random.Generator, seconds: float, start_hz: float = 180, end_hz: float = 420) -> np.ndarray:
    """Tape or a sticky card pulled off: the glue lets go hundreds of times a second, faster and faster."""
    t = time_axis(seconds)
    rate = np.linspace(start_hz, end_hz, len(t)) * (1 + 0.3 * smooth_curve(rng, seconds, 12))
    slips = np.nonzero(np.diff(np.floor(np.cumsum(rate) / SR)) > 0)[0]
    taps = np.zeros_like(t)
    taps[slips] = rng.uniform(0.3, 1.0, len(slips))
    film = rung([1300, 2400, 3900, 6100], [0.0016, 0.0013, 0.001, 0.0007], [0.7, 1.0, 0.8, 0.5], rng)
    return unit(convolve(taps, film)[: len(t)] + 0.12 * noise(rng, seconds, 1500, 8000)) * np.clip(t / 0.02, 0, 1)


def zipper(rng: np.random.Generator, seconds: float, teeth_per_s: float, faster: bool) -> np.ndarray:
    """A zip pulled along its teeth, speeding up or slowing down."""
    t = time_axis(seconds)
    sweep = np.linspace(0.55, 1.0, len(t)) if faster else np.linspace(1.0, 0.55, len(t))
    rate = teeth_per_s * sweep * (1 + 0.12 * smooth_curve(rng, seconds, 5))
    clicks = np.nonzero(np.diff(np.floor(np.cumsum(rate) / SR)) > 0)[0]
    taps = np.zeros_like(t)
    taps[clicks] = rng.uniform(0.5, 1.0, len(clicks))
    tooth = rung([1700, 2900, 4600, 7000], [0.002, 0.0016, 0.0012, 0.0008], [0.8, 1.0, 0.7, 0.4], rng)
    cloth = noise(rng, seconds, 400, 2600)
    ends = np.clip(t / 0.05, 0, 1) * np.clip((seconds - t) / 0.03, 0, 1)
    return (unit(convolve(taps, tooth)[: len(t)]) + 0.07 * cloth * sweep) * ends


def spin(rng: np.random.Generator, seconds: float, turns_per_s: float, blades: int, mains: float = 0.8,
         low: float = 160, high: float = 3600) -> np.ndarray:
    """A fan running steadily, on a loop: air chopped by the blades, and the motor under it."""
    t = time_axis(seconds)
    turns = round(turns_per_s * seconds) / seconds
    air = loop_noise(rng, seconds, slope(-3, 260), band(low, high, 1))
    air *= 1 + 0.2 * np.sin(2 * np.pi * turns * blades * t) + 0.1 * np.sin(2 * np.pi * turns * t)
    motor = loop_tones(rng, seconds, [(turns, 0.3), (turns * 2, 0.25), (120, mains), (240, mains * 0.45),
                                      (turns * blades, 0.6), (turns * blades * 2, 0.22)])
    return air + 0.42 * motor


def from_the_hall(track: np.ndarray, rng: np.random.Generator, wet: float = 0.6, rt60: float = 1.3,
                  door_hz: float = 1700) -> np.ndarray:
    """Something out in the hallway, heard through the shut front door."""
    hall = in_space(track, tail_response(rng, rt60, 150, 2800, 0.02), wet, loop=False)
    return fade(trim_silence(filtered(hall, band(55, door_hz, 1)), -55), 0.001, 0.08)


def shoe(rng: np.random.Generator, heavy: float = 1.0) -> np.ndarray:
    """One footstep on a hard floor: the heel, then the toe."""
    track = silence(0.35)
    for offset, strength in ((0.0, 1.0), (rng.uniform(0.07, 0.1), 0.45)):
        place(track, struck(rng, (88, 165, 310, 720, 1500), 0.035 * heavy, 0.0035), offset, strength)
        place(track, noise(rng, 0.012, 900, 5000) * np.hanning(samples(0.012)), offset, 0.07 * strength)
    return track


# ---------------------------------------------------------------------------
# Version 2, someone is watching: the door and the hallway
# ---------------------------------------------------------------------------

# Who knocks how, from the demo script. Same columns as KNOCKS in make-placeholder-sounds.py.
KNOCKS = {
    # "Three polite knocks", with a cat under one arm.
    "Doreen": {"hits": [(0.0, 0.42), (0.3, 0.45), (0.6, 0.42)], "jitter": 0.01, "contact": 0.0048},
    # "Two flat knocks": the side of a fist, no rhythm, no hurry.
    "Pruitt": {"hits": [(0.0, 0.9), (0.45, 0.9)], "jitter": 0.004, "contact": 0.0068},
    # One knock. "Don't make me knock twice."
    "Plumber": {"hits": [(0.0, 0.95)], "jitter": 0.0, "contact": 0.0036},
}


def chain_swing(rng: np.random.Generator, seconds: float, links: int, wrap: bool = False) -> np.ndarray:
    """The door chain knocking against the frame while the door shakes."""
    track = silence(seconds)
    for when in rng.uniform(0, seconds if wrap else seconds * 0.7, links):
        place(track, metal_tick(rng, rng.uniform(0.7, 1.0)), when, rng.uniform(0.2, 1.0), wrap=wrap)
    return track


def fist(rng: np.random.Generator, strength: float) -> np.ndarray:
    """One blow with the side of a fist: the whole door jumps in its frame, and the latch answers."""
    track = silence(0.7)
    place(track, struck(rng, (58, 84, 131, 187, 246, 334, 455, 700), 0.1, 0.0042), 0.0, strength)
    place(track, struck(rng, (240, 520, 910, 1600), 0.02, 0.0018), 0.0, 0.32 * strength)
    for i, when in enumerate(np.cumsum(rng.uniform(0.018, 0.034, 4))):
        place(track, metal_tick(rng, rng.uniform(0.5, 0.62)), when, 0.16 * strength * 0.65 ** i)
    return track


def police_knock(rng: np.random.Generator, louder: bool) -> np.ndarray:
    """Three hard, even knocks. The louder one, halfway through the thirty seconds, is five and faster."""
    count, gap = (5, 0.21) if louder else (3, 0.34)
    track = silence(count * gap + 0.8)
    for i in range(count):
        place(track, fist(rng, rng.uniform(0.92, 1.0)), i * gap + rng.uniform(0, 0.012))
    if louder:
        place(track, chain_swing(rng, count * gap + 0.4, 14), 0.05, 0.14)
    return finish(track, rng, wet=0.24, rt60=0.45)


def police_pounding(rng: np.random.Generator) -> np.ndarray:
    """The last ten seconds: a fist that doesn't stop, on a loop, with the chain swinging."""
    seconds = 4.0
    track = silence(seconds)
    beats = 15
    for i in range(beats):
        place(track, fist(rng, rng.uniform(0.8, 1.0)), (i + rng.uniform(-0.12, 0.12)) * seconds / beats % seconds, wrap=True)
    track += 0.16 * chain_swing(rng, seconds, 40, wrap=True)
    return in_room(track, rng, wet=0.24, rt60=0.45, loop=True)


def wall_knock(rng: np.random.Generator) -> np.ndarray:
    """Doreen knocking on her side of the wall, three times, because she can hear your fan."""
    track = silence(1.6)
    for i in range(3):
        place(track, struck(rng, (74, 118, 196, 310, 520), 0.055, 0.006), 0.02 + 0.33 * i + rng.uniform(0, 0.02))
    muffled = filtered(track, shaped(band(45, 520, 1), band(None, 1100, 2)))
    return finish(muffled, rng, wet=0.35, rt60=0.4)


def knock_down_hall(rng: np.random.Generator) -> np.ndarray:
    """Somebody knocking on another door on your floor. You're next, or you're not."""
    return from_the_hall(door_knock(rng, [(0.0, 0.8), (0.26, 0.8), (0.52, 0.85)], 0.012, 0.0034), rng, wet=0.65, door_hz=1100)


def paper_under_door(rng: np.random.Generator) -> np.ndarray:
    """A note or a card pushed under the door: paper sliding on the floor, then letting go."""
    push = rng.uniform(0.32, 0.45)
    track = silence(push + 0.35)
    place(track, noise(rng, push, 1300, 7500) * np.linspace(0.25, 1, samples(push)) ** 1.5, 0.0, 0.3)
    place(track, crinkle(rng, push, 70, np.linspace(0.3, 1, samples(push))), 0.0, 0.5)
    place(track, noise(rng, 0.14, 1800, 8000) * dying(0.14, 0.04), push, 0.32)        # it slides free
    place(track, struck(rng, (420, 900, 1800), 0.006, 0.002), push + 0.1, 0.3)
    return finish(track, rng, wet=0.1)


def stair_door(rng: np.random.Generator) -> np.ndarray:
    """The heavy door to the stairs: the bar goes down, the hinge breathes, and the closer shuts it."""
    track = silence(2.6)
    place(track, struck(rng, SHEET_METAL, 0.05, 0.002), 0.02, 0.5)
    place(track, creak(rng, 0.6, (35, 90)), 0.12, 0.22)
    place(track, noise(rng, 0.9, 80, 700) * hump(0.9, 2), 0.3, 0.08)
    place(track, struck(rng, (52, 88, 141, 230, 390, 640), 0.13, 0.004), 1.45, 1.0)
    place(track, latch_click(rng), 1.47, 0.35)
    return from_the_hall(track, rng, wet=0.9, rt60=1.7)


def hall_step(rng: np.random.Generator) -> np.ndarray:
    """One step on the hallway floor. Play one per stride, so each visitor walks at their own speed."""
    return from_the_hall(shoe(rng), rng, wet=0.45)


def toolbox_down(rng: np.random.Generator) -> np.ndarray:
    """A full toolbox set down outside the door."""
    track = silence(0.9)
    place(track, struck(rng, SHEET_METAL, 0.06, 0.004), 0.02, 1.0)
    place(track, struck(rng, (70, 120, 210), 0.05, 0.006), 0.02, 0.8)
    for when in 0.03 + rng.exponential(0.06, 11):
        place(track, struck(rng, SMALL_METAL, 0.02, 0.0008, 0.25), when, rng.uniform(0.08, 0.35))
    place(track, struck(rng, SHEET_METAL, 0.03, 0.002), 0.34, 0.25)                   # the handle drops
    return from_the_hall(track, rng, wet=0.5, door_hz=2600)


def whistling(rng: np.random.Generator) -> np.ndarray:
    """Sal coming up the stairs, whistling something that never quite becomes a song."""
    tune = [(659, 0.34), (784, 0.17), (880, 0.5), (784, 0.17), (659, 0.34), (587, 0.17), (523, 0.62), (0, 0.22),
            (587, 0.17), (659, 0.17), (587, 0.34), (440, 0.8)]                         # pitch in Hz, seconds
    seconds = sum(length for _, length in tune)
    pitch, loud, now = np.zeros(samples(seconds) + 1), np.zeros(samples(seconds) + 1), 0
    last = tune[0][0]
    for hz, length in tune:
        n = samples(length)
        t = time_axis(length)
        if hz:
            pitch[now:now + n] = hz + (last - hz) * np.exp(-t / 0.025)                 # he slides into each note
            loud[now:now + n] = np.clip(t / 0.03, 0, 1) * np.clip((length - t) / 0.05, 0, 1) * rng.uniform(0.8, 1.0)
            last = hz
        else:
            pitch[now:now + n] = last
        now += n
    t = np.arange(len(pitch)) / SR
    pitch *= 2 * (1 + 0.012 * np.sin(2 * np.pi * 5.6 * t) + 0.006 * smooth_curve(rng, len(t) / SR, 3))
    tone = np.sin(2 * np.pi * np.cumsum(pitch) / SR) * loud
    breath = 0.06 * noise(rng, len(t) / SR, 1200, 4500)[: len(t)] * loud
    return from_the_hall(tone + breath, rng, wet=1.1, rt60=2.0, door_hz=2400)


def dog_sniff(rng: np.random.Generator) -> np.ndarray:
    """Lawsuit, the landlord's very small dog, at the bottom of your door."""
    track, when = silence(2.2), 0.02
    for i in range(int(rng.integers(6, 9))):
        length = rng.uniform(0.06, 0.1)
        inward = i % 2 == 0
        puff = noise(rng, length, 1100 if inward else 600, 6000 if inward else 2600) * hump(length, 0.8)
        place(track, puff, when, 1.0 if inward else 0.5)
        when += length + rng.uniform(0.03, 0.07) + (0.22 if i == 3 else 0.0)
    return finish(filtered(track, band(200, 3800, 1)), rng, wet=0.14, rt60=0.35)


def dog_sneeze(rng: np.random.Generator) -> np.ndarray:
    """The same dog, sneezing. It is about the size of a loaf of bread."""
    seconds = 0.55
    t = time_axis(seconds)
    burst_at = 0.2
    after = np.clip(t - burst_at, 0, None)
    intake = noise(rng, seconds, 900, 4000) * np.where(t < burst_at - 0.05, (t / 0.15) ** 2, 0) * 0.18
    burst = noise(rng, seconds, 500, 8000) * np.where(t < burst_at, 0, np.clip(after / 0.004, 0, 1) * np.exp(-after / 0.055))
    pitch = 620 - 900 * np.clip(after, 0, 0.3)
    yip = np.sin(2 * np.pi * np.cumsum(pitch) / SR) * np.where(t < burst_at, 0, np.exp(-after / 0.035))
    out = formant_filter(burst + 0.5 * yip, np.full_like(t, 1500), np.full_like(t, 500)) * 3 + 0.35 * burst + intake
    return finish(filtered(unit(out), band(200, 5000, 1)), rng, wet=0.16, rt60=0.35)


def pen_write(rng: np.random.Generator) -> np.ndarray:
    """A pen on paper: a short line of writing. Ms. Varga's clipboard, or your own notebook."""
    seconds = rng.uniform(1.0, 1.3)
    track = silence(seconds + 0.1)
    when = 0.02
    while when < seconds - 0.12:
        length = rng.uniform(0.04, 0.13)
        place(track, noise(rng, length, 1600, 6500) * hump(length, 0.7), when, rng.uniform(0.4, 1.0))
        place(track, struck(rng, (700, 1500, 2900), 0.004, 0.001), when, rng.uniform(0.1, 0.35))
        when += length + rng.uniform(0.01, 0.05) + (0.1 if rng.random() < 0.18 else 0)
    place(track, struck(rng, (500, 1100, 2300), 0.007, 0.0012), seconds - 0.03, 0.9)    # the full stop
    return finish(track, rng)


def door_forced(rng: np.random.Generator) -> np.ndarray:
    """The front door giving way: two shoves, the frame splitting, and the door hitting the wall."""
    track = silence(2.0)
    for when, strength in ((0.02, 0.55), (0.55, 0.75)):
        place(track, fist(rng, 1.0), when, strength)
    place(track, wood_crack(rng, 9), 1.02, 0.9)
    place(track, struck(rng, (50, 81, 128, 205, 330, 560), 0.12, 0.004), 1.05, 1.0)
    place(track, chain_swing(rng, 0.4, 12), 1.06, 0.3)
    place(track, struck(rng, (66, 110, 190, 340), 0.09, 0.005), 1.34, 0.6)
    return finish(track, rng, wet=0.22, rt60=0.45)


def peephole_cover(rng: np.random.Generator) -> np.ndarray:
    """The little metal cover of the door viewer swung aside."""
    track = silence(0.3)
    place(track, noise(rng, 0.08, 2500, 8000) * hump(0.08), 0.0, 0.14)
    place(track, metal_tick(rng, 1.25), 0.085, 1.0)
    place(track, metal_tick(rng, 1.1), 0.125, 0.3)
    return finish(track, rng)


def deadbolt(rng: np.random.Generator, locking: bool) -> np.ndarray:
    """The deadbolt turned: the knob, then the bolt sliding home (or drawing back)."""
    track = silence(0.6)
    place(track, struck(rng, SMALL_METAL, 0.012, 0.001), 0.02, 0.35)
    place(track, noise(rng, 0.09, 700, 4200) * hump(0.09), 0.05, 0.14)
    bolt = struck(rng, (410, 830, 1480, 2500, 3900), 0.045, 0.0016)
    place(track, bolt, 0.14, 1.0 if locking else 0.7)
    place(track, struck(rng, (78, 131, 187, 300), 0.05, 0.004), 0.14, 0.7 if locking else 0.3)
    return finish(track, rng, wet=0.14, rt60=0.35)


# ---------------------------------------------------------------------------
# Version 2: the floorboard, hiding things and the room
# ---------------------------------------------------------------------------

def wood_crack(rng: np.random.Generator, cracks: int) -> np.ndarray:
    """Wood splitting: one big crack and the smaller ones that run after it."""
    track = silence(0.7)
    when = 0.0
    for i in range(cracks):
        crack = struck(rng, (310, 720, 1350, 2400, 4100), 0.014, 0.0007, 0.25)
        place(track, crack, when, 0.72 ** i)
        place(track, noise(rng, 0.004, 1500, 9000) * np.hanning(samples(0.004)), when, 0.35 * 0.72 ** i)
        when += rng.uniform(0.008, 0.05)
    place(track, unit(grains(rng, 0.4, 500, dying(0.4, 0.1), 800, 6000)), 0.03, 0.2)     # splinters
    return track


def nail_squeal(rng: np.random.Generator, seconds: float) -> np.ndarray:
    """An old nail pulled a little way out of dry wood."""
    t = time_axis(seconds)
    pitch = (900 + 500 * t / seconds) * (1 + 0.05 * smooth_curve(rng, seconds, 14))
    phase = 2 * np.pi * np.cumsum(pitch) / SR
    tone = np.tanh(3 * (np.sin(phase) + 0.5 * np.sin(2.01 * phase) + 0.3 * np.sin(3.02 * phase)))
    return tone * hump(seconds, 0.7) * (0.65 + 0.35 * smooth_curve(rng, seconds, 30))


def floorboard_pry(rng: np.random.Generator) -> np.ndarray:
    """The pry bar under the loose board: metal finding the gap, wood groaning, one nail letting go."""
    groan = rng.uniform(0.7, 0.95)
    track = silence(groan + 0.8)
    place(track, struck(rng, SMALL_METAL, 0.03, 0.0012), 0.02, 0.3)
    place(track, noise(rng, 0.12, 900, 5000) * hump(0.12), 0.05, 0.1)
    place(track, filtered(creak(rng, groan, (26, 70)), band(90, 2600, 1)), 0.2, 1.0)
    place(track, nail_squeal(rng, 0.2), 0.2 + groan * 0.6, 0.09)
    place(track, struck(rng, HOLLOW, 0.05, 0.004), 0.22 + groan, 0.8)
    return finish(track, rng, wet=0.12)


def floorboard_crack(rng: np.random.Generator) -> np.ndarray:
    """Levered too hard: the board cracks, and the whole floor hears it."""
    track = silence(1.2)
    place(track, filtered(creak(rng, 0.25, (60, 150)), band(90, 2600, 1)), 0.0, 0.4)
    place(track, wood_crack(rng, 8), 0.26, 1.0)
    place(track, struck(rng, HOLLOW, 0.07, 0.003), 0.262, 0.9)
    return finish(track, rng, wet=0.2, rt60=0.4)


def floorboard_open(rng: np.random.Generator) -> np.ndarray:
    """The loose board lifted out and laid aside."""
    track = silence(1.0)
    place(track, filtered(creak(rng, 0.28, (50, 110)), band(90, 2600, 1)), 0.0, 0.5)
    place(track, noise(rng, 0.2, 400, 3200) * hump(0.2), 0.2, 0.13)
    place(track, struck(rng, WOOD, 0.03, 0.004), 0.52, 0.8)
    place(track, struck(rng, WOOD, 0.025, 0.004), 0.59, 0.4)
    return finish(track, rng, wet=0.12)


def floorboard_close(rng: np.random.Generator) -> np.ndarray:
    """The board dropped back over the hole: one end, then flat."""
    track = silence(0.7)
    place(track, struck(rng, WOOD, 0.025, 0.003), 0.02, 0.5)
    place(track, struck(rng, HOLLOW, 0.06, 0.005), 0.13, 1.0)
    place(track, struck(rng, WOOD, 0.02, 0.003), 0.132, 0.4)
    return finish(track, rng, wet=0.12)


def floorboard_flush(rng: np.random.Generator) -> np.ndarray:
    """The heel of a hand knocking the board down until it sits level."""
    track = silence(1.1)
    for i in range(3):
        place(track, struck(rng, HOLLOW, 0.045 - 0.01 * i, 0.007), 0.02 + 0.27 * i + rng.uniform(0, 0.02), 0.85)
        place(track, struck(rng, WOOD, 0.015, 0.003), 0.03 + 0.27 * i, 0.3 - 0.08 * i)       # rattles less each time
    return finish(track, rng, wet=0.1)


def stash_put(rng: np.random.Generator) -> np.ndarray:
    """A bag dropped into the box under the floor."""
    track = silence(0.6)
    place(track, crinkle(rng, 0.2, 130, hump(0.2)), 0.0, 0.3)
    place(track, struck(rng, HOLLOW, 0.05, 0.009), 0.15, 1.0)
    place(track, crinkle(rng, 0.15, 90, dying(0.15, 0.05)), 0.16, 0.25)
    return finish(filtered(track, band(None, 4200, 1)), rng, wet=0.1)


def mattress_shift(rng: np.random.Generator) -> np.ndarray:
    """The edge of the mattress lifted, something pushed under it, and the edge dropped."""
    track = silence(1.4)
    place(track, rub(rng, [(0.0, 0.35, 0.6), (0.4, 0.28, 1.0)], 250, 2600), 0.0, 0.35)
    place(track, struck(rng, (48, 77, 120, 190), 0.05, 0.016), 0.86, 1.0)
    place(track, noise(rng, 0.25, 150, 1800) * dying(0.25, 0.06), 0.86, 0.16)
    place(track, struck(rng, (510, 860, 1330), 0.12, 0.003), 0.9, 0.05)                     # one tired spring
    return finish(track, rng, wet=0.1)


def trash_drop(rng: np.random.Generator) -> np.ndarray:
    """A bag of trash into the building's bin, and the lid coming down."""
    track = silence(1.4)
    place(track, crinkle(rng, 0.35, 170, hump(0.35), 900, 6500), 0.0, 0.4)
    place(track, struck(rng, (72, 118, 205, 350), 0.06, 0.01), 0.36, 0.9)
    place(track, crinkle(rng, 0.2, 120, dying(0.2, 0.06), 900, 6500), 0.37, 0.3)
    place(track, struck(rng, SHEET_METAL, 0.12, 0.0025), 0.82 + rng.uniform(0, 0.05), 0.7)
    return finish(track, rng, wet=0.2, rt60=0.6)


def curtain(rng: np.random.Generator, closing: bool) -> np.ndarray:
    """Curtain rings running along the rod, with the heavy cloth behind them."""
    seconds = 0.75
    track = silence(seconds + 0.3)
    when, gap = 0.02, 0.02 if closing else 0.06
    while when < seconds:
        place(track, metal_tick(rng, rng.uniform(0.75, 1.0)), when, rng.uniform(0.2, 0.6))
        when += gap * rng.uniform(0.7, 1.3)
        gap *= 1.07 if closing else 0.94
    place(track, noise(rng, seconds, 250, 2800) * hump(seconds, 0.6), 0.0, 0.17)
    place(track, struck(rng, WOOD, 0.02, 0.004), seconds, 0.35)
    return finish(track, rng)


def pipe_burst(rng: np.random.Generator) -> np.ndarray:
    """The pipe under the sink lets go: a clank, then spray hitting the inside of the cupboard."""
    seconds = 2.6
    t = time_axis(seconds)
    track = silence(seconds)
    place(track, struck(rng, (230, 540, 1010, 1900, 3300), 0.11, 0.0014), 0.02, 1.0)
    place(track, struck(rng, HOLLOW, 0.05, 0.004), 0.03, 0.6)
    spray = noise(rng, seconds, 500, 7500) * np.clip((t - 0.05) / 0.06, 0, 1) * (0.55 + 0.45 * np.exp(-t / 0.5))
    spray *= 1 + 0.25 * smooth_curve(rng, seconds, 9)
    track += 0.2 * spray * np.clip((seconds - t) / 0.7, 0, 1)
    splash = silence(seconds)
    bubbles(rng, splash, rate=120, start_s=0.1, end_s=seconds - 0.5, radius=(1.4, 5.0))
    track += 0.35 * unit(splash)
    return finish(track, rng, wet=0.16, fade_out=0.3)


def pipe_leak(rng: np.random.Generator) -> np.ndarray:
    """What the leak sounds like until Sal comes: a thin spray and water dripping in the cupboard."""
    seconds = 6.0
    track = 0.16 * loop_noise(rng, seconds, band(1400, 7000, 1)) * drift(rng, seconds, 1.0, 1.0)
    water = silence(seconds)
    bubbles(rng, water, rate=16, start_s=0, end_s=seconds, radius=(1.2, 3.4), rise=(0.6, 1.8), wrap=True)
    return in_room(track + 1.1 * unit(water), rng, wet=0.2, rt60=0.3, loop=True)


def fan_switch(rng: np.random.Generator, on: bool) -> np.ndarray:
    """The switch on the back of the clip fan."""
    track = silence(0.35)
    place(track, struck(rng, PLASTIC, 0.008, 0.0009), 0.01, 0.4)
    place(track, struck(rng, np.multiply(PLASTIC, 0.85 if on else 0.7), 0.012, 0.0009), 0.035, 1.0)
    return finish(track, rng)


def filter_fan(rng: np.random.Generator) -> np.ndarray:
    """The 4-inch fan pulling air through its carbon filter: lower and rounder than the clip fan."""
    seconds = 12
    return spin(rng, seconds, 29, 9, mains=1.2, low=90, high=1100) * drift(rng, seconds, 0.25, 0.4)


# ---------------------------------------------------------------------------
# Version 3, customers who remember: cash, the notebook and the calendar
# ---------------------------------------------------------------------------

def cash_note(rng: np.random.Generator) -> np.ndarray:
    """One banknote counted off onto the table. Play one per note, as fast as the player counts."""
    track = silence(0.35)
    place(track, bill_flick(rng, 1.0), 0.0)
    place(track, noise(rng, 0.03, 500, 3500) * dying(0.03, 0.008), 0.11, 0.22)
    return finish(track, rng)


def brick_square(rng: np.random.Generator) -> np.ndarray:
    """A stack of notes tapped square: the long edge, the short edge, and the long edge again."""
    track = silence(1.3)
    for i, when in enumerate((0.02, 0.17, 0.52, 0.66, 0.98)):
        place(track, struck(rng, (150, 330, 640), 0.02, 0.006), when, 0.9 if i % 2 == 0 else 0.6)
        place(track, noise(rng, 0.035, 900, 6000) * dying(0.035, 0.01), when, 0.2)
    for when in (0.3, 0.78):
        place(track, noise(rng, 0.14, 1200, 6500) * hump(0.14), when, 0.1)                  # turned in the hands
    return finish(track, rng)


def rubber_stretch(rng: np.random.Generator, seconds: float) -> np.ndarray:
    """A rubber band pulled wide: a dry squeak that climbs as it tightens."""
    t = time_axis(seconds)
    pitch = (330 + 420 * (t / seconds) ** 1.6) * (1 + 0.03 * smooth_curve(rng, seconds, 20))
    phase = 2 * np.pi * np.cumsum(pitch) / SR
    squeak = np.sin(phase) + 0.6 * np.sin(2 * phase) + 0.4 * np.sin(3 * phase)
    stick = np.clip(smooth_curve(rng, seconds, 35) + 0.25, 0, 1)
    return unit(squeak * stick * hump(seconds, 0.6)) + 0.1 * noise(rng, seconds, 800, 4000) * hump(seconds)


def rubber_snap(rng: np.random.Generator) -> np.ndarray:
    """The band let go against the notes: a slap, and a twang that's gone at once."""
    t = time_axis(0.16)
    pitch = 170 + 160 * np.exp(-t / 0.02)
    twang = np.sin(2 * np.pi * np.cumsum(pitch) / SR) * np.exp(-t / 0.028)
    slap = noise(rng, 0.16, 700, 7000) * np.exp(-t / 0.006)
    return unit(0.7 * twang + 0.5 * slap)


def brick_band(rng: np.random.Generator) -> np.ndarray:
    """The rubber band stretched around $100 and snapped into place, twice around."""
    track = silence(1.2)
    first = rng.uniform(0.28, 0.36)
    place(track, rubber_stretch(rng, first), 0.0, 0.16)
    place(track, rubber_snap(rng), first, 0.65)
    place(track, rubber_stretch(rng, 0.2), first + 0.1, 0.16)
    place(track, rubber_snap(rng), first + 0.32, 1.0)
    return finish(track, rng)


def brick_set(rng: np.random.Generator) -> np.ndarray:
    """A banded brick of cash put down with the others."""
    track = silence(0.4)
    place(track, struck(rng, (98, 190, 340, 610), 0.028, 0.01), 0.01, 1.0)
    place(track, noise(rng, 0.05, 700, 4500) * dying(0.05, 0.012), 0.012, 0.16)
    return finish(track, rng)


def brick_open(rng: np.random.Generator) -> np.ndarray:
    """The band rolled off and the notes springing loose."""
    track = silence(1.3)
    place(track, rubber_stretch(rng, 0.25), 0.0, 0.2)
    place(track, rubber_snap(rng), 0.26, 0.45)
    when, gap = 0.42, 0.018
    while when < 0.98:                                                                    # a thumb down the edge
        place(track, bill_flick(rng, 1.0)[samples(0.02):], when, 0.5 * rng.uniform(0.7, 1.0))
        when += gap
        gap *= 1.05
    return finish(track, rng)


def note_to_light(rng: np.random.Generator) -> np.ndarray:
    """A banknote pulled tight between two hands, twice, held up to the lamp. Real ones snap."""
    track = silence(0.9)
    for when, strength in ((0.12, 0.8), (0.42, 1.0)):
        place(track, crinkle(rng, 0.1, 160, np.linspace(0.2, 1, samples(0.1))), when - 0.1, 0.25)
        pop = struck(rng, (460, 980, 1900, 3400), 0.007, 0.0011)
        place(track, pop, when, strength)
        place(track, noise(rng, 0.05, 1200, 8000) * dying(0.05, 0.007), when, 0.25 * strength)
    return finish(track, rng)


def voicemail_beep(rng: np.random.Generator) -> np.ndarray:
    """The beep before a voicemail, out of a phone's small speaker."""
    seconds = 0.42
    t = time_axis(seconds)
    tone = np.tanh(1.5 * np.sin(2 * np.pi * 1000 * t)) * np.clip(t / 0.004, 0, 1) * np.clip((seconds - t) / 0.01, 0, 1)
    line = np.pad(tone, (samples(0.12), samples(0.1))) + 0.02 * noise(rng, seconds + 0.22, 500, 3200)[: samples(0.12) + len(t) + samples(0.1)]
    return finish(filtered(line, band(450, 3400, 2)), rng, wet=0.06)


def page_turn(rng: np.random.Generator) -> np.ndarray:
    """A notebook page turned."""
    seconds = rng.uniform(0.42, 0.55)
    track = silence(seconds + 0.2)
    place(track, noise(rng, seconds, 900, 6500) * hump(seconds, 1.6), 0.0, 0.3)
    place(track, crinkle(rng, seconds, 60, hump(seconds)), 0.0, 0.5)
    place(track, noise(rng, 0.06, 500, 4000) * dying(0.06, 0.015), seconds - 0.03, 0.45)
    return finish(track, rng)


def calendar_cross(rng: np.random.Generator) -> np.ndarray:
    """A day crossed off the calendar: two strokes of a thick pen on card."""
    return finish(rub(rng, [(0.02, 0.16, 1.0), (0.28, 0.14, 0.9)], 1100, 5200), rng)


def glass_set(rng: np.random.Generator) -> np.ndarray:
    """A full glass of water set down on the floor by the gap in the door."""
    track = silence(0.8)
    place(track, struck(rng, GLASS, 0.05, 0.0012), 0.01, 0.6)
    place(track, struck(rng, WOOD, 0.02, 0.003), 0.01, 0.8)
    place(track, struck(rng, GLASS, 0.03, 0.0012), 0.055, 0.2)
    for when in (0.09, 0.16, 0.26):
        place(track, bubble(rng, rng.uniform(3, 5), 0.3, 1.0), when, 0.1)
    return finish(track, rng)


# ---------------------------------------------------------------------------
# Version 4, a better grower: tools, curing, bags and the plant
# ---------------------------------------------------------------------------

def blade_ring(rng: np.random.Generator, seconds: float = 0.25) -> np.ndarray:
    return unit(rung([2950, 4420, 6080, 7930], [0.05, 0.035, 0.024, 0.015], [0.55, 1.0, 0.75, 0.5], rng))


def scissors_wipe(rng: np.random.Generator) -> np.ndarray:
    """A cloth drawn along a sticky blade: it drags, then slips off the tip and the steel rings."""
    drag = rng.uniform(0.3, 0.42)
    track = silence(drag + 0.4)
    sticky = np.clip(0.75 + 0.5 * smooth_curve(rng, drag, 40), 0, 1.2)
    place(track, noise(rng, drag, 900, 5200) * sticky * np.linspace(0.4, 1, samples(drag)), 0.0, 0.3)
    place(track, blade_ring(rng), drag, 0.3)
    return finish(track, rng)


def scissors_clean(rng: np.random.Generator) -> np.ndarray:
    """Clean scissors snipped twice in the air, to be sure."""
    track = silence(0.7)
    for when in (0.06, 0.27):
        place(track, noise(rng, 0.045, 3000, 10000) * np.linspace(0, 1, samples(0.045)) ** 2, when - 0.045, 0.16)
        place(track, blade_ring(rng), when, 0.8)
        place(track, struck(rng, SMALL_METAL, 0.008, 0.0006), when, 0.6)
    return finish(track, rng)


def weight_down(rng: np.random.Generator) -> np.ndarray:
    """The calibration weight set on the scale's pan. It wobbles once and sits."""
    track = silence(0.7)
    pan = (540, 1210, 2080, 3350, 4900)
    for when, strength in ((0.01, 1.0), (0.085, 0.4), (0.135, 0.22), (0.17, 0.12)):
        place(track, struck(rng, SMALL_METAL, 0.05, 0.001), when, 0.45 * strength)
        place(track, struck(rng, pan, 0.022, 0.0025), when, strength)
    return finish(track, rng)


def scale_calibrated(rng: np.random.Generator) -> np.ndarray:
    """The scale agreeing with the weight: two short beeps, the second higher."""
    track = silence(0.4)
    for when, hz in ((0.005, 2330.0), (0.15, 2900.0)):                                   # 2900 is its usual beep
        t = time_axis(0.1)
        tone = np.sin(2 * np.pi * hz * t) + 0.22 * np.sin(6 * np.pi * hz * t)
        place(track, fade(tone, 0.003, 0.012), when)
    return finish(track, rng, wet=0.05, rt60=0.2, fade_out=0.01)


def mylar_open(rng: np.random.Generator) -> np.ndarray:
    """A stiff smell-proof bag pulled open: thick foil film popping flat."""
    track = silence(0.9)
    place(track, crinkle(rng, 0.7, 210, hump(0.7, 0.7), 1500, 9000, (0.001, 0.004)), 0.0, 0.8)
    for when in rng.uniform(0.08, 0.6, 5):
        place(track, struck(rng, (620, 1350, 2600, 4700), 0.01, 0.0012, 0.2), when, rng.uniform(0.4, 0.9))
    return finish(track, rng)


def mylar_seal(rng: np.random.Generator) -> np.ndarray:
    """The smell-proof bag pressed shut. Heavier than a baggie, and it locks at the end."""
    run = rng.uniform(0.45, 0.6)
    track = silence(run + 0.35)
    place(track, zipper(rng, run, 210, faster=False), 0.0, 0.6)
    place(track, crinkle(rng, run, 120, hump(run), 1500, 9000, (0.001, 0.004)), 0.0, 0.5)
    place(track, struck(rng, (980, 1900, 3300), 0.009, 0.0016), run + 0.03, 0.9)
    return finish(track, rng)


def jar_lid(rng: np.random.Generator, opening: bool) -> np.ndarray:
    """A curing jar's lid: metal thread turning on glass. Opened, it lets out a breath."""
    track = silence(1.1)
    turns = [(0.02, 0.22, 0.7), (0.32, 0.24, 1.0)]
    for start, seconds, strength in turns:
        scrape = noise(rng, seconds, 1400, 6500) * hump(seconds, 0.7) * np.clip(0.7 + 0.5 * smooth_curve(rng, seconds, 45), 0, 1.2)
        place(track, scrape, start, 0.13 * strength)
        place(track, creak(rng, seconds, (180, 260)) * 0.5, start, 0.25 * strength)
    if opening:
        place(track, struck(rng, (640, 1420, 2700), 0.02, 0.0015), 0.62, 0.8)
        place(track, noise(rng, 0.16, 500, 3500) * dying(0.16, 0.05), 0.62, 0.12)
        place(track, struck(rng, GLASS, 0.07, 0.001), 0.64, 0.25)
    else:
        place(track, struck(rng, GLASS, 0.05, 0.0014), 0.0, 0.5)
        place(track, struck(rng, SHEET_METAL, 0.02, 0.0018), 0.58, 0.5)
    return finish(track, rng)


def drying_clip(rng: np.random.Generator) -> np.ndarray:
    """A clothespin squeezed, and let go on the drying line."""
    track = silence(0.5)
    place(track, creak(rng, 0.09, (150, 260)), 0.0, 0.25)
    place(track, struck(rng, (870, 1620, 2700, 4300), 0.012, 0.0009), 0.16, 1.0)
    place(track, struck(rng, SMALL_METAL, 0.02, 0.001), 0.162, 0.16)
    return finish(track, rng)


def branch_hang(rng: np.random.Generator) -> np.ndarray:
    """A whole branch lifted and hung upside down: leaves brushing past each other."""
    track = silence(1.1)
    place(track, crinkle(rng, 0.85, 150, hump(0.85, 0.8), 1000, 5500, (0.003, 0.012)), 0.0, 0.7)
    place(track, noise(rng, 0.85, 900, 4500) * hump(0.85, 1.4), 0.0, 0.12)
    return finish(track, rng)


def stem_snap(rng: np.random.Generator) -> np.ndarray:
    """The test for dry: a small stem that snaps instead of bending."""
    track = silence(0.3)
    place(track, struck(rng, (1150, 2300, 3900, 6100), 0.006, 0.0005), 0.02, 1.0)
    place(track, noise(rng, 0.003, 1500, 9000) * np.hanning(samples(0.003)), 0.02, 0.6)
    place(track, noise(rng, 0.002, 1500, 9000) * np.hanning(samples(0.002)), 0.02 + rng.uniform(0.006, 0.014), 0.4)
    return finish(track, rng)


def tent_zip(rng: np.random.Generator, opening: bool) -> np.ndarray:
    """The long zip of the grow tent's door."""
    seconds = 1.15
    track = silence(seconds + 0.25)
    place(track, zipper(rng, seconds, 230, faster=opening), 0.0, 0.8)
    place(track, noise(rng, seconds, 150, 1200) * hump(seconds), 0.0, 0.07)
    place(track, struck(rng, SMALL_METAL, 0.012, 0.001), seconds, 0.35)
    return finish(track, rng, wet=0.1)


def dial_tick(rng: np.random.Generator) -> np.ndarray:
    return struck(rng, PLASTIC, 0.006, 0.0007, 0.02)


def timer_set(rng: np.random.Generator) -> np.ndarray:
    """The outlet timer's dial turned to a new hour: a run of small clicks."""
    track, when = silence(1.3), 0.02
    for i in range(16):
        place(track, dial_tick(rng), when, rng.uniform(0.7, 1.0))
        when += rng.uniform(0.035, 0.05) + (0.16 if i == 8 else 0.0)                       # a second grip
    return finish(track, rng)


def timer_click(rng: np.random.Generator) -> np.ndarray:
    """The timer switching the lamp on or off by itself."""
    track = silence(0.4)
    place(track, dial_tick(rng), 0.01, 0.35)
    place(track, struck(rng, (520, 1080, 1950, 3300), 0.018, 0.0012), 0.05, 1.0)
    return finish(track, rng)


def timer_run(rng: np.random.Generator) -> np.ndarray:
    """The timer's little motor, close up: a whir with a tick in every turn of the gear."""
    seconds = 4.0
    whir = loop_tones(rng, seconds, [(60, 0.5), (120, 1.0), (240, 0.4), (600, 0.12), (1800, 0.05)])
    track = 0.06 * even(whir) + 0.03 * loop_noise(rng, seconds, band(800, 4000, 1))
    for i in range(8):
        place(track, dial_tick(rng), i * 0.5 + 0.05, 0.6 if i % 2 else 0.8, wrap=True)
    return in_room(track, rng, wet=0.06, loop=True)


def ph_drops(rng: np.random.Generator) -> np.ndarray:
    """Three drops from the test kit into its little vial."""
    track = silence(1.3)
    for i in range(3):
        when = 0.02 + 0.36 * i + rng.uniform(0, 0.05)
        place(track, bubble(rng, rng.uniform(1.0, 1.5), rng.uniform(1.0, 1.8), 1.0), when + 0.003)
        place(track, noise(rng, 0.003, 2500, 9000) * np.hanning(samples(0.003)), when, 0.3)
    return finish(track, rng, wet=0.06)


def ph_shake(rng: np.random.Generator) -> np.ndarray:
    """The vial shaken until the color comes."""
    track = silence(1.1)
    for i in range(7):
        start = 0.02 + 0.125 * i
        bubbles(rng, track, rate=420, start_s=start, end_s=start + 0.05, radius=(0.9, 2.2), rise=(0.4, 1.6))
        place(track, struck(rng, GLASS, 0.008, 0.001), start, 0.12)
    return finish(track, rng)


def spray(rng: np.random.Generator) -> np.ndarray:
    """One squeeze of the spray bottle: the trigger, the mist, the trigger coming back."""
    mist = rng.uniform(0.16, 0.22)
    track = silence(mist + 0.35)
    place(track, struck(rng, PLASTIC, 0.007, 0.0012), 0.01, 0.35)
    shape = np.clip(time_axis(mist) / 0.015, 0, 1) * np.linspace(1, 0.15, samples(mist))
    place(track, noise(rng, mist, 2200, 11000) * shape, 0.03, 0.4)
    bubbles(rng, track, rate=60, start_s=0.03, end_s=0.03 + mist, radius=(0.9, 1.6), gain=0.12)
    place(track, struck(rng, PLASTIC, 0.006, 0.0012), mist + 0.14, 0.25)
    return finish(track, rng)


def leaf_wipe(rng: np.random.Generator) -> np.ndarray:
    """A damp cloth down one leaf, and another."""
    track = rub(rng, [(0.0, 0.3, 0.8), (0.38, 0.34, 1.0)], 500, 3200)
    place(track, crinkle(rng, 0.7, 50, hump(0.7), 900, 4500, (0.003, 0.01)), 0.0, 0.35)
    return finish(track, rng)


def trap_peel(rng: np.random.Generator) -> np.ndarray:
    """The backing pulled off a sticky trap."""
    return finish(tape_rip(rng, 0.55, 120, 300), rng)


def closet_scrub(rng: np.random.Generator) -> np.ndarray:
    """The closet wall scrubbed with a wet cloth, back and forth."""
    track = rub(rng, [(0.22 * i, 0.19, 1.0 if i % 2 else 0.8) for i in range(6)], 600, 4000)
    bubbles(rng, track, rate=40, start_s=0.0, end_s=1.2, radius=(1.2, 2.6), gain=0.12)
    return finish(track, rng, wet=0.14, rt60=0.2)


def gnats(rng: np.random.Generator) -> np.ndarray:
    """Fungus gnats over wet soil: a few very small wings coming near your ear and going away again."""
    seconds = 8.0
    out = silence(seconds)
    for base in (410, 455, 520, 580):
        wander = drift(rng, seconds, 1.4, 1.0)                                              # a gain around 1, used as pitch
        turns = np.cumsum(base * wander ** 0.35) / SR
        turns *= round(turns[-1]) / turns[-1]                                               # whole turns, so the loop has no seam
        wings = sum(np.sin(2 * np.pi * k * turns) / k ** 1.1 for k in range(1, 8))
        near = np.clip(np.log10(drift(rng, seconds, 0.6, 6.0)) + 0.15, 0, None)              # mostly far away
        out += wings * near
    return filtered(unit(out), band(300, 5000, 1), circular=True)


def box_down(rng: np.random.Generator) -> np.ndarray:
    """A delivery box set down on the floor."""
    track = silence(0.6)
    place(track, struck(rng, (64, 112, 190, 330), 0.045, 0.011), 0.02, 1.0)
    place(track, noise(rng, 0.09, 300, 2600) * dying(0.09, 0.022), 0.02, 0.2)
    place(track, struck(rng, (230, 470, 880), 0.012, 0.004), 0.1, 0.3)
    return finish(track, rng, wet=0.12)


def box_open(rng: np.random.Generator) -> np.ndarray:
    """The tape ripped off a delivery box, and the flaps folded back."""
    track = silence(1.5)
    place(track, tape_rip(rng, 0.5, 260, 620), 0.0, 0.7)
    for when in (0.72, 0.98):
        place(track, noise(rng, 0.16, 350, 3200) * hump(0.16), when, 0.16)
        place(track, struck(rng, (240, 480, 900), 0.012, 0.005), when + 0.13, 0.5)
    return finish(track, rng)


# ---------------------------------------------------------------------------
# Version 5, a room that feels lived in: switches, drawers, the hot plate, the light
# ---------------------------------------------------------------------------

def light_switch(rng: np.random.Generator, on: bool) -> np.ndarray:
    """An old wall switch: the spring gives, and the lever slaps over."""
    track = silence(0.35)
    scale = 1.0 if on else 0.86
    place(track, struck(rng, np.multiply(PLASTIC, scale), 0.006, 0.001), 0.01, 0.3)
    place(track, struck(rng, np.multiply(PLASTIC, scale * 0.9), 0.013, 0.0007), 0.032, 1.0)
    place(track, struck(rng, (170, 330, 610), 0.02, 0.003), 0.032, 0.35)                    # the wall behind it
    return finish(track, rng, wet=0.12)


def blinds(rng: np.random.Generator, opening: bool) -> np.ndarray:
    """Cheap blinds on their cord: the slats clatter up, or run down and hit the sill."""
    seconds = 0.9 if opening else 0.65
    track = silence(seconds + 0.45)
    where = rng.beta(1.6, 1.2, 60) if opening else rng.beta(1.2, 1.6, 60)
    for when in where * seconds:
        place(track, struck(rng, (1200, 2100, 3300, 5100), 0.008, 0.0009, 0.15), when, rng.uniform(0.15, 0.6))
    place(track, noise(rng, seconds, 1500, 6000) * hump(seconds, 0.6), 0.0, 0.07)
    if opening:
        place(track, struck(rng, PLASTIC, 0.01, 0.001), seconds + 0.04, 0.7)                # the cord catches
    else:
        place(track, struck(rng, (320, 680, 1300, 2300), 0.03, 0.002), seconds, 0.9)
    return finish(track, rng)


def bottles(rng: np.random.Generator, count: int) -> np.ndarray:
    """Jars and bottles in the fridge door touching."""
    track = silence(0.6)
    for when in rng.exponential(0.07, count):
        place(track, struck(rng, np.multiply(GLASS, rng.uniform(0.6, 1.0)), 0.05, 0.0009, 0.1), min(when, 0.45), rng.uniform(0.2, 0.8))
    return track


def fridge_door(rng: np.random.Generator, opening: bool) -> np.ndarray:
    """The old fridge: the rubber seal letting go, or the door thumping onto it."""
    track = silence(1.0)
    if opening:
        place(track, noise(rng, 0.07, 200, 2200) * np.linspace(0, 1, samples(0.07)) ** 3, 0.0, 0.3)
        place(track, struck(rng, (105, 210, 390), 0.02, 0.005), 0.07, 0.8)
        place(track, bottles(rng, 5), 0.14, 0.2)
    else:
        place(track, noise(rng, 0.18, 100, 900) * np.linspace(0, 1, samples(0.18)) ** 2, 0.0, 0.14)
        place(track, struck(rng, (68, 124, 215, 380), 0.05, 0.008), 0.18, 1.0)
        place(track, bottles(rng, 8), 0.19, 0.24)
    return finish(track, rng, wet=0.12)


def drawer(rng: np.random.Generator, opening: bool) -> np.ndarray:
    """A kitchen drawer on wooden runners, with a few things loose inside."""
    slide = 0.45
    track = silence(slide + 0.45)
    shape = hump(slide, 0.7) if opening else np.linspace(0.4, 1, samples(slide))
    place(track, noise(rng, slide, 180, 2200) * shape * np.clip(0.8 + 0.4 * smooth_curve(rng, slide, 30), 0, 1.3), 0.0, 0.24)
    for when in rng.uniform(0.1, slide + 0.12, 7):
        place(track, struck(rng, SMALL_METAL, 0.02, 0.001, 0.25), when, rng.uniform(0.05, 0.2))
    place(track, struck(rng, WOOD if opening else HOLLOW, 0.03, 0.004), slide, 0.6 if opening else 1.0)
    return finish(track, rng)


def hot_plate_knob(rng: np.random.Generator) -> np.ndarray:
    """The hot plate's knob turned past its clicks, and the coil taking the current."""
    track = silence(0.9)
    for i in range(3):
        place(track, struck(rng, PLASTIC, 0.009, 0.001), 0.02 + 0.11 * i, 0.8)
    t = time_axis(0.5)
    hum = np.sin(2 * np.pi * 120 * t) + 0.4 * np.sin(2 * np.pi * 240 * t + 1)
    place(track, hum * np.clip(t / 0.02, 0, 1) * np.exp(-t / 0.16), 0.3, 0.12)
    for when in (0.42, 0.6):
        place(track, struck(rng, (1900, 3300, 5200), 0.01, 0.0008), when, 0.16)              # metal warming up
    return finish(track, rng)


def noodles_simmer(rng: np.random.Generator) -> np.ndarray:
    """A pan of noodles bubbling on the hot plate."""
    seconds = 6.0
    water = silence(seconds)
    bubbles(rng, water, rate=70, start_s=0, end_s=seconds, radius=(3.0, 9.0), rise=(0.05, 0.4), wrap=True)
    steam = loop_noise(rng, seconds, band(1500, 8000, 1)) * drift(rng, seconds, 1.0, 1.0)
    lid = silence(seconds)
    for when in rng.uniform(0, seconds, 14):
        place(lid, struck(rng, SHEET_METAL, 0.015, 0.0015, 0.1), when, rng.uniform(0.2, 1.0), wrap=True)
    return in_room(even(water) + 0.13 * steam + 0.25 * lid, rng, wet=0.08, loop=True)


def noodles_burn(rng: np.random.Generator) -> np.ndarray:
    """The water's gone: hissing, crackling, and a pan that shouldn't sound like that."""
    seconds = 2.2
    t = time_axis(seconds)
    rise = np.clip(t / 0.5, 0, 1) * np.clip((seconds - t) / 0.5, 0, 1)
    track = 0.16 * noise(rng, seconds, 2500, 11000) * rise * (1 + 0.3 * smooth_curve(rng, seconds, 10))
    track += 0.9 * crinkle(rng, seconds, 55, rise, 1500, 9000, (0.001, 0.003))
    return finish(track, rng, fade_out=0.2)


def smoke_alarm(rng: np.random.Generator) -> np.ndarray:
    """The smoke alarm: three beeps, a rest, and again. The whole building knows about your noodles."""
    seconds = 4.0
    track = silence(seconds)
    t = time_axis(0.5)
    beep = np.tanh(2.0 * np.sin(2 * np.pi * 3120 * t)) + 0.25 * np.sin(2 * np.pi * 6240 * t)
    for i in range(3):
        place(track, fade(beep, 0.004, 0.008), 0.05 + i)
    return in_room(track, rng, wet=0.35, rt60=0.4, loop=True)


def lighter(rng: np.random.Generator) -> np.ndarray:
    """A cheap lighter: the wheel, and a small flame catching."""
    track = silence(0.7)
    wheel = 0.055
    place(track, zipper(rng, wheel, 900, faster=True), 0.01, 0.9)
    place(track, struck(rng, SMALL_METAL, 0.008, 0.0008), 0.07, 0.4)
    flame = noise(rng, 0.4, 150, 1800) * np.clip(time_axis(0.4) / 0.03, 0, 1) * dying(0.4, 0.1)
    place(track, flame, 0.08, 0.22)
    return finish(track, rng)


def candle_out(rng: np.random.Generator) -> np.ndarray:
    """A candle blown out."""
    seconds = 0.4
    puff = noise(rng, seconds, 250, 3200) * hump(seconds, 0.6) * np.linspace(1, 0.4, samples(seconds))
    return finish(puff, rng, wet=0.06, fade_out=0.08)


def flashlight(rng: np.random.Generator, on: bool) -> np.ndarray:
    """The button on the end of a flashlight."""
    track = silence(0.3)
    place(track, struck(rng, PLASTIC, 0.007, 0.0012), 0.01, 0.6 if on else 1.0)
    place(track, struck(rng, np.multiply(SMALL_METAL, 0.8), 0.014, 0.0008), 0.075, 1.0 if on else 0.4)
    return finish(track, rng)


def note_peel(rng: np.random.Generator) -> np.ndarray:
    """A sticky note peeled off the pad."""
    track = silence(0.4)
    place(track, tape_rip(rng, 0.16, 300, 700), 0.0, 0.5)
    place(track, noise(rng, 0.09, 1200, 7000) * dying(0.09, 0.02), 0.16, 0.4)
    return finish(track, rng)


def poster_up(rng: np.random.Generator) -> np.ndarray:
    """A poster unrolled against the wall, smoothed flat, and taped."""
    track = silence(1.9)
    place(track, crinkle(rng, 0.5, 60, hump(0.5), 600, 5000, (0.003, 0.01)), 0.0, 0.5)
    place(track, rub(rng, [(0.0, 0.3, 0.8), (0.36, 0.34, 1.0)], 500, 3500), 0.5, 0.35)
    place(track, tape_rip(rng, 0.2, 350, 800), 1.3, 0.5)
    place(track, struck(rng, WOOD, 0.012, 0.008), 1.64, 0.7)                               # a thumb on the tape
    return finish(track, rng)


def radio_dial(rng: np.random.Generator) -> np.ndarray:
    """The radio tuned from one station to the next: hiss, a whistle sliding past, and a click."""
    seconds = 1.7
    t = time_axis(seconds)
    hiss = noise(rng, seconds, 400, 4200) * (0.6 + 0.3 * smooth_curve(rng, seconds, 8))
    slide = np.abs(np.linspace(-2600, 2100, len(t))) + 60                                   # down through zero and up again
    whistle = np.sin(2 * np.pi * np.cumsum(slide) / SR) * np.exp(-((t - 0.94) / 0.35) ** 2)
    track = filtered(0.3 * hiss + 0.55 * whistle, band(350, 3600, 2)) * np.clip(t / 0.01, 0, 1) * np.clip((seconds - t) / 0.05, 0, 1)
    place(track, struck(rng, PLASTIC, 0.007, 0.001), 0.005, 0.4)
    place(track, struck(rng, PLASTIC, 0.007, 0.001), seconds - 0.12, 0.5)
    return finish(track, rng)


def power_out(rng: np.random.Generator) -> np.ndarray:
    """Everything stopping at once: a clunk in the wall, and every motor in the room running down."""
    seconds = 2.4
    t = time_axis(seconds)
    speed = np.exp(-t / 0.7)
    turns = np.cumsum(120 * speed) / SR
    motors = sum(a * np.sin(2 * np.pi * k * turns + k) for k, a in ((1, 1.0), (2, 0.6), (3, 0.35), (5, 0.15), (7, 0.08)))
    air = noise(rng, seconds, 120, 1600) * speed ** 2
    track = (0.35 * unit(motors) * speed ** 0.7 + 0.08 * air) * np.clip((seconds - t) / 0.4, 0, 1)
    place(track, struck(rng, (84, 170, 330, 620, 1100), 0.05, 0.003), 0.01, 0.9)
    place(track, struck(rng, (84, 160, 300), 0.04, 0.005), 0.09, 0.3)
    return finish(track, rng, wet=0.14, rt60=0.35, fade_out=0.2)


def power_back(rng: np.random.Generator) -> np.ndarray:
    """The power coming back: the clunk again, a hum climbing, and the fridge shuddering awake."""
    seconds = 2.2
    t = time_axis(seconds)
    speed = 1 - np.exp(-t / 0.35)
    turns = np.cumsum(120 * speed) / SR
    hum = sum(a * np.sin(2 * np.pi * k * turns + k) for k, a in ((1, 1.0), (2, 0.6), (3, 0.3), (5, 0.12)))
    track = 0.3 * unit(hum) * speed * np.clip((seconds - t) / 0.9, 0, 1)
    place(track, struck(rng, (90, 185, 350, 680, 1250), 0.045, 0.0025), 0.01, 0.9)
    for i in range(6):
        place(track, struck(rng, SHEET_METAL, 0.03, 0.005), 0.5 + 0.055 * i, 0.3 * 0.75 ** i)
    return finish(track, rng, wet=0.14, rt60=0.35, fade_out=0.3)


def steps_on_stairs(rng: np.random.Generator, leaving: bool) -> np.ndarray:
    """Somebody on the stairs: a couple of floors down and in no hurry, or going away from you."""
    count = 8
    gap = 0.4 if leaving else 0.62
    track = silence(count * gap + 0.6)
    for i in range(count):
        near = 0.78 ** i if leaving else 0.6 + 0.05 * i
        place(track, shoe(rng, 1.2), 0.02 + i * gap * rng.uniform(0.97, 1.03), near)
    return from_the_hall(track, rng, wet=0.8, rt60=1.7, door_hz=1300 if leaving else 700)


# ---------------------------------------------------------------------------
# Version 5: repairs, homemade gear, and gear that's wearing out
# ---------------------------------------------------------------------------

def gear_rummage(rng: np.random.Generator) -> np.ndarray:
    """A hand in the pawn shop's box of odds and ends."""
    track = silence(1.2)
    shape = hump(1.0, 0.5)
    for when in rng.uniform(0, 1.0, 42):
        metal = rng.random() < 0.6
        bit = struck(rng, np.multiply(SMALL_METAL if metal else PLASTIC, rng.uniform(0.6, 1.1)), 0.018 if metal else 0.009, 0.001, 0.2)
        place(track, bit, when, rng.uniform(0.1, 0.6) * shape[samples(when)])
    place(track, noise(rng, 1.0, 400, 3000) * shape, 0.0, 0.05)
    return finish(track, rng)


def gear_pry(rng: np.random.Generator) -> np.ndarray:
    """A plastic case levered open: it complains, then the clips let go one after the other."""
    track = silence(0.9)
    place(track, creak(rng, 0.35, (90, 210)), 0.0, 0.4)
    for i in range(3):
        place(track, struck(rng, PLASTIC, 0.011, 0.0008), 0.36 + 0.07 * i + rng.uniform(0, 0.02), 1.0 - 0.2 * i)
    return finish(track, rng)


def gear_screw(rng: np.random.Generator) -> np.ndarray:
    """Three turns of a screwdriver, the screw biting tighter each time."""
    track = silence(1.2)
    for i in range(3):
        start, length = 0.02 + 0.33 * i, 0.2
        place(track, creak(rng, length, (120 + 50 * i, 200 + 60 * i)), start, 0.3 + 0.2 * i)
        place(track, noise(rng, length, 1500, 6000) * hump(length), start, 0.06)
        place(track, struck(rng, SMALL_METAL, 0.01, 0.0009), start + length + 0.02, 0.3)     # the driver finds the slot again
    return finish(track, rng)


def gear_shut(rng: np.random.Generator) -> np.ndarray:
    """The case pressed back together: click, click."""
    track = silence(0.6)
    for when, strength in ((0.04, 0.8), (0.21, 1.0)):
        place(track, struck(rng, PLASTIC, 0.012, 0.0009), when, strength)
        place(track, struck(rng, (240, 460, 820), 0.015, 0.004), when, 0.35)
    return finish(track, rng)


def foil_unroll(rng: np.random.Generator) -> np.ndarray:
    """A long sheet of kitchen foil off the roll, and torn."""
    track = silence(1.6)
    place(track, crinkle(rng, 0.95, 260, hump(0.95, 0.5), 2200, 12000, (0.0008, 0.003)), 0.0, 0.7)
    for i in range(6):
        place(track, struck(rng, (300, 620, 1150), 0.01, 0.004), 0.08 + 0.14 * i, 0.16)      # the roll bumping round in its box
    place(track, tape_rip(rng, 0.22, 500, 1300), 1.08, 0.6)
    return finish(track, rng)


def foil_press(rng: np.random.Generator) -> np.ndarray:
    """Foil smoothed onto the window with the side of a hand."""
    seconds = rng.uniform(0.55, 0.7)
    track = silence(seconds + 0.15)
    place(track, crinkle(rng, seconds, 230, hump(seconds, 0.6), 2200, 12000, (0.0008, 0.003)), 0.0, 0.7)
    place(track, noise(rng, seconds, 900, 5000) * hump(seconds), 0.0, 0.1)
    return finish(track, rng)


def fan_box_push(rng: np.random.Generator) -> np.ndarray:
    """The fan pushed into its box: cardboard squeaking, then a snug thump."""
    track = silence(0.9)
    place(track, creak(rng, 0.4, (70, 170)), 0.0, 0.4)
    place(track, noise(rng, 0.4, 300, 2500) * hump(0.4), 0.0, 0.14)
    place(track, struck(rng, (96, 180, 310, 560), 0.035, 0.007), 0.44, 1.0)
    return finish(track, rng)


def fan_box_bang(rng: np.random.Generator) -> np.ndarray:
    """Pushed too hard: it goes in all at once, and the table jumps. The whole floor hears it."""
    track = silence(1.1)
    place(track, creak(rng, 0.2, (110, 240)), 0.0, 0.4)
    place(track, struck(rng, (62, 105, 178, 300, 520), 0.09, 0.003), 0.22, 1.0)
    place(track, struck(rng, SHEET_METAL, 0.07, 0.002), 0.225, 0.45)
    place(track, struck(rng, WOOD, 0.03, 0.003), 0.33, 0.45)
    for when in 0.26 + rng.exponential(0.07, 6):
        place(track, struck(rng, SMALL_METAL, 0.015, 0.001, 0.2), min(when, 0.8), rng.uniform(0.05, 0.2))
    return finish(track, rng, wet=0.2, rt60=0.4)


def seam_tape(rng: np.random.Generator) -> np.ndarray:
    """A strip of tape over a seam: pulled, torn, and pressed down."""
    track = silence(1.3)
    place(track, tape_rip(rng, 0.42, 240, 560), 0.0, 0.7)
    place(track, struck(rng, (1400, 2700, 4600), 0.005, 0.0007), 0.5, 0.6)
    place(track, rub(rng, [(0.0, 0.2, 0.8), (0.24, 0.24, 1.0)], 500, 3600), 0.66, 0.3)
    return finish(track, rng)


def filter_pad(rng: np.random.Generator) -> np.ndarray:
    """A new carbon pad pushed into its slot: soft, gritty and quiet."""
    track = silence(0.7)
    place(track, noise(rng, 0.35, 300, 2600) * np.linspace(0.4, 1, samples(0.35)), 0.0, 0.25)
    place(track, unit(grains(rng, 0.4, 500, hump(0.4), 1500, 7000)), 0.0, 0.25)
    place(track, struck(rng, (130, 260, 480), 0.02, 0.01), 0.36, 0.8)
    return finish(track, rng)


def fan_rattling(rng: np.random.Generator) -> np.ndarray:
    """The clip fan wearing out: the same hum, with something loose that ticks on every sweep."""
    seconds = 6.0
    track = even(spin(rng, seconds, 37.5, 7))
    loose = silence(seconds)
    for i in range(48):                                                                    # eight ticks a second, not quite even
        when = (i / 8 + rng.uniform(-0.012, 0.012)) % seconds
        place(loose, struck(rng, (640, 1380, 2500, 4100), 0.01, 0.0011, 0.03), when,
              rng.uniform(0.5, 1.0) * (1.0 if i % 4 else 1.6), wrap=True)
    return track + 9 * loose


def filter_fan_straining(rng: np.random.Generator) -> np.ndarray:
    """The filter fan pulling against a clogged filter: slower, straining, with a thin whistle of air."""
    seconds = 8.0
    t = time_axis(seconds)
    strain = 1 + 0.35 * np.sin(2 * np.pi * 0.5 * t) + 0.15 * np.sin(2 * np.pi * 1.25 * t + 1)
    hum = even(spin(rng, seconds, 21, 9, mains=2.2, low=90, high=900)) * strain
    whistle = loop_noise(rng, seconds, band(1150, 1350, 4)) * np.clip(strain - 0.7, 0, None)
    return hum + 0.9 * whistle


def fan_box_run(rng: np.random.Generator) -> np.ndarray:
    """The homemade fan box: louder than the shop's, boomy like a box, and buzzing at the seams."""
    seconds = 8.0
    t = time_axis(seconds)
    fan = even(spin(rng, seconds, 34, 5, mains=1.1, low=110, high=2600))
    boom = filtered(fan, band(110, 210, 2), circular=True)
    buzz = np.tanh(4 * np.clip(np.sin(2 * np.pi * 120 * t), 0.55, None) - 2.2)
    flap = filtered(buzz * (0.6 + 0.4 * np.sin(2 * np.pi * 3 * t)), band(500, 3200, 1), circular=True)
    return fan + 1.0 * boom + 0.9 * even(flap)


def fan_dead(rng: np.random.Generator) -> np.ndarray:
    """The switch clicks, the motor hums for a moment, and nothing turns."""
    track = silence(1.2)
    place(track, struck(rng, np.multiply(PLASTIC, 0.85), 0.012, 0.0009), 0.02, 1.0)
    t = time_axis(0.7)
    stuck = np.sin(2 * np.pi * 120 * t) + 0.6 * np.sin(2 * np.pi * 240 * t + 1) + 0.25 * np.sin(2 * np.pi * 360 * t)
    place(track, stuck * np.clip(t / 0.03, 0, 1) * np.clip((0.7 - t) / 0.35, 0, 1), 0.06, 0.16)
    place(track, struck(rng, np.multiply(PLASTIC, 0.7), 0.012, 0.0009), 0.9, 0.8)
    return finish(track, rng)


def timer_catch(rng: np.random.Generator) -> np.ndarray:
    """The timer wearing out: the dial catches, strains for a second, then lets the click through."""
    track = silence(1.7)
    for when, strength in ((0.02, 0.7), (0.2, 0.7), (0.42, 0.5)):
        place(track, dial_tick(rng), when, strength)
    place(track, creak(rng, 0.7, (45, 95)), 0.55, 0.22)
    place(track, dial_tick(rng), 1.27, 0.8)
    place(track, struck(rng, (520, 1080, 1950, 3300), 0.018, 0.0012), 1.31, 1.0)
    return finish(track, rng)


def phone_ring(rng: np.random.Generator) -> np.ndarray:
    """The phone ringing: the ringtone it came with, and the buzz underneath. Mom gives it six."""
    seconds = 1.9
    track = silence(seconds)
    notes = [(0.0, 784), (0.16, 988), (0.32, 1175), (0.48, 988), (0.8, 784), (0.96, 988), (1.12, 1319)]
    for when, hz in notes:
        t = time_axis(0.45)
        bar = np.sin(2 * np.pi * hz * t) * np.exp(-t / 0.11) + 0.3 * np.sin(2 * np.pi * 3.93 * hz * t) * np.exp(-t / 0.03)
        place(track, bar * np.clip(t / 0.002, 0, 1), when + 0.01, 0.7)
    t = time_axis(seconds)
    motor = np.tanh(1.6 * np.sin(2 * np.pi * 178 * t) + 0.5 * np.sin(2 * np.pi * 356 * t))
    on = np.clip(t / 0.05, 0, 1) * np.clip((1.45 - t) / 0.08, 0, 1)
    speaker = filtered(track, band(500, 7000, 2))
    return finish(speaker + 0.07 * motor * on, rng, wet=0.1)


def phone_hang_up(rng: np.random.Generator) -> np.ndarray:
    """The end of a call: two short tones going down."""
    track = silence(0.4)
    for when, hz in ((0.005, 620.0), (0.13, 440.0)):
        t = time_axis(0.09)
        place(track, fade(np.sin(2 * np.pi * hz * t) + 0.2 * np.sin(4 * np.pi * hz * t), 0.004, 0.02), when)
    return finish(filtered(track, band(350, 3600, 2)), rng, wet=0.06)


# ---------------------------------------------------------------------------
# What to make: file, how, seed, the version and idea it serves, and a short description for the asset log
# ---------------------------------------------------------------------------

def catalog() -> list[dict]:
    items = []

    def add(version, folder, name, maker, seed, idea, what, takes=1):
        for i in range(takes):
            items.append({"path": f"{folder}/{name}{f'_{i + 1:02d}' if takes > 1 else ''}.wav", "maker": maker,
                          "seed": seed + i, "feature": f"Demo version {version}. {idea}", "what": what,
                          "loop": name.endswith("_Loop")})

    studio, hall, grow, products, cash, ui = ("Environment/Studio", "Environment/Hallway", "Growing", "Products",
                                              "Economy", "UI")

    # Version 2: the door and the hallway
    hide = "Thirty seconds to hide (#273)"
    add(2, studio, "SW_Knock_Police", lambda rng: police_knock(rng, False), 3000, hide, "Three hard police knocks on the front door", 2)
    add(2, studio, "SW_Knock_PoliceLouder", lambda rng: police_knock(rng, True), 3010, hide, "Five harder, faster knocks, halfway through", 2)
    add(2, studio, "SW_Knock_PoliceLast_Loop", police_pounding, 3020, hide, "A fist pounding without stopping, for the last ten seconds")
    people = {"Doreen": (2, "The neighbor (#165)"), "Pruitt": (2, "The landlord (#271)"), "Plumber": (4, "The Plumber collects (#266)")}
    for i, (who, style) in enumerate(KNOCKS.items()):
        add(people[who][0], studio, f"SW_Knock_{who}", lambda rng, s=style: door_knock(rng, **s), 3030 + 10 * i, people[who][1],
            f"{who}'s knock on the front door, heard from inside", 2)
    add(2, studio, "SW_Knock_Wall", wall_knock, 3060, "The neighbor hears your fan (#165, #14)", "Three knocks through the wall from 4A", 2)
    add(2, hall, "SW_Knock_DownHall", knock_down_hall, 3070, "The inspection comes closer (#300)", "Knocking on another door on the floor", 2)
    add(2, hall, "SW_StairDoor", stair_door, 3080, "Visitors arrive (#272)", "The heavy stair door opening and shutting")
    add(2, hall, "SW_Hall_Step", hall_step, 3090, "Visitors arrive (#272)", "One footstep in the hallway, through the front door", 4)
    add(2, hall, "SW_Hall_Whistling", whistling, 3100, "A broken pipe (#299)", "Sal the repairman whistling on the stairs")
    add(2, hall, "SW_Hall_ToolboxDown", toolbox_down, 3101, "A broken pipe (#299)", "A full toolbox set down outside the door")
    add(2, hall, "SW_Dog_Sniff", dog_sniff, 3110, "Smell in the hallway (#231)", "The landlord's small dog sniffing at the bottom of the door", 2)
    add(2, hall, "SW_Dog_Sneeze", dog_sneeze, 3115, "The landlord (#271)", "The landlord's small dog sneezing")
    add(2, studio, "SW_PaperUnderDoor", paper_under_door, 3120, "Notes, cards and flyers (#203, #300, #302)", "Paper pushed under the front door", 2)
    add(2, studio, "SW_Pen_Write", pen_write, 3130, "The inspector's clipboard (#300), later the notebook (#228)", "A pen writing one short line", 2)
    add(2, studio, "SW_Peephole_Cover", peephole_cover, 3140, "The peephole (#272)", "The door viewer's cover swung aside")
    add(2, studio, "SW_Deadbolt_Lock", lambda rng: deadbolt(rng, True), 3141, "A better lock (#154)", "The deadbolt sliding home")
    add(2, studio, "SW_Deadbolt_Unlock", lambda rng: deadbolt(rng, False), 3142, "A better lock (#154)", "The deadbolt drawing back")
    add(2, studio, "SW_FrontDoor_Forced", door_forced, 3143, "A break-in if the lock is cheap (#154)", "The front door giving way")

    # Version 2: the floorboard, hiding things and the room
    stash = "The floorboard stash (#116)"
    add(2, studio, "SW_Floorboard_Pry", floorboard_pry, 3200, f"{stash}, step 1", "The loose board levered up", 2)
    add(2, studio, "SW_Floorboard_Crack", floorboard_crack, 3205, f"{stash}, step 1 gone wrong", "The board cracking, loud enough for the neighbor")
    add(2, studio, "SW_Floorboard_Flush", floorboard_flush, 3206, f"{stash}, step 2", "The board knocked down until it sits level")
    add(2, studio, "SW_Floorboard_Open", floorboard_open, 3207, stash, "The loose board lifted out")
    add(2, studio, "SW_Floorboard_Close", floorboard_close, 3208, stash, "The board dropped back over the hole")
    add(2, studio, "SW_Stash_PutIn", stash_put, 3210, stash, "A bag dropped into the box under the floor", 2)
    add(2, studio, "SW_Mattress_Shift", mattress_shift, 3220, hide, "The mattress lifted and dropped")
    add(2, studio, "SW_Trash_Drop", trash_drop, 3221, "The trash can be searched (#287)", "A bag into the building's bin, and its lid", 2)
    add(2, studio, "SW_Curtain_Close", lambda rng: curtain(rng, True), 3230, "The window to the street (#257)", "Blackout curtains drawn shut")
    add(2, studio, "SW_Curtain_Open", lambda rng: curtain(rng, False), 3231, "The window to the street (#257)", "Blackout curtains drawn open")
    add(2, studio, "SW_Pipe_Burst", pipe_burst, 3240, "A broken pipe (#299)", "The pipe under the sink bursting")
    add(2, studio, "SW_Pipe_Leak_Loop", pipe_leak, 3241, "A broken pipe (#299)", "The leak under the sink, until it's fixed")
    add(2, grow, "SW_Fan_SwitchOn", lambda rng: fan_switch(rng, True), 3250, "A small fan (#14)", "The clip fan's switch, on")
    add(2, grow, "SW_Fan_SwitchOff", lambda rng: fan_switch(rng, False), 3251, "A small fan (#14)", "The clip fan's switch, off")
    add(2, grow, "SW_FilterFan_Loop", filter_fan, 3252, "Smell in the hallway (#231)", "The fan and carbon filter running")

    # Version 3: cash, the notebook and the calendar
    bricks = "Cash bricks (C20, #69)"
    add(3, cash, "SW_CashNote", cash_note, 3300, "Counting cash note by note (#69)", "One banknote counted off", 4)
    add(3, cash, "SW_CashBrick_Square", brick_square, 3310, bricks, "A stack of notes tapped square")
    add(3, cash, "SW_CashBrick_Band", brick_band, 3311, bricks, "A rubber band stretched and snapped around the notes", 2)
    add(3, cash, "SW_CashBrick_Set", brick_set, 3315, bricks, "A banded brick put down with the others", 2)
    add(3, cash, "SW_CashBrick_Open", brick_open, 3320, bricks, "The band rolled off and the notes loosened")
    add(3, cash, "SW_CashNote_ToTheLight", note_to_light, 3321, "A fake bill (#179)", "A banknote snapped tight and held up to the lamp")
    add(3, ui, "SW_Voicemail_Beep", voicemail_beep, 3330, "Voicemails (#297)", "The beep before a voicemail")
    add(3, studio, "SW_Notebook_Page", page_turn, 3340, "The notebook (#228)", "A notebook page turned", 2)
    add(3, studio, "SW_Calendar_CrossOff", calendar_cross, 3345, "The calendar (#303)", "A day crossed off the calendar")
    add(3, studio, "SW_Glass_SetDown", glass_set, 3346, "A customer in visible trouble (#204)", "A glass of water set down by the door")

    # Version 4: tools, curing, bags and the plant
    clean, exact, cure = "Cleaning the scissors (C9)", "Calibrating the scale (C19)", "Drying and curing (#17)"
    add(4, grow, "SW_Scissors_Wipe", scissors_wipe, 3400, clean, "Sticky scissors wiped with a cloth", 3)
    add(4, grow, "SW_Scissors_Clean", scissors_clean, 3405, clean, "Clean scissors snipped twice in the air")
    add(4, products, "SW_Scale_WeightDown", weight_down, 3410, exact, "The calibration weight set on the pan")
    add(4, products, "SW_Scale_Calibrated", scale_calibrated, 3411, exact, "Two rising beeps: the scale is right again")
    add(4, products, "SW_Mylar_Open", mylar_open, 3420, "Smell-proof bags (#266)", "A stiff smell-proof bag pulled open")
    add(4, products, "SW_Mylar_Seal", mylar_seal, 3421, "Smell-proof bags (#266)", "A smell-proof bag pressed shut", 2)
    add(4, grow, "SW_DryingClip", drying_clip, 3430, cure, "A clothespin closing on the drying line", 2)
    add(4, grow, "SW_Branch_Hang", branch_hang, 3435, cure, "A branch hung up to dry")
    add(4, grow, "SW_Stem_Snap", stem_snap, 3436, cure, "A dry stem snapping", 2)
    add(4, products, "SW_CureJar_Open", lambda rng: jar_lid(rng, True), 3440, cure, "A curing jar opened to breathe")
    add(4, products, "SW_CureJar_Close", lambda rng: jar_lid(rng, False), 3441, cure, "A curing jar's lid screwed on")
    add(4, grow, "SW_Tent_ZipOpen", lambda rng: tent_zip(rng, True), 3450, "A second plant slot (#276)", "The grow tent unzipped")
    add(4, grow, "SW_Tent_ZipClose", lambda rng: tent_zip(rng, False), 3451, "A second plant slot (#276)", "The grow tent zipped shut")
    add(4, grow, "SW_Timer_Set", timer_set, 3460, "The outlet timer (#259)", "The timer's dial turned to a new hour")
    add(4, grow, "SW_Timer_Click", timer_click, 3461, "The outlet timer (#259)", "The timer switching the lamp by itself")
    add(4, grow, "SW_Timer_Run_Loop", timer_run, 3462, "The outlet timer (#259)", "The timer ticking, close up")
    add(4, grow, "SW_PhKit_Drops", ph_drops, 3470, "The pH kit (#290)", "Three drops into the test vial")
    add(4, grow, "SW_PhKit_Shake", ph_shake, 3471, "The pH kit (#290)", "The test vial shaken")
    pests = "Pests and mold (#15)"
    add(4, grow, "SW_LeafSpray", spray, 3480, pests, "One squeeze of the spray bottle", 3)
    add(4, grow, "SW_LeafWipe", leaf_wipe, 3485, pests, "Leaves wiped with a damp cloth", 2)
    add(4, grow, "SW_StickyTrap_Peel", trap_peel, 3490, pests, "The backing pulled off a sticky trap")
    add(4, grow, "SW_Closet_Scrub", closet_scrub, 3491, pests, "The closet scrubbed between plants")
    add(4, grow, "SW_Gnats_Loop", gnats, 3492, pests, "Tiny flies over the soil")
    add(4, studio, "SW_Box_Down", box_down, 3495, "The delivery driver (#294)", "A delivery box set down")
    add(4, studio, "SW_Box_Open", box_open, 3496, "The delivery driver (#294)", "Tape ripped off a box and the flaps opened")

    # Version 5: the room
    room, pull = "Hands-on room controls (#262)", "Pull to open (#279)"
    add(5, studio, "SW_LightSwitch_On", lambda rng: light_switch(rng, True), 3500, room, "The wall switch, on")
    add(5, studio, "SW_LightSwitch_Off", lambda rng: light_switch(rng, False), 3501, room, "The wall switch, off")
    add(5, studio, "SW_Blinds_Open", lambda rng: blinds(rng, True), 3502, room, "The blinds pulled up")
    add(5, studio, "SW_Blinds_Close", lambda rng: blinds(rng, False), 3503, room, "The blinds let down")
    add(5, studio, "SW_Fridge_Open", lambda rng: fridge_door(rng, True), 3510, "The fridge (#168)", "The fridge door pulled open")
    add(5, studio, "SW_Fridge_Close", lambda rng: fridge_door(rng, False), 3511, "The fridge (#168)", "The fridge door shut")
    add(5, studio, "SW_Drawer_Open", lambda rng: drawer(rng, True), 3512, pull, "A kitchen drawer pulled open")
    add(5, studio, "SW_Drawer_Close", lambda rng: drawer(rng, False), 3513, pull, "A kitchen drawer pushed shut")
    add(5, studio, "SW_HotPlate_Knob", hot_plate_knob, 3520, "The hot plate (#168)", "The hot plate switched on")
    add(5, studio, "SW_Noodles_Loop", noodles_simmer, 3521, "The hot plate (#168)", "Noodles bubbling in a pan")
    add(5, studio, "SW_Noodles_Burn", noodles_burn, 3522, "The hot plate (#168)", "Noodles burning to the pan")
    add(5, studio, "SW_SmokeAlarm_Loop", smoke_alarm, 3523, "The hot plate (#168)", "The smoke alarm: three beeps and a rest")
    add(5, studio, "SW_Lighter", lighter, 3530, "Candles and a lighter (#281)", "A lighter struck", 3)
    add(5, studio, "SW_Candle_Out", candle_out, 3535, "Candles and a lighter (#281)", "A candle blown out")
    add(5, studio, "SW_Flashlight_On", lambda rng: flashlight(rng, True), 3536, "A flashlight (#284)", "The flashlight clicked on")
    add(5, studio, "SW_Flashlight_Off", lambda rng: flashlight(rng, False), 3537, "A flashlight (#284)", "The flashlight clicked off")
    add(5, studio, "SW_StickyNote_Peel", note_peel, 3538, "Sticky notes (#285)", "A sticky note peeled off the pad")
    add(5, studio, "SW_Poster_Up", poster_up, 3539, "Posters and clutter (#28)", "A poster smoothed out and taped up")
    add(5, studio, "SW_Radio_Dial", radio_dial, 3540, "The radio (#170)", "The radio tuned to its other station")
    add(5, studio, "SW_Power_Out", power_out, 3541, "A power outage (#298)", "The power going, and every motor running down")
    add(5, studio, "SW_Power_Back", power_back, 3542, "A power outage (#298)", "The power coming back")
    add(5, hall, "SW_Steps_StairsBelow", lambda rng: steps_on_stairs(rng, False), 3543, "Footsteps by floor (#283)", "Somebody on the stairs, a couple of floors down")
    add(5, hall, "SW_Steps_StairsLeaving", lambda rng: steps_on_stairs(rng, True), 3544, "Footsteps by floor (#283)", "Somebody going back down the stairs")
    add(5, ui, "SW_PhoneRing", phone_ring, 3545, "Mom calls (#164)", "The phone ringing once. Play it up to six times")
    add(5, ui, "SW_PhoneHangUp", phone_hang_up, 3546, "Mom calls (#164)", "A call ending")

    # Version 5: repairs, homemade gear, and gear that's wearing out
    fix, build, worn = "Home repairs (C23)", "Homemade gear (C24)", "Gear that wears out (C23)"
    add(5, grow, "SW_Repair_Rummage", gear_rummage, 3600, fix, "A hand in the box of odds and ends")
    add(5, grow, "SW_Repair_PryOpen", gear_pry, 3601, f"{fix}, step 1", "A plastic case levered open")
    add(5, grow, "SW_Repair_Screw", gear_screw, 3602, f"{fix}, step 2", "Three turns of a screwdriver", 3)
    add(5, grow, "SW_Repair_SnapShut", gear_shut, 3606, f"{fix}, step 2", "The case pressed back together")
    add(5, grow, "SW_Foil_Unroll", foil_unroll, 3610, f"{build}, foil step 1", "Kitchen foil pulled off the roll and torn")
    add(5, grow, "SW_Foil_Press", foil_press, 3611, f"{build}, foil steps 1 and 2", "Foil smoothed onto the window", 2)
    add(5, grow, "SW_FanBox_Push", fan_box_push, 3620, f"{build}, fan box step 1", "The fan pushed into its box")
    add(5, grow, "SW_FanBox_Bang", fan_box_bang, 3621, f"{build}, fan box step 1 gone wrong", "Pushed too hard, loud enough for the neighbor")
    add(5, grow, "SW_FanBox_Tape", seam_tape, 3622, f"{build}, fan box step 2", "Tape pulled, torn and pressed over a seam")
    add(5, grow, "SW_FanBox_NewPad", filter_pad, 3623, f"{build}, a new pad", "A carbon pad pushed into its slot")
    add(5, grow, "SW_FanBox_Loop", fan_box_run, 3624, build, "The homemade fan box running")
    add(5, grow, "SW_Fan_Rattle_Loop", fan_rattling, 3630, worn, "The clip fan rattling, near the end of its life")
    add(5, grow, "SW_Fan_Dead", fan_dead, 3631, worn, "The switch clicks and nothing turns")
    add(5, grow, "SW_FilterFan_Straining_Loop", filter_fan_straining, 3632, worn, "The filter fan straining against a clogged filter")
    add(5, grow, "SW_Timer_Catch", timer_catch, 3633, worn, "The timer's dial catching before its click")
    return items


def main() -> None:
    make_effects(catalog(), TOOL_NAME, RECIPE_VERSION, RECIPE_DATE, sys.argv[1] if len(sys.argv) > 1 else None)


if __name__ == "__main__":
    main()
