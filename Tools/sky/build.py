#!/usr/bin/env python3
"""Turns the raw sources into the sky's data tables and textures.

    nice -n 19 python3 Tools/sky/build.py

Writes DT_SkyStars.csv and DT_SkyFigures.csv to Data/World/Sky, the moon and cloud textures to
SourceArt/Environment/Sky, and the big Milky Way map to ~/Dev/sky-sources/built (not committed:
Unreal keeps its own compressed copy). SKY_SOURCES and SKY_OUT change the folders for testing.
"""

import json
import math
import os
import pathlib
import shutil
import subprocess
import sys

import numpy as np
from PIL import Image

sys.path.insert(0, str(pathlib.Path(__file__).parent))
import skylib

SOURCES = pathlib.Path(os.environ.get("SKY_SOURCES", skylib.SOURCES))
OUT = pathlib.Path(os.environ["SKY_OUT"]) if "SKY_OUT" in os.environ else None
DATA = OUT / "data" if OUT else skylib.DATA
ART = OUT / "art" if OUT else skylib.ROOT / "SourceArt/Environment/Sky"
BUILT = SOURCES / "built"


def probe(path):
    out = subprocess.run(["ffprobe", "-v", "error", "-select_streams", "v:0", "-show_entries",
                          "stream=width,height", "-of", "csv=p=0", str(path)], capture_output=True, check=True, text=True)
    return tuple(int(v) for v in out.stdout.strip().split(",")[:2])


def read_image(path, pix_fmt, dtype, channels):
    w, h = probe(path)
    raw = subprocess.run(["ffmpeg", "-v", "error", "-i", str(path), "-f", "rawvideo", "-pix_fmt", pix_fmt, "-"],
                         capture_output=True, check=True).stdout
    return np.frombuffer(raw, dtype).reshape(h, w, channels) if channels > 1 else np.frombuffer(raw, dtype).reshape(h, w)


def read_exr(path):
    w, h = probe(path)
    raw = subprocess.run(["ffmpeg", "-v", "error", "-i", str(path), "-f", "rawvideo", "-pix_fmt", "gbrpf32le", "-"],
                         capture_output=True, check=True).stdout
    g, b, r = np.frombuffer(raw, np.float32).reshape(3, h, w)
    return np.stack([r, g, b], axis=-1)


def write_exr(path, rgb):
    h, w, _ = rgb.shape
    planes = np.stack([rgb[..., 1], rgb[..., 2], rgb[..., 0]]).astype(np.float32)
    subprocess.run(["ffmpeg", "-v", "error", "-y", "-f", "rawvideo", "-pix_fmt", "gbrpf32le", "-s", f"{w}x{h}",
                    "-i", "-", "-compression", "zip16", "-format", "half", str(path)], input=planes.tobytes(), check=True)


def vtext(v):
    return "(X=%.6f,Y=%.6f,Z=%.6f)" % tuple(v)


def load(name):
    return json.loads((SOURCES / name).read_text(encoding="utf-8"))


def real_stars(s):
    for f in load("stars.6.json")["features"]:
        ra, dec = f["geometry"]["coordinates"]
        mag = float(f["properties"]["mag"])
        try:
            bv = float(f["properties"]["bv"])
        except (TypeError, ValueError):
            bv = 0.6
        if mag <= s["FaintestMagnitude"]:
            yield ra % 360, dec, mag, bv


def joke_figures(s):
    """The made-up constellations as (id, name, nickname, stars, segments)."""
    rng = np.random.default_rng(420)
    for fig in json.loads((skylib.ROOT / "Tools/sky/jokes.json").read_text())["figures"]:
        points = [skylib.tangent(fig["ra"], fig["dec"], s, x, y) + (mag,) for x, y, mag in fig["points"]]
        stars = [(ra, dec, mag, float(rng.uniform(-0.1, 1.4))) for ra, dec, mag in points]
        segments = []
        for path in fig["lines"]:
            for a, b in zip(path, path[1:]):
                segments += [points[a][:2], points[b][:2]]
        yield fig["id"], fig["name"], fig["nickname"], stars, segments


def real_figures():
    names = {f["id"]: f["properties"]["name"] for f in load("constellations.json")["features"]}
    merged = {}
    for f in load("constellations.lines.json")["features"]:
        segments = merged.setdefault(f["id"], [])
        for path in f["geometry"]["coordinates"]:
            for a, b in zip(path, path[1:]):
                segments += [(a[0] % 360, a[1]), (b[0] % 360, b[1])]
    for ident, segments in merged.items():
        yield ident, names.get(ident, ident), "", segments


def build_tables(s):
    stars = list(real_stars(s))
    jokes = list(joke_figures(s))
    # A real star brighter than the joke's own inside its outline would spoil the shape.
    for ident, _, _, mine, _ in jokes:
        centre = np.mean(skylib.vec([p[0] for p in mine], [p[1] for p in mine]), axis=0)
        centre /= np.linalg.norm(centre)
        inside = [m for ra, dec, m, _ in stars if m < 3.0 and np.dot(skylib.vec(ra, dec), centre) > math.cos(math.radians(8))]
        print(f"{ident}: {len(mine)} stars, {len(inside)} real stars brighter than 3.0 within 8 degrees {sorted(inside)}")
        stars += mine
    with open(DATA / "DT_SkyStars.csv", "w", newline="") as f:
        f.write("Name,Direction,Magnitude,Color\n")
        for i, (ra, dec, mag, bv) in enumerate(sorted(stars, key=lambda t: t[2])):
            rgb = skylib.star_rgb(bv)
            f.write('S%d,"%s",%.2f,"(R=%.3f,G=%.3f,B=%.3f,A=1.0)"\n' % (i, vtext(skylib.vec(ra, dec)), mag, *rgb))
    figures = [(i, n, "", False, seg) for i, n, _, seg in real_figures()]
    figures += [(i, n, nick, True, seg) for i, n, nick, _, seg in jokes]
    with open(DATA / "DT_SkyFigures.csv", "w", newline="") as f:
        f.write("Name,DisplayName,Nickname,bJoke,Segments\n")
        for ident, name, nick, joke, segments in figures:
            points = ",".join(vtext(skylib.vec(ra, dec)) for ra, dec in segments)
            f.write('%s,"%s","%s",%s,"(%s)"\n' % (ident, name, nick, "True" if joke else "False", points))
    print(f"{len(stars)} stars, {len(figures)} figures")


def build_milkyway(s):
    rgb = read_exr(SOURCES / "milkyway_2020_8k.exr")
    lum = rgb @ np.array([0.2126, 0.7152, 0.0722], np.float32)
    # Scale by the map's own bright end so the numbers in the settings mean the same for any source.
    top = float(np.percentile(lum[::4, ::4], 99.7))
    floor = float(np.percentile(lum[::4, ::4], 45))  # hide the grain of the faintest stars
    lum_n = np.clip((lum - floor) / max(top - floor, 1e-6), 0, None)
    shaped = lum_n ** s["MilkyWayContrast"]
    tint = rgb / np.maximum(lum[..., None], 1e-6)
    tint = np.clip(1 + (tint - 1) * 1.5, 0, 3)  # a little more colour: warm core, blue arms
    shaped = shaped / (1 + shaped / 1.6)  # a soft shoulder keeps detail in the bright core
    out = (tint * shaped[..., None]).astype(np.float32)
    BUILT.mkdir(parents=True, exist_ok=True)
    write_exr(BUILT / "T_MilkyWay.exr", out)
    half = out.reshape(out.shape[0] // 2, 2, out.shape[1] // 2, 2, 3).mean(axis=(1, 3))
    np.save(BUILT / "milkyway_preview.npy", half.astype(np.float16))


def build_moon():
    color = read_image(SOURCES / "lroc_color_16bit_srgb_4k.tif", "rgb24", np.uint8, 3)
    Image.fromarray(color).resize((2048, 1024), Image.LANCZOS).save(ART / "T_Moon_Color.png")
    height = read_image(SOURCES / "ldem_4_uint.tif", "gray16le", np.uint16, 1).astype(np.float32) * 0.5  # metres
    lat = np.radians(90 - (np.arange(height.shape[0]) + 0.5) * 180 / height.shape[0])
    metres = 2 * math.pi * 1737400 / height.shape[1]
    dx = (np.roll(height, -1, 1) - np.roll(height, 1, 1)) / (2 * metres * np.maximum(np.cos(lat), 0.05)[:, None])
    dy = np.gradient(height, axis=0) / metres  # downwards in the picture
    n = np.stack([-dx * 2.5, dy * 2.5, np.ones_like(dx)], axis=-1)  # x east, y north, z out
    n /= np.linalg.norm(n, axis=-1, keepdims=True)
    Image.fromarray(((n * 0.5 + 0.5) * 255).round().astype(np.uint8)).save(ART / "T_Moon_Normal.png")


def tile_noise(size, seed, falloff):
    """Fractal noise that tiles, made in the frequency domain."""
    rng = np.random.default_rng(seed)
    fx = np.fft.fftfreq(size) * size
    f = np.hypot(fx[None, :], fx[:, None])
    f[0, 0] = np.inf
    field = np.fft.ifft2(np.fft.fft2(rng.standard_normal((size, size))) * f ** -falloff).real
    field = (field - field.mean()) / field.std()
    return np.clip(0.5 + field * 0.2, 0, 1)


def build_clouds():
    both = np.stack([tile_noise(1024, 7, 1.75), tile_noise(1024, 11, 1.45), tile_noise(1024, 13, 1.1)], axis=-1)
    Image.fromarray((both * 255).round().astype(np.uint8)).save(ART / "T_Clouds.png")


if __name__ == "__main__":
    for folder in (DATA, ART, BUILT):
        folder.mkdir(parents=True, exist_ok=True)
    s = skylib.settings()
    build_tables(s)
    licence = SOURCES / "d3-celestial-LICENSE.txt"  # its licence travels with the game
    if licence.exists():
        shutil.copy(licence, ART / "d3-celestial-License.txt")
    build_clouds()
    build_moon()
    build_milkyway(s)
    print("done:", DATA, ART, BUILT)
