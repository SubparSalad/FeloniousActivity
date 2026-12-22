#!/usr/bin/env python3
"""Work out how bright the one-room demo gets, hour by hour, without Unreal.

It reads the room from docs/level/studio-layout.csv and the lights' settings from
docs/level/room-lighting.csv, follows the light around the room (Tools/preview-lighting.cpp
does that part), and:

- fills the tables marked "made by the script" in docs/level/room-lighting.md;
- checks that the plant keeps its color under the lamp, that a lamp hung too low turns it
  white, that the closet is the brightest thing at night and that the room can be walked;
- with --pictures, draws the room at four times of day into docs/level/room-lighting-*.png.

Change a number in room-lighting.csv, run it again from the repository root and look:

    python3 Tools/preview-lighting.py --pictures

It needs Python and a C++ compiler, nothing else (on CachyOS: sudo pacman -S --needed
base-devel). The tables take a few seconds, the pictures a minute or two.

What it is not: Unreal. Surfaces are matt, models are boxes, the sky is a simple guess, and
there is no bloom. Trust it for "which is brighter, and by how much", not for the exact look.
"""

from __future__ import annotations

import argparse
import csv
import importlib.util
import math
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
LEVEL = ROOT / "docs" / "level"
SETTINGS = LEVEL / "room-lighting.csv"
DOC = LEVEL / "room-lighting.md"
TRACER = ROOT / "Tools" / "preview-lighting.cpp"

SUNRISE, SUNSET = 6.0, 20.0     # SunriseHour and SunsetHour, which build week 4 adds to DT_GameRules
SOIL_TOP = 19.0                 # SM_Pot_Fabric11L
LAMP_FACE = 7.0                 # Closet_GrowLight hangs this far below GrowLamp's pivot
PLANTS = {"Seedling": (7, 4), "Vegetative": (33, 17), "Flowering": (51, 18), "Ripe": (60, 18)}  # height, half width

# Gray-box paints, as the red, green and blue typed into a material (0 to 1).
WALL = (0.50, 0.46, 0.40)
CEILING = (0.60, 0.58, 0.54)
FLOOR = (0.22, 0.15, 0.10)
FURNITURE = (0.35, 0.33, 0.30)
LEAF = (0.055, 0.15, 0.03)       # HealthyColor in MI_PlantLeaf, build week 7
STEM = (0.075, 0.14, 0.04)       # Graybox_Stem
SOIL = (0.17, 0.11, 0.07)       # Graybox_Soil, dry
PAINTS = [                      # first match wins: part of the name, color
    ("Ceiling", CEILING), ("Hall_Ceiling", CEILING), ("Floor", FLOOR), ("Hall_Floor", FLOOR),
    ("Wall_", WALL), ("Closet_Wall", WALL), ("Closet_Header", WALL), ("Hall_Wall", WALL), ("Closet_Door", (0.6, 0.59, 0.55)),
    ("Door", (0.6, 0.59, 0.55)), ("Mattress", (0.6, 0.59, 0.55)), ("Fridge", (0.6, 0.6, 0.58)),
    ("Note", (0.8, 0.78, 0.68)), ("WallClock", (0.75, 0.74, 0.70)), ("Phone", (0.04, 0.04, 0.05)),
    ("Pot", (0.17, 0.17, 0.18)), ("SoilBag", (0.2, 0.3, 0.2)), ("Cash", (0.4, 0.5, 0.35)), ("Cord", (0.05, 0.05, 0.05)),
    ("LampHanger", (0.05, 0.05, 0.05)), ("GrowLamp", (0.36, 0.37, 0.39)), ("WateringCan", (0.2, 0.35, 0.3)),
    ("StarterKit", (0.5, 0.38, 0.24)), ("Street", (0.12, 0.12, 0.12)), ("Building", (0.25, 0.2, 0.18)),
]
SKIP = {"Plant", "Pot", "Puddle", "WaterStream", "TrimPile", "WallClock_HourHand", "WallClock_MinuteHand", "Bud",
        "Radio", "CerealBox", "Floorboard", "Bulb"}

HOURS = [7, 9, 12, 15, 18, 19, 19.75, 21]
PICTURES = [("morning", 7), ("midday", 13), ("evening", 18.5), ("night", 21)]


def layout():
    """The floor plan's own script knows how to read the table and every model's size."""
    spec = importlib.util.spec_from_file_location("studio_plan", ROOT / "Tools" / "make-studio-plan.py")
    module = importlib.util.module_from_spec(spec)
    sys.modules["studio_plan"] = module
    argv, sys.argv = sys.argv, [sys.argv[0]]
    spec.loader.exec_module(module)
    sys.argv = argv
    return module.read_items()


def settings() -> dict[str, float]:
    with SETTINGS.open(newline="", encoding="utf-8") as f:
        return {row["Name"]: float(row["Value"]) for row in csv.DictReader(f)}


# ---------------------------------------------------------------------------
# Color and brightness
# ---------------------------------------------------------------------------

def luminance(c):
    return 0.2126 * c[0] + 0.7152 * c[1] + 0.0722 * c[2]


def kelvin(t: float):
    """The color of a light at this temperature, with its brightness left alone.

    Kim's fit of the black-body curve, then CIE xyY to linear sRGB.
    """
    if t < 4000:
        x = -0.2661239e9 / t**3 - 0.2343589e6 / t**2 + 0.8776956e3 / t + 0.179910
    else:
        x = -3.0258469e9 / t**3 + 2.1070379e6 / t**2 + 0.2226347e3 / t + 0.240390
    if t < 2222:
        y = -1.1063814 * x**3 - 1.34811020 * x**2 + 2.18555832 * x - 0.20219683
    elif t < 4000:
        y = -0.9549476 * x**3 - 1.37418593 * x**2 + 2.09137015 * x - 0.16748867
    else:
        y = 3.0817580 * x**3 - 5.87338670 * x**2 + 3.75112997 * x - 0.37001483
    X, Z = x / y, (1 - x - y) / y
    rgb = (3.2406 * X - 1.5372 - 0.4986 * Z, -0.9689 * X + 1.8758 + 0.0415 * Z, 0.0557 * X - 0.2040 + 1.0570 * Z)
    return tuple(max(0.0, c) for c in rgb)


def tone(value: float) -> float:
    """Unreal's default film curve, on one color channel: scene brightness in, 0 to 1 out."""
    slope, toe, shoulder, white_clip = 0.88, 0.55, 0.26, 0.04
    if value <= 1e-6:
        return 0.0
    toe_scale, shoulder_scale = 1 - toe, 1 + white_clip - shoulder
    bt = 0.18 / toe_scale - 1
    toe_match = math.log10(0.18) - 0.5 * math.log((1 + bt) / (1 - bt)) * (toe_scale / slope)
    straight = (1 - toe) / slope - toe_match
    shoulder_match = shoulder / slope - straight
    x = math.log10(value)
    line = slope * (x + straight)
    low = 2 * toe_scale / (1 + math.exp((-2 * slope / toe_scale) * (x - toe_match))) if x < toe_match else line
    high = (1 + white_clip) - 2 * shoulder_scale / (1 + math.exp((2 * slope / shoulder_scale) * (x - shoulder_match))) if x > shoulder_match else line
    t = min(1.0, max(0.0, (x - toe_match) / (shoulder_match - toe_match)))
    if shoulder_match < toe_match:
        t = 1 - t
    t = t * t * (3 - 2 * t)
    return min(1.0, max(0.0, low + (high - low) * t))


def srgb(v: float) -> float:
    return 12.92 * v if v <= 0.0031308 else 1.055 * v ** (1 / 2.4) - 0.055


# Unreal bends its film curve in a wider set of colors (ACES AP1), and takes a little color out on
# each side of it. That is what makes bright things go pale. It also nudges blues and strong reds,
# which this leaves out.
TO_WIDE = ((0.6131, 0.3395, 0.0474), (0.0702, 0.9164, 0.0134), (0.0206, 0.1096, 0.8698))
FROM_WIDE = ((1.7049, -0.6217, -0.0832), (-0.1302, 1.1408, -0.0106), (-0.0240, -0.1290, 1.1530))
WIDE_BRIGHTNESS = (0.2722, 0.6741, 0.0537)
CURVE = [tone(2 ** (i / 64 - 14)) for i in range(64 * 26)]


def quick_tone(v):
    return 0.0 if v <= 0 else CURVE[min(len(CURVE) - 1, max(0, round((math.log2(v) + 14) * 64)))]


def paler(c, keep):
    gray = sum(w * v for w, v in zip(WIDE_BRIGHTNESS, c))
    return [gray + (v - gray) * keep for v in c]


def on_screen(rgb, ev):
    """What a color of light ends up as on the screen, each channel 0 to 255."""
    wide = [max(0.0, sum(m * c for m, c in zip(row, rgb)) / 2**ev) for row in TO_WIDE]
    curved = paler([quick_tone(v) for v in paler(wide, 0.96)], 0.93)
    return tuple(round(255 * srgb(min(1.0, max(0.0, sum(m * c for m, c in zip(row, curved)))))) for row in FROM_WIDE)


# ---------------------------------------------------------------------------
# The scene
# ---------------------------------------------------------------------------

def sun_at(hour, s):
    """BP_DayNight's sun: pitch, yaw and Kelvin at an hour, or None at night."""
    p = (hour - SUNRISE) / (SUNSET - SUNRISE)
    if not 0 <= p <= 1:
        return None
    height = math.sin(math.pi * p)
    yaw = -90 - s["Sun_Sweep"] + 2 * s["Sun_Sweep"] * p
    return -s["Sun_NoonHeight"] * height, yaw, s["Sun_LowKelvin"] + (s["Sun_HighKelvin"] - s["Sun_LowKelvin"]) * height


def through_air(pitch):
    """How much of the sun gets through the air, by color: a low sun is dimmer and redder."""
    up = max(-pitch, 0.0)
    mass = 1 / (math.sin(math.radians(up)) + 0.50572 * (up + 6.07995) ** -1.6364)
    return tuple(math.exp(-depth * mass) for depth in (0.067, 0.160, 0.272))


def lamp_z(above_soil):
    return SOIL_TOP + above_soil


def write_scene(items, s, hour, lamp=80.0, stage="Seedling", closet_open=True, bulb=True, plant=True):
    out = []

    def box(center, half, yaw, color, glow=(0, 0, 0), blocks=1):
        out.append("box " + " ".join(f"{v:.5g}" for v in (*center, *half, yaw, *color, *glow)) + f" {blocks}")

    for i in items:
        if not i.solid or i.kind == "BlockingVolume" or i.name in SKIP or i.version != "1" or i.name.startswith("Casing_"):
            continue
        x0, x1, y0, y1, z0, z1 = i.local_box()
        yaw, (px, py, pz) = i.yaw, i.pos
        if i.name == "Closet_Door" and not closet_open:
            yaw = -90
        if i.name in ("GrowLamp", "LampHanger"):
            if i.name == "GrowLamp":
                pz = lamp_z(lamp)
            else:
                z0 = -(260 - lamp_z(lamp))
        a = math.radians(yaw)
        mx, my = (x0 + x1) / 2, (y0 + y1) / 2
        center = (px + mx * math.cos(a) - my * math.sin(a), py + mx * math.sin(a) + my * math.cos(a), pz + (z0 + z1) / 2)
        color = next((c for key, c in PAINTS if key in i.name), FURNITURE)
        box(center, ((x1 - x0) / 2, (y1 - y0) / 2, max((z1 - z0) / 2, 0.05)), yaw, color)

    # The pot (four sides, so the soil sits inside), the soil and the plant.
    px, py = 265.0, 175.0
    for dx, dy, hx, hy in ((13, 0, 1, 14), (-13, 0, 1, 14), (0, 13, 12, 1), (0, -13, 12, 1)):
        box((px + dx, py + dy, 11), (hx, hy, 11), 0, (0.17, 0.17, 0.18))
    box((px, py, 9.5), (12, 12, 9.5), 0, SOIL)
    if plant:
        tall, wide = PLANTS[stage]
        box((px, py, SOIL_TOP + tall / 2), (0.5, 0.5, tall / 2), 0, STEM)
        layers = 1 if tall < 10 else 5
        for n in range(layers):
            z = SOIL_TOP + tall * (n + 1) / layers - 0.2
            reach = wide * (1 - 0.5 * n / max(1, layers - 1)) if layers > 1 else wide
            box((px, py, z), (reach, reach * 0.22, 0.2), 37 * n, LEAF)
            box((px, py, z - 0.5), (reach, reach * 0.22, 0.2), 37 * n + 90, LEAF)

    def lights(kind, at, lumens, k, per_candela, tail):
        c = kelvin(k)
        out.append(f"{kind} " + " ".join(f"{v:.6g}" for v in (*at, *(lumens / per_candela * v for v in c), *tail)))

    down = (0, 0, -1)

    if bulb:
        lights("bulb", (0, 0, 239), s["Bulb_Lumens"], s["Bulb_Kelvin"], 4 * math.pi, (s["Bulb_SourceRadius"], s["Bulb_Reach"]))
        c = kelvin(s["Bulb_Kelvin"])
        box((0, 0, 246), (2.4, 2.4, 2.4), 45, (0, 0, 0), tuple(60 * v for v in c), 0)
    lights("panel", (px, py, lamp_z(lamp) - LAMP_FACE, *down), s["Lamp_Lumens"], s["Lamp_Kelvin"], math.pi,
           (29, 19, s["Lamp_Reach"], s["Lamp_BarnAngle"], s["Lamp_BarnLength"]))
    c = kelvin(s["Lamp_Kelvin"])
    box((px, py, lamp_z(lamp) - 6.62), (9.5, 14.5, 0.05), 0, (0, 0, 0), tuple(20 * v for v in c), 0)
    for i in items:
        if i.name.startswith("Hall_Tube_") and i.kind == "RectLight" and i.version == "1":
            lights("panel", (*i.pos, *down), s["Tube_Lumens"], s["Tube_Kelvin"], math.pi, (120, 8, s["Tube_Reach"], 88, 0))

    sun = sun_at(hour, s)
    if sun:
        pitch, yaw, k = sun
        a, e = math.radians(yaw), math.radians(-pitch)
        air = through_air(pitch)
        lux = tuple(s["Sun_Lux"] * c * t for c, t in zip(kelvin(k), air))
        out.append("sun " + " ".join(f"{v:.6g}" for v in (-math.cos(e) * math.cos(a), -math.cos(e) * math.sin(a), math.sin(e), *lux)))
        height = math.sin(math.pi * (hour - SUNRISE) / (SUNSET - SUNRISE))
        lights("panel", (-100, 246, 150, 0, -1, 0), s["Window_Lumens"] * height, k + s["Window_KelvinAdded"], math.pi,
               (110, 110, s["Window_Reach"], 88, 0))
        # A guess at a clear sky: about a tenth of the sun's light, bluer overhead, warmer low down.
        day = min(1.0, 0.12 + math.sin(e) * 1.4)
        tint = kelvin(k)
        high = tuple(s["Sun_Lux"] * 0.030 * day * c for c in (0.45, 0.85, 1.75))
        low = tuple(s["Sun_Lux"] * 0.045 * day * c * t for c, t in zip((0.85, 1.0, 1.2), tint))
    else:
        high, low = (0.004, 0.006, 0.014), (0.02, 0.018, 0.02)
    out.append("sky " + " ".join(f"{v:.6g}" for v in (*low, *high)))
    return out


class Tracer:
    def __init__(self):
        compiler = os.environ.get("CXX") or next((c for c in ("c++", "g++", "clang++") if shutil.which(c)), None)
        if not compiler:
            sys.exit("No C++ compiler found. On CachyOS: sudo pacman -S --needed base-devel")
        self.folder = tempfile.TemporaryDirectory()
        self.program = Path(self.folder.name) / "tracer"
        subprocess.run([compiler, "-std=c++20", "-O3", "-march=native", "-ffast-math", "-pthread", str(TRACER), "-o", str(self.program)], check=True)

    def run(self, lines):
        done = subprocess.run([str(self.program)], input="\n".join(lines).encode(), stdout=subprocess.PIPE, check=True)
        values = struct.unpack(f"{len(done.stdout) // 4}f", done.stdout)
        return [values[i:i + 3] for i in range(0, len(values), 3)]

    def measure(self, scene, points, samples=6000):
        extra = [f"samples {samples}"] + ["meter " + " ".join(map(str, (*at, *normal))) for at, normal in points]
        return self.run(scene + extra)

    def picture(self, scene, eye, yaw, pitch, width, height, samples, fov=90, kind="camera"):
        return self.run(scene + [f"samples {samples}", f"{kind} {eye[0]} {eye[1]} {eye[2]} {yaw} {pitch} {fov} {width} {height}"])


def without_specks(pixels, width, height):
    """Swap a pixel far brighter than all its neighbors but one for the middle one of them."""
    out = list(pixels)
    for y in range(1, height - 1):
        for x in range(1, width - 1):
            i = y * width + x
            around = sorted((pixels[i + dy * width + dx] for dy in (-1, 0, 1) for dx in (-1, 0, 1) if dx or dy), key=luminance)
            if luminance(pixels[i]) > 1.15 * luminance(around[-2]):
                out[i] = around[4]
    return out


def save_png(path, pixels, width, height, ev):
    """Tone each pixel as Unreal would and write a PNG, with nothing but Python's own library."""
    raw = bytearray()
    for row in range(height):
        raw.append(0)
        for pixel in pixels[row * width:(row + 1) * width]:
            raw += bytes(on_screen(pixel, ev))

    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))

    path.write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0))
                     + chunk(b"IDAT", zlib.compress(bytes(raw), 9)) + chunk(b"IEND", b""))


# ---------------------------------------------------------------------------
# The tables, the checks and the pictures
# ---------------------------------------------------------------------------

UP, DOWN, EAST, WEST = (0, 0, 1), (0, 0, -1), (1, 0, 0), (-1, 0, 0)
SPOTS = [   # name, where, which way the surface faces, its color
    ("Mattress", (-230, 150, 25.1), UP, (0.60, 0.59, 0.55)),
    ("Middle of the floor", (0, -100, 0.1), UP, FLOOR),
    ("Darkest corner", (180, -230, 0.1), UP, FLOOR),
    ("Wall by the clock", (219.9, 130, 150), WEST, WALL),
    ("West wall", (-299.9, 0, 150), EAST, WALL),
    ("Closet wall behind the pot", (299.9, 175, 60), WEST, WALL),
    ("Closet wall above the lamp", (299.9, 175, 130), WEST, WALL),
]
# From the lamp's pivot to the top of the plant, as the game measures it. The light is LAMP_FACE lower.
GAPS = [(73, "Where the lamp starts, over a seedling"), (60, ""), (40, "The best distance"), (25, "The closest that's safe"), (18, "Too close: the leaves burn")]


def shown(light, color, ev):
    """The color on the screen of a matt surface under this much light."""
    return on_screen([e * c / math.pi for e, c in zip(light, color)], ev)


def brightness(rgb):
    return round(luminance(rgb))


def clock(hour):
    minutes = round(hour * 60)
    return f"{(minutes // 60 - 1) % 12 + 1}:{minutes % 60:02d} {'a.m.' if minutes < 720 else 'p.m.'}"


def table(head, rows):
    return "\n".join(["| " + " | ".join(head) + " |", "| " + " | ".join("---" for _ in head) + " |"]
                     + ["| " + " | ".join(map(str, row)) + " |" for row in rows])


def fill(name, text):
    """Put a table between its BEGIN GENERATED and END GENERATED marks in the guide."""
    page = DOC.read_text(encoding="utf-8")
    begin, end = f"<!-- BEGIN GENERATED: {name} -->", f"<!-- END GENERATED: {name} -->"
    if begin not in page or end not in page:
        sys.exit(f"{DOC.relative_to(ROOT)} has no place for the table '{name}'")
    before, rest = page.split(begin, 1)
    DOC.write_text(before + begin + "\n" + text + "\n" + end + rest.split(end, 1)[1], encoding="utf-8")


def leaf_picture(colors):
    """Five squares: the leaf under the lamp, from far to near."""
    out = ['<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 600 132" font-family="sans-serif" font-size="14">',
           "<title>The leaf's color on the screen as the lamp comes closer</title>", '<rect width="600" height="132" fill="#1c1c1f"/>']
    for n, ((gap, _), rgb) in enumerate(zip(GAPS, colors)):
        out.append(f'<rect x="{10 + n * 118}" y="10" width="108" height="86" fill="#{rgb[0]:02x}{rgb[1]:02x}{rgb[2]:02x}"/>')
        out.append(f'<text x="{64 + n * 118}" y="118" fill="#f2f2f2" text-anchor="middle">{gap} cm</text>')
    (LEVEL / "room-lighting-leaf.svg").write_text("\n".join(out + ["</svg>"]) + "\n", encoding="utf-8")


def main() -> int:
    parser = argparse.ArgumentParser(description="Work out how bright the one-room demo gets, hour by hour.")
    parser.add_argument("--pictures", action="store_true", help="also draw the room at four times of day, which takes a minute or two")
    options = parser.parse_args()
    items, s, tracer = layout(), settings(), Tracer()
    ev = s["Exposure_EV100"]
    problems = []

    def check(good, what):
        print(("  ok  " if good else "  NO  ") + what)
        if not good:
            problems.append(what)

    # What BP_DayNight should send to the sun and the window's light.
    rows = []
    for hour in HOURS:
        sun = sun_at(hour, s)
        if sun:
            height = sun[0] / -s["Sun_NoonHeight"]
            rows.append((clock(hour), round(sun[0]), round(sun[1]), round(sun[2], -1), round(s["Window_Lumens"] * height), round(sun[2] + s["Window_KelvinAdded"], -1)))
        else:
            rows.append((clock(hour), 30, -90, "any", 0, "any"))
    fill("sun", table(("Time", "Sun pitch", "Sun yaw", "Sun temperature", "Window light, lumens", "Window light, temperature"),
                      [[f"{v:.0f}" if isinstance(v, float) else v for v in row] for row in rows]))

    # How bright each part of the room gets.
    rows, by_hour = [], {}
    for hour in HOURS:
        light = tracer.measure(write_scene(items, s, hour), [(at, facing) for _, at, facing, _ in SPOTS])
        by_hour[hour] = [brightness(shown(e, color, ev)) for e, (_, _, _, color) in zip(light, SPOTS)]
        rows.append((clock(hour), *by_hour[hour]))
    fill("room", table(("Time", *(name for name, *_ in SPOTS)), rows))

    # The leaf, closer and closer to the lamp.
    light = tracer.measure(write_scene(items, s, 21, plant=False), [((265, 175, lamp_z(80) - gap), UP) for gap, _ in GAPS])
    leaf = [shown(e, LEAF, ev) for e in light]
    fill("leaf", table(("Lamp to top of plant", "What it is", "Light, lux", "Red, green, blue on screen"),
                       [(f"{gap} cm", what, round(luminance(e)), ", ".join(map(str, rgb))) for (gap, what), e, rgb in zip(GAPS, light, leaf)]))
    leaf_picture(leaf)

    night, closet = by_hour[21], [name for name, *_ in SPOTS].index("Closet wall behind the pot")
    best, burning = leaf[2], leaf[4]
    print("Checks:")
    check(best[1] > 1.08 * best[0] and best[1] > 1.6 * best[2] and best[1] < 240, f"a leaf 40 cm from the lamp is still clearly green {best}")
    check(min(burning) > 0.7 * max(burning), f"a leaf 18 cm from the lamp is washed out {burning}")
    check(leaf[0][1] > 100, f"a seedling can be read under the lamp's starting height {leaf[0]}")
    check(night[closet] == max(night), f"at night the wall behind the pot is the brightest spot measured ({night[closet]} of 255)")
    check(night[2] >= 35, f"at night the darkest corner can still be seen ({night[2]} of 255)")
    check(by_hour[12][3] > 1.4 * night[3], f"noon looks like day by the clock ({by_hour[12][3]} against {night[3]} at night)")
    with (LEVEL / "studio-layout.csv").open(newline="", encoding="utf-8") as f:
        notes = {row["Name"]: row["Note"] for row in csv.DictReader(f)}
    for name, key in (("Bulb_Light", "Bulb"), ("Closet_GrowLight", "Lamp"), ("Hall_Tube_A", "Tube")):
        words = re.findall(r"\d+", notes[name])
        check(all(f"{s[f'{key}_{what}']:.0f}" in words for what in ("Lumens", "Kelvin")), f"the layout's row {name} has the same numbers")

    noon = s["Window_Lumens"] * math.sin(math.pi * (12 - SUNRISE) / (SUNSET - SUNRISE))
    check(f"{round(noon, -1):.0f}" in re.findall(r"\d+", notes["Window_Light"]), "the layout's row Window_Light has noon's number")
    check(f"both {ev:.0f}" in notes["Exposure"], "the layout's row Exposure has the same number")

    if options.pictures:
        for name, hour in PICTURES:
            print(f"Drawing {name}...", flush=True)
            pixels = tracer.picture(write_scene(items, s, hour), (-120, 130, 165), 5, -8, 640, 360, 48)
            save_png(LEVEL / f"room-lighting-{name}.png", without_specks(pixels, 640, 360), 640, 360, ev)
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
