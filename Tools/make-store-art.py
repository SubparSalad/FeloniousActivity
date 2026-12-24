#!/usr/bin/env python3
"""Draw the logo ideas and the Steam capsules that go with them, from code, for free.

There were four ideas, and each one is a logo and one scene. The blinds is the logo, picked on
23 December 2026. The other three weren't chosen. They're kept, and can still be drawn:

    blinds      them, looking in: two fingers in your blinds, and the lights outside
    peephole    not chosen. You, looking out: a deputy in the hallway, through the door's peephole
    chain       not chosen. The door between you: open as far as its chain, somebody in the gap
    case-file   not chosen. What they have on you: the folder on a detective's desk

For each one this script draws the logo, an app icon and Steam's four store capsules at the
sizes Steam asks for, as vector files. For the blinds it also draws the library capsule, the
library hero and the store page's background. The blinds goes in docs/marketing/store-art/blinds/,
and the others in docs/marketing/store-art/not-chosen/. Every letter is a shape, so nobody needs
the fonts to open them. Run it from the repository root:

    python3 Tools/make-store-art.py             draw all the vector files
    python3 Tools/make-store-art.py blinds      draw one idea
    python3 Tools/make-store-art.py --png       also make the PNGs, and the pictures to compare

The PNGs go to Saved/StoreArt/, which Git ignores. The pictures to compare go beside the vector
files. Making either needs Chromium or Chrome (sudo pacman -S chromium), and it also measures
whether the name can still be read at the smallest size Steam shows, 120 x 45.

Drawing needs fontTools (sudo pacman -S python-fonttools). What each idea is for, and how to
choose: docs/marketing/logo-and-capsules.md.
"""

from __future__ import annotations

import base64
import json
import math
import os
import random
import re
import shutil
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
FONTS = ROOT / "SourceArt" / "Marketing" / "Fonts"
UI_FONTS = ROOT / "SourceArt" / "UI" / "Fonts"
OUT = ROOT / "docs" / "marketing" / "store-art"
PNGS = ROOT / "Saved" / "StoreArt"

CHOSEN = "blinds"       # picked 23 December 2026
NOT_CHOSEN = "not-chosen"

# What Steam asks for, in pixels (partner.steamgames.com/doc/store/assets, read 22 December 2026).
CAPSULES = {"main": (1232, 706), "header": (920, 430), "small": (462, 174), "vertical": (748, 896)}
# The library's pictures and the one behind the store page, drawn for the chosen logo only.
LIBRARY = {"library-capsule": (600, 900), "library-hero": (3840, 1240), "page-background": (1438, 810)}
SAFE = (860, 380)       # the middle of the library hero, which Steam never crops
ICON = 512              # the shortcut icon; Steam also wants it at 184 x 184 as the app icon
LOGO_WIDE = 1280        # the library logo's width
SMALLEST = (120, 45)    # the small capsule, as small as Steam ever shows it
READABLE = 4.5          # the contrast the name needs there: WCAG 2.2 AA, as in Tools/make-style-sheet.py

# From docs/look/visual-style.csv.
NIGHT, PAPER, AMBER, INK, PANEL = "#0d0e10", "#f3f1ec", "#f2b134", "#26221c", "#101215"
# Only for the store art: police lights have to be stronger than the game's own red and blue.
RED, BLUE = "#e5392c", "#2f7bff"


# ---------------------------------------------------------------------------
# Letters
# ---------------------------------------------------------------------------

class Face:
    """A font, and its letters as shapes."""

    def __init__(self, file: str, **axes):
        try:
            from fontTools.pens.boundsPen import BoundsPen
            from fontTools.pens.svgPathPen import SVGPathPen
            from fontTools.pens.transformPen import TransformPen
            from fontTools.ttLib import TTFont
            from fontTools.varLib.instancer import instantiateVariableFont
        except ImportError:
            sys.exit("Drawing needs fontTools. Install it with: sudo pacman -S python-fonttools")
        self.pens = BoundsPen, SVGPathPen, TransformPen
        path = FONTS / file
        if path.stat().st_size < 1000:
            sys.exit(f"{file} is only a pointer to the real file. Fetch it with: git lfs pull")
        font = TTFont(path)
        if axes:
            font = instantiateVariableFont(font, axes)
        self.glyphs, self.names, self.advance = font.getGlyphSet(), font.getBestCmap(), font["hmtx"]
        self.tall = self.bounds("I")[3]

    def bounds(self, letter):
        pen = self.pens[0](self.glyphs)
        self.glyphs[self.names[ord(letter)]].draw(pen)
        return pen.bounds

    def line(self, words, x, y, width, tighten=None, track=0.0):
        """Letters whose ink is exactly this wide, with the tops of the capitals at y.

        tighten moves a letter closer to the one before it, in thousandths of a capital's height."""
        tighten = tighten or {}
        at, places = 0.0, []
        for n, letter in enumerate(words):
            at += (tighten.get(words[max(0, n - 1):n + 1], 0) / 1000 + (track if n else 0)) * self.tall
            places.append(at)
            at += self.advance[self.names[ord(letter)]][0]
        left = places[0] + self.bounds(words[0])[0]
        right = places[-1] + self.bounds(words[-1])[2]
        s = width / (right - left)
        out = []
        for letter, place in zip(words, places):
            box = self.bounds(letter)
            dx, dy = x + (place - left) * s, y + self.tall * s
            pen = self.pens[1](self.glyphs, ntos=lambda v: f"{v:.1f}".rstrip("0").rstrip("."))
            self.glyphs[self.names[ord(letter)]].draw(self.pens[2](pen, (s, 0, 0, -s, dx, dy)))
            out.append(Letter(letter, pen.getCommands(), dx + box[0] * s, dy - box[3] * s, dx + box[2] * s, dy - box[1] * s))
        return out, self.tall * s


class Letter:
    def __init__(self, name, d, left, top, right, bottom):
        self.name, self.d, self.left, self.top, self.right, self.bottom = name, d, left, top, right, bottom


_faces: dict[tuple, Face] = {}


def face(file, **axes) -> Face:
    key = (file, *sorted(axes.items()))
    if key not in _faces:
        _faces[key] = Face(file, **axes)
    return _faces[key]


# ---------------------------------------------------------------------------
# A drawing
# ---------------------------------------------------------------------------

def n(value) -> str:
    return f"{value:.1f}".rstrip("0").rstrip(".") if isinstance(value, float) else str(value)


def poly(points) -> str:
    return "M" + "L".join(f"{n(float(x))} {n(float(y))}" for x, y in points) + "Z"


def curve(points, closed=True) -> str:
    """A smooth line through the points."""
    p = list(points)
    count = len(p)
    at = (lambda i: p[i % count]) if closed else (lambda i: p[max(0, min(count - 1, i))])
    d = [f"M{n(float(p[0][0]))} {n(float(p[0][1]))}"]
    for i in range(count if closed else count - 1):
        a, b, c, e = at(i - 1), at(i), at(i + 1), at(i + 2)
        d.append("C" + " ".join(n(float(v)) for v in (b[0] + (c[0] - a[0]) / 6, b[1] + (c[1] - a[1]) / 6,
                                                     c[0] - (e[0] - b[0]) / 6, c[1] - (e[1] - b[1]) / 6, c[0], c[1])))
    return "".join(d) + ("Z" if closed else "")


def circle(x, y, r, back=False) -> str:
    """A circle as a path. Both halves are measured from the rounded radius: if they disagree by even a
    tenth of a pixel, the two arcs bulge and the circle ends up several pixels off."""
    r = round(r, 1)
    way = 1 if back else 0
    return f"M{n(x - r)} {n(y)}a{n(r)} {n(r)} 0 1 {way} {n(2 * r)} 0a{n(r)} {n(r)} 0 1 {way} {n(-2 * r)} 0Z"


def mix(a: str, b: str, t: float) -> str:
    pair = [(int(a[i:i + 2], 16), int(b[i:i + 2], 16)) for i in (1, 3, 5)]
    return "#" + "".join(f"{round(u + (v - u) * t):02x}" for u, v in pair)


class Drawing:
    def __init__(self, w, h, title):
        self.w, self.h, self.title = w, h, title
        self.defs, self.parts, self.count = [], [], 0
        self.unit = min(w, h) / 430      # line widths and blurs grow with the picture
        self.name_at = None              # where the small capsule put the name, for measuring it
        self.seen_at = None              # the box around the eye and the fingers, for keeping them in view

    def name(self) -> str:
        self.count += 1
        return f"i{self.count}"

    def add(self, svg):
        self.parts.append(svg)

    # Fills.
    def down(self, stops, y0=0.0, y1=None, x0=0.0, x1=0.0) -> str:
        """A fill that changes along a line, from the top down unless told otherwise."""
        name = self.name()
        y1 = self.h if y1 is None else y1
        self.defs.append(f'<linearGradient id="{name}" gradientUnits="userSpaceOnUse" x1="{n(x0)}" y1="{n(y0)}" x2="{n(x1)}" y2="{n(y1)}">{self.stops(stops)}</linearGradient>')
        return f"url(#{name})"

    def across(self, stops, x0=0.0, x1=None) -> str:
        return self.down(stops, 0.0, 0.0, x0, self.w if x1 is None else x1)

    def glow(self, stops, x, y, r, flat=1.0) -> str:
        """A fill that changes from a point outwards."""
        name = self.name()
        squash = f' gradientTransform="translate({n(x)} {n(y)}) scale(1 {flat}) translate({n(-x)} {n(-y)})"' if flat != 1 else ""
        self.defs.append(f'<radialGradient id="{name}" gradientUnits="userSpaceOnUse" cx="{n(x)}" cy="{n(y)}" r="{n(r)}"{squash}>{self.stops(stops)}</radialGradient>')
        return f"url(#{name})"

    @staticmethod
    def stops(stops) -> str:
        out = []
        for at, color, *solid in stops:
            see = f' stop-opacity="{solid[0]}"' if solid else ""
            out.append(f'<stop offset="{at}" stop-color="{color}"{see}/>')
        return "".join(out)

    # Shapes.
    def path(self, d, fill="none", stroke=None, thick=1.0, extra=""):
        line = f' stroke="{stroke}" stroke-width="{n(float(thick))}" stroke-linecap="round" stroke-linejoin="round"' if stroke else ""
        self.add(f'<path d="{d}" fill="{fill}"{line}{" " + extra if extra else ""}/>')

    def box(self, x, y, w, h, fill, corners=0.0, extra=""):
        self.add(f'<rect x="{n(float(x))}" y="{n(float(y))}" width="{n(float(w))}" height="{n(float(h))}" rx="{n(float(corners))}" fill="{fill}"{" " + extra if extra else ""}/>')

    def round(self, x, y, rx, ry, fill, extra=""):
        self.add(f'<ellipse cx="{n(float(x))}" cy="{n(float(y))}" rx="{n(float(rx))}" ry="{n(float(ry))}" fill="{fill}"{" " + extra if extra else ""}/>')

    def fill(self, paint, extra=""):
        self.box(0, 0, self.w, self.h, paint, extra=extra)

    # Groups.
    def clip(self, d) -> str:
        name = self.name()
        self.defs.append(f'<clipPath id="{name}"><path d="{d}"/></clipPath>')
        return f'clip-path="url(#{name})"'

    def blur(self, amount) -> str:
        name = self.name()
        self.defs.append(f'<filter id="{name}" x="-50%" y="-50%" width="200%" height="200%"><feGaussianBlur stdDeviation="{n(float(amount))}"/></filter>')
        return f'filter="url(#{name})"'

    def open(self, extra=""):
        self.add(f"<g {extra}>" if extra else "<g>")

    def close(self):
        self.add("</g>")

    def grain(self, amount=0.10, size=0.9):
        """Film grain, so wide soft areas don't look like plastic."""
        name = self.name()
        self.defs.append(f'<filter id="{name}" x="0" y="0" width="100%" height="100%"><feTurbulence type="fractalNoise" baseFrequency="{size}" numOctaves="2" seed="7"/>'
                         f'<feColorMatrix values="0 0 0 0 0.5  0 0 0 0 0.5  0 0 0 0 0.5  0 0 0 1.6 -0.55"/></filter>')
        self.box(0, 0, self.w, self.h, "#808080", extra=f'filter="url(#{name})" opacity="{amount}"')

    def svg(self) -> str:
        return (f'<svg xmlns="http://www.w3.org/2000/svg" width="{self.w}" height="{self.h}" viewBox="0 0 {self.w} {self.h}">\n'
                f"<title>{self.title}</title>\n<!-- Made by Tools/make-store-art.py. A draft to choose from, not final art. -->\n"
                f"<defs>{''.join(self.defs)}</defs>\n" + "\n".join(self.parts) + "\n</svg>\n")


def star(x, y, r, points=5, inner=0.42):
    return poly([(x + math.sin(i * math.pi / points) * r * (1 if i % 2 == 0 else inner),
                  y - math.cos(i * math.pi / points) * r * (1 if i % 2 == 0 else inner)) for i in range(points * 2)])


# ---------------------------------------------------------------------------
# 1. The peephole
# ---------------------------------------------------------------------------

class Hall:
    """The hallway outside the door, seen through a peephole. Meters, measured from the eye:
    x to the right, y away from the door, z up. The lens bends straight lines, as a real one does."""

    SEES = math.radians(84)

    def __init__(self, x, y, r):
        self.x, self.y, self.r = x, y, r

    def at(self, p):
        x, y, z = p
        far = math.sqrt(x * x + y * y + z * z)
        off, turn = math.acos(max(-1, min(1, y / far))), math.atan2(z, x)
        r = self.r * off / self.SEES
        return self.x + math.cos(turn) * r, self.y - math.sin(turn) * r

    def shape(self, corners):
        points = []
        for a, b in zip(corners, corners[1:] + corners[:1]):
            # The part right in front of the lens bends most, so a long edge gets most of its points there.
            long = math.dist(a, b)
            steps = 48 if long > 4 else 12
            for i in range(steps):
                t = i / steps
                if long > 4:
                    t = 0.5 + 4 * (t - 0.5) ** 3
                points.append(self.at(tuple(u + (v - u) * t for u, v in zip(a, b))))
        return poly(points)

    def wall(self, x0, x1, z0, z1, y):
        return self.shape([(x0, y, z0), (x1, y, z0), (x1, y, z1), (x0, y, z1)])

    def flat(self, x0, x1, y0, y1, z):
        return self.shape([(x0, y0, z), (x1, y0, z), (x1, y1, z), (x0, y1, z)])

    def figure(self, points, y, lift=0.0, slide=0.0, smooth=True):
        placed = [self.at((x + slide, y, z + lift)) for x, z in points]
        return curve(placed) if smooth else poly(placed)


# The deputy, from the front, in meters from the height of your eye. Left side, then mirrored.
def both_sides(half):
    return half + [(-x, z) for x, z in reversed(half) if abs(x) > 1e-6]


BODY = both_sides([(-0.055, 0.02), (-0.07, -0.03), (-0.16, -0.065), (-0.235, -0.11), (-0.275, -0.2), (-0.3, -0.42), (-0.315, -0.62),
                   (-0.31, -0.74), (-0.27, -0.78), (-0.235, -0.76), (-0.225, -0.82), (-0.23, -1.1), (-0.225, -1.5)])
HEAD = both_sides([(0.0, 0.0), (-0.05, 0.02), (-0.082, 0.08), (-0.092, 0.16), (-0.088, 0.25), (-0.05, 0.3)])
BRIM = both_sides([(0.0, 0.195), (-0.1, 0.2), (-0.19, 0.228), (-0.236, 0.262), (-0.19, 0.268), (-0.1, 0.272), (0.0, 0.274)])
CROWN = both_sides([(-0.112, 0.25), (-0.116, 0.32), (-0.1, 0.4), (-0.06, 0.432), (-0.02, 0.415), (0.0, 0.41)])


def draw_deputy(d: Drawing, hall: Hall, light="#ffd68a", dark="#140b07", cloth="#2a180d", star_color=AMBER, y=0.62, fist=True):
    """Each part is drawn in the light's color first, then again a little lower in the dark one. What's left is a lit edge."""
    def lit(points, fill, edge=0.012, y=y, smooth=True):
        d.path(hall.figure(points, y, smooth=smooth), light)
        d.open(d.clip(hall.figure(points, y, smooth=smooth)))
        d.path(hall.figure(points, y, lift=-edge, smooth=smooth), fill)
        d.close()

    lit(BODY, cloth, 0.016)
    # Arms, belt and trousers.
    for side in (-1, 1):
        d.path(hall.figure([(side * 0.2, -0.3), (side * 0.215, -0.5), (side * 0.225, -0.74), (side * 0.205, -0.74), (side * 0.195, -0.5)], y, smooth=False), dark)
    d.path(hall.figure([(-0.205, -0.7), (0.205, -0.7), (0.21, -0.78), (-0.21, -0.78)], y, smooth=False), "#0b0604")
    d.path(hall.figure([(-0.03, -0.71), (0.03, -0.71), (0.03, -0.77), (-0.03, -0.77)], y, smooth=False), star_color)
    d.path(hall.figure([(-0.225, -0.78), (0.225, -0.78), (0.23, -1.5), (0.03, -1.5), (0.0, -0.95), (-0.03, -1.5), (-0.23, -1.5)], y, smooth=False), dark)
    # Collar, tie, pocket flaps and a badge without a word on it.
    for side in (-1, 1):
        d.path(hall.figure([(side * 0.004, -0.055), (side * 0.066, -0.015), (side * 0.092, -0.07), (side * 0.04, -0.125)], y, smooth=False), mix(cloth, light, 0.2))
        d.path(hall.figure([(side * 0.075, -0.24), (side * 0.19, -0.24), (side * 0.19, -0.285), (side * 0.132, -0.31), (side * 0.075, -0.285)], y, smooth=False), mix(cloth, "#000000", 0.45))
    d.path(hall.figure([(-0.02, -0.055), (0.02, -0.055), (0.034, -0.4), (0.0, -0.45), (-0.034, -0.4)], y, smooth=False), dark)
    sx, sy = hall.at((0.132, y, -0.175))
    d.path(star(sx, sy, hall.r * 0.042), star_color)
    # The hat's shadow covers everything but the jaw.
    chin, brow = hall.at((0.0, y, 0.0))[1], hall.at((0.0, y, 0.2))[1]
    d.path(hall.figure(HEAD, y), d.down([(0, dark), (0.45, dark), (0.72, "#5b3219"), (1, "#93592c")], brow, chin))
    d.path(hall.figure([(-0.032, 0.058), (0.032, 0.058), (0.028, 0.049), (-0.028, 0.049)], y, smooth=False), dark)
    lit(CROWN, dark, 0.014)
    d.path(hall.figure([(-0.114, 0.262), (0.114, 0.262), (0.117, 0.3), (-0.117, 0.3)], y, smooth=False), "#000000")
    lit(BRIM, dark, 0.012)
    if fist:
        # The hand that's about to knock, much closer to the glass.
        near = 0.38
        # The sleeve runs from the elbow, back beside the body, to the wrist, which is close.
        sleeve = [(-0.12, near, -0.19), (-0.15, 0.42, -0.33), (-0.225, 0.52, -0.47), (-0.27, 0.56, -0.62), (-0.35, 0.54, -0.6), (-0.345, 0.47, -0.42), (-0.27, 0.41, -0.27), (-0.215, near, -0.17)]
        d.path(curve([hall.at(p) for p in sleeve]), light)
        d.path(curve([hall.at((x + 0.006, y, z - 0.008)) for x, y, z in sleeve]), cloth)
        hand = [(-0.108, -0.2), (-0.098, -0.13), (-0.102, -0.075), (-0.13, -0.062), (-0.165, -0.06), (-0.202, -0.068), (-0.22, -0.1), (-0.218, -0.17), (-0.195, -0.215), (-0.14, -0.22)]
        lit(hand, "#7a4622", 0.009, near)
        for k in range(3):
            a, b = hall.at((-0.13 - k * 0.029, near, -0.076)), hall.at((-0.129 - k * 0.028, near, -0.125))
            d.path(f"M{n(a[0])} {n(a[1])}L{n(b[0])} {n(b[1])}", stroke="#2c160a", thick=hall.r * 0.012)
        thumb = [(-0.112, -0.125), (-0.15, -0.128), (-0.186, -0.142), (-0.182, -0.166), (-0.145, -0.166), (-0.112, -0.17)]
        d.path(hall.figure(thumb, near), "#8c532a", stroke="#2c160a", thick=hall.r * 0.007)


def draw_hall(d: Drawing, x, y, r, deputy=True, detail=True):
    """The round view, with the lens around it."""
    hall = Hall(x, y, r)
    d.round(x, y, r * 1.0, r * 1.0, "#3a1c0a")
    d.open(d.clip(circle(x, y, r)))
    up, down, far, long = 1.05, -1.5, 1.55, 14.0
    lamp = hall.at((0, 0.7, up))
    d.path(hall.flat(-long, long, 0.02, far, up), d.glow([(0, "#f6c469"), (0.5, "#c07a2c"), (1, "#4c260d")], lamp[0], lamp[1], r * 1.0))
    d.path(hall.flat(-long, long, 0.02, far, down), d.glow([(0, "#9a4d1b"), (0.6, "#5a2a0e"), (1, "#2a1206")], x, y + r * 0.55, r * 0.95))
    d.path(hall.wall(-long, long, down, up, far), d.glow([(0, "#ffd88a"), (0.35, "#eaa845"), (0.75, "#a8611f"), (1, "#5d2f10")], x, y - r * 0.34, r * 1.12))
    if detail:
        d.path(hall.wall(-long, long, -0.62, -0.5, far), "#7d4517")
        d.path(hall.wall(-long, long, down, down + 0.12, far), "#6b3912")
        for left in (-3.0, 0.62, 3.6):
            d.path(hall.wall(left - 0.08, left + 0.98, down, 0.63, far), "#8a4f1c")
            d.path(hall.wall(left, left + 0.9, down, 0.55, far), d.down([(0, "#c98a3d"), (1, "#7b4216")], y - r * 0.4, y + r * 0.6))
            d.path(hall.wall(left + 0.38, left + 0.52, 0.1, 0.19, far), "#f3d9a0")
            kx, ky = hall.at((left + 0.1, far, -0.5))
            d.round(kx, ky, r * 0.014, r * 0.014, "#ffe3a6")
    tube = hall.flat(-0.085, 0.085, 0.3, 0.92, up - 0.03)
    d.path(tube, "#ffe9b8", extra=d.blur(r * 0.06))
    d.path(tube, "#fffaf0")
    if deputy:
        shade = hall.flat(-0.3, 0.3, 0.45, 0.95, down + 0.01)
        d.path(shade, "#1a0a04", extra='opacity="0.7" ' + d.blur(r * 0.02))
        draw_deputy(d, hall)
    # The light doesn't reach the floor, and the edge of the glass is darker.
    d.box(x - r, y - r, r * 2, r * 2, d.down([(0, "#0c0502", 0), (0.68, "#0c0502", 0), (0.88, "#0c0502", 0.82), (1, "#0c0502", 0.95)], y - r, y + r))
    d.round(x, y, r, r, d.glow([(0, "#000000", 0), (0.72, "#000000", 0), (0.93, "#120703", 0.55), (1, "#080302", 0.95)], x, y, r))
    d.path(f"M{n(x - r * 0.72)} {n(y - r * 0.38)}A{n(r * 0.82)} {n(r * 0.82)} 0 0 1 {n(x - r * 0.2)} {n(y - r * 0.79)}", stroke="#fff4d8", thick=r * 0.035, extra='opacity="0.35"')
    d.close()


def draw_lens(d: Drawing, x, y, r, **how):
    """The view, in its brass ring."""
    ring = r * 1.16
    d.round(x, y, ring * 1.04, ring * 1.04, "#050302")
    d.round(x, y, ring, ring, d.down([(0, "#ffe2a0"), (0.35, "#b9782c"), (0.62, "#5d3513"), (1, "#d99a45")], y - ring, y + ring, x - ring * 0.5, x + ring * 0.5))
    d.round(x, y, r * 1.05, r * 1.05, "#1a0c05")
    draw_hall(d, x, y, r, **how)


def logo_peephole(d: Drawing, x, y, w, ink=PAPER, lens=True):
    """FELONIOUS with the peephole for an O."""
    font = face("not-chosen/LeagueSpartan-Variable.ttf", wght=900)
    pull = {"LO": -45, "AC": -55, "CT": -20, "TY": -90, "VI": -5, "IT": -5}
    first, tall = font.line("FELONIOUS", x, y, w, pull, 0.012)
    second, tall2 = font.line("ACTIVITY", x, y + tall * 1.13, w, pull, 0.012)
    hole = first[3]
    letters = [one for one in first + second if one is not hole]
    d.path("".join(one.d for one in letters), ink)
    cx, cy, r = (hole.left + hole.right) / 2, (hole.top + hole.bottom) / 2, (hole.right - hole.left) / 2
    if not lens:
        d.path(circle(cx, cy, r) + mini_deputy(cx, cy, r * 0.86), ink, extra='fill-rule="evenodd"')
    else:
        d.round(cx, cy, r, r, AMBER)
        inner = r * 0.84
        d.round(cx, cy, inner, inner, d.glow([(0, "#ffe7ae"), (0.6, "#f7bd4d"), (1, "#c2741f")], cx, cy - inner * 0.35, inner * 1.3))
        d.path(mini_deputy(cx, cy, inner), "#120a06")
        d.path(circle(cx, cy, r) + circle(cx, cy, inner, back=True), AMBER)
    return tall * 1.13 + tall2


def mini_deputy(x, y, r):
    """Hat, head and shoulders simple enough to survive at ten pixels, cut off by the round glass."""
    def put(points):
        return [(x + px * r, y + py * r) for px, py in points]
    edge = [(0.80 * math.cos(a) * 1.25, 0.80 * math.sin(a) * 1.25) for a in (math.radians(v) for v in range(38, 143, 8))]
    body = put([(px, py) for px, py in edge] + [(-0.62, 0.36), (-0.2, 0.24), (-0.2, 0.05), (-0.27, -0.12), (-0.62, -0.16), (-0.62, -0.27), (-0.3, -0.31), (-0.27, -0.62),
                                               (-0.1, -0.7), (0.0, -0.65), (0.1, -0.7), (0.27, -0.62), (0.3, -0.31), (0.62, -0.27), (0.62, -0.16), (0.27, -0.12), (0.2, 0.05), (0.2, 0.24), (0.62, 0.36)])
    return poly(body)


def scene_peephole(d: Drawing, kind):
    w, h, u = d.w, d.h, d.unit
    d.fill(d.down([(0, "#1b110b"), (0.55, "#120b08"), (1, "#0a0605")]))
    spots = {"main": (w * 0.762, h * 0.5, h * 0.36), "header": (w * 0.795, h * 0.5, h * 0.36), "small": (w * 0.5, h * 2.6, h), "vertical": (w * 0.5, h * 0.615, w * 0.315)}
    x, y, r = spots[kind]
    # The door: wood grain, and two panels that catch the light from the glass.
    rnd = random.Random(4)
    for _ in range(int(w / (9 * u))):
        gx = rnd.random() * w
        sway = rnd.uniform(-6, 6) * u
        d.path(f"M{n(gx)} 0C{n(gx + sway)} {n(h * 0.3)} {n(gx - sway)} {n(h * 0.7)} {n(gx + sway * 0.5)} {h}", stroke="#2b1a10", thick=rnd.uniform(0.4, 1.8) * u, extra=f'opacity="{rnd.uniform(0.15, 0.6):.2f}"')
    if kind == "small":
        d.fill(d.glow([(0, "#8a4d17", 0.85), (0.5, "#4a270d", 0.6), (1, "#000000", 0)], w * 0.36, h * 0.3, w * 0.5))
        height = logo_peephole(Drawing(1, 1, ""), 0, 0, 1000) / 1000
        wide = min(w * 0.93, h * 0.86 / height)
        d.name_at = ((w - wide) / 2, (h - wide * height) / 2, wide)
        logo_peephole(d, *d.name_at)
        return
    d.round(x, y, r * 2.4, r * 2.4, d.glow([(0, "#d98a2f", 0.75), (0.42, "#a15a1a", 0.5), (0.7, "#4b270f", 0.25), (1, "#000000", 0)], x, y, r * 2.4))
    draw_lens(d, x, y, r)
    if kind == "vertical":
        # Light under the door, and two feet in it.
        base = h * 0.945
        d.box(0, base, w, h - base, "#0a0503")
        d.box(0, base, w, h - base, d.glow([(0, "#ffce7d"), (0.35, "#b8702a", 0.8), (1, "#2a1307", 0)], w / 2, base, w * 0.62, 0.17))
        d.box(0, base - h * 0.004, w, h * 0.009, d.across([(0, "#8a4d19"), (0.5, "#fff0c6"), (1, "#8a4d19")]))
        for foot, lean in ((0.425, -0.05), (0.575, 0.05)):
            wide = w * 0.052
            fx = w * foot
            d.path(poly([(fx - wide, base - h * 0.006), (fx + wide, base - h * 0.006), (fx + wide * 1.35 + lean * w, h), (fx - wide * 1.35 + lean * w, h)]), "#0a0503", extra='opacity="0.93" ' + d.blur(3 * u))
        logo_peephole(d, w * 0.07, h * 0.055, w * 0.86)
    else:
        wide = w * (0.45 if kind == "main" else 0.515)
        height = logo_peephole(Drawing(1, 1, ""), 0, 0, 1000) / 1000 * wide
        logo_peephole(d, w * (0.042 if kind == "main" else 0.035), (h - height) / 2, wide)


def icon_peephole(d: Drawing):
    s = d.w
    d.fill(d.glow([(0, "#8a4d17"), (0.75, "#23130a"), (1, "#0f0805")], s / 2, s / 2, s * 0.72))
    draw_lens(d, s / 2, s / 2, s * 0.385, detail=False, deputy=False)
    d.path(mini_deputy(s / 2, s / 2 + s * 0.02, s * 0.385), "#140b07", extra=d.clip(circle(s / 2, s / 2, s * 0.385)))
    d.path(star(s * 0.6, s * 0.735, s * 0.045), AMBER)


# ---------------------------------------------------------------------------
# 2. The chain
# ---------------------------------------------------------------------------

def draw_chain(d: Drawing, x0, y0, x1, y1, links, thick, light="#f7e2b8", dark="#7c5a2a", sag=0.0):
    """Links, seen flat and edge-on by turns, between two points."""
    spots = []
    for i in range(links):
        t = (i + 0.5) / links
        spots.append((x0 + (x1 - x0) * t, y0 + (y1 - y0) * t + sag * math.sin(math.pi * t), math.degrees(math.atan2(y1 - y0 + sag * math.pi * math.cos(math.pi * t), x1 - x0))))
    long = math.hypot(x1 - x0, y1 - y0) / links * 1.42
    for flat in (True, False):
        for i, (x, y, turn) in enumerate(spots):
            if (i % 2 == 0) != flat:
                continue
            d.open(f'transform="translate({n(x)} {n(y)}) rotate({n(turn)})"')
            if flat:
                wide = thick * 3.1
                for color, line, shift in ((dark, thick * 1.0, 0), (light, thick * 0.55, -thick * 0.16)):
                    d.add(f'<rect x="{n(-long / 2 + thick / 2)}" y="{n(-wide / 2 + thick / 2 + shift)}" width="{n(long - thick)}" height="{n(wide - thick)}" rx="{n((wide - thick) / 2)}" fill="none" stroke="{color}" stroke-width="{n(line)}"/>')
            else:
                d.box(-long / 2, -thick * 0.62, long, thick * 1.24, dark, thick * 0.62)
                d.box(-long / 2 + thick * 0.2, -thick * 0.42, long - thick * 0.4, thick * 0.55, light, thick * 0.28)
            d.close()


def logo_chain(d: Drawing, x, y, w, ink=PAPER, colors=True):
    """The name as a door: two halves with a gap between them, and the chain across it."""
    font = face("not-chosen/Anton-Regular.ttf")
    gap, space = w * 0.062, w * 0.026
    pull = {"LO": -30, "AC": -20, "TY": -30, "CT": -10}
    rows = [("FELO", "NIOUS"), ("ACTI", "VITY")]
    # Both lines open at the same place, so the gap runs straight down. Where that is comes from the
    # letters themselves: each half is as wide as it wants to be, give or take a hair.
    wants = []
    for a, b in rows:
        one, two = (100 / font.line(half, 0, 0, 100, pull, 0.012)[1] for half in (a, b))
        wants.append(one / (one + two))
    left = (w - gap) * sum(wants) / 2
    at = y
    middle = 0
    for a, b in rows:
        one, high = font.line(a, x, at, left, pull, 0.012)
        two, high2 = font.line(b, x + left + gap, at, w - gap - left, pull, 0.012)
        d.path("".join(l.d for l in one), ink)
        # The two halves come out a few pixels apart in height, so the right one follows the left.
        d.path("".join(l.d for l in two), ink, extra=f'transform="translate(0 {n(at)}) scale(1 {high / high2:.4f}) translate(0 {n(-at)})"')
        at += high + space
        middle = middle or at - space / 2
    link = (AMBER, "#8a5a14") if colors else (ink, ink)
    draw_chain(d, x + left - w * 0.036, middle, x + left + gap + w * 0.036, middle, 5, w * 0.0125, *link)
    return at - space - y


def draw_gap(d: Drawing, x0, x1, top, bottom, face_y, size):
    """What shows through the opening: the hallway in police light, and part of a deputy."""
    h = bottom - top
    mid, wide = (x0 + x1) / 2, x1 - x0
    d.open(d.clip(f"M{n(x0)} {n(top)}H{n(x1)}V{n(bottom)}H{n(x0)}Z"))
    d.box(x0, top, wide, h, d.across([(0, "#ff5a48"), (0.32, "#c23a5e"), (0.62, "#4a5fe0"), (1, "#69a6ff")], x0, x1))
    d.box(x0, top, wide, h, d.down([(0, "#0a0c18", 0.75), (0.25, "#0a0c18", 0.1), (0.7, "#0a0c18", 0.15), (1, "#0a0c18", 0.85)], top, bottom))
    # The deputy leans in from the right, so the gap shows one eye and half a hat.
    s, cx, cy = size, x1 - size * 0.06, face_y

    def put(points):
        return [(cx + px * s, cy + py * s) for px, py in points]

    def lit(points, fill, amount=0.035, smooth=True):
        shape = curve(put(points)) if smooth else poly(put(points))
        d.path(shape, d.across([(0, "#ff7a66"), (0.45, "#ff7a66"), (0.55, "#8dbbff"), (1, "#8dbbff")], cx - s, cx + s))
        d.open(d.clip(shape))
        d.path((curve if smooth else poly)([(cx + (px * (1 - amount)) * s, cy + (py + amount * 0.8) * s) for px, py in points]), fill)
        d.close()

    body = [(-0.3, 0.8), (-0.42, 0.98), (-1.05, 1.18), (-1.42, 1.5), (-1.55, 2.4), (-1.6, 5.5), (1.6, 5.5), (1.55, 2.4), (1.42, 1.5), (1.05, 1.18), (0.42, 0.98), (0.3, 0.8)]
    lit(body, "#121626")
    for side in (-1, 1):
        d.path(poly(put([(side * 0.02, 1.2), (side * 0.36, 0.86), (side * 0.56, 1.14), (side * 0.24, 1.52)])), "#232a44")
    d.path(poly(put([(-0.1, 1.2), (0.1, 1.2), (0.19, 2.9), (0.0, 3.15), (-0.19, 2.9)])), "#070913")
    d.path(poly(put([(-1.14, 1.95), (-0.44, 1.95), (-0.44, 2.12), (-0.79, 2.28), (-1.14, 2.12)])), "#0a0d18")
    d.path(star(*put([(-0.8, 1.6)])[0], s * 0.23), AMBER)
    head = [(0.0, 1.06), (-0.26, 0.98), (-0.44, 0.7), (-0.52, 0.3), (-0.55, -0.1), (-0.5, -0.5), (0.0, -0.7), (0.5, -0.5), (0.55, -0.1), (0.52, 0.3), (0.44, 0.7), (0.26, 0.98)]
    lit(head, "#5b332c", 0.05)
    d.open(d.clip(curve(put(head))))
    d.path(curve(put([(-0.6, 0.1), (-0.36, 0.2), (-0.2, 0.5), (-0.28, 0.85), (-0.3, 1.1), (-0.8, 1.0)])), "#e07a62", extra='opacity="0.55" ' + d.blur(s * 0.05))
    d.box(cx - s, cy - s, 2 * s, s * 0.95, "#0a0709", extra='opacity="0.74" ' + d.blur(s * 0.07))
    d.close()
    # Nose, mouth, ear, and the eye that's looking at you.
    d.path(curve(put([(-0.05, 0.0), (-0.13, 0.28), (-0.15, 0.36), (-0.03, 0.42)]), False), stroke="#a5554a", thick=s * 0.035)
    d.path(curve(put([(-0.2, 0.66), (-0.05, 0.635), (0.12, 0.65)]), False), stroke="#0d0708", thick=s * 0.05)
    eye = put([(-0.24, 0.03)])[0]
    d.path(curve([(eye[0] - s * 0.13, eye[1] + s * 0.01), (eye[0] - s * 0.02, eye[1] - s * 0.055), (eye[0] + s * 0.12, eye[1] + s * 0.02), (eye[0], eye[1] + s * 0.06)]), "#f6e9dc")
    d.round(eye[0] + s * 0.0, eye[1] + s * 0.003, s * 0.052, s * 0.058, "#120a0a")
    d.round(eye[0] - s * 0.018, eye[1] - s * 0.016, s * 0.016, s * 0.016, "#ffffff")
    d.path(curve(put([(-0.42, -0.1), (-0.25, -0.13), (-0.08, -0.05)]), False), stroke="#0a0606", thick=s * 0.06)
    crown = [(-0.62, -0.5), (-0.64, -0.85), (-0.5, -1.25), (-0.28, -1.36), (0.0, -1.22), (0.28, -1.36), (0.5, -1.25), (0.64, -0.85), (0.62, -0.5)]
    lit(crown, "#151a2c", 0.04)
    d.path(poly(put([(-0.635, -0.56), (0.635, -0.56), (0.645, -0.74), (-0.645, -0.74)])), "#070912")
    lit([(-1.3, -0.52), (-0.7, -0.6), (0.0, -0.63), (0.7, -0.6), (1.3, -0.52), (1.0, -0.36), (0.5, -0.28), (0.0, -0.26), (-0.5, -0.28), (-1.0, -0.36)], "#1b2138", 0.03)
    d.close()


def scene_chain(d: Drawing, kind):
    w, h, u = d.w, d.h, d.unit
    if kind == "small":
        g0, g1, face_y, size, chain_y = w * 0.755, w * 0.945, h * 0.565, h * 0.33, h * 2
    elif kind == "vertical":
        g0, g1, face_y, size, chain_y = w * 0.31, w * 0.69, h * 0.635, w * 0.172, h * 0.94
    elif kind == "main":
        g0, g1, face_y, size, chain_y = w * 0.67, w * 0.865, h * 0.39, h * 0.182, h * 0.785
    else:
        g0, g1, face_y, size, chain_y = w * 0.70, w * 0.90, h * 0.40, h * 0.195, h * 0.85
    # The door, lit by one warm bulb behind you, and the frame on the other side.
    d.box(0, 0, g0, h, d.glow([(0, "#8c4a1c"), (0.55, "#5a2c11"), (1, "#2a1409")], g0 * 0.45, h * 0.25, max(g0, h) * 0.95))
    inset = 34 * u
    for top, tall in ((h * 0.07, h * 0.40), (h * 0.55, h * 0.52)) if kind in ("main", "header") else ():
        d.path(f"M{n(inset)} {n(top)}H{n(g0 - inset * 1.7)}V{n(top + tall)}H{n(inset)}Z", stroke="#2a1409", thick=5 * u, extra='opacity="0.6"')
        d.path(f"M{n(inset + 4 * u)} {n(top + 5 * u)}H{n(g0 - inset * 1.7 - 5 * u)}", stroke="#b8692b", thick=1.6 * u, extra='opacity="0.35"')
    d.box(g1, 0, w - g1, h, d.across([(0, "#c47a35"), (0.25, "#a5602a"), (0.27, "#5a2c11"), (1, "#7c431c")], g1, w))
    draw_gap(d, g0, g1, 0, h, face_y, size)
    # The door's own edge, and police light spilling round both sides.
    edge = 15 * u
    d.box(g0 - edge, 0, edge, h, d.across([(0, "#3a1a0b"), (0.75, "#a04a2a"), (1, "#ff8f78")], g0 - edge, g0))
    d.box(g1, 0, edge * 0.9, h, d.across([(0, "#9cc3ff"), (0.4, "#5a6ab0"), (1, "#6b3b1e")], g1, g1 + edge * 0.9))
    d.box(g0 - 190 * u, 0, 190 * u, h, d.across([(0, "#ff4a38", 0), (1, "#ff4a38", 0.38)], g0 - 190 * u, g0))
    d.box(g1, 0, 120 * u, h, d.across([(0, "#3f8bff", 0.55), (1, "#3f8bff", 0)], g1, g1 + 120 * u))
    # The chain and the two plates that hold it.
    plate = 17 * u
    a, b = g0 - edge - 26 * u, g1 + edge + 22 * u
    d.box(a - 50 * u, chain_y - plate, 78 * u, plate * 2, "#5d4017", 4 * u)
    d.box(a - 50 * u, chain_y - plate, 78 * u, plate * 1.72, d.down([(0, "#ffe2a3"), (0.5, "#c98d3b"), (1, "#87571c")], chain_y - plate, chain_y + plate), 4 * u)
    d.box(a - 38 * u, chain_y - 4.5 * u, 54 * u, 7 * u, "#3a2408", 3.5 * u)
    d.box(b - 13 * u, chain_y - plate - 3 * u, 30 * u, plate * 2 + 6 * u, d.down([(0, "#ffe2a3"), (0.5, "#c98d3b"), (1, "#87571c")], chain_y - plate, chain_y + plate), 4 * u)
    shadow = len(d.parts)
    draw_chain(d, a, chain_y, b, chain_y, 9 if kind != "vertical" else 11, 6.6 * u, "#ffe6b0", "#7a4f1a", sag=5 * u)
    links = "".join(d.parts[shadow:])
    d.parts.insert(shadow, f'<g opacity="0.45" transform="translate(0 {n(9 * u)})" {d.blur(4 * u)}><g style="filter:brightness(0)">{links}</g></g>')
    if kind == "vertical":
        d.box(0, 0, w, h * 0.47, d.down([(0, "#120805", 0.96), (0.78, "#120805", 0.9), (1, "#120805", 0)], 0, h * 0.47))
        logo_chain(d, w * 0.07, h * 0.05, w * 0.86)
    else:
        each = logo_chain(Drawing(1, 1, ""), 0, 0, 1000) / 1000
        wide = {"main": w * 0.535, "header": min(w * 0.60, h * 0.72 / each), "small": min(w * 0.72, h * 0.87 / each)}[kind]
        height = wide * each
        x = {"main": w * 0.04, "header": w * 0.035, "small": w * 0.02}[kind]
        d.fill(d.glow([(0, "#140a06", 0.72), (0.6, "#140a06", 0.5), (1, "#140a06", 0)], x + wide / 2, h / 2, wide * 0.72, 0.62))
        d.name_at = (x, (h - height) / 2 - (h * 0.05 if kind in ("main", "header") else 0), wide)
        logo_chain(d, *d.name_at)


def icon_chain(d: Drawing):
    s = d.w
    g0, g1 = s * 0.30, s * 0.70
    d.box(0, 0, g0, s, d.across([(0, "#5a2c11"), (1, "#8c4a1c")], 0, g0))
    d.box(g1, 0, s - g1, s, d.across([(0, "#a5602a"), (1, "#5a2c11")], g1, s))
    draw_gap(d, g0, g1, 0, s, s * 0.40, s * 0.235)
    d.box(g0 - s * 0.03, 0, s * 0.03, s, "#ff8f78")
    d.box(g1, 0, s * 0.03, s, "#9cc3ff")
    draw_chain(d, s * 0.08, s * 0.895, s * 0.92, s * 0.895, 7, s * 0.034, "#ffe6b0", "#6d4414", sag=s * 0.012)


# ---------------------------------------------------------------------------
# 3. The case file
# ---------------------------------------------------------------------------

def logo_case(d: Drawing, x, y, w, paper=PAPER, red="#b3261e", worn=1.0, turn=0.0):
    """A stamp: the letters are the paper showing through."""
    font = face("not-chosen/AlfaSlabOne-Regular.ttf")
    pad, line = w * 0.036, w * 0.011
    pull = {"LO": -30, "AC": -45, "TY": -60, "CT": -10, "VI": -5}
    first, tall = font.line("FELONIOUS", x + pad, y + pad, w - 2 * pad, pull, 0.0)
    second, tall2 = font.line("ACTIVITY", x + pad, y + pad + tall + w * 0.024, w - 2 * pad, pull, 0.0)
    h = 2 * pad + tall + tall2 + w * 0.024
    turned = f'transform="rotate({turn} {n(x + w / 2)} {n(y + h / 2)})"' if turn else ""
    rough = ""
    if worn:
        # Rough edges, and specks where the ink didn't take.
        name = d.name()
        d.defs.append(f'<filter id="{name}" x="-3%" y="-6%" width="106%" height="112%"><feTurbulence type="fractalNoise" baseFrequency="{40 / w:.4f}" numOctaves="3" seed="11" result="t"/>'
                      f'<feDisplacementMap in="SourceGraphic" in2="t" scale="{n(w * 0.005 * worn)}" xChannelSelector="R" yChannelSelector="G" result="r"/>'
                      f'<feTurbulence type="fractalNoise" baseFrequency="{90 / w:.4f}" numOctaves="4" seed="3"/><feColorMatrix values="0 0 0 0 0  0 0 0 0 0  0 0 0 0 0  0 0 0 -11 {9.4 - 0.9 * worn:.2f}" result="s"/>'
                      f'<feComposite in="r" in2="s" operator="in"/></filter>')
        rough = f'filter="url(#{name})"'
    if turned:
        d.open(turned)
    letters = "".join(one.d for one in first + second)
    outer, inner = w * 0.012, w * 0.022
    if paper:
        d.box(x + 1, y + 1, w - 2, h - 2, paper, outer)
    name = d.name()
    d.defs.append(f'<mask id="{name}" maskUnits="userSpaceOnUse" x="{n(x)}" y="{n(y)}" width="{n(w)}" height="{n(h)}"><rect x="{n(x)}" y="{n(y)}" width="{n(w)}" height="{n(h)}" rx="{n(outer)}" fill="#fff"/>'
                  f'<path d="{letters}" fill="#000"/><rect x="{n(x + inner * 0.62)}" y="{n(y + inner * 0.62)}" width="{n(w - inner * 1.24)}" height="{n(h - inner * 1.24)}" rx="{n(outer * 0.6)}" fill="none" stroke="#000" stroke-width="{n(line * 0.42)}"/></mask>')
    d.open(rough) if rough else d.open()
    d.box(x, y, w, h, red, outer, f'mask="url(#{name})"')
    d.close()
    if turned:
        d.close()
    return h


def case_height(w, **how):
    return logo_case(Drawing(1, 1, ""), 0, 0, w, **how)


def draw_photo(d: Drawing, x, y, w, turn, what):
    """An instant photo with a paper clip. No words on it: Steam allows none but the game's name."""
    h, edge = w * 1.18, w * 0.065
    d.open(f'transform="rotate({turn} {n(x + w / 2)} {n(y + h / 2)})"')
    d.box(x + w * 0.02, y + w * 0.045, w, h, "#1c0f05", extra='opacity="0.55" ' + d.blur(w * 0.03))
    d.box(x, y, w, h, "#f1ede2", w * 0.012)
    px, py, pw, ph = x + edge, y + edge, w - 2 * edge, w * 0.90
    d.open(d.clip(f"M{n(px)} {n(py)}h{n(pw)}v{n(ph)}h{n(-pw)}Z"))
    if what == "door":
        d.box(px, py, pw, ph, d.glow([(0, "#d99a48"), (1, "#5a3012")], px + pw / 2, py, ph * 1.1))
        d.box(px, py + ph * 0.86, pw, ph * 0.14, "#3d1d0b")
        dx, dw = px + pw * 0.24, pw * 0.52
        d.box(dx - pw * 0.04, py + ph * 0.08, dw + pw * 0.08, ph * 0.79, "#7a4519")
        d.box(dx, py + ph * 0.12, dw, ph * 0.75, d.down([(0, "#8f5a2c"), (1, "#4b2710")], py, py + ph))
        d.box(dx + dw * 0.36, py + ph * 0.23, dw * 0.28, ph * 0.07, "#e9d9b0", 2)
        d.round(dx + dw / 2, py + ph * 0.37, pw * 0.024, pw * 0.024, "#ffe9ae")
        d.round(dx + dw * 0.86, py + ph * 0.55, pw * 0.028, pw * 0.028, "#f0c878")
        d.box(dx, py + ph * 0.862, dw, ph * 0.02, "#ffe7a6")
        d.box(dx, py + ph * 0.86, dw, ph * 0.05, "#ffd98f", extra=d.blur(pw * 0.03))
    elif what == "window":
        d.box(px, py, pw, ph, d.down([(0, "#10182b"), (1, "#1d2233")], py, py + ph))
        d.box(px + pw * 0.08, py + ph * 0.1, pw * 0.84, ph * 0.9, "#2a2624")
        for row in range(4):
            for col in range(4):
                wx, wy = px + pw * (0.15 + col * 0.19), py + ph * (0.17 + row * 0.215)
                on = (row, col) == (1, 2)
                if on:
                    d.box(wx - pw * 0.05, wy - pw * 0.05, pw * 0.22, ph * 0.24, "#ffc861", extra=d.blur(pw * 0.05))
                d.box(wx, wy, pw * 0.12, ph * 0.14, "#fff0c0" if on else "#0e1119")
        wx, wy = px + pw * (0.15 + 2 * 0.19 + 0.06), py + ph * (0.17 + 0.215 + 0.07)
        d.round(wx, wy, pw * 0.17, pw * 0.165, "none", f'stroke="{RED}" stroke-width="{n(pw * 0.028)}"')
    else:
        # Somebody at the door from behind, taken from down the hall.
        d.box(px, py, pw, ph, d.glow([(0, "#c4bfae"), (0.6, "#7d7768"), (1, "#3b372f")], px + pw * 0.5, py + ph * 0.2, ph))
        d.path(poly([(px, py + ph), (px + pw * 0.34, py + ph * 0.62), (px + pw * 0.66, py + ph * 0.62), (px + pw, py + ph)]), "#5d5547")
        d.box(px + pw * 0.34, py + ph * 0.16, pw * 0.32, ph * 0.46, "#a59d8a")
        cx, cy, s = px + pw * 0.52, py + ph * 0.36, pw * 0.1
        d.path(curve([(cx - s * 0.7, cy + s * 0.4), (cx - s * 0.85, cy - s * 0.5), (cx, cy - s * 1.1), (cx + s * 0.85, cy - s * 0.5), (cx + s * 0.7, cy + s * 0.4), (cx + s * 1.7, cy + s * 1.0),
                       (cx + s * 1.9, cy + s * 3.3), (cx + s * 1.2, cy + s * 5.6), (cx - s * 1.2, cy + s * 5.6), (cx - s * 1.9, cy + s * 3.3), (cx - s * 1.7, cy + s * 1.0)]), "#1d1b18")
    d.close()
    d.box(px, py, pw, ph, d.down([(0, "#ffffff", 0.22), (0.5, "#ffffff", 0)], py, py + ph, px, px + pw))
    d.close()


def draw_clip(d: Drawing, x, y, size, turn):
    d.open(f'transform="translate({n(x)} {n(y)}) rotate({turn})"')
    s = size
    wire = f"M{n(-s * 0.16)} {n(s * 0.3)}V{n(-s * 0.36)}a{n(s * 0.16)} {n(s * 0.16)} 0 0 1 {n(s * 0.32)} 0V{n(s * 0.42)}a{n(s * 0.115)} {n(s * 0.115)} 0 0 1 {n(-s * 0.23)} 0V{n(-s * 0.2)}"
    d.path(wire, stroke="#2a1a0a", thick=s * 0.085, extra=f'opacity="0.4" transform="translate({n(s * 0.03)} {n(s * 0.05)})"')
    d.path(wire, stroke="#7d838c", thick=s * 0.075)
    d.path(wire, stroke="#e6eaee", thick=s * 0.03)
    d.close()


def draw_print(d: Drawing, x, y, size, color, turn=0.0, solid=0.8):
    """A fingerprint: loops inside loops, broken up here and there."""
    rnd = random.Random(12)
    d.open(f'transform="translate({n(x)} {n(y)}) rotate({turn})" opacity="{solid}" ' + d.clip(f"M0 {n(-size)}C{n(size * 0.75)} {n(-size)} {n(size * 0.78)} {n(-size * 0.2)} {n(size * 0.72)} {n(size * 0.4)}C{n(size * 0.6)} {n(size * 1.05)} {n(-size * 0.6)} {n(size * 1.05)} {n(-size * 0.72)} {n(size * 0.4)}C{n(-size * 0.78)} {n(-size * 0.2)} {n(-size * 0.75)} {n(-size)} 0 {n(-size)}Z"))
    for k in range(1, 13):
        r = size * 0.078 * k
        points = [(-r * 0.98, size * 1.1), (-r, size * 0.35), (-r * 0.86, -r * 0.35), (0, -r * 0.92 - size * 0.02), (r * 0.86, -r * 0.35), (r, size * 0.35), (r * 1.04, size * 1.1)]
        dash = " ".join(n(size * rnd.uniform(0.25, 0.9) if i % 2 == 0 else size * 0.055) for i in range(8))
        d.path(curve(points, False), stroke=color, thick=size * 0.042, extra=f'stroke-dasharray="{dash}"')
    d.close()


def draw_bill(d: Drawing, x, y, w, turn):
    """The power bill. Gray lines for the words, and a bar chart that climbs."""
    h = w * 1.3
    d.open(f'transform="rotate({turn} {n(x + w / 2)} {n(y + h / 2)})"')
    d.box(x + w * 0.02, y + w * 0.03, w, h, "#1c0f05", extra='opacity="0.45" ' + d.blur(w * 0.025))
    d.box(x, y, w, h, "#fbf8ef")
    bolt = [(0.13, 0.05), (0.07, 0.16), (0.115, 0.16), (0.09, 0.25), (0.175, 0.125), (0.125, 0.125), (0.16, 0.05)]
    d.path(poly([(x + px * w, y + py * w) for px, py in bolt]), "#d7941c")
    for k, long in enumerate((0.5, 0.36)):
        d.box(x + w * 0.24, y + w * (0.085 + 0.07 * k), w * long, w * 0.03, "#9a9484")
    for k in range(6):
        tall = (0.10, 0.12, 0.11, 0.19, 0.31, 0.47)[k] * w
        d.box(x + w * (0.1 + k * 0.137), y + w * 0.86 - tall, w * 0.095, tall, RED if k == 5 else "#b9b2a0")
    d.box(x + w * 0.08, y + w * 0.87, w * 0.84, w * 0.012, "#77705f")
    for k in range(4):
        d.box(x + w * 0.1, y + w * (0.95 + 0.075 * k), w * (0.8, 0.72, 0.78, 0.4)[k], w * 0.024, "#c9c3b3")
    d.close()


def scene_case(d: Drawing, kind):
    w, h, u = d.w, d.h, d.unit
    lamp = {"main": (w * 0.45, h * 0.34), "header": (w * 0.42, h * 0.38), "small": (w * 0.5, h * 0.5), "vertical": (w * 0.5, h * 0.30)}[kind]
    # A dark desk, then the folder.
    d.fill("#2a1509")
    rnd = random.Random(9)
    for k in range(int(h / (7 * u))):
        gy = rnd.random() * h
        d.path(f"M0 {n(gy)}C{n(w * 0.3)} {n(gy + rnd.uniform(-9, 9) * u)} {n(w * 0.7)} {n(gy + rnd.uniform(-9, 9) * u)} {w} {n(gy)}", stroke="#160a04", thick=rnd.uniform(0.6, 2.4) * u, extra=f'opacity="{rnd.uniform(0.2, 0.7):.2f}"')
    folder = {"main": (w * 0.035, h * 0.12, w * 0.93, h * 1.1, -2.2), "header": (w * 0.03, h * 0.12, w * 0.94, h * 1.1, -1.8),
              "small": (-w * 0.05, -h * 0.2, w * 1.1, h * 1.4, 0), "vertical": (w * 0.05, h * 0.075, w * 0.90, h * 1.1, -1.6)}[kind]
    fx, fy, fw, fh, turn = folder
    d.open(f'transform="rotate({turn} {n(w / 2)} {n(h / 2)})"')
    if kind != "small":
        tab = min(fw * 0.26, 250 * u)
        back = f"M{n(fx)} {n(fy)}V{n(fy - 20 * u)}q0 {n(-14 * u)} {n(14 * u)} {n(-14 * u)}h{n(tab)}q{n(12 * u)} 0 {n(18 * u)} {n(12 * u)}l{n(14 * u)} {n(22 * u)}H{n(fx + fw)}V{n(fy + fh)}H{n(fx)}Z"
        d.path(back, "#120802", extra=f'opacity="0.6" transform="translate({n(5 * u)} {n(9 * u)})" ' + d.blur(9 * u))
        d.path(back, "#b98d4c")
        d.box(fx + 9 * u, fy + 3 * u, fw - 20 * u, fh, "#f4efe2", extra=f'transform="rotate(0.7 {n(w / 2)} {n(h / 2)})"')
        d.box(fx, fy + 12 * u, fw, fh, d.down([(0, "#e3bd7c"), (0.12, "#d9b06b"), (1, "#c2954f")], fy, fy + fh), 5 * u)
        d.box(fx, fy + 12 * u, fw, 2.4 * u, "#f7dba2", 1)
    else:
        d.box(fx, fy, fw, fh, "#d3a962")
    d.close()
    if kind != "small":
        # A coffee ring, because it's been a long case.
        rx, ry, rr = {"main": (w * 0.085, h * 0.87, 62 * u), "header": (w * 0.075, h * 0.90, 60 * u), "vertical": (w * 0.17, h * 0.905, 48 * u)}[kind]
        d.round(rx, ry, rr, rr, "none", f'stroke="#7c4a1a" stroke-width="{n(5 * u)}" opacity="0.38" stroke-dasharray="{n(rr * 3.4)} {n(rr * 0.35)} {n(rr * 1.7)} {n(rr * 0.1)}"')
        d.round(rx, ry, rr * 0.93, rr * 0.93, "none", f'stroke="#7c4a1a" stroke-width="{n(1.6 * u)}" opacity="0.35"')
    if kind == "main":
        draw_bill(d, w * 0.80, h * 0.33, w * 0.185, 9)
        draw_photo(d, w * 0.565, h * 0.40, w * 0.205, -7, "window")
        draw_photo(d, w * 0.705, h * 0.085, w * 0.20, 6, "door")
        draw_clip(d, w * 0.80, h * 0.095, 74 * u, 8)
        draw_print(d, w * 0.475, h * 0.80, 46 * u, "#3a2412", 14, 0.75)
        pins = [(w * 0.808, h * 0.31), (w * 0.67, h * 0.60), (w * 0.905, h * 0.70)]
        stamp = (w * 0.05, 0.23, w * 0.52, -5)
    elif kind == "header":
        draw_photo(d, w * 0.625, h * 0.36, w * 0.20, -8, "window")
        draw_photo(d, w * 0.775, h * 0.12, w * 0.20, 6, "door")
        draw_clip(d, w * 0.872, h * 0.115, 70 * u, 8)
        pins = [(w * 0.878, h * 0.37), (w * 0.73, h * 0.60)]
        stamp = (w * 0.035, 0.24, w * 0.575, -4)
    elif kind == "vertical":
        draw_bill(d, w * 0.625, h * 0.63, w * 0.31, 8)
        draw_photo(d, w * 0.335, h * 0.61, w * 0.335, 3, "window")
        draw_photo(d, w * 0.075, h * 0.455, w * 0.345, -7, "door")
        draw_clip(d, w * 0.235, h * 0.46, 62 * u, -6)
        draw_print(d, w * 0.83, h * 0.545, 40 * u, "#3a2412", 12, 0.75)
        pins = [(w * 0.245, h * 0.585), (w * 0.52, h * 0.73), (w * 0.80, h * 0.845)]
        stamp = (w * 0.085, 0.125, w * 0.83, -3)
    else:
        pins = []
        wide = min(w * 0.95, h * 0.90 / (case_height(1000.0) / 1000))
        stamp = ((w - wide) / 2, None, wide, 0)
    if pins:
        line = "M" + "L".join(f"{n(px)} {n(py)}" for px, py in pins)
        d.path(line, stroke="#1c0f05", thick=3.4 * u, extra=f'opacity="0.4" transform="translate({n(2 * u)} {n(6 * u)})"')
        d.path(line, stroke="#d8261c", thick=3 * u)
        for px, py in pins:
            d.round(px + 2 * u, py + 5 * u, 9 * u, 8 * u, "#1c0f05", 'opacity="0.45"')
            d.round(px, py, 9 * u, 9 * u, d.glow([(0, "#ff9184"), (0.45, "#e0301f"), (1, "#8d130b")], px - 3 * u, py - 3 * u, 12 * u))
    x, top, wide, tilt = stamp
    tall = case_height(wide)
    y = (h - tall) / 2 if top is None else h * top
    # Lamp light on the desk goes under the stamp, so the name stays clean.
    if kind != "small":
        d.fill(d.glow([(0, "#fff0c4", 0.34), (0.35, "#ffdf9c", 0.06), (0.66, "#1a0c04", 0.26), (1, "#0c0502", 0.85)], lamp[0], lamp[1], math.hypot(w, h) * 0.66))
    else:
        d.fill(d.glow([(0, "#fff0c4", 0.3), (1, "#5b3512", 0.55)], lamp[0], lamp[1], w * 0.6))
    d.box(x + 4 * u, y + 7 * u, wide, tall, "#1c0f05", 6 * u, f'opacity="0.35" transform="rotate({tilt} {n(x + wide / 2)} {n(y + tall / 2)})" ' + d.blur(5 * u)) if kind != "small" else None
    d.name_at = (x, y, wide)
    logo_case(d, *d.name_at, turn=tilt, worn=0.4 if kind == "small" else 1.0)


def icon_case(d: Drawing):
    s = d.w
    d.fill(d.glow([(0, "#5a3014"), (1, "#1a0c05")], s / 2, s * 0.4, s * 0.75))
    d.path(f"M{n(s * 0.09)} {n(s * 0.86)}V{n(s * 0.2)}q0 {n(-s * 0.04)} {n(s * 0.04)} {n(-s * 0.04)}h{n(s * 0.24)}l{n(s * 0.07)} {n(s * 0.09)}h{n(s * 0.47)}V{n(s * 0.86)}Z", "#a97c3c")
    d.box(s * 0.13, s * 0.215, s * 0.74, s * 0.4, "#f4efe2")
    d.box(s * 0.09, s * 0.29, s * 0.82, s * 0.57, d.down([(0, "#ebc684"), (1, "#c2954f")], s * 0.29, s * 0.86), s * 0.02)
    draw_print(d, s * 0.5, s * 0.58, s * 0.235, "#a81f17", 10, 1.0)


# ---------------------------------------------------------------------------
# 4. The blinds
# ---------------------------------------------------------------------------

def logo_blinds(d: Drawing, x, y, w, ink=None):
    """Heavy letters with the gaps of a blind cut through them, red on one side and blue on the other."""
    font = face("Archivo-Variable.ttf", wght=900, wdth=88)
    pull = {"LO": -25, "AC": -40, "TY": -70, "CT": -12, "VI": -5}
    first, tall = font.line("FELONIOUS", x, y, w, pull, 0.004)
    space = w * 0.036
    second, tall2 = font.line("ACTIVITY", x, y + tall + space, w, pull, 0.004)
    h = tall + tall2 + space
    # The same slats across both words: two cuts in each, between the arms of the E, so every letter keeps its shape.
    keep = []
    for top, high in ((y, tall), (y + tall + space, tall2)):
        slats, cut = 3, high * 0.062
        each = (high + cut) / slats
        for k in range(slats):
            a = top + k * each - (high * 0.04 if k == 0 else 0)
            b = top + k * each + each - cut + (high * 0.04 if k == slats - 1 else 0)
            keep.append(f"M{n(x - 9)} {n(a)}H{n(x + w + 9)}V{n(b)}H{n(x - 9)}Z")
    paint = ink or d.across([(0, "#ff6a57"), (0.30, "#ffb9a8"), (0.44, "#fff6ec"), (0.56, "#fff6ec"), (0.70, "#b4d0ff"), (1, "#5a9bff")], x, x + w)
    d.path("".join(one.d for one in first + second), paint, extra=d.clip("".join(keep)))
    return h


def draw_blinds(d: Drawing, x, y, size, slat, spread):
    """Your window from outside. Two fingers hold the slats apart at x, y, and there's an eye."""
    w, h = d.w, d.h
    warm = "#ffbf55"
    d.fill(d.glow([(0, "#ffe2a0"), (0.4, "#f0a63c"), (1, "#8a4a14")], x, y, max(w, h) * 0.9))
    lid = size * 0.52

    def bend(px, away):
        """How far a slat's edge is pushed from where it hangs: a lot beside the opening, less further off."""
        near = math.exp(-((px - x) / spread) ** 2 * 1.4)
        return near * lid * math.exp(-(abs(away) / (slat * 2.3)))

    across = max(40, round(w / 40))         # points along a slat, so a wide picture's curves stay smooth
    seen = []                               # what has to stay in view
    # Who's in there: a face in the dark, seen only through the opening.
    top, low = [], []
    steps = [x + spread * 2.3 * (i / 24 - 0.5) * 2 for i in range(25)]
    for px in steps:
        top.append((px, y - bend(px, 0)))
        low.append((px, y + bend(px, 0)))
    hole = poly(top + low[::-1])
    d.open(d.clip(hole))
    d.box(x - spread * 3, y - lid * 1.4, spread * 6, lid * 2.8, d.glow([(0, "#a8622d"), (0.5, "#6b3413"), (1, "#1d0c04")], x, y + lid * 0.1, size * 1.7, 0.7))
    ex, ey, ew, eh = x, y + lid * 0.05, size * 0.60, size * 0.27
    brow = [(ex - ew * 1.5, ey - eh * 1.55), (ex - ew * 0.5, ey - eh * 2.3), (ex + ew * 0.7, ey - eh * 2.05), (ex + ew * 1.35, ey - eh * 1.2), (ex + ew * 0.6, ey - eh * 1.6), (ex - ew * 0.5, ey - eh * 1.75)]
    d.path(curve(brow), "#1a0b04")
    almond = [(ex - ew, ey + eh * 0.12), (ex - ew * 0.55, ey - eh * 0.62), (ex + ew * 0.05, ey - eh * 0.9), (ex + ew * 0.62, ey - eh * 0.6), (ex + ew, ey + eh * 0.22), (ex + ew * 0.5, ey + eh * 0.72), (ex - ew * 0.05, ey + eh * 0.86), (ex - ew * 0.6, ey + eh * 0.62)]
    seen += almond + [(px, max(py, y - lid)) for px, py in brow]     # the opening cuts the brow off
    d.path(curve([(px, py + (eh * 0.2 if py > ey else -eh * 0.3)) for px, py in almond]), "#3a1808", extra='opacity="0.75"')
    d.path(curve(almond), "#fff3df")
    d.open(d.clip(curve(almond)))
    ir = eh * 0.98
    ix, iy = ex + ew * 0.06, ey - eh * 0.06
    d.round(ix, iy, ir, ir, d.glow([(0, "#ffd36e"), (0.45, "#c9781f"), (0.85, "#5a2a0a"), (1, "#2a1104")], ix, iy + ir * 0.3, ir * 1.1))
    for k in range(20):
        a = k * math.tau / 20
        d.path(f"M{n(ix + math.cos(a) * ir * 0.5)} {n(iy + math.sin(a) * ir * 0.5)}L{n(ix + math.cos(a) * ir * 0.88)} {n(iy + math.sin(a) * ir * 0.88)}", stroke="#4a2208", thick=ir * 0.05, extra='opacity="0.6"')
    d.round(ix, iy, ir * 0.44, ir * 0.44, "#0a0402")
    # The lights outside, in the eye.
    d.round(ix - ir * 0.36, iy - ir * 0.32, ir * 0.20, ir * 0.15, "#ff5a48")
    d.round(ix + ir * 0.30, iy - ir * 0.34, ir * 0.20, ir * 0.15, "#7fb2ff")
    d.box(ex - ew * 1.1, ey - eh * 1.2, ew * 2.2, eh * 0.62, "#1a0b04", extra='opacity="0.55" ' + d.blur(eh * 0.13))
    d.close()
    d.path(curve(almond[:5], False), stroke="#160803", thick=eh * 0.17)
    d.close()
    # The slats, from the opening up and from the opening down.
    count = int(max(y, h - y) / slat) + 3
    for way in (-1, 1):
        for k in range(count):
            away = k * slat
            face_ = slat * 0.88
            near = [(px, y + way * (away + bend(px, away))) for px in [i * w / across for i in range(across + 1)]]
            far = [(px, y + way * (away + face_ + bend(px, away + face_))) for px, _ in near]
            if way < 0:
                upper, lower = far, near
            else:
                upper, lower = near, far
            a, b = min(py for _, py in upper), max(py for _, py in lower)
            if b < -slat or a > h + slat:
                continue
            d.path(poly(upper + lower[::-1]), d.down([(0, "#3f3a3c"), (0.18, "#2a272b"), (0.7, "#17161b"), (1, "#0c0c10")], y + way * away - (face_ if way < 0 else 0), y + way * away + (0 if way < 0 else face_)))
            # Lamp light along the edge, strongest beside the opening.
            edge = lower if way < 0 else upper
            d.path("M" + "L".join(f"{n(px)} {n(py)}" for px, py in edge), stroke=d.glow([(0, "#ffe6ad"), (0.3, warm), (1, "#7a4312")], x, y, max(w, h) * 0.75), thick=max(1.2, slat * 0.045))
    # Two fingertips hooked over the lower slat. The rest of the hand is in the dark behind it.
    for px, lean, longer in ((x - size * 0.86, -10, 0.9), (x - size * 0.52, -4, 1.0)):
        fy = y + bend(px, 0)
        fw, fl = size * 0.15, size * 0.46 * longer
        turn = math.radians(lean)
        seen += [(px + cx * math.cos(turn) - cy * math.sin(turn), fy + cx * math.sin(turn) + cy * math.cos(turn))
                 for cx in (-fw, fw) for cy in (-fl * 0.5, fl * 0.9)]
        name = d.name()
        d.defs.append(f'<linearGradient id="{name}a" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#000"/><stop offset="0.42" stop-color="#fff"/></linearGradient>'
                      f'<mask id="{name}" maskUnits="userSpaceOnUse" x="{n(-fw * 2)}" y="{n(-fl)}" width="{n(fw * 4)}" height="{n(fl * 3)}"><rect x="{n(-fw * 2)}" y="{n(-fl * 0.8)}" width="{n(fw * 4)}" height="{n(fl * 2.6)}" fill="url(#{name}a)"/></mask>')
        d.open(f'transform="translate({n(px)} {n(fy)}) rotate({lean})" mask="url(#{name})"')
        shape = (f"M{n(-fw * 0.96)} {n(-fl * 0.8)}C{n(-fw * 1.1)} {n(-fl * 0.1)} {n(-fw * 0.98)} {n(fl * 0.3)} {n(-fw * 0.92)} {n(fl * 0.55)}"
                 f"C{n(-fw * 0.8)} {n(fl * 0.98)} {n(fw * 0.8)} {n(fl * 0.98)} {n(fw * 0.92)} {n(fl * 0.55)}C{n(fw * 0.98)} {n(fl * 0.3)} {n(fw * 1.1)} {n(-fl * 0.1)} {n(fw * 0.96)} {n(-fl * 0.8)}Z")
        d.path(shape, "#0a0402", extra=f'opacity="0.6" transform="translate({n(fw * 0.22)} {n(fw * 0.32)})" ' + d.blur(fw * 0.25))
        d.path(shape, d.across([(0, "#7a3a1f"), (0.3, "#b06a38"), (0.6, "#a05c2e"), (1, "#4d2412")], -fw, fw))
        d.path(f"M{n(-fw * 0.6)} {n(fl * 0.0)}h{n(fw * 1.2)}", stroke="#5e2d14", thick=fw * 0.09, extra='opacity="0.8"')
        nail = (f"M{n(-fw * 0.56)} {n(fl * 0.36)}C{n(-fw * 0.56)} {n(fl * 0.24)} {n(fw * 0.56)} {n(fl * 0.24)} {n(fw * 0.56)} {n(fl * 0.36)}"
                f"L{n(fw * 0.54)} {n(fl * 0.6)}C{n(fw * 0.44)} {n(fl * 0.84)} {n(-fw * 0.44)} {n(fl * 0.84)} {n(-fw * 0.54)} {n(fl * 0.6)}Z")
        d.path(nail, "#d99a6c")
        d.path(f"M{n(-fw * 0.3)} {n(fl * 0.38)}V{n(fl * 0.6)}", stroke="#ffe3c4", thick=fw * 0.12, extra='opacity="0.6"')
        d.close()
    d.seen_at = (min(px for px, _ in seen), min(py for _, py in seen), max(px for px, _ in seen), max(py for _, py in seen))


def police_lights(d: Drawing, strength=0.62, blue=None):
    """Red from the left and blue from the right, over whatever is there."""
    blue = strength if blue is None else blue
    w, h = d.w, d.h
    d.fill(d.glow([(0, RED, strength), (0.55, RED, strength * 0.45), (1, RED, 0)], -w * 0.04, h * 0.62, w * 0.62))
    d.fill(d.glow([(0, BLUE, blue), (0.55, BLUE, blue * 0.45), (1, BLUE, 0)], w * 1.04, h * 0.42, w * 0.62))


def cords(d: Drawing, places, solid=1.0):
    """The two cords every blind has, at these fractions of the width."""
    w, h, u = d.w, d.h, d.unit
    for cord in places:
        d.path(f"M{n(w * cord)} 0V{h}", stroke="#0a0a0d", thick=3 * u, extra=f'opacity="{0.8 * solid:.2g}"')
        d.path(f"M{n(w * cord - 0.8 * u)} 0V{h}", stroke="#8d8890", thick=0.9 * u, extra=f'opacity="{0.5 * solid:.2g}"')


def scene_blinds(d: Drawing, kind):
    w, h, u = d.w, d.h, d.unit

    def height():
        """How tall the name is for each pixel of its width. The hero and the background never ask: they have none."""
        return logo_blinds(Drawing(1, 1, ""), 0, 0, 1000) / 1000

    if kind == "small":
        d.fill("#0b0b0f")
        slat = h / 7
        for k in range(8):
            d.box(0, k * slat, w, slat * 0.9, d.down([(0, "#26242a"), (1, "#0d0d11")], k * slat, (k + 0.9) * slat))
        d.fill("#08080b", 'opacity="0.62"')
        police_lights(d, 0.42)
        wide = min(w * 0.94, h * 0.88 / height())
        d.name_at = ((w - wide) / 2, (h - wide * height()) / 2, wide)
        logo_blinds(d, *d.name_at)
        return
    if kind == "page-background":
        # The store page's words go on top of this, so it stays dark: closed blinds, and no one there.
        d.fill("#0b0b0f")
        slat = h / 12
        for k in range(12):
            top = k * slat
            d.box(0, top, w, slat * 0.9, d.down([(0, "#2a272d"), (1, "#0e0e12")], top, top + slat * 0.9))
            d.box(0, top + slat * 0.9 - 1.2 * u, w, 1.2 * u, d.across([(0, "#ffbf55", 0.1), (0.5, "#ffbf55", 0.5), (1, "#ffbf55", 0.1)]))
        police_lights(d, 0.34)
        cords(d, (0.085, 0.915), 0.7)
        d.fill(d.down([(0, "#07070a", 0.1), (0.55, "#07070a", 0.45), (1, "#07070a", 0.92)]))
        return
    x, y, size, slat, spread = {"main": (w * 0.5, h * 0.27, h * 0.265, h * 0.083, h * 0.40), "header": (w * 0.795, h * 0.47, h * 0.29, h * 0.112, h * 0.40),
                                "vertical": (w * 0.5, h * 0.335, w * 0.27, h * 0.062, w * 0.38), "library-capsule": (w * 0.5, h * 0.36, w * 0.29, h * 0.06, w * 0.39),
                                # A little right of the middle and above it, so the eye and fingers together sit in the middle.
                                "library-hero": (w * 0.5 + 30, h * 0.5 - 42, 250.0, 84.0, 390.0)}[kind]
    draw_blinds(d, x, y, size, slat, spread)
    if kind == "library-hero":
        # No name: Steam lays the logo over this picture itself. Darker at the bottom, where the library page begins.
        police_lights(d, 0.62)
        cords(d, (0.14, 0.86))
        d.fill(d.down([(0.6, "#07070a", 0), (1, "#07070a", 0.8)]))
        return
    # Darker where the name goes. It can't be a box, or it looks like one.
    d.fill(d.across([(0, "#07070a", 0.9), (0.5, "#07070a", 0.82), (0.72, "#07070a", 0)]) if kind == "header" else d.down([(0.42, "#07070a", 0), (0.66, "#07070a", 0.84), (1, "#07070a", 0.93)]))
    police_lights(d, blue=0.36 if kind == "header" else None)     # on the header the eye is on the blue side
    cords(d, {"main": (0.12, 0.88), "header": (0.018, 0.615), "vertical": (0.035, 0.965), "library-capsule": (0.035, 0.965)}[kind])
    wide = {"main": w * 0.62, "header": w * 0.55, "vertical": w * 0.86, "library-capsule": w * 0.88}[kind]
    tall = wide * height()
    lx = w * 0.04 if kind == "header" else (w - wide) / 2
    ly = {"main": h * 0.955 - tall, "header": (h - tall) / 2, "vertical": h * 0.94 - tall, "library-capsule": h * 0.93 - tall}[kind]
    logo_blinds(d, lx, ly, wide)


def icon_blinds(d: Drawing):
    s = d.w
    draw_blinds(d, s * 0.5, s * 0.5, s * 0.52, s * 0.17, s * 0.62)
    police_lights(d, 0.7)


# ---------------------------------------------------------------------------
# All four
# ---------------------------------------------------------------------------

def folder_of(idea) -> Path:
    """Where an idea's vector files go. Its picture to look at is beside the folder, with the same name."""
    return OUT / idea if idea == CHOSEN else OUT / NOT_CHOSEN / idea

IDEAS = {
    "peephole": ("The peephole", logo_peephole, scene_peephole, icon_peephole, {"lens": False}),
    "chain": ("The chain", logo_chain, scene_chain, icon_chain, {"colors": False}),
    "case-file": ("The case file", logo_case, scene_case, icon_case, {"paper": None, "red": PAPER}),
    "blinds": ("The blinds", logo_blinds, scene_blinds, icon_blinds, {"ink": PAPER}),
}


def draw(idea) -> dict[str, Drawing]:
    called, logo, scene, icon, plain = IDEAS[idea]
    out = {}
    tall = logo(Drawing(LOGO_WIDE, LOGO_WIDE, ""), 0, 0, LOGO_WIDE)
    # A small margin, because round letters stand a little taller than flat ones.
    edge = 12
    out["logo"] = d = Drawing(LOGO_WIDE, math.ceil(tall * (1 - 2 * edge / LOGO_WIDE)) + 2 * edge, f"Felonious Activity: {called.lower()}, the logo on its own")
    logo(d, edge, edge, LOGO_WIDE - 2 * edge)
    out["logo-one-color"] = d = Drawing(LOGO_WIDE, d.h, f"Felonious Activity: {called.lower()}, the logo in one color")
    logo(d, edge, edge, LOGO_WIDE - 2 * edge, **plain)
    out["icon"] = d = Drawing(ICON, ICON, f"Felonious Activity: {called.lower()}, the icon")
    icon(d)
    for kind, (w, h) in {**CAPSULES, **(LIBRARY if idea == CHOSEN else {})}.items():
        what = kind.replace("-", " ") if kind in LIBRARY else f"{kind} capsule"
        out[kind] = d = Drawing(w, h, f"Felonious Activity: {called.lower()}, Steam's {what}, {w} x {h}")
        scene(d, kind)
        d.grain(0.05 if kind in ("small", "page-background") else 0.10)
    return out


# ---------------------------------------------------------------------------
# PNGs, measuring, and the pictures to compare. A browser does the drawing.
# ---------------------------------------------------------------------------

def browser() -> str:
    for name in ("chromium", "google-chrome-stable", "google-chrome", "chrome", "/opt/pw-browsers/chromium"):
        if found := shutil.which(name):
            return found
    sys.exit("--png needs Chromium or Chrome. Install it with: sudo pacman -S chromium")


def run_browser(page: str, *options) -> str:
    """Open a page nobody sees, and return what it looks like once its script is done."""
    with tempfile.TemporaryDirectory() as folder:
        file = Path(folder) / "page.html"
        file.write_text(page, encoding="utf-8")
        command = [browser(), "--headless", "--disable-gpu", "--hide-scrollbars", "--no-first-run", "--disable-background-networking", "--disable-component-update", "--allow-file-access-from-files", "--virtual-time-budget=60000",
                   f"--user-data-dir={folder}/profile", *options, file.as_uri()]
        if os.geteuid() == 0:
            command.insert(1, "--no-sandbox")
        done = subprocess.run(command, capture_output=True, text=True, timeout=300)
    if done.returncode:
        sys.exit(f"The browser stopped with an error:\n{done.stderr[-2000:]}")
    return done.stdout


def data_url(svg: str) -> str:
    return "data:image/svg+xml;base64," + base64.b64encode(svg.encode()).decode()


# Draws each file at its size, and measures the name on the small capsule. For that it draws the name alone in the
# same place, cuts both into nine upright strips, about a letter each, and compares the letters with what's between
# them. The worst strip counts: a name is only as readable as its hardest letter.
PAINTER = """<!doctype html><body><script>
const jobs = %s, letters = %s;
const load = url => new Promise((yes, no) => { const i = new Image(); i.onload = () => yes(i); i.onerror = no; i.src = url; });
const paint = (img, w, h, back) => { const c = document.createElement('canvas'); c.width = w; c.height = h; const x = c.getContext('2d');
  x.imageSmoothingQuality = 'high'; if (back) { x.fillStyle = back; x.fillRect(0, 0, w, h); } x.drawImage(img, 0, 0, w, h); return c; };
const light = (p, i) => { const f = v => (v /= 255) <= 0.04045 ? v / 12.92 : ((v + 0.055) / 1.055) ** 2.4; return 0.2126 * f(p[i]) + 0.7152 * f(p[i + 1]) + 0.0722 * f(p[i + 2]); };
const middle = a => a.sort((x, y) => x - y)[a.length >> 1];
(async () => {
  const out = { files: {}, contrast: {} };
  for (const j of jobs) out.files[j.file] = paint(await load(j.svg), j.w, j.h, j.back).toDataURL(j.file.endsWith('.jpg') ? 'image/jpeg' : 'image/png', 0.92).split(',')[1];
  for (const m of letters) {
    const [w, h] = m.size, look = paint(await load(m.svg), w, h).getContext('2d').getImageData(0, 0, w, h).data;
    const ink = paint(await load(m.name), w, h, '#000').getContext('2d').getImageData(0, 0, w, h).data;
    const [x0, y0, x1, y1] = m.box; let worst = 99;
    for (let s = 0; s < 9; s++) {
      const on = [], off = [];
      for (let y = Math.ceil(y0); y < Math.floor(y1); y++) for (let x = Math.round(x0 + (x1 - x0) * s / 9); x < Math.round(x0 + (x1 - x0) * (s + 1) / 9); x++) {
        const i = (y * w + x) * 4, a = ink[i] / 243; if (a > 0.75) on.push(light(look, i)); else if (a < 0.25) off.push(light(look, i)); }
      if (on.length > 5 && off.length > 5) { const a = middle(on), b = middle(off); worst = Math.min(worst, (Math.max(a, b) + 0.05) / (Math.min(a, b) + 0.05)); }
    }
    out.contrast[m.idea] = worst;
  }
  document.body.innerHTML = '<pre>' + JSON.stringify(out) + '</pre>';
})();
</script></body>"""


def make_pngs(ideas) -> list[str]:
    """Every drawing as a PNG at Steam's sizes. Returns what's hard to read."""
    jobs, letters, problems = [], [], []
    for idea in ideas:
        drawings = draw(idea)
        for name, d in drawings.items():
            jobs.append({"file": f"{idea}/{name}.png", "svg": data_url(d.svg()), "w": d.w, "h": d.h})
        jobs.append({"file": f"{idea}/app-icon.jpg", "svg": data_url(drawings["icon"].svg()), "w": 184, "h": 184, "back": "#000"})
        jobs.append({"file": f"{idea}/smallest.png", "svg": data_url(drawings["small"].svg()), "w": SMALLEST[0], "h": SMALLEST[1]})
        small, (w, h) = drawings["small"], SMALLEST
        x, y, wide = small.name_at
        alone = Drawing(small.w, small.h, "The name alone, to measure it")
        tall = IDEAS[idea][1](alone, x, y, wide, **IDEAS[idea][4])
        s = w / small.w
        letters.append({"idea": idea, "svg": data_url(small.svg()), "name": data_url(alone.svg()), "size": [w, h], "box": [x * s, y * s, (x + wide) * s, (y + tall) * s]})
    page = run_browser(PAINTER % (json.dumps(jobs), json.dumps(letters)), "--dump-dom")
    found = re.search(r"<pre>(.*?)</pre>", page, re.S)
    if not found:
        sys.exit("The browser didn't finish drawing the PNGs. Run it again, and if it happens twice, tell Claude.")
    made = json.loads(found[1])
    for file, picture in made["files"].items():
        path = PNGS / file
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(base64.b64decode(picture))
    print(f"Made {len(made['files'])} pictures in {PNGS.relative_to(ROOT)}/.")
    for idea, contrast in made["contrast"].items():
        print(f"  {IDEAS[idea][0]}: at {SMALLEST[0]} x {SMALLEST[1]}, its hardest letter has a contrast of {contrast:.1f}.")
        if contrast < READABLE:
            problems.append(f"The name on {idea}/small.svg is hard to read at {SMALLEST[0]} x {SMALLEST[1]}: a contrast of {contrast:.1f}, and {READABLE} is the least.")
    return problems


LOOK = f"""<!doctype html><style>
@font-face {{ font-family: Inter; src: url({(UI_FONTS / 'Inter-Regular.ttf').as_uri()}); }}
@font-face {{ font-family: Inter; font-weight: 700; src: url({(UI_FONTS / 'Inter-Bold.ttf').as_uri()}); }}
* {{ box-sizing: border-box; }} body {{ margin: 0; width: 1080px; padding: 44px 40px 48px; background: {NIGHT}; color: {PAPER}; font: 32px/1.35 Inter; }}
h1 {{ font-size: 60px; margin: 0 0 8px; line-height: 1.1; }} h2 {{ font-size: 44px; margin: 0; line-height: 1.2; }} p {{ margin: 0; color: #a7adb6; }} b {{ color: {AMBER}; }}
img {{ display: block; }} .row {{ display: flex; gap: 28px; }} .label {{ margin: 34px 0 12px; font-size: 28px; }}
.tag {{ display: inline-block; vertical-align: middle; margin-left: 18px; padding: 2px 16px; border-radius: 30px; border: 2px solid #a7adb6; color: #a7adb6; font: 700 24px/1.4 Inter; }}
.tag.picked {{ border-color: {AMBER}; background: {AMBER}; color: {NIGHT}; }}
</style>"""

# One line each, for the pictures. The longer version is in docs/marketing/logo-and-capsules.md.
SAYS = {
    "peephole": "You, looking out. Somebody is about to knock.",
    "chain": "The door between you, as far as it goes.",
    "case-file": "What they have on you so far.",
    "blinds": "Them, looking in. You, looking back.",
}


def picture(path: Path, body: str, height: int):
    run_browser(LOOK + body, f"--window-size=1080,{height}", f"--screenshot={path}", "--force-device-scale-factor=1")
    print(f"Made {path.relative_to(ROOT)}.")


def tag(idea) -> str:
    return '<span class="tag picked">Picked</span>' if idea == CHOSEN else '<span class="tag">Not chosen</span>'


def library_part(at) -> str:
    """The three pictures only the chosen logo has. The dashed box on the hero is the part Steam never crops."""
    w, h = LIBRARY["library-hero"]
    shown = 1000 / w
    safe = (f"position:absolute;left:{(w - SAFE[0]) / 2 * shown:.0f}px;top:{(h - SAFE[1]) / 2 * shown:.0f}px;"
            f"width:{SAFE[0] * shown:.0f}px;height:{SAFE[1] * shown:.0f}px;border:2px dashed {PAPER};opacity:0.65")
    return (f'<h2 style="margin:56px 0 0">In the library, and behind the page</h2>'
            f'<p class="label" style="margin:18px 0 12px">Library hero: no words. The dashed box is never cropped</p>'
            f'<div style="position:relative"><img src="{at(CHOSEN, "library-hero.png")}" width="1000"><div style="{safe}"></div></div>'
            f'<div class="row" style="margin-top:28px"><div><img src="{at(CHOSEN, "library-capsule.png")}" width="360"><p class="label" style="margin-top:14px">Library capsule</p></div>'
            f'<div><img src="{at(CHOSEN, "page-background.png")}" width="612" style="outline:1px solid #3a3d42"><p class="label" style="margin-top:14px">Behind the store page: quiet,<br>so the words on it read</p></div></div>')


def make_pictures(ideas):
    """What to look at on a phone: all of them together, then a page for each."""
    pages = []
    at = lambda idea, name: (PNGS / idea / name).as_uri()
    number = {idea: k + 1 for k, idea in enumerate(IDEAS)}
    if len(ideas) == len(IDEAS):
        parts = [f"<h1>{number[CHOSEN]}, {IDEAS[CHOSEN][0].lower()}, is the logo</h1><p>The other three weren't chosen. They're kept. All drafts.</p>"]
        for idea in IDEAS:
            parts.append(f'<div style="margin-top:38px"><h2><b>{number[idea]}</b>&ensp;{IDEAS[idea][0]}{tag(idea)}</h2><p style="margin:2px 0 14px">{SAYS[idea]}</p><img src="{at(idea, "header.png")}" width="1000"></div>')
        parts.append('<p class="label">In a list, at the smallest size Steam uses, a little enlarged:</p><div class="row" style="flex-wrap:wrap;gap:20px">')
        parts += [f'<img src="{at(idea, "smallest.png")}" width="235">' for idea in IDEAS]
        pages.append((OUT / "compare.png", "".join(parts) + "</div>", 2850))
    for idea in ideas:
        body = (f'<h1><b>{number[idea]}</b>&ensp;{IDEAS[idea][0]}{tag(idea)}</h1><p>{SAYS[idea]}</p>'
                f'<img src="{at(idea, "main.png")}" width="1000" style="margin-top:28px">'
                f'<div class="row" style="margin-top:28px"><img src="{at(idea, "vertical.png")}" width="560"><div style="position:relative">'
                f'<img src="{at(idea, "logo.png")}" width="350"><p class="label" style="margin-top:14px">The logo alone</p>'
                f'<img src="{at(idea, "logo-one-color.png")}" width="180"><p class="label" style="margin-top:14px">In one color</p>'
                f'<div style="position:absolute;bottom:0"><p class="label" style="margin:0 0 12px">Wide, for the page</p><img src="{at(idea, "header.png")}" width="412"></div></div></div>'
                f'<div class="row" style="margin-top:28px;align-items:flex-end"><img src="{at(idea, "small.png")}" width="462"><img src="{at(idea, "icon.png")}" width="174"><img src="{at(idea, "app-icon.jpg")}" width="64">'
                f'<img src="{at(idea, "smallest.png")}" width="216"></div>'
                '<p class="label" style="margin-top:14px">For lists, the icon big and small, and the smallest size Steam uses</p>')
        if idea == CHOSEN:
            body += library_part(at)
        pages.append((folder_of(idea).with_suffix(".png"), body, 2870 if idea == CHOSEN else 1765))
    with ThreadPoolExecutor() as pool:
        list(pool.map(lambda page: picture(*page), pages))


def main() -> int:
    asked = [a for a in sys.argv[1:] if a != "--png"]
    if wrong := [a for a in asked if a not in IDEAS]:
        sys.exit(f"There's no idea called {wrong[0]}. The ideas: {', '.join(IDEAS)}.")
    ideas = [idea for idea in IDEAS if idea in asked or not asked]
    for idea in ideas:
        folder = folder_of(idea)
        folder.mkdir(parents=True, exist_ok=True)
        for name, drawing in draw(idea).items():
            (folder / f"{name}.svg").write_text(drawing.svg(), encoding="utf-8")
        print(f"Drew {folder.relative_to(ROOT)}/: " + ", ".join(sorted(p.stem for p in folder.glob("*.svg"))))
    if "--png" not in sys.argv:
        return 0
    problems = make_pngs(ideas)
    make_pictures(ideas)
    for problem in problems:
        print(f"  ✗ {problem}")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
