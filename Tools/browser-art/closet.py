"""Renders the closet of the browser game as light: python Tools/browser-art/closet.py <out> [draft] [open lamp shut truth-night-90 ...]

bake.py turns what this leaves in <out> into the pictures the game loads."""
import json
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import bpy
import rig
from rig import at, on_wall

LEFT, RIGHT, TOP, FLOOR = 96, 342, 34, 498
DEEP = 0.60


def room(shut: bool = False):
    # The paints of docs/visual-style.md ("Colors in the room"), a little grimier where hands and years have been.
    wall = rig.plaster("Wall", (0.50, 0.46, 0.40))
    inner = rig.plaster("Inner", (0.47, 0.44, 0.38), 0.5)
    trim = rig.gloss_paint("Trim", (0.56, 0.55, 0.50))
    floor = rig.boards("Floor", (0.17, 0.115, 0.075))
    u = rig.UNIT
    l, r, top = LEFT * u, RIGHT * u, (FLOOR - TOP) * u
    far = 3.2
    # The wall around the opening, the floor and the closet's inside.
    rig.box("WallL", (-far, 0, 0), (l, .1, 3.4), wall, 0)
    rig.box("WallR", (r, 0, 0), (far + 1, .1, 3.4), wall, 0)
    rig.box("WallT", (l, 0, top), (r, .1, 3.4), wall, 0)
    rig.box("Floor", (-far, -4, -.05), (far + 1, 0.1 + DEEP, 0), floor, 0)
    rig.box("Back", (l - .1, DEEP, 0), (r + .1, DEEP + .1, top + .2), inner, 0)
    rig.box("SideL", (l - .1, .1, 0), (l, DEEP, top + .2), inner, 0)
    rig.box("SideR", (r, .1, 0), (r + .1, DEEP, top + .2), inner, 0)
    rig.box("Lid", (l - .1, .1, top + .12), (r + .1, DEEP, top + .2), inner, 0)
    # Casing round the opening, and skirting along the wall and inside.
    w = 0.052
    for name, a, b in (("CaseL", (l - w, -.018, 0), (l + .004, .012, top + w)), ("CaseR", (r - .004, -.018, 0), (r + w, .012, top + w)), ("CaseT", (l - w - .012, -.024, top - .004), (r + w + .012, .012, top + w + .01))):
        rig.box(name, a, b, trim, .005)
    rig.box("SkirtL", (-far, -.014, 0), (l - w, 0, .085), trim, .004)
    rig.box("SkirtR", (r + w, -.014, 0), (far + 1, 0, .085), trim, .004)
    rig.box("SkirtB", (l, DEEP - .012, 0), (r, DEEP, .07), trim, .004)
    # A closet still: the rail the lamp hangs from, with two wire hangers pushed aside.
    steel = rig.metal("Steel", (0.55, 0.54, 0.52), .38)
    rail_z = top - .035
    bpy.ops.mesh.primitive_cylinder_add(radius=.0125, depth=r - l, location=((l + r) / 2, .27, rail_z), rotation=(0, 1.5708, 0)); bpy.context.object.data.materials.append(steel); rig.soft(bpy.context.object)
    for i, x in enumerate((l + .10, l + .135)):
        hanger(x, .27, rail_z, steel, 74 - i * 9)
    # The shelf on the right-hand wall, and the box the starter kit came in.
    wood = rig.boards("ShelfWood", (0.35, 0.31, 0.25), .5, "x")
    s = at(300, 322, .05).z
    rig.box("Shelf", (at(262, 0, .05).x, .05, s - .022), (r, .42, s), wood, .003)
    iron = rig.metal("Iron", (.35, .35, .36), .5)
    rig.box("BracketA", (r - .11, .07, s - .034), (r, .09, s - .022), iron, .002)
    rig.box("BracketB", (r - .014, .07, s - .13), (r, .09, s - .022), iron, .002)
    card = rig.cardboard(); tape = rig.plastic("Tape", (.50, .38, .20), .25)
    b0, b1, bz = at(266, 0, .12).x, r - .015, at(300, 446, .12).z
    rig.box("Kit", (b0, .12, 0), (b1, .40, bz), card, .004)
    rig.box("KitTape", ((b0 + b1) / 2 - .024, .1185, bz * .62), ((b0 + b1) / 2 + .024, .4015, bz + .0008), tape, 0)
    # Power for the lamp: an outlet by the closet and the cord along the floor.
    pale = rig.plastic("Pale", (.60, .57, .50), .35); dark = rig.plastic("Dark", (.03, .03, .032), .5)
    rig.model("Environment/Studio/SM_Outlet.glb", on_wall(22, 440, 0), {"Graybox_Label": pale, "Graybox_Paint": pale, "Graybox_Dark": dark}, round_by=.001)
    cord([(22 * u, -.012, (FLOOR - 446) * u), (22 * u, -.05, (FLOOR - 452) * u), (26 * u, -.05, .02), (40 * u, -.055, .006), (70 * u, -.075, .006), (LEFT * u + .02, -.05, .006), (LEFT * u + .05, .25, .006), (LEFT * u + .02, DEEP - .03, .01), (LEFT * u + .03, DEEP - .012, .5), (LEFT * u + .02, DEEP - .014, top)], dark)
    # The wall clock, without its hands: the game turns those.
    face = rig.plastic("Face", (.72, .69, .61), .5); rim = rig.plastic("Rim", (.045, .047, .052), .35)
    spot = on_wall(46, 96)
    rig.model("Environment/Studio/SM_WallClock.glb", (spot.x, 0, spot.z), {"Graybox_Plastic": rim, "Graybox_ClockFace": face, "Graybox_Dark": rim}, scale=.98)
    door(trim, shut)


def door(trim, shut):
    """The closet's own door: shut in its casing, or swung out into the room on the right."""
    import math
    u = rig.UNIT
    l, r, top = LEFT * u + .003, RIGHT * u - .003, (FLOOR - TOP) * u - .003
    before = set(bpy.data.objects)
    wide = r - l
    paint = rig.gloss_paint("DoorPaint", (0.58, 0.565, 0.52), .6)
    rig.box("Leaf", (0, 0, .016), (wide, .036, top), paint, .003)
    for z0, z1 in ((.12, top * .47), (top * .53, top - .11)):    # two sunk panels, each with a raised frame
        for a, b in (((.128, z0), (wide - .128, z0 + .03)), ((.128, z1 - .03), (wide - .128, z1)), ((.10, z0), (.13, z1)), ((wide - .13, z0), (wide - .10, z1))):
            rig.box("Frame", (a[0], -.011, a[1]), (b[0], .002, b[1]), paint, .004)
    brass = rig.metal("Brass", (.62, .45, .20), .34)
    bpy.ops.mesh.primitive_uv_sphere_add(radius=.028, location=(.055, -.045, top * .5)); knob = bpy.context.object; knob.data.materials.append(brass); rig.soft(knob)
    bpy.ops.mesh.primitive_cylinder_add(radius=.012, depth=.04, location=(.055, -.018, top * .5), rotation=(math.pi / 2, 0, 0)); bpy.context.object.data.materials.append(brass)
    things = [o for o in bpy.data.objects if o not in before]
    # Hung on the right. Open, it stands a little past square, so its inner face catches the lamp.
    angle = 0 if shut else 97
    swing = rig.Matrix.Translation((r, .002, 0)) @ rig.Matrix.Rotation(math.radians(angle), 4, "Z") @ rig.Matrix.Translation((-wide, 0, 0))
    bpy.context.view_layer.update()
    for thing in things:
        thing.matrix_world = swing @ thing.matrix_world


def hanger(x, y, z, paint, turn):
    import math
    pts = [(0, .035), (.012, .045), (.02, .03), (.008, .012), (0, -.005), (0, -.04), (-.19, -.13), (.19, -.13), (0, -.04)]
    t = math.radians(turn)
    cord([(x + a * math.cos(t), y + a * math.sin(t), z + b - .03) for a, b in pts], paint, .0016, False)


def cord(points, paint, thick=.0032, smooth=True):
    curve = bpy.data.curves.new("Cord", "CURVE"); curve.dimensions = "3D"; curve.bevel_depth = thick; curve.bevel_resolution = 3
    line = curve.splines.new("NURBS" if smooth else "POLY"); line.points.add(len(points) - 1)
    for p, c in zip(line.points, points): p.co = (*c, 1)
    if smooth: line.use_endpoint_u = True; line.order_u = 3
    o = bpy.data.objects.new("Cord", curve); o.data.materials.append(paint); bpy.context.scene.collection.objects.link(o); return o


LAMP_HEIGHTS = (25, 45, 65, 90, 115, 140)     # cm above the soil; the game fades between the two nearest
SOIL_Y, CM = 424, 2.5                         # where the soil is in the scene, and scene units to a cm


def lights(lamp_cm: float = 90):
    """Every light of the closet, white. Returns them by name."""
    u = rig.UNIT
    x = at(190, 0, .24).x
    return {
        "sky": None,
        "window": rig.area("Window", (-1.9, -2.1, 2.1), (.5, 0, .9), (1.0, 1.3), 60, (1, 1, 1)),
        "bulb": rig.ball("Bulb", (-.55, -1.25, 2.15), .05, 26, (1, 1, 1)),
        "street": rig.area("Street", (3.0, -1.6, 1.7), (.6, 0, .9), (.7, 1.1), 5.0, (1, 1, 1)),
        "lamp": rig.area("Lamp", (x, .24, at(190, SOIL_Y - lamp_cm * CM, .24).z), (x, .24, 0), (.32, .22), 30, (1, 1, 1), 170),
    }


def color(named: dict, hour: str = "night") -> None:
    """Gives the white lights the colors of an hour, for a picture that isn't mixed in the game."""
    sky = bpy.context.scene.world.node_tree.nodes["Background"]
    for name, share in rig.HOURS[hour].items():
        strength = max(share)
        tint = [c / strength for c in share] if strength else (1, 1, 1)
        if name == "sky":
            sky.inputs[0].default_value = (*tint, 1); sky.inputs[1].default_value = strength
        else:
            named[name].data.color = tint; named[name].data.energy *= strength


VIEW = (-40, -200, 400, 584)     # what a tall phone shows of the wall, with a little to spare at the sides
SHUT = (88, 26, 400, 584)       # what a shut door changes: the door itself and the strip where the open one stood


def note(out: Path) -> None:
    """What bake.py needs to know about the pictures passes() leaves: closet.json."""
    room_lights = ["window", "bulb", "street"]
    lamps = [f"lamp{number}" for number in range(len(LAMP_HEIGHTS))]
    (out / "closet.json").write_text(json.dumps({
        "view": VIEW, "per": 2, "lampHeights": LAMP_HEIGHTS,
        "targets": {
            "closet": {"lights": room_lights + lamps, "deep": lamps},
            "closet-shut": {"lights": room_lights + ["leak"], "deep": ["leak"], "cut": SHUT},
        },
    }))


def passes(out: Path, draft: bool, part: str) -> None:
    """The closet as light: one picture for each light, with the door open and with it shut."""
    note(out)
    whole, quick = (24, 24) if draft else (128, 64)      # light is smooth, so its pictures need fewer rays than the wall does
    if part in ("open", "all"):
        rig.start(whole); room(shut=False); named = lights()
        rig.frame(*VIEW, 2); rig.one_at_a_time({"sky": None}, out, "closet")
        bpy.context.scene.cycles.samples = quick
        rig.frame(*VIEW, 1); rig.one_at_a_time({k: v for k, v in named.items() if k not in ("sky", "lamp")}, out, "closet")
    if part in ("lamp", "all"):
        rig.start(quick); room(shut=False); named = lights()
        rig.frame(*VIEW, 1)
        for number, cm in enumerate(LAMP_HEIGHTS):
            named["lamp"].location.z = at(190, SOIL_Y - cm * CM, .24).z
            rig.one_at_a_time({f"lamp{number}": named["lamp"]}, out, "closet")
    if part in ("shut", "all"):
        rig.start(whole); room(shut=True); named = lights(65)
        rig.frame(*VIEW, 2); rig.one_at_a_time({"sky": None}, out, "closet-shut")
        bpy.context.scene.cycles.samples = quick
        rig.frame(*VIEW, 1); rig.one_at_a_time({**{k: v for k, v in named.items() if k not in ("sky", "lamp")}, "leak": named["lamp"]}, out, "closet-shut")


def truth(out: Path, draft: bool, hour: str, lamp_cm: float, shut: bool = False) -> None:
    """The same closet rendered in one go, to check what the game mixes against."""
    rig.start(samples=24 if draft else 128); room(shut=shut); named = lights(lamp_cm); color(named, hour)
    rig.frame(*VIEW, 2); rig.shoot(out / f"truth-{hour}-{int(lamp_cm)}{'-shut' if shut else ''}")


if __name__ == "__main__":
    out = Path(sys.argv[1]).resolve(); out.mkdir(parents=True, exist_ok=True)
    draft = "draft" in sys.argv
    for job in [a for a in sys.argv[2:] if a != "draft"] or ["all"]:
        if job == "note":
            note(out)
        elif job.startswith("truth"):
            _, hour, cm, *rest = job.split("-")
            truth(out, draft, hour, float(cm), bool(rest))
        else:
            passes(out, draft, job)
