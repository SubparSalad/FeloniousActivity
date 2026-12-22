#!/usr/bin/env python3
"""Draw what you can see of the hallway from inside the studio, without Unreal.

Version one shows the hallway through the front door's chain gap, and from version two the
peephole shows it too. This script puts the hallway's real models where
docs/level/studio-layout.csv says, lights them with docs/level/room-lighting.csv, adds a
gray-box visitor and draws both views at 9 p.m. The pictures go in docs/level/:

    python3 Tools/preview-hallway.py

Change a number in either table, run it again from the repository root and look. All five take
two or three minutes; add part of a name to draw fewer, such as "peephole-empty". It needs a C++ compiler and numpy (on CachyOS: sudo pacman -S --needed
base-devel python-numpy).

What it is not: Unreal. It uses the light tracer of Tools/preview-lighting.py, so trust it for
what is in view and what is brighter, not for the exact look.
"""

from __future__ import annotations

import argparse
import copy
import importlib.util
import math
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
LEVEL = ROOT / "docs" / "level"
HOUR = 21.0
CHAIN_YAW = 8.4         # where the chain stops the door, as Tools/make-studio-plan.py measures it
PALE = (0.60, 0.59, 0.55)       # MI_Graybox_Pale, which room-lighting.md puts on the doors
TUBE_GLOW = 40          # enough to be white on the screen: the light itself comes from the Rect Lights

# Where a standing player sees the most of a visitor's face: 15 of its 23 cm, from 67 cm back.
AT_THE_GAP = dict(eye=(-114, -188, 165), yaw=-123, pitch=-8, fov=90, width=960, height=540, samples=48)
CLOSER = {**AT_THE_GAP, "fov": 24, "width": 480, "height": 640}
TO_THE_STAIRS = {**CLOSER, "eye": (-90, -188, 165), "yaw": -137.5, "pitch": -9}
AT_THE_PEEPHOLE = dict(eye=(-200, -256, 160), yaw=-90, pitch=0, fov=160, width=640, height=640, samples=48, kind="peephole")
VIEWS = [   # file, versions of the hallway's rows, the door's Yaw, who is there (name, spot, height), camera
    ("hallway-chain-gap", "1", CHAIN_YAW, [("Lenny", "Spot_Visitor", 176)], AT_THE_GAP),
    ("hallway-chain-gap-closer", "1", CHAIN_YAW, [("Lenny", "Spot_Visitor", 176)], CLOSER),
    ("hallway-chain-gap-stairs", "1", CHAIN_YAW, [], TO_THE_STAIRS),
    ("hallway-peephole-empty", "12", 0, [], AT_THE_PEEPHOLE),
    ("hallway-peephole", "12", 0, [("Lenny", "Spot_Visitor", 176), ("Kai", "Spot_VisitorWait", 172)], AT_THE_PEEPHOLE),
]


def load(name):
    """Another of the project's scripts, for its functions."""
    key = name.replace("-", "_")
    spec = importlib.util.spec_from_file_location(key, ROOT / "Tools" / f"{name}.py")
    module = importlib.util.module_from_spec(spec)
    sys.modules[key] = module
    spec.loader.exec_module(module)
    return module


def scene(light, story, items, settings, versions, door_yaw, people):
    """The tracer's lines: the room as boxes, then the doors, the hallway and the people as triangles."""
    boxes, shapes = [], []
    for item in items:
        item = copy.copy(item)
        if item.folder.startswith("Hallway") and item.version in versions:
            item.version = "1"
        real = item.kind == "Model" and (item.folder.startswith("Hallway") or item.name in ("FrontDoor", "DoorChain"))
        if not real:
            boxes.append(item)
        elif item.version == "1":
            shapes.append(item)
    out = light.write_scene(boxes, settings, HOUR)

    def add(tris, color, glow=0.0):
        numbers = (*color, *(glow * c for c in light.kelvin(settings["Tube_Kelvin"])))
        out.append("mesh " + " ".join(f"{v:.5g}" for v in numbers) + f" {0 if glow else 1} {len(tris)}")
        out.extend(" ".join(f"{v:.6g}" for v in tri.reshape(-1)) for tri in tris)

    for item in shapes:
        yaw = item.yaw
        if item.name == "FrontDoor":
            yaw = door_yaw
        if item.name == "DoorChain" and door_yaw:   # pulled tight between its plate and the door's track
            x, y, _ = story.turn(story.np.array([[94.0, 3.0, 0.0]]), door_yaw)[0]
            yaw = math.degrees(math.atan2(-252.5 + y - item.pos[1], -250 + x - item.pos[0]))
        for tris, color, glows, material in story.model(item.asset):
            color = PALE if material == "Graybox_Paint" else color[:3]
            add(story.turn(tris * story.np.array(item.scale), yaw) + story.np.array(item.pos), color, TUBE_GLOW if glows else 0.0)
    where = {item.name: item for item in items}
    for name, spot, height in people:
        body, at = story.Mesh(), where[spot]
        story.person(body, name, at.pos[0], at.pos[1], at.yaw, height, "coat" if name == "Lenny" else "soft")
        for color in dict.fromkeys(body.colors):
            add([tri for tri, c in zip(body.tris, body.colors) if c == color], color)
    return out


def main() -> int:
    parser = argparse.ArgumentParser(description="Draw what you can see of the hallway from inside the studio.")
    parser.add_argument("only", nargs="*", metavar="part-of-a-name", help=f"draw only these: {', '.join(name for name, *_ in VIEWS)}")
    only = parser.parse_args().only
    if wrong := [word for word in only if not any(word in name for name, *_ in VIEWS)]:
        sys.exit(f"No picture has {' or '.join(wrong)} in its name. They are {', '.join(name for name, *_ in VIEWS)}.")
    light, story = load("preview-lighting"), load("make-storyboard")
    story.load_numpy()
    items, settings, tracer = light.layout(), light.settings(), light.Tracer()
    plan = sys.modules["studio_plan"]   # make-studio-plan.py, which light.layout() loads
    by_name = {item.name: item for item in items}
    if abs(plan.chain_angle(by_name["FrontDoor"], by_name["DoorChain"]) - CHAIN_YAW) > 0.05:
        sys.exit("The chain stops the door somewhere else now. Change CHAIN_YAW.")
    if AT_THE_PEEPHOLE["eye"] != plan.PEEPHOLE_EYE or AT_THE_PEEPHOLE["fov"] != 2 * plan.PEEPHOLE_REACH:
        sys.exit("AT_THE_PEEPHOLE has to match PEEPHOLE_EYE and PEEPHOLE_REACH in make-studio-plan.py.")
    stand = plan.standable(items, CHAIN_YAW)
    for name, versions, door_yaw, people, camera in VIEWS:
        if only and not any(word in name for word in only):
            continue
        if camera is not AT_THE_PEEPHOLE and not stand(camera["eye"]):
            sys.exit(f"{name}: a player can't stand at {camera['eye'][:2]}.")
        print(f"Drawing {name}...", flush=True)
        lines = scene(light, story, items, settings, versions, door_yaw, people)
        pixels = tracer.picture(lines, **camera)
        width, height = camera["width"], camera["height"]
        light.save_png(LEVEL / f"{name}.png", light.without_specks(pixels, width, height), width, height, settings["Exposure_EV100"])
    return 0


if __name__ == "__main__":
    sys.exit(main())
