"""Renders the closet of the browser game as light: python Tools/browser-art/closet.py <out> [draft] [open lamp lamp-left shut kit truth-night-90 truth-night-90-pair ...]

The closet has room for three pots, so its wall has nothing standing on the floor or hanging on the right. The soil
bag, the seeds and the stash jar are still in the closet for now, so the shelf and the starter kit's box are rendered
once more as a picture of their own corner ("closet-kit"), which the game lays over the wall. The grow lamp is rendered
in three places: alone in the middle, and on the left and on the right of a pair.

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
CLOCK = (40, 96, 0.72)       # where the wall clock hangs, in scene units, and its size beside the model's own (closet.js turns its hands there)
OUTLET = (0.11, 0.25)        # the lamp's outlet on the back wall: meters from the left corner, and above the floor


def room(shut: bool = False):
    # The paints of docs/look/visual-style.md ("Colors in the room"), a little grimier where hands and years have been.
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
    # Power for the lamp: an outlet low on the closet's back wall, and the cord from its plug up the corner to the rail.
    # (It was outside by the door at first, with the cord under the door. The developer asked why: there was no reason.)
    pale = rig.plastic("Pale", (.60, .57, .50), .35); dark = rig.plastic("Dark", (.03, .03, .032), .5)
    ox, oz = l + OUTLET[0], OUTLET[1]
    rig.model("Environment/Studio/SM_Outlet.glb", (ox, DEEP - .0005, oz), {"Graybox_Label": pale, "Graybox_Paint": pale, "Graybox_Dark": dark}, round_by=.001)
    rig.box("Plug", (ox - .011, DEEP - .034, oz - .036), (ox + .011, DEEP - .010, oz - .014), dark, .003)
    cord([(ox, DEEP - .030, oz - .030), (ox, DEEP - .050, oz - .075), (ox - .035, DEEP - .050, oz - .140), (l + .045, DEEP - .030, oz - .100),
          (l + .028, DEEP - .014, oz + .05), (l + .030, DEEP - .012, .9), (l + .020, DEEP - .014, top)], dark)
    # The wall clock, without its hands: the game turns those. It hangs clear of the door's casing: the strip of wall
    # between the edge of a phone's screen and the casing is 83 units wide, and a clock that fills it looks jammed in.
    face = rig.plastic("Face", (.72, .69, .61), .5); rim = rig.plastic("Rim", (.045, .047, .052), .35)
    spot = on_wall(*CLOCK[:2])
    rig.model("Environment/Studio/SM_WallClock.glb", (spot.x, 0, spot.z), {"Graybox_Plastic": rim, "Graybox_ClockFace": face, "Graybox_Dark": rim}, scale=.98 * CLOCK[2])
    door(trim, shut)


def shelf():
    """The shelf on the right-hand wall, where the soil bag and the seeds stand until they move to the table."""
    r = RIGHT * rig.UNIT
    wood = rig.boards("ShelfWood", (0.35, 0.31, 0.25), .5, "x")
    s = at(300, 322, .05).z
    iron = rig.metal("Iron", (.35, .35, .36), .5)
    return [rig.box("Shelf", (at(262, 0, .05).x, .05, s - .022), (r, .42, s), wood, .003),
            rig.box("BracketA", (r - .11, .07, s - .034), (r, .09, s - .022), iron, .002),
            rig.box("BracketB", (r - .014, .07, s - .13), (r, .09, s - .022), iron, .002)]


def kit_box():
    """The box the starter kit came in, where the stash jar stands until it moves to the table."""
    r = RIGHT * rig.UNIT
    card = rig.cardboard(); tape = rig.plastic("Tape", (.50, .38, .20), .25)
    b0, b1, bz = at(266, 0, .12).x, r - .015, at(300, 446, .12).z
    return [rig.box("Kit", (b0, .12, 0), (b1, .40, bz), card, .004),
            rig.box("KitTape", ((b0 + b1) / 2 - .024, .1185, bz * .62), ((b0 + b1) / 2 + .024, .4015, bz + .0008), tape, 0)]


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
# Where a lamp hangs, in cm to the side of the middle pot: the one lamp, and the two of a pair. Each place's pictures
# are named for it, with the height's number: lamp0 to lamp5, left0 to left5, right0 to right5. The door hangs on one
# side only, so the right isn't the left in a mirror.
LAMP_PLACES = {"lamp": 0, "left": -20, "right": 20}
SOIL_Y, CM = 424, 2.5                         # where the soil is in the scene, and scene units to a cm


def lamp_at(side_cm: float, lamp_cm: float):
    """Where the grow lamp's light is: this far to the side of the middle pot and this high above its soil."""
    return (at(190 + side_cm * CM, 0, .24).x, .24, at(190, SOIL_Y - lamp_cm * CM, .24).z)


def grow_lamp(name: str, side_cm: float, lamp_cm: float):
    where = lamp_at(side_cm, lamp_cm)
    return rig.area(name, where, (where[0], .24, 0), (.32, .22), 30, (1, 1, 1), 170)


def lights(lamp_cm: float = 90):
    """Every light of the closet, white, with one lamp in the middle. Returns them by name."""
    return {
        "sky": None,
        "window": rig.area("Window", (-1.9, -2.1, 2.1), (.5, 0, .9), (1.0, 1.3), 60, (1, 1, 1)),
        "bulb": rig.ball("Bulb", (-.55, -1.25, 2.15), .05, 26, (1, 1, 1)),
        "street": rig.area("Street", (3.0, -1.6, 1.7), (.6, 0, .9), (.7, 1.1), 5.0, (1, 1, 1)),
        "lamp": grow_lamp("Lamp", 0, lamp_cm),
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
KIT = (230, 148, 346, 540)      # what the shelf and the box change: the corner they are in, and their shadows


def note(out: Path) -> None:
    """What bake.py needs to know about the pictures passes() leaves: closet.json."""
    room_lights = ["window", "bulb", "street"]
    lamps = [f"{place}{number}" for place in LAMP_PLACES for number in range(len(LAMP_HEIGHTS))]
    (out / "closet.json").write_text(json.dumps({
        "view": VIEW, "per": 2, "lampHeights": LAMP_HEIGHTS,
        "targets": {
            "closet": {"lights": room_lights + lamps, "deep": lamps},
            "closet-shut": {"lights": room_lights + ["leak"], "deep": ["leak"], "cut": SHUT},
            # The pair never hangs over the shelf and the box: they are gone by the time it can be bought.
            "closet-kit": {"lights": room_lights + lamps[:len(LAMP_HEIGHTS)], "deep": lamps[:len(LAMP_HEIGHTS)], "cut": KIT},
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
    if part in ("lamp", "all") or part.startswith("lamp-"):     # "lamp-left" renders one place's alone
        rig.start(quick); room(shut=False); named = lights()
        rig.frame(*VIEW, 1)
        for place, side in LAMP_PLACES.items():
            if part.startswith("lamp-") and part != f"lamp-{place}":
                continue
            for number, cm in enumerate(LAMP_HEIGHTS):
                named["lamp"].location = lamp_at(side, cm)
                rig.one_at_a_time({f"{place}{number}": named["lamp"]}, out, "closet")
    if part in ("shut", "all"):
        rig.start(whole); room(shut=True); named = lights(65)
        rig.frame(*VIEW, 2); rig.one_at_a_time({"sky": None}, out, "closet-shut")
        bpy.context.scene.cycles.samples = quick
        rig.frame(*VIEW, 1); rig.one_at_a_time({**{k: v for k, v in named.items() if k not in ("sky", "lamp")}, "leak": named["lamp"]}, out, "closet-shut")
    if part in ("kit", "all"):
        rig.start(whole); room(shut=False); shelf(); kit_box(); named = lights(); only(KIT)
        rig.frame(*VIEW, 2); rig.one_at_a_time({"sky": None}, out, "closet-kit")
        bpy.context.scene.cycles.samples = quick
        rig.frame(*VIEW, 1); rig.one_at_a_time({k: v for k, v in named.items() if k not in ("sky", "lamp")}, out, "closet-kit")
        for number, cm in enumerate(LAMP_HEIGHTS):
            named["lamp"].location = lamp_at(0, cm)
            rig.one_at_a_time({f"lamp{number}": named["lamp"]}, out, "closet-kit")


def only(box) -> None:
    """Renders just this box of the scene, and a little round it: the rest of the picture stays black."""
    left, top, right, bottom = VIEW
    wide, high, over = right - left, bottom - top, 8
    render = bpy.context.scene.render
    render.use_border, render.use_crop_to_border = True, False
    render.border_min_x, render.border_max_x = (box[0] - over - left) / wide, (box[2] + over - left) / wide
    render.border_min_y, render.border_max_y = (bottom - box[3] - over) / high, (bottom - box[1] + over) / high


def truth(out: Path, draft: bool, hour: str, lamp_cm: float, how: str = "") -> None:
    """The same closet rendered in one go, to check what the game mixes against. `how` is "shut" for the door
    shut, "pair" for two lamps at one height, or nothing."""
    rig.start(samples=24 if draft else 128); room(shut=how == "shut"); named = lights(lamp_cm); color(named, hour)
    if how == "pair":
        one = named["lamp"]; one.location = lamp_at(LAMP_PLACES["left"], lamp_cm)
        two = grow_lamp("Lamp2", LAMP_PLACES["right"], lamp_cm); two.data.color = one.data.color; two.data.energy = one.data.energy
    rig.frame(*VIEW, 2); rig.shoot(out / f"truth-{hour}-{int(lamp_cm)}{'-' + how if how else ''}")


if __name__ == "__main__":
    out = Path(sys.argv[1]).resolve(); out.mkdir(parents=True, exist_ok=True)
    draft = "draft" in sys.argv
    for job in [a for a in sys.argv[2:] if a != "draft"] or ["all"]:
        if job == "note":
            note(out)
        elif job.startswith("truth"):
            _, hour, cm, *rest = job.split("-")
            truth(out, draft, hour, float(cm), *rest)
        else:
            passes(out, draft, job)
