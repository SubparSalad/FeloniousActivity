#!/usr/bin/env python3
"""Check the game's colors and draw them, with its fonts, on one page.

docs/look/visual-style.csv holds every color of version one, once. This script reads it and:

- measures that each text color can be read on each background, that good, bad and "look here"
  stay apart for people who can't tell red from green, that no words sit on the bare room, that
  the pages, drawings and browser prototype in the lists below still use the same numbers, and
  that every font has a license that allows a sold game;
- draws docs/look/visual-style.svg, the sheet at the top of docs/look/visual-style.md. Things in the room
  are drawn in the color the camera should show them in, from the light in
  Tools/preview-lighting.py. Words are drawn with the real fonts in SourceArt/UI/Fonts.

Change a color in the CSV, run this from the repository root, and fix what it names:

    python3 Tools/make-style-sheet.py            check, then draw
    python3 Tools/make-style-sheet.py --check    only check, which needs nothing but Python

Drawing needs fontTools (on CachyOS: sudo pacman -S python-fonttools) and the C++ compiler
that preview-lighting.py uses.

What it isn't: a picture of the game. The shapes stand in for models, and nobody has compared
the colors with Unreal yet.
"""

from __future__ import annotations

import hashlib
import importlib.util
import math
import re
import sys
from pathlib import Path
from xml.sax.saxutils import escape

from tablekit import number_problem, read_table

ROOT = Path(__file__).resolve().parent.parent
PALETTE = ROOT / "docs" / "look" / "visual-style.csv"
SHEET = ROOT / "docs" / "look" / "visual-style.svg"
FONTS = ROOT / "SourceArt" / "UI" / "Fonts"
SCREENS = ROOT / "docs" / "guides" / "demo-screens"
ART = ROOT / "SourceArt"

OVER_ROOM = 0.88        # how solid a panel is when the room shows behind it
CAPTION_BOX = 0.75      # captions start here, and the player can change it
READABLE = 4.5          # contrast for text, from WCAG 2.2 level AA
APART = 30              # how different two colors that mean different things must look, to everybody
LEAF_APART = 18         # the same for a leaf, which also hangs or curls

DARK = ("Night", "Panel", "Card", "Glass", "Raised", "Button")
READ = ("Normal", "Quiet", "Faint", "Amber", "Good", "Bad")

# Who else writes these colors down, and which ones each has to have.
SAME_SCREEN_COLORS = {
    "Tools/make-ui-wireframes.py": (*READ, "Ink", "Paper", "Panel"),
    "Tools/make-icons.py": READ,
    "Tools/prototype/web/style.css": (*READ, "Ink", "Paper", "Panel"),
    "docs/demo/settings-and-accessibility.md": READ,
    "docs/ui/icons.md": ("Normal", "Faint", "Amber", "Good", "Bad"),
    "docs/look/visual-style.md": (*READ, "Ink", "Night", "Panel", "Paper", "Scale's digits"),
    "docs/guides/build-weeks/weeks-10-13.md": ("Scale's digits",),
}
SAME_ROOM_COLORS = {
    "docs/look/visual-style.md": ("Old cream", "Dull white", "Worn brown", "Gray-brown", "Off-white", "Healthy leaf", "Sick leaf", "Burnt tip", "Stem", "Bud",
                             "Dry soil", "Wet soil", "Scale's display"),
    "docs/level/room-lighting.md": ("Old cream", "Dull white", "Worn brown", "Gray-brown", "Off-white", "Healthy leaf", "Sick leaf", "Burnt tip"),
    "Tools/preview-lighting.py": ("Old cream", "Dull white", "Worn brown", "Gray-brown", "Healthy leaf", "Stem"),
    "Tools/meshkit.py": ("Healthy leaf", "Stem", "Bud"),
    "docs/guides/build-weeks/weeks-05-09.md": ("Healthy leaf", "Sick leaf", "Burnt tip", "Dry soil", "Wet soil"),
    "docs/guides/build-weeks/weeks-10-13.md": ("Scale's display",),
}
# Pages where every color has to be one from the list, besides all of docs/guides/demo-screens.
ONLY_OURS = ("docs/look/visual-style.md", "docs/ui/README.md", "docs/ui/icons.md", "docs/demo/settings-and-accessibility.md")
# Drawings, which may also use what the script that makes them uses for the room and the notes.
DRAWN_BY = {"docs/ui/icons.svg": "Tools/make-icons.py", "docs/ui/wireframes/*.svg": "Tools/make-ui-wireframes.py"}
# Words that lie on the title screen's dark side, which is a picture and not a panel around them.
ON_THE_SHADE = ("Tagline", "SaveTrouble")
FONT_FILES = (".ttf", ".otf", ".ttc", ".woff", ".woff2")
SELLABLE = "sil open font license"      # what a font's license has to say; add another only after reading it


# ---------------------------------------------------------------------------
# Colors
# ---------------------------------------------------------------------------

def read_palette(path: Path = PALETTE) -> dict[str, dict]:
    palette = {row["Name"]: row for row in read_table(path, "Name", rules=color_problems)}
    needed = {*DARK, *READ, "Ink", "Paper", *(name for names in (*SAME_SCREEN_COLORS.values(), *SAME_ROOM_COLORS.values()) for name in names)}
    if gone := sorted(needed - set(palette)):
        sys.exit(f"docs/look/visual-style.csv has no row for {', '.join(gone)}. Other files use {'it' if len(gone) == 1 else 'them'}, so put the row back or rename it there too.")
    return palette


def color_problems(row):
    """A color on a screen has a Hex, a paint in the room has R, G and B, and one on both has them all."""
    if (row["Hex"] or row["Group"] not in ("Room", "Plant")) and not re.fullmatch("#[0-9a-fA-F]{6}", row["Hex"]):
        yield "Hex", f'"{row["Hex"]}" isn\'t a color. It\'s a # and six digits or letters from a to f.' if row["Hex"] else "is empty."
    if any(row[c] for c in "RGB") or row["Group"] in ("Room", "Plant") or any(row["Name"] in names for names in SAME_ROOM_COLORS.values()):
        for column in "RGB":
            if trouble := number_problem(row[column]):
                yield column, trouble


def hexed(rgb) -> str:
    return "#" + "".join(f"{round(max(0, min(255, v))):02x}" for v in rgb)


def split(color) -> tuple[float, ...]:
    """#rrggbb, or three numbers from 0 to 255, as three numbers from 0 to 1."""
    if isinstance(color, str):
        return tuple(int(color[i:i + 2], 16) / 255 for i in (1, 3, 5))
    return tuple(v / 255 for v in color)


def linear(v: float) -> float:
    return v / 12.92 if v <= 0.04045 else ((v + 0.055) / 1.055) ** 2.4


def encoded(v: float) -> float:
    return 12.92 * v if v <= 0.0031308 else 1.055 * v ** (1 / 2.4) - 0.055


def light(color) -> float:
    r, g, b = (linear(v) for v in split(color))
    return 0.2126 * r + 0.7152 * g + 0.0722 * b


def contrast(a, b) -> float:
    """WCAG's contrast: 1 is the same color, 21 is black on white."""
    bright, dark = sorted((light(a), light(b)), reverse=True)
    return (bright + 0.05) / (dark + 0.05)


def over(front, back, solid: float) -> str:
    """What a see-through color looks like on top of another."""
    return hexed(255 * (f * solid + b * (1 - solid)) for f, b in zip(split(front), split(back)))


# How colors look to somebody who can't see red (protan) or green (deutan) light:
# Machado, Oliveira and Fernandes, 2009, at full strength.
EYES = {
    "deutan": ((0.367322, 0.860646, -0.227968), (0.280085, 0.672501, 0.047413), (-0.011820, 0.042940, 0.968881)),
    "protan": ((0.152286, 1.052583, -0.204868), (0.114503, 0.786281, 0.099216), (-0.003882, -0.048116, 1.051998)),
}


def seen_by(color, eyes: str | None) -> str:
    if eyes is None:
        return color if isinstance(color, str) else hexed(color)
    if eyes == "gray":
        return hexed([255 * encoded(light(color))] * 3)
    c = [linear(v) for v in split(color)]
    return hexed(255 * encoded(min(1.0, max(0.0, sum(m * v for m, v in zip(row, c))))) for row in EYES[eyes])


def lab(color) -> tuple[float, float, float]:
    r, g, b = (linear(v) for v in split(color))
    xyz = ((0.4124564 * r + 0.3575761 * g + 0.1804375 * b) / 0.95047, 0.2126729 * r + 0.7151522 * g + 0.0721750 * b,
           (0.0193339 * r + 0.1191920 * g + 0.9503041 * b) / 1.08883)
    x, y, z = (v ** (1 / 3) if v > 0.008856 else 7.787 * v + 16 / 116 for v in xyz)
    return 116 * y - 16, 500 * (x - y), 200 * (y - z)


def difference(a, b, eyes: str | None = None) -> float:
    """How far apart two colors look: about 2 is the least anybody notices, 100 is black and white."""
    return math.dist(lab(seen_by(a, eyes)), lab(seen_by(b, eyes)))


def to_everybody(a, b) -> float:
    """The difference for whoever sees the least of it."""
    return min(difference(a, b, eyes) for eyes in (None, *EYES))


# ---------------------------------------------------------------------------
# The check
# ---------------------------------------------------------------------------

def same_numbers(row: dict, text: str) -> bool:
    """The three numbers in this order, with nothing but punctuation, letters and spaces between them."""
    parts = [rf"(?<![\d.]){re.escape(f'{float(row[c]):g}')}(?:\.0+|0*)(?![\d.]*\d)" for c in "RGB"]
    return re.search(r"[^\d\n]{1,12}".join(parts), text) is not None


def named(path: Path) -> str:
    return str(path.relative_to(ROOT)) if path.is_relative_to(ROOT) else path.name


def written_colors(text: str) -> set[str]:
    """Every color in the text: #rrggbb, or six letters and numbers alone in backticks, as the color picker wants them."""
    return {f"#{color.lower()}" for pair in re.findall(r"#([0-9a-fA-F]{6})(?![0-9a-zA-Z_-])|`([0-9a-fA-F]{6})`", text) for color in pair if color}


def bare_words(page: Path, text: str) -> list[str]:
    """Panels that are too thin on a screen's page, and words with nothing behind them but the room."""
    problems, pieces, covered = [], {}, False
    for number, line in enumerate(text.splitlines(), 1):
        cells = [cell.strip() for cell in line.strip().strip("|").split(" | ")]
        if len(cells) != 5 or not cells[0].isdigit():
            continue
        kind, (parent, name), look = cells[1], (re.findall(r"`([^`]+)`", cell)[:1] for cell in cells[2:4]), cells[4]
        parent, name = "".join(parent), "".join(name)
        if cells[0] == "1":
            pieces, covered = {}, False
        solid = re.search(r"\*\*A\*\* ([\d.]+)", look)
        solid = float(solid[1]) if solid else 1.0
        colored = "color `#" in look
        pieces[name] = (kind, parent, colored and solid > 0)
        covered |= kind == "Image" and parent == "Root" and "fill the screen" in look and colored and solid == 1
        if kind == "Border" and colored and 0 < solid < 1 and solid not in ((OVER_ROOM, CAPTION_BOX) if name == "Box" else (OVER_ROOM,)):
            problems.append(f"{named(page)}:{number} has a panel at A {solid:g}. Panels over the room are {OVER_ROOM}, so light behind them can't hide the words.")
        if kind in ("WBP_Text", "WBP_KeyHint", "WBP_InfoRow") and not covered and name not in ON_THE_SHADE:
            above, behind = parent, False
            while above in pieces and not behind:
                behind, above = pieces[above][0] == "Border" and pieces[above][2], pieces[above][1] if above != "Root" else ""
            if "Root" in pieces and not behind:
                problems.append(f"{named(page)}:{number} puts {name} straight on the room, where a bright wall or window can hide it. Put a panel behind it.")
    return problems


def fingerprint() -> str:
    """Changes when the colors or the fonts do, so an old drawing can be told from a new one."""
    pieces = [PALETTE.read_text(encoding="utf-8")] + [p.name for p in sorted(FONTS.glob("*.ttf"))]
    return hashlib.sha256("\n".join(pieces).encode()).hexdigest()[:12]


def check(palette: dict[str, dict]) -> list[str]:
    problems = []
    hexes = {name: row["Hex"] for name, row in palette.items() if row["Hex"]}

    # Every text color on everything it can land on.
    pairs = [(word, ground, hexes[ground], ground) for word in READ for ground in DARK]
    pairs += [(word, "Panel", over(hexes["Panel"], "#ffffff", OVER_ROOM), "a panel in front of a sunlit wall") for word in READ]
    pairs += [("Ink", ground, hexes[ground], ground) for ground in ("Paper", "Amber", "Normal")]
    pairs += [("Scale's digits", "Scale's display", hexes["Scale's display"], "the scale's display")]
    pairs += [(word, "Panel", over(hexes["Panel"], "#ffffff", CAPTION_BOX), "a caption in front of a sunlit wall") for word in ("Normal", "Amber")]
    for word, _, ground, called in pairs:
        ratio = contrast(hexes[word], ground)
        if ratio < READABLE - 0.05:
            problems.append(f"{word} on {called} has a contrast of {ratio:.1f}, and {READABLE} is the least that can be read easily. "
                            "Change one of them in docs/look/visual-style.csv.")

    # Colors that mean different things.
    for a, b in (("Good", "Bad"), ("Good", "Amber"), ("Bad", "Amber"), ("Normal", "Amber"), ("Normal", "Bad"), ("Normal", "Good")):
        apart = to_everybody(hexes[a], hexes[b])
        if apart < APART:
            problems.append(f"{a} and {b} look too alike to somebody who can't tell red from green: {apart:.0f} apart, under {APART}.")

    # The same colors everywhere they're written down.
    for name, needed in SAME_SCREEN_COLORS.items():
        text = (ROOT / name).read_text(encoding="utf-8").lower()
        for color in needed:
            if hexes[color].lstrip("#") not in text:
                problems.append(f"{name} doesn't have {color}, {hexes[color]}. Change it there to match docs/look/visual-style.csv.")
    for name, needed in SAME_ROOM_COLORS.items():
        text = (ROOT / name).read_text(encoding="utf-8")
        for color in needed:
            if not same_numbers(palette[color], text):
                r, g, b = (palette[color][c] for c in "RGB")
                problems.append(f"{name} doesn't have {color} as {r}, {g}, {b}. Change it there to match docs/look/visual-style.csv.")

    known = set(hexes.values())
    for page in [*sorted(SCREENS.glob("*.md")), *(ROOT / name for name in ONLY_OURS)]:
        text = page.read_text(encoding="utf-8")
        for number, line in enumerate(text.splitlines(), 1):
            for color in written_colors(line):
                if color not in known:
                    problems.append(f"{named(page)}:{number} uses {color}, which isn't in docs/look/visual-style.csv. Use the nearest color there, or add it.")
        if page.parent == SCREENS:
            problems += bare_words(page, text)
    for drawings, script in DRAWN_BY.items():
        allowed = known | written_colors((ROOT / script).read_text(encoding="utf-8"))
        for drawing in sorted(ROOT.glob(drawings)):
            for color in sorted(written_colors(drawing.read_text(encoding="utf-8")) - allowed):
                problems.append(f"{named(drawing)} uses {color}, and {script} doesn't. Run the script again.")

    # A font nobody may ship is worse than no font.
    for font in sorted(p for p in ART.rglob("*") if p.suffix.lower() in FONT_FILES):
        paper = font.with_name(font.stem.split("-")[0] + "-License.txt")
        if not paper.is_file():
            problems.append(f"{named(font)} has no license beside it. Add {paper.name}.")
        elif SELLABLE not in " ".join(paper.read_text(encoding="utf-8", errors="replace").lower().split()):
            problems.append(f"{named(paper)} isn't the SIL Open Font License. Read whether it allows a sold game, and only then add it to SELLABLE in Tools/make-style-sheet.py.")

    if not SHEET.is_file() or f"colors {fingerprint()}" not in SHEET.read_text(encoding="utf-8"):
        problems.append("docs/look/visual-style.svg was drawn before the colors or fonts changed. Run: python3 Tools/make-style-sheet.py")
    return problems


# ---------------------------------------------------------------------------
# The drawing
# ---------------------------------------------------------------------------

W = 1600
LEFT = 60
PLAIN, BOLD, SLANTED = "Inter-Regular", "Inter-Bold", "Inter-Italic"
TYPED, TYPED_BOLD, HAND = "JetBrainsMono-Regular", "JetBrainsMono-Bold", "CaveatBrush-Regular"
HOURS = ((7, "7 a.m."), (13, "1 p.m."), (18.5, "6:30 p.m."), (21, "9 p.m."))


class Page:
    """An SVG where every letter is a shape, so it looks the same without the fonts installed."""

    def __init__(self, TTFont, SVGPathPen):
        self.fonts, self.pen, self.open_font = {}, SVGPathPen, TTFont
        self.shapes, self.parts = {}, []

    def font(self, name):
        if name not in self.fonts:
            font = self.open_font(FONTS / f"{name}.ttf")
            self.fonts[name] = (font, font.getBestCmap(), font.getGlyphSet(), font["hmtx"], font["head"].unitsPerEm)
        return self.fonts[name]

    def width(self, words, size, font=PLAIN):
        _, letters, _, widths, em = self.font(font)
        return sum(widths[letters[ord(c)]][0] for c in words) * size / em

    def add(self, svg):
        self.parts.append(svg)

    def text(self, x, y, words, size=24, fill="#f3f1ec", font=PLAIN, anchor="start"):
        _, letters, glyphs, widths, em = self.font(font)
        x -= {"start": 0, "middle": 0.5, "end": 1}[anchor] * self.width(words, size, font)
        out, at = [], 0
        for c in words:
            glyph = letters[ord(c)]
            key = (font, glyph)
            if key not in self.shapes:
                pen = self.pen(glyphs, ntos=lambda v: f"{v:.0f}")
                glyphs[glyph].draw(pen)
                self.shapes[key] = (f"g{len(self.shapes)}", pen.getCommands())
            name, shape = self.shapes[key]
            if shape:
                out.append(f'<use href="#{name}" x="{at}"/>')
            at += widths[glyph][0]
        s = size / em
        self.add(f'<g fill="{fill}" transform="translate({x:.1f} {y:.1f}) scale({s:.5f} {-s:.5f})">{"".join(out)}</g>')

    def lines(self, x, y, words, size, width, fill="#f3f1ec", font=PLAIN, leading=1.35):
        """Wrapped text. Returns the y of the line after it."""
        line = ""
        for word in words.split(" "):
            longer = f"{line} {word}".strip()
            if line and self.width(longer, size, font) > width:
                self.text(x, y, line, size, fill, font)
                y, line = y + size * leading, word
            else:
                line = longer
        self.text(x, y, line, size, fill, font)
        return y + size * leading

    def box(self, x, y, w, h, fill, corners=0, outline=None, thick=2, solid=1.0):
        edge = f' stroke="{outline}" stroke-width="{thick}"' if outline else ""
        see = f' fill-opacity="{solid}"' if solid < 1 else ""
        self.add(f'<rect x="{x:.1f}" y="{y:.1f}" width="{w:.1f}" height="{h:.1f}" rx="{corners}" fill="{fill}"{see}{edge}/>')

    def path(self, d, fill="none", stroke=None, thick=2, extra=""):
        line = f' stroke="{stroke}" stroke-width="{thick}" stroke-linecap="round" stroke-linejoin="round"' if stroke else ""
        self.add(f'<path d="{d}" fill="{fill}"{line}{extra}/>')

    def round(self, x, y, across, fill, outline=None, thick=2, flat=1.0):
        edge = f' stroke="{outline}" stroke-width="{thick}"' if outline else ""
        self.add(f'<ellipse cx="{x:.1f}" cy="{y:.1f}" rx="{across / 2:.1f}" ry="{across / 2 * flat:.1f}" fill="{fill}"{edge}/>')

    def svg(self, height, title) -> str:
        shapes = "".join(f'<path id="{name}" d="{d}"/>' for name, d in self.shapes.values() if d)
        return (f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{height}" viewBox="0 0 {W} {height}">\n'
                f"<title>{escape(title)}</title>\n<!-- Made by Tools/make-style-sheet.py, colors {fingerprint()} -->\n"
                f"<defs>{shapes}</defs>\n" + "\n".join(self.parts) + "\n</svg>\n")


class Lights:
    """The room's light at a few places and hours, from Tools/preview-lighting.py."""

    def __init__(self, palette):
        spec = importlib.util.spec_from_file_location("preview_lighting", ROOT / "Tools" / "preview-lighting.py")
        self.lighting = lighting = importlib.util.module_from_spec(spec)
        sys.modules["preview_lighting"] = lighting
        spec.loader.exec_module(lighting)
        self.palette = palette
        items, self.settings, tracer = lighting.layout(), lighting.settings(), lighting.Tracer()
        self.camera = self.settings["Exposure_EV100"]
        spots = {name: (at, facing) for name, at, facing, _ in lighting.SPOTS}
        spots["Table"] = ((62, 30, 75.3), lighting.UP)
        self.room = {hour: dict(zip(spots, tracer.measure(lighting.write_scene(items, self.settings, hour), list(spots.values()))))
                     for hour, _ in HOURS}
        plant = lambda gap: ((265, 175, lighting.lamp_z(80) - gap), lighting.UP)
        self.leaf = dict(zip((40, 25), tracer.measure(lighting.write_scene(items, self.settings, 21, plant=False), [plant(40), plant(25)])))
        self.soil = tracer.measure(lighting.write_scene(items, self.settings, 21, lamp=60, plant=False),
                                   [((265, 175, lighting.SOIL_TOP + 0.5), lighting.UP)])[0]

    def shown(self, name, falling) -> str:
        """A paint from the palette, in this light, as the camera shows it."""
        row = self.palette[name]
        return hexed(self.lighting.shown(falling, tuple(float(row[c]) for c in "RGB"), self.camera))

    def glow(self, kelvin, strength) -> str:
        return hexed(self.lighting.on_screen([strength * v for v in self.lighting.kelvin(kelvin)], self.camera))


def leaf_problems(lights: Lights) -> list[str]:
    """The leaf's three states and the soil's two, under the lamp, for everybody."""
    falling = lights.leaf[40]
    healthy, sick, burnt = (lights.shown(n, falling) for n in ("Healthy leaf", "Sick leaf", "Burnt tip"))
    dry, wet = (lights.shown(n, lights.soil) for n in ("Dry soil", "Wet soil"))
    problems = []
    for a, b, first, second in ((healthy, sick, "a healthy leaf", "a sick one"), (healthy, burnt, "a healthy leaf", "a burnt tip"),
                                (sick, burnt, "a sick leaf", "a burnt tip"), (dry, wet, "dry soil", "wet soil")):
        apart = to_everybody(a, b)
        print(f"  {first} {a} and {second} {b}: {difference(a, b):.0f} apart, {apart:.0f} to whoever sees the least of it")
        if apart < LEAF_APART:
            problems.append(f"Under the lamp, {first} and {second} look too alike: {apart:.0f} apart, under {LEAF_APART}.")
    return problems


def heading(page, y, words, more="", x=LEFT):
    page.text(x, y, words, 32, "#f3f1ec", BOLD)
    if more:
        page.text(x + page.width(words, 32, BOLD) + 18, y, more, 22, "#a7adb6")


def draw_room(page, lights, x, y, w, h, hour, clip):
    """The room seen from the bed: wall, floor, window, table, and the closet with its lamp."""
    spots, s, lighting = lights.room[hour], lights.settings, lights.lighting
    wall = lights.shown("Old cream", spots["Wall by the clock"])
    floor = lights.shown("Worn brown", spots["Middle of the floor"])
    sun = lighting.sun_at(hour, s)
    if sun:
        height = sun[0] / -s["Sun_NoonHeight"]
        sky = lights.glow(sun[2] + s["Window_KelvinAdded"] * 0.5, 4 + 30 * height)
    else:
        sky = "#14171d"
    page.add(f'<clipPath id="{clip}"><rect x="{x}" y="{y}" width="{w}" height="{h}" rx="10"/></clipPath><g clip-path="url(#{clip})">')
    page.box(x, y, w, h, wall)
    page.box(x, y, w, h * 0.09, lights.shown("Dull white", spots["Wall by the clock"]))
    page.path(f"M{x} {y + h * 0.72}H{x + w}V{y + h}H{x}Z", floor)
    # The window, and the sun it lays on the floor.
    page.box(x + w * 0.07, y + h * 0.2, w * 0.2, h * 0.3, sky, 2, lights.shown("Off-white", spots["Wall by the clock"]), 5)
    if sun and hour > 17:
        patch = lights.glow(sun[2], 9)
        page.path(f"M{x + w * .16} {y + h * .8}L{x + w * .4} {y + h * .76}L{x + w * .5} {y + h * .84}L{x + w * .23} {y + h * .9}Z", patch, extra=' opacity="0.85"')
    # The closet: dark above the lamp, bright around the pot.
    cx, cw, top = x + w * 0.66, w * 0.25, y + h * 0.16
    page.box(cx, top, cw, h * 0.56, lights.shown("Old cream", spots["Closet wall above the lamp"]))
    page.box(cx, top + h * 0.2, cw, h * 0.36, lights.shown("Old cream", spots["Closet wall behind the pot"]))
    page.box(cx + cw * 0.28, top + h * 0.17, cw * 0.44, h * 0.03, "#fff6e4")
    pot, base = cx + cw / 2, top + h * 0.56
    leaf = lights.shown("Healthy leaf", lights.leaf[40])
    for turn, size in ((-150, 0.15), (-30, 0.15), (-120, 0.13), (-60, 0.13), (-90, 0.12)):
        draw_leaf(page, pot, base - h * 0.14, h * size, turn, leaf)
    page.path(f"M{pot - h * .07} {base - h * .1}H{pot + h * .07}L{pot + h * .055} {base}H{pot - h * .055}Z", "#2e2d2c")
    # The table with the phone, and the bed's edge in front.
    page.box(x + w * 0.36, y + h * 0.63, w * 0.24, h * 0.035, lights.shown("Gray-brown", spots["Table"]))
    for leg in (0.375, 0.575):
        page.box(x + w * leg, y + h * 0.66, w * 0.012, h * 0.2, lights.shown("Worn brown", spots["Darkest corner"]))
    page.path(f"M{x} {y + h * 0.86}H{x + w * 0.3}L{x + w * 0.36} {y + h}H{x}Z", lights.shown("Off-white", spots["Mattress"]))
    page.add("</g>")


def draw_leaf(page, x, y, long, turn, color, burnt=None, curl=0.0, wide=0.17):
    """One leaf, pointing the way `turn` says. A burnt one darkens toward the tip, which bends up."""
    side = 1 if math.cos(math.radians(turn)) >= 0 else -1
    bend = -curl * long * side
    shape = f"M0 0Q{long * .55:.1f} {-long * wide:.1f} {long:.1f} {bend:.1f}Q{long * .55:.1f} {long * wide:.1f} 0 0Z"
    fill = color
    if burnt:
        fill = "url(#burnt)"
        if not any('id="burnt"' in part for part in page.parts):
            page.add(f'<linearGradient id="burnt"><stop offset="0.45" stop-color="{color}"/><stop offset="0.72" stop-color="{burnt}"/></linearGradient>')
    page.add(f'<path transform="translate({x:.1f} {y:.1f}) rotate({turn})" d="{shape}" fill="{fill}"/>')


def draw_plant(page, lights, x, y, w, h, leaf="Healthy leaf", hang=0.0, wet=0.85, burn=False):
    """A pot in the closet. `hang` tips the leaves down, `wet` goes from dry soil to soaked."""
    behind = lights.shown("Old cream", lights.room[21]["Closet wall behind the pot"])
    page.box(x, y, w, h, behind, 10)
    pot, rim = x + w / 2, y + h * 0.78
    dry, soaked = (lights.palette[n] for n in ("Dry soil", "Wet soil"))
    blend = tuple(float(dry[c]) * (1 - wet) + float(soaked[c]) * wet for c in "RGB")
    soil = hexed(lights.lighting.shown(lights.soil, blend, lights.camera))
    color, tip = lights.shown(leaf, lights.leaf[40]), lights.shown("Burnt tip", lights.leaf[40])
    stem = lights.shown("Stem", lights.leaf[40])
    page.path(f"M{pot - 62} {rim}L{pot - 52} {y + h - 6}H{pot + 52}L{pot + 62} {rim}Z", "#3a3937")
    page.round(pot, rim, 124, "#4b4947", flat=0.2)
    page.round(pot, rim + 1, 110, soil, flat=0.19)
    top = y + h * 0.2
    page.path(f"M{pot} {rim}C{pot - 3} {rim - 40} {pot + 3} {top + 60} {pot} {top + 14}", stroke=stem, thick=5)
    for part, size, spread in ((0.70, 86, 12), (0.42, 80, 24), (0.16, 64, 38)):
        at = top + (rim - top) * part
        for side in (-1, 1):
            turn = -spread + hang * 62
            draw_leaf(page, pot, at, size, turn if side > 0 else 180 - turn, color, tip if burn else None, 0.32 if burn else 0.0)
    if hang < 0.3:
        draw_leaf(page, pot, top + 18, 48, -90, color, tip if burn else None, 0.0)
    else:
        for side in (-1, 1):
            draw_leaf(page, pot, top + 16, 44, -30 + hang * 70 if side > 0 else 210 - hang * 70, color)


def draw_jar(page, x, y, full, money):
    page.box(x, y + 8, 70, 104, "#aeb9bd", 12, solid=0.3)
    if full:
        page.box(x + 6, y + 106 - 92 * full, 58, 92 * full, money, 6)
        for n in range(1, int(8 * full) + 1):
            page.path(f"M{x + 9} {y + 106 - n * 11}h52", stroke="#4c5a45", thick=2)
    page.box(x, y + 8, 70, 104, "none", 12, "#dfe7ea", 3)
    page.box(x - 2, y, 74, 14, "#8a8d90", 4)


def draw_sheet(palette: dict[str, dict]) -> list[str]:
    try:
        from fontTools.pens.svgPathPen import SVGPathPen
        from fontTools.ttLib import TTFont
    except ImportError:
        sys.exit("Drawing needs fontTools. Install it with: sudo pacman -S python-fonttools")
    page, lights = Page(TTFont, SVGPathPen), Lights(palette)
    print("Under the lamp, at the best height:")
    problems = leaf_problems(lights)
    c = {name: row["Hex"] for name, row in palette.items() if row["Hex"]}
    normal, quiet, faint, amber, good, bad, ink = (c[n] for n in ("Normal", "Quiet", "Faint", "Amber", "Good", "Bad", "Ink"))
    page.add("BACKGROUND")

    # Title.
    page.text(LEFT, 92, "How version one looks", 56, normal, BOLD)
    page.text(W - LEFT, 92, "Felonious Activity, the one-room demo", 24, quiet, anchor="end")
    page.text(LEFT, 142, "Worn, cramped, lived-in, muted, lamp-lit.", 32, amber, SLANTED)

    # A day in the room.
    y = 212
    heading(page, y, "The room through one day", "the light tells the time, and the closet always draws your eye")
    w = 352
    for n, (hour, called) in enumerate(HOURS):
        x = LEFT + n * (w + 24)
        draw_room(page, lights, x, y + 22, w, 232, hour, f"room{n}")
        page.text(x, y + 286, called, 22, quiet)

    # Five and five.
    y = 566
    noon, night = lights.room[13], lights.room[21]
    five_room = (("Old cream", lights.shown("Old cream", noon["Wall by the clock"]), "walls at noon"),
                 ("Worn brown", lights.shown("Worn brown", noon["Middle of the floor"]), "floor"),
                 ("Bulb orange", lights.shown("Old cream", night["Wall by the clock"]), "walls at night"),
                 ("Lamp white", lights.shown("Old cream", night["Closet wall behind the pot"]), "the closet"),
                 ("Leaf green", lights.shown("Healthy leaf", lights.leaf[40]), "the plant"))
    five_screen = (("Night", c["Panel"], "panels"), ("Paper white", normal, "words"), ("Amber", amber, "look here"),
                   ("Blue", good, "good news"), ("Red", bad, "bad news"))
    half = (W - 2 * LEFT - 48) / 2
    for title, more, five, x in (("Five colors in the room", "", five_room, LEFT), ("Five on a screen", "green stays in the room", five_screen, LEFT + half + 48)):
        heading(page, y, title, more, x)
        step = half / 5
        for n, (called, color, use) in enumerate(five):
            page.box(x + n * step, y + 24, step - 14, 104, color, 12, c["Edge"] if color == c["Panel"] else None)
            page.text(x + n * step, y + 160, called, 21, normal, BOLD)
            page.lines(x + n * step, y + 188, use, 20, step - 14, quiet, leading=1.25)

    # What the room says.
    y = 820
    heading(page, y, "The room tells you", "no meters and no counters, and never by color alone")
    plants = (("Healthy", "green, leaves up, dark soil", dict()),
              ("Thirsty", "leaves hang, soil goes pale", dict(hang=0.95, wet=0.0)),
              ("Sick", "pale yellow, and sagging", dict(leaf="Sick leaf", hang=0.5)),
              ("Burnt by the lamp", "tips go dark and curl up", dict(burn=True)))
    for n, (called, how, looks) in enumerate(plants):
        x = LEFT + n * (w + 24)
        draw_plant(page, lights, x, y + 24, w, 250, **looks)
        page.text(x, y + 306, called, 24, normal, BOLD)
        page.text(x, y + 336, how, 20, quiet)

    y += 366
    table = night["Table"]
    wood, back = lights.shown("Gray-brown", table), lights.shown("Old cream", night["Wall by the clock"])
    phone_case = lights.shown("Worn brown", night["Darkest corner"])
    for n, (called, how) in enumerate((("Money", "how full the jar is"), ("A new text", "the phone rattles and lights up"),
                                       ("What a bag weighs", "the scale's own display"), ("What you called it", "your handwriting on the bag"))):
        x = LEFT + n * (w + 24)
        page.box(x, y, w, 190, back, 10)
        page.path(f"M{x} {y + 150}h{w}v30a10 10 0 0 1 -10 10h{20 - w}a10 10 0 0 1 -10 -10z", wood)
        if n == 0:
            for k, full in enumerate((0.0, 0.45, 0.95)):
                draw_jar(page, x + 34 + k * 106, y + 46, full, "#7c8c66")
        elif n == 1:
            for k, (screen, dx) in enumerate(((c["Night"], 62), ("#cfe0f2", 206))):
                page.box(x + dx, y + 24, 84, 146, "#16161a", 12, phone_case, 2)
                page.box(x + dx + 6, y + 34, 72, 126, screen, 6)
                if k:
                    page.box(x + dx + 14, y + 58, 56, 34, "#8fa9c4", 6)
                    for tilt in (-1, 1):
                        mid = x + dx + 42 + tilt * 58
                        page.path(f"M{mid} {y + 62}q{tilt * 9} 32 0 64", stroke=ink, thick=4)
        elif n == 2:
            page.box(x + 46, y + 40, 260, 130, "#6e6c69", 14)
            page.box(x + 66, y + 58, 220, 82, c["Scale's display"], 6)
            page.text(x + 274, y + 122, "3.5 g", 62, c["Scale's digits"], TYPED_BOLD, "end")
        else:
            page.box(x + 66, y + 22, 220, 150, "#e4e8ea", 8, "#b9c0c4", 2, 0.75)
            page.box(x + 82, y + 62, 188, 92, c["Paper"], 6)
            page.text(x + 176, y + 106, "Short Fuse", 40, ink, HAND, "middle")
            page.text(x + 176, y + 140, "an eighth", 28, ink, HAND, "middle")
        page.text(x, y + 224, called, 24, normal, BOLD)
        page.text(x, y + 254, how, 20, quiet)

    # On a screen.
    y = 1506
    heading(page, y, "On a screen", "only what the room can't say, and readable in front of anything")
    ground, tall = y + 24, 330
    page.add(f'<clipPath id="light"><rect x="{LEFT}" y="{ground}" width="728" height="{tall}" rx="12"/></clipPath><g clip-path="url(#light)">')
    page.box(LEFT, ground, 364, tall, "#ffffff")
    page.box(LEFT + 364, ground, 364, tall, lights.shown("Worn brown", night["Darkest corner"]))
    page.add("</g>")
    x = LEFT + 186
    page.round(x - 24, ground + 34, 22, "none", "#8b8f96", 3)
    page.round(x - 24, ground + 34, 10, normal, "#8b8f96", 1)
    page.box(x, ground + 28, 330, 56, c["Panel"], 10, solid=OVER_ROOM)
    page.box(x + 12, ground + 39, 34, 34, normal, 6)
    page.text(x + 29, ground + 63, "E", 20, ink, BOLD, "middle")
    page.text(x + 60, ground + 65, "Pick up phone", 24, normal)
    page.box(x, ground + 92, 460, 56, c["Panel"], 10, solid=OVER_ROOM)
    page.box(x + 12, ground + 103, 34, 34, normal, 6)
    page.text(x + 29, ground + 127, "E", 20, ink, BOLD, "middle")
    page.text(x + 60, ground + 129, "Plant a seed", 24, faint)
    page.text(x + 224, ground + 129, "Needs soil first", 24, faint)
    page.box(LEFT + 44, ground + 176, 640, 128, c["Panel"], 14, solid=CAPTION_BOX)
    page.text(LEFT + 68, ground + 212, "LENNY", 20, amber, BOLD)
    page.lines(LEFT + 68, ground + 246, "Would you take $62? I found a coupon. It's for soup.", 28, 600)
    page.text(LEFT, ground + tall + 32, f"Panels over the room are {OVER_ROOM * 100:.0f}% solid. Captions start at {CAPTION_BOX * 100:.0f}%, yours to change.", 20, quiet)

    x = LEFT + 728 + 32
    page.box(x, ground, 344, tall, c["Glass"], 16, c["Edge"], 3)
    page.text(x + 24, ground + 38, "MGMT", 20, quiet, BOLD)
    page.box(x + 20, ground + 52, 304, 102, c["Button"], 20)
    page.lines(x + 40, ground + 90, "RENT IS DUE TOMORROW. $160.", 24, 270, normal, TYPED)
    page.box(x + 20, ground + 172, 304, 58, c["Button"], 10, amber, 4)
    page.text(x + 40, ground + 209, "Accept", 24, normal, BOLD)
    page.box(x + 20, ground + 244, 304, 58, c["Button"], 10, c["Outline"], 2)
    page.text(x + 40, ground + 281, "Decline", 24, normal, BOLD)
    page.text(x, ground + tall + 32, "A thick amber ring is where you are", 20, quiet)

    x += 344 + 32
    page.box(x, ground, W - LEFT - x, tall, c["Card"], 16, c["Button"], 2)
    page.text(x + 28, ground + 48, "Money in", 24, normal)
    page.text(W - LEFT - 28, ground + 48, "+$101", 28, good, BOLD, "end")
    page.text(x + 28, ground + 96, "Rent", 24, normal)
    page.text(W - LEFT - 28, ground + 96, "−$160", 28, normal, BOLD, "end")
    for day in range(7):
        at = x + 42 + day * 43
        page.round(at, ground + 150, 32 if day == 6 else 24, amber if day == 6 else c["Outline"] if day > 3 else c["Edge"])
        if day == 3:
            page.round(at, ground + 150, 34, "none", normal, 3)
        if day == 6:
            page.text(at, ground + 158, "$", 24, ink, BOLD, "middle")
    page.lines(x + 28, ground + 222, "That name belongs to somebody else.", 24, W - LEFT - x - 56, bad)
    page.text(x + 28, ground + 302, "✓ Saved", 24, good, BOLD)
    page.text(x, ground + tall + 32, "A sign, a shape or a word every time", 20, quiet)

    # Type.
    y = 1950
    heading(page, y, "Three fonts, all free to sell inside a game", "at their real size on a 1080p screen")
    third = (W - 2 * LEFT - 48) / 3
    for n, (called, who, font, sample, size) in enumerate((
            ("Inter", "the game's own voice", BOLD, "Name your product", 40),
            ("JetBrains Mono", "the landlord, and the scale", TYPED_BOLD, "NO HOT PLATES.", 40),
            ("Caveat Brush", "Ash's handwriting", HAND, "Plumber's Choice", 48))):
        x = LEFT + n * (third + 24)
        page.box(x, y + 24, third, 214, c["Card"], 14)
        page.text(x + 24, y + 62, called, 22, normal, BOLD)
        page.text(x + 24 + page.width(called, 22, BOLD) + 14, y + 62, who, 20, quiet)
        page.text(x + 24, y + 126, sample, size, normal, font)
        if n == 0:
            at = x + 24
            for role, big in (("Title 40", 40), ("Caption 28", 28), ("Body 24", 24), ("Small 20", 20)):
                if role != "Title 40":
                    page.text(at, y + 174, role, big, normal)
                    at += page.width(role, big) + 24
            page.text(x + 24, y + 214, "Nothing is smaller than 20.", 20, quiet)
        elif n == 1:
            page.text(x + 24, y + 174, "THE HOT PLATE IS FINE.", 24, normal, TYPED)
            page.text(x + 24, y + 214, "Big, in capitals, no nonsense.", 20, quiet)
        else:
            page.text(x + 24, y + 174, "three and a half grams", 28, normal, HAND)
            page.text(x + 24, y + 214, "Never smaller than 28.", 20, quiet)

    # Without red and green.
    y = 2246
    heading(page, y, "For people who can't tell red from green", "about 1 man in 12")
    falling = lights.leaf[40]
    shades = [("Look here", amber), ("Good", good), ("Bad", bad), ("Healthy", lights.shown("Healthy leaf", falling)), ("Sick", lights.shown("Sick leaf", falling)),
              ("Burnt tip", lights.shown("Burnt tip", falling)), ("Dry soil", lights.shown("Dry soil", lights.soil)), ("Wet soil", lights.shown("Wet soil", lights.soil))]
    first, step = LEFT + 250, (W - 2 * LEFT - 250) / len(shades)
    for n, (called, _) in enumerate(shades):
        page.text(first + n * step, y + 46, called, 20, quiet)
    for row, (eyes, called) in enumerate(((None, "Most people"), ("deutan", "No green"), ("protan", "No red"), ("gray", "Black and white"))):
        top = y + 60 + row * 54
        page.text(LEFT, top + 31, called, 22, normal)
        for n, (_, color) in enumerate(shades):
            page.box(first + n * step, top, step - 10, 46, seen_by(color, eyes), 8)
    height = y + 60 + 4 * 54 + 40
    page.text(LEFT, height, "Shapes stand in for the models. Room colors are worked out from the planned lights, not taken from Unreal.", 20, faint)
    height += 40
    page.parts[0] = f'<rect width="{W}" height="{height}" fill="{c["Night"]}"/>'
    SHEET.write_text(page.svg(height, "How version one looks: the room through a day, its colors, what the plant and the props tell you, panels, fonts, and how it holds up without red and green"),
                     encoding="utf-8")
    print(f"Drew {SHEET.relative_to(ROOT)}, {SHEET.stat().st_size // 1024} KB.")
    return problems


def main() -> int:
    if sys.argv[1:] not in ([], ["--check"]):
        sys.exit(__doc__.strip().split("\n\n", 2)[2].split("\n\nDrawing")[0])
    palette = read_palette()
    problems = [] if "--check" in sys.argv else draw_sheet(palette)
    problems += check(palette)
    if problems:
        print("Colors and fonts:")
        for problem in problems:
            print(f"  ✗ {problem}")
        return 1
    print(f"  ✓ {len(palette)} colors: every word can be read, and nothing that matters needs red or green to tell apart.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
