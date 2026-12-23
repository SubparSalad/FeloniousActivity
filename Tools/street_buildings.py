"""The buildings' gray boxes for Tallow Street: the walk-up kit and the shopfront kit.

streetkit.py says which pieces there are and how big. An opening is a real hole: the wall is built
from boxes around it, with the glass, doors and shutter set back inside. make-street-kit.py writes
the files.
"""

from __future__ import annotations

import streetkit as kit
from meshkit import Model, flat, np, rod, span

BRICK, CONCRETE, GLASS = "Graybox_Brick", "Graybox_Concrete", "Graybox_Glass"
PAINT, WOOD, METAL, DARK = "Graybox_Paint", "Graybox_Wood", "Graybox_Metal", "Graybox_Dark"

WALL = kit.WALL
SET_BACK = 8    # how far behind the face a pane sits


def pane(m: Model, x0, x1, z0, z1, y=SET_BACK):
    m.add(GLASS, span(x0, x1, y, y + 1.5, z0, z1))


def frame(m: Model, x0, x1, z0, z1, t=5):
    """Four painted bars just inside an opening."""
    m.add(PAINT, span(x0, x0 + t, 6, 12, z0, z1), span(x1 - t, x1, 6, 12, z0, z1),
          span(x0 + t, x1 - t, 6, 12, z0, z0 + t), span(x0 + t, x1 - t, 6, 12, z1 - t, z1))


def window(name: str, x0, x1) -> Model:
    """A walk-up bay with one sash window, opening z 90..210."""
    m = kit.piece_model(name)
    m.add(BRICK, span(0, x0, 0, WALL, 0, kit.FLOOR), span(x1, kit.BAY, 0, WALL, 0, kit.FLOOR),
          span(x0, x1, 0, SET_BACK, 0, 86), span(x0, x1, SET_BACK, WALL, 0, 90),
          span(x0, x1, 0, WALL, 210, kit.FLOOR))
    # The sill: a nose in front of the face and the floor of the reveal. The lintel lies on the face.
    m.add(CONCRETE, span(x0 - 6, x1 + 6, -8, 0, 80, 90), span(x0, x1, 0, SET_BACK, 86, 90),
          span(x0 - 6, x1 + 6, -3, 0, 210, 224))
    frame(m, x0, x1, 90, 210)
    m.add(PAINT, span(x0 + 5, x1 - 5, 6, 12, 148, 153))    # where the two sashes meet
    pane(m, x0 + 5, x1 - 5, 95, 148)
    pane(m, x0 + 5, x1 - 5, 153, 205)
    return m


def door_leaf(m: Model, x0, x1, z1):
    """A wooden door with a glass light in its upper half."""
    m.add(WOOD, span(x0, x0 + 18, 9, 14, 0, z1), span(x1 - 18, x1, 9, 14, 0, z1),
          span(x0 + 18, x1 - 18, 9, 14, 0, 110), span(x0 + 18, x1 - 18, 9, 14, z1 - 20, z1))
    pane(m, x0 + 18, x1 - 18, 110, z1 - 20, y=10.5)


def front_door() -> Model:
    m = kit.piece_model("SM_Walk_Door_Front")
    m.add(BRICK, span(0, 50, 0, WALL, 0, kit.FLOOR), span(250, kit.BAY, 0, WALL, 0, kit.FLOOR),
          span(50, 250, 0, WALL, 230, kit.FLOOR))
    m.add(CONCRETE, span(40, 260, -8, 0, 230, 248))
    m.add(PAINT, span(50, 55, 6, 15, 0, 230), span(245, 250, 6, 15, 0, 230), span(55, 245, 6, 15, 224, 230))
    door_leaf(m, 55, 149.5, 224)
    door_leaf(m, 150.5, 245, 224)
    m.add(METAL, span(138, 142, 5, 9, 95, 120), span(158, 162, 5, 9, 95, 120))
    return m


def walkup() -> list[Model]:
    out = []
    for name in ("SM_Walk_Wall", "SM_Walk_Wall_Half"):
        out.append(kit.piece_model(name).add(BRICK, span(0, kit.CATALOG[name].w, 0, WALL, 0, kit.FLOOR)))

    pier = kit.piece_model("SM_Walk_Pilaster")
    pier.add(BRICK, span(0, kit.PILASTER, 0, WALL, 0, kit.FLOOR), span(8, 52, -5, 0, 0, 288))
    pier.add(CONCRETE, span(3, 57, -8, 0, 288, kit.FLOOR))
    out.append(pier)

    out += [window("SM_Walk_Window", 90, 210), window("SM_Walk_Window_4B", 140, 260), front_door()]

    base = kit.piece_model("SM_Walk_Base")
    base.add(CONCRETE, span(0, 115, 0, WALL, 0, kit.STOOP), span(185, kit.BAY, 0, WALL, 0, kit.STOOP),
             span(115, 185, 0, WALL, 0, 30), span(115, 185, 0, WALL, 65, kit.STOOP))
    base.add(DARK, span(115, 185, 10, WALL, 30, 65))
    base.add(METAL, *(span(115, 185, 4, 7, z, z + 4) for z in (38, 47, 56)))
    out.append(base)
    out.append(kit.piece_model("SM_Walk_Base_Half").add(CONCRETE, span(0, kit.HALF, 0, WALL, 0, kit.STOOP)))

    stoop = kit.piece_model("SM_Walk_Stoop")
    stoop.add(CONCRETE, *(span(30, 270, -150 + 30 * i, 0, 20 * i, 20 * (i + 1)) for i in range(5)))
    for x0 in (0, 270):    # a low stepped wall with a coping at each side
        for y0, y1, top in ((-150, -90, 55), (-90, 0, kit.STOOP)):
            stoop.add(BRICK, span(x0, x0 + 30, y0, y1, 0, top - 8))
            stoop.add(CONCRETE, span(x0, x0 + 30, y0, y1, top - 8, top))
    out.append(stoop)

    cornice = kit.piece_model("SM_Walk_Cornice")
    cornice.add(BRICK, span(0, kit.BAY, 0, WALL, 0, 88))
    cornice.add(CONCRETE, span(0, kit.BAY, -8, WALL, 88, kit.PARAPET), span(0, kit.BAY, -30, 0, 56, 70),
                *(span(x, x + 14, -18, 0, 42, 56) for x in range(18, kit.BAY, 50)))
    out.append(cornice)

    out.append(kit.piece_model("SM_Walk_Roof").add(CONCRETE, span(0, kit.BAY, 0, kit.BAY, -20, 0)))
    return out


def shop_bay(name: str) -> Model:
    """What every ground-floor bay shares: a ledge along the top, under it a flat band for the sign."""
    m = kit.piece_model(name)
    if kit.CATALOG[name].trim:    # the blank bay may not stick out, so it has no ledge
        m.add(CONCRETE, span(0, kit.BAY, -12, 0, 384, kit.SHOP_FLOOR))
    return m


def shop_front(m: Model, x0, x1):
    """A glazed stretch from x0 to x1: plinth, sill, three panes under three small ones."""
    m.add(CONCRETE, span(x0, x1, 0, SET_BACK, 0, 36), span(x0, x1, SET_BACK, WALL, 0, 40),
          span(x0, x1, 0, SET_BACK, 36, 40), span(x0 - 6, x1 + 6, -6, 0, 32, 40))
    frame(m, x0, x1, 40, 280)
    third = (x1 - x0 - 10) / 3
    edges = [x0 + 5 + third * i for i in range(4)]
    for x in edges[1:3]:
        m.add(PAINT, span(x - 2, x + 2, 6, 12, 45, 275))
    for i, (a, b) in enumerate(zip(edges, edges[1:])):
        a, b = a + (2 if i else 0), b - (2 if i < 2 else 0)
        m.add(PAINT, span(a, b, 6, 12, 228, 233))
        pane(m, a, b, 45, 228)
        pane(m, a, b, 233, 275)


def piers(m: Model, *edges):
    """Full-height brick piers, each from one x to another."""
    m.add(BRICK, *(span(a, b, 0, WALL, 0, kit.SHOP_FLOOR) for a, b in edges))


def shopfront() -> list[Model]:
    w = shop_bay("SM_Shop_Window")
    piers(w, (0, 30), (270, kit.BAY))
    w.add(BRICK, span(30, 270, 0, WALL, 280, kit.SHOP_FLOOR))
    w.add(CONCRETE, span(24, 276, -6, 0, 280, 292))
    shop_front(w, 30, 270)

    door = shop_bay("SM_Shop_Door")
    piers(door, (0, 30), (160, 180), (280, kit.BAY))
    door.add(BRICK, span(30, 160, 0, WALL, 280, kit.SHOP_FLOOR), span(180, 280, 0, WALL, 280, kit.SHOP_FLOOR))
    door.add(CONCRETE, span(24, 286, -6, 0, 280, 292))
    shop_front(door, 30, 160)
    door.add(PAINT, span(180, 185, 6, 15, 0, 280), span(275, 280, 6, 15, 0, 280),
             span(185, 275, 6, 15, 230, 236), span(185, 275, 6, 15, 275, 280))
    pane(door, 185, 275, 236, 275)
    door_leaf(door, 185, 275, 230)
    door.add(METAL, span(256, 261, 5, 9, 95, 120))

    wall = shop_bay("SM_Shop_Wall")
    piers(wall, (0, 30), (270, kit.BAY))
    wall.add(CONCRETE, span(30, 270, 0, WALL, 0, 40))
    wall.add(BRICK, span(30, 270, 0, WALL, 40, kit.SHOP_FLOOR))

    shut = shop_bay("SM_Shop_Shutter")
    piers(shut, (0, 30), (270, kit.BAY))
    shut.add(BRICK, span(30, 270, 0, WALL, 280, kit.SHOP_FLOOR))
    shut.add(CONCRETE, span(24, 276, -6, 0, 280, 292))
    shut.add(METAL, span(30, 270, -10, 14, 254, 280),                                  # the roll's box
             span(30, 36, 4, 14, 0, 254), span(264, 270, 4, 14, 0, 254),               # guides
             *(span(36, 264, 7 + 2 * (i % 2), 11 + 2 * (i % 2), i * 254 / 14, (i + 1) * 254 / 14) for i in range(14)))
    shut.add(DARK, span(138, 162, 5, 7, 24, 30))

    awning = kit.piece_model("SM_Shop_Awning")
    # The side view, as (y, z), stretched along x: a sloped top and a short valance at the front.
    side = flat([(0, 60), (-100, 20), (-100, 0), (-97, 0), (-97, 14), (0, 53)], kit.BAY)
    awning.add(PAINT, side.moved(np.array([[0, 0, 1], [1, 0, 0], [0, 1, 0]], float)))
    awning.add(METAL, *(rod([(x, 0, 14), (x, -95, 14)], 1.5, 6) for x in (8, kit.BAY - 8)))
    return [w, door, wall, shut, awning]


def models() -> list[Model]:
    return walkup() + shopfront()
