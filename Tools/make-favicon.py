#!/usr/bin/env python3
"""Draw the website's favicon, the small picture in the browser's tab, from code.

It's the blinds logo made simpler: an eye in the gap, one lit slat above and one below, red light
from the left and blue from the right. There are three drawings, because a tab shows it 16 pixels
wide and a phone shows it 180 wide:

    icon-16.svg      for 16 pixels: only the eye and the two slats, with straight edges on whole pixels
    icon.svg         for tabs, from 32 pixels: two more slats, dimmer, at the top and the bottom
    icon-large.svg   for home screens, from 180 pixels: the same shapes with shading and lights in the eye

Run it from the repository root:

    python3 Tools/make-favicon.py          draw the three vector files, in docs/marketing/favicon/
    python3 Tools/make-favicon.py --set    also make every file the website needs, in Saved/Favicon/, and the
                                           picture to look at, docs/marketing/favicon.png

Making the set needs Chromium or Chrome (sudo pacman -S chromium). Git ignores Saved/. What the
picks were, and how the files get onto the website: docs/to-review/favicon.md.
"""

from __future__ import annotations

import base64
import importlib.util
import json
import math
import re
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "docs" / "marketing" / "favicon"
LOOK = OUT.with_suffix(".png")
SET = ROOT / "Saved" / "Favicon"

NIGHT, PAGE = "#0b0a0f", "#0b0c0d"      # the tile, and the website's own background
RED, AMBER, BLUE = "#ff3d2e", "#ffb443", "#3b82ff"

# Every drawing is on a grid of 32 by 32, so 2 units are one pixel in a 16-pixel tab.
# A slat is the light between two curves. Each curve is given by its height at the sides and in the middle.
UP, DOWN = (10, 4, 13.4, 6), (20.6, 26, 24, 28)
OUTER = [(2.5, -1, 5, 0.6), (27.4, 31.4, 29.9, 33)]


def n(value: float) -> str:
    return f"{value:.2f}".rstrip("0").rstrip(".")


def points(*pairs) -> str:
    return " ".join(f"{n(x)} {n(y)}" for x, y in pairs)


def curve(side: float, middle: float, back: bool = False) -> str:
    """One edge of a slat, from left to right or back again. It runs well past the tile on both sides."""
    turn = (side + middle) / 2 + (side - middle) * 0.18
    past = side + (side - turn)
    p = [(-7, past), (-1, side), (5, turn), (9, middle), (16, middle), (23, middle), (27, turn), (33, side), (39, past)]
    p = p[::-1] if back else p
    return f"{points(p[0])}L{points(p[1])}C{points(*p[2:8])}L{points(p[8])}"


def slat(side0, middle0, side1, middle1) -> str:
    """The space between two edges."""
    return f"M{curve(side0, middle0)}L{curve(side1, middle1, back=True)}Z"


def eye(top: float, corner: float, bottom: float, x0: float = 1) -> str:
    """The open eye. The top lid sits lower than a surprised eye's would, so it looks back at you."""
    x1, half = 32 - x0, 16 - x0
    up, down = top + (corner - top) * 0.12, bottom - (bottom - corner) * 0.12
    return (f"M{points((x0, corner))}C{points((x0 + half * .36, up), (16 - half * .42, top), (16, top))}"
            f"S{points((x1 - half * .36, up), (x1, corner))}"
            f"C{points((x1 - half * .36, down), (16 + half * .42, bottom), (16, bottom))}"
            f"S{points((x0 + half * .36, down), (x0, corner))}Z")


def across(name: str, x0: float, x1: float, *stops) -> str:
    return (f'<linearGradient id="{name}" gradientUnits="userSpaceOnUse" x1="{x0}" y1="0" x2="{x1}" y2="0">'
            + "".join(f'<stop offset="{at}" stop-color="{color}"/>' for at, color in stops) + "</linearGradient>")


LIGHT = across("light", 0, 32, (0, RED), (.34, AMBER), (.66, AMBER), (1, BLUE))
WHITE = across("white", 1, 31, (0, "#ff8f78"), (.3, "#fff1da"), (.7, "#fff1da"), (1, "#86b0ff"))
IRIS = ('<radialGradient id="iris" gradientUnits="userSpaceOnUse" cx="16" cy="18" r="8">'
        '<stop offset=".35" stop-color="#f5a32e"/><stop offset="1" stop-color="#a8500f"/></radialGradient>')


def svg(defs: str, body: str, round_by: float) -> str:
    """One drawing on a dark tile. round_by 0 is a full square, for phones that cut their own corners."""
    return (f'<svg xmlns="http://www.w3.org/2000/svg" width="512" height="512" viewBox="0 0 32 32">\n<title>Felonious Activity</title>\n'
            f"<!-- Made by Tools/make-favicon.py. -->\n"
            f'<defs>{defs}<clipPath id="tile"><rect width="32" height="32" rx="{n(round_by)}"/></clipPath></defs>\n'
            f'<g clip-path="url(#tile)">\n<rect width="32" height="32" fill="{NIGHT}"/>\n{body}\n</g>\n</svg>\n')


def small(outer: bool) -> str:
    """The tab's icon, flat. Without the outer slats it's the one for 16 pixels, where they'd only be a smudge."""
    shape = eye(10, 16.5 if outer else 17, 24)
    body = [f'<path d="{"".join(slat(*s) for s in OUTER)}" fill="url(#light)" opacity=".6"/>'] if outer else []
    body += [f'<path d="{slat(*UP)}{slat(*DOWN)}" fill="url(#light)"/>', f'<path d="{shape}" fill="url(#white)"/>',
             f'<g clip-path="url(#eye)"><circle cx="16" cy="16" r="8" fill="url(#iris)"/><circle cx="16" cy="16" r="4" fill="{NIGHT}"/></g>']
    return svg(LIGHT + WHITE + IRIS + f'<clipPath id="eye"><path d="{shape}"/></clipPath>', "\n".join(body), 7)


def large(round_by: float = 7, shrink: float = 1) -> str:
    """The same shapes with room for detail. shrink makes it smaller on its tile, for phones that cut a circle out of it."""
    shape = eye(10, 16.5, 24)
    glow = lambda name, x, y, color: (f'<radialGradient id="{name}" gradientUnits="userSpaceOnUse" cx="{x}" cy="{y}" r="21"><stop offset="0" stop-color="{color}" stop-opacity=".5"/>'
                                      f'<stop offset=".55" stop-color="{color}" stop-opacity=".16"/><stop offset="1" stop-color="{color}" stop-opacity="0"/></radialGradient>')
    down = lambda name, y0, y1, *stops: (f'<linearGradient id="{name}" gradientUnits="userSpaceOnUse" x1="0" y1="{y0}" x2="0" y2="{y1}">'
                                         + "".join(f'<stop offset="{at}" stop-color="{c}" stop-opacity="{o}"/>' for at, c, o in stops) + "</linearGradient>")
    defs = (LIGHT + WHITE + IRIS + glow("red", -3, 19, RED) + glow("blue", 35, 13, BLUE)
            + down("metal-up", 0, 7, (0, "#141218", 1), (.75, "#2c282e", 1), (1, "#17151a", 1))
            + down("metal-down", 25, 32, (0, "#2c282e", 1), (.4, "#1c1a20", 1), (1, "#0c0b10", 1))
            + down("lid", 9.5, 14.5, (0, "#1a0a04", .8), (1, "#1a0a04", 0))
            + '<radialGradient id="skin" gradientUnits="userSpaceOnUse" cx="16" cy="16" r="16"><stop offset="0" stop-color="#6b3413"/><stop offset=".75" stop-color="#2b1207"/><stop offset="1" stop-color="#120805"/></radialGradient>'
            + '<filter id="soft" x="-20%" y="-20%" width="140%" height="140%"><feGaussianBlur stdDeviation=".55"/></filter>'
            + f'<clipPath id="eye"><path d="{shape}"/></clipPath>')
    # The metal of the slats: everything outside the gap, and the dark gap itself between the two lit edges.
    opening = slat(UP[2], UP[3], DOWN[0], DOWN[1])
    rays = "".join(f"M{points((16 + 4.7 * math.cos(a), 16 + 4.7 * math.sin(a)))}L{points((16 + far * math.cos(a), 16 + far * math.sin(a)))}"
                   for i in range(28) for a in [math.tau * (i + .5) / 28] for far in [7.1 if i % 2 else 6.2])
    body = [
        '<path d="M-7-7H39V16H-7Z" fill="url(#metal-up)"/>', '<path d="M-7 16H39V39H-7Z" fill="url(#metal-down)"/>',
        f'<path d="{"".join(slat(*s) for s in OUTER)}" fill="url(#light)" opacity=".6"/>',
        f'<path d="{opening}" fill="url(#skin)"/>',
        f'<path d="{slat(*UP)}{slat(*DOWN)}" fill="url(#light)" opacity=".55" filter="url(#soft)"/>',
        '<rect x="-7" y="-7" width="46" height="46" fill="url(#red)"/>', '<rect x="-7" y="-7" width="46" height="46" fill="url(#blue)"/>',
        f'<path d="{slat(*UP)}{slat(*DOWN)}" fill="url(#light)"/>',
        f'<path d="{shape}" fill="#120705" stroke="#120705" stroke-width="1.3" stroke-linejoin="round"/>',
        f'<g clip-path="url(#eye)"><path d="{shape}" fill="url(#white)"/>',
        '<circle cx="16" cy="16" r="8" fill="#4a2208"/><circle cx="16" cy="16" r="7.5" fill="url(#iris)"/>',
        f'<path d="{rays}" stroke="#7a3a0c" stroke-width=".32" stroke-linecap="round" opacity=".75"/>',
        f'<circle cx="16" cy="16" r="4" fill="{NIGHT}"/>',
        '<rect y="9" width="32" height="6" fill="url(#lid)"/>',
        '<ellipse cx="13" cy="13.6" rx="1.55" ry="1.15" fill="#ff5a48"/><ellipse cx="19" cy="13.6" rx="1.55" ry="1.15" fill="#6ba4ff"/></g>',
    ]
    inside = "\n".join(body)
    if shrink != 1:
        inside = f'<g transform="translate(16 16) scale({shrink}) translate(-16 -16)">\n{inside}\n</g>'
    return svg(defs, inside, round_by)


# ---------------------------------------------------------------------------
# The set the website needs
# ---------------------------------------------------------------------------

# Relative addresses, so the same lines work on the website and on a private preview. The .ico says its size, because
# without it Chrome takes the .ico over the vector one.
TAGS = """<link rel="icon" href="favicon.ico" sizes="32x32">
<link rel="icon" href="icon.svg" type="image/svg+xml">
<link rel="apple-touch-icon" href="apple-touch-icon.png">
<link rel="manifest" href="site.webmanifest">
"""

MANIFEST = {
    "name": "Felonious Activity",
    "short_name": "Felonious",
    "start_url": "./",
    "display": "browser",
    "background_color": PAGE,
    "theme_color": PAGE,
    "icons": [
        {"src": "icon-192.png", "sizes": "192x192", "type": "image/png"},
        {"src": "icon-512.png", "sizes": "512x512", "type": "image/png"},
        {"src": "icon-maskable-512.png", "sizes": "512x512", "type": "image/png", "purpose": "maskable"},
    ],
}

PAINTER = """<!doctype html><body><script>
(async () => {
  const out = {};
  for (const j of %s) {
    const i = new Image(); await new Promise((yes, no) => { i.onload = yes; i.onerror = no; i.src = j.svg; });
    const c = document.createElement('canvas'); c.width = c.height = j.size; c.getContext('2d').drawImage(i, 0, 0, j.size, j.size);
    out[j.file] = c.toDataURL('image/png').split(',')[1];
  }
  document.body.innerHTML = '<pre>' + JSON.stringify(out) + '</pre>';
})();
</script></body>"""


def ico(pictures: dict[int, bytes]) -> bytes:
    """A Windows icon file holding one PNG for each size."""
    head, body, at = struct.pack("<HHH", 0, 1, len(pictures)), b"", 6 + 16 * len(pictures)
    for size, png in sorted(pictures.items()):
        head += struct.pack("<BBBBHHII", size % 256, size % 256, 0, 0, 1, 32, len(png), at + len(body))
        body += png
    return head + body


def make_set():
    spec = importlib.util.spec_from_file_location("make_store_art", ROOT / "Tools" / "make-store-art.py")
    store = importlib.util.module_from_spec(spec)
    sys.modules[spec.name] = store
    spec.loader.exec_module(store)
    # Apple's icon is a full square, because the phone rounds the corners itself. The maskable one is smaller on its
    # tile, because Android may cut a circle out of it.
    jobs = {"16": (small(False), 16), "32": (small(True), 32), "48": (small(True), 48), "favicon-32.png": (small(True), 32),
            "apple-touch-icon.png": (large(0), 180), "icon-192.png": (large(), 192), "icon-512.png": (large(), 512),
            "icon-maskable-512.png": (large(0, 0.84), 512)}
    page = store.run_browser(PAINTER % json.dumps([{"file": f, "svg": store.data_url(d), "size": s} for f, (d, s) in jobs.items()]), "--dump-dom")
    found = re.search(r"<pre>(.*?)</pre>", page, re.S)
    if not found:
        sys.exit("The browser didn't finish drawing the icons. Run it again, and if it happens twice, tell Claude.")
    made = {file: base64.b64decode(picture) for file, picture in json.loads(found[1]).items()}
    SET.mkdir(parents=True, exist_ok=True)
    (SET / "favicon.ico").write_bytes(ico({size: made.pop(str(size)) for size in (16, 32, 48)}))
    for file, picture in made.items():
        (SET / file).write_bytes(picture)
    (SET / "icon.svg").write_text(small(True), encoding="utf-8")
    (SET / "site.webmanifest").write_text(json.dumps(MANIFEST, indent=2) + "\n", encoding="utf-8")
    (SET / "head.html").write_text(TAGS, encoding="utf-8")
    print(f"Made the website's {len(made) + 3} files in {SET.relative_to(ROOT)}/, and head.html with the lines for the page.")
    return store


def tab(store, dark: bool) -> str:
    bar, on, ink, off = ("#1b1c1f", "#3a3b40", "#e8eaed", "#9aa0a6") if dark else ("#d5d8de", "#ffffff", "#202124", "#5f6368")
    icon = store.data_url(small(True))
    return (f'<div class="bar" style="background:{bar};color:{off}"><div class="tab" style="background:{on};color:{ink}"><img src="{icon}" width="16">Felonious Activity<i>×</i></div>'
            f'<div class="tab"><img src="{icon}" width="16">Felonious Activity<i>×</i></div></div>')


def make_look(store):
    """The picture to look at: big, in a light and a dark tab at real size, and every pixel of the smallest one."""
    big, mid, tiny = (store.data_url(d) for d in (large(), small(True), small(False)))
    square = store.data_url(large(0))
    pixels = lambda src, size: f'<canvas width="{size}" height="{size}" data-src="{src}"></canvas>'
    body = f"""<!doctype html><style>
@font-face {{ font-family: Inter; src: url({(store.UI_FONTS / 'Inter-Regular.ttf').as_uri()}); }}
* {{ box-sizing: border-box; }} body {{ margin: 0; width: 1000px; padding: 40px; background: #17181b; color: #a7adb6; font: 15px/1.4 Inter; display: grid; grid-template-columns: 400px 1fr; gap: 40px; }}
img {{ display: block; }} p {{ margin: 0 0 10px; }} .bar {{ display: flex; gap: 6px; padding: 8px 10px 0; border-radius: 8px 8px 0 0; margin-bottom: 26px; font-size: 12px; }}
.tab {{ display: flex; align-items: center; gap: 9px; width: 210px; height: 34px; padding: 0 12px; border-radius: 9px 9px 0 0; }} .tab i {{ margin-left: auto; font-style: normal; font-size: 15px; }}
.row {{ display: flex; gap: 22px; align-items: flex-end; }} canvas {{ width: 128px; height: 128px; image-rendering: pixelated; display: block; margin-bottom: 8px; }}
.home {{ width: 90px; border-radius: 20px; margin-bottom: 8px; }}</style>
<img src="{big}" width="400"><div><p>In a light and a dark tab, at real size</p>{tab(store, False)}{tab(store, True)}
<div class="row"><div>{pixels(tiny, 16)}16 pixels</div><div>{pixels(mid, 32)}32 pixels</div><div><img class="home" src="{square}">On a phone</div></div></div>
<script>document.querySelectorAll('canvas').forEach(c => {{ const i = new Image(); i.onload = () => c.getContext('2d').drawImage(i, 0, 0, c.width, c.height); i.src = c.dataset.src; }});</script>"""
    store.run_browser(body, "--window-size=1000,480", f"--screenshot={LOOK}", "--force-device-scale-factor=2")
    print(f"Made {LOOK.relative_to(ROOT)}.")


def main():
    asked = sys.argv[1:]
    if any(a != "--set" for a in asked):
        sys.exit(__doc__)
    OUT.mkdir(parents=True, exist_ok=True)
    for name, drawing in (("icon-16", small(False)), ("icon", small(True)), ("icon-large", large())):
        (OUT / f"{name}.svg").write_text(drawing, encoding="utf-8")
    print(f"Drew 3 vector files in {OUT.relative_to(ROOT)}/.")
    if asked:
        make_look(make_set())


if __name__ == "__main__":
    main()
