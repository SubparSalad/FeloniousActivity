#!/usr/bin/env python3
"""Draw version one's interface icons from code, for free.

Every icon is a few simple shapes (discs, rounded boxes, thick lines) on a
128 x 128 grid. From one description this script makes:

- a vector file in SourceArt/UI/Icons/Vector/, the original to keep;
- a PNG in SourceArt/UI/Icons/, the file to import into Unreal, because UMG's
  Image widget can't show an SVG. White on transparent, so a widget can give it
  any color with Color and Opacity;
- a contact sheet, docs/ui/icons.svg, with every icon at the sizes it's shown;
- its rows in SourceArt/asset-log.csv.

It also checks the rule in docs/settings-and-accessibility.md that nothing is
told by color alone. Icons are one flat color, so each has to be known by its
shape, even shrunk to a Steam Deck's screen. The script stops with an error if
a line gets too thin to see there, or if two icons look too much alike. It
can't tell whether an icon means the right thing: that takes eyes, and the
contact sheet is for them.

Run it from the repository root (it works in fish too):

    python Tools/make-icons.py            draw everything
    python Tools/make-icons.py --check    only check, write nothing

It needs numpy (sudo pacman -S python-numpy). How to import the icons and what
each is for: docs/ui/icons.md.
"""

from __future__ import annotations

import csv
import math
import struct
import sys
import zlib
from dataclasses import dataclass, field
from pathlib import Path
from xml.sax.saxutils import escape

try:
    import numpy as np
except ImportError:
    sys.exit("This script needs numpy. Install it with: sudo pacman -S python-numpy")

RECIPE_VERSION = "1"
RECIPE_DATE = "2026-12-22"

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "SourceArt" / "UI" / "Icons"
LOG = ROOT / "SourceArt" / "asset-log.csv"
SHEET = ROOT / "docs" / "ui" / "icons.svg"
TOOL_NAME = "Tools/make-icons.py"
LOG_FIELDS = ["File", "Kind", "Tool", "Model", "Prompt", "Settings", "Date", "Plan",
              "GenerationId", "Status", "Notes"]

GRID = 128           # Every shape below is placed on a 128 x 128 grid, y pointing down.
DECK = 0.74          # A Steam Deck shows the 1920 x 1080 design at about 74%.
MIN_LINE_PX = 1.3    # The thinnest line or gap allowed on the Deck, in its pixels.
MIN_DIFFERENCE = 10  # Two icons must differ in at least this many solid 2 x 2 pixel patches.
                     # The same dot drawn a bit smaller, or a plus drawn thicker, scores 0; a box
                     # with squarer corners scores 6. Those are the same picture to a player.


# ---------------------------------------------------------------------------
# Shapes. Each one can write itself as SVG and measure its distance to a point
# (negative inside), which is what the PNG is drawn from.
# ---------------------------------------------------------------------------

def num(value: float) -> str:
    return f"{value:.2f}".rstrip("0").rstrip(".")


@dataclass
class Disc:
    x: float
    y: float
    r: float
    stroke: float = 0  # 0 is filled; otherwise the width of the ring.

    def svg(self) -> str:
        look = f'fill="none" stroke="currentColor" stroke-width="{num(self.stroke)}"' if self.stroke else 'fill="currentColor"'
        return f'<circle cx="{num(self.x)}" cy="{num(self.y)}" r="{num(self.r)}" {look}/>'

    def distance(self, px, py):
        d = np.hypot(px - self.x, py - self.y) - self.r
        return np.abs(d) - self.stroke / 2 if self.stroke else d

    def thinnest(self) -> float:
        return self.stroke or self.r * 2


@dataclass
class Box:
    x: float
    y: float
    w: float
    h: float
    r: float
    stroke: float = 0

    def svg(self) -> str:
        look = f'fill="none" stroke="currentColor" stroke-width="{num(self.stroke)}"' if self.stroke else 'fill="currentColor"'
        return (f'<rect x="{num(self.x)}" y="{num(self.y)}" width="{num(self.w)}" height="{num(self.h)}" '
                f'rx="{num(self.r)}" {look}/>')

    def distance(self, px, py):
        qx = np.abs(px - self.x - self.w / 2) - self.w / 2 + self.r
        qy = np.abs(py - self.y - self.h / 2) - self.h / 2 + self.r
        d = np.hypot(np.maximum(qx, 0), np.maximum(qy, 0)) + np.minimum(np.maximum(qx, qy), 0) - self.r
        return np.abs(d) - self.stroke / 2 if self.stroke else d

    def thinnest(self) -> float:
        return self.stroke or min(self.w, self.h)


def to_segment(px, py, a, b):
    (ax, ay), (bx, by) = a, b
    dx, dy = bx - ax, by - ay
    t = np.clip(((px - ax) * dx + (py - ay) * dy) / (dx * dx + dy * dy), 0, 1)
    return np.hypot(px - ax - t * dx, py - ay - t * dy)


@dataclass
class Line:
    """A thick line through some points, with round ends and corners."""
    points: list
    width: float

    def svg(self) -> str:
        path = " ".join(f"{num(x)},{num(y)}" for x, y in self.points)
        return (f'<polyline points="{path}" fill="none" stroke="currentColor" stroke-width="{num(self.width)}" '
                'stroke-linecap="round" stroke-linejoin="round"/>')

    def distance(self, px, py):
        parts = [to_segment(px, py, a, b) for a, b in zip(self.points, self.points[1:])]
        return np.minimum.reduce(parts) - self.width / 2

    def thinnest(self) -> float:
        return self.width


@dataclass
class Arc:
    """Part of a circle, from one angle to another. 0 is right, 90 is down."""
    x: float
    y: float
    r: float
    start: float
    end: float
    width: float

    def at(self, angle: float) -> tuple:
        a = math.radians(angle)
        return self.x + self.r * math.cos(a), self.y + self.r * math.sin(a)

    def svg(self) -> str:
        (ax, ay), (bx, by) = self.at(self.start), self.at(self.end)
        big = int(self.end - self.start > 180)
        return (f'<path d="M{num(ax)} {num(ay)}A{num(self.r)} {num(self.r)} 0 {big} 1 {num(bx)} {num(by)}" fill="none" '
                f'stroke="currentColor" stroke-width="{num(self.width)}" stroke-linecap="round"/>')

    def distance(self, px, py):
        angle = (np.degrees(np.arctan2(py - self.y, px - self.x)) - self.start) % 360
        on_arc = np.abs(np.hypot(px - self.x, py - self.y) - self.r)
        ends = [np.hypot(px - x, py - y) for x, y in (self.at(self.start), self.at(self.end))]
        return np.where(angle <= self.end - self.start, on_arc, np.minimum(*ends)) - self.width / 2

    def thinnest(self) -> float:
        return self.width


@dataclass
class Poly:
    """A filled shape with straight sides, grown by `round` so its corners are soft."""
    points: list
    round: float = 0

    def svg(self) -> str:
        path = " ".join(f"{num(x)},{num(y)}" for x, y in self.points)
        edge = (f' stroke="currentColor" stroke-width="{num(self.round * 2)}" stroke-linejoin="round"' if self.round else "")
        return f'<polygon points="{path}" fill="currentColor"{edge}/>'

    def distance(self, px, py):
        inside = np.zeros(px.shape, bool)
        nearest = np.full(px.shape, np.inf)
        for a, b in zip(self.points, self.points[1:] + self.points[:1]):
            nearest = np.minimum(nearest, to_segment(px, py, a, b))
            if a[1] != b[1]:
                crosses = (a[1] > py) != (b[1] > py)
                inside ^= crosses & (px < (b[0] - a[0]) * (py - a[1]) / (b[1] - a[1]) + a[0])
        return np.where(inside, -nearest, nearest) - self.round

    def thinnest(self) -> float:
        xs, ys = zip(*self.points)
        return min(max(xs) - min(xs), max(ys) - min(ys)) + 2 * self.round


def dollar(x: float, y: float, scale: float = 1) -> list:
    """A $ sign, 92 tall at scale 1, drawn as lines so no font is needed."""
    r, w = 16 * scale, 11 * scale
    return [
        Arc(x, y - r, r, 90, 335, w),
        Arc(x, y + r, r, -90, 155, w),
        Line([(x, y - 2 * r - 9 * scale), (x, y - 2 * r)], w),
        Line([(x, y + 2 * r), (x, y + 2 * r + 9 * scale)], w),
    ]


# ---------------------------------------------------------------------------
# The icons
# ---------------------------------------------------------------------------

@dataclass
class Icon:
    name: str
    what: str            # What it looks like, for the asset log.
    use: str             # Where version one shows it.
    shown: int           # Its size on the 1920 x 1080 design.
    feature: str         # The build step it belongs to.
    shapes: list         # Drawn first.
    cuts: list = field(default_factory=list)   # Cut out of the shapes.
    tops: list = field(default_factory=list)   # Drawn over the cuts.
    size: int = 128      # The PNG's width and height.


STROKE = 16   # The usual line.
MOUSE = 10    # The mouse's outline.


def mouse_half(side: int) -> Poly:
    """One pressed mouse button: side -1 is the left one, 1 the right one."""
    curve = [(64 + side * 39 * math.sin(math.radians(a)), 50 - 39 * math.cos(math.radians(a))) for a in range(0, 91, 5)]
    return Poly(curve + [(64 + side * 39, 60), (64, 60)], 4)


def mouse_buttons() -> list:
    return [Box(25, 11, 78, 106, 39, MOUSE), Line([(25, 60), (103, 60)], MOUSE), Line([(64, 11), (64, 60)], MOUSE)]


ICONS = [
    Icon("T_Icon_Texts", "A speech bubble with three dots", "Phone home page, the Texts app", 64,
         "11. The phone buzzes with orders (#22)",
         [Box(8, 14, 112, 80, 22), Poly([(30, 88), (30, 114), (58, 88)], 4)],
         [Disc(37, 54, 8.5), Disc(64, 54, 8.5), Disc(91, 54, 8.5)], size=256),
    Icon("T_Icon_Price", "A hanging price tag with a $", "Phone home page, the Price app", 64,
         "13. Your price and one line of haggling (#270)",
         [Poly([(44, 12), (84, 12), (106, 36), (106, 116), (22, 116), (22, 36)], 7)],
         [Disc(64, 25, 7.5)] + dollar(64, 77, 0.75), size=256),
    Icon("T_Icon_Back", "An arrowhead pointing left", "Phone, back to the list; Settings, the choice before", 28,
         "11. The phone buzzes with orders (#22)", [Line([(82, 22), (40, 64), (82, 106)], STROKE)]),
    Icon("T_Icon_Forward", "An arrowhead pointing right", "Settings, the next choice", 28,
         "16. End the day (#230)", [Line([(46, 22), (88, 64), (46, 106)], STROKE)]),
    Icon("T_Icon_Check", "A check mark", "Saved; the bag size you picked; an order that sold", 24,
         "9. The scale and the bags (#68)", [Line([(18, 68), (48, 98), (110, 34)], STROKE)]),
    Icon("T_Icon_Cross", "An X", "An order that was declined, missed or walked away", 24,
         "11. The phone buzzes with orders (#22)",
         [Line([(28, 28), (100, 100)], STROKE), Line([(100, 28), (28, 100)], STROKE)]),
    Icon("T_Icon_Alert", "A triangle with an exclamation mark", "A refused name; the reason something can't be used", 24,
         "2. Pick up and use (#195)", [Poly([(64, 20), (112, 106), (16, 106)], 10)],
         [Line([(64, 46), (64, 74)], 13), Disc(64, 95, 7.5)]),
    Icon("T_Icon_Plus", "A plus sign", "Phone, price up a step", 28, "13. Your price and one line of haggling (#270)",
         [Line([(64, 20), (64, 108)], STROKE), Line([(20, 64), (108, 64)], STROKE)]),
    Icon("T_Icon_Minus", "A minus sign", "Phone, price down a step", 28, "13. Your price and one line of haggling (#270)",
         [Line([(20, 64), (108, 64)], STROKE)]),
    Icon("T_Icon_Dot", "A filled circle", "The aiming dot; the unread badge; the week's dots", 24,
         "2. Pick up and use (#195)", [Disc(64, 64, 60)]),
    Icon("T_Icon_Ring", "A thin ring", "Around today in the week's dots", 36, "16. End the day (#230)",
         [Disc(64, 64, 58, 8)]),
    Icon("T_Icon_HoldRing", "A thick ring", "Fills while a key is held; the aiming dot when something is in reach", 40,
         "2. Pick up and use (#195)", [Disc(64, 64, 54, STROKE)]),
    Icon("T_Icon_RentDay", "A filled circle with a $ cut out of it", "Rent day in the week's dots", 32,
         "15. Weekly rent (#275)", [Disc(64, 64, 60)], dollar(64, 64)),
    Icon("T_Icon_Handful", "A heap of buds in a cupped hand", "Scale, the biggest grab", 28,
         "9. The scale and the bags (#68)",
         [Arc(64, 58, 48, 0, 180, 15), Disc(64, 25, 15), Disc(43, 52, 15), Disc(85, 52, 15), Disc(64, 76, 14)]),
    Icon("T_Icon_Pinch", "Two fingertips closing on one bud", "Scale, the middle grab", 28,
         "9. The scale and the bags (#68)",
         [Line([(44, 18), (20, 50), (27, 90)], 22), Line([(84, 18), (108, 50), (101, 90)], 22), Disc(64, 90, 17)]),
    Icon("T_Icon_Crumb", "Three loose crumbs", "Scale, the smallest grab", 28, "9. The scale and the bags (#68)",
         [Poly([(48, 32), (74, 24), (84, 48), (60, 60)], 6), Poly([(18, 80), (36, 75), (39, 93), (23, 97)], 5),
          Poly([(86, 82), (102, 87), (97, 103), (81, 98)], 5)]),
    Icon("T_Key_LMB", "A mouse with its left button filled", "Use what you hold; add buds to the pan", 34,
         "2. Pick up and use (#195)", mouse_buttons() + [mouse_half(-1)]),
    Icon("T_Key_RMB", "A mouse with its right button filled", "Take buds back from the pan", 34,
         "9. The scale and the bags (#68)", mouse_buttons() + [mouse_half(1)]),
    Icon("T_Key_Wheel", "A mouse with its wheel and up and down arrows", "Lamp height; grab size; price", 34,
         "7. The lamp and its height (#269)",
         [Box(25, 11, 78, 106, 39, MOUSE), Line([(64, 57), (64, 71)], 20),
          Poly([(64, 26), (76, 38), (52, 38)], 3), Poly([(64, 102), (76, 90), (52, 90)], 3)]),
    Icon("T_Key_Mouse", "A mouse with an arrow on each side", "Look around, on the pause screen", 34,
         "2. Pick up and use (#195)",
         [Box(41, 31, 46, 66, 23, MOUSE), Line([(64, 48), (64, 56)], 10),
          Poly([(64, 6), (75, 16), (53, 16)], 3), Poly([(64, 122), (75, 112), (53, 112)], 3),
          Poly([(8, 64), (20, 51), (20, 77)], 3), Poly([(120, 64), (108, 51), (108, 77)], 3)]),
]


# ---------------------------------------------------------------------------
# Drawing
# ---------------------------------------------------------------------------

def coverage(icon: Icon, size: int, oversample: int = 4) -> np.ndarray:
    """How much of each pixel the icon covers, from 0 to 1."""
    n = size * oversample
    step = GRID / n
    axis = (np.arange(n) + 0.5) * step
    px, py = np.meshgrid(axis, axis)

    def layer(shapes):
        if not shapes:
            return np.zeros((n, n))
        d = np.minimum.reduce([s.distance(px, py) for s in shapes])
        return np.clip(0.5 - d / step, 0, 1)

    fine = np.maximum(layer(icon.shapes) * (1 - layer(icon.cuts)), layer(icon.tops))
    return fine.reshape(size, oversample, size, oversample).mean(axis=(1, 3))


def png_bytes(alpha: np.ndarray) -> bytes:
    """White everywhere, with the icon only in the alpha, so no dark edge shows when Unreal shrinks it."""
    size = alpha.shape[0]
    pixels = np.full((size, size, 4), 255, np.uint8)
    pixels[..., 3] = np.round(alpha * 255)
    raw = b"".join(b"\0" + row.tobytes() for row in pixels)

    def chunk(kind: bytes, data: bytes) -> bytes:
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))

    header = struct.pack(">IIBBBBB", size, size, 8, 6, 0, 0, 0)
    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", header) + chunk(b"sRGB", b"\0")
            + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))


def png_pixels(data: bytes) -> bytes:
    """The unpacked pixels of a PNG this script wrote."""
    at, packed = 8, b""
    while at < len(data):
        length = struct.unpack(">I", data[at:at + 4])[0]
        if data[at + 4:at + 8] == b"IDAT":
            packed += data[at + 8:at + 8 + length]
        at += length + 12
    return zlib.decompress(packed) if packed else b""


def write_png(path: Path, data: bytes) -> None:
    """Different versions of zlib pack the same picture differently, so a file is only
    replaced when its picture changed. That keeps Git LFS from storing copies."""
    if path.exists():
        old = path.read_bytes()
        if old[:8] == data[:8] and png_pixels(old) == png_pixels(data):
            return
    path.write_bytes(data)


def drawing(icon: Icon) -> str:
    """The icon's shapes as SVG, in whatever color surrounds them."""
    out = "".join(s.svg() for s in icon.shapes)
    if icon.cuts:
        cuts = "".join(s.svg() for s in icon.cuts)
        out = (f'<mask id="{icon.name}_Cut" maskUnits="userSpaceOnUse" x="0" y="0" width="{GRID}" height="{GRID}">'
               f'<rect width="{GRID}" height="{GRID}" fill="#fff"/><g color="#000">{cuts}</g></mask>'
               f'<g mask="url(#{icon.name}_Cut)">{out}</g>')
    return out + "".join(s.svg() for s in icon.tops)


def vector_file(icon: Icon) -> str:
    return (f'<svg xmlns="http://www.w3.org/2000/svg" width="{GRID}" height="{GRID}" viewBox="0 0 {GRID} {GRID}" color="#fff">\n'
            f"<title>{escape(icon.what)}</title>\n{drawing(icon)}\n</svg>\n")


# ---------------------------------------------------------------------------
# The shape check
# ---------------------------------------------------------------------------

def difference(a: np.ndarray, b: np.ndarray) -> int:
    """How many solid 2 x 2 pixel patches differ, at the best fit within one pixel.

    Counting patches skips the thin rim of difference that a slightly bigger or
    softer copy of the same shape leaves, which nobody notices."""
    counts = []
    for dx in (-1, 0, 1):
        for dy in (-1, 0, 1):
            off = np.abs(a - np.roll(b, (dy, dx), (0, 1))) > 0.5
            counts.append(int((off[:-1, :-1] & off[1:, :-1] & off[:-1, 1:] & off[1:, 1:]).sum()))
    return min(counts)


def check() -> list[str]:
    problems = []
    for icon in ICONS:
        thinnest = min(s.thinnest() for s in icon.shapes + icon.cuts + icon.tops) * icon.shown * DECK / GRID
        if thinnest < MIN_LINE_PX:
            problems.append(f"{icon.name}: its thinnest part is {thinnest:.2f} px on a Steam Deck, under {MIN_LINE_PX}.")
        full = coverage(icon, GRID)
        if max(full[0].max(), full[-1].max(), full[:, 0].max(), full[:, -1].max()) > 0:
            problems.append(f"{icon.name}: it touches the edge of its picture, so it would look cut off.")
    pairs = []
    for i, a in enumerate(ICONS):
        for b in ICONS[i + 1:]:
            size = round(max(a.shown, b.shown) * DECK)
            apart = difference(coverage(a, size), coverage(b, size))
            pairs.append((apart, size, a.name, b.name))
            if apart < MIN_DIFFERENCE:
                problems.append(f"{a.name} and {b.name} look too alike at {size} px: "
                                f"{apart} patches differ, under {MIN_DIFFERENCE}.")
    print("The closest pairs at Steam Deck size, in 2 x 2 pixel patches that differ:")
    for apart, size, a, b in sorted(pairs)[:5]:
        print(f"  {apart:3}  {a} and {b}, at {size} px")
    return problems


# ---------------------------------------------------------------------------
# The contact sheet
# ---------------------------------------------------------------------------

FONT = "Inter, 'Segoe UI', Roboto, 'Noto Sans', sans-serif"
INK, PANEL, BUTTON, LINE = "#0d0e10", "#17191d", "#2a2e35", "#5c636e"
TEXT, DIM, FAINT, FOCUS, GOOD, BAD = "#f3f1ec", "#a7adb6", "#9299a6", "#f2b134", "#6fb7e9", "#e8836b"


def words(x, y, s, size=20, fill=TEXT, weight=400, anchor="start"):
    return (f'<text x="{num(x)}" y="{num(y)}" font-size="{size}" font-weight="{weight}" fill="{fill}" '
            f'text-anchor="{anchor}">{escape(s)}</text>')


def place(name, x, y, size, color=TEXT):
    return f'<use href="#{name}" x="{num(x)}" y="{num(y)}" width="{num(size)}" height="{num(size)}" color="{color}"/>'


def in_use(x: float, y: float) -> str:
    """The icons in the places the screens show them, at their real size."""
    out = []
    # The look-at prompt, and what holding a key does.
    out += [f'<rect x="{x}" y="{y}" width="150" height="50" rx="10" fill="{INK}"/>',
            place("T_Key_LMB", x + 12, y + 8, 34), words(x + 56, y + 33, "Pour", 24)]
    out += [place("T_Icon_Dot", x + 195, y + 20, 10), place("T_Icon_HoldRing", x + 229, y + 14, 22),
            place("T_Icon_HoldRing", x + 270, y + 5, 40, FOCUS)]
    # A greyed reason, an order's end and the save.
    out += [place("T_Icon_Alert", x, y + 74, 24, FAINT), words(x + 34, y + 94, "Needs soil first", 22, FAINT)]
    out += [place("T_Icon_Check", x, y + 114, 24, GOOD), words(x + 34, y + 134, "Sold", 22),
            place("T_Icon_Cross", x + 120, y + 114, 24, BAD), words(x + 154, y + 134, "Missed", 22)]
    # The phone's two apps, with an unread badge.
    for i, (name, label) in enumerate((("T_Icon_Texts", "Texts"), ("T_Icon_Price", "Price"))):
        ax = x + 350 + i * 144
        out += [f'<rect x="{ax}" y="{y}" width="120" height="120" rx="26" fill="{BUTTON}" stroke="{LINE}" stroke-width="2"/>',
                place(name, ax + 28, y + 14, 64), words(ax + 60, y + 106, label, 20, TEXT, 600, "middle")]
    out += [place("T_Icon_Dot", x + 446, y - 8, 32, FOCUS), words(x + 462, y + 15, "1", 20, INK, 700, "middle")]
    # The scale's grab sizes.
    for i, (name, label) in enumerate((("T_Icon_Handful", "Handful"), ("T_Icon_Pinch", "Pinch"), ("T_Icon_Crumb", "Crumb"))):
        gx, on = x + 660 + i * 152, i == 1
        out += [f'<rect x="{gx}" y="{y}" width="140" height="56" rx="10" fill="{BUTTON}" stroke="{FOCUS if on else LINE}" '
                f'stroke-width="{4 if on else 2}"/>',
                place(name, gx + 12, y + 14, 28, TEXT if on else DIM), words(gx + 48, y + 35, label, 20, TEXT if on else DIM, 600)]
    # The week, with today ringed and rent day marked.
    for i in range(7):
        cx, cy = x + 676 + i * 44, y + 102
        if i == 6:
            out.append(place("T_Icon_RentDay", cx - 16, cy - 16, 32, FOCUS))
        else:
            out.append(place("T_Icon_Dot", cx - 12, cy - 12, 24, LINE if i > 3 else "#3a3f47"))
        if i == 3:
            out.append(place("T_Icon_Ring", cx - 18, cy - 18, 36))
    # A setting's choice and the price buttons.
    out += [place("T_Icon_Back", x + 1170, y + 14, 28), words(x + 1290, y + 36, "Hold", 24, TEXT, 600, "middle"),
            place("T_Icon_Forward", x + 1382, y + 14, 28)]
    for i, name in enumerate(("T_Icon_Minus", "T_Icon_Plus")):
        bx = x + 1170 + i * 150
        out += [f'<rect x="{bx}" y="{y + 72}" width="90" height="64" rx="10" fill="{BUTTON}" stroke="{LINE}" stroke-width="2"/>',
                place(name, bx + 31, y + 90, 28)]
    return "".join(out)


def contact_sheet() -> str:
    cols, cell_w, cell_h, left, top = 5, 300, 236, 40, 130
    rows = math.ceil(len(ICONS) / cols)
    strip = top + rows * cell_h + 40
    width, height = left * 2 + cols * cell_w, strip + 480
    out = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" height="{height}" viewBox="0 0 {width} {height}" '
           f'font-family="{FONT}">',
           "<title>Every version one icon, large, at its real size and at Steam Deck size</title>", "<defs>",
           '<filter id="Gray" color-interpolation-filters="sRGB"><feColorMatrix type="saturate" values="0"/></filter>']
    out += [f'<symbol id="{i.name}" viewBox="0 0 {GRID} {GRID}">{drawing(i)}</symbol>' for i in ICONS]
    out += ["</defs>", f'<rect width="{width}" height="{height}" fill="{INK}"/>',
            words(left, 62, "Version one's icons", 36, TEXT, 700),
            words(left, 98, "Large, then at its size on a 1080p screen, then at its size on a Steam Deck.", 20, DIM)]
    for n, icon in enumerate(ICONS):
        x, y = left + n % cols * cell_w, top + n // cols * cell_h
        out.append(f'<rect x="{x}" y="{y}" width="{cell_w - 16}" height="{cell_h - 16}" rx="12" fill="{PANEL}"/>')
        out.append(place(icon.name, x + 20, y + 20, 112))
        out.append(place(icon.name, x + 142 + (64 - icon.shown) / 2, y + 76 - icon.shown / 2, icon.shown))
        out.append(place(icon.name, x + 222 + (64 - icon.shown) * DECK / 2, y + 76 - icon.shown * DECK / 2, icon.shown * DECK))
        out.append(words(x + 20, y + 166, icon.name, 20, TEXT, 600))
        out.append(words(x + 20, y + 196, f"{icon.shown} px, {icon.shown * DECK:.0f} on a Deck", 20, DIM))
    out += [words(left, strip + 20, "In use, in the game's colors", 24, TEXT, 700), in_use(left, strip + 50),
            words(left, strip + 250, "The same with no color at all: every icon still has to say the same thing", 24, TEXT, 700),
            f'<g filter="url(#Gray)">{in_use(left, strip + 280)}</g>', "</svg>"]
    return "\n".join(out) + "\n"


# ---------------------------------------------------------------------------

def update_asset_log() -> None:
    rows = [{
        "File": f"SourceArt/UI/Icons/{icon.name}.png",
        "Kind": "Icon",
        "Tool": TOOL_NAME,
        "Model": "Drawn from simple shapes in code, no AI service",
        "Prompt": icon.what,
        "Settings": f"{icon.size} x {icon.size} PNG, white on transparent; vector original in Vector/{icon.name}.svg",
        "Date": RECIPE_DATE,
        "Plan": "Free",
        "GenerationId": f"recipe {RECIPE_VERSION}",
        "Status": "Placeholder",
        "Notes": icon.feature,
    } for icon in ICONS]
    with LOG.open(newline="", encoding="utf-8") as f:
        existing = [r for r in csv.DictReader(f) if r.get("Tool") != TOOL_NAME]
    with LOG.open("w", newline="", encoding="utf-8") as f:
        writer = csv.DictWriter(f, fieldnames=LOG_FIELDS, lineterminator="\n")
        writer.writeheader()
        writer.writerows(sorted(existing + rows, key=lambda r: r["File"]))


def main() -> None:
    if set(sys.argv[1:]) - {"--check"}:
        sys.exit(__doc__)
    problems = check()
    if problems:
        sys.exit("\n".join(["", *problems]))
    print(f"All {len(ICONS)} icons have lines thick enough to see and shapes that differ, down to Steam Deck size.")
    if "--check" in sys.argv:
        return
    (OUT / "Vector").mkdir(parents=True, exist_ok=True)
    for icon in ICONS:
        write_png(OUT / f"{icon.name}.png", png_bytes(coverage(icon, icon.size)))
        (OUT / "Vector" / f"{icon.name}.svg").write_text(vector_file(icon), encoding="utf-8")
    SHEET.write_text(contact_sheet(), encoding="utf-8")
    update_asset_log()
    print("Wrote them to SourceArt/UI/Icons/, the contact sheet to docs/ui/icons.svg, and SourceArt/asset-log.csv.")


if __name__ == "__main__":
    main()
