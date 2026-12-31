#!/usr/bin/env python3
"""Makes the one-room demo's plant: every stage, its "something is wrong" looks and one bud.

    python3 Tools/make-demo-plant.py

Writes the plant files and SM_Bud.glb into SourceArt/Growing/. All of one stage's looks are built
from the same stems and leaves, around the same pivot (the stem's base), so the game can
swap one for another in place. The buds are budkit.py's. It needs numpy.

Every leaf slot (Graybox_Leaf and Graybox_Leaf_*) carries the vertex colors the leaf
material reads: alpha is how much a point may sag, red is how far along its leaf it is.
Alpha is capped leaf by leaf, so a full droop never takes a leaf into the soil or the pot.
"""

from __future__ import annotations

import contextlib
import math

import meshkit   # first: it says how to install numpy if it is missing
import budkit
from meshkit import np, Model, Part, rod, rot_y, rot_z, smooth_normals

TOOL_NAME = "Tools/make-demo-plant.py"
RECIPE_VERSION = "1"
MADE = "2026-12-23"
FEATURE = "4. One plant that changes every day (#253)"

# Week 7's material pulls a leaf's points straight down by up to MaxDroopCm x alpha x alpha, in real
# centimeters, however small the game draws the plant. So each leaf's alpha is capped to keep a full
# droop above the soil, and above the pot's rim where the point is out over it. SIZES is the range each
# stage's model is drawn at, as shares of it: about 1.8 cm for a new seedling, 5.6 for the smallest
# vegetative plant, and 25 to 61 for one in flower, which outgrows its 51 cm model.
MAX_DROOP_CM = 15.0
SOIL_GAP, RIM_GAP, RIM_OUT = 0.25, 3.25, 12.25     # cm: a hair inside 0.2, 3.2 and 12.3
SIZES = {"Seedling": (0.25, 1.0), "Vegetative": (0.17, 1.0), "Flowering": (0.3, 1.3), "Ripe": (0.5, 1.3)}
DEAD_HEIGHT = 39.0

# The tall strain (Maui Wowie, mostly sativa): thin fingers, long gaps between the leaves and long loose
# buds, on the same skeletons drawn taller. The seedling looks like any other.
TALL = {"Vegetative": 46.0, "Flowering": 76.0, "Ripe": 90.0}
TALL_LEAF = 0.6      # a finger's width, beside the short strain's
TALL_BUD = (1.25, 0.75)   # length and radius


def material(color, rough=0.7, two_sided=True):
    return {"color": (*color, 1), "metal": 0.0, "rough": rough, "two_sided": two_sided}


# Dark on purpose, like meshkit's plant colors (docs/look/visual-style.md, "The plant").
meshkit.MATERIALS.update({
    "Graybox_Leaf_Pale": material((0.19, 0.23, 0.045), 0.6),
    "Graybox_Leaf_Yellow": material((0.42, 0.34, 0.07), 0.6),
    "Graybox_Leaf_Burnt": material((0.085, 0.032, 0.008), 0.85),
    "Graybox_Leaf_Dead": material((0.20, 0.125, 0.048), 0.95),
    "Graybox_Stem_Dead": material((0.17, 0.125, 0.06), 0.95, False),
})

# Heights (cm) and the widest a model may be: MODEL_BOUNDS in Tools/make-studio-plan.py.
STAGES = {
    "Seedling": {"height": 7.0, "reach": (3.9, 3.9), "what": "Seedling: round seed leaves and the first one-blade true leaves"},
    "Vegetative": {"height": 33.0, "reach": (16.8, 16.8), "what": "Vegetative: fan leaves of 3, 5 and 7 fingers, opposite low and alternating high"},
    "Flowering": {"height": 51.0, "reach": (17.8, 17.8), "what": "Flowering: small buds with white hairs at the top and on the side branches"},
    "Ripe": {"height": 60.0, "reach": (18.3, 17.8), "what": "Ripe: full buds, their hairs mostly amber"},
}
LOOKS = {
    "Thirsty": "thirsty: the leaves and their stalks hang and the top slumps",
    "Hungry": "hungry: pale yellow, starting at the lowest leaves",
    "Burnt": "burnt: dark curled tips, from the top down",
}


# ---------------------------------------------------------------------------
# The skeleton of each stage: where its stems, leaves and buds are
# ---------------------------------------------------------------------------

def V(*a):
    return np.array(a, float)


def heading(yaw, elevation):
    y, e = math.radians(yaw), math.radians(elevation)
    return V(math.cos(y) * math.cos(e), math.sin(y) * math.cos(e), math.sin(e))


def skeleton(stage):
    rng = np.random.default_rng({"Seedling": 11, "Vegetative": 23, "Flowering": 37, "Ripe": 41}[stage])
    H = STAGES[stage]["height"]
    stems, leaves, buds = [], [], []

    def leaf(base, yaw, lift, stalk, fingers, length, level=None, kind="fan"):
        leaves.append({"base": V(*base), "yaw": yaw + rng.uniform(-7, 7), "lift": lift + rng.uniform(-5, 5),
                       "stalk": stalk, "fingers": fingers, "length": length * rng.uniform(0.92, 1.08),
                       "level": float(np.clip(base[2] / (H * 0.9), 0, 1)) if level is None else level,
                       "high": float(base[2] / H),
                       "kind": kind, "seed": int(rng.integers(1 << 30))})

    def bud(base, axis, length, radius, level):
        buds.append({"base": V(*base), "axis": V(*axis) / np.linalg.norm(axis), "length": length, "radius": radius,
                     "level": level, "seed": int(rng.integers(1 << 30))})

    if stage == "Seedling":
        stems.append(([V(0, 0, 0), V(0.1, 0, 1.4), V(0, 0, 3.0), V(0, 0, 4.4)], [0.22, 0.19, 0.15, 0.08]))
        for side in (0, 180):
            leaf((0, 0, 2.1), 30 + side, 8, 0.6, 1, 1.45, 0.0, "seed")
            leaf((0, 0, 3.4), 120 + side, 28, 0.6, 1, 3.3, 0.5)
            leaf((0, 0, 4.3), 30 + side, 55, 0.25, 1, 2.1, 1.0)
        return stems, leaves, buds

    # node height, fingers, blade length, stalk length, lift, side branch length
    nodes = {
        "Vegetative": [(4.5, 3, 5.5, 3.5, 12, 0), (9, 5, 8.5, 5.0, 18, 8), (14.5, 7, 10.0, 5.5, 22, 9),
                       (19.5, 7, 9.5, 5.0, 26, 7.5), (23.5, 7, 8.5, 4.0, 30, 5), (27, 5, 6.8, 3.0, 35, 3),
                       (30, 5, 4.8, 1.8, 46, 0)],
        "Flowering": [(6, 5, 8.0, 4.5, 6, 9), (12, 7, 10.5, 5.5, 12, 13), (19, 7, 11.0, 5.5, 18, 13),
                      (26, 7, 10.0, 4.8, 22, 11), (32, 7, 8.8, 4.0, 26, 8), (38, 5, 7.0, 3.0, 30, 5),
                      (43, 5, 5.5, 2.2, 36, 3), (47, 3, 4.0, 1.4, 45, 0)],
        "Ripe": [(7, 5, 8.0, 5.0, 2, 10), (14, 7, 10.5, 6.0, 8, 14), (22, 7, 11.0, 5.5, 14, 14),
                 (30, 7, 10.0, 4.8, 18, 12), (37, 7, 8.5, 4.0, 22, 9), (44, 5, 6.8, 3.0, 26, 6),
                 (50, 3, 5.0, 2.0, 34, 3)],
    }[stage]
    thick = {"Vegetative": (0.55, 0.16), "Flowering": (0.8, 0.22), "Ripe": (0.95, 0.28)}[stage]
    wobble = [V(0, 0, 0)] + [V(rng.uniform(-0.35, 0.35), rng.uniform(-0.35, 0.35), H * f) for f in (0.25, 0.5, 0.75)]
    wobble.append(V(0, 0, H * (0.97 if stage == "Vegetative" else 0.9)))
    stems.append((wobble, list(np.linspace(*thick, len(wobble)))))

    def on_stem(z):
        zs = [p[2] for p in wobble]
        return V(np.interp(z, zs, [p[0] for p in wobble]), np.interp(z, zs, [p[1] for p in wobble]), z)

    yaw = rng.uniform(0, 90)
    for i, (z, fingers, length, stalk, lift, branch) in enumerate(nodes):
        opposite = i < (len(nodes) + 1) // 2      # opposite pairs low down, then one at a time
        yaw += 90 if opposite else 137.5
        sides = (0, 180) if opposite else (0, 180 - 25)
        for k, side in enumerate(sides):
            node = on_stem(z + (0 if opposite else k * 2.4))
            turn = yaw + side
            leaf(node, turn, lift, stalk, fingers, length)
            if not branch:
                continue
            reach = branch * rng.uniform(0.85, 1.1)
            out = turn + rng.uniform(-18, 18)
            mid = node + heading(out, 34) * reach * 0.55
            end = mid + heading(out, 58) * reach * 0.5
            stems.append(([node, mid, end], [thick[0] * 0.42, thick[0] * 0.3, 0.12]))
            small = max(3, fingers - 2)
            level = float(np.clip(z / (H * 0.9), 0, 1))
            for s in (-1, 1):
                leaf(mid, out + s * 75, 14, stalk * 0.4, small if small % 2 else small - 1, length * 0.55, level)
            leaf(end, out + 20, 35, stalk * 0.3, 3, length * 0.42, level)
            if stage == "Flowering":
                bud(end - V(0, 0, 0.6), heading(out, 75), 2.2 + 1.8 * level, 0.75 + 0.45 * level, level)
            elif stage == "Ripe":
                bud(end - V(0, 0, 1.2), heading(out, 76), 4.5 + 3.5 * level, 1.35 + 0.7 * level, level)
                if reach > 8:
                    bud(mid - V(0, 0, 0.5), heading(out, 80), 3.4, 1.15, level * 0.8)
        if stage == "Flowering" and z >= 19:
            bud(on_stem(z - 0.5), (0, 0, 1), 2.4 + z / 25, 0.9 + z / 90, z / H)
        if stage == "Ripe" and z >= 22:
            bud(on_stem(z - 1.0), (0, 0, 1), 6.0, 1.7 + z / 100, z / H)

    top = wobble[-1]
    if stage == "Vegetative":
        for k in range(4):
            leaf(top - V(0, 0, 0.3), yaw + 90 * k, 58, 0.8, 3 if k % 2 else 5, 3.4 if k % 2 else 4.2, 1.0)
    else:
        big = stage == "Ripe"
        length, radius = (15.0, 2.9) if big else (8.0, 1.9)
        bud(top - V(0, 0, length * 0.3), (0, 0, 1), length, radius, 1.0)
        for k in range(5):
            leaf(top + V(0, 0, -2.5 + k * (1.3 if big else 0.6)), yaw + 137.5 * k, 28, 0.8, 3,
                 5.0 if big else 4.2, 1.0)
    return stems, leaves, buds


# ---------------------------------------------------------------------------
# Shapes
# ---------------------------------------------------------------------------

def tapered(points, radii, segments, alpha=0.0, fine=2):
    """A rod through a few points, smoothed."""
    pts = np.array(points, float)
    n = len(pts)
    ext = np.vstack([2 * pts[0] - pts[1], pts, 2 * pts[-1] - pts[-2]])
    out, rad = [], []
    for i in range(n - 1):
        p0, p1, p2, p3 = ext[i:i + 4]
        for t in np.arange(fine) / fine:
            out.append(0.5 * (2 * p1 + (p2 - p0) * t + (2 * p0 - 5 * p1 + 4 * p2 - p3) * t * t
                              + (3 * p1 - p0 - 3 * p2 + p3) * t ** 3))
            rad.append(radii[i] + (radii[i + 1] - radii[i]) * t)
    out.append(pts[-1])
    rad.append(radii[-1])
    part = rod(out, rad, segments)
    part.alpha = np.full(len(part.pos), float(alpha))
    return part


def blade(length, width, *, teeth, droop=0.0, curl=0.0, curl_from=1.0, fold=0.35, start=0.0, serrate=0.24):
    """One leaflet along +X. Returns the whole part and, for each triangle, how far along it is."""
    def profile(s):
        if not teeth:
            return math.sqrt(max(0.0, 1 - (2 * s - 1) ** 2))
        return (s ** 0.65) * ((1 - s) ** 0.9) / 0.355

    if teeth:
        step = 0.84 / teeth
        cuts = [(0.0, 0.06), (0.07, profile(0.07) * 0.85)]
        for k in range(teeth):
            s = 0.13 + k * step
            cuts.append((s, profile(s) * (1 - serrate)))
            cuts.append((s + 0.78 * step, profile(s + 0.45 * step) * 1.08))
        cuts.append((1.0, 0.0))
    else:
        cuts = [(s, max(0.08, profile(s))) for s in (1 - np.cos(np.linspace(0, math.pi, 9))) / 2]

    def midrib(s):
        x = z = 0.0
        for i in range(12):
            t = s * (i + 0.5) / 12
            angle = -droop * t + (curl * (t - curl_from) / (1 - curl_from) if t > curl_from else 0.0)
            x += math.cos(angle) * s / 12
            z += math.sin(angle) * s / 12
        return x * length, z * length

    pos, uv, along, alpha, mids = [], [], [], [], []
    for s, w in cuts:
        x, z = midrib(s)
        half = w * width / 2
        for across, y in enumerate((-half, 0.0, half)):
            pos.append((x, y, z + fold * abs(y)))
            uv.append((s, across / 2))      # base to tip, edge to edge: the leaf textures are drawn so
            along.append(s)
            alpha.append(min(1.0, (start + s * length) / meshkit.DROOP_LENGTH_CM))
    idx = []
    for i in range(len(cuts) - 1):
        a, b = 3 * i, 3 * i + 3
        idx += [a, b + 1, a + 1, a, b, b + 1, a + 1, b + 2, a + 2, a + 1, b + 1, b + 2]   # the top faces up
        mids += [(cuts[i][0] + cuts[i + 1][0]) / 2] * 4
    pos = np.array(pos)
    idx = np.array(idx)
    part = Part(pos, smooth_normals(pos, idx), uv, idx, alpha, along)
    return part, np.array(mids)


@contextlib.contextmanager
def one_leaf(model):
    """Notes which parts make up the leaf being added, so its droop weight can be capped as one."""
    before = {slot: len(parts) for slot, parts in model.slots.items()}
    yield
    model.leaf_groups.append([(slot, i) for slot, parts in model.slots.items()
                              for i in range(before.get(slot, 0), len(parts))])


def add_split(model, part, mids, limits):
    """Put a leaflet's triangles into slots by how far along they are: [(up to, slot), ...]."""
    tri = part.idx.reshape(-1, 3)
    low = -1.0
    for high, slot in limits:
        chosen = tri[(mids > low) & (mids <= high)]
        if len(chosen):
            model.add(slot, Part(part.pos, part.nrm, part.uv, chosen.reshape(-1), part.alpha, part.along))
        low = high


FAN = {1: ([0], [1.0]),
       3: ([-44, 0, 44], [0.66, 1.0, 0.66]),
       5: ([-78, -39, 0, 39, 78], [0.46, 0.76, 1.0, 0.76, 0.46]),
       7: ([-112, -74, -37, 0, 37, 74, 112], [0.3, 0.52, 0.8, 1.0, 0.8, 0.52, 0.3])}


def add_leaf(model, spec, look):
    rng = np.random.default_rng(spec["seed"])
    tips = np.random.default_rng(spec["seed"] + 1)    # its own dice, so a burnt leaf is the healthy one's shape
    level, fingers, length, stalk = spec["level"], spec["fingers"], spec["length"], spec["stalk"]
    lift, pitch, droop, spread, narrow = spec["lift"], -6.0, 0.55, 1.0, 1.0
    curl, curl_from, slots = 0.0, 1.0, [(2.0, "Graybox_Leaf")]
    thin = spec.get("narrow", 1.0)
    jitter = rng.uniform(-1, 1, 4)

    if look == "Thirsty":
        lift = -28 + 14 * jitter[0]
        pitch, droop, spread = -52 + 8 * jitter[1], 1.05, 0.55
        if spec["level"] > 0.95:
            lift, pitch = 5, -55
    elif look in ("Hungry", "Overripe"):
        low, pale = (0.45, 0.68) if look == "Hungry" else (0.22, 0.34)
        if level <= low:
            slots = [(2.0, "Graybox_Leaf_Yellow")]
            lift -= 14
            droop = 0.8
        elif level <= pale:
            slots = [(0.45, "Graybox_Leaf_Pale"), (2.0, "Graybox_Leaf_Yellow")]
        if look == "Overripe" and level <= low and jitter[2] > -0.2:
            slots = [(0.7, "Graybox_Leaf_Yellow"), (2.0, "Graybox_Leaf_Burnt")]
    elif look == "Burnt":
        # a lamp too close burns from the top down: leaves in the lower 40 % stay clean
        heat = min(1.0, max(0.0, (spec["high"] - 0.4) / 0.45))
        if heat:
            burn = 0.06 + 0.30 * heat + 0.03 * jitter[2]
            curl, curl_from = 1.9, 1 - burn
            slots = [(curl_from - 0.05, "Graybox_Leaf"), (curl_from, "Graybox_Leaf_Yellow"), (2.0, "Graybox_Leaf_Burnt")]
    elif look == "Dead":
        lift = -30 + 40 * jitter[0]
        pitch, droop, spread, narrow = -62 + 15 * jitter[1], 1.3, 0.5, 0.65
        length *= 0.8
        curl, curl_from = 3.4 * (0.6 + 0.4 * abs(jitter[3])), 0.45
        slots = [(2.0, "Graybox_Leaf_Dead")]

    out = heading(0, lift)
    mid, end = out * stalk * 0.5 + V(0, 0, stalk * 0.08), out * stalk
    turn = rot_z(spec["yaw"])
    path = [spec["base"] + turn @ p for p in (V(0, 0, 0), mid, end)]
    thick = min(0.17, 0.05 + 0.011 * length)
    petiole = tapered(path, [thick * 1.3, thick, thick * 0.85], 3, fine=1)
    petiole.alpha = np.clip(np.linalg.norm(petiole.pos - spec["base"], axis=1) / meshkit.DROOP_LENGTH_CM, 0, 1)
    model.add(slots[0][1], petiole)

    seed_leaf = spec["kind"] == "seed"
    if fingers == 1 and not seed_leaf and look in (None, "Hungry", "Burnt"):
        droop, pitch = 0.15, 30 if spec["level"] > 0.9 else 4      # a seedling holds its first leaves up
    for angle, share in zip(*FAN[fingers]):
        ln = length * share * rng.uniform(0.94, 1.06)
        wide = 1.0 if seed_leaf else {1: 0.36, 3: 0.27, 5: 0.235, 7: 0.215}[fingers]
        teeth = 0 if seed_leaf else int(np.clip(round(ln * 0.7), 3, 7)) + (2 if fingers == 1 else 0)
        fold = 0.9 if look == "Dead" else (0.1 if seed_leaf else 0.3)      # a dry leaf folds up on itself
        part, mids = blade(ln, ln * wide * narrow * thin, teeth=teeth, droop=droop * rng.uniform(0.8, 1.2), curl=curl,
                           curl_from=curl_from, fold=fold, start=stalk, serrate=0.34 if fingers == 1 else 0.24)
        roll = rng.uniform(-0.25, 0.25) if look == "Dead" else 0.0
        spin = turn @ rot_z(angle * spread + rng.uniform(-3, 3))
        tilt = rot_y(-pitch - rng.uniform(-5, 5) - roll * 30)
        limits = slots
        if look == "Burnt" and curl:      # no two tips burn alike
            shift = tips.uniform(-0.25, 0.25) * (1 - curl_from)
            limits = [(min(high + shift, 0.93) if high < 1 else high, slot) for high, slot in slots]
        add_split(model, part.moved(spin @ tilt, spec["base"] + turn @ end), mids, limits)


def add_bud(model, spec, stage, look, sugar=True):
    rng = np.random.default_rng(spec["seed"])
    base, axis, length, radius = spec["base"], spec["axis"], spec["length"], spec["radius"]
    level = spec["level"]
    if look == "Thirsty":
        axis = axis + V(axis[0], axis[1], 0) * 1.2 - V(0, 0, 0.15 * (level < 0.95))
        axis = axis / np.linalg.norm(axis)
    kind = "overripe" if look == "Overripe" else ("flowering" if stage == "Flowering" else "ripe")
    if not sugar:
        kind = "trimmed"
    frame = budkit.basis(axis)
    burnt = 0.0
    if look == "Burnt":      # only buds that reach into the top quarter of the plant scorch
        reaches = (base + axis * length)[2] / STAGES[stage]["height"]
        burnt = 0.35 * min(1.0, max(0.0, (reaches - 0.75) / 0.25))
    for slot, parts in budkit.bud(rng, base, axis, length, radius, kind, burnt=burnt).items():
        model.add(slot, *parts)

    if not sugar:
        return
    # small one-blade leaves poking out between the calyces
    for i in range(int(2 + length * 0.55)):
        a = i * 2.39996 + 1.3
        t = rng.uniform(0.05, 0.7)
        out = frame @ V(math.cos(a), math.sin(a), 0.7)
        out /= np.linalg.norm(out)
        ln = radius * rng.uniform(1.4, 2.0)
        slot, curl, droop = "Graybox_Leaf", 0.0, 0.6
        if look == "Overripe":
            slot = "Graybox_Leaf_Yellow" if level < 0.5 else "Graybox_Leaf_Pale"
        if look == "Hungry" and level < 0.55:
            slot = "Graybox_Leaf_Pale"
        if look == "Thirsty":
            droop = 2.2
        curl_from, limits = 0.5, [(2.0, slot)]
        if burnt > 0.05:
            curl, curl_from = 2.2, 1 - (0.06 + 0.9 * burnt)
            limits = [(curl_from, slot), (2.0, "Graybox_Leaf_Burnt")]
        part, mids = blade(ln, ln * 0.3, teeth=4, droop=droop, curl=curl, curl_from=curl_from, fold=0.3)
        yaw = math.degrees(math.atan2(out[1], out[0]))
        turn = rot_z(yaw) @ rot_y(-math.degrees(math.asin(out[2])))
        with one_leaf(model):
            add_split(model, part.moved(turn, base + axis * length * t + out * radius * 0.35), mids, limits)


# ---------------------------------------------------------------------------
# A plant
# ---------------------------------------------------------------------------

def build(stage, look, tall=False):
    """One plant: the parts, before it is fitted to its stage's size."""
    shape = "Ripe" if look == "Overripe" else stage
    stems, leaves, buds = skeleton(shape)
    if tall and shape == "Ripe":     # its small side buds never fill out: gaps down the branch, and fewer triangles
        buds = [bud for bud in buds if bud["length"] >= 4]
    model = Model("plant", "Growing", FEATURE, "", "")
    model.leaf_groups = []
    for i, (points, radii) in enumerate(stems):
        points = list(points)
        if look == "Thirsty" and i:      # side branches sag
            for k in range(1, len(points)):
                points[k] = points[k] - V(0, 0, (points[k][2] - points[0][2]) * 0.25)
        model.add("Graybox_Stem", tapered(points, radii, 7 if i == 0 else 4))
    for spec in leaves:
        if look == "Thirsty":
            spec = dict(spec, base=sagged(spec["base"], stems))
        if tall:
            spec = dict(spec, narrow=TALL_LEAF)
        with one_leaf(model):
            add_leaf(model, spec, look)
    for spec in buds:
        if look == "Thirsty":
            spec = dict(spec, base=sagged(spec["base"], stems))
        if tall:
            spec = dict(spec, length=spec["length"] * TALL_BUD[0], radius=spec["radius"] * TALL_BUD[1])
        add_bud(model, spec, shape, look)
    return model


def sagged(base, stems):
    """Where a point on a side branch ends up once that branch has sagged."""
    for points, _ in stems[1:]:
        for p in points[1:]:
            if np.linalg.norm(base - p) < 1.5:
                return base - V(0, 0, (p[2] - points[0][2]) * 0.25)
    return base


def fallen_leaf(model, rng, spot, yaw, length, fingers):
    """A dry leaf lying on the soil at `spot` (x, y), curled at its edges. It can't sag any further."""
    turn, stalk = rot_z(yaw), length * 0.25
    parts = [tapered([V(0, 0, 0), turn @ V(stalk, 0, 0)], [0.1, 0.07], 3, fine=1)]
    for angle, share in zip(*FAN[fingers]):
        ln = length * share * rng.uniform(0.9, 1.1)
        part, _ = blade(ln, ln * 0.2, teeth=int(np.clip(round(ln * 0.8), 3, 6)), droop=-rng.uniform(0.2, 0.5),
                            curl=rng.uniform(1.2, 2.2), curl_from=0.55, fold=0.8, start=stalk)
        spin = turn @ rot_z(angle * 0.6 + rng.uniform(-8, 8)) @ rot_y(rng.uniform(-6, 6))
        parts.append(part.moved(spin @ meshkit.rot_x(rng.uniform(-18, 18)), turn @ V(stalk, 0, 0)))
    low = min(part.pos[:, 2].min() for part in parts)
    with one_leaf(model):
        for part in parts:
            part = part.moved(None, (*spot, 0.3 - low))
            part.alpha = np.zeros(len(part.pos))
            model.add("Graybox_Leaf_Dead", part)


def dead_shape():
    """A plant that dried out and died, whatever its age: a hooked, bare top, bare twigs where the side
    branches end, shrivelled leaves hanging and a few fallen on the soil. No buds."""
    rng = np.random.default_rng(97)
    model = Model("plant", "Growing", FEATURE, "", "")
    model.leaf_groups = []
    stem = [V(0, 0, 0), V(0.3, -0.15, 8), V(-0.2, 0.2, 17), V(0.15, 0.3, 26), V(0.9, 0.35, 33.2),
            V(2.6, 0.5, 37.3), V(4.7, 0.6, 37.7), V(6.3, 0.7, 35.8), V(6.9, 0.75, 32.6)]
    model.add("Graybox_Stem_Dead", tapered(stem, [0.7, 0.62, 0.52, 0.42, 0.31, 0.23, 0.17, 0.12, 0.08], 7))

    def on_stem(z):
        rising = stem[:7]
        return V(*(np.interp(z, [p[2] for p in rising], [p[k] for p in rising]) for k in (0, 1)), z)

    def twig(start, yaw, lift, length, radius=0.11):
        model.add("Graybox_Stem_Dead", tapered([start, start + heading(yaw, lift) * length], [radius, 0.045], 3, fine=1))

    def leaf(base, yaw, fingers, length, stalk):
        spec = {"base": base, "yaw": yaw + rng.uniform(-10, 10), "lift": 0.0, "stalk": stalk, "fingers": fingers,
                "length": length * rng.uniform(0.9, 1.1), "level": 0.5, "high": 0.5, "kind": "fan",
                "seed": int(rng.integers(1 << 30))}
        with one_leaf(model):
            add_leaf(model, spec, "Dead")

    # side branches, each out and then sagging, ending bare
    for n, (z, yaw, reach, tilt) in enumerate(((6.5, 30, 9.0, -32), (11, 200, 11.0, -22), (16, 318, 10.5, -38),
                                              (21, 105, 9.5, -18), (25.5, 238, 8.0, -34), (29.5, 352, 6.0, -12))):
        node = on_stem(z)
        mid = node + heading(yaw, 32) * reach * 0.55
        end = mid + heading(yaw + rng.uniform(-14, 14), tilt) * reach * 0.5
        model.add("Graybox_Stem_Dead", tapered([node, mid, end], [0.3, 0.19, 0.06], 4))
        side = rng.choice((-1, 1))
        twig(mid + (end - mid) * 0.45, yaw + side * rng.uniform(45, 70), rng.uniform(20, 55), rng.uniform(1.6, 2.6))
        leaf(mid, yaw - side * rng.uniform(55, 100), 5 if n < 3 else 3, 7.5 - 0.5 * n, 1.6)
        if n < 4:
            leaf(mid, yaw + side * rng.uniform(75, 125), 3, 6.2 - 0.4 * n, 1.1)
    for z, yaw, fingers, length, stalk in ((8.5, 125, 5, 8.5, 3.5), (11, 40, 5, 8.0, 3.0), (13.5, 270, 5, 9.0, 3.5),
                                           (18.5, 25, 5, 8.5, 3.0), (21, 300, 3, 6.5, 2.4), (23.5, 170, 5, 7.5, 2.8),
                                           (28, 70, 3, 7.0, 2.2), (32.5, 290, 3, 5.5, 1.4)):
        leaf(on_stem(z), yaw, fingers, length, stalk)
    leaf(stem[5] - V(0, 0, 0.2), 140, 3, 4.5, 1.0)
    leaf(stem[7] - V(0, 0, 0.2), 20, 3, 4.0, 0.8)
    twig(on_stem(34.5), 215, 45, 2.8, 0.13)
    twig(stem[5], 80, 50, 2.0)
    for spot_at, away, yaw, length, fingers in ((15, 3.2, 105, 5.5, 5), (80, 3.8, 190, 4.5, 3), (150, 2.8, 62, 5.0, 5),
                                               (218, 4.0, 300, 4.2, 3), (282, 3.0, 355, 5.2, 5), (338, 4.6, 70, 3.8, 3)):
        a = math.radians(spot_at)
        fallen_leaf(model, rng, (away * math.cos(a), away * math.sin(a)), yaw, length, fingers)
    return model


def warp(pos, look, height, stem=False):
    """The top slumps over when the plant is thirsty."""
    pos = pos.copy()
    amount = 0.16 if look == "Thirsty" else 0.0
    if amount:
        d = np.clip((pos[:, 2] - 0.5 * height) / (0.5 * height), 0, None)
        pos[:, 0] += amount * height * 0.6 * d ** 2
        pos[:, 2] -= amount * height * 0.5 * d ** 2
    # nothing under the soil, and nothing through the pot's rim (3 cm above the soil, 14 cm out)
    out = np.hypot(pos[:, 0], pos[:, 1])
    floor = np.where(out > 12.3, 3.5, 0.1 if stem else 0.3)
    low = pos[:, 2] < floor
    if stem:
        low &= out > 1.2      # the stem's foot stays at the pivot
    pos[low, 2] = floor[low]
    return pos


def settled(part, look, height, stem=False):
    """A part moved by warp, lit to match its new shape."""
    pos = warp(part.pos, look, height, stem)
    if np.allclose(pos, part.pos):
        return part
    part = Part(pos, smooth_normals(pos, part.idx), part.uv, part.idx, part.alpha, part.along)
    # where a leaf folded sharply against the soil or the rim, give that face its own normal
    tri = part.idx.reshape(-1, 3).copy()
    face = np.cross(pos[tri[:, 1]] - pos[tri[:, 0]], pos[tri[:, 2]] - pos[tri[:, 0]])
    bad = np.where(np.einsum("ij,ij->i", face, part.nrm[tri].sum(axis=1)) <= 0)[0]
    if not len(bad):
        return part
    extra = tri[bad].reshape(-1)
    flat = np.repeat(face[bad] / np.maximum(np.linalg.norm(face[bad], axis=1, keepdims=True), 1e-9), 3, axis=0)
    tri[bad] = len(pos) + np.arange(len(extra)).reshape(-1, 3)
    return Part(np.vstack([pos, pos[extra]]), np.vstack([part.nrm, flat]), np.vstack([part.uv, part.uv[extra]]),
                tri.reshape(-1), np.concatenate([part.alpha, part.alpha[extra]]),
                np.concatenate([part.along, part.along[extra]]))


def cap_droop(model, smallest, largest):
    """Lowers each leaf's droop weight until a full droop keeps clear of the soil and the pot's rim."""
    for group in model.leaf_groups:
        leaf = [model.slots[slot][i] for slot, i in group]
        pos = np.concatenate([p.pos for p in leaf])
        weight = np.round(np.concatenate([p.alpha for p in leaf]) * 255) / 255     # as the file keeps it
        out = np.hypot(pos[:, 0], pos[:, 1])
        room = smallest * pos[:, 2] - SOIL_GAP
        size = np.maximum(smallest, RIM_OUT / np.maximum(out, 1e-9))     # the smallest at which it's out over the rim
        rim = size * pos[:, 2] - RIM_GAP
        # (a point that's low out there even without any droop is left to the check above: a big plant's edge)
        room = np.where((size <= largest) & ((rim > 0) | (size <= 1)), np.minimum(room, rim), room)
        most = np.sqrt(np.clip(room, 0, None) / MAX_DROOP_CM)
        if (weight > most).any():
            cap = math.floor(most[weight > most].min() * 255) / 255
            for p in leaf:
                p.alpha = np.minimum(p.alpha, cap)


def settle_all(raw, look, height):
    """Every part of a built plant after warp, slot by slot, in the same order."""
    return {slot: [settled(p, look, height, slot.startswith("Graybox_Stem")) for p in parts]
            for slot, parts in raw.slots.items()}


def finished(name, what, slots, scale, leaf_groups, sizes):
    """A plant model at its final size, its droop weights capped."""
    model = Model(name, "Growing", FEATURE, what, "Base of the stem, at soil level", made=MADE)
    model.droop = model.small_color = True
    for slot, parts in slots.items():
        model.add(slot, *[meshkit.stretched(p, *scale) for p in parts])
    model.leaf_groups = leaf_groups
    cap_droop(model, *sizes)
    return model


def plants():
    out = []
    every = [(stage, info, False) for stage, info in STAGES.items()]
    every += [(stage, dict(STAGES[stage], height=height), True) for stage, height in TALL.items()]
    for stage, info, tall in every:
        looks = [None, *LOOKS]
        if stage == "Ripe":
            looks.append("Overripe")
        built, groups = {}, {}
        for look in looks:
            raw = build(stage, look, tall)
            built[look], groups[look] = settle_all(raw, look, info["height"]), raw.leaf_groups
        healthy = np.concatenate([p.pos for parts in built[None].values() for p in parts])
        up = info["height"] / healthy[:, 2].max()
        for look, slots in built.items():
            points = np.concatenate([p.pos for parts in slots.values() for p in parts])
            wide = np.abs(points[:, :2]).max(axis=0)
            # one squeeze for both directions, so a leaf keeps its shape
            out_by = min(1.0, *(np.array(info["reach"]) / wide))
            scale = (out_by, out_by, min(up, info["height"] / points[:, 2].max()))
            if look == "Overripe":
                name, what = "SM_Plant_Overripe", "Overripe: brown hairs, and yellow leaves from the bottom up"
            elif look:
                name, what = f"SM_Plant_{stage}_{look}", f"{stage} plant, {LOOKS[look]}"
            else:
                name, what = f"SM_Plant_{stage}", info["what"]
            if tall:
                name, what = name.replace("SM_Plant_", "SM_Plant_Tall_"), "Maui Wowie, thin-fingered and tall. " + what
            out.append(finished(name, what, slots, scale, groups[look], SIZES[stage]))
    # the dead one is its own shape; it is drawn at the flowering plant's scale
    raw = dead_shape()
    slots = settle_all(raw, None, DEAD_HEIGHT)
    size = DEAD_HEIGHT / max(p.pos[:, 2].max() for parts in slots.values() for p in parts)
    out.append(finished("SM_Plant_Dead", "Dead: dry and brown, bare stem tips, shrivelled leaves hanging and fallen",
                        slots, (size, size, size), raw.leaf_groups, SIZES["Flowering"]))
    return out


def trimmed_bud():
    model = Model("SM_Bud", "Growing", "8. Harvest and trim by hand (#195)",
                  "One trimmed bud, about 4.5 cm long, for the tray, the scale and the bag", "Bottom of the bud",
                  made=MADE)
    model.droop = model.small_color = True
    add_bud(model, {"base": V(0, 0, 0), "axis": V(0, 0, 1), "length": 4.3, "radius": 1.15, "level": 1.0, "seed": 7},
            "Ripe", None, sugar=False)
    points = np.concatenate([p.pos for parts in model.slots.values() for p in parts])
    low = points[:, 2].min()
    wide = np.abs(points[:, :2]).max()
    tall = points[:, 2].max() - low
    for slot, parts in model.slots.items():
        model.slots[slot] = [meshkit.stretched(p.moved(None, (0, 0, -low)), 1.28 / wide, 1.28 / wide, 4.5 / tall)
                             for p in parts]
    return model


if __name__ == "__main__":
    only = meshkit.part_of_name(__doc__.splitlines()[0])
    models = plants() + [trimmed_bud()]
    meshkit.write_models(models, TOOL_NAME, RECIPE_VERSION, only, kind="3D model", status="Try")
    models = [m for m in models if only.lower() in m.name.lower()]
    sizes = [(meshkit.OUT / m.folder / f"{m.name}.glb").stat().st_size for m in models]
    print(f"Largest file {max(sizes) / 1e6:.2f} MB, all {len(sizes)} files {sum(sizes) / 1e6:.2f} MB")
