"""Everything that lies on the table, and Pruitt's note on the fridge: each rendered alone, once for
each hour, on a clear background with the shadow it throws. pack.py lays an hour's things side by
side in one picture, and tablestage.js puts them on the room's picture of the same hour.

    ~/bl/bin/python Tools/browser-art/table_things.py ~/art/table-things                    every thing, every hour
    ~/bl/bin/python Tools/browser-art/table_things.py ~/art/table-things draft hour=day scale phone
    for h in day dusk night; do python3 Tools/browser-art/pack.py ~/art/table-things/$h table-things-$h --shadow=0.85; done

A thing stands where table.js draws it (table.SPOTS: the middle of its near edge on the table). The
trays and the bags are rendered once, at the first place, and the game moves the picture to the others.

Where the game writes on a thing (the scale's reading, the phone's screen, a bag's label, the box of
baggies), the thing's note carries that face: its four corners as the camera sees them, in scene
units, top left first and round with the clock. The game lays its words on those.
"""

import json
import math
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import bpy
import rig
import table
from mathutils import Vector

PER = 3          # pixels to a scene unit: a thing is looked at more closely than a wall
MARGIN = 26      # scene units kept round a thing for its shadow; pack.py trims what stays empty


def face(*corners) -> list:
    """A flat face of a thing as the camera sees it: top left, top right, bottom right, bottom left."""
    return [[round(v, 2) for v in table.seen(corner)] for corner in corners]


def top_face(low, high, inset=(0.0, 0.0, 0.0, 0.0)) -> list:
    """The top of a block, or a part of it: `inset` is meters in from its left, far, right and near edge."""
    x0, y0, x1, y1, z = low[0] + inset[0], low[1] + inset[3], high[0] - inset[2], high[1] - inset[1], high[2]
    return face((x0, y1, z), (x1, y1, z), (x1, y0, z), (x0, y0, z))


def block(name: str, spot, size, paint, lift: float = 0.0):
    """A plain block with the middle of its near edge on the table at a scene point. Returns its two corners."""
    foot = table.on_table(*spot)
    wide, deep, high = size
    low = (foot.x - wide / 2, foot.y, table.TOP + lift)
    top = (foot.x + wide / 2, foot.y + deep, table.TOP + lift + high)
    rig.box(name, low, top, paint, .003)
    return low, top


# ---- The things. Each returns what the game needs to know beyond the picture (its faces), or nothing.
# These are plain blocks of the right size in the right place, to be replaced by the game's own models.

def can():
    block("Can", table.SPOTS["can"], (.22, .12, .16), rig.plastic("Can", (.16, .30, .22), .5))


def baggies():
    low, top = block("BaggieBox", table.SPOTS["baggies"], (.11, .07, .06), rig.cardboard("BaggieBox", (.42, .45, .50)))
    return {"faces": {"label": face((low[0], low[1], top[2]), (top[0], low[1], top[2]), (top[0], low[1], low[2]), (low[0], low[1], low[2]))}}


def baggie():
    block("Baggie", table.SPOTS["baggies"], (.07, .05, .02), rig.plastic("Baggie", (.80, .84, .88), .3), .06)


def tray(level: int):
    low, top = block("Tray", table.SPOTS["tray"], (.26, .17, .02), rig.plastic("Tray", (.20, .22, .25), .5))
    if level:
        heap = .012 + .010 * level
        rig.box("Buds", (low[0] + .03, low[1] + .03, top[2]), (top[0] - .03, top[1] - .03, top[2] + heap), rig.plastic("Buds", (.25, .38, .18), .8), .008)


def jar(level: int):
    low, top = block("Jar", table.SPOTS["jar"], (.085, .085, .11), rig.plastic("Jar", (.55, .62, .66), .2))
    rig.box("JarBuds", (low[0] + .01, low[1] + .01, top[2]), (top[0] - .01, top[1] - .01, top[2] + .004 * level), rig.plastic("Buds", (.25, .38, .18), .8), .002)


def scale():
    low, top = block("Scale", table.SPOTS["scale"], (.21, .15, .035), rig.plastic("Scale", (.30, .33, .37), .4))
    return {"faces": {"display": top_face(low, top, (.05, .11, .05, .008))}}


def scissors():
    block("Scissors", table.SPOTS["scissors"], (.15, .06, .008), rig.metal("Scissors", (.65, .68, .72), .35))


def phone():
    low, top = block("Phone", table.SPOTS["phone"], (.155, .075, .009), rig.plastic("Phone", (.03, .03, .035), .25))
    return {"faces": {"screen": top_face(low, top, (.006, .006, .006, .006))}}


def bag():
    low, top = block("Bag", table.SPOTS["bag"], (.085, .11, .012), rig.plastic("Bag", (.80, .84, .88), .3))
    return {"faces": {"label": top_face(low, top, (.008, .06, .008, .012))}}


def note():
    front = table.FRIDGE["front"]
    rig.box("Note", (-.065, front - .003, .77), (.095, front, .99), rig.cardboard("Paper", (.86, .82, .70)), .0005)


THINGS = {
    "can": can, "baggies": baggies, "baggie": baggie, "scale": scale, "scissors": scissors, "phone": phone, "bag": bag, "note": note,
    **{f"tray-{level}": (lambda level=level: tray(level)) for level in range(6)},
    **{f"jar-{level}": (lambda level=level: jar(level)) for level in (1, 2, 3)},
}


def bounds(things) -> list:
    """The box of the scene that some things fill as the camera sees them, with room for their shadows."""
    xs, ys = [], []
    for thing in things:
        for corner in thing.bound_box:
            x, y = table.seen(thing.matrix_world @ Vector(corner))
            xs.append(x); ys.append(y)
    return [math.floor(min(xs)) - MARGIN, math.floor(min(ys)) - MARGIN, math.ceil(max(xs)) + MARGIN, math.ceil(max(ys)) + MARGIN]


def shoot(out: Path, name: str, hour: str, draft: bool) -> None:
    rig.start(32 if draft else 160)
    table.room()
    table.color(table.lights(), hour)
    # The set shows nothing but the shadow the thing throws on it, and its color on the thing.
    set_ = {o.name for o in bpy.data.objects}
    rig.catch_shadow([o for o in bpy.data.objects if o.type in ("MESH", "CURVE")])
    more = THINGS[name]() or {}
    bpy.context.view_layer.update()
    box = bounds([o for o in bpy.data.objects if o.name not in set_ and o.type in ("MESH", "CURVE")])
    table.frame(box, PER)
    rig.shoot(out / name, clear=True)
    (out / f"{name}.json").write_text(json.dumps({"box": box, "per": PER, **more}))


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
