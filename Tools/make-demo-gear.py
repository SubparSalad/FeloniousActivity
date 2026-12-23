#!/usr/bin/env python3
"""Makes the better grow lamp, pocket scale and zip bags that replace their gray boxes.

Same file names, pivots and real sizes as the gray boxes, so they drop into the room
in the same places. The slot names are the gray boxes' too, except the bags' film,
which is Demo_BagFilm. Run it from the repository root:

    python3 Tools/make-demo-gear.py            (all five models)
    python3 Tools/make-demo-gear.py Baggie     (only the ones with Baggie in the name)

It needs numpy. The buds in the bags are budkit.py's, the same shape as the plant's.
"""

from __future__ import annotations

import math

import budkit
import meshkit
from meshkit import (Model, Part, box, cylinder, ellipsoid, merge, quad, rod, bend, rot_x, rot_y, rot_z,
                     smooth_normals, surface, torus, write_models, part_of_name)

import numpy as np

MADE = "2026-12-23"

meshkit.MATERIALS.update({
    "Gear_Anodized": {"color": (0.045, 0.048, 0.055, 1), "metal": 0.6, "rough": 0.42},
    "Gear_Heatsink": {"color": (0.42, 0.43, 0.45, 1), "metal": 1.0, "rough": 0.42},
    "Gear_Board": {"color": (0.62, 0.63, 0.6, 1), "metal": 0.0, "rough": 0.55},
    "Gear_ScaleFace": {"color": (0.018, 0.02, 0.024, 1), "metal": 0.0, "rough": 0.22},
    "Gear_Button": {"color": (0.17, 0.18, 0.2, 1), "metal": 0.0, "rough": 0.45},
    "Gear_Mark": {"color": (0.75, 0.76, 0.74, 1), "metal": 0.0, "rough": 0.6},
    "Gear_Brush": {"color": (0.45, 0.46, 0.48, 1), "metal": 1.0, "rough": 0.5},
    # Clearer than Graybox_BagPlastic, so what is inside reads at a glance. It has its own name because other
    # models in the same Unreal folder use that one, and only one material of a name can be kept there.
    "Demo_BagFilm": {"color": (0.88, 0.93, 0.97, 0.08), "metal": 0.0, "rough": 0.12, "blend": True, "two_sided": True},
    "Gear_BagSeal": {"color": (0.82, 0.88, 0.93, 0.45), "metal": 0.0, "rough": 0.25, "blend": True, "two_sided": True},
    "Gear_Zip": {"color": (0.05, 0.22, 0.55, 1), "metal": 0.0, "rough": 0.35},
})


# ---------------------------------------------------------------------------
# Rounded slabs
# ---------------------------------------------------------------------------

def outline(w, d, r, steps=6):
    """Points and outward directions around a rounded rectangle, counter-clockwise."""
    out = []
    corners = ((w / 2 - r, d / 2 - r, 0), (-w / 2 + r, d / 2 - r, 90),
               (-w / 2 + r, -d / 2 + r, 180), (w / 2 - r, -d / 2 + r, 270))
    for cx, cy, start in corners:
        for i in range(steps + 1):
            a = math.radians(start + 90 * i / steps)
            out.append((cx + r * math.cos(a), cy + r * math.sin(a), math.cos(a), math.sin(a)))
    return out


def band(a, za, b, zb) -> Part:
    """The strip of faces from outline a at height za to outline b at height zb, b being higher or further in."""
    n = len(a)
    pos, nrm, uv, idx = [], [], [], []
    for i in range(n):
        (ax, ay, nx, ny), (bx, by, _, _) = a[i], b[i]
        inset = (ax - bx) * nx + (ay - by) * ny
        rise = zb - za
        normal = np.array([nx * rise, ny * rise, inset])
        normal /= np.linalg.norm(normal) or 1
        for p in ((ax, ay, za), (bx, by, zb)):
            pos.append(p), nrm.append(normal), uv.append((i / n, p[2] / 100))
    for i in range(n):
        q, s = 2 * i, 2 * ((i + 1) % n)
        idx += [q, s, s + 1, q, s + 1, q + 1]
    return Part(pos, nrm, uv, idx)


def cap(points, z, up=True) -> Part:
    mid = np.mean([(p[0], p[1]) for p in points], axis=0)
    pos = [(mid[0], mid[1], z)] + [(p[0], p[1], z) for p in points]
    n = len(points)
    idx = []
    for i in range(n):
        j = (i + 1) % n
        idx += [0, 1 + i, 1 + j] if up else [0, 1 + j, 1 + i]
    return Part(pos, [(0, 0, 1 if up else -1)] * len(pos), [(p[0] / 100, -p[1] / 100) for p in pos], idx)


def slab(w, d, r, z0, z1, center=(0, 0), bevel=0.0) -> Part:
    """A rounded rectangle with thickness, its top and bottom edges chamfered by `bevel`."""
    outer = outline(w, d, r)
    parts = []
    if bevel:
        inner = outline(w - 2 * bevel, d - 2 * bevel, max(r - bevel, 0.02))
        parts += [band(inner, z0, outer, z0 + bevel), band(outer, z0 + bevel, outer, z1 - bevel),
                  band(outer, z1 - bevel, inner, z1), cap(inner, z1), cap(inner, z0, up=False)]
    else:
        parts += [band(outer, z0, outer, z1), cap(outer, z1), cap(outer, z0, up=False)]
    return merge(parts).moved(None, (center[0], center[1], 0))


def frame(w, d, r, border, z0, z1, center=(0, 0)) -> Part:
    """A rounded rectangular rim with a hole in it."""
    outer = outline(w, d, r)
    inner = outline(w - 2 * border, d - 2 * border, max(r - border, 0.05))
    n = len(outer)

    def flat_ring(z, up):
        pos = [(p[0], p[1], z) for p in outer] + [(p[0], p[1], z) for p in inner]
        idx = []
        for i in range(n):
            j = (i + 1) % n
            quad_ = [i, j, n + j, i, n + j, n + i]
            idx += quad_ if up else [quad_[k] for k in (0, 2, 1, 3, 5, 4)]
        return Part(pos, [(0, 0, 1 if up else -1)] * len(pos), [(p[0] / 100, -p[1] / 100) for p in pos], idx)

    wall = band(inner, z0, inner, z1)
    inside = Part(wall.pos, -wall.nrm, wall.uv, wall.idx.reshape(-1, 3)[:, ::-1])
    return merge([band(outer, z0, outer, z1), inside, flat_ring(z1, True), flat_ring(z0, False)]).moved(
        None, (center[0], center[1], 0))


# ---------------------------------------------------------------------------
# The grow lamp
# ---------------------------------------------------------------------------

def lamp() -> Model:
    m = Model("SM_GrowLamp_GC75", "Growing", "7. The lamp and its height (#269)",
              "Cheap LED panel, 32 x 22 cm: heat-sink fins, driver box, a hang eye in the middle and one at each end, "
              "rows of diodes. The whole lit face is its own slot, for a glowing material",
              "Top center, where it hangs", made=MADE)
    face = -6.55
    # the rim round the face, the glowing plate behind the diodes and the plate the fins stand on
    m.add("Gear_Anodized", frame(32, 22, 1.4, 0.9, face, -5.3))
    m.add("Gear_Anodized", slab(32, 22, 1.4, -5.3, -4.8, bevel=0.15))
    m.add("Graybox_Emitter", slab(30.3, 20.3, 0.55, -6.15, -5.3))    # its edge tucks into the rim: no dark seam
    for y in np.linspace(-9.6, 9.6, 17):
        m.add("Gear_Heatsink", box((28.5, 0.32, 1.5), (0, y, -4.05)))
    # driver box on top of the fins
    m.add("Graybox_Plastic", slab(13.5, 7.6, 0.8, -3.3, -1.35, bevel=0.3))
    m.add("Gear_Board", box((4.8, 3.0, 0.04), (-3.45, 0, -1.34)))
    for k in range(4):
        m.add("Gear_Anodized", box((0.3, 4.6, 0.05), (2.2 + 0.8 * k, 0, -1.34)))
    for x in (-5.9, 5.9):
        for y in (-3.0, 3.0):
            m.add("Gear_Heatsink", cylinder(0.3, 0.3, 0.12, 10, z0=-1.36).moved(None, (x, y, 0)))
    # the eye in the middle: the cord (SM_LampHanger) ends on the pivot, so the crimp round its end reaches Z 0
    m.add("Gear_Heatsink", cylinder(0.75, 0.62, 0.25, 16, z0=-1.36),
          torus(0.5, 0.16, 360, 16, 8).moved(None, (0, 0, -(0.5 + 0.16))),
          cylinder(0.34, 0.32, 0.3, 12, z0=-0.3))
    # hang eyes on a strap at each end, their tops just under the pivot
    for x in (-12.5, 12.5):
        m.add("Gear_Anodized", slab(1.8, 14.0, 0.4, -3.3, -2.75, center=(x, 0), bevel=0.12))
        for y in (-6.0, 6.0):
            m.add("Gear_Anodized", box((1.4, 1.2, 1.6), (x, y, -4.0)))
        m.add("Gear_Heatsink", torus(0.95, 0.24, 360, 20, 8).moved(None, (x, 0, -1.24)),
              cylinder(0.5, 0.4, 0.8, 10, z0=-2.8).moved(None, (x, 0, 0)))
    # the driver's cord: out through its gland and into a terminal cover on the fins
    m.add("Graybox_Dark", cylinder(0.65, 0.5, 0.9, 12).moved(rot_y(90), (6.7, 1.5, -2.35)),
          rod(bend((7.4, 1.5, -2.35), (10.4, 1.5, -2.35), (10.4, 5.4, -2.85), (7.9, 5.4, -2.85), radius=1.4), 0.32, 8),
          cylinder(0.45, 0.4, 0.45, 12).moved(rot_y(90), (8.45, 5.4, -2.85)))
    m.add("Graybox_Plastic", slab(2.4, 1.7, 0.35, -3.35, -2.4, center=(7.3, 5.4), bevel=0.15))
    for x in (6.55, 8.05):
        m.add("Gear_Heatsink", cylinder(0.18, 0.18, 0.1, 10, z0=-2.41).moved(None, (x, 5.4, 0)))
    # rows of diodes, in the same glowing slot as the plate they sit on: together they are the lit face
    for y in np.linspace(-8.1, 8.1, 7):
        for x in np.linspace(-13.0, 13.0, 12):
            m.add("Graybox_Emitter", box((1.25, 1.25, 0.12), (x, y, -6.2)),
                  cylinder(0.34, 0.5, 0.29, 8, z0=face).moved(None, (x, y, 0)))
    return m


# ---------------------------------------------------------------------------
# The pocket scale
# ---------------------------------------------------------------------------

def scale() -> Model:
    m = Model("SM_Scale_Pocket", "Products", "9. The scale and the bags (#68)",
              "Pocket scale, 12.5 x 7 cm: rounded body, brushed steel platform, three buttons, recessed display. "
              "Put buds on the platform at Z 2.3 cm; the display is its own slot", "Center of the base", made=MADE)
    m.add("Graybox_Plastic", slab(12.5, 7.0, 1.1, 0.22, 2.0, bevel=0.35))
    for x in (-5.0, 5.0):
        for y in (-2.4, 2.4):
            m.add("Graybox_Dark", cylinder(0.45, 0.5, 0.24, 12).moved(None, (x, y, 0)))
    # platform: a dark well, the steel plate and its brush strokes
    m.add("Gear_ScaleFace", slab(6.5, 6.5, 0.75, 1.96, 2.02, center=(-2.6, 0)))
    m.add("Graybox_Metal", slab(6.15, 6.15, 0.6, 2.05, 2.295, center=(-2.6, 0), bevel=0.09))
    rng = np.random.default_rng(7)
    for y in np.linspace(-2.6, 2.6, 27):
        length = rng.uniform(3.6, 5.2)
        shift = rng.uniform(-0.5, 0.5) * (5.4 - length)
        m.add("Gear_Brush", quad(length, rng.uniform(0.025, 0.07), (-2.6 + shift, y, 2.3)))
    # face plate, with a raised rim round the display so it sits down in it
    m.add("Gear_ScaleFace", slab(4.9, 6.2, 0.5, 1.96, 2.015, center=(3.5, 0)))
    m.add("Gear_Anodized", frame(4.2, 2.4, 0.3, 0.32, 2.0, 2.24, center=(3.6, 1.25)))
    m.add("Graybox_Screen", quad(3.6, 1.8, (3.6, 1.25, 2.03)))
    # buttons: power, tare, unit
    for x in (2.05, 3.55, 5.05):
        m.add("Gear_Button", slab(1.2, 1.05, 0.4, 2.0, 2.22, center=(x, -1.6), bevel=0.08))
    m.add("Gear_Mark", meshkit.ring(0.2, 0.29, 2.225, 18).moved(None, (2.05, -1.6, 0)),
          box((0.09, 0.32, 0.012), (2.05, -1.38, 2.226)),
          box((0.52, 0.11, 0.012), (3.55, -1.4, 2.226)), box((0.11, 0.48, 0.012), (3.55, -1.66, 2.226)),
          meshkit.ring(0.11, 0.2, 2.225, 14).moved(None, (5.0, -1.52, 0)),
          box((0.09, 0.5, 0.012), (5.18, -1.68, 2.226)), box((0.32, 0.09, 0.012), (5.04, -1.9, 2.226)))
    m.add("Gear_Mark", box((2.2, 0.07, 0.01), (3.55, -2.65, 2.02)))
    return m


# ---------------------------------------------------------------------------
# Buds
# ---------------------------------------------------------------------------

def clump(rng, length, radius) -> dict[str, list[Part]]:
    """One trimmed bud lying along +X, built like the buds on the plant."""
    return budkit.bud(rng, (-length / 2, 0, 0), (1, 0, 0), length, radius, "trimmed")


# ---------------------------------------------------------------------------
# Zip bags
# ---------------------------------------------------------------------------

HALF_W, HALF_D = 3.75, 5.0
ZIP_Y = 3.75


def half_width(y, corner=0.65):
    over = max(0.0, abs(y) - (HALF_D - corner))
    return HALF_W - corner + math.sqrt(max(0.0, corner * corner - over * over))


def ease(t):
    t = min(max(t, 0.0), 1.0)
    return t * t * (3 - 2 * t)


def film_height(x, y, fill, top):
    """How high the upper sheet is: it swells from the seals to hold what is below y = top."""
    z = 0.09 + 0.012 * math.sin(3.1 * x + 1.3 * y) * math.sin(2.3 * y - x)
    if fill:
        across = min(abs(x) / (HALF_W - 0.22), 1.0)
        side = max(0.0, 1 - across ** 5) ** 0.6
        low = ease((y + 4.75) / 0.85) ** 0.6
        high = ease((top - y) / 0.8) ** 0.6
        z += (fill - z) * side * low * high
        z += 0.025 * math.sin(4.0 * x + 2.0 * y) * math.sin(3.0 * y) * side * low
    return z


def sheet(x_fn, ys, z_fn, nu=28) -> Part:
    """A sheet of film across the bag, rows at the heights ys."""
    us = np.sin(np.linspace(-math.pi / 2, math.pi / 2, nu + 1))   # closer together at the sides
    pos = np.array([(u * x_fn(y), y, z_fn(u * x_fn(y), y)) for y in ys for u in us])
    row = nu + 1
    idx = []
    for j in range(len(ys) - 1):
        for i in range(nu):
            a = j * row + i
            idx += [a, a + 1, a + row + 1, a, a + row + 1, a + row]
    idx = np.array(idx)
    uv = [((i / nu), j / (len(ys) - 1)) for j in range(len(ys)) for i in range(row)]
    return Part(pos, smooth_normals(pos, idx), uv, idx)


def cut(poly, axis, limit, keep):
    """The part of a polygon of (point, normal) pairs on one side of a line: keep 1 is above the limit, -1 below."""
    out = []
    for i, (p, n) in enumerate(poly):
        q, m = poly[(i + 1) % len(poly)]
        here, there = keep * (p[axis] - limit), keep * (q[axis] - limit)
        if here >= 0:
            out.append((p, n))
        if here * there < 0:
            t = here / (here - there)
            on = p + t * (q - p)
            on[axis] = limit
            out.append((on, n + t * (m - n)))
    return out


def draped(film, center, width, height, lift=0.02) -> Part:
    """A label lying on the film: the film's own faces, cut to a rectangle and lifted a hair, mapped from 0 to 1."""
    x0, x1 = center[0] - width / 2, center[0] + width / 2
    y0, y1 = center[1] - height / 2, center[1] + height / 2
    pos, nrm, idx = [], [], []
    for corners in film.idx.reshape(-1, 3):
        poly = [(film.pos[i], film.nrm[i]) for i in corners]
        for axis, limit, keep in ((0, x0, 1), (0, x1, -1), (1, y0, 1), (1, y1, -1)):
            poly = cut(poly, axis, limit, keep)
        if len(poly) >= 3:
            first = len(pos)
            pos += [p + (0, 0, lift) for p, _ in poly]
            nrm += [n / np.linalg.norm(n) for _, n in poly]
            idx += [first + k for i in range(1, len(poly) - 1) for k in (0, i, i + 1)]
    pos = np.array(pos)
    _, one, back = np.unique(pos.round(6), axis=0, return_index=True, return_inverse=True)   # join where faces meet
    pos = pos[one]
    uv = np.stack([(pos[:, 0] - x0) / width, (y1 - pos[:, 1]) / height], axis=1)
    return Part(pos, np.array(nrm)[one], uv, back.reshape(-1)[idx])


def outline_tube(radius, z) -> Part:
    """The welded edge round the two sides and the bottom."""
    ys = np.linspace(-HALF_D + 0.65, ZIP_Y, 8)
    left = [(-half_width(y) + radius, y, z) for y in ys[::-1]]
    arc = [(-HALF_W + 0.65 - (0.65 - radius) * math.cos(a), -HALF_D + 0.65 - (0.65 - radius) * math.sin(a), z)
           for a in np.linspace(0, math.pi / 2, 7)]
    arc2 = [(-x, y, z) for x, y, z in arc[::-1]]
    right = [(half_width(y) - radius, y, z) for y in ys]
    path = left + arc[1:] + arc2 + right[1:]
    return rod(path, radius, 6)


def lit_right(part) -> Part:
    """Drops the odd sliver that pressing a bud flat has folded over."""
    tri = part.idx.reshape(-1, 3)
    p = part.pos
    face = np.cross(p[tri[:, 1]] - p[tri[:, 0]], p[tri[:, 2]] - p[tri[:, 0]])
    keep = np.einsum("ij,ij->i", face, part.nrm[tri].sum(axis=1)) > 0
    return Part(part.pos, part.nrm, part.uv, tri[keep])


def bag(name, what, fill, top, buds, label_at=None, feature="9. The scale and the bags (#195)") -> Model:
    m = Model(name, "Products", feature, what, "Center of the base", made=MADE)
    ys = np.unique(np.concatenate([np.linspace(-HALF_D, -HALF_D + 0.7, 7), np.linspace(-HALF_D + 0.7, HALF_D - 0.7, 34),
                                   np.linspace(HALF_D - 0.7, HALF_D, 7)]))
    film = sheet(half_width, ys, lambda x, y: film_height(x, y, fill, top))
    m.add("Demo_BagFilm", film, sheet(half_width, ys, lambda x, y: 0.02))
    # welded edges, the opening's lip and the zip: two ridges with a colored line between
    m.add("Gear_BagSeal", outline_tube(0.09, 0.09),
          rod([(-half_width(4.97) + 0.1, 4.93, 0.07), (half_width(4.97) - 0.1, 4.93, 0.07)], 0.05, 6))
    for y in (ZIP_Y - 0.02, ZIP_Y + 0.34):
        m.add("Gear_BagSeal", rod([(-HALF_W + 0.08, y, 0.14), (HALF_W - 0.08, y, 0.14)], 0.1, 8))
    m.add("Gear_Zip", box((7.36, 0.17, 0.08), (0, ZIP_Y + 0.16, 0.19)))

    rng = np.random.default_rng(23)
    for x, y, z, yaw, length, radius in buds:
        parts = clump(rng, length, radius)
        turn = rot_z(yaw) @ rot_x(rng.uniform(-40, 40))
        moved = {slot: [p.moved(turn, (x, y, z)) for p in ps] for slot, ps in parts.items() if ps}
        every = np.vstack([p.pos for ps in moved.values() for p in ps])
        # press the bud down to follow the film over it, so it stays between the two sheets
        low = every[:, 2].min()
        floor = max(low, 0.06)
        tall = every[:, 2].max() - low
        for slot, ps in moved.items():
            for p in ps:
                room = np.array([film_height(px, py, fill, top) - 0.05 for px, py, _ in p.pos])
                press = np.clip((room - floor) / tall, 0.2, 1.0)
                pos = p.pos.copy()
                pos[:, 1] = np.clip(pos[:, 1], -HALF_D + 0.14, ZIP_Y - 0.08)
                edge = np.array([half_width(py) - 0.2 for py in pos[:, 1]])
                pos[:, 0] = np.clip(pos[:, 0], -edge, edge)
                pos[:, 2] = floor + (pos[:, 2] - low) * press
                # a point moved in from an edge or the zip can end up above the film there: bring it back under
                pos[:, 2] = np.minimum(pos[:, 2], [film_height(px, py, fill, top) - 0.02 for px, py, _ in pos])
                m.add(slot, lit_right(Part(pos, smooth_normals(pos, p.idx), p.uv, p.idx)))
    if label_at:
        m.add("Graybox_Label", draped(film, label_at, 5.0, 3.2))
    return m


# x, y, lowest z, turn, length, thickness (half)
FULL_BUDS = [
    (-1.9, -3.25, 0.55, 20, 2.5, 0.78), (0.4, -3.3, 0.6, -15, 2.4, 0.8), (2.2, -3.1, 0.55, 75, 2.3, 0.72),
    (-2.3, -1.3, 0.6, 95, 2.4, 0.75), (-0.1, -1.6, 0.6, 35, 2.6, 0.85), (2.25, -0.7, 0.6, -70, 2.4, 0.75),
    (-1.7, 0.8, 0.6, -30, 2.5, 0.82), (0.5, 0.5, 0.6, 60, 2.4, 0.8), (2.0, 1.4, 0.55, 15, 2.2, 0.74),
    (-2.1, 2.2, 0.5, 70, 2.0, 0.68), (-0.1, 2.15, 0.55, -5, 2.5, 0.75), (1.9, 2.55, 0.45, -45, 1.7, 0.6),
    (-0.9, -2.5, 0.85, -60, 1.9, 0.65), (1.1, 1.65, 0.8, 100, 1.7, 0.6),
    (-2.75, -0.2, 0.35, 85, 1.6, 0.55), (2.8, 0.55, 0.35, 92, 1.7, 0.55), (-1.1, 2.3, 0.6, 8, 1.8, 0.6),
    (1.0, 2.35, 0.6, -10, 1.6, 0.55),
]
PART_BUDS = [
    (-2.0, -3.3, 0.45, 25, 2.3, 0.7), (0.15, -3.3, 0.5, -12, 2.5, 0.75), (2.15, -3.3, 0.45, 70, 2.1, 0.68),
    (-1.55, -1.9, 0.45, 80, 2.2, 0.7), (0.7, -2.0, 0.5, 40, 2.3, 0.72), (2.5, -1.5, 0.35, -75, 1.6, 0.52),
    (-2.6, -0.75, 0.3, -40, 1.4, 0.45),
]


def models() -> list[Model]:
    return [
        lamp(), scale(),
        bag("SM_Baggie_Empty", "Empty zip bag, 7.5 x 10 cm, lying flat: clear film and a zip strip", 0.0, 0.0, []),
        bag("SM_Baggie_Part", "Zip bag about half full, 7.5 x 10 cm: buds in the bottom half under clear film. "
            # its label is higher up than the full bag's, on the flat film over the buds, so it doesn't fold
            "The label is its own slot, for the product's name", 1.3, 0.5, PART_BUDS, label_at=(0, 2.0)),
        bag("SM_Baggie_Filled", "Full zip bag, 7.5 x 10 x 1.6 cm: buds under clear film up to the zip. "
            "The label is its own slot, for the product's name", 1.55, 3.55, FULL_BUDS, label_at=(0, 1.2),
            feature="9. The scale and the bags (#195), 10. Name your product (#229)"),
    ]


def main() -> None:
    only = part_of_name(__doc__.splitlines()[0])
    write_models(models(), "Tools/make-demo-gear.py", "1", only, kind="3D model", status="Try")


if __name__ == "__main__":
    main()
