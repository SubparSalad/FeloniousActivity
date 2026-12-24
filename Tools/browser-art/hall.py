#!/usr/bin/env python3
"""Renders the two hallway moments of the phone game: the week's rent going under the landlord's door (rent),
and the night you are put out of 4B (evicted).

    ~/bl/bin/python Tools/browser-art/hall.py ~/art/hall draft [rent|evicted]    quick, grainy tries at 300 by 650: about a minute each
    ~/bl/bin/python Tools/browser-art/hall.py ~/art/hall [rent|evicted]          finished renders at 720 by 1560, then the bake: 7 and 12 minutes
    ~/bl/bin/python Tools/browser-art/hall.py ~/art/hall evicted shut            only half of evicted (shut or open), about 6 minutes
    ~/bl/bin/python Tools/browser-art/hall.py ~/art/hall bake                    only the bake again, after changing LOOK

A render leaves one picture of light for each light alone (<out>/<moment>-<light>.npy, drafts in <out>/drafts)
and <moment>.json, which says where things are in the picture. The bake adds the lights up, each in its color,
into Tools/prototype/web/pictures/moment-rent*.webp and moment-evicted*.webp, with the list
moments-hall.js (boxes in percent of the picture). It takes a moment's finished render where there is one and
its draft where there isn't, and also writes <out>/sheet.png: every picture it made, side by side."""

import json
import math
import random
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

import bpy
import numpy as np
from bpy_extras.object_utils import world_to_camera_view
from mathutils import Matrix, Vector, noise

import rig
import tone

WEB = Path(__file__).resolve().parents[1] / "prototype" / "web" / "pictures"
FULL, DRAFT = (720, 1560), (300, 650)
RATIO = FULL[1] / FULL[0]
MOMENTS = ("rent", "evicted")

# Where the camera stands: its height, how far it is from the door's face (which is at y = 0), how much of the wall
# the picture is wide there, and where the foot of the door sits (0 to 1 from the top). It looks level and straight on.
VIEW = {
    "rent": {"eye": 0.40, "back": 1.15, "wide": 1.40, "foot": 0.58},
    "evicted": {"eye": 1.30, "back": 2.60, "wide": 1.90, "foot": 0.52},
}
# The doorway: left and right inner edges. The door's lower edge stands GAP above the floor.
DOORWAY = {"rent": (-0.29, 0.54), "evicted": (-0.15, 0.69)}
GAP, TOP, THICK = 0.014, 2.05, 0.045
AJAR = 35.0

# What each light is worth in the picture: its color and strength. Every light is rendered white.
LOOK = {
    "rent": {"gap": ((1.00, 0.63, 0.30), 1.00), "hall": ((0.66, 0.73, 0.86), 0.85), "exposure": 1.0},
    "evicted": {"tube": ((0.70, 1.00, 0.74), 0.52), "gap": ((1.00, 0.60, 0.26), 1.00), "bulb": ((1.00, 0.62, 0.30), 1.00), "exposure": 1.0},
}
TRACE = 0.05          # how much of the tube is left in the picture with the tube off


# ---- Paints of this hallway, on top of rig's

def height_of(p):
    return p.node("ShaderNodeSeparateXYZ", {"Vector": p.node("ShaderNodeNewGeometry").outputs["Position"]}).outputs


def math_(p, op, a, b=None):
    inputs = {0: a} if b is None else {0: a, 1: b}
    return p.node("ShaderNodeMath", inputs, operation=op).outputs[0]


def span(p, value, a, b):
    """0 at a, 1 at b, smooth between, and held outside."""
    return p.node("ShaderNodeMapRange", {"Value": value, "From Min": a, "From Max": b}, interpolation_type="SMOOTHSTEP", clamp=True).outputs[0]


def old_paint(name: str, color, under=(0.34, 0.29, 0.20), wood=(0.10, 0.055, 0.028), chips: float = 0.5, edges=None, rough: float = 0.42, seed: float = 0.0):
    """Thick old paint on wood: brush marks, chipped to the coat under it and to bare wood, most near the floor and
    along the edges named in `edges` (x positions), grimy low down."""
    p = rig.Paint(name)
    where = height_of(p)
    x, z = where["X"], where["Z"]
    low = math_(p, "SUBTRACT", 1.0, span(p, z, 0.02, 0.55))
    near = 0.0
    for edge in edges or ():
        near = math_(p, "MAXIMUM", near, math_(p, "SUBTRACT", 1.0, span(p, math_(p, "ABSOLUTE", math_(p, "SUBTRACT", x, edge)), 0.0, 0.07)))
    often = math_(p, "ADD", math_(p, "MULTIPLY", low, 0.10), math_(p, "MULTIPLY", near, 0.11))
    flake = p.noise(23, 9, (1, 1, 0.55), rough=0.72)
    at = math_(p, "ADD", flake, math_(p, "MULTIPLY", often, chips * 1.6))
    first = span(p, at, 0.685, 0.70)
    second = span(p, at, 0.755, 0.768)
    mottled = p.ramp(p.noise(3.1, 6, (1, 1, 0.45)), [(0.34, rig.tint(color, 0.66)), (0.50, color), (0.68, rig.tint(color, 1.25))])
    runs = p.ramp(p.noise(9, 4, (1, 1, 0.045)), [(0.52, (1, 1, 1)), (0.75, (0.66,) * 3)])
    paint = p.blend(1.0, mottled, runs, "MULTIPLY")
    paint = p.blend(first, paint, p.ramp(p.noise(40, 5), [(0.4, rig.tint(under, 0.6)), (0.65, under)]))
    paint = p.blend(second, paint, p.ramp(p.noise(70, 6, (1, 1, 0.1)), [(0.35, rig.tint(wood, 0.55)), (0.65, rig.tint(wood, 1.5))]))
    grime = p.ramp(math_(p, "ADD", z, math_(p, "MULTIPLY", p.noise(14, 6), 0.28)), [(0.12, (0.42, 0.40, 0.38)), (0.50, (1, 1, 1))])
    paint = p.blend(1.0, paint, grime, "MULTIPLY")
    p.set(Base_Color=paint, Specular_IOR_Level=0.45, Roughness=p.ramp(p.noise(11 + seed, 6), [(0.35, (rough * 0.75,) * 3), (0.7, (min(1, rough * 1.55),) * 3)]))
    brush = p.noise(130, 3, (1, 1, 0.055))
    relief = p.blend(0.62, brush, p.blend(first, (1, 1, 1), (0, 0, 0)))
    p.bump(relief, 0.45, 0.0016)
    return p.material


def two_tone_wall(name: str, upper, lower, rail: float = 1.02):
    """A hallway wall: tired distemper above, a darker washable paint below, both stained."""
    p = rig.Paint(name)
    where = height_of(p)
    x, z = where["X"], where["Z"]
    blot = p.ramp(p.noise(2.2, 8, rough=0.68), [(0.36, (0.60, 0.55, 0.47)), (0.52, (0.92, 0.90, 0.86)), (0.68, (1, 1, 1))])
    runs = p.ramp(p.noise(11, 5, (1, 1, 0.035)), [(0.53, (1, 1, 1)), (0.76, (0.55, 0.50, 0.42))])
    wet = p.ramp(p.noise(1.3, 6, rough=0.62), [(0.56, (1, 1, 1)), (0.585, (0.66, 0.55, 0.38)), (0.66, (0.86, 0.80, 0.68))])
    above = p.blend(1.0, p.blend(1.0, p.blend(1.0, upper, blot, "MULTIPLY"), runs, "MULTIPLY"), wet, "MULTIPLY")
    scuff = p.ramp(p.noise(16, 8, (0.45, 1, 1.6), rough=0.75), [(0.60, (0, 0, 0)), (0.68, (1, 1, 1))])
    below = p.blend(1.0, p.blend(1.0, lower, blot, "MULTIPLY"), runs, "MULTIPLY")
    below = p.blend(p.blend(0.45, (0, 0, 0), scuff), below, rig.tint(upper, 1.15))
    is_up = span(p, z, rail - 0.002, rail + 0.002)
    color = p.blend(is_up, below, above)
    floorline = p.ramp(math_(p, "ADD", z, math_(p, "MULTIPLY", p.noise(9, 6), 0.3)), [(0.14, (0.4, 0.36, 0.30)), (0.55, (1, 1, 1))])
    p.set(Base_Color=p.blend(1.0, color, floorline, "MULTIPLY"), Specular_IOR_Level=0.3,
          Roughness=p.blend(is_up, (0.45,) * 3, (0.86,) * 3))
    p.bump(p.blend(0.3, p.noise(380, 2), p.noise(7, 6)), 0.4, 0.0035)
    return p.material


def carpet(name: str, y0: float, y1: float):
    """A worn runner: a dark red ground, two faded stripes along each edge, threadbare where people walk."""
    p = rig.Paint(name)
    y = height_of(p)["Y"]
    ground, stripe, bare = (0.060, 0.017, 0.014), (0.150, 0.100, 0.050), (0.105, 0.080, 0.058)
    across = math_(p, "DIVIDE", math_(p, "SUBTRACT", y, y0), y1 - y0)
    mirrored = math_(p, "SUBTRACT", 0.5, math_(p, "ABSOLUTE", math_(p, "SUBTRACT", across, 0.5)))
    def band(a, b):
        return math_(p, "MULTIPLY", span(p, mirrored, a - 0.004, a + 0.004), math_(p, "SUBTRACT", 1.0, span(p, mirrored, b - 0.004, b + 0.004)))
    color = p.blend(math_(p, "MAXIMUM", band(0.055, 0.085), band(0.115, 0.128)), ground, stripe)
    color = p.blend(math_(p, "SUBTRACT", 1.0, span(p, mirrored, 0.018, 0.022)), color, (0.020, 0.014, 0.011))
    tufts = p.noise(520, 2)
    worn = p.ramp(p.noise(4.2, 9, (0.6, 1, 1), rough=0.7), [(0.47, (0, 0, 0)), (0.66, (0.85,) * 3)])
    color = p.blend(worn, color, bare)
    color = p.blend(1.0, color, p.ramp(tufts, [(0.34, (0.45,) * 3), (0.52, (1, 1, 1)), (0.66, (1.75,) * 3)]), "MULTIPLY")
    color = p.blend(1.0, color, p.ramp(p.noise(2.6, 7), [(0.38, (0.55, 0.52, 0.5)), (0.6, (1.1,) * 3)]), "MULTIPLY")
    p.set(Base_Color=color, Roughness=0.96, Specular_IOR_Level=0.12, Sheen_Weight=0.25, Sheen_Roughness=0.5)
    p.bump(p.blend(0.35, tufts, p.noise(150, 3)), 0.9, 0.0035)
    return p.material


def scuffed(name: str, color, rough: float = 0.34):
    """Old metal: scratched along, dented a little, tarnished in patches."""
    p = rig.Paint(name)
    scratches = p.noise(60, 8, (0.12, 1, 3.5), rough=0.75)
    tarnish = p.ramp(p.noise(8, 8, rough=0.7), [(0.40, rig.tint(color, 0.55)), (0.62, color)])
    p.set(Base_Color=p.blend(p.ramp(scratches, [(0.58, (0, 0, 0)), (0.66, (0.7,) * 3)]), tarnish, rig.tint(color, 1.5)), Metallic=1.0,
          Roughness=p.ramp(p.noise(19, 7), [(0.35, (rough * 0.6,) * 3), (0.7, (rough * 1.8,) * 3)]))
    p.bump(p.blend(0.5, scratches, p.noise(14, 3)), 0.25, 0.0015)
    return p.material


def stained(name: str, color, stain, rough: float = 0.9, size: float = 7, fine: float = 300, relief: float = 0.35, stripes: float = 0.0):
    """Cloth or paper that has been handled for years."""
    p = rig.Paint(name)
    base = p.ramp(p.noise(size, 8, world=False, rough=0.68), [(0.40, stain), (0.56, color)])
    base = p.blend(1.0, base, p.ramp(p.noise(size * 5, 6, world=False), [(0.3, (0.72,) * 3), (0.65, (1.12,) * 3)]), "MULTIPLY")
    if stripes:
        x = p.node("ShaderNodeSeparateXYZ", {"Vector": p.node("ShaderNodeTexCoord").outputs["Object"]}).outputs["X"]
        wave = math_(p, "SINE", math_(p, "MULTIPLY", x, stripes))
        base = p.blend(span(p, wave, 0.86, 0.96), base, rig.tint(stain, 0.9))
    p.set(Base_Color=base, Roughness=rough, Specular_IOR_Level=0.25)
    p.bump(p.noise(fine, 3, world=False), relief, 0.0015)
    return p.material


# ---- Shapes

def mesh(name: str, verts, faces, paint, smooth: bool = True, where=(0, 0, 0)):
    data = bpy.data.meshes.new(name)
    data.from_pydata([tuple(v) for v in verts], [], faces)
    data.update()
    thing = bpy.data.objects.new(name, data)
    thing.location = where
    bpy.context.scene.collection.objects.link(thing)
    if smooth:
        rig.soft(thing)
    data.materials.append(paint)
    return thing


def lathe(name: str, profile, paint, where=(0, 0, 0), turns: int = 56):
    """A round thing: its outline [(radius, height), ...] spun about the upright."""
    verts, faces = [], []
    for r, z in profile:
        verts += [(r * math.cos(a * math.tau / turns), r * math.sin(a * math.tau / turns), z) for a in range(turns)]
    for i in range(len(profile) - 1):
        for a in range(turns):
            b = (a + 1) % turns
            faces.append((i * turns + a, i * turns + b, (i + 1) * turns + b, (i + 1) * turns + a))
    return mesh(name, verts, faces, paint, True, where)


def tube(name: str, points, radius: float, paint, closed: bool = False, smooth: bool = False):
    curve = bpy.data.curves.new(name, "CURVE")
    curve.dimensions, curve.bevel_depth, curve.bevel_resolution = "3D", radius, 2
    curve.use_fill_caps = True
    line = curve.splines.new("NURBS" if smooth else "POLY")
    line.points.add(len(points) - 1)
    for p, c in zip(line.points, points):
        p.co = (*c, 1)
    line.use_cyclic_u = closed
    if smooth:
        line.use_endpoint_u, line.order_u = True, 3
    thing = bpy.data.objects.new(name, curve)
    curve.materials.append(paint)
    bpy.context.scene.collection.objects.link(thing)
    return thing


def cylinder(name: str, where, radius: float, deep: float, paint, turn=(math.pi / 2, 0, 0), round_by: float = 0.0015, sides: int = 40):
    bpy.ops.mesh.primitive_cylinder_add(radius=radius, depth=deep, location=where, rotation=turn, vertices=sides)
    thing = bpy.context.object
    thing.name = name
    if round_by:
        bevel = thing.modifiers.new("Edges", "BEVEL")
        bevel.width, bevel.segments, bevel.limit_method = round_by, 3, "ANGLE"
    rig.soft(thing)
    thing.data.materials.append(paint)
    return thing


def ball(name: str, where, radius: float, paint, squash=(1, 1, 1)):
    bpy.ops.mesh.primitive_uv_sphere_add(radius=radius, location=where, segments=40, ring_count=20)
    thing = bpy.context.object
    thing.name, thing.scale = name, squash
    rig.soft(thing)
    thing.data.materials.append(paint)
    return thing


def turned(things, about, angle: float, axis: str = "Z"):
    """Turns things together about a point."""
    bpy.context.view_layer.update()
    move = Matrix.Translation(about) @ Matrix.Rotation(math.radians(angle), 4, axis) @ Matrix.Translation(-Vector(about))
    for thing in things:
        thing.matrix_world = move @ thing.matrix_world


def made_since(before):
    return [o for o in bpy.data.objects if o not in before]


def grit(count: int, x0, x1, y0, y1, z_of, paint, seed: int = 3):
    """Crumbs and dust on the floor: they catch low light and give the floor its size."""
    rnd = random.Random(seed)
    bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=1, radius=1)
    first = bpy.context.object
    first.data.materials.append(paint)
    stone = first.data
    bpy.data.objects.remove(first)
    for i in range(count):
        thing = bpy.data.objects.new(f"Grit{i}", stone)
        x, y = rnd.uniform(x0, x1), rnd.uniform(y0, y1)
        size = rnd.uniform(0.0004, 0.0017) * (1 + 1.6 * (rnd.random() > 0.96))
        thing.location = (x, y, z_of(y) + size * 0.3)
        thing.scale = (size, size * rnd.uniform(0.6, 1.8), size * rnd.uniform(0.3, 0.7))
        thing.rotation_euler = (0, 0, rnd.uniform(0, 3.14))
        bpy.context.scene.collection.objects.link(thing)
    for i in range(count // 6):     # hairs and threads
        x, y = rnd.uniform(x0, x1), rnd.uniform(y0, y1)
        points, a = [], rnd.uniform(0, math.tau)
        for _ in range(7):
            a += rnd.uniform(-0.7, 0.7)
            x, y = x + 0.006 * math.cos(a), y + 0.006 * math.sin(a)
            points.append((x, y, z_of(y) + 0.0006))
        tube("Thread", points, 0.00022, paint, smooth=True)


def crack(start, heading: float, steps: int, paint, seed: int):
    """A crack in the plaster, on the wall's face."""
    rnd = random.Random(seed)
    x, z = start
    a, points = heading, []
    for i in range(steps):
        points.append((x, -0.0002, z))
        a += rnd.uniform(-0.75, 0.75) + (heading - a) * 0.35
        x, z = x + 0.022 * math.cos(a), z + 0.022 * math.sin(a)
    tube("Crack", points, 0.0006, paint)


def emitter(name: str, low, high, strength: float):
    """A white surface that is seen but lights nothing by itself: what is behind a gap, or a bulb's glass."""
    thing = rig.box(name, low, high, rig.glow(name, (1, 1, 1), strength), 0)
    thing.visible_diffuse = thing.visible_shadow = thing.visible_transmission = False
    return thing


# ---- The hallway both pictures stand in

def hallway(moment: str, runner):
    l, r = DOORWAY[moment]
    mid = (l + r) / 2
    wall = two_tone_wall("Wall", (0.34, 0.29, 0.19), (0.062, 0.090, 0.068))
    trim = old_paint("Trim", (0.195, 0.168, 0.112), under=(0.09, 0.10, 0.07), chips=0.55, edges=(l - 0.07, r + 0.07))
    floor = rig.boards("Floor", (0.085, 0.050, 0.028), 0.095, "x")
    worn = floor.node_tree.nodes["Principled BSDF"]
    worn.inputs["Specular IOR Level"].default_value = 0.18
    dark = rig.plastic("Shadow", (0.006, 0.005, 0.004), 0.8)
    inner = rig.plaster("Inner", (0.30, 0.22, 0.13), 0.5)
    # The wall round the doorway, and the floor, which runs on into the flat.
    rig.box("WallL", (-2.6, 0, -0.05), (l - 0.022, 0.10, 2.9), wall, 0)
    rig.box("WallR", (r + 0.022, 0, -0.05), (2.6, 0.10, 2.9), wall, 0)
    rig.box("WallT", (l - 0.022, 0, TOP + 0.022), (r + 0.022, 0.10, 2.9), wall, 0)
    rig.box("Floor", (-2.6, -3.2, -0.06), (2.6, 2.4, 0), floor, 0)
    # The jamb, the casing that laps over the door's edges from the hallway side, and its corner blocks.
    for a, b in (((l - 0.022, 0.0, 0), (l, 0.10, TOP + 0.022)), ((r, 0.0, 0), (r + 0.022, 0.10, TOP + 0.022)), ((l, 0.0, TOP), (r, 0.10, TOP + 0.022))):
        rig.box("Jamb", a, b, trim, 0.001)
    w = 0.072
    for x0, x1, way in ((l - w, l + 0.008, 1), (r - 0.008, r + w, -1)):
        rig.box("Casing", (x0, -0.017, 0.135), (x1, -0.001, TOP - 0.008), trim, 0.003)
        out = x0 if way > 0 else x1
        rig.box("Bead", (min(out, out + way * 0.018), -0.025, 0.135), (max(out, out + way * 0.018), -0.016, TOP - 0.008), trim, 0.004)
        rig.box("Groove", (min(out + way * 0.040, out + way * 0.052), -0.021, 0.135), (max(out + way * 0.040, out + way * 0.052), -0.016, TOP - 0.008), trim, 0.002)
        rig.box("Block", (x0 - 0.005, -0.028, 0.0), (x1 + 0.001, -0.001, 0.135), trim, 0.004)
    rig.box("Head", (l - w, -0.02, TOP - 0.008), (r + w, -0.001, TOP + w), trim, 0.005)
    # Skirting and the rail where the two paints meet.
    for x0, x1 in ((-2.6, l - w - 0.0045), (r + w + 0.0045, 2.6)):
        rig.box("Skirt", (x0, -0.015, 0), (x1, 0, 0.105), trim, 0.003)
        rig.box("SkirtTop", (x0, -0.022, 0.098), (x1, -0.012, 0.118), trim, 0.006)
        rig.box("Rail", (x0, -0.018, 1.00), (x1, 0, 1.035), trim, 0.007)
    crack((l - 0.34, 1.18), 1.9, 16, dark, 5)
    crack((l - 0.20, 0.88), -2.2, 9, dark, 8)
    crack((r + 0.14, 0.62), 1.2, 14, dark, 2)
    # The flat behind the door: closed all round, so nothing of its light gets out but through the doorway.
    rig.box("InBack", (-1.3, 2.30, -0.05), (1.9, 2.40, 2.8), inner, 0)
    rig.box("InLeft", (-1.3, 0.10, -0.05), (-1.2, 2.30, 2.8), inner, 0)
    rig.box("InRight", (1.8, 0.10, -0.05), (1.9, 2.30, 2.8), inner, 0)
    rig.box("InTop", (-1.3, 0.10, 2.7), (1.9, 2.40, 2.8), inner, 0)
    y0, y1 = runner
    rug = carpet("Runner", y0, y1)
    rig.box("Runner", (-2.4, y0, 0.0), (2.4, y1, 0.007), rug, 0.004)
    fuzz = rig.plastic("Fuzz", (0.09, 0.045, 0.03), 0.95)
    rnd = random.Random(11)
    for y, way in ((y0, -1), (y1, 1)):
        for i in range(360):
            x = -0.9 + i * 0.005 + rnd.uniform(-0.002, 0.002)
            tube("Fray", [(x, y - way * 0.004, 0.004), (x + rnd.uniform(-0.004, 0.004), y + way * rnd.uniform(0.001, 0.009), 0.001)], 0.00045, fuzz)
    return l, r, mid, dark, trim


def door(moment: str, l: float, r: float):
    """The flat's door, its face at y = 0: stiles and rails round two sunk panels, each with a raised field."""
    before = set(bpy.data.objects)
    color = (0.060, 0.078, 0.076) if moment == "rent" else (0.082, 0.112, 0.112)
    paint = old_paint("Door", color, chips=0.62, edges=(l, r), rough=0.40)
    a, b = l + 0.003, r - 0.003
    stile = 0.112
    rig.box("Core", (a, 0.013, GAP), (b, THICK, TOP - 0.004), paint, 0.002)
    rails = ((GAP, 0.285), (0.90, 1.065), (1.915, TOP - 0.004))
    for z0, z1 in rails:
        rig.box("RailD", (a + stile, 0.0, z0), (b - stile, 0.0135, z1), paint, 0.003)
    for x0, x1 in ((a, a + stile), (b - stile, b)):
        rig.box("Stile", (x0, -0.0004, GAP), (x1, 0.0135, TOP - 0.004), paint, 0.0035)
    for z0, z1 in ((0.285, 0.90), (1.065, 1.915)):
        p, q = a + stile, b - stile
        for low, high in (((p, z0), (q, z0 + 0.024)), ((p, z1 - 0.024), (q, z1)), ((p, z0 + 0.024), (p + 0.024, z1 - 0.024)), ((q - 0.024, z0 + 0.024), (q, z1 - 0.024))):
            rig.box("Mould", (low[0], -0.005, low[1]), (high[0], 0.0132, high[1]), paint, 0.008)
        rig.box("Field", (p + 0.052, 0.003, z0 + 0.052), (q - 0.052, 0.0135, z1 - 0.052), paint, 0.007)
    brass = scuffed("Brass", (0.42, 0.29, 0.11), 0.30)
    steel = scuffed("Steel", (0.36, 0.35, 0.32), 0.33)
    dark = rig.plastic("Keyway", (0.004, 0.004, 0.004), 0.6)
    screw = scuffed("Screw", (0.16, 0.13, 0.08), 0.45)

    def screws(points, y):
        for x, z in points:
            ball("Screw", (x, y, z), 0.0045, screw, (1, 0.35, 1))
            tube("Slot", [(x - 0.003, y - 0.0019, z - 0.0012), (x + 0.003, y - 0.0019, z + 0.0012)], 0.0005, dark)

    # The latch side is on the right: an old knob on its rose, and a deadbolt above it.
    k = b - 0.066
    cylinder("Rose", (k, -0.004, 0.975), 0.031, 0.008, brass)
    cylinder("Neck", (k, -0.022, 0.975), 0.010, 0.030, brass)
    ball("Knob", (k, -0.050, 0.975), 0.029, brass, (1, 0.78, 1))
    cylinder("Plate", (k, -0.004, 1.135), 0.028, 0.008, steel)
    cylinder("Bolt", (k, -0.012, 1.135), 0.018, 0.012, steel, round_by=0.003)
    rig.box("Key", (k - 0.0017, -0.0192, 1.127), (k + 0.0017, -0.0175, 1.143), dark, 0)
    screws([(k, 1.158), (k, 1.112)], -0.0085)
    if moment == "rent":
        # The kick plate: proud of the stiles, screwed on, one screw gone.
        plate = scuffed("Kick", (0.34, 0.25, 0.12), 0.38)
        rig.box("KickPlate", (a + 0.030, -0.0075, 0.034), (b - 0.030, -0.0056, 0.215), plate, 0.0008)
        screws([(x, z) for x in (a + 0.052, (a + b) / 2, b - 0.052) for z in (0.052, 0.197) if not (x > 0.3 and z > 0.1)], -0.0082)
    else:
        mid = (a + b) / 2
        cylinder("PeepRim", (mid, -0.001, 1.475), 0.017, 0.010, brass, round_by=0.003)
        ball("PeepGlass", (mid, -0.005, 1.475), 0.0085, rig.plastic("PeepGlass", (0.004, 0.006, 0.008), 0.06), (1, 0.5, 1))
        number = bpy.data.curves.new("Number", "FONT")
        number.body, number.size, number.align_x, number.align_y = "4B", 0.105, "CENTER", "CENTER"
        number.extrude, number.bevel_depth, number.offset = 0.003, 0.0012, 0.0009
        number.materials.append(scuffed("Digits", (0.66, 0.50, 0.22), 0.30))
        thing = bpy.data.objects.new("Number", number)
        thing.location, thing.rotation_euler = (mid, -0.0028, 1.578), (math.pi / 2, 0, 0)
        bpy.context.scene.collection.objects.link(thing)
        notice(mid + 0.008, 1.265)
    hinge = scuffed("Hinge", (0.20, 0.18, 0.14), 0.45)
    for z in (0.22, 1.02, 1.82):
        cylinder("Hinge", (a + 0.001, -0.0035, z), 0.0055, 0.09, hinge, turn=(0, 0, 0))
    return made_since(before)


def notice(x: float, z: float):
    """The paper taped to the door: a red bar and gray lines, no words."""
    before = set(bpy.data.objects)
    paper = stained("Notice", (0.60, 0.57, 0.48), (0.40, 0.36, 0.28), 0.82, 9, 500, 0.2)
    red = stained("Bar", (0.30, 0.018, 0.012), (0.17, 0.015, 0.01), 0.7, 30, 500, 0.1)
    ink = rig.plastic("Ink", (0.055, 0.055, 0.058), 0.7)
    tape = rig.Paint("Tape")
    tape.set(Base_Color=(0.42, 0.30, 0.12), Roughness=0.16, Alpha=0.55)
    w, h = 0.105, 0.145
    cols, rows = 16, 22
    verts, faces = [], []
    for j in range(rows + 1):
        for i in range(cols + 1):
            u, v = i / cols * 2 - 1, j / rows * 2 - 1
            curl = 0.016 * max(0, u - 0.35) ** 2 * max(0, -v - 0.45) ** 2 * 6      # the lower right corner has let go
            ripple = 0.0005 * noise.noise(Vector((u * 3, v * 3, 0.4)))
            verts.append((x + u * w, -0.0038 - curl + ripple, z + v * h))
    for j in range(rows):
        for i in range(cols):
            a = j * (cols + 1) + i
            faces.append((a, a + 1, a + cols + 2, a + cols + 1))
    mesh("Paper", verts, faces, paper)

    def line(x0, x1, z0, tall, paint):
        rig.box("Line", (x0, -0.0050, z0), (x1, -0.0046, z0 + tall), paint, 0)

    line(x - w + 0.018, x + w - 0.018, z + h - 0.052, 0.030, red)
    rnd = random.Random(21)
    top = z + h - 0.078
    for k in range(11):
        if k in (3, 8):
            continue
        at = top - k * 0.0165
        left = x - w + 0.020
        right = left + (0.17 if k not in (2, 7, 10) else rnd.uniform(0.06, 0.12))
        while left < right - 0.012:
            word = min(rnd.uniform(0.010, 0.032), right - left)
            line(left, left + word, at, 0.0045, ink)
            left += word + 0.0045
    for cx, cz, turn in ((x - w + 0.004, z + h - 0.004, 45), (x + w - 0.004, z + h - 0.004, -45), (x - w + 0.004, z - h + 0.004, -45)):
        piece = rig.box("TapeBit", (cx - 0.030, -0.0058, cz - 0.010), (cx + 0.030, -0.0054, cz + 0.010), tape.material, 0)
        turned([piece], (cx, -0.0056, cz), turn, "Y")
    turned(made_since(before), (x, 0, z), -2.2, "Y")


def behind_the_door(moment: str, l: float, r: float, strength: float):
    """What makes the line of light under the door: a lit strip just behind the gap."""
    return emitter("Slit", (l, THICK + 0.004, -0.002), (r, THICK + 0.006, GAP + 0.012), strength)


# ---- rent

def water_bowl(x: float, y: float):
    """A small dog's water: a dented steel bowl, a third of water in it."""
    steel = scuffed("BowlSteel", (0.55, 0.54, 0.50), 0.24)
    outer = [(0.0, 0.001), (0.062, 0.0), (0.068, 0.003), (0.064, 0.012), (0.071, 0.042), (0.078, 0.047), (0.077, 0.0505),
             (0.070, 0.050), (0.064, 0.042), (0.055, 0.016), (0.048, 0.010), (0.0, 0.009)]
    lathe("Bowl", outer, steel, (x, y, 0))
    water = rig.Paint("Water")
    water.set(Base_Color=(0.55, 0.62, 0.58), Roughness=0.02, IOR=1.33, Transmission_Weight=1.0)
    water.bump(water.noise(26, 2), 0.12, 0.002)
    lathe("Water", [(0.0, 0.030), (0.030, 0.030), (0.0610, 0.030)], water.material, (x, y, 0))
    drop = rig.glass("Drop")
    rnd = random.Random(4)
    for _ in range(14):
        a, d = rnd.uniform(-2.2, 1.2), rnd.uniform(0.085, 0.14)
        ball("Drop", (x + d * math.cos(a), min(-0.02, y + d * math.sin(a)), 0.0004), rnd.uniform(0.002, 0.006), drop, (1, 1.2, 0.22))


class Envelope:
    """A fat, worn, sealed envelope lying flat, its long side running away from us: u is across it, v along it
    toward the door. The top's height comes from one sum, so the band and the marker lie right on it."""
    W, L = 0.122, 0.228

    def height(self, u: float, v: float) -> float:
        def step(a, b, x):
            t = min(1, max(0, (x - a) / (b - a)))
            return t * t * (3 - 2 * t)
        iu, iv = self.W / 2 - abs(u), self.L / 2 - abs(v)
        stack = step(0.001, 0.040, iu + 0.0025 * noise.noise(Vector((v * 40, 1.3, 0)))) * step(0.008, 0.045, iv)
        h = 0.0045 + 0.0260 * stack ** 0.8
        h += stack * 0.0022 * noise.noise(Vector((u * 34, v * 22, 3.1))) + 0.0006 * noise.noise(Vector((u * 120, v * 90, 7.7)))
        h -= 0.0022 * math.exp(-((v - 0.040) / 0.008) ** 2) * stack                     # where the band bites
        h += 0.010 * step(0.6, 1.0, abs(u) / (self.W / 2)) * step(0.72, 1.0, -v / (self.L / 2)) * (u > 0)    # a bent corner
        return h

    def build(self, where, turn: float):
        before = set(bpy.data.objects)
        paper = stained("Envelope", (0.50, 0.37, 0.19), (0.24, 0.16, 0.075), 0.80, 16, 700, 0.45)
        nu, nv = 70, 120
        verts, faces = [], []
        for j in range(nv + 1):
            for i in range(nu + 1):
                u, v = (i / nu - 0.5) * self.W, (j / nv - 0.5) * self.L
                wob = 0.0012 * noise.noise(Vector((u * 50, v * 50, 9.0)))
                verts.append((u + wob * (i in (0, nu)), v + wob * (j in (0, nv)), self.height(u, v)))
        for j in range(nv):
            for i in range(nu):
                a = j * (nu + 1) + i
                faces.append((a, a + 1, a + nu + 2, a + nu + 1))
        rim = [i for i in range(nu + 1)] + [j * (nu + 1) + nu for j in range(1, nv + 1)] + \
              [nv * (nu + 1) + i for i in range(nu - 1, -1, -1)] + [j * (nu + 1) for j in range(nv - 1, 0, -1)]
        base = len(verts)
        verts += [(verts[i][0], verts[i][1], 0.0006) for i in rim]
        for k in range(len(rim)):
            n = (k + 1) % len(rim)
            faces.append((rim[k], base + k, base + n, rim[n]))
        faces.append(tuple(base + k for k in range(len(rim))))
        mesh("Body", verts, faces, paper)
        # The sealed flap: its edge runs down to a point from the far corners.
        seam = stained("Seam", (0.20, 0.13, 0.055), (0.11, 0.07, 0.03), 0.85, 30, 700, 0.3)
        pts = []
        for k in range(61):
            t = k / 60 * 2 - 1
            u = t * (self.W / 2 - 0.002)
            v = self.L / 2 - 0.004 - (1 - abs(t)) ** 0.8 * 0.092
            pts.append((u, v, self.height(u, v) + 0.00015))
        tube("Flap", pts, 0.00065, seam)
        # The rubber band, over the top and under.
        band = rig.plastic("Band", (0.30, 0.050, 0.030), 0.34)
        v0 = 0.040
        ring = [(u, v0 + 0.004 * u / self.W, self.height(u, v0) + 0.0016) for u in [(i / 40 - 0.5) * (self.W + 0.001) for i in range(41)]]
        ring += [(self.W / 2 + 0.002, v0, 0.0022), (self.W / 2 - 0.004, v0, 0.0018), (-self.W / 2 + 0.004, v0, 0.0018), (-self.W / 2 - 0.002, v0, 0.0022)]
        tube("BandLoop", ring, 0.0024, band, closed=True)
        # "4B", written with a marker: the one writing these pictures hold.
        marker = rig.Paint("Marker")
        marker.set(Base_Color=marker.ramp(marker.noise(160, 4), [(0.4, (0.004, 0.003, 0.006)), (0.66, (0.022, 0.012, 0.012))]), Roughness=1.0, Specular_IOR_Level=0.0)
        ink = marker.material
        four = [[(0.016, 0.042), (-0.003, -0.008), (0.040, -0.006)], [(0.027, 0.018), (0.024, -0.042)]]
        bee = [[(0.001, 0.040), (-0.001, -0.042)],
               [(-0.003, 0.038), (0.018, 0.041), (0.028, 0.030), (0.027, 0.016), (0.016, 0.006), (0.001, 0.003)],
               [(0.001, 0.003), (0.022, 0.001), (0.034, -0.012), (0.033, -0.028), (0.020, -0.040), (-0.002, -0.041)]]
        for dx, strokes in ((-0.047, four), (0.010, bee)):
            for stroke in strokes:
                self.ribbon([(dx + a, -0.046 + b * 0.94) for a, b in stroke], 0.0072, ink)
        things = made_since(before)
        bpy.context.view_layer.update()
        move = Matrix.Translation(where) @ Matrix.Rotation(math.radians(turn), 4, "Z")
        for thing in things:
            thing.matrix_world = move @ thing.matrix_world
        return things

    def ribbon(self, stroke, wide: float, paint):
        """One stroke of the marker: a flat strip that follows the paper."""
        path = []
        for (a, b), (c, d) in zip(stroke, stroke[1:]):
            n = max(2, int(math.hypot(c - a, d - b) / 0.0025))
            path += [(a + (c - a) * i / n, b + (d - b) * i / n) for i in range(n)]
        path.append(stroke[-1])
        verts, faces = [], []
        for i, (x, y) in enumerate(path):
            px, py = path[max(0, i - 2)]
            qx, qy = path[min(len(path) - 1, i + 2)]
            length = math.hypot(qx - px, qy - py) or 1
            nx, ny = -(qy - py) / length, (qx - px) / length
            half = wide / 2 * (1 + 0.12 * noise.noise(Vector((x * 300, y * 300, 0))))
            for side in (-half, -half / 3, half / 3, half):
                u, v = x + nx * side, y + ny * side
                verts.append((u, v, self.height(u, v) + 0.0007))
        for i in range(len(path) - 1):
            for k in range(3):
                a = i * 4 + k
                faces.append((a, a + 4, a + 5, a + 1))
        mesh("Stroke", verts, faces, paint)
        for x, y in (path[0], path[-1]):
            ball("Dot", (x, y, self.height(x, y) + 0.0004), wide / 2, paint, (1, 1, 0.12))


ENVELOPE_AT = (0.004, -0.455, 0.007)


def build_rent():
    l, r, mid, dark, trim = hallway("rent", (-0.98, -0.235))
    leaf = door("rent", l, r)
    water_bowl(l - 0.165, -0.105)
    crumbs = rig.plastic("Crumb", (0.16, 0.12, 0.08), 0.9)
    grit(520, -0.65, 0.65, -0.98, -0.02, lambda y: 0.007 if -0.98 < y < -0.235 else 0.0, crumbs)
    envelope = Envelope().build(ENVELOPE_AT, -9.0)

    slit = behind_the_door("rent", l, r, 16.0)
    # What leaves the gap: low, wide, spreading toward us. Uneven, as something inside stands in part of it.
    fan = [rig.area(f"Fan{i}", (x, -0.031, z), (x + lean, -1.0, -0.05), (wide, 0.008), watts * 0.17, (1, 1, 1), spread)
           for i, (x, z, wide, watts, lean, spread) in enumerate((
               (mid - 0.02, 0.020, r - l - 0.06, 0.42, 0.0, 132), (mid - 0.14, 0.012, 0.20, 0.20, -0.20, 80), (mid + 0.16, 0.012, 0.12, 0.09, 0.22, 70)))]
    reach = rig.area("Reach", (mid + 0.01, 0.40, 0.150), (mid, -0.30, 0.0), (0.07, 0.04), 4.6, (1, 1, 1), 150)
    # Table legs or feet a little way in: they lay dark rays in the fan.
    for x, y, thick in ((mid - 0.13, 0.17, 0.020), (mid + 0.11, 0.21, 0.016), (mid + 0.19, 0.12, 0.012)):
        cylinder("Inside", (x, y, 0.2), thick, 0.4, dark, turn=(0, 0, 0)).visible_camera = False
    through = bpy.data.collections.new("Through")
    bpy.context.scene.collection.children.link(through)
    for thing in leaf:
        through.objects.link(thing)
    for member in through.collection_objects:
        member.light_linking.link_state = "EXCLUDE"
    reach.light_linking.blocker_collection = through
    # It lights only what lies on the floor: on the jamb and casing it would look like light getting out round the door.
    lying = bpy.data.collections.new("Lying")
    bpy.context.scene.collection.children.link(lying)
    for thing in bpy.context.scene.collection.objects:
        if thing.name.startswith(("Floor", "Runner", "Grit", "Thread", "Fray")) or thing in envelope:
            lying.objects.link(thing)
    reach.light_linking.receiver_collection = lying
    glow = rig.area("Spill", (mid, -0.05, 0.075), (mid, -0.45, 0.0), (r - l - 0.1, 0.03), 0.02, (1, 1, 1), 150)
    # The envelope stands taller than the gap, so it gets a light of its own from the door's side, which touches nothing else.
    key = rig.area("Key", (-0.34, -0.24, 0.24), ENVELOPE_AT, (0.20, 0.06), 0.42, (1, 1, 1), 160)
    front = rig.area("Under", (0.12, -0.75, 0.55), ENVELOPE_AT, 0.25, 0.09, (1, 1, 1), 120)
    group = bpy.data.collections.new("Linked")
    bpy.context.scene.collection.children.link(group)
    for thing in envelope:
        group.objects.link(thing)
    for light in (key, front):
        light.light_linking.receiver_collection = group
    # The hallway's own light: a tired bulb somewhere down the stairs, cold and very faint.
    sky = [rig.area("Stairs", (-1.7, -1.2, 1.5), (0.0, 0.0, 0.3), 0.5, 4.2, (1, 1, 1), 130),
           rig.area("Far", (1.6, -0.9, 0.9), (0.3, -0.1, 0.1), 0.3, 0.9, (1, 1, 1), 120)]
    for thing in fan + [reach, glow, key, front] + sky:
        thing.visible_camera = False
    passes = {"gap": [slit, reach, glow, key, front] + fan, "hall": sky}
    return passes, envelope, {"door": (l, r)}


# ---- evicted

def mattress(right: float):
    """Stood on its long side against the wall: a stained ticking mattress with piped edges and its buttons."""
    before = set(bpy.data.objects)
    w, t, h = 1.90, 0.17, 0.94
    cloth = stained("Ticking", (0.50, 0.46, 0.36), (0.20, 0.125, 0.052), 0.92, 3.6, 420, 0.5, stripes=95)
    nx, nz = 150, 74
    tufts = [(0.83 - 0.27 * i - 0.09 * (j % 2), 0.20 + 0.27 * j) for i in range(7) for j in range(3)]

    def front(x, z):
        ex, ez = w / 2 - abs(x), min(z, h - z)
        round_ = min(1.0, max(0.0, min(ex, ez)) / 0.085)
        y = -t * (0.42 + 0.58 * math.sin(round_ * math.pi / 2) ** 0.7)
        dimple = sum(math.exp(-((x - a) ** 2 + (z - b) ** 2) / 0.0014) for a, b in tufts)
        return y + 0.030 * dimple + 0.014 * noise.noise(Vector((x * 6, z * 5, 0.2))) + 0.004 * noise.noise(Vector((x * 26, z * 20, 2.0)))

    verts, faces = [], []
    for j in range(nz + 1):
        for i in range(nx + 1):
            x, z = (i / nx - 0.5) * w, j / nz * h
            r_, ex, ez = 0.14, w / 2 - abs(x), min(z, h - z)
            if ex < r_ and ez < r_:       # its corners are round
                dx, dz = r_ - ex, r_ - ez
                k = max(dx, dz) / max(math.hypot(dx, dz), 1e-6)
                x = math.copysign(w / 2 - r_ + dx * k, x)
                z = (r_ - dz * k) if z < h / 2 else (h - r_ + dz * k)
            verts.append((x, front(x, z), z))
    for j in range(nz):
        for i in range(nx):
            a = j * (nx + 1) + i
            faces.append((a, a + 1, a + nx + 2, a + nx + 1))
    rim = [i for i in range(nx + 1)] + [j * (nx + 1) + nx for j in range(1, nz + 1)] + \
          [nz * (nx + 1) + i for i in range(nx - 1, -1, -1)] + [j * (nx + 1) for j in range(nz - 1, 0, -1)]
    base = len(verts)
    verts += [(verts[i][0], 0.0, verts[i][2]) for i in rim]
    for k in range(len(rim)):
        n = (k + 1) % len(rim)
        faces.append((rim[k], base + k, base + n, rim[n]))
    faces.append(tuple(base + k for k in range(len(rim))))
    mesh("Mattress", verts, faces, cloth)
    piping = stained("Piping", (0.16, 0.13, 0.09), (0.07, 0.05, 0.03), 0.9, 20, 500, 0.3)
    for y in (None, -0.004):
        ring = [(verts[i][0], verts[i][1] if y is None else y, verts[i][2]) for i in rim]
        tube("Piping", ring, 0.0065, piping, closed=True)
    button = rig.plastic("Button", (0.05, 0.035, 0.025), 0.7)
    for a, b in tufts:
        ball("Button", (a, front(a, b) - 0.002, b), 0.011, button, (1, 0.5, 1))
    things = made_since(before)
    bpy.context.view_layer.update()
    # It is soft, so it sags: its ends hang lower than its middle, and the right one most.
    def sag(z, x):
        return z * (1 - 0.17 * max(0.0, (x + 0.1) / (w / 2 + 0.1)) ** 2 - 0.05 * max(0.0, -x / (w / 2)) ** 2)
    for thing in things:
        if thing.type == "MESH":
            for v in thing.data.vertices:
                at = v.co + thing.location
                v.co.z = sag(at.z, at.x) - thing.location.z
        else:
            for spline in thing.data.splines:
                for point in spline.points:
                    point.co.z = sag(point.co.z, point.co.x)
    lean = math.degrees(math.atan(0.115 / h))
    move = Matrix.Translation((right - w / 2, -0.145, 0.004)) @ Matrix.Rotation(math.radians(-lean), 4, "X")
    for thing in things:
        thing.matrix_world = move @ thing.matrix_world


def trash_bag(x: float, y: float, size: float = 0.19):
    """A full black bag: slumped on the floor, creased, tied off at the top."""
    bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=7, radius=1)
    bag = bpy.context.object
    bag.name = "Bag"
    for v in bag.data.vertices:
        p = v.co.copy()
        z = p.z
        a = math.atan2(p.y, p.x)
        wide = 1.0 + 0.16 * math.exp(-((z + 0.55) / 0.4) ** 2)
        neck = max(0.0, (z - 0.35) / 0.65)
        wide *= 1 - 0.74 * neck ** 1.3
        folds = math.sin(a * 9 + 3 * noise.noise(p * 2.0)) * 0.15 * min(1, neck * 2.2) * (1 - neck * 0.5)
        lump = 0.17 * noise.noise(p * 1.7 + Vector((4, 2, 1))) + 0.11 * (abs(noise.noise(p * 3.6)) - 0.25) + 0.045 * (abs(noise.noise(p * 9.0)) - 0.25)
        k = (1 + lump + folds) * size
        zz = z * 1.08 + 0.35 * neck ** 2
        if zz < -0.72:
            zz = -0.72 + (zz + 0.72) * 0.06
        v.co = Vector((p.x * wide * k, p.y * wide * k * 0.94, (zz + 0.74) * size * (1 + lump * 0.4)))
    bag.data.update()
    bag.location = (x, y, 0.0)
    for face in bag.data.polygons:
        face.use_smooth = True
    bag.data.set_sharp_from_angle(angle=math.radians(48))
    p = rig.Paint("BagPlastic")
    p.set(Base_Color=(0.008, 0.009, 0.010), Specular_IOR_Level=0.55, Roughness=p.ramp(p.noise(16, 5, world=False), [(0.35, (0.18,) * 3), (0.7, (0.38,) * 3)]))
    p.bump(p.noise(34, 4, world=False), 0.55, 0.012)
    bag.data.materials.append(p.material)
    top = max(v.co.z for v in bag.data.vertices)
    tie = rig.plastic("Tie", (0.011, 0.012, 0.013), 0.24)
    ball("Knot", (x, y, top - 0.006), 0.030, tie, (1.1, 1, 0.75))
    for way, lift, lean in ((-1, 0.085, 0.075), (1, 0.06, 0.09)):
        verts, faces = [], []
        for i in range(9):
            t = i / 8
            wide = 0.012 + 0.032 * math.sin(t * math.pi * 0.85)
            cx, cz = x + way * lean * t, top - 0.012 + lift * math.sin(t * 2.0)
            for k in range(5):
                s = k / 4 - 0.5
                verts.append((cx - way * 0.3 * s * wide, y + s * wide * 2 + 0.006 * noise.noise(Vector((t * 5, s * 6, way))), cz + abs(s) * wide * 0.7))
        for i in range(8):
            for k in range(4):
                a = i * 5 + k
                faces.append((a, a + 5, a + 6, a + 1))
        mesh("Ear", verts, faces, tie)


def moving_box(x: float, y: float):
    """An open cardboard box of what was yours: a plant pot and a folded blanket."""
    before = set(bpy.data.objects)
    card = rig.cardboard("Card", (0.27, 0.16, 0.075))
    w, d, h, t = 0.32, 0.25, 0.215, 0.005
    rig.box("Bottom", (-w / 2, -d / 2, 0), (w / 2, d / 2, t), card, 0.001)
    for a, b in (((-w / 2, -d / 2, t), (w / 2, -d / 2 + t, h)), ((-w / 2, d / 2 - t, t), (w / 2, d / 2, h)),
                 ((-w / 2, -d / 2 + t, t), (-w / 2 + t, d / 2 - t, h)), ((w / 2 - t, -d / 2 + t, t), (w / 2, d / 2 - t, h))):
        rig.box("Side", a, b, card, 0.002)
    # Flaps: the front one hangs out and down, the side ones stick out, the back one stands against the wall side.
    flap = rig.box("FlapFront", (-w / 2 + 0.004, -d / 2 - 0.0035, h - 0.105), (w / 2 - 0.004, -d / 2 - 0.0005, h), card, 0.001)
    turned([flap], (0, -d / 2 - 0.0005, h), -20, "X")
    for way, angle in ((-1, 32), (1, -28)):
        side = rig.box("FlapSide", (way * w / 2 - 0.0015, -d / 2 + 0.006, h), (way * w / 2 + 0.0015, d / 2 - 0.006, h + 0.085), card, 0.001)
        turned([side], (way * w / 2, 0, h), way * abs(angle), "Y")
    back = rig.box("FlapBack", (-w / 2 + 0.004, d / 2 - 0.001, h), (w / 2 - 0.004, d / 2 + 0.002, h + 0.09), card, 0.001)
    turned([back], (0, d / 2, h), 8, "X")
    tape = rig.plastic("BoxTape", (0.20, 0.13, 0.05), 0.18)
    rig.box("BoxTape", (-0.028, -d / 2 - 0.0008, 0.0), (0.028, -d / 2 + 0.0003, h - 0.108), tape, 0)
    # The pot, standing on something, its rim above the box, with its dry stalk.
    clay = stained("Clay", (0.30, 0.095, 0.038), (0.16, 0.085, 0.05), 0.88, 12, 260, 0.6)
    px, py, pz = -0.070, -0.015, 0.185
    lathe("Pot", [(0.0, 0.0), (0.050, 0.0), (0.068, 0.125), (0.077, 0.127), (0.078, 0.150), (0.069, 0.151), (0.064, 0.128), (0.0, 0.126)], clay, (px, py, pz))
    lathe("Earth", [(0.0, 0.140), (0.035, 0.138), (0.0655, 0.134)], rig.soil("Earth", False), (px, py, pz))
    stalk = rig.plastic("Stalk", (0.10, 0.085, 0.035), 0.85)
    tube("Stalk", [(px, py, pz + 0.135), (px + 0.008, py, pz + 0.215), (px - 0.006, py - 0.006, pz + 0.285), (px + 0.022, py - 0.012, pz + 0.325)], 0.0035, stalk, smooth=True)
    for k, (dz, a) in enumerate(((0.205, 2.6), (0.255, 0.2), (0.305, -2.2))):
        tube("Twig", [(px + 0.004, py, pz + dz), (px + 0.035 * math.cos(a), py + 0.03 * math.sin(a), pz + dz + 0.022), (px + 0.062 * math.cos(a), py + 0.05 * math.sin(a), pz + dz + 0.004)], 0.0016, stalk, smooth=True)
    # The blanket: folded twice over, soft and creased, its fold showing over the edge.
    wool = rig.fabric("Wool", (0.11, 0.030, 0.026))
    for k, (z0, shift) in enumerate(((0.135, 0.0), (0.180, 0.012), (0.224, -0.006))):
        layer = rig.box("Fold", (0.000 + shift, -d / 2 + 0.012, z0), (w / 2 - 0.012 + shift * 0.3, d / 2 - 0.012, z0 + 0.044), wool, 0.019)
        bpy.context.view_layer.objects.active = layer
        bpy.ops.object.mode_set(mode="EDIT")
        bpy.ops.mesh.select_all(action="SELECT")
        bpy.ops.mesh.subdivide(number_cuts=14)
        bpy.ops.object.mode_set(mode="OBJECT")
        for v in layer.data.vertices:
            q = v.co + layer.location
            v.co.z += 0.009 * noise.noise(q * 21 + Vector((k, 0, 0))) - 0.022 * max(0, (v.co.x / 0.075) - 0.4) ** 2
            v.co.y += 0.006 * noise.noise(q * 17 + Vector((0, k, 3)))
    rig.box("Under", (-w / 2 + 0.008, -d / 2 + 0.008, t), (w / 2 - 0.008, d / 2 - 0.008, 0.139), rig.fabric("Clothes", (0.035, 0.04, 0.055)), 0.012)
    things = made_since(before)
    bpy.context.view_layer.update()
    move = Matrix.Translation((x, y, 0.001)) @ Matrix.Rotation(math.radians(-7), 4, "Z")
    for thing in things:
        thing.matrix_world = move @ thing.matrix_world


def jar(x: float, y: float, turn: float):
    """The cash jar on its side, empty, its lid come off."""
    before = set(bpy.data.objects)
    glass = rig.glass("JarGlass")
    outer = [(0.0, 0.0), (0.040, 0.0), (0.0475, 0.008), (0.048, 0.118), (0.040, 0.132), (0.040, 0.146), (0.042, 0.149),
             (0.0385, 0.150), (0.0372, 0.132), (0.0445, 0.115), (0.0445, 0.010), (0.038, 0.005), (0.0, 0.005)]
    body = lathe("Jar", outer, glass)
    tin = scuffed("Tin", (0.40, 0.38, 0.33), 0.30)
    for k in range(2):
        z = 0.136 + k * 0.006
        tube("Thread", [(0.0408 * math.cos(a / 32 * math.tau), 0.0408 * math.sin(a / 32 * math.tau), z + a / 32 * 0.003) for a in range(33)], 0.0012, glass)
    things = made_since(before)
    bpy.context.view_layer.update()
    lie = Matrix.Translation((x, y, 0.0482)) @ Matrix.Rotation(math.radians(turn), 4, "Z") @ Matrix.Rotation(math.radians(90), 4, "Y") @ Matrix.Translation((0, 0, -0.075))
    for thing in things:
        thing.matrix_world = lie @ thing.matrix_world
    lid_x, lid_y = x - 0.125, y - 0.035
    lathe("Lid", [(0.0, 0.015), (0.040, 0.015), (0.043, 0.012), (0.043, 0.0), (0.0405, 0.0), (0.040, 0.012), (0.0, 0.012)], tin, (lid_x, lid_y, 0.0))


def inside(l: float, r: float):
    """What the open door shows of the flat: the bulb that lights it, and a chair somebody has hung a coat on."""
    wood = rig.boards("ChairWood", (0.12, 0.07, 0.035), 0.05, "x")
    cx, cy = 0.76, 1.15
    for dx in (-0.19, 0.19):
        rig.box("Leg", (cx + dx - 0.02, cy - 0.18, 0), (cx + dx + 0.02, cy - 0.14, 0.45), wood, 0.004)
        rig.box("Leg", (cx + dx - 0.02, cy + 0.15, 0), (cx + dx + 0.02, cy + 0.19, 0.95), wood, 0.004)
    rig.box("Seat", (cx - 0.22, cy - 0.20, 0.44), (cx + 0.22, cy + 0.20, 0.475), wood, 0.006)
    coat = rig.fabric("Coat", (0.028, 0.030, 0.038))
    verts, faces = [], []
    for j in range(17):
        t = j / 16
        for i in range(17):
            s = i / 16 - 0.5
            wide = 0.36 + 0.14 * t
            verts.append((cx + s * wide, cy + 0.135 - 0.02 * math.cos(s * 9) - 0.035 * noise.noise(Vector((s * 7, t * 3, 1))), 0.99 - t * 0.62 - 0.05 * s * s * 4 * (1 - t)))
    for j in range(16):
        for i in range(16):
            a = j * 17 + i
            faces.append((a, a + 1, a + 18, a + 17))
    mesh("Coat", verts, faces, coat)
    rig.box("Table", (1.30, 1.3, 0.0), (1.75, 2.0, 0.72), wood, 0.01)


def build_evicted(open_door: bool):
    l, r, mid, dark, trim = hallway("evicted", (-1.40, -0.70))
    leaf = door("evicted", l, r)
    if open_door:
        # Hung on the left, it swings into the flat, away from us.
        turned(leaf, (l + 0.003, THICK, 0), AJAR)
    mattress(l - 0.505)
    moving_box(l - 0.292, -0.160)
    trash_bag(l - 0.45, -0.515, 0.170)
    jar(l + 0.035, -0.40, 200)
    crumbs = rig.plastic("Crumb", (0.16, 0.12, 0.08), 0.9)
    grit(500, -0.9, 0.9, -1.5, -0.02, lambda y: 0.007 if -1.40 < y < -0.70 else 0.0, crumbs)
    # The tube overhead, out of the picture: long, thin, a little in front of the wall.
    tube_light = [rig.area("Tube", (-0.08, -0.60, 2.38), (-0.02, -0.02, 0.85), (0.85, 0.06), 15.0, (1, 1, 1), 122),
                  rig.area("TubeBack", (0.1, -1.7, 2.2), (-0.2, -0.3, 0.3), 0.6, 1.6, (1, 1, 1), 100)]
    for thing in tube_light:
        thing.visible_camera = False
    passes = {"tube": tube_light}
    if not open_door:
        slit = behind_the_door("evicted", l, r, 13.0)
        fan = rig.area("Fan", (mid, -0.030, 0.018), (mid, -1.0, -0.05), (r - l - 0.08, 0.008), 0.16, (1, 1, 1), 130)
        fan.visible_camera = False
        passes["gap"] = [slit, fan]
    else:
        inside(l, r)
        where = (1.30, 0.90, 1.50)
        bulb = bpy.data.lights.new("Bulb", "POINT")
        bulb.energy, bulb.shadow_soft_size = 105.0, 0.032
        lamp = bpy.data.objects.new("Bulb", bulb)
        lamp.location = where
        bpy.context.scene.collection.objects.link(lamp)
        lamp.visible_camera = False
        # The bulb itself, hung where the open door lets it be seen.
        at = Vector((0.80, 1.15, 1.52))
        glass = emitter("BulbGlass", at - Vector((0.022, 0.022, 0.032)), at + Vector((0.022, 0.022, 0.026)), 30.0)
        bevel = glass.modifiers.new("Round", "BEVEL")
        bevel.width, bevel.segments = 0.021, 4
        rig.soft(glass)
        socket = rig.plastic("Socket", (0.02, 0.018, 0.015), 0.5)
        cylinder("Socket", at + Vector((0, 0, 0.05)), 0.021, 0.05, socket, turn=(0, 0, 0))
        tube("Flex", [at + Vector((0, 0, 0.07)), at + Vector((0.006, 0, 0.6)), at + Vector((0, 0, 1.2))], 0.004, socket, smooth=True)
        near = bpy.data.lights.new("Near", "POINT")
        near.energy, near.shadow_soft_size = 7.0, 0.03
        glowing = bpy.data.objects.new("Near", near)
        glowing.location = at - Vector((0, 0.06, 0))
        bpy.context.scene.collection.objects.link(glowing)
        glowing.visible_camera = False
        passes["bulb"] = [lamp, glowing, glass]
    return passes, [], {"door": (l, r)}


# ---- The camera and the renders

def camera(moment: str, size):
    view = VIEW[moment]
    scene = bpy.context.scene
    scene.render.resolution_x, scene.render.resolution_y = size
    cam = bpy.data.objects.new("Camera", bpy.data.cameras.new("Camera"))
    scene.collection.objects.link(cam)
    scene.camera = cam
    cam.location = (0, -view["back"], view["eye"])
    cam.rotation_euler = (math.radians(90), 0, 0)
    lens = cam.data
    lens.sensor_fit, lens.sensor_width, lens.clip_start = "HORIZONTAL", 36, 0.05
    lens.lens = 36 * view["back"] / view["wide"]
    horizon = view["foot"] - (view["eye"] - GAP) / (view["wide"] * RATIO)
    lens.shift_y = (horizon - 0.5) * RATIO
    bpy.context.view_layer.update()
    return cam, horizon


def seen(cam, point):
    """Where the camera sees a point, in percent of the picture from its left and its top."""
    x, y, _ = world_to_camera_view(bpy.context.scene, cam, Vector(point))
    return x * 100, (1 - y) * 100


def layout(moment: str, cam, horizon: float, where: dict) -> dict:
    l, r = where["door"]
    round2 = lambda v: round(v, 2)
    if moment == "rent":
        return {"foot": round2(seen(cam, (l, 0, GAP))[1]), "eye": {"x": 50, "y": round2(horizon * 100)}}
    x0, y0 = seen(cam, (l + 0.008, 0, GAP))
    x1, y1 = seen(cam, (r - 0.008, 0, 0))
    return {"gap": {"x": round2(x0), "y": round2(y0), "w": round2(x1 - x0), "h": round2(y1 - y0)}}


def only(passes: dict, name: str) -> None:
    for which, things in passes.items():
        for thing in things:
            thing.hide_render = which != name


def border(box=None) -> None:
    """Renders only a box of the picture (percent, from the top left), or all of it."""
    render = bpy.context.scene.render
    render.use_border, render.use_crop_to_border = box is not None, False
    if box:
        x0, y0, x1, y1 = (v / 100 for v in box)
        render.border_min_x, render.border_max_x = max(0, x0), min(1, x1)
        render.border_min_y, render.border_max_y = max(0, 1 - y1), min(1, 1 - y0)


def scene_for(moment: str, draft: bool):
    rig.start(48 if draft else 96)
    cycles = bpy.context.scene.cycles
    cycles.adaptive_threshold = 0.03 if draft else 0.028
    cycles.max_bounces = 7
    cycles.transparent_max_bounces = 12
    return DRAFT if draft else FULL


def render(out: Path, moment: str, draft: bool, halves=("shut", "open")) -> None:
    folder = out / "drafts" if draft else out
    folder.mkdir(parents=True, exist_ok=True)
    began = time.time()

    def shoot(passes, name, tag=""):
        only(passes, name)
        light = rig.shoot(folder / f"{moment}{tag}-{name}")
        print(f"{moment}{tag}-{name}: {time.time() - began:.0f} s")
        return light

    if moment == "rent":
        size = scene_for(moment, draft)
        passes, envelope, where = build_rent()
        cam, horizon = camera(moment, size)
        for thing in envelope:
            thing.hide_render = True
        for name in passes:
            shoot(passes, name)
        # The envelope again with everything, in the box of the picture it and its shadow can touch.
        points = [seen(cam, (x, y, z)) for x in (-0.17, 0.17) for y, z in ((-0.30, 0.04), (-0.80, 0.0))]
        box = (min(p[0] for p in points), min(p[1] for p in points) - 1, max(p[0] for p in points), max(p[1] for p in points))
        for thing in envelope:
            thing.hide_render = False
        border(box)
        for name in passes:
            shoot(passes, name, "-envelope")
        # And its own outline, with nothing else seen.
        only(passes, "none")
        for thing in bpy.context.scene.objects:
            if thing.type in ("MESH", "CURVE", "FONT") and thing not in envelope:
                thing.visible_camera = False
        bpy.context.scene.cycles.samples = 16
        bpy.context.scene.cycles.use_denoising = False
        rig.shoot(folder / f"{moment}-cover", clear=True)
        border()
        notes = layout(moment, cam, horizon, where)
        notes["envelope"] = box
    else:
        notes = None
        for half in halves:
            tag, open_door = ("-open", True) if half == "open" else ("", False)
            size = scene_for(moment, draft)
            passes, _, where = build_evicted(open_door)
            cam, horizon = camera(moment, size)
            for name in passes:
                shoot(passes, name, tag)
            if not open_door:
                notes = layout(moment, cam, horizon, where)
    if notes is not None:
        (folder / f"{moment}.json").write_text(json.dumps(notes, indent=1) + "\n")
    print(f"{moment}: rendered in {time.time() - began:.0f} s")


# ---- The bake: light to pictures

def blur(picture, reach: int):
    for axis in (0, 1):
        count = picture.shape[axis]
        for _ in range(3):
            padded = np.pad(picture, [(reach + 1, reach) if a == axis else (0, 0) for a in range(picture.ndim)], mode="edge")
            total = np.cumsum(padded, axis=axis, dtype=np.float64)
            picture = (np.take(total, range(2 * reach + 1, 2 * reach + 1 + count), axis=axis) - np.take(total, range(count), axis=axis)) / (2 * reach + 1)
    return picture.astype(np.float32)


def resized(picture, size):
    from PIL import Image
    if (picture.shape[1], picture.shape[0]) == tuple(size):
        return picture
    bands = [np.asarray(Image.fromarray(picture[..., k].astype(np.float32), "F").resize(size, Image.BICUBIC)) for k in range(picture.shape[2])]
    return np.maximum(np.stack(bands, axis=-1), 0)


def added(folder: Path, moment: str, tag: str, shares: dict):
    """The named lights added up, each in its color, at its share of full strength."""
    total = 0
    for name, share in shares.items():
        color, strength = LOOK[moment][name]
        light = np.load(folder / f"{moment}{tag}-{name}.npy")[..., :3]
        total = total + light * np.array(color, dtype=np.float32) * strength * share
    return resized(total, FULL)


def ramp(values, a, b):
    t = np.clip((values - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def graded(moment: str, light):
    """Light to the picture a screen shows: the glow round what is bright, then the dark at the edges and below."""
    high, wide = light.shape[:2]
    bright = np.maximum(light - 0.55, 0)
    bright = np.minimum(bright, 6.0)
    light = light + blur(bright, max(1, wide // 180)) * 0.30 + blur(bright, max(1, wide // 36)) * 0.16
    y = np.arange(high, dtype=np.float32)[:, None, None] / high
    x = np.arange(wide, dtype=np.float32)[None, :, None] / wide
    edge = 1 - 0.55 * ramp(np.abs(x - 0.5) * 2, 0.55, 1.05)
    if moment == "evicted":
        far = np.sqrt(((x - 0.56) / 0.50) ** 2 + ((y - 0.30) / 0.46) ** 2)
        edge = (1 - 0.45 * ramp(np.abs(x - 0.5) * 2, 0.62, 1.04)) * (1 - 0.72 * ramp(far, 0.62, 1.50))
    if moment == "rent":
        fall = (1 - 0.82 * ramp(y, 0.74, 0.99)) * (1 - 0.6 * (1 - ramp(y, 0.12, 0.50)))
    else:
        fall = (1 - 0.86 * ramp(y, 0.60, 0.90)) * (1 - 0.35 * (1 - ramp(y, 0.0, 0.22)))
    picture = tone.tone(light * (fall * edge).astype(np.float32), LOOK[moment]["exposure"])[..., :3]
    gray = (picture * np.array([0.2126, 0.7152, 0.0722], dtype=np.float32)).sum(axis=-1, keepdims=True)
    return np.clip(gray + (picture - gray) * 0.94, 0, 1).astype(np.float32)


def dithered(picture):
    """A grain of less than one step, so that the dark doesn't fall in stripes."""
    grain = np.random.default_rng(5).random(picture.shape[:2], dtype=np.float32)[..., None] - 0.5
    return np.clip(picture * 255 + 0.5 + grain * 0.7, 0, 255).astype(np.uint8)


def save(picture, path: Path, most: int) -> None:
    """Saves as WebP at the best quality that stays under `most` bytes."""
    from PIL import Image
    image = picture if isinstance(picture, Image.Image) else Image.fromarray(dithered(picture), "RGB")
    for quality in range(92, 3, -2):
        image.save(path, "WEBP", quality=quality, method=6, alpha_quality=90)
        if path.stat().st_size <= most:
            break
    print(f"{path.name}: {image.size[0]}x{image.size[1]}, {path.stat().st_size} bytes at quality {quality}")


def small(picture, size):
    from PIL import Image
    return np.asarray(Image.fromarray(dithered(picture), "RGB").resize(size, Image.LANCZOS), dtype=np.float32) / 255


def envelope_tile(folder: Path, plate, notes: dict):
    """The envelope and its shadow as a picture to lay over the plate: the least cover that turns the
    plate into the picture with the envelope on the floor."""
    from PIL import Image
    there = graded("rent", added(folder, "rent", "-envelope", {"gap": 1, "hall": 1}) + 0)
    cover = resized(np.load(folder / "rent-cover.npy")[..., 3:4], FULL)
    cover = np.clip(cover, 0, 1)
    high, wide = plate.shape[:2]
    x0, y0, x1, y1 = notes["envelope"]
    left, right = max(0, int(math.ceil(x0 / 100 * wide)) + 3), min(wide, int(x1 / 100 * wide) - 3)
    top, bottom = int(math.ceil(y0 / 100 * high)) + 3, min(high, int(y1 / 100 * high) - 3)
    base, want = plate[top:bottom, left:right], there[top:bottom, left:right]
    object_ = cover[top:bottom, left:right]
    # Off the envelope only its shadow counts: smooth, so a little blur takes the renderer's noise out of it.
    soft_base, soft_want = blur(base, 3), blur(want, 3)
    ratio = np.clip((soft_want.sum(axis=-1, keepdims=True) + 0.012) / (soft_base.sum(axis=-1, keepdims=True) + 0.012), 0, 1)
    shadow = np.clip((1 - ratio - 0.035) * 1.08, 0, 0.97)
    h, w = shadow.shape[:2]
    yy = np.arange(h, dtype=np.float32)[:, None, None]
    xx = np.arange(w, dtype=np.float32)[None, :, None]
    feather = ramp(xx, 0, w * 0.14) * ramp(w - 1 - xx, 0, w * 0.14) * ramp(yy, 0, h * 0.05) * ramp(h - 1 - yy, 0, h * 0.18)
    shadow = shadow * feather
    alpha = object_ + (1 - object_) * shadow
    color = np.where(alpha > 1e-3, want * object_ / np.maximum(alpha, 1e-3), 0)
    used = np.argwhere(alpha[..., 0] > 0.03)
    (ay, ax), (by, bx) = used.min(axis=0), used.max(axis=0) + 1
    ay, ax, by, bx = max(0, ay - 3), max(0, ax - 3), min(h, by + 3), min(w, bx + 3)
    alpha[alpha < 0.012] = 0
    rgba = np.concatenate([np.clip(color, 0, 1), alpha], axis=-1)[ay:by, ax:bx]
    tile = Image.fromarray((rgba * 255 + 0.5).astype(np.uint8), "RGBA")
    box = {"x": round((left + ax) / wide * 100, 2), "y": round((top + ay) / high * 100, 2),
           "w": round((bx - ax) / wide * 100, 2), "h": round((by - ay) / high * 100, 2)}
    return tile, box


def source(out: Path, moment: str):
    """The finished render where there is one, the draft where there isn't."""
    wanted = ["rent-gap", "rent-hall", "rent-envelope-gap", "rent-envelope-hall", "rent-cover"] if moment == "rent" else \
        ["evicted-tube", "evicted-gap", "evicted-open-tube", "evicted-open-bulb"]
    for folder in (out, out / "drafts"):
        if (folder / f"{moment}.json").exists() and all((folder / f"{name}.npy").exists() for name in wanted):
            print(f"{moment}: from the {'draft' if folder.name == 'drafts' else 'finished render'}")
            return folder
    return None


def bake(out: Path, web: Path = WEB) -> None:
    from PIL import Image, ImageDraw
    web.mkdir(parents=True, exist_ok=True)
    listed, shown = {}, []
    listing = web / "moments-hall.js"
    if listing.exists():
        text = listing.read_text()
        listed = json.loads(text[text.index("export default") + 14:text.rindex("}") + 1])
    folder = source(out, "rent")
    if folder:
        notes = json.loads((folder / "rent.json").read_text())
        plate = graded("rent", added(folder, "rent", "", {"gap": 1, "hall": 1}))
        dark = graded("rent", added(folder, "rent", "", {"hall": 1}))
        save(plate, web / "moment-rent.webp", 60000)
        save(small(dark, (240, 520)), web / "moment-rent-dark.webp", 9000)
        tile, box = envelope_tile(folder, plate, notes)
        save(tile, web / "moment-rent-envelope.webp", 24000)
        listed["rent"] = {"plate": "moment-rent.webp", "dark": "moment-rent-dark.webp",
                          "envelope": {"file": "moment-rent-envelope.webp", "box": box}, "foot": notes["foot"], "eye": notes["eye"]}
        laid = Image.fromarray(dithered(plate), "RGB").convert("RGBA")
        over = Image.open(web / "moment-rent-envelope.webp").convert("RGBA")
        place = (round(box["x"] / 100 * FULL[0]), round(box["y"] / 100 * FULL[1]))
        laid.alpha_composite(over, place)
        shown += [("rent", Image.open(web / "moment-rent.webp")), ("rent + envelope", laid), ("rent dark", Image.open(web / "moment-rent-dark.webp"))]
    folder = source(out, "evicted")
    if folder:
        notes = json.loads((folder / "evicted.json").read_text())
        save(graded("evicted", added(folder, "evicted", "", {"tube": 1, "gap": 1})), web / "moment-evicted.webp", 60000)
        save(small(graded("evicted", added(folder, "evicted", "", {"tube": TRACE, "gap": 1})), (360, 780)), web / "moment-evicted-off.webp", 9500)
        save(graded("evicted", added(folder, "evicted", "-open", {"tube": 1, "bulb": 1})), web / "moment-evicted-open.webp", 40000)
        listed["evicted"] = {"plate": "moment-evicted.webp", "off": "moment-evicted-off.webp", "open": "moment-evicted-open.webp", "gap": notes["gap"]}
        shown += [(name, Image.open(web / f"moment-evicted{tag}.webp")) for name, tag in (("evicted open", "-open"), ("evicted", ""), ("evicted off", "-off"))]
    head = "// Made by Tools/browser-art/hall.py. Boxes are in percent of their picture.\n"
    listing.write_text(head + "export default " + json.dumps(listed, indent=1) + ";\n")
    print(listing.name, json.dumps(listed))
    if shown:
        page = Image.new("RGB", (len(shown) * 368 + 8, 804), (70, 70, 70))
        draw = ImageDraw.Draw(page)
        for i, (name, picture) in enumerate(shown):
            page.paste(picture.convert("RGB").resize((360, 780), Image.LANCZOS), (8 + i * 368, 18))
            draw.text((10 + i * 368, 4), name, fill=(235, 235, 235))
        page.save(out / "sheet.png")
        print(out / "sheet.png")


if __name__ == "__main__":
    out = Path(sys.argv[1]).resolve()
    out.mkdir(parents=True, exist_ok=True)
    words = sys.argv[2:]
    chosen = [word for word in words if word in MOMENTS] or list(MOMENTS)
    halves = [word for word in words if word in ("shut", "open")] or ["shut", "open"]
    if "bake" in words:
        bake(out)
    else:
        for moment in chosen:
            render(out, moment, "draft" in words, halves)
        if "draft" not in words:
            bake(out)
