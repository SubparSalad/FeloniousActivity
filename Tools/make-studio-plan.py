#!/usr/bin/env python3
"""Check the one-room demo's floor plan, measure it, and draw it.

The studio's layout lives in one table, docs/level/studio-layout.csv: every
gray box, model, light and player start, with the Location, Rotation and
Scale you type into the editor's Details panel. This script reads that table
and does the work a level designer does with a tape measure:

- checks that nothing overlaps, both doors swing clear, every walkway is at
  least 100 cm wide and both player starts are clear;
- works out the door chain's gap, the lamp heights and what the window shows;
- traces sight lines: what a visitor sees through the chain gap and through
  the open door, what the peephole sees, and what Player 1 sees on spawning;
- finds the shortest walking routes for a typical day;
- draws the plan, the sight lines, the routes and the window section as SVG
  pictures next to the table, and fills the generated tables in
  docs/level/studio-layout.md.

Move something by editing the CSV, then run it again from the repository root
(it works in fish too, and needs nothing but Python):

    python Tools/make-studio-plan.py

It prints each check with a tick or a cross and exits with an error if any
check fails. With --check it writes nothing and also fails if the pictures or
the doc's tables are out of date, which is how GitHub runs it. Units are Unreal's: centimeters, X and Y on the floor, Z up.
"""

from __future__ import annotations

import argparse
import heapq
import math
import re
import sys
from pathlib import Path

from tablekit import Named, number_problem, read_table

ROOT = Path(__file__).resolve().parent.parent
LEVEL = ROOT / "docs" / "level"
CSV_PATH = LEVEL / "studio-layout.csv"
DOC_PATH = LEVEL / "studio-layout.md"
CHECK_ONLY = "--check" in sys.argv[1:]
STALE = []


def emit(path, text):
    """Write a generated file, or with --check only note that it's out of date."""
    if CHECK_ONLY:
        if not path.exists() or path.read_text(encoding="utf-8") != text:
            STALE.append(path.relative_to(ROOT).as_posix())
        return
    path.write_text(text, encoding="utf-8")

# The player, from week 3 of the learning guide: about 70 cm wide and 176 tall.
PLAYER_RADIUS = 35.0
PLAYER_HEIGHT = 176.0
EYE_HEIGHT = 165.0
STEP_HEIGHT = 45.0         # Character Movement Component's default Max Step Height
WALKWAY_MIN = 100.0        # week 3: walkways at least 100 cm wide
WALK_SPEED_DEFAULT = 600.0  # Character Movement Component's default Max Walk Speed, cm/s
WALK_SPEED_INDOOR = 350.0   # a calmer indoor pace to try at the first walk-around
VISITOR_EYE = 160.0
FOV_H = 90.0               # Unreal's default horizontal field of view
FOV_V = math.degrees(2 * math.atan(math.tan(math.radians(FOV_H / 2)) * 9 / 16))

STUDIO = (-300.0, 300.0, -250.0, 250.0)   # the room inside the walls: x0, x1, y0, y1
HALL = (-700.0, 520.0, -450.0, -270.0)    # the hallway inside its walls
CEILING = 260.0
STREET_Z = -1000.0         # the sidewalk, three floors and a raised ground floor below
STREET_BANDS = [           # (name, y from, y to), measured out from the building's face
    ("near sidewalk", 270, 570), ("near parking lane", 570, 820), ("near traffic lane", 820, 1145),
    ("far traffic lane", 1145, 1470), ("far parking lane", 1470, 1720), ("far sidewalk and bus stop", 1720, 2020),
]
ACROSS_FACE_Y = 2020.0
ACROSS_ROOF_Z = 100.0

LAMP_BEST_CM = 40.0        # DT_Equipment, Lamp_GC75: BestDistanceCm
LAMP_BURN_CM = 25.0        # DT_Equipment, Lamp_GC75: BurnDistanceCm
# Lamp heights are measured from the soil's top to the lamp's pivot (its top, where it
# hangs), the way build week 9's BP_GrowLamp tells the plant model. The lit face is
# 6.55 cm lower (SM_GrowLamp_GC75).
LAMP_START_CM = 80.0       # docs/demo/first-ten-minutes.md: the lamp starts 80 cm above the soil
LAMP_TRAVEL_CM = (25.0, 140.0)  # build week 9's chain: lowest and highest notch above the soil
LAMP_TRAVEL_NEEDED = (25.0, 110.0)  # docs/demo/first-ten-minutes.md: the travel it needs at least
SOIL_TOP = 19.0            # SM_Pot_Fabric11L: the soil's top
PLANT_HEIGHTS = {"Seedling": 7.0, "Vegetative": 33.0, "Flowering": 51.0, "Ripe": 60.0}
CHAIN_LENGTH = 20.0        # SM_DoorChain
CHAIN_TRACK_LOCAL = (94.0, 3.0)   # SM_FrontDoor: the chain's slide track on the inside face
CHAIN_PULL_LOCAL = (0.0, -1.5)    # SM_DoorChain: the links stand 1.5 cm off the wall and pull from there

# Each model's bounds as Unreal shows it (cm, Z up), from Tools/make-graybox-meshes.py and, for the
# plant, lamp, scale and bags, make-demo-plant.py and make-demo-gear.py (which stay inside these):
# x from, x to, y from, y to, z from, z to. That script builds a model's front toward -Y, and
# Unreal's importer turns it toward +Y: a point at (x, y, z) in the script lands at (x, -y, z).
# Nobody has checked this in the editor yet. The first model placed will show it: see "Check the
# first model's orientation" in docs/level/studio-blockout.md.
MODEL_BOUNDS = {
    "SM_FrontDoor": (0, 100, -2.5, 2.5, 0, 215),
    "SM_DoorChain": (0, 20, -1.5, 0, -3.5, 3.5),
    "SM_WallClock": (-15, 15, 0, 4, -15, 15),
    "SM_WallClock_HourHand": (-0.5, 0.5, 4.1, 4.3, -0.6, 8),
    "SM_WallClock_MinuteHand": (-0.3, 0.3, 4.3, 4.4, -2, 12),
    "SM_Pot_Fabric11L": (-15, 15, -15, 15, 0, 22),
    "SM_Plant_Seedling": (-4, 4, -4, 4, 0, 7),
    "SM_Plant_Vegetative": (-17, 17, -17, 17, 0, 33),
    "SM_Plant_Flowering": (-18, 18, -18, 18, 0, 51),
    "SM_Plant_Ripe": (-18.5, 18.5, -18, 18, 0, 60),
    "SM_WateringCan_4L": (-11, 34, -9, 9, 0, 28),
    "SM_GrowLamp_GC75": (-16, 16, -11, 11, -6.55, 0),
    "SM_LampHanger": (-0.25, 0.25, -0.25, 0.25, -100, 0),
    "SM_TrimTray": (-20, 20, -15, 15, 0, 3),
    "SM_TrimScissors": (-8.7, 9, -3.7, 3.7, 0, 1),
    "SM_Bud": (-1.3, 1.3, -1.3, 1.3, 0, 4.5),
    "SM_Scale_Pocket": (-6.25, 6.25, -3.5, 3.5, 0, 2.3),
    "SM_Baggie_Empty": (-3.75, 3.75, -5, 5, 0, 0.3),
    "SM_Baggie_Filled": (-3.75, 3.75, -5, 5, 0, 1.6),
    "SM_Phone": (-3.6, 3.6, -7.5, 7.5, 0, 0.8),
    "SM_Cash_Bill": (-7.8, 7.8, -3.3, 3.3, 0, 0.05),
    "SM_Cash_Fold": (-3.9, 3.9, -3.3, 3.3, 0, 0.8),
    "SM_CashJar": (-4.9, 4.9, -4.9, 4.9, 0, 15.6),
    "SM_CashJar_Fill": (-4.3, 4.3, -4.3, 4.3, 0, 12.5),
    # The small props for the first ten minutes.
    "SM_SoilBag_50L": (-23, 23, -34, 34, 0, 22.03),
    "SM_SeedPacket": (-4.5, 4.5, -7, 7, 0, 0.55),
    "SM_StarterKitBox": (-20, 20, -15, 15, 0, 30),
    "SM_Pot_Fabric11L_Empty": (-15, 15, -15, 15, 0, 22),
    "SM_StashJar": (-3.5, 3.5, -3.5, 3.5, 0, 8.5),
    "SM_StashJar_Fill": (-3.05, 3.05, -3, 3, 0.55, 6.1),
    "SM_BaggieBox": (-6, 6, -4.5, 4.5, 0, 7.4),
    "SM_Tap": (-2.6, 4, -2.6, 21.35, 0, 41.1),
    "SM_WaterStream": (-0.6, 0.6, -0.6, 0.6, -100, 0),
    "SM_Puddle": (-18.8, 20, -17.8, 18.6, 0, 0.2),
    "SM_LightSwitch": (-3.5, 3.5, 0, 1.96, -5.75, 5.75),
    "SM_Outlet": (-3.5, 3.5, 0, 0.83, -5.75, 5.75),
    "SM_LampPlug": (-1.3, 1.3, 0.83, 4.95, -29.5, -0.9),
    "SM_CeilingBulb": (-4.5, 4.5, -4.5, 4.5, -17, 0),
    "SM_Note_Welcome": (-7.5, 7.5, 0, 0.2, -10, 11),
    "SM_TrimPile": (-7.9, 5.2, -5.1, 7.8, 0, 2.5),
    # The hallway outside the door.
    "SM_HallTube": (-62, 62, -7, 7, -4.8, 0),
    "SM_Doormat": (-40, 40, -27.5, 27.5, 0, 1.4),
    "SM_DoorCasing": (-8, 108, -4.5, 2.5, 0, 223),
    "SM_DoorNumber": (43, 57, -3.4, -2.5, 158.3, 176.5),
}

MAKE_IT = {
    "Cube": "Quick Add → Shapes → Cube",
    "Sphere": "Quick Add → Shapes → Sphere",
    "Cylinder": "Quick Add → Shapes → Cylinder",
    "BlockingVolume": "Quick Add → Volumes → Blocking Volume",
    "PointLight": "Quick Add → Lights → Point Light",
    "RectLight": "Quick Add → Lights → Rect Light",
    "DirectionalLight": "The level's own Directional Light",
    "PostProcessVolume": "Quick Add → Visual Effects → Post Process Volume",
    "PlayerStart": "Quick Add → Basic → Player Start",
    "TargetPoint": "Place Actors panel, search Target Point",
}

# Where the player stands to use each thing, facing it.
USE_SPOTS = {
    "mattress": (-120.0, 150.0),
    "plant": (185.0, 185.0),
    "table": (40.0, 115.0),
    "window": (-100.0, 205.0),
    "door": (-180.0, -200.0),
    "shelf": (-75.0, -185.0),
    "floorboard": (-230.0, -15.0),
    "sink": (200.0, -110.0),
}
DAY_ROUTE = [
    ("Wake up and check the plant", "mattress", "plant"),
    ("Fetch the watering can", "plant", "table"),
    ("Fill it at the sink", "table", "sink"),
    ("Water the plant", "sink", "plant"),
    ("Can back, read the order on the phone", "plant", "table"),
    ("Cut the ripe plant", "table", "plant"),
    ("Trim, weigh and bag it at the table", "plant", "table"),
    ("A knock: look out of the window first", "table", "window"),
    ("Peephole, then sell through the chain", "window", "door"),
    ("Count the jar", "door", "shelf"),
    ("Sleep", "shelf", "mattress"),
]
HIDE_ROUTE = [  # version 2's thirty seconds to hide (#273), from the first knock
    ("Grab the bags off the table", "door", "table"),
    ("Into the floorboard", "table", "floorboard"),
    ("Lamp off, closet shut", "floorboard", "plant"),
    ("Back to the door", "plant", "door"),
]

# Things a visitor might see, as sample points (x, y, z).
SIGHT_TARGETS = {
    "Inside the open closet: plant and lamp": [(265, y, z) for y in (150, 175, 200, 225) for z in (40, 80, 120)],
    "Closet door and the floor in front of it (lamp glow)": [(200, y, 5) for y in (150, 185, 220)] + [(215, 185, 100)],
    "Table top: buds, scale, bags": [(x, y, 78) for x in (-10, 20, 50, 80) for y in (15, 40, 65)],
    "Cash jar on the shelf": [(-60, -238, 158)],
    "Mattress": [(-230, y, 27) for y in (80, 150, 220)],
    "Loose floorboard": [(-230, 25, 3)],
    "Counter and sink": [(270, y, 95) for y in (-200, -110)],
    "Fridge": [(234, -40, 120)],
    "Window": [(-100, 249, 150)],
}
SPAWN_TARGETS = {
    "Closet: pot through the open door": (265, 175, 40),
    "Closet: starter kit box": (265, 225, 30),
    "Table": (40, 40, 76),
    "Phone": (45, 22, 76),
    "Wall clock": (215.5, 115, 190),
    "Welcome note on the fridge": (234, -40, 140),
}
# The hallway, from inside the room: a visitor's body is 175 cm tall and 44 across the shoulders.
PEEPHOLE_EYE = (-200.0, -256.0, 160.0)    # the middle of the door, just outside its outer face
PEEPHOLE_REACH = 80.0                     # degrees to each side: a real door viewer shows about 160
VISITOR_BODY = [(22 * math.cos(math.radians(a)), 22 * math.sin(math.radians(a)), z) for a in range(0, 360, 45) for z in (20, 90, 150)]
HALL_SPOTS = {   # who stands where, and the actors whose surface is looked at
    "A visitor at your door": "Spot_Visitor",
    "Someone waiting their turn": "Spot_VisitorWait",
    "Someone arriving at the stairs end": "Spot_VisitorArrive",
}
HALL_THINGS = {
    "The light fitting outside your door": "Hall_Tube_A_Case",
    "The light fitting by the stairs": "Hall_Tube_B_Case",
    "Your doormat": "Hall_Mat",
    "The rail and the board on the far wall": "Hall_Rail",
    "Doreen's door, 4A": "Door_4A",
    "4D": "Door_4D",
    "4C": "Door_4C",
    "The stair door": "Door_Stairs",
}
GUEST_TARGETS = {  # player 2's first frame: down the room at player 1 and the lit closet
    "Player 1": (-120, 130, 120),
    "the closet's lit doorway": (222, 200, 120),
}


# ---------------------------------------------------------------------------
# Reading the table
# ---------------------------------------------------------------------------

class Item:
    def __init__(self, row: dict):
        self.folder = row["Folder"]
        self.name = row["Name"]
        self.kind = row["Kind"]
        self.asset = row["Asset"]
        self.pos = (float(row["X"]), float(row["Y"]), float(row["Z"]))
        self.pitch = float(row["Pitch"])
        self.yaw = float(row["Yaw"])
        self.scale = (float(row["ScaleX"]), float(row["ScaleY"]), float(row["ScaleZ"]))
        self.size = tuple(float(row[k]) if row[k] else 0.0 for k in ("SizeX", "SizeY", "SizeZ"))
        self.version = row["Version"]
        self.note = row["Note"]

    @property
    def solid(self) -> bool:
        return self.kind in ("Cube", "Sphere", "Cylinder", "Model", "BlockingVolume")

    def local_box(self, yaw=None):
        sx, sy, sz = self.scale
        if self.kind in ("Cube", "Sphere", "Cylinder"):
            return (-50 * sx, 50 * sx, -50 * sy, 50 * sy, -50 * sz, 50 * sz)
        if self.kind == "BlockingVolume":
            x, y, z = self.size
            return (-x / 2, x / 2, -y / 2, y / 2, -z / 2, z / 2)
        if self.kind == "Model":
            b = MODEL_BOUNDS[self.asset]
            return (b[0] * sx, b[1] * sx, b[2] * sy, b[3] * sy, b[4] * sz, b[5] * sz)
        return (0, 0, 0, 0, 0, 0)

    def footprint(self, yaw=None):
        """The item's outline on the floor, as four corners in world space."""
        x0, x1, y0, y1, _, _ = self.local_box()
        a = math.radians(self.yaw if yaw is None else yaw)
        c, s = math.cos(a), math.sin(a)
        px, py, _ = self.pos
        return [(px + x * c - y * s, py + x * s + y * c) for x, y in ((x0, y0), (x1, y0), (x1, y1), (x0, y1))]

    def zrange(self):
        _, _, _, _, z0, z1 = self.local_box()
        return (self.pos[2] + z0, self.pos[2] + z1)


def item_problems(row: dict):
    """What a row's Kind asks of its other cells."""
    if row["Kind"] == "Model" and row["Asset"] not in MODEL_BOUNDS:
        yield "Asset", f'there\'s no model called "{row["Asset"]}" in MODEL_BOUNDS, near the top of Tools/make-studio-plan.py.'
    for column in ("SizeX", "SizeY", "SizeZ"):
        if (row["Kind"] == "BlockingVolume" or row[column]) and (trouble := number_problem(row[column])):
            yield column, trouble


def read_items() -> list[Item]:
    numbers = ("X", "Y", "Z", "Pitch", "Yaw", "ScaleX", "ScaleY", "ScaleZ", "Version")
    return [Item(row) for row in read_table(CSV_PATH, "Name", numbers, {"Kind": [*MAKE_IT, "Model"]}, item_problems)]


# ---------------------------------------------------------------------------
# Geometry
# ---------------------------------------------------------------------------

def ccw(poly):
    area = sum(a[0] * b[1] - b[0] * a[1] for a, b in zip(poly, poly[1:] + poly[:1]))
    return poly if area > 0 else poly[::-1]


def hull(points):
    pts = sorted(set((round(x, 6), round(y, 6)) for x, y in points))
    if len(pts) < 3:
        return pts

    def cross(o, a, b):
        return (a[0] - o[0]) * (b[1] - o[1]) - (a[1] - o[1]) * (b[0] - o[0])

    lower, upper = [], []
    for p in pts:
        while len(lower) >= 2 and cross(lower[-2], lower[-1], p) <= 0:
            lower.pop()
        lower.append(p)
    for p in reversed(pts):
        while len(upper) >= 2 and cross(upper[-2], upper[-1], p) <= 0:
            upper.pop()
        upper.append(p)
    return lower[:-1] + upper[:-1]


def clip(p, q, poly):
    """The part of segment p→q inside a convex polygon, as (t0, t1), or None."""
    t0, t1 = 0.0, 1.0
    dx, dy = q[0] - p[0], q[1] - p[1]
    for a, b in zip(poly, poly[1:] + poly[:1]):
        nx, ny = b[1] - a[1], -(b[0] - a[0])           # outward for a counter-clockwise polygon
        num = nx * (a[0] - p[0]) + ny * (a[1] - p[1])
        den = nx * dx + ny * dy
        if abs(den) < 1e-12:
            if num < 0:
                return None
            continue
        t = num / den
        if den < 0:
            t0 = max(t0, t)
        else:
            t1 = min(t1, t)
        if t0 > t1:
            return None
    return (t0, t1)


def inside(pt, poly, margin=0.0):
    for a, b in zip(poly, poly[1:] + poly[:1]):
        if (b[0] - a[0]) * (pt[1] - a[1]) - (b[1] - a[1]) * (pt[0] - a[0]) < margin:
            return False
    return True


def bbox(poly):
    xs, ys = [p[0] for p in poly], [p[1] for p in poly]
    return (min(xs), max(xs), min(ys), max(ys))


def seg_dist(p, a, b):
    dx, dy = b[0] - a[0], b[1] - a[1]
    t = max(0.0, min(1.0, ((p[0] - a[0]) * dx + (p[1] - a[1]) * dy) / (dx * dx + dy * dy or 1)))
    return math.hypot(p[0] - a[0] - t * dx, p[1] - a[1] - t * dy)


def poly_gap(pa, pb):
    """The clear distance between two convex polygons that don't overlap."""
    best = math.inf
    for p in pa:
        for a, b in zip(pb, pb[1:] + pb[:1]):
            best = min(best, seg_dist(p, a, b))
    for p in pb:
        for a, b in zip(pa, pa[1:] + pa[:1]):
            best = min(best, seg_dist(p, a, b))
    return best


def overlap_area(pa, pb):
    """Area shared by two convex polygons (Sutherland-Hodgman clipping)."""
    out = pa
    for a, b in zip(pb, pb[1:] + pb[:1]):
        if not out:
            break
        src, out = out, []
        for p, q in zip(src, src[1:] + src[:1]):
            side_p = (b[0] - a[0]) * (p[1] - a[1]) - (b[1] - a[1]) * (p[0] - a[0])
            side_q = (b[0] - a[0]) * (q[1] - a[1]) - (b[1] - a[1]) * (q[0] - a[0])
            if side_p >= 0:
                out.append(p)
            if (side_p >= 0) != (side_q >= 0):
                t = side_p / (side_p - side_q)
                out.append((p[0] + t * (q[0] - p[0]), p[1] + t * (q[1] - p[1])))
    if len(out) < 3:
        return 0.0
    return abs(sum(a[0] * b[1] - b[0] * a[1] for a, b in zip(out, out[1:] + out[:1]))) / 2


class Box:
    """A solid in plan, with its height range: what sight lines and walking bump into."""

    def __init__(self, name, poly, z0, z1):
        self.name, self.poly, self.z0, self.z1 = name, ccw(poly), z0, z1
        self.bb = bbox(self.poly)


def boxes(items, door_yaw=None, closet_yaw=None, skip=()):
    out = []
    for it in items:
        if not it.solid or it.name in skip or it.folder.startswith("Street"):
            continue
        yaw = None
        if it.name == "FrontDoor" and door_yaw is not None:
            yaw = door_yaw
        if it.name == "Closet_Door" and closet_yaw is not None:
            yaw = closet_yaw
        z0, z1 = it.zrange()
        out.append(Box(it.name, it.footprint(yaw), z0, z1))
    return out


def blocked(e, t, solids, ignore=()):
    """Does anything stand between eye e and point t (both x, y, z)?"""
    lo_x, hi_x = min(e[0], t[0]), max(e[0], t[0])
    lo_y, hi_y = min(e[1], t[1]), max(e[1], t[1])
    for b in solids:
        if b.name in ignore or b.bb[1] < lo_x or b.bb[0] > hi_x or b.bb[3] < lo_y or b.bb[2] > hi_y:
            continue
        span = clip(e, t, b.poly)
        if span is None or span[1] - span[0] < 1e-9:
            continue
        za = e[2] + span[0] * (t[2] - e[2])
        zb = e[2] + span[1] * (t[2] - e[2])
        if max(za, zb) >= b.z0 and min(za, zb) <= b.z1:
            return b.name
    return None


# ---------------------------------------------------------------------------
# Walking: shortest routes around furniture (a visibility graph)
# ---------------------------------------------------------------------------

def walk_obstacles(items, radius, door_yaw=0.0, closet_yaw=-180.0):
    """Everything the player's capsule bumps into, grown by its radius."""
    grow = radius / math.cos(math.pi / 8)
    polys = []
    for b in boxes(items, door_yaw, closet_yaw):
        steps_over = b.z1 <= STEP_HEIGHT and b.name != "Mattress"   # nobody walks across the bed
        if steps_over or b.z0 >= PLAYER_HEIGHT or b.bb[0] > 600 or b.bb[3] > 300:
            continue
        pts = [(x + grow * math.cos(math.radians(22.5 + 45 * k)), y + grow * math.sin(math.radians(22.5 + 45 * k)))
               for x, y in b.poly for k in range(8)]
        polys.append((b.name, ccw(hull(pts))))
    return polys


def segment_free(p, q, polys):
    lo_x, hi_x, lo_y, hi_y = min(p[0], q[0]), max(p[0], q[0]), min(p[1], q[1]), max(p[1], q[1])
    for _, poly in polys:
        bx = bbox(poly)
        if bx[1] < lo_x or bx[0] > hi_x or bx[3] < lo_y or bx[2] > hi_y:
            continue
        span = clip(p, q, poly)
        if span and span[1] - span[0] > 1e-4:
            return False
    return True


class Walker:
    def __init__(self, items, radius, **doors):
        self.polys = walk_obstacles(items, radius, **doors)
        nodes = []
        for _, poly in self.polys:
            cx = sum(p[0] for p in poly) / len(poly)
            cy = sum(p[1] for p in poly) / len(poly)
            for x, y in poly:
                d = math.hypot(x - cx, y - cy) or 1
                n = (x + (x - cx) / d * 0.5, y + (y - cy) / d * 0.5)
                if HALL[0] - 20 <= n[0] <= STUDIO[1] + 20 and HALL[2] - 20 <= n[1] <= STUDIO[3] + 20 \
                        and not any(inside(n, p2, 1e-6) for _, p2 in self.polys):
                    nodes.append(n)
        self.nodes = nodes
        self.edges = {i: [] for i in range(len(nodes))}
        for i in range(len(nodes)):
            for j in range(i + 1, len(nodes)):
                if segment_free(nodes[i], nodes[j], self.polys):
                    d = math.dist(nodes[i], nodes[j])
                    self.edges[i].append((j, d))
                    self.edges[j].append((i, d))

    def clear(self, p):
        return p is not None and not any(inside(p, poly, 1e-6) for _, poly in self.polys)

    def snap(self, p, reach=60.0):
        """The nearest clear spot within reach of p: close enough to use what's there."""
        if self.clear(p):
            return p
        r = 5.0
        while r <= reach:
            for k in range(24):
                q = (p[0] + r * math.cos(math.radians(15 * k)), p[1] + r * math.sin(math.radians(15 * k)))
                if self.clear(q):
                    return q
            r += 5.0
        return None

    def route(self, a, b):
        if a is None or b is None or not (self.clear(a) and self.clear(b)):
            return None, math.inf
        if segment_free(a, b, self.polys):
            return [a, b], math.dist(a, b)
        start, goal = len(self.nodes), len(self.nodes) + 1
        pts = self.nodes + [a, b]
        extra = {start: [], goal: []}
        for i, n in enumerate(self.nodes):
            if segment_free(a, n, self.polys):
                extra[start].append((i, math.dist(a, n)))
            if segment_free(n, b, self.polys):
                extra.setdefault(i, []).append((goal, math.dist(n, b)))
        dist, prev, heap = {start: 0.0}, {}, [(0.0, start)]
        while heap:
            d, u = heapq.heappop(heap)
            if u == goal:
                break
            if d > dist.get(u, math.inf):
                continue
            for v, w in self.edges.get(u, []) + extra.get(u, []):
                if d + w < dist.get(v, math.inf):
                    dist[v], prev[v] = d + w, u
                    heapq.heappush(heap, (d + w, v))
        if goal not in dist:
            return None, math.inf
        path, u = [], goal
        while u != start:
            path.append(pts[u])
            u = prev[u]
        path.append(a)
        return path[::-1], dist[goal]


# ---------------------------------------------------------------------------
# Measurements
# ---------------------------------------------------------------------------

def door_point(door: Item, local, yaw):
    a = math.radians(yaw)
    x, y = local
    return (door.pos[0] + x * math.cos(a) - y * math.sin(a), door.pos[1] + x * math.sin(a) + y * math.cos(a))


def chain_angle(door: Item, chain: Item):
    """The door's Yaw when the chain pulls tight."""
    plate = door_point(chain, CHAIN_PULL_LOCAL, chain.yaw)
    f = lambda yaw: math.dist(door_point(door, CHAIN_TRACK_LOCAL, yaw), plate) - CHAIN_LENGTH
    lo, hi = 0.0, 45.0
    if f(lo) > 0:
        return 0.0
    for _ in range(60):
        mid = (lo + hi) / 2
        lo, hi = (mid, hi) if f(mid) < 0 else (lo, mid)
    return (lo + hi) / 2


def lamp_table():
    rows = []
    for stage, h in PLANT_HEIGHTS.items():
        top = SOIL_TOP + h
        hang = top + LAMP_BEST_CM
        scale = (CEILING - hang) / 100
        burn_scale = (CEILING - (top + LAMP_BURN_CM)) / 100
        rows.append((stage, h, top, scale, CEILING - 100 * scale, burn_scale))
    return rows


def lamp_scale_for(above_soil):
    """LampHanger Scale Z that puts the lamp's lit face this many cm above the soil."""
    return (CEILING - (SOIL_TOP + above_soil)) / 100


def window_view(eye_back):
    """What the window shows to a standing player eye_back cm from it."""
    eye_y = STUDIO[3] - eye_back
    run = 270 - eye_y                              # to the window's outer edge
    down = math.degrees(math.atan((EYE_HEIGHT - 90) / run))
    up = math.degrees(math.atan((210 - EYE_HEIGHT) / run))
    near_ground = eye_y + (EYE_HEIGHT - STREET_Z) * run / (EYE_HEIGHT - 90)
    near_roof = eye_y + (EYE_HEIGHT - (STREET_Z + 150)) * run / (EYE_HEIGHT - 90)
    top_across = EYE_HEIGHT + (ACROSS_FACE_Y - eye_y) * math.tan(math.radians(up))
    return {"back": eye_back, "eye_y": eye_y, "down": down, "up": up, "ground": near_ground,
            "car_roofs": near_roof, "across_top": top_across}


def band_at(y):
    for name, a, b in STREET_BANDS:
        if a <= y < b:
            return name
    return "the building across" if y >= ACROSS_FACE_Y else "the wall below the window"


def sun_patch(items):
    sun = next(i for i in items if i.kind == "DirectionalLight")
    p, yw = math.radians(sun.pitch), math.radians(sun.yaw)
    d = (math.cos(p) * math.cos(yw), math.cos(p) * math.sin(yw), math.sin(p))
    if d[2] >= -1e-6:
        return None, d
    corners = []
    for face_y in (250.0, 270.0):
        rect = []
        for x, z in ((-160, 90), (-40, 90), (-40, 210), (-160, 210)):
            t = z / -d[2]
            rect.append((x + d[0] * t, face_y + d[1] * t))
        corners.append(ccw(rect))
    # The lit patch is where light passes both the inner and the outer face of the opening.
    patch = corners[0]
    for a, b in zip(corners[1], corners[1][1:] + corners[1][:1]):
        src, patch = patch, []
        for pp, qq in zip(src, src[1:] + src[:1]):
            sp = (b[0] - a[0]) * (pp[1] - a[1]) - (b[1] - a[1]) * (pp[0] - a[0])
            sq = (b[0] - a[0]) * (qq[1] - a[1]) - (b[1] - a[1]) * (qq[0] - a[0])
            if sp >= 0:
                patch.append(pp)
            if (sp >= 0) != (sq >= 0):
                t = sp / (sp - sq)
                patch.append((pp[0] + t * (qq[0] - pp[0]), pp[1] + t * (qq[1] - pp[1])))
    return patch, d


def chain_gap_eyes(gap_a, gap_b, target):
    """Visitor eye spots in the hallway whose line to the target runs through the chain gap."""
    eyes = []
    for k in range(11):
        g = (gap_a[0] + (gap_b[0] - gap_a[0]) * k / 10, gap_a[1] + (gap_b[1] - gap_a[1]) * k / 10)
        if target[1] <= g[1]:
            continue
        for eye_y in (-300.0, -340.0, -400.0):
            s = (eye_y - g[1]) / (g[1] - target[1])
            ex = g[0] + (g[0] - target[0]) * s
            if HALL[0] + 30 <= ex <= HALL[1] - 30:
                eyes.append((ex, eye_y, VISITOR_EYE))
    return eyes


def seen_through_chain(target, solids, gap):
    for e in chain_gap_eyes(gap[0], gap[1], target):
        if not blocked(e, target, solids):
            return e
    return None


def standable(items, door_yaw):
    """Whether the player can stand at a point in the room, with the front door at this Yaw."""
    polys = [poly for _, poly in walk_obstacles(items, PLAYER_RADIUS, door_yaw=door_yaw)]
    x0, x1, y0, y1 = STUDIO
    return lambda p: x0 < p[0] < x1 and y0 < p[1] < y1 and not any(inside(p, poly, 1e-6) for poly in polys)


def shown_through_gap(target, solids, gap, stand, ignore=()):
    """Can a player standing anywhere in the room see this point of the hallway through the chain gap?"""
    for k in range(1, 16):
        g = (gap[0][0] + (gap[1][0] - gap[0][0]) * k / 16, gap[0][1] + (gap[1][1] - gap[0][1]) * k / 16)
        away = math.dist(g, target[:2])
        way = ((g[0] - target[0]) / away, (g[1] - target[1]) / away)
        if way[1] <= 0:
            continue
        for back in (40, 50, 65, 85, 110, 150, 200, 300, 400):
            eye = (g[0] + way[0] * back, g[1] + way[1] * back, EYE_HEIGHT)
            if stand(eye) and not blocked(eye, target, solids, ignore):
                return True
    return False


def shown_by_peephole(target, solids, ignore=()):
    dx, dy, dz = (t - e for t, e in zip(target, PEEPHOLE_EYE))
    angle = math.degrees(math.atan2(math.hypot(dx, dz), -dy))
    return angle <= PEEPHOLE_REACH and not blocked(PEEPHOLE_EYE, target, solids, ("FrontDoor", *ignore))


def surface_points(item):
    """Points just inside a thing's outline, from one end to the other and from bottom to top."""
    x0, x1, y0, y1, z0, z1 = item.local_box()
    a = math.radians(item.yaw)
    out = []
    for i in range(13):
        for v in (0.1, 0.5, 0.9):
            x, y = x0 + (x1 - x0) * (0.02 + 0.08 * i), y0 + (y1 - y0) * v
            for w in (0.05, 0.5, 0.95):
                out.append((item.pos[0] + x * math.cos(a) - y * math.sin(a), item.pos[1] + x * math.sin(a) + y * math.cos(a),
                            item.pos[2] + z0 + (z1 - z0) * w))
    return out


DOORWAY_EYES = [(x, y, VISITOR_EYE) for x in (-235, -215, -200, -185, -165) for y in (-285, -310)]


def seen_from_doorway(target, solids):
    for e in DOORWAY_EYES:
        if not blocked(e, target, solids):
            return e
    return None


def studio_grid(step=10.0):
    x = STUDIO[0] + step / 2
    while x < STUDIO[1]:
        y = STUDIO[2] + step / 2
        while y < STUDIO[3]:
            yield (x, y)
            y += step
        x += step


# ---------------------------------------------------------------------------
# Drawing (SVG). The plans are drawn as Unreal 5.6 and later show the Top view:
# +X points down the page and +Y points left. Nothing is mirrored, so if your
# Top view is turned another way, turn the picture to match its axis arrows.
# ---------------------------------------------------------------------------

class Svg:
    def __init__(self, w, h, title):
        self.w, self.h = w, h
        self.parts = [f'<rect width="{w}" height="{h}" fill="#ffffff"/>',
                      f'<text x="16" y="26" font-size="17" font-weight="bold">{esc(title)}</text>']

    def add(self, s):
        self.parts.append(s)

    def text(self, x, y, s, size=11, anchor="middle", color="#222", weight="normal"):
        self.add(f'<text x="{x:.1f}" y="{y:.1f}" font-size="{size}" text-anchor="{anchor}" fill="{color}" '
                 f'font-weight="{weight}">{esc(s)}</text>')

    def save(self, path):
        body = "\n".join(self.parts)
        emit(path, f'<svg xmlns="http://www.w3.org/2000/svg" width="{self.w}" height="{self.h}" '
                   f'viewBox="0 0 {self.w} {self.h}" font-family="DejaVu Sans, Arial, sans-serif">\n'
                   f'{body}\n</svg>\n')


def esc(s):
    return str(s).replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;")


class Plan:
    """World x, y → page: +X down, +Y left."""

    def __init__(self, x0, x1, y0, y1, k, ox, oy):
        self.x0, self.x1, self.y0, self.y1, self.k, self.ox, self.oy = x0, x1, y0, y1, k, ox, oy

    def p(self, x, y):
        return (self.ox + (self.y1 - y) * self.k, self.oy + (x - self.x0) * self.k)

    def poly(self, pts, fill, stroke="#333", width=1.0, opacity=1.0, dash=None):
        d = " ".join(f"{a:.1f},{b:.1f}" for a, b in (self.p(*q) for q in pts))
        extra = f' stroke-dasharray="{dash}"' if dash else ""
        return (f'<polygon points="{d}" fill="{fill}" fill-opacity="{opacity}" stroke="{stroke}" '
                f'stroke-width="{width}"{extra}/>')

    def line(self, a, b, color="#333", width=1.0, dash=None, marker=None):
        (x1, y1), (x2, y2) = self.p(*a), self.p(*b)
        extra = (f' stroke-dasharray="{dash}"' if dash else "") + (f' marker-end="url(#{marker})"' if marker else "")
        return f'<line x1="{x1:.1f}" y1="{y1:.1f}" x2="{x2:.1f}" y2="{y2:.1f}" stroke="{color}" stroke-width="{width}"{extra}/>'

    def arc(self, center, r, a0, a1, color="#777", dash="4 3"):
        pts = [(center[0] + r * math.cos(math.radians(a0 + (a1 - a0) * i / 24)),
                center[1] + r * math.sin(math.radians(a0 + (a1 - a0) * i / 24))) for i in range(25)]
        d = " ".join(f"{a:.1f},{b:.1f}" for a, b in (self.p(*q) for q in pts))
        return f'<polyline points="{d}" fill="none" stroke="{color}" stroke-width="1" stroke-dasharray="{dash}"/>'


def axis_widget(svg, x, y):
    svg.add('<defs><marker id="arr" markerWidth="8" markerHeight="8" refX="6" refY="3" orient="auto">'
            '<path d="M0,0 L6,3 L0,6 z" fill="context-stroke"/></marker>'
            '<marker id="arrR" markerWidth="8" markerHeight="8" refX="6" refY="3" orient="auto">'
            '<path d="M0,0 L6,3 L0,6 z" fill="#d62728"/></marker>'
            '<marker id="arrG" markerWidth="8" markerHeight="8" refX="6" refY="3" orient="auto">'
            '<path d="M0,0 L6,3 L0,6 z" fill="#2ca02c"/></marker>'
            '<marker id="arrK" markerWidth="8" markerHeight="8" refX="6" refY="3" orient="auto">'
            '<path d="M0,0 L6,3 L0,6 z" fill="#333"/></marker></defs>')
    svg.add(f'<line x1="{x}" y1="{y}" x2="{x}" y2="{y + 40}" stroke="#d62728" stroke-width="2.5" marker-end="url(#arrR)"/>')
    svg.add(f'<line x1="{x}" y1="{y}" x2="{x - 40}" y2="{y}" stroke="#2ca02c" stroke-width="2.5" marker-end="url(#arrG)"/>')
    svg.text(x + 4, y + 52, "+X", 12, "start", "#d62728", "bold")
    svg.text(x - 52, y + 4, "+Y", 12, "end", "#2ca02c", "bold")


COLORS = {"Shell": "#4a4a4a", "Closet": "#4a4a4a", "Hall": "#6b6b6b"}
SMALL = {"WallClock", "WallClock_HourHand", "WallClock_MinuteHand", "Pot", "Plant", "LampHanger", "GrowLamp",
         "WateringCan", "TrimTray", "TrimScissors", "Bud", "Scale", "Baggie_Empty", "Baggie_Filled", "Phone",
         "Cash_Bill", "Cash_Fold", "CashJar", "CashJar_Fill", "DoorChain", "LightSwitch", "Outlet", "Radio",
         "Closet_Shelf", "SoilBag", "SeedPacket", "StashJar",
         "Sink", "HotPlate", "Note_Welcome", "Bulb", "StarterKit_Box", "Floorboard", "Cord_Wall", "Cord_Turn",
         "Cord_Closet", "CerealBox", "StashJar_Fill", "LampPlug", "Tap", "WaterStream", "Puddle", "TrimPile", "BaggieBox"}
KEYED = ["SoilBag", "Pot", "WallClock", "Phone", "WateringCan", "TrimTray", "Scale",
         "Baggie_Filled", "CashJar", "Radio", "LightSwitch", "DoorChain", "Outlet", "HotPlate", "Sink",
         "Note_Welcome", "Floorboard", "Bulb", "CerealBox", "BaggieBox"]
KEY_NUDGE = {"DoorChain": (0, -8), "LightSwitch": (0, 8)}   # page pixels, to keep two close markers apart


def draw_room(svg, plan, items, door_yaw=0.0, closet_yaw=None, labels=True, hall=True, faint=False, see_through=False):
    for it in items:
        if not it.solid or it.folder.startswith("Street"):
            continue
        if it.name in ("Floor", "Ceiling", "Hall_Floor", "Hall_Ceiling"):
            continue
        if not hall and it.folder.startswith("Hallway"):
            continue
        z0, z1 = it.zrange()
        wall = it.folder in ("Studio/Shell", "Studio/Closet", "Hallway/Shell") and it.kind == "Cube" \
            and it.name != "StarterKit_Box"
        if it.name in ("Wall_South_OverDoor", "Closet_Header", "Wall_North_OverWindow"):
            svg.add(plan.poly(it.footprint(), "#bbbbbb", "#888", 0.6, 0.5, "3 2"))
            continue
        if it.name == "Wall_North_UnderWindow":
            svg.add(plan.poly(it.footprint(), "#9ecae1", "#3182bd", 1))
            continue
        if it.kind == "BlockingVolume":
            continue
        yaw = None
        if it.name == "FrontDoor":
            yaw = door_yaw
        if it.name == "Closet_Door" and closet_yaw is not None:
            yaw = closet_yaw
        if wall:
            svg.add(plan.poly(it.footprint(), "#555555" if not faint else "#8a8a8a", "#333", 0.8))
        elif it.asset == "SM_FrontDoor":
            svg.add(plan.poly(it.footprint(yaw), "#c49c6b", "#6b4f2a", 1))
        elif it.name in SMALL:
            if it.name in ("Cord_Wall", "Cord_Turn", "Cord_Closet"):
                fp = it.footprint()
                (ax, ay), (bx, by_) = fp[0], fp[2]
                if abs(bx - ax) > abs(by_ - ay):
                    a, b = (ax, (ay + by_) / 2), (bx, (ay + by_) / 2)
                else:
                    a, b = ((ax + bx) / 2, ay), ((ax + bx) / 2, by_)
                svg.add(plan.line(a, b, "#7a4a12", 1.4, "4 2"))
            elif it.name not in ("Plant", "LampHanger", "WallClock_HourHand", "WallClock_MinuteHand",
                                 "CashJar_Fill", "StashJar_Fill", "LampPlug", "WaterStream", "Puddle", "TrimPile", "Bud", "TrimScissors", "Cash_Bill", "Cash_Fold", "Baggie_Empty"):
                svg.add(plan.poly(it.footprint(), "#f2c14e" if not faint else "#eee", "#8c6d1f", 0.7))
        else:
            svg.add(plan.poly(it.footprint(), "#dcdcdc" if not faint else "#f0f0f0", "#666", 1,
                              0.0 if see_through else 1.0))
            if labels:
                cx = sum(p[0] for p in it.footprint()) / 4
                cy = sum(p[1] for p in it.footprint()) / 4
                px, py = plan.p(cx, cy)
                svg.text(px, py + 4, it.name, 11)


def draw_plan(items, facts):
    k = 1.25
    plan = Plan(-330, 330, -300, 280, k, 60, 70)
    w, h = int(60 + 580 * k + 400), int(70 + 660 * k + 90)
    svg = Svg(w, h, "The studio, 4B: plan in Unreal units (cm). +X down and +Y left, as Unreal 5.6 and later draw the Top view")
    # 50 cm grid inside the room
    for x in range(-300, 301, 50):
        svg.add(plan.line((x, STUDIO[2]), (x, STUDIO[3]), "#eeeeee", 0.7))
    for y in range(-250, 251, 50):
        svg.add(plan.line((STUDIO[0], y), (STUDIO[1], y), "#eeeeee", 0.7))
    patch = facts["sun_patch"]
    if patch:
        svg.add(plan.poly(patch, "#ffe08a", "#e0b020", 0.8, 0.7, "4 2"))
        cx = sum(p[0] for p in patch) / len(patch)
        cy = sum(p[1] for p in patch) / len(patch)
        px, py = plan.p(cx, cy)
        svg.text(px, py + 4, "sun patch", 10, color="#8a6a00")
    draw_room(svg, plan, items, door_yaw=0.0, hall=False)
    door = next(i for i in items if i.name == "FrontDoor")
    closet = next(i for i in items if i.name == "Closet_Door")
    svg.add(plan.arc(door.pos[:2], 100, 0, 90))
    svg.add(plan.arc(closet.pos[:2], 90, -90, -180))
    # the window opening
    svg.add(plan.poly([(-160, 250), (-40, 250), (-40, 270), (-160, 270)], "#9ecae1", "#3182bd", 1))
    px, py = plan.p(-100, 285)
    svg.text(px - 6, py, "window", 11, "end", "#3182bd")
    px, py = plan.p(-200, -275)
    svg.add(f'<text x="{px + 4:.1f}" y="{py:.1f}" font-size="11" fill="#6b4f2a" text-anchor="middle" '
            f'transform="rotate(90 {px + 4:.1f} {py:.1f})">front door, to the hallway</text>')
    # keyed small props
    for n, name in enumerate(KEYED, 1):
        it = next((i for i in items if i.name == name), None)
        if not it:
            continue
        px, py = plan.p(*it.pos[:2])
        dx, dy = KEY_NUDGE.get(name, (0, 0))
        px, py = px + dx, py + dy
        svg.add(f'<circle cx="{px:.1f}" cy="{py:.1f}" r="7" fill="#ffffff" stroke="#8c6d1f" stroke-width="1"/>')
        svg.text(px, py + 3.5, str(n), 9, weight="bold")
    # player starts
    for it in items:
        if it.kind == "PlayerStart":
            a = math.radians(it.yaw)
            tip = (it.pos[0] + 45 * math.cos(a), it.pos[1] + 45 * math.sin(a))
            svg.add(plan.line(it.pos[:2], tip, "#1f77b4", 2.5, marker="arrK"))
            px, py = plan.p(*it.pos[:2])
            svg.add(f'<circle cx="{px:.1f}" cy="{py:.1f}" r="9" fill="#1f77b4"/>')
            svg.text(px, py + 4, "P" + it.name[-1], 10, color="#fff", weight="bold")
    # dimensions
    a, b = plan.p(-300, 250), plan.p(300, 250)
    svg.add(f'<line x1="{a[0] - 40:.1f}" y1="{a[1]:.1f}" x2="{b[0] - 40:.1f}" y2="{b[1]:.1f}" stroke="#333"/>')
    mx, my = a[0] - 46, (a[1] + b[1]) / 2
    svg.add(f'<text x="{mx:.1f}" y="{my:.1f}" font-size="11" text-anchor="middle" '
            f'transform="rotate(-90 {mx:.1f} {my:.1f})">600 inside, X -300 to 300</text>')
    a, b = plan.p(300, 250), plan.p(300, -250)
    svg.add(f'<line x1="{a[0]:.1f}" y1="{a[1] + 28:.1f}" x2="{b[0]:.1f}" y2="{b[1] + 28:.1f}" stroke="#333"/>')
    svg.text((a[0] + b[0]) / 2, a[1] + 44, "500 inside, Y 250 to -250 · ceiling 260", 11)
    # legend
    lx, ly = int(60 + 580 * k + 70), 80
    axis_widget(svg, lx + 260, ly + 10)
    svg.text(lx, ly + 90, "Key to the small things", 12, "start", weight="bold")
    for n, name in enumerate(KEYED, 1):
        it = next((i for i in items if i.name == name), None)
        if not it:
            continue
        extra = {"SoilBag": " on Closet_Shelf, StarterKit_Box and StashJar below", "Pot": ", GrowLamp hanging above"}.get(name, "")
        svg.text(lx, ly + 108 + 16 * (n - 1), f"{n}. {name}{extra}  (v{it.version})", 11, "start")
    y = ly + 108 + 16 * len(KEYED) + 14
    for color, label in (("#555555", "walls, 20 cm (closet 10 cm)"), ("#dcdcdc", "furniture gray boxes"),
                         ("#c49c6b", "doors, with their swing"), ("#9ecae1", "window opening"),
                         ("#ffe08a", "where the sun lands at Pitch -35"), ("#1f77b4", "player starts")):
        svg.add(f'<rect x="{lx}" y="{y - 10}" width="14" height="12" fill="{color}" stroke="#555" stroke-width="0.6"/>')
        svg.text(lx + 20, y, label, 11, "start")
        y += 18
    svg.text(lx, y + 10, "Grid: 50 cm. Room origin (0, 0) is the", 10, "start", "#555")
    svg.text(lx, y + 24, "middle of the floor; floor top is Z 0.", 10, "start", "#555")
    svg.save(LEVEL / "studio-plan.svg")


def draw_sightlines(items, facts):
    k = 0.62
    plan = Plan(-730, 560, -480, 280, k, 40, 60)
    w, h = int(40 + 760 * k + 300), int(60 + 1290 * k + 60)
    svg = Svg(w, h, "Sight lines at the front door. +X down, +Y left")
    for (x, y), how in facts["chain_map"].items():
        svg.add(plan.poly([(x - 5, y - 5), (x + 5, y - 5), (x + 5, y + 5), (x - 5, y + 5)], "#e6550d", "none", 0, 0.45))
    for (x, y), how in facts["open_map"].items():
        if (x, y) not in facts["chain_map"]:
            svg.add(plan.poly([(x - 5, y - 5), (x + 5, y - 5), (x + 5, y + 5), (x - 5, y + 5)], "#6baed6", "none", 0, 0.35))
    for (x, y) in facts["peep_map"]:
        svg.add(plan.poly([(x - 5, y - 5), (x + 5, y - 5), (x + 5, y + 5), (x - 5, y + 5)], "#31a354", "none", 0, 0.35))
    draw_room(svg, plan, items, door_yaw=facts["chain_yaw"], labels=False, faint=False, see_through=True)
    # player 1's first view
    p1 = next(i for i in items if i.name == "PlayerStart_P1")
    for side in (-1, 1):
        a = math.radians(p1.yaw + side * FOV_H / 2)
        reach = 1e9
        for wall_x in (STUDIO[0], STUDIO[1]):
            if abs(math.cos(a)) > 1e-9 and (wall_x - p1.pos[0]) / math.cos(a) > 0:
                reach = min(reach, (wall_x - p1.pos[0]) / math.cos(a))
        for wall_y in (STUDIO[2], STUDIO[3]):
            if abs(math.sin(a)) > 1e-9 and (wall_y - p1.pos[1]) / math.sin(a) > 0:
                reach = min(reach, (wall_y - p1.pos[1]) / math.sin(a))
        svg.add(plan.line(p1.pos[:2], (p1.pos[0] + reach * math.cos(a), p1.pos[1] + reach * math.sin(a)), "#1f77b4", 1.2, "6 4"))
    px, py = plan.p(*p1.pos[:2])
    svg.add(f'<circle cx="{px:.1f}" cy="{py:.1f}" r="6" fill="#1f77b4"/>')
    vis = next(i for i in items if i.name == "Spot_Visitor")
    px, py = plan.p(*vis.pos[:2])
    svg.add(f'<circle cx="{px:.1f}" cy="{py:.1f}" r="6" fill="#7b3294"/>')
    svg.text(px + 10, py + 4, "visitor", 10, "start", "#7b3294")
    lx, ly = int(40 + 760 * k + 30), 80
    axis_widget(svg, lx + 230, ly)
    y = ly + 90
    for color, op, label in (("#e6550d", 0.45, "a visitor sees it through the chain gap"),
                             ("#6baed6", 0.35, "seen only once the door is wide open"),
                             ("#31a354", 0.35, "the peephole shows it"),
                             ("#1f77b4", 1.0, "Player 1's first view (90° wide)"),
                             ("#7b3294", 1.0, "where the visitor stands")):
        svg.add(f'<rect x="{lx}" y="{y - 10}" width="14" height="12" fill="{color}" fill-opacity="{op}"/>')
        svg.text(lx + 20, y, label, 11, "start")
        y += 18
    y += 10
    for line in ("Things at table height (90 cm) were tested", "from every spot a visitor could stand in",
                 "the hallway, through the gap the chain", f"leaves: {facts['gap_cm']:.1f} cm at Yaw {facts['chain_yaw']:.1f}.",
                 "Uncolored floor in the room is hidden", "from the door even when it's wide open."):
        svg.text(lx, y, line, 10, "start", "#444")
        y += 14
    svg.save(LEVEL / "studio-sightlines.svg")


def draw_paths(items, facts):
    k = 1.0
    plan = Plan(-330, 330, -300, 280, k, 50, 60)
    w, h = int(50 + 580 * k + 330), int(60 + 660 * k + 60)
    svg = Svg(w, h, "A typical day's walking, shortest routes. +X down, +Y left")
    draw_room(svg, plan, items, door_yaw=0.0, closet_yaw=-180.0, labels=True, hall=False, faint=True)
    palette = ["#1f77b4", "#ff7f0e", "#2ca02c", "#9467bd", "#8c564b", "#e377c2", "#17becf", "#bcbd22", "#7f7f7f", "#d62728"]
    for n, (label, path, d) in enumerate(facts["day_paths"], 1):
        if not path:
            continue
        col = palette[(n - 1) % len(palette)]
        off = (n % 3 - 1) * 3.0
        for a, b in zip(path, path[1:]):
            svg.add(plan.line((a[0] + off, a[1] + off), (b[0] + off, b[1] + off), col, 2.2,
                              marker="arr" if b == path[-1] else None))
        mid = path[len(path) // 2] if len(path) > 2 else ((path[0][0] + path[1][0]) / 2, (path[0][1] + path[1][1]) / 2)
        px, py = plan.p(mid[0] + off, mid[1] + off)
        svg.add(f'<circle cx="{px:.1f}" cy="{py:.1f}" r="8" fill="{col}"/>')
        svg.text(px, py + 3.5, str(n), 9, color="#fff", weight="bold")
    for label, path, d in facts["hide_paths"]:
        if path:
            for a, b in zip(path, path[1:]):
                svg.add(plan.line(a, b, "#d62728", 1.6, "5 3"))
    for name, (x, y) in USE_SPOTS.items():
        px, py = plan.p(x, y)
        svg.add(f'<circle cx="{px:.1f}" cy="{py:.1f}" r="4" fill="#000"/>')
    lx, ly = int(50 + 580 * k + 20), 80
    axis_widget(svg, lx + 250, ly)
    y = ly + 90
    svg.text(lx, y, "The day, leg by leg", 12, "start", weight="bold")
    y += 18
    for n, (label, path, d) in enumerate(facts["day_paths"], 1):
        svg.text(lx, y, f"{n}. {label}: {d / 100:.1f} m", 10.5, "start", palette[(n - 1) % len(palette)])
        y += 15
    y += 6
    svg.text(lx, y, f"Whole day: {facts['day_total'] / 100:.1f} m, {facts['day_total'] / WALK_SPEED_DEFAULT:.0f} s at Unreal's default", 10.5, "start")
    y += 14
    svg.text(lx, y, f"walk speed, {facts['day_total'] / WALK_SPEED_INDOOR:.0f} s at {WALK_SPEED_INDOOR:.0f} cm/s.", 10.5, "start")
    y += 22
    svg.add(f'<line x1="{lx}" y1="{y - 4}" x2="{lx + 24}" y2="{y - 4}" stroke="#d62728" stroke-width="1.6" stroke-dasharray="5 3"/>')
    svg.text(lx + 30, y, f"Version 2's 30-second hide: {facts['hide_total'] / 100:.1f} m", 10.5, "start")
    y += 14
    svg.text(lx + 30, y, f"({facts['hide_total'] / WALK_SPEED_INDOOR:.1f} s of walking at {WALK_SPEED_INDOOR:.0f} cm/s)", 10.5, "start")
    y += 18
    svg.text(lx, y, "Black dots: where you stand to use each thing.", 10, "start", "#444")
    svg.save(LEVEL / "studio-paths.svg")


def draw_section(facts):
    # Side view through the window: +Y to the left as in the plans, Z up.
    k = 0.3
    y0, y1, z0, z1 = -300.0, 3600.0, -1080.0, 700.0
    ox, oy = 40, 60
    w, h = int(ox + (y1 - y0) * k + 40), int(oy + (z1 - z0) * k + 180)

    def p(y, z):
        return (ox + (y1 - y) * k, oy + (z1 - z) * k)

    svg = Svg(w, h, "Through the window: a side view from 4B to the building across (cm)")

    def rect(ya, yb, za, zb, fill, stroke="#555", op=1.0):
        (xa, ta), (xb, tb) = p(ya, zb), p(yb, za)
        svg.add(f'<rect x="{min(xa, xb):.1f}" y="{ta:.1f}" width="{abs(xb - xa):.1f}" height="{tb - ta:.1f}" '
                f'fill="{fill}" fill-opacity="{op}" stroke="{stroke}" stroke-width="0.6"/>')

    rect(270, 3600, 900 - 10, 900, "#ffffff", "none")
    rect(-300, 270, z0, -20, "#e7e1d6")               # the Halcyon below 4B
    rect(-250, 250, -20, 0, "#555")                    # 4B's floor
    rect(-250, 250, 260, 280, "#555")                  # 4B's ceiling
    rect(250, 270, 0, 90, "#555")
    rect(250, 270, 210, 280, "#555")
    rect(-270, -250, 0, 280, "#555")
    for name, a, b in STREET_BANDS:
        rect(a, b, STREET_Z - 30, STREET_Z, "#bdbdbd" if "lane" in name and "parking" not in name else "#d9d9d9")
    rect(ACROSS_FACE_Y, 3600, STREET_Z, ACROSS_ROOF_Z, "#cfc6b8")
    for fl in range(3):
        for wx in range(2200, 3600, 350):
            rect(wx, wx + 150, STREET_Z + 120 + fl * 330, STREET_Z + 270 + fl * 330, "#ffd166" if (fl + wx // 350) % 3 == 0 else "#8a8f99")
    # streetlights on the far sidewalk and the bus shelter
    lx, lz = p(1800, STREET_Z + 750)
    bx, bz = p(1800, STREET_Z)
    svg.add(f'<line x1="{bx:.1f}" y1="{bz:.1f}" x2="{lx:.1f}" y2="{lz:.1f}" stroke="#333" stroke-width="2"/>')
    svg.add(f'<circle cx="{lx:.1f}" cy="{lz:.1f}" r="5" fill="#ff9f1c"/>')
    rect(1850, 1990, STREET_Z, STREET_Z + 250, "#9ecae1", "#3182bd", 0.6)
    # a car in each lane
    rect(880, 1080, STREET_Z, STREET_Z + 150, "#6a51a3", "#333", 0.7)
    rect(1210, 1410, STREET_Z, STREET_Z + 150, "#6a51a3", "#333", 0.7)
    # eyes and sight lines
    for v, col in zip(facts["window"], ("#d62728", "#1f77b4", "#2ca02c")):
        e = (v["eye_y"], EYE_HEIGHT)
        ex, ez = p(*e)
        svg.add(f'<circle cx="{ex:.1f}" cy="{ez:.1f}" r="4" fill="{col}"/>')
        g = p(v["ground"], STREET_Z)
        svg.add(f'<line x1="{ex:.1f}" y1="{ez:.1f}" x2="{g[0]:.1f}" y2="{g[1]:.1f}" stroke="{col}" stroke-width="1.2"/>')
        t = p(ACROSS_FACE_Y, v["across_top"])
        svg.add(f'<line x1="{ex:.1f}" y1="{ez:.1f}" x2="{t[0]:.1f}" y2="{t[1]:.1f}" stroke="{col}" stroke-width="1.2" stroke-dasharray="5 3"/>')
    def label(y, z, txt, color="#333", size=10.5):
        x, t = p(y, z)
        svg.text(x, t, txt, size, color=color)

    label(0, 300, "4B", "#000", 12)
    label(0, -500, "the Halcyon,", "#666")
    label(0, -560, "floors 1 to 3", "#666")
    label(2800, 450, "sky (day and night show here)", "#3182bd")
    label(2800, -1060 + 1200, "the building across: three floors, roof at Z 100", "#5b4a2f")
    label(1800, STREET_Z + 790, "streetlight", "#b35900")
    label(1920, STREET_Z + 280, "bus stop", "#3182bd")
    label(980, STREET_Z + 175, "car", "#fff")
    label(1310, STREET_Z + 175, "car", "#fff")
    label(420, STREET_Z - 60, "near sidewalk", "#555", 9.5)
    label(1300, STREET_Z - 60, "street, 11.5 m", "#555", 9.5)
    label(1870, STREET_Z - 60, "far sidewalk", "#555", 9.5)
    yy = oy + (z1 - z0) * k + 24
    for v, col in zip(facts["window"], ("#d62728", "#1f77b4", "#2ca02c")):
        svg.text(40, yy, f"Eye {v['back']:.0f} cm back from the window: sees down to {band_at(v['ground'])} "
                 f"({(v['ground'] - 270) / 100:.1f} m out), {v['down']:.0f}° down and {v['up']:.0f}° up.", 11, "start", col)
        yy += 16
    svg.text(40, yy + 4, "Street 10 m down (Z -1000). Building across: three floors, roof at Z 100, 17.5 m from 4B's wall. "
             "Cars 150 cm tall in both lanes.", 10, "start", "#444")
    svg.text(40, yy + 20, "Drawn with +Y, toward the street, to the left, as in the plans. Solid lines: the lowest view over the sill. "
             "Dashed: the highest view under the window head.", 10, "start", "#444")
    svg.save(LEVEL / "studio-window-section.svg")


# ---------------------------------------------------------------------------
# The generated tables in docs/level/studio-layout.md
# ---------------------------------------------------------------------------

def fmt(v):
    return f"{v:g}"


def placement_tables(items):
    out = []
    for folder in dict.fromkeys(i.folder for i in items):
        out.append(f"**{folder}**\n")
        out.append("| Name | Make it with | Location (X, Y, Z) | Rotation (X, Y, Z) | Scale (X, Y, Z) | v | Notes |")
        out.append("| --- | --- | --- | --- | --- | --- | --- |")
        for it in (i for i in items if i.folder == folder):
            make = MAKE_IT.get(it.kind, f"`{it.asset}` from the Content Drawer" if it.kind == "Model" else it.kind)
            if it.kind == "Model":
                make = f"`{it.asset}`"
            if it.kind == "BlockingVolume":
                scale = "Brush " + ", ".join(fmt(s) for s in it.size)
            elif it.kind == "RectLight":
                scale = f"Source {fmt(it.size[0])} × {fmt(it.size[1])}"
            elif it.kind in ("PointLight", "DirectionalLight", "PostProcessVolume", "PlayerStart", "TargetPoint"):
                scale = "—"
            else:
                scale = ", ".join(fmt(s) for s in it.scale)
            loc = ", ".join(fmt(v) for v in it.pos)
            rot = f"0, {fmt(it.pitch)}, {fmt(it.yaw)}"
            out.append(f"| `{it.name}` | {make} | {loc} | {rot} | {scale} | {it.version} | {it.note} |")
        out.append("")
    return "\n".join(out)


def replace_block(text, key, body):
    pattern = re.compile(rf"(<!-- BEGIN GENERATED: {key} -->\n)(?:.*?\n)?(<!-- END GENERATED: {key} -->)", re.S)
    if not pattern.search(text):
        print(f"  ! docs/level/studio-layout.md has no '{key}' block; skipped it")
        return text
    return pattern.sub(lambda m: m.group(1) + body.strip("\n") + "\n" + m.group(2), text)


# ---------------------------------------------------------------------------

def main() -> int:
    parser = argparse.ArgumentParser(description="Check the one-room demo's floor plan, measure it, and draw it.", allow_abbrev=False)
    parser.add_argument("--check", action="store_true", help="write nothing, and fail if a picture or the doc's tables are out of date")
    parser.parse_args()     # CHECK_ONLY, at the top, has the answer
    items = read_items()
    by = Named(CSV_PATH, {i.name: i for i in items})
    problems = []

    def check(ok, msg):
        print(("  ✓ " if ok else "  ✗ ") + msg)
        if not ok:
            problems.append(msg)

    print("Layout checks")
    names = [i.name for i in items]
    check(len(names) == len(set(names)), "every name is used once")
    missing = [m for m in MODEL_BOUNDS if m.startswith("SM_") and not any(i.asset == m for i in items)
               and not m.startswith("SM_Plant_") and m != "SM_Pot_Fabric11L_Empty"]   # swapped in at another's spot
    check(not missing, f"all {len(MODEL_BOUNDS)} gray-box models from SourceArt/ have a place" + (f" (missing: {missing})" if missing else ""))

    # 1. Nothing overlaps (walls may meet; things may sit on top of each other).
    solids = [i for i in items if i.solid and i.kind != "BlockingVolume" and not i.folder.startswith("Street")
              and i.name not in ("Floor", "Ceiling", "Hall_Floor", "Hall_Ceiling")]
    clashes = []
    for n, a in enumerate(solids):
        for b in solids[n + 1:]:
            za, zb = a.zrange(), b.zrange()
            if min(za[1], zb[1]) - max(za[0], zb[0]) <= 0.01:
                continue
            area = overlap_area(ccw(a.footprint()), ccw(b.footprint()))
            if area > 1.0:
                pair = {a.name, b.name}
                if a.folder.startswith("Hallway") and b.folder.startswith("Hallway") and any(
                        n.startswith(("Casing_", "Hall_Rail", "Hall_Skirting")) for n in pair):
                    continue   # a frame goes around its door, and the rail and the board run on behind both
                expected = (pair <= {"WallClock", "WallClock_HourHand", "WallClock_MinuteHand"}
                            or pair == {"CashJar", "CashJar_Fill"} or pair == {"Pot", "Plant"}
                            or pair in ({"TrimTray", "Bud"}, {"TrimTray", "TrimPile"}, {"Pot", "Puddle"})
                            or pair in ({"StashJar", "StashJar_Fill"}, {"Outlet", "LampPlug"}, {"LampPlug", "Cord_Wall"},
                                        {"Sink", "Tap"}, {"Tap", "WaterStream"})   # the tap's box is mostly the air under its spout
                            or "Note_Welcome" in pair and "Fridge" in pair
                            or pair == {"SoilBag", "SeedPacket"}
                            or pair == {"Sink", "Counter"} or pair == {"Wall_South_OverDoor", "FrontDoor"}
                            or pair == {"Closet_Header", "Closet_Door"} or "DoorChain" in pair)
                if not expected:
                    clashes.append(f"{a.name} and {b.name} ({area:.0f} cm²)")
    check(not clashes, "nothing overlaps" + (": " + "; ".join(clashes) if clashes else ""))

    # 2. Everything in the room stays inside it.
    out_of_room = []
    for i in items:
        if i.folder.startswith("Studio/") and i.solid and i.folder not in ("Studio/Shell",) \
                and i.kind != "BlockingVolume" and i.name != "FrontDoor":
            for x, y in i.footprint():
                if not (STUDIO[0] - 0.01 <= x <= STUDIO[1] + 0.01 and STUDIO[2] - 2.6 <= y <= STUDIO[3] + 0.01):
                    out_of_room.append(i.name)
                    break
    check(not out_of_room, "everything in the studio stays inside its walls" + (f": {out_of_room}" if out_of_room else ""))

    # 3. Doors swing clear.
    door, chain, closet = by["FrontDoor"], by["DoorChain"], by["Closet_Door"]
    floor_things = [b for b in boxes(items) if b.z0 < 200 and b.z1 > 0.5 and b.name not in
                    ("FrontDoor", "Closet_Door", "DoorChain", "LightSwitch", "Outlet", "LampPlug", "Cord_Wall", "Cord_Turn", "Cord_Closet")]

    def swing_hits(item, a0, a1):
        hits = set()
        for s in range(0, 31):
            yaw = a0 + (a1 - a0) * s / 30
            poly = ccw(item.footprint(yaw))
            for b in floor_things:
                if overlap_area(poly, b.poly) > 0.5:
                    hits.add(b.name)
        return hits

    hits = swing_hits(door, 0, 90) - {"Wall_South_Left", "Wall_South_Right", "Wall_West"}
    check(not hits, "the front door swings all the way open (0 to 90) without hitting anything" + (f": {hits}" if hits else ""))
    hits = swing_hits(closet, -90, -180) - {"Closet_Wall_Front_A", "Closet_Wall_Front_B"}
    check(not hits, "the closet door swings from shut (-90) to wide open (-180) without hitting anything" + (f": {hits}" if hits else ""))

    # 4. The chain.
    chain_yaw = chain_angle(door, chain)
    leaf = ccw(door.footprint(chain_yaw))
    jamb = ccw(by["Wall_South_Right"].footprint())
    gap_cm = poly_gap(leaf, jamb)
    check(6 <= gap_cm <= 12, f"the chain stops the door at Yaw {chain_yaw:.1f}, leaving a {gap_cm:.1f} cm gap "
          "(6 to 12 is enough to pass a bag and too little to put a head through)")

    # 5. Player starts and use spots are clear, and the walkways are wide enough.
    walk = Walker(items, PLAYER_RADIUS)
    wide = Walker(items, WALKWAY_MIN / 2)
    for it in items:
        if it.kind == "PlayerStart":
            check(walk.clear(it.pos[:2]), f"{it.name} at ({fmt(it.pos[0])}, {fmt(it.pos[1])}) has room for the player")
    for name, spot in USE_SPOTS.items():
        check(walk.clear(spot), f"you can stand at the {name} ({fmt(spot[0])}, {fmt(spot[1])})")
    day_paths, narrow = [], []
    for label, a, b in DAY_ROUTE:
        path, d = walk.route(USE_SPOTS[a], USE_SPOTS[b])
        day_paths.append((label, path, d))
        _, dw = wide.route(wide.snap(USE_SPOTS[a]), wide.snap(USE_SPOTS[b]))
        if not math.isfinite(dw):
            narrow.append(f"{a} → {b}")
    check(all(math.isfinite(d) for _, _, d in day_paths), "every leg of the day can be walked")
    check(not narrow, f"every leg of the day fits a {WALKWAY_MIN:.0f} cm walkway" + (f" (too tight: {narrow})" if narrow else ""))
    hide_paths = []
    for label, a, b in HIDE_ROUTE:
        path, d = walk.route(USE_SPOTS[a], USE_SPOTS[b])
        hide_paths.append((label, path, d))
    check(all(math.isfinite(d) for _, _, d in hide_paths), "version 2's hiding route can be walked")

    # 6. Lamp heights fit under the ceiling.
    lamps = lamp_table()
    check(all(0.3 <= r[3] <= 2.3 for r in lamps), "the lamp can hang at its best height for every stage")
    hanger, lamp = by["LampHanger"], by["GrowLamp"]
    check(abs(lamp.pos[2] - (CEILING - 100 * hanger.scale[2])) < 0.6,
          f"GrowLamp hangs at the end of its cord (Z {fmt(lamp.pos[2])} for Scale Z {fmt(hanger.scale[2])})")
    start_above = lamp.pos[2] - SOIL_TOP
    check(abs(start_above - LAMP_START_CM) < 1.0,
          f"the lamp starts {start_above:.0f} cm above the soil, as the first ten minutes asks")
    lo, hi = LAMP_TRAVEL_CM
    check(lo <= LAMP_TRAVEL_NEEDED[0] and hi >= LAMP_TRAVEL_NEEDED[1],
          f"the chain's travel covers the {LAMP_TRAVEL_NEEDED[0]:.0f} to {LAMP_TRAVEL_NEEDED[1]:.0f} cm the first ten minutes needs")
    pot_rim = SOIL_TOP + 3.0   # SM_Pot_Fabric11L is 22 tall and its soil is 3 below the rim
    check(lamp_scale_for(hi) >= 0.3 and SOIL_TOP + lo > pot_rim,
          f"the lamp chain's whole travel, {lo:.0f} to {hi:.0f} cm above the soil, fits in the closet")

    # 7. Sight lines.
    see_chain = boxes(items, door_yaw=chain_yaw, closet_yaw=-180.0)
    see_open = boxes(items, door_yaw=90.0, closet_yaw=-180.0)
    lf = [door_point(door, (100, -2.5), chain_yaw), door_point(door, (100, 2.5), chain_yaw)]
    gap = (min(lf, key=lambda p: math.dist(p, (-150, -250))), (-150.0, -250.0))
    sight_rows = []
    for label, pts in SIGHT_TARGETS.items():
        c = sum(1 for t in pts if seen_through_chain(t, see_chain, gap))
        o = sum(1 for t in pts if seen_from_doorway(t, see_open))
        sight_rows.append((label, c, o, len(pts)))
    chain_map, open_map = {}, {}
    for x, y in studio_grid():
        t = (x, y, 90.0)
        if any(inside((x, y), b.poly) and b.z0 <= 90 <= b.z1 for b in see_open):
            continue
        if seen_through_chain(t, see_chain, gap):
            chain_map[(x, y)] = True
        if seen_from_doorway(t, see_open):
            open_map[(x, y)] = True
    hall_solids = boxes(items, door_yaw=0.0)
    peep_eye = PEEPHOLE_EYE
    peep_map = []
    x = HALL[0] + 5
    while x < HALL[1]:
        y = HALL[2] + 5
        while y < HALL[3]:
            ang = math.degrees(math.atan2(x - peep_eye[0], -(y - peep_eye[1])))
            if abs(ang) <= 80 and not blocked(peep_eye, (x, y, 160.0), hall_solids, ignore=("FrontDoor",)):
                peep_map.append((x, y))
            y += 10
        x += 10
    by_chain_secret = sight_rows[0][1] > 0
    check(sight_rows[3][1] == 0, "the cash jar is out of the visitor's view through the chain gap")
    check(sight_rows[4][1] == 0 and sight_rows[5][1] == 0, "the mattress and the floorboard are out of the chain gap's view")
    jar = by["CashJar"]
    jar_mid = (jar.pos[0], jar.pos[1], jar.pos[2] + 8.0)
    door_eye = (USE_SPOTS["door"][0], USE_SPOTS["door"][1], EYE_HEIGHT)
    check(not blocked(door_eye, jar_mid, boxes(items, door_yaw=0.0), ignore=("CashJar", "CashJar_Fill"))
          and math.dist(door_eye[:2], jar_mid[:2]) < 150,
          f"the player at the door sees the cash jar, {math.dist(door_eye[:2], jar_mid[:2]) / 100:.1f} m away")
    check(by_chain_secret, "an open closet shows through the chain gap, so version 2's hide has a job to do")

    # The hallway, from inside: through the chain gap in version one, and the peephole from version two.
    stand = standable(items, chain_yaw)
    near_door = [b for b in see_chain if b.bb[2] < 0]
    hall_rows, hall_seen = [], {}
    for label, name in {**HALL_SPOTS, **HALL_THINGS}.items():
        it = by[name]
        if label in HALL_SPOTS:
            pts = [(it.pos[0] + dx, it.pos[1] + dy, z) for dx, dy, z in VISITOR_BODY]
        else:
            pts = surface_points(it)
        mine = [i.name for i in items if i.folder.startswith("Hallway") and i.pos[:2] == it.pos[:2]]   # a door, its frame and its number
        hall_seen[name] = (sum(shown_through_gap(p, near_door, gap, stand, mine) for p in pts) / len(pts),
                           sum(shown_by_peephole(p, hall_solids, mine) for p in pts) / len(pts))
        hall_rows.append((label, *hall_seen[name]))
    for name, who in (("Spot_Visitor", "the visitor at your door"), ("Spot_VisitorWait", "whoever waits behind them")):
        check(min(hall_seen[name]) > 0.3, f"the chain gap and the peephole both show {who}")
    check(hall_seen["Spot_VisitorArrive"] == (0, 0), "visitors appear and disappear where neither the chain gap nor the peephole can see it")
    check(hall_seen["Door_4A"][1] > 0.3, "the peephole shows Doreen's door")
    wrong = [i.name for i in items if i.folder in ("Hallway/Trim", "Hallway/Doors") and (i.version == "1") != any(
        shown_through_gap(p, near_door, gap, stand, [o.name for o in items if o.pos[:2] == i.pos[:2]]) for p in surface_points(i))]
    # The lights aren't measured here. Hall_Tube_C is in version 2 because it adds half a lux at most where the gap can see.
    check(not wrong, "the hallway's doors and trim are in version 1 exactly when the chain gap shows them" + (f" (not so: {wrong})" if wrong else ""))

    parts = [(i, by["Door_" + i.name.split("_", 1)[1]]) for i in items if i.name.startswith(("Casing_", "Number_"))]
    astray = [part.name for part, its_door in parts if (part.pos, part.yaw) != (its_door.pos, its_door.yaw)]
    check(not astray, "every frame and number in the hallway has its own door's place and turn" + (f" (not so: {astray})" if astray else ""))

    # 8. Player 1's first view.
    p1 = by["PlayerStart_P1"]
    eye = (p1.pos[0], p1.pos[1], EYE_HEIGHT)
    spawn_rows = []
    spawn_solids = boxes(items)
    for label, t in SPAWN_TARGETS.items():
        h_ang = math.degrees(math.atan2(t[1] - eye[1], t[0] - eye[0])) - p1.yaw
        h_ang = (h_ang + 180) % 360 - 180
        v_ang = math.degrees(math.atan2(t[2] - eye[2], math.hypot(t[0] - eye[0], t[1] - eye[1])))
        # The things aimed at, and what stands on them, don't count as in the way.
        hit = blocked(eye, t, spawn_solids, ignore=("Pot", "StarterKit_Box", "StashJar", "StashJar_Fill", "Table", "Phone", "WallClock",
                                                    "WallClock_HourHand", "WallClock_MinuteHand", "Note_Welcome",
                                                    "Fridge", "Plant", "GrowLamp", "LampHanger"))
        ok = abs(h_ang) <= FOV_H / 2 - 2 and abs(v_ang) <= FOV_V / 2 - 1 and hit is None
        spawn_rows.append((label, h_ang, v_ang, math.dist(eye, t), ok, hit))
        check(ok, f"Player 1 sees the {label.lower()} on spawning ({h_ang:+.0f}° across, {v_ang:+.0f}° up/down"
              + (f", blocked by {hit}" if hit else "") + ")")

    p2 = by["PlayerStart_P2"]
    eye2 = (p2.pos[0], p2.pos[1], EYE_HEIGHT)
    for label, t in GUEST_TARGETS.items():
        h_ang = (math.degrees(math.atan2(t[1] - eye2[1], t[0] - eye2[0])) - p2.yaw + 180) % 360 - 180
        v_ang = math.degrees(math.atan2(t[2] - eye2[2], math.hypot(t[0] - eye2[0], t[1] - eye2[1])))
        hit = blocked(eye2, t, spawn_solids, ignore=("Pot", "Plant", "GrowLamp", "LampHanger"))
        ok = abs(h_ang) <= FOV_H / 2 - 2 and abs(v_ang) <= FOV_V / 2 - 1 and hit is None
        check(ok, f"Player 2 sees {label.lower()} on spawning ({h_ang:+.0f}° across"
              + (f", blocked by {hit}" if hit else "") + ")")

    # 9. Window and sun.
    win = [window_view(b) for b in (PLAYER_RADIUS, 60.0, 100.0)]
    check(win[0]["across_top"] > ACROSS_ROOF_Z + 200, "standing at the window you see sky over the building across")
    patch, sun_dir = sun_patch(items)
    check(bool(patch), "the sun reaches the floor through the window")

    facts = {"chain_yaw": chain_yaw, "gap_cm": gap_cm, "sun_patch": patch, "chain_map": chain_map,
             "open_map": open_map, "peep_map": peep_map, "day_paths": day_paths, "hide_paths": hide_paths,
             "day_total": sum(d for _, _, d in day_paths), "hide_total": sum(d for _, _, d in hide_paths),
             "window": win}

    draw_plan(items, facts)
    draw_sightlines(items, facts)
    draw_paths(items, facts)
    draw_section(facts)
    if not CHECK_ONLY:
        print("Drew docs/level/studio-plan.svg, studio-sightlines.svg, studio-paths.svg and studio-window-section.svg")

    # Generated tables for the doc.
    lamp_md = ["| Stage | Plant height | Plant top (Z) | `LampHanger` Scale Z | `GrowLamp` Z | Burns below Scale Z |",
               "| --- | --- | --- | --- | --- | --- |"]
    for stage, hgt, top, scale, z, burn in lamps:
        lamp_md.append(f"| {stage} | {hgt:g} | {top:g} | {scale:.2f} | {z:.0f} | {burn:.2f} and up |")
    lo, hi = LAMP_TRAVEL_CM
    lamp_md += ["",
                f"- **Where it starts:** {start_above:.0f} cm above the soil, the height the first ten minutes asks for. "
                f"The placement table hangs it there: `LampHanger` Scale Z **{fmt(hanger.scale[2])}** and "
                f"`GrowLamp` Z **{fmt(lamp.pos[2])}**.",
                f"- **How far the chain travels:** {lo:.0f} to {hi:.0f} cm above the soil, build week 9's lowest and "
                f"highest notch, which is Scale Z {lamp_scale_for(lo):.2f} (lowest) to {lamp_scale_for(hi):.2f} (highest). "
                f"Both ends fit in the closet, and it covers the {LAMP_TRAVEL_NEEDED[0]:.0f} to "
                f"{LAMP_TRAVEL_NEEDED[1]:.0f} cm the first ten minutes needs."]
    sight_md = ["| What | Through the chain gap | Door wide open |", "| --- | --- | --- |"]
    for label, c, o, n in sight_rows:
        def word(v):
            return "no" if v == 0 else ("yes" if v == n else f"partly ({v} of {n} points)")
        sight_md.append(f"| {label} | {word(c)} | {word(o)} |")
    spawn_md = ["| Thing | Across | Up or down | Distance |", "| --- | --- | --- | --- |"]
    for label, h_ang, v_ang, dist, ok, hit in spawn_rows:
        spawn_md.append(f"| {label} | {h_ang:+.0f}° | {v_ang:+.0f}° | {dist / 100:.1f} m |")
    hall_md = ["| What | Through the chain gap (version 1) | Through the peephole (version 2) |", "| --- | --- | --- |"]
    for label, *shares in hall_rows:
        hall_md.append(f"| {label} | " + " | ".join("no" if s == 0 else "yes" if s >= 0.8 else "partly" if s >= 0.25 else "only an edge"
                                                      for s in shares) + " |")
    path_md = ["| # | Leg | Walk | At 600 cm/s | At 350 cm/s |", "| --- | --- | --- | --- | --- |"]
    for n, (label, path, d) in enumerate(day_paths, 1):
        path_md.append(f"| {n} | {label} | {d / 100:.1f} m | {d / WALK_SPEED_DEFAULT:.1f} s | {d / WALK_SPEED_INDOOR:.1f} s |")
    total = facts["day_total"]
    path_md.append(f"| | **The whole day** | **{total / 100:.1f} m** | **{total / WALK_SPEED_DEFAULT:.0f} s** | "
                   f"**{total / WALK_SPEED_INDOOR:.0f} s** |")
    hide_md = ["| Leg | Walk | At 350 cm/s |", "| --- | --- | --- |"]
    for label, path, d in hide_paths:
        hide_md.append(f"| {label} | {d / 100:.1f} m | {d / WALK_SPEED_INDOOR:.1f} s |")
    ht = facts["hide_total"]
    hide_md.append(f"| **All four** | **{ht / 100:.1f} m** | **{ht / WALK_SPEED_INDOOR:.1f} s** |")
    win_md = ["| Standing | Looking down to | Nearest street you see | Car roofs from | Up to, on the building across |",
              "| --- | --- | --- | --- | --- |"]
    for v in win:
        win_md.append(f"| {v['back']:.0f} cm back | {v['down']:.0f}° down | {band_at(v['ground'])}, "
                      f"{(v['ground'] - 270) / 100:.1f} m out | {(v['car_roofs'] - 270) / 100:.1f} m out | "
                      f"{v['up']:.0f}° up, {(v['across_top'] - STREET_Z) / 100:.0f} m above the street |")
    patch_txt = "none"
    if patch:
        xs, ys = [p[0] for p in patch], [p[1] for p in patch]
        patch_txt = f"X {min(xs):.0f} to {max(xs):.0f}, Y {min(ys):.0f} to {max(ys):.0f}"
    facts_md = [
        f"- The chain stops the front door at **Yaw {chain_yaw:.1f}**, leaving a **{gap_cm:.1f} cm** gap at the latch side.",
        f"- The visitor's view through that gap fans out across the room toward the closet; "
        f"{len(chain_map)} of the room's {sum(1 for _ in studio_grid())} 10 cm squares are visible at table height.",
        f"- With the door wide open, {len(open_map)} squares are visible. The rest is the blind pocket behind the open door, "
        "the strip along the door's own wall and the inside of a shut closet.",
        f"- The peephole sees {len(peep_map)} of the hallway's 10 cm squares, including Doreen's door. "
        "Your door sits 14 cm deep in the wall, so the two far ends are cut off.",
        f"- At Pitch -35 the sun lands on the floor at {patch_txt}, between the mattress and the table.",
        f"- The whole day's walking is {total / 100:.1f} m: {total / WALK_SPEED_DEFAULT:.0f} s at Unreal's default "
        f"walk speed ({WALK_SPEED_DEFAULT:.0f} cm/s) and {total / WALK_SPEED_INDOOR:.0f} s at {WALK_SPEED_INDOOR:.0f} cm/s.",
    ]

    text = DOC_PATH.read_text(encoding="utf-8")
    text = replace_block(text, "placement", placement_tables(items))
    text = replace_block(text, "lamp", "\n".join(lamp_md))
    text = replace_block(text, "sight", "\n".join(sight_md))
    text = replace_block(text, "hall", "\n".join(hall_md))
    text = replace_block(text, "spawn", "\n".join(spawn_md))
    text = replace_block(text, "paths", "\n".join(path_md))
    text = replace_block(text, "hide", "\n".join(hide_md))
    text = replace_block(text, "window", "\n".join(win_md))
    text = replace_block(text, "facts", "\n".join(facts_md))
    emit(DOC_PATH, text)
    if not CHECK_ONLY:
        print("Filled the generated tables in docs/level/studio-layout.md")
    elif STALE:
        print("\n  ✗ Out of date: " + ", ".join(STALE))
        print("    Run python Tools/make-studio-plan.py and commit what it changes.")
        problems.append("stale")

    if problems:
        print(f"\n{len(problems)} check(s) failed.")
        return 1
    print("\nAll checks passed.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
