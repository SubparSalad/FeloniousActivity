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
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import bpy
import rig
from mathutils import Vector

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
    wall = rig.plaster("Wall", (0.50, 0.46, 0.40))
    floor = rig.boards("Floor", (0.17, 0.115, 0.075))
    ceiling = rig.plaster("Ceiling", (0.55, 0.53, 0.48), 0.2)
    top = rig.boards("TableTop", (0.40, 0.33, 0.25), 0.19, "x")
    under = rig.gloss_paint("TableLegs", (0.20, 0.18, 0.16), 0.6)
    rig.box("Floor", (-3.4, -4.4, -.05), (4.4, WALL + .1, 0), floor, 0)
    rig.box("WallBack", (-3.4, WALL, 0), (4.4, WALL + .1, CEILING), wall, 0)
    rig.box("WallLeft", (-3.5, -4.4, 0), (-3.4, WALL, CEILING), wall, 0)
    rig.box("WallRight", (4.4, -4.4, 0), (4.5, WALL, CEILING), wall, 0)
    rig.box("Ceiling", (-3.5, -4.4, CEILING), (4.5, WALL + .1, CEILING + .1), ceiling, 0)
    # The table: a top with a worn edge on four square legs and a rail under it.
    rig.box("TableTop", (LEFT, FRONT, TOP - .032), (RIGHT, BACK, TOP), top, .004)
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
        "bulb": rig.ball("Bulb", BULB, .03, 55, (1, 1, 1)),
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


def dressing(paints: dict) -> None:
    """What stands around the table and never moves: the fridge and the kitchenette. (Everything on
    the table, and the note on the fridge, is a loose thing of table_things.py.)"""
    gray = rig.gloss_paint("Fridge", (0.55, 0.56, 0.55), 0.4)
    board = rig.gloss_paint("Counter", (0.36, 0.37, 0.38), 0.5)
    rig.box("Fridge", (FRIDGE["left"], FRIDGE["front"], 0), (FRIDGE["right"], WALL, FRIDGE["top"]), gray, .012)
    rig.box("Counter", (0.40, WALL - .60, 0), (2.60, WALL, 0.90), board, .004)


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
