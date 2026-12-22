"""Shared building blocks for the gray-box model scripts.

Unfinished: nothing uses this file yet. Tools/make-graybox-meshes.py makes the
models and still has its own copy of version one's shapes. This file is for what
that script and the later models will share: the materials, simple shapes that can be turned,
moved and joined, a check on every shape, the glTF writer and the asset log. It
makes nothing by itself.

Which way things face: a model is built in centimeters with Z up and its front
toward -Y, so +X is on the right as you look at its front. glTF and then Unreal
turn that around, so in the editor, at Rotation 0, the front faces +Y. Pivots
are the point (0, 0, 0).

It needs numpy: sudo pacman -S python-numpy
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
ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "SourceArt"
LOG = OUT / "asset-log.csv"
TABLE = OUT / "graybox-models.csv"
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
    # From here on: the later versions, the hallway and the people.
    "Graybox_Paper": {"color": (0.93, 0.91, 0.85, 1), "metal": 0.0, "rough": 0.9},
    "Graybox_Cardboard": {"color": (0.6, 0.45, 0.3, 1), "metal": 0.0, "rough": 0.9},
    "Graybox_Linen": {"color": (0.68, 0.68, 0.7, 1), "metal": 0.0, "rough": 0.95},
    "Graybox_Water": {"color": (0.55, 0.68, 0.75, 0.45), "metal": 0.0, "rough": 0.03, "blend": True},
    "Graybox_Mirror": {"color": (0.95, 0.95, 0.96, 1), "metal": 1.0, "rough": 0.02},
    "Graybox_Lens": {"color": (0.75, 0.78, 0.8, 1), "metal": 0.0, "rough": 0.05, "emissive": (0.35, 0.33, 0.28)},
    "Graybox_StatusLight": {"color": (0.2, 0.75, 0.3, 1), "metal": 0.0, "rough": 0.4, "emissive": (0.05, 0.4, 0.1)},
    "Graybox_LightBarRed": {"color": (0.6, 0.06, 0.06, 1), "metal": 0.0, "rough": 0.2},
    "Graybox_LightBarBlue": {"color": (0.06, 0.1, 0.6, 1), "metal": 0.0, "rough": 0.2},
    "Graybox_Flame": {"color": (1.0, 0.65, 0.2, 1), "metal": 0.0, "rough": 0.5, "emissive": (1.0, 0.55, 0.12)},
    "Graybox_TestLiquid": {"color": (0.55, 0.7, 0.35, 0.75), "metal": 0.0, "rough": 0.1, "blend": True},
    "Graybox_Food": {"color": (0.72, 0.52, 0.28, 1), "metal": 0.0, "rough": 0.8},
    "Graybox_Fruit": {"color": (0.72, 0.16, 0.1, 1), "metal": 0.0, "rough": 0.35},
    "Graybox_Fur": {"color": (0.5, 0.42, 0.34, 1), "metal": 0.0, "rough": 1.0},
    "Graybox_Person": {"color": (0.66, 0.64, 0.61, 1), "metal": 0.0, "rough": 0.8},
    "Graybox_Clothes": {"color": (0.4, 0.45, 0.52, 1), "metal": 0.0, "rough": 0.95},
    "Graybox_ClothesDark": {"color": (0.15, 0.16, 0.19, 1), "metal": 0.0, "rough": 0.95},
    "Graybox_Hair": {"color": (0.28, 0.25, 0.23, 1), "metal": 0.0, "rough": 0.9},
}


# ---------------------------------------------------------------------------
# Version one's shapes. Its 24 models must come out the same bytes every time, so
# nothing they use may change: add a new shape further down instead.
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


def smooth_like_ellipse(nrm, stretch):
    """Fix the side normals after stretching a cylinder sideways into an oval."""
    n = nrm.copy()
    n[:, 0] /= stretch
    length = np.linalg.norm(n, axis=1, keepdims=True)
    length[length == 0] = 1
    return n / length


# ---------------------------------------------------------------------------
# More shapes, for the later models
# ---------------------------------------------------------------------------

def span(x0, x1, y0, y1, z0, z1) -> Part:
    """A box given by its edges instead of its size and center."""
    return box((x1 - x0, y1 - y0, z1 - z0), ((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2))


def label(width, height, center=(0, 0, 0), facing="-y") -> Part:
    """A flat rectangle with 0..1 UVs, reading the right way up from the side it faces: -y, +y, -x, +x or z."""
    if facing == "z":
        return quad(width, height, center)
    turn = {"-y": 0, "+x": 90, "+y": 180, "-x": -90}[facing]
    return quad(width, height, normal_axis="-y").moved(rot_z(turn), center)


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


def limb(a, b, ra, rb, segments=12, rings=3) -> Part:
    """A bar from a to b with round ends, ra thick at a and rb at b: arms, legs, fingers and handles."""
    a, b = np.array(a, float), np.array(b, float)
    length = float(np.linalg.norm(b - a))
    low = [(ra * math.sin(math.pi / 2 * i / rings), -ra * math.cos(math.pi / 2 * i / rings)) for i in range(rings + 1)]
    high = [(rb * math.cos(math.pi / 2 * i / rings), length + rb * math.sin(math.pi / 2 * i / rings))
            for i in range(rings + 1)]
    part = turned(low + high, segments, sharp=60)
    z = (b - a) / length
    x = np.cross((0, 1, 0) if abs(z[1]) < 0.9 else (1, 0, 0), z)
    x /= np.linalg.norm(x)
    return part.moved(np.stack([x, np.cross(z, x), z], axis=1), a)


def power(v, p):
    return math.copysign(abs(v) ** p, v)


def skin(sections, segments=24, square=2.0, bottom=True, top=True) -> Part:
    """A skin over stacked ovals, for bodies, coats and sacks.

    Each section is (z, middle x, middle y, half width, half depth), from the bottom up.
    square is 2 for ovals; 4 and up gives rounded boxes.
    """
    pos, uv, idx = [], [], []
    p = 2.0 / square
    for z, cx, cy, rx, ry in sections:
        for i in range(segments + 1):
            t = 2 * math.pi * (i % segments) / segments
            pos.append((cx + rx * power(math.cos(t), p), cy + ry * power(math.sin(t), p), z))
            uv.append((i / segments * math.pi * (rx + ry) / 100, -z / 100))
    row = segments + 1
    for k in range(len(sections) - 1):
        for i in range(segments):
            q = k * row + i
            idx += [q, q + 1, q + row + 1, q, q + row + 1, q + row]
    pos = np.array(pos)
    parts = [Part(pos, smooth_normals(pos, np.array(idx), seams=(row, len(sections))), uv, idx)]
    for wanted, k, up in ((bottom, 0, False), (top, len(sections) - 1, True)):
        if wanted:
            rim = pos[k * row:(k + 1) * row - 1]
            middle = rim.mean(axis=0)
            fan = np.vstack([middle, rim])
            order = []
            for i in range(segments):
                j = 1 + (i + 1) % segments
                order += [0, 1 + i, j] if up else [0, j, 1 + i]
            parts.append(Part(fan, [(0, 0, 1 if up else -1)] * len(fan), fan[:, :2] / 100 * (1, -1), order))
    return merge(parts)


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


def flat(outline, thickness, z0=0.0) -> Part:
    """A flat shape cut from board: an outline of (x, y) points, counter-clockwise, and a thickness."""
    pts = [tuple(map(float, p)) for p in outline]
    n = len(pts)
    pos, nrm, uv, idx = [], [], [], []
    ears = cut_into_triangles(pts)
    for z, up in ((z0, -1), (z0 + thickness, 1)):
        base = len(pos)
        for x, y in pts:
            pos.append((x, y, z)), nrm.append((0, 0, up)), uv.append((x / 100, -y / 100))
        for a, b, c in ears:
            idx += [base + a, base + b, base + c] if up > 0 else [base + a, base + c, base + b]
    run = 0.0
    for i in range(n):
        (x0, y0), (x1, y1) = pts[i], pts[(i + 1) % n]
        length = math.hypot(x1 - x0, y1 - y0)
        out = ((y1 - y0) / length, -(x1 - x0) / length, 0)
        base = len(pos)
        for x, y, z, u in ((x0, y0, z0, run), (x1, y1, z0, run + length),
                           (x1, y1, z0 + thickness, run + length), (x0, y0, z0 + thickness, run)):
            pos.append((x, y, z)), nrm.append(out), uv.append((u / 100, -z / 100))
        idx += [base, base + 1, base + 2, base, base + 2, base + 3]
        run += length
    return Part(pos, nrm, uv, idx)


def cut_into_triangles(pts):
    """Splits a simple counter-clockwise outline into triangles by clipping its ears."""
    def turn(a, b, c):
        return (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])

    left, out = list(range(len(pts))), []
    while len(left) > 3:
        for k in range(len(left)):
            i, j, m = left[k - 1], left[k], left[(k + 1) % len(left)]
            a, b, c = pts[i], pts[j], pts[m]
            if turn(a, b, c) <= 1e-9:
                continue
            if any(turn(a, b, pts[o]) >= 0 and turn(b, c, pts[o]) >= 0 and turn(c, a, pts[o]) >= 0
                   for o in left if o not in (i, j, m)):
                continue
            out.append((i, j, m))
            left.pop(k)
            break
        else:
            raise ValueError("this outline crosses itself or isn't counter-clockwise")
    return out + [tuple(left)]


def both_sides(part) -> Part:
    """The same surface seen from the front and from the back: cloth and paper."""
    back = part.idx.reshape(-1, 3)[:, ::-1]
    return merge([part, Part(part.pos, -part.nrm, part.uv, back, part.alpha)])


def cloth(fn, nu, nv) -> Part:
    """An open sheet: fn(u, v) -> point, with u, v in 0..1. Seen from both sides, with 0..1 UVs."""
    return both_sides(surface(fn, nu, nv, wrap_u=False))


def mirrored(part) -> Part:
    """The same part on the other side of the model: left hand to right hand."""
    flip = np.array([-1.0, 1.0, 1.0])
    return Part(part.pos * flip, part.nrm * flip, part.uv, part.idx.reshape(-1, 3)[:, ::-1], part.alpha)


def stretched(part, x=1.0, y=1.0, z=1.0) -> Part:
    """Squashes or stretches a part, and keeps its shading right."""
    s = np.array([x, y, z], float)
    n = part.nrm / s
    n /= np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-9)
    return Part(part.pos * s, n, part.uv, part.idx, part.alpha)


def tidy(part) -> Part:
    """Drops triangles with no area, and points nothing uses."""
    tri = part.idx.reshape(-1, 3)
    p = part.pos.astype("<f4").astype(float)
    area = np.linalg.norm(np.cross(p[tri[:, 1]] - p[tri[:, 0]], p[tri[:, 2]] - p[tri[:, 0]]), axis=1) / 2
    tri = tri[area > 1e-6]
    used = np.unique(tri)
    new = np.full(len(part.pos), -1, np.int64)
    new[used] = np.arange(len(used))
    return Part(part.pos[used], part.nrm[used], part.uv[used], new[tri], part.alpha[used])


# ---------------------------------------------------------------------------
# A model
# ---------------------------------------------------------------------------

class Model:
    """A model: parts grouped by material slot, plus notes for the asset list."""

    def __init__(self, name, folder, feature, what, pivot, version=1, play="", made="2026-12-21"):
        self.name, self.folder, self.feature, self.what, self.pivot = name, folder, feature, what, pivot
        self.version = version    # the demo version that first needs it
        self.play = play          # the slots that change in play, and how
        self.made = made
        self.slots: dict[str, list[Part]] = {}
        self.droop = False
        self.neat = made > "2026-12-21"   # version one's files keep their first bytes

    def add(self, material, *parts):
        self.slots.setdefault(material, []).extend(parts)
        return self

    def merged(self) -> dict[str, Part]:
        return {slot: tidy(merge(parts)) if self.neat else merge(parts) for slot, parts in self.slots.items()}

    def bounds(self):
        """Its edges in the editor at Rotation 0, measured from the pivot: x, x, y, y, z, z in cm."""
        pts = np.concatenate([p.pos for p in self.merged().values()])
        lo, hi = pts.min(axis=0), pts.max(axis=0)
        return (lo[0], hi[0], -hi[1], -lo[1], lo[2], hi[2])   # Unreal's Y is the script's -Y

    def faults(self) -> list[str]:
        """What a renderer or a player would trip over: broken numbers, or faces lit from the wrong side."""
        found = []
        for slot, part in self.merged().items():
            if slot not in MATERIALS:
                found.append(f"{slot} isn't a material")
            if not (np.isfinite(part.pos).all() and np.isfinite(part.nrm).all() and np.isfinite(part.uv).all()):
                found.append(f"{slot} has a number that isn't a number")
                continue
            if self.neat:
                tri = part.idx.reshape(-1, 3)
                face = np.cross(part.pos[tri[:, 1]] - part.pos[tri[:, 0]], part.pos[tri[:, 2]] - part.pos[tri[:, 0]])
                wrong = int((np.einsum("ij,ij->i", face, part.nrm[tri].sum(axis=1)) <= 0).sum())
                if wrong:
                    found.append(f"{slot} has {wrong} of {len(tri)} faces turned the wrong way")
        return found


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
    for mat_name, part in model.merged().items():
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


def number(v) -> str:
    """A size for a table: at most two decimals, and no stray zeros or minus zero."""
    text = f"{v:.2f}".rstrip("0").rstrip(".")
    return "0" if text in ("-0", "") else text


TABLE_FIELDS = ["Name", "Folder", "Version", "MinX", "MaxX", "MinY", "MaxY", "MinZ", "MaxZ", "Triangles", "Slots", "Pivot"]


def write_table(rows: list[dict]) -> None:
    """Every model's edges, for Tools/make-studio-plan.py, which can't open the model files on GitHub."""
    with TABLE.open("w", newline="", encoding="utf-8") as f:
        writer = csv.DictWriter(f, fieldnames=TABLE_FIELDS, lineterminator="\n")
        writer.writeheader()
        writer.writerows(sorted(rows, key=lambda r: r["Name"]))
