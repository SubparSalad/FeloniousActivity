#!/usr/bin/env python3
"""Make version one's gray-box models from code, for free.

The one-room demo stays in gray boxes until the fun check. Plain boxes for the
room and big furniture are quick to place in Unreal (week 3 of the learning
guide does exactly that). This script makes the gray boxes that are fiddly to
build from cubes: the plant at each growth stage, the props you pick up and
use, the wall clock's hands, the front door, the small things the first ten
minutes need, such as the tap and the soil bag, and what you can see of the
hallway from inside. Each one has:

- its real size, so the room reads true from the first day;
- its pivot where the game needs it: the base for things that sit, the hinge
  for the door, the hanging point for the lamp, the center for the clock hands;
- material slots for the parts that change in play: the soil that darkens when
  watered, the phone and scale screens, the bag label, the lamp's lit face;
- UVs in meters, so a grid texture shows true scale (screens and labels get a
  plain 0 to 1 layout instead, for a widget or a label texture).

The plant's leaves also carry a droop weight in the vertex color's alpha
(0 where a leaf joins the stem, rising toward its tip), so one material
parameter can make the whole plant droop when it's stressed (feature 5). It
grows with the distance, so small leaves sag less. The red says where along its
own leaf a point is, from 0 to 1 at the tip whatever the leaf's size, which is
what burnt tips need.

Run it from the repository root (it works in fish too):

    python Tools/make-graybox-meshes.py

It needs numpy (sudo pacman -S python-numpy), writes binary glTF (.glb) files
under SourceArt/, in folders that match Content/FeloniousActivity/, and
updates its rows in SourceArt/asset-log.csv.
"""

from __future__ import annotations

import argparse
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
    # The plant's three are dark on purpose: anything brighter is washed out white under the grow
    # lamp (docs/visual-style.md, "The plant"). The leaf is build week 7's HealthyColor.
    "Graybox_Stem": {"color": (0.075, 0.14, 0.04, 1), "metal": 0.0, "rough": 0.7},
    "Graybox_Leaf": {"color": (0.055, 0.15, 0.03, 1), "metal": 0.0, "rough": 0.6, "two_sided": True},
    "Graybox_Bud": {"color": (0.13, 0.25, 0.1, 1), "metal": 0.0, "rough": 0.85},
    "Graybox_Paper": {"color": (0.93, 0.91, 0.85, 1), "metal": 0.0, "rough": 0.9},
    "Graybox_Cardboard": {"color": (0.6, 0.45, 0.3, 1), "metal": 0.0, "rough": 0.9},
    "Graybox_Water": {"color": (0.55, 0.68, 0.75, 0.45), "metal": 0.0, "rough": 0.03, "blend": True},
}


# ---------------------------------------------------------------------------
# Geometry. Everything is built in centimeters with Z up and the front of each
# model facing -Y. The writer turns that into glTF's meters, Y up, front +Z.
# ---------------------------------------------------------------------------

class Part:
    def __init__(self, pos, nrm, uv, idx, alpha=None, along=None):
        self.pos = np.asarray(pos, float).reshape(-1, 3)
        self.nrm = np.asarray(nrm, float).reshape(-1, 3)
        self.uv = np.asarray(uv, float).reshape(-1, 2)
        self.idx = np.asarray(idx, np.int64).reshape(-1)
        self.alpha = np.zeros(len(self.pos)) if alpha is None else np.asarray(alpha, float)
        self.along = np.zeros(len(self.pos)) if along is None else np.asarray(along, float)

    def moved(self, rot=None, move=(0, 0, 0)) -> "Part":
        r = np.eye(3) if rot is None else rot
        return Part(self.pos @ r.T + np.asarray(move, float), self.nrm @ r.T, self.uv, self.idx, self.alpha, self.along)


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
    pos, nrm, uv, idx, alpha, along = [], [], [], [], [], []
    offset = 0
    for p in parts:
        pos.append(p.pos), nrm.append(p.nrm), uv.append(p.uv), alpha.append(p.alpha), along.append(p.along)
        idx.append(p.idx + offset)
        offset += len(p.pos)
    return Part(np.concatenate(pos), np.concatenate(nrm), np.concatenate(uv), np.concatenate(idx), np.concatenate(alpha),
                np.concatenate(along))


def span(x0, x1, y0, y1, z0, z1) -> Part:
    """A box given by its edges instead of its size and center."""
    return box((x1 - x0, y1 - y0, z1 - z0), ((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2))


def turned(profile, segments=24, sharp=40.0) -> Part:
    """A shape turned on a lathe: (radius, height) points, spun around Z.

    List them from the bottom's middle, out, up and in to the top's middle, so the
    outside faces out. Corners sharper than `sharp` degrees stay crisp.
    """
    pts = [np.array(p, float) for p in profile]
    normals = []
    for a, b in zip(pts, pts[1:]):
        d = b - a
        normals.append(np.array([d[1], -d[0]]) / (np.linalg.norm(d) or 1))
    limit = math.cos(math.radians(sharp))
    pos, nrm, uv, idx = [], [], [], []
    run = 0.0
    for k, (a, b) in enumerate(zip(pts, pts[1:])):
        n0 = n1 = normals[k]
        if k and float(np.dot(normals[k - 1], normals[k])) > limit:
            n0 = normals[k - 1] + normals[k]
        if k + 1 < len(normals) and float(np.dot(normals[k + 1], normals[k])) > limit:
            n1 = normals[k + 1] + normals[k]
        length = float(np.linalg.norm(b - a))
        base = len(pos)
        for i in range(segments + 1):
            t = 2 * math.pi * i / segments
            c, s = math.cos(t), math.sin(t)
            for p, n, along in ((a, n0, run), (b, n1, run + length)):
                pos.append((p[0] * c, p[0] * s, p[1]))
                nrm.append((n[0] * c, n[0] * s, n[1]))
                uv.append((t * max(a[0], b[0]) / 100, -along / 100))
        for i in range(segments):
            q = base + 2 * i
            idx += [q, q + 2, q + 3, q, q + 3, q + 1]
        run += length
    return Part(pos, nrm, uv, idx)


def frames(points):
    """The direction along a path at each point, and two directions across it that never twist."""
    pts = np.asarray(points, float)
    step = np.diff(pts, axis=0)
    step /= np.linalg.norm(step, axis=1, keepdims=True)
    along = np.vstack([step[:1], step[:-1] + step[1:], step[-1:]])
    along /= np.linalg.norm(along, axis=1, keepdims=True)
    side = np.cross(along[0], (0, 0, 1) if abs(along[0][2]) < 0.9 else (0, 1, 0))
    out = []
    for t in along:
        side = side - t * float(np.dot(side, t))
        side = side / np.linalg.norm(side)
        out.append((t, side, np.cross(t, side)))
    return pts, out


def rod(points, radius, segments=8) -> Part:
    """A round bar, pipe or cord along a path of points. radius is one number, or one for each point."""
    pts, frame = frames(points)
    radii = np.broadcast_to(np.asarray(radius, float), (len(pts),))
    pos, uv, idx = [], [], []
    run = 0.0
    for k, (p, (_, a, b)) in enumerate(zip(pts, frame)):
        run += float(np.linalg.norm(p - pts[k - 1])) if k else 0.0
        for i in range(segments + 1):
            t = 2 * math.pi * i / segments
            pos.append(p + radii[k] * (a * math.cos(t) + b * math.sin(t)))
            uv.append((t * float(radii.max()) / 100, -run / 100))
    row = segments + 1
    for k in range(len(pts) - 1):
        for i in range(segments):
            q = k * row + i
            idx += [q, q + 1, q + row + 1, q, q + row + 1, q + row]
    pos = np.array(pos)
    parts = [Part(pos, smooth_normals(pos, np.array(idx), seams=(row, len(pts))), uv, idx)]
    for k, sign in ((0, -1), (len(pts) - 1, 1)):
        t, a, b = frame[k]
        spin = np.stack([a, b, t], axis=1)
        parts.append(disk(radii[k], segments, 0, up=sign > 0).moved(spin, pts[k]))
    return merge(parts)


def bend(*corners, radius=3.0, steps=5) -> list:
    """A path through these corners with each inside corner rounded off, for pipes and wire."""
    pts = [np.array(c, float) for c in corners]
    out = [pts[0]]
    for a, b, c in zip(pts, pts[1:], pts[2:]):
        r = min(radius, float(np.linalg.norm(a - b)) / 2.01, float(np.linalg.norm(c - b)) / 2.01)
        p = b + (a - b) / np.linalg.norm(a - b) * r
        q = b + (c - b) / np.linalg.norm(c - b) * r
        for i in range(steps + 1):
            t = i / steps
            out.append((1 - t) ** 2 * p + 2 * t * (1 - t) * b + t * t * q)
    return out + [pts[-1]]


def power(v, p):
    return math.copysign(abs(v) ** p, v)


def pillow(size, center=(0, 0, 0), square=(3.0, 3.0), nu=28, nv=14) -> Part:
    """A soft box, for cushions, sacks and loaves. square is how boxy it is from above and from the side (2 is round)."""
    rx, ry, rz = (s / 2 for s in size)
    pu, pv = 2.0 / square[0], 2.0 / square[1]
    cx, cy, cz = center

    def fn(u, v):
        a, b = 2 * math.pi * u, math.pi * (v - 0.5)
        flat = power(math.cos(b), pv)
        return (cx + rx * flat * power(math.cos(a), pu), cy + ry * flat * power(math.sin(a), pu),
                cz + rz * power(math.sin(b), pv))
    part = surface(fn, nu, nv)
    part.nrm[: nu + 1] = (0, 0, -1)
    part.nrm[-(nu + 1):] = (0, 0, 1)
    part.uv = part.uv * ((rx + ry) * math.pi / 100, rz * 2 / 100)
    return part


def tidy(part) -> Part:
    """Drops triangles with no area, and points nothing uses."""
    tri = part.idx.reshape(-1, 3)
    p = part.pos.astype("<f4").astype(float)
    area = np.linalg.norm(np.cross(p[tri[:, 1]] - p[tri[:, 0]], p[tri[:, 2]] - p[tri[:, 0]]), axis=1) / 2
    tri = tri[area > 1e-6]
    used = np.unique(tri)
    new = np.full(len(part.pos), -1, np.int64)
    new[used] = np.arange(len(used))
    return Part(part.pos[used], part.nrm[used], part.uv[used], new[tri], part.alpha[used], part.along[used])


class Model:
    """A model: parts grouped by material slot, plus notes for the asset list."""

    def __init__(self, name, folder, feature, what, pivot):
        self.name, self.folder, self.feature, self.what, self.pivot = name, folder, feature, what, pivot
        self.slots: dict[str, list[Part]] = {}
        self.droop = False
        self.made = RECIPE_DATE

    def add(self, material, *parts):
        self.slots.setdefault(material, []).extend(parts)
        return self


# ---------------------------------------------------------------------------
# The plant
# ---------------------------------------------------------------------------

DROOP_LENGTH_CM = 20.0   # the droop weight reaches 1 this far along a leaf


def leaflet(length, width, arch=0.12, segments=6, start_distance=0.0) -> Part:
    """One leaflet: a pointed blade along +X, gently arched, with its droop weight and how far along each point is."""
    pos, nrm, uv, idx, alpha, along = [], [], [], [], [], []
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
            along.append(s)
    for i in range(segments):
        a, b, c, d = 2 * i, 2 * i + 1, 2 * i + 2, 2 * i + 3
        idx += [a, c, d, a, d, b]
    return Part(pos, nrm, uv, idx, alpha, along)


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

    # The same scissors in two halves, so they can open and shut. A blade and the handle across the
    # screw from it are one piece of metal: turn half A one way and half B the other, and both ends spread.
    for half, side, blade_z, handle_z in (("A", 1, 0.25, 0.5), ("B", -1, 0.5, 0.25)):
        m = Model(f"SM_TrimScissors_Half_{half}", "Growing", "8. Harvest and trim by hand (#195)",
                  f"One half of the trimming scissors. With the other half in the same place, they're shut. "
                  f"Yaw {'-' if side > 0 else ''}14 in Unreal opens it", "The pivot screw, at table height")
        m.made = "2026-12-22"
        m.add("Graybox_Metal", box((9, 0.9, 0.25), (4.5, 0.1 * side, blade_z)),
              *([cylinder(0.35, 0.35, 0.8, 10, z0=0.0)] if half == "A" else []))
        m.add("Graybox_Plastic", box((5.5, 1.0, 0.4), (-3.5, -1.1 * side, handle_z)).moved(rot_z(-8 * side)),
              torus(1.3, 0.3, 360, 12, 6).moved(rot_x(90), (-7.4, -2.4 * side, handle_z)))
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
          box((2.5, 1.0, 12), (94, -3.0, 160)))   # the chain's track, on the room side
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


# ---------------------------------------------------------------------------
# The small props the first ten minutes need (docs/first-ten-minutes.md)
# ---------------------------------------------------------------------------

def first_ten_minutes() -> list[Model]:
    out = []

    def add(name, folder, feature, what, pivot) -> Model:
        m = Model(name, folder, feature, what, pivot)
        m.made = "2026-12-22"
        out.append(m)
        return m

    # Potting mix, 50 L (DT_Equipment: Soil_50L), lying flat on the closet shelf.
    m = add("SM_SoilBag_50L", "Growing", "4. One plant that changes every day (#267)",
            "Bag of potting mix, 50 L, lying flat: 46 x 68 x 22 cm. The label is its own slot",
            "Center of the base")
    m.add("Graybox_Plastic", pillow((46, 64, 22), (0, 0, 11), (6.0, 3.6)),
          box((40, 3.5, 0.6), (0, 32.25, 11)), box((40, 3.5, 0.6), (0, -32.25, 11)))
    m.add("Graybox_Label", quad(26, 30, (0, 9, 22.03)))

    m = add("SM_SeedPacket", "Growing", "4. One plant that changes every day (#267)",
            "Paper seed packet, 9 x 14 cm, lying face up. Its front has 0 to 1 UVs for the strain's name",
            "Center of the base")
    m.add("Graybox_Paper", span(-4.5, 4.5, -7, 6, 0, 0.4), span(-4.5, 4.5, 6, 7, 0.1, 0.55))
    m.add("Graybox_Label", quad(7.0, 9.0, (0, -1.4, 0.42)))

    m = add("SM_StarterKitBox", "Growing", "4. One plant that changes every day (#267)",
            "The carton Plumber left, 40 x 30 x 30 cm, taped shut, with a shipping label on the front",
            "Center of the base")
    m.add("Graybox_Cardboard", span(-20, 20, -15, 15, 0, 29.6), span(-20, 20, -15, -0.15, 29.6, 30),
          span(-20, 20, 0.15, 15, 29.6, 30))
    m.add("Graybox_Label", span(-20.03, 20.03, -2.4, 2.4, 29.9, 30.03), quad(14, 9, (8, -15.03, 17), "-y"))

    # The pot before the soil goes in: the same outside as SM_Pot_Fabric11L, hollow to its base.
    m = add("SM_Pot_Fabric11L_Empty", "Growing", "4. One plant that changes every day (#267)",
            "The 11 L fabric pot before the soil goes in, hollow inside. Same size and pivot as the "
            "filled one: swap the mesh when the pot is filled", "Center of the base")
    m.add("Graybox_Fabric", turned([(0, 0), (13, 0), (14, 22), (13.6, 22), (12.65, 0.8), (0, 0.8)], 28),
          box((1.2, 6.0, 3.0), (14.3, 0, 19.0)), box((1.2, 6.0, 3.0), (-14.3, 0, 19.0)))

    # Eight grams come in a jar this size (DT_GameRules: FrontedProductGrams).
    m = add("SM_StashJar", "Products", "9. The scale and the bags (#68, #195)",
            "Little glass jar with a screw lid, 7 cm wide, 8.5 cm tall. The tape on the lid is its own slot, "
            "for the name on it", "Center of the base")
    m.add("Graybox_Glass", turned([(0, 0), (3.2, 0), (3.5, 0.3), (3.5, 6.2), (3.0, 7.0), (2.75, 7.0), (2.75, 6.8),
                                   (3.2, 6.1), (3.2, 0.5), (0, 0.5)], 28))
    m.add("Graybox_Metal", turned([(3.15, 6.9), (3.3, 6.9), (3.3, 8.3), (3.1, 8.5), (0, 8.5)], 28))
    m.add("Graybox_Label", quad(5.6, 2.2, (0, 0, 8.53)))

    rng = np.random.default_rng(2300)
    m = add("SM_StashJar_Fill", "Products", "9. The scale and the bags (#68, #195)",
            "The buds inside the stash jar, 5.6 cm deep when full. Scale it on Z from 0 to 1",
            "Center of the base: place it at the jar's pivot")
    for z in (1.5, 3.2, 4.9):
        turn = rng.uniform(0, 60)
        for k in range(6):
            a = math.radians(turn + 60 * k)
            r = rng.uniform(1.05, 1.15)
            m.add("Graybox_Bud", ellipsoid(r, r, 1.2, (1.95 * math.cos(a), 1.95 * math.sin(a), z), 8, 6))
        m.add("Graybox_Bud", ellipsoid(1.2, 1.2, 1.2, (0, 0, z), 8, 6))
    for parts in m.slots.values():
        for p in parts:
            p.pos[:, 2] = np.maximum(p.pos[:, 2], 0.55)

    m = add("SM_BaggieBox", "Products", "9. The scale and the bags (#195)",
            "Box of 100 zip baggies, 12 x 9 x 5 cm, open on top with one bag sticking up. The front label is "
            "its own slot", "Center of the base")
    m.add("Graybox_Cardboard", span(-6, 6, -4.5, 4.5, 0, 4.6), span(-6, 6, -4.5, -1.5, 4.6, 5),
          span(-6, 6, 1.5, 4.5, 4.6, 5), span(-6, -4.2, -1.5, 1.5, 4.6, 5), span(4.2, 6, -1.5, 1.5, 4.6, 5))
    m.add("Graybox_BagPlastic", span(-3.7, 3.7, -0.3, 0.3, 4.6, 7.4))
    m.add("Graybox_Label", quad(9, 3.4, (0, -4.53, 2.4), "-y"))

    # The can is 28 cm tall and has to fit under the spout.
    m = add("SM_Tap", "Environment/Studio", "6. Watering by hand (#254)",
            "Kitchen tap with a high spout. Water leaves it 20 cm in front of the pivot and 31 cm up, so the "
            "28 cm watering can fits under it", "Center of the base, on the counter behind the sink")
    m.add("Graybox_Metal", turned([(0, 0), (2.6, 0), (2.6, 0.8), (1.9, 1.4), (1.9, 7), (1.2, 8), (0, 8)], 20),
          rod(bend((0, 0, 7.5), (0, 0, 40), (0, -20, 40), (0, -20, 31.8), radius=9.9, steps=8), 1.1, 12),
          turned([(0, 31), (1.35, 31), (1.35, 33), (0, 33)], 12).moved(None, (0, -20, 0)),
          rod([(1.5, 0, 5), (3.4, 0, 5)], 0.9, 12), rod([(3.0, 0, 5), (3.6, -1.2, 11.5)], (0.55, 0.4), 10))

    m = add("SM_WaterStream", "Growing", "6. Watering by hand (#254)",
            "A stream of water, 1 m long, for the tap and the watering can. Scale it on Z to reach what it lands on",
            "Top, where the water leaves the spout")
    m.add("Graybox_Water", turned([(0, -100), (0.35, -100), (0.6, 0), (0, 0)], 10))

    m = add("SM_Puddle", "Growing", "6. Watering by hand (#254)",
            "Puddle, about 40 cm across, for the water that drains out of the pot. Scale it on X and Y as it spreads",
            "Center, on the floor")
    edge = [18 + 1.6 * math.sin(3 * a + 0.5) + 1.2 * math.sin(5 * a) for a in np.linspace(0, 2 * math.pi, 33)[:-1]]
    pool = turned([(0, 0), (1, 0), (0.94, 0.2), (0, 0.2)], 32)
    for i, (x, y, _) in enumerate(pool.pos.copy()):
        if x or y:
            pool.pos[i, :2] *= edge[round(math.atan2(y, x) / (2 * math.pi) * 32) % 32]
    m.add("Graybox_Water", pool)

    m = add("SM_LightSwitch", "Environment/Studio", "1. The studio and its closet (#260)",
            "Light switch, 7 x 11.5 cm plate", "Center of the back, against the wall")
    m.add("Graybox_Label", span(-3.5, 3.5, -0.6, 0, -5.75, 5.75),
          box((1.0, 1.6, 1.6)).moved(rot_x(25), (0, -0.9, 0.2)))
    m.add("Graybox_Metal", *[turned([(0, 0), (0.3, 0), (0.2, 0.12), (0, 0.12)], 10).moved(rot_x(90), (0, -0.6, z))
                             for z in (3.0, -3.0)])

    m = add("SM_Outlet", "Environment/Studio", "7. The lamp and its height (#269)",
            "Wall outlet with two sockets, 7 x 11.5 cm plate", "Center of the back, against the wall")
    m.add("Graybox_Label", span(-3.5, 3.5, -0.6, 0, -5.75, 5.75))
    for z in (2.0, -2.0):
        m.add("Graybox_Paint", span(-1.7, 1.7, -0.8, -0.6, z - 1.4, z + 1.4))
        m.add("Graybox_Dark", span(-0.75, -0.55, -0.83, -0.75, z - 0.2, z + 0.8),
              span(0.55, 0.75, -0.83, -0.75, z - 0.2, z + 0.8),
              turned([(0, 0), (0.28, 0), (0.28, 0.08), (0, 0.08)], 10).moved(rot_x(90), (0, -0.75, z - 0.75)))

    m = add("SM_LampPlug", "Environment/Studio", "7. The lamp and its height (#269)",
            "The grow lamp's plug, in the outlet's lower socket, with its cord hanging 29.5 cm down to the floor",
            "The outlet's pivot: place it at the same spot")
    m.add("Graybox_Dark", span(-1.3, 1.3, -3.4, -0.83, -3.1, -0.9),
          rod(bend((0, -3.0, -2.0), (0, -4.6, -2.0), (0, -4.6, -12), (0, -3.2, -20), (0, -3.0, -29.5),
                   radius=3, steps=4), 0.35, 8))

    m = add("SM_CeilingBulb", "Environment/Studio", "3. Time passes (#263)",
            "Bare bulb in a socket on the ceiling, 17 cm long. The bulb is its own slot, for a glowing material",
            "Top, against the ceiling")
    m.add("Graybox_Plastic", turned([(0, -9.5), (1.9, -9.5), (2.1, -4), (4.5, -2.5), (4.5, 0), (0, 0)], 24))
    m.add("Graybox_Emitter", turned([(3 * math.sin(math.radians(a)), -14 - 3 * math.cos(math.radians(a)))
                                     for a in range(0, 141, 20)] + [(1.4, -9.5), (0, -9.5)], 24))

    m = add("SM_Note_Welcome", "Environment/Studio", "15. Weekly rent (#275)",
            "Mr. Pruitt's welcome note, 15 x 20 cm, held up by a strip of tape. The sheet has 0 to 1 UVs for its words",
            "Center of the back, against the fridge")
    m.add("Graybox_Paper", span(-7.5, 7.5, -0.1, 0, -10, 10), quad(15, 20, (0, -0.12, 0), "-y"))
    m.add("Graybox_Label", span(-2.5, 2.5, -0.2, 0, 8.8, 11))

    rng = np.random.default_rng(2301)
    m = add("SM_TrimPile", "Growing", "8. Harvest and trim by hand (#195)",
            "The leaves trimming leaves on the tray, a loose heap about 13 cm wide. Scale it up as you trim",
            "Center of the base")
    m.add("Graybox_Leaf", turned([(0, 0.02), (5.2, 0.02), (4.2, 0.9), (2.2, 1.6), (0, 1.8)], 14, sharp=60))
    for _ in range(46):
        a, r = rng.uniform(0, 2 * math.pi), 5.0 * math.sqrt(rng.uniform(0, 1))
        blade = leaflet(rng.uniform(2.0, 3.4), rng.uniform(0.6, 1.1), segments=3)
        blade = blade.moved(rot_z(rng.uniform(0, 360)) @ rot_y(rng.uniform(-25, 5)),
                            (r * math.cos(a), r * math.sin(a), 0.3 + 1.7 * (1 - (r / 5.4) ** 2)))
        blade.pos[:, 2] = np.maximum(blade.pos[:, 2], 0.05)
        m.add("Graybox_Leaf", blade)
    return out


# ---------------------------------------------------------------------------
# The hallway outside the door (docs/level/studio-layout.md#the-hallway)
# ---------------------------------------------------------------------------

def hallway() -> list[Model]:
    """What the chain gap and the peephole show of the hallway, and nothing they don't.

    The casing and the number take the same place and turn as the SM_FrontDoor they belong to. That
    door's chain track is on its -Y side, facing into the flat, so the hallway is on the +Y side.
    """
    out = []

    def add(name, feature, what, pivot) -> Model:
        m = Model(name, "Environment/Hallway", feature, what, pivot)
        m.made = "2026-12-22"
        out.append(m)
        return m

    # Hall_Tube_A shines from 5 cm under the ceiling, so the fitting stops just above that.
    m = add("SM_HallTube", "12. Three regulars at the door (#256)",
            "Tube light for the hallway's ceiling, 124 x 14 x 4.8 cm. The tube is its own slot, for a glowing material",
            "Top center, against the ceiling")
    m.add("Graybox_Plastic", span(-62, 62, -7, 7, -2.2, 0),
          span(-62, -60, -4.5, 4.5, -4.8, -2.2), span(60, 62, -4.5, 4.5, -4.8, -2.2))
    m.add("Graybox_Emitter", span(-60, 60, -4, 4, -4.7, -2.2))

    m = add("SM_Doormat", "12. Three regulars at the door (#256)",
            "Doormat, 80 x 55 cm, for the spot where visitors stand. Its top has 0 to 1 UVs, for a word on it",
            "Center of the base")
    m.add("Graybox_Dark", span(-40, 40, -27.5, 27.5, 0, 1.0))
    m.add("Graybox_Fabric", span(-37, 37, -24.5, 24.5, 1.0, 1.35), quad(74, 49, (0, 0, 1.4)))

    m = add("SM_DoorCasing", "12. Three regulars at the door (#256)",
            "The frame around a shut hallway door, 116 x 223 cm, 7 cm deep, for a 100 x 215 cm door",
            "The door's pivot: place it at the same spot and turn")
    m.add("Graybox_Wood", span(-8, 0, -2.5, 4.5, 0, 223), span(100, 108, -2.5, 4.5, 0, 223), span(0, 100, -2.5, 4.5, 215, 223))

    m = add("SM_DoorNumber", "The peephole, version 2 (#272)",
            "Number plate, 14 x 9 cm, over a peephole, for a neighbor's door. The plate has 0 to 1 UVs, for 4A or 4D, "
            "and the peephole's glass is its own slot, so it can go dark",
            "The door's pivot: place it at the same spot and turn")
    m.add("Graybox_Metal", span(43, 57, 2.5, 3.0, 167.5, 176.5),
          turned([(1.0, 0), (1.7, 0), (1.7, 0.6), (1.0, 0.9)], 20).moved(rot_x(-90), (50, 2.5, 160)))
    m.add("Graybox_Label", quad(13, 8, (0, -3.05, 172), "-y").moved(rot_z(180), (50, 0, 0)))
    m.add("Graybox_Emitter", disk(1.05, 20, 0.5).moved(rot_x(-90), (50, 2.5, 160)))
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
        part = merge(parts) if model.made == RECIPE_DATE else tidy(merge(parts))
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
            if mat_name == "Graybox_Leaf":
                color[:, 0] = part.along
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
    argparse.ArgumentParser(description="Make version one's gray-box models from code.").parse_args()
    rows = []
    print(f"{'File':48} {'Size W x D x H (cm)':>24} {'Tris':>6}  Slots")
    for model in models() + first_ten_minutes() + hallway():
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
            "Date": model.made,
            "Plan": "Free",
            "GenerationId": f"recipe {RECIPE_VERSION}",
            "Status": "Gray box",
            "Notes": model.feature,
        })
    update_asset_log(rows)
    print(f"\nWrote {len(rows)} models under SourceArt/ and updated SourceArt/asset-log.csv.")


if __name__ == "__main__":
    main()
