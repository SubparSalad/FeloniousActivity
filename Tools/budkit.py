"""Bud shapes for the demo models, so a bud looks the same everywhere.

make-demo-plant.py (the buds on the plant and the trimmed bud) and make-demo-gear.py
(the buds in the zip bags) build on this file. A bud here is a cone of small pointed
pods around a core, with thin curled hairs: white while the plant flowers, orange
when it's ripe, brown past that. It makes nothing by itself.

It needs numpy: sudo pacman -S python-numpy
"""

from __future__ import annotations

import math

import meshkit
from meshkit import Part, ellipsoid, np, smooth_normals


def material(color, rough=0.7, two_sided=True):
    return {"color": (*color, 1), "metal": 0.0, "rough": rough, "two_sided": two_sided}


# Colors are linear, and dark on purpose like the other plant colors (docs/look/visual-style.md, "The plant").
meshkit.MATERIALS.update({
    "Graybox_Bud_Deep": material((0.075, 0.15, 0.055), 0.8),
    "Graybox_Bud_Frost": material((0.23, 0.35, 0.20), 0.55),
    "Graybox_Bud_Old": material((0.25, 0.14, 0.035), 0.85),
    "Graybox_Bud_Scorched": material((0.085, 0.042, 0.012), 0.9),
    "Graybox_Bud_Dead": material((0.105, 0.068, 0.03), 0.95),
    "Graybox_Pistil_White": material((0.66, 0.68, 0.48), 0.8),
    "Graybox_Pistil_Amber": material((0.62, 0.22, 0.012), 0.8),
    "Graybox_Pistil_Brown": material((0.20, 0.065, 0.012), 0.85),
})

# What a bud is made of at each time of the plant's life: shares of its pods and hairs.
KINDS = {
    #             pods: deep, frost, old    hairs: chance, how many each, white, amber (the rest are brown)
    "flowering": {"deep": 0.18, "frost": 0.0, "old": 0.0, "hairs": 0.85, "each": 2, "white": 1.0, "amber": 0.0},
    "ripe": {"deep": 0.14, "frost": 0.24, "old": 0.0, "hairs": 0.75, "each": 2, "white": 0.14, "amber": 0.86},
    "overripe": {"deep": 0.12, "frost": 0.06, "old": 0.62, "hairs": 0.75, "each": 2, "white": 0.0, "amber": 0.18},
    "trimmed": {"deep": 0.16, "frost": 0.24, "old": 0.0, "hairs": 0.6, "each": 2, "white": 0.1, "amber": 0.9},
    "dead": {"deep": 0.0, "frost": 0.0, "old": 0.0, "hairs": 0.5, "each": 1, "white": 0.0, "amber": 0.0},
}


def basis(axis):
    """A turn that takes +Z to `axis`."""
    axis = np.asarray(axis, float) / np.linalg.norm(axis)
    x = np.cross((0, 1, 0) if abs(axis[1]) < 0.9 else (1, 0, 0), axis)
    x /= np.linalg.norm(x)
    return np.stack([x, np.cross(axis, x), axis], axis=1)


def pod(length, width, sides=5) -> Part:
    """A pointed teardrop along +Z, fat low down: one of the lumps a bud is made of."""
    pos = [(0.0, 0.0, 0.0)]
    for z, r, turn in ((0.27, 0.5, 0.0), (0.64, 0.36, 0.5)):
        for i in range(sides):
            a = 2 * math.pi * (i + turn) / sides
            pos.append((r * width * math.cos(a), r * width * math.sin(a), z * length))
    pos.append((0.0, 0.0, length))
    tip = 2 * sides + 1
    idx = []
    for i in range(sides):
        j = (i + 1) % sides
        a, b, c, d = 1 + i, 1 + j, 1 + sides + i, 1 + sides + j
        idx += [0, b, a, a, b, c, b, d, c, c, d, tip]
    pos = np.array(pos, float)
    idx = np.array(idx)
    return Part(pos, smooth_normals(pos, idx), pos[:, :2] / 100, idx)


def hair(start, direction, length, width, rng) -> Part:
    """A thin ribbon that leaves along `direction` and curls, seen from both sides."""
    way = np.asarray(direction, float) / np.linalg.norm(direction)
    side = np.cross(way, (0, 0, 1) if abs(way[2]) < 0.9 else (1, 0, 0))
    side /= np.linalg.norm(side)
    curl = np.cross(side, way) * rng.choice((-1.0, 1.0)) * rng.uniform(0.4, 0.9) + side * rng.uniform(-0.4, 0.4)
    start = np.asarray(start, float)
    middle = start + way * length * 0.55
    way = way + curl
    way /= np.linalg.norm(way)
    pos = np.array([start - side * width / 2, start + side * width / 2,
                    middle - side * width * 0.36, middle + side * width * 0.36, middle + way * length * 0.45])
    idx = np.array([0, 1, 3, 0, 3, 2, 2, 3, 4])
    return Part(pos, smooth_normals(pos, idx), np.zeros((len(pos), 2)), idx)


def bud(rng, base, axis, length, radius, kind="ripe", burnt=0.0, fine=1.0) -> dict[str, list[Part]]:
    """One bud from `base` along `axis`, as parts grouped by material.

    burnt is the share of the bud, from its top, that the lamp has scorched. fine below 1
    makes fewer and bigger pods, for buds that are only seen small.
    """
    spec = KINDS[kind]
    frame = basis(axis)
    base = np.asarray(base, float)
    out: dict[str, list[Part]] = {}

    def add(slot, part):
        out.setdefault(slot, []).append(part)

    green = "Graybox_Bud_Dead" if kind == "dead" else "Graybox_Bud"
    size = max(0.45, min(radius * 0.6, 1.15)) / fine ** 0.5
    count = int(np.clip(2 * math.pi * radius * length / size ** 2 * 0.48, 10, 76) * fine)
    core = ellipsoid(radius * 0.62, radius * 0.62, length * 0.44, (0, 0, length * 0.45), 8, 6)
    add("Graybox_Bud_Old" if kind == "overripe" else ("Graybox_Bud_Dead" if kind == "dead" else "Graybox_Bud_Deep"),
        core.moved(frame, base))
    for i in range(count):
        t = (i + 0.5) / count
        r = radius * math.sin(math.pi * (0.12 + 0.82 * t)) ** 0.6 * (1.06 - 0.34 * t)
        a = i * 2.39996 + rng.uniform(-0.35, 0.35)
        radial = np.array([math.cos(a), math.sin(a), 0.0])
        here = radial * r * 0.52 * rng.uniform(0.8, 1.15) + np.array([0, 0, t * max(length - size * 1.3, 0)])
        way = radial * (1.0 - 0.55 * t) + np.array([0, 0, 0.45 + 1.15 * t])
        way /= np.linalg.norm(way)
        big = size * rng.uniform(0.82, 1.22)

        roll = rng.uniform()
        if kind == "dead":
            slot = green
        elif roll < spec["old"]:
            slot = "Graybox_Bud_Old"
        elif roll < spec["old"] + spec["frost"] * (0.4 + t):
            slot = "Graybox_Bud_Frost"
        elif roll > 1 - spec["deep"] * (1.5 - t):
            slot = "Graybox_Bud_Deep"
        else:
            slot = green
        scorched = burnt > 0 and t > 1 - burnt and rng.uniform() < 0.7
        if scorched:
            slot = "Graybox_Bud_Scorched"
        add(slot, pod(big * 1.4, big * 0.86).moved(frame @ basis(way), base + frame @ here))

        if rng.uniform() >= spec["hairs"]:
            continue
        roll = rng.uniform()
        colour = "Graybox_Pistil_White" if roll < spec["white"] else (
            "Graybox_Pistil_Amber" if roll < spec["white"] + spec["amber"] else "Graybox_Pistil_Brown")
        if scorched or kind == "dead":
            colour = "Graybox_Pistil_Brown"
        # hairs stand out past the pods on a living plant, or they can't be seen; on a trimmed bud they lie close
        close = kind == "trimmed"
        tip = base + frame @ (here + way * big * 0.8 + radial * big * (0.2 if close else 0.34))
        for _ in range(spec["each"]):
            spray = way * (0.8 if close else 0.45) + radial * (0.35 if close else 0.9) + rng.uniform(-0.6, 0.6, 3)
            long = max(0.75, min(1.7, radius * 0.72)) * rng.uniform(0.75, 1.25) * (0.55 if close else 1.0)
            add(colour, hair(tip, frame @ spray, long, 0.18 if close else 0.27, rng))
    return out
