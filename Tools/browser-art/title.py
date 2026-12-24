#!/usr/bin/env python3
"""Renders the title screen's picture for the browser game: the studio at night, the closet door a hand's
width ajar, the grow lamp blazing through the gap, and a streetlamp's cold light falling through blinds.

    ~/bl/bin/python Tools/browser-art/title.py ~/art/title draft look=1     a quick, grainy try of one composition (1, 2 or 3): under a minute
    ~/bl/bin/python Tools/browser-art/title.py ~/art/title sheet=1          the drafts there are, side by side: drafts/sheet-1.png
    ~/bl/bin/python Tools/browser-art/title.py ~/art/title                  the picked composition, finished, and the bake: a few minutes
    ~/bl/bin/python Tools/browser-art/title.py ~/art/title bake             only the bake again, after changing MIX

Add threads=4 to a render line to give it all four cores: the finished picture then takes about ten minutes.

The render leaves one picture of light for each light alone (final-sky.npy, -street, -lamp, -patrol) and
layout.json, which says where the gap, the door, the floor line and the clock are in the picture. The bake
adds them up into what the page loads from web/title/: room-sharp.webp, with the lamp at 80%; room.webp, the same
picture small and soft, which is all of it that counts in the page's start; and lights.webp, three small
pictures of light the page adds on top: the lamp's last 20%, and a patrol car's red and its blue through
the blinds. The page shows the small one at once and the sharp one once its start is over (titleart.js)."""

import json
import math
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

import bpy
import numpy as np
from bpy_extras.object_utils import world_to_camera_view
from mathutils import Matrix, Vector

import closet
import leaves
import rig
import tone

WEB = Path(__file__).resolve().parents[1] / "prototype" / "web" / "title"
SIZE = (800, 1736)            # the sharp plate, which the page fetches once its start is over and stretches over the whole screen
SMALL = (240, 520)            # the same picture small and soft: the one that counts in the page's start, and shows until the sharp one is in
SMALL_BYTES = 4600            # what the small one may weigh: title.test.mjs lets it weigh 5 KB
SHARP_BYTES = 52000           # what the sharp one may weigh: no part of the start, but a phone still has to fetch it
TILE = (100, 217)             # each of the three pictures of light it adds on top
AJAR = 8.0                    # degrees: the latch side of the door stands a hand's width out of its casing
LAMP_AT = (0.58, 0.26, 1.22)  # the lamp hangs left of the middle here, so its light leaves through the gap toward us
HAZE = 0.045                  # how much of the light a meter of the room's air catches: what gives the light body
WINDOW_X = -2.2               # the wall the window is in, out of frame on the left
U = rig.UNIT
GAP_X = closet.LEFT * U       # the casing's inner edge on the latch side: the gap starts here
PICKED = 2                    # the composition the page shows: the gap on the right, the striped wall and the clock left of it
# The game's own clock, hung further from the door than in the game: the game sees 83 units of wall beside the
# casing and this picture a whole wall. The clock stands at twenty past four (the game turns its own hands).
CLOCK = (-6, closet.CLOCK[1], closet.CLOCK[2])
CLOCK_TIME = (4, 20)

# Where the camera stands (meters; the wall is at y = 0) and how far it is turned to the right, how much of
# the wall the picture is wide at the gap, and where the foot of the gap sits in the picture (0 to 1).
LOOKS = {
    1: {"eye": (-0.25, -2.6, 1.20), "yaw": 0, "wide": 2.55, "gap": 0.40, "floor": 0.60},
    2: {"eye": (-0.90, -2.6, 1.10), "yaw": 0, "wide": 2.60, "gap": 0.80, "floor": 0.60},
    3: {"eye": (-0.95, -2.2, 0.50), "yaw": 14, "wide": 2.20, "gap": 0.74, "floor": 0.60},
}

# What each light is worth in the picture: its color and its strength. Lights are rendered white.
MIX = {
    "sky": ((0.45, 0.60, 1.00), 0.006),
    "street": ((0.60, 0.74, 1.00), 0.70),
    "lamp": ((1.00, 0.80, 0.52), 7.00),
}
PATROL = {"red": (1.00, 0.10, 0.07), "blue": (0.10, 0.22, 1.00)}
PATROL_STRENGTH = 1.0
EXPOSURE = 1.0
FAR_GLOW = 0.008              # lamp light on the wall dimmer than this has bounced on its way there (see calm)

# Each leaf: how many fingers, where its stalk starts, where its middle finger points, which way its face looks, its size.
LEAVES = [
    (7, (0.44, -0.03, 0.98), (-0.95, -0.28, 0.16), (-0.25, -0.85, 0.45), 1.50),
    (7, (0.44, -0.02, 0.70), (-0.78, -0.35, -0.52), (-0.20, -0.75, 0.62), 1.25),
    (7, (0.44, -0.03, 1.22), (-0.62, -0.30, 0.72), (-0.30, -0.90, 0.25), 1.15),
    (5, (0.43, -0.05, 0.50), (-0.70, -0.55, -0.30), (-0.10, -0.70, 0.70), 1.00),
    (7, (0.50, 0.12, 1.12), (-0.80, -0.35, 0.30), (0.00, -0.80, 0.60), 1.20),    # these three stay inside, behind the gap
    (7, (0.56, 0.20, 0.90), (-0.60, -0.50, 0.00), (0.00, -0.60, 0.80), 1.20),
    (5, (0.52, 0.16, 0.62), (-0.70, -0.30, -0.30), (0.00, -0.60, 0.80), 1.20),
]


def swing(degrees: float) -> Matrix:
    """Where the door hangs when it is this far open: the same hinge as closet.py's."""
    l, r = closet.LEFT * U + .003, closet.RIGHT * U - .003
    return Matrix.Translation((r, .002, 0)) @ Matrix.Rotation(math.radians(degrees), 4, "Z") @ Matrix.Translation((l - r, 0, 0))


def room() -> None:
    """The closet's own set with its door left ajar, and more wall above it than the game ever shows."""
    made = {}
    plain = closet.door

    def door(trim, shut):
        before = set(bpy.data.objects)
        plain(trim, True)
        made["door"] = [o for o in bpy.data.objects if o not in before]

    closet.door = door          # for this run only: closet.py itself builds its door and hangs its clock as before
    game_clock, closet.CLOCK = closet.CLOCK, CLOCK
    try:
        closet.room(shut=True)
    finally:
        closet.door, closet.CLOCK = plain, game_clock
    turn = swing(AJAR) @ swing(0).inverted()
    bpy.context.view_layer.update()
    for thing in made["door"]:
        thing.matrix_world = turn @ thing.matrix_world
    # The lamp's light leaves the gap along the wall, and light that low shows every dent: the wall is flatter here.
    wall = bpy.data.objects["WallL"].data.materials[0]
    for node in wall.node_tree.nodes:
        if node.type == "BUMP":
            node.inputs["Strength"].default_value *= .3
    rig.box("WallUp", (-3.2, 0, 3.4), (4.2, .1, 7), wall, 0)
    hands()


def hands() -> None:
    """The clock's two hands, flat on its front. Each is made pointing at twelve and turned to its hour."""
    parts = [o for o in bpy.data.objects if "WallClock" in o.name]
    if not parts:
        print("title.py: no clock found, so it gets no hands")
        return
    corners = [o.matrix_world @ Vector(c) for o in parts for c in o.bound_box]
    middle = rig.on_wall(CLOCK[0], CLOCK[1])
    reach = (max(c.x for c in corners) - min(c.x for c in corners)) / 2
    front = min(c.y for c in corners) - .001
    dark = rig.plastic("Hand", (.02, .02, .022), .5)
    hour, minute = CLOCK_TIME
    for name, long, wide, turns in (("HandHour", .46, .055, (hour % 12 + minute / 60) / 12), ("HandMinute", .74, .04, minute / 60)):
        hand = rig.box(name, (middle.x - wide * reach, front - .002, middle.z - .12 * reach),
                       (middle.x + wide * reach, front, middle.z + long * reach), dark, 0)
        about = Matrix.Translation((middle.x, 0, middle.z))
        hand.matrix_world = about @ Matrix.Rotation(turns * math.tau, 4, "Y") @ about.inverted() @ hand.matrix_world


def plant() -> None:
    """Fan leaves leaning out through the gap, and a few more behind it. The lamp shines through them."""
    around, tip = leaves.SIDES["side"]
    made = Matrix.Rotation(math.radians(-around), 4, "Z") @ Matrix.Rotation(math.radians(6), 4, "Y") @ Matrix.Rotation(math.radians(tip), 4, "X")
    for fingers, start, long, face, size in LEAVES:
        before = set(bpy.data.objects)
        leaves.fan(fingers, "green", "side")
        x = Vector(long).normalized()
        z = (Vector(face) - Vector(face).dot(x) * x).normalized()
        want = Matrix((x, z.cross(x), z)).transposed().to_4x4()
        move = Matrix.Translation(start) @ want @ Matrix.Scale(size, 4) @ made.inverted()
        for thing in [o for o in bpy.data.objects if o not in before]:
            thing.matrix_world = move @ thing.matrix_world


def blinds() -> None:
    """A window out of frame on the left, with wide slats across it. Nothing of it is ever seen:
    only what it does to the light, which is to lay wide soft bands over the wall and the door."""
    dark = rig.plastic("Blind", (.02, .02, .02), .9)
    y0, y1, z0, z1 = -2.95, -1.15, 1.0, 2.0
    x0, x1 = WINDOW_X - .02, WINDOW_X
    rig.box("Sill", (x0, -6.5, 0), (x1, -.02, z0), dark, 0)
    rig.box("Head", (x0, -6.5, z1), (x1, -.02, 5), dark, 0)
    rig.box("JambL", (x0, -6.5, z0), (x1, y0, z1), dark, 0)
    rig.box("JambR", (x0, y1, z0), (x1, -.02, z1), dark, 0)
    rig.box("Mullion", (x0, -1.79, z0), (x1, -1.73, z1), dark, 0)
    z = z0
    while z < z1:
        rig.box("Slat", (x0, y0, z), (x1, y1, min(z + .048, z1)), dark, 0)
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


def lights() -> dict:
    """Every light of the picture, white. The streetlamp and the patrol car stand outside the window."""
    window = (WINDOW_X, -2.05, 1.55)
    return {
        "sky": None,
        "street": spot("Street", (-7.0, -6.0, 2.9), window, 1000, .04, 26),
        "lamp": rig.area("Lamp", LAMP_AT, (LAMP_AT[0], LAMP_AT[1], 0), (.32, .22), 30, (1, 1, 1), 170),
        "patrol": spot("Patrol", (-7.0, -6.9, 2.45), window, 1000, .04, 26),
    }


def haze() -> None:
    """A little dust in the air of the room and the closet, so that light on its way is seen."""
    if not HAZE:
        return
    air = bpy.data.materials.new("Air")
    air.use_nodes = True
    tree = air.node_tree
    tree.nodes.clear()
    out = tree.nodes.new("ShaderNodeOutputMaterial")
    fog = tree.nodes.new("ShaderNodeVolumeScatter")
    fog.inputs["Density"].default_value = HAZE
    fog.inputs["Anisotropy"].default_value = .3
    tree.links.new(fog.outputs[0], out.inputs["Volume"])
    rig.box("Air", (WINDOW_X + .05, -5.9, -.04), (4.1, closet.DEEP + .08, 4.5), air, 0)


def camera(look: dict, size) -> bpy.types.Object:
    """Stands the camera left of the gap, so that it looks into it, level, and slides the picture until the
    foot of the gap sits where the look says. Upright things stay upright."""
    scene = bpy.context.scene
    scene.render.resolution_x, scene.render.resolution_y = size
    cam = bpy.data.objects.new("Camera", bpy.data.cameras.new("Camera"))
    scene.collection.objects.link(cam)
    scene.camera = cam
    eye, yaw = Vector(look["eye"]), math.radians(look["yaw"])
    cam.location = eye
    cam.rotation_euler = (math.radians(90), 0, -yaw)
    ahead, right = Vector((math.sin(yaw), math.cos(yaw), 0)), Vector((math.cos(yaw), -math.sin(yaw), 0))
    foot = Vector((GAP_X, 0, 0)) - eye
    depth = foot.dot(ahead)
    lens = cam.data
    lens.sensor_fit, lens.sensor_width, lens.clip_start = "HORIZONTAL", 36, .05
    lens.lens = 36 * depth / look["wide"]
    lens.shift_x = .5 + foot.dot(right) / look["wide"] - look["gap"]
    lens.shift_y = foot.z / look["wide"] + (look["floor"] - .5) * size[1] / size[0]
    bpy.context.view_layer.update()
    return cam


def layout(cam) -> dict:
    """Where the page finds things in the picture, in percent of it, measured from the left and from the top."""
    scene = bpy.context.scene

    def seen(point):
        x, y, _ = world_to_camera_view(scene, cam, Vector(point))
        return (x * 100, (1 - y) * 100)

    top = (closet.FLOOR - closet.TOP) * U - .003
    hung = swing(AJAR)
    wide = (closet.RIGHT - closet.LEFT) * U - .006
    latch = hung @ Vector((0, 0, 0))
    edges = [seen((GAP_X, -.02, z)) for z in (.016, top)] + [seen((latch.x, latch.y, z)) for z in (.016, top)]
    xs, ys = [p[0] for p in edges], [p[1] for p in edges]
    left, right = max(xs[0], xs[1]), min(xs[2], xs[3])
    corners = [seen(hung @ Vector((x, y, z))) for x in (0, wide) for y in (0, .036) for z in (.016, top)]
    clock = seen(rig.on_wall(CLOCK[0], CLOCK[1]))
    bloom = seen(((GAP_X + latch.x) / 2, latch.y / 2, 1.0))
    r = lambda value: round(value, 2)
    return {
        "gap": {"x": r((left + right) / 2), "width": r(right - left), "top": r(min(ys)), "bottom": r(max(ys))},
        "floor": r(seen((GAP_X, 0, 0))[1]),
        "door": {"left": r(min(c[0] for c in corners)), "top": r(min(c[1] for c in corners)),
                 "right": r(max(c[0] for c in corners)), "bottom": r(max(c[1] for c in corners))},
        "clock": {"x": r(clock[0]), "y": r(clock[1])},
        "bloom": {"x": r(bloom[0]), "y": r(bloom[1])},
    }


def render(out: Path, number: int, draft: bool) -> None:
    rig.start(32 if draft else 256)
    # Most of the lamp's light reaches the room round a corner. Guided, the renderer finds those ways sooner.
    bpy.context.scene.cycles.use_guiding = True
    bpy.context.scene.cycles.guiding_training_samples = 128
    room()
    plant()
    blinds()
    haze()
    named = lights()
    if draft:
        named.pop("patrol").hide_render = True
    size = (300, 651) if draft else SIZE
    cam = camera(LOOKS[number], size)
    folder = out / "drafts" if draft else out
    folder.mkdir(parents=True, exist_ok=True)
    name = f"look{number}" if draft else "final"
    (folder / ("layout.json" if not draft else f"{name}.json")).write_text(json.dumps(layout(cam), indent=1) + "\n")
    rig.one_at_a_time(named, folder, name)


# ---- The bake: light to the three pictures the page loads

def blur(picture, reach: int):
    """Three runs of a plain average over `reach` pixels each way, which is as soft as any blur."""
    for axis in (0, 1):
        count = picture.shape[axis]
        for _ in range(3):
            padded = np.pad(picture, [(reach + 1, reach) if a == axis else (0, 0) for a in range(picture.ndim)], mode="edge")
            total = np.cumsum(padded, axis=axis, dtype=np.float64)
            picture = (np.take(total, range(2 * reach + 1, 2 * reach + 1 + count), axis=axis) - np.take(total, range(count), axis=axis)) / (2 * reach + 1)
    return picture.astype(np.float32)


def calm(lamp, where: dict):
    """Far from the gap, the lamp's light on the wall has bounced on its way there, and bounced light is
    smooth: what the renderer left of its guesswork in it is blurred away. The floor keeps its boards and
    the gap its leaves."""
    high, wide = lamp.shape[:2]
    x = np.arange(wide)[None, :, None] / wide * 100
    y = np.arange(high)[:, None, None] / high * 100
    there = np.clip((where["gap"]["x"] - 15 - x) / 2, 0, 1) * np.clip(where["floor"] - 2.5 - y, 0, 1)
    dim = np.minimum(lamp, FAR_GLOW)
    return lamp + there * (blur(dim, 6 * SIZE[0] // 400) - dim)


def light_of(folder: Path, name: str, lamp: float = 0.8, patrol=None):
    """The lights added up, each in its color: the lamp at a share of its full strength, the patrol car on or off."""
    total = 0
    where = json.loads((folder / ("layout.json" if name == "final" else f"{name}.json")).read_text())
    for which, (color, strength) in MIX.items():
        share = strength * (lamp if which == "lamp" else 1)
        picture = np.load(folder / f"{name}-{which}.npy")[..., :3]
        total = total + (calm(picture, where) if which == "lamp" else picture) * np.array(color, dtype=np.float32) * share
    if patrol is not None:
        total = total + np.load(folder / f"{name}-patrol.npy")[..., :3] * np.array(patrol, dtype=np.float32) * PATROL_STRENGTH
    return total


def shown(light):
    return tone.tone(light, EXPOSURE)[..., :3]


def save(picture, path: Path, most: int) -> int:
    """Saves as WebP at the best quality that stays under `most` bytes."""
    from PIL import Image
    image = Image.fromarray((np.clip(picture, 0, 1) * 255 + .5).astype(np.uint8), "RGB")
    for quality in range(90, 4, -2):
        image.save(path, "WEBP", quality=quality, method=6)
        if path.stat().st_size <= most:
            break
    print(f"{path.name}: {path.stat().st_size} bytes at quality {quality}")
    return path.stat().st_size


def bake(out: Path, web: Path = WEB) -> None:
    from PIL import Image
    web.mkdir(parents=True, exist_ok=True)
    plate = shown(light_of(out, "final"))
    assert plate.shape[:2] == SIZE[::-1], plate.shape
    Image.fromarray((plate * 255 + .5).astype(np.uint8), "RGB").save(out / "title.png")
    extra = [shown(light_of(out, "final", lamp=1.0))] + [shown(light_of(out, "final", patrol=color)) for color in PATROL.values()]
    step = SIZE[0] // TILE[0]
    small = lambda picture: picture.reshape(TILE[1], step, TILE[0], step, 3).mean(axis=(1, 3))
    tiles = np.concatenate([small(np.maximum(picture - plate, 0)) for picture in extra], axis=1)
    Image.fromarray((tiles * 255 + .5).astype(np.uint8), "RGB").save(out / "title-lights.png")
    save(plate, web / "room-sharp.webp", SHARP_BYTES)
    soft = Image.fromarray((plate * 255 + .5).astype(np.uint8), "RGB").resize(SMALL, Image.LANCZOS)
    save(np.asarray(soft, dtype=np.float32) / 255, web / "room.webp", SMALL_BYTES)
    save(tiles, web / "lights.webp", 1900)


def sheet(out: Path, number: int) -> None:
    """The drafts there are, side by side, with thin lines where the page puts the name and the buttons."""
    from PIL import Image, ImageDraw
    folder = out / "drafts"
    looks = [n for n in LOOKS if (folder / f"look{n}-lamp.npy").exists()]
    page = Image.new("RGB", (len(looks) * 308 + 8, 667), (40, 40, 40))
    for i, n in enumerate(looks):
        picture = Image.fromarray((shown(light_of(folder, f"look{n}")) * 255 + .5).astype(np.uint8), "RGB")
        wide, high = picture.size
        draw = ImageDraw.Draw(picture)
        draw.rectangle((2, high * .09, wide * .75, high * .27), outline=(120, 120, 120))
        draw.rectangle((wide * .08, high * .62, wide * .92, high * .90), outline=(120, 120, 120))
        draw.text((6, 4), f"look {n}", fill=(200, 200, 200))
        page.paste(picture, (8 + i * 308, 8))
    page.save(folder / f"sheet-{number}.png")
    print(folder / f"sheet-{number}.png")


if __name__ == "__main__":
    out = Path(sys.argv[1]).resolve()
    out.mkdir(parents=True, exist_ok=True)
    words = sys.argv[2:]
    number = next((int(word[5:]) for word in words if word.startswith("look=")), PICKED)
    rig.THREADS = next((int(word[8:]) for word in words if word.startswith("threads=")), rig.THREADS)
    page = next((int(word[6:]) for word in words if word.startswith("sheet=")), 0)
    if page:
        sheet(out, page)
    elif "bake" in words:
        bake(out)
    else:
        render(out, number, "draft" in words)
        if "draft" not in words:
            bake(out)
