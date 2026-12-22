#!/usr/bin/env python3
"""Make gray-box bodies for everyone who comes to the door, and for the cat and the dog.

Each visitor is two models: a body, and a head whose pivot is the bottom of the
neck, so it can turn to look at the peephole or down the hallway. They stand
still. Real, animated characters replace them after the fun check; until then
they give everyone a height, an outline and a pose you can tell apart through a
peephole. Everybody who comes to the door is an adult.

- The coat has its own slot, Graybox_Coat, for the color BP_Visitor gives each person.
- Hands are where the thing they carry goes. The asset log says where, for each one.
- There's no body for Unknown (nobody ever sees them) or for Denise (a voice on the phone).

Run it from the repository root (it works in fish too). With part of a name it
makes only those models:

    python Tools/make-visitor-models.py
    python Tools/make-visitor-models.py Lenny

It needs numpy (sudo pacman -S python-numpy).
"""

from __future__ import annotations

import math

import numpy as np

from meshkit import (Model, box, cylinder, ellipsoid, limb, merge, part_of_name, pillow, quad, rod, rot_x, rot_y, rot_z, skin, span,
                     surface, torus, turned, write_models)

RECIPE_VERSION = "1"
MADE = "2026-12-22"
TOOL_NAME = "Tools/make-visitor-models.py"
FOLDER = "Characters/Visitors"

# Where an elbow and a wrist are from the shoulder, as shares of the person's height: out, back, up.
ARMS = {
    "down": ((0.022, 0.012, -0.170), (0.030, -0.020, -0.320)),
    "front": ((0.018, 0.015, -0.170), (-0.015, -0.130, -0.140)),       # the forearm held out, for something to read or give
    "book": ((0.020, 0.010, -0.168), (-0.075, -0.110, -0.125)),        # both hands in front of the chest
    "cradle": ((0.030, 0.000, -0.168), (-0.070, -0.125, -0.165)),      # something held against the body
    "pocket": ((0.045, 0.020, -0.162), (-0.045, -0.080, -0.255)),
    "belt": ((0.065, 0.030, -0.155), (-0.012, -0.066, -0.262)),
    "shoulder": ((0.035, -0.085, -0.140), (0.010, -0.060, 0.005)),     # a hand up at the shoulder, under a box
}

# name, version, height, build (1 is average), coat's hem as a share of height, stoop in cm, right arm, left arm, hair, extras, words
PEOPLE = [
    ("Lenny", 1, 175, 1.02, 0.455, 6, "cradle", "down", "thin", ("zipper", "collar"), "a little stooped, in a windbreaker, one arm around a grocery bag"),
    ("Kai", 1, 174, 0.92, 0.46, 1, "pocket", "pocket", "messy", ("hood", "pouch"), "in a hoodie, both hands in its pocket"),
    ("Nadia", 1, 166, 0.90, 0.20, 0, "down", "front", "bob", ("belt", "collar", "watch"), "in a long coat, one wrist up to read her watch"),
    ("Mitch", 2, 179, 1.10, 0.445, 0, "down", "down", "short", ("zipper", "collar", "boxy"), "in a new work jacket that still has its folds"),
    ("Doreen", 2, 159, 1.06, 0.10, 3, "front", "cradle", "curls", ("quilted", "belt", "slippers"), "in a quilted robe, one hand out for a plate and one arm for the cat"),
    ("Pruitt", 2, 170, 0.98, 0.44, 3, "book", "book", "thin", ("buttons", "glasses"), "in a cardigan, both hands on his envelope book"),
    ("Varga", 2, 163, 0.96, 0.44, 0, "front", "cradle", "tail", ("collar", "buttons", "glasses"), "one hand out with a flashlight, a clipboard on the other arm"),
    ("Sal", 2, 174, 1.24, 0.47, 1, "down", "down", "short", ("collar", "cap", "mustache", "pockets"), "broad, in a work shirt and a cap, a hand down for his toolbox"),
    ("Coombs", 2, 183, 1.08, 0.485, 0, "belt", "belt", "short", ("collar", "dutybelt", "badge", "brim"), "in uniform, thumbs in the belt, under a wide hat"),
    ("Tobes", 3, 188, 0.98, 0.45, 0, "down", "down", "quiff", ("zipper", "tallcollar"), "tall, his hair swept up, in a very clean jacket"),
    ("Wren", 3, 165, 0.92, 0.27, 0, "front", "down", "knot", ("open", "apron"), "in a coat over a bar apron, a card in one hand"),
    ("Plumber", 4, 178, 1.06, 0.45, 0, "down", "down", "short", ("zipper", "collar", "pockets", "beard"), "bearded, in a clean work jacket, a hand down for the toolbox he never opens"),
    ("Emmett", 4, 176, 0.98, 0.46, 0, "front", "shoulder", "short", ("cap", "vest", "phone"), "one hand up under a box on his shoulder, a phone strapped to the other wrist"),
]


def person(name, version, height, build, hem, stoop, right, left, hair, extras, words):
    h = height
    lean = lambda z: -stoop * max(0.0, (z / h - 0.5) / 0.33) ** 1.6          # toward the front, which is -Y
    body = Model(f"SM_Visitor_{name}", FOLDER, f"Version {version}: {name} at the door (DT_HallPeople)", "", "Between the feet, on the floor", made=MADE)
    coat, skin_parts = [], []

    # Legs and feet.
    wide = 0.5 + build / 2
    for s in (-1, 1):
        hip, knee, ankle = (s * 0.050 * h * wide, 0, 0.49 * h), (s * 0.058 * h, -0.8, 0.275 * h), (s * 0.062 * h, 1.2, 0.045 * h)
        body.add("Graybox_Trousers", rod([hip, tuple(np.add(hip, knee) / 2), knee, tuple(np.add(knee, ankle) / 2), ankle],
                                         [0.050 * h * wide, 0.044 * h * wide, 0.034 * h, 0.031 * h, 0.028 * h], 14))
        if "slippers" in extras:
            body.add("Graybox_Label", pillow((10.4, 25, 7), (s * 0.064 * h, -3.8, 3.5), (2.8, 2.4), 24, 10))
        else:
            body.add("Graybox_Dark", pillow((9.6, 27.5, 8.4), (s * 0.064 * h, -4.2, 4.2), (2.8, 3.4), 24, 10))

    # The coat: ovals from the hem up to the neck.
    boxy = 1.08 if "boxy" in extras else 1.0
    chest, belly = 0.107 * h * build, 0.098 * h * build * (1.1 if build > 1.15 else 1.0)
    flare = 1.0 + max(0.0, 0.42 - hem) * 0.75
    rows = [(hem, 0.100 * h * wide * flare, 0.072 * h * wide * flare), (0.50, 0.100 * h * wide, 0.074 * h * wide), (0.56, belly * 0.99, 0.070 * h * build), (0.62, belly * 0.97, 0.066 * h * build),
            (0.70, chest, 0.070 * h * build), (0.765, chest * 1.05, 0.066 * h * build), (0.805, chest * 0.98, 0.054 * h * wide), (0.825, chest * 0.66, 0.040 * h), (0.838, 0.036 * h, 0.034 * h)]
    if "quilted" in extras:                 # soft bands all the way down
        zs = np.arange(hem, 0.76, 0.0125)
        base = lambda i: np.interp(zs, [r[0] for r in rows], [r[i] for r in rows])
        rows = [(z, a + 0.7 * (k % 2), b + 0.7 * (k % 2)) for k, (z, a, b) in enumerate(zip(zs, base(1), base(2)))] + [r for r in rows if r[0] > 0.76]
    coat.append(skin([(z * h, 0, lean(z * h), a * boxy, b * boxy) for z, a, b in rows], 30, 2.5))
    front = lambda z: lean(z) - float(np.interp(z / h, [r[0] for r in rows], [r[2] for r in rows])) * boxy   # the coat's front at this height
    body.add("Graybox_Skin", cylinder(0.030 * h, 0.028 * h, 0.05 * h, 16, 0.825 * h, bottom=False).moved(None, (0, lean(0.84 * h), 0)))

    # Arms and hands. A visitor's right is at -X, because they look toward -Y.
    hands = {}
    for s, pose, side in ((-1, right, "right"), (1, left, "left")):
        shoulder = np.array([s * 0.104 * h * build * boxy, lean(0.80 * h), 0.800 * h])
        elbow, wrist = (shoulder + np.array([s * d[0], d[1], d[2]]) * h for d in ARMS[pose])
        # Keep the hand clear of a wide body.
        wrist[1] = min(wrist[1], front(wrist[2]) - 2.0) if pose in ("cradle", "book", "pocket", "belt") else wrist[1]
        coat += [limb(tuple(shoulder), tuple(elbow), 0.037 * h * wide, 0.028 * h, 14, 4), limb(tuple(elbow), tuple(wrist), 0.028 * h, 0.021 * h, 14, 3)]
        reach = (wrist - elbow) / np.linalg.norm(wrist - elbow)
        palm = wrist + reach * 0.046 * h
        hands[side] = palm
        if pose != "pocket":
            body.add("Graybox_Skin", limb(tuple(wrist), tuple(wrist + reach * 0.075 * h), 0.019 * h, 0.014 * h, 10, 3),
                     limb(tuple(palm), tuple(palm + reach * 3 + np.array([-s * 2.6, -0.8, 0.8])), 1.2, 0.9, 8, 2))
        if side == "left" and "watch" in extras:
            body.add("Graybox_Dark", rod([tuple(wrist + reach * 0.4), tuple(wrist + reach * 2.4)], 0.0225 * h, 12))
            body.add("Graybox_Emitter", ellipsoid(1.5, 1.5, 0.5, tuple(wrist + reach * 1.4 + (0, 0, 0.0225 * h)), 12, 6))
        if side == "right" and "phone" in extras:
            body.add("Graybox_Dark", rod([tuple(wrist - reach * 5), tuple(wrist + reach * 1.5)], 0.024 * h, 12), box((7.4, 13, 0.9), tuple(wrist - reach * 2 + (0, 0, 0.027 * h))))
            body.add("Graybox_Screen", quad(6.6, 11.6, tuple(wrist - reach * 2 + (0, 0, 0.027 * h + 0.5))))

    # What makes the outline theirs.
    strip = lambda z0, z1, w, out: skin_strip(front, z0 * h, z1 * h, w, out)
    if "zipper" in extras:
        body.add("Graybox_Metal", strip(hem, 0.80, 0.8, 0.35))
    if "buttons" in extras:
        body.add("Graybox_Shirt", triangle_front(front, h))
        body.add("Graybox_Dark", *[ellipsoid(0.9, 0.5, 0.9, (0, front(z * h) - 0.2, z * h), 10, 6) for z in np.linspace(hem + 0.03, 0.69, 5)])
    if "collar" in extras:
        ring = [(0.043 * h * math.cos(a), lean(0.835 * h) + 0.041 * h * math.sin(a), 0.838 * h - 0.012 * h * (1 if math.sin(a) < -0.5 else 0)) for a in np.linspace(-1.25, 4.39, 22)]
        coat.append(rod(ring, 0.0105 * h, 8))
    if "tallcollar" in extras:              # zipped up to the chin
        coat.append(skin([(z * h, 0, lean(z * h), 0.042 * h, 0.042 * h) for z in (0.822, 0.868)], 24, 2, bottom=False, top=False))
        coat.append(torus(0.0415 * h, 0.7, 360, 24, 6).moved(rot_x(90), (0, lean(0.868 * h), 0.868 * h)))
    if "belt" in extras:
        z = 0.60 * h
        body.add("Graybox_Dark", belt(rows, z, h, lean, 0.9, 4.5), box((5, 2, 4.5), (0, front(z) - 1.0, z)))
    if "dutybelt" in extras:
        z = 0.505 * h
        body.add("Graybox_Dark", belt(rows, z, h, lean, 1.2, 5.5), *[box((5, 3.4, 9), (x, front(z) * 0.55, z - 1)) for x in (-15.5, 15.5)])
        body.add("Graybox_Metal", box((6, 1, 4.6), (0, front(z) - 1.5, z)))
    if "badge" in extras:
        body.add("Graybox_Metal", turned([(0, 0), (3, 0), (2.4, 0.8), (0, 0.8)], 6).moved(rot_x(90), (0.052 * h, front(0.74 * h) * 0.88, 0.74 * h)))
        body.add("Graybox_Label", box((6.5, 0.6, 1.5), (-0.052 * h, front(0.735 * h) * 0.88 - 0.3, 0.735 * h)))
        body.add("Graybox_Dark", box((3.6, 2.2, 5), (0.095 * h, lean(0.82 * h) - 4, 0.80 * h)))
    if "pockets" in extras:
        coat += [box((0.062 * h, 1.4, 0.06 * h), (s * 0.052 * h, front(0.72 * h) * 0.90, 0.715 * h)) for s in (-1, 1)]
    if "hood" in extras:
        coat += [ellipsoid(0.062 * h, 0.042 * h, 0.050 * h, (0, lean(0.82 * h) + 0.045 * h, 0.812 * h), 18, 10),
                 rod([(0.045 * h * math.cos(a), lean(0.83 * h) + 0.04 * h * math.sin(a), 0.836 * h - 0.01 * h * (math.sin(a) < 0)) for a in np.linspace(-1.3, 4.44, 20)], 0.013 * h, 8)]
        body.add("Graybox_Label", *[rod([(x, front(0.80 * h) + 1.5, 0.815 * h), (x * 1.2, front(0.76 * h) - 0.4, 0.77 * h), (x * 1.2, front(0.72 * h) - 0.5, 0.70 * h)], 0.3, 6) for x in (-3.2, 3.2)])
    if "pouch" in extras:
        z = 0.525 * h
        coat.append(pillow((0.17 * h, 0.05 * h, 0.095 * h), (0, front(z) + 1.0, z), (4, 3), 24, 10))
    if "vest" in extras:
        body.add("Graybox_Shirt", *[skin([(z * h, 0, lean(z * h), a + 0.8, b + 0.8) for z, a, b in rows if z0 <= z <= z1] or [], 30, 2.5, False, False) for z0, z1 in ((0.50, 0.77),)])
    if "open" in extras:
        body.add("Graybox_Shirt", strip(0.62, 0.805, 0.09 * h, 0.4))
    if "apron" in extras:
        body.add("Graybox_Dark", strip(max(hem + 0.02, 0.30), 0.66, 0.11 * h, 0.8), strip(0.655, 0.67, 0.115 * h, 1.1))
    if name == "Mitch":                     # the creases from the shop's shelf
        coat += [skin_strip(front, 0.47 * h, 0.77 * h, 0.35, 0.3, x) for x in (-0.05 * h, 0.05 * h)]
        body.add("Graybox_Label", box((3.4, 0.12, 5.2), (0.104 * h * build * boxy + 6, lean(0.6 * h), 0.55 * h)))
    body.add("Graybox_Coat", *coat)

    neck = np.array([0, lean(0.845 * h), 0.845 * h])
    where = lambda p: f"X {p[0]:.0f}, Y {-p[1]:.0f}, Z {p[2]:.0f}".replace("-0,", "0,")     # Unreal's Y is the script's -Y
    body.what = (f"{name}'s body, {words}. The head goes at {where(neck)}, the right hand is at {where(hands['right'])} "
                 f"and the left at {where(hands['left'])}")
    return body, head(name, version, h, hair, extras)


def skin_strip(front, z0, z1, width, out, x=0.0):
    """A strip down the front of a coat, following its curve."""
    zs = np.linspace(z0, z1, 14)
    rows = [(z, x, front(z) + 0.6, width / 2, 0.6 + out) for z in zs]
    return skin(rows, 12, 6)


def triangle_front(front, h):
    """The shirt that shows above the top button."""
    zs = np.linspace(0.71, 0.825, 7) * h
    return skin([(z, 0, front(z) + 0.8, 0.4 + 0.034 * h * (z / h - 0.71) / 0.115, 1.0) for z in zs], 12, 5)


def belt(rows, z, h, lean, out, high):
    a, b = (float(np.interp(z / h, [r[0] for r in rows], [r[i] for r in rows])) + out for i in (1, 2))
    return skin([(z - high / 2, 0, lean(z), a, b), (z + high / 2, 0, lean(z), a, b)], 30, 2.5)


def head(name, version, h, hair, extras):
    m = Model(f"SM_Visitor_{name}_Head", FOLDER, f"Version {version}: {name} at the door (DT_HallPeople)",
              f"{name}'s head. Turn it around Z to look left or right, up to 70 degrees", "The bottom of the neck. The body's row says where it goes", made=MADE)
    k = 1 + (h - 172) / 172 * 0.35           # heads vary less than bodies do
    top = 0.155 * h                          # from the neck's pivot to the top of the head
    rx, ry, rz = 7.4 * k, 9.4 * k, 11.6 * k
    mid = np.array([0, -1.5, top - rz])
    at = lambda x, y, z: tuple(mid + np.array([x, y, z]) * k)
    m.add("Graybox_Skin", cylinder(0.029 * h, 0.028 * h, mid[2] - 2, 16, 0.0, bottom=False).moved(None, (0, 0, 0)),
          skin([(mid[2] - rz * 0.98, 0, mid[1] - 4.2 * k, 2.6 * k, 2.6 * k), (mid[2] - rz * 0.80, 0, mid[1] - 2.6 * k, 4.8 * k, 5.6 * k), (mid[2] - rz * 0.45, 0, mid[1] - 1.0 * k, 6.4 * k, 7.8 * k),
                (mid[2], 0, mid[1], rx, ry), (mid[2] + rz * 0.45, 0, mid[1] + 0.3 * k, rx * 0.96, ry * 0.97), (mid[2] + rz * 0.80, 0, mid[1] + 0.6 * k, rx * 0.68, ry * 0.70),
                (mid[2] + rz * 0.96, 0, mid[1] + 0.7 * k, rx * 0.32, ry * 0.34), (mid[2] + rz, 0, mid[1] + 0.7 * k, 0.4, 0.4)], 24, 2.15),
          limb(at(0, -8.9, 0.6), at(0, -10.6, -2.8), 0.8 * k, 1.35 * k, 10, 3), *[ellipsoid(0.9 * k, 1.9 * k, 3.0 * k, at(s * 7.3, 0.8, -0.8), 10, 8) for s in (-1, 1)],
          limb(at(-1.9, -8.2, -6.0), at(1.9, -8.2, -6.0), 0.75 * k, 0.75 * k, 8, 2))
    m.add("Graybox_Dark", *[ellipsoid(1.15 * k, 0.6 * k, 0.65 * k, at(s * 3.0, -8.35, 0.6), 10, 6) for s in (-1, 1)])
    m.add("Graybox_Hair", *[limb(at(s * 1.7, -8.9, 2.5), at(s * 4.7, -7.7, 2.7), 0.5 * k, 0.38 * k, 8, 2) for s in (-1, 1)])

    cap = lambda low, out, back=0.2, front_z=6.4: hair_shell(mid, k, rx, ry, rz, low, out, back, front_z)
    if hair == "thin":                       # a fringe around the back, nothing on top
        m.add("Graybox_Hair", *[ellipsoid(1.4 * k, 4.8 * k, 3.4 * k, at(s * 6.7, 3.0, 1.0), 12, 8) for s in (-1, 1)], ellipsoid(5.8 * k, 1.9 * k, 3.8 * k, at(0, 8.3, 0.6), 14, 8))
    if hair in ("short", "quiff", "messy", "knot", "tail", "bob", "curls"):
        m.add("Graybox_Hair", cap({"short": -2.0, "quiff": -2.0, "messy": -3.0, "knot": -3.4, "tail": -3.4, "bob": -5.5, "curls": -3.0}[hair], 0.9 if hair in ("short", "quiff") else 1.1))
    if hair == "messy":
        rng = np.random.default_rng(174)
        m.add("Graybox_Hair", *[limb(at(3.8 * math.cos(a), 1 + 4.6 * math.sin(a), 9.8), at(6.6 * math.cos(a + 0.5), 0.6 + 7.4 * math.sin(a + 0.5), 11.6 + r), 1.8 * k, 0.6 * k, 7, 2)
                                for a, r in zip(np.linspace(0, 5.7, 10), rng.uniform(-0.8, 1.4, 10))])
    if hair == "quiff":
        m.add("Graybox_Hair", *[limb(at(x, -5.6, 9.2), at(x * 0.8, 1.5, 13.6 - 0.12 * x * x), 2.5 * k, 1.7 * k, 10, 3) for x in (-3.6, -1.2, 1.2, 3.6)])
    if hair == "bob":
        m.add("Graybox_Hair", *[ellipsoid(1.9 * k, 5.6 * k, 8.2 * k, at(s * 7.3, 2.6, -2.8), 12, 10) for s in (-1, 1)], ellipsoid(6.6 * k, 2.4 * k, 8.4 * k, at(0, 8.2, -2.6), 16, 10))
    if hair == "curls":
        m.add("Graybox_Hair", *[ellipsoid(2.7 * k, 2.7 * k, 2.5 * k, at(7.0 * math.cos(b) * math.cos(a), 1.6 + 8.6 * math.cos(b) * math.sin(a), 1.2 + 10.4 * math.sin(b)), 9, 7)
                                for b, n, a0, a1 in ((0.12, 7, -0.25, 3.4), (0.62, 9, -1.1, 4.25), (1.15, 5, 0, 5)) for a in np.linspace(a0, a1, n)])
    if hair == "knot":
        m.add("Graybox_Hair", ellipsoid(3.6 * k, 3.4 * k, 3.0 * k, at(0, 4.6, 12.8), 14, 9))
    if hair == "tail":
        m.add("Graybox_Hair", rod([at(0, 8.6, 4), at(0, 12.2, 3), at(0, 12.8, -3), at(0, 11.4, -10)], [1.6 * k, 2.2 * k, 2.0 * k, 0.7 * k], 10))
    if "beard" in extras:
        def jaw(u, v):                       # from one ear around the chin to the other, below the mouth
            a = math.pi * (1.0 + u)
            low, high = -0.97, -0.30 - 0.32 * max(0.0, -math.sin(a)) ** 3
            z = low + (high - low) * v
            wide, deep, mid_y = (float(np.interp(z, (-0.98, -0.80, -0.45, 0.0), values)) for values in ((2.6, 4.8, 6.4, 7.4), (2.6, 5.6, 7.8, 9.4), (-4.2, -2.6, -1.0, 0.0)))
            out = 0.9 * math.sin(math.pi * min(1.0, 0.12 + v * 0.95)) + 0.15
            return at((wide + out) * math.cos(a), mid_y + (deep + out) * math.sin(a), z * 11.6)
        m.add("Graybox_Hair", surface(jaw, 24, 8, False), *[limb(at(0, -9.2, -4.4), at(s * 3.2, -8.0, -5.0), 0.8 * k, 0.5 * k, 8, 2) for s in (-1, 1)])
    if "mustache" in extras:
        m.add("Graybox_Hair", *[limb(at(0, -9.4, -4.2), at(s * 3.4, -8.3, -4.9), 0.95 * k, 0.45 * k, 8, 2) for s in (-1, 1)])
    if "glasses" in extras:
        m.add("Graybox_Metal", *[torus(2.2 * k, 0.16, 360, 18, 5).moved(None, at(s * 3.0, -9.9, 0.4)) for s in (-1, 1)], rod([at(-0.8, -9.9, 0.8), at(0.8, -9.9, 0.8)], 0.15, 5),
              *[rod([at(s * 5.2, -9.9, 0.7), at(s * 7.9, -7.0, 0.8), at(s * 8.0, 1.0, 0.8)], 0.15, 5) for s in (-1, 1)])
    crown = lambda z, x, y, out: (mid[2] + z * k, 0, mid[1] + 0.4 * k, x * k + out, y * k + out)
    if "cap" in extras:
        m.add("Graybox_Coat", skin([crown(3.6, 7.5, 9.5, 0.8), crown(6.5, 7.4, 9.4, 0.8), crown(10.2, 5.9, 7.6, 0.8), crown(12.6, 2.6, 3.4, 0.8), crown(12.9, 0.3, 0.3, 0)], 24, 2.2),
              pillow((13.6 * k, 9 * k, 0.9), at(0, -12.0, 3.9), (2.3, 2), 24, 6).moved(None, (0, 0, 0)))
    if "brim" in extras:
        m.add("Graybox_Coat", skin([crown(4.6, 7.5, 9.5, 0.8), crown(8, 7.3, 9.2, 0.8), crown(13.6, 5.6, 7.4, 0.6), crown(15.4, 3.2, 4.2, 0), crown(14.6, 0.4, 0.5, 0)][:4], 28, 2.2),
              skin([crown(4.4, 15.4, 17.6, 0), crown(5.2, 15.6, 17.8, 0), crown(5.3, 15.2, 17.4, 0)], 36, 2.0))
        m.add("Graybox_Dark", skin([crown(5.0, 7.5, 9.5, 1.1), crown(6.8, 7.4, 9.4, 1.1)], 28, 2.2))
        m.add("Graybox_Metal", ellipsoid(1.7, 0.6, 1.9, at(0, -10.6, 9.2), 12, 6))
    return m


def hair_shell(mid, k, rx, ry, rz, low, out, back, front_z):
    """Hair that covers the skull from the forehead's edge around to the back."""
    def fn(u, v):
        a = 2 * math.pi * u                                            # 0 is the left ear, a quarter turn is the back
        behind = 0.5 + 0.5 * math.sin(a)
        temple, burn = (math.exp(-((math.sin(a) - at) / wide) ** 2) for at, wide in ((-0.80, 0.14), (-0.28, 0.13)))
        edge = (front_z + (low - front_z) * min(1.0, behind * 1.7) + 1.3 * temple - 3.2 * burn) * k
        b0 = math.asin(max(-0.95, min(0.95, edge / rz)))
        b = b0 + (math.pi / 2 - b0) * v
        c = math.cos(b)
        return (mid[0] + (rx + out) * c * math.cos(a), mid[1] + back * k * 0.8 + (ry + out) * c * math.sin(a), mid[2] + (rz + out) * math.sin(b))
    shell = surface(fn, 28, 9)
    shell.nrm[-29:] = (0, 0, 1)
    return shell


# ---------------------------------------------------------------------------
# The cat and the dog
# ---------------------------------------------------------------------------

def animals():
    out = []

    def animal(name, version, what, pivot="Between its feet, on the floor"):
        out.append(Model(name, FOLDER, f"Version {version}: the animals in the building", what, pivot, made=MADE))
        return out[-1]

    def cat_head(m, at, turn=0.0):
        r = rot_z(turn)
        put = lambda part: part.moved(r, at)
        m.add("Graybox_Fur", put(ellipsoid(4.6, 4.3, 4.0, (0, 0, 0), 18, 12)), put(ellipsoid(2.2, 1.7, 1.5, (0, -3.7, -1.2), 12, 8)),
              *[put(cylinder(1.9, 0.15, 3.6, 8).moved(rot_y(s * 14), (s * 2.7, 0.4, 2.7))) for s in (-1, 1)])
        m.add("Graybox_Dark", put(ellipsoid(0.55, 0.4, 0.4, (0, -5.25, -0.7), 8, 6)), *[put(ellipsoid(0.7, 0.4, 0.85, (s * 1.9, -3.75, 0.7), 8, 6)) for s in (-1, 1)])
        m.add("Graybox_Label", *[put(rod([(s * 1.6, -4.7, -1.3), (s * 5.4, -4.4, -1.3 + d)], 0.05, 4)) for s in (-1, 1) for d in (-0.7, 0.2, 1.1)])

    m = animal("SM_Cat_Sit", 2, "Sergeant, Doreen's cat, sitting: 32 cm to the tips of the ears. It also fits in her left arm")
    m.add("Graybox_Fur", skin([(0, 0, 3.5, 7.6, 9.2), (4, 0, 3.4, 8.2, 9.4), (9, 0, 2.0, 7.0, 7.8), (14, 0, -0.4, 5.6, 6.2), (19, 0, -1.8, 4.4, 4.8), (22, 0, -2.4, 3.2, 3.4)], 24),
          *[limb((s * 3.0, -5.6, 14), (s * 2.6, -7.4, 1.8), 2.2, 1.6, 10) for s in (-1, 1)], *[pillow((3.6, 5.4, 2.6), (s * 2.6, -8.6, 1.3), (2.4, 2.4), 14, 8) for s in (-1, 1)],
          *[ellipsoid(3.6, 6.4, 4.6, (s * 5.8, 3.4, 4.6), 12, 8) for s in (-1, 1)], rod([(4, 12, 1.6), (9, 11, 1.6), (11.6, 5, 1.6), (10.6, -2, 1.6), (6.4, -8, 1.5)], [1.9, 1.8, 1.7, 1.5, 0.9], 10))
    cat_head(m, (0, -4.2, 25.2))
    m = animal("SM_Cat_Walk", 2, "Sergeant walking, 45 cm long without the tail, which is straight up")
    m.add("Graybox_Fur", rod([(0, -13, 21), (0, -11, 20.4), (0, -3, 19.4), (0, 6, 19.4), (0, 12, 20.2), (0, 14.5, 20)], [2.6, 5.4, 6.0, 6.2, 5.4, 2.4], 16), limb((0, -11, 21.6), (0, -16, 25.6), 3.6, 3.0, 12),
          *[rod([(x, y, 18), (x, y + b, 9.6), (x, y + d, 1.6)], [2.8, 1.8, 1.3], 10) for x, y, b, d in ((-3, -10, 0.6, -4.5), (3, -10, 0.4, 3.4), (-3, 10.5, 2.8, 5.8), (3, 10.5, 1.4, -2.0))],
          *[pillow((3.2, 4.8, 2.2), (x, y - 1, 1.1), (2.4, 2.4), 14, 8) for x, y in ((-3, -14.5), (3, -6.6), (-3, 16.3), (3, 8.5))], rod([(0, 14, 21), (0, 18, 26), (0, 19.4, 34), (0.4, 18, 42)], [1.7, 1.5, 1.3, 0.8], 10))
    cat_head(m, (0, -18.6, 27.6))

    # Lawsuit is the size of a loaf of bread.
    def dog(name, what, chest, rump, nose, legs, tail):
        """chest and rump are the ends of the back, nose is the head's middle and how far down it points."""
        m = animal(name, 2, what)
        c, r = np.array(chest, float), np.array(rump, float)
        m.add("Graybox_Fur", rod([tuple(c + (c - r) * 0.18), tuple(c), tuple((c + r) / 2 + (0, 0, -0.3)), tuple(r), tuple(r + (r - c) * 0.16)], [1.8, 4.3, 4.2, 4.0, 1.6], 16))
        for x, top, knee, foot in legs:
            for s in (-1, 1):
                m.add("Graybox_Fur", rod([(s * x, *top), (s * (x + 0.2), *knee), (s * x, *foot)], [2.0, 1.2, 0.9], 9), pillow((2.2, 3.2, 1.5), (s * x, foot[0] - 0.6, foot[1] - 0.25), (2.4, 2.4), 12, 6))
        (y, z), down = nose[:2], nose[2]
        turn = rot_x(down)
        put = lambda part: part.moved(turn, (0, y, z))
        m.add("Graybox_Fur", limb(tuple(c + (0, -0.5, 1.5)), (0, y + 1.2, z - 0.6), 2.7, 2.3, 12), put(ellipsoid(3.3, 3.3, 3.0, (0, 0, 0), 16, 10)), put(limb((0, -2.2, -0.7), (0, -5.0, -1.0), 1.6, 1.15, 12)),
              *[put(pillow((1.2, 2.6, 4.4), (s * 3.2, 0.7, -0.6), (2.2, 2.2), 12, 8)) for s in (-1, 1)], rod(tail, [1.0, 0.8, 0.4], 8))
        m.add("Graybox_Dark", put(ellipsoid(0.75, 0.55, 0.6, (0, -6.1, -0.7), 10, 6)), *[put(ellipsoid(0.5, 0.35, 0.5, (s * 1.4, -2.85, 0.7), 8, 6)) for s in (-1, 1)])
        m.add("Graybox_Band", merge([torus(2.75, 0.35, 360, 18, 6).moved(rot_x(-38), tuple((c + (0, 0.7 + y - 0, 1 + z)) / 2 + (0, -0.6, 0.2)))]))
        return m

    front_legs, back_legs = (2.4, (-6.5, 10.6), (-6.2, 5.6), (-6.6, 1.0)), (2.5, (6.4, 10.6), (7.8, 5.6), (7.2, 1.0))
    dog("SM_Dog_Stand", "Lawsuit, Mr. Pruitt's dog, standing: 23 cm long without the tail and about 22 tall, the size of a loaf of bread",
        (0, -5.5, 12.0), (0, 5.5, 11.8), (-10.4, 18.6, 4), (front_legs, back_legs), [(0, 9.4, 12.8), (0, 12.2, 15.6), (0, 12.6, 18.6)])
    dog("SM_Dog_Sniff", "Lawsuit with his nose to the floor, at the gap under your door", (0, -5.0, 10.4), (0, 5.8, 12.0), (-11.6, 6.8, 42),
        ((2.4, (-6.0, 9.4), (-7.6, 5.0), (-6.6, 1.0)), back_legs), [(0, 9.8, 13.0), (0, 11.6, 17.0), (0, 11.4, 20.4)])
    dog("SM_Dog_Sit", "Lawsuit sitting on your floor", (0, -3.6, 12.6), (0, 4.6, 5.2), (-6.2, 19.8, 0),
        ((2.4, (-4.8, 11.0), (-4.8, 5.8), (-5.4, 1.0)), (3.6, (5.2, 5.0), (0.8, 5.6), (0.4, 1.0))), [(0, 7.6, 2.4), (0, 11.4, 1.6), (0, 14.4, 2.4)])
    return out


def everyone():
    out = [m for spec in PEOPLE for m in person(*spec)]
    slippers, _ = person(*PEOPLE[0][:9], (*PEOPLE[0][9], "slippers"), "the same, but he came out in his slippers. Played straight, never for a laugh")
    slippers.name, slippers.feature = "SM_Visitor_Lenny_Slippers", "Version 5: Lenny's bad night"
    return out + [slippers] + animals()


if __name__ == "__main__":
    write_models(everyone(), TOOL_NAME, RECIPE_VERSION,
                 part_of_name("Make the gray-box people, the cat and the dog from code."))
