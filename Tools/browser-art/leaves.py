"""Draws the parts the browser game grows its plant from: python Tools/browser-art/leaves.py <out> [draft] [names...]

The simulation decides how the plant looks, a little differently every hour, so it can't be one
picture. The game puts it together from these: fan leaves of one, three, five and seven fingers (a
plant grows them in that order), each seen from a few sides, the two round seed leaves, a dead
leaf, and the buds. Every leaf is green here. The game turns a leaf yellow or burns its tips itself
(Tools/prototype/web/liveplant.js), so this also writes down where each finger ends: <name>.json.
"""
import json
import math
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import bpy
import rig
from mathutils import Matrix, Vector, noise

U = rig.UNIT
# How a leaf is turned: how far round the stem toward us, and how much its face tips our way.
SIDES = {"side": (4, 40), "near": (38, 46), "far": (-34, 34)}
# The fingers of a leaf: the angle each leaves the stalk at, and its share of the middle one's length.
FANS = {
    7: [(0, 1.0), (21, .90), (-21, .90), (45, .70), (-45, .70), (78, .40), (-78, .40)],
    5: [(0, 1.0), (24, .86), (-24, .86), (54, .56), (-54, .56)],
    3: [(0, 1.0), (32, .70), (-32, .70)],
    1: [(0, 1.0)],
}
LONG = {7: 60, 5: 44, 3: 26, 1: 14, "seed": 11}    # scene units: the middle finger of each at its biggest
BROAD = {7: .125, 5: .135, 3: .16, 1: .22, "seed": .30}   # how wide a finger is for its length: young leaves are rounder
LEAVES = {f"leaf{n}-{side}": (n, "green", side) for n in FANS for side in SIDES if n == 7 or side != "far"}
LEAVES.update({"dead-side": (7, "dead", "side"), "dead-near": (7, "dead", "near"), "seedleaf": ("seed", "green", "side")})
FINE = {"far": 2}                    # pixels to a scene unit; 3 for the rest. A leaf behind the stem can be softer.


def box(shape):
    """The box a leaf fills, in scene units round the point where its stalk leaves the stem."""
    share = LONG[shape] / 60
    return (math.floor(-10 * share), math.floor(-44 * share), math.ceil(76 * share), math.ceil(44 * share))


def blade_paint(state: str):
    """A leaf lets light through, which is what makes it look alive: brightest where it is thinnest."""
    p = rig.Paint(f"Leaf-{state}")
    uv = p.node("ShaderNodeSeparateXYZ", {"Vector": p.node("ShaderNodeTexCoord").outputs["UV"]})
    along, across = uv.outputs["X"], uv.outputs["Y"]             # 0 to 1 along a finger, -1 to 1 across it
    side = p.node("ShaderNodeMath", {0: across}, operation="ABSOLUTE").outputs[0]
    slant = p.node("ShaderNodeMath", {0: along, 1: p.node("ShaderNodeMath", {0: side, 1: .13}, operation="MULTIPLY").outputs[0]}, operation="SUBTRACT").outputs[0]
    ribs = p.node("ShaderNodeMath", {0: p.node("ShaderNodeMath", {0: slant, 1: 13.0}, operation="MULTIPLY").outputs[0]}, operation="FRACT").outputs[0]
    veins = p.ramp(ribs, [(0.0, (1, 1, 1)), (0.10, (0, 0, 0)), (0.90, (0, 0, 0)), (1.0, (1, 1, 1))])
    spine = p.ramp(side, [(0.0, (1, 1, 1)), (0.10, (0, 0, 0))])
    vein = p.blend(1.0, spine, p.blend(.6, (0, 0, 0), veins), "LIGHTEN")
    body, light, line = {
        "green": ((.050, .135, .026), (.10, .22, .045), (.17, .30, .09)),
        "dead": ((.135, .085, .040), (.21, .14, .07), (.10, .06, .03)),
    }[state]
    color = p.ramp(p.noise(70, 5, world=False), [(.32, body), (.70, light)])
    color = p.blend(p.blend(.75, (0, 0, 0), vein), color, line)
    through = 0.0 if state == "dead" else 0.42
    p.set(Base_Color=color, Roughness=.48, Specular_IOR_Level=.4)
    p.bump(p.blend(.5, vein, p.noise(200, 3, world=False)), .35, .0012)
    # Half of the light goes through and comes out on the other side.
    glow = p.node("ShaderNodeBsdfTranslucent", {"Color": p.blend(.55, color, light)}).outputs[0]
    mix = p.node("ShaderNodeMixShader", {0: through})
    p.tree.links.new(p.shader.outputs[0], mix.inputs[1]); p.tree.links.new(glow, mix.inputs[2])
    p.tree.links.new(mix.outputs[0], p.tree.nodes["Material Output"].inputs[0])
    return p.material


def finger(verts, faces, uvs, root, turn, long, state, seed, broad=.125, teeth=True):
    """One finger of a leaf: saw-toothed, folded along its spine, and bent by its own weight.
    Returns which of the points is its tip."""
    rows, half = 40, 4
    sag = {"green": .16, "dead": .5}[state]
    fold = {"green": .34, "dead": 1.3}[state]
    wide = long * (broad if state == "green" else broad * .56)
    curl = {"dead": -2.6}.get(state, 0)
    first = len(verts); x = z = 0.0; pitch = 0.0
    for i in range(rows + 1):
        t = i / rows
        if i:
            pitch += (-sag * 1.6 * t + (curl * max(0, t - .62) * 3.4 if curl else 0)) / rows * 2
            x += math.cos(pitch) * long / rows; z += math.sin(pitch) * long / rows
        shape = math.sin(math.pi * min(1, t ** .80 * .985 + .015)) ** .86 * (1 - .28 * t)
        tooth = 1 - .24 * ((t * 13) % 1) * (0.25 + .75 * min(1, t * 5)) * (1 if teeth and .05 < t < .97 else 0)
        for j in range(-half, half + 1):
            s = j / half
            y = wide * shape * s * (tooth if abs(j) == half else 1 - .05 * abs(s))
            lift = fold * abs(y) * .75 + .0011 * noise.noise(Vector((x * 90, y * 90, seed)))
            lift += .05 * wide * math.sin(t * 34 + seed) * abs(s) ** 2
            c, d = math.cos(turn), math.sin(turn)
            verts.append(Vector((x * c - y * d, x * d + y * c, z + lift)) + root)
            uvs.append((t, s))
    across = 2 * half + 1
    for i in range(rows):
        for j in range(across - 1):
            a = first + i * across + j
            faces.append((a, a + 1, a + across + 1, a + across))
    return first + rows * across + half


def fan(shape, state: str, side: str):
    """A whole leaf with its stalk leaving the point (0, 0) of the box to the right.
    Returns where its fingers end, as the camera will see them: [x, y, how long the finger is] in scene units."""
    around, tip = SIDES[side]
    verts, faces, uvs, ends = [], [], [], []
    long = LONG[shape] * U
    fingers = FANS.get(shape, [(0, 1.0)])
    spread = .34 if state == "dead" else 1.0
    for k, (angle, share) in enumerate(fingers):
        reach = long * share * (.96 + .08 * noise.random())
        ends.append((finger(verts, faces, uvs, Vector((0, 0, .0006 * k)), math.radians(angle * spread), reach, state, k * 7.3 + len(side), BROAD[shape], shape != "seed"), reach))
    mesh = bpy.data.meshes.new("Leaf"); mesh.from_pydata(verts, [], faces)
    layer = mesh.uv_layers.new()
    for loop in mesh.loops: layer.data[loop.index].uv = uvs[loop.vertex_index]
    leaf = bpy.data.objects.new("Leaf", mesh); bpy.context.scene.collection.objects.link(leaf)
    mesh.materials.append(blade_paint(state)); rig.soft(leaf); mesh.set_sharp_from_angle(angle=math.radians(85))
    origin = rig.on_wall(0, 0, floor=0)
    drop = 40 if state == "dead" else 0
    stalk = (.10 if shape == "seed" else .28) * long
    # Tip the face our way, turn it round the stem, and hang it from the end of its stalk.
    turn = Matrix.Rotation(math.radians(-around), 4, "Z") @ Matrix.Rotation(math.radians(6 + drop), 4, "Y") @ Matrix.Rotation(math.radians(tip), 4, "X")
    end = Matrix.Rotation(math.radians(-around), 4, "Z") @ Vector((stalk, 0, stalk * (.18 if not drop else -.1)))
    leaf.matrix_world = Matrix.Translation(origin + end) @ turn
    stem = rig.Paint("Stalk"); stem.set(Base_Color=(.12, .075, .035) if state == "dead" else (.14, .19, .055), Roughness=.5)
    curve = bpy.data.curves.new("Stalk", "CURVE"); curve.dimensions = "3D"; curve.bevel_depth = .0034 * min(1, .35 + long / (60 * U) * .65); curve.bevel_resolution = 3
    line = curve.splines.new("BEZIER"); line.bezier_points.add(1)
    a, b = line.bezier_points
    a.co = origin; b.co = origin + end; a.handle_right = origin + end * .4 + Vector((0, 0, .010 * long / (60 * U))); a.handle_left = origin; b.handle_left = origin + end * .8 + Vector((0, 0, .004 * long / (60 * U))); b.handle_right = b.co; b.radius = .7
    o = bpy.data.objects.new("Stalk", curve); curve.materials.append(stem.material); bpy.context.scene.collection.objects.link(o)
    return [[*rig.seen(leaf.matrix_world @ mesh.vertices[index].co, floor=0), reach / U] for index, reach in ends]


# ---- Buds: swollen green cups packed round a stem, hairs growing out between them, frost on top

RIPENESS = {"young": 0.0, "ripe": 1.0, "over": 2.0}
SHAPES = {"top": (54, 13, (-22, -64, 22, 8)), "small": (17, 6.5, (-13, -26, 13, 6))}   # units long, half as wide, the box


def cup_paint(ripe: float):
    p = rig.Paint("Cup")
    body, light = {0.0: ((.085, .19, .040), (.17, .31, .080)), 1.0: ((.095, .175, .042), (.22, .32, .095)), 2.0: ((.17, .13, .045), (.30, .24, .09))}[ripe]
    each = p.node("ShaderNodeObjectInfo").outputs["Random"]
    color = p.blend(.5, p.ramp(each, [(0, body), (1, light)]), p.ramp(p.noise(420, 3), [(.35, body), (.65, light)]))
    frost = p.ramp(p.noise(1500, 1), [(.60 - .03 * min(ripe, 1), (0, 0, 0)), (.68 - .03 * min(ripe, 1), (1, 1, 1))])
    color = p.blend(p.blend(.85 if ripe else .35, (0, 0, 0), frost), color, (.74, .74, .62) if ripe < 2 else (.66, .50, .28))
    p.set(Base_Color=color, Roughness=.5, Subsurface_Weight=.25, Subsurface_Radius=(.004, .006, .002), Subsurface_Scale=.4)
    return p.material


def bud(shape: str, ripeness: str):
    import random
    dice = random.Random(5 if shape == "top" else 9)      # where the cups stand: the same at every ripeness
    hairs = random.Random(3)
    ripe = RIPENESS[ripeness]
    long, half, _ = SHAPES[shape]
    origin = rig.on_wall(0, 0, floor=0)
    paint = cup_paint(ripe)
    hair = rig.Paint("Hair"); hair.set(Base_Color=[(.80, .76, .58), (.62, .22, .035), (.27, .10, .03)][int(ripe)], Roughness=.5)
    leaf_paint = blade_paint("green" if ripe < 2 else "dead")
    bpy.ops.mesh.primitive_uv_sphere_add(segments=14, ring_count=10, radius=1); cup = bpy.context.object
    for v in cup.data.vertices:                                       # a teardrop: round at the root, pointed at the tip
        t = (v.co.z + 1) / 2; v.co.x *= (1 - t ** 2.4 * .92); v.co.y *= (1 - t ** 2.4 * .92); v.co.z = v.co.z * 1.25
    rig.soft(cup); cup.data.materials.append(paint); cup.hide_render = True
    count = 260 if shape == "top" else 70
    for i in range(count):
        t = (i + .5) / count
        up = t ** .92
        around = i * 2.39996 + dice.uniform(-.2, .2)                    # the golden angle, as real ones do it
        lumps = 1 + .20 * math.sin(up * 25 + 1.0) * (1 - up * .5)       # a stack of clusters, not a smooth cone
        wide = half * U * lumps * (math.sin(math.pi * min(1, .20 + up * .80)) ** .62) * (1.04 - .30 * up)
        place = origin + Vector((math.cos(around) * wide * .80, math.sin(around) * wide * .80, up * long * U * .95))
        one = bpy.data.objects.new("Cup", cup.data); bpy.context.scene.collection.objects.link(one)
        size = (.0125 if shape == "top" else .0088) * dice.uniform(.8, 1.2) * (1 - .30 * up)
        out_way = Vector((math.cos(around), math.sin(around), .75 + 1.4 * up)).normalized()
        one.matrix_world = Matrix.Translation(place) @ out_way.to_track_quat("Z", "Y").to_matrix().to_4x4() @ Matrix.Scale(size, 4)
        if hairs.random() < (.95 if ripe else .7):
            strand(place + out_way * size * 1.0, out_way, hairs, hair.material, size * hairs.uniform(1.0, 2.0), curl=.4 + .5 * min(ripe, 1))
        if i % (8 if shape == "top" else 10) == 4:                    # a sugar leaf between the cups
            verts, faces, uvs = [], [], []
            finger(verts, faces, uvs, Vector((0, 0, 0)), 0, (17 if shape == "top" else 11) * U * (1 - .45 * up), "green", i)
            mesh = bpy.data.meshes.new("Sugar"); mesh.from_pydata(verts, [], faces)
            layer = mesh.uv_layers.new()
            for loop in mesh.loops: layer.data[loop.index].uv = uvs[loop.vertex_index]
            mesh.materials.append(leaf_paint); rig.soft(mesh_object := bpy.data.objects.new("Sugar", mesh)); bpy.context.scene.collection.objects.link(mesh_object)
            way = Vector((math.cos(around), math.sin(around), .45 + up)).normalized()
            mesh_object.matrix_world = Matrix.Translation(place * 1.0) @ way.to_track_quat("X", "Z").to_matrix().to_4x4()
    core = rig.Paint("Core"); core.set(Base_Color=(.035, .07, .018) if ripe < 2 else (.07, .05, .02), Roughness=.9)
    # The dark between the cups: a body that follows them up the stem, a little thinner than they stand.
    bpy.ops.mesh.primitive_uv_sphere_add(segments=20, ring_count=28, radius=1); body = bpy.context.object
    for v in body.data.vertices:
        up = (v.co.z + 1) / 2
        lumps = 1 + .20 * math.sin(up * 25 + 1.0) * (1 - up * .5)
        wide = half * U * lumps * (math.sin(math.pi * min(1, .20 + up * .80)) ** .62) * (1.04 - .30 * up) * .80
        flat = math.hypot(v.co.x, v.co.y)
        if flat > 1e-6: v.co.x, v.co.y = v.co.x / flat * wide * .70, v.co.y / flat * wide * .70
        v.co.z = up * long * U * .95
    body.location = origin; body.data.materials.append(core.material); rig.soft(body)
    bpy.ops.mesh.primitive_cylinder_add(radius=.0045, depth=.03, location=origin + Vector((0, 0, -.004)))
    stem = rig.Paint("Stem"); stem.set(Base_Color=(.11, .17, .05), Roughness=.5); bpy.context.object.data.materials.append(stem.material)


def strand(start, way, dice, paint, long, curl):
    curve = bpy.data.curves.new("Hair", "CURVE"); curve.dimensions = "3D"; curve.bevel_depth = .00085; curve.bevel_resolution = 1
    line = curve.splines.new("NURBS"); line.points.add(3); line.use_endpoint_u = True; line.order_u = 3
    bend = Vector((dice.uniform(-1, 1), dice.uniform(-1, 1), dice.uniform(-.4, 1))) * curl
    for k, point in enumerate(line.points): point.co = (*(start + (way + bend * (k / 3)) * long * k / 3), 1)
    o = bpy.data.objects.new("Hair", curve); curve.materials.append(paint); bpy.context.scene.collection.objects.link(o)


def leaf_light():
    rig.ambient(.30, (.80, .90, 1.0))
    rig.area("Lamp", (.05, -.10, .62), (.13, 0, 0), (.32, .26), 9.5, rig.LAMP)
    rig.area("Front", (-.5, -1.2, .35), (.12, 0, 0), .7, 3.2, (1.0, .92, .82))
    rig.area("Rim", (.8, .5, .1), (.12, 0, 0), .3, 2.2, (.55, .72, 1.0))


if __name__ == "__main__":
    out = Path(sys.argv[1]).resolve(); out.mkdir(parents=True, exist_ok=True)
    draft = "draft" in sys.argv
    names = list(LEAVES) + [f"bud-{shape}-{ripe}" for shape in SHAPES for ripe in RIPENESS]
    for name in [a for a in sys.argv[2:] if a != "draft"] or names:
        if name in LEAVES:
            shape, state, side = LEAVES[name]
            view, fine = box(shape), FINE.get(side, 3)
        else:
            _, shape, ripe = name.split("-")
            view, fine = SHAPES[shape][2], 3
        rig.EYE = ((view[0] + view[2]) / 2, (view[1] + view[3]) / 2)     # each part is seen from straight in front of itself
        rig.start(32 if draft else 200)
        noise.seed_set(11)
        ends = fan(shape, state, side) if name in LEAVES else None
        if ends is None: bud(shape, ripe)
        leaf_light()
        rig.frame(*view, fine, floor=0)
        rig.shoot(out / name, clear=True)
        # What pack.py needs to know to cut the part out and stand it in the game.
        note = {"box": view, "per": fine, "anchor": [0, 0]}
        if ends: note["tips"] = [[round(v, 2) for v in end] for end in ends]
        (out / f"{name}.json").write_text(json.dumps(note))
