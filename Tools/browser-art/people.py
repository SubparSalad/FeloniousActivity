#!/usr/bin/env python3
"""Packs the rendered pictures of one person at the door into the sheets the game loads, and their list.

    python3 Tools/browser-art/people.py <folder with a folder for each person> <name> [--out=<folder>]

A person is rendered in two layers, so the face can change while the body does something else: "head"
(the head and the neck) and "body" (clothes, hands and what they hold). "walk" is the whole person,
turned, for coming and going. Beside the pictures lies moves.json, which says what box of the world
each layer shows, in meters, and how far the neck moved in each body picture.

This trims the empty edges, lays the pictures of a layer side by side and writes into
Tools/prototype/web/pictures/:

    <name>-head.webp, <name>-body.webp, <name>-walk.webp
    <name>.js     where each one is on its sheet, and where it stands from the spot between the
                  person's feet, in scene units (2.2 to the centimeter), with up as minus

Where the renders come from: SourceArt/Characters/Cast/README.md. It needs numpy and Pillow.
"""

from __future__ import annotations

import json
import sys
from pathlib import Path

import numpy as np
from PIL import Image

WEB = Path(__file__).resolve().parents[1] / "prototype" / "web" / "pictures"
UNITS = 220        # scene units to the meter, for somebody standing on the other side of the door
GAP = 2            # clear pixels round each picture, so its neighbor never shows at its edge
WIDEST = 2048      # what every phone can hold as one picture
QUALITY = {"head": 88, "body": 82, "walk": 78}


def trimmed(path: Path):
    """The picture without its empty edges, and how far that moved its corner (in pixels)."""
    whole = np.asarray(Image.open(path).convert("RGBA")).copy()
    whole[whole[..., 3] < 4] = 0
    rows, columns = np.flatnonzero(whole[..., 3].any(axis=1)), np.flatnonzero(whole[..., 3].any(axis=0))
    if not len(rows):
        raise SystemExit(f"{path} is empty")
    return whole[rows[0]:rows[-1] + 1, columns[0]:columns[-1] + 1], int(columns[0]), int(rows[0])


def layer(folder: Path, name: str, kind: str, moves: dict, out: Path) -> dict:
    middle_x, middle_z, wide_m, high_m = moves["head_box" if kind == "head" else "body_box"]
    px = moves[f"{kind}_px"]
    cuts = {what: trimmed(folder / f"{kind}-{what}.png") for what in moves[kind]}
    # Tallest first, in rows. The sheet is as wide as makes it about square.
    area = sum((c.shape[0] + GAP) * (c.shape[1] + GAP) for c, _, _ in cuts.values())
    across = min(WIDEST, max(int(area ** 0.5 * 1.08), max(c.shape[1] for c, _, _ in cuts.values()) + 2 * GAP))
    x = y = row = wide = 0
    places = {}
    for what in sorted(cuts, key=lambda w: -cuts[w][0].shape[0]):
        high_px, wide_px = cuts[what][0].shape[:2]
        if x and x + wide_px + 2 * GAP > across:
            x, y, row = 0, y + row + GAP, 0
        places[what] = (x + GAP, y + GAP)
        x += wide_px + GAP
        row = max(row, high_px)
        wide = max(wide, x + GAP)
    high = y + row + 2 * GAP
    if high > 4096:
        raise SystemExit(f"{name}-{kind} is {high} pixels high: more than some phones can hold")
    canvas = np.zeros((high, wide, 4), dtype=np.uint8)
    parts = {}
    per = px / UNITS
    for what, (cut, left, top) in cuts.items():
        at_x, at_y = places[what]
        canvas[at_y:at_y + cut.shape[0], at_x:at_x + cut.shape[1]] = cut
        parts[what] = {
            "at": [at_x, at_y],
            "size": [cut.shape[1], cut.shape[0]],
            "per": round(per, 4),
            "stands": [round((middle_x - wide_m / 2 + left / px) * UNITS, 2), round(-(middle_z + high_m / 2 - top / px) * UNITS, 2)],
        }
    file = f"{name}-{kind}.webp"
    Image.fromarray(canvas, "RGBA").save(out / file, quality=QUALITY[kind], alpha_quality=90, method=6)
    print(f"{file}: {wide} x {high}, {(out / file).stat().st_size / 1024:.0f} KB")
    return {"file": file, "size": [wide, high], "parts": parts}


def pack(folder: Path, name: str, out: Path) -> dict:
    moves = json.loads((folder / "moves.json").read_text())
    listing = {kind: layer(folder, name, kind, moves, out) for kind in ("head", "body", "walk")}
    # Where the neck goes in each body picture: the head goes along.
    listing["neck"] = {what: [round(note["neck"][0] * UNITS, 2), round(-note["neck"][1] * UNITS, 2)] for what, note in moves["body"].items()}
    made = "// Made by Tools/browser-art/people.py from the renders of the cast (SourceArt/Characters/Cast/README.md).\n// Don't change it by hand.\n"
    (out / f"{name}.js").write_text(made + "export default " + json.dumps(listing, separators=(",", ":")) + ";\n")
    return listing


if __name__ == "__main__":
    words = [a for a in sys.argv[1:] if not a.startswith("--")]
    if len(words) != 2:
        sys.exit(__doc__)
    where = next((Path(a[6:]) for a in sys.argv if a.startswith("--out=")), WEB)
    where.mkdir(parents=True, exist_ok=True)
    pack(Path(words[0]) / words[1], words[1], where)
