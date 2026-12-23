"""Gray boxes for the street's ground, furniture and sign blanks (the pieces streetkit.py lists).

Road surfaces sit 1 cm under z = 0, so the paint on them can stand 1 cm proud inside the piece's box.
Parts sink into each other rather than lie face to face, so nothing flickers.
"""

from __future__ import annotations

import streetkit as kit
from meshkit import Model, cylinder, flat, np, quad, rot_x, rot_z, span, turned

CONCRETE, ASPHALT, MARK = "Graybox_Concrete", "Graybox_Asphalt", "Graybox_RoadPaint"
METAL, DARK, PAINT = "Graybox_Metal", "Graybox_Dark", "Graybox_Paint"
BRICK, WOOD, LABEL = "Graybox_Brick", "Graybox_Wood", "Graybox_Label"

BAY = kit.BAY
# Turns a shape cut in (y, z) so that its thickness runs along x.
ALONG_X = np.array([[0, 0, 1], [1, 0, 0], [0, 1, 0]], float)


def sidewalk() -> Model:
    m = kit.piece_model("SM_Street_Sidewalk")
    m.add(CONCRETE, span(0, BAY, 0, 15, -25, 0), span(0, BAY, 15, kit.SIDEWALK, -25, -2))
    # Four slabs with 1 cm joints between them.
    m.add(CONCRETE, *(span(x0, x1, y0, y1, -3, 0)
                      for x0, x1 in ((0.5, 149.5), (150.5, 299.5)) for y0, y1 in ((16, 157), (158, 299.5))))
    return m


def ramp() -> Model:
    """The curb dropped to 1 cm above the road, with the slabs sloping down to it."""
    m = kit.piece_model("SM_Street_Sidewalk_Ramp")
    side = flat([(0, -25), (kit.SIDEWALK, -25), (kit.SIDEWALK, 0), (120, 0), (0, -14)], BAY)
    return m.add(CONCRETE, side.moved(ALONG_X))


def square(name: str, material: str) -> Model:
    """A plain slab for the ground off the street."""
    return kit.piece_model(name).add(material, span(0, BAY, 0, BAY, -20, 0))


def road(name: str, marks=()) -> Model:
    """A slab of asphalt, with any painted rectangles (x0, x1, y0, y1) on it."""
    m = kit.piece_model(name)
    m.add(ASPHALT, span(0, BAY, 0, kit.CATALOG[name].d, -20, -1))
    if marks:
        m.add(MARK, *(span(x0, x1, y0, y1, -1.5, 0) for x0, x1, y0, y1 in marks))
    return m


def ground() -> list[Model]:
    out = [sidewalk(), ramp(),
           road("SM_Street_Parking", [(2, 12, 30, kit.PARKING - 2)]),
           road("SM_Street_Lane"),
           road("SM_Street_Lane_Line", [(60, 240, 0.5, 10)]),
           road("SM_Street_Crossing", [(20, 280, y, y + 50) for y in range(50, 1100, 110)])]

    hole = kit.piece_model("SM_Street_Manhole")
    hole.add(DARK, cylinder(35, 35, 1.0))
    hole.add(METAL, cylinder(30, 30, 1.0, z0=0.5))
    out.append(hole)

    drain = kit.piece_model("SM_Street_Drain")
    drain.add(METAL, span(-30, 30, -20, 20, 0, 1))
    drain.add(DARK, *(span(x - 2.5, x + 2.5, -15, 15, 0.5, 1.5) for x in (-20, -10, 0, 10, 20)))
    out.append(drain)
    out += [square("SM_Street_Paving", CONCRETE), square("SM_Street_Dirt", "Graybox_Soil")]
    return out


def furniture() -> list[Model]:
    hydrant = kit.piece_model("SM_Street_Hydrant")
    hydrant.add(PAINT, turned([(0, 0), (20, 0), (20, 6), (13, 8), (13, 50), (16, 52), (16, 58), (10, 70),
                               (4, 72), (4, 75), (0, 75)], 24))

    mailbox = kit.piece_model("SM_Street_Mailbox")
    mailbox.add(DARK, *(span(x - 3, x + 3, y - 3, y + 3, 0, 36) for x in (-24, 24) for y in (-18, 18)))
    # The body's front view as (x, z), with a rounded top, cut 49 cm deep.
    body = flat([(-30, 34), (30, 34), (30, 92), (26, 102), (16, 108), (0, 110), (-16, 108), (-26, 102), (-30, 92)], 49)
    mailbox.add(PAINT, body.moved(rot_x(90), (0, 25, 0)))
    mailbox.add(DARK, span(-18, 18, -25, -23.5, 84, 90))

    bench = kit.piece_model("SM_Street_Bench")
    bench.add(WOOD, *(span(-90, 90, y, y + 14, 42, 46) for y in (-30, -14, 2)), span(-90, 90, 24, 30, 50, 90))
    for x in (-80, 80):
        bench.add(METAL, span(x - 3, x + 3, -26, -20, 0, 43), span(x - 3, x + 3, 17, 26, 0, 43),
                  span(x - 2.5, x + 2.5, -22, 24, 36, 42.5), span(x - 2.5, x + 2.5, 20, 25, 42, 70))

    bollard = kit.piece_model("SM_Street_Bollard")
    bollard.add(METAL, turned([(0, 0), (10, 0), (10, 4), (7, 6), (7, 80), (9, 82), (9, 86), (5, 90), (0, 90)], 20))

    fence = kit.piece_model("SM_Street_Fence")
    fence.add(METAL, span(0, 6, 0, 8, 0, 200), *(span(3, BAY, 2, 6, z, z + 4) for z in (20, 100, 180)))
    fence.add(METAL, *(span(x, x + 1.5, 3, 5, 10, 190) for x in range(20, BAY, 15)))

    wall = kit.piece_model("SM_Street_KilnWall")
    top = [(300, 215), (270, 230), (245, 195), (210, 205), (180, 260), (140, 250), (120, 185), (85, 180),
           (60, 235), (30, 225), (0, 200)]
    wall.add(BRICK, flat([(0, 0), (300, 0), *top], 40).moved(rot_x(90), (0, 40, 0)))
    return [hydrant, mailbox, bench, bollard, fence, wall]


def sign(name: str, material=PAINT) -> Model:
    """A blank: a board with one label face on its front, 0.2 cm ahead of it."""
    p = kit.CATALOG[name]
    m = kit.piece_model(name)
    m.add(material, span(-p.w / 2, p.w / 2, -(p.d - 0.2), 0, -p.h / 2, p.h / 2))
    edge = min(3, p.h * 0.08)
    m.add(LABEL, quad(p.w - 2 * edge, p.h - 2 * edge, (0, -p.d, 0), "-y"))
    return m


def street_name() -> Model:
    m = kit.piece_model("SM_Sign_StreetName")
    m.add(DARK, cylinder(3, 3, 266, 12))
    m.add(METAL, span(-45, 45, -4, 4, 248, 265), span(-4, 4, -45, 45, 264.5, 280))
    m.add(LABEL, quad(84, 13, (0, -4.2, 256.5), "-y"))
    m.add("Graybox_Label_Cross", quad(84, 12.5, (0, -4.2, 272.25), "-y").moved(rot_z(-90)))
    return m


def signs() -> list[Model]:
    return [sign("SM_Sign_ShopBoard", WOOD), sign("SM_Sign_Painted"), sign("SM_Sign_Tile", CONCRETE),
            sign("SM_Sign_Notice"), sign("SM_Sign_Poster"), sign("SM_Sign_WindowCard"), street_name()]


def models() -> list[Model]:
    return ground() + furniture() + signs()
