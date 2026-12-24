"""The table, where the work happens: the phone, the scale, the trays of buds and the sealed bags,
with the fridge and the kitchenette behind it. Renders the room and the bare table whole, once for
each hour, as the game shows them.

Nothing in this room's light ever moves: it only changes with the hour. So unlike the closet, whose
lamp slides and whose door swings, the table needs no mixing in the game. Three finished pictures
are faded into each other, and that is all a phone has to do.

The camera stands where the player does: on the window side of the table, a grown person's height
up, looking level. The picture is everything below its eye line, so the table top lies open in
front of you and the fridge behind it stands straight. The window is behind your right shoulder,
with its blinds down, and the bare bulb hangs over the table's far edge (docs/level/studio-layout.md
has the real room; the kitchenette is pulled close here, as the old drawing had it).

Every loose thing stands where Tools/prototype/web/table.js puts it (SPOTS), so the places you tap
fit the picture. table_things.py renders those; this file renders what never moves.

    ~/bl/bin/python Tools/browser-art/table.py ~/art/table                 the three pictures and their list, into the game
    ~/bl/bin/python Tools/browser-art/table.py ~/art/table draft           the same, quick and grainy
    ~/bl/bin/python Tools/browser-art/table.py ~/art/table draft look      a small look at all three hours, with a block for each loose thing

Add threads=4 when nothing else is rendering (two renders fit side by side at the usual 2).
"""

import json
import math
import random
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import bpy
import rig
from mathutils import Euler, Matrix, Vector

U = rig.UNIT
WEB = Path(__file__).resolve().parents[1] / "prototype" / "web" / "pictures"
HOURS = ("day", "dusk", "night")    # the hours of roomlight.js
PER = 2                              # pixels to a scene unit in the room's pictures
QUALITY = 88

# ---- Where the camera stands and where the table is. Scene units are what the game counts in
# (360 by 580 to a place, 4 mm each on the picture's own plane); everything else is meters, with x to
# the right, y away from the camera (0 is the picture's plane, the camera is at -rig.DISTANCE) and z up.

EYE = (180.0, 50.0)          # the scene point straight ahead of the camera: its eye line runs along the top of the stage
FLOOR = 450.0                # where the floor would meet the picture's plane: 400 units, 1.6 m, under the eye
HEIGHT = (FLOOR - EYE[1]) * U
VIEW = (-40, -200, 400, 584)  # the box every place is rendered to (closet.py has the same)

TOP = 0.74                   # the table top, above the floor
BACK, FRONT = -0.72, -1.48   # its far edge and its near edge: seen at 347 and at 548 scene units down
LEFT, RIGHT = 0.12, 1.32     # 120 cm wide, as in the real room; its ends are just off a phone's screen
WALL = 1.30                  # the kitchenette wall, behind the picture's plane
CEILING = 2.60
# The fridge stands against that wall, left of the counter. Its doors' outer face is this plane, and
# Pruitt's note hangs on it (table_things.py), so whatever fridge stands here keeps its doors on it.
FRIDGE = {"left": -0.27, "right": 0.38, "front": WALL - 0.62, "top": 1.70}

# Where each loose thing stands on the table: the scene point of the middle of its foot, the same
# numbers as the translate() of its drawing in table.js. Change one and change the other.
SPOTS = {
    "can": (48, 412), "baggies": (118, 400), "tray": (276, 412), "jar": (336, 402),
    "scale": (222, 462), "scissors": (322, 452), "phone": (84, 492), "bag": (170, 528),
}
TRAY_STEP = (-46, -12)       # each older tray stands this much further back and to the left
BAG_STEP = 52                # from one pile of bags to the next, along the table's near edge


def at(x: float, y: float, depth: float = 0.0) -> Vector:
    """A point given by where it is SEEN: scene units, `depth` meters behind the picture's plane."""
    return rig.at(x, y, depth, FLOOR, EYE)


def seen(point):
    """Where the camera sees a point of the set, in scene units."""
    return rig.seen(Vector(point), FLOOR, EYE)


def on_table(x: float, y: float, lift: float = 0.0) -> Vector:
    """The point of the table top (or `lift` meters above it) that the camera sees at scene (x, y)."""
    reach = rig.DISTANCE * (HEIGHT - TOP - lift) / ((y - EYE[1]) * U)     # meters from the camera
    return Vector(((EYE[0] + (x - EYE[0]) * reach / rig.DISTANCE) * U, reach - rig.DISTANCE, TOP + lift))


def frame(box=VIEW, pixels: float = 2) -> None:
    rig.frame(*box, pixels, FLOOR, EYE)


# ---- The set

def shell() -> dict:
    """What gives the room its light and its shadows: floor, walls, ceiling and the bare table.
    table_things.py renders a loose thing on this alone. Returns the paints it used, by name."""
    wall = kitchen_wall()
    floor = rig.boards("Floor", (0.17, 0.115, 0.075))
    ceiling = rig.plaster("Ceiling", (0.55, 0.53, 0.48), 0.2)
    top = table_top()
    under = aged("TableLegs", (0.055, 0.040, 0.028), 0.95, cloud=0.4)
    edge = aged("TableEdge", (0.115, 0.078, 0.048), 0.6, [((0.55, FRONT, TOP - .016), 0.20, (0.34, 0.25, 0.16), 0.7, (0.55, 1, 1))],
                chips=(0.36, 0.27, 0.17), chip_over=0.70, cloud=0.45)
    rig.box("Floor", (-3.4, -4.4, -.05), (4.4, WALL + .1, 0), floor, 0)
    rig.box("WallBack", (-3.4, WALL, 0), (4.4, WALL + .1, CEILING), wall, 0)
    rig.box("WallLeft", (-3.5, -4.4, 0), (-3.4, WALL, CEILING), wall, 0)
    rig.box("WallRight", (4.4, -4.4, 0), (4.5, WALL, CEILING), wall, 0)
    rig.box("Ceiling", (-3.5, -4.4, CEILING), (4.5, WALL + .1, CEILING + .1), ceiling, 0)
    # The table: a top with a worn edge on four square legs and a rail under it.
    rig.box("TableTop", (LEFT, FRONT, TOP - .032), (RIGHT, BACK, TOP), top, .004)
    rig.box("TableEdge", (LEFT + .004, FRONT - .0015, TOP - .030), (RIGHT - .004, FRONT + .002, TOP - .0035), edge, .001)
    rig.box("TableRail", (LEFT + .05, FRONT + .05, TOP - .11), (RIGHT - .05, BACK - .05, TOP - .032), under, .002)
    for name, x, y in (("A", LEFT + .04, FRONT + .04), ("B", RIGHT - .09, FRONT + .04), ("C", LEFT + .04, BACK - .09), ("D", RIGHT - .09, BACK - .09)):
        rig.box(f"TableLeg{name}", (x, y, 0), (x + .05, y + .05, TOP - .032), under, .003)
    return {"wall": wall, "floor": floor, "top": top}


def blinds() -> None:
    """The window behind your right shoulder, with its slats down. Nothing of it is ever seen: only
    what it does to the light, which is to lay soft bands across the table and up the fridge."""
    dark = rig.plastic("Blind", (.02, .02, .02), .9)
    y = -4.40
    x0, x1, z0, z1 = WINDOW[0] - .6, WINDOW[0] + .6, 0.9, 2.1
    rig.box("Sill", (-3.4, y, 0), (4.4, y + .02, z0), dark, 0)
    rig.box("Head", (-3.4, y, z1), (4.4, y + .02, CEILING), dark, 0)
    rig.box("JambL", (-3.4, y, z0), (x0, y + .02, z1), dark, 0)
    rig.box("JambR", (x1, y, z0), (4.4, y + .02, z1), dark, 0)
    z = z0
    while z < z1:
        rig.box("Slat", (x0, y, z), (x1, y + .02, min(z + .048, z1)), dark, 0)
        z += .11


def spot(name: str, where, toward, watts: float, radius: float, cone: float):
    data = bpy.data.lights.new(name, "SPOT")
    data.energy, data.shadow_soft_size = watts, radius
    data.spot_size, data.spot_blend = math.radians(cone), .25
    light = bpy.data.objects.new(name, data)
    light.location = where
    light.rotation_euler = (Vector(toward) - Vector(where)).to_track_quat("-Z", "Y").to_euler()
    bpy.context.scene.collection.objects.link(light)
    light.visible_camera = False
    return light


WINDOW = (2.12, -4.40, 1.50)     # the middle of the window, in the wall behind the camera
BULB = (1.02, -0.95, 2.39)       # the bare bulb, over the far half of the table


def lights() -> dict:
    """Every light of the room, white, by the names roomlight.js gives them. Makes the blinds too."""
    blinds()
    aim = (0.60, -1.0, TOP)
    return {
        "sky": None,
        # Daylight is the sky seen through the slats: a wide, soft light just outside the glass.
        "window": rig.area("Window", (WINDOW[0], WINDOW[1] - .25, WINDOW[2]), aim, (1.3, 1.3), 420, (1, 1, 1)),
        "bulb": rig.ball("Bulb", BULB, .03, 38, (1, 1, 1)),
        # The streetlamp across the road is about as high as the window: its light comes in almost level,
        # through the slats, and lays their bands over the fridge and the wall behind the table.
        "street": spot("Street", (WINDOW[0] + 4.05, WINDOW[1] - 14.25, 1.15), (WINDOW[0], WINDOW[1], WINDOW[2]), 4000, .05, 14),
    }


def color(named: dict, hour: str = "night") -> None:
    """Gives the white lights the colors of an hour, for a picture that isn't mixed in the game."""
    sky = bpy.context.scene.world.node_tree.nodes["Background"]
    for name, share in rig.HOURS[hour].items():
        if name == "lamp":
            continue
        strength = max(share)
        tint = [c / strength for c in share] if strength else (1, 1, 1)
        if name == "sky":
            sky.inputs[0].default_value = (*tint, 1); sky.inputs[1].default_value = strength
        else:
            named[name].data.color = tint; named[name].data.energy *= strength


# ---- The kitchen's own paints: every one has been wiped, knocked and never renewed

def near(p, centre, reach: float, stretch=(1, 1, 1), ragged: float = 0.7, size: float = 14):
    """1 at `centre` and 0 at `reach` meters from it, with a ragged edge: where a stain or a grubby patch sits.
    `stretch` under 1 draws the patch out along that axis (z, for something that ran down)."""
    here = p.node("ShaderNodeNewGeometry").outputs["Position"]
    drawn = p.node("ShaderNodeVectorMath", {0: here, 1: stretch}, operation="MULTIPLY").outputs[0]
    middle = tuple(c * s for c, s in zip(centre, stretch))
    far = p.node("ShaderNodeVectorMath", {0: drawn, 1: middle}, operation="DISTANCE").outputs["Value"]
    share = p.node("ShaderNodeMath", {0: far, 1: reach}, operation="DIVIDE").outputs[0]
    wobble = p.node("ShaderNodeMath", {0: p.noise(size, 6), 1: 0.5}, operation="SUBTRACT").outputs[0]
    wobble = p.node("ShaderNodeMath", {0: wobble, 1: ragged * 2.5}, operation="MULTIPLY").outputs[0]
    share = p.node("ShaderNodeMath", {0: share, 1: wobble}, operation="ADD").outputs[0]
    return p.ramp(share, [(0.15, (1, 1, 1)), (1.0, (0, 0, 0))])


def dirtied(p, color, patches):
    """`color` with a patch of another color laid over it for each (centre, reach, color, strength, stretch)."""
    for centre, reach, dirt, strength, stretch in patches:
        share = p.node("ShaderNodeMath", {0: near(p, centre, reach, stretch), 1: strength}, operation="MULTIPLY").outputs[0]
        color = p.blend(share, color, dirt)
    return color


def specks(p, color, dirt, size: float, over: float, stretch=(1, 1, 1)):
    """Small chips, fly spots or rust: only where the noise runs high."""
    share = p.ramp(p.noise(size, 3, stretch), [(over, (0, 0, 0)), (over + 0.025, (1, 1, 1))])
    return p.blend(share, color, dirt)


def aged(name: str, color, rough: float, patches=(), chips=None, chip_over: float = 0.70, cloud: float = 0.14, grain: float = 0.12) -> bpy.types.Material:
    """Old paint, enamel or laminate: clouded, a little uneven, chipped, and grubby where `patches` say."""
    p = rig.Paint(name)
    base = p.ramp(p.noise(3.2, 6), [(0.35, rig.tint(color, 1 - cloud)), (0.65, rig.tint(color, 1 + cloud * 0.5))])
    base = p.blend(1.0, base, p.ramp(p.noise(9, 5, (1, 1, 0.08)), [(0.45, (1, 1, 1)), (0.75, (1 - cloud * 1.4,) * 3)]), "MULTIPLY")
    base = dirtied(p, base, patches)
    if chips:
        base = specks(p, base, chips, 46, chip_over)
    p.set(Base_Color=base, Specular_IOR_Level=0.45,
          Roughness=p.ramp(p.noise(7, 6), [(0.35, (rough * 0.75,) * 3), (0.68, (min(1, rough * 1.45),) * 3)]))
    p.bump(p.noise(140, 3), grain, 0.0015)
    return p.material


GRIME = (0.085, 0.060, 0.032)     # what hands and frying leave
GREASE = (0.19, 0.11, 0.030)      # old fat, gone yellow
RUST = (0.15, 0.055, 0.018)


def kitchen_wall() -> bpy.types.Material:
    """The painted wall of the kitchenette: an old beige, patched, run down and browned over the hot plate."""
    p = rig.Paint("KitchenWall")
    color = (0.43, 0.40, 0.32)
    base = p.ramp(p.noise(1.5, 3), [(0.36, rig.tint(color, 0.86)), (0.62, color)])
    base = p.blend(1.0, base, p.ramp(p.noise(4.2, 9), [(0.36, (0.80, 0.77, 0.72)), (0.62, (1, 1, 1))]), "MULTIPLY")
    base = p.blend(1.0, base, p.ramp(p.noise(8, 4, (1, 1, 0.05)), [(0.54, (1, 1, 1)), (0.76, (0.72, 0.68, 0.60))]), "MULTIPLY")
    base = dirtied(p, base, [
        ((1.20, WALL, 1.40), 0.34, GREASE, 0.85, (1, 1, 0.7)),           # over the hot plate
        ((1.24, WALL, 1.18), 0.22, GRIME, 0.7, (1, 1, 1)),
        ((0.62, WALL, 1.96), 0.36, (0.22, 0.14, 0.05), 0.75, (1.3, 1, 0.8)),  # a leak from upstairs, long dry
        ((1.74, WALL, 1.60), 0.30, GRIME, 0.55, (2.2, 1, 0.45)),         # down the pipe
        ((0.45, WALL, 1.30), 0.30, GRIME, 0.45, (2.0, 1, 0.6)),          # beside the fridge
    ])
    base = specks(p, base, (0.10, 0.075, 0.045), 60, 0.735)
    p.set(Base_Color=base, Roughness=0.72, Specular_IOR_Level=0.3)
    p.bump(p.blend(0.25, p.noise(420, 2), p.noise(9, 5)), 0.4, 0.003)
    return p.material


def table_top() -> bpy.types.Material:
    """The table's planks after years of this: scratched, ringed by hot mugs, black in the gaps and
    rubbed pale where the arms rest."""
    p = rig.Paint("TableTop")
    place = p.node("ShaderNodeSeparateXYZ", {"Vector": p.node("ShaderNodeNewGeometry").outputs["Position"]})
    plank = p.node("ShaderNodeMath", {0: place.outputs["Y"], 1: 0.19}, operation="DIVIDE").outputs[0]
    number = p.node("ShaderNodeMath", {0: plank}, operation="FLOOR").outputs[0]
    inside = p.node("ShaderNodeMath", {0: plank}, operation="FRACT").outputs[0]
    shade = p.node("ShaderNodeTexWhiteNoise", {"W": number}, noise_dimensions="1D").outputs[0]
    color = (0.270, 0.188, 0.118)
    grain = p.noise(95, 8, (0.045, 1, 1), rough=0.65)
    wood = p.ramp(grain, [(0.36, rig.tint(color, 0.42)), (0.50, color), (0.66, rig.tint(color, 1.45))])
    figure = p.noise(26, 4, (0.09, 1, 1))                       # the wider rings of the wood, under the fine grain
    wood = p.blend(0.7, wood, p.ramp(figure, [(0.43, rig.tint(color, 0.40)), (0.49, color), (0.53, rig.tint(color, 1.45)), (0.60, color)]))
    wood = p.blend(0.4, wood, p.ramp(shade, [(0.0, rig.tint(color, 0.65)), (1.0, rig.tint(color, 1.3))]))
    wood = p.blend(1.0, wood, p.ramp(p.noise(6.5, 10, rough=0.7), [(0.40, (0.74, 0.69, 0.63)), (0.58, (1, 1, 1))]), "MULTIPLY")
    wood = specks(p, wood, rig.tint(color, 0.35), 130, 0.71)
    # Scratches and knife slips: thin streaks, along the planks and across them.
    for stretch, size, over, tone_ in (((0.02, 1, 1), 210, 0.665, 2.1), ((1, 0.03, 1), 170, 0.715, 1.8), ((0.035, 1, 1), 160, 0.69, 0.35)):
        wood = specks(p, wood, rig.tint(color, tone_), size, over, stretch)
    # The planks' own edges, rounded off and catching the light.
    lip = p.ramp(inside, [(0.030, (0, 0, 0)), (0.048, (0.55,) * 3), (0.085, (0, 0, 0))])
    wood = p.blend(lip, wood, rig.tint(color, 1.75))
    # Rubbed pale along the near edge and in the middle, where the work is done.
    wood = dirtied(p, wood, [((0.55, FRONT, TOP), 0.34, (0.34, 0.26, 0.17), 0.6, (0.45, 1.6, 1)),
                             ((1.00, FRONT, TOP), 0.28, (0.33, 0.25, 0.165), 0.5, (0.5, 1.7, 1)),
                             ((0.78, -1.07, TOP), 0.30, (0.055, 0.038, 0.024), 0.45, (0.8, 1, 1)),
                             ((0.20, -0.86, TOP), 0.18, (0.05, 0.034, 0.022), 0.6, (1, 1, 1)),
                             ((0.72, BACK, TOP), 0.020, (0.52, 0.40, 0.27), 0.9, (0.006, 1, 1))])
    # Rings that mugs and bottles left.
    here = p.node("ShaderNodeNewGeometry").outputs["Position"]
    flat = p.node("ShaderNodeVectorMath", {0: here, 1: (1, 1, 0)}, operation="MULTIPLY").outputs[0]
    for cx, cy, radius, strength in ((0.37, -0.93, 0.040, 0.7), (0.41, -0.955, 0.040, 0.45), (1.13, -1.21, 0.036, 0.65), (0.92, -0.80, 0.045, 0.4), (0.62, -1.36, 0.033, 0.5)):
        far = p.node("ShaderNodeVectorMath", {0: flat, 1: (cx, cy, 0)}, operation="DISTANCE").outputs["Value"]
        off = p.node("ShaderNodeMath", {0: p.node("ShaderNodeMath", {0: far, 1: radius}, operation="SUBTRACT").outputs[0]}, operation="ABSOLUTE").outputs[0]
        ring = p.ramp(p.node("ShaderNodeMath", {0: off, 1: 0.012}, operation="DIVIDE").outputs[0], [(0.15, (1, 1, 1)), (0.55, (0, 0, 0))])
        broken = p.ramp(p.noise(28, 4), [(0.40, (0, 0, 0)), (0.60, (strength,) * 3)])
        wood = p.blend(p.blend(1.0, ring, broken, "MULTIPLY"), wood, (0.045, 0.028, 0.016))
    gap = p.ramp(inside, [(0.0, (0, 0, 0)), (0.030, (1, 1, 1)), (0.970, (1, 1, 1)), (1.0, (0, 0, 0))])
    p.set(Base_Color=p.blend(1.0, wood, p.blend(0.9, (1, 1, 1), gap), "MULTIPLY"), Specular_IOR_Level=0.4,
          Roughness=p.ramp(p.noise(6, 8), [(0.36, (0.34,) * 3), (0.66, (0.70,) * 3)]))
    p.bump(p.blend(0.75, grain, gap), 0.55, 0.003)
    return p.material


def cloth(name: str, color, stripe) -> bpy.types.Material:
    """A dish towel that has dried more pans than it has seen washes."""
    p = rig.Paint(name)
    place = p.node("ShaderNodeSeparateXYZ", {"Vector": p.node("ShaderNodeNewGeometry").outputs["Position"]})
    band = p.node("ShaderNodeMath", {0: p.node("ShaderNodeMath", {0: place.outputs["X"], 1: 26}, operation="MULTIPLY").outputs[0]}, operation="FRACT").outputs[0]
    weave = p.ramp(band, [(0.0, color), (0.60, color), (0.66, stripe), (0.86, stripe), (0.92, color)])
    weave = p.blend(1.0, weave, p.ramp(p.noise(22, 7), [(0.38, (0.55, 0.48, 0.38)), (0.62, (1, 1, 1))]), "MULTIPLY")
    p.set(Base_Color=weave, Roughness=0.95, Sheen_Weight=0.4)
    p.bump(p.noise(420, 2), 0.5, 0.002)
    return p.material


# ---- Small shapes

def put(path: str, where, paints: dict, turn=(0, 0, 0), size=(1, 1, 1), round_by: float = 0.0):
    """rig.model, for one that is stretched, mirrored or tipped over: `size` is per axis, -1 mirrors."""
    things = rig.model("Environment/Studio/" + path, (0, 0, 0), paints, round_by=round_by)
    bpy.context.view_layer.update()
    move = Matrix.Translation(Vector(where)) @ Euler([math.radians(a) for a in turn]).to_matrix().to_4x4() @ Matrix.Diagonal((*size, 1))
    for thing in things:
        thing.matrix_world = move @ thing.matrix_world
    return things


def rod(name: str, points, thick: float, paint, smooth: bool = False):
    """A pipe, a cord or a wire through `points`."""
    curve = bpy.data.curves.new(name, "CURVE"); curve.dimensions = "3D"; curve.bevel_depth = thick; curve.bevel_resolution = 4; curve.use_fill_caps = True
    line = curve.splines.new("NURBS" if smooth else "POLY"); line.points.add(len(points) - 1)
    for point, at_ in zip(line.points, points):
        point.co = (*at_, 1)
    if smooth:
        line.use_endpoint_u = True; line.order_u = 3
    thing = bpy.data.objects.new(name, curve); thing.data.materials.append(paint); bpy.context.scene.collection.objects.link(thing)
    return thing


def turned(name: str, where, profile, paint, turn=(0, 0, 0), sides: int = 40):
    """Something round, from its profile: (how far out, how high) from the bottom up. A jar, a mug, a plate."""
    points, faces = [], []
    for out_, up in profile:
        points += [(out_ * math.cos(2 * math.pi * n / sides), out_ * math.sin(2 * math.pi * n / sides), up) for n in range(sides)]
    for ring in range(len(profile) - 1):
        for n in range(sides):
            a, b = ring * sides + n, ring * sides + (n + 1) % sides
            faces.append((a, b, b + sides, a + sides))
    mesh = bpy.data.meshes.new(name); mesh.from_pydata(points, [], faces)
    thing = bpy.data.objects.new(name, mesh); thing.location = where; thing.rotation_euler = [math.radians(a) for a in turn]
    bpy.context.scene.collection.objects.link(thing)
    mesh.materials.append(paint); rig.soft(thing)
    return thing


def slab(name: str, where, size, paint, turn=(0, 0, 0), round_by: float = 0.002):
    """A block by its middle and size, turned as it pleases."""
    thing = rig.box(name, (-size[0] / 2, -size[1] / 2, -size[2] / 2), (size[0] / 2, size[1] / 2, size[2] / 2), paint, round_by)
    thing.location = where; thing.rotation_euler = [math.radians(a) for a in turn]
    return thing


def crumpled(name: str, where, size, paint, seed: int):
    """A wad of paper or an empty bag: a ball with its corners pushed in and out."""
    bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=4, radius=1, location=where)
    thing = bpy.context.object; thing.name = name
    pick = random.Random(seed)
    for corner in thing.data.vertices:
        corner.co *= pick.uniform(0.80, 1.12)
    thing.scale = size; thing.rotation_euler = (pick.uniform(-.5, .5), pick.uniform(-.5, .5), pick.uniform(0, 3))
    thing.data.materials.append(paint)
    return thing


def towel(name: str, left: float, right: float, front: float, top: float, low: float, paint):
    """A cloth hung over a handle: folds that deepen as they fall, and a hem that isn't level."""
    across, down = 30, 30
    points, faces = [], []
    for j in range(down + 1):
        v = j / down
        for i in range(across + 1):
            u = i / across
            pinch = 1 - 0.20 * math.sin(math.pi * min(1, v * 1.6)) - 0.06 * v
            x = (left + right) / 2 + (u - 0.5) * (right - left) * pinch + 0.008 * math.sin(3 * v + 1)
            y = front - (0.004 + 0.020 * v) * (0.5 + 0.5 * math.sin(u * 15 + 2.2 * v)) - 0.004
            z = top - v * (top - low) - v * v * 0.045 * (u - 0.3) + 0.004 * math.sin(u * 9) * v
            points.append((x, y, z))
    for j in range(down):
        for i in range(across):
            a = j * (across + 1) + i
            faces.append((a, a + 1, a + across + 2, a + across + 1))
    mesh = bpy.data.meshes.new(name); mesh.from_pydata(points, [], faces)
    thing = bpy.data.objects.new(name, mesh); bpy.context.scene.collection.objects.link(thing)
    mesh.materials.append(paint); rig.soft(thing)
    thick = thing.modifiers.new("Thick", "SOLIDIFY"); thick.thickness = 0.006
    return thing


# ---- What stands around the table

COUNTER = 0.904                              # the worktop's height
CABINET = (1.30, WALL - 0.30)                # the middle of the kitchenette: its front left corner is beside the fridge
SINK = (CABINET[0] - 0.50, CABINET[1])       # the kitchenette is mirrored, so its sink is the half beside the fridge


def fridge() -> None:
    """The fridge: its doors' outer face is the plane FRIDGE["front"], where the note hangs."""
    left, right, front = FRIDGE["left"], FRIDGE["right"], FRIDGE["front"]
    middle, wide = (left + right) / 2, right - left
    handle = left + wide * 0.906
    enamel = aged("Enamel", (0.54, 0.52, 0.43), 0.30, [
        ((handle - 0.025, front, 0.90), 0.13, GRIME, 0.6, (1.4, 1, 0.6)),     # where the hand goes
        ((handle - 0.025, front, 1.40), 0.11, GRIME, 0.55, (1.4, 1, 0.6)),
        ((middle, front, 0.02), 0.34, GRIME, 0.7, (0.45, 1, 1)),               # kicks and mop water
        ((left + 0.05, front, 1.66), 0.30, GREASE, 0.55, (1, 1, 0.7)),
        ((left + 0.52, front, 0.55), 0.18, RUST, 0.4, (4.0, 1, 0.5)),         # a run of rust under a dent
        ((left + 0.06, front, 0.30), 0.14, RUST, 0.6, (1.5, 1, 1)),
    ], chips=(0.12, 0.08, 0.05), chip_over=0.745)
    dull = rig.metal("Handle", (0.42, 0.40, 0.36), 0.45)
    black = rig.plastic("Gasket", (0.035, 0.033, 0.030), 0.6)
    paints = {"Graybox_Paint": enamel, "Graybox_Dark": black, "Graybox_Metal": dull, "Graybox_Glass": black, "Graybox_Label": enamel, "Graybox_Emitter": black}
    across = wide / 0.60                                                       # the model is 60 cm wide; this place is 65
    put("SM_Fridge.glb", (middle, front + 0.325, 0), paints, size=(across, 1, 1), round_by=0.012)
    for path, up in (("SM_Fridge_Door.glb", 0.07), ("SM_Fridge_FreezerDoor.glb", 1.20)):
        put(path, (left + 0.002 * across, front + 0.05, up), paints, size=(across, 1, 1), round_by=0.011)
    rig.box("Seal", (left + .012, front + .02, 1.185), (right - .012, front + .06, 1.205), black, 0)
    # On the freezer door: a postcard of somewhere else, a torn scrap, and round magnets. The note's part stays bare.
    card = rig.plastic("Card", (0.55, 0.52, 0.44), 0.55)
    sea = aged("Sea", (0.07, 0.17, 0.20), 0.45, [((-0.11, front, 1.40), 0.06, (0.40, 0.22, 0.09), 0.9, (0.4, 1, 1.6))])
    slab("Postcard", (-0.105, front - 0.0012, 1.43), (0.135, 0.0014, 0.095), card, (0, -6, 0), 0)
    slab("Picture", (-0.105, front - 0.0022, 1.432), (0.119, 0.0012, 0.078), sea, (0, -6, 0), 0)
    slab("Scrap", (0.135, front - 0.0012, 1.32), (0.082, 0.0012, 0.112), rig.plastic("Scrap", (0.62, 0.55, 0.30), 0.7), (0, 4, 0), 0)
    ink = rig.plastic("Ink", (0.03, 0.035, 0.07), 0.7)
    for n, long in enumerate((.052, .040, .058, .030)):
        slab("Line", (0.106 + long / 2 + n * .0012, front - 0.0022, 1.348 - n * .019), (long, .0008, .0045), ink, (0, 4, 0), 0)
    for n, (x, z, color) in enumerate(((-0.10, 1.482, (0.30, 0.05, 0.03)), (0.138, 1.375, (0.05, 0.10, 0.17)), (0.21, 1.11, (0.36, 0.22, 0.03)), (-0.20, 1.14, (0.06, 0.13, 0.07)))):
        turned(f"Magnet{n}", (x, front - 0.002, z), [(0, 0), (0.017, 0), (0.017, 0.006), (0.012, 0.010), (0, 0.011)], rig.plastic(f"Magnet{n}", color, 0.35), (90, 0, 0), 24)
    # A shoe box nobody has put away, on top.
    put("SM_ShoeBox.glb", (-0.02, front + 0.24, FRIDGE["top"]), {"Graybox": rig.cardboard("Box", (0.30, 0.19, 0.10))}, turn=(0, 0, 9), round_by=.003)


def cabinet() -> None:
    """The kitchenette: mirrored, its sink half under a door that no longer shuts, and two drawers."""
    x, y = CABINET
    face = y - 0.28                                             # the front of the cabinet's frame
    sage = (0.175, 0.215, 0.150)
    handles = [(x - 0.50, face, 0.56), (x - 0.40, face, 0.56), (x + 0.40, face, 0.56), (x + 0.225, face, 0.79), (x + 0.67, face, 0.79)]
    paint = aged("Cabinet", sage, 0.40, [(at_, 0.12, GRIME, 0.8, (1, 1, 0.75)) for at_ in handles] + [
        ((x - 0.45, face, 0.05), 0.55, GRIME, 0.75, (0.35, 1, 1)),
        ((x + 0.30, face, 0.05), 0.45, GRIME, 0.7, (0.4, 1, 1)),
        ((x - 0.62, face, 0.66), 0.22, (0.42, 0.38, 0.27), 0.45, (1.8, 1, 0.45)),      # something spilt and left
    ], chips=(0.30, 0.22, 0.12), chip_over=0.715)
    top = aged("Worktop", (0.135, 0.085, 0.048), 0.36, [
        ((x - 0.02, face, COUNTER), 0.20, (0.30, 0.22, 0.13), 0.7, (0.6, 1, 1)),       # the front edge worn pale
        ((x + 0.20, y - 0.1, COUNTER), 0.16, (0.03, 0.022, 0.012), 0.8, (1, 1, 1)),    # a scorch
    ], chips=(0.32, 0.24, 0.14), chip_over=0.72, cloud=0.3)
    steel = aged_steel("SinkSteel", (0.40, 0.40, 0.38), 0.34, [((SINK[0], SINK[1], COUNTER - .08), 0.24, GRIME, 0.7, (1, 1, 1))])
    pull = rig.metal("Pull", (0.40, 0.37, 0.30), 0.45)
    paints = {"Graybox_Paint": paint, "Graybox_Wood": top, "Graybox_Metal": steel}
    put("SM_Kitchenette.glb", (x, y, 0), paints, size=(-1, 1, 1), round_by=0.004)
    wood = aged("DrawerWood", (0.20, 0.13, 0.07), 0.6)
    doors = {"Graybox_Paint": paint, "Graybox_Metal": pull}
    # The left door hangs open: the pipe under the sink drips, and somebody is waiting for it to stop by itself.
    put("SM_KitchenDoor.glb", (x - 0.888, face, 0.105), doors, turn=(0, 1.6, -52), round_by=0.003)
    put("SM_KitchenDoor.glb", (x - 0.006, face, 0.105), doors, size=(-1, 1, 1), round_by=0.003)
    put("SM_KitchenDoor.glb", (x + 0.006, face, 0.105), doors, turn=(0, -0.8, 0), round_by=0.003)
    put("SM_KitchenDoor.glb", (x + 0.888, face, 0.105), doors, size=(-1, 1, 1), round_by=0.003)
    drawer = {"Graybox_Paint": paint, "Graybox_Wood": wood, "Graybox_Metal": pull}
    put("SM_KitchenDrawer.glb", (x + 0.2225, face - 0.035, 0.722), drawer, turn=(0, 0.9, 0), round_by=0.003)
    put("SM_KitchenDrawer.glb", (x + 0.67, face, 0.722), drawer, round_by=0.003)
    towel("Towel", x + 0.135, x + 0.315, face - 0.088, 0.795, 0.47, cloth("Towel", (0.50, 0.47, 0.37), (0.30, 0.07, 0.04)))
    pipe = rig.plastic("PipeGray", (0.20, 0.20, 0.18), 0.45)
    brass = rig.metal("Joint", (0.34, 0.25, 0.12), 0.5)
    put("SM_SinkPipe.glb", (SINK[0] - 0.02, SINK[1] - 0.10, 0.722), {"Graybox_Plastic": pipe, "Graybox_Metal": brass})
    put("SM_Bucket.glb", (SINK[0] - 0.07, SINK[1] - 0.20, 0.11), {"Graybox_Plastic": rig.plastic("Bucket", (0.22, 0.065, 0.04), 0.45), "Graybox_Metal": pull})


def aged_steel(name: str, color, rough: float, patches=()) -> bpy.types.Material:
    """Steel that has gone dull: water marks and brown where it pools."""
    p = rig.Paint(name)
    base = p.ramp(p.noise(14, 6), [(0.36, rig.tint(color, 0.65)), (0.62, color)])
    base = specks(p, dirtied(p, base, patches), rig.tint(color, 1.5), 38, 0.69)
    p.set(Base_Color=base, Metallic=0.85, Roughness=p.ramp(p.noise(22, 6), [(0.35, (rough * 0.7,) * 3), (0.7, (min(1, rough * 1.7),) * 3)]))
    return p.material


def tiles() -> None:
    """Three rows of square tiles behind the counter: yellowed, one replaced with what was to hand,
    one cracked and one gone."""
    grout = aged("Grout", (0.13, 0.11, 0.08), 0.9, cloud=0.4)
    x0, x1, size, gap = 0.385, 2.245, 0.15, 0.004
    rig.box("Grout", (x0, WALL - .006, COUNTER - .01), (x1, WALL, COUNTER + 3 * size + gap), grout, 0)
    grime = [((1.20, WALL, 1.08), 0.30, GREASE, 0.8, (1, 1, 0.8)), ((SINK[0], WALL, 0.92), 0.30, GRIME, 0.6, (0.6, 1, 1.4)),
             ((1.62, WALL, 0.93), 0.28, GRIME, 0.65, (0.7, 1, 1.3))]
    colors = [(0.50, 0.47, 0.35), (0.47, 0.45, 0.34), (0.53, 0.50, 0.39), (0.43, 0.40, 0.29)]
    paints = [aged(f"Tile{n}", color, 0.17, grime, chips=(0.14, 0.10, 0.06), chip_over=0.755, grain=0.05) for n, color in enumerate(colors)]
    odd = aged("TileOdd", (0.24, 0.35, 0.33), 0.2, grime, grain=0.05)
    pick = random.Random(41)
    for row in range(3):
        for column in range(int((x1 - x0) / size + 0.5)):
            a, b = x0 + column * size + gap, COUNTER + row * size + gap
            lean = (pick.uniform(-.5, .5), pick.uniform(-.35, .35), pick.uniform(-.5, .5))
            middle = (a + (size - gap) / 2, WALL - .0085, b + (size - gap) / 2)
            paint = odd if (row, column) == (1, 4) else paints[pick.randrange(len(paints))]
            if (row, column) == (2, 2):                                    # gone: the glue it sat on is left
                glue = aged("Glue", (0.40, 0.33, 0.20), 0.9, [((middle[0] - .05, WALL, middle[2] - .05), 0.10, GRIME, 0.6, (1, 1, 1))], cloud=0.45)
                slab("Glue", (middle[0], WALL - .0065, middle[2]), (size - .012, .002, size - .02), glue, round_by=0)
                for n in range(-2, 3):                                     # the trowel's ridges
                    cx, cz, half = middle[0] + n * .022, middle[2] - n * .020, .056 - abs(n) * .016
                    rod("Ridge", [(cx - half + half * 2 * t / 6 + pick.uniform(-.004, .004), WALL - .0072, cz - half + half * 2 * t / 6 + pick.uniform(-.007, .007))
                                  for t in range(7)], .0018, glue, True)
                continue
            slab("Tile", middle, (size - gap, .006, size - gap), paint, lean, .0022)
    crack = rig.plastic("Crack", (0.045, 0.033, 0.022), 0.8)
    at_ = x0 + 4 * size
    rod("Crack", [(at_ + .008, WALL - .012, COUNTER + .150), (at_ + .045, WALL - .012, COUNTER + .110), (at_ + .058, WALL - .012, COUNTER + .082),
                  (at_ + .103, WALL - .012, COUNTER + .055), (at_ + .146, WALL - .012, COUNTER + .012)], .0011, crack)


def cereal(where, turn: float) -> None:
    """A box of cereal with no name: a sunburst, a heap in a bowl and two blank bands."""
    side = aged("CerealSide", (0.34, 0.17, 0.045), 0.5, chips=(0.45, 0.33, 0.18), chip_over=0.72)
    front = aged("CerealFront", (0.31, 0.075, 0.038), 0.45, chips=(0.45, 0.33, 0.18), chip_over=0.73)
    things = put("SM_CerealBox.glb", (0, 0, 0), {"Graybox_Cardboard": side, "Graybox_Label": front}, round_by=.002)
    sun = aged("CerealSun", (0.55, 0.36, 0.07), 0.5)
    milk = aged("CerealMilk", (0.55, 0.52, 0.42), 0.4)
    bowl = aged("CerealBowl", (0.07, 0.15, 0.24), 0.4)
    flake = rig.cardboard("Flake", (0.55, 0.30, 0.06))
    face = -.0372
    things.append(turned("Sun", (.012, face, .205), [(0, 0), (.054, 0), (.054, .0012), (0, .0012)], sun, (90, 0, 0), 40))
    things.append(slab("Band", (0, face - .001, .268), (.150, .0012, .030), milk, round_by=0))
    bowl_at = (-.008, face - .002, .095)
    mesh = bpy.data.meshes.new("Half")
    rim = [(-.068, 0)] + [(.068 * math.cos(math.pi + math.pi * n / 16), .052 * math.sin(math.pi + math.pi * n / 16)) for n in range(17)]
    mesh.from_pydata([(x, 0, z) for x, z in rim], [], [list(range(len(rim)))])
    half = bpy.data.objects.new("Half", mesh); half.location = bowl_at; mesh.materials.append(bowl)
    bpy.context.scene.collection.objects.link(half); things.append(half)
    pick = random.Random(5)
    for n in range(46):
        x = pick.uniform(-.060, .060)
        z = .097 + pick.uniform(0, .030) * (1 - (x / .066) ** 2)
        things.append(slab("Flake", (bowl_at[0] + x, face - .003 - n * .00002, z), (.017, .0015, .012), flake, (0, pick.uniform(0, 180), 0), 0))
    bpy.context.view_layer.update()
    move = Matrix.Translation(Vector(where)) @ Matrix.Rotation(math.radians(turn), 4, "Z")
    for thing in things:
        thing.matrix_world = move @ thing.matrix_world


def on_counter() -> None:
    """The washing up, the hot plate and what's left of the shopping."""
    steel = aged_steel("PanSteel", (0.34, 0.33, 0.31), 0.38, [((1.19, 0.92, COUNTER + .09), 0.09, (0.05, 0.03, 0.015), 0.85, (1, 1, 1.4))])
    black = rig.plastic("Black", (0.028, 0.026, 0.025), 0.45)
    cream = aged("Crockery", (0.52, 0.49, 0.40), 0.18, chips=(0.07, 0.05, 0.035), chip_over=0.73, grain=0.02)
    blue = aged("BlueCrockery", (0.075, 0.135, 0.19), 0.2, chips=(0.35, 0.33, 0.28), chip_over=0.72, grain=0.02)
    chrome = rig.metal("Chrome", (0.46, 0.45, 0.42), 0.27)
    # The tap, and in the sink what has been there since the weekend.
    put("SM_Tap.glb", (SINK[0], SINK[1] + .232, COUNTER), {"Graybox_Metal": chrome})
    turned("Plate", (SINK[0] - .085, SINK[1] + .115, COUNTER + .012), [(0, 0), (.075, 0), (.118, .016), (.124, .022), (.118, .024), (.072, .009), (0, .008)], cream, (73, 0, 9))
    turned("Plate2", (SINK[0] - .045, SINK[1] + .075, COUNTER - .006), [(0, 0), (.065, 0), (.104, .015), (.108, .021), (.10, .021), (.062, .008), (0, .007)], blue, (66, 0, -6))
    put("SM_Bowl.glb", (SINK[0] + .085, SINK[1] - .04, COUNTER - .032), {"Graybox_Paint": cream}, turn=(19, -14, 0))
    rod("Spoon", [(SINK[0] + .07, SINK[1] - .05, COUNTER - .01), (SINK[0] + .155, SINK[1] - .11, COUNTER + .085)], .0045, chrome)
    put("SM_Saucepan.glb", (SINK[0] - .10, SINK[1] - .07, COUNTER - .085), {"Graybox_Metal": steel, "Graybox_Dark": black}, turn=(0, -9, 168))
    # Washing-up liquid with no name on it, and a sponge gone flat.
    turned("Soap", (1.055, SINK[1] + .215, COUNTER), [(0, 0), (.032, 0), (.035, .008), (.035, .125), (.030, .155), (.012, .172), (.012, .188), (0, .188)],
           rig.plastic("SoapGreen", (0.10, 0.27, 0.09), 0.25))
    turned("SoapCap", (1.055, SINK[1] + .215, COUNTER + .188), [(0, 0), (.013, 0), (.011, .024), (.004, .036), (0, .036)], rig.plastic("Cap", (0.40, 0.08, 0.04), 0.4), sides=20)
    slab("Sponge", (0.99, 0.758, COUNTER + .014), (.092, .058, .024), rig.fabric("Sponge", (0.42, 0.29, 0.04)), (0, 0, 17), .008)
    slab("SpongeTop", (0.99, 0.758, COUNTER + .031), (.092, .058, .010), rig.fabric("Scourer", (0.035, 0.10, 0.045)), (0, 0, 17), .004)
    # The hot plate, with the pan still on it.
    hx, hy = 1.215, 1.02
    enamel = aged("PlateWhite", (0.44, 0.41, 0.32), 0.3, [((hx, hy - .14, COUNTER + .04), 0.13, GREASE, 0.8, (1, 1, 1)), ((hx + .13, hy - .14, COUNTER), 0.09, GRIME, 0.7, (1, 1, 1))], chips=RUST, chip_over=0.70)
    coil = rig.metal("Coil", (0.06, 0.05, 0.045), 0.55)
    put("SM_HotPlate.glb", (hx, hy, COUNTER), {"Graybox_Paint": enamel, "Graybox_Dark": black, "Graybox_Coil": coil, "Graybox_Emitter": black}, round_by=.001)
    put("SM_HotPlate_Knob.glb", (hx, hy - .14, COUNTER + .04), {"Graybox_Dark": black, "Graybox_Label": cream})
    pan = {"Graybox_Metal": steel, "Graybox_Dark": black}
    put("SM_Saucepan.glb", (hx - .012, hy + .015, COUNTER + .084), pan, turn=(0, 0, -38))
    put("SM_Saucepan_Noodles.glb", (hx - .012, hy + .015, COUNTER + .084), {"Graybox_Water": rig.plastic("Broth", (0.20, 0.11, 0.025), 0.15), "Graybox_Noodles": rig.plastic("Noodles", (0.55, 0.40, 0.12), 0.45)}, turn=(0, 0, -38))
    # Breakfast and supper.
    cereal((0.487, 1.15, COUNTER), -27)
    foil = aged("Foil", (0.50, 0.25, 0.035), 0.3, grain=0.4)
    foil2 = aged("Foil2", (0.08, 0.17, 0.24), 0.3, grain=0.4)
    paper = aged("PacketPaper", (0.50, 0.44, 0.28), 0.6)
    put("SM_NoodlePacket.glb", (0.485, 0.80, COUNTER), {"Graybox_Foil": foil, "Graybox_Label": paper}, turn=(0, 0, 24))
    put("SM_NoodlePacket.glb", (0.468, 0.83, COUNTER + .050), {"Graybox_Foil": foil2, "Graybox_Label": paper}, turn=(48, 0, -13))
    put("SM_NoodlePacket.glb", (1.425, 1.255, COUNTER + .048), {"Graybox_Foil": foil, "Graybox_Label": paper}, turn=(78, 0, 6))
    put("SM_Bowl.glb", (1.455, 0.86, COUNTER), {"Graybox_Paint": blue})
    rod("Fork", [(1.445, 0.87, COUNTER + .03), (1.505, 0.80, COUNTER + .082), (1.55, 0.755, COUNTER + .10)], .004, chrome, True)
    mug = aged("Mug", (0.33, 0.075, 0.045), 0.22, chips=(0.45, 0.40, 0.30), chip_over=0.70, grain=0.02)
    turned("Mug", (1.585, 1.03, COUNTER), [(0, 0), (.037, 0), (.041, .004), (.042, .098), (.040, .101), (.037, .098), (.036, .012), (0, .010)], mug)
    rod("MugEar", [(1.546, 1.03, COUNTER + .082), (1.520, 1.02, COUNTER + .075), (1.516, 1.02, COUNTER + .040), (1.546, 1.03, COUNTER + .025)], .0065, mug, True)
    # Crumbs, and the ring of a pan set down hot.
    crumb = rig.cardboard("Crumb", (0.45, 0.30, 0.12))
    pick = random.Random(9)
    for n in range(70):
        cx, cy = pick.choice(((1.10, 0.79), (1.40, 0.77), (0.55, 0.76), (1.56, 0.83)))
        r = pick.uniform(.0018, .0045)
        slab("Crumb", (cx + pick.gauss(0, .045), max(.71, cy + pick.gauss(0, .03)), COUNTER + r / 3), (r * 1.6, r, r / 1.5), crumb, (0, 0, pick.uniform(0, 180)), 0)
    # Plugged in where the tiles end. The cord loops more than it needs to.
    white = aged("Outlet", (0.50, 0.47, 0.36), 0.4, [((1.50, WALL - .01, 1.12), 0.07, GRIME, 0.8, (1, 1, 1))])
    put("SM_Outlet.glb", (1.50, WALL - .012, 1.135), {"Graybox_Label": white, "Graybox_Paint": white, "Graybox_Dark": black}, round_by=.001)
    slab("Plug", (1.50, WALL - .035, 1.112), (.028, .030, .028), black, round_by=.006)
    rod("Cord", [(1.50, WALL - .045, 1.108), (1.50, WALL - .075, 1.05), (1.465, WALL - .07, 0.94), (1.42, 1.19, COUNTER + .006), (1.36, 1.11, COUNTER + .006),
                 (1.40, 1.02, COUNTER + .006), (1.39, 0.98, COUNTER + .012), (1.35, 1.0, COUNTER + .028)], .0042, black, True)


def shelf() -> None:
    """The shelf over the hot plate, the pan on its nail, the pipe and the vent."""
    wood = aged("ShelfWood", (0.19, 0.12, 0.062), 0.5, chips=(0.40, 0.30, 0.17), chip_over=0.71, cloud=0.3)
    iron = rig.metal("Bracket", (0.14, 0.13, 0.12), 0.55)
    x, z = 1.26, 1.425
    put("SM_WallShelf.glb", (x, WALL - .001, z), {"Graybox_Wood": wood, "Graybox_Metal": iron}, size=(1.08, 1, 1), round_by=.003)
    top = z + .02
    # The radio, its antenna bent, and two knobs.
    case = aged("RadioCase", (0.15, 0.085, 0.040), 0.35, chips=(0.34, 0.24, 0.13), chip_over=0.72)
    black = rig.plastic("RadioDark", (0.03, 0.028, 0.026), 0.5)
    silver = rig.metal("Silver", (0.45, 0.44, 0.40), 0.35)
    put("SM_Radio.glb", (1.085, WALL - .105, top), {"Graybox_Wood": case, "Graybox_Dark": black, "Graybox_Metal": silver, "Graybox_Emitter": rig.plastic("Dial", (0.45, 0.35, 0.14), 0.3)}, turn=(0, 0, 7), round_by=.002)
    for dx in (.040, .085):
        put("SM_Radio_Knob.glb", (1.085 + dx * .99, WALL - .105 - .037 + dx * .12, top + .045), {"Graybox_Metal": silver, "Graybox_Dark": black}, turn=(0, 0, 7))
    # Jars with a little left in them, and a tin.
    lid = rig.metal("Lid", (0.30, 0.25, 0.16), 0.5)
    glass = rig.Paint("JarGlass").set(Base_Color=(0.30, 0.36, 0.33), Roughness=0.06, Alpha=0.22, Specular_IOR_Level=0.9)
    jar_glass = glass.material
    for n, (jx, r, high, fill, color) in enumerate(((1.30, .045, .135, .55, (0.42, 0.33, 0.19)), (1.40, .038, .10, .35, (0.14, 0.055, 0.020)))):
        turned(f"Jar{n}", (jx, WALL - .10, top), [(0, 0), (r * .9, 0), (r, .012), (r, high), (r * .82, high + .014), (r * .82, high + .022), (r * .76, high + .022),
                                                  (r * .76, high + .012), (r - .004, high - .004), (r - .004, .006), (0, .005)], jar_glass)
        turned(f"Food{n}", (jx, WALL - .10, top + .007), [(0, 0), (r - .006, 0), (r - .006, high * fill * .9), (r * .5, high * fill), (0, high * fill * 1.05)], aged(f"Food{n}", color, 0.9, cloud=0.5, grain=0.9), sides=28)
        turned(f"JarLid{n}", (jx, WALL - .10, top + high + .020), [(0, 0), (r * .86, 0), (r * .86, .020), (r * .78, .024), (0, .024)], lid)
    tin = aged("Tin", (0.07, 0.11, 0.13), 0.3, [((1.50, WALL - .15, top), 0.09, RUST, 0.85, (1, 1, 1))], chips=RUST, chip_over=0.68)
    turned("Tin", (1.50, WALL - .09, top), [(0, 0), (.046, 0), (.050, .006), (.046, .012), (.046, .112), (.050, .118), (.044, .122), (0, .12)], tin)
    rig.box("TinBand", (1.475, WALL - .139, top + .035), (1.525, WALL - .132, top + .085), aged("Band", (0.42, 0.36, 0.22), 0.7), .002)
    # A frying pan on a nail beside the fridge.
    pan = aged("PanBlack", (0.045, 0.040, 0.036), 0.42, [((0.56, WALL, 1.42), 0.09, (0.11, 0.05, 0.02), 0.8, (1, 1, 1))], chips=(0.12, 0.09, 0.07), chip_over=0.69)
    px, pz = 0.545, 1.44
    turned("Pan", (px, WALL - .012, pz), [(0, 0), (.108, 0), (.135, .040), (.141, .042), (.131, .046), (.104, .012), (0, .010)], pan, (90, 0, 0), 48)
    rig.box("PanHandle", (px - .014, WALL - .058, pz + .125), (px + .014, WALL - .040, pz + .31), pan, .008)
    rod("PanLoop", [(px - .011, WALL - .05, pz + .30), (px - .014, WALL - .05, pz + .33), (px, WALL - .05, pz + .345), (px + .014, WALL - .05, pz + .33), (px + .011, WALL - .05, pz + .30)], .004, iron, True)
    rod("Nail", [(px, WALL, pz + .338), (px, WALL - .066, pz + .340)], .004, iron)
    # A painted pipe up the wall and along under the ceiling, rusting at its joints.
    pipe = aged("Pipe", (0.34, 0.32, 0.24), 0.45, [((1.705, WALL, 0.93), 0.20, RUST, 0.9, (1, 1, 1)), ((1.705, WALL, 1.55), 0.09, RUST, 0.85, (1, 1, 0.5)), ((1.705, WALL, 1.88), 0.09, RUST, 0.8, (1, 1, 1))], chips=RUST, chip_over=0.69)
    y = WALL - .045
    rod("Riser", [(1.705, y, COUNTER), (1.705, y, CEILING)], .021, pipe)
    rod("Run", [(1.705, y, 1.89), (0.30, y, 1.89), (0.27, y, 1.92), (0.27, y, CEILING)], .014, pipe)
    for at_ in (1.33, 1.89):
        rod("Collar", [(1.705, y, at_ - .022), (1.705, y, at_ + .022)], .028, pipe)
    for cx in (0.75, 1.40):
        rig.box("Clip", (cx - .012, y - .018, 1.868), (cx + .012, WALL, 1.912), iron, .003)
    wheel = aged("Wheel", (0.28, 0.05, 0.03), 0.45, chips=RUST, chip_over=0.66)
    rod("Stem", [(1.705, y, 1.62), (1.705, y - .05, 1.62)], .009, iron)
    rod("Wheel", [(1.705 + .034 * math.cos(a / 12 * math.tau), y - .052, 1.62 + .034 * math.sin(a / 12 * math.tau)) for a in range(13)], .006, wheel, True)
    rod("Spoke", [(1.672, y - .052, 1.62), (1.738, y - .052, 1.62)], .004, wheel)
    # A vent that lets the cold in, high up.
    grille = aged("Grille", (0.30, 0.28, 0.20), 0.5, chips=RUST, chip_over=0.66)
    dark = rig.plastic("Hole", (0.012, 0.010, 0.008), 0.9)
    rig.box("Vent", (1.02, WALL - .012, 2.08), (1.30, WALL, 2.28), grille, .004)
    for n in range(5):
        rig.box("Slot", (1.04, WALL - .014, 2.10 + n * .035), (1.28, WALL - .012, 2.115 + n * .035), dark, 0)


def dressing(paints: dict) -> None:
    """What stands around the table and never moves: the fridge and the kitchenette, out of the game's own
    models (SourceArt/Environment/Studio). (Everything on the table, and the note on the fridge, is a loose
    thing of table_things.py.)"""
    fridge()
    cabinet()
    tiles()
    on_counter()
    shelf()
    trim = aged("Skirting", (0.33, 0.30, 0.22), 0.45, chips=(0.09, 0.06, 0.04), chip_over=0.66)
    rig.box("Skirt", (-3.4, WALL - .016, 0), (0.40, WALL, .09), trim, .004)
    rig.box("SkirtRight", (2.20, WALL - .016, 0), (4.4, WALL, .09), trim, .004)
    # The bin, full, at the far end of the counter.
    bin_ = aged("BinPlastic", (0.12, 0.13, 0.13), 0.4, [((1.50, 0.40, 0.40), 0.12, GRIME, 0.8, (1, 1, 1))])
    bag = aged("BinBag", (0.028, 0.028, 0.030), 0.28, grain=0.8)
    put("SM_TrashCan.glb", (1.50, 0.50, 0), {"Graybox_Plastic": bin_, "Graybox_Dark": bag})
    litter = rig.cardboard("Litter", (0.36, 0.28, 0.17))
    crumpled("Wad", (1.45, 0.49, 0.40), (.062, .060, .048), rig.cardboard("Paper", (0.50, 0.46, 0.36)), 3)
    crumpled("Bag", (1.53, 0.53, 0.41), (.075, .050, .085), litter, 8)
    slab("Flat", (1.43, 0.54, 0.41), (.075, .012, .13), litter, (10, -24, 10), .003)
    turned("Cup", (1.56, 0.47, 0.365), [(0, 0), (.028, 0), (.040, .09), (.043, .092), (.038, .093)], rig.plastic("CupWhite", (0.45, 0.42, 0.34), 0.5), (18, 26, 0), 24)


def standins() -> None:
    """A plain block for each loose thing, where it stands and as big as it is. Only for looking at
    the layout: table_things.py renders the real things."""
    paint = rig.plastic("StandIn", (0.55, 0.20, 0.18), 0.6)
    sizes = {"can": (.24, .12, .17), "baggies": (.12, .05, .09), "tray": (.26, .16, .025), "jar": (.085, .085, .10),
             "scale": (.18, .13, .04), "scissors": (.15, .06, .008), "phone": (.16, .076, .009), "bag": (.08, .11, .012)}
    def block(name, spot_, size):
        foot = on_table(*spot_)
        wide, deep, high = size
        rig.box(name, (foot.x - wide / 2, foot.y, TOP), (foot.x + wide / 2, foot.y + deep, TOP + high), paint, .003)
    for name, size in sizes.items():
        block(name, SPOTS[name], size)
    for n in (1, 2):
        block(f"tray{n}", (SPOTS["tray"][0] + TRAY_STEP[0] * n, SPOTS["tray"][1] + TRAY_STEP[1] * n), sizes["tray"])
    for n in (1, 2, 3):
        block(f"bag{n}", (SPOTS["bag"][0] + BAG_STEP * n, SPOTS["bag"][1]), sizes["bag"])


def room(things: bool = False) -> dict:
    paints = shell()
    dressing(paints)
    if things:
        standins()
    return paints


# ---- The pictures

def truth(out: Path, draft: bool, hour: str, things: bool = True, pixels: float = 2) -> None:
    """The table rendered in one go at one hour, to look at and to check what the game mixes against."""
    rig.start(samples=24 if draft else 128); room(things); named = lights(); color(named, hour)
    frame(VIEW, pixels); rig.shoot(out / f"truth-{hour}")


def look(out: Path) -> None:
    """All three hours side by side, small and grainy, with a block for every loose thing: look.png."""
    import numpy as np
    from PIL import Image
    from tone import tone
    shots = []
    for hour in ("day", "dusk", "night"):
        truth(out, True, hour, True, 1)
        light = np.load(out / f"truth-{hour}.npy")[..., :3]
        shots.append((tone(light, rig.EXPOSURE) * 255 + 0.5).astype(np.uint8))
    Image.fromarray(np.concatenate(shots, axis=1), "RGB").save(out / "look.png")


def pictures(out: Path, draft: bool, hours=HOURS, web: Path = WEB) -> None:
    """The room and the bare table at each hour, as the game shows them: table-day.webp,
    table-dusk.webp, table-night.webp and the list of them, table-room.js."""
    import numpy as np
    from PIL import Image
    from tone import tone
    grain = np.random.default_rng(7)
    for hour in hours:
        truth(out, draft, hour, False, PER)
        colors = tone(np.load(out / f"truth-{hour}.npy")[..., :3], rig.EXPOSURE) * 255
        # A grain finer than one step of color keeps a dark wall from breaking into bands.
        colors = np.clip(colors + grain.uniform(0, 1, colors.shape), 0, 255).astype(np.uint8)
        Image.fromarray(colors, "RGB").save(web / f"table-{hour}.webp", quality=QUALITY, method=6)
    left, top, right, bottom = VIEW
    listing = {"view": [left, top, right - left, bottom - top], "per": PER, "size": [(right - left) * PER, (bottom - top) * PER],
               "hours": {hour: f"table-{hour}.webp" for hour in HOURS}}
    made = "// Made by Tools/browser-art/table.py. Don't change it by hand: change the script and run it again\n// (Tools/browser-art/README.md).\n"
    (web / "table-room.js").write_text(made + "export default " + json.dumps(listing, separators=(",", ":")) + ";\n")


if __name__ == "__main__":
    out = Path(sys.argv[1]).resolve(); out.mkdir(parents=True, exist_ok=True)
    draft = "draft" in sys.argv
    for word in sys.argv[2:]:
        if word.startswith("threads="):
            rig.THREADS = int(word.split("=")[1])
    for job in [a for a in sys.argv[2:] if a != "draft" and "=" not in a] or ["all"]:
        if job == "look":
            look(out)
        elif job.startswith("truth"):
            truth(out, draft, job.split("-")[1])
        else:
            pictures(out, draft, [job] if job in HOURS else HOURS)
