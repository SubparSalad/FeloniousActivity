"""Shared building blocks for the scripts that make sound from code.

make-placeholder-sounds.py (sound effects), make-ambience.py (background loops)
and make-music.py (songs and score cues) all build on this file: filters, noise,
struck objects, rooms, the loudness measure, and writing WAV files and their
rows in SourceArt/asset-log.csv. It makes nothing by itself.

Sounds are numpy arrays at 48 kHz: one column for mono, two for stereo.
"Circular" means the sound wraps around, its end feeding its start, which is
what lets a loop repeat without a seam.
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
TARGET_LUFS = -20.0         # the loudest 400 ms of every one-shot lands here
LOOP_LUFS = -23.0           # a loop or a piece of music averages this over its length
PEAK_CEILING_DB = -1.0      # no sample (or inter-sample peak) above this

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "SourceArt"
LOG = OUT / "asset-log.csv"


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
    spectrum = np.fft.rfft(x, size, axis=0)
    shape = response(np.fft.rfftfreq(size, 1.0 / SR))
    spectrum *= shape if x.ndim == 1 else shape[:, None]
    return np.fft.irfft(spectrum, size, axis=0)[:n]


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


def fade_ends(x: np.ndarray, in_s: float, out_s: float) -> np.ndarray:
    """fade(), for mono or stereo."""
    return fade(x, in_s, out_s) if x.ndim == 1 else np.stack([fade(x[:, c], in_s, out_s) for c in (0, 1)], axis=1)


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


def _window_power(x: np.ndarray, loop: bool) -> np.ndarray:
    """Weighted power of every 400 ms window, 100 ms apart, both channels added up."""
    window, hop = samples(0.4), samples(0.1)
    y = k_weighted(np.concatenate([x, x[:window]]) if loop else x)
    if len(y) < window:
        y = np.concatenate([y, np.zeros((window - len(y),) + y.shape[1:])])
    square = y ** 2 if y.ndim == 1 else np.sum(y ** 2, axis=1)
    total = np.concatenate([[0.0], np.cumsum(square)])
    return ((total[window:] - total[:-window]) / window)[::hop]


def max_momentary_lufs(x: np.ndarray, loop: bool = False) -> float:
    """The loudest 400 ms window, in LUFS. Short sounds count as one window."""
    return -0.691 + 10 * np.log10(np.max(_window_power(x, loop)) + 1e-20)


def average_lufs(x: np.ndarray, loop: bool = False) -> float:
    """Loudness over the whole length (integrated LUFS): near-silent windows don't count."""
    power = _window_power(x, loop)
    loudness = -0.691 + 10 * np.log10(power + 1e-20)
    heard = power[loudness > -70]
    if not len(heard):
        return -70.0
    gate = -0.691 + 10 * np.log10(np.mean(heard)) - 10
    return -0.691 + 10 * np.log10(np.mean(power[loudness > max(gate, -70)]))


def true_peak_db(x: np.ndarray) -> float:
    """Peak level including peaks between samples (4x oversampled)."""
    n = len(x)
    up = np.fft.irfft(np.fft.rfft(x, axis=0), 4 * n, axis=0) * 4
    return 20 * np.log10(max(np.max(np.abs(up)), np.max(np.abs(x))) + 1e-20)


def level(x: np.ndarray, loop: bool = False, average: bool = False) -> tuple[np.ndarray, float, float, bool]:
    """Bring a sound to its loudness, then pull it down if a peak would pass the ceiling.

    One-shots are matched on their loudest moment (TARGET_LUFS). average=True matches
    background loops and music on their whole length instead (LOOP_LUFS).
    """
    measure, target = (average_lufs, LOOP_LUFS) if average else (max_momentary_lufs, TARGET_LUFS)
    gain_db = target - measure(x, loop)
    limited = False
    peak_after = true_peak_db(x) + gain_db
    if peak_after > PEAK_CEILING_DB:
        gain_db -= peak_after - PEAK_CEILING_DB
        limited = True
    y = x * 10 ** (gain_db / 20)
    return y, measure(y, loop), true_peak_db(y), limited


# ---------------------------------------------------------------------------
# Loops and stereo: used by the background and music scripts
# ---------------------------------------------------------------------------

def rms(x: np.ndarray) -> float:
    return float(np.sqrt(np.mean(x ** 2)) + 1e-12)


def even(x: np.ndarray) -> np.ndarray:
    """Scale to an average level of 1, to balance steady layers before mixing."""
    return x / rms(x)


def slope(db_per_octave: float, corner: float = 100.0):
    """A straight tilt: -3 is pink noise, -6 brown. Flat below the corner."""
    return lambda f: (np.maximum(f, corner) / corner) ** (db_per_octave / 6.0206)


def shaped(*responses):
    """Several filter shapes in a row."""
    def response(f: np.ndarray) -> np.ndarray:
        h = np.ones_like(f)
        for r in responses:
            h = h * r(f)
        return h
    return response


def loop_noise(rng: np.random.Generator, seconds: float, *responses) -> np.ndarray:
    """Noise that repeats without a seam, shaped by the given filters, at an average level of 1."""
    return even(filtered(rng.standard_normal(samples(seconds)), shaped(*responses), circular=True))


def drift(rng: np.random.Generator, seconds: float, fastest_hz: float, depth_db: float) -> np.ndarray:
    """A slow random swell that repeats without a seam, as a gain around 1."""
    n = samples(seconds)
    top = max(1, int(fastest_hz * seconds))
    spectrum = np.zeros(n // 2 + 1, dtype=complex)
    spectrum[1:top + 1] = rng.standard_normal(top) + 1j * rng.standard_normal(top)
    curve = even(np.fft.irfft(spectrum, n))
    return 10 ** (depth_db * np.clip(curve, -2.5, 2.5) / 20)


def loop_tones(rng: np.random.Generator, seconds: float, tones) -> np.ndarray:
    """Steady tones, each nudged to a whole number of cycles so the loop has no seam."""
    t = time_axis(seconds)
    out = np.zeros_like(t)
    for f, amp in tones:
        whole = round(f * seconds) / seconds
        out += amp * np.sin(2 * np.pi * whole * t + rng.uniform(0, 2 * np.pi))
    return out


def lay(track: np.ndarray, clip: np.ndarray, start: int, gain=1.0, wrap: bool = True) -> None:
    """Add a clip into a track from a sample number. gain can be a (left, right) pair.
    wrap=True folds whatever runs past the end back to the start, for loops."""
    n = len(track)
    if track.ndim == 2 and clip.ndim == 1:
        clip = clip[:, None] * np.broadcast_to(np.asarray(gain, dtype=float), (2,))
    else:
        clip = clip * gain
    if wrap:
        start %= n
    at = 0
    while at < len(clip) and start < n:
        chunk = min(len(clip) - at, n - start)
        track[start:start + chunk] += clip[at:at + chunk]
        at += chunk
        if not wrap:
            return
        start = 0


def tail_response(rng: np.random.Generator, rt60: float, low: float, high: float, build_up: float = 0.02,
                  channels: int = 1) -> np.ndarray:
    """A bigger space than room_response: a hallway, a street or a studio reverb. Two channels differ, so it's wide."""
    seconds = rt60 * 1.1
    t = time_axis(seconds)
    shape = 10 ** (-3 * t / rt60) * np.clip(t / build_up, 0, 1)
    out = np.stack([filtered(rng.standard_normal(len(t)), band(low, high, 1)) * shape for _ in range(channels)], axis=1)
    out /= np.sqrt(np.sum(out ** 2, axis=0))
    return out[:, 0] if channels == 1 else out


def in_space(x: np.ndarray, response: np.ndarray, wet: float, loop: bool) -> np.ndarray:
    """Add a space's echo to a sound. A stereo response makes the result stereo."""
    def one(channel, ir):
        return convolve_circular(channel, ir) if loop else convolve(channel, ir)
    if response.ndim == 1 and x.ndim == 1:
        echo = one(x, response)
    else:
        left_right = [(x if x.ndim == 1 else x[:, c], response if response.ndim == 1 else response[:, c]) for c in (0, 1)]
        echo = np.stack([one(channel, ir) for channel, ir in left_right], axis=1)
    dry = x if x.ndim == echo.ndim else np.stack([x, x], axis=1)
    if not loop:
        dry = np.concatenate([dry, np.zeros((len(echo) - len(dry),) + dry.shape[1:])])
    return dry + wet * echo


def seam_jump(x: np.ndarray) -> float:
    """How big the step from a loop's last sample to its first is, next to its usual biggest steps.
    Above 1 would click."""
    steps = np.abs(np.diff(x, axis=0))
    return float(np.max(np.abs(x[0] - x[-1])) / (np.max(steps) + 1e-12))


# ---------------------------------------------------------------------------
# Files
# ---------------------------------------------------------------------------

def write_wav(path: Path, x: np.ndarray) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    pcm = np.clip(np.round(x * 32767), -32768, 32767).astype("<i2")
    with wave.open(str(path), "wb") as f:
        f.setnchannels(1 if x.ndim == 1 else x.shape[1])
        f.setsampwidth(2)
        f.setframerate(SR)
        f.writeframes(pcm.tobytes())


LOG_FIELDS = ["File", "Kind", "Tool", "Model", "Prompt", "Settings", "Date", "Plan", "GenerationId", "Status", "Notes"]


def update_asset_log(rows: list[dict], tool_name: str) -> None:
    """Replace one script's rows in the asset log and keep everyone else's."""
    existing = []
    if LOG.exists():
        with LOG.open(newline="", encoding="utf-8") as f:
            existing = [r for r in csv.DictReader(f) if r.get("Tool") != tool_name]
    merged = sorted(existing + rows, key=lambda r: r["File"])
    LOG.parent.mkdir(parents=True, exist_ok=True)
    with LOG.open("w", newline="", encoding="utf-8") as f:
        writer = csv.DictWriter(f, fieldnames=LOG_FIELDS, lineterminator="\n")
        writer.writeheader()
        for row in merged:
            writer.writerow({k: row.get(k, "") for k in LOG_FIELDS})


def make_background(item: dict) -> tuple[str, dict]:
    """Make one file of a background or music catalog, and return its report line and asset log row."""
    rng = np.random.default_rng(item["seed"])
    x = item["maker"](rng)
    loop, average = item["loop"], item["average"]
    x = filtered(x, band(25, None), circular=loop)
    if not loop:
        x = fade_ends(x, 0.001, item.get("fade_out", 0.05))
    y, lufs, peak, limited = level(x, loop=loop, average=average)
    if loop and seam_jump(y) > 1:
        raise SystemExit(f"{item['path']} would click where it repeats. That's a bug in its recipe.")
    write_wav(OUT / item["path"], y)
    channels = "stereo" if y.ndim == 2 else "mono"
    note = " (held under the peak ceiling)" if limited else ""
    line = f"{item['path']:50} {len(y) / SR:6.2f}s {channels:7} {lufs:6.1f} LUFS {peak:6.1f} dB{note}"
    loudness = f"averages {LOOP_LUFS:g} LUFS" if average else f"loudest 400 ms at {TARGET_LUFS:g} LUFS"
    return line, {
        "File": f"SourceArt/{item['path']}",
        "Kind": item["kind"] + (" (loop)" if loop else ""),
        "Tool": item["tool"],
        "Model": "Procedural synthesis, no AI service",
        "Prompt": item["what"],
        "Settings": f"48 kHz 16-bit {channels}, {loudness}, peaks under {PEAK_CEILING_DB:g} dB",
        "Date": item["date"],
        "Plan": "Free",
        "GenerationId": f"recipe {item['recipe']}, seed {item['seed']}",
        "Status": "Placeholder",
        "Notes": item["notes"],
    }


def make_backgrounds(items: list[dict], tool_name: str, only: str | None) -> None:
    """Make a whole catalog and update the asset log. only="Rain" makes just the files with Rain in their name."""
    chosen = [i for i in items if not only or only.lower() in i["path"].lower()]
    if not chosen:
        sys.exit(f"Nothing in this script's list has '{only}' in its name.")
    rows = {}
    for item in chosen:
        line, row = make_background(item)
        print(line, flush=True)
        rows[row["File"]] = row
    if only and LOG.exists():
        with LOG.open(newline="", encoding="utf-8") as f:
            for old in csv.DictReader(f):
                if old.get("Tool") == tool_name:
                    rows.setdefault(old["File"], old)
    update_asset_log(list(rows.values()), tool_name)
    print(f"\nWrote {len(chosen)} files under SourceArt/Audio/ and updated SourceArt/asset-log.csv.")
