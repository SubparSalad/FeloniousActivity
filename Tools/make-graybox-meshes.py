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
import math

import numpy as np

from meshkit import (Model, bend, box, bud, cylinder, disk, ellipsoid, leaf, leaflet, pillow, quad, ring, rod, rot_x,
                     rot_y, rot_z, smooth_like_ellipse, smooth_normals, span, torus, turned, write_models)

RECIPE_VERSION = "1"
TOOL_NAME = "Tools/make-graybox-meshes.py"


# ---------------------------------------------------------------------------
# The plant
# ---------------------------------------------------------------------------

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


if __name__ == "__main__":
    argparse.ArgumentParser(description="Make version one's gray-box models from code.").parse_args()
    write_models(models() + first_ten_minutes() + hallway(), TOOL_NAME, RECIPE_VERSION)
