"""The bed corner: the mattress on the floor under the window, and the block across the street.
Renders the whole place once for each hour, as the game shows it.

Nothing here moves with a tap and no lamp slides, so it is made like the table (table.py): three
finished pictures, faded into each other. What does move, a TV across the street and a car's
headlights, is laid over them by the game (bedstage.js).

The camera stands where the player does, facing the window wall (docs/level/studio-layout.md has the
real room): the mattress along that wall, the radiator behind it, the lamp's outlet east of the
window with its cord going right, towards the closet.

Outside the window nothing is lit by a lamp: the sky, the block and its windows glow in colors given
here as they should look on the screen, for each hour.

    ~/bl/bin/python Tools/browser-art/bed.py ~/art/bed               the three pictures and their list, into the game
    ~/bl/bin/python Tools/browser-art/bed.py ~/art/bed draft         the same, quick and grainy, into ~/art/bed
    ~/bl/bin/python Tools/browser-art/bed.py ~/art/bed night         one hour

Add threads=4 when nothing else is rendering.
"""

import json
import math
import random
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import bpy
import numpy as np
import rig
import table as room
from mathutils import Vector
from tone import tone

U = rig.UNIT
WEB = room.WEB
HOURS = ("day", "dusk", "night")
PER = 2
QUALITY = 88
# How much brighter each hour is developed than the light was: a phone outdoors has to show the day.
EXPOSE = {"day": 1.35, "dusk": 1.15, "night": 1.3}

# ---- Where the camera stands. Scene units are the game's (360 by 580 to a place).
EYE = (180.0, 170.0)         # its eye line crosses the window: you stand, the sill is below you
FLOOR = 570.0                # 400 units, 1.6 m, under the eye
VIEW = (-40, -200, 400, 584)

WALL = 1.0                   # the window wall, behind the picture's plane
THICK = 0.22
CEILING = 2.60
CORNER = -0.34               # the side wall on the left, just showing in the far corner
# The window's opening, given by the scene units it is SEEN at.
GLASS = (150, 84, 316, 290)
# A window of the block across with a television on in it, seen at these scene units (x, y, wide, high).
TV = (262, 214, 20, 17)


def at(x: float, y: float, depth: float = 0.0) -> Vector:
    return rig.at(x, y, depth, FLOOR, EYE)


def seen(point):
    return rig.seen(Vector(point), FLOOR, EYE)


LEFT, RIGHT = at(GLASS[0], 0, WALL).x, at(GLASS[2], 0, WALL).x
SILL, HEAD = at(0, GLASS[3], WALL).z, at(0, GLASS[1], WALL).z


def linear(screen) -> tuple:
    """The light that tone() turns into this screen color (0 to 255), so the night outside can be
    painted by eye."""
    want = np.array(screen, dtype=np.float32) / 255
    low, high = np.zeros(3, np.float32), np.full(3, 8.0, np.float32)
    for _ in range(40):
        middle = (low + high) / 2
        under = np.array([tone(np.full((1, 3), middle[i], np.float32))[0, i] for i in range(3)]) < want
        low, high = np.where(under, middle, low), np.where(under, high, middle)
    return tuple(float(v) for v in (low + high) / 2)


# ---- The colors outside, as they look on the screen
OUT = {
    "day": {
        "zenith": (132, 144, 160), "horizon": (176, 180, 184), "cloud": (192, 195, 198),
        "far": (142, 150, 162), "brick": (112, 96, 90), "brick2": (98, 92, 92), "stone": (132, 128, 122),
        "roof": (72, 72, 76), "iron": (58, 58, 62), "pane": (58, 66, 78), "frame": (150, 148, 140),
        "lit": [], "tv": (62, 70, 82),
    },
    "dusk": {
        "zenith": (70, 58, 86), "horizon": (206, 118, 62), "cloud": (150, 84, 82),
        "far": (104, 70, 76), "brick": (70, 44, 42), "brick2": (60, 40, 44), "stone": (96, 68, 58),
        "roof": (40, 30, 36), "iron": (30, 22, 28), "pane": (52, 38, 48), "frame": (92, 66, 58),
        "lit": [(226, 164, 84), (190, 128, 66)], "tv": (116, 146, 184),
    },
    "night": {
        "zenith": (9, 12, 21), "horizon": (40, 33, 38), "cloud": (26, 27, 37),
        "far": (18, 19, 27), "brick": (24, 21, 24), "brick2": (20, 19, 24), "stone": (36, 32, 34),
        "roof": (13, 13, 17), "iron": (9, 9, 12), "pane": (14, 17, 25), "frame": (30, 29, 32),
        "lit": [(222, 160, 78), (178, 120, 58), (206, 176, 118)], "tv": (86, 122, 176),
    },
}


def shown(name: str, screen, mottle: float = 0.0, size: float = 1.5) -> bpy.types.Material:
    """A paint that glows its own color and lights nothing by it."""
    p = rig.Paint(name)
    color = linear(screen)
    tint = color
    if mottle:
        tint = p.ramp(p.noise(size, 6), [(0.35, rig.tint(color, 1 - mottle)), (0.65, rig.tint(color, 1 + mottle))])
    p.set(Base_Color=(0, 0, 0), Specular_IOR_Level=0.0, Emission_Color=tint, Emission_Strength=1.0)
    return p.material


def outside(thing):
    """Something beyond the window: seen, but no light of it falls into the room."""
    thing.visible_diffuse = thing.visible_glossy = thing.visible_shadow = False
    return thing


def sky(c: dict) -> None:
    p = rig.Paint("Sky")
    place = p.node("ShaderNodeSeparateXYZ", {"Vector": p.node("ShaderNodeNewGeometry").outputs["Position"]})
    up = p.node("ShaderNodeMapRange", {"Value": place.outputs["Z"], "From Min": -2.0, "From Max": 16.0}).outputs[0]
    color = p.ramp(up, [(0.05, linear(c["horizon"])), (0.75, linear(c["zenith"]))])
    cloud = p.ramp(p.noise(0.07, 8, (1, 1, 3.2), rough=0.62), [(0.46, (0, 0, 0)), (0.68, (1, 1, 1))])
    color = p.blend(p.node("ShaderNodeMath", {0: cloud, 1: 0.75}, operation="MULTIPLY").outputs[0], color, linear(c["cloud"]))
    p.set(Base_Color=(0, 0, 0), Specular_IOR_Level=0.0, Emission_Color=color, Emission_Strength=1.0)
    outside(rig.box("SkyBack", (-40, 60, -15), (90, 60.2, 45), p.material, 0))


def pane(name: str, x: float, z: float, wide: float, high: float, depth: float, glass, frame, bars=True):
    outside(rig.box(f"{name}F", (x - .05, depth - .06, z - .08), (x + wide + .05, depth - .02, z + high + .06), frame, 0))
    outside(rig.box(f"{name}G", (x, depth - .09, z), (x + wide, depth - .07, z + high), glass, 0))
    if bars:
        outside(rig.box(f"{name}B", (x + wide / 2 - .03, depth - .11, z), (x + wide / 2 + .03, depth - .09, z + high), frame, 0))
        outside(rig.box(f"{name}T", (x, depth - .11, z + high * .52), (x + wide, depth - .09, z + high * .52 + .05), frame, 0))


def street(hour: str) -> None:
    """The sky, the far roofs and the lower block across the road, whose roof is about level with the sill."""
    c = OUT[hour]
    pick = random.Random(11)
    sky(c)
    far = shown("Far", c["far"], 0.05, 0.3)
    x = -14.0
    while x < 44:
        wide, top = pick.uniform(1.6, 4.5), pick.uniform(-1.5, 2.6)
        outside(rig.box("Far", (x, 42, -15), (x + wide, 42.2, top), far, 0))
        if pick.random() < .5:
            outside(rig.box("FarTop", (x + wide * .3, 42, top), (x + wide * .55, 42.2, top + pick.uniform(.3, .9)), far, 0))
        if c["lit"]:
            dim = shown(f"FarLit{int(x * 10)}", tuple(int(v * .5) for v in c["lit"][0]))
            for _ in range(pick.randint(0, 3)):
                wx, wz = x + pick.uniform(.2, wide - .5), top - pick.uniform(.5, 2.5)
                outside(rig.box("FarWin", (wx, 41.9, wz), (wx + .22, 41.95, wz + .32), dim, 0))
        x += wide + pick.uniform(.1, 1.2)

    near = WALL + 18.0                    # the face of the block across
    brick, brick2 = shown("Brick", c["brick"], 0.22, 2.2), shown("Brick2", c["brick2"], 0.20, 2.6)
    stone, roof, iron = shown("Stone", c["stone"], 0.12, 3), shown("Roof", c["roof"], 0.1, 2), shown("Iron", c["iron"])
    glass, frame = shown("Pane", c["pane"], 0.18, 1.2), shown("PaneFrame", c["frame"])
    lit = [shown(f"Lit{n}", color, 0.28, 2.4) for n, color in enumerate(c["lit"])]
    blind = shown("Blindfold", tuple(int(v * .72) for v in c["lit"][0]) if c["lit"] else c["frame"], 0.1, 4)

    def house(left, right, top, paint):
        outside(rig.box("House", (left, near, -14), (right, near + 4, top), paint, 0))
        outside(rig.box("Cornice", (left - .08, near - .18, top - .16), (right + .08, near, top + .06), stone, 0))
        outside(rig.box("Parapet", (left, near - .02, top + .06), (right, near + .3, top + .30), paint, 0))
        outside(rig.box("Coping", (left - .03, near - .08, top + .30), (right + .03, near + .34, top + .37), stone, 0))

    house(-9.0, 1.55, 1.05, brick)
    house(1.55, 6.9, 0.35, brick2)
    house(6.9, 16.0, 1.6, brick)

    # Where the television's window has to be for the camera to see it at TV.
    screen_left, screen_right = at(TV[0], 0, near - .08).x, at(TV[0] + TV[2], 0, near - .08).x
    screen_top, screen_bottom = at(0, TV[1], near - .08).z, at(0, TV[1] + TV[3], near - .08).z
    wide, high = screen_right - screen_left, screen_top - screen_bottom

    n = 0
    for row, z in enumerate((screen_bottom, screen_bottom - 2.0, screen_bottom - 4.0)):
        x = screen_left - 1.45 * 6
        while x < 12:
            n += 1
            is_tv = row == 0 and abs(x - screen_left) < .01
            glow = glass
            if is_tv:
                glow = shown("Tv", c["tv"], 0.3, 3)
            elif lit and pick.random() < (.30 if hour == "night" else .22):
                glow = pick.choice(lit)
            pane(f"W{n}", x, z, wide, high, near, glow, frame)
            if glow is not glass and not is_tv and pick.random() < .6:
                drop = high * pick.uniform(.2, .55)
                outside(rig.box(f"W{n}D", (x, near - .115, z + high - drop), (x + wide, near - .11, z + high), blind, 0))
            elif glow is glass and pick.random() < .35:
                outside(rig.box(f"W{n}D", (x, near - .115, z + high * .6), (x + wide, near - .11, z + high), shown(f"Shade{n}", c["stone"]), 0))
            outside(rig.box(f"W{n}S", (x - .09, near - .14, z - .14), (x + wide + .09, near, z - .07), stone, 0))
            x += 1.45
    # A drain pipe, a water tank on legs, a chimney and somebody's aerials on the roofs.
    outside(rig.box("Drain", (1.47, near - .16, -14), (1.62, near - .04, 1.05), iron, 0))
    for leg in (2.35, 2.95, 3.55):
        outside(rig.box("TankLeg", (leg, near + .6, .35), (leg + .09, near + .7, 1.15), iron, 0))
    outside(room.turned("Tank", (3.0, near + .9, 1.15), [(0, 0), (.72, 0), (.72, 1.05), (.76, 1.07), (0, 1.55)], shown("Tank", c["roof"], 0.3, 5), sides=20))
    for z in (1.4, 1.9):
        outside(room.turned("Hoop", (3.0, near + .9, z), [(.73, 0), (.745, 0), (.745, .05), (.73, .05)], iron, sides=20))
    outside(rig.box("Chimney", (.1, near + .5, 1.3), (.65, near + 1.0, 2.15), brick2, 0))
    outside(rig.box("ChimneyCap", (.04, near + .44, 2.15), (.71, near + 1.06, 2.25), stone, 0))
    for x, z, h in ((-.9, 1.4, 1.5), (4.9, .7, 1.7), (5.5, .7, 1.1)):
        outside(room.rod("Mast", [(x, near + .2, z), (x, near + .2, z + h)], .022, iron))
        for k, half in enumerate((.34, .27, .2)):
            outside(room.rod("Rung", [(x - half, near + .2, z + h - k * .17), (x + half, near + .2, z + h - k * .17)], .014, iron))
    # A wire across the street, sagging.
    outside(room.rod("Wire", [(-4, 9, 2.45), (1.0, 9, 1.95), (7, 9, 2.6)], .012, iron, True))


# ---- The room

def wall_paint() -> bpy.types.Material:
    """The window wall: an old painted plaster, damp under the sill, black in the corner."""
    p = rig.Paint("BedWall")
    color = (0.36, 0.35, 0.30)
    base = p.ramp(p.noise(1.3, 3), [(0.36, rig.tint(color, 0.85)), (0.64, rig.tint(color, 1.05))])
    base = p.blend(1.0, base, p.ramp(p.noise(4.0, 9), [(0.36, (0.80, 0.78, 0.74)), (0.62, (1, 1, 1))]), "MULTIPLY")
    base = p.blend(1.0, base, p.ramp(p.noise(9, 4, (1, 1, 0.05)), [(0.55, (1, 1, 1)), (0.78, (0.74, 0.70, 0.62))]), "MULTIPLY")
    base = room.dirtied(p, base, [
        ((LEFT + .06, WALL, SILL - .14), 0.34, (0.13, 0.11, 0.06), 0.9, (1.5, 1, 0.65)),     # where the sill leaks
        ((RIGHT - .12, WALL, SILL - .20), 0.26, (0.16, 0.12, 0.06), 0.75, (2.0, 1, 0.55)),
        ((CORNER, WALL, 1.95), 0.55, (0.055, 0.060, 0.045), 0.85, (1.4, 1, 0.8)),            # mold, high in the corner
        ((0.10, WALL, 0.40), 0.36, room.GRIME, 0.6, (1, 1, 0.9)),                             # where a head leans
        ((1.66, WALL, 0.34), 0.16, room.GRIME, 0.6, (1, 1, 0.8)),                             # round the outlet
        ((1.78, WALL, 1.75), 0.42, (0.24, 0.18, 0.09), 0.5, (1.4, 1, 0.8)),
    ])
    base = room.specks(p, base, (0.09, 0.07, 0.045), 55, 0.738)
    p.set(Base_Color=base, Roughness=0.78, Specular_IOR_Level=0.25)
    p.bump(p.blend(0.3, p.noise(360, 2), p.noise(8, 5)), 0.45, 0.004)
    return p.material


def shell(paint) -> None:
    floor = rig.boards("Floor", (0.14, 0.095, 0.062), 0.12)
    rig.box("Floor", (-2.4, -4.4, -.05), (3.4, WALL + THICK, 0), floor, 0)
    rig.box("WallUnder", (CORNER - .1, WALL, 0), (3.4, WALL + THICK, SILL), paint, 0)
    rig.box("WallOver", (CORNER - .1, WALL, HEAD), (3.4, WALL + THICK, CEILING), paint, 0)
    rig.box("WallWest", (CORNER - .1, WALL, SILL), (LEFT, WALL + THICK, HEAD), paint, 0)
    rig.box("WallEast", (RIGHT, WALL, SILL), (3.4, WALL + THICK, HEAD), paint, 0)
    rig.box("SideWall", (CORNER - .1, -4.4, 0), (CORNER, WALL, CEILING), paint, 0)
    rig.box("FarSide", (3.4, -4.4, 0), (3.5, WALL, CEILING), paint, 0)
    rig.box("Behind", (-2.4, -4.5, 0), (3.5, -4.4, CEILING), paint, 0)
    rig.box("Ceiling", (-2.4, -4.4, CEILING), (3.5, WALL + THICK, CEILING + .1), rig.plaster("Ceiling", (0.5, 0.48, 0.43), 0.3), 0)
    skirt = room.aged("Skirting", (0.27, 0.24, 0.18), 0.5, chips=(0.08, 0.055, 0.035), chip_over=0.64)
    rig.box("Skirt", (CORNER, WALL - .016, 0), (3.4, WALL, .085), skirt, .004)
    rig.box("SkirtSide", (CORNER, -1.5, 0), (CORNER + .016, WALL, .085), skirt, .004)


def window() -> None:
    """A wooden sash in the depth of the wall, its paint coming off, the blind stuck at the top."""
    wood = room.aged("Sash", (0.42, 0.40, 0.33), 0.5, chips=(0.12, 0.075, 0.04), chip_over=0.60, cloud=0.35)
    metal = rig.metal("Latch", (.25, .2, .12), .45)
    back = WALL + .13
    for name, low, high in (
        ("FrameL", (LEFT, back, SILL), (LEFT + .05, back + .06, HEAD)),
        ("FrameR", (RIGHT - .05, back, SILL), (RIGHT, back + .06, HEAD)),
        ("FrameT", (LEFT, back, HEAD - .055), (RIGHT, back + .06, HEAD)),
        ("FrameB", (LEFT, back, SILL), (RIGHT, back + .06, SILL + .07)),
        ("Meet", (LEFT + .05, back - .015, SILL + (HEAD - SILL) * .50), (RIGHT - .05, back + .045, SILL + (HEAD - SILL) * .50 + .055)),
        ("Mullion", ((LEFT + RIGHT) / 2 - .016, back + .012, SILL + .07), ((LEFT + RIGHT) / 2 + .016, back + .045, HEAD - .055)),
    ):
        rig.box(name, low, high, wood, .004)
    rig.box("Latch", ((LEFT + RIGHT) / 2 - .035, back - .03, SILL + (HEAD - SILL) * .50 + .05), ((LEFT + RIGHT) / 2 + .035, back - .005, SILL + (HEAD - SILL) * .50 + .07), metal, .004)
    rig.box("SillBoard", (LEFT - .06, WALL - .06, SILL - .04), (RIGHT + .06, back + .02, SILL), wood, .008)
    rig.box("Apron", (LEFT - .02, WALL - .02, SILL - .10), (RIGHT + .02, WALL, SILL - .04), wood, .004)

    slat = rig.plastic("Slat", (.17, .155, .12), .75)
    cord = rig.plastic("BlindCord", (.20, .18, .14), .8)
    z = HEAD - .02
    for n in range(7):                                  # the bunch at the top
        rig.box(f"Bunch{n}", (LEFT + .012, WALL + .05, z - .016), (RIGHT - .012, WALL + .10, z - .006), slat, .002)
        z -= .019
    pick = random.Random(5)
    for n, (drop, lean) in enumerate(((0.00, 0.6), (0.040, 1.4), (0.085, 4.0))):   # and what hangs crooked under it
        room.slab(f"Loose{n}", ((LEFT + RIGHT) / 2, WALL + .075, z - drop - .02), (RIGHT - LEFT - .03, .045, .004), slat,
                  (pick.uniform(-25, 25), lean, 0))
    room.rod("Cord", [(RIGHT - .13, WALL + .045, z), (RIGHT - .125, WALL + .04, z - .42), (RIGHT - .14, WALL + .035, z - .62)], .0022, cord, True)
    room.turned("Tassel", (RIGHT - .14, WALL + .035, z - .665), [(0, 0), (.008, .005), (.006, .04), (0, .045)], cord)

    # A curtain nobody has washed, pushed to the left side of its rod.
    cloth = rig.fabric("Curtain", (0.060, 0.052, 0.048))
    room.rod("CurtainRod", [(LEFT - .22, WALL - .07, HEAD + .085), (RIGHT + .14, WALL - .07, HEAD + .085)], .011, rig.metal("Rod", (.12, .1, .08), .5))
    for x in (LEFT - .22, RIGHT + .14):
        room.turned("Finial", (x, WALL - .07, HEAD + .062), [(0, 0), (.022, .012), (.026, .024), (.016, .042), (0, .048)], rig.metal("Finial", (.14, .11, .08), .45))
    drape("Curtain", LEFT - .20, LEFT + .085, WALL - .07, HEAD + .085, 0.66, cloth)

    # What got left on the sill: a bottle, a can of nothing much, a plant that gave up.
    bottle = rig.plastic("BottleBrown", (0.070, 0.035, 0.010), 0.15)
    room.turned("Bottle", (LEFT + .19, WALL + .03, SILL), [(0, 0), (.033, .004), (.034, .12), (.014, .16), (.013, .215), (.016, .22), (0, .222)], bottle)
    room.turned("Can", (RIGHT - .26, WALL + .015, SILL), [(0, 0), (.028, 0), (.031, .006), (.031, .10), (.027, .108), (0, .104)], rig.metal("Tin", (.35, .33, .30), .38))
    clay = room.aged("Clay", (0.23, 0.085, 0.04), 0.8, cloud=0.35)
    pot = (RIGHT - .14, WALL + .02, SILL)
    room.turned("Pot", pot, [(0, 0), (.034, 0), (.048, .075), (.054, .078), (.052, .09), (.044, .088), (0, .074)], clay)
    dead = rig.plastic("DeadStem", (0.085, 0.060, 0.025), 0.9)
    for n in range(6):
        a, lean = pick.uniform(0, 6.3), pick.uniform(.02, .07)
        top = pick.uniform(.11, .19)
        room.rod(f"Stem{n}", [(pot[0], pot[1], pot[2] + .07), (pot[0] + math.cos(a) * lean * .5, pot[1] + math.sin(a) * lean * .3, pot[2] + top),
                              (pot[0] + math.cos(a) * lean, pot[1] + math.sin(a) * lean * .5, pot[2] + top - pick.uniform(0, .06))], .0024, dead, True)


def mesh_of(name: str, points, faces, paint, smooth: bool = True):
    mesh = bpy.data.meshes.new(name); mesh.from_pydata([tuple(p) for p in points], [], faces); mesh.update()
    thing = bpy.data.objects.new(name, mesh); bpy.context.scene.collection.objects.link(thing)
    mesh.materials.append(paint)
    if smooth:
        for polygon in mesh.polygons:
            polygon.use_smooth = True
    return thing


def grid(nu: int, nv: int):
    return [(j * (nu + 1) + i, j * (nu + 1) + i + 1, (j + 1) * (nu + 1) + i + 1, (j + 1) * (nu + 1) + i) for j in range(nv) for i in range(nu)]


def drape(name: str, left: float, right: float, depth: float, top: float, low: float, paint):
    """A curtain gathered on its rod: deep folds that spread as they fall."""
    across, down = 80, 40
    points = []
    for j in range(down + 1):
        v = j / down
        for i in range(across + 1):
            u = i / across
            fold = math.sin(u * math.pi * 9 + math.sin(v * 3.1) * .7) * (.020 + .016 * v) + math.sin(u * math.pi * 23) * .004
            spread = (u - .5) * (right - left) * (1 + .14 * math.sin(math.pi * v) + .10 * v)
            points.append(((left + right) / 2 + spread, depth + fold, top - (top - low) * v + .012 * math.sin(u * 17) * v))
    thing = mesh_of(name, points, grid(across, down), paint)
    thing.modifiers.new("Thick", "SOLIDIFY").thickness = .006
    return thing


# ---- The bed

MATTRESS = {"left": -0.30, "right": 1.36, "front": 0.20, "back": 0.89, "top": 0.20}


def ticking() -> bpy.types.Material:
    """Striped mattress ticking, yellowed, with the history of everybody who had it before."""
    p = rig.Paint("Ticking")
    place = p.node("ShaderNodeSeparateXYZ", {"Vector": p.node("ShaderNodeNewGeometry").outputs["Position"]})
    share = p.node("ShaderNodeMath", {0: place.outputs["X"], 1: 0.052}, operation="DIVIDE").outputs[0]
    inside = p.node("ShaderNodeMath", {0: share}, operation="FRACT").outputs[0]
    color = (0.44, 0.40, 0.30)
    stripe = p.ramp(inside, [(0.0, color), (0.55, color), (0.58, (0.12, 0.14, 0.18)), (0.72, (0.12, 0.14, 0.18)), (0.75, color), (0.84, (0.20, 0.20, 0.22)), (0.88, color)])
    base = p.blend(1.0, stripe, p.ramp(p.noise(7, 8), [(0.36, (0.74, 0.70, 0.60)), (0.64, (1, 1, 1))]), "MULTIPLY")
    base = room.dirtied(p, base, [
        ((0.22, 0.22, 0.13), 0.20, (0.20, 0.13, 0.05), 0.8, (1, 1, 1.2)),
        ((1.18, 0.22, 0.02), 0.34, (0.09, 0.065, 0.035), 0.75, (0.8, 1, 1.6)),
        ((0.60, 0.22, 0.0), 0.60, (0.11, 0.085, 0.05), 0.6, (0.5, 1, 3.0)),
        ((-0.06, 0.55, 0.2), 0.32, (0.22, 0.15, 0.06), 0.7, (1, 1, 1)),
    ])
    p.set(Base_Color=base, Roughness=0.88, Sheen_Weight=0.35)
    p.bump(p.blend(0.35, p.noise(520, 2), p.noise(16, 4)), 0.55, 0.005)
    return p.material


def mattress():
    m = MATTRESS
    cloth = ticking()
    body = rig.box("Mattress", (m["left"], m["front"], 0.004), (m["right"], m["back"], m["top"]), cloth, .045)
    cord = rig.fabric("Piping", (0.16, 0.145, 0.11))
    for z in (m["top"] - .014, .030):
        room.rod("Piping", [(m["left"] + .03, m["front"] - .001, z), (m["right"] - .045, m["front"] - .001, z),
                            (m["right"] - .012, m["front"] + .012, z), (m["right"] - .001, m["front"] + .045, z), (m["right"] - .001, m["back"] - .04, z)], .0055, cord)
    eye, hole = rig.metal("Eyelet", (.3, .26, .18), .5), rig.plastic("Hole", (.01, .008, .006), .9)
    for x in (.30, .36, .98, 1.04):
        for name, radius, out_, paint in (("Ring", .011, .002, eye), ("In", .0065, .003, hole)):
            room.turned(name, (x, m["front"] - out_, .10), [(0, 0), (radius, 0), (radius, .002), (0, .002)], paint, (90, 0, 0), 16)
    return body


def blanket(under) -> None:
    """A thin gray-blue blanket, dropped over the mattress and turned back, left to fall as cloth does."""
    scene = bpy.context.scene
    nu, nv = 96, 70
    fold, left, right, near_, far_ = 0.17, 0.47, 1.44, 0.075, 0.93
    pick = random.Random(23)
    waves = [(pick.uniform(3, 11), pick.uniform(3, 11), pick.uniform(0, 6.3), pick.uniform(.004, .014)) for _ in range(7)]
    points = []
    for j in range(nv + 1):
        v = j / nv
        for i in range(nu + 1):
            s = i / nu * (right - left + fold)          # how far along the cloth, from the edge turned back
            y = near_ + (far_ - near_) * v
            slant = 0.13 * (1 - v)                      # pulled back further at the near side
            if s < fold:
                x, z = left + slant + (fold - s), .30
            else:
                x, z = left + slant + (s - fold) * (1 - slant / (right - left)), .262
            z += sum(a * math.sin(fx * x * 2 + fy * y * 3 + ph) for fx, fy, ph, a in waves)
            if fold - .012 < s < fold + .012:
                z = .285
            points.append((x, y + .020 * math.sin(x * 9 + v * 4), z))
    cloth = rig.fabric("Blanket", (0.050, 0.072, 0.105))
    pale = rig.fabric("BlanketUnder", (0.135, 0.165, 0.205))
    thing = mesh_of("Blanket", points, grid(nu, nv), cloth)
    thing.data.materials.append(pale)
    for polygon in thing.data.polygons:
        i = polygon.index % nu
        if (i + .5) / nu * (right - left + fold) < fold:
            polygon.material_index = 1

    for solid in (under, bpy.data.objects["Floor"]):
        solid.modifiers.new("Catch", "COLLISION")
        solid.collision.thickness_outer = .006
        solid.collision.cloth_friction = 12
    sim = thing.modifiers.new("Cloth", "CLOTH")
    s = sim.settings
    s.quality, s.mass, s.air_damping = 7, 0.35, 2.5
    s.tension_stiffness = s.compression_stiffness = 12
    s.shear_stiffness, s.bending_stiffness = 6, 0.25
    c = sim.collision_settings
    c.use_self_collision, c.self_distance_min, c.distance_min, c.collision_quality = True, .004, .006, 3
    scene.frame_start, scene.frame_end = 1, 55
    sim.point_cache.frame_start, sim.point_cache.frame_end = 1, 55
    for n in range(1, 56):
        scene.frame_set(n)
    bpy.context.view_layer.objects.active = thing
    bpy.ops.object.modifier_apply(modifier="Cloth")
    thick = thing.modifiers.new("Thick", "SOLIDIFY"); thick.thickness, thick.offset = .010, 1
    smooth = thing.modifiers.new("Smooth", "SUBSURF"); smooth.levels = smooth.render_levels = 1


def pillow() -> None:
    """A flat, lumpy pillow in a case that was white once, with the dent still in it."""
    n = 44
    half_w, half_d, high = 0.225, 0.235, 0.066
    centre = Vector((0.085, 0.56, MATTRESS["top"] + .050))
    pick = random.Random(41)
    waves = [(pick.uniform(4, 13), pick.uniform(4, 13), pick.uniform(0, 6.3), pick.uniform(.0008, .0028)) for _ in range(8)]
    points = []
    for side in (1, -1):
        for j in range(n + 1):
            v = j / n * 2 - 1
            for i in range(n + 1):
                u = i / n * 2 - 1
                full = max(0.0, (1 - abs(u) ** 4.2) * (1 - abs(v) ** 4.2)) ** .50
                dent = .30 * math.exp(-(((u - .12) / .48) ** 2 + (v / .42) ** 2))
                crease = sum(a * math.sin(fx * u + fy * v + ph) for fx, fy, ph, a in waves) * min(1, full * 2)
                z = (high * full * (1 - dent) + crease) if side > 0 else -high * .55 * full
                points.append(centre + Vector((half_w * u * (1 - .10 * v * v), half_d * v * (1 - .10 * u * u), z)))
    faces = grid(n, n)
    second = (n + 1) * (n + 1)
    faces += [tuple(reversed([p + second for p in f])) for f in grid(n, n)]
    p = rig.Paint("Case")
    color = (0.50, 0.47, 0.39)
    base = p.ramp(p.noise(9, 8), [(0.36, rig.tint(color, 0.74)), (0.62, color)])
    base = room.dirtied(p, base, [((centre.x + .03, centre.y - .03, centre.z + .05), 0.15, (0.24, 0.17, 0.08), 0.8, (1, 1, 1))])
    p.set(Base_Color=base, Roughness=0.9, Sheen_Weight=0.35)
    p.bump(p.blend(0.4, p.noise(420, 2), p.noise(28, 5)), 0.5, 0.004)
    thing = mesh_of("Pillow", points, faces, p.material)
    seam = [points[i] for i in range(n + 1)]
    room.rod("Seam", [(q.x, q.y, centre.z) for q in seam], .003, rig.fabric("CaseSeam", (0.30, 0.28, 0.22)))
    return thing


def radiator() -> None:
    """Cast iron under the window, painted over so many times it has gone soft, and rusting at the feet."""
    iron = room.aged("Radiator", (0.34, 0.32, 0.25), 0.42, [((1.0, WALL, .12), .5, room.RUST, .9, (0.4, 1, 1.4))],
                     chips=(0.13, 0.055, 0.02), chip_over=0.63, cloud=0.35)
    x0, x1 = 0.74, 1.34
    count = 9
    for n in range(count):
        x = x0 + (x1 - x0) * n / (count - 1)
        rig.box(f"Fin{n}", (x - .024, WALL - .095, .11), (x + .024, WALL - .025, .66), iron, .022)
    for z in (.16, .60):
        room.rod("Header", [(x0 - .02, WALL - .06, z), (x1 + .02, WALL - .06, z)], .022, iron)
    for x in (x0, x1):
        rig.box("Foot", (x - .018, WALL - .085, 0), (x + .018, WALL - .035, .12), iron, .006)
    pipe = room.aged("Pipe", (0.20, 0.13, 0.08), 0.45, chips=(0.09, 0.045, 0.02), chip_over=0.6)
    room.rod("Riser", [(x1 + .02, WALL - .06, .16), (x1 + .10, WALL - .05, .15), (x1 + .11, WALL - .05, 0)], .016, pipe)
    room.turned("Valve", (x1 + .075, WALL - .065, .155), [(0, 0), (.026, 0), (.028, .02), (0, .028)], pipe, (90, 0, 0), 16)


def wall_things() -> None:
    dark = rig.plastic("Cord", (0.012, 0.012, 0.014), 0.55)
    paints = {"Graybox_Paint": rig.plastic("OutletPaint", (0.46, 0.43, 0.33), .45), "Graybox_Label": rig.plastic("OutletFace", (0.34, 0.31, 0.23), .5),
              "Graybox_Dark": dark}
    plug = (1.60, WALL, 0.34)
    rig.model("Environment/Studio/SM_Outlet.glb", plug, paints, scale=1.15)
    rig.box("Plug", (plug[0] - .018, WALL - .048, plug[2] - .035), (plug[0] + .018, WALL - .008, plug[2] + .005), dark, .006)
    room.rod("LampCord", [(plug[0], WALL - .035, plug[2] - .03), (plug[0] + .005, WALL - .04, .16), (plug[0] + .06, WALL - .06, .02),
                          (plug[0] + .28, WALL - .10, .008), (plug[0] + .55, WALL - .03, .008), (3.0, WALL - .03, .008)], .006, dark, True)

    # A poster from whoever was here before, faded, one corner fallen.
    paper = rig.Paint("Poster")
    place = paper.node("ShaderNodeSeparateXYZ", {"Vector": paper.node("ShaderNodeNewGeometry").outputs["Position"]})
    low, high = 1.00, 1.52
    share = paper.node("ShaderNodeMapRange", {"Value": place.outputs["Z"], "From Min": low, "From Max": high}).outputs[0]
    art = paper.ramp(share, [(0.0, (0.22, 0.17, 0.11)), (0.18, (0.22, 0.17, 0.11)), (0.19, (0.075, 0.095, 0.12)), (0.48, (0.13, 0.12, 0.13)),
                             (0.72, (0.30, 0.13, 0.07)), (0.82, (0.30, 0.13, 0.07)), (0.83, (0.30, 0.25, 0.17))])
    art = paper.blend(1.0, art, paper.ramp(paper.noise(14, 8), [(0.34, (0.7, 0.68, 0.62)), (0.66, (1.05, 1.05, 1.05))]), "MULTIPLY")
    paper.set(Base_Color=art, Roughness=0.8)
    paper.bump(paper.noise(26, 4), 0.6, 0.008)
    n = 24
    x0, x1 = -0.09, 0.29
    points = []
    for j in range(n + 1):
        v = j / n
        for i in range(n + 1):
            u = i / n
            curl = max(0.0, (u + v - 1.62)) ** 2            # the top right corner has come off the wall
            points.append((x0 + (x1 - x0) * u - curl * .25, WALL - .004 - curl * .55, low + (high - low) * v - curl * .42 + .006 * (u - .5)))
    mesh_of("Poster", points, grid(n, n), paper.material)
    moon = rig.plastic("PosterMoon", (0.34, 0.29, 0.19), .8)
    room.turned("Moon", (0.07, WALL - .006, 1.29), [(0, 0), (.062, 0), (.062, .001), (0, .001)], moon, (90, 0, 0), 32)
    tape = rig.plastic("Tape", (0.34, 0.27, 0.12), .25)
    for where, turn in (((x0 + .012, WALL - .007, high - .012), 40), ((x0 + .014, WALL - .007, low + .014), -38), ((x1 - .012, WALL - .007, low + .012), 42)):
        room.slab("Tape", where, (.06, .002, .022), tape, (0, turn, 0))

    # A plank on two brackets for the few things that have a place.
    wood = room.aged("ShelfWood", (0.13, 0.082, 0.045), 0.6, chips=(0.28, 0.20, 0.12), chip_over=0.68, cloud=0.45)
    iron = rig.metal("Bracket", (.06, .055, .05), .55)
    z = 0.66
    rig.box("Shelf", (-0.14, WALL - .135, z), (0.36, WALL, z + .022), wood, .004)
    for x in (-0.09, 0.30):
        room.rod("Bracket", [(x, WALL - .005, z - .10), (x, WALL - .11, z)], .006, iron)
        room.rod("BracketBack", [(x, WALL - .006, z), (x, WALL - .006, z - .11)], .006, iron)
    top = z + .022
    radio = {"Graybox_Wood": rig.plastic("RadioCase", (0.095, 0.045, 0.022), .35), "Graybox_Dark": dark,
             "Graybox_Metal": rig.metal("RadioTrim"), "Graybox_Emitter": rig.plastic("RadioDial", (0.42, 0.33, 0.16), .3)}
    rig.model("Environment/Studio/SM_Radio.glb", (0.04, WALL - .07, top), radio, scale=0.78)
    room.turned("Mug", (0.24, WALL - .075, top), [(0, 0), (.030, 0), (.034, .078), (.036, .080), (.030, .079), (.028, .02)], rig.plastic("MugRed", (0.19, 0.035, 0.022), .3))
    room.rod("Handle", [(0.272, WALL - .075, top + .062), (0.297, WALL - .075, top + .05), (0.296, WALL - .075, top + .027), (0.270, WALL - .075, top + .018)], .0055,
             rig.plastic("MugRedH", (0.19, 0.035, 0.022), .3), True)
    wax = rig.plastic("Wax", (0.50, 0.44, 0.30), .5)
    room.turned("Stub", (0.325, WALL - .06, top), [(0, 0), (.022, .001), (.018, .008), (.015, .04), (.010, .044), (0, .040)], wax)
    room.rod("Wick", [(0.325, WALL - .06, top + .04), (0.327, WALL - .061, top + .055)], .0015, dark)


def floor_things() -> None:
    """What lies on the boards in front of the mattress."""
    pick = random.Random(17)
    crock = rig.plastic("CrockBlue", (0.075, 0.10, 0.13), .25)
    where = (0.10, 0.075, 0.0)
    room.turned("FloorMug", where, [(0, 0), (.035, 0), (.040, .09), (.043, .093), (.036, .091), (.033, .014), (0, .012)], crock)
    room.rod("FloorHandle", [(where[0] - .038, where[1], .072), (where[0] - .068, where[1], .058), (where[0] - .066, where[1], .030), (where[0] - .037, where[1], .020)], .0065, crock, True)
    cup = rig.plastic("Cup", (0.48, 0.43, 0.31), .55)
    room.turned("Noodles", (0.27, 0.05, 0.0), [(0, 0), (.032, 0), (.047, .085), (.051, .088), (.045, .086), (.031, .014), (0, .012)], cup)
    room.turned("Band", (0.27, 0.05, .024), [(.036, 0), (.0445, .04)], rig.plastic("CupBand", (0.28, 0.05, 0.02), .5))
    room.rod("Fork", [(0.268, 0.05, .03), (0.30, 0.035, .10), (0.318, 0.026, .135)], .0035, rig.plastic("Fork", (0.42, 0.42, 0.40), .3), True)
    # A shoe box with its lid off, leaning against it.
    card = {"Graybox_Cardboard": rig.cardboard("ShoeBox", (0.25, 0.16, 0.085)), "Graybox_Label": rig.plastic("ShoeLabel", (0.42, 0.40, 0.33), .6)}
    room.put("SM_ShoeBox.glb", (1.17, 0.055, 0), card, (0, 0, -14))
    room.put("SM_ShoeBox_Lid.glb", (1.02, 0.030, .050), {"Graybox_Cardboard": rig.cardboard("ShoeLid", (0.12, 0.05, 0.035))}, (6, 38, -10))
    # A phone charger's cable, going nowhere now.
    cable = rig.plastic("Charger", (0.30, 0.30, 0.28), .4)
    room.rod("ChargerCable", [(0.46, 0.20, .012), (0.50, 0.09, .006), (0.62, 0.05, .006), (0.70, 0.11, .006), (0.62, 0.135, .006), (0.58, 0.07, .007), (0.72, 0.02, .006), (0.86, 0.055, .006)], .0035, cable, True)
    rig.box("ChargerHead", (0.85, 0.043, .002), (0.885, 0.072, .024), cable, .005)
    # Bottle caps and crumbs.
    cap = rig.metal("Cap", (.45, .36, .14), .35)
    for x, y in ((0.93, 0.02), (0.40, -0.01)):
        room.turned("Cap", (x, y, 0), [(0, .004), (.012, .006), (.016, 0)], cap, (pick.uniform(-6, 6), pick.uniform(-6, 6), 0), 18)
    crumb = rig.cardboard("Crumb", (0.30, 0.22, 0.12))
    for n in range(40):
        x, y = pick.uniform(-.1, 1.45), pick.uniform(-.06, .17)
        room.slab(f"Crumb{n}", (x, y, .002), (pick.uniform(.003, .009), pick.uniform(.003, .007), .003), crumb, (0, 0, pick.uniform(0, 180)), 0)
    room.crumpled("Ball", (0.80, 0.11, .026), (.028, .022, .013), rig.cardboard("Receipt", (0.34, 0.32, 0.27)), 9)


# ---- Light

BULB = (2.15, -1.75, 2.30)       # the one bare bulb, over your right shoulder
LAMPPOST = (2.2, WALL + 4.6, 7.2)


def lights() -> dict:
    mid = ((LEFT + RIGHT) / 2, WALL, (SILL + HEAD) / 2)
    return {
        "sky": None,
        "window": rig.area("Window", (mid[0], WALL + THICK + .06, mid[2] + .08), (mid[0] - .2, -0.1, 0.0), (0.9, 1.1), 135, (1, 1, 1), 160),
        "bulb": rig.ball("Bulb", BULB, .03, 58, (1, 1, 1)),
        "street": room.spot("Street", LAMPPOST, (mid[0] - .12, WALL, mid[2] - .20), 2400, .14, 16),
    }


def build(hour: str, cloth: bool = True):
    shell(wall_paint())
    window()
    body = mattress()
    if cloth:
        blanket(body)
    pillow()
    radiator()
    wall_things()
    floor_things()
    street(hour)


def truth(out: Path, draft: bool, hour: str, pixels: float = PER):
    rig.start(samples=20 if draft else 144)
    build(hour)
    named = lights()
    room.color(named, hour)
    rig.frame(*VIEW, pixels, FLOOR, EYE)
    return rig.shoot(out / f"truth-{hour}")


def pictures(out: Path, draft: bool, hours=HOURS) -> None:
    """bed-day.webp, bed-dusk.webp, bed-night.webp and the list of them, bed-room.js. A draft stays in `out`."""
    from PIL import Image
    web = out if draft else WEB
    grain = np.random.default_rng(7)
    for hour in hours:
        light = truth(out, draft, hour)
        colors = tone(light[..., :3], EXPOSE[hour]) * 255
        colors = np.clip(colors + grain.uniform(0, 1, colors.shape), 0, 255).astype(np.uint8)
        Image.fromarray(colors, "RGB").save(web / f"bed-{hour}.webp", quality=QUALITY, method=6)
        print("MADE", web / f"bed-{hour}.webp", flush=True)
    left, top, right, bottom = VIEW
    listing = {"view": [left, top, right - left, bottom - top], "per": PER, "size": [(right - left) * PER, (bottom - top) * PER],
               "hours": {hour: f"bed-{hour}.webp" for hour in HOURS},
               "glass": [GLASS[0], GLASS[1], GLASS[2] - GLASS[0], GLASS[3] - GLASS[1]], "tv": list(TV)}
    made = "// Made by Tools/browser-art/bed.py. Don't change it by hand: change the script and run it again\n// (Tools/browser-art/README.md).\n"
    (web / "bed-room.js").write_text(made + "export default " + json.dumps(listing, separators=(",", ":")) + ";\n")


if __name__ == "__main__":
    out = Path(sys.argv[1]).resolve(); out.mkdir(parents=True, exist_ok=True)
    draft = "draft" in sys.argv
    for word in sys.argv[2:]:
        if word.startswith("threads="):
            rig.THREADS = int(word.split("=")[1])
    hours = [a for a in sys.argv[2:] if a in HOURS] or HOURS
    pictures(out, draft, hours)
