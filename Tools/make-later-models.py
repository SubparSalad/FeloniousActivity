#!/usr/bin/env python3
"""Make the gray-box props for demo versions two to five from code, for free.

Version one's models come from make-graybox-meshes.py. This script makes what
the later versions put in the room and in your hands: the window and its
curtains, the hiding spots, the smell gear, the papers under the door and the
street (version two), the cash bricks and sample bags (version three), the tent,
the lamps and everything that goes wrong with a plant (version four), and the
kitchen, the clutter and the gifts (version five). The visitors and the two
animals come from make-visitor-models.py.

They work like version one's: real sizes, the pivot where the game needs it, a
slot for every part that changes in play, and UVs in meters except on papers,
labels and screens, which get a plain 0 to 1 layout for a picture or a widget.
SourceArt/README.md says what each one is for.

Run it from the repository root (it works in fish too). With part of a name it
makes only those models:

    python Tools/make-later-models.py
    python Tools/make-later-models.py Curtain

It needs numpy (sudo pacman -S python-numpy).
"""

from __future__ import annotations

import math

import numpy as np

from meshkit import (Model, bend, both_sides, box, bud, cloth, cylinder, disk, ellipsoid, flat, leaf, leaflet, limb, merge,
                     mirrored, part_of_name, pillow, quad, ring, rod, rot_x, rot_y, rot_z, skin, smooth_like_ellipse, span, stretched,
                     surface, torus, turned, write_models)

RECIPE_VERSION = "1"
MADE = "2026-12-22"
TOOL_NAME = "Tools/make-later-models.py"

STUDIO, HANDS, STREET, PAPERS = "Environment/Studio", "Characters/Visitors", "Environment/Street", "Environment/Papers"

# A lathe or a flat shape is built lying down. These stand it up.
FRONT = rot_x(90)                                          # its height goes toward the front, and its Y goes up
SIDE = np.array([[0, 0, 1], [1, 0, 0], [0, 1, 0]], float)  # its X goes to the back, its Y goes up, its height goes across


class Shelf(list):
    """The models of one version. Calling it starts a new one."""

    def __init__(self, version):
        super().__init__()
        self.version = version

    def __call__(self, name, folder, idea, what, pivot) -> Model:
        self.append(Model(name, folder, f"Version {self.version}: {idea}", what, pivot, made=MADE))
        return self[-1]


# ---------------------------------------------------------------------------
# Shapes that several props share
# ---------------------------------------------------------------------------

def tube(r_outer, r_inner, length, segments=24, z0=0.0):
    """A pipe along Z, open at both ends."""
    return merge([cylinder(r_outer, r_outer, length, segments, z0, bottom=False, top=False),
                  cylinder(r_inner, r_inner, length, segments, z0, bottom=False, top=False, inside=True),
                  ring(r_inner, r_outer, z0 + length, segments),
                  ring(r_inner, r_outer, 0, segments).moved(rot_x(180), (0, 0, z0))])


def tray(x0, x1, y0, y1, z0, z1, wall):
    """An open box: a floor and four walls."""
    return merge([span(x0, x1, y0, y1, z0, z0 + wall),
                  span(x0, x0 + wall, y0, y1, z0 + wall, z1), span(x1 - wall, x1, y0, y1, z0 + wall, z1),
                  span(x0 + wall, x1 - wall, y0, y0 + wall, z0 + wall, z1),
                  span(x0 + wall, x1 - wall, y1 - wall, y1, z0 + wall, z1)])


def sheet(width, height, z=0.0, lift=0.0):
    """A sheet of paper lying face up, its corners curling up by lift. Its picture fills it."""
    def fn(u, v):
        x, y = (u - 0.5) * width, (0.5 - v) * height
        return (x, y, z + lift * (abs(2 * u - 1) * abs(2 * v - 1)) ** 2)
    return cloth(fn, 6 if lift else 1, 6 if lift else 1)


def bottle(radius, height, neck=0.35, cap=2.0):
    """A plastic bottle and its cap, as two parts."""
    shoulder = height - cap - radius * 0.7
    body = turned([(0, 0), (radius * 0.94, 0), (radius, 0.6), (radius, shoulder), (radius * neck, height - cap),
                   (0, height - cap)], 24, sharp=50)
    lid = turned([(0, height - cap), (radius * neck * 1.2, height - cap), (radius * neck * 1.2, height), (0, height)], 18)
    return body, lid


def wrap(radius, z0, z1, arc=200.0, segments=20, top=None):
    """A label around the front of something round, with a 0 to 1 picture. top is its radius up there, on a cone."""
    half = math.radians(arc / 2)

    def fn(u, v):
        a = -math.pi / 2 - half + 2 * half * u
        r = radius if top is None else top + (radius - top) * v
        return (r * math.cos(a), r * math.sin(a), z1 - v * (z1 - z0))
    return outward(surface(fn, segments, 1, wrap_u=False))


def outward(part, middle=(0.0, 0.0)):
    """Turns a sheet around, if it has to, so that it faces away from the Z axis through middle."""
    away = (part.pos[:, 0] - middle[0]) * part.nrm[:, 0] + (part.pos[:, 1] - middle[1]) * part.nrm[:, 1]
    if away.sum() < 0:
        part.nrm, part.idx = -part.nrm, part.idx.reshape(-1, 3)[:, ::-1].reshape(-1)
    return part


def fan_cage(radius, y_front, y_back, spokes=14):
    """A wire cage around fan blades that turn around the Y axis."""
    parts = []
    for y, rings in ((y_front, (0.3, 0.6, 0.9)), (y_back, (0.45, 0.9))):
        parts += [torus(radius * k, 0.16, 360, 28, 5).moved(None, (0, y, 0)) for k in rings]
    parts.append(torus(radius, 0.35, 360, 32, 6).moved(None, (0, (y_front + y_back) / 2, 0)))
    middle = (y_front + y_back) / 2
    for i in range(spokes):
        a = 2 * math.pi * i / spokes
        at = lambda r, y: (r * radius * math.cos(a), y, r * radius * math.sin(a))
        parts.append(rod([at(0.12, y_front), at(0.9, y_front), at(1, middle), at(0.9, y_back), at(0.35, y_back)], 0.11, 5))
    parts.append(turned([(0, 0), (radius * 0.16, 0), (radius * 0.14, 0.6), (0, 0.6)], 16).moved(FRONT, (0, y_front, 0)))
    return parts


def fan_blades(radius, count, depth, twist=32):
    """Blades around the Y axis, with their hub. The pivot is the middle of the hub."""
    parts = [cylinder(radius * 0.2, radius * 0.17, depth, 18).moved(FRONT, (0, depth / 2, 0))]
    for i in range(count):
        def fn(u, v):
            r = radius * (0.17 + 0.8 * u)
            half = radius * (0.13 + 0.3 * math.sin(math.pi * (0.15 + 0.72 * u)))
            t = math.radians(twist * (1.2 - 0.7 * u))
            w = (v - 0.5) * 2 * half
            return (r, w * math.sin(t), w * math.cos(t))
        parts.append(cloth(fn, 6, 4).moved(rot_y(360 / count * i)))
    return parts


def cash_note_edges(size, center, notes):
    """A block of bills with a line along its sides for every few notes."""
    w, d, h = size
    x, y, z = center
    layers = []
    for i in range(notes):
        inset = 0.12 if i % 2 else 0.0
        layers.append(box((w - inset, d - inset, h / notes), (x, y, z - h / 2 + h / notes * (i + 0.5))))
    return merge(layers)


# ---------------------------------------------------------------------------
# Version two: someone is watching
# ---------------------------------------------------------------------------

def version_two():
    m = shelf = Shelf(2)

    # --- The window (idea #257). The opening is 120 x 120 cm in a wall 20 cm thick.
    p = m("SM_Window_Frame", STUDIO, "the window to the street (#257)",
          "Window frame for the 120 x 120 cm opening, with its upper pane and an inside sill",
          "Bottom middle of the opening, level with the wall inside the room")
    p.add("Graybox_Paint", span(-60, -56, 6, 17, 3, 120), span(56, 60, 6, 17, 3, 120), span(-56, 56, 6, 17, 116, 120),
          span(-60, 60, 0, 17, 0, 3), span(-66, 66, -4.5, 0, 0, 3), span(-63, 63, -2, 0, -6, 0),
          span(-56, 56, 12.2, 16, 58, 62), span(-56, -52.5, 12.2, 16, 62, 116), span(52.5, 56, 12.2, 16, 62, 116),
          span(-52.5, 52.5, 12.2, 16, 112.5, 116))
    p.add("Graybox_Glass", span(-52.5, 52.5, 13.8, 14.3, 62, 112.5))
    p = m("SM_Window_Sash", STUDIO, "the window to the street (#257)",
          "The lower pane, which slides up to open the window. Raise it on Z by up to 50 cm",
          "The frame's: place both at the same spot")
    p.add("Graybox_Paint", span(-55.8, -52, 7.5, 11.8, 3.1, 62), span(52, 55.8, 7.5, 11.8, 3.1, 62),
          span(-52, 52, 7.5, 11.8, 3.1, 8), span(-52, 52, 7.5, 11.8, 58, 62))
    p.add("Graybox_Metal", span(-25, -17, 6.2, 7.5, 5, 6), span(17, 25, 6.2, 7.5, 5, 6), span(-3, 3, 6.6, 8.5, 62, 63))
    p.add("Graybox_Glass", span(-52, 52, 9.4, 9.9, 8, 58))

    p = m("SM_CurtainRod", STUDIO, "blackout curtains (Curtains_Blackout)",
          "Curtain rod, 170 cm, on two brackets. It stands 8 cm off the wall",
          "Middle of the rod's length, on the wall")
    p.add("Graybox_Metal", rod([(-85, -8, 0), (85, -8, 0)], 1.0, 12), ellipsoid(2, 2, 2, (-86.5, -8, 0)),
          ellipsoid(2, 2, 2, (86.5, -8, 0)),
          *[s for x in (-78, 78) for s in (span(x - 1.5, x + 1.5, -0.4, 0, -4, 4), rod([(x, 0, 0), (x, -7.4, 0)], 0.6, 8))])
    for state, width, waves, deep, text in (("Closed", 82, 9, 2.4, "drawn, 82 cm wide: two of them cover the window"),
                                            ("Open", 24, 7, 4.2, "pushed to the side, 24 cm wide")):
        p = m(f"SM_Curtain_{state}", STUDIO, "blackout curtains (Curtains_Blackout)",
              f"One blackout curtain, 142 cm long, {text}. Set Scale X to -1 for the other side",
              "Its top outer corner, on the middle of the rod. It hangs toward +X")

        def fn(u, v):
            wave = math.sin(2 * math.pi * waves * u) * deep * (0.75 + 0.25 * v)
            return (width * u * (1 + 0.03 * math.sin(3 * v)), wave + 0.6 * math.sin(5 * u + 3 * v) * v, 2.2 - 142 * v)
        p.add("Graybox_Fabric", cloth(fn, waves * 8, 10))
        p.add("Graybox_Metal", *[torus(1.7, 0.18, 360, 12, 5).moved(rot_z(90), (width * (i + 0.5) / waves, 0, 0.3))
                                 for i in range(waves)])

    # --- On the front door and the ceiling.
    p = m("SM_DoorViewer", STUDIO, "the peephole (#272, Peephole)",
          "Door viewer through a 5 cm door: a brass ring and glass on both sides",
          "Its middle, on the room side of the door. It goes 160 cm up, in the middle of the door")
    p.add("Graybox_Metal", turned([(0, 0), (1.35, 0), (1.2, 0.5), (0.75, 0.5), (0.7, 0.3), (0, 0.3)], 20).moved(FRONT),
          turned([(0, 0), (1.2, 0), (1.0, 0.45), (0.7, 0.45), (0.65, 0.3), (0, 0.3)], 20).moved(rot_x(-90), (0, 5, 0)))
    p.add("Graybox_Dark", disk(0.68, 16, 0.34).moved(FRONT), disk(0.63, 16, 0.34).moved(rot_x(-90), (0, 5, 0)))
    p = m("SM_Deadbolt", STUDIO, "the deadbolt (#154, Lock_Deadbolt)",
          "Deadbolt: the housing on the room side, its bolt, and the keyhole on the hallway side of a 5 cm door",
          "Middle of the housing, on the room side of the door, 6.5 cm from the door's edge")
    p.add("Graybox_Metal", turned([(0, 0), (3.4, 0), (3.4, 1.2), (2.7, 2.2), (0, 2.2)], 28).moved(FRONT),
          turned([(0, 0), (3.1, 0), (2.8, 1.4), (0, 1.4)], 28).moved(rot_x(-90), (0, 5, 0)),
          span(6.5, 6.8, 1.0, 4.0, -2.9, 2.9))
    p.add("Graybox_Dark", span(-0.15, 0.15, 6.4, 6.45, -0.5, 0.5))
    p = m("SM_Deadbolt_Turn", STUDIO, "the deadbolt (#154, Lock_Deadbolt)",
          "The deadbolt's thumb turn. Upright is unlocked: turn it a quarter to lock",
          "The housing's: place both at the same spot, then turn it around the axis out of the door")
    p.add("Graybox_Metal", cylinder(0.9, 0.9, 0.8, 16).moved(FRONT, (0, -2.2, 0)),
          flat([(-0.5, -2.1), (0.5, -2.1), (0.75, 0), (0.5, 2.1), (-0.5, 2.1), (-0.75, 0)], 1.1).moved(FRONT, (0, -3.0, 0)))
    p = m("SM_DeadboltBolt", STUDIO, "the deadbolt (#154, Lock_Deadbolt)",
          "The bolt that slides into the door frame. Slide it 2.5 cm along X to lock",
          "The housing's: place both at the same spot. It shows past the door's edge")
    p.add("Graybox_Metal", span(4.0, 6.75, 1.6, 3.4, -1.25, 1.25))
    p = m("SM_SmokeAlarm", STUDIO, "the inspection (Ms. Varga) and the smoke alarm",
          "Smoke alarm, 13 cm across, with a test button and a small light", "Top center, against the ceiling")
    p.add("Graybox_Paint", turned([(0, -3.6), (3.9, -3.6), (5.4, -2.9), (6.0, -1.5), (6.5, -1.2), (6.5, 0), (0, 0)], 32),
          turned([(0, -4.0), (1.3, -4.0), (1.4, -3.6), (0, -3.6)], 16).moved(None, (0, -2.2, 0)))
    p.add("Graybox_Dark", *[box((2.2, 0.5, 0.1), (0, 3.0, -3.62)).moved(rot_z(a)) for a in (-60, -30, 0, 30, 60)])
    p.add("Graybox_Emitter", disk(0.3, 10, 0.02).moved(rot_x(180), (2.6, -1.9, -3.6)))

    # --- Hiding spots (idea #116). Ordinary places in an ordinary room.
    p = m("SM_Floorboard", STUDIO, "the floorboard stash (#116, Stash_Floorboard)",
          "The loose floorboard, 60 x 20 cm, with a finger gap at one end",
          "Bottom of its left end, so it lifts when you turn it around Y")
    p.add("Graybox_Wood", flat([(0, -9.8), (59.4, -9.8), (59.4, -2), (58, -1.4), (58, 1.4), (59.4, 2), (59.4, 9.8), (0, 9.8)], 2.0))
    p.add("Graybox_Metal", *[cylinder(0.35, 0.35, 0.06, 10, 2.0).moved(None, (x, y, 0)) for x in (3, 56) for y in (-7, 7)])
    p = m("SM_FloorHole", STUDIO, "the floorboard stash (#116, Stash_Floorboard)",
          "The space under the floorboard: 60 x 20 cm and 14 deep, between two joists. The Floor cube needs an opening here first",
          "Middle of its top edge, level with the floor")
    p.add("Graybox_Wood", span(-31, 31, -12, -10, -14, -0.1), span(-31, 31, 10, 12, -14, -0.1),
          span(-31, -30, -10, 10, -14, -0.1), span(30, 31, -10, 10, -14, -0.1))
    p.add("Graybox_Dark", span(-31, 31, -12, 12, -15, -14))
    p = m("SM_ShoeBox", STUDIO, "the box that lines the stash (SmallBox)",
          "Shoebox-sized box, open. It holds 4 liters, what the floorboard stash holds, and fits in the hole",
          "Center of the base")
    p.add("Graybox_Cardboard", tray(-15.25, 15.25, -7.75, 7.75, 0, 9.3, 0.25))
    p.add("Graybox_Label", quad(9, 5, (0, -7.8, 5), "-y"))
    p = m("SM_ShoeBox_Lid", STUDIO, "the box that lines the stash (SmallBox)", "The shoebox's lid",
          "Center of its underside. It sits 7.6 cm above the box's base")
    p.add("Graybox_Cardboard", tray(-15.6, 15.6, -8.1, 8.1, 0, 2.0, 0.25).moved(rot_x(180), (0, 0, 2.0)))
    p = m("SM_CerealBox", STUDIO, "hiding small things (HidingSpot_Cereal)",
          "Family-size cereal box, 20 x 7 x 30 cm, its top flap a little open", "Center of the base")
    p.add("Graybox_Cardboard", span(-10, 10, -3.5, 3.5, 0, 29),
          span(-10, 10, -3.4, 3.5, 0, 0.12).moved(rot_x(-14), (0, 0, 29.05)))
    p.add("Graybox_Label", quad(19.2, 28, (0, -3.55, 14.5), "-y"))
    p = m("SM_PryBar", STUDIO, "the pry bar (PryBar)", "Pry bar, 38 cm, lying on its side: a hooked claw and a flat end",
          "Middle of its length, on the floor")
    p.add("Graybox_Metal", rod(bend((-13, 0, 0.8), (13.5, 0, 0.8), (18, 6, 0.8), (15.5, 9, 0.8), radius=2.6, steps=5), 0.8, 6),
          flat([(-19, -1.4), (-13, -0.8), (-12, -0.6), (-12, 0.6), (-13, 0.8), (-19, 1.4)], 0.5, 0.55),
          *[flat([(0, 0.15 * s if s > 0 else -1.2), (3.6, 0.45 if s > 0 else -1.1), (3.6, 1.1 if s > 0 else -0.45),
                  (0, 1.2 if s > 0 else -0.15)], 0.7).moved(rot_z(130), (15.7, 8.7, 0.45)) for s in (1, -1)])
    p = m("SM_Mattress", STUDIO, "looking under the mattress (HidingSpot_Mattress)",
          "The mattress on the floor, 140 x 200 x 25 cm, with a dip where Ash sleeps",
          "Bottom of its long edge at the wall, in the middle. It tips up when you turn it around Y")
    top = pillow((140, 200, 25), (70, 0, 12.5), (14, 5), 72, 24)
    worn = (top.pos[:, 2] > 20) * np.exp(-((top.pos[:, 0] - 74) / 34) ** 2 - ((top.pos[:, 1] - 6) / 62) ** 2)
    top.pos[:, 2] -= 2.2 * worn
    p.add("Graybox_Paint", top)
    seam = rounded(137, 197.4, 11, 6)
    seam.append(seam[0])
    p.add("Graybox_Dark", *[rod([(x + 70, y, z) for x, y in seam], 0.6, 6) for z in (4.6, 19.6)])
    p = m("SM_BedPillow", STUDIO, "looking under the mattress (HidingSpot_Mattress)", "A flat pillow, 65 x 42 cm",
          "Center of the base")
    p.add("Graybox_Label", pillow((65, 42, 11), (0, 0, 5.5), (4.5, 1.7), 40, 16))
    p = m("SM_Blanket", STUDIO, "looking under the mattress (HidingSpot_Mattress)",
          "A blanket thrown back over the foot of the bed, 150 x 95 cm", "Center of its underside. Put it on the mattress's top")

    def folds(u, v):
        x, y = (u - 0.5) * 150, (v - 0.5) * 95
        edge = max(0.0, abs(x) - 69)
        return (x - math.copysign(min(edge, 6) * 0.8, x), y + 3 * math.sin(4 * u + 1),
                2.4 + 1.1 * math.sin(9 * u + 5 * v) + 0.9 * math.sin(16 * v + 3 * u) - edge * 2.2)
    p.add("Graybox_Fabric", cloth(folds, 36, 24))

    # --- The kitchenette: 180 x 60 x 90 cm, with a leaking pipe under the sink (ideas #299 and #168).
    p = m("SM_Kitchenette", STUDIO, "under the sink (#299)",
          "The kitchenette's cabinet and worktop with its sink, 180 x 60 x 90 cm, empty behind the doors. "
          "It takes the place of the Counter and Sink cubes", "Center of the base")
    p.add("Graybox_Paint", span(-90, -88, -28, 30, 9, 86), span(88, 90, -28, 30, 9, 86), span(-1, 1, -28, 30, 11, 86),
          span(-88, 88, -28, 30, 9, 11), span(-88, 88, 29, 30, 11, 86), span(1, 88, -28, -26.5, 72, 86),
          span(-88, -1, -28, -26.5, 70.5, 72), span(-46, -44, -28, -26.5, 72, 86), span(-88, 88, -22, -21, 0, 9))
    p.add("Graybox_Wood", span(-90, 27.5, -30, 30, 86, 90), span(72.5, 90, -30, 30, 86, 90),
          span(27.5, 72.5, -30, -18, 86, 90), span(27.5, 72.5, 18, 30, 86, 90))
    p.add("Graybox_Metal", span(27.5, 28, -18, 18, 72, 90.4), span(72, 72.5, -18, 18, 72, 90.4), span(28, 72, -18, -17.5, 72, 90.4),
          span(28, 72, 17.5, 18, 72, 90.4), span(28, 72, -17.5, 17.5, 72, 72.5),
          turned([(0, 0), (2.8, 0), (2.8, 0.3), (0, 0.3)], 20).moved(None, (50, 0, 72.5)))
    p = m("SM_KitchenDoor", STUDIO, "under the sink (#299)",
          "One cabinet door, 44 x 60 cm. The kitchenette takes four: turn two of them around by setting Scale X to -1",
          "Bottom of its hinge edge at the front of the cabinet. It swings when you turn it around Z")
    p.add("Graybox_Paint", span(0.3, 44.2, -1.9, 0, 0, 60))
    p.add("Graybox_Metal", rod(bend((39, -1.9, 44), (39, -4.6, 44), (39, -4.6, 55), (39, -1.9, 55), radius=1.2, steps=3), 0.5, 8))
    p = m("SM_KitchenDrawer", STUDIO, "under the sink (#299)",
          "One drawer, 42 x 13 cm and 45 deep. The kitchenette takes two. Slide it out along Y by up to 38 cm",
          "Bottom center of its front")
    p.add("Graybox_Paint", span(-20.8, 20.8, -1.9, 0, 0, 13))
    p.add("Graybox_Wood", tray(-19.5, 19.5, 0, 45, 0.8, 10.5, 1.0))
    p.add("Graybox_Metal", rod(bend((-6, -1.9, 7), (-6, -4.6, 7), (6, -4.6, 7), (6, -1.9, 7), radius=1.2, steps=3), 0.5, 8))
    p = m("SM_SinkPipe", STUDIO, "the leaking pipe (#299)",
          "The bend under the sink, with the joint that drips. Drops fall 27 cm below the pivot",
          "Middle of the drain, against the sink's underside. The pipe ends at the back of the cabinet")
    p.add("Graybox_Plastic", rod(bend((0, 0, 0), (0, 0, -24), (0, 11, -24), (0, 11, -13), (0, 29, -13), radius=5.4, steps=6), 2.0, 14))
    p.add("Graybox_Metal", *[turned([(2.05, 0), (2.9, 0), (2.9, 2.6), (2.05, 2.6)], 8).moved(None, (0, 0, z)) for z in (-5, -17.5)],
          turned([(2.05, 0), (2.9, 0), (2.9, 2.6), (2.05, 2.6)], 8).moved(rot_x(-90), (0, 20, -13)))
    p = m("SM_Bucket", STUDIO, "the leaking pipe (#299)", "A bucket for the leak, 24 cm tall, with its handle down",
          "Center of the base")
    p.add("Graybox_Plastic", turned([(0, 0), (9.5, 0), (12.8, 23), (13.6, 23), (13.6, 24), (12.4, 24), (9.2, 0.8), (0, 0.8)], 28))
    p.add("Graybox_Metal", torus(13.4, 0.25, 180, 20, 6).moved(rot_x(-68), (0, 0, 21.5)))
    p = m("SM_Bucket_Water", STUDIO, "the leaking pipe (#299)",
          "The water in the bucket. Scale Z is how full it is, from 0 to 1", "The bucket's: place both at the same spot")
    p.add("Graybox_Water", turned([(0, 0.9), (9.2, 0.9), (11.9, 20), (0, 20)], 28))

    # --- Trash (the evidence in GrowWasteInTrash).
    p = m("SM_TrashCan", STUDIO, "trash and what's in it (#287)", "Kitchen trash can, 40 cm tall, with a bag folded over its rim",
          "Center of the base")
    p.add("Graybox_Plastic", turned([(0, 0), (11.5, 0), (14.5, 38.5), (13.9, 38.5), (11, 1), (0, 1)], 28))
    p.add("Graybox_Dark", turned([(0, 1.6), (10.6, 1.6), (13.6, 39), (14.9, 40), (15.3, 34), (15.0, 34), (14.6, 39.3),
                                  (13.8, 38.9)], 28, sharp=70))
    p = m("SM_TrashBag", STUDIO, "trash and what's in it (#287)", "A full trash bag, tied at the top, about 45 cm across",
          "Center of the base")
    rng = np.random.default_rng(287)
    sack = pillow((46, 40, 42), (0, 0, 21), (2.4, 2.6), 36, 18)
    creased = 1 + 0.035 * np.sin(sack.pos[:, 0] * 0.55 + 1) * np.cos(sack.pos[:, 1] * 0.5 + sack.pos[:, 2] * 0.35)
    sack.pos[:, :2] *= creased[:, None]
    p.add("Graybox_Dark", sack, turned([(5.5, 40), (2.0, 42.5), (1.5, 44), (2.4, 45), (1.6, 46), (4.6, 50), (0, 47.5)], 14, sharp=90))
    p = m("SM_BuildingBin", STREET, "trash and what's in it (#287)",
          "The building's bin on wheels, 58 x 72 x 100 cm, open. Anyone may look inside", "Center of the base")
    p.add("Graybox_Plastic",
          *[span(-a, a, y0, y1, 12, 14) for a, y0, y1 in ((24, -26, 26),)],
          skin([(12, 0, 0, 24.5, 27), (96, 0, 0, 28, 34)], 32, 9, bottom=True, top=False),
          turned_in(skin([(14, 0, 0, 23.5, 26), (96, 0, 0, 27, 33)], 32, 9, bottom=False, top=False)),
          span(-29, 29, -35, -33, 93, 97), span(-29, 29, 33, 35, 93, 97), span(-29, -27, -33, 33, 93, 97), span(27, 29, -33, 33, 93, 97),
          rod([(-22, 39, 95), (22, 39, 95)], 1.5, 10), span(-22, -19, 34, 39, 93.5, 96.5), span(19, 22, 34, 39, 93.5, 96.5))
    p.add("Graybox_Dark", *[cylinder(10, 10, 5, 24).moved(rot_y(90), (x, 24, 10)) for x in (-29, 24)],
          rod([(-26, 24, 10), (26, 24, 10)], 1.0, 8), span(-20, 20, -24, -20, 0, 12))
    p = m("SM_BuildingBin_Lid", STREET, "trash and what's in it (#287)", "The bin's lid",
          "Middle of its hinge at the back. It sits 39 cm behind the bin's pivot and 97 cm up. Turn it around X to open it")
    p.add("Graybox_Plastic", span(-29.5, 29.5, -75, -1, 0.1, 2.4), pillow((52, 62, 5), (0, -38, 2.6), (8, 2.5), 32, 8))

    # --- Smell gear (idea #231).
    p = m("SM_ClipFan", "Growing", "the clip fan (Fan_Clip)", "Clip fan, 18 cm across, on a clamp for the closet shelf",
          "Middle of the blades. The clamp's jaw is 20 cm lower and opens to the back")
    p.add("Graybox_Metal", *fan_cage(9, -3.5, 3.0))
    p.add("Graybox_Plastic", turned([(0, 0), (2.2, 0), (3.4, 1.5), (3.4, 6), (0, 6)], 20).moved(rot_x(-90), (0, 2.8, 0)),
          rod(bend((0, 7, -2.5), (0, 7, -14), radius=2), 1.1, 10), ellipsoid(2, 2, 2, (0, 7, -14)),
          span(-2.5, 2.5, 0, 12, -18, -16), span(-2.5, 2.5, 0, 12, -24, -22), span(-2, 2, 0, 2.5, -22, -18), span(-1.5, 1.5, 6, 8, -16, -14))
    p = m("SM_ClipFan_Blades", "Growing", "the clip fan (Fan_Clip)", "The clip fan's three blades",
          "The fan's: place both at the same spot, then spin it around the axis toward the front")
    p.add("Graybox_Dark", *fan_blades(8.2, 3, 2.6))
    p = m("SM_ExhaustFan_10cm", "Growing", "the filter kit (Exhaust_FilterKit)",
          "Inline fan for a 10 cm duct, 17 cm across and 30 long, on two straps that reach the ceiling 15 cm above",
          "Its middle. Air goes in at the front and out at the back")
    straps = lambda r, spots: [s for y in spots for s in
                               (torus(r + 0.15, 0.3, 360, 28, 5).moved(None, (0, y, 0)),
                                rod([(0, y, r), (0, y, 15)], 0.4, 6), box((4, 3, 0.4), (0, y, 14.8)))]
    p.add("Graybox_Plastic", turned([(0, -15), (5, -15), (5, -11), (7.6, -8.5), (8.5, -6), (8.5, 6), (7.6, 8.5), (5, 11),
                                     (5, 15), (0, 15)], 28).moved(FRONT), box((7, 6, 3), (0, 0, -9)))
    p.add("Graybox_Metal", *straps(8.5, (-4, 4)))
    p.add("Graybox_Emitter", disk(0.35, 10, 0.02).moved(FRONT, (2, -3, -9)))
    p = m("SM_CarbonFilter", "Growing", "the filter kit (Exhaust_FilterKit)",
          "Carbon filter for a 10 cm duct: a mesh drum 17.7 cm across and 30 long, on two straps",
          "Its middle. The end that joins the fan is at the back")
    p.add("Graybox_Metal", turned([(0, -15), (8.85, -15), (8.85, -13.6), (8.6, -13.6)], 32).moved(rot_x(-90)),
          turned([(8.6, 11.6), (8.85, 11.6), (8.85, 13), (5, 13), (5, 15), (0, 15)], 32).moved(rot_x(-90)), *straps(8.85, (-9, 7)))
    p.add("Graybox_Fabric", cylinder(8.6, 8.6, 25.4, 32, -13.6, bottom=False, top=False).moved(rot_x(-90)))
    p = m("SM_Duct_10cm", "Growing", "the filter kit (Exhaust_FilterKit)", "Ribbed foil duct, 10 cm across and 1 m long",
          "The middle of its front end. Scale Y is its length in meters")
    ribs = [(5.0 + (0.28 if i % 2 else 0.0), i * 2.0) for i in range(51)]
    p.add("Graybox_Metal", turned([(0, 0)] + ribs + [(0, 100)], 20, sharp=80).moved(rot_x(-90)))
    p = m("SM_DuctGrille", "Growing", "the filter kit (Exhaust_FilterKit)", "Slatted grille, 15 cm, where the duct leaves the room",
          "Center of the back, against the wall. The duct joins its front")
    p.add("Graybox_Paint", span(-7.5, 7.5, -1.5, 0, 6.2, 7.5), span(-7.5, 7.5, -1.5, 0, -7.5, -6.2), span(-7.5, -6.2, -1.5, 0, -6.2, 6.2),
          span(6.2, 7.5, -1.5, 0, -6.2, 6.2), *[box((12.4, 0.2, 2.2), (0, -0.8, 0)).moved(rot_x(-40), (0, 0, z)) for z in np.arange(-5, 5.1, 2)])

    # --- Papers. One mesh a size: the words come from the game.
    for name, w, h, lift, what in (
            ("SM_Paper_Letter", 21.6, 27.9, 0.5, "A letter-size sheet: notices, the sheriff's flyer, the power bill"),
            ("SM_Paper_Note", 14, 20.3, 0.4, "Notepaper: Doreen's notes under the door"),
            ("SM_Paper_Card", 12.7, 7.6, 0.0, "An index card: the rival's card and Nadia's rules"),
            ("SM_Paper_BusinessCard", 8.9, 5.1, 0.0, "A business card: Deputy Coombs's and Mitch's")):
        p = m(name, PAPERS, "notes, bills and cards (#300, #302)", f"{what}. {w:g} x {h:g} cm, one picture across the sheet",
              "Center, lying face up. Turn it 90 degrees around X to hang it on a wall")
        p.add("Graybox_Paper", sheet(w, h, 0.12, lift))
    p = m("SM_Envelope", PAPERS, "notes, bills and cards (#300, #302)",
          "Long envelope, 24 x 10.5 cm, with an address window: the power bill, and Lenny's cash", "Center of the base, lying face up")
    p.add("Graybox_Paper", span(-12.05, 12.05, -5.25, 5.25, 0, 0.45),
          flat([(-12, 5.2), (12, 5.2), (1.5, -0.6), (-1.5, -0.6)][::-1], 0.1, -0.1))
    p.add("Graybox_Label", quad(23, 9.6, (0, 0, 0.52)))
    p = m("SM_Newspaper", PAPERS, "notes, bills and cards (#300, #302)", "Folded newspaper, 29 x 19 cm: the one Doreen comes out for",
          "Center of the base")
    p.add("Graybox_Paper", *[span(-14.5 + i * 0.12, 14.5 - i * 0.07, -9.5 + i * 0.1, 9.5, i * 0.36, i * 0.36 + 0.33) for i in range(5)],
          rod([(-14, -9.0, 0.9), (14, -9.0, 0.9)], 0.88, 10))
    p.add("Graybox_Label", quad(28, 17.6, (0, 0.6, 1.8)))

    # --- What visitors carry.
    p = m("SM_Clipboard", HANDS, "the inspection (Ms. Varga)", "Clipboard with the inspection form, 23 x 32 cm, and its pen",
          "Center of the back, lying face up")
    p.add("Graybox_Wood", flat(rounded(23, 32, 1.2), 0.35))
    p.add("Graybox_Paper", quad(20.5, 26.5, (0, -1.5, 0.42)))
    p.add("Graybox_Metal", span(-6, 6, 13, 15.2, 0.35, 1.0), rod([(-5, 13.4, 1.2), (5, 13.4, 1.2)], 0.5, 8), torus(1, 0.18, 180, 10, 5).moved(rot_x(-90), (0, 15.2, 0.7)))
    p.add("Graybox_Dark", rod([(9.6, -9, 0.95), (9.6, 5, 0.95)], 0.45, 8))
    p = m("SM_Pen", HANDS, "the inspection (Ms. Varga)", "Ballpoint pen, 14 cm, lying down", "Middle of its length")
    p.add("Graybox_Dark", rod([(-7, 0, 0.45), (-6, 0, 0.45), (6.4, 0, 0.45), (7, 0, 0.45)], (0.12, 0.42, 0.45, 0.3), 10))
    p.add("Graybox_Metal", box((4, 0.25, 0.12), (4.4, 0, 0.98)))
    p = m("SM_Flashlight", HANDS, "the inspection (Ms. Varga)", "Small flashlight, 13 cm long",
          "Middle of its grip. The light leaves the front")
    p.add("Graybox_Dark", turned([(0, -6), (1.3, -6), (1.3, 3), (1.9, 4.5), (1.9, 7), (1.6, 7), (1.5, 6.6), (0, 6.6)], 20).moved(FRONT),
          box((0.8, 1.6, 0.4), (0, -1, 1.35)))
    p.add("Graybox_Emitter", disk(1.45, 20, 6.65).moved(FRONT))
    p = m("SM_Toolbox", HANDS, "Sal the repairman (#299), and Plumber", "Steel toolbox, 45 x 20 x 22 cm, its handle up",
          "Center of the base")
    p.add("Graybox_Metal", span(-22.5, 22.5, -10, 10, 0, 13.4),
          flat([(-10.3, 13.6), (10.3, 13.6), (10.3, 14.6), (4, 19), (-4, 19), (-10.3, 14.6)], 45.6).moved(SIDE, (-22.8, 0, 0)))
    p.add("Graybox_Dark", rod(bend((-9, 0, 18.5), (-9, 0, 23.5), (9, 0, 23.5), (9, 0, 18.5), radius=2), 0.8, 8),
          *[span(x - 1.6, x + 1.6, -10.9, -10, 11, 15) for x in (-13, 13)])
    p = m("SM_GroceryBag", HANDS, "Lenny's grocery bag, and groceries (#168)", "Paper grocery bag, 30 x 18 x 38 cm, with a loaf and greens showing",
          "Center of the base")
    p.add("Graybox_Cardboard", skin([(0, 0, 0, 15, 9), (20, 0, 0, 15.3, 9.2), (36, 0, 0, 14.6, 8.7), (38, 0, 0, 14.9, 9)], 40, 12, top=False),
          turned_in(skin([(30, 0, 0, 14.7, 8.7), (38, 0, 0, 14.6, 8.7)], 40, 12, bottom=False, top=False)))
    p.add("Graybox_Dark", skin([(29.9, 0, 0, 14.6, 8.6), (30, 0, 0, 14.6, 8.6)], 40, 12, bottom=False))
    p.add("Graybox_Paper", limb((-8, 1, 30), (-10.5, 2, 45), 4.2, 3.6, 14))
    p.add("Graybox_Leaf", *[limb((5 + i * 1.6, -2 + (i % 2) * 2, 30), (6 + i * 2.4, -3 + (i % 3) * 2, 44 + i % 3), 0.7, 1.5, 8, 2) for i in range(4)])
    p = m("SM_CoveredPlate", HANDS, "Doreen's plate (#165)", "A dinner plate covered in foil, 25 cm across", "Center of the base")
    p.add("Graybox_Label", turned([(0, 0), (7, 0), (7.6, 0.6), (12.5, 1.9), (12.5, 2.3), (0, 2.3)], 32))
    foil = turned([(12.3, 2.4), (11.6, 3.0), (9.5, 5.4), (5.5, 7.4), (0, 8)], 36, sharp=90)
    foil.pos[:, 2] += 0.28 * np.sin(foil.pos[:, 0] * 1.9) * np.cos(foil.pos[:, 1] * 1.7) * (foil.pos[:, 2] > 2.6)
    p.add("Graybox_Metal", foil)
    p = m("SM_BananaBread", HANDS, "Doreen's plate (#165)", "Banana bread, 21 x 11 x 8 cm, two slices already cut", "Center of the base")
    loaf = [(0, 0), (9.6, 0), (10.4, 5), (9.6, 7.2), (6.5, 8.6), (3, 8.9), (0.8, 7.4), (-0.4, 5)]
    p.add("Graybox_Wood", flat([(x - 5, z) for x, z in loaf], 14).moved(SIDE, (-10.5, 0, 0)),
          flat([(x - 5, z) for x, z in loaf], 1.8).moved(SIDE, (4.6, 0, 0)),
          flat([(x - 5, z) for x, z in loaf], 1.8).moved(rot_y(76) @ SIDE, (8.2, 0, 2.0)))
    p = m("SM_EnvelopeBook", HANDS, "Mr. Pruitt's envelope book (#271)", "The rent book: 20 x 11 cm, with an envelope for each unit and a strap",
          "Center of the base")
    p.add("Graybox_Dark", span(-10, 10, -5.5, 5.5, 0, 0.3), span(-10, 10, -5.5, 5.5, 2.7, 3.0), span(-10, 10, 5.2, 5.6, 0, 3.0),
          span(6, 7.2, -5.7, 5.7, 3.0, 3.12))
    p.add("Graybox_Paper", *[span(-9.6 + (i % 3) * 0.3, 9.3 + (i % 2) * 0.4, -5.3, 5.1, 0.34 + i * 0.29, 0.58 + i * 0.29) for i in range(8)])
    p = m("SM_HandRadio", HANDS, "Deputy Coombs's radio", "Two-way radio, 12 cm plus its antenna", "Center of the base, standing up")
    p.add("Graybox_Dark", skin([(0, 0, 0, 3, 1.7), (12, 0, 0, 2.8, 1.6)], 28, 8), limb((-1.7, 0, 12), (-1.7, 0, 24), 0.55, 0.35, 10),
          cylinder(0.75, 0.65, 1.4, 12, 12).moved(None, (1.3, 0, 0)))
    p.add("Graybox_Screen", quad(3.4, 2, (0, -1.72, 9), "-y"))
    p.add("Graybox_Plastic", *[box((3.6, 0.1, 0.25), (0, -1.72, z)) for z in (2, 3, 4, 5, 6)])
    p = m("SM_CardboardBox", HANDS, "Plumber's job for you (#301)", "A taped box, 32 x 24 x 20 cm. You keep it. You don't open it",
          "Center of the base")
    p.add("Graybox_Cardboard", span(-16, 16, -12, 12, 0, 20))
    p.add("Graybox_Label", span(-16.05, 16.05, -2.5, 2.5, 20, 20.08), span(-16.08, -16, -2.5, 2.5, 13, 20.08), span(16, 16.08, -2.5, 2.5, 13, 20.08),
          quad(10, 7, (6, -12.05, 9), "-y"))

    # --- The street, 10 meters below the window.
    p = m("SM_PatrolCar", STREET, "patrols that rise with heat (#6, #257)", "Patrol car, 490 x 186 x 158 cm with its light bar",
          "Center of the base")
    p.add("Graybox_Paint", *car_body(), quad_stripe())
    p.add("Graybox_Dark", *car_dark())
    p.add("Graybox_Metal", *[turned([(0, 0), (19, 0), (17, 1.0), (4, 2.2), (0, 2.2)], 24).moved(rot_y(90 * s), (92 * s, y, 33))
                             for s in (-1, 1) for y in (-148, 146)], span(-24, 24, -247.5, -246, 34, 46))
    p.add("Graybox_Emitter", *[span(x - 14, x + 14, -246.5, -240, 62, 72) for x in (-68, 68)])
    p.add("Graybox_BrakeLight", *[span(x - 12, x + 12, 238, 244.6, 70, 82) for x in (-72, 72)])
    p.add("Graybox_LightBar_Left", span(-58, -6, -9, 9, 147, 158))
    p.add("Graybox_LightBar_Right", span(6, 58, -9, 9, 147, 158))
    p = m("SM_Car", STREET, "the window to the street (#257)", "An ordinary car, 490 x 186 x 147 cm. Give Graybox_Coat a color for each one, so the patrol car isn't the only car in town",
          "Center of the base")
    p.add("Graybox_Coat", *car_body())
    p.add("Graybox_Dark", *car_dark())
    p.add("Graybox_Metal", *[turned([(0, 0), (19, 0), (17, 1.0), (4, 2.2), (0, 2.2)], 24).moved(rot_y(90 * s), (92 * s, y, 33))
                             for s in (-1, 1) for y in (-148, 146)], span(-24, 24, -247.5, -246, 34, 46), span(-24, 24, 243.6, 245, 44, 56))
    p.add("Graybox_Emitter", *[span(x - 14, x + 14, -246.5, -240, 62, 72) for x in (-68, 68)])
    p.add("Graybox_BrakeLight", *[span(x - 12, x + 12, 238, 244.6, 70, 82) for x in (-72, 72)])
    p = m("SM_Streetlight", STREET, "the window to the street (#257)", "Streetlight, 8 m tall, with an arm 160 cm long",
          "Center of the base. The arm reaches toward the front")
    p.add("Graybox_Metal", turned([(0, 0), (17, 0), (17, 12), (11, 20), (8, 60), (5.5, 770), (0, 770)], 18),
          rod(bend((0, 0, 740), (0, 0, 790), (0, -160, 800), radius=40, steps=6), 3.6, 10),
          skin([(796, 0, -178, 13, 32), (806, 0, -178, 11, 28), (811, 0, -178, 5, 14)], 24, 4))
    p.add("Graybox_Emitter", quad(20, 50, (0, 178, -795.8)).moved(rot_x(180)))
    p = m("SM_BusShelter", STREET, "the bus stop (#217)", "Bus shelter, 320 x 140 x 245 cm, with a bench and a route board",
          "Center of the base, open at the front")
    p.add("Graybox_Metal", *[span(x - 4, x + 4, y - 4, y + 4, 0, 232) for x in (-154, 154) for y in (-62, 62)], span(-4, 4, 58, 66, 0, 232),
          span(-164, 164, -74, 74, 232, 245), *[span(x - 3, x + 3, 22, 50, 0, 43) for x in (-95, 95)])
    p.add("Graybox_Glass", span(-150, -4, 61, 62.2, 20, 222), span(4, 150, 61, 62.2, 20, 222), span(-155, -153.8, -58, 58, 20, 222))
    p.add("Graybox_Wood", span(-115, 115, 18, 54, 43, 47))
    p.add("Graybox_Label", quad(70, 100, (75, 60.8, 135), "-y"))
    p = m("SM_BusStopSign", STREET, "the bus stop (#217)", "Bus stop sign on a pole, 260 cm tall", "Center of the base")
    p.add("Graybox_Metal", cylinder(3, 3, 260, 12), span(-20, 20, -3.6, -2.6, 205, 255))
    p.add("Graybox_Label", quad(37, 47, (0, -3.7, 230), "-y"))
    return shelf


def turned_in(part):
    """The same skin seen from inside, such as a bag's or a bin's."""
    part.nrm, part.idx = -part.nrm, part.idx.reshape(-1, 3)[:, ::-1].reshape(-1)
    return part


def rounded(width, height, corner, steps=4):
    """A rectangle's outline with round corners, for flat()."""
    w, h, out = width / 2 - corner, height / 2 - corner, []
    for cx, cy, start in ((w, -h, -90), (w, h, 0), (-w, h, 90), (-w, -h, 180)):
        for i in range(steps + 1):
            a = math.radians(start + 90 * i / steps)
            out.append((cx + corner * math.cos(a), cy + corner * math.sin(a)))
    return out


def arch(y, r, z=33.0, floor=24.0, steps=10):
    """A wheel arch in a car's side, from its front edge to its back edge."""
    a0 = math.asin((floor - z) / r)
    return [(y - r * math.cos(a), z + r * math.sin(a)) for a in np.linspace(a0, math.pi - a0, steps + 1)]


def car_body():
    side = [(-240, 24), *arch(-148, 39), *arch(146, 39), (238, 24), (244, 40), (243, 90), (236, 98), (150, 101), (-92, 101),
            (-225, 88), (-242, 78), (-246, 60)]
    # skin()'s sections run from the bottom up: the roof, then a pillar at each corner and door.
    roof = skin([(139, 0, 28, 68, 74), (144, 0, 28, 66, 70), (147, 0, 28, 56, 58)], 40, 7)
    pillars = [rod([(s * 86, y0, 99), (s * 66.5, y1, 140)], 3.2, 6) for s in (-1, 1)
               for y0, y1 in ((-86, -42), (26, 28), (142, 99))]
    mirrors = [box((14, 8, 11), (s * 99, -66, 104)) for s in (-1, 1)]
    return [flat(side, 186).moved(SIDE, (-93, 0, 0)), roof, *pillars, *mirrors]


def quad_stripe():
    """A raised band along both doors, where a department's name would go."""
    return merge([span(93, 93.6, -95, 98, 62, 82), span(-93.6, -93, -95, 98, 62, 82)])


def car_dark():
    glass = skin([(100, 0, 28, 86, 114), (139.5, 0, 28, 66, 70)], 40, 9, bottom=False, top=False)
    wheels = [cylinder(33, 33, 22, 28).moved(rot_y(90), (x, y, 33)) for x in (-92, 70) for y in (-148, 146)]
    return [glass, *wheels, span(-60, 60, -247, -245, 48, 60), span(-93, 93, -238, 238, 21, 24)]


# ---------------------------------------------------------------------------
# Version three: customers who remember
# ---------------------------------------------------------------------------

BILL_W, BILL_D = 15.6, 6.6


def version_three():
    m = shelf = Shelf(3)
    p = m("SM_Notebook", PAPERS, "the notebook of who owes what (#228), and the recipe notebook (C38)",
          "Ash's notebook, 14 x 20 cm, shut, with an elastic around it", "Center of the base")
    p.add("Graybox_Dark", span(-7.2, 7.2, -10.2, 10.2, 0, 0.18), span(-7.2, 7.2, -10.2, 10.2, 1.42, 1.6), span(-7.4, -7.0, -10.2, 10.2, 0, 1.6),
          span(5.2, 5.8, -10.3, 10.3, 1.6, 1.68))
    p.add("Graybox_Paper", span(-7.0, 7.0, -10, 10, 0.18, 1.42))
    p.add("Graybox_Label", quad(8, 5, (-1, 3.5, 1.64)))
    p = m("SM_Notebook_Open", PAPERS, "the notebook of who owes what (#228), and the recipe notebook (C38)",
          "The same notebook open flat, 28 x 20 cm. Each page has its own 0 to 1 picture", "Center of the base")
    p.add("Graybox_Dark", span(-14.4, 14.4, -10.2, 10.2, 0, 0.18))
    page = lambda side: lambda u, v: (side * 14 * (u if side > 0 else 1 - u), (0.5 - v) * 20,
                                      0.75 + 0.55 * math.sin(math.pi * min(1, (u if side > 0 else 1 - u) * 1.6 + 0.12)))
    p.add("Graybox_Paper", span(-14, 14, -10, 10, 0.18, 0.72))
    p.add("Graybox_Page_Left", cloth(page(-1), 14, 1))
    p.add("Graybox_Page_Right", cloth(page(1), 14, 1))
    p = m("SM_WallCalendar", PAPERS, "orders with requested times (#101) and paydays", "Wall calendar, 30 x 45 cm: a picture above, the month below",
          "The nail it hangs from, against the wall")
    p.add("Graybox_Paper", span(-15, 15, -0.5, -0.1, -46, -1), quad(28, 20, (0, -0.55, -34), "-y"))
    p.add("Graybox_Label", quad(28, 21, (0, -0.55, -12.5), "-y"))
    p.add("Graybox_Metal", rod([(-14, -0.4, -23.6), (14, -0.4, -23.6)], 0.35, 8), cylinder(0.25, 0.25, 1.4, 8).moved(FRONT),
          rod([(-7, -0.4, -1), (0, -0.7, 0.2), (7, -0.4, -1)], 0.08, 5))
    p = m("SM_WaterGlass", "Characters/Player", "a glass of water (#168)", "Drinking glass, 7.5 cm across and 12 tall", "Center of the base")
    p.add("Graybox_Glass", turned([(0, 0), (3.0, 0), (3.7, 12), (3.45, 12), (2.8, 1), (0, 1)], 28))
    p = m("SM_WaterGlass_Fill", "Characters/Player", "a glass of water (#168)", "The water in the glass. Scale Z is how full it is, from 0 to 1",
          "The glass's: place both at the same spot")
    p.add("Graybox_Water", turned([(0, 1.05), (2.75, 1.05), (3.3, 10), (0, 10)], 28))

    # Cash: a brick is $100 squared up with a band around it.
    p = m("SM_CashBrick", "Economy", "banding cash into bricks (CashBrick, #69)", "A neat brick: $100 squared up with a rubber band around it",
          "Center of the base")
    p.add("Graybox_Cash", cash_note_edges((BILL_W, BILL_D, 0.9), (0, 0, 0.45), 8))
    p.add("Graybox_Band", band(0.45, BILL_D + 0.1, 1.0, 0.45))
    p = m("SM_CashBrick_Rushed", "Economy", "banding cash into bricks (CashBrick, #69)", "A rushed brick: the notes stick out and it bulges on both sides of the band",
          "Center of the base")
    rng = np.random.default_rng(69)
    for i in range(8):
        def bulge(u, v, i=i):
            x, y = (u - 0.5) * BILL_W, (v - 0.5) * BILL_D
            return (x, y, 0.08 + 0.11 * i + 0.05 * i * min(1.0, (abs(x) / 5) ** 2) + 0.012 * i)
        p.add("Graybox_Cash", cloth(bulge, 10, 1).moved(rot_z(rng.uniform(-7, 7)), (rng.uniform(-0.5, 0.5), rng.uniform(-0.3, 0.3), 0)))
    p.add("Graybox_Band", band(0.45, BILL_D + 0.5, 1.15, 0.45))
    p = m("SM_CashPile", "Economy", "counting cash by hand (#69)", "Loose bills in a heap, waiting to be counted, about 24 cm across", "Center of the base")
    for i in range(16):
        tilt = rot_z(rng.uniform(0, 360)) @ rot_x(rng.uniform(-7, 7)) @ rot_y(rng.uniform(-5, 5))
        dent = rng.uniform(0.2, 0.8)
        p.add("Graybox_Cash", cloth(lambda u, v: ((u - 0.5) * BILL_W, (v - 0.5) * BILL_D, dent * (2 * u - 1) ** 2), 6, 1)
              .moved(tilt, (rng.uniform(-3, 3), rng.uniform(-3, 3), 0.9 + i * 0.16)))
    p = m("SM_RubberBand", "Economy", "banding cash into bricks (CashBrick, #69)", "One rubber band, 7 cm, lying loose", "Center of the base")
    loop = [(3.5 * math.cos(a) * (1 + 0.12 * math.sin(2 * a)), 2.3 * math.sin(a) + 0.5 * math.cos(3 * a), 0.12) for a in np.linspace(0, 2 * math.pi, 41)]
    p.add("Graybox_Band", rod(loop, 0.12, 6))
    p = m("SM_RubberBands_Bag", "Economy", "banding cash into bricks (RubberBands_100)", "A bag of 100 rubber bands, 11 x 14 cm", "Center of the base")
    p.add("Graybox_BagPlastic", pillow((11, 12, 2.6), (0, -0.8, 1.35), (6, 1.7), 32, 10), span(-5.5, 5.5, 5, 7.5, 1.2, 1.3))
    p.add("Graybox_Band", *[rod([(x * c - y * k, x * k + y * c, z + 0.25 * math.sin(3 * t + i)) for t in np.linspace(0, 2 * math.pi, 15)
                                 for x, y in [(2.0 * math.cos(t) + dx, 1.3 * math.sin(t) + dy)]], 0.12, 4)
                            for i in range(14) for c, k, dx, dy, z in [(math.cos(i * 2.4), math.sin(i * 2.4), 1.6 * math.cos(i), 1.4 * math.sin(i * 1.7) - 0.5,
                                                                       0.8 + (i % 5) * 0.27)]])
    p.add("Graybox_Label", quad(10.6, 2.2, (0, 6.25, 1.35)))
    p = m("SM_SampleBag", "Products", "free samples (SampleBag)", "A sample: half a gram in a small baggie, 4 x 5 cm", "Center of the base")
    p.add("Graybox_BagPlastic", pillow((4, 4.4, 1.1), (0, -0.4, 0.58), (6, 1.6), 24, 8), span(-2, 2, 1.6, 2.6, 0.5, 0.58))
    p.add("Graybox_Bud", *[q.moved(rot_y(90), (-0.75, -0.7, 0.55)) for q in bud(np.random.default_rng(142), 1.5, 0.75, (0, 0, 0))])
    return shelf


def band(width, around, high, z):
    """A flat rubber band around a stack that lies along X."""
    w = width / 2
    return merge([span(-w, w, -around / 2, around / 2, z + high / 2 - 0.04, z + high / 2 + 0.03), span(-w, w, -around / 2, around / 2, 0, 0.03),
                  span(-w, w, -around / 2 - 0.06, -around / 2, 0, z + high / 2 + 0.03), span(-w, w, around / 2, around / 2 + 0.06, 0, z + high / 2 + 0.03)])


# ---------------------------------------------------------------------------
# Version four: craft that shows
# ---------------------------------------------------------------------------

def led_panel(p, w, d, hooks):
    """An LED board under a flat heat sink, hung from its hooks. The lit face is its own slot."""
    p.add("Graybox_Metal", span(-w / 2, w / 2, -d / 2, d / 2, -4.6, -3.4), *[span(-w / 2 + 1, w / 2 - 1, y - 0.15, y + 0.15, -3.4, -2.2)
                                                                             for y in np.arange(-d / 2 + 2, d / 2 - 1, 2.2)],
          *[torus(1.2, 0.2, 360, 12, 6).moved(None, (x, 0, -1.2)) for x in hooks])
    p.add("Graybox_Dark", span(-7, 7, -3.5, 3.5, -2.2, 0.0))
    p.add("Graybox_Emitter", quad(w - 2, d - 2, (0, 0, 4.65)).moved(rot_x(180)))


def branch(rng, start, yaw, reach, rise, thick, nodes, buds):
    """A side branch that grows out and then up, with its leaves and buds: (stem, leaves, buds)."""
    out = np.array([math.cos(yaw), math.sin(yaw), 0])
    base = np.array(start, float)
    path = [base + out * reach * (1 - (1 - t) ** 2.2) + np.array([0, 0, rise * t ** 1.35]) for t in np.linspace(0, 1, 9)]
    stem = rod(path, list(np.linspace(thick, thick * 0.45, 9)), 6)
    at = lambda t: path[0] + (np.array(path)[min(8, int(t * 8)) if t < 1 else 8] - path[0])
    leaves, flowers = [], []
    for i, (t, fingers, length, stalk, lift) in enumerate(nodes):
        for side in (0, 180):
            turn = math.degrees(yaw) + 90 * i + side + rng.uniform(-15, 15)
            leaves += [q.moved(rot_z(turn), tuple(at(t))) for q in leaf(fingers, length * rng.uniform(0.9, 1.1), stalk, lift + rng.uniform(-5, 5))]
    for t, length, width in buds:
        flowers += bud(rng, length, width, tuple(at(t) - np.array([0, 0, length * 0.25])))
    return stem, leaves, flowers


TOPPED = {   # stage: height of the cut, branches, reach, rise, leaves on each branch and buds on each
    "Vegetative": (9, 4, 9, 14, [(0.35, 5, 8, 3, 20), (0.7, 7, 9, 3, 28), (1.0, 5, 5, 1.5, 42)], [], "about 26 cm: its top is cut, and four branches share the light"),
    "Flowering": (11, 4, 12, 24, [(0.3, 5, 10, 4, 14), (0.55, 7, 11, 4, 20), (0.8, 5, 8, 3, 28), (1.0, 3, 4, 1.5, 42)],
                  [(0.8, 3.0, 1.8), (1.0, 5.5, 2.5)], "about 38 cm: four tops the same height, each with a small bud"),
    "Ripe": (12, 4, 14, 30, [(0.3, 5, 10, 4, 10), (0.55, 7, 11, 4, 16), (0.8, 5, 8, 3, 24), (1.0, 3, 4, 1.5, 36)],
             [(0.55, 4.5, 2.6), (0.8, 5.5, 3.0), (1.0, 9.0, 4.0)], "about 47 cm: four full tops, ready to harvest"),
}


def topped_plant(shelf, stage):
    cut, count, reach, rise, nodes, buds, text = TOPPED[stage]
    rng = np.random.default_rng(1600 + cut)
    p = shelf(f"SM_Plant_Topped_{stage}", "Growing", "topping (#291)", f"{stage} plant that was topped, {text}", "Base of the stem, at soil level")
    p.droop = True
    p.add("Graybox_Stem", cylinder(0.9 if stage != "Vegetative" else 0.7, 0.7 if stage != "Vegetative" else 0.55, cut, 8, bottom=False))
    for i in range(2):
        for side in (0, 180):
            for q in leaf(5, 10 * rng.uniform(0.9, 1.1), 4, 12):
                p.add("Graybox_Leaf", q.moved(rot_z(40 + 90 * i + side), (0, 0, cut * (0.35 + 0.3 * i))))
    for i in range(count):
        stem, leaves, flowers = branch(rng, (0, 0, cut - 1.5 - (i % 2) * 2), math.radians(360 / count * i + rng.uniform(-10, 10)),
                                       reach * rng.uniform(0.92, 1.05), rise + (i % 2) * 2, 0.5, nodes, buds)
        p.add("Graybox_Stem", stem)
        p.add("Graybox_Leaf", *leaves)
        if flowers:
            p.add("Graybox_Bud", *flowers)


def shaped_leaf(length, change, fingers=5, stalk=4.0):
    """A leaf whose blades are bent by change(along, across) -> (forward, sideways, up), all as shares of the blade."""
    parts = [rod([(0, 0, 0), (stalk, 0, 0)], 0.14, 6)]
    spread = 32.0 * (fingers - 1)
    for a in np.linspace(-spread / 2, spread / 2, fingers):
        long = length * (1 - 0.5 * (abs(a) / (spread / 2)) ** 1.4)
        wide = long * 0.2

        def fn(u, v):
            t = 2 * v - 1
            half = wide / 2 * math.sin(math.pi * min(1.0, max(0.02, u) ** 0.75)) if u < 0.999 else 0.02
            forward, sideways, up = change(u, t)
            return (long * (u + forward), half * t * (1 + sideways), long * (-0.1 * u * u + up))
        parts.append(cloth(fn, 14, 4).moved(rot_z(a), (stalk, 0, 0)))
    return parts


def version_four():
    m = shelf = Shelf(4)
    # --- Lamps and the tent. Both lamps hang like version one's.
    p = m("SM_GrowLamp_SP100", "Growing", "the first lamp upgrade (Lamp_SP100, #259)", "LED board, 34 x 26 cm, twice as bright as the starter lamp",
          "Top center, where it hangs")
    led_panel(p, 34, 26, (-12, 12))
    p = m("SM_GrowLamp_SP200", "Growing", "the lamp for the tent (Lamp_SP200, #259)", "Long LED board, 66 x 26 cm, for two plants", "Top center, where it hangs")
    led_panel(p, 66, 26, (-26, 26))
    p = m("SM_GrowTent_2x4", "Growing", "the grow tent (GrowTent_2x4, #276)",
          "Grow tent, 120 x 60 x 180 cm, with a bright lining, two bars to hang a lamp from and an open front", "Center of the base")
    p.add("Graybox_Dark", span(-60, 60, 29.4, 30, 1, 180), span(-60, -59.4, -30, 29.4, 1, 180), span(59.4, 60, -30, 29.4, 1, 180), span(-59.4, 59.4, -30, 29.4, 179.4, 180),
          span(-60, 60, -30, 30, 0, 1), span(-59.4, 59.4, -30, -29.4, 1, 7),
          *[torus(5.6, 0.7, 360, 24, 6).moved(None, (x, 30.5, 160)) for x in (-38, 38)])
    p.add("Graybox_Lining", span(-59.3, 59.3, 29, 29.3, 1.1, 179.2), span(-59.3, -59, -29.2, 29, 1.1, 179.2), span(59, 59.3, -29.2, 29, 1.1, 179.2),
          span(-59, 59, -29.2, 29, 1.1, 1.3), span(-59, 59, -29.2, 29, 179, 179.2))
    p.add("Graybox_Metal", *[rod([(x, y, 1.3), (x, y, 178)], 0.8, 8) for x in (-57.8, 57.8) for y in (-28, 27.8)],
          *[rod([(-58, y, 172), (58, y, 172)], 0.7, 8) for y in (-10, 10)], rod([(-58, -28, 177), (58, -28, 177)], 0.8, 8))
    p = m("SM_GrowTent_Flap", "Growing", "the grow tent (GrowTent_2x4, #276)", "The tent's front, zipped shut", "The tent's: place both at the same spot")
    p.add("Graybox_Dark", span(-60, 60, -31, -30.4, 5, 180))
    zipper = [(-52, 8), (-52, 160), (-46, 168), (46, 168), (52, 160), (52, 8)]
    p.add("Graybox_Metal", rod([(x, -31.1, z) for x, z in zipper], 0.45, 6), box((1.2, 0.8, 4), (-52, -31.6, 12)))
    p = m("SM_GrowTent_Flap_Open", "Growing", "the grow tent (GrowTent_2x4, #276)", "The tent's front rolled up and tied at the top", "The tent's: place both at the same spot")
    roll = surface(lambda u, v: ((v - 0.5) * 112, -34 + (4.2 + 0.4 * math.sin(6 * math.pi * v)) * math.cos(2 * math.pi * u), 173 + 4.2 * math.sin(2 * math.pi * u)), 16, 12)
    if (roll.nrm[:, 1] * (roll.pos[:, 1] + 34)).sum() < 0:
        roll = turned_in(roll)
    p.add("Graybox_Dark", roll, *[disk(4.2, 16).moved(rot_y(90 * s), (56 * s, -34, 173)) for s in (-1, 1)])
    p.add("Graybox_Metal", *[torus(4.7, 0.35, 360, 18, 5).moved(rot_z(90), (x, -34, 173)) for x in (-36, 36)])

    # --- Meters and tools.
    p = m("SM_OutletTimer", "Growing", "the outlet timer (Timer_Outlet)", "Timer that plugs into the outlet, 7 x 11 cm, with a socket on its front, below the dial",
          "Center of the back, on the outlet's face: 0.8 cm off the wall")
    p.add("Graybox_Paint", span(-3.5, 3.5, -3.6, 0, -6, 5), turned([(0, 0), (2.9, 0), (2.7, 0.3), (0, 0.3)], 24).moved(FRONT, (0, -3.6, 1.2)))
    p.add("Graybox_Dark", box((0.3, 0.2, 0.9), (-0.6, -3.65, -4.2)), box((0.3, 0.2, 0.9), (0.6, -3.65, -4.2)))
    p = m("SM_OutletTimer_Dial", "Growing", "the outlet timer (Timer_Outlet)", "The timer's dial, which turns once a day", "Middle of the dial, 1.2 cm above the timer's pivot and 3.9 in front")
    p.add("Graybox_Label", turned([(0, 0), (2.3, 0), (2.3, 0.6), (0, 0.6)], 24).moved(FRONT))
    p.add("Graybox_Dark", *[box((0.12, 0.1, 0.5 if i % 6 else 0.9), (0, -0.64, 1.9)).moved(rot_y(15 * i)) for i in range(24)], box((0.5, 0.5, 2.2), (0, -0.7, 0.3)))
    p = m("SM_ClimateMeter", "Growing", "the thermometer and humidity meter (Meter_ThermoHygro)", "Small meter, 7 x 7 cm, on its stand",
          "Center of the base")
    p.add("Graybox_Paint", span(-3.6, 3.6, -0.7, 0.7, 0.2, 7.2).moved(rot_x(-10)), span(-1.6, 1.6, 0.4, 3.0, 0, 0.3))
    p.add("Graybox_Screen", quad(5.8, 5, (0, -0.75, 4), "-y").moved(rot_x(-10)))
    p = m("SM_PhKit", "Growing", "the pH test kit (Kit_pH)", "The kit's tray, 14 x 9 cm, with its two bottles and a color card. The vial is separate", "Center of the base")
    p.add("Graybox_Plastic", tray(-7, 7, -4.5, 4.5, 0, 2.2, 0.25))
    for x in (-5, -2):
        body, cap = bottle(1.3, 6.5, 0.4, 1.4)
        p.add("Graybox_Paint", body.moved(None, (x, 2, 0.3)))
        p.add("Graybox_Dark", cap.moved(None, (x, 2, 0.3)))
    p.add("Graybox_Label", quad(6.6, 5, (3, -0.6, 2.4)))
    p = m("SM_PhVial", "Growing", "the pH test kit (Kit_pH)", "Test vial, 7 cm tall. The water in it has its own slot, for the color it turns", "Center of the base")
    p.add("Graybox_Glass", turned([(0, 0), (0.95, 0), (0.95, 6), (0.8, 6), (0.8, 0.25), (0, 0.25)], 18))
    p.add("Graybox_Water", turned([(0, 0.3), (0.76, 0.3), (0.76, 4), (0, 4)], 18))
    p.add("Graybox_Paint", turned([(0, 6), (1.1, 6), (1.1, 7), (0, 7)], 18))
    p = m("SM_WaterPitcher", "Growing", "filtered water (Filter_Water, #289)", "Filter pitcher, 25 x 11 x 26 cm. Water leaves it 14 cm to the right of the pivot", "Center of the base")
    p.add("Graybox_Glass", skin([(0, 0, 0, 8.5, 5), (24, 0.5, 0, 10, 5.5), (25, 1.5, 0, 12, 5.5)], 32, 4, top=False))
    p.add("Graybox_Plastic", skin([(12, 0, 0, 7.6, 4.4), (24.4, 0.3, 0, 9.4, 5.1)], 32, 4), skin([(24.4, 0, 0, 9.6, 5.3), (26, 0, 0, 8.8, 4.6)], 32, 4),
          turned([(0, 5), (2.6, 5), (3, 12), (0, 12)], 18), rod(bend((-9, 0, 21), (-14, 0, 21), (-13, 0, 6), (-8.4, 0, 5), radius=3), 1.0, 10))
    p.add("Graybox_Water", skin([(0.3, 0, 0, 8.3, 4.8), (11.8, 0.2, 0, 9.0, 5.0)], 32, 4))
    p = m("SM_Loupe", "Growing", "checking ripeness by eye (Loupe_60x, #16)", "Folding loupe, 60x, open: 7 cm", "Middle of the lens")
    p.add("Graybox_Metal", turned([(1.05, -0.6), (1.4, -0.6), (1.4, 0.6), (1.05, 0.6)], 24).moved(FRONT), span(1.3, 1.9, -0.3, 0.3, -0.4, 0.4))
    p.add("Graybox_Metal", tube(1.05, 1.0, 1.0, 20, -0.5).moved(FRONT))
    p.add("Graybox_Glass", ellipsoid(1.0, 0.25, 1.0, (0, 0, 0), 20, 8))
    p.add("Graybox_Dark", *[flat(rounded(3.8, 2.6, 1.0), 0.15).moved(FRONT, (3.8, y, 0)) for y in (-0.35, 0.55)])
    p = m("SM_Scale_Jeweler", "Products", "the better scale (Scale_Jeweler)", "Jeweler's scale, 10 x 13 cm, with a wind cover. Set buds on it at 2.6 cm", "Center of the base")
    p.add("Graybox_Dark", skin([(0, 0, 0, 5, 6.5), (1.9, 0, 0, 5, 6.5), (2.1, 0, 0, 4.8, 6.3)], 32, 10))
    p.add("Graybox_Metal", turned([(0, 2.1), (3.2, 2.1), (3.5, 2.6), (0, 2.6)], 28).moved(None, (0, 2, 0)))
    p.add("Graybox_Glass", tube(4.1, 3.95, 3.4, 28, 2.1).moved(None, (0, 2, 0)))
    p.add("Graybox_Screen", quad(5.2, 1.9, (0, -3.6, 2.13)))
    p.add("Graybox_Plastic", *[box((1.3, 0.6, 0.2), (x, -5.4, 2.15)) for x in (-3, 0, 3)])
    p = m("SM_CalibrationWeight", "Products", "setting a scale right (Weight_Calibration)", "50 g calibration weight, 1.8 cm across and 3 tall", "Center of the base")
    p.add("Graybox_Metal", turned([(0, 0), (0.85, 0), (0.9, 0.05), (0.9, 2.0), (0.35, 2.2), (0.35, 2.45), (0.65, 2.7), (0.6, 3.0), (0, 3.05)], 20))

    # --- Drying and curing.
    p = m("SM_DryingLine", "Growing", "drying the harvest (DryingLine, #17)", "Drying line between two hooks. Scale X is its length in meters", "Its left end, where the hook screws in")
    p.add("Graybox_Paper", rod([(100 * t, 0, -5 * 4 * t * (1 - t)) for t in np.linspace(0, 1, 13)], 0.18, 6))
    p.add("Graybox_Metal", *[ellipsoid(0.8, 0.8, 0.8, (x, 0, 0)) for x in (0, 100)])
    p = m("SM_LineClip", "Growing", "drying the harvest (DryingLine, #17)", "Wooden clip, 7 cm", "Where it grips the line. It hangs below")
    p.add("Graybox_Wood", *[flat([(-0.5, -6.2), (0.5, -6.2), (0.5, 0.8), (-0.5, 0.8)], 0.5).moved(rot_z(90) @ FRONT, (0, 0, 0)).moved(rot_x(5 * s), (-0.25 if s > 0 else 0.25, 0.45 * s, 0)) for s in (1, -1)])
    p.add("Graybox_Metal", torus(0.75, 0.12, 360, 12, 5).moved(rot_z(90), (0, 0, -2.4)))
    p = m("SM_HangingBranch", "Growing", "drying the harvest (DryingLine, #17)", "A cut branch hanging upside down, 32 cm, five buds and a few leaves on it", "The cut end, where the clip holds it")
    rng = np.random.default_rng(17)
    p.add("Graybox_Stem", rod([(0, 0, 0), (0.6, 0, -10), (0.2, 0.5, -20), (0.8, 0.2, -30)], [0.5, 0.42, 0.32, 0.2], 7))
    for z, length, width, dx in ((-9, 4.5, 2.4, 2), (-13, 4.5, 2.6, -2), (-18, 5, 2.8, 1.8), (-22, 5, 2.8, -1.7), (-33, 9, 3.8, 0.6)):
        p.add("Graybox_Bud", *bud(rng, length, width, (dx, rng.uniform(-1, 1), z)))
        p.add("Graybox_Stem", rod([(0.4, 0.1, z + length + 1), (dx, 0, z + length * 0.6)], 0.15, 5))
    p.add("Graybox_Leaf", *[q.moved(rot_y(62) @ rot_x(0), (0, 0, 0)).moved(rot_z(a), (0.4, 0, z)) for a, z in ((20, -7), (200, -12), (110, -17), (300, -22))
                            for q in leaf(3, 5, 1.5, 0)])
    p = m("SM_CuringJar", "Products", "curing (Jars_Cure, #17)", "Glass jar, 1 liter: 10 cm across and 16 tall, open", "Center of the base")
    p.add("Graybox_Glass", turned([(0, 0), (4.7, 0), (5, 0.6), (5, 12.5), (4, 14.2), (4, 16), (3.75, 16), (3.75, 14), (4.7, 12.3), (4.7, 0.8), (0, 0.5)], 32))
    p.add("Graybox_Label", wrap(5.06, 4, 9, 90))
    p = m("SM_CuringJar_Lid", "Products", "curing (Jars_Cure, #17)", "The jar's lid. Lift it off to let the jar breathe", "The jar's: place both at the same spot")
    p.add("Graybox_Metal", turned([(4.3, 14.4), (4.4, 14.4), (4.4, 16.2), (4.2, 16.5), (0, 16.5), (0, 16.1), (4.1, 16.1)], 32))
    p = m("SM_CuringJar_Fill", "Products", "curing (Jars_Cure, #17)", "The buds in the jar. Scale Z is how full it is, from 0 to 1", "The jar's: place both at the same spot")
    rng = np.random.default_rng(17)
    buds = []
    for layer in range(6):                  # buds piled against the glass, each a little different
        for k in range(8):
            a, wide, tall = math.tau * (k + layer / 2) / 8 + rng.uniform(-0.15, 0.15), rng.uniform(0.95, 1.4), rng.uniform(1.3, 2.0)
            buds.append(ellipsoid(wide, wide, tall, ((4.5 - wide) * math.cos(a), (4.5 - wide) * math.sin(a), 2.0 + 1.85 * layer + rng.uniform(-0.2, 0.2)), 8, 6))
    buds += [ellipsoid(1.5, 1.4, 1.3, (1.5 * math.cos(a), 1.5 * math.sin(a), 11.7), 8, 6) for a in (0.4, 2.5, 4.6)]
    p.add("Graybox_Bud", turned([(0, 0.7), (3.2, 0.7), (3.2, 11.2), (0, 11.6)], 16, sharp=90), *buds)
    p = m("SM_CuringJar_Box", "Products", "curing (Jars_Cure, #17)", "Box of six jars, 34 x 23 x 18 cm", "Center of the base")
    p.add("Graybox_Cardboard", span(-17, 17, -11.5, 11.5, 0, 18))
    p.add("Graybox_Label", quad(26, 11, (0, -11.55, 9), "-y"))
    p = m("SM_MylarBag", "Products", "smell-proof bags (MylarBag)", "Smell-proof bag, 10 x 15 cm, filled and standing", "Center of the base")

    def pouch(u, v):
        a = 2 * math.pi * u
        deep = 2.4 * math.sqrt(max(0.0, 1 - v ** 1.5)) + 0.08
        return (5 * power2(math.cos(a), 0.35), deep * power2(math.sin(a), 0.7), 15 * v)
    p.add("Graybox_Foil", surface(pouch, 32, 12), skin([(-0.01, 0, 0, 4.9, 2.3), (0.0, 0, 0, 5, 2.45)], 24, 6))
    p.add("Graybox_Label", quad(7, 6, (0, -2.62, 6), "-y"))

    # --- Bottles and remedies.
    for name, radius, height, idea, what in (
            ("SM_PlantFood", 3.7, 17, "plant food (Food_Plant, #289)", "Plant food, half a liter"),
            ("SM_PhFixer", 3.0, 13, "the soil pH fixer (Fixer_Ph, #290)", "Soil pH fixer, a quarter liter"),
            ("SM_ClosetCleaner", 4.6, 23, "cleaning the closet (Cleaner_Closet, #15)", "Closet cleaner, 1 liter")):
        p = m(name, "Growing", idea, f"{what}: a bottle {2 * radius:g} cm across and {height} tall", "Center of the base")
        body, cap = bottle(radius, height, 0.42, 2.4)
        p.add("Graybox_Plastic", body)
        p.add("Graybox_Dark", cap)
        p.add("Graybox_Label", wrap(radius + 0.06, height * 0.16, height * 0.62))
    p = m("SM_LeafSpray", "Growing", "leaf spray (Spray_Leaf, #15)", "Spray bottle, half a liter, 24 cm tall. The mist leaves 7 cm in front of the pivot and 22 up", "Center of the base")
    body, _ = bottle(3.8, 19, 0.4, 1.0)
    p.add("Graybox_Plastic", body)
    p.add("Graybox_Dark", cylinder(1.7, 1.7, 2.2, 16, 17.8), flat([(-6, 21.2), (2.6, 20.4), (3.2, 23), (1, 24), (-5.4, 23.4)], 2.4).moved(SIDE, (-1.2, 0, 0)),
          rod([(0, -2.6, 20.8), (0, -4.2, 18.5), (0, -3.8, 16.8)], 0.45, 8), cylinder(0.7, 0.7, 1.0, 12).moved(FRONT, (0, -5.9, 22.3)))
    p.add("Graybox_Label", wrap(3.86, 3, 11))
    p = m("SM_StickyTrap", "Growing", "sticky traps (Traps_Sticky, #15)", "A yellow sticky card, 8 x 13 cm, on a stick in the soil. Flies land on both sides", "Bottom of the stick, 4 cm into the soil")
    p.add("Graybox_StickyCard", span(-4, 4, -0.08, 0.08, 9, 22))
    p.add("Graybox_Wood", rod([(0, 0.25, 0), (0, 0.25, 20)], 0.2, 6))
    p = m("SM_StickyTrap_Flies", "Growing", "sticky traps (Traps_Sticky, #15)", "The flies stuck on the card. Show it once the trap has worked", "The trap's: place both at the same spot")
    rng = np.random.default_rng(14)
    p.add("Graybox_Dark", *[fly(0.16).moved(rot_x(90 * s) @ rot_z(rng.uniform(0, 360)), (rng.uniform(-3.5, 3.5), -0.2 * s, rng.uniform(9.6, 21.4))) for s in (1, -1) for _ in range(13)])
    p = m("SM_BugsCup", "Growing", "helpful bugs (Bugs_Helpful, #15)", "Paper cup with a mesh lid, 9 cm tall, and a few helpful bugs out for a walk", "Center of the base")
    p.add("Graybox_Paper", turned([(0, 0), (2.6, 0), (3.6, 8.6), (3.8, 8.8), (0, 8.8)], 24))
    p.add("Graybox_Label", wrap(2.96, 2.5, 6.5, 120, top=3.42))
    p.add("Graybox_Dark", ring(0, 3.0, 8.85, 24), *[stretched(ellipsoid(0.32, 0.24, 0.2, (0, 0, 0), 10, 6)).moved(rot_z(a), (x, y, z))
                                                      for a, x, y, z in ((30, 1.2, 0.6, 9.0), (140, -1.6, -0.8, 9.0), (80, 0.2, -2.0, 9.0), (10, 4.8, -2.2, 0.2))])
    p = m("SM_Cloth", "Growing", "wiping the leaves (WipeLeaves, #15)", "A folded cloth, 16 x 14 cm", "Center of the base")
    p.add("Graybox_Paint", *[pillow((16 - i * 0.6, 14 - i * 0.5, 0.75), (i * 0.2, i * 0.15, 0.38 + i * 0.62), (9, 2), 36, 6) for i in range(3)])

    # --- Clones, a male, and a plant that was topped.
    p = m("SM_Clone", "Growing", "clones (#13)", "A cutting in a starter plug, 9 cm tall with three leaves", "Center of the plug's base")
    p.droop = True
    p.add("Graybox_Soil", turned([(0, 0), (1.6, 0), (2, 3.4), (0, 3.5)], 14, sharp=60))
    p.add("Graybox_Stem", cylinder(0.22, 0.15, 5, 7, 3.3))
    p.add("Graybox_Leaf", *[q.moved(rot_z(a), (0, 0, z)) for a, z, size in ((20, 5.6, 4.5), (160, 6.6, 4.5), (275, 8.0, 3.4)) for q in leaf(5 if size > 4 else 3, size, 1.4, 30)])
    p = m("SM_CloneTray", "Growing", "clones (#13)", "Tray for six plugs, 26 x 18 cm. Plugs stand 8 cm apart, 0.8 cm up", "Center of the base")
    p.add("Graybox_Dark", tray(-13, 13, -9, 9, 0, 5, 0.3), *[tube(2.4, 2.15, 1.6, 16, 0.3).moved(None, (x, y, 0)) for x in (-8, 0, 8) for y in (-4, 4)])
    p = m("SM_CloneDome", "Growing", "clones (#13)", "The clear dome that keeps clones damp, 18 cm tall, with two vents", "The tray's: place both at the same spot")
    p.add("Graybox_Glass", skin([(4.6, 0, 0, 12.8, 8.8), (15, 0, 0, 11.6, 7.6), (17.5, 0, 0, 10, 6.2), (18, 0, 0, 8, 4.8)], 36, 7, bottom=False))
    p.add("Graybox_Plastic", *[cylinder(1.4, 1.3, 0.5, 16, 18).moved(None, (x, 0, 0)) for x in (-4.5, 4.5)])
    for stage in TOPPED:
        topped_plant(m, stage)
    p = m("SM_Plant_Male", "Growing", "male plants (#292)", "A male plant in flower, about 52 cm: small round sacs hang in bunches where buds would be", "Base of the stem, at soil level")
    p.droop = True
    rng = np.random.default_rng(285)
    p.add("Graybox_Stem", cylinder(0.9, 0.3, 52, 8, bottom=False))
    for i, (z, fingers, length, stalk, lift) in enumerate([(6, 5, 9, 4, 15), (14, 5, 11, 5, 18), (23, 7, 11, 5, 22), (32, 5, 9, 4, 26), (40, 5, 7, 3, 32), (46, 3, 5, 2, 38), (50, 3, 3.5, 1.2, 44)]):
        for side in (0, 180):
            yaw = 90 * i + side + rng.uniform(-12, 12)
            p.add("Graybox_Leaf", *[q.moved(rot_z(yaw), (0, 0, z)) for q in leaf(fingers, length, stalk, lift)])
            if z > 20:
                a = math.radians(yaw + 40)
                for k in range(7):
                    r, drop = rng.uniform(0.8, 2.6), rng.uniform(0, 3.2)
                    b = a + rng.uniform(-0.5, 0.5)
                    p.add("Graybox_Bud", ellipsoid(0.42, 0.42, 0.55, (r * math.cos(b), r * math.sin(b), z - drop), 8, 6))
                p.add("Graybox_Stem", rod([(0, 0, z), (2.0 * math.cos(a), 2.0 * math.sin(a), z - 0.8), (2.2 * math.cos(a), 2.2 * math.sin(a), z - 3)], 0.09, 5))

    # --- What's wrong with the plant (DT_GrowProblems): one model for each ShapeSign, so nobody needs color to see it.
    sign = lambda name, what, pivot: m(f"SM_Sign_{name}", "Growing", "plant problems (#15, DT_GrowProblems)", what, pivot)
    stalk_end = "The stalk's end, where it joins the stem"
    p = sign("TipCurl", "A leaf 17 cm long with every tip curled up: too much plant food", stalk_end)
    p.add("Graybox_Leaf", *shaped_leaf(13, lambda s, t: (-0.24 * max(0, s - 0.68) / 0.32, 0, 0.1 * s * s + 0.95 * max(0, s - 0.68) ** 1.5 / 0.32 ** 0.5)))
    p = sign("EdgeCurl", "A leaf 17 cm long, its edges folded up like a taco: too hot", stalk_end)
    p.add("Graybox_Leaf", *shaped_leaf(13, lambda s, t: (0, -0.55 * abs(t), 0.13 * t * t * math.sin(math.pi * min(1, s ** 0.75)))))
    p = sign("NewLeafTwist", "New leaves at the top, small and twisted: the soil's pH is off", "Middle of the stem's tip")
    twist = shaped_leaf(5, lambda s, t: (-0.15 * s, -0.4, 0.14 * t * math.sin(5 * s) + 0.16 * math.sin(6 * s)), 3, 1.2)
    p.add("Graybox_Leaf", *[q.moved(rot_z(a) @ rot_y(-48 + a / 12), (0, 0, z)) for a, z in ((0, 0), (120, 0.6), (235, 1.0), (310, 1.8)) for q in twist])
    p = sign("LowerLeafDrop", "Four leaves that hung down and fell on the soil: it's hungry", "Center of the soil's top. It reaches 13 cm out")
    for a, x, y, flip in ((20, -9, 4, 0), (140, 6, 6, 0), (250, 3, -8, 180), (330, -4, -4, 0)):
        p.add("Graybox_Leaf", *[q.moved(rot_z(a) @ rot_x(flip + 6), (x, y, 0.7)) for q in shaped_leaf(6, lambda s, t: (0, 0, 0.1 * s * s - 0.08 * math.sin(math.pi * s)), 5, 2)])
    p = sign("Webbing", "Fine webs strung between two leaves and the stem, about 14 cm: spider mites", "On the stem, between two leaves")
    corners = [(0.5, 0, -6), (0.5, 0, 7), (12, 3, 5), (13, -3, -2)]
    lines = [((corners[a], corners[b])) for a, b in ((0, 1), (1, 2), (2, 3), (3, 0), (0, 2), (1, 3))]
    middle = np.mean(corners, axis=0)
    p.add("Graybox_Web", *[rod([np.array(a) * (1 - t) + np.array(b) * t + np.array([0, 0, -0.5 * math.sin(math.pi * t)]) for t in np.linspace(0, 1, 6)], 0.035, 4) for a, b in lines],
          *[rod([middle + (np.array(c) - middle) * k for c in (*corners, corners[0])], 0.025, 4) for k in (0.25, 0.45, 0.65, 0.85)])
    p.add("Graybox_Dark", *[ellipsoid(0.13, 0.1, 0.09, tuple(middle + (np.array(corners[i % 4]) - middle) * k), 6, 4) for i, k in enumerate((0.3, 0.5, 0.75, 0.2, 0.6, 0.9))])
    p = sign("Flies", "A dozen tiny flies circling, 22 cm across: fungus gnats. Turn it slowly around Z", "Middle of the swarm, 6 cm above the soil")
    rng = np.random.default_rng(15)
    p.add("Graybox_Dark", *[fly(0.32).moved(rot_z(rng.uniform(0, 360)) @ rot_y(rng.uniform(-30, 30)),
                                          (r * math.cos(a), r * math.sin(a), rng.uniform(-4, 5))) for a, r in zip(rng.uniform(0, 6.28, 12), rng.uniform(3, 11, 12))])
    p = sign("PowderPatches", "A leaf 17 cm long with raised, dusty patches on it: powdery mildew", stalk_end)
    p.add("Graybox_Leaf", *shaped_leaf(13, lambda s, t: (0, 0, 0)))
    p.add("Graybox_Paper", *[stretched(ellipsoid(1, 1, 0.22, (0, 0, 0), 12, 4), r, r * 0.55, 1).moved(rot_z(a), tuple(rot_z(a) @ np.array([4 + d, 0, 0]) + np.array([4 - 4 * math.cos(math.radians(a)), -4 * math.sin(math.radians(a)), -0.1 * d * d / 13])))
                             for a, d, r in ((0, 4, 1.4), (0, 8.4, 1.2), (32, 3.6, 1.1), (32, 6.6, 0.8), (-32, 5, 1.3), (64, 3, 0.7), (-64, 3.4, 0.7))])
    p = sign("FuzzyBud", "A bud that has gone soft and sunk in on one side under gray fuzz, 6 cm: bud rot", "Bottom of the bud")
    rng = np.random.default_rng(16)
    for q in bud(rng, 6, 3.4, (0, 0, 0)):
        dent = np.exp(-((q.pos[:, 1] + 1.6) / 0.9) ** 2 - ((q.pos[:, 2] - 3.4) / 1.5) ** 2 - (q.pos[:, 0] / 1.3) ** 2)
        q.pos[:, 1] += 0.9 * dent
        p.add("Graybox_Bud", q)
    p.add("Graybox_Fuzz", *[rod([(x * 0.8, -1.2, 3.5 + z * 0.8), (x * 1.3, -1.5 - k, 3.5 + z * 1.3)], [0.09, 0.03], 4) for x, z, k in
                            zip(rng.uniform(-1.0, 1.0, 70), rng.uniform(-1.2, 1.2, 70), rng.uniform(0, 0.35, 70))], stretched(ellipsoid(1.15, 0.4, 1.35, (0, 0, 0), 14, 8)).moved(None, (0, -1.0, 3.5)))
    p = sign("WetCollapse", "A whole plant hanging limp over wet soil, 20 cm tall: root rot. Swap it in for the plant", "Base of the stem, at soil level")
    rng = np.random.default_rng(18)
    path = [(0, 0, 0), (0.6, 0, 8), (2.2, 0, 15), (5.5, 0, 19), (9.5, 0, 18), (12, 0, 13.5)]
    p.add("Graybox_Stem", rod(path, [0.7, 0.6, 0.5, 0.42, 0.32, 0.22], 8))
    for i, (x, _, z) in enumerate(path[1:], 1):
        for side in (0, 180):
            for q in leaf(5 if i < 5 else 3, 9 - i, 3, -58 + rng.uniform(-8, 8)):
                p.add("Graybox_Leaf", q.moved(rot_z(90 + 50 * i + side), (x, 0, z)))

    # --- Rolling, and deliveries.
    p = m("SM_RollingPapers", "Products", "pre-rolls (C22)", "Pack of 50 rolling papers, 11 x 3 cm, one paper showing", "Center of the base")
    p.add("Graybox_Cardboard", span(-5.5, 5.5, -1.5, 1.5, 0, 0.12), span(-5.5, 5.5, -1.5, 1.5, 0.75, 0.87), span(-5.5, 5.5, 1.4, 1.55, 0, 0.87))
    p.add("Graybox_Paper", span(-5.4, 5.4, -1.35, 1.35, 0.13, 0.72), cloth(lambda u, v: ((u - 0.5) * 10.8, -1.3 - 1.6 * v, 0.6 + 0.5 * v * v), 1, 4))
    p.add("Graybox_Label", quad(10.4, 2.5, (0, 0, 0.92)))
    p = m("SM_PreRoll", "Products", "pre-rolls (C22)", "One pre-roll, 11 cm, twisted at the end", "Middle of its length, on its side")
    p.add("Graybox_Paper", rod([(-5.2, 0, 0.55), (2.5, 0, 0.55), (4.2, 0, 0.55), (4.7, 0, 0.55), (5.6, 0.1, 0.65)], [0.32, 0.52, 0.5, 0.14, 0.2], 14))
    p.add("Graybox_Cardboard", rod([(-5.6, 0, 0.55), (-5.2, 0, 0.55)], 0.3, 14))
    p = m("SM_DeliveryCarton", HANDS, "deliveries at the door (Emmett)", "Delivery box, 45 x 30 x 28 cm, taped shut with a shipping label", "Center of the base")
    p.add("Graybox_Cardboard", span(-22.5, 22.5, -15, 15, 0, 28))
    p.add("Graybox_Label", span(-22.55, 22.55, -2.5, 2.5, 28, 28.08), span(-22.58, -22.5, -2.5, 2.5, 20, 28.08), span(22.5, 22.58, -2.5, 2.5, 20, 28.08), quad(15, 10, (-8, 7.8, 28.05)))
    p = m("SM_DeliveryCarton_Open", HANDS, "deliveries at the door (Emmett)", "The same box opened, its flaps out", "Center of the base")
    p.add("Graybox_Cardboard", tray(-22.5, 22.5, -15, 15, 0, 28, 0.4),
          *[span(-22.5, 22.5, 0, 14.6, -0.4, 0).moved(rot_x(-35), (0, 15, 28)), span(-22.5, 22.5, -14.6, 0, -0.4, 0).moved(rot_x(35), (0, -15, 28)),
            span(0, 14.6, -15, 15, -0.4, 0).moved(rot_y(35), (22.5, 0, 28)), span(-14.6, 0, -15, 15, -0.4, 0).moved(rot_y(-35), (-22.5, 0, 28))])
    return shelf


def power2(v, p):
    return math.copysign(abs(v) ** p, v)


def fly(size):
    """A tiny fly facing +X: a body and two wings."""
    body = stretched(ellipsoid(1, 0.45, 0.45, (0, 0, 0), 8, 6), size, size, size)
    wing = cloth(lambda u, v: (-size * (0.2 + 1.3 * u), size * (0.2 + (v - 0.5) * 0.7 * math.sin(math.pi * (0.1 + 0.8 * u)) + 0.6 * u), size * 0.45), 3, 1)
    return merge([body, wing, mirrored(wing).moved(rot_z(180))])


# ---------------------------------------------------------------------------
# Version five: life in the studio
# ---------------------------------------------------------------------------

def version_five():
    m = shelf = Shelf(5)
    # --- The kitchen (idea #168).
    p = m("SM_Fridge", STUDIO, "the fridge (#168)", "Fridge without its doors, 60 x 65 x 170 cm with them. It takes the place of the Fridge cube",
          "Center of the base. The doors hang at the front, 27.5 cm in front of it")
    p.add("Graybox_Paint", span(-30, -27, -27.5, 32.5, 6, 170), span(27, 30, -27.5, 32.5, 6, 170), span(-27, 27, 29, 32.5, 6, 170), span(-27, 27, -27.5, 29, 6, 10),
          span(-27, 27, -27.5, 29, 118, 122), span(-27, 27, -27.5, 29, 166, 170))
    p.add("Graybox_Dark", span(-28, 28, -22, 30, 0, 6))
    p.add("Graybox_Glass", *[span(-26.8, 26.8, -22, 28.8, z, z + 0.8) for z in (40, 64, 90)])
    p.add("Graybox_Label", span(-26, 26, -20, 28, 11, 28), span(-26, 26, -20.4, -20, 26, 30))
    p.add("Graybox_Emitter", box((10, 3, 1.2), (0, 0, 117.3)))
    for name, z, high, what in (("SM_Fridge_Door", 7, 112, "The fridge's big door, 112 cm tall, with two shelves inside. It sits 7 cm up"),
                                ("SM_Fridge_FreezerDoor", 120, 50, "The freezer's door, 50 cm tall. It sits 120 cm up")):
        p = m(name, STUDIO, "the fridge (#168)", what, "Bottom of its hinge edge. It swings when you turn it around Z")
        p.add("Graybox_Paint", span(0, 59.6, -5, 0, 0, high), *([tray(5, 55, 0, 9, z1, z1 + 9, 0.6) for z1 in (12, 58)] if high > 60 else []))
        p.add("Graybox_Metal", rod(bend((54, -5, high * 0.25 if high < 60 else 66), (54, -8.5, high * 0.25 if high < 60 else 66), (54, -8.5, high * 0.75 if high < 60 else 96),
                                        (54, -5, high * 0.75 if high < 60 else 96), radius=2), 0.9, 8))
    p = m("SM_HotPlate", STUDIO, "the hot plate (HotPlate, #168)", "Hot plate with one burner, 32 x 28 x 8 cm. THE HOT PLATE IS FINE. Pans sit 8.4 cm up", "Center of the base")
    p.add("Graybox_Paint", skin([(1.2, 0, 0, 15.5, 13.5), (1.6, 0, 0, 16, 14), (6.6, 0, 0, 16, 14), (7.2, 0, 0, 15.2, 13.2)], 40, 9))
    p.add("Graybox_Dark", *[cylinder(1.2, 1.2, 1.4, 10).moved(None, (x, y, 0)) for x in (-12, 12) for y in (-10, 10)], turned([(9.6, 7.2), (10.2, 7.2), (10.2, 7.6), (9.6, 7.6)], 32).moved(None, (0, 2, 0)))
    coil = [((1.5 + 7.6 * t) * math.cos(8 * math.pi * t), 2 + (1.5 + 7.6 * t) * math.sin(8 * math.pi * t), 7.9) for t in np.linspace(0, 1, 97)]
    p.add("Graybox_Coil", rod(coil, 0.5, 8))
    p.add("Graybox_Emitter", disk(0.4, 10, 0.05).moved(FRONT, (6, -14, 4)))
    p = m("SM_HotPlate_Knob", STUDIO, "the hot plate (HotPlate, #168)", "The hot plate's knob", "Middle of its back, 14 cm in front of the hot plate's pivot and 4 up")
    p.add("Graybox_Dark", turned([(0, 0), (2, 0), (1.7, 1.6), (0, 1.6)], 20).moved(FRONT))
    p.add("Graybox_Label", box((0.3, 0.1, 1.2), (0, -1.65, 0.9)))
    p = m("SM_Saucepan", STUDIO, "cooking (#168)", "Saucepan, 18 cm across and 10 tall, its handle to the right", "Center of the base")
    p.add("Graybox_Metal", turned([(0, 0), (8.6, 0), (9, 0.5), (9, 10), (9.3, 10.2), (8.7, 10.2), (8.7, 0.7), (0, 0.5)], 32))
    p.add("Graybox_Dark", rod([(8.8, 0, 8), (13, 0, 8.8), (25, 0, 10)], [0.7, 1.0, 1.1], 10))
    p = m("SM_Saucepan_Noodles", STUDIO, "cooking (#168)", "Noodles in water, for the pan or the bowl", "The pan's: place both at the same spot")
    p.add("Graybox_Water", disk(8.65, 32, 6))
    rng = np.random.default_rng(168)
    p.add("Graybox_Noodles", *[rod([(6.2 * k * math.cos(t + a), 6.2 * k * math.sin(1.0 * t + a), 5.7 + 0.5 * math.sin(4 * t + a)) for t in np.linspace(0, 4.6, 16)], 0.28, 5)
                               for a, k in zip(rng.uniform(0, 6.28, 16), rng.uniform(0.35, 1.15, 16))])
    p = m("SM_Bowl", STUDIO, "cooking (#168)", "Bowl, 17 cm across and 7 tall. Noodles go in it 0.5 cm up, at 0.85 of their size", "Center of the base")
    p.add("Graybox_Paint", turned([(0, 0), (3.6, 0), (3.8, 0.8), (7, 3.6), (8.5, 7), (8.1, 7), (6.6, 3.9), (3, 1.4), (0, 1.2)], 32))
    p = m("SM_NoodlePacket", STUDIO, "cooking (#168)", "Packet of instant noodles, 12 x 10 cm", "Center of the base")
    p.add("Graybox_Foil", pillow((10.6, 9.6, 2.6), (0, 0, 1.3), (7, 2.6), 36, 10), span(-6.2, -5.1, -4.8, 4.8, 1.2, 1.35), span(5.1, 6.2, -4.8, 4.8, 1.2, 1.35))
    p.add("Graybox_Label", quad(7.4, 6.4, (0, 0, 2.63)))
    p = m("SM_BreakfastTacos", HANDS, "Kai's breakfast tacos", "Two tacos in foil, 15 cm long", "Center of the base")
    p.add("Graybox_Foil", *[pillow((15, 5.4, 4), (0, y, 2), (3, 2.2), 26, 10).moved(rot_z(a)) for y, a in ((-3, 0), (3.2, 9))])

    # --- Things that make it a home (ideas #28, #170, #260 and #262).
    p = m("SM_Radio", STUDIO, "the radio (#170)", "Radio, 22 x 8 x 15 cm, with a handle and an antenna", "Center of the base")
    p.add("Graybox_Wood", span(-11, 11, -3.6, 4, 0.4, 13))
    p.add("Graybox_Dark", span(-10.4, 1.6, -4, -3.6, 1.6, 12), *[cylinder(0.7, 0.7, 0.4, 10).moved(None, (x, y, 0)) for x in (-9, 9) for y in (-2.4, 2.8)],
          rod(bend((-8, 0.5, 13), (-8, 0.5, 15), (8, 0.5, 15), (8, 0.5, 13), radius=1.2), 0.45, 8))
    p.add("Graybox_Metal", *[box((11.4, 0.1, 0.25), (-4.4, -4.05, z)) for z in np.arange(2.6, 11.6, 1.1)], rod([(9.5, 3, 13), (13.5, 3, 34)], [0.2, 0.12], 6))
    p.add("Graybox_Emitter", quad(7.4, 2.6, (6.2, -3.65, 10), "-y"))
    p = m("SM_Radio_Knob", STUDIO, "the radio (#170)", "The radio's knob. It has two, for the station and the volume", "Middle of its back. On the radio they go 3.6 cm in front, 4 or 8.5 along X and 4.5 up")
    p.add("Graybox_Metal", turned([(0, 0), (1.4, 0), (1.2, 1.1), (0, 1.1)], 18).moved(FRONT))
    p.add("Graybox_Dark", box((0.2, 0.1, 0.8), (0, -1.14, 0.7)))
    p = m("SM_Mirror", STUDIO, "the mirror, for changing your look (#282)", "Mirror, 45 x 65 cm, with a crack across one corner", "Center of the back, against the wall")
    p.add("Graybox_Wood", span(-22.5, 22.5, -2, 0, 30, 32.5), span(-22.5, 22.5, -2, 0, -32.5, -30), span(-22.5, -20, -2, 0, -30, 30), span(20, 22.5, -2, 0, -30, 30))
    p.add("Graybox_Mirror", span(-20, 20, -1.2, -0.2, -30, 30))
    crack = [[(20, 9), (13, 13), (9, 12), (3, 19), (-2, 30)], [(13, 13), (15, 20), (11, 30)], [(9, 12), (6, 5), (8, -2)], [(3, 19), (-5, 17)]]
    p.add("Graybox_Dark", *[rod([(x, -1.24, z) for x, z in line], 0.16, 4) for line in crack])
    p = m("SM_Poster", STUDIO, "posters (#28)", "Poster, 50 x 70 cm, taped at the corners, one of them peeling. One mesh for all four pictures", "Center of the back, against the wall")

    def paper(u, v):
        peel = max(0.0, u + v - 1.72) / 0.28
        return ((u - 0.5) * 50 - 1.5 * peel ** 2, -0.15 - 5 * peel ** 2, (0.5 - v) * 70 + 1.5 * peel ** 2)
    p.add("Graybox_Paper", cloth(paper, 18, 18))
    p.add("Graybox_Label", *[span(-2.2, 2.2, -0.3, -0.2, -0.8, 0.8).moved(rot_y(a), (x, 0, z)) for a, x, z in ((45, 23.6, 33.6), (-45, -23.6, 33.6), (45, -23.6, -33.6))])
    p = m("SM_StickyNote", PAPERS, "sticky notes (#285)", "Sticky note, 7.6 cm, its bottom edge curling up", "Middle of its top edge, against the wall")
    p.add("Graybox_StickyCard", cloth(lambda u, v: ((u - 0.5) * 7.6, -0.1 - 1.3 * v ** 2.4, -7.6 * v + 0.2 * v ** 3), 1, 8))
    for state, count, step, tilt, what in (("", 26, 4.2, 28, "Blinds, 118 cm wide, hanging down 116 cm, slats half open"), ("_Raised", 26, 0.42, 0, "The same blinds pulled up")):
        p = m(f"SM_Blinds{state}", STUDIO, "the window at night (#257)", what, "Top middle of the window's opening, level with the wall inside the room")
        p.add("Graybox_Paint", span(-59, 59, 1.5, 5, -3.5, 0), *[box((117, 3.4, 0.16), (0, 0, 0)).moved(rot_x(tilt), (0, 3.2, -4.4 - i * step)) for i in range(count)],
              span(-58.5, 58.5, 2, 4.4, -5.6 - count * step - 0.8, -5.2 - count * step))
        p.add("Graybox_Label", *[rod([(x, 1.6 if tilt else 1.4, -3), (x, 1.6 if tilt else 1.4, -5.4 - count * step)], 0.09, 4) for x in (-40, 40)],
              rod([(52, 0.8, -3), (52, 0.6, -70)], 0.15, 5), ellipsoid(0.6, 0.6, 1.2, (52, 0.6, -71)))
    p = m("SM_Candle", STUDIO, "when the power is out (#298, #281)", "Candle on a saucer, 11 cm tall. The flame goes 10.6 cm up", "Center of the base")
    p.add("Graybox_Paint", turned([(0, 0), (3.6, 0), (5.6, 1.3), (5.4, 1.5), (3.4, 0.6), (0, 0.6)], 24))
    p.add("Graybox_Label", turned([(0, 0.6), (2.0, 0.6), (1.9, 9.2), (1.6, 9.7), (1.3, 9.3), (0, 9.2)], 18, sharp=60), limb((1.85, 0.2, 6.6), (1.9, 0.2, 8.6), 0.28, 0.16, 6, 2))
    p.add("Graybox_Dark", rod([(0, 0, 9.1), (0.1, 0, 10.6)], 0.1, 5))
    p = m("SM_CandleFlame", STUDIO, "when the power is out (#298, #281)", "A flame, 3 cm tall. Scale Z a little up and down to make it flicker", "Its bottom")
    p.add("Graybox_Emitter", turned([(0, 0), (0.42, 0.45), (0.5, 0.9), (0.3, 1.9), (0, 3)], 12, sharp=90))
    p = m("SM_Lighter", STUDIO, "when the power is out (#298, #281)", "Lighter, 8 cm tall", "Center of the base")
    p.add("Graybox_Plastic", stretched(cylinder(1.2, 1.2, 5.8, 18), 1, 0.55, 1))
    p.add("Graybox_Metal", stretched(cylinder(1.15, 1.0, 1.6, 18, 5.8), 1, 0.52, 1), cylinder(0.45, 0.45, 0.5, 12).moved(FRONT, (0.3, 0.25, 7.3)))
    p.add("Graybox_Dark", box((0.9, 0.9, 0.25), (-0.7, 0, 7.5)))
    p = m("SM_FuseBox", STUDIO, "the fuse box (#298)", "Fuse box, 28 x 38 x 9 cm, open, with six breakers in two rows", "Center of the back, against the wall")
    p.add("Graybox_Metal", span(-14, 14, -0.3, 0, -19, 19), span(-14, -13.6, -9, -0.3, -19, 19), span(13.6, 14, -9, -0.3, -19, 19), span(-13.6, 13.6, -9, -0.3, 18.6, 19), span(-13.6, 13.6, -9, -0.3, -19, -18.6),
          span(-13.6, 13.6, -6, -5.6, -18.6, 18.6))
    p.add("Graybox_Dark", *[span(x - 4.2, x + 4.2, -6.6, -6, z - 1.8, z + 1.8) for x in (-5, 5) for z in (-8, 0, 8)])
    p.add("Graybox_Label", quad(18, 3, (0, -6.05, 14.5), "-y"))
    p = m("SM_FuseBox_Door", STUDIO, "the fuse box (#298)", "The fuse box's door", "Bottom of its hinge edge: 14 cm to the left of the box's pivot, 9 in front and 19 down")
    p.add("Graybox_Metal", span(0, 28, -0.4, 0, 0, 38), span(25.4, 26.4, -1.2, -0.4, 17, 21))
    p.add("Graybox_Label", both_sides(quad(16, 22, (14, 0, 0), "-y")).moved(None, (0, 0.05, 20)))
    p = m("SM_FuseBox_Switch", STUDIO, "the fuse box (#298)", "One breaker's switch. Up is on: turn it 50 degrees around X to trip it", "Its hinge, 6.6 cm in front of the box's pivot")
    p.add("Graybox_Label", span(-0.7, 0.7, -1.9, 0, -0.45, 0.45).moved(rot_x(-25)))
    p = m("SM_Chair", STUDIO, "somewhere to sit (#260)", "Kitchen chair, 41 x 44 x 86 cm. The seat is 45 cm up", "Center of the base")
    p.add("Graybox_Wood", flat(rounded(41, 41, 5), 2.6, 42.4), *[rod([(x * 1.12, y * 1.12, 0), (x, y, 42.6)], [1.3, 1.7], 8) for x in (-16, 16) for y in (-16, 16)],
          *[rod([(x, 18, 44), (x * 1.03, 22, 86)], 1.5, 8) for x in (-17, 17)], *[span(-17, 17, y, y + 1.6, z, z + 7) for y, z in ((21, 78), (19.8, 64))], rod([(-17, -17, 20), (-17, 17, 20)], 0.9, 6), rod([(17, -17, 20), (17, 17, 20)], 0.9, 6))
    p = m("SM_Rug", STUDIO, "a rug over the loose board (#260)", "Rug, 160 x 110 cm, with a fringe. One picture across the top", "Center of the base")
    p.add("Graybox_Fabric", span(-80, 80, -55, 55, 0, 0.9), quad(159, 109, (0, 0, 0.95)))
    p.add("Graybox_Label", *[rod([(s * 80, y, 0.45), (s * 85.5, y + 0.6 * math.sin(y), 0.25)], 0.3, 4) for s in (-1, 1) for y in np.arange(-54, 54.5, 3)])
    p = m("SM_WallShelf", STUDIO, "a second shelf (#260)", "Wall shelf, 60 x 20 cm, on two brackets", "Middle of its back edge, on the wall. Its top is 2 cm up")
    p.add("Graybox_Wood", span(-30, 30, -20, 0, 0, 2))
    p.add("Graybox_Metal", *[flat([(-15, -0.4), (-0.4, -0.4), (-0.4, -15)][::-1], 0.8).moved(SIDE, (x - 0.4, 0, 0)) for x in (-21, 21)])
    p = m("SM_StringLights", STUDIO, "string lights (#28)", "String of ten small lights, 2 m long", "Its left end, against the wall")
    line = lambda t: (200 * t, -0.8, -8 * abs(math.sin(3 * math.pi * t)))
    p.add("Graybox_Dark", rod([line(t) for t in np.linspace(0, 1, 61)], 0.16, 5), *[cylinder(0.5, 0.4, 1.0, 8).moved(rot_x(180), line((i + 0.5) / 10)) for i in range(10)])
    p.add("Graybox_Emitter", *[ellipsoid(0.85, 0.85, 1.4, tuple(np.array(line((i + 0.5) / 10)) - (0, 0, 2.1)), 10, 7) for i in range(10)])

    # --- Repairs and homemade gear (idea #196). The insides stay vague on purpose.
    p = m("SM_PartsBox", "Growing", "repairs (Parts_Box, #196)", "Shallow box of odds and ends, 30 x 20 cm: a motor, knobs, screws and a coil of wire", "Center of the base")
    p.add("Graybox_Cardboard", tray(-15, 15, -10, 10, 0, 7, 0.3))
    p.add("Graybox_Metal", cylinder(2.6, 2.6, 5, 18).moved(rot_y(90), (-11, 4, 3.2)), rod([(-6, 4, 3.2), (-3.6, 4, 3.2)], 0.4, 8),
          *[rod([(x, y, 0.6), (x + 1.6 * math.cos(a), y + 1.6 * math.sin(a), 0.6)], [0.4, 0.15], 6) for x, y, a in ((2, -6, 0.3), (4, -4, 2), (0, -4.5, 4), (6, -7, 1), (3, -7.6, 5), (8, -4.4, 3))])
    p.add("Graybox_Dark", *[turned([(0, 0), (1.3, 0), (1.1, 1.3), (0, 1.3)], 14).moved(None, (x, y, 0.3)) for x, y in ((-10, -6), (-7, -7), (-8, -3.4))],
          *[torus(3 + 0.25 * i, 0.22, 360, 24, 5).moved(rot_x(90), (8.4, 4, 0.7 + 0.4 * i)) for i in range(5)])
    p = m("SM_Screwdriver", "Growing", "repairs (Parts_Box, #196)", "Screwdriver, 21 cm, lying down", "Middle of its handle")
    p.add("Graybox_Plastic", rod([(-5, 0, 1.4), (-4.6, 0, 1.4), (3, 0, 1.4), (4, 0, 1.4), (4.8, 0, 1.4)], [0.9, 1.4, 1.35, 0.9, 1.0], 6))
    p.add("Graybox_Metal", rod([(4.8, 0, 1.4), (15, 0, 1.4)], 0.32, 8), box((1.4, 0.75, 0.16), (15.4, 0, 1.4)))
    p = m("SM_SparePart", "Growing", "repairs (SparePart, #196)", "One useful piece: a small motor on its plate, 7 cm", "Center of the base")
    p.add("Graybox_Metal", span(-3.5, 3.5, -2.4, 2.4, 0, 0.3), cylinder(1.8, 1.8, 4, 18).moved(rot_y(90), (-2.4, 0, 2.1)), rod([(1.6, 0, 2.1), (3.4, 0, 2.1)], 0.25, 6))
    p = m("SM_FoilRoll", "Growing", "foil over the window (Foil_Roll)", "Box of kitchen foil, 31 cm long, with a sheet pulled out", "Center of the base")
    p.add("Graybox_Cardboard", span(-15.5, 15.5, -2.6, 2.6, 0, 5))
    p.add("Graybox_Label", quad(29, 4, (0, -2.65, 2.4), "-y"))
    p.add("Graybox_Foil", cloth(lambda u, v: ((u - 0.5) * 29.5, -2.7 - 5.5 * v + 0.15 * math.sin(20 * u), 5.05 - 3.4 * v * v + 0.12 * math.sin(26 * u + 5 * v)), 30, 6))
    p = m("SM_WindowFoil", STUDIO, "foil over the window (Window_Foil)", "Foil taped over the window, 126 x 126 cm, badly creased", "Bottom middle of the window's opening, level with the wall inside the room")

    rng = np.random.default_rng(24)
    creases = [(rng.uniform(0.1, 0.3), rng.uniform(-0.3, 0.3), rng.uniform(-0.3, 0.3), rng.uniform(0, 3)) for _ in range(8)]

    def creased(u, v):
        x, z = (u - 0.5) * 126, 123 - 126 * v
        return (x, -0.5 - sum(a * abs(math.sin(x * kx + z * kz + c)) for a, kx, kz, c in creases), z)
    p.add("Graybox_Foil", cloth(creased, 44, 44))
    p.add("Graybox_Label", *[span(-4, 4, -2.3, -0.1, -1.5, 1.5).moved(rot_y(a), (x, 0, z)) for a, x, z in ((45, 60, 120), (-45, -60, 120), (-45, 60, 0), (45, -60, 0), (0, 0, 121), (90, 61, 60), (90, -61, 60))])
    p = m("SM_FanBox", "Growing", "the homemade fan box (Exhaust_FanBox)", "Homemade fan box, 36 cm: a taped carton with a fan in its back and a slot for a pad in its front", "Center of the base")
    p.add("Graybox_Cardboard", span(-18, -17.5, -14, 14, 0, 36), span(17.5, 18, -14, 14, 0, 36), span(-17.5, 17.5, -14, 14, 0, 0.5), span(-17.5, 17.5, -14, 14, 35.5, 36),
          span(-17.5, 17.5, -14, -13.5, 0.5, 3.5), span(-17.5, 17.5, -14, -13.5, 32.5, 35.5), span(-17.5, -14.5, -14, -13.5, 3.5, 32.5), span(14.5, 17.5, -14, -13.5, 3.5, 32.5),
          *[span(-17.5, 17.5, 13.5, 14, z0, z1) for z0, z1 in ((0.5, 7), (29, 35.5))], span(-17.5, -11, 13.5, 14, 7, 29), span(11, 17.5, 13.5, 14, 7, 29))
    p.add("Graybox_Tape", *[span(x - 2.4, x + 2.4, -14.1, 14.1, 36, 36.06) for x in (-16, 16)], *[span(-18.06, 18.06, y - 2, y + 2, 35, 36.1) for y in (-12.1, 12.1)],
          span(-18.06, -18, -14, -9.6, 0, 36), span(18, 18.06, -14, -9.6, 0, 36))
    p.add("Graybox_Metal", *[q.moved(None, (0, 14.4, 18)) for q in fan_cage(10.6, -1.2, 1.2, 10)])
    p = m("SM_FanBox_Blades", "Growing", "the homemade fan box (Exhaust_FanBox)", "The fan box's blades", "Middle of the hub: 14.4 cm behind the box's pivot and 18 up. Spin it around that axis")
    p.add("Graybox_Dark", *fan_blades(9.4, 5, 1.8, 24))
    p = m("SM_FilterPad", "Growing", "the homemade fan box (FilterPad)", "One carbon pad, 32 x 30 x 2 cm. In the fan box it goes 12 cm in front of the pivot and 3 up", "Middle of its bottom edge")
    p.add("Graybox_Fabric", pillow((32, 2.2, 30), (0, 0, 15), (3, 9), 44, 14))
    p = m("SM_FilterPads_Pack", "Growing", "the homemade fan box (FilterPads_3)", "Pack of three pads, 33 x 31 x 7 cm, in plastic", "Center of the base, lying flat")
    p.add("Graybox_Fabric", *[pillow((32, 30, 2.2), (0, 0, 1.3 + i * 2.2), (9, 3), 44, 6) for i in range(3)])
    p.add("Graybox_BagPlastic", pillow((33.5, 31.5, 7.2), (0, 0, 3.6), (9, 5), 44, 10))
    p.add("Graybox_Label", quad(16, 9, (0, 0, 7.25)))

    # --- What people leave you (Room.Gift).
    gift = lambda name, what, pivot="Center of the base": m(name, "Environment/Gifts", "gifts (Room.Gift)", what, pivot)
    p = gift("SM_Gift_Folder", "Nadia's folder, 30 x 23 cm, with a tab for 4B. There's nothing in it", "Center of the base, lying face up")
    p.add("Graybox_Cardboard", span(-15, 15, -11.5, 11.5, 0, 0.12), span(-15, 15, -11.5, 11, 0.12, 0.5).moved(rot_x(0.6), (0, 0, 0.1)), span(5, 14, 11.5, 13, 0, 0.12))
    p.add("Graybox_Label", quad(8, 1.1, (9.5, 12.3, 0.18)))
    p = gift("SM_Gift_Tin", "Doreen's old mail tin, 19 x 13 x 8 cm. The lid is separate")
    p.add("Graybox_Metal", *tin(9.5, 6.5, 0, 6.2))
    p = gift("SM_Gift_Tin_Lid", "The tin's lid", "The tin's: place both at the same spot, then lift it")
    p.add("Graybox_Metal", skin([(5.2, 0, 0, 9.75, 6.75), (7.8, 0, 0, 9.75, 6.75), (8.1, 0, 0, 9.4, 6.4)], 40, 9, bottom=False),
          turned_in(skin([(5.2, 0, 0, 9.65, 6.65), (7.7, 0, 0, 9.65, 6.65)], 40, 9, bottom=False)))
    p.add("Graybox_Label", quad(14, 8, (0, 0, 8.15)))
    p = gift("SM_Gift_NameTag", "Name tag, 9 x 6 cm, with a pin on its back", "Center of the base, lying face up")
    p.add("Graybox_Paint", flat(rounded(9, 6, 0.6), 0.25, 0.15))
    p.add("Graybox_Label", quad(8.4, 5.4, (0, 0, 0.43)))
    p.add("Graybox_Metal", rod([(-2, 1.6, 0.1), (2, 1.6, 0.1)], 0.08, 5))
    p = gift("SM_Gift_TomatoPlant", "Tomato plant in a clay pot, 38 cm tall, with three tomatoes")
    p.add("Graybox_Cardboard", turned([(0, 0), (5, 0), (6.4, 9.4), (7.2, 9.4), (7.4, 12), (6.6, 12), (6.2, 10.4), (0, 10.4)], 24))
    p.add("Graybox_Soil", disk(6.3, 24, 10.9))
    p.add("Graybox_Wood", rod([(1, 0.6, 10), (1, 0.6, 38)], 0.35, 6))
    p.add("Graybox_Stem", rod([(0, 0, 10.5), (0.6, 0.3, 20), (0.4, 0.8, 28), (0.8, 0.4, 35)], [0.5, 0.4, 0.3, 0.2], 7))
    rng = np.random.default_rng(79)
    tips = []
    for i in range(9):
        a, z = 137.5 * i, 14 + 2.4 * i
        reach = 8.5 - 0.6 * i
        turn = rot_z(a) @ rot_y(-28 + 3 * i)
        p.add("Graybox_Stem", rod([(0, 0, 0), (reach, 0, 0)], 0.12, 5).moved(turn, (0.5, 0.4, z)))
        p.add("Graybox_Leaf", *[leaflet(rng.uniform(2.8, 3.8), 1.9, 0.2, 5).moved(rot_z(b), (d, 0, 0)).moved(turn, (0.5, 0.4, z))
                                for d, b in ((reach, 0), (reach * 0.75, 55), (reach * 0.75, -55), (reach * 0.4, 65), (reach * 0.4, -65))])
        tips.append(np.array([0.5, 0.4, z]) + rot_z(a) @ np.array([3, 0, 0]))
    p.add("Graybox_Tomato", *[ellipsoid(r, r, r * 0.88, tuple(tips[k] + (0, 0, -1.4)), 14, 9) for k, r in ((1, 1.7), (3, 1.9), (4, 1.4))])
    p = gift("SM_Gift_Clock", "Tobes's clock, 11 x 6 x 9 cm. It has the right time. That's all anybody knows about it")
    p.add("Graybox_Dark", skin([(0, 0, 0, 5.5, 3), (8.4, 0, 0.4, 5.2, 2.5), (9, 0, 0.4, 4.8, 2.2)], 36, 7), turned([(0, 0), (0.7, 0), (0.7, 0.4), (0, 0.4)], 12).moved(None, (0, 0.4, 9)))
    p.add("Graybox_Screen", quad(8.6, 4.4, (0, -3.0, 4.6), "-y").moved(rot_x(-2), (0, 0.12, 0)))
    p.add("Graybox_Metal", disk(0.22, 10, 0).moved(FRONT, (4.3, -2.82, 7.4)))
    p = gift("SM_Gift_VendingLabel", "Label B4 off the old vending machine, 6 x 3 cm, in its plastic strip", "Center of the back, against the wall")
    p.add("Graybox_Plastic", span(-3.2, 3.2, -0.3, 0, -1.6, 1.6))
    p.add("Graybox_Label", quad(5.8, 2.7, (0, -0.33, 0), "-y"))
    p = gift("SM_Gift_Wrench", "Lenny's half-inch wrench, 17 cm, worn smooth", "Middle of its length, on its side")
    jaw = [(5.6, -0.8), (6.4, -1.5), (8.2, -1.5), (8.6, -0.7), (7.1, -0.65), (7.1, 0.65), (8.6, 0.7), (8.2, 1.5), (6.4, 1.5), (5.6, 0.8)]
    p.add("Graybox_Metal", flat(jaw, 0.7), rod([(-6.6, 0, 0.35), (5.9, 0, 0.35)], 0.45, 8), turned([(0.65, 0), (1.35, 0), (1.35, 0.7), (0.65, 0.7)], 20).moved(None, (-7.4, 0, 0)))
    p = gift("SM_Gift_BusPhoto", "Lenny's photo of eleven people and a bus, 18 x 13 cm in a frame on its stand")
    lean = rot_x(-14)
    p.add("Graybox_Wood", *[q.moved(lean) for q in (span(-10, 10, -0.7, 0.7, 0, 1.2), span(-10, 10, -0.7, 0.7, 13.6, 14.8), span(-10, -8.8, -0.7, 0.7, 1.2, 13.6), span(8.8, 10, -0.7, 0.7, 1.2, 13.6))],
          rod([(0, 2.4, 9), (0, 7, 0.3)], 0.35, 6))
    p.add("Graybox_Label", quad(17.6, 12.4, (0, -0.2, 7.4), "-y").moved(lean))
    p.add("Graybox_Cardboard", span(-8.8, 8.8, 0, 0.5, 1.2, 13.6).moved(lean))
    p = gift("SM_Gift_Drawing", "The ghost drawing from Mom's box, 28 x 22 cm, held up by two strips of tape", "Center of the back, against the wall")
    p.add("Graybox_Paper", both_sides(quad(28, 21.6, (0, -0.12, 0), "-y")))
    p.add("Graybox_Label", *[span(-2, 2, -0.25, -0.15, -0.8, 0.8).moved(rot_y(a), (x, 0, 10.4)) for a, x in ((40, 13), (-40, -13))])
    return shelf


def tin(rx, ry, z0, z1):
    """An open tin with rounded corners: its outside and its inside."""
    return [skin([(z0, 0, 0, rx, ry), (z1, 0, 0, rx, ry)], 40, 9, top=False), turned_in(skin([(z0 + 0.15, 0, 0, rx - 0.12, ry - 0.12), (z1, 0, 0, rx - 0.12, ry - 0.12)], 40, 9, top=False))]


if __name__ == "__main__":
    write_models(version_two() + version_three() + version_four() + version_five(), TOOL_NAME, RECIPE_VERSION,
                 part_of_name("Make the gray-box props for demo versions 2 to 5 from code."))
