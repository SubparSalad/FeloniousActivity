#!/usr/bin/env python3
"""Draw the pictures around the text of the public GitHub pages, from code, for free.

    docs/pictures/banner.svg            over the front page: the blinds, the eye and two fingers, without a word
    docs/pictures/label-playable.svg    and six more like it, the small colored labels: Tested to Done
    Saved/GitHub/share-picture.png      what people see when they share the link: GitHub's social preview

Run it from the repository root:

    python3 Tools/make-github-pictures.py             draw the banner and the labels
    python3 Tools/make-github-pictures.py --share     also make the share picture, 1280 x 640

The blinds are the store art's own drawing, loaded from Tools/make-store-art.py so the two stay alike. The
labels take their colors from docs/visual-style.csv, and their letters are shapes, so nobody needs the font
to see them. The banner needs only Python. The labels also need fontTools (sudo pacman -S python-fonttools)
and the fonts (git lfs pull), and --share needs Chromium as well (sudo pacman -S chromium).

GitHub takes the share picture by hand, on the repository's page: Settings, General, Social preview.
"""

from __future__ import annotations

import csv
import importlib.util
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "docs" / "pictures"
SHARE = ROOT / "Saved" / "GitHub" / "share-picture.png"
STYLE = ROOT / "docs" / "visual-style.csv"
LABEL_FONT = ROOT / "SourceArt" / "UI" / "Fonts" / "Inter-Bold.ttf"

_spec = importlib.util.spec_from_file_location("make_store_art", ROOT / "Tools" / "make-store-art.py")
art = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(art)

BANNER = (1280, 320)        # wide and low, so the page's text starts near the top
CORNER = 16                 # the banner's rounded corners; outside them it's see-through
SHARE_SIZE = (1280, 640)    # what GitHub asks for
SHARE_LIMIT = 1_000_000     # and it takes nothing over 1 MB
HEIGHT = 22                 # every label, about as high as a line of text
CAPITALS, TOP = 9, 6        # how tall its capital letters are, and where they start
PADDING = 10                # beside the word
RIM = 0.35                  # how much ink is in the pill's edge, so a light pill shows on a white page too
# Each label's word, and the color in docs/visual-style.csv that fills it.
LABELS = {"Playable": "Amber", "Tested": "Good", "Planned": "Quiet", "Now": "Amber", "Next": "Good", "Later": "Quiet", "Done": "Good"}
# Inter's own kerning for the pairs in those words, in thousandths of a capital's height, and a little air.
TIGHTEN, AIR = {"ay": -23, "ya": -13, "Te": -107, "te": -13, "ow": -19, "ex": -28, "xt": 19}, 0.015
BROWSERS = ("chromium", "google-chrome-stable", "google-chrome", "chrome", "/opt/pw-browsers/chromium")


def rounded(x, y, w, h, r) -> str:
    """A rectangle with round corners, as a path."""
    return (f"M{x + r} {y}h{w - 2 * r}a{r} {r} 0 0 1 {r} {r}v{h - 2 * r}a{r} {r} 0 0 1 {-r} {r}"
            f"h{2 * r - w}a{r} {r} 0 0 1 {-r} {-r}v{2 * r - h}a{r} {r} 0 0 1 {r} {-r}Z")


def cords(d, *places):
    """The two cords every blind has, each with a little light on one side."""
    for place in places:
        x = d.w * place
        d.path(f"M{x:.1f} 0V{d.h}", stroke="#0a0a0d", thick=3 * d.unit, extra='opacity="0.8"')
        d.path(f"M{x - 0.8 * d.unit:.1f} 0V{d.h}", stroke="#8d8890", thick=0.9 * d.unit, extra='opacity="0.5"')


def file(d) -> str:
    """The drawing as a vector file: what Drawing.svg() writes, naming this script as its maker."""
    return (f'<svg xmlns="http://www.w3.org/2000/svg" width="{d.w}" height="{d.h}" viewBox="0 0 {d.w} {d.h}">\n'
            f"<title>{d.title}</title>\n<!-- Made by Tools/make-github-pictures.py. -->\n"
            f"<defs>{''.join(d.defs)}</defs>\n" + "\n".join(d.parts) + "\n</svg>\n")


def banner():
    """Someone looks out between the slats. No words: the page's title comes right under it."""
    w, h = BANNER
    d = art.Drawing(w, h, "Two fingers part a window blind and an eye looks out, with red light on one side and blue on the other")
    d.open(d.clip(rounded(0, 0, w, h, CORNER)))
    size = 170      # big enough that the eye and the fingers still read on a phone, 340 pixels wide
    # The eye is a little right of the middle, so that the eye and the fingers together sit in it.
    art.draw_blinds(d, w / 2 + size * 0.12, h / 2 - 22, size, 48, 280)    # at 48 no slat's edge is cut by the frame
    art.police_lights(d)
    d.fill(d.down([(0, "#07070a", 0.45), (0.2, "#07070a", 0), (0.8, "#07070a", 0), (1, "#07070a", 0.45)]))    # darker top and bottom
    cords(d, 0.1, 0.9)
    d.grain(0.07)
    d.close()
    # A hair of light around the edge, so the dark parts don't melt into a dark page.
    d.path(rounded(1, 1, w - 2, h - 2, CORNER - 1), stroke="#ffffff", thick=2, extra='opacity="0.12"')
    return d


def share():
    """The blinds with the name under the eye. All that matters is inside the middle 80%, in case it's cropped."""
    w, h = SHARE_SIZE
    d = art.Drawing(w, h, "Felonious Activity")
    size = 150
    art.draw_blinds(d, w / 2 + size * 0.12, 186, size, 48, 300)
    d.fill(d.down([(0.42, "#07070a", 0), (0.56, "#07070a", 0.88), (1, "#07070a", 0.95)]))    # darker where the name goes
    art.police_lights(d)
    cords(d, 0.1, 0.9)
    wide, top = 720, 346
    high = art.logo_blinds(d, (w - wide) / 2, top, wide)
    d.name_box = ((w - wide) / 2, top, wide, high)
    d.grain(0.02)    # much more grain than this makes the PNG too big
    return d


def colors() -> dict[str, str]:
    """The game's colors for words, by name, from docs/visual-style.csv."""
    with open(STYLE, encoding="utf-8", newline="") as table:
        return {row["Name"]: row["Hex"] for row in csv.DictReader(table) if row["Group"] == "Words"}


def mix(a: str, b: str, part: float) -> str:
    """The color a, with this much of b in it."""
    return "#" + "".join(f"{round(int(a[i:i + 2], 16) * (1 - part) + int(b[i:i + 2], 16) * part):02x}" for i in (1, 3, 5))


def label(word: str) -> str:
    """A pill with the word in it, as a vector file."""
    color = colors()
    fill, ink = color[LABELS[word]], color["Ink"]
    # The letters are placed ten times too big and scaled down, so rounding to a tenth of a unit doesn't show.
    font, big = art.face(str(LABEL_FONT)), 10
    _, capitals = font.line(word, 0, 0, 1000, TIGHTEN, AIR)    # how tall the capitals are when the word is 1000 wide
    wide = 1000 * CAPITALS * big / capitals
    width = round(wide / big) + 2 * PADDING
    letters, _ = font.line(word, (width * big - wide) / 2, TOP * big, wide, TIGHTEN, AIR)
    return (f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" height="{HEIGHT}" viewBox="0 0 {width} {HEIGHT}">\n'
            f"<title>{word}</title>\n<!-- Made by Tools/make-github-pictures.py. -->\n"
            f'<rect x="0.5" y="0.5" width="{width - 1}" height="{HEIGHT - 1}" rx="{(HEIGHT - 1) / 2}" fill="{fill}" stroke="{mix(fill, ink, RIM)}"/>\n'
            f'<path transform="scale({1 / big})" d="{"".join(one.d for one in letters)}" fill="{ink}"/>\n</svg>\n')


# Every file in docs/pictures/ that this script draws, and how.
FILES = {"banner.svg": lambda: file(banner()), **{f"label-{word.lower()}.svg": (lambda word=word: label(word)) for word in LABELS}}


def browser() -> str | None:
    return next((found for name in BROWSERS if (found := shutil.which(name))), None)


def png(d, path: Path) -> int:
    """The drawing as a PNG of its own size, photographed by a browser nobody sees. Returns how many bytes it is."""
    found = browser()
    if not found:
        sys.exit("--share needs Chromium or Chrome. Install it with: sudo pacman -S chromium")
    path.parent.mkdir(parents=True, exist_ok=True)
    path.unlink(missing_ok=True)
    with tempfile.TemporaryDirectory() as folder:
        picture = Path(folder) / "picture.svg"
        picture.write_text(file(d), encoding="utf-8")
        command = [found, "--headless", "--disable-gpu", "--hide-scrollbars", "--no-first-run", "--disable-background-networking",
                   "--disable-component-update", "--force-device-scale-factor=1", f"--user-data-dir={folder}/profile",
                   f"--window-size={d.w},{d.h}", f"--screenshot={path.resolve()}", picture.as_uri()]
        if os.geteuid() == 0:
            command.insert(1, "--no-sandbox")
        done = subprocess.run(command, capture_output=True, text=True, timeout=300)
    if not path.exists():
        sys.exit(f"The browser didn't make the picture:\n{done.stderr[-2000:]}")
    return path.stat().st_size


def main() -> int:
    if any(word in ("-h", "--help") for word in sys.argv[1:]):
        print(__doc__)
        return 0
    if wrong := [a for a in sys.argv[1:] if a != "--share"]:
        sys.exit(f"There's no option called {wrong[0]}. The only one is --share.")
    OUT.mkdir(parents=True, exist_ok=True)
    for name, draw in FILES.items():
        (OUT / name).write_text(draw(), encoding="utf-8")
    print(f"Drew {OUT.relative_to(ROOT)}/: " + ", ".join(FILES))
    if "--share" in sys.argv:
        size = png(share(), SHARE)
        print(f"Made {SHARE.relative_to(ROOT)}: {SHARE_SIZE[0]} x {SHARE_SIZE[1]}, {size // 1000} KB.")
        if size >= SHARE_LIMIT:
            print("  ✗ GitHub takes nothing over 1 MB. Turn the grain down.")
            return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
