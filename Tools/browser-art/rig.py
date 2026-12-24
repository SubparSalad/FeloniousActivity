"""The camera, the light and the paints that every picture in the browser game shares.

A scene of the browser game is 360 units wide and 580 tall, with y going down, and its things
are placed in those units (Tools/prototype/web/room.js). Here the same place is a small 3D set in
meters: one scene unit is 4 mm on the wall, so what is built on the wall plane lands exactly on
the units it was given. `at(x, y, depth)` turns scene units into a point in the set.

The look, in numbers (docs/look/visual-style.md, "The browser game's pictures"):
  - the main light comes from the upper left; warm from the bulb, pale from the window by day
  - shadows are cool blue-gray, never black
  - no outlines: a thing ends where its light does
"""

from __future__ import annotations

import json
import math
from pathlib import Path

import bpy
from mathutils import Matrix, Vector

REPO = Path(__file__).resolve().parents[2]
SOURCE = REPO / "SourceArt"

THREADS = 2             # two renders run side by side on four cores
UNIT = 0.004            # meters to one scene unit, on the wall
EYE = (180.0, 250.0)    # the scene point straight ahead of the camera
DISTANCE = 2.6          # meters from the camera to the wall

# The color and strength of each light at each hour is the game's to say: Tools/prototype/web/roomlight.js.
# A light is rendered white and takes its color in the game, so changing that file changes no wall.
# Loose things are rendered in the light of its "night", under the grow lamp.
LAMP = (1.0, 0.88, 0.70)      # what the lamp's own lit board glows with


def strong(color, share):
    return [round(c * share, 4) for c in color]


def room_light() -> dict:
    """roomlight.js as {hour: {light: [red, green, blue]}}, each color already times its strength."""
    text = (REPO / "Tools/prototype/web/roomlight.js").read_text()
    start = "\nexport default"
    told = json.loads(text[text.index(start) + len(start):text.rindex("}") + 1])
    lamp = strong(told["lamp"][:3], told["lamp"][3])
    return {hour: {**{name: strong(light[:3], light[3]) for name, light in lights.items()}, "lamp": lamp} for hour, lights in told.items() if hour != "lamp"}


HOURS = room_light()
EXPOSURE = 1.0


def at(x: float, y: float, depth: float = 0.0, floor: float = 498.0, eye=None) -> Vector:
    """A point given by where it is SEEN: scene units on the wall, `depth` meters behind it.
    `eye` is the scene point straight ahead of the camera, for a place that isn't seen from EYE (table.py)."""
    eye = eye or EYE
    spread = (DISTANCE + depth) / DISTANCE
    wide = eye[0] + (x - eye[0]) * spread
    high = eye[1] + (y - eye[1]) * spread
    return Vector((wide * UNIT, depth, (floor - high) * UNIT))


def seen(point, floor: float = 498.0, eye=None):
    """The other way round from at(): where the camera sees a point of the set, in scene units."""
    eye = eye or EYE
    spread = DISTANCE / (DISTANCE + point.y)
    return (eye[0] + (point.x / UNIT - eye[0]) * spread, eye[1] + ((floor - point.z / UNIT) - eye[1]) * spread)


def on_wall(x: float, y: float, depth: float = 0.0, floor: float = 498.0) -> Vector:
    """A point by its true size: scene units measured on the wall, then moved back by `depth`."""
    return Vector((x * UNIT, depth, (floor - y) * UNIT))


# ---- The set

def start(samples: int = 96) -> bpy.types.Scene:
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.render.engine = "CYCLES"
    cycles = scene.cycles
    cycles.device = "CPU"
    cycles.samples = samples
    cycles.use_adaptive_sampling = True
    cycles.adaptive_threshold = 0.03
    cycles.use_denoising = True
    cycles.denoiser = "OPENIMAGEDENOISE"
    cycles.max_bounces = 6
    cycles.caustics_reflective = cycles.caustics_refractive = False
    cycles.seed = 7
    # Every picture is saved as light, not as colors for a screen: the numbers a camera would count.
    # tone.py turns light into colors, the same way for a sprite here as for a wall in the game.
    scene.render.image_settings.file_format = "OPEN_EXR"
    scene.render.image_settings.color_depth = "32"
    scene.render.threads_mode = "FIXED"
    scene.render.threads = THREADS
    world = bpy.data.worlds.new("World")
    scene.world = world
    ambient(0.0, (1, 1, 1))
    return scene


def ambient(strength: float, color) -> None:
    world = bpy.context.scene.world
    world.use_nodes = True
    sky = world.node_tree.nodes["Background"]
    sky.inputs[0].default_value = (*color, 1)
    sky.inputs[1].default_value = strength


def frame(left: float, top: float, right: float, bottom: float, pixels: float, floor: float = 498.0, eye=None) -> None:
    """Points the camera so the picture covers exactly this box of the scene. The camera always looks
    level: `eye` and `floor` say how high it stands, and the lens is shifted to the box."""
    eye = eye or EYE
    scene = bpy.context.scene
    wide, high = right - left, bottom - top
    scene.render.resolution_x = round(wide * pixels)
    scene.render.resolution_y = round(high * pixels)
    camera = scene.camera
    if camera is None:
        camera = bpy.data.objects.new("Camera", bpy.data.cameras.new("Camera"))
        scene.collection.objects.link(camera)
        scene.camera = camera
    camera.location = (eye[0] * UNIT, -DISTANCE, (floor - eye[1]) * UNIT)
    camera.rotation_euler = (math.radians(90), 0, 0)
    lens = camera.data
    lens.sensor_fit = "HORIZONTAL"
    lens.sensor_width = 36
    lens.lens = 36 * DISTANCE / (wide * UNIT)
    lens.shift_x = ((left + right) / 2 - eye[0]) / wide
    lens.shift_y = (eye[1] - (top + bottom) / 2) / wide
    lens.clip_start = 0.05


def shoot(path: Path, clear: bool = False):
    """Renders what the camera sees and gives it back as light: rows from the top, red green blue and cover."""
    import numpy as np
    scene = bpy.context.scene
    scene.render.film_transparent = clear
    scene.render.image_settings.color_mode = "RGBA"
    scratch = Path(path).with_suffix(".exr")
    scene.render.filepath = str(scratch)
    bpy.ops.render.render(write_still=True)
    image = bpy.data.images.load(str(scratch))
    wide, high = image.size
    light = np.empty(wide * high * 4, dtype=np.float32)
    image.pixels.foreach_get(light)
    bpy.data.images.remove(image)
    scratch.unlink()
    light = light.reshape(high, wide, 4)[::-1].copy()
    np.save(Path(path).with_suffix(".npy"), light)
    return light


def one_at_a_time(lights: dict, out: Path, name: str, world: str = "sky") -> None:
    """A picture for each light alone, all of them white: <name>-<light>.npy. The game adds them up
    again, each in the color and at the strength the hour calls for, so the light can change."""
    lamps = [o for o in bpy.data.objects if o.type == "LIGHT"]
    sky = bpy.context.scene.world.node_tree.nodes["Background"]
    for which, light in lights.items():
        for lamp in lamps:
            lamp.hide_render = lamp is not light
        sky.inputs[0].default_value = (1, 1, 1, 1)
        sky.inputs[1].default_value = 1.0 if which == world else 0.0
        shoot(out / f"{name}-{which}")


# ---- Light

def area(name: str, where, toward, size, watts: float, color, spread: float = 180.0):
    data = bpy.data.lights.new(name, "AREA")
    data.energy, data.color = watts, color
    data.shape = "RECTANGLE"
    data.size, data.size_y = size if isinstance(size, tuple) else (size, size)
    data.spread = math.radians(spread)
    light = bpy.data.objects.new(name, data)
    light.location = where
    light.rotation_euler = (Vector(toward) - Vector(where)).to_track_quat("-Z", "Y").to_euler()
    bpy.context.scene.collection.objects.link(light)
    return light


def ball(name: str, where, radius: float, watts: float, color):
    data = bpy.data.lights.new(name, "POINT")
    data.energy, data.color, data.shadow_soft_size = watts, color, radius
    light = bpy.data.objects.new(name, data)
    light.location = where
    bpy.context.scene.collection.objects.link(light)
    return light


# ---- Paints. Each is made once, and every one has some wear in it: nothing here is one flat color.

class Paint:
    """A little help with Blender's shader nodes."""

    def __init__(self, name: str):
        self.material = bpy.data.materials.new(name)
        self.material.use_nodes = True
        self.tree = self.material.node_tree
        self.shader = self.tree.nodes["Principled BSDF"]

    def node(self, kind: str, inputs: dict | None = None, **settings):
        node = self.tree.nodes.new(kind)
        for key, value in settings.items():
            setattr(node, key, value)
        for key, value in (inputs or {}).items():
            self.feed(node.inputs[key], value)
        return node

    def feed(self, socket, value) -> None:
        if isinstance(value, bpy.types.NodeSocket):
            self.tree.links.new(value, socket)
        else:
            if hasattr(socket.default_value, "__len__") and len(socket.default_value) == 4 and len(value) == 3:
                value = (*value, 1)
            socket.default_value = value

    def set(self, **inputs) -> "Paint":
        for key, value in inputs.items():
            self.feed(self.shader.inputs[key.replace("_", " ")], value)
        return self

    def place(self, stretch=(1, 1, 1), world: bool = True):
        coordinates = self.node("ShaderNodeNewGeometry").outputs["Position"] if world else self.node("ShaderNodeTexCoord").outputs["Object"]
        return self.node("ShaderNodeMapping", {"Vector": coordinates, "Scale": stretch}).outputs[0]

    def noise(self, size: float, detail: float = 4, stretch=(1, 1, 1), world: bool = True, rough: float = 0.55):
        """Clouds of 0 to 1. `size` is how many to a meter."""
        return self.node("ShaderNodeTexNoise", {"Vector": self.place(stretch, world), "Scale": size, "Detail": detail, "Roughness": rough}).outputs[0]

    def ramp(self, value, stops):
        node = self.node("ShaderNodeValToRGB", {"Fac": value})
        band = node.color_ramp
        while len(band.elements) < len(stops):
            band.elements.new(0.5)
        for element, (place, color) in zip(band.elements, stops):
            element.position = place
            element.color = (*color, 1) if len(color) == 3 else color
        return node.outputs[0]

    def blend(self, share, first, second, kind: str = "MIX"):
        node = self.node("ShaderNodeMixRGB", blend_type=kind)
        for key, value in (("Fac", share), ("Color1", first), ("Color2", second)):
            self.feed(node.inputs[key], value)
        return node.outputs[0]

    def bump(self, height, strength: float, distance: float = 0.002):
        self.feed(self.shader.inputs["Normal"], self.node("ShaderNodeBump", {"Height": height, "Strength": strength, "Distance": distance}).outputs[0])
        return self


def tint(color, share: float):
    """The same color, lighter (share over 1) or darker."""
    return tuple(min(1.0, c * share) for c in color)


def plaster(name: str, color, stains: float = 0.35) -> bpy.types.Material:
    """An old painted wall: rolled paint, patches where it was done again, and grime."""
    p = Paint(name)
    patches = p.ramp(p.noise(1.6, 3), [(0.36, tint(color, 0.80)), (0.62, color)])
    grime = p.ramp(p.noise(3.4, 8, (1, 1, 0.35)), [(0.40, tint(color, 1 - stains)), (0.60, color)])
    # Water that ran down it once, and the dark band that shoes and a mop leave along the floor.
    runs = p.ramp(p.noise(7, 4, (1, 1, 0.05)), [(0.55, (1, 1, 1)), (0.78, (1 - stains * 0.55,) * 3)])
    height = p.node("ShaderNodeSeparateXYZ", {"Vector": p.node("ShaderNodeNewGeometry").outputs["Position"]}).outputs["Z"]
    scuffs = p.ramp(height, [(0.03, (1 - stains * 0.8,) * 3), (0.42, (1, 1, 1))])
    worn = p.blend(1.0, p.blend(1.0, p.blend(0.5, patches, grime), runs, "MULTIPLY"), scuffs, "MULTIPLY")
    p.set(Base_Color=worn, Roughness=0.78, Specular_IOR_Level=0.3)
    p.bump(p.blend(0.25, p.noise(420, 2), p.noise(9, 5)), 0.35, 0.003)
    return p.material


def gloss_paint(name: str, color, chips: float = 0.5) -> bpy.types.Material:
    """Thick old gloss on woodwork, worn on the edges."""
    p = Paint(name)
    worn = p.ramp(p.noise(38, 6, (1, 1, 0.3)), [(0.30, tint(color, 0.45)), (0.38, color)])
    edge = p.node("ShaderNodeNewGeometry").outputs["Pointiness"]
    edges = p.ramp(edge, [(0.50, (0, 0, 0)), (0.56, (1, 1, 1))])
    p.set(Base_Color=p.blend(p.blend(chips, (0, 0, 0), edges), worn, tint(color, 1.25)), Roughness=0.42, Specular_IOR_Level=0.45)
    p.bump(p.noise(60, 4, (1, 1, 0.12)), 0.25, 0.002)
    return p.material


def boards(name: str, color, width: float = 0.11, along: str = "y") -> bpy.types.Material:
    """A worn plank floor. The planks run away from you, or side to side."""
    p = Paint(name)
    place = p.node("ShaderNodeSeparateXYZ", {"Vector": p.node("ShaderNodeNewGeometry").outputs["Position"]})
    across = place.outputs["X" if along == "y" else "Y"]
    plank = p.node("ShaderNodeMath", {0: across, 1: width}, operation="DIVIDE").outputs[0]
    number = p.node("ShaderNodeMath", {0: plank}, operation="FLOOR").outputs[0]
    inside = p.node("ShaderNodeMath", {0: plank}, operation="FRACT").outputs[0]
    shade = p.node("ShaderNodeTexWhiteNoise", {"W": number}, noise_dimensions="1D").outputs[0]
    stretch = (1, 0.06, 1) if along == "y" else (0.06, 1, 1)
    grain = p.noise(85, 6, stretch)
    wood = p.ramp(grain, [(0.30, tint(color, 0.45)), (0.55, color), (0.75, tint(color, 1.5))])
    wood = p.blend(0.55, wood, p.ramp(shade, [(0.0, tint(color, 0.55)), (1.0, tint(color, 1.45))]))
    worn = p.ramp(p.noise(2.4, 4), [(0.42, (0, 0, 0)), (0.7, (0.5, 0.5, 0.5))])
    wood = p.blend(worn, wood, tint(color, 1.7))
    gap = p.ramp(inside, [(0.0, (0, 0, 0)), (0.035, (1, 1, 1)), (0.965, (1, 1, 1)), (1.0, (0, 0, 0))])
    p.set(Base_Color=p.blend(1.0, wood, p.blend(0.88, (1, 1, 1), gap), "MULTIPLY"), Specular_IOR_Level=0.4,
          Roughness=p.ramp(grain, [(0.3, (0.65,) * 3), (0.7, (0.38,) * 3)]))
    p.bump(p.blend(0.7, grain, gap), 0.5, 0.003)
    return p.material


def cardboard(name: str = "Cardboard", color=(0.42, 0.27, 0.14)) -> bpy.types.Material:
    p = Paint(name)
    ribs = p.noise(300, 2, (0.03, 0.03, 1))
    p.set(Base_Color=p.blend(0.5, p.ramp(p.noise(9, 6), [(0.35, tint(color, 0.72)), (0.62, tint(color, 1.12))]), p.ramp(ribs, [(0.3, tint(color, 0.85)), (0.7, color)])), Roughness=0.85)
    p.bump(ribs, 0.12, 0.001)
    return p.material


def fabric(name: str, color) -> bpy.types.Material:
    """Pot felt: a fuzzy weave that catches light along its edge."""
    p = Paint(name)
    weave = p.noise(330, 3, world=False)
    p.set(Base_Color=p.ramp(p.blend(0.4, weave, p.noise(14, 5, world=False)), [(0.32, tint(color, 0.55)), (0.66, tint(color, 1.35))]), Roughness=0.95, Sheen_Weight=0.5, Sheen_Roughness=0.4)
    p.bump(weave, 0.6, 0.003)
    return p.material


def soil(name: str, wet: bool) -> bpy.types.Material:
    p = Paint(name)
    crumbs = p.noise(110, 8, world=False, rough=0.7)
    color = (0.035, 0.021, 0.013) if wet else (0.27, 0.185, 0.115)
    p.set(Base_Color=p.ramp(crumbs, [(0.32, tint(color, 0.4)), (0.55, color), (0.70, tint(color, 1.7))]), Roughness=0.32 if wet else 0.96, Specular_IOR_Level=0.7 if wet else 0.2)
    p.bump(crumbs, 1.0, 0.012)
    return p.material


def plastic(name: str, color, rough: float = 0.4) -> bpy.types.Material:
    p = Paint(name)
    p.set(Base_Color=p.ramp(p.noise(12, 6, world=False), [(0.35, tint(color, 0.8)), (0.65, tint(color, 1.1))]), Roughness=p.ramp(p.noise(26, 5, world=False), [(0.35, (rough * 0.8,) * 3), (0.7, (min(1, rough * 1.4),) * 3)]))
    p.bump(p.noise(90, 3, world=False), 0.06, 0.001)
    return p.material


def metal(name: str, color=(0.62, 0.63, 0.65), rough: float = 0.32) -> bpy.types.Material:
    p = Paint(name)
    p.set(Base_Color=color, Metallic=1.0, Roughness=p.ramp(p.noise(40, 5, world=False), [(0.35, (rough * 0.7,) * 3), (0.7, (min(1, rough * 1.5),) * 3)]))
    return p.material


def glass(name: str = "Glass") -> bpy.types.Material:
    p = Paint(name)
    p.set(Base_Color=(0.93, 0.97, 0.96), Roughness=0.03, IOR=1.45, Transmission_Weight=1.0)
    return p.material


def glow(name: str, color, strength: float) -> bpy.types.Material:
    p = Paint(name)
    p.set(Base_Color=(0, 0, 0), Emission_Color=color, Emission_Strength=strength)
    return p.material


# ---- Shapes

def box(name: str, low, high, paint, round_by: float = 0.002):
    """A block from one corner to the other, with its edges taken off so they catch the light."""
    low, high = Vector(low), Vector(high)
    bpy.ops.mesh.primitive_cube_add(size=1, location=(low + high) / 2)
    thing = bpy.context.object
    thing.name = name
    thing.scale = high - low
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    if round_by:
        bevel = thing.modifiers.new("Edges", "BEVEL")
        bevel.width, bevel.segments = round_by, 3
        bevel.limit_method = "ANGLE"
        soft(thing)
    thing.data.materials.append(paint)
    return thing


def soft(thing) -> None:
    for face in thing.data.polygons:
        face.use_smooth = True
    thing.data.set_sharp_from_angle(angle=math.radians(40))


def model(path: str, where, paints: dict, turn=(0, 0, 0), scale: float = 1.0, round_by: float = 0.0):
    """One of the game's own models from SourceArt/, repainted. `paints` goes by the start of a slot's name."""
    before = set(bpy.data.objects)
    bpy.ops.import_scene.gltf(filepath=str(SOURCE / path))
    fresh = [o for o in bpy.data.objects if o not in before]
    things = [o for o in fresh if o.type == "MESH"]
    move = Matrix.Translation(Vector(where)) @ Matrix([[*row, 0] for row in __import__("mathutils").Euler([math.radians(a) for a in turn]).to_matrix()] + [[0, 0, 0, 1]]) @ Matrix.Scale(scale, 4)
    for thing in things:
        place = thing.matrix_world.copy()
        thing.parent = None
        thing.matrix_world = move @ place
        for slot in thing.material_slots:
            for start_of, paint in paints.items():
                if slot.material and slot.material.name.startswith(start_of):
                    slot.material = paint
                    break
        soft(thing)
        if round_by:
            bevel = thing.modifiers.new("Edges", "BEVEL")
            bevel.width, bevel.segments = round_by, 2
    for other in fresh:
        if other not in things:
            bpy.data.objects.remove(other)
    return things


def hide(things, camera_only: bool = True) -> None:
    """Out of the picture, but still in the light: its color still bounces onto what is shown."""
    for thing in things:
        thing.visible_camera = False
        if not camera_only:
            thing.hide_render = True


def catch_shadow(things) -> None:
    for thing in things:
        thing.is_shadow_catcher = True
