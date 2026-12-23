#!/usr/bin/env python3
"""Check the trailer's shot list and draw it as a storyboard.

The trailer is planned in two tables in docs/marketing/:

- trailer-shots.csv: every shot once, with where the player stands, where they
  look, what has to be built first and which line of dialogue is on screen;
- trailer-cuts.csv: the edits. Each cut is a list of shots with their lengths,
  captions and sounds.

This script reads both, plus the room's own measurements in
docs/level/studio-layout.csv and the gray-box models in SourceArt/, and:

- checks that every cut is exactly as long as it says, every sound and line of
  dialogue exists, no cut uses anything from a later demo version than it
  should, and every caption stays up long enough to read;
- draws each shot from the player's eyes, checks that the thing the shot is
  about really is in view, and lays each cut out as one storyboard picture;
- fills in the tables in docs/marketing/trailer.md;
- draws the four marks in docs/marketing/screenshot-marks.csv, where a picture is
  taken every week, and checks that docs/marketing/screenshots.md has the same
  numbers.

Run it from the repository root (it works in fish too):

    python Tools/make-storyboard.py

    --check           only check the tables and the page, and draw nothing
    --cut B           draw one cut
    --marks           draw only the four screenshot marks
    --animatic B      also make Saved/Trailer/cut-B.mp4: the storyboard timed to
                      the placeholder sounds, to judge the rhythm (needs ffmpeg)

Drawing needs numpy and Pillow (sudo pacman -S python-numpy python-pillow), the
models and sounds from Git LFS (git lfs pull), and Chromium for the logo on the
title cards (sudo pacman -S chromium). --check needs only Python.
The pictures are storyboards, never game footage, and every one says so.
"""

from __future__ import annotations

import argparse
import csv
import functools
import importlib
import json
import math
import re
import shutil
import struct
import subprocess
import sys
import tempfile
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

from tablekit import number_problem, read_table

ROOT = Path(__file__).resolve().parent.parent
MARKETING = ROOT / "docs" / "marketing"
SHOTS_CSV = MARKETING / "trailer-shots.csv"
CUTS_CSV = MARKETING / "trailer-cuts.csv"
PAGE = MARKETING / "trailer.md"
PICTURES = MARKETING / "storyboard"
MARKS_CSV = MARKETING / "screenshot-marks.csv"
MARKS_PAGE = MARKETING / "screenshots.md"
LAYOUT_CSV = ROOT / "docs" / "level" / "studio-layout.csv"
LOGO = MARKETING / "store-art" / "blinds" / "logo.svg"   # the game's logo, for the title cards

# Each cut: its name, how long it must be, and the last demo version or stage it may show.
CUTS = {
    "A": ("First look", 30.0, 1),
    "B": ("The knock", 50.0, 2),
    "C": ("Every sale leaves evidence", 60.0, 4),
}
VIEWS = ["Eyes", "Peephole", "Screen", "Card", "Set"]
VERSIONS = {"1": "Demo version 1", "2": "Demo version 2", "3": "Stage 2, after the demo", "4": "Stage 3"}
CHARS_PER_SECOND = 20.0   # a common top speed for subtitles that adults read
MIN_SUBJECT = 0.004       # the subject must fill at least this share of the picture

EYE = 165.0
ROOM = (-300.0, 300.0, -250.0, 250.0)


def rows(path):
    with open(path, encoding="utf-8", newline="") as file:
        return list(csv.DictReader(file))


def shot_problems(shot):
    """A shot through the player's eyes says where they stand, where they look and how far it zooms."""
    if shot["View"] != "Eyes":
        return
    for column in ("X", "Y", "Z", "Pitch", "Yaw", "FOV"):
        if trouble := number_problem(shot[column]):
            yield column, trouble
        elif column == "FOV" and not 0 < float(shot["FOV"]) < 180:
            yield column, f"{shot['FOV']} degrees isn't a view. The game's own is 90, and a smaller number zooms in."


def edit_problems(edit):
    if float(edit["Seconds"]) <= 0:
        yield "Seconds", "has to be more than 0."


def read_shots():
    return read_table(SHOTS_CSV, "Shot", ["Version"], {"View": VIEWS, "Version": list(VERSIONS)}, shot_problems)


def read_cuts():
    return read_table(CUTS_CSV, "Shot", ["Seconds"], {"Cut": list(CUTS)}, edit_problems, repeats=True)


# ---------------------------------------------------------------------------
# Checks. Standard library only.
# ---------------------------------------------------------------------------

def spoken_lines():
    """Every line a shot can show: the story tables, plus the sound captions."""
    lines = {row["Name"]: (row["Speaker"], row["Line"], int(row["Version"]))
             for row in rows(ROOT / "Data/Story/DT_Barks.csv")}
    for row in rows(ROOT / "Data/Story/DT_StoryScenes.csv"):
        lines[row["Name"]] = (row.get("Speaker", ""), row.get("Line", ""), int(row["Version"]))
    for row in rows(ROOT / "Data/UI/DT_SoundCaptions.csv"):
        lines[row["Name"]] = ("", row["Caption"], int(row["Version"]))
    return lines


def pattern_for(line):
    """A line with {Tokens} matches whatever the game fills them with."""
    return "".join(r".+?" if part.startswith("{") else re.escape(part) for part in re.split(r"(\{\w+\})", line))


def opening_of(line, piece):
    """The same pattern for a line that the shot cuts short, up to the end of a sentence."""
    ends = [m.end() for m in re.finditer(r"[.?!](?= |$)|(?<=please)", line)]
    whole = [pattern_for(part) for start in [0] + ends for end in ends if end > start and (part := line[start:end].strip())]
    return "^(?:" + "|".join(whole) + ")$" if whole else r"(?!)"


def check(shots, cuts):
    problems = []
    lines = spoken_lines()
    sounds = {path.stem for path in (ROOT / "SourceArt").rglob("SW_*.wav")}
    by_name = {shot["Shot"]: shot for shot in shots}
    for shot in shots:
        name = shot["Shot"]
        texts, pages = [], []
        for source in filter(None, shot["Line"].split("+")):
            if source.endswith(".md"):
                if (ROOT / source).is_file():
                    pages.append((ROOT / source).read_text(encoding="utf-8"))
                else:
                    problems.append(f"{name}: there's no page called {source}")
            elif source in lines:
                texts.append(lines[source][1])
                if lines[source][2] > int(shot["Version"]):
                    problems.append(f"{name}: {source} belongs to demo version {lines[source][2]}")
            else:
                problems.append(f"{name}: there's no line called {source}")
        for piece in filter(None, shot["Read"].split(" / ")):
            # A page is only searched for the words themselves: its {Tokens} and sentence ends would take forever to try.
            if not any(piece in page for page in pages) and not any(
                    piece in text or re.search(pattern_for(text), piece) or re.search(opening_of(text, piece), piece) for text in texts):
                problems.append(f"{name}: \"{piece}\" isn't in {shot['Line'] or 'any line of dialogue'}")
        if shot["View"] == "Eyes":
            x, y, z = (float(shot[axis]) for axis in "XYZ")
            if not (ROOM[0] + 15 <= x <= ROOM[1] - 15 and ROOM[2] + 15 <= y <= ROOM[3] - 15):
                problems.append(f"{name}: the player would be standing in a wall at {x:g}, {y:g}")
            if not 60 <= z <= EYE:
                problems.append(f"{name}: an eye height of {z:g} cm isn't one the player can have")
    used = set()
    for cut, (title, length, newest) in CUTS.items():
        edits = [edit for edit in cuts if edit["Cut"] == cut]
        total = sum(float(edit["Seconds"]) for edit in edits)
        if abs(total - length) > 0.001:
            problems.append(f"cut {cut} ({title}) runs {total:g} seconds, not {length:g}")
        for edit in edits:
            shot = by_name.get(edit["Shot"])
            if not shot:
                problems.append(f"cut {cut} uses {edit['Shot']}, which isn't in trailer-shots.csv")
                continue
            used.add(edit["Shot"])
            if int(shot["Version"]) > newest:
                problems.append(f"cut {cut} uses {edit['Shot']}, which needs {VERSIONS[shot['Version']]}")
            words = (edit["Caption"] + " " + shot["Read"]).replace(" / ", " ").strip()
            if words and len(words) / float(edit["Seconds"]) > CHARS_PER_SECOND:
                problems.append(f"cut {cut}, {edit['Shot']}: {len(words)} letters in {edit['Seconds']} s is too fast "
                                f"to read. Give it {len(words) / CHARS_PER_SECOND:.1f} s or fewer words")
            for sound in filter(None, edit["Sound"].split(";")):
                if sound.strip().lstrip("(").rstrip(")") not in sounds and sound.strip().startswith("SW_"):
                    problems.append(f"cut {cut}, {edit['Shot']}: there's no sound called {sound.strip()}")
    for name in by_name:
        if name not in used:
            problems.append(f"{name} isn't used in any cut")
    return problems


# ---------------------------------------------------------------------------
# The page's tables
# ---------------------------------------------------------------------------

def clock(seconds):
    return f"{int(seconds // 60)}:{seconds % 60:04.1f}"


def on_screen(shot, edit):
    said = []
    if edit["Caption"]:
        said.append(f"**{edit['Caption'].replace(' / ', ' ')}**")
    if shot["Read"]:
        read = shot["Read"].replace(" / ", " ")
        said.append(f"*{read}*" if read.startswith("[") else f"\"{read}\"")
    return "<br>".join(said)


def cut_table(cut, shots, cuts):
    by_name = {shot["Shot"]: shot for shot in shots}
    out, at = ["| Time | Length | Shot | Picture | On screen | Sound |", "| --- | --- | --- | --- | --- | --- |"], 0.0
    for edit in (edit for edit in cuts if edit["Cut"] == cut):
        shot, seconds = by_name[edit["Shot"]], float(edit["Seconds"])
        sound = edit["Sound"].replace(";", ", ")
        sound = re.sub(r"\b(SW_\w+)", r"`\1`", sound)
        out.append(f"| {clock(at)} | {seconds:.1f} s | {shot['Shot']} | {edit['Picture'] or shot['Action']} | "
                   f"{on_screen(shot, edit)} | {sound} |")
        at += seconds
    return "\n".join(out)


def shot_table(shots):
    out = ["| Shot | What it is | Stand at (X, Y) | Look (Pitch, Yaw) | The room | Ready when |",
           "| --- | --- | --- | --- | --- | --- |"]
    for shot in shots:
        if shot["View"] == "Eyes":
            place = f"{float(shot['X']):g}, {float(shot['Y']):g}"
            if float(shot["Z"]) != EYE:
                place += f" (eyes at {float(shot['Z']):g} cm)"
            look = f"{float(shot['Pitch']):g}, {float(shot['Yaw']):g}"
            zoom = 1 / math.tan(math.radians(float(shot["FOV"]) / 2))   # the game's own view is 90 degrees wide
            if zoom > 1.15:
                look += f", zoom {zoom:.1f}x"
        elif shot["View"] == "Peephole":
            place, look = "At the door", "Through the peephole"
        else:
            place, look = "", {"Screen": "The game's own screen", "Card": "Made in the edit", "Set": "A new set"}[shot["View"]]
        line = f". Line: `{shot['Line']}`" if shot["Line"] else ""
        out.append(f"| **{shot['Shot']}** | {shot['Action']}{line} | {place} | {look} | {shot['Setup']} | {shot['Needs']} |")
    return "\n".join(out)


def fill(text, key, body):
    begin, end = f"<!-- BEGIN GENERATED: {key} -->", f"<!-- END GENERATED: {key} -->"
    head, _, rest = text.partition(begin)
    _, found, tail = rest.partition(end)
    if not found:
        sys.exit(f"docs/marketing/trailer.md has no {begin} block")
    return f"{head}{begin}\n{body}\n{end}{tail}"


def filled_page(shots, cuts):
    text = PAGE.read_text(encoding="utf-8")
    for cut in CUTS:
        text = fill(text, f"cut-{cut}", cut_table(cut, shots, cuts))
    return fill(text, "shots", shot_table(shots))


# ---------------------------------------------------------------------------
# Drawing. A small software renderer: triangles into a depth buffer, then light
# and shadows worked out per pixel against the room's boxes.
# ---------------------------------------------------------------------------

np = None  # loaded only when drawing

DAY, EVENING, NIGHT = "day", "evening", "night"
COLORS = {
    "wall": (0.62, 0.60, 0.56), "floor": (0.40, 0.36, 0.32), "furniture": (0.46, 0.44, 0.41),
    "soft": (0.42, 0.44, 0.50), "paper": (0.92, 0.90, 0.82), "street": (0.20, 0.20, 0.22),
    "coat": (0.33, 0.35, 0.40), "uniform": (0.30, 0.29, 0.24), "skin": (0.62, 0.50, 0.42),
    "robe": (0.55, 0.38, 0.42), "dark": (0.10, 0.10, 0.11), "dog": (0.45, 0.34, 0.22),
}


def item_color(name):
    if name.startswith(("Wall", "Hall_Wall", "Closet_Wall", "Closet_Header", "Ceiling", "Hall_Ceiling")):
        return COLORS["wall"]
    if name in ("Floor", "Hall_Floor"):
        return COLORS["floor"]
    if name.startswith(("Street", "Building")):
        return COLORS["street"]
    return COLORS["paper"] if name.startswith("Note") else COLORS["soft"] if name == "Mattress" else COLORS["furniture"]


class Mesh:
    """Triangles with a color, a name and whether they glow."""

    def __init__(self):
        self.tris, self.colors, self.names, self.glow, self.see_through = [], [], [], [], []

    def add(self, tris, color, name, glow=0.0, see_through=False):
        for tri in tris:
            self.tris.append(tri)
            self.colors.append(color)
            self.names.append(name)
            self.glow.append(glow)
            self.see_through.append(see_through)


def turn(points, yaw):
    c, s = math.cos(math.radians(yaw)), math.sin(math.radians(yaw))
    return np.stack([points[..., 0] * c - points[..., 1] * s, points[..., 0] * s + points[..., 1] * c, points[..., 2]], -1)


CUBE = [(0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)]


def box(center, size, yaw=0.0):
    corners = np.array([(x, y, z) for x in (-.5, .5) for y in (-.5, .5) for z in (-.5, .5)]) * np.array(size, float)
    corners = turn(corners, yaw) + np.array(center, float)
    return [corners[[f[0], f[i], f[i + 1]]] for f in CUBE for i in (1, 2)]


def lathe(base, profile, sides=14):
    """A round shape: profile is (height, radius) pairs from the bottom up."""
    base, tris = np.array(base, float), []
    ring = [(math.cos(2 * math.pi * i / sides), math.sin(2 * math.pi * i / sides)) for i in range(sides)]
    for (z0, r0), (z1, r1) in zip(profile, profile[1:]):
        for i in range(sides):
            (a, b), (c, d) = ring[i], ring[(i + 1) % sides]
            p = [base + (a * r0, b * r0, z0), base + (c * r0, d * r0, z0), base + (c * r1, d * r1, z1), base + (a * r1, b * r1, z1)]
            tris += [np.array([p[0], p[1], p[2]]), np.array([p[0], p[2], p[3]])]
    return tris


def ball(center, radius):
    steps = [(-math.cos(math.pi * i / 6) * radius, math.sin(math.pi * i / 6) * radius) for i in range(7)]
    return lathe(center, steps, 14)


def person(mesh, name, x, y, yaw, height=175.0, coat="coat", hat=False, arm=None, floor=0.0):
    """A gray-box visitor, the same idea as version one's: a body, a head and one arm."""
    s = height / 175.0
    mesh.add(lathe((x, y, floor), [(0, 13 * s), (80 * s, 17 * s), (125 * s, 22 * s), (143 * s, 19 * s), (150 * s, 6 * s)]), COLORS[coat], name)
    mesh.add(ball((x, y, floor + 162 * s), 11.5 * s), COLORS["skin"], name)
    if hat:
        mesh.add(lathe((x, y, floor + 168 * s), [(0, 21), (1.5, 21), (1.6, 12), (11, 10), (12, 0.1)], 18), COLORS["uniform"], name)
    if arm:
        ahead = turn(np.array([[arm[0], arm[1], 0.0]]), yaw)[0]
        mesh.add(box((x + ahead[0] / 2, y + ahead[1] / 2, floor + arm[2]), (math.hypot(arm[0], arm[1]), 7, 8),
                     yaw + math.degrees(math.atan2(arm[1], arm[0]))), COLORS[coat], name)
        mesh.add(ball((x + ahead[0], y + ahead[1], floor + arm[2] + 1), 5.5), COLORS["skin"], name)


def load_glb(path):
    data = path.read_bytes()
    if data[:4] != b"glTF":
        sys.exit(f"{path.relative_to(ROOT)} is only a Git LFS pointer here. Run: git lfs pull")
    size = struct.unpack("<I", data[12:16])[0]
    doc, blob = json.loads(data[20:20 + size]), data[28 + size:]

    def read(index):
        acc = doc["accessors"][index]
        view = doc["bufferViews"][acc["bufferView"]]
        kind = {5126: "<f4", 5123: "<u2", 5125: "<u4"}[acc["componentType"]]
        width = {"VEC3": 3, "VEC2": 2, "SCALAR": 1, "VEC4": 4}[acc["type"]]
        got = np.frombuffer(blob, kind, acc["count"] * width, view["byteOffset"])
        return got.reshape(-1, width) if width > 1 else got

    for prim in doc["meshes"][0]["primitives"]:
        material = doc["materials"][prim["material"]]
        p = read(prim["attributes"]["POSITION"]).astype(float) * 100
        points = np.stack([p[:, 0], p[:, 2], p[:, 1]], 1)   # centimeters and Z up, the way Unreal imports it
        yield (points[read(prim["indices"]).astype(int).reshape(-1, 3)],
               tuple(material["pbrMetallicRoughness"]["baseColorFactor"]), "emissiveFactor" in material, material["name"])


MODELS = {}


def model(name):
    if name not in MODELS:
        MODELS[name] = list(load_glb(next((ROOT / "SourceArt").rglob(f"{name}.glb"))))
    return MODELS[name]


# Things the layout shows as samples, which only some moments of the game have.
SAMPLES = ("CerealBox", "Floorboard", "Cash_Bill", "Puddle", "WaterStream", "TrimPile")
PLANTS = {"Seedling": (7, 80), "Vegetative": (33, 80), "Flowering": (51, 91), "Ripe": (60, 100)}


def build(scene):
    """The room as a shot needs it. scene is a dict of tags, such as {"door": "8.4", "deputy": ""}."""
    mesh, boxes = Mesh(), []
    stage = scene.get("plant", "Seedling")
    lamp_z = 19 + float(scene.get("lampheight", PLANTS[stage][1]))
    hidden = set(filter(None, scene.get("hide", "").split("+")))
    if stage == "None":
        hidden.add("Plant")
    for row in rows(LAYOUT_CSV):
        name, kind = row["Name"], row["Kind"]
        if row["Version"] not in ("1", "2") or name in hidden or name in SAMPLES:
            continue
        at = [float(row[axis]) for axis in "XYZ"]
        scale = [float(row[f"Scale{axis}"]) for axis in "XYZ"]
        yaw = float(row["Yaw"])
        if name == "FrontDoor":
            yaw = float(scene.get("door", 0))
        if name == "Closet_Door":
            yaw = float(scene.get("closet", -160))
        if name == "DoorChain" and yaw_open(scene):
            tip = np.array(at)
            edge = np.array([-250.0, -252.5, 160.0]) + turn(np.array([[94.0, 3.0, 0.0]]), float(scene["door"]))[0]
            yaw = math.degrees(math.atan2(edge[1] - tip[1], edge[0] - tip[0]))
        if name == "GrowLamp":
            at[2] = lamp_z
        if name == "LampHanger":
            scale[2] = (260 - lamp_z) / 100
        if name in ("Door_4A", "Number_4A") and "doreen" in scene:
            yaw = 180 - 35
        if kind == "Cube":
            size = [100 * s for s in scale]
            mesh.add(box(at, size, yaw), item_color(name), name)
            boxes.append((at, size, yaw))
        elif kind == "Sphere":
            mesh.add(ball(at, 50 * scale[0]), (1, 0.85, 0.6), name, 1.0 if "dark" not in scene else 0.0)
        elif kind == "Model":
            asset = f"SM_Plant_{stage}" if name == "Plant" else row["Asset"]
            for tris, color, glows, material in model(asset):
                glow = 1.6 if glows and "lampoff" not in scene else 0.0
                mesh.add(turn(tris * np.array(scale), yaw) + np.array(at), color[:3], name, glow,
                         material in ("Graybox_Glass", "Graybox_BagPlastic", "Demo_BagFilm"))
            if asset == "SM_FrontDoor":
                middle = turn(np.array([[50 * scale[0], 0, 107 * scale[2]]]), yaw)[0] + np.array(at)
                boxes.append((middle, (100 * scale[0], 5 * scale[1], 215 * scale[2]), yaw))
    # The people and things that only some shots have.
    if "deputy" in scene:
        person(mesh, "Deputy", -205, -322, 90, 183, "uniform", True, (34, -8, 136) if scene["deputy"] == "knock" else None)
    if "lenny" in scene:
        person(mesh, "Lenny", -205, -330, 90, 176, "coat")
    if "nadia" in scene:
        person(mesh, "Nadia", -205, -330, 90, 170, "coat", arm=(13, 0, 156))
    if "mitch" in scene:
        person(mesh, "Mitch", -200, -312, 90, 180, "soft")
    if "doreen" in scene:
        person(mesh, "Doreen", 40, -420, 145, 158, "robe", arm=(16, 0, 112))
        mesh.add(box((27, -410, 114), (12, 9, 1.5), 145), COLORS["paper"], "Notebook")
    if "lawsuit" in scene:
        x, y = -190, -292
        mesh.add(box((x, y, 21), (13, 32, 14)), COLORS["dog"], "Lawsuit")
        mesh.add(ball((x, y + 19, 27), 8), COLORS["dog"], "Lawsuit")
        for dx, dy in ((-4, -12), (4, -12), (-4, 11), (4, 11)):
            mesh.add(box((x + dx, y + dy, 7), (4, 4, 14)), COLORS["dog"], "Lawsuit")
        person(mesh, "Pruitt", -215, -372, 90, 170, "furniture")
    if "friend" in scene:
        person(mesh, "Friend", -128, 205, 90, 174, "coat")
    if "hand" in scene:
        x, y, z = (float(v) for v in scene["hand"].split("/"))
        mesh.add(box((x, y, z), (9, 18, 5), float(scene.get("handyaw", 20))), COLORS["skin"], "Hand")
        mesh.add(box((x + 3, y - 20, z - 2), (9, 26, 9), float(scene.get("handyaw", 20))), COLORS["coat"], "Sleeve")
    if "bagout" in scene:
        for tris, color, _, material in model("SM_Baggie_Filled"):
            mesh.add(turn(tris[:, :, [0, 2, 1]] * np.array([1, 1, 1.0]), 25) + np.array([-151, -243, 118]), color[:3], "BagOut",
                     0.25, False)
    if "pile" in scene:
        for i in range(int(scene["pile"])):
            a = i * 2.4
            for tris, color, _, _ in model("SM_Bud"):
                mesh.add(turn(tris, i * 50) + np.array([50 + 1.6 * math.cos(a) * (i % 3), 55 + 1.2 * math.sin(a) * (i % 3), 77.3 + 0.9 * (i // 3)]), color[:3], "Buds")
    if "bags" in scene:
        for i in range(int(scene["bags"])):
            for tris, color, _, material in model("SM_Baggie_Filled"):
                mesh.add(turn(tris, 15 * i) + np.array([62 + 11 * (i % 3), 24 + 13 * (i // 3), 75]), color[:3], "Bags", 0.05)
    if "patrol" in scene:
        x = float(scene["patrol"] or -140)
        mesh.add(box((x, 1000, -950), (460, 185, 60)), (0.75, 0.76, 0.8), "PatrolCar")
        mesh.add(box((x + 10, 1000, -895), (230, 165, 55)), (0.12, 0.13, 0.16), "PatrolCar")
        mesh.add(box((x - 25, 1000, -862), (50, 60, 12)), (1.0, 0.15, 0.12), "PatrolCar", 2.4)
        mesh.add(box((x + 28, 1000, -862), (50, 60, 12)), (0.15, 0.35, 1.0), "PatrolCar", 2.4)
    if "street" in scene:
        for x in (-700, 300, 1100):
            mesh.add(box((x, 1640, -780), (12, 12, 440)), COLORS["dark"], "Lamppost")
            mesh.add(box((x, 1600, -560), (26, 70, 8)), (1.0, 0.8, 0.5), "Lamppost", 2.0)
        for i in range(-6, 7):
            for j in range(4):
                lit = (i * 7 + j * 3) % 5 == 0
                mesh.add(box((i * 210, 2018, -900 + j * 230), (90, 6, 120)), (1.0, 0.75, 0.4) if lit else COLORS["dark"], "Windows", 0.8 if lit else 0)
    return mesh, boxes, lamp_z


def yaw_open(scene):
    return float(scene.get("door", 0)) > 1


def lights(scene, lamp_z):
    time = scene.get("time", NIGHT)
    out = []   # position, color, power, downward only
    if "dark" not in scene:
        out.append(((0, 0, 236), (1.0, 0.72, 0.42), 15000 if time == DAY else 21000, False))
    if "lampoff" not in scene:
        out.append(((265, 175, lamp_z - 9), (1.0, 0.94, 0.86), 30000, True))
        out.append(((240, 178, 40), (1.0, 0.92, 0.80), 15000, False))   # what bounces off the pot and the walls
    out.append(((-200, -360, 250), (0.82, 0.92, 1.0), 24000, False))
    out.append(((-600, -360, 250), (0.82, 0.92, 1.0), 20000, False))
    out.append(((350, -360, 250), (0.82, 0.92, 1.0), 20000, False))
    if time == DAY:
        out.append(((-100, 330, 190), (0.85, 0.92, 1.0), 60000, False))
    if time == EVENING:
        out.append(((-100, 330, 170), (1.0, 0.55, 0.28), 60000, False))
    if "street" in scene:
        for x in (-700, 300, 1100):
            out.append(((x, 1600, -590), (1.0, 0.75, 0.45), 420000, False))
    if "patrol" in scene:
        x = float(scene["patrol"] or -140)
        out.append(((x - 40, 930, -850), (1.0, 0.12, 0.10), 420000, False))
        out.append(((x + 60, 930, -850), (0.12, 0.30, 1.0), 420000, False))
        out.append(((-140, 262, 95), (1.0, 0.10, 0.10), 9000, False))
        out.append(((-60, 262, 95), (0.12, 0.30, 1.0), 9000, False))
    return out


def raster(mesh, eye, axes, tan_h, tan_v, width, height):
    """Fill a depth buffer with triangle numbers. axes are forward, right, up."""
    tris = np.asarray(mesh.tris, float) - eye
    cam = np.stack([tris @ axes[0], tris @ axes[1], tris @ axes[2]], -1)   # depth, right, up
    depth = np.full((height, width), 0.0)   # one over the distance: bigger is nearer
    ids = np.full((height, width), -1, int)
    near = 2.0
    ys, xs = np.mgrid[0:height, 0:width]
    screen_x, screen_y = xs + 0.5, ys + 0.5
    stipple = (xs + 2 * ys) % 4 == 0
    for number in np.nonzero((cam[:, :, 0] > near).any(1))[0]:
        poly = cam[number]
        if (poly[:, 0] <= near).any():
            cut = []
            for i in range(3):
                a, b = poly[i], poly[(i + 1) % 3]
                if a[0] > near:
                    cut.append(a)
                if (a[0] > near) != (b[0] > near):
                    cut.append(a + (b - a) * ((near - a[0]) / (b[0] - a[0])))
            poly = np.array(cut)
        sx = (poly[:, 1] / poly[:, 0] / tan_h + 1) * width / 2
        sy = (1 - poly[:, 2] / poly[:, 0] / tan_v) * height / 2
        x0, x1 = max(int(sx.min()), 0), min(int(sx.max()) + 2, width)
        y0, y1 = max(int(sy.min()), 0), min(int(sy.max()) + 2, height)
        if x0 >= x1 or y0 >= y1:
            continue
        inv = 1 / poly[:, 0]
        px, py = screen_x[y0:y1, x0:x1], screen_y[y0:y1, x0:x1]
        for k in range(1, len(poly) - 1):
            ax, ay, bx, by, cx, cy = sx[0], sy[0], sx[k], sy[k], sx[k + 1], sy[k + 1]
            area = (bx - ax) * (cy - ay) - (cx - ax) * (by - ay)
            if abs(area) < 1e-9:
                continue
            w1 = ((px - ax) * (cy - ay) - (cx - ax) * (py - ay)) / area
            w2 = ((bx - ax) * (py - ay) - (px - ax) * (by - ay)) / area
            z = inv[0] + w1 * (inv[k] - inv[0]) + w2 * (inv[k + 1] - inv[0])
            hit = (w1 >= 0) & (w2 >= 0) & (w1 + w2 <= 1) & (z > depth[y0:y1, x0:x1])
            if mesh.see_through[number]:
                hit &= stipple[y0:y1, x0:x1]
            depth[y0:y1, x0:x1][hit] = z[hit]
            ids[y0:y1, x0:x1][hit] = number
    return depth, ids


def lit_by(points, light, boxes):
    """Which points can see a light, with every box in the room able to cast a shadow."""
    light = np.array(light, np.float32)
    clear = np.ones(len(points), bool)
    away = light - points
    for center, size, yaw in boxes:
        c, s = math.cos(math.radians(-yaw)), math.sin(math.radians(-yaw))
        local = points - np.array(center, np.float32)
        half = np.array(size, np.float32) / 2 - 0.4
        if yaw:
            local = np.stack([local[:, 0] * c - local[:, 1] * s, local[:, 0] * s + local[:, 1] * c, local[:, 2]], 1)
            way = np.stack([away[:, 0] * c - away[:, 1] * s, away[:, 0] * s + away[:, 1] * c, away[:, 2]], 1)
        else:
            way = away
        with np.errstate(divide="ignore", invalid="ignore"):
            t0, t1 = (-half - local) / way, (half - local) / way
        first, last = np.nanmax(np.minimum(t0, t1), 1), np.nanmin(np.maximum(t0, t1), 1)
        clear &= ~((first < last) & (last > 0.004) & (first < 0.985) & (first > 0.002))
    return clear


def shade(mesh, boxes, lamps, eye, axes, tan_h, tan_v, width, height, sky):
    depth, ids = raster(mesh, eye, axes, tan_h, tan_v, width, height)
    ys, xs = np.mgrid[0:height, 0:width]
    rays = (axes[0] + ((xs + 0.5) / width * 2 - 1)[..., None] * tan_h * axes[1]
            + (1 - (ys + 0.5) / height * 2)[..., None] * tan_v * axes[2])
    image = np.empty((height, width, 3), np.float32)
    image[:] = sky
    seen = ids >= 0
    points = (eye + rays[seen] / depth[seen][:, None]).astype(np.float32)
    tris = np.asarray(mesh.tris, float)
    normal = np.cross(tris[:, 1] - tris[:, 0], tris[:, 2] - tris[:, 0])
    normal /= np.maximum(np.linalg.norm(normal, axis=1, keepdims=True), 1e-9)
    which = ids[seen]
    normals = normal[which].astype(np.float32)
    facing = np.sum(normals * (eye - points), 1) < 0
    normals[facing] *= -1
    albedo = np.asarray(mesh.colors, np.float32)[which]
    glow = np.asarray(mesh.glow, np.float32)[which][:, None]
    total = albedo * (0.030 + 0.018 * normals[:, 2:3])
    lifted = points + normals * 0.6
    for place, color, power, down in lamps:
        to = np.array(place, np.float32) - points
        far = np.sum(to * to, 1)
        way = to / np.sqrt(far)[:, None]
        strength = np.maximum(np.sum(way * normals, 1), 0) * power / (far + 400)
        if down:
            strength = strength * np.clip(way[:, 2] * 1.6, 0, 1)
        busy = strength > 0.004
        if busy.any():
            strength[busy] *= lit_by(lifted[busy], place, boxes)
        total += albedo * np.array(color, np.float32) * strength[:, None]
    image[seen] = total + albedo * glow
    return image, ids


def axes_for(pitch, yaw):
    p, y = math.radians(pitch), math.radians(yaw)
    forward = np.array([math.cos(p) * math.cos(y), math.cos(p) * math.sin(y), math.sin(p)])
    right = np.array([-math.sin(y), math.cos(y), 0.0])
    return forward, right, np.cross(forward, right)


def tone(image, exposure=1.0):
    return (np.clip(1 - np.exp(-image * 2.1 * exposure), 0, 1) ** (1 / 2.2) * 255).astype(np.uint8)


def parse_scene(text):
    scene = {}
    for tag in filter(None, (part.strip() for part in text.split(";"))):
        key, _, value = tag.partition("=")
        scene[key] = value
    return scene


SKIES = {DAY: (0.75, 0.85, 1.0), EVENING: (0.55, 0.28, 0.16), NIGHT: (0.012, 0.016, 0.03)}


def draw_view(shot, width, height):
    """The picture through the player's eyes, or through the peephole, as an 8-bit array."""
    scene = parse_scene(shot["Scene"])
    mesh, boxes, lamp_z = build(scene)
    lamps, sky = lights(scene, lamp_z), SKIES[scene.get("time", NIGHT)]
    names = np.array(mesh.names)
    if "crop" in scene:   # blown up in the edit: left, top and how much
        left, top, zoom = (float(v) for v in scene["crop"].split("/"))
        full_width, full_height, width, height = width, height, int(width * zoom), int(height * zoom)
    if shot["View"] == "Peephole":
        eye, side = np.array([-200.0, -256.0, 160.0]), height
        views = [(0, -90), (0, 0), (0, 180), (-90, -90), (90, -90)]
        faces = [shade(mesh, boxes, lamps, eye, axes_for(*view), 1, 1, side, side, sky) for view in views]
        ys, xs = np.mgrid[0:height, 0:width]
        dx, dy = (xs + 0.5 - width / 2) / (height * 0.47), (height / 2 - ys - 0.5) / (height * 0.47)
        r = np.hypot(dx, dy)
        angle, spin = r * math.radians(82), np.arctan2(dy, dx)
        f, rt, up = axes_for(0, -90)
        rays = (np.cos(angle)[..., None] * f + (np.sin(angle) * np.cos(spin))[..., None] * rt
                + (np.sin(angle) * np.sin(spin))[..., None] * up)
        image, ids = np.zeros((height, width, 3), np.float32), np.full((height, width), -1)
        best = np.full((height, width), 0.0)
        for view, (face, face_ids) in zip(views, faces):
            a = axes_for(*view)
            d = rays @ a[0]
            with np.errstate(divide="ignore", invalid="ignore"):
                u, v = rays @ a[1] / d, rays @ a[2] / d
            ok = (d > best) & (np.abs(u) <= 1) & (np.abs(v) <= 1) & (r <= 1)
            col = np.clip(((u[ok] + 1) / 2 * side).astype(int), 0, side - 1)
            line = np.clip(((1 - v[ok]) / 2 * side).astype(int), 0, side - 1)
            image[ok], ids[ok], best[ok] = face[line, col], face_ids[line, col], d[ok]
        image *= np.clip((1.0 - r) * 9, 0, 1)[..., None]
    else:
        eye = np.array([float(shot[axis]) for axis in "XYZ"])
        tan_h = math.tan(math.radians(float(shot["FOV"]) / 2))
        image, ids = shade(mesh, boxes, lamps, eye, axes_for(float(shot["Pitch"]), float(shot["Yaw"])),
                           tan_h, tan_h * height / width, width, height, sky)
    if "crop" in scene:
        x0, y0 = int(left * width), int(top * height)
        image, ids = (part[y0:y0 + full_height, x0:x0 + full_width] for part in (image, ids))
    subject = [name for name in shot["Subject"].split("+") if name]
    share = float(np.isin(names[ids.clip(0)], subject)[ids >= 0].sum()) / ids.size if subject else 1.0
    return tone(image, float(scene.get("exposure", 1))), share


# ---------------------------------------------------------------------------
# What goes on top: the game's captions, its screens, and the trailer's titles
# ---------------------------------------------------------------------------

FONT_PATHS = {
    "text": ["Inter-Medium.otf", "Inter-Regular.ttf", "Inter.ttc", "LiberationSans-Regular.ttf", "DejaVuSans.ttf"],
    "bold": ["InterDisplay-Bold.otf", "Inter-Bold.otf", "Inter-Bold.ttf", "LiberationSans-Bold.ttf", "DejaVuSans-Bold.ttf"],
    "mono": ["JetBrainsMono-Medium.ttf", "JetBrainsMono-Regular.ttf", "LiberationMono-Regular.ttf", "DejaVuSansMono.ttf"],
}
FONT_FILES, FONTS = {}, {}


def font(kind, size):
    from PIL import ImageFont
    if not FONT_FILES:
        for folder in (Path("/usr/share/fonts"), Path.home() / ".local/share/fonts"):
            for path in folder.rglob("*.*tf") if folder.exists() else ():
                FONT_FILES.setdefault(path.name, path)
    key = (kind, int(size))
    if key not in FONTS:
        found = next((FONT_FILES[name] for name in FONT_PATHS[kind] if name in FONT_FILES), None)
        FONTS[key] = ImageFont.truetype(str(found), int(size)) if found else ImageFont.load_default(int(size))
    return FONTS[key]


def wrap(draw, text, face, width):
    lines, line = [], ""
    for word in text.split():
        longer = f"{line} {word}".strip()
        if line and draw.textlength(longer, font=face) > width:
            lines.append(line)
            line = word
        else:
            line = longer
    return lines + [line] if line else lines


def paragraph(draw, xy, text, face, fill, width, spacing=1.32):
    x, y = xy
    for line in wrap(draw, text, face, width):
        draw.text((x, y), line, font=face, fill=fill)
        y += face.size * spacing
    return y


@functools.lru_cache(maxsize=None)
def logo_picture():
    """The logo for the title cards, see-through around it. The browser that draws the store art draws it
    from the same file, so a change to the logo shows here the next time the storyboard is drawn."""
    from PIL import Image
    art = importlib.import_module("make-store-art")
    with tempfile.TemporaryDirectory() as folder:
        shot = Path(folder) / "logo.png"
        page = f'<!doctype html><body style="margin:0"><img src="{art.data_url(LOGO.read_text(encoding="utf-8"))}" width="1280">'
        art.run_browser(page, f"--screenshot={shot}", "--window-size=1280,720", "--default-background-color=00000000")
        picture = Image.open(shot).convert("RGBA")
    return picture.crop(picture.getchannel("A").getbbox())


def overlay(picture, shot, edit, lines):
    from PIL import Image, ImageDraw
    w, h = picture.size
    u = h / 540   # sizes below are for a picture 540 high
    draw = ImageDraw.Draw(picture, "RGBA")
    kind, _, value = shot["Overlay"].partition(":")
    speaker = lines.get(shot["Line"], ("",))[0]
    read = shot["Read"]
    if kind == "Phone":
        left, top, wide = w * 0.52, h * 0.07, 330 * u
        draw.rounded_rectangle((left, top, left + wide, h + 40 * u), 34 * u, (12, 13, 15, 255), (70, 74, 80, 255), int(2 * u) or 1)
        draw.text((left + 24 * u, top + 20 * u), value, font=font("text", 15 * u), fill=(167, 173, 182))
        who = "MGMT" if speaker == "Pruitt" else speaker
        draw.text((left + 24 * u, top + 56 * u), who, font=font("bold", 21 * u), fill=(243, 241, 236))
        face = font("mono" if who == "MGMT" else "text", 21 * u)
        shown = wrap(draw, read, face, wide - 84 * u)
        tall = len(shown) * face.size * 1.32 + 34 * u
        draw.rounded_rectangle((left + 20 * u, top + 98 * u, left + wide - 22 * u, top + 98 * u + tall), 16 * u, (45, 49, 56, 255))
        paragraph(draw, (left + 38 * u, top + 112 * u), read, face, (243, 241, 236), wide - 84 * u)
    elif kind == "Note":
        paper = Image.new("RGBA", (int(400 * u), int(300 * u)), (236, 230, 210, 255))
        pen = ImageDraw.Draw(paper)
        paragraph(pen, (30 * u, 34 * u), read, font("mono", 27 * u), (40, 38, 34), 340 * u, 1.4)
        paper = paper.rotate(-2.5, expand=True, resample=Image.BICUBIC)
        picture.alpha_composite(paper, (int(w / 2 - paper.width / 2), int(h / 2 - paper.height / 2)))
    elif kind == "Scale":
        draw.rounded_rectangle((w * 0.36, h * 0.72, w * 0.64, h * 0.92), 10 * u, (10, 14, 12, 245), (90, 96, 92, 255), int(2 * u) or 1)
        face = font("mono", 58 * u)
        draw.text((w / 2 - draw.textlength(value, font=face) / 2, h * 0.745), value, font=face, fill=(150, 235, 170))
    elif kind == "Name":
        left, top = w / 2 - 230 * u, h / 2 - 90 * u
        draw.rounded_rectangle((left, top, left + 460 * u, top + 180 * u), 14 * u, (22, 24, 28, 245), (90, 95, 103, 255), int(2 * u) or 1)
        draw.text((left + 30 * u, top + 26 * u), "Name your product.", font=font("text", 24 * u), fill=(243, 241, 236))
        draw.rounded_rectangle((left + 30 * u, top + 76 * u, left + 430 * u, top + 132 * u), 6 * u, (9, 10, 12, 255), (242, 177, 52, 255), int(2 * u) or 1)
        draw.text((left + 46 * u, top + 84 * u), value + "|", font=font("bold", 32 * u), fill=(243, 241, 236))
    elif kind == "Card":
        head, *body = read.split(" / ")
        draw.text((w * 0.14, h * 0.20), head, font=font("text", 25 * u), fill=(167, 173, 182))
        y = h * 0.33
        for line in body:
            y = paragraph(draw, (w * 0.14, y), line, font("bold", 33 * u), (243, 241, 236), w * 0.72) + 14 * u
    elif kind == "File":
        draw.rectangle((w * 0.12, h * 0.12, w * 0.88, h * 0.80), (222, 212, 186, 255))
        draw.text((w * 0.17, h * 0.18), "A patrol.", font=font("bold", 34 * u), fill=(52, 46, 38))
        paragraph(draw, (w * 0.17, h * 0.33), read, font("text", 30 * u), (52, 46, 38), w * 0.62)
    elif kind == "Title":
        art = logo_picture()
        wide = round(w * 0.62)
        art = art.resize((wide, round(wide * art.height / art.width)), Image.LANCZOS)
        top = round(h * 0.45 - art.height / 2)
        picture.alpha_composite(art, ((w - wide) // 2, top))
        face = font("text", 24 * u)
        for i, line in enumerate(filter(None, edit["Caption"].split(" / "))):
            draw.text((w / 2 - draw.textlength(line, font=face) / 2, top + art.height + 34 * u + i * 36 * u), line, font=face, fill=(200, 200, 196))
    elif kind == "Sketch":
        face = font("text", 27 * u)
        shown = wrap(draw, value, face, w * 0.7)
        for i, line in enumerate(shown):
            draw.text((w / 2 - draw.textlength(line, font=face) / 2, h * 0.42 + (i - len(shown) / 2) * 38 * u), line, font=face, fill=(150, 156, 165))
    if read and kind not in ("Phone", "Note", "Card", "File", "Title"):
        face = font("text", 23 * u)
        who = "" if read.startswith("[") or not speaker else {"Undercover": "MITCH"}.get(speaker, speaker.upper()) + "   "
        shown = wrap(draw, who + read, face, w * 0.66)
        wide = max(draw.textlength(line, font=face) for line in shown)
        top = h * 0.93 - len(shown) * 31 * u
        draw.rounded_rectangle((w / 2 - wide / 2 - 16 * u, top - 8 * u, w / 2 + wide / 2 + 16 * u, h * 0.93 + 4 * u), 6 * u, (10, 11, 13, 205))
        for i, line in enumerate(shown):
            draw.text((w / 2 - draw.textlength(line, font=face) / 2, top + i * 31 * u), line, font=face, fill=(243, 241, 236))
    if edit["Caption"] and kind != "Title":
        face = font("bold", 44 * u)
        shown = wrap(draw, edit["Caption"], face, w * 0.86)
        y = h * 0.12
        for line in shown:
            x = w / 2 - draw.textlength(line, font=face) / 2
            draw.text((x + 2 * u, y + 2 * u), line, font=face, fill=(0, 0, 0, 200))
            draw.text((x, y), line, font=face, fill=(255, 255, 255))
            y += 52 * u
    face = font("text", 13 * u)
    note = "STORYBOARD, NOT GAME FOOTAGE"
    draw.text((w - draw.textlength(note, font=face) - 10 * u, 8 * u), note, font=face, fill=(255, 255, 255, 120))
    return picture


def load_numpy():
    global np
    try:
        import numpy
        import PIL  # noqa: F401
    except ImportError:
        sys.exit("Drawing needs numpy and Pillow. Install them with: sudo pacman -S python-numpy python-pillow")
    np = numpy


def draw_shot(job):
    """One shot's picture without words, so cuts that share it draw it once. Runs in its own process."""
    shot, width, height = job
    if np is None:
        load_numpy()
    if shot["X"] or shot["View"] == "Peephole":
        array, share = draw_view(shot, width, height)
    else:
        array, share = np.full((height, width, 3), 9 if shot["View"] != "Set" else 26, np.uint8), 1.0
    return shot["Shot"], array, share


def sheet(cut, shots, cuts, pictures, lines):
    from PIL import Image, ImageDraw
    by_name = {shot["Shot"]: shot for shot in shots}
    edits = [edit for edit in cuts if edit["Cut"] == cut]
    title, length, _ = CUTS[cut]
    columns, w, h, gap, words = 4, 480, 270, 18, 62
    lines_down = math.ceil(len(edits) / columns)
    page = Image.new("RGB", (columns * (w + gap) + gap, 92 + lines_down * (h + words) + gap), (24, 25, 28))
    draw = ImageDraw.Draw(page)
    draw.text((gap, 18), f"Cut {cut}: {title}", font=font("bold", 32), fill=(243, 241, 236))
    draw.text((gap, 58), f"{length:g} seconds, {len(edits)} shots. Storyboard drawn from the measured room, not game footage.", font=font("text", 18), fill=(167, 173, 182))
    at = 0.0
    for number, edit in enumerate(edits):
        shot = by_name[edit["Shot"]]
        big = Image.fromarray(pictures[edit["Shot"]]).convert("RGBA")
        frame = overlay(big, shot, edit, lines).convert("RGB").resize((w, h), Image.LANCZOS)
        x, y = gap + (number % columns) * (w + gap), 92 + (number // columns) * (h + words)
        page.paste(frame, (x, y))
        draw.text((x, y + h + 7), f"{clock(at)}", font=font("bold", 17), fill=(242, 177, 52))
        draw.text((x + 62, y + h + 7), f"{shot['Shot']}, {float(edit['Seconds']):g} s", font=font("text", 17), fill=(243, 241, 236))
        draw.text((x, y + h + 29), shot["Ready"], font=font("text", 14), fill=(146, 153, 166))
        at += float(edit["Seconds"])
    PICTURES.mkdir(parents=True, exist_ok=True)
    path = PICTURES / f"cut-{cut.lower()}.png"
    page.save(path)
    return path


def mark_command(mark):
    """What you type in the game's console to stand on a mark. Z is the middle of a standing player."""
    return f"BugItGo {mark['X']} {mark['Y']} 100 {mark['Pitch']} {mark['Yaw']} 0"


def marks_sheet(marks):
    """The four places a picture is taken every week, with the game's own wide view."""
    from PIL import Image, ImageDraw
    w, h, gap, words = 640, 360, 18, 62
    shots = [{**mark, "Shot": mark["Mark"], "View": "Eyes", "Z": EYE, "FOV": 90, "Subject": ""} for mark in marks]
    with ProcessPoolExecutor() as pool:
        drawn = list(pool.map(draw_shot, [(shot, 2 * w, 2 * h) for shot in shots]))
    page = Image.new("RGB", (2 * (w + gap) + gap, 74 + math.ceil(len(marks) / 2) * (h + words) + gap), (24, 25, 28))
    draw = ImageDraw.Draw(page)
    draw.text((gap, 14), "The four marks", font=font("bold", 28), fill=(243, 241, 236))
    draw.text((gap, 47), "Drawn from the measured room, not game footage. Gray, because the real room will be too.", font=font("text", 16), fill=(167, 173, 182))
    for number, (mark, (_, array, _)) in enumerate(zip(marks, drawn)):
        x, y = gap + (number % 2) * (w + gap), 74 + (number // 2) * (h + words)
        page.paste(Image.fromarray(array).resize((w, h), Image.LANCZOS), (x, y))
        draw.text((x, y + h + 7), f"{mark['Mark']}. {mark['Name']}", font=font("bold", 18), fill=(242, 177, 52))
        draw.text((x, y + h + 32), mark_command(mark), font=font("mono", 15), fill=(243, 241, 236))
    PICTURES.mkdir(parents=True, exist_ok=True)
    path = PICTURES / "marks.png"
    page.save(path)
    return path


def animatic(cut, shots, cuts, pictures, lines):
    """The storyboard as a video, timed to the placeholder sounds."""
    from PIL import Image
    if not shutil.which("ffmpeg"):
        sys.exit("The animatic needs ffmpeg: sudo pacman -S ffmpeg")
    by_name = {shot["Shot"]: shot for shot in shots}
    files = {path.stem: path for path in (ROOT / "SourceArt").rglob("SW_*.wav")}
    folder = ROOT / "Saved" / "Trailer" / f"cut-{cut}"
    folder.mkdir(parents=True, exist_ok=True)
    listing, sounds, at = [], [], 0.0
    for number, edit in enumerate(edit for edit in cuts if edit["Cut"] == cut):
        frame = overlay(Image.fromarray(pictures[edit["Shot"]]).convert("RGBA"), by_name[edit["Shot"]], edit, lines)
        still = folder / f"{number:02d}.png"
        frame.convert("RGB").save(still)
        listing += [f"file '{still}'", f"duration {float(edit['Seconds']):.3f}"]
        for part in filter(None, (part.strip() for part in edit["Sound"].split(";"))):
            name = part.strip("()")
            if name in files:
                sounds.append((at, files[name], 0.35 if part.startswith("(") else 1.0))
        at += float(edit["Seconds"])
    listing.append(f"file '{still}'")
    (folder / "list.txt").write_text("\n".join(listing), encoding="utf-8")
    command = ["ffmpeg", "-y", "-loglevel", "error", "-f", "concat", "-safe", "0", "-i", str(folder / "list.txt")]
    mix = []
    for i, (start, path, volume) in enumerate(sounds, 1):
        command += ["-i", str(path)]
        long = path.stem.endswith("_Loop") or "_Score_" in path.stem
        trim = "atrim=0:8,afade=t=out:st=6:d=2," if long else ""
        mix.append(f"[{i}:a]{trim}aformat=channel_layouts=stereo:sample_rates=48000,volume={volume},adelay={int(start * 1000)}:all=1[a{i}]")
    joined = "".join(f"[a{i}]" for i in range(1, len(sounds) + 1))
    mix.append(f"{joined}amix=inputs={len(sounds)}:normalize=0,alimiter=limit=0.9,apad,atrim=0:{at}[out]")
    video = ROOT / "Saved" / "Trailer" / f"cut-{cut}.mp4"
    command += ["-filter_complex", ";".join(mix), "-map", "0:v", "-map", "[out]", "-r", "30", "-t", f"{at}", "-c:v", "libx264",
                "-pix_fmt", "yuv420p", "-crf", "20", "-c:a", "aac", "-b:a", "192k", "-movflags", "+faststart", str(video)]
    subprocess.run(command, check=True)
    return video


def main():
    parser = argparse.ArgumentParser(description="Check the trailer's shot list and draw its storyboard.")
    parser.add_argument("--check", action="store_true", help="only check the tables and the page")
    parser.add_argument("--cut", choices=CUTS, help="draw only this cut")
    parser.add_argument("--marks", action="store_true", help="draw only the four screenshot marks")
    parser.add_argument("--animatic", choices=CUTS, help="also make a timed video of this cut")
    options = parser.parse_args()
    shots, cuts, marks = read_shots(), read_cuts(), read_table(MARKS_CSV, "Mark", ["X", "Y", "Pitch", "Yaw"])
    problems = check(shots, cuts)
    page = MARKS_PAGE.read_text(encoding="utf-8")
    problems += [f"docs/marketing/screenshots.md should tell you to type {mark_command(mark)} for mark {mark['Mark']}"
                 for mark in marks if f"`{mark_command(mark)}`" not in page]
    if not problems:
        page = filled_page(shots, cuts)
        if options.check and page != PAGE.read_text(encoding="utf-8"):
            problems.append("the tables in docs/marketing/trailer.md are out of date. Run: python Tools/make-storyboard.py")
        elif not options.check:
            PAGE.write_text(page, encoding="utf-8")
    for text in problems:
        print(f"  ✗ {text}")
    if problems:
        return 1
    for cut, (title, length, _) in CUTS.items():
        print(f"  ✓ Cut {cut}, {title}: {sum(edit['Cut'] == cut for edit in cuts)} shots, {length:g} seconds, every caption readable.")
    if options.check:
        return 0

    load_numpy()
    if options.marks or not (options.cut or options.animatic):
        print(f"  ✓ Drew {marks_sheet(marks).relative_to(ROOT)}")
    if options.marks:
        return 0
    wanted = [cut for cut in CUTS if cut in (options.cut, options.animatic) or not (options.cut or options.animatic)]
    needed = {edit["Shot"] for edit in cuts if edit["Cut"] in wanted}
    size = (1280, 720) if options.animatic else (960, 540)
    with ProcessPoolExecutor() as pool:
        done = list(pool.map(draw_shot, [(shot, *size) for shot in shots if shot["Shot"] in needed]))
    pictures = {name: array for name, array, _ in done}
    hidden = [f"{name}: what the shot is about fills only {share:.2%} of the picture" for name, _, share in done if share < MIN_SUBJECT]
    for text in hidden:
        print(f"  ✗ {text}")
    lines = spoken_lines()
    for cut in wanted:
        if not options.animatic:
            print(f"  ✓ Drew {sheet(cut, shots, cuts, pictures, lines).relative_to(ROOT)}")
    if options.animatic:
        print(f"  ✓ Made {animatic(options.animatic, shots, cuts, pictures, lines).relative_to(ROOT)}")
    return 1 if hidden else 0


if __name__ == "__main__":
    sys.exit(main())
