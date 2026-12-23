#!/usr/bin/env python3
"""Make the first street's gray boxes: the models, the layout table and pictures of it.

Tallow Street between the Halcyon and the Brickyard (docs/world/README.md, stage 2), as a modular
kit on a 3 m grid. The pieces are listed in Tools/streetkit.py, built by street_buildings.py and
street_pieces.py and placed by street_layout.py. This script checks that they fit together, writes
the models under SourceArt/Environment/Street/, writes docs/level/street-layout.csv and draws three
pictures into docs/level/. Run it from the repository root (it works in fish too):

    python Tools/make-street-kit.py            # everything, a few minutes
    python Tools/make-street-kit.py --check    # only the checks, writes nothing

It needs numpy and Pillow (sudo pacman -S python-numpy python-pillow), and the lamp, bus shelter,
cars and bin made earlier, which are in Git LFS (git lfs pull). Nothing here has been opened in
Unreal yet.
"""

from __future__ import annotations

import argparse
import csv
import importlib.util
import math
import sys
from pathlib import Path

import street_buildings
import street_layout
import street_pieces
import streetkit as kit
from meshkit import np, write_models

ROOT = Path(__file__).resolve().parent.parent
TOOL_NAME = "Tools/make-street-kit.py"
RECIPE_VERSION = "1"
LAYOUT = ROOT / "docs" / "level" / "street-layout.csv"
PLAN = ROOT / "docs" / "level" / "street-plan.png"
VIEWS = ROOT / "docs" / "level" / "street-views.png"
PIECES = ROOT / "docs" / "level" / "street-pieces.png"
SIGN_DATA = ROOT / "Data" / "World" / "DT_Signs.csv"
COLUMNS = ["Folder", "Name", "Kind", "Asset", "X", "Y", "Z", "Pitch", "Yaw", "ScaleX", "ScaleY", "ScaleZ",
           "SizeX", "SizeY", "SizeZ", "Version", "Note"]
SKY = (0.55, 0.66, 0.78)        # linear, like the materials
SUN = np.array([-0.35, 0.55, 0.75]) / np.linalg.norm([-0.35, 0.55, 0.75])


def load(name):
    """Another of the project's scripts, for its functions (as preview-hallway.py does)."""
    key = name.replace("-", "_")
    spec = importlib.util.spec_from_file_location(key, ROOT / "Tools" / f"{name}.py")
    module = importlib.util.module_from_spec(spec)
    sys.modules[key] = module
    spec.loader.exec_module(module)
    return module


story = load("make-storyboard")     # its glTF reader, its rasterizer and its Mesh
story.np = np                       # it only loads numpy itself when it draws


# ---------------------------------------------------------------------------
# The models, placed
# ---------------------------------------------------------------------------

def model_parts(models) -> dict[str, list]:
    """Each piece's triangles in Unreal's axes (cm, Z up): from memory for new pieces, from disk for reused."""
    out = {}
    for model in models:
        parts = []
        for slot, shapes in model.slots.items():
            color = np.array(kit.MATERIALS[slot]["color"], float)
            for shape in shapes:
                points = shape.pos * np.array([1.0, -1.0, 1.0])     # front -Y in the model is +Y in Unreal
                tris = points[shape.idx.reshape(-1, 3)][:, ::-1]    # mirroring turns each triangle over
                parts.append((tris, color, slot))
        out[model.name] = parts
    for name in kit.REUSED:
        out[name] = [(tris[:, ::-1], np.array(color, float), material) for tris, color, _, material in story.model(name)]
    return out


def placed(row, parts):
    """One layout row's triangles where it stands: scale, turn, move."""
    scale = np.array([row["ScaleX"], row["ScaleY"], row["ScaleZ"]], float)
    move = np.array([row["X"], row["Y"], row["Z"]], float)
    return [(story.turn(tris * scale, float(row["Yaw"])) + move, color, slot) for tris, color, slot in parts[row["Asset"]]]


# ---------------------------------------------------------------------------
# Checks
# ---------------------------------------------------------------------------

def footprint(row):
    """The ground a piece's box covers, from its catalog size: (x0, x1, y0, y1)."""
    piece = kit.CATALOG[row["Asset"]]
    low, high = kit.bounds(piece)
    corners = np.array([[x, -y, 0.0] for x in (low[0], high[0]) for y in (low[1], high[1])])
    corners = corners * [row["ScaleX"], row["ScaleY"], 1]
    at = story.turn(corners, float(row["Yaw"])) + [row["X"], row["Y"], 0]
    return at[:, 0].min(), at[:, 0].max(), at[:, 1].min(), at[:, 1].max()


def ground_faults(rows) -> list[str]:
    """The street's surface is covered once: no holes and no two pieces on top of each other."""
    tiles = [(row["Name"], footprint(row)) for row in rows
             if row["Folder"] == "Street/Ground" and kit.CATALOG[row["Asset"]].anchor == "ground"]
    x0, x1 = kit.STREET_X
    y0, y1 = kit.SOUTH_FACE_Y, kit.NORTH_FACE_Y
    faults = []
    area = sum((b - a) * (d - c) for _, (a, b, c, d) in tiles)
    if abs(area - (x1 - x0) * (y1 - y0)) > 1:
        faults.append(f"The street is {(x1 - x0) * (y1 - y0) / 1e4:.0f} m2 and its pieces cover {area / 1e4:.0f} m2")
    for i, (name, (a, b, c, d)) in enumerate(tiles):
        if a < x0 - 0.1 or b > x1 + 0.1 or c < y0 - 0.1 or d > y1 + 0.1:
            faults.append(f"{name} sticks out of the street")
        for other, (e, f, g, h) in tiles[i + 1:]:
            if min(b, f) - max(a, e) > 0.1 and min(d, h) - max(c, g) > 0.1:
                faults.append(f"{name} and {other} overlap")
    return faults


def wall_faults(rows) -> list[str]:
    """Every run of wall pieces (one side of one building, one floor) has no holes and no overlaps."""
    runs: dict[tuple, list] = {}
    for row in rows:
        piece = kit.CATALOG.get(row["Asset"])
        if piece is None or piece.anchor != "wall" or row["Folder"] == "Street/Signs":
            continue
        a, b, c, d = footprint(row)
        along_x = row["Yaw"] in (0, 180)
        level = row["Z"]
        fixed = row["Y"] if along_x else row["X"]
        kind = "kiln wall" if row["Asset"] == "SM_Street_KilnWall" else row["Folder"]
        runs.setdefault((kind, row["Yaw"], fixed, level), []).append(((a, b) if along_x else (c, d), row["Name"]))
    faults = []
    for key, spans in runs.items():
        spans.sort()
        for ((_, end), name), ((start, _), after) in zip(spans, spans[1:]):
            if abs(start - end) > 0.1:
                faults.append(f"{'A gap' if start > end else 'An overlap'} of {abs(start - end):.0f} cm between {name} and {after}")
    return faults


def clash_faults(rows, parts) -> list[str]:
    """Nothing stands inside something else (a lamp in a wall, two buildings' windows in each other).

    Each shape of a piece is boxed by itself, so a sign may sit between a wall's sill and its lintel.
    """
    things = []
    for row in rows:
        asset = row["Asset"]
        piece = kit.CATALOG.get(asset)
        if (piece and piece.anchor == "ground") or "WindowCard" in asset or "Cornice" in asset:
            continue    # ground is walked on, cards sit in the shop window's recess, cornices wrap the roof
        shapes = [tris.reshape(-1, 3) for tris, _, _ in placed(row, parts)]
        lows = np.array([shape.min(axis=0) for shape in shapes])
        highs = np.array([shape.max(axis=0) for shape in shapes])
        things.append((row["Name"], asset, lows, highs))
    low = np.array([lows.min(axis=0) for _, _, lows, _ in things])
    high = np.array([highs.max(axis=0) for _, _, _, highs in things])
    faults = []
    for i, (name, asset, lows, highs) in enumerate(things):
        near = np.minimum(high[i + 1:], high[i]) - np.maximum(low[i + 1:], low[i])
        for j in np.nonzero((near > 1.0).all(axis=1))[0]:
            other, asset_b, lows_b, highs_b = things[i + 1 + j]
            fixed = {asset, asset_b}
            if fixed <= {"SM_BuildingBin", "SM_BuildingBin_Lid"} or fixed <= {"SM_Sign_Poster", "SM_Streetlight"}:
                continue    # the lid closes onto its bin, and the poster wraps the lamp's pole
            inside = np.minimum(highs[:, None], highs_b[None]) - np.maximum(lows[:, None], lows_b[None])
            depth = inside.min(axis=2).max()
            if depth > 1.0:
                faults.append(f"{name} and {other} are inside each other by {depth:.0f} cm")
    return faults


def shifted(mask, dy, dx):
    """The mask moved by whole cells, with nothing coming round from the other side."""
    out = np.zeros_like(mask)
    h, w = mask.shape
    out[max(dy, 0):h + min(dy, 0), max(dx, 0):w + min(dx, 0)] = mask[max(-dy, 0):h + min(-dy, 0), max(-dx, 0):w + min(-dx, 0)]
    return out


def regions(free):
    """Number every patch of free cells that hang together (-1 where it isn't free)."""
    parent: list[int] = []

    def find(i):
        while parent[i] != i:
            parent[i] = parent[parent[i]]
            i = parent[i]
        return i

    labels = np.full(free.shape, -1)
    before: list = []
    for j, line in enumerate(free):
        edges = np.flatnonzero(np.diff(np.concatenate(([0], line.astype(np.int8), [0]))))
        runs, k = [], 0
        for a, b in zip(edges[::2], edges[1::2]):
            n = len(parent)
            parent.append(n)
            while k < len(before) and before[k][1] <= a:
                k += 1
            m = k
            while m < len(before) and before[m][0] < b:
                first, second = find(before[m][2]), find(n)
                if first != second:
                    parent[second] = first
                m += 1
            runs.append((a, b, n))
            labels[j, a:b] = n
        before = runs
    return np.array([find(i) for i in range(len(parent))] + [-1])[labels]


def walk_faults(rows, parts) -> list[str]:
    """Walk the street as the player would: a body 68 cm wide (Unreal's usual character) that steps up
    45 cm. From the Halcyon's front step it reaches the bus stop, Sunup's door and, down each alley, the
    yard, and nowhere can it step off the ground except at the street's two open ends."""
    cell, radius, step, head = 5, 34, 45, 176
    x0, x1 = kit.STREET_X
    xs = np.arange(x0 + cell / 2, x1, cell)
    ys = np.arange(-1700 + cell / 2, 3700, cell)

    def cells(a, b, c, d):
        return (slice(*np.searchsorted(ys, (c, d))), slice(*np.searchsorted(xs, (a, b))))

    ground = np.zeros((len(ys), len(xs)), bool)
    solid = ground.copy()
    for row in rows:
        piece = kit.CATALOG.get(row["Asset"])
        if piece and piece.anchor == "ground":
            if row["Z"] <= kit.SIDEWALK_Z:          # not a roof
                a, b, c, d = footprint(row)
                ground[cells(a - 0.5, b + 0.5, c - 0.5, d + 0.5)] = True
            continue
        for tris, _, _ in placed(row, parts):      # one by one: a file merges its shapes by material
            low, high = tris.min(axis=1), tris.max(axis=1)
            body = (high[:, 2] > kit.SIDEWALK_Z + step) & (low[:, 2] < kit.SIDEWALK_Z + head)
            for (a, c), (b, d) in zip(low[body, :2] - cell / 2, high[body, :2] + cell / 2):    # thin walls count
                solid[cells(a, b, c, d)] = True
    blocked = solid.copy()
    reach = radius // cell
    for dy in range(-reach, reach + 1):
        for dx in range(-reach, reach + 1):
            if (dx * cell) ** 2 + (dy * cell) ** 2 <= radius ** 2:
                blocked |= shifted(solid, dy, dx)

    def at(labels, x, y, xs_, ys_):
        return labels[np.searchsorted(ys_, y), np.searchsorted(xs_, x)]

    labels = regions(~blocked)
    home = at(labels, -150, 520, xs, ys)
    if home < 0:
        return ["There's no room to stand in front of the Halcyon's door"]
    faults = []
    for what, (x, y) in {"the bus stop": (-200, 1880), "Sunup's door": (2550, 1960),
                         "the sign in the yard behind": (-300, -1100)}.items():
        if at(labels, x, y, xs, ys) != home:
            faults.append(f"You can't walk from the Halcyon's front step to {what}")
    for what, (a, b) in {"the west alley": (-3120, -3000), "the east alley": (960, 1080)}.items():
        part = cells(a, b, -1200, 500)
        alley = regions(~blocked[part])
        ends = [at(alley, (a + b) / 2, y, xs[part[1]], ys[part[0]]) for y in (450, -1150)]
        if ends[0] < 0 or ends[0] != ends[1]:
            faults.append(f"{what[0].upper()}{what[1:]} is blocked")
    fall = (labels == home) & ~ground
    if fall.any():
        j, i = np.argwhere(fall)[0]
        faults.append(f"You can walk off the ground near X {xs[i]:.0f}, Y {ys[j]:.0f} ({fall.sum() * cell * cell / 1e4:.1f} m2)")
    return faults


def flicker_faults(rows, parts) -> list[str]:
    """No two flat faces share a plane, face the same way and overlap: Unreal would flicker between them."""
    planes: dict[tuple, list] = {}
    for index, row in enumerate(rows):
        for number, (tris, _, _) in enumerate(placed(row, parts)):
            normal = np.cross(tris[:, 1] - tris[:, 0], tris[:, 2] - tris[:, 0])
            normal /= np.maximum(np.linalg.norm(normal, axis=1, keepdims=True), 1e-9)
            for axis in range(3):
                for side in (1, -1):
                    flat = tris[normal[:, axis] * side > 0.9999]
                    if axis == 2 and side < 0:
                        flat = flat[flat[:, 0, 2] > kit.SIDEWALK_Z + 1]     # nobody sees under the ground
                    others = [a for a in range(3) if a != axis]
                    for tri in flat:
                        low, high = tri[:, others].min(axis=0), tri[:, others].max(axis=0)
                        key = (axis, side, int(round(tri[0, axis] * 5)))
                        planes.setdefault(key, []).append((low[0], high[0], low[1], high[1], index, number))
    found: dict[tuple, float] = {}
    for faces in planes.values():
        table = np.array(sorted(faces))
        for i, (u0, u1, v0, v1, index, number) in enumerate(table):
            rest = table[i + 1:np.searchsorted(table[:, 0], u1 - 0.5)]
            if not len(rest):
                continue
            wide = np.minimum(rest[:, 1], u1) - np.maximum(rest[:, 0], u0)
            tall = np.minimum(rest[:, 3], v1) - np.maximum(rest[:, 2], v0)
            same = (rest[:, 4] == index) & (rest[:, 5] == number)
            for j in np.nonzero((wide > 0.5) & (tall > 0.5) & ~same)[0]:
                pair = tuple(sorted((rows[int(index)]["Name"], rows[int(rest[j, 4])]["Name"])))
                found[pair] = max(found.get(pair, 0), float(wide[j] * tall[j]))
    return [f"{a} and {b} will flicker: {area:.0f} cm2 of the same face" for (a, b), area in sorted(found.items())]


def sign_faults(rows) -> list[str]:
    """Every stage 2 sign on the street's two blocks is placed, or listed with the reason it isn't."""
    with SIGN_DATA.open(newline="", encoding="utf-8") as file:
        wanted = [row for row in csv.DictReader(file)
                  if row["Release"] == "Stage2" and row["Block"] in ("Kilnside_Halcyon", "Kilnside_Brickyard")]
    placed_names = {row["Name"] for row in rows}
    return [f"DT_Signs {row['Name']} is neither placed nor listed in street_layout.NOT_PLACED" for row in wanted
            if row["Name"] not in placed_names and row["Name"] not in street_layout.NOT_PLACED]


def checks(models, rows) -> tuple[list[str], dict]:
    faults = kit.size_faults(models)
    faults += [f"{m.name}: {fault}" for m in models for fault in m.faults()]
    names = [m.name for m in models]
    faults += [f"{name} in the catalog has no model" for name in kit.CATALOG if name not in names]
    if faults:
        return faults, {}
    parts = model_parts(models)
    faults += [f"{row['Name']} places {row['Asset']}, which doesn't exist" for row in rows if row["Asset"] not in parts]
    faults += [f"Two rows are called {n}" for n in {r["Name"] for r in rows} if [r["Name"] for r in rows].count(n) > 1]
    if faults:
        return faults, parts
    faults += ground_faults(rows) + wall_faults(rows) + sign_faults(rows) + clash_faults(rows, parts)
    faults += walk_faults(rows, parts) + flicker_faults(rows, parts)
    return faults, parts


# ---------------------------------------------------------------------------
# Pictures
# ---------------------------------------------------------------------------

def scene(rows, parts, keep=lambda row: True):
    mesh = story.Mesh()
    for row in rows:
        if keep(row):
            for tris, color, slot in placed(row, parts):
                mesh.add(tris, color[:3], row["Asset"], see_through=color[3] < 1 and "Glass" in slot)
    return mesh


def render(mesh, eye, forward, up, tan_h, tan_v, width, height, sky=SKY, fog=0.0, outline=True, sun=SUN):
    """Daylight on flat gray boxes, with thin dark edges so the pieces read."""
    from PIL import Image
    eye, forward, up = np.array(eye, float), np.array(forward, float), np.array(up, float)
    forward, up = forward / np.linalg.norm(forward), up / np.linalg.norm(up)
    right = np.cross(up, forward)       # Unreal is left-handed: +Y is right of +X
    w, h = width * 2, height * 2        # drawn double and shrunk, for smooth edges
    depth, ids = story.raster(mesh, eye, (forward, right, up), tan_h, tan_v, w, h)
    tris = np.asarray(mesh.tris, float)
    normal = np.cross(tris[:, 1] - tris[:, 0], tris[:, 2] - tris[:, 0])
    normal /= np.maximum(np.linalg.norm(normal, axis=1, keepdims=True), 1e-9)
    colors = np.asarray(mesh.colors, float)
    seen = ids >= 0
    image = np.empty((h, w, 3))
    image[:] = sky
    which = ids[seen]
    n = normal[which].copy()
    ys, xs = np.nonzero(seen)
    rays = forward + (((xs + 0.5) / w * 2 - 1) * tan_h)[:, None] * right + ((1 - (ys + 0.5) / h * 2) * tan_v)[:, None] * up
    n[np.sum(n * rays, axis=1) > 0] *= -1
    light = 0.42 + 0.62 * np.clip(n @ sun, 0, None) + 0.16 * n[:, 2]
    shaded = colors[which] * light[:, None]
    if fog:
        far = (1 / depth[seen]) * np.linalg.norm(rays, axis=1)
        mist = 1 - np.exp(-far * fog)
        shaded = shaded * (1 - mist[:, None]) + np.array(sky) * mist[:, None]
    image[seen] = shaded
    if outline:
        away = np.where(seen, 1 / np.where(seen, depth, 1), 1e12)
        facing = np.zeros((h, w, 3))
        facing[seen] = n
        edge = np.zeros((h, w), bool)
        for axis in (0, 1):
            step = np.abs(np.diff(away, axis=axis)) > 0.012 * np.minimum(away.take(range(1, away.shape[axis]), axis),
                                                                          away.take(range(0, away.shape[axis] - 1), axis))
            turn = np.sum(np.diff(facing, axis=axis) ** 2, axis=2) > 0.3
            edge[(slice(1, None), slice(None)) if axis == 0 else (slice(None), slice(1, None))] |= step | turn
        image[edge] *= 0.45
    out = (np.clip(image, 0, 1) ** (1 / 2.2) * 255 + 0.5).astype(np.uint8)
    return Image.fromarray(out).resize((width, height), Image.LANCZOS)


def flat_view(mesh, center, forward, up, width_cm, height_cm, scale, sky=(0.8, 0.8, 0.78), sun=SUN):
    """A straight-on drawing with no perspective: a camera very far away with a very narrow view."""
    far = 1e6
    forward = np.array(forward, float)
    eye = np.array(center, float) - forward * far
    return render(mesh, eye, forward, up, width_cm / 2 / far, height_cm / 2 / far, int(width_cm * scale),
                  int(height_cm * scale), sky=sky, sun=sun)


def look(mesh, eye, target, fov, width, height, fog=0.00004):
    forward = np.array(target, float) - np.array(eye, float)
    forward /= np.linalg.norm(forward)
    up = np.array([0.0, 0.0, 1.0]) - forward * forward[2]
    tan_h = math.tan(math.radians(fov) / 2)
    return render(mesh, eye, forward, up, tan_h, tan_h * height / width, width, height, fog=fog)


def font(size):
    from PIL import ImageFont
    return ImageFont.load_default(size=size)


def write(draw, at, text, size=15, fill=(20, 20, 20), anchor="mm", halo=(245, 243, 236)):
    draw.text(at, text, font=font(size), fill=fill, anchor=anchor, stroke_width=3, stroke_fill=halo)


def plan_picture(rows, parts):
    """The plan seen from above, then both sides of the street seen straight on."""
    from PIL import Image, ImageDraw
    x0, x1, y0, y1, s = -5300, 3350, -1750, 3650, 0.19
    center = ((x0 + x1) / 2, (y0 + y1) / 2, 0)
    top = flat_view(scene(rows, parts, lambda r: r["Asset"] != "SM_Walk_Roof"), center, (0, 0, -1), (0, -1, 0),
                    x1 - x0, y1 - y0, s, sky=(0.72, 0.7, 0.66))
    at = lambda x, y: ((x - x0) * s, (y - y0) * s)
    draw = ImageDraw.Draw(top)
    for name, x, y in (("Walk-up", -4110, -360), ("Walk-up", -2010, -360), ("The Halcyon", -30, -360), ("Walk-up", 2070, -360),
                       ("Kiln yard", -4200, 3050), ("The brick row (ground floor: shops)", -700, 2760),
                       ("Sunup Grocery", 2700, 2760)):
        write(draw, at(x, y), name, 17)
    write(draw, at(-4100, -1300), "yard (fenced)", 13)
    for x in (-3060, 1020):
        write(draw, at(x, -600), "alley", 12)
    write(draw, at(-3300, 1145), "Tallow Street", 22)
    write(draw, at(-200, 1945), "bus stop", 13)
    write(draw, at(-100, 120), "4B's window is above the front door", 13)
    write(draw, (at(x0, 1145)[0] + 4, at(x0, 1145)[1] - 30), "Kiln St", 14, anchor="lm")
    write(draw, (at(x1, 1145)[0] - 4, at(x1, 1145)[1] - 30), "Arch St", 14, anchor="rm")
    # The street section, dimensioned.
    x = at(850, 0)[0]
    edge = kit.SOUTH_FACE_Y
    for label, width in (("sidewalk 3.0", 300), ("parking 2.5", 250), ("lane 3.25", 325), ("lane 3.25", 325),
                         ("parking 2.5", 250), ("sidewalk 3.0", 300)):
        a, b = at(0, edge)[1], at(0, edge + width)[1]
        draw.line([(x, a), (x, b)], fill=(150, 30, 20), width=2)
        draw.line([(x - 5, a), (x + 5, a)], fill=(150, 30, 20), width=2)
        draw.line([(x - 5, b), (x + 5, b)], fill=(150, 30, 20), width=2)
        write(draw, (x + 9, (a + b) / 2), label, 13, (120, 20, 10), "lm")
        edge += width
    write(draw, (x, at(0, edge)[1] + 11), "17.5 m wall to wall", 13, (120, 20, 10))
    # Scale bar and north.
    a, b = at(-5200, 3500), at(-4200, 3500)
    draw.line([a, b], fill=(20, 20, 20), width=3)
    write(draw, ((a[0] + b[0]) / 2, a[1] - 11), "10 m", 14)
    nx, ny = at(3150, -950)
    draw.polygon([(nx, ny - 16), (nx - 7, ny + 8), (nx + 7, ny + 8)], fill=(20, 20, 20))
    write(draw, (nx, ny + 20), "N", 14)

    # Elevations, each looking at its face from the street.
    sides = []
    for title, keep, forward, cx, fy in (
            ("The Halcyon side, seen from the street (4B's window is the top floor's offset one)",
             lambda r: r["Folder"].startswith("Street/Halcyon") or (r["Folder"] == "Street/Signs" and r["Y"] < 300),
             (0, -1, 0), (x0 + x1) / 2, 270),
            ("The Brickyard side, seen from the street (west is on the right)",
             lambda r: r["Folder"] == "Street/Brickyard" or (r["Folder"] == "Street/Signs" and r["Y"] >= 1800),
             (0, 1, 0), (x0 + x1) / 2, 2020)):
        # The sun comes from over the viewer's shoulder, so neither face is in shadow.
        sun = np.array([-0.35, -0.55 * forward[1], 0.75]) / np.linalg.norm([-0.35, 0.55, 0.75])
        pic = flat_view(scene(rows, parts, keep), (cx, fy, -250), forward, (0, 0, 1), x1 - x0, 1700, s, sun=sun)
        sides.append((title, pic))
    sheet = Image.new("RGB", (top.width, top.height + sum(p.height + 34 for _, p in sides) + 34), (245, 243, 236))
    draw = ImageDraw.Draw(sheet)
    write(draw, (12, 17), "Tallow Street, the first street: plan (north up) and both faces", 20, anchor="lm")
    sheet.paste(top, (0, 34))
    y = 34 + top.height
    for title, pic in sides:
        write(draw, (12, y + 17), title, 15, anchor="lm")
        sheet.paste(pic, (0, y + 34))
        y += pic.height + 34
    return sheet


VIEW_LIST = [   # title, eye, target, horizontal field of view
    ("Leaning out of 4B's window, looking down at the street", (-100, 295, 170), (-100, 1700, -880), 84),
    ("The west end, looking east", (-4950, 1010, -820), (0, 1145, -780), 70),
    ("The east end, looking west", (3400, 1145, -800), (-2000, 1145, -780), 68),
    ("The Halcyon's front door, from across the street", (380, 1650, -830), (-150, 270, -590), 68),
    ("The bus stop and Sunup Grocery", (-1300, 700, -760), (1500, 2000, -830), 72),
    ("From above the east end, looking west", (6300, 1300, 2200), (-700, 1100, -950), 52),
]


def views_picture(rows, parts):
    from PIL import Image, ImageDraw
    mesh = scene(rows, parts)
    w, h = 800, 500
    sheet = Image.new("RGB", (w * 2 + 8, (h + 28) * 3 + 8), (245, 243, 236))
    draw = ImageDraw.Draw(sheet)
    for i, (title, eye, target, fov) in enumerate(VIEW_LIST):
        x, y = (i % 2) * (w + 8), (i // 2) * (h + 28)
        write(draw, (x + 8, y + 14), title, 16, anchor="lm")
        sheet.paste(look(mesh, eye, target, fov, w, h), (x, y + 28))
    return sheet


def pieces_picture(parts):
    """A contact sheet of every new piece, seen from its front left."""
    from PIL import Image, ImageDraw
    cw, ch, cols = 260, 260, 7
    rows_needed = math.ceil(len(kit.CATALOG) / cols)
    sheet = Image.new("RGB", (cw * cols, ch * rows_needed + 40), (245, 243, 236))
    draw = ImageDraw.Draw(sheet)
    write(draw, (12, 20), f"The first street's kit: {len(kit.CATALOG)} new pieces (width x depth x height in cm)", 20, anchor="lm")
    for i, piece in enumerate(kit.CATALOG.values()):
        x, y = (i % cols) * cw, 40 + (i // cols) * ch
        row = {"Asset": piece.name, "X": 0, "Y": 0, "Z": 0, "Yaw": 0, "ScaleX": 1, "ScaleY": 1, "ScaleZ": 1, "Folder": ""}
        mesh = scene([row], parts)
        points = np.asarray(mesh.tris, float).reshape(-1, 3)
        low, high = points.min(axis=0), points.max(axis=0)
        middle = (low + high) / 2
        radius = np.linalg.norm(high - low) / 2
        steep = 38 if piece.anchor == "ground" else 16
        direction = np.array([-0.45, 0.89, 0.0]) * math.cos(math.radians(steep)) + [0, 0, math.sin(math.radians(steep))]
        eye = middle + direction / np.linalg.norm(direction) * radius * 4.4
        sheet.paste(look(mesh, eye, middle, 34, cw - 6, ch - 46, fog=0), (x + 3, y))
        write(draw, (x + cw / 2, y + ch - 34), piece.name.removeprefix("SM_"), 14)
        write(draw, (x + cw / 2, y + ch - 14), f"{piece.w:g} x {piece.d:g} x {piece.h:g}", 13, (90, 90, 90))
    return sheet


def write_layout(rows):
    with LAYOUT.open("w", newline="", encoding="utf-8") as file:
        writer = csv.DictWriter(file, fieldnames=COLUMNS, lineterminator="\n")
        writer.writeheader()
        writer.writerows(rows)


def main() -> int:
    parser = argparse.ArgumentParser(description="Make the first street's gray boxes.")
    parser.add_argument("--check", action="store_true", help="only run the checks, write nothing")
    parser.add_argument("--no-pictures", action="store_true", help="skip the three pictures")
    args = parser.parse_args()

    models = street_buildings.models() + street_pieces.models()
    rows = street_layout.rows()
    faults, parts = checks(models, rows)
    if faults:
        print("\n".join(faults[:40]))
        print(f"{len(faults)} problem(s).")
        return 1
    triangles = sum(len(tris) for name, plist in parts.items() if name in kit.CATALOG for tris, _, _ in plist)
    print(f"{len(models)} pieces ({triangles} triangles), {len(rows)} places in the layout: all checks pass.")
    if args.check:
        return 0
    write_models(models, TOOL_NAME, RECIPE_VERSION)
    write_layout(rows)
    print(f"Wrote {LAYOUT.relative_to(ROOT)}")
    if not args.no_pictures:
        for path, picture in ((PLAN, lambda: plan_picture(rows, parts)), (VIEWS, lambda: views_picture(rows, parts)),
                              (PIECES, lambda: pieces_picture(parts))):
            picture().save(path)
            print(f"Drew {path.relative_to(ROOT)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
