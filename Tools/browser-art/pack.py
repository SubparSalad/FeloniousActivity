#!/usr/bin/env python3
"""Packs rendered things (closet_things.py, leaves.py) into one picture the game loads, and its list.

    python3 Tools/browser-art/pack.py <rendered folder> <sheet name> [names...] [--exposure=0.65] [--shadow=0.6] [--out=<folder>]

Each thing was rendered as light on a clear background, with a note beside it (<name>.json) that
says which box of the scene it fills. This turns the light into screen colors (tone.py), trims away
the empty edges, lays the things side by side with a gap between them, and writes into
Tools/prototype/web/pictures/:

    <sheet>.webp   all of them in one picture
    <sheet>.js     where each one is in that picture, and where it stands in the scene

A thing that lies over another (wet soil over the empty pot) keeps only an oval of itself, soft at
the edge, so the game can fade it in on top. With no names it packs every thing in the folder. It needs numpy
and Pillow.
"""

from __future__ import annotations

import json
import sys
from pathlib import Path

import numpy as np
from PIL import Image

sys.path.insert(0, str(Path(__file__).resolve().parent))
from tone import picture

WEB = Path(__file__).resolve().parents[1] / "prototype" / "web" / "pictures"
GAP = 2            # clear pixels round each thing, so its neighbor never shows at its edge
QUALITY = 86
WIDEST = 1024


SHADOW = 0.6     # how much of a thing's own shadow on the floor is kept (--shadow= changes it: a table under one bulb wants more)


def lift_veil(light):
    """A thing dims the whole wall behind it a little, and that faint veil would end in a straight
    line where its box ends. Shadow fainter than the veil at the box's edge is taken away."""
    cover = light[..., 3]
    shadow = light[..., :3].sum(axis=-1) <= 1e-7
    edge = np.concatenate([cover[0][shadow[0]], cover[-1][shadow[-1]], cover[:, 0][shadow[:, 0]], cover[:, -1][shadow[:, -1]]])
    veil = min(0.5, (float(np.percentile(edge, 85)) if len(edge) else 0.0) + 0.04)
    # What is left of the shadow is kept soft: in a small closet the lamp's light comes back off
    # every wall, and a black ring around each thing would look pasted on.
    cover[shadow] = np.clip((cover[shadow] - veil) / (1 - veil), 0, 1) * SHADOW
    return light


def cut_out(folder: Path, name: str, note: dict, exposure: float):
    """The thing as a picture, trimmed, and how far the trim moved its corner (in pixels)."""
    # A thing's note can ask to be shown darker than the rest ("dim"): dry soil under a lamp renders as pale as sand.
    whole = np.asarray(picture(lift_veil(np.load(folder / f"{name}.npy")), exposure * note.get("dim", 1.0))).copy()
    if note.get("oval"):
        left, top = note["box"][:2]
        per = note["per"]
        middle_x, middle_y, half_wide, half_high = note["oval"]
        ys, xs = np.mgrid[0:whole.shape[0], 0:whole.shape[1]]
        far = np.hypot(((xs + 0.5) / per + left - middle_x) / half_wide, ((ys + 0.5) / per + top - middle_y) / half_high)
        whole[..., 3] = (whole[..., 3] * np.clip((1 - far) / 0.16, 0, 1)).astype(np.uint8)
    changed = whole[..., 3] > 3
    rows, columns = np.flatnonzero(changed.any(axis=1)), np.flatnonzero(changed.any(axis=0))
    if not len(rows):
        raise SystemExit(f"{name} is empty: nothing of it is in its box {note['box']}")
    margin = 1
    top, left = max(rows[0] - margin, 0), max(columns[0] - margin, 0)
    bottom, right = min(rows[-1] + margin + 1, whole.shape[0]), min(columns[-1] + margin + 1, whole.shape[1])
    return whole[top:bottom, left:right], left, top


def pack(folder: Path, sheet: str, names: list[str], out: Path = WEB, exposure: float = 1.0) -> dict:
    cuts = {}
    for name in names:
        note = json.loads((folder / f"{name}.json").read_text())
        cuts[name] = (*cut_out(folder, name, note, exposure), note)
    # Tallest first, in rows: simple, and tight enough for a few dozen things.
    x = y = row = 0
    wide = 0
    places = {}
    for name in sorted(cuts, key=lambda n: -cuts[n][0].shape[0]):
        high_px, wide_px = cuts[name][0].shape[:2]
        if x and x + wide_px + GAP > WIDEST:
            x, y, row = 0, y + row + GAP, 0
        places[name] = (x + GAP, y + GAP)
        x += wide_px + GAP
        row = max(row, high_px)
        wide = max(wide, x + GAP)
    high = y + row + 2 * GAP
    canvas = np.zeros((high, wide, 4), dtype=np.uint8)
    parts = {}
    for name in names:
        cut, left, top, note = cuts[name]
        px, py = places[name]
        canvas[py:py + cut.shape[0], px:px + cut.shape[1]] = cut
        per = note["per"]
        part = {"at": [px, py], "size": [cut.shape[1], cut.shape[0]], "per": per,
                "stands": [round(note["box"][0] + left / per, 2), round(note["box"][1] + top / per, 2)]}
        for key in ("tips", "spout", "faces"):
            if key in note:
                part[key] = note[key]
        parts[name] = part
    Image.fromarray(canvas, "RGBA").save(out / f"{sheet}.webp", quality=QUALITY, alpha_quality=92, method=6)
    listing = {"file": f"{sheet}.webp", "size": [wide, high], "parts": parts}
    made = "// Made by Tools/browser-art/pack.py from the renders of Tools/browser-art. Don't change it by hand:\n// change the script that draws the thing and run both again (Tools/browser-art/README.md).\n"
    (out / f"{sheet}.js").write_text(made + "export default " + json.dumps(listing, separators=(",", ":")) + ";\n")
    return listing


if __name__ == "__main__":
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    folder = Path(sys.argv[1])
    names = [a for a in sys.argv[3:] if not a.startswith("--")] or sorted(p.stem for p in folder.glob("*.json") if (folder / f"{p.stem}.npy").exists())
    where = next((Path(a[6:]) for a in sys.argv if a.startswith("--out=")), WEB)
    exposure = next((float(a[11:]) for a in sys.argv if a.startswith("--exposure=")), 1.0)
    SHADOW = next((float(a[9:]) for a in sys.argv if a.startswith("--shadow=")), SHADOW)
    where.mkdir(parents=True, exist_ok=True)
    made = pack(folder, sys.argv[2], names, where, exposure)
    print(sys.argv[2], made["size"], f"{(where / made['file']).stat().st_size / 1024:.0f} KB", len(made["parts"]), "things")
