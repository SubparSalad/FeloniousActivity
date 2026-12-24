"""Draws the closet's loose things for the browser game, each on a clear background with its own soft
shadow: python Tools/browser-art/closet_things.py <out> [draft] [names...]

Each is rendered standing in the closet's set, under the grow lamp. The set itself is out of the
picture, but its walls still throw their color onto the thing. Beside each picture goes a note
(<name>.json) that tells pack.py where the thing stands in the scene.
"""
import json
import math
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import bpy
import closet
import rig
from rig import at

U = rig.UNIT
G = "Growing/"


def pot(kind: str):
    """The felt pot. The soil is part of the picture: empty, dry or wet, and the game fades between them.
    "soaked" is a pot kept too wet: the felt dark with damp from the bottom up, standing in its own puddle."""
    felt = rig.fabric("Felt", (.15, .155, .17))
    if kind == "soaked":
        damp = rig.Paint("Damp")
        high = damp.node("ShaderNodeSeparateXYZ", {"Vector": damp.node("ShaderNodeNewGeometry").outputs["Position"]}).outputs["Z"]
        edge = damp.node("ShaderNodeMath", {0: high, 1: damp.node("ShaderNodeMath", {0: damp.noise(40, 4), 1: .05}, operation="MULTIPLY").outputs[0]}, operation="ADD").outputs[0]
        damp.set(Base_Color=damp.ramp(edge, [(.115, (.035, .037, .043)), (.135, (.15, .155, .17))]), Roughness=damp.ramp(edge, [(.115, (.45,) * 3), (.135, (.95,) * 3)]))
        damp.bump(damp.noise(900, 2), .5, .001)
        felt = damp.material
    earth = rig.soil("Soil", kind in ("wet", "soaked"))
    where = at(190, 481, .22)
    rig.model(G + "SM_Pot_Fabric11L.glb", (where.x, .22, 0), {"Graybox_Fabric": felt, "Graybox_Soil": earth}, scale=1.10)
    top = .242
    for thing in [o for o in bpy.data.objects if o.name.startswith("SM_Pot")]:
        thing.location.z += .001
    if kind == "soaked":
        water = rig.Paint("Water").set(Base_Color=(.02, .024, .03), Roughness=.03, Alpha=.62)     # wet boards go dark and shine
        rig.model(G + "SM_Puddle.glb", (where.x + .012, .20, .0008), {"Graybox_Water": water.material}, scale=.86)
    if kind != "empty":
        crumbs(where.x, .22, top - .022, .143, earth)
    else:
        for thing in bpy.data.objects:
            for slot in thing.material_slots:
                if slot.material == earth:
                    slot.material = rig.plastic("Inside", (.012, .012, .014), .9)


def crumbs(x, y, z, radius, paint):
    """A mound of loose soil: a fine disc, pushed up and down by noise."""
    bpy.ops.mesh.primitive_grid_add(x_subdivisions=90, y_subdivisions=90, size=2 * radius, location=(x, y, z))
    disc = bpy.context.object
    for v in disc.data.vertices:                                      # a square sheet, drawn in to a round one
        a, b = v.co.x / radius, v.co.y / radius
        v.co.x, v.co.y = v.co.x * math.sqrt(1 - b * b / 2), v.co.y * math.sqrt(1 - a * a / 2)
    for v in disc.data.vertices:
        r = math.hypot(v.co.x, v.co.y) / radius
        n = __import__("mathutils").noise
        v.co.z += .014 * (1 - r * r) + .007 * n.noise(v.co * 60) + .004 * n.noise(v.co * 150)
    disc.data.materials.append(paint); rig.soft(disc)


def can(pouring: bool = False):
    """The watering can, its spout to the right (the game turns it round). Pouring, it hangs in the air, tipped."""
    tin = rig.plastic("CanBlue", (.115, .185, .27), .38)
    steel = rig.metal("CanSteel", (.60, .62, .65), .35)
    where = at(190, 488, .12)
    lift, turn = (.20, (0, 66, -10)) if pouring else (0, (0, 0, -38))
    things = rig.model(G + "SM_WateringCan_4L.glb", (where.x - .03, .12, lift), {"Graybox_Plastic": tin, "Graybox_Metal": steel}, turn=turn, scale=.62)
    # Where the water leaves it: the point of the model that reaches farthest along its spout.
    bpy.context.view_layer.update()
    tip = max((thing.matrix_world @ v.co for thing in things for v in thing.data.vertices), key=lambda point: (point - things[0].matrix_world.translation) @ (things[0].matrix_world.to_3x3() @ rig.Vector((1, 0, 0))))
    return {"spout": [round(v, 1) for v in rig.seen(tip)]}


def jar(level: int):
    """The stash jar on the kit box: clear glass, a screw lid, and the buds showing through. No fog on the glass."""
    shelf = at(300, 446, .12).z       # the top of the box the kit came in (closet.py)
    x = at(302, 0, .2).x
    bpy.context.scene.cycles.film_transparent_glass = True      # what is behind the glass is the game's to show
    bud = rig.Paint("JarBud"); bud.set(Base_Color=bud.ramp(bud.noise(260, 3), [(.35, (.06, .13, .035)), (.65, (.15, .24, .07))]), Roughness=.7)
    bud.bump(bud.noise(420, 3), .8, .003)
    paper = rig.plastic("JarLabel", (.72, .68, .58), .7)
    rig.model("Products/SM_StashJar.glb", (x, .2, shelf), {"Graybox_Glass": rig.glass("JarGlass"), "Graybox_Metal": rig.metal("JarLid", (.42, .43, .45), .42), "Graybox_Label": paper}, scale=1.9)
    for thing in rig.model("Products/SM_StashJar_Fill.glb", (x, .2, shelf + .004), {"Graybox_Bud": bud.material}, scale=1.9):
        thing.scale.z *= (.34, .66, 1.0)[level - 1]



def label(name, picture, x0, x1, z0, z1, rough=.55):
    """Print laid onto whatever faces us between x0 to x1 and z0 to z1."""
    p = rig.Paint(name)
    place = p.node("ShaderNodeSeparateXYZ", {"Vector": p.node("ShaderNodeNewGeometry").outputs["Position"]})
    u = p.node("ShaderNodeMapRange", {0: place.outputs["X"], 1: x0, 2: x1}).outputs[0]
    v = p.node("ShaderNodeMapRange", {0: place.outputs["Z"], 1: z0, 2: z1}).outputs[0]
    image = p.node("ShaderNodeTexImage", {"Vector": p.node("ShaderNodeCombineXYZ", {"X": u, "Y": v}).outputs[0]})
    image.image = bpy.data.images.load(str(picture)); image.extension = "EXTEND"
    p.set(Base_Color=image.outputs[0], Roughness=rough)
    p.bump(p.noise(45, 5), .35, .004)
    return p.material


def print_label(path, size, paint):
    from PIL import Image, ImageDraw, ImageFont
    im = Image.new("RGB", size); paint(im, ImageDraw.Draw(im), lambda px: ImageFont.truetype(str(FONT), px)); im.save(path)


FONT = next(iter(sorted(rig.REPO.glob("**/Inter*Bold*.ttf"))), Path("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"))


def soil_bag(out):
    """A half-used bag of soil, sagging, its top rolled down."""
    def art(im, d, font):
        d.rectangle((0, 0, 400, 520), fill=(70, 52, 38)); d.rectangle((0, 0, 400, 90), fill=(46, 58, 40)); d.rectangle((0, 420, 400, 520), fill=(46, 58, 40))
        d.rounded_rectangle((52, 150, 348, 340), 14, fill=(214, 203, 178)); d.text((200, 214), "SOIL", font=font(112), fill=(52, 42, 32), anchor="mm")
        d.text((200, 298), "10 LITERS", font=font(38), fill=(96, 80, 62), anchor="mm")
    picture = out / "_soil.png"; print_label(picture, (400, 520), art)
    shelf = at(300, 322, .05).z
    x = at(287, 0, .2).x; wide, high, deep = .165, .222, .10
    paint = label("Bag", picture, x - wide / 2, x + wide / 2, shelf, shelf + high, .5)
    bpy.ops.mesh.primitive_cube_add(size=1, location=(x, .2, shelf + high / 2)); bag = bpy.context.object
    bag.scale = (wide, deep, high); bpy.ops.object.transform_apply(location=False, rotation=False)
    bpy.ops.object.mode_set(mode="EDIT"); bpy.ops.mesh.subdivide(number_cuts=20); bpy.ops.object.mode_set(mode="OBJECT")
    noise = __import__("mathutils").noise
    for v in bag.data.vertices:
        t = v.co.z / high + .5                                     # 0 at the bottom, 1 at the top
        fat = 1.05 - .20 * t + .10 * math.sin(math.pi * min(1, t * 1.3))
        pinch = 1 - .72 * max(0, (t - .72) / .28) ** 1.4
        round_off = 1 - .20 * (abs(v.co.x) / (wide / 2)) ** 4
        v.co.x *= fat; v.co.y *= fat * pinch * round_off
        v.co += noise.noise_vector(v.co * 16) * .010 + noise.noise_vector(v.co * 45) * .003
        v.co.z = max(v.co.z, -high / 2)
    bag.data.materials.append(paint); rig.soft(bag)


def seeds(out):
    def art(im, d, font):
        d.rectangle((0, 0, 260, 360), fill=(226, 216, 192)); d.rectangle((0, 0, 260, 66), fill=(150, 118, 62))
        d.text((130, 34), "SEEDS", font=font(46), fill=(240, 232, 212), anchor="mm")
        for a in range(-3, 4):                                       # one leaf, seven fingers
            t = math.radians(a * 27); long = 118 - abs(a) * 17; cx, cy = 130, 268
            tip = (cx + long * math.sin(t), cy - long * math.cos(t)); side = (13 * math.cos(t), 13 * math.sin(t)); mid = (cx + long * .5 * math.sin(t), cy - long * .5 * math.cos(t))
            d.polygon([(cx, cy), (mid[0] + side[0], mid[1] + side[1]), tip, (mid[0] - side[0], mid[1] - side[1])], fill=(74, 110, 52))
        d.line((130, 268, 130, 316), fill=(74, 110, 52), width=6)
    picture = out / "_seeds.png"; print_label(picture, (260, 360), art)
    shelf = at(300, 322, .05).z; x = at(323, 0, .09).x
    wide, high = .088, .122
    paint = label("Packet", picture, x - wide / 2, x + wide / 2, shelf, shelf + high, .6)
    thing = rig.box("Packet", (x - wide / 2, .09, shelf), (x + wide / 2, .097, shelf + high), paint, .0015)
    lean = rig.Matrix.Translation((x, .09, shelf)) @ rig.Matrix.Rotation(math.radians(-14), 4, "X") @ rig.Matrix.Rotation(math.radians(5), 4, "Y") @ rig.Matrix.Translation((-x, -.09, -shelf))
    bpy.context.view_layer.update(); thing.matrix_world = lean @ thing.matrix_world


def lamp(y: float):
    """The grow lamp with its lit side at `y` of the scene. Hung high, we see its lit underside; hung low, its back."""
    dark = rig.plastic("Anodized", (.03, .031, .035), .36); fins = rig.metal("Fins", (.30, .31, .33), .4)
    where = at(190, y, .24)
    rig.model(G + "SM_GrowLamp_GC75.glb", (where.x, .24, where.z + .065 * 1.06), {"Gear_Anodized": dark, "Gear_Heatsink": fins, "Gear_Board": rig.glow("Board", rig.LAMP, 5), "Graybox_Emitter": rig.glow("Chips", (1, .9, .76), 30),
              "Graybox_Plastic": rig.plastic("Driver", (.33, .34, .36), .45), "Graybox_Dark": dark}, scale=1.06)


LAMPS = {"lamp-high": 100, "lamp-mid": 230, "lamp-low": 350}    # the scene height each lamp picture is seen at
LAMP_CM = {name: (closet.SOIL_Y - y) / closet.CM for name, y in LAMPS.items()}

DIM = {"pot-dry": 0.62, "pot-empty": 1.2, "pot-soaked": 1.2}   # shown darker or lighter than rendered (pack.py): soil that reads as soil, felt that isn't a black hole
SOIL_TOP = [190, 423.5, 35, 11.5]     # the soil as the camera sees it: an oval, by its middle and its two half widths

#          what draws it      the box it fills (scene units)   it stands on something, and the oval that is kept of it
THINGS = {
    "pot-empty": (lambda out: pot("empty"), (112, 408, 268, 508), True, None),
    "pot-dry": (lambda out: pot("dry"), (112, 408, 268, 508), True, SOIL_TOP),
    "pot-wet": (lambda out: pot("wet"), (112, 408, 268, 508), True, SOIL_TOP),
    "pot-soaked": (lambda out: pot("soaked"), (112, 408, 268, 508), True, None),
    "can": (lambda out: can(), (142, 424, 252, 504), True, None),
    "can-pour": (lambda out: can(True), (120, 330, 270, 470), None, None),
    "soil-bag": (soil_bag, (250, 256, 318, 334), True, None),
    "seeds": (seeds, (300, 280, 346, 334), True, None),
    "jar-1": (lambda out: jar(1), (270, 396, 334, 456), True, None),
    "jar-2": (lambda out: jar(2), (270, 396, 334, 456), True, None),
    "jar-3": (lambda out: jar(3), (270, 396, 334, 456), True, None),
    **{name: ((lambda y: lambda out: lamp(y))(y), (130, y - 36, 250, y + 20), None, None) for name, y in LAMPS.items()},
}

if __name__ == "__main__":
    out = Path(sys.argv[1]).resolve(); out.mkdir(parents=True, exist_ok=True)
    draft = "draft" in sys.argv
    for name in [a for a in sys.argv[2:] if a != "draft"] or THINGS:
        draw, view, ground, oval = THINGS[name]
        rig.start(32 if draft else 200)
        closet.room()
        closet.shelf(); closet.kit_box()      # what the soil bag, the seeds and the jar stand on
        # The closet's own light: the grow lamp over everything, and what little of the room gets in at night.
        closet.color(closet.lights(LAMP_CM.get(name, 65)), "night")
        # The set shows nothing but the shadow the thing throws on it, and its color on the thing.
        rig.catch_shadow([o for o in bpy.data.objects if o.type in ("MESH", "CURVE")])
        if ground is None:
            rig.hide([o for o in bpy.data.objects if o.type in ("MESH", "CURVE")])
        note = draw(out) or {}
        x = (view[0] + view[2]) / 2 * U; z = (closet.FLOOR - (view[1] + view[3]) / 2) * U
        rig.area("Rim", (x + .55, .5, z + .30), (x, .2, z), .25, 1.4, (.55, .70, 1.0))
        rig.frame(*view, 3)
        rig.shoot(out / name, clear=True)
        (out / f"{name}.json").write_text(json.dumps({"box": view, "per": 3, **({"oval": oval} if oval else {}), **({"dim": DIM[name]} if name in DIM else {}), **note}))
