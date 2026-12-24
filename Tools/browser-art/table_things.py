"""Everything that lies on the table, and Pruitt's note on the fridge: each rendered alone, once for
each hour, on a clear background with the shadow it throws. pack.py lays an hour's things side by
side in one picture, and tablestage.js puts them on the room's picture of the same hour.

    ~/bl/bin/python Tools/browser-art/table_things.py ~/art/table-things                    every thing, every hour
    ~/bl/bin/python Tools/browser-art/table_things.py ~/art/table-things draft hour=day scale phone
    for h in day dusk night; do python3 Tools/browser-art/pack.py ~/art/table-things/$h table-things-$h --shadow=0.85; done

A thing stands where table.js draws it (table.SPOTS: the middle of its near edge on the table). The
trays and the bags are rendered once, at the first place, and the game moves the picture to the others.

The things are the game's own models from SourceArt/, repainted, and sized to read well on a phone
rather than to be true to life.

Where the game writes on a thing (the scale's reading, the phone's screen, a bag's label, the box of
baggies), the thing's note carries that face: its four corners as the camera sees them, in scene
units, top left first and round with the clock. The game lays its words on those, so they are left
blank and give no light of their own.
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
import table
from mathutils import Matrix, Vector, noise
from rig import soft

PER = 3          # pixels to a scene unit: a thing is looked at more closely than a wall
MARGIN = 34      # scene units kept round a thing for its shadow; pack.py trims what stays empty
FADE = 16        # scene units at the edge of that box over which the last of a shadow dies away
HOUR = "day"     # the hour being rendered
FILL = {"jar": 3.0, "can": 1.3, "bag": 2.4, "baggie": 2.6}      # things that need more of the light from your side than the rest
DARKEST = {"bag": .42}               # how dark a shadow may be, where the usual would look like holes
UPRIGHT = Matrix.Identity(4)


# ---- Faces

def face(*corners) -> list:
    """A flat face of a thing as the camera sees it: top left, top right, bottom right, bottom left."""
    return [[round(v * 2) / 2 for v in table.seen(corner)] for corner in corners]


# ---- Putting a model on the table

def meshes(things):
    """Every corner of some things, where it is in the set."""
    for thing in things:
        for vertex in thing.data.vertices:
            yield thing.matrix_world @ vertex.co


def corners_of(things):
    points = list(meshes(things))
    return (Vector([min(p[i] for p in points) for i in range(3)]), Vector([max(p[i] for p in points) for i in range(3)]))


def place(things, matrix) -> None:
    bpy.context.view_layer.update()
    for thing in things:
        thing.matrix_world = matrix @ thing.matrix_world
    bpy.context.view_layer.update()


def stand(things, spot, turn: float = 0.0, lift: float = 0.0) -> Matrix:
    """Turns things about the upright and sets them down: the middle of their near edge on the scene
    point, their foot on the table. Returns the move it made, to carry their faces along."""
    spin = Matrix.Rotation(math.radians(turn), 4, "Z")
    place(things, spin)
    low, high = corners_of(things)
    foot = table.on_table(*spot)
    move = Matrix.Translation((foot.x - (low.x + high.x) / 2, foot.y - low.y, table.TOP + lift - low.z))
    place(things, move)
    return move @ spin


def load(path: str, paints: dict, size=(1, 1, 1), round_by: float = 0.0):
    """One of the game's models at the middle of the set, stretched to `size`."""
    things = rig.model(path, (0, 0, 0), paints, round_by=round_by)
    place(things, Matrix.Diagonal((*size, 1)))
    return things


def slot_vertices(thing, start: str) -> list:
    """The vertices that wear a paint whose name starts so."""
    wanted = {i for i, slot in enumerate(thing.material_slots) if slot.material and slot.material.name.startswith(start)}
    return sorted({v for poly in thing.data.polygons if poly.material_index in wanted for v in poly.vertices})


def take_off(things, start: str) -> None:
    """Cuts away every part that wears a paint whose name starts so."""
    import bmesh
    for thing in things:
        wanted = {i for i, slot in enumerate(thing.material_slots) if slot.material and slot.material.name.startswith(start)}
        mesh = bmesh.new(); mesh.from_mesh(thing.data)
        bmesh.ops.delete(mesh, geom=[f for f in mesh.faces if f.material_index in wanted], context="FACES")
        mesh.to_mesh(thing.data); mesh.free()


def mesh_of(name: str, points, faces, paint, uvs=None):
    """A thing made of a list of points and the faces between them."""
    data = bpy.data.meshes.new(name)
    data.from_pydata([tuple(p) for p in points], [], faces)
    if uvs:
        layer = data.uv_layers.new(name="UVMap")
        for poly in data.polygons:
            for loop in poly.loop_indices:
                layer.data[loop].uv = uvs[data.loops[loop].vertex_index]
    data.materials.append(paint)
    thing = bpy.data.objects.new(name, data)
    bpy.context.scene.collection.objects.link(thing)
    return thing


# ---- Paints

def worn(name: str, color, rough: float = 0.5, grime: float = 0.35, scuff: float = 0.0, metal: float = 0.0, size: float = 34) -> bpy.types.Material:
    """Something that has been handled for years: blotched with grime, its shine uneven, with pale
    scratches where `scuff` says so."""
    p = rig.Paint(name)
    base = p.ramp(p.noise(size, 7, rough=.65), [(.36, rig.tint(color, 1 - grime)), (.62, rig.tint(color, 1.08))])
    if scuff:
        lines = p.blend(1.0, p.ramp(p.noise(90, 4, (1, 9, 1)), [(.60, (0, 0, 0)), (.68, (1, 1, 1))]), p.ramp(p.noise(14, 3), [(.45, (0, 0, 0)), (.65, (1, 1, 1))]), "MULTIPLY")
        base = p.blend(p.blend(scuff, (0, 0, 0), lines), base, rig.tint(color, 2.6))
    p.set(Base_Color=base, Metallic=metal, Roughness=p.ramp(p.noise(55, 6), [(.35, (rough * .7,) * 3), (.68, (min(1, rough * 1.45),) * 3)]))
    p.bump(p.noise(260, 3), .12, .0008)
    return p.material


def brushed(name: str, color) -> bpy.types.Material:
    """A steel plate with fine lines across it, smeared by fingers only a little."""
    p = rig.Paint(name)
    lines = p.noise(420, 3, (.04, 1, 1))
    p.set(Base_Color=p.ramp(lines, [(.35, rig.tint(color, .82)), (.65, rig.tint(color, 1.1))]), Metallic=.65, Roughness=.6)
    p.bump(lines, .25, .0008)
    return p.material


def film(name: str, color=(.82, .86, .88), least: float = .07, most: float = .75, rough: float = .12) -> bpy.types.Material:
    """Thin clear stuff (glass, a zip bag): you look straight through its middle, and it turns milky and
    shiny where it turns away. It lets light through to what is under it and to the table."""
    p = rig.Paint(name)
    p.set(Base_Color=color, Roughness=rough, Specular_IOR_Level=1.0)
    p.bump(p.noise(75, 3), .35, .004)
    clear = p.node("ShaderNodeBsdfTransparent").outputs[0]
    facing = p.node("ShaderNodeLayerWeight", {"Blend": .5}).outputs["Facing"]
    share = p.node("ShaderNodeMapRange", {0: p.node("ShaderNodeMath", {0: facing, 1: 3.0}, operation="POWER").outputs[0], 1: 0.0, 2: 1.0, 3: least, 4: most}).outputs[0]
    shadowless = p.node("ShaderNodeLightPath").outputs["Is Shadow Ray"]
    share = p.node("ShaderNodeMath", {0: share, 1: p.node("ShaderNodeMath", {0: 1.0, 1: p.node("ShaderNodeMath", {0: shadowless, 1: .8}, operation="MULTIPLY").outputs[0]}, operation="SUBTRACT").outputs[0]}, operation="MULTIPLY").outputs[0]
    mix = p.node("ShaderNodeMixShader", {0: share, 1: clear, 2: p.shader.outputs[0]})
    p.tree.links.new(mix.outputs[0], p.tree.nodes["Material Output"].inputs["Surface"])
    return p.material


def paper(name: str, color=(.68, .55, .34)) -> bpy.types.Material:
    """Cheap cream paper, thumbed: darker in blotches, creased a little, with a fine tooth."""
    p = rig.Paint(name)
    thumbed = p.ramp(p.noise(46, 7, rough=.65), [(.35, rig.tint(color, .74)), (.62, color)])
    smudged = p.ramp(p.noise(17, 3), [(.38, (.80, .76, .70)), (.60, (1, 1, 1))])
    p.set(Base_Color=p.blend(1.0, thumbed, smudged, "MULTIPLY"), Roughness=.88, Specular_IOR_Level=.2)
    p.bump(p.noise(75, 3), .25, .002)      # smooth enough to write on
    return p.material


def glint(strength: float = 1.0) -> None:
    """A soft strip that only shiny things can see: without something to mirror, glass and plastic
    film in a dim room look like nothing at all. It lights nothing else and throws no shadow."""
    tint = {"day": (.70, .80, .95), "dusk": (1.0, .48, .18), "night": (1.0, .66, .36)}[HOUR]
    paint = rig.glow("Glint", tint, strength * {"day": 1.6, "dusk": 1.2, "night": 1.2}[HOUR])
    for name, x, wide in (("GlintA", -.55, .16), ("GlintB", 1.55, .07)):
        strip = mesh_of(name, [(x, -1.9, 1.0), (x + wide, -1.9, 1.0), (x + wide, -1.5, 2.1), (x, -1.5, 2.1)], [(0, 1, 2, 3)], paint)
        strip.visible_camera = strip.visible_diffuse = strip.visible_transmission = strip.visible_shadow = False


def sheen(strength: float) -> None:
    """A slanted patch high on the far wall that only the phone's glass can mirror: a flat screen
    seen from above would otherwise be a plain black hole."""
    tint = {"day": (.70, .80, .95), "dusk": (1.0, .48, .18), "night": (1.0, .66, .36)}[HOUR]
    strip = mesh_of("GlintSheen", [(-.02, 1.26, 2.1), (.14, 1.26, 2.1), (.34, 1.26, 2.7), (.18, 1.26, 2.7)], [(0, 1, 2, 3)], rig.glow("Sheen", tint, strength))
    strip.visible_camera = strip.visible_diffuse = strip.visible_transmission = strip.visible_shadow = False


# ---- Buds. Dried: tight, olive, with rust-orange hairs and a little pale frost.

def bud_paints() -> dict:
    def leaf(name, color, frost: float):
        p = rig.Paint(name)
        base = p.ramp(p.noise(230, 5, world=False, rough=.7), [(.34, rig.tint(color, .5)), (.52, color), (.70, rig.tint(color, 1.7))])
        specks = p.ramp(p.noise(950, 2, world=False), [(.56, (0, 0, 0)), (.68, (1, 1, 1))])
        p.set(Base_Color=p.blend(p.blend(frost, (0, 0, 0), specks), base, (.44, .44, .27)), Roughness=.78, Specular_IOR_Level=.35)
        p.bump(p.noise(380, 4, world=False), 1.0, .004)
        return p.material
    return {
        "Graybox_Bud_Deep": leaf("BudDeep", (.070, .074, .024), .2),
        "Graybox_Bud_Frost": leaf("BudFrost", (.24, .245, .125), .7),
        "Graybox_Bud": leaf("BudLeaf", (.150, .158, .044), .5),
        "Graybox_Pistil_Amber": worn("HairAmber", (.66, .190, .018), .7, .35, size=300),
        "Graybox_Pistil_White": worn("HairTan", (.55, .34, .100), .7, .3, size=300),
    }


class Buds:
    """The game's one bud, packed tight round a knobbly heart and given more hairs, then copied as
    often as a heap needs."""

    def __init__(self, seed: int):
        import bmesh
        self.luck = random.Random(seed)
        paints = bud_paints()
        self.parts = rig.model("Growing/SM_Bud.glb", (0, 0, 0), paints)
        bpy.context.view_layer.update()
        middle = Vector((0, 0, .022))
        for thing in self.parts:
            thing.data.transform(Matrix.Translation(-middle) @ thing.matrix_world)
            thing.matrix_world = UPRIGHT.copy()
            for vertex in thing.data.vertices:
                p = vertex.co
                vertex.co = Vector((p.x * 1.08, p.y * 1.08, p.z * .92)) * (1 + .14 * noise.noise(p * 210))
        # The heart: a lumpy egg, its lumps the little pods a bud is made of.
        form = bmesh.new()
        bmesh.ops.create_icosphere(form, subdivisions=4, radius=1)
        for vertex in form.verts:
            d = vertex.co.normalized()
            lump = 1 + .34 * abs(noise.noise(d * 3.1 + Vector((seed, 0, 0)))) + .20 * abs(noise.noise(d * 7.0))
            taper = 1 - .22 * max(0.0, d.z) ** 2
            vertex.co = Vector((d.x * .0083 * lump * taper, d.y * .0083 * lump * taper, d.z * .0165 * lump))
        data = bpy.data.meshes.new("BudHeart"); form.to_mesh(data); form.free()
        data.materials.append(paints["Graybox_Bud"])
        heart = bpy.data.objects.new("BudHeart", data)
        bpy.context.scene.collection.objects.link(heart)
        self.parts.append(heart)
        # Hairs: short curled threads lying out from it.
        points, faces = [], []
        hairs = random.Random(seed + 9)
        for _ in range(70):
            d = Vector((hairs.gauss(0, 1), hairs.gauss(0, 1), hairs.gauss(0, 1))).normalized()
            root = Vector((d.x * .0100, d.y * .0100, d.z * .0185))
            side = d.orthogonal().normalized()
            side.rotate(Matrix.Rotation(hairs.uniform(0, math.tau), 3, d))
            bend = root + d * .0022 + side * .0024
            tip = bend + side * .0022 - d * .0008
            wide = side.cross(d).normalized() * .00034
            n = len(points)
            points += [root + wide, root - wide, bend - wide * .8, bend + wide * .8, tip]
            faces += [(n, n + 1, n + 2, n + 3), (n + 3, n + 2, n + 4)]
        self.parts.append(mesh_of("BudHairs", points, faces, paints["Graybox_Pistil_Amber"]))
        self.points = [v.co.copy() for thing in self.parts for v in thing.data.vertices]
        self.copies = []
        for thing in self.parts:
            thing.hide_render = True

    def lay(self, x: float, y: float, z: float, size: float, tip: float = 90, flat: float = 1.0, ceiling: float = 9.0):
        """One bud lying down near (x, y) with its underside at height z. Returns how high it reaches."""
        turn = (Matrix.Rotation(self.luck.uniform(0, math.tau), 4, "Z")
                @ Matrix.Rotation(math.radians(tip + self.luck.uniform(-24, 24)), 4, "Y")
                @ Matrix.Rotation(self.luck.uniform(0, math.tau), 4, "Z"))
        fat = self.luck.uniform(1.0, 1.25)
        shape = Matrix.Diagonal((1, 1, flat, 1)) @ turn @ Matrix.Diagonal((size * fat, size * fat, size * self.luck.uniform(.82, 1.08), 1))
        points = [shape @ p for p in self.points]
        low = min(p.z for p in points); high = max(p.z for p in points)
        z = min(z, ceiling - (high - low))       # nothing reaches higher than this
        move = Matrix.Translation((x, y, z - low)) @ shape
        for thing in self.parts:
            copy = thing.copy()
            copy.hide_render = False
            bpy.context.scene.collection.objects.link(copy)
            copy.matrix_world = move
            self.copies.append(copy)
        return z + high - low

    def done(self) -> list:
        for thing in self.parts:
            bpy.data.objects.remove(thing)
        bpy.context.view_layer.update()
        return self.copies


def heap(count: int, middle_x: float, middle_y: float, floor: float, half_wide: float, half_deep: float, size: float, seed: int) -> list:
    """Buds dropped one by one onto a tray, so that none floats: each lies on what is under it."""
    buds = Buds(seed)
    cell = .006
    height = {}
    luck = random.Random(seed + 1)
    if count <= 3:
        for x, y in ((-.62, -.25), (.02, .34), (.60, -.20))[:count]:
            buds.lay(middle_x + x * half_wide, middle_y + y * half_deep, floor, size * luck.uniform(.95, 1.1))
        return buds.done()
    for n in range(count):
        best = None
        # A few places are tried, and the lowest wins, so the heap spreads before it climbs.
        for _ in range(3 if count > 12 else 8):
            angle, out = luck.uniform(0, math.tau), math.sqrt(luck.random())
            x, y = math.cos(angle) * out * half_wide, math.sin(angle) * out * half_deep
            near = [(i, j) for i in range(int((x - .012) // cell), int((x + .012) // cell) + 1) for j in range(int((y - .012) // cell), int((y + .012) // cell) + 1)]
            under = sorted(height.get(c, 0.0) for c in near)
            rest = under[int(len(under) * .8)]
            score = rest + .012 * out
            if best is None or score < best[0]:
                best = (score, x, y, rest, near)
        _, x, y, rest, near = best
        top = buds.lay(middle_x + x, middle_y + y, floor + rest, size * luck.uniform(.86, 1.14)) - floor
        for c in near:
            height[c] = max(height.get(c, 0.0), rest + (top - rest) * .68)
    return buds.done()


def crumbs(things_at, count: int, seed: int, z: float, paint) -> None:
    """Bits of dry leaf that trimming leaves behind."""
    luck = random.Random(seed)
    x0, x1, y0, y1 = things_at
    for n in range(count):
        x, y, r = luck.uniform(x0, x1), luck.uniform(y0, y1), luck.uniform(.0018, .0045)
        turn = luck.uniform(0, math.tau)
        points = [(x + r * math.cos(turn + a) * f, y + r * math.sin(turn + a) * f, z + .0006 + luck.uniform(0, .0012)) for a, f in ((0, 1.6), (2.2, .6), (4.1, .8))]
        mesh_of(f"Crumb{n}", points, [(0, 1, 2)], paint)


# ---- The things. Each returns what the game needs to know beyond the picture (its faces), or nothing.

def can():
    """The same can as in the closet, its spout to the left."""
    tin = rig.plastic("CanBlue", (.115, .185, .27), .38)
    steel = rig.metal("CanSteel", (.60, .62, .65), .35)
    things = load("Growing/SM_WateringCan_4L.glb", {"Graybox_Plastic": tin, "Graybox_Metal": steel}, (.38, .437, .40))
    stand(things, (table.SPOTS["can"][0] - 4, table.SPOTS["can"][1] + 8), 197)    # low enough to fill the place you tap


BOX_SIZE = (.80, .76, .95)


def box_of_baggies():
    card = rig.cardboard("BaggieBox", (.36, .26, .15))
    things = load("Products/SM_BaggieBox.glb", {"Graybox_Cardboard": card, "Graybox_Label": paper("BoxLabel")}, BOX_SIZE, round_by=.0012)
    take_off(things, "Graybox_BagPlastic")
    # The paper on its front, made as big as the front allows: the game writes on it.
    for thing in things:
        inverse = thing.matrix_world.inverted()
        for i in slot_vertices(thing, "BoxLabel"):
            p = thing.matrix_world @ thing.data.vertices[i].co
            p.x = math.copysign(.0385, p.x)
            p.z = .044 if p.z > .02 else .006
            p.y = -.0453 * BOX_SIZE[1] - .0007
            thing.data.vertices[i].co = inverse @ p
    move = stand(things, table.SPOTS["baggies"], -13)
    return things, move


def baggies():
    things, move = box_of_baggies()
    top = .05 * BOX_SIZE[2]
    dark = worn("Slot", (.012, .009, .006), .9)
    slot = [move @ Vector((x, y, top + .0004)) for x, y in ((-.035, -.006), (.035, -.006), (.035, .007), (-.035, .007))]
    mesh_of("Slot", slot, [(0, 1, 2, 3)], dark)
    y = -.0453 * BOX_SIZE[1] - .0007
    return {"faces": {"label": face(*(move @ Vector(p) for p in ((-.0385, y, .044), (.0385, y, .044), (.0385, y, .006), (-.0385, y, .006))))}}


def baggie():
    """Empty bags standing in the box's slot. The box itself only hides what is inside it."""
    things, move = box_of_baggies()
    rig.catch_shadow(things)
    top = .05 * BOX_SIZE[2]
    milky = film("BagFilm", (.66, .72, .78), .30, .82, .18)
    seal = film("BagSeal", (.76, .80, .86), .72, .95, .3)
    zip_ = worn("Zip", (.30, .050, .040), .5)
    for n, (x, y, lean, spin, size) in enumerate(((.006, .006, -9, 7, .78), (-.007, -.002, 5, -6, .84))):
        bag = load("Products/SM_Baggie_Empty.glb", {"Demo_BagFilm": milky, "Gear_BagSeal": seal, "Gear_Zip": zip_}, (size, size, size))
        place(bag, move @ Matrix.Translation((x, y, top + .008)) @ Matrix.Rotation(math.radians(spin), 4, "Y")
              @ Matrix.Rotation(math.radians(spin * .6), 4, "Z") @ Matrix.Rotation(math.radians(90 + lean), 4, "X"))
    glint()


TRAY_SIZE = (.605, .54, .66)


def tray(level: int):
    plastic = worn("Tray", (.085, .095, .105), .42, .45, scuff=.8)
    things = load("Growing/SM_TrimTray.glb", {"Graybox_Plastic": plastic}, TRAY_SIZE, round_by=.0022)
    stand(things, table.SPOTS["tray"])
    low, high = corners_of(things)
    middle, floor = (low + high) / 2, table.TOP + .0042
    litter = worn("Litter", (.10, .10, .030), .9, .6, size=200)
    crumbs((low.x + .016, high.x - .016, low.y + .014, high.y - .014), 30 + 14 * level, 40 + level, floor, litter)
    if level:
        count = (3, 8, 14, 22, 34)[level - 1]
        half = ((high.x - low.x) / 2 - .030, (high.y - low.y) / 2 - .028)
        share = (.80, .85, .90, .95, 1.0)[level - 1]
        heap(count, middle.x, middle.y, floor, half[0] * share, half[1] * share, .94, 7 + level)


JAR_SIZE = 1.04


def jar(level: int):
    """The stash jar: clear glass, a dull screw lid, and the buds showing through."""
    lid = worn("JarLid", (.30, .31, .32), .45, .4, scuff=.5, metal=1.0)
    things = load("Products/SM_StashJar.glb", {"Graybox_Glass": film("JarGlass", (.20, .30, .29), .035, .82, .04), "Graybox_Metal": lid, "Graybox_Label": paper("JarPaper")},
                  (JAR_SIZE,) * 3, round_by=.0008)
    stand(things, table.SPOTS["jar"])
    low, high = corners_of(things)
    middle = (low + high) / 2
    buds = Buds(20)
    luck = random.Random(21)
    radius = .0305 * JAR_SIZE
    floor = table.TOP + .005
    # How high each fill stands: one layer on the bottom, up to the middle, and up under the lid.
    brim = floor + (.016, .036, .063)[level - 1] * JAR_SIZE
    for layer in range((1, 3, 7)[level - 1]):
        start = luck.uniform(0, math.tau)
        for n, out in enumerate([.66] * 5 + [.12]):
            angle = start + n * math.tau / 5
            buds.lay(middle.x + math.cos(angle) * out * radius + luck.uniform(-.002, .002),
                     middle.y + math.sin(angle) * out * radius + luck.uniform(-.002, .002),
                     floor + layer * .0085 + luck.uniform(0, .003), .48, ceiling=brim)
    # Whatever reaches through the glass is drawn back inside it.
    for copy in buds.done():
        far = max(math.hypot(p.x - middle.x, p.y - middle.y) for p in (copy.matrix_world @ v.co for v in copy.data.vertices))
        if far > radius:
            shrink = radius / far
            copy.matrix_world = Matrix.Translation((middle.x, middle.y, 0)) @ Matrix.Diagonal((shrink, shrink, 1, 1)) @ Matrix.Translation((-middle.x, -middle.y, 0)) @ copy.matrix_world
    glint(.28)


SCALE_SIZE = (1.56, 1.78, 1.5)


def scale():
    """The pocket scale, with its reading window opened up so the reading can be read."""
    things = load("Products/SM_Scale_Pocket.glb", {
        "Graybox_Plastic": worn("ScaleBody", (.115, .125, .14), .42, .35, scuff=.6),
        "Graybox_Dark": worn("ScaleFoot", (.02, .02, .022), .7),
        "Gear_ScaleFace": worn("ScaleFace", (.016, .018, .022), .3, .3, scuff=.35),
        "Graybox_Metal": brushed("ScalePlate", (.34, .35, .37)),
        "Gear_Brush": worn("ScaleBrush", (.34, .35, .37), .55, .3, metal=1.0),
        "Gear_Anodized": worn("ScaleRim", (.20, .21, .22), .4, .3, metal=1.0),
        "Graybox_Screen": worn("ScaleGlass", (.23, .30, .19), .5, .16, size=60),
        "Gear_Button": worn("ScaleButton", (.19, .20, .215), .5, .4),
        "Gear_Mark": worn("ScaleMark", (.34, .34, .32), .7, .5, size=200),
    }, round_by=.0004)
    middle = Vector((.036, .0125))
    for thing in things:
        inverse = thing.matrix_world.inverted()
        for start, wide, deep in (("ScaleRim", 1.14, 1.52), ("ScaleGlass", 1.17, 1.55)):
            for i in slot_vertices(thing, start):
                p = thing.matrix_world @ thing.data.vertices[i].co
                p.x = middle.x + (p.x - middle.x) * wide
                p.y = middle.y + (p.y - middle.y) * deep
                thing.data.vertices[i].co = inverse @ p
    place(things, Matrix.Diagonal((*SCALE_SIZE, 1)))
    move = stand(things, (table.SPOTS["scale"][0], table.SPOTS["scale"][1]))
    wide, deep, z = .018 * 1.17, .009 * 1.55, .0204
    window = [(middle.x - wide, middle.y + deep), (middle.x + wide, middle.y + deep), (middle.x + wide, middle.y - deep), (middle.x - wide, middle.y - deep)]
    return {"faces": {"display": face(*(move @ Vector((x * SCALE_SIZE[0], y * SCALE_SIZE[1], z * SCALE_SIZE[2])) for x, y in window))}}


def scissors():
    """Lying a little open, the way they are put down."""
    steel = worn("Blades", (.52, .54, .57), .30, .45, scuff=.3, metal=1.0, size=120)
    grip = worn("Grips", (.23, .045, .030), .45, .45, scuff=.3, size=90)
    things = []
    for half, open_by, up in (("A", 13, .0), ("B", -13, .0002)):
        blade = load(f"Growing/SM_TrimScissors_Half_{half}.glb", {"Graybox_Metal": steel, "Graybox_Plastic": grip}, round_by=.0007)
        place(blade, Matrix.Translation((0, 0, up)) @ Matrix.Rotation(math.radians(open_by), 4, "Z"))
        things += blade
    bpy.ops.mesh.primitive_cylinder_add(radius=.0045, depth=.0022, location=(0, 0, .0085))
    screw = bpy.context.object
    screw.data.materials.append(worn("Screw", (.62, .62, .60), .35, .3, metal=1.0, size=300))
    bpy.context.view_layer.update()
    things.append(screw)
    place(things, Matrix.Diagonal((.45, .50, .9, 1)))
    stand(things, table.SPOTS["scissors"], -17)


PHONE_SIZE = (1.17, 1.09, 1.1)


def rounded(thing, start: str, radius: float) -> None:
    """Rounds the upright corners of the part of a box-shaped model that wears a paint."""
    import bmesh
    wanted = {i for i, slot in enumerate(thing.material_slots) if slot.material and slot.material.name.startswith(start)}
    mesh = bmesh.new(); mesh.from_mesh(thing.data)
    bmesh.ops.remove_doubles(mesh, verts=list({v for f in mesh.faces if f.material_index in wanted for v in f.verts}), dist=1e-5)
    mine = [e for e in mesh.edges if all(f.material_index in wanted for f in e.link_faces)]
    upright = [e for e in mine if (e.verts[0].co - e.verts[1].co).xy.length < 1e-6]
    if upright:
        bmesh.ops.bevel(mesh, geom=upright, offset=radius, segments=8, profile=.5, affect="EDGES")
    else:
        flat = [v for v in mesh.verts if v.link_faces and all(f.material_index in wanted for f in v.link_faces)]
        bmesh.ops.dissolve_edges(mesh, edges=[e for e in mine if len(e.link_faces) == 2])
        bmesh.ops.bevel(mesh, geom=[v for v in flat if v.is_valid], offset=radius, segments=8, profile=.5, affect="VERTICES")
    mesh.to_mesh(thing.data); mesh.free()
    soft(thing)


def phone():
    shell = worn("PhoneShell", (.050, .055, .066), .30, .4, scuff=.8, metal=.6)
    smeared = rig.Paint("PhoneGlass")
    smeared.set(Base_Color=(.006, .008, .011), Roughness=smeared.ramp(smeared.noise(45, 6), [(.40, (.05,) * 3), (.66, (.20,) * 3)]))
    glass = smeared.material
    things = load("UI/SM_Phone.glb", {"Graybox_Dark": shell, "Graybox_Screen": glass})
    for thing in things:
        rounded(thing, "PhoneShell", .010)
        rounded(thing, "PhoneGlass", .0075)
        bevel = thing.modifiers.new("Edges", "BEVEL")
        bevel.width, bevel.segments, bevel.limit_method = .0018, 3, "ANGLE"
    # The slit it is heard through and its little camera, in the border above the glass.
    dark = worn("PhoneHole", (.002, .002, .002), .2)
    for name, x0, x1 in (("Ear", -.008, .008), ("Lens", .013, .0165)):
        things.append(mesh_of(name, [(x0, .0712, .0082), (x1, .0712, .0082), (x1, .0737, .0082), (x0, .0737, .0082)], [(0, 1, 2, 3)], dark))
    place(things, Matrix.Diagonal((*PHONE_SIZE, 1)))
    move = stand(things, table.SPOTS["phone"], 94)
    sheen(.34)
    # The model stands on end: turned a quarter, its top is to the left and its sides are near and far.
    # So the screen's top left as you see it (far and left) is the model's right side at its top.
    wide, long, z = .033 * PHONE_SIZE[0], .070 * PHONE_SIZE[1], .0081 * PHONE_SIZE[2]
    return {"faces": {"screen": face(*(move @ Vector(p) for p in ((wide, long, z), (wide, -long, z), (-wide, -long, z), (-wide, long, z))))}}


BAG_SIZE = (1.08, 1.24, 1.12)
BAG_LABEL = (-.031, .031, -.043, .002)        # on the model: left, right, near, far


def bag():
    """A sealed bag of buds lying flat, with a blank paper label on its near half."""
    paints = {"Demo_BagFilm": film("BagFilm", (.45, .52, .57), .035, .72, .14),
              "Gear_BagSeal": film("BagSeal", (.62, .66, .70), .24, .80, .3), "Gear_Zip": worn("Zip", (.30, .050, .040), .5),
              "Graybox_Bud": film("NoBud"), "Graybox_Pistil": film("NoBud"), "Graybox_Label": film("NoLabel")}
    things = load("Products/SM_Baggie_Filled.glb", paints, BAG_SIZE)
    take_off(things, "NoLabel")
    take_off(things, "NoBud")
    buds = Buds(31)
    luck = random.Random(32)
    for row, y in enumerate((-.032, -.019, -.006, .007, .020, .029)):
        for x in (-.0235, -.008, .008, .0235):
            buds.lay(x * BAG_SIZE[0] + luck.uniform(-.004, .004), y * BAG_SIZE[1] + luck.uniform(-.0045, .0045), .0001 + luck.uniform(0, .0008), luck.uniform(.42, .53), flat=.66)
    packed = buds.done()
    for bud in packed:
        bud.visible_shadow = False      # pressed flat in the bag: a shadow each would make them hover
    things += packed
    move = stand(things, table.SPOTS["bag"])
    # The label lies on what is under it, the way a stiff sticker would.
    points = np.array([tuple(p) for p in meshes(things)])
    x0, x1, y0, y1 = BAG_LABEL[0] * BAG_SIZE[0], BAG_LABEL[1] * BAG_SIZE[0], BAG_LABEL[2] * BAG_SIZE[1], BAG_LABEL[3] * BAG_SIZE[1]
    across, along = 26, 18
    flat = [move @ Vector((x0 + (x1 - x0) * i / across, y0 + (y1 - y0) * j / along, 0)) for j in range(along + 1) for i in range(across + 1)]
    heights = []
    for p in flat:
        near = (points[:, 0] - p.x) ** 2 + (points[:, 1] - p.y) ** 2 < .007 ** 2
        heights.append(float(points[near, 2].max()) if near.any() else table.TOP)
    grid = np.array(heights).reshape(along + 1, across + 1)
    for _ in range(14):
        padded = np.pad(grid, 1, mode="edge")
        grid = np.maximum((padded[:-2, 1:-1] + padded[2:, 1:-1] + padded[1:-1, :-2] + padded[1:-1, 2:] + 4 * grid) / 8, grid - .00025)
    lying = [Vector((p.x, p.y, float(z) + .0011)) for p, z in zip(flat, grid.ravel())]
    quads = [(j * (across + 1) + i, j * (across + 1) + i + 1, (j + 1) * (across + 1) + i + 1, (j + 1) * (across + 1) + i) for j in range(along) for i in range(across)]
    sticker = mesh_of("Label", lying, quads, paper("BagLabel", (.64, .55, .39)))
    rig.soft(sticker)
    sticker.visible_shadow = False      # or the film under it goes black
    glint(.8)
    return {"faces": {"label": face(lying[along * (across + 1)], lying[-1], lying[across], lying[0])}}


def scrawl(path: Path) -> Path:
    """Someone's quick handwriting as a picture: loops and strokes that spell nothing."""
    from PIL import Image, ImageDraw
    image = Image.new("RGB", (450, 600), (186, 174, 141))
    draw = ImageDraw.Draw(image)
    luck = random.Random(3)
    for line, (y, end) in enumerate(((112, 250), (192, 405), (250, 385), (308, 410), (366, 300), (470, 232))):
        x = 46 if line != 5 else 110
        while x < end:
            points, at = [], x
            for letter in range(luck.randint(1, 6)):
                wide, tall = luck.uniform(9, 17), luck.uniform(8, 15)
                kind = luck.choices(("hump", "loop", "tall", "tail", "dip"), (4, 3, 2, 1, 3))[0]
                reach = {"tall": -2.3, "tail": 1.8}.get(kind, -1.0)
                steps = {"hump": ((.2, -1), (.55, -.9), (.8, 0)), "loop": ((.7, -.8), (.3, -1), (.1, -.3), (.6, 0)),
                         "tall": ((.6, reach), (.35, reach), (.3, -.3), (.8, 0)), "tail": ((.3, -.7), (.5, reach), (.2, reach * .8), (.9, -.2)),
                         "dip": ((.1, -1), (.3, 0), (.7, -.9), (.9, 0))}[kind]
                for dx, dy in steps:
                    points.append((at + dx * wide + luck.uniform(-1.5, 1.5), y + dy * tall + luck.uniform(-2, 2) + (at - 46) * .018))
                at += wide
                if at > end:
                    break
            # A curve through the points, so that it reads as a pen's line and not as zigzags.
            run = [points[0]] + points + [points[-1]]
            curve = [tuple(.5 * (2 * b[k] + (c[k] - a[k]) * t + (2 * a[k] - 5 * b[k] + 4 * c[k] - d[k]) * t * t + (3 * b[k] - a[k] - 3 * c[k] + d[k]) * t ** 3) for k in (0, 1))
                     for a, b, c, d in zip(run, run[1:], run[2:], run[3:]) for t in (0, .2, .4, .6, .8, 1)]
            draw.line(curve, fill=(40, 38, 52), width=5, joint="curve")
            x = at + luck.randint(16, 26)
    image.save(path)
    return path


def note():
    """Pruitt's note, taped to the fridge door, its foot curled away from it."""
    front = table.FRIDGE["front"]
    size = 1.86
    ink = rig.Paint("Note")
    words = ink.node("ShaderNodeTexImage", {"Vector": ink.node("ShaderNodeTexCoord").outputs["UV"]})
    words.image = bpy.data.images.load(str(scrawl(OUT / "_scrawl.png")))
    words.extension = "EXTEND"
    creases = ink.ramp(ink.noise(11, 6, rough=.65), [(.35, (.80, .78, .74)), (.62, (1, 1, 1))])
    ink.set(Base_Color=ink.blend(1.0, words.outputs[0], creases, "MULTIPLY"), Roughness=.85, Specular_IOR_Level=.2)
    ink.bump(ink.noise(26, 4), .5, .004)
    middle = table.at(42, 191, front)
    wide, high = .14 * size, .192 * size
    lean = math.radians(-2.2)
    def where(u, v, out=0.0):
        """A point of the sheet: u across and v up, from -0.5 to 0.5."""
        x, z = u * wide, v * high
        curl = .016 * max(0, -v - .08) ** 1.6 * (2.0 + 1.4 * max(0, u)) * 2 + .0035 * noise.noise(Vector((u * 3.1, v * 3.7, 0)))
        return Vector((middle.x + x * math.cos(lean) - z * math.sin(lean), front - .002 - max(0, curl) - out, middle.z + x * math.sin(lean) + z * math.cos(lean)))
    across, along = 16, 22
    points = [where(i / across - .5, j / along - .5) for j in range(along + 1) for i in range(across + 1)]
    uvs = [(i / across, j / along) for j in range(along + 1) for i in range(across + 1)]
    quads = [(j * (across + 1) + i, j * (across + 1) + i + 1, (j + 1) * (across + 1) + i + 1, (j + 1) * (across + 1) + i) for j in range(along) for i in range(across)]
    rig.soft(mesh_of("Note", points, quads, ink.material, uvs))
    tape = worn("Tape", (.33, .25, .10), .35, .3, size=80)
    mesh_of("Tape", [where(-.19, .452, .0016), where(.17, .462, .0016), where(.165, .555, .0016), where(-.195, .545, .0016)], [(0, 1, 2, 3)], tape)


THINGS = {
    "can": can, "baggies": baggies, "baggie": baggie, "scale": scale, "scissors": scissors, "phone": phone, "bag": bag, "note": note,
    **{f"tray-{level}": (lambda level=level: tray(level)) for level in range(6)},
    **{f"jar-{level}": (lambda level=level: jar(level)) for level in (1, 2, 3)},
}


# The bulb over the table, for the things: a little stronger than the room's own, so that what you
# must read at night (the scale, the phone, the bags) can be read.
THINGS_BULB = 55


def fill(things, hour: str, more: float = 1.0) -> None:
    """A little of the room's light coming back from your side, on the things alone: under one bulb
    their fronts, and whatever is under a jar's lid, would go black. The table's shadows stay."""
    watts, tint = {"day": (.8, (.78, .88, 1.0)), "dusk": (1.8, (1.0, .55, .28)), "night": (3.0, (1.0, .66, .38))}[hour]
    light = rig.area("Fill", (.25, -2.25, 1.35), (.72, -1.1, table.TOP), 1.0, watts * more, tint)
    light.visible_camera = False
    lit = bpy.data.collections.new("Lit")
    for thing in things:
        lit.objects.link(thing)
    light.light_linking.receiver_collection = lit


def around() -> None:
    """The room as far as a loose thing feels it: its walls and the bare table, and a plain block where
    the fridge stands and where the counter stands. The kitchen itself (table.dressing) is all
    shadow catcher here and would make every render several times longer for nothing to see."""
    table.shell()
    gray = rig.gloss_paint("FridgeDoor", (0.55, 0.56, 0.55), 0.4)
    board = rig.gloss_paint("CounterFront", (0.36, 0.37, 0.38), 0.5)
    front = table.FRIDGE["front"]
    rig.box("FridgeDoor", (table.FRIDGE["left"], front, 0), (table.FRIDGE["right"], table.WALL, table.FRIDGE["top"]), gray, .012)
    rig.box("CounterFront", (0.40, table.WALL - .60, 0), (2.60, table.WALL, 0.90), board, .004)


def bounds(things) -> list:
    """The box of the scene that some things fill as the camera sees them, with room for their shadows."""
    xs, ys = [], []
    for thing in things:
        for corner in thing.bound_box:
            x, y = table.seen(thing.matrix_world @ Vector(corner))
            xs.append(x); ys.append(y)
    return [math.floor(min(xs)) - MARGIN, math.floor(min(ys)) - MARGIN, math.ceil(max(xs)) + MARGIN, math.ceil(max(ys)) + MARGIN]


def settle_edges(path: Path, light, darkest: float = 1.0) -> None:
    """A thing takes a little light from the whole room, which would leave a faint gray rectangle the
    shape of its picture. That veil is taken off, and what is left dies away before the box ends."""
    cover = light[..., 3]
    shadow = light[..., :3].sum(axis=-1) <= 1e-7
    rim = np.zeros_like(shadow)
    edge = 6 * PER
    rim[:edge] = rim[-edge:] = True
    rim[:, :edge] = rim[:, -edge:] = True
    veil = min(.3, float(np.percentile(cover[rim & shadow], 80)) if (rim & shadow).any() else 0.0)
    high, wide = cover.shape
    ys, xs = np.mgrid[0:high, 0:wide]
    inward = np.minimum(np.minimum(xs, wide - 1 - xs), np.minimum(ys, high - 1 - ys)) / (FADE * PER)
    ramp = np.clip(inward, 0, 1)
    ramp = ramp * ramp * (3 - 2 * ramp)
    dark = np.clip((cover[shadow] - veil) / (1 - veil), 0, 1)
    dark = np.where(dark > .6, .6 + (dark - .6) * .5, dark)       # no shadow goes to a black hole
    if darkest < 1:
        dark = darkest * np.tanh(dark / darkest)
    cover[shadow] = (dark * ramp[shadow]).astype(cover.dtype)
    np.save(path.with_suffix(".npy"), light)


def shoot(out: Path, name: str, hour: str, draft: bool) -> None:
    global HOUR, OUT
    HOUR, OUT = hour, out
    rig.start(32 if draft else 160)
    bpy.context.scene.cycles.transparent_max_bounces = 24
    around()
    named = table.lights()
    named["bulb"].data.energy = THINGS_BULB
    table.color(named, hour)
    # The set shows nothing but the shadow the thing throws on it, and its color on the thing.
    set_ = {o.name for o in bpy.data.objects}
    rig.catch_shadow([o for o in bpy.data.objects if o.type in ("MESH", "CURVE")])
    more = THINGS[name]() or {}
    bpy.context.view_layer.update()
    mine = [o for o in bpy.data.objects if o.name not in set_ and o.type == "MESH" and not o.name.startswith("Glint") and not o.is_shadow_catcher]
    fill(mine, hour, FILL.get(name.split("-")[0], 1.0))
    box = bounds(mine)
    table.frame(box, PER)
    settle_edges(out / name, rig.shoot(out / name, clear=True), DARKEST.get(name.split("-")[0], 1.0))
    (out / f"{name}.json").write_text(json.dumps({"box": box, "per": PER, **more}))
    tight = [box[0] + MARGIN, box[1] + MARGIN, box[2] - MARGIN, box[3] - MARGIN]
    print(f"THING {name} {hour}: fills {tight} {json.dumps(more)}", flush=True)


if __name__ == "__main__":
    out = Path(sys.argv[1]).resolve()
    draft = "draft" in sys.argv
    hours = [a.split("=")[1] for a in sys.argv[2:] if a.startswith("hour=")] or list(table.HOURS)
    for word in sys.argv[2:]:
        if word.startswith("threads="):
            rig.THREADS = int(word.split("=")[1])
    for hour in hours:
        (out / hour).mkdir(parents=True, exist_ok=True)
        for name in [a for a in sys.argv[2:] if a != "draft" and "=" not in a] or THINGS:
            shoot(out / hour, name, hour, draft)
