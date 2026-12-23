#!/usr/bin/env python3
"""Draw the picture over the front page: two fingers part a blind, an eye looks out, and police lights shine on it all.

    docs/pictures/banner.webp           over the front page, 2560 x 640 with round, see-through corners
    docs/pictures/banner-narrow.webp    the hand and the eye from it, 1440 x 640, for phones
    SourceArt/Marketing/GitHub/share-background.jpg     the same scene, taller, for the link preview (--share)

It's a small 3D scene, built and lit from the numbers below, and photographed by Blender. There's no scene file to
keep: change a number and run it again. Only the hand's shape isn't from here. It's the free (CC0) hand of MakeHuman's
body, in SourceArt/Marketing/GitHub/hand.json, and BEND says how its fingers bend. It needs Blender 5 or newer:

    sudo pacman -S blender
    blender --background --python Tools/draw-banner.py                  the banner, which takes a few minutes
    blender --background --python Tools/draw-banner.py -- --quick       a rough look, in Saved/GitHub/, about a minute
    blender --background --python Tools/draw-banner.py -- --share       the link preview's background instead

After --share, "python3 Tools/make-github-pictures.py --share" puts the name on it. The store art keeps its own,
flat drawing of the same idea, in Tools/make-store-art.py.

One unit is about a centimeter. x goes right, z goes up, and the street, where the camera is, is at minus y.
"""

from __future__ import annotations

import json
import math
import sys
from pathlib import Path

try:
    import bpy
    import numpy as np
    from mathutils import Matrix, Vector
    from mathutils.bvhtree import BVHTree
except ImportError:
    sys.exit("This needs Blender. Install it with: sudo pacman -S blender\nThen run: blender --background --python Tools/draw-banner.py")

ROOT = Path(__file__).resolve().parent.parent
PICTURES = ROOT / "docs" / "pictures"
SHARE = ROOT / "SourceArt" / "Marketing" / "GitHub" / "share-background.jpg"
HAND = ROOT / "SourceArt" / "Marketing" / "GitHub" / "hand.json"
QUICK = ROOT / "Saved" / "GitHub"

BANNER = (2560, 640)            # twice the size it's shown at, so it stays sharp on a good screen
NARROW = (280, 1440)            # the part phones get: where it starts, and how wide it is
SHARE_SIZE = (1280, 640)
CORNER = 32                     # the round corners, and outside them it's see-through
SAMPLES = 48                    # how many times each dot is measured. More is smoother and slower

EYE = (1.40, 0.22)              # the middle of the eye, x and z
PITCH, WIDTH = 0.74, 0.98       # from one slat to the next, and how wide a slat is
OPEN_UP, OPEN_DOWN = 1.60, 1.33     # how far the slats are pushed apart
OPEN_X, OPEN_LEFT, OPEN_RIGHT = -2.9, 7.4, 6.4      # where they're widest apart, and how far that reaches to each side
PUSH_UP, PUSH_DOWN = -1.9, -2.3     # where the index finger lifts the upper slat, and the middle finger pulls the lower one down
DEPTH = 3.3                     # how far behind the slats the eye is
BALL = 1.62                     # the eyeball
IRIS, PUPIL = 0.64, 0.40
GAZE = (0.03, 0.04)             # straight at you
FACE_SIZE = 1.13                # the face is a little bigger than life, so the eye reads on a phone

# Their right hand, behind the slats, with its back to the street. How far each finger goes aside, and how far each of
# its three joints bends, in degrees. The ring and little fingers are folded away.
BEND = {"thumb": (0, 15, 20, 25), "index": (6.0, -0.6, 7.3, 5.2), "middle": (-5.0, 2.3, 35.3, 18.9), "ring": (9.9, -25.0, 58.0, 36.2), "little": (-4, 66, 90, 50)}
HAND_AT = (-9.10, 6.04, 0.49)   # the wrist
HAND_WAY, HAND_UP = (0.571, -0.820, -0.029), (0.565, 0.368, 0.738)      # which way the fingers point, and the side the thumb is on
HAND_SIZE = 0.62                # a hand as big as life would fill the whole picture
THIN = 0.11                     # how much thinner the fingers get between the joints

random = np.random.default_rng(4)


# ---------------------------------------------------------------------------
# Small tools
# ---------------------------------------------------------------------------

def smooth(a, b, x):
    """0 at a, 1 at b, and a soft bend between."""
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def bell(x, wide):
    return np.exp(-(x / wide) ** 2)


def light(color: str) -> tuple:
    """A web color as amounts of light, which is what Blender counts in."""
    parts = [int(color[i:i + 2], 16) / 255 for i in (1, 3, 5)]
    return tuple(c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4 for c in parts)


def blur(picture, amount):
    """A soft blur, rows then columns. amount is in dots."""
    reach = max(1, int(amount * 3))
    weights = np.exp(-0.5 * (np.arange(-reach, reach + 1) / amount) ** 2)
    weights /= weights.sum()
    for axis in (0, 1):
        edges = [(reach, reach) if a == axis else (0, 0) for a in range(picture.ndim)]
        padded, total = np.pad(picture, edges, mode="edge"), 0
        for i, weight in enumerate(weights):
            part = [slice(None)] * picture.ndim
            part[axis] = slice(i, i + picture.shape[axis])
            total = total + padded[tuple(part)] * weight
        picture = total
    return picture


def grid(rows, columns, closed=False, flip=False):
    """The squares between rows of points. closed joins the last column to the first, for tubes."""
    faces = []
    for i in range(rows - 1):
        for j in range(columns if closed else columns - 1):
            k = (j + 1) % columns
            face = (i * columns + j, i * columns + k, (i + 1) * columns + k, (i + 1) * columns + j)
            faces.append(face[::-1] if flip else face)
    return faces


def shape(name, points, faces, material, uv=None, flat=False):
    """Put a shape in the scene."""
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata([tuple(map(float, p)) for p in points], [], faces)
    mesh.polygons.foreach_set("use_smooth", [not flat] * len(mesh.polygons))
    if uv is not None:
        corner = np.empty(len(mesh.loops), int)
        mesh.loops.foreach_get("vertex_index", corner)
        mesh.uv_layers.new(name="uv").data.foreach_set("uv", np.asarray(uv)[corner].astype(np.float32).ravel())
    mesh.materials.append(material)
    made = bpy.data.objects.new(name, mesh)
    bpy.context.scene.collection.objects.link(made)
    return made


def tube(line, thick, sides=8):
    """Points and faces of a thin tube along a line, with its own thickness at every point."""
    line = np.asarray(line)
    along = np.gradient(line, axis=0)
    along /= np.linalg.norm(along, axis=1)[:, None]
    across = np.cross(along, (0, 1, 0.01))
    across /= np.linalg.norm(across, axis=1)[:, None]
    other = np.cross(along, across)
    turn = np.linspace(0, math.tau, sides, endpoint=False)
    ring = across[:, None] * np.cos(turn)[None, :, None] + other[:, None] * np.sin(turn)[None, :, None]
    return (line[:, None] + thick[:, None, None] * ring).reshape(-1, 3), grid(len(line), sides, True)


# ---------------------------------------------------------------------------
# What things are made of
# ---------------------------------------------------------------------------

class Material:
    """One Blender material. Words after the roughness are names of its settings, with _ for a space."""

    def __init__(self, name, color=(0.5, 0.5, 0.5), rough=0.5, **settings):
        self.made = bpy.data.materials.new(name)
        self.nodes, self.links = self.made.node_tree.nodes, self.made.node_tree.links
        self.main = self.nodes["Principled BSDF"]
        self.main.inputs["Base Color"].default_value = (*color, 1)
        self.main.inputs["Roughness"].default_value = rough
        for key, value in settings.items():
            self.main.inputs[key.replace("_", " ")].default_value = value

    def noise(self, scale, detail=4, stretch=(1, 1, 1), cells=False):
        """Uneven gray, to vary something with. cells gives the pattern of skin."""
        place, sized = self.nodes.new("ShaderNodeNewGeometry"), self.nodes.new("ShaderNodeMapping")
        sized.inputs["Scale"].default_value = stretch
        self.links.new(place.outputs["Position"], sized.inputs["Vector"])
        made = self.nodes.new("ShaderNodeTexVoronoi" if cells else "ShaderNodeTexNoise")
        made.inputs["Scale"].default_value = scale
        if not cells:
            made.inputs["Detail"].default_value = detail
        self.links.new(sized.outputs["Vector"], made.inputs["Vector"])
        return made.outputs["Distance" if cells else "Fac"]

    def bumps(self, *layers):
        """Rough the surface up. Each layer: the noise, how strong, how deep."""
        last = None
        for noise, strength, deep in layers:
            bump = self.nodes.new("ShaderNodeBump")
            bump.inputs["Strength"].default_value, bump.inputs["Distance"].default_value = strength, deep
            self.links.new(noise, bump.inputs["Height"])
            if last:
                self.links.new(last.outputs["Normal"], bump.inputs["Normal"])
            last = bump
        self.links.new(last.outputs["Normal"], self.main.inputs["Normal"])

    def ramp(self, amount, stops, into="Base Color"):
        """Turn an amount from 0 to 1 into colors."""
        ramp = self.nodes.new("ShaderNodeValToRGB")
        ramp.color_ramp.elements[0].position, ramp.color_ramp.elements[1].position = stops[0][0], stops[-1][0]
        ramp.color_ramp.elements[0].color, ramp.color_ramp.elements[1].color = (*stops[0][1], 1), (*stops[-1][1], 1)
        for at, color in stops[1:-1]:
            ramp.color_ramp.elements.new(at).color = (*color, 1)
        self.links.new(amount, ramp.inputs[0])
        self.links.new(ramp.outputs[0], self.main.inputs[into])


def skin(name, color, rough, fine):
    """Light goes a little way into it, redder the deeper, as it does in skin."""
    made = Material(name, color, rough, Subsurface_Weight=0.45, Subsurface_Scale=0.22, Coat_Weight=0.12, Coat_Roughness=0.3)
    made.main.inputs["Subsurface Radius"].default_value = (1.0, 0.32, 0.14)
    made.ramp(made.noise(1.6, 5), [(0.3, tuple(c * 0.72 for c in color)), (0.72, tuple(min(1, c * 1.22) for c in color))])
    made.bumps((made.noise(2.6), 0.25, 0.06), (made.noise(17 * fine, cells=True), 0.15, 0.02), (made.noise(42 * fine), 0.22, 0.01))
    return made.made


def shining(name, color, power, streetside=False):
    """Something that gives light. streetside: only toward the street, dark from inside the room."""
    made = bpy.data.materials.new(name)
    nodes, links = made.node_tree.nodes, made.node_tree.links
    nodes.clear()
    glow, out = nodes.new("ShaderNodeEmission"), nodes.new("ShaderNodeOutputMaterial")
    glow.inputs["Strength"].default_value = power
    links.new(glow.outputs[0], out.inputs[0])
    if not streetside:
        glow.inputs["Color"].default_value = (*color, 1)
        return made
    paint, place, split = nodes.new("ShaderNodeVertexColor"), nodes.new("ShaderNodeNewGeometry"), nodes.new("ShaderNodeSeparateXYZ")
    test, pick = nodes.new("ShaderNodeMath"), nodes.new("ShaderNodeMix")
    paint.layer_name, test.operation, pick.data_type = "paint", "LESS_THAN", "RGBA"
    test.inputs[1].default_value = 0
    pick.inputs[6].default_value = (0, 0, 0, 1)
    links.new(place.outputs["Incoming"], split.inputs[0])
    links.new(split.outputs[1], test.inputs[0])
    links.new(test.outputs[0], pick.inputs[0])
    links.new(paint.outputs[0], pick.inputs[7])
    links.new(pick.outputs[2], glow.inputs["Color"])
    return made


# ---------------------------------------------------------------------------
# The blinds
# ---------------------------------------------------------------------------

def push(x, away, way):
    """How far a slat's edge is pushed from where it hangs. way is 1 above the opening and -1 below it."""
    x, away = np.asarray(x, float), np.maximum(np.asarray(away, float), 0)
    lens = np.exp(-1.4 * (np.abs(x - OPEN_X) / np.where(x < OPEN_X, OPEN_LEFT, OPEN_RIGHT)) ** 2.4)
    if way > 0:
        return (OPEN_UP * lens + 0.30 * bell(x - PUSH_UP, 2.0)) * np.exp(-away / (PITCH * 2.1))
    return (OPEN_DOWN * lens + 0.32 * bell(x - PUSH_DOWN, 1.1)) * np.exp(-away / (PITCH * 2.0))


def slat_edge(x, count, way, part):
    """The height of a slat's edge. count is from the opening. part 0 is the edge nearest to it, 1 the far one."""
    away = count * PITCH + part * (PITCH - 0.055)
    return way * (away + push(x, away, way))


def draw_blinds():
    metal = Material("slat", light("#46433f"), 0.34, Coat_Weight=0.35, Coat_Roughness=0.22)
    worn = metal.nodes.new("ShaderNodeMapRange")            # old slats: shiny here, dull there
    for i, value in enumerate((0.35, 0.7, 0.30, 0.62), 1):
        worn.inputs[i].default_value = value
    metal.links.new(metal.noise(2.2, 8, (0.5, 1, 2.2)), worn.inputs[0])
    metal.links.new(worn.outputs[0], metal.main.inputs["Roughness"])
    metal.bumps((metal.noise(1.2, stretch=(0.25, 1, 3)), 0.10, 0.05), (metal.noise(60, stretch=(0.2, 1, 6)), 0.05, 0.004))
    x = np.linspace(-13, 13, 521)
    for way in (1, -1):
        for count in range(11):
            near, far = slat_edge(x, count, way, 0), slat_edge(x, count, way, 1)
            top, bottom = (far, near) if way > 0 else (near, far)
            # A slat keeps its width. Where two edges come closer it has to tilt, so its bottom edge comes forward.
            high = np.clip(top - bottom, 0.05, WIDTH - 0.01)
            deep = np.sqrt(WIDTH ** 2 - high ** 2)
            outline = []
            for side, steps in ((1, np.linspace(0, 1, 14)), (-1, np.linspace(1, 0, 14))):
                for t in steps:
                    out = 0.065 * 4 * t * (1 - t) + side * 0.014 * (1 - (2 * t - 1) ** 12) ** 0.5       # curved, and thin
                    outline.append(np.stack([x, deep * (t - 0.5) - high / WIDTH * out, bottom + high * t + deep / WIDTH * out], 1))
            shape("slat", np.stack(outline, 1).reshape(-1, 3), grid(len(x), len(outline), True, True), metal.made)

    # The lamp-lit room shows as thin lines between the slats, brightest by the opening.
    room = shining("room", None, 1.7, streetside=True)
    x, steps = np.linspace(-13, 13, 261), np.linspace(0.66, 11 * PITCH, 110)
    for way in (1, -1):
        points = np.stack([np.stack([x, np.full_like(x, 0.62), way * (away + push(x, away, way))], 1) for away in steps]).reshape(-1, 3)
        sheet = shape("sheet", points, grid(len(steps), len(x)), room)
        far = np.hypot(points[:, 0] - OPEN_X, points[:, 2] * 1.6)
        near = bell(far, 4)[:, None]
        color = (np.array(light("#f2c179")) * near + np.array(light("#b9692a")) * (1 - near)) * (0.10 + 0.9 * bell(far, 5.2))[:, None]
        paint = sheet.data.color_attributes.new("paint", "FLOAT_COLOR", "POINT")
        paint.data.foreach_set("color", np.concatenate([color, np.ones((len(points), 1))], 1).astype(np.float32).ravel())

    dark = Material("dark", (0.004, 0.004, 0.005), 1.0, Specular_IOR_Level=0.0).made        # past the face it's only dark
    shape("dark", [(-14, 7, -9), (14, 7, -9), (14, 7, 9), (-14, 7, 9)], [(0, 1, 2, 3)], dark)
    cord = Material("cord", (0.10, 0.09, 0.09), 0.8).made
    for x in (-7.35, 7.55):
        shape("cord", *tube([(x, -0.52, z) for z in np.linspace(-9, 9, 60)], np.full(60, 0.045), 10), cord)


# ---------------------------------------------------------------------------
# The face. u goes right and v goes up from the middle of the eye, and the nose is on the left
# ---------------------------------------------------------------------------

def upper_lid(u):
    t = np.clip((u + 1.5) / 3.0, 0, 1)
    return (-0.17 + 0.27 * t) + 0.47 * np.sin(np.pi * t ** 0.88) ** 0.68


def lower_lid(u):
    t = np.clip((u + 1.5) / 3.0, 0, 1)
    return (-0.17 + 0.27 * t) - 0.30 * np.sin(np.pi * t ** 1.10) ** 0.85


def ball(u, v, size=BALL):
    """How deep the eyeball's front is at u, v."""
    return DEPTH + BALL - np.sqrt(np.maximum(size * size - u * u - v * v, 1e-4))


def brow(t):
    """The height of the eyebrow, from the nose (0) to its end (1). Low by the nose: a wary frown."""
    t = np.clip(t, 0, 1)
    return 0.57 + 0.43 * np.sin(t * 2.1) - 0.42 * t ** 2.2


def face_depth(u, v):
    """How deep the skin is at u, v. Smaller is closer to the street."""
    bone = DEPTH + 0.56 + 0.035 * (u - 0.2) ** 2 * (u > 0.2) + 0.02 * v * v
    bone = bone - 1.05 * bell(v - 1.30 - 0.06 * u, 0.66) * (1 - 0.35 * smooth(1.2, 3.6, u))       # the bone over the eye
    bone = bone - 0.34 * smooth(-1.35, -3.3, u) * (1 - 0.15 * v)                                  # the nose
    bone = bone + 5.0 * smooth(-4.8, -7.0, u)                                                     # past the nose it falls away, behind the hand
    bone = bone - 0.55 * smooth(-0.35, -1.9, v) * smooth(-2.6, -0.6, u)                           # the cheek
    # The lids lie over the eyeball, and run into the bone without an edge.
    far = np.hypot(u, v * 1.1)
    lid = ball(np.minimum(far, 1.2), 0, BALL + 0.19) + np.maximum(far - 1.2, 0) * 0.886 - 0.02
    soft = 0.34 + 0.50 * smooth(-0.25, -0.7, v) + 0.16 * np.sin(u * 3.1 + 1) * smooth(-0.3, -0.6, v)
    part = np.clip(0.5 + 0.5 * (bone - lid) / soft, 0, 1)
    depth = bone * (1 - part) + lid * part - soft * part * (1 - part)
    beside = smooth(-2.0, -1.3, u) * (1 - smooth(1.6, 2.3, u))
    fold = v - (upper_lid(u) + 0.19 + 0.05 * np.cos(u * 1.1) - 0.10 * smooth(0.6, 2.0, u) - 0.10 * smooth(-0.7, -1.6, u))
    depth = depth + (0.13 * bell(fold, 0.055) - 0.11 * bell(fold - 0.17, 0.17)) * beside          # the fold over the upper lid
    tired = v - (lower_lid(u) - 0.36 - 0.06 * np.cos(u) - 0.05 * np.sin(u * 2.2))                 # the tired line under the eye
    depth = depth + 0.075 * bell(tired, 0.13) * smooth(-1.6, -1.0, u) * (1 - smooth(-0.2, 1.1, u))
    depth = depth - 0.055 * bell(tired - 0.19, 0.13) * smooth(-1.4, -0.7, u) * (1 - smooth(0.5, 1.3, u))
    for angle, long in ((0.42, 0.9), (0.06, 1.0), (-0.32, 0.9)):                                  # lines at the outer corner
        off = -(u - 1.62) * math.sin(angle) + (v - 0.02) * math.cos(angle)
        along = (u - 1.62) * math.cos(angle) + (v - 0.02) * math.sin(angle)
        depth = depth + 0.035 * bell(off, 0.04) * smooth(0.05, 0.3, along) * (1 - smooth(0.5 * long, 1.1 * long, along))
    return depth


def draw_skin():
    """The skin is rings of points: the first go round the edge of the lids, the last lie outside the opening."""
    count = 420
    turn = np.linspace(0, math.tau, count, endpoint=False)
    u = 1.5 * np.cos(turn)
    edge = np.stack([u, np.where(np.sin(turn) >= 0, upper_lid(u), lower_lid(u))], 1)
    walked = np.concatenate([[0], np.cumsum(np.linalg.norm(np.roll(edge, -1, 0) - edge, axis=1))])
    even, closed = np.linspace(0, walked[-1], count, endpoint=False), np.vstack([edge, edge[:1]])
    u, v = np.interp(even, walked, closed[:, 0]), np.interp(even, walked, closed[:, 1])

    def soften(a):
        for _ in range(30):
            a = (np.roll(a, 1) + 2 * a + np.roll(a, -1)) / 4
        return a

    du, dv = np.roll(u, -1) - np.roll(u, 1), np.roll(v, -1) - np.roll(v, 1)
    out = np.stack([soften(dv / np.hypot(du, dv)), soften(-du / np.hypot(du, dv))])             # straight out from the lid's edge
    turn = np.arctan2(v * 1.9, u)
    around = np.stack([np.cos(turn), np.sin(turn)])
    rows = []
    for reach in [-0.10, -0.05, -0.02, 0, *np.linspace(0.015, 0.9, 85), *np.geomspace(0.92, 7.5, 95)]:
        mixed = smooth(0.0, 2.2, reach)
        way = out * (1 - mixed) + around * mixed
        way /= np.hypot(*way)
        a, b = u + way[0] * reach, v + way[1] * reach
        if reach > 0:
            depth = face_depth(a, b) + 0.05 * math.exp(-reach / 0.03)
        else:       # the lid's own thickness, going in to the eyeball
            depth = ball(a, b, BALL + 0.02) - 0.14 * (1 - min(1, {-0.10: 0.10, -0.05: 0.06, -0.02: 0.02, 0: 0}[reach] / 0.10)) - (0.05 if reach == 0 else 0)
        rows.append(np.stack([a + EYE[0], depth, b + EYE[1]], 1))
    return shape("face", np.concatenate(rows), grid(len(rows), count, True), skin("face", light("#94664b"), 0.40, 1.0))


def paint_eye(size=1400):
    """The eyeball's colors seen from the front, and the iris alone, which shines a little by itself."""
    paint = np.random.default_rng(3)
    row, column = np.mgrid[0:size, 0:size]
    u, v = (column + 0.5) / size * 2 * BALL - BALL, BALL - (row + 0.5) / size * 2 * BALL
    far, turn = np.hypot(u - GAZE[0], v - GAZE[1]) / IRIS, np.arctan2(v - GAZE[1], u - GAZE[0])

    def fibers(waves, strong):
        total = np.zeros_like(turn)
        for wave in waves:
            total += np.sin(turn * wave + paint.uniform(0, 6.28) + far * paint.uniform(-2, 2)) * paint.uniform(0.4, 1)
        return total / len(waves) * strong

    wide, thin = fibers(range(23, 60, 3), 2.4), fibers(range(70, 170, 7), 2.6)
    deep, middle, gold, pale = (np.array(light(c)) for c in ("#1f0d03", "#7c3c08", "#d9820f", "#ffc24a"))
    bright = np.clip(0.62 + 0.22 * wide + 0.20 * thin - 0.55 * np.abs(far - 0.58) ** 1.2, 0, 1)[..., None]
    iris = deep * (1 - bright) + middle * bright
    more = np.clip((bright - 0.45) / 0.55, 0, 1)
    iris = iris * (1 - more) + gold * more
    collar = 0.45 * bell(far - 0.50 - 0.03 * wide, 0.075)[..., None]
    iris = iris * (1 - collar) + pale * collar
    iris = iris * ((1 - 0.92 * smooth(0.80, 1.0, far)) * smooth(PUPIL - 0.02, PUPIL + 0.07, far))[..., None]    # a dark ring, and the pupil
    iris = iris * (1 - 0.45 * smooth(0.02, 0.42, v - GAZE[1]))[..., None]                                       # the lid's shadow

    red = np.array(light("#b5523c"))
    white = np.array(light("#d6cabd")) * (1 - 0.62 * smooth(-0.05, 0.42, v) - 0.55 * smooth(0.60, 1.30, np.abs(u)))[..., None]
    corner = 0.35 * smooth(0.75, 1.3, np.abs(u))[..., None]
    white = white * (1 - corner) + red * corner
    veins = np.zeros((size, size))
    for _ in range(26):
        side = paint.choice([-1, 1])
        x, y, dy = side * BALL * 0.98, paint.uniform(-0.5, 0.4), paint.uniform(-0.3, 0.3)
        for _ in range(int(paint.uniform(40, 110))):
            j, i = int((x + BALL) / (2 * BALL) * size), int((BALL - y) / (2 * BALL) * size)
            if 1 < i < size - 2 and 1 < j < size - 2:
                veins[i - 1:i + 2, j - 1:j + 2] += 0.3
            dy = (dy + paint.normal(0, 0.25)) * 0.93
            x, y = x - side * 0.006, y + dy * 0.006
    veins = np.clip(blur(veins, 1.2), 0, 0.5)[..., None]
    white = white * (1 - veins) + red * 0.8 * veins

    outside = smooth(0.97, 1.05, far)[..., None]
    pictures = []
    for name, colors in (("eye", iris * (1 - outside) + white * outside), ("iris", iris * (1 - outside))):
        picture = bpy.data.images.new(name, size, size, float_buffer=True)
        picture.colorspace_settings.name = "Non-Color"
        picture.pixels.foreach_set(np.concatenate([colors[::-1], np.ones((size, size, 1))], 2).astype(np.float32).ravel())
        pictures.append(picture)
    return pictures


def draw_eye():
    """The painted ball, the clear dome in front of it, the pink corner and the wet line on the lower lid. Returns what's wet."""
    eye = Material("eye", rough=0.5, Subsurface_Weight=0.08, Subsurface_Scale=0.1, Specular_IOR_Level=0.0, Emission_Strength=0.22)
    where = eye.nodes.new("ShaderNodeUVMap")
    where.uv_map = "uv"
    for picture, into in zip(paint_eye(), ("Base Color", "Emission Color")):
        node = eye.nodes.new("ShaderNodeTexImage")
        node.image = picture
        eye.links.new(where.outputs[0], node.inputs[0])
        eye.links.new(node.outputs[0], eye.main.inputs[into])
    water = Material("water", (1, 1, 1), 0.015, Transmission_Weight=1.0, IOR=1.36).made
    out, turn = np.meshgrid(np.linspace(0, 1.45, 90), np.linspace(0, math.tau, 140, endpoint=False), indexing="ij")
    u, v = (BALL * np.sin(out) * np.cos(turn)).ravel(), (BALL * np.sin(out) * np.sin(turn)).ravel()
    depth, far = DEPTH + (BALL - BALL * np.cos(out)).ravel(), np.hypot(u - GAZE[0], v - GAZE[1]) / IRIS
    faces = grid(90, 140, True, True)
    at = lambda depth: np.stack([u + EYE[0], depth, v + EYE[1]], 1)
    shape("eyeball", at(depth + 0.12 * (1 - smooth(0.55, 1.04, far))), faces, eye.made, np.stack([(u + BALL) / (2 * BALL), (v + BALL) / (2 * BALL)], 1))
    dome = shape("dome", at(depth - 0.012 - 0.20 * np.maximum(0, 1 - (far / 1.12) ** 2) ** 1.25), faces, water)

    pink = Material("pink", light("#a34a3a"), 0.18, Subsurface_Weight=0.5, Subsurface_Scale=0.1).made
    ring = np.stack([0.14 * np.sin(out) * np.cos(turn), 0.10 * np.cos(out), 0.075 * np.sin(out) * np.sin(turn)], 2).reshape(-1, 3) * [1, -1, 1]
    shape("corner", ring + [EYE[0] - 1.33, DEPTH + 0.64, EYE[1] - 0.155], faces, pink)
    u = np.linspace(-1.3, 1.36, 80)
    v = lower_lid(u) + 0.025
    tear = shape("tear", *tube(np.stack([u + EYE[0], ball(u, v) - 0.03, v + EYE[1]], 1), 0.028 * np.sin(np.linspace(0.2, 2.94, 80))), water)
    for wet in (dome, tear):
        wet.visible_shadow = wet.visible_diffuse = False
    return dome, tear


def draw_hair():
    points, faces, start = [], [], 0

    def hair(line, thick):
        nonlocal start
        new, squares = tube(line, thick * (1 - np.linspace(0, 1, len(line)) ** 1.6 * 0.92), 5)
        points.append(new)
        faces.extend(tuple(i + start for i in square) for square in squares)
        start += len(new)

    def lash(root, way, bend, long, thick):
        t = np.linspace(0, 1, 9)[:, None]
        hair(np.asarray(root) + (np.asarray(way) * t + np.asarray(bend) * t ** 2) * long, thick)

    for i in range(92):
        u = -1.18 + 2.62 * (i + random.uniform(-0.3, 0.3)) / 91
        v, part = float(upper_lid(u)) + 0.012, (u + 1.2) / 2.6
        fan = -0.35 + 1.15 * part + random.normal(0, 0.2)
        long = (0.20 + 0.22 * math.sin(math.pi * min(1, 0.25 + part * 0.75))) * random.uniform(0.55, 1.15)
        lash((u + EYE[0], float(ball(u, v, BALL + 0.02)) - 0.20 + 0.03 * random.uniform(-1, 1), v + EYE[1]), (fan * 0.55, -0.75, -0.10), (fan * 0.35, -0.05, 0.72), long, 0.0125)
    for i in range(64):
        u = -0.9 + 2.25 * (i + random.uniform(-0.4, 0.4)) / 63
        v, part = float(lower_lid(u)) - 0.03, (u + 1) / 2.3
        lash((u + EYE[0], float(ball(u, v, BALL + 0.02)) - 0.17, v + EYE[1]), ((part - 0.4) * 0.6 + random.normal(0, 0.1), -0.5, -0.35), ((part - 0.4) * 0.3, 0, -0.2), random.uniform(0.14, 0.24), 0.0075)
    for _ in range(2300):       # the eyebrow, each hair lying along the skin
        t, w = random.beta(1.35, 1.3), float(np.clip(random.normal(0, 0.55), -1.1, 1.1))
        u, v = -1.85 + 4.2 * t, float(brow(t)) + w * (0.24 * (1 - t) ** 0.5 * min(1, 0.35 + t / 0.16) + 0.03)
        slope = math.atan((float(brow(t + 0.02)) - float(brow(t - 0.02))) / (0.04 * 4.2))
        step = np.linspace(0, 1, 8)
        turn = slope + math.exp(-t * 7) - w * 0.42 + random.normal(0, 0.13) - 0.35 * step * (1 if w > -0.3 else -0.4)
        long = random.uniform(0.30, 0.56) * (1 - 0.35 * t) / 8
        a, b = u + np.cumsum(np.cos(turn)) * long, v + np.cumsum(np.sin(turn)) * long
        hair(np.stack([a + EYE[0], face_depth(a, b) - 0.004 - 0.055 * np.sin(step * 2.6) * random.uniform(0.5, 1.3), b + EYE[1]], 1), random.uniform(0.009, 0.0135))
    shape("hair", np.concatenate(points), faces, Material("hair", light("#1c100a"), 0.38).made)


# ---------------------------------------------------------------------------
# The hand
# ---------------------------------------------------------------------------

def turned(axis, degrees):
    return np.array(Matrix.Rotation(math.radians(degrees), 3, Vector(axis)))


def grown(points, faces, times):
    """The same shape with every square cut in four, a few times over, and rounded. Returns points, which way each faces, and faces."""
    rough = shape("rough hand", points, faces, None)
    finer = rough.modifiers.new("finer", "SUBSURF")
    finer.levels = finer.render_levels = times
    mesh = rough.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh()
    points, out, corners = np.empty(len(mesh.vertices) * 3), np.empty(len(mesh.vertices) * 3), np.empty(len(mesh.loops), int)
    mesh.vertices.foreach_get("co", points)
    mesh.vertex_normals.foreach_get("vector", out)
    mesh.loops.foreach_get("vertex_index", corners)
    bpy.data.objects.remove(rough)
    return points.reshape(-1, 3), out.reshape(-1, 3), corners.reshape(-1, 4)


def bent(bones):
    """Where every bone goes when the hand is bent as in BEND: for each a turn, and the move after it."""
    placed = {"arm": (np.eye(3), np.zeros(3))}
    for name, bone in bones.items():
        if name == "arm":
            continue
        turn, move = placed.get(bone.get("parent"), placed["arm"])
        finger, _, part = name.partition(" ")
        if finger in BEND:
            aside, *bends = BEND[finger]
            here = turned(bone["axis"], bends[int(part) - 1])
            if part == "1":
                here = turned((0, 1, 0), aside) @ here
            move = turn @ bone["head"] + move - turn @ here @ bone["head"]
            turn = turn @ here
        placed[name] = turn, move
    return placed


def draw_hand(fine=4):
    """MakeHuman's hand is smooth, so the thin parts between the joints, the folds, the tendons and the nails are added here."""
    kept = json.loads(HAND.read_text(encoding="utf-8"))
    bones = {bone["name"]: {key: np.array(value) if isinstance(value, list) else value for key, value in bone.items()} for bone in kept["bones"]}
    flat, placed = np.array(kept["points"]), bent(bones)
    posed = np.zeros_like(flat)
    for name, bone in bones.items():
        turn, move = placed[name]
        posed[bone["points"]] += bone["weights"][:, None] * (flat[bone["points"]] @ turn.T + move)
    flat, out, _ = grown(flat, kept["faces"], fine)
    posed, posed_out, faces = grown(posed, kept["faces"], fine)

    paint, add, nails = np.random.default_rng(9), np.zeros(len(flat)), []
    lines = {finger: np.array([bones[f"{finger} {i}"]["head"] for i in (1, 2, 3)] + [bones[f"{finger} 3"]["tail"]]) for finger in BEND}
    nearest, owner = np.full(len(flat), np.inf), np.full(len(flat), -1)
    along = np.zeros(len(flat))
    for number, line in enumerate(lines.values()):          # which finger a point is on, and how far along its bones
        start = 0
        for a, b in zip(line, line[1:]):
            long = np.linalg.norm(b - a)
            t = np.clip((flat - a) @ (b - a) / long ** 2, 0, 1)
            far = np.linalg.norm(flat - a - t[:, None] * (b - a), axis=1)
            closer = far < nearest
            nearest[closer], owner[closer], along[closer] = far[closer], number, (start + t * long)[closer]
            start += long
    solid = BVHTree.FromPolygons(flat.tolist(), faces.tolist())
    for number, (finger, line) in enumerate(lines.items()):
        on, axis = owner == number, bones[f"{finger} 3"]["axis"]
        first, second = np.linalg.norm(line[1] - line[0]), np.linalg.norm(line[1] - line[0]) + np.linalg.norm(line[2] - line[1])
        way = (line[3] - line[2]) / np.linalg.norm(line[3] - line[2])
        side = axis - way * (axis @ way)
        side /= np.linalg.norm(side)
        back = np.cross(way, side)                          # the back of the finger
        s, p = along[on], flat[on]
        c = np.clip((p - line[1]) @ side / 0.8, -1.2, 1.2)  # how far round it from the middle of its back
        top = smooth(0.0, 0.7, out[on] @ back)
        shaft = smooth(1.2, 2.8, s)
        change = -THIN * shaft * (1 - 0.75 * bell(s - first, 0.62) - 0.60 * bell(s - second, 0.50))
        change += top * (0.075 * bell(s - first, 0.50) + 0.03 * bell(s - second, 0.34)) + 0.17 * top * bell(np.linalg.norm((p - line[0])[:, (0, 2)], axis=1), 0.62)
        change -= 0.09 * smooth(second + 0.5, second + 2.4, s)      # slimmer at the tip
        for joint, big in ((first, 1.0), (second, 0.62)):   # the folds of skin over the two joints, none quite straight
            for off, deep, thin in ((-0.46, 0.022, 0.045), (-0.27, 0.045, 0.05), (-0.09, 0.062, 0.055), (0.10, 0.062, 0.055), (0.29, 0.042, 0.05), (0.47, 0.020, 0.045)):
                wobble = sum(np.sin(c * f * 2 + paint.uniform(0, 6)) * 0.5 for f in (1, 2, 3)) * 0.05
                change -= big * deep * bell(s - joint - big * off * (1 - 0.35 * c ** 2) - wobble, thin) * top * (1 - 0.6 * np.minimum(1, np.abs(c)) ** 3)
        if finger != "thumb":                               # the tendon from the knuckle to the wrist
            knuckle, path = line[0], line[0] * (0.30, 0.6, 0.12)
            t = np.clip((flat - knuckle) @ (path - knuckle) / ((path - knuckle) @ (path - knuckle)), 0, 1)
            beside = np.linalg.norm((flat - knuckle - t[:, None] * (path - knuckle))[:, (0, 2)], axis=1)
            add += 0.13 * bell(beside, 0.24) * smooth(0.2, 0.8, out[:, 1]) * smooth(0.02, 0.16, t) * (1 - smooth(0.6, 0.98, t))

        # The nail. w goes across it from -1 to 1, q from its root (0) to its end (1).
        end = second + (p - line[2]) @ way
        tip = end.max()
        here = (p[np.abs(end - tip + 0.75) < 0.12] - line[2]) @ side
        middle, broad, nail = (here.max() + here.min()) / 2, 0.58 * (here.max() - here.min()) / 2, 0.135 * tip
        root = tip - 0.13 - nail
        w, q = np.abs((p - line[2]) @ side - middle) / broad, (end - root) / nail
        starts, ends = 0.26 * w ** 2.2, 1 - 0.36 * w ** 2.3
        rim = bell(w - 1.13, 0.11) * smooth(0.10, 0.3, q) * smooth(1.0, 0.75, q) + bell(q - starts + 0.06, 0.05) * (w < 1.1)
        bed = smooth(1.05, 0.95, w) * smooth(starts - 0.02, starts + 0.04, q) * smooth(ends + 0.05, ends - 0.01, q)
        change += top * (0.045 * rim - 0.05 * bed)
        add[on] += change
        rows, columns = 44, 48
        w, t = np.meshgrid(np.linspace(-0.985, 0.985, columns), np.linspace(0, 1, rows))
        starts, ends = 0.26 * np.abs(w) ** 2.2, 1 - 0.36 * np.abs(w) ** 2.3
        q = starts + (ends - starts) * t
        lift = np.zeros_like(q)
        base = line[2] + way * (root + q * nail - second)[..., None] + side * (middle + w * broad)[..., None]
        for i in range(rows):
            for j in range(columns):
                hit = solid.ray_cast(Vector(base[i, j] + back * 3), Vector(-back))[0]
                lift[i, j] = np.nan if hit is None else (np.array(hit) - base[i, j]) @ back
        parts = np.stack([q ** a * w ** b for a in range(4) for b in (0, 2, 4)], -1)        # a smooth sheet through what the rays hit
        good = np.isfinite(lift)
        lift = parts @ np.linalg.lstsq(parts[good], lift[good], rcond=None)[0]
        lift += 0.035 * (1 - np.abs(w) ** 6) * np.minimum(1, t / 0.06) - 0.028 - THIN * 0.75
        turn, move = placed[f"{finger} 3"]
        nails.append(((base + back * lift[..., None]).reshape(-1, 3) @ turn.T + move, grid(rows, columns), np.stack([(w + 1) / 2, q], -1).reshape(-1, 2)))

    # From the hand's own place to the scene.
    fingers = np.array(HAND_WAY) / np.linalg.norm(HAND_WAY)
    thumb = np.array(HAND_UP) - fingers * (fingers @ HAND_UP)
    thumb /= np.linalg.norm(thumb)
    frame = np.stack([thumb, np.cross(fingers, thumb), fingers], 1)
    there = lambda points: points @ frame.T * HAND_SIZE + HAND_AT
    shape("finger", there(posed + posed_out * add[:, None]), faces.tolist(), skin("hand", light("#9a694c"), 0.54, 1.15))
    horn = Material("nail", light("#cf9a78"), 0.34, Subsurface_Weight=0.35, Subsurface_Scale=0.08, Coat_Weight=0.25, Coat_Roughness=0.2)
    where, split = horn.nodes.new("ShaderNodeUVMap"), horn.nodes.new("ShaderNodeSeparateXYZ")
    where.uv_map = "uv"
    horn.links.new(where.outputs[0], split.inputs[0])
    horn.ramp(split.outputs[1], [(at, light(c)) for at, c in ((0, "#c49474"), (0.18, "#be8a69"), (0.28, "#a86f50"), (0.90, "#a66b4d"), (0.95, "#c4a07e"), (1, "#d2b698"))])
    for points, squares, uv in nails:
        sheet = shape("nail", there(points), squares, horn.made, uv).modifiers.new("thick", "SOLIDIFY")
        sheet.thickness, sheet.offset = 0.025, 0


# ---------------------------------------------------------------------------
# The lights
# ---------------------------------------------------------------------------

def group(name, objects):
    """Things one light is for."""
    made = bpy.data.collections.new(name)
    for one in objects:
        made.objects.link(one)
    return made


def lamp(place, at, size, power, color, who, stopped_by=None, beam=None):
    """A soft square light at a place, aimed at a point, that only shines on who. beam makes it a round spot, that many degrees wide."""
    made = bpy.data.lights.new("lamp", "SPOT" if beam else "AREA")
    made.energy, made.color = power, color
    if beam:
        made.spot_size, made.spot_blend, made.shadow_soft_size = math.radians(beam), 1.0, size
    else:
        made.size = size
    there = bpy.data.objects.new("lamp", made)
    there.location = place
    there.rotation_euler = (Vector(at) - Vector(place)).to_track_quat("-Z", "Y").to_euler()
    bpy.context.scene.collection.objects.link(there)
    there.light_linking.receiver_collection = who
    if stopped_by:
        there.light_linking.blocker_collection = stopped_by
    return there


def draw_lights(wet):
    red, blue = light("#ff2a1c"), light("#1f63ff")
    meshes = [o for o in bpy.context.scene.objects if o.type == "MESH"]
    blinds = group("blinds", [o for o in meshes if o.name.startswith(("slat", "cord", "sheet"))])
    hand = group("hand", [o for o in meshes if o.name.startswith(("finger", "nail"))])
    face = group("face", [o for o in meshes if o.name not in blinds.objects and o.name not in hand.objects])
    person = group("person", [o for o in meshes if o.name not in blinds.objects])
    # The police lights, on the blinds and on the person.
    lamp((-12.6, -3.7, 2.4), (-8, 0, -0.3), 1.8, 1840, red, blinds)
    lamp((12.9, -3.7, 2.6), (8.3, 0, -0.1), 1.8, 2200, blue, blinds)
    lamp((-13, -4.6, 1.8), (-1.5, 0, -0.6), 1.4, 620, red, face)
    lamp((-10.5, -5.0, 4.6), (-3.5, 0.8, 0), 0.7, 330, red, hand)
    lamp((-9.5, -7, 1.6), (-6.4, 2, 0.2), 0.8, 130, light("#ff7a4a"), hand, hand)       # past the slats, so the back of the hand and the wrist show
    # These two reach past the slats, which would keep nearly all of it off the face.
    lamp((-10, -6.2, 1.2), (-0.6, 2.5, 0.2), 1.2, 120, red, person, person)
    lamp((11, -5.2, 2.4), (2.2, 2.5, 0), 1.2, 700, blue, person, person)
    # A street light on the eye, a little on the hand and less on the slats.
    lamp((6.2, -16, 2.3), (EYE[0] + 0.35, 3, EYE[1]), 0.20, 15500, light("#ffd2a6"), person, beam=13.5)
    lamp((-3.5, -16, 2.0), (-2.4, 1, 0), 1.0, 560, light("#ffd9b8"), hand)
    lamp((3, -26, 9), (0, 0, 0), 3, 500, (1, 0.80, 0.62), blinds)
    # The lamp in the room, on the slats' edges and from below on the face.
    for place, at, size, power, color, who in (((-1.8, 1.15, 2.4), (-0.68, 0.1, -0.7), 1.2, 9.5, "#f5b266", blinds), ((4.2, 1.15, 1.8), (2.92, 0.1, -0.7), 1.2, 9.5, "#f5b266", blinds),
                                               ((1.2, 0.9, -1.9), (EYE[0], DEPTH + 0.4, 0.3), 1.0, 5, "#ff9a3c", person)):
        lamp(place, at, size, power, light(color), who).visible_glossy = False
    sky = bpy.data.worlds.new("night")
    sky.node_tree.nodes["Background"].inputs[0].default_value = (0.010, 0.012, 0.022, 1)
    bpy.context.scene.world = sky

    # What the eye sees: the light bar on the roof of the car outside, three red lamps and three blue ones. The hand
    # doesn't show in the eye, or it would hide one of them.
    for one in hand.objects:
        one.visible_glossy = False
    seen = group("wet", wet)
    turn = np.linspace(0, math.tau, 48, endpoint=False)
    block = lambda value: np.sign(value) * np.abs(value) ** 0.45
    for way, color, power in ((-1, red, 26), (1, blue, 36)):
        for i in range(3):
            middle = np.array([EYE[0] + GAZE[0] - 0.02 + way * (0.42 + i * 0.52), DEPTH - 1.95 + 0.11 * i, EYE[1] + 1.10 - 0.06 * i])
            toward = np.array([EYE[0], DEPTH, EYE[1]]) - middle
            toward /= np.linalg.norm(toward)
            right = np.cross(toward, (0, 0, 1))
            right /= np.linalg.norm(right)
            points = [middle + right * 0.215 * block(math.cos(t)) + np.cross(right, toward) * 0.46 * block(math.sin(t)) for t in turn]
            one = shape("roof light", points, [tuple(range(48))], shining("roof light", color, power * (1.6 if i == 1 else 1)), flat=True)
            one.visible_camera = one.visible_diffuse = one.visible_shadow = one.visible_transmission = False
            one.light_linking.receiver_collection = seen


# ---------------------------------------------------------------------------
# The photo, and what a photographer does to it afterwards
# ---------------------------------------------------------------------------

def draw_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    draw_blinds()
    draw_skin()
    wet = draw_eye()
    draw_hair()
    middle = Vector((EYE[0], DEPTH, EYE[1]))
    grow = Matrix.Translation(middle) @ Matrix.Scale(FACE_SIZE, 4) @ Matrix.Translation(-middle)
    for one in bpy.context.scene.objects:
        if one.name.startswith(("face", "eyeball", "dome", "tear", "corner", "hair")):
            one.matrix_world = grow @ one.matrix_world
    draw_hand()
    draw_lights(wet)


def photograph(size, wide, height, samples):
    """The scene as raw light, rows from the top. wide: how many units fit across. height: what's in the middle."""
    scene, there = bpy.context.scene, bpy.data.objects.new("camera", bpy.data.cameras.new("camera"))
    scene.collection.objects.link(there)
    scene.camera = there
    there.location, there.rotation_euler = (0, -46, height), (math.pi / 2, 0, 0)
    there.data.sensor_width, there.data.lens, there.data.clip_end = 36, 36 * 46 / wide, 200
    scene.render.engine = "CYCLES"
    scene.render.resolution_x, scene.render.resolution_y, scene.render.resolution_percentage = *size, 100
    cycles = scene.cycles
    cycles.samples, cycles.use_adaptive_sampling, cycles.adaptive_threshold, cycles.use_denoising = samples, True, 0.05, True
    cycles.max_bounces, cycles.diffuse_bounces, cycles.glossy_bounces, cycles.transmission_bounces = 6, 3, 3, 4
    cycles.caustics_reflective = cycles.caustics_refractive = False
    cycles.sample_clamp_indirect = 4
    raw = QUICK / "banner.exr"
    raw.parent.mkdir(parents=True, exist_ok=True)
    scene.render.image_settings.file_format, scene.render.image_settings.color_depth = "OPEN_EXR", "16"
    scene.render.filepath = str(raw)
    bpy.ops.render.render(write_still=True)
    picture = bpy.data.images.load(str(raw))
    picture.colorspace_settings.name = "Non-Color"
    dots = np.empty(size[0] * size[1] * 4, np.float32)
    picture.pixels.foreach_get(dots)
    raw.unlink()
    return dots.reshape(size[1], size[0], 4)[::-1, :, :3]


def develop(raw, grain=0.005, dark_edges=0.35):
    """From raw light to a picture: a glow round what's bright, darker top and bottom, deeper darks, a little grain."""
    high, wide, _ = raw.shape
    unit = wide / 1280
    raw = raw * 2 ** 0.28
    bright = np.clip(raw - 0.55, 0, 3)[::4, ::4]
    glow = blur(bright, 5 * unit / 4) * 0.6 + blur(bright, 22 * unit / 4) * 0.4
    raw = raw + blur(np.repeat(np.repeat(glow, 4, 0), 4, 1)[:high, :wide], 2) * 0.40
    away = np.maximum(0, np.abs((np.arange(high) + 0.5) / high - 0.5) * 2 - 0.45) / 0.55
    raw = raw * (1 - dark_edges * away ** 2)[:, None, None]
    # Bright light keeps its color: it's turned down by its strongest part, not each part alone.
    strong = raw.max(2, keepdims=True)
    kept = raw / np.maximum(strong, 1e-5) * (1 - np.exp(-strong * 1.15)) * 0.8 + (1 - np.exp(-raw * 1.15)) * 0.2
    seen = np.clip(np.where(kept <= 0.0031308, kept * 12.92, 1.055 * np.maximum(kept, 1e-6) ** (1 / 2.4) - 0.055), 0, 1)
    seen = seen * 0.38 + seen * seen * (3 - 2 * seen) * 0.62
    seen = np.clip(seen + (seen.mean(2, keepdims=True) - seen) * 0.10, 0, 1)            # a little less color
    speckle = blur(np.random.default_rng(1).normal(0, 1, (high, wide)), 0.35 * unit)
    return np.clip(seen + (speckle / speckle.std() * grain)[..., None] * (1 - seen * 0.6), 0, 1)


def framed(picture):
    """Round, see-through corners, and a hair of light round the edge so the dark parts don't melt into a dark page."""
    high, wide, _ = picture.shape
    x, y = np.abs(np.arange(wide) + 0.5 - wide / 2) - (wide / 2 - CORNER), np.abs(np.arange(high) + 0.5 - high / 2) - (high / 2 - CORNER)
    x, y = np.meshgrid(x, y)
    outside = np.hypot(np.maximum(x, 0), np.maximum(y, 0)) + np.minimum(np.maximum(x, y), 0) - CORNER       # in dots, less than 0 inside
    hair = np.clip(outside + 3.5, 0, 1)[..., None] * 0.14
    return np.concatenate([picture * (1 - hair) + hair, np.clip(0.5 - outside, 0, 1)[..., None]], 2)


def save(picture, path: Path, kind: str, quality: int):
    path.parent.mkdir(parents=True, exist_ok=True)
    high, wide, parts = picture.shape
    if parts == 3:
        picture = np.concatenate([picture, np.ones((high, wide, 1))], 2)
    made = bpy.data.images.new(path.name, wide, high, alpha=parts == 4)
    made.alpha_mode = "STRAIGHT"
    made.pixels.foreach_set(picture[::-1].astype(np.float32).ravel())
    made.filepath_raw, made.file_format = str(path), kind
    made.save(quality=quality)
    print(f"Made {path.relative_to(ROOT)}: {wide} x {high}, {path.stat().st_size // 1000} KB.")


def main():
    asked = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else sys.argv[1:] if bpy.app.module else []
    if wrong := [a for a in asked if a not in ("--quick", "--share")]:
        sys.exit(f"There's no option called {wrong[0]}. There are two: --quick and --share.")
    quick = "--quick" in asked
    draw_scene()
    if "--share" in asked:
        size = tuple(s // 2 for s in SHARE_SIZE) if quick else SHARE_SIZE
        raw = photograph(size, 20.5, -1.86, 12 if quick else SAMPLES)       # the eye sits high, with room for the name under it
        save(develop(raw, 0, 0), QUICK / SHARE.name if quick else SHARE, "JPEG", 92)
        return
    size = tuple(s // 2 for s in BANNER) if quick else BANNER
    picture = develop(photograph(size, 17.8, -0.07, 12 if quick else SAMPLES))
    folder = QUICK if quick else PICTURES
    start, wide = (dots * size[0] // BANNER[0] for dots in NARROW)
    save(framed(picture), folder / "banner.webp", "WEBP", 88)
    save(framed(picture[:, start:start + wide]), folder / "banner-narrow.webp", "WEBP", 88)


if __name__ == "__main__":
    main()
