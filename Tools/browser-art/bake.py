#!/usr/bin/env python3
"""Turns a place rendered as light (closet.py and its like) into what the game loads.

    python3 Tools/browser-art/bake.py <rendered folder> <scene>

The render leaves a note, <scene>.json, that names its targets: a wall with everything fixed to it,
seen whole or in part. For each target this writes into Tools/prototype/web/pictures/:

    <target>-a.webp   the place under even white light from everywhere, in full detail and color
    <target>-l.webp   one small gray picture for each light, side by side: how much brighter or darker
                      that light makes each spot than the even light does
    <target>-d.webp   for a light that is both very bright and very dim in one picture (the grow lamp
                      on the wall under it, and what bounces up into the dark above it): the dim
                      part again, sixteen times finer, so it doesn't come out in stripes

and <scene>-walls.js, the list the game reads them by. The game multiplies the first picture by the
sum of the second, each light in the color and strength the hour gives it (Tools/prototype/web/light.js).
Light changes slowly from spot to spot and detail doesn't, so the gray pictures can be half the
size and still give a sharp wall. It needs numpy and Pillow.
"""

from __future__ import annotations

import json
import math
import sys
from pathlib import Path

import numpy as np
from PIL import Image

sys.path.insert(0, str(Path(__file__).resolve().parent))
from tone import GAMMA, tone

WEB = Path(__file__).resolve().parents[1] / "prototype" / "web" / "pictures"
GRAY = np.array([0.2126, 0.7152, 0.0722], dtype=np.float32)
EDGE = 1         # each light's picture is drawn this far past its own edge, so its neighbor never shows in it
A_QUALITY, L_QUALITY = 90, 84
SPLIT = 16       # the dim picture of a light holds what is under a sixteenth of its brightest
DIM_SHRINK = 4   # and is this many times smaller each way: light that has bounced is smooth


def halve(light):
    high, wide = light.shape[0] // 2 * 2, light.shape[1] // 2 * 2
    return light[:high, :wide].reshape(high // 2, 2, wide // 2, 2, -1).mean(axis=(1, 3))


def sheet_of(tiles: list, pad: int = EDGE):
    """Lays pictures of one size side by side, each drawn a little past its own edge. Returns the sheet and where each starts."""
    high, wide = tiles[0].shape
    step_x, step_y = wide + 2 * pad, high + 2 * pad
    columns = max(1, round(math.sqrt(len(tiles) * step_y / step_x)))
    sheet = np.zeros((math.ceil(len(tiles) / columns) * step_y, columns * step_x), dtype=np.float32)
    places = []
    for number, tile in enumerate(tiles):
        x, y = number % columns * step_x, number // columns * step_y
        sheet[y:y + step_y, x:x + step_x] = np.pad(tile, pad, mode="edge")
        places.append([x + pad, y + pad])
    return sheet, places


def bake(folder: Path, target: str, lights: list[str], per: int, cut=None, out: Path = WEB, deep=()) -> dict:
    """`cut` is the part of the render to keep, in pixels of the full picture: left, top, right, bottom.
    `deep` names the lights that get a second, finer picture of their dim part."""
    x0, y0, x1, y1 = cut or (0, 0, None, None)
    even = np.load(folder / f"{target}-sky.npy")[y0:y1, x0:x1, :3]
    high, wide = even.shape[:2]
    ka = 0.97 / float(np.percentile(even, 99.95))
    a = np.clip(even * ka, 0, 1) ** (1 / GAMMA)
    Image.fromarray((a * 255 + 0.5).astype(np.uint8), "RGB").save(out / f"{target}-a.webp", quality=A_QUALITY, method=6)

    small = halve(even) @ GRAY
    floor = max(float(np.median(small)) * 0.004, 1e-6)
    tile_high, tile_wide = small.shape
    ratios, scales = [], []
    for name in lights:
        one = np.load(folder / f"{target}-{name}.npy")[..., :3]
        if cut:
            one = one[y0 // 2:y1 // 2, x0 // 2:x1 // 2]
        ratios.append((one[:tile_high, :tile_wide] @ GRAY) / np.maximum(small, floor))
        scales.append(max(float(np.percentile(ratios[-1], 99.9)), 1e-6))
    sheet, places = sheet_of([np.sqrt(np.clip(ratio / most, 0, 1)) for ratio, most in zip(ratios, scales)])
    Image.fromarray((sheet * 255 + 0.5).astype(np.uint8), "L").save(out / f"{target}-l.webp", quality=L_QUALITY, method=6)
    entry = {"a": f"{target}-a.webp", "l": f"{target}-l.webp", "size": [wide, high], "per": per, "ka": round(ka, 4),
             "sheet": [sheet.shape[1], sheet.shape[0]], "tile": [tile_wide, tile_high],
             "lights": {name: [x, y, round(most, 4)] for name, (x, y), most in zip(lights, places, scales)}}
    dim = [name for name in lights if name in deep]
    if dim:
        # Small, kept exactly, and with a grain of noise in it: the phone smooths the grain away as it
        # stretches the picture, and what is left is a far finer step than one in 255.
        grain = np.random.default_rng(7)
        small_high, small_wide = tile_high // DIM_SHRINK, tile_wide // DIM_SHRINK
        tiles = []
        for name in dim:
            ratio = ratios[lights.index(name)][:small_high * DIM_SHRINK, :small_wide * DIM_SHRINK]
            ratio = ratio.reshape(small_high, DIM_SHRINK, small_wide, DIM_SHRINK).mean(axis=(1, 3))
            tiles.append(np.sqrt(np.clip(ratio / (scales[lights.index(name)] / SPLIT), 0, 1)))
        sheet, places = sheet_of(tiles)
        sheet = np.clip(sheet * 255 + grain.uniform(0, 1, sheet.shape), 0, 255)
        Image.fromarray(sheet.astype(np.uint8), "L").save(out / f"{target}-d.webp", lossless=True, method=6)
        entry.update({"d": f"{target}-d.webp", "dimSheet": [sheet.shape[1], sheet.shape[0]], "dimTile": [small_wide, small_high], "split": SPLIT,
                      "dim": {name: place for name, place in zip(dim, places)}})
    return entry


def mix(entry: dict, strengths: dict, exposure: float = 1.0, out: Path = WEB):
    """What the game shows for these lights: the same sum as light.js, for checking against a real render."""
    a = (np.asarray(Image.open(out / entry["a"]).convert("RGB"), dtype=np.float32) / 255) ** GAMMA / entry["ka"]
    sheet = np.asarray(Image.open(out / entry["l"]).convert("L"), dtype=np.float32) / 255
    wide, high = entry["size"]
    tile_wide, tile_high = entry["tile"]
    total = np.zeros((high, wide, 3), dtype=np.float32) + np.array(strengths.get("sky", [0, 0, 0]), dtype=np.float32)
    dim_sheet = np.asarray(Image.open(out / entry["d"]).convert("L"), dtype=np.float32) / 255 if "d" in entry else None
    for name, (x, y, most) in entry["lights"].items():
        share = strengths.get(name)
        if not share or not max(share):
            continue
        tile = np.asarray(Image.fromarray(sheet[y:y + tile_high, x:x + tile_wide]).resize((wide, high), Image.BILINEAR)) ** 2
        if name in entry.get("dim", {}):
            dx, dy = entry["dim"][name]
            dim_wide, dim_high = entry["dimTile"]
            fine = np.asarray(Image.fromarray(dim_sheet[dy:dy + dim_high, dx:dx + dim_wide]).resize((wide, high), Image.BILINEAR))
            share_of_bright = np.clip((fine - 0.6) / 0.35, 0, 1)
            share_of_bright = share_of_bright * share_of_bright * (3 - 2 * share_of_bright)
            tile = fine ** 2 / entry["split"] * (1 - share_of_bright) + tile * share_of_bright
        total += (tile * most)[..., None] * np.array(share, dtype=np.float32)
    return tone(a * total, exposure)


def scene(folder: Path, name: str, out: Path = WEB) -> dict:
    note = json.loads((folder / f"{name}.json").read_text())
    left, top, right, bottom = note["view"]
    per = note["per"]
    walls = {"view": [left, top, right - left, bottom - top], "lampHeights": note.get("lampHeights", []), "targets": {}}
    for target, wanted in note["targets"].items():
        cut = wanted.get("cut")
        pixels = [round((cut[0] - left) * per), round((cut[1] - top) * per), round((cut[2] - left) * per), round((cut[3] - top) * per)] if cut else None
        entry = bake(folder, target, wanted["lights"], per, pixels, out, wanted.get("deep", ()))
        entry["at"] = [cut[0], cut[1]] if cut else [left, top]
        walls["targets"][target] = entry
    made = f"// Made by Tools/browser-art/bake.py from the renders of Tools/browser-art/{name}.py. Don't change it by hand:\n// change the script and run both again (Tools/browser-art/README.md).\n"
    (out / f"{name}-walls.js").write_text(made + "export default " + json.dumps(walls, separators=(",", ":")) + ";\n")
    return walls


if __name__ == "__main__":
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    where = Path(sys.argv[3]) if len(sys.argv) > 3 else WEB
    where.mkdir(parents=True, exist_ok=True)
    for target, entry in scene(Path(sys.argv[1]), sys.argv[2], where)["targets"].items():
        print(target, entry["size"], "sheet", entry["sheet"], *(f"{(where / entry[k]).stat().st_size / 1024:.0f} KB" for k in ("a", "l", "d") if k in entry))
