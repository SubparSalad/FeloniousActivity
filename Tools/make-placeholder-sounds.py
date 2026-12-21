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

It needs numpy: sudo pacman -S python-numpy

It writes 48 kHz, 16-bit mono WAV files under SourceArt/, in folders that match
Content/FeloniousActivity/, levels them all to the same loudness, prints a
table of what it made, and updates its rows in SourceArt/asset-log.csv.
"""

from __future__ import annotations

import csv
import sys
import wave
from pathlib import Path

try:
    import numpy as np
except ImportError:
    sys.exit("This script needs numpy. Install it with: sudo pacman -S python-numpy")

SR = 48_000                 # sample rate, Hz
TARGET_LUFS = -20.0         # loudest 400 ms of every sound lands here
PEAK_CEILING_DB = -1.0      # no sample (or inter-sample peak) above this
RECIPE_VERSION = "1"        # bump when a recipe changes, so the asset log shows it
RECIPE_DATE = "2026-12-21"  # the date this recipe version was written

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "SourceArt"
LOG = OUT / "asset-log.csv"
TOOL_NAME = "Tools/make-placeholder-sounds.py"


# ---------------------------------------------------------------------------
# Building blocks
# ---------------------------------------------------------------------------

def samples(seconds: float) -> int:
    return int(round(seconds * SR))


def time_axis(seconds: float) -> np.ndarray:
    return np.arange(samples(seconds)) / SR


def next_pow2(n: int) -> int:
    return 1 << (int(n) - 1).bit_length()


def band(low: float | None, high: float | None, order: int = 2):
    """A smooth band-pass shape (Butterworth magnitude), for filtering noise."""
    def response(f: np.ndarray) -> np.ndarray:
        f = np.maximum(f, 1e-3)
        h = np.ones_like(f)
        if low:
            h /= np.sqrt(1.0 + (low / f) ** (2 * order))
        if high:
            h /= np.sqrt(1.0 + (f / high) ** (2 * order))
        return h
    return response


def filtered(x: np.ndarray, response, circular: bool = False) -> np.ndarray:
    """Filter in the frequency domain. circular=True keeps a loop seamless."""
    n = len(x)
    size = n if circular else next_pow2(n + SR // 5)
    spectrum = np.fft.rfft(x, size)
    spectrum *= response(np.fft.rfftfreq(size, 1.0 / SR))
    return np.fft.irfft(spectrum, size)[:n]


def noise(rng: np.random.Generator, seconds: float, low=None, high=None, order=2) -> np.ndarray:
    x = rng.standard_normal(samples(seconds))
    if low or high:
        x = filtered(x, band(low, high, order))
    return x / (np.sqrt(np.mean(x ** 2)) + 1e-12)


def convolve(a: np.ndarray, b: np.ndarray) -> np.ndarray:
    size = next_pow2(len(a) + len(b) - 1)
    out = np.fft.irfft(np.fft.rfft(a, size) * np.fft.rfft(b, size), size)
    return out[: len(a) + len(b) - 1]


def convolve_circular(a: np.ndarray, b: np.ndarray) -> np.ndarray:
    """Convolution that wraps around, so a loop's reverb tail feeds its start."""
    n = len(a)
    b = np.pad(b, (0, max(0, n - len(b))))[:n] if len(b) <= n else fold(b, n)
    return np.fft.irfft(np.fft.rfft(a) * np.fft.rfft(b), n)


def fold(x: np.ndarray, n: int) -> np.ndarray:
    out = np.zeros(n)
    for start in range(0, len(x), n):
        chunk = x[start:start + n]
        out[: len(chunk)] += chunk
    return out


def ringing(freqs, decays, amps, seconds: float, rng: np.random.Generator) -> np.ndarray:
    """What an object sounds like when struck once: a sum of decaying tones (modes)."""
    t = time_axis(seconds)
    out = np.zeros_like(t)
    for f, tau, a in zip(freqs, decays, amps):
        out += a * np.exp(-t / tau) * np.sin(2 * np.pi * f * t + rng.uniform(0, 2 * np.pi))
    return out


def unit(x: np.ndarray) -> np.ndarray:
    """Scale so the loudest sample is 1, to balance layers before mixing."""
    return x / (np.max(np.abs(x)) + 1e-12)


def soft_pulse(width_s: float) -> np.ndarray:
    """A knuckle or fingertip hit: a short raised-cosine push."""
    n = max(3, samples(width_s))
    return np.sin(np.linspace(0, np.pi, n)) ** 2


def place(track: np.ndarray, clip: np.ndarray, at_s: float, gain: float = 1.0, wrap: bool = False) -> None:
    """Add a clip into a track at a time. wrap=True folds overflow back to the start (loops)."""
    start = samples(at_s)
    if wrap:
        idx = (start + np.arange(len(clip))) % len(track)
        np.add.at(track, idx, gain * clip)
        return
    if start >= len(track):
        return
    end = min(len(track), start + len(clip))
    track[start:end] += gain * clip[: end - start]


def fade(x: np.ndarray, in_s: float = 0.002, out_s: float = 0.02) -> np.ndarray:
    x = x.copy()
    n_in, n_out = samples(in_s), samples(out_s)
    if n_in:
        x[:n_in] *= np.sin(np.linspace(0, np.pi / 2, n_in)) ** 2
    if n_out:
        x[-n_out:] *= np.cos(np.linspace(0, np.pi / 2, n_out)) ** 2
    return x


def trim_silence(x: np.ndarray, threshold_db: float = -70.0, keep_s: float = 0.03) -> np.ndarray:
    """Cut the silent end of a reverb tail, keeping a little air."""
    level = np.abs(x) / (np.max(np.abs(x)) + 1e-12)
    loud = np.nonzero(level > 10 ** (threshold_db / 20))[0]
    end = min(len(x), (loud[-1] if len(loud) else len(x)) + samples(keep_s))
    return x[:end]


def room_response(rng: np.random.Generator, rt60: float = 0.3, brightness: float = 5000.0) -> np.ndarray:
    """A small carpeted apartment: a few early bounces and a short, soft tail."""
    seconds = rt60 * 1.1
    t = time_axis(seconds)
    tail = filtered(rng.standard_normal(len(t)), band(120, brightness, 1))
    tail *= 10 ** (-3 * t / rt60)
    onset = np.clip(t / 0.012, 0, 1)          # the tail builds up after the first bounces
    ir = tail * onset * 0.5
    for delay, gain in [(0.0029, 0.55), (0.0051, 0.45), (0.0083, 0.4), (0.0117, 0.32), (0.0163, 0.26)]:
        ir[samples(delay)] += gain * rng.choice([-1.0, 1.0])
    return ir / np.sqrt(np.sum(ir ** 2))


def in_room(x: np.ndarray, rng: np.random.Generator, wet: float, rt60: float = 0.3,
            loop: bool = False) -> np.ndarray:
    ir = room_response(rng, rt60)
    if loop:
        return x + wet * convolve_circular(x, ir)
    dry = np.pad(x, (0, len(ir) - 1))
    return dry + wet * convolve(x, ir)


# ---------------------------------------------------------------------------
# Loudness: ITU-R BS.1770 (the measure behind LUFS), done in the frequency domain
# ---------------------------------------------------------------------------

def _biquad_power(b, a, f: np.ndarray) -> np.ndarray:
    z = np.exp(-1j * 2 * np.pi * f / SR)
    num = b[0] + b[1] * z + b[2] * z ** 2
    den = a[0] + a[1] * z + a[2] * z ** 2
    return np.abs(num / den)


def k_weighted(x: np.ndarray) -> np.ndarray:
    shelf_b, shelf_a = (1.53512485958697, -2.69169618940638, 1.19839281085285), (1.0, -1.69065929318241, 0.73248077421585)
    hp_b, hp_a = (1.0, -2.0, 1.0), (1.0, -1.99004745483398, 0.99007225036621)
    return filtered(x, lambda f: _biquad_power(shelf_b, shelf_a, f) * _biquad_power(hp_b, hp_a, f))


def max_momentary_lufs(x: np.ndarray, loop: bool = False) -> float:
    """The loudest 400 ms window, in LUFS. Short sounds count as one window."""
    window, hop = samples(0.4), samples(0.1)
    y = k_weighted(np.concatenate([x, x[:window]]) if loop else x)
    if len(y) < window:
        y = np.pad(y, (0, window - len(y)))
    power = np.convolve(y ** 2, np.ones(window) / window, mode="valid")[::hop]
    return -0.691 + 10 * np.log10(np.max(power) + 1e-20)


def true_peak_db(x: np.ndarray) -> float:
    """Peak level including peaks between samples (4x oversampled)."""
    n = len(x)
    up = np.fft.irfft(np.fft.rfft(x), 4 * n) * 4
    return 20 * np.log10(max(np.max(np.abs(up)), np.max(np.abs(x))) + 1e-20)


def level(x: np.ndarray, loop: bool = False) -> tuple[np.ndarray, float, float, bool]:
    """Bring a sound to TARGET_LUFS, then pull it down if a peak would pass the ceiling."""
    gain_db = TARGET_LUFS - max_momentary_lufs(x, loop)
    limited = False
    peak_after = true_peak_db(x) + gain_db
    if peak_after > PEAK_CEILING_DB:
        gain_db -= peak_after - PEAK_CEILING_DB
        limited = True
    y = x * 10 ** (gain_db / 20)
    return y, max_momentary_lufs(y, loop), true_peak_db(y), limited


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


def bubble(rng: np.random.Generator, radius_mm: float, rise: float, amp: float) -> np.ndarray:
    """One small air bubble in water: a tone that rises in pitch and dies away fast."""
    f0 = 3.26 / (radius_mm / 1000)                    # the Minnaert resonance of a bubble
    damping = 0.043 * f0 + 0.0014 * f0 ** 1.5
    seconds = min(5 / damping, 0.09)
    t = time_axis(seconds)
    freq = f0 * (1 + rise * damping * t)
    shape = np.exp(-damping * t) * (1 - np.exp(-t / 0.0004))
    return amp * shape * np.sin(2 * np.pi * np.cumsum(freq) / SR)


def bubbles(rng, track: np.ndarray, rate: float, start_s: float, end_s: float,
            radius=(1.3, 5.0), rise=(0.1, 0.6), gain=1.0, wrap=False) -> None:
    count = rng.poisson(rate * (end_s - start_s))
    for when in rng.uniform(start_s, end_s, count):
        r = float(np.exp(rng.uniform(np.log(radius[0]), np.log(radius[1]))))
        b = bubble(rng, r, rng.uniform(*rise), (r / 3.0) ** 0.7 * rng.uniform(0.35, 1.0))
        place(track, b, when, gain, wrap=wrap)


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
    style = KNOCKS[who]
    seconds = style["hits"][-1][0] + 0.6
    track = np.zeros(samples(seconds))
    for when, strength in style["hits"]:
        when = max(0.0, when + rng.uniform(-style["jitter"], style["jitter"]))
        strength *= rng.uniform(0.92, 1.06)
        contact = style["contact"] * rng.uniform(0.9, 1.1) * (1.15 - 0.3 * strength)
        door = ringing([78, 131, 187, 246, 334, 455, 612, 826, 1110],
                       [0.085, 0.07, 0.06, 0.05, 0.04, 0.03, 0.021, 0.015, 0.01],
                       np.array([1.0, 0.9, 0.8, 0.7, 0.55, 0.45, 0.35, 0.25, 0.15]) * rng.uniform(0.8, 1.2, 9),
                       0.5, rng)
        # A shorter contact (a harder knock) puts more energy into the door's higher tones.
        thud = convolve(soft_pulse(contact), door) / (contact * SR)
        knuckle = noise(rng, 0.0016, 1500, 6000) * np.hanning(samples(0.0016))
        place(track, thud, when, strength)
        place(track, knuckle, when, 0.25 * strength ** 2)
    return fade(trim_silence(in_room(track, rng, wet=0.22, rt60=0.4)), 0.0005, 0.04)


def bill_flick(rng: np.random.Generator, strength: float) -> np.ndarray:
    """One banknote counted off a stack: a thumb slide, a crisp snap and a short flutter."""
    slide_len = rng.uniform(0.025, 0.04)
    seconds = slide_len + 0.08
    track = np.zeros(samples(seconds))
    slide = noise(rng, slide_len, 2000, 7000) * np.linspace(0, 1, samples(slide_len)) ** 2
    place(track, slide, 0.0, 0.18)
    snap_len = 0.04
    decay = rng.uniform(0.005, 0.01)
    snap = noise(rng, snap_len, 1200, 9000) * np.exp(-time_axis(snap_len) / decay)
    body = noise(rng, snap_len, 300, 1500) * np.exp(-time_axis(snap_len) / 0.014)
    place(track, snap, slide_len, 1.0)
    place(track, body, slide_len, 0.3)
    flutter_len = 0.05
    flap = 0.5 + 0.5 * np.sin(2 * np.pi * rng.uniform(22, 32) * time_axis(flutter_len))
    flutter = noise(rng, flutter_len, 600, 4000) * flap * np.linspace(1, 0, samples(flutter_len))
    place(track, flutter, slide_len + 0.01, 0.12)
    return strength * track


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
    return items


# ---------------------------------------------------------------------------
# Files
# ---------------------------------------------------------------------------

def write_wav(path: Path, x: np.ndarray) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    pcm = np.clip(np.round(x * 32767), -32768, 32767).astype("<i2")
    with wave.open(str(path), "wb") as f:
        f.setnchannels(1)
        f.setsampwidth(2)
        f.setframerate(SR)
        f.writeframes(pcm.tobytes())


LOG_FIELDS = ["File", "Kind", "Tool", "Model", "Prompt", "Settings", "Date", "Plan", "GenerationId", "Status", "Notes"]


def update_asset_log(rows: list[dict]) -> None:
    """Replace this script's rows in the asset log and keep everyone else's."""
    existing = []
    if LOG.exists():
        with LOG.open(newline="", encoding="utf-8") as f:
            existing = [r for r in csv.DictReader(f) if r.get("Tool") != TOOL_NAME]
    merged = sorted(existing + rows, key=lambda r: r["File"])
    LOG.parent.mkdir(parents=True, exist_ok=True)
    with LOG.open("w", newline="", encoding="utf-8") as f:
        writer = csv.DictWriter(f, fieldnames=LOG_FIELDS, lineterminator="\n")
        writer.writeheader()
        for row in merged:
            writer.writerow({k: row.get(k, "") for k in LOG_FIELDS})


def main() -> None:
    rows = []
    print(f"{'File':48} {'Length':>7} {'Loudest':>9} {'Peak':>8}")
    for item in catalog():
        rng = np.random.default_rng(item["seed"])
        x = item["maker"](rng)
        x = filtered(x, band(25, None), circular=item["loop"])   # remove rumble below hearing
        if not item["loop"]:
            x = fade(x, 0.0005, 0.01)            # so every one-shot starts and ends at exactly zero
        y, lufs, peak, limited = level(x, loop=item["loop"])
        write_wav(OUT / item["path"], y)
        note = " (held under the peak ceiling)" if limited else ""
        print(f"{item['path']:48} {len(y) / SR:6.2f}s {lufs:6.1f} LUFS {peak:5.1f} dB{note}")
        rows.append({
            "File": f"SourceArt/{item['path']}",
            "Kind": "Sound (loop)" if item["loop"] else "Sound",
            "Tool": TOOL_NAME,
            "Model": "Procedural synthesis, no AI service",
            "Prompt": item["what"],
            "Settings": f"48 kHz 16-bit mono, loudest 400 ms at {TARGET_LUFS:g} LUFS, peaks under {PEAK_CEILING_DB:g} dB",
            "Date": RECIPE_DATE,
            "Plan": "Free",
            "GenerationId": f"recipe {RECIPE_VERSION}, seed {item['seed']}",
            "Status": "Placeholder",
            "Notes": item["feature"],
        })
    update_asset_log(rows)
    print(f"\nWrote {len(rows)} sounds under SourceArt/ and updated SourceArt/asset-log.csv.")


if __name__ == "__main__":
    main()
