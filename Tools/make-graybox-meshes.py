#!/usr/bin/env python3
"""Make version one's gray-box models from code, for free.

The one-room demo stays in gray boxes until the fun check. Plain boxes for the
room and big furniture are quick to place in Unreal (week 3 of the learning
guide does exactly that). This script makes the gray boxes that are fiddly to
build from cubes: the plant at each growth stage, the props you pick up and
use, the wall clock's hands and the front door. Each one has:

- its real size, so the room reads true from the first day;
- its pivot where the game needs it: the base for things that sit, the hinge
  for the door, the hanging point for the lamp, the center for the clock hands;
- material slots for the parts that change in play: the soil that darkens when
  watered, the phone and scale screens, the bag label, the lamp's lit face;
- UVs in meters, so a grid texture shows true scale (screens and labels get a
  plain 0 to 1 layout instead, for a widget or a label texture).

The plant's leaves also carry a droop weight in the vertex color's alpha
(0 where a leaf joins the stem, rising toward its tip), so one material
parameter can make the whole plant droop when it's stressed (feature 5).

Run it from the repository root (it works in fish too):

    python Tools/make-graybox-meshes.py

It needs numpy (sudo pacman -S python-numpy), writes binary glTF (.glb) files
under SourceArt/, in folders that match Content/FeloniousActivity/, and
updates its rows in SourceArt/asset-log.csv.
"""

from __future__ import annotations

import csv
import json
import math
import struct
import sys
from pathlib import Path

try:
    import numpy as np
except ImportError:
    sys.exit("This script needs numpy. Install it with: sudo pacman -S python-numpy")

RECIPE_VERSION = "1"
RECIPE_DATE = "2026-12-21"

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "SourceArt"
LOG = OUT / "asset-log.csv"
TOOL_NAME = "Tools/make-graybox-meshes.py"

# Gray-box materials: a name, a flat color and how shiny it is. Props that share a
# name share one material in Unreal, which keeps the look consistent.
MATERIALS = {
    "Graybox_Plastic": {"color": (0.36, 0.37, 0.39, 1), "metal": 0.0, "rough": 0.6},
    "Graybox_Fabric": {"color": (0.17, 0.17, 0.18, 1), "metal": 0.0, "rough": 0.95},
    "Graybox_Soil": {"color": (0.17, 0.11, 0.07, 1), "metal": 0.0, "rough": 1.0},
    "Graybox_Metal": {"color": (0.72, 0.73, 0.75, 1), "metal": 1.0, "rough": 0.35},
    "Graybox_Wood": {"color": (0.55, 0.47, 0.38, 1), "metal": 0.0, "rough": 0.7},
    "Graybox_Paint": {"color": (0.78, 0.77, 0.73, 1), "metal": 0.0, "rough": 0.8},
    "Graybox_Glass": {"color": (0.8, 0.88, 0.9, 0.25), "metal": 0.0, "rough": 0.05, "blend": True},
    "Graybox_BagPlastic": {"color": (0.9, 0.92, 0.95, 0.35), "metal": 0.0, "rough": 0.3, "blend": True, "two_sided": True},
    "Graybox_Screen": {"color": (0.03, 0.035, 0.04, 1), "metal": 0.0, "rough": 0.15},
    "Graybox_Emitter": {"color": (1.0, 0.95, 0.85, 1), "metal": 0.0, "rough": 0.5, "emissive": (1.0, 0.92, 0.8)},
    "Graybox_Label": {"color": (0.95, 0.95, 0.92, 1), "metal": 0.0, "rough": 0.8},
    "Graybox_ClockFace": {"color": (0.93, 0.92, 0.88, 1), "metal": 0.0, "rough": 0.7},
    "Graybox_Dark": {"color": (0.06, 0.06, 0.06, 1), "metal": 0.0, "rough": 0.5},
    "Graybox_Cash": {"color": (0.55, 0.62, 0.5, 1), "metal": 0.0, "rough": 0.85},
    "Graybox_Stem": {"color": (0.42, 0.55, 0.27, 1), "metal": 0.0, "rough": 0.7},
    "Graybox_Leaf": {"color": (0.2, 0.45, 0.15, 1), "metal": 0.0, "rough": 0.6, "two_sided": True},
    "Graybox_Bud": {"color": (0.62, 0.7, 0.45, 1), "metal": 0.0, "rough": 0.85},
}


# ---------------------------------------------------------------------------
# Geometry. Everything is built in centimeters with Z up and the front of each
# model facing -Y. The writer turns that into glTF's meters, Y up, front +Z.
# ---------------------------------------------------------------------------

class Part:
    def __init__(self, pos, nrm, uv, idx, alpha=None):
        self.pos = np.asarray(pos, float).reshape(-1, 3)
        self.nrm = np.asarray(nrm, float).reshape(-1, 3)
        self.uv = np.asarray(uv, float).reshape(-1, 2)
        self.idx = np.asarray(idx, np.int64).reshape(-1)
        self.alpha = np.zeros(len(self.pos)) if alpha is None else np.asarray(alpha, float)

    def moved(self, rot=None, move=(0, 0, 0)) -> "Part":
        r = np.eye(3) if rot is None else rot
        return Part(self.pos @ r.T + np.asarray(move, float), self.nrm @ r.T, self.uv, self.idx, self.alpha)


def rot_x(deg):
    a = math.radians(deg)
    return np.array([[1, 0, 0], [0, math.cos(a), -math.sin(a)], [0, math.sin(a), math.cos(a)]])


def rot_y(deg):
    a = math.radians(deg)
    return np.array([[math.cos(a), 0, math.sin(a)], [0, 1, 0], [-math.sin(a), 0, math.cos(a)]])


def rot_z(deg):
    a = math.radians(deg)
    return np.array([[math.cos(a), -math.sin(a), 0], [math.sin(a), math.cos(a), 0], [0, 0, 1]])


def box(size, center=(0, 0, 0)) -> Part:
    """A box with flat faces and UVs in meters."""
    sx, sy, sz = (s / 2 for s in size)
    cx, cy, cz = center
    pos, nrm, uv, idx = [], [], [], []
    # normal, then the two in-face axes (u, v) so that u x v = normal
    faces = [((1, 0, 0), (0, 1, 0), (0, 0, 1)), ((-1, 0, 0), (0, -1, 0), (0, 0, 1)),
             ((0, 1, 0), (-1, 0, 0), (0, 0, 1)), ((0, -1, 0), (1, 0, 0), (0, 0, 1)),
             ((0, 0, 1), (1, 0, 0), (0, 1, 0)), ((0, 0, -1), (-1, 0, 0), (0, 1, 0))]
    half = np.array([sx, sy, sz])
    for n, u, v in faces:
        n, u, v = np.array(n, float), np.array(u, float), np.array(v, float)
        base = len(pos)
        for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1)):
            p = (n + a * u + b * v) * half
            pos.append(p + (cx, cy, cz))
            nrm.append(n)
            uv.append((float(np.dot(p + (cx, cy, cz), u)) / 100, -float(np.dot(p + (cx, cy, cz), v)) / 100))
        idx += [base, base + 1, base + 2, base, base + 2, base + 3]
    return Part(pos, nrm, uv, idx)


def cylinder(r_bottom, r_top, height, segments=24, z0=0.0, bottom=True, top=True, inside=False) -> Part:
    """A round or tapered cylinder standing on z0, with smooth sides and flat caps."""
    pos, nrm, uv, idx = [], [], [], []
    slope = (r_bottom - r_top) / height
    for i in range(segments + 1):
        a = 2 * math.pi * i / segments
        c, s = math.cos(a), math.sin(a)
        n = np.array([c, s, slope])
        n /= np.linalg.norm(n)
        if inside:
            n = -n
        for r, z in ((r_bottom, z0), (r_top, z0 + height)):
            pos.append((r * c, r * s, z))
            nrm.append(n)
            uv.append((a * (r_bottom + r_top) / 2 / 100, -z / 100))
    for i in range(segments):
        a, b, c2, d = 2 * i, 2 * i + 1, 2 * i + 2, 2 * i + 3
        idx += [a, c2, d, a, d, b] if not inside else [a, d, c2, a, b, d]
    part = Part(pos, nrm, uv, idx)
    caps = []
    if bottom:
        caps.append(disk(r_bottom, segments, z0, up=False))
    if top:
        caps.append(disk(r_top, segments, z0 + height, up=True))
    return merge([part] + caps)


def disk(radius, segments=24, z=0.0, up=True, unit_uv=False) -> Part:
    """A flat disk. unit_uv maps it to 0..1 (for a clock face texture)."""
    pos, nrm, uv, idx = [(0, 0, z)], [(0, 0, 1 if up else -1)], [(0.5, 0.5) if unit_uv else (0, 0)], []
    for i in range(segments + 1):
        a = 2 * math.pi * i / segments
        x, y = radius * math.cos(a), radius * math.sin(a)
        pos.append((x, y, z))
        nrm.append((0, 0, 1 if up else -1))
        uv.append((0.5 + x / (2 * radius), 0.5 - y / (2 * radius)) if unit_uv else (x / 100, -y / 100))
    for i in range(1, segments + 1):
        idx += [0, i, i + 1] if up else [0, i + 1, i]
    return Part(pos, nrm, uv, idx)


def ring(r_inner, r_outer, z, segments=24) -> Part:
    """A flat ring facing up, like the rim of a pot."""
    pos, nrm, uv, idx = [], [], [], []
    for i in range(segments + 1):
        a = 2 * math.pi * i / segments
        for r in (r_inner, r_outer):
            pos.append((r * math.cos(a), r * math.sin(a), z))
            nrm.append((0, 0, 1))
            uv.append((r * math.cos(a) / 100, -r * math.sin(a) / 100))
    for i in range(segments):
        a, b, c, d = 2 * i, 2 * i + 1, 2 * i + 2, 2 * i + 3
        idx += [a, b, d, a, d, c]
    return Part(pos, nrm, uv, idx)


def quad(width, height, center=(0, 0, 0), normal_axis="z") -> Part:
    """A flat rectangle with 0..1 UVs, for screens and labels. Faces +Z, or -Y with normal_axis='-y'."""
    w, h = width / 2, height / 2
    if normal_axis == "z":
        pos = [(-w, -h, 0), (w, -h, 0), (w, h, 0), (-w, h, 0)]
        n = (0, 0, 1)
    else:  # faces -Y (the front)
        pos = [(-w, 0, -h), (w, 0, -h), (w, 0, h), (-w, 0, h)]
        n = (0, -1, 0)
    pos = np.array(pos, float) + center
    return Part(pos, [n] * 4, [(0, 1), (1, 1), (1, 0), (0, 0)], [0, 1, 2, 0, 2, 3])


def surface(fn, nu, nv, wrap_u=True) -> Part:
    """A smooth parametric surface: fn(u, v) -> point, with u, v in 0..1."""
    us = np.linspace(0, 1, nu + 1)
    vs = np.linspace(0, 1, nv + 1)
    pos = np.array([fn(u, v) for v in vs for u in us], float)
    idx = []
    row = nu + 1
    for j in range(nv):
        for i in range(nu):
            a, b, c, d = j * row + i, j * row + i + 1, (j + 1) * row + i + 1, (j + 1) * row + i
            idx += [a, b, c, a, c, d]
    nrm = smooth_normals(pos, np.array(idx), seams=(row, nv + 1) if wrap_u else None)
    uv = np.array([(u, v) for v in vs for u in us])
    return Part(pos, nrm, uv, idx)


def smooth_normals(pos, idx, seams=None):
    n = np.zeros_like(pos)
    tri = idx.reshape(-1, 3)
    face = np.cross(pos[tri[:, 1]] - pos[tri[:, 0]], pos[tri[:, 2]] - pos[tri[:, 0]])
    for k in range(3):
        np.add.at(n, tri[:, k], face)
    if seams:  # the first and last column are the same points: share their normals
        row, rows = seams
        for j in range(rows):
            total = n[j * row] + n[j * row + row - 1]
            n[j * row] = n[j * row + row - 1] = total
    length = np.linalg.norm(n, axis=1, keepdims=True)
    length[length == 0] = 1
    return n / length


def ellipsoid(rx, ry, rz, center=(0, 0, 0), nu=12, nv=8) -> Part:
    cx, cy, cz = center

    def fn(u, v):
        a, b = 2 * math.pi * u, math.pi * (v - 0.5)
        return (cx + rx * math.cos(b) * math.cos(a), cy + ry * math.cos(b) * math.sin(a), cz + rz * math.sin(b))
    part = surface(fn, nu, nv)
    # the poles collapse to points: point their normals straight out
    part.nrm[: nu + 1] = (0, 0, -1)
    part.nrm[-(nu + 1):] = (0, 0, 1)
    part.uv = part.uv * ((rx + ry) * math.pi / 100, rz * 2 / 100)
    return part


def torus(radius, thickness, arc_deg=360.0, nu=16, nv=8) -> Part:
    """A ring in the XZ plane (like a handle), centered on the origin."""
    arc = math.radians(arc_deg)

    def fn(u, v):
        a, b = arc * u, -2 * math.pi * v
        r = radius + thickness * math.cos(b)
        return (r * math.cos(a), thickness * math.sin(b), r * math.sin(a))
    part = surface(fn, nu, nv, wrap_u=arc_deg >= 360)
    part.uv = part.uv * (arc * radius / 100, 2 * math.pi * thickness / 100)
    return part


def merge(parts) -> Part:
    pos, nrm, uv, idx, alpha = [], [], [], [], []
    offset = 0
    for p in parts:
        pos.append(p.pos), nrm.append(p.nrm), uv.append(p.uv), alpha.append(p.alpha)
        idx.append(p.idx + offset)
        offset += len(p.pos)
    return Part(np.concatenate(pos), np.concatenate(nrm), np.concatenate(uv), np.concatenate(idx), np.concatenate(alpha))


class Model:
    """A model: parts grouped by material slot, plus notes for the asset list."""

    def __init__(self, name, folder, feature, what, pivot):
        self.name, self.folder, self.feature, self.what, self.pivot = name, folder, feature, what, pivot
        self.slots: dict[str, list[Part]] = {}
        self.droop = False

    def add(self, material, *parts):
        self.slots.setdefault(material, []).extend(parts)
        return self


# ---------------------------------------------------------------------------
# The plant
# ---------------------------------------------------------------------------

DROOP_LENGTH_CM = 20.0   # the droop weight reaches 1 this far along a leaf


def leaflet(length, width, arch=0.12, segments=6, start_distance=0.0) -> Part:
    """One leaflet: a pointed blade along +X, gently arched, with its droop weight."""
    pos, nrm, uv, idx, alpha = [], [], [], [], []
    for i in range(segments + 1):
        s = i / segments
        half = width / 2 * (math.sin(math.pi * min(1.0, s ** 0.75)) if i < segments else 0.0)
        x = s * length
        z = -arch * length * s * s
        slope = -2 * arch * s
        n = np.array([-slope, 0, 1]) / math.hypot(slope, 1)
        for y in (-half, half):
            pos.append((x, y, z))
            nrm.append(n)
            uv.append((x / 100, -y / 100))
            alpha.append(min(1.0, (start_distance + x) / DROOP_LENGTH_CM))
    for i in range(segments):
        a, b, c, d = 2 * i, 2 * i + 1, 2 * i + 2, 2 * i + 3
        idx += [a, c, d, a, d, b]
    return Part(pos, nrm, uv, idx, alpha)


def leaf(fingers, length, stalk, lift_deg) -> list[Part]:
    """A whole leaf pointing along +X: a stalk, then its leaflets fanned out like fingers."""
    parts = []
    stalk_part = box((stalk, 0.25, 0.15), (stalk / 2, 0, 0))
    stalk_part.alpha = np.clip(stalk_part.pos[:, 0] / DROOP_LENGTH_CM, 0, 1)
    parts.append(stalk_part)
    if fingers == 1:
        angles, lengths = [0.0], [length]
    else:
        spread = min(150.0, 32.0 * (fingers - 1))
        angles = np.linspace(-spread / 2, spread / 2, fingers)
        lengths = [length * (1 - 0.55 * (abs(a) / (spread / 2 + 1e-9)) ** 1.4) for a in angles]
    for angle, ln in zip(angles, lengths):
        width = max(0.5, ln * (0.17 if fingers > 1 else 0.55))
        parts.append(leaflet(ln, width, start_distance=stalk).moved(rot_z(angle), (stalk, 0, 0)))
    lifted = [p.moved(rot_y(-lift_deg)) for p in parts]
    return lifted


def bud(rng, length, thickness, center) -> list[Part]:
    """A bud: a few lumpy ovals around a short axis."""
    cx, cy, cz = center
    parts = [ellipsoid(thickness / 2, thickness / 2, length / 2, (cx, cy, cz + length / 2), 10, 6)]
    for _ in range(int(rng.integers(3, 6))):
        a = rng.uniform(0, 2 * math.pi)
        z = cz + rng.uniform(0.2, 0.8) * length
        r = thickness * rng.uniform(0.25, 0.4)
        off = thickness * 0.35
        parts.append(ellipsoid(r, r, r * 1.3, (cx + off * math.cos(a), cy + off * math.sin(a), z), 8, 5))
    return parts


# Each stage: height, then one row per node: (height cm, leaflets, leaf length, stalk length, lift)
PLANT_STAGES = {
    "Seedling": {"height": 6.0, "stem": (0.25, 0.15), "nodes": [(3.2, 1, 1.3, 0.3, 25), (5.6, 3, 2.6, 0.8, 35)],
                 "buds": [], "what": "Seedling, about 6 cm: seed leaves and the first true leaves"},
    "Vegetative": {"height": 30.0, "stem": (0.7, 0.25),
                   "nodes": [(4, 3, 7, 3, 20), (9, 5, 10, 4, 22), (15, 5, 12, 5, 25), (21, 7, 11, 4, 30),
                             (26, 7, 8, 3, 35), (29, 5, 4, 1.5, 45)],
                   "buds": [], "what": "Vegetative, about 30 cm: building its frame of stems and leaves"},
    "Flowering": {"height": 50.0, "stem": (1.0, 0.35),
                  "nodes": [(5, 5, 10, 4, 15), (11, 5, 13, 5, 18), (18, 7, 14, 5, 20), (25, 7, 13, 5, 24),
                            (32, 7, 11, 4, 28), (38, 5, 9, 3, 32), (43, 5, 7, 2, 38), (47, 3, 5, 1.5, 45)],
                  "buds": [(32, 2.5, 1.6), (38, 3.0, 1.8), (43, 3.5, 2.0), (47, 6.0, 2.6)],
                  "what": "Flowering, about 50 cm: small buds at the top nodes"},
    "Ripe": {"height": 60.0, "stem": (1.2, 0.4),
             "nodes": [(5, 5, 10, 4, 10), (12, 5, 13, 5, 14), (20, 7, 14, 5, 17), (28, 7, 13, 5, 20),
                       (36, 7, 11, 4, 24), (43, 5, 9, 3, 28), (49, 5, 7, 2, 34), (54, 3, 5, 1.5, 40)],
             "buds": [(28, 4.0, 2.4), (36, 5.0, 2.8), (43, 5.5, 3.0), (49, 6.0, 3.2), (53, 10.0, 4.2)],
             "what": "Ripe, about 60 cm: full buds, ready to harvest"},
}


def plant(stage: str) -> Model:
    spec = PLANT_STAGES[stage]
    rng = np.random.default_rng(2100 + list(PLANT_STAGES).index(stage))
    m = Model(f"SM_Plant_{stage}", "Growing", "4. One plant that changes every day (#253)", spec["what"],
              "Base of the stem, at soil level")
    m.droop = True
    r0, r1 = spec["stem"]
    m.add("Graybox_Stem", cylinder(r0, r1, spec["height"], segments=8, top=True, bottom=False))
    turn = rng.uniform(0, 90)
    for i, (z, fingers, length, stalk, lift) in enumerate(spec["nodes"]):
        pair_angle = turn + 90 * i + rng.uniform(-12, 12)
        for side in (0, 180):
            yaw = pair_angle + side + rng.uniform(-8, 8)
            for p in leaf(fingers, length * rng.uniform(0.92, 1.08), stalk, lift + rng.uniform(-5, 5)):
                m.add("Graybox_Leaf", p.moved(rot_z(yaw), (0, 0, z)))
    for z, length, thickness in spec["buds"]:
        sides = [(0, 0)] if z >= spec["height"] - 8 else [(math.cos(a), math.sin(a)) for a in rng.uniform(0, 6.3, 2)]
        for dx, dy in sides:
            off = 1.5 if (dx, dy) != (0, 0) else 0
            m.add("Graybox_Bud", *bud(rng, length, thickness, (dx * off, dy * off, z - length * 0.3)))
    return m


# ---------------------------------------------------------------------------
# The props
# ---------------------------------------------------------------------------

def models() -> list[Model]:
    out = [plant(stage) for stage in PLANT_STAGES]

    rng = np.random.default_rng(2200)
    m = Model("SM_Bud", "Growing", "8. Harvest and trim by hand (#195)",
              "One trimmed bud, about 4.5 cm long, for the tray, the scale and the bag", "Bottom of the bud")
    out.append(m.add("Graybox_Bud", *bud(rng, 4.5, 2.6, (0, 0, 0))))

    # Fabric pot, 11 L (DT_Equipment: Pot_11L). Soil top at 19 cm.
    m = Model("SM_Pot_Fabric11L", "Growing", "4. One plant that changes every day (#267)",
              "Fabric pot, 11 L: 28 cm wide, 22 cm tall. The soil's top is 19 cm up: plant the stem there",
              "Center of the base")
    m.add("Graybox_Fabric", cylinder(13.0, 14.0, 22.0, 28, top=False),
          cylinder(12.6, 13.6, 3.0, 28, z0=19.0, bottom=False, top=False, inside=True),
          ring(13.6, 14.0, 22.0, 28),
          box((1.2, 6.0, 3.0), (14.3, 0, 19.0)), box((1.2, 6.0, 3.0), (-14.3, 0, 19.0)))
    m.add("Graybox_Soil", disk(13.45, 28, 19.0))
    out.append(m)

    # GC-75 LED panel (DT_Equipment: Lamp_GC75), hung from its top.
    m = Model("SM_GrowLamp_GC75", "Growing", "7. The lamp and its height (#269)",
              "Cheap LED panel, 32 x 22 x 4 cm. The lit face is its own slot, for a glowing material",
              "Top center, where it hangs")
    m.add("Graybox_Plastic", box((32, 22, 4), (0, 0, -4.5)),
          torus(1.2, 0.25, 360, 12, 6).moved(None, (-12, 0, -1.2)),
          torus(1.2, 0.25, 360, 12, 6).moved(None, (12, 0, -1.2)))
    m.add("Graybox_Emitter", quad(29, 19, (0, 0, -6.55)).moved(rot_x(180), (0, 0, -13.1)))
    out.append(m)

    m = Model("SM_LampHanger", "Growing", "7. The lamp and its height (#269)",
              "The lamp's hanging cord: 1 m long. Scale it on Z to set the lamp's height",
              "Top, where it hooks to the ceiling")
    out.append(m.add("Graybox_Dark", cylinder(0.25, 0.25, 100, 8, z0=-100)))

    # Watering can, 4 L (DT_Equipment: WateringCan).
    spout_dir = rot_y(50) @ np.array([0, 0, 1.0])
    rose_end = np.array([9.5, 0, 4.0]) + spout_dir * 31.5
    m = Model("SM_WateringCan_4L", "Growing", "6. Watering by hand (#254)",
              f"Watering can, 4 L: body 22 x 14 x 18 cm with a long spout. Water leaves the spout "
              f"{rose_end[0]:.0f} cm in front of the pivot and {rose_end[2]:.0f} cm up", "Center of the base")
    body = cylinder(7.0, 7.0, 18.0, 28)
    body.pos[:, 0] *= 11.0 / 7.0
    body.nrm = smooth_like_ellipse(body.nrm, 11.0 / 7.0)
    m.add("Graybox_Plastic", body,
          cylinder(3.2, 3.6, 2.0, 16, z0=18.0).moved(None, (-5.5, 0, 0)),
          cylinder(1.5, 0.9, 30.0, 12).moved(rot_y(50), (9.5, 0, 4.0)),
          torus(9.0, 1.1, 180, 16, 8).moved(None, (-1.5, 0, 18.0)))
    tip = np.array([9.5, 0, 4.0]) + rot_y(50) @ np.array([0, 0, 30.0])
    m.add("Graybox_Metal", cylinder(2.0, 2.2, 1.5, 16).moved(rot_y(50), tuple(tip)))
    out.append(m)

    m = Model("SM_TrimTray", "Growing", "8. Harvest and trim by hand (#195)",
              "Trim tray, 40 x 30 x 3 cm", "Center of the base")
    out.append(m.add("Graybox_Plastic", box((40, 30, 0.4), (0, 0, 0.2)),
                     box((40, 0.4, 3), (0, 14.8, 1.5)), box((40, 0.4, 3), (0, -14.8, 1.5)),
                     box((0.4, 29.2, 3), (19.8, 0, 1.5)), box((0.4, 29.2, 3), (-19.8, 0, 1.5))))

    m = Model("SM_TrimScissors", "Growing", "8. Harvest and trim by hand (#195)",
              "Trimming scissors, 18 cm, closed, lying flat", "The pivot screw, at table height")
    m.add("Graybox_Metal", box((9, 0.9, 0.25), (4.5, 0.1, 0.25)), box((9, 0.9, 0.25), (4.5, -0.1, 0.5)),
          cylinder(0.35, 0.35, 0.8, 10, z0=0.0))
    m.add("Graybox_Plastic", box((5.5, 1.0, 0.4), (-3.5, 1.1, 0.25)).moved(rot_z(8)),
          box((5.5, 1.0, 0.4), (-3.5, -1.1, 0.5)).moved(rot_z(-8)),
          torus(1.3, 0.3, 360, 12, 6).moved(rot_x(90), (-7.4, 2.4, 0.3)),
          torus(1.3, 0.3, 360, 12, 6).moved(rot_x(90), (-7.4, -2.4, 0.5)))
    out.append(m)

    # Pocket scale, 0.1 g (DT_Equipment: Scale_Pocket). Platform top at 2.3 cm.
    m = Model("SM_Scale_Pocket", "Products", "9. The scale and the bags (#68)",
              "Pocket scale, 12.5 x 7 x 2 cm. Put buds on the platform at Z 2.3 cm; the display is its own slot",
              "Center of the base")
    m.add("Graybox_Plastic", box((12.5, 7, 2), (0, 0, 1)),
          box((1.0, 0.6, 0.2), (3.0, -2.6, 2.1)), box((1.0, 0.6, 0.2), (4.6, -2.6, 2.1)))
    m.add("Graybox_Metal", box((6.5, 6.5, 0.3), (-2.6, 0, 2.15)))
    m.add("Graybox_Screen", quad(3.4, 1.6, (3.85, 0.9, 2.01)))
    out.append(m)

    m = Model("SM_Baggie_Empty", "Products", "9. The scale and the bags (#195)",
              "Empty zip bag, 7.5 x 10 cm, lying flat", "Center of the base")
    out.append(m.add("Graybox_BagPlastic", box((7.5, 10, 0.15), (0, 0, 0.075)), box((7.5, 0.4, 0.3), (0, 4.3, 0.15))))

    m = Model("SM_Baggie_Filled", "Products", "9. The scale and the bags (#195), 10. Name your product (#229)",
              "Filled zip bag, 7.5 x 10 x 1.6 cm. The label is its own slot, for the product's name",
              "Center of the base")
    pillow = ellipsoid(3.75, 5.0, 0.8, (0, 0, 0.8), 16, 8)
    pillow.pos[:, :2] = np.sign(pillow.pos[:, :2]) * np.abs(pillow.pos[:, :2]) ** 0.85 * np.array([3.75, 5.0]) ** 0.15
    pillow.nrm = smooth_normals(pillow.pos, pillow.idx, seams=(17, 9))
    m.add("Graybox_BagPlastic", pillow, box((7.5, 0.4, 0.3), (0, 4.6, 0.8)))
    m.add("Graybox_Label", quad(5.0, 3.2, (0, -0.8, 1.62)))
    out.append(m)

    m = Model("SM_CashJar", "Economy", "14. The cash jar (#258)",
              "Glass jar, 9.5 cm wide, 15.6 cm tall with its lid", "Center of the base")
    m.add("Graybox_Glass", cylinder(4.75, 4.75, 14.0, 28, top=False))
    m.add("Graybox_Metal", cylinder(4.9, 4.9, 1.6, 28, z0=14.0))
    out.append(m)

    m = Model("SM_CashJar_Fill", "Economy", "14. The cash jar (#258)",
              "The cash inside the jar: 12.5 cm tall when full. Scale it on Z from 0 to 1 as the jar fills",
              "Center of the base: place it at the jar's pivot")
    out.append(m.add("Graybox_Cash", cylinder(4.3, 4.3, 12.5, 24, z0=0.0)))

    m = Model("SM_Cash_Bill", "Economy", "12. Three regulars at the door (#258)",
              "One banknote, 15.6 x 6.6 cm, flat", "Center of the base")
    out.append(m.add("Graybox_Cash", box((15.6, 6.6, 0.05), (0, 0, 0.025))))

    m = Model("SM_Cash_Fold", "Economy", "12. Three regulars at the door (#258)",
              "Folded cash, 7.8 x 6.6 x 0.8 cm, the payment handed through the door", "Center of the base")
    out.append(m.add("Graybox_Cash", box((7.8, 6.6, 0.8), (0, 0, 0.4))))

    m = Model("SM_Phone", "UI", "11. The phone buzzes with orders (#157)",
              "Phone, 7.2 x 15 x 0.8 cm, lying face up. The screen is its own slot with 0 to 1 UVs, "
              "for the phone widget", "Center of the back")
    m.add("Graybox_Dark", box((7.2, 15, 0.8), (0, 0, 0.4)))
    m.add("Graybox_Screen", quad(6.6, 14.0, (0, 0, 0.81)))
    out.append(m)

    m = Model("SM_WallClock", "Environment/Studio", "3. Time passes (#286)",
              "Wall clock, 30 cm wide, 4 cm deep, face toward -Y. The face has 0 to 1 UVs for a clock-face texture",
              "Center of the back, against the wall")
    m.add("Graybox_Plastic", cylinder(15, 15, 4, 32, z0=0).moved(rot_x(90)))
    m.add("Graybox_ClockFace", disk(13.8, 32, 0, up=True, unit_uv=True).moved(rot_x(90), (0, -4.01, 0)))
    for hour in range(12):
        size = (0.6, 0.1, 2.2) if hour % 3 == 0 else (0.35, 0.1, 1.3)
        mark = box(size, (0, -4.06, 12.2 - size[2] / 2))
        m.add("Graybox_Dark", mark.moved(rot_y(30 * hour)))
    out.append(m)

    m = Model("SM_WallClock_HourHand", "Environment/Studio", "3. Time passes (#286)",
              "Hour hand, 8 cm, pointing at 12. Turn it around the axis out of the clock face, 30 degrees an hour",
              "The clock's center: place it at the clock's pivot")
    out.append(m.add("Graybox_Dark", box((0.9, 0.12, 9.5), (0, -4.2, 3.25)), cylinder(0.6, 0.6, 0.2, 12).moved(rot_x(90), (0, -4.1, 0))))

    m = Model("SM_WallClock_MinuteHand", "Environment/Studio", "3. Time passes (#286)",
              "Minute hand, 12 cm, pointing at 12. Turn it around the axis out of the clock face, 6 degrees a minute",
              "The clock's center: place it at the clock's pivot")
    out.append(m.add("Graybox_Dark", box((0.55, 0.12, 14.0), (0, -4.35, 5.0))))

    # Front door: 100 x 215 x 5 cm to fit the learning guide's door opening, hinged at its left edge.
    m = Model("SM_FrontDoor", "Environment/Studio", "1. The studio and its closet (#260)",
              "Front door, 100 x 215 x 5 cm, to fit a 100 x 215 cm opening. The handle is 90 cm along "
              "the door, 100 cm up", "Bottom of the hinge edge, so it swings when you turn it around Z")
    m.add("Graybox_Paint", box((100, 5, 215), (50, 0, 107.5)))
    m.add("Graybox_Metal", box((12, 1.5, 2), (86, -3.25, 100)), box((12, 1.5, 2), (86, 3.25, 100)),
          box((3, 1, 8), (91, -3.0, 100)), box((3, 1, 8), (91, 3.0, 100)),
          box((2.5, 1.0, 12), (94, 3.0, 160)))
    out.append(m)

    m = Model("SM_DoorChain", "Environment/Studio", "1. The studio and its closet (#256)",
              "Door chain, 20 cm, stretched along +X as when the door is open to the chain",
              "The plate that screws to the door frame")
    chain = [box((1.2, 0.6, 7), (0, 0.3, 0))]
    for i in range(9):
        link = torus(0.9, 0.18, 360, 10, 5)
        link.pos[:, 0] *= 1.3
        chain.append(link.moved(rot_x(90) if i % 2 else None, (1.6 + i * 2.1, 0.8, 0)))
    m.add("Graybox_Metal", *chain)
    out.append(m)
    return out


def smooth_like_ellipse(nrm, stretch):
    """Fix the side normals after stretching a cylinder sideways into an oval."""
    n = nrm.copy()
    n[:, 0] /= stretch
    length = np.linalg.norm(n, axis=1, keepdims=True)
    length[length == 0] = 1
    return n / length


# ---------------------------------------------------------------------------
# Writing glTF binary files
# ---------------------------------------------------------------------------

def to_gltf(points):
    """Centimeters, Z up, front -Y  ->  meters, Y up, front +Z."""
    p = np.asarray(points, float)
    return np.stack([p[:, 0], p[:, 2], -p[:, 1]], axis=1)


def write_glb(model: Model, path: Path) -> dict:
    blob = bytearray()
    views, accessors, primitives, materials = [], [], [], []

    def add_view(data: bytes, target=None) -> int:
        while len(blob) % 4:
            blob.append(0)
        view = {"buffer": 0, "byteOffset": len(blob), "byteLength": len(data)}
        if target:
            view["target"] = target
        blob.extend(data)
        views.append(view)
        return len(views) - 1

    def add_accessor(array: np.ndarray, kind: str, component: int, target=None, bounds=False) -> int:
        view = add_view(array.tobytes(), target)
        acc = {"bufferView": view, "componentType": component, "count": int(array.shape[0]), "type": kind}
        if bounds:
            acc["min"] = [float(v) for v in array.min(axis=0)]
            acc["max"] = [float(v) for v in array.max(axis=0)]
        accessors.append(acc)
        return len(accessors) - 1

    all_points = []
    triangles = 0
    for mat_name, parts in model.slots.items():
        part = merge(parts)
        pos = (to_gltf(part.pos) / 100.0).astype("<f4")
        nrm = to_gltf(part.nrm)
        nrm = (nrm / np.maximum(np.linalg.norm(nrm, axis=1, keepdims=True), 1e-9)).astype("<f4")
        uv = part.uv.astype("<f4")
        all_points.append(pos)
        index_type = ("<u2", 5123) if len(pos) < 65536 else ("<u4", 5125)
        attributes = {
            "POSITION": add_accessor(pos, "VEC3", 5126, 34962, bounds=True),
            "NORMAL": add_accessor(nrm, "VEC3", 5126, 34962),
            "TEXCOORD_0": add_accessor(uv, "VEC2", 5126, 34962),
        }
        if model.droop:
            color = np.ones((len(pos), 4), "<f4")
            color[:, 3] = part.alpha
            attributes["COLOR_0"] = add_accessor(color, "VEC4", 5126, 34962)
        indices = add_accessor(part.idx.astype(index_type[0]), "SCALAR", index_type[1], 34963)
        triangles += len(part.idx) // 3
        spec = MATERIALS[mat_name]
        material = {"name": mat_name, "pbrMetallicRoughness": {
            "baseColorFactor": list(spec["color"]), "metallicFactor": spec["metal"], "roughnessFactor": spec["rough"]}}
        if spec.get("blend"):
            material["alphaMode"] = "BLEND"
        if spec.get("two_sided"):
            material["doubleSided"] = True
        if spec.get("emissive"):
            material["emissiveFactor"] = list(spec["emissive"])
        materials.append(material)
        primitives.append({"attributes": attributes, "indices": indices, "material": len(materials) - 1})

    while len(blob) % 4:
        blob.append(0)
    doc = {
        "asset": {"version": "2.0", "generator": f"Felonious Activity {TOOL_NAME} (recipe {RECIPE_VERSION})"},
        "scene": 0,
        "scenes": [{"nodes": [0]}],
        "nodes": [{"name": model.name, "mesh": 0}],
        "meshes": [{"name": model.name, "primitives": primitives}],
        "materials": materials,
        "accessors": accessors,
        "bufferViews": views,
        "buffers": [{"byteLength": len(blob)}],
    }
    text = json.dumps(doc, separators=(",", ":")).encode()
    text += b" " * (-len(text) % 4)
    glb = struct.pack("<III", 0x46546C67, 2, 12 + 8 + len(text) + 8 + len(blob))
    glb += struct.pack("<II", len(text), 0x4E4F534A) + text
    glb += struct.pack("<II", len(blob), 0x004E4942) + bytes(blob)
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(glb)

    pts = np.concatenate(all_points) * 100  # back to cm, glTF axes
    size = pts.max(axis=0) - pts.min(axis=0)
    # report as width (X), depth (glTF Z), height (glTF Y)
    return {"size_cm": (size[0], size[2], size[1]), "triangles": triangles, "slots": list(model.slots)}


LOG_FIELDS = ["File", "Kind", "Tool", "Model", "Prompt", "Settings", "Date", "Plan", "GenerationId", "Status", "Notes"]


def update_asset_log(rows: list[dict]) -> None:
    existing = []
    if LOG.exists():
        with LOG.open(newline="", encoding="utf-8") as f:
            existing = [r for r in csv.DictReader(f) if r.get("Tool") != TOOL_NAME]
    merged = sorted(existing + rows, key=lambda r: r["File"])
    LOG.parent.mkdir(parents=True, exist_ok=True)
    with LOG.open("w", newline="", encoding="utf-8") as f:
        writer = csv.DictWriter(f, fieldnames=LOG_FIELDS, lineterminator="\n")
        writer.writeheader()
        for row in merged:
            writer.writerow({k: row.get(k, "") for k in LOG_FIELDS})


def main() -> None:
    rows = []
    print(f"{'File':48} {'Size W x D x H (cm)':>24} {'Tris':>6}  Slots")
    for model in models():
        rel = f"{model.folder}/{model.name}.glb"
        info = write_glb(model, OUT / rel)
        w, d, h = info["size_cm"]
        print(f"{rel:48} {w:7.1f} x {d:5.1f} x {h:6.1f} {info['triangles']:6d}  {', '.join(info['slots'])}")
        rows.append({
            "File": f"SourceArt/{rel}",
            "Kind": "Gray-box model",
            "Tool": TOOL_NAME,
            "Model": "Built from simple shapes in code, no AI service",
            "Prompt": model.what,
            "Settings": f"Real size {w:.1f} x {d:.1f} x {h:.1f} cm; pivot: {model.pivot}; slots: {', '.join(info['slots'])}",
            "Date": RECIPE_DATE,
            "Plan": "Free",
            "GenerationId": f"recipe {RECIPE_VERSION}",
            "Status": "Gray box",
            "Notes": model.feature,
        })
    update_asset_log(rows)
    print(f"\nWrote {len(rows)} models under SourceArt/ and updated SourceArt/asset-log.csv.")


if __name__ == "__main__":
    main()
