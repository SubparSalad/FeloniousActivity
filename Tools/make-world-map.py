#!/usr/bin/env python3
"""Check the town past the one-room demo, measure it, and draw its maps.

The town lives in tables: the districts, blocks, places, properties and ways to
travel in Data/World/, and two planning tables in docs/world/, roads.csv (every
street, the river, the railway and the city line) and build-plan.csv (what each
stage builds and how many weeks it takes). This script reads them and does the
work a town planner does with a ruler:

- checks that blocks don't overlap each other, a road, the river or the railway,
  that every place and property stands on its block, and that the sheriff and
  the city police each patrol their own side of the city line;
- works out what the residents spend a week as each stage opens, and whether the
  rung of the ladder the player is on fits inside it (Data/Progression/DT_Rungs);
- finds the way along the roads between places, how long the trip takes on foot,
  by bike, by bus and by car, and how much of an in-game day it costs on the
  full game's clock (the default pacing in DT_Pacing);
- adds up each stage's build weeks and its share of the stage;
- draws the county map, the first neighborhood and the Halcyon as SVG pictures,
  and fills the generated tables in docs/world/README.md.

Change the town by editing the CSV files, then run it again from the repository
root (it works in fish too, and needs nothing but Python):

    python Tools/make-world-map.py

It prints each check with a tick or a cross and exits with an error if any
check fails. With --check it writes nothing and also fails if the pictures or
the doc's tables are out of date, which is how GitHub runs it.

Map units are meters from apartment 4B, the center of the map: X is east and Y
is south, so Unreal's X and Y are these numbers times 100.
"""

from __future__ import annotations

import argparse
import csv
import heapq
import math
import re
import sys
from pathlib import Path

from tablekit import Named, number_problem, read_table

ROOT = Path(__file__).resolve().parent.parent
DATA = ROOT / "Data"
WORLD = ROOT / "docs" / "world"
DOC_PATH = WORLD / "README.md"
ROADS, PLAN = WORLD / "roads.csv", WORLD / "build-plan.csv"
CHECK_ONLY = "--check" in sys.argv[1:]
STALE: list[str] = []
problems: list[str] = []

RELEASES = ["Stage1", "Stage2", "Stage3", "Stage4", "Update1", "Update2", "Update3", "Update4", "Update5", "Later"]
RELEASE_NAMES = {"Stage1": "Stage 1", "Stage2": "Stage 2", "Stage3": "Stage 3", "Stage4": "Stage 4",
                 "Update1": "Update 1", "Update2": "Update 2", "Update3": "Update 3", "Update4": "Update 4",
                 "Update5": "Update 5", "Later": "Later", "Never": "never"}
RELEASE_COLORS = {"Stage1": "#a83f33", "Stage2": "#d9705f", "Stage3": "#eda35c", "Stage4": "#f0cf73", "Update1": "#74b3b5",
                  "Update2": "#9cc28c", "Update3": "#9aa3dc", "Update4": "#c5a3d6", "Update5": "#b9b2a6", "Later": "#cfcac0"}
# How many months each stage lasts in docs/roadmap.md. Updates have no dates yet.
STAGE_MONTHS = {"Stage2": 6, "Stage3": 10, "Stage4": 12}
WEEKS_PER_MONTH = 52 / 12
WORLD_SHARE_MAX = 0.30      # the town may take this much of a stage, so the game gets the rest

BLOCK_REACH = 20.0          # a place's door stands on its block or this close to it, in meters
TOWN_SPAN = 2000.0          # the tech plan's town, about 2 by 2 km (the farm valley and the prison lie outside it)
FIRST_BLOCKS = (6, 10)      # the tech plan's first neighborhood
SERVER_RESIDENTS = (3000, 5000)   # the economy design's 64-player server
RESIDENTS_PER_PLAYER = 90   # the economy design: about 15 regulars each at a 16% customer share
COOP_PLAYERS = 4
# Every kit in DT_Blocks: its name in the doc, the words that find its row in build-plan.csv, and what's new in it.
KITS = {
    "Walkup": ("Walk-up", "walk-up", "The first one, so everything is new"),
    "Shopfront": ("Shopfront", "shopfront", "A 4 m ground floor with big windows. Walk-up walls above it"),
    "Terrace": ("Terrace", "terrace", "A narrow house front, a step and a basement window"),
    "Slab": ("Slab", "slab", "One balcony piece, repeated eight floors high"),
    "Shed": ("Shed", "shed", "A big plain box, a roller door and a fence. The cheapest"),
    "Civic": ("Civic", "civic", "Wide steps, a stone front and a flagpole"),
    "Cottage": ("Cottage", "cottage", "A pitched roof, a garage and a lawn"),
    "Strip": ("Strip mall", "strip mall", "A long low roof and a sign on a pole"),
    "Farm": ("Farm", "barn", "A barn, a greenhouse and fences"),
}
ROAD_KINDS = ["Street", "Main", "Highway", "River", "Rail", "CityLine"]
PLAN_KINDS = ["Kit", "Blocks", "Inside", "Set", "Look", "Speed", "Systems", "Crossing"]
# The most of the open blocks' spending a street-selling rung may need, before it stops being believable.
# At the door you're nearly the only seller; on the road a rival crew holds the rest.
RUNG_SHARE_MAX = {"Corner": 0.80, "Delivery": 0.50}
ROUND_TRIP_MINUTES = 4.0    # real minutes there and back from the house: on foot in the first neighborhood, by car in town


def emit(path: Path, text: str) -> None:
    """Write a generated file, or with --check only note that it's out of date."""
    if CHECK_ONLY:
        if not path.exists() or path.read_text(encoding="utf-8") != text:
            STALE.append(path.relative_to(ROOT).as_posix())
        return
    path.write_text(text, encoding="utf-8")


def check(ok: bool, message: str) -> None:
    print(f"  {'✓' if ok else '✗'} {message}")
    if not ok:
        problems.append(message)


def read(path: Path) -> dict[str, dict[str, str]]:
    with path.open(encoding="utf-8-sig", newline="") as handle:
        rows = list(csv.DictReader(handle))
    key = next(iter(rows[0]))
    return {row[key]: row for row in rows}


def road_problems(road):
    """A road's Points are places on the map, two numbers each."""
    pairs = [pair.split() for pair in road["Points"].split(";")]
    wrong = next((pair for pair in pairs if len(pair) != 2 or any(map(number_problem, pair))), None)
    if wrong is not None:
        yield "Points", f'"{" ".join(wrong)}" isn\'t a place. Each one is two numbers with a space between, and a ; before the next.'
    elif len(pairs) < 2:
        yield "Points", "has one place, and a road needs at least two."


def val(row, column) -> float:
    return float(row[column])


def when(release: str) -> int:
    return RELEASES.index(release) if release in RELEASES else len(RELEASES)


# --- Shapes ---------------------------------------------------------------------------------

def rect(block):
    x, y, w, d = (val(block, c) for c in ("CenterXM", "CenterYM", "WidthM", "DepthM"))
    return x - w / 2, y - d / 2, x + w / 2, y + d / 2


def rect_distance(r, x, y) -> float:
    return math.hypot(max(r[0] - x, 0, x - r[2]), max(r[1] - y, 0, y - r[3]))


def rects_overlap(a, b) -> bool:
    return a[0] < b[2] - 0.01 and b[0] < a[2] - 0.01 and a[1] < b[3] - 0.01 and b[1] < a[3] - 0.01


def segment_to_rect(p, q, r) -> float:
    """Shortest distance from a road's center line to a block, close enough at half-meter steps."""
    steps = max(1, int(math.dist(p, q) / 0.5))
    return min(rect_distance(r, p[0] + (q[0] - p[0]) * i / steps, p[1] + (q[1] - p[1]) * i / steps) for i in range(steps + 1))


def points(road):
    return [tuple(float(v) for v in pair.split()) for pair in road["Points"].split(";")]


def line_x_at(road, y) -> float:
    """Where the city line crosses a given Y."""
    line = points(road)
    for p, q in zip(line, line[1:]):
        if min(p[1], q[1]) <= y <= max(p[1], q[1]) and p[1] != q[1]:
            return p[0] + (q[0] - p[0]) * (y - p[1]) / (q[1] - p[1])
    return line[0][0] if y < line[0][1] else line[-1][0]


# --- The way along the roads ----------------------------------------------------------------

class Roads:
    """Every road you can travel by a release, as a graph. Roads join where they share a point."""

    def __init__(self, roads, release):
        self.edges = []
        for road in roads.values():
            if road["Kind"] in ("Street", "Main", "Highway") and when(road["Release"]) <= when(release):
                line = points(road)
                self.edges += list(zip(line, line[1:]))

    def distance(self, start, end):
        """Meters from door to door: to the nearest road, along it, and off again."""
        graph: dict = {}

        def join(a, b, length):
            graph.setdefault(a, []).append((b, length))
            graph.setdefault(b, []).append((a, length))

        for p, q in self.edges:
            join(p, q, math.dist(p, q))
        ends = []
        for label, door in (("start", start), ("end", end)):
            best = min(((self._onto(p, q, door), p, q) for p, q in self.edges), key=lambda item: math.dist(item[0], door))
            foot, p, q = best
            join((label,) + door, foot, math.dist(foot, door))
            join(foot, p, math.dist(foot, p))
            join(foot, q, math.dist(foot, q))
            ends.append((foot, p, q))
        if ends[0][1:] == ends[1][1:]:
            join(ends[0][0], ends[1][0], math.dist(ends[0][0], ends[1][0]))
        goal, queue, best = ("end",) + end, [(0.0, 0, ("start",) + start)], {}
        count = 0
        while queue:
            length, _, node = heapq.heappop(queue)
            if node in best:
                continue
            best[node] = length
            if node == goal:
                return length
            for other, step in graph[node]:
                if other not in best:
                    count += 1
                    heapq.heappush(queue, (length + step, count, other))
        return None

    @staticmethod
    def _onto(p, q, door):
        dx, dy = q[0] - p[0], q[1] - p[1]
        t = max(0.0, min(1.0, ((door[0] - p[0]) * dx + (door[1] - p[1]) * dy) / (dx * dx + dy * dy)))
        return (round(p[0] + t * dx, 2), round(p[1] + t * dy, 2))


# --- Drawing --------------------------------------------------------------------------------

def esc(text) -> str:
    return str(text).replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;")


class Svg:
    def __init__(self, width, height, title):
        self.width, self.height, self.parts = width, height, []
        self.title = title
        self.box(0, 0, width, height, "#f5f2eb")

    def add(self, text):
        self.parts.append(text)

    def box(self, x, y, w, h, fill, stroke="none", width=1.0, extra=""):
        self.add(f'<rect x="{x:.1f}" y="{y:.1f}" width="{w:.1f}" height="{h:.1f}" fill="{fill}" stroke="{stroke}" '
                 f'stroke-width="{width:g}" {extra}/>')

    def line(self, pts, stroke, width, extra=""):
        path = " ".join(f"{x:.1f},{y:.1f}" for x, y in pts)
        self.add(f'<polyline points="{path}" fill="none" stroke="{stroke}" stroke-width="{width:.1f}" {extra}/>')

    def text(self, x, y, text, size=13, anchor="start", color="#2b2b2b", weight="normal", halo=False, extra=""):
        paint = 'paint-order="stroke" stroke="#f5f2eb" stroke-width="3.5" stroke-linejoin="round" ' if halo else ""
        self.add(f'<text x="{x:.1f}" y="{y:.1f}" font-size="{size:g}" text-anchor="{anchor}" fill="{color}" '
                 f'font-weight="{weight}" {paint}{extra}>{esc(text)}</text>')

    def pin(self, x, y, label, color, r=9.0):
        self.add(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="{r:g}" fill="{color}" stroke="#2b2b2b" stroke-width="1.3"/>')
        self.text(x, y + r * 0.42, label, r * 1.2, "middle", "#1d1d1d", "bold")

    def render(self) -> str:
        return (f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {self.width:g} {self.height:g}" '
                f'width="{self.width:g}" height="{self.height:g}" font-family="Inter, Segoe UI, Helvetica, Arial, sans-serif">\n'
                f"<title>{esc(self.title)}</title>\n" + "\n".join(self.parts) + "\n</svg>\n")


class View:
    """Maps meters on the ground to pixels on the page."""

    def __init__(self, x0, y0, scale, left, top):
        self.x0, self.y0, self.scale, self.left, self.top = x0, y0, scale, left, top

    def at(self, x, y):
        return self.left + (x - self.x0) * self.scale, self.top + (y - self.y0) * self.scale


def draw_roads(svg, view, roads, kinds, min_width=1.5):
    order = {"River": 0, "Street": 1, "Main": 2, "Highway": 2, "Rail": 3, "CityLine": 4}
    chosen = sorted((r for r in roads.values() if r["Kind"] in kinds), key=lambda r: order[r["Kind"]])
    for road in chosen:
        if road["Kind"] in ("Street", "Main", "Highway"):
            line = [view.at(*p) for p in points(road)]
            svg.line(line, "#b7ae9f", max(min_width + 1.5, val(road, "WidthM") * view.scale + 1.5), 'stroke-linecap="square"')
    for road in chosen:
        line, width = [view.at(*p) for p in points(road)], val(road, "WidthM") * view.scale
        if road["Kind"] == "River":
            svg.line(line, "#a9cbd9", width, 'stroke-linejoin="round"')
        elif road["Kind"] == "Rail":
            svg.line(line, "#8d8478", max(3.0, width))
            svg.line(line, "#f5f2eb", max(1.0, width * 0.25), 'stroke-dasharray="6 6"')
        elif road["Kind"] == "CityLine":
            svg.line(line, "#b02a2a", 2.2, 'stroke-dasharray="10 5 2 5"')
        else:
            svg.line(line, "#ffffff", max(min_width, width), 'stroke-linecap="square"')


def key_of_releases(svg, x, y, releases, step=96):
    for index, release in enumerate(releases):
        svg.box(x + index * step, y - 11, 14, 14, RELEASE_COLORS[release], "#2b2b2b", 0.8)
        svg.text(x + index * step + 19, y, RELEASE_NAMES[release], 12.5)


TOWN_PINS = [
    "SheriffSubstation", "MerrowBridge", "Ropewalk_LockUp", "MechanicGarage", "Ropewalk_Warehouse", "TruckStop", "OldCookHouse",
    "Ropewalk_GrowHouse", "CanneryBar", "CustomsShed", "RealtorOffice", "Quarry_CarWash", "Quarry_CarLot",
    "Pellmoor_Bungalow", "ResidentsHall", "CareHome", "CountyJail", "Courthouse", "LawyerOffice", "Exchange_HalfwayRoom",
    "SocialHall", "Casino", "Hospital", "CityHall", "PoliceHeadquarters", "Exchange_Flat",
]
TOWN_PIN_NUDGE = {"Ropewalk_Warehouse": (-8, 0), "Ropewalk_LockUp": (10, 0), "Quarry_CarWash": (-6, 0), "Quarry_CarLot": (8, 0),
                  "CountyJail": (3, 0), "Exchange_HalfwayRoom": (-8, 0), "Courthouse": (0, 0), "LawyerOffice": (4, 0)}


def draw_town(blocks, places, properties, districts, roads):
    svg = Svg(1580, 1250, "Map of Corvale: the town and the county, colored by the release each block opens in")
    view = View(-480, -735, 0.76, 20, 96)
    svg.text(24, 40, "Corvale and Corvale County", 27, weight="bold")
    svg.text(24, 64, "Each block is colored by the release that lets you walk there. North is up. 4B is the center of the map.", 14, color="#555")
    key_of_releases(svg, 24, 88, ["Stage2", "Stage3", "Stage4", "Update1", "Update2", "Update3", "Update4", "Later"], 94)
    left, top = view.at(-480, -735)
    width, height = 1600 * view.scale, 1480 * view.scale
    svg.add(f'<clipPath id="town"><rect x="{left:.1f}" y="{top + 6:.1f}" width="{width:.1f}" height="{height:.1f}"/></clipPath>')
    svg.add('<g clip-path="url(#town)">')
    svg.box(left, top + 6, width, height, "#e9e4d6")
    draw_roads(svg, view, roads, ("River", "Street", "Main", "Highway", "Rail", "CityLine"))
    for name, block in blocks.items():
        if block["District"] == "Harrow":
            continue
        x0, y0, x1, y1 = rect(block)
        (px, py), (qx, qy) = view.at(x0, y0), view.at(x1, y1)
        svg.box(px, py, qx - px, qy - py, RELEASE_COLORS[block["WalkRelease"]], "#5a5348", 1)
    svg.add("</g>")
    svg.box(left, top + 6, width, height, "none", "#5a5348", 1.2)

    def label(x, y, title, lines, anchor="start"):
        px, py = view.at(x, y)
        svg.text(px, py, title, 20, anchor, weight="bold", halo=True)
        for index, line in enumerate(lines):
            svg.text(px, py + 18 + index * 16, line, 12.5, anchor, "#444", halo=True)

    label(-470, -205, "Kilnside", ["Home, the first regulars and", "the first time you're watched.", "Policed by the sheriff."])
    label(300, -128, "Calder", ["The neighborhood you", "learn by heart: a house,", "a front, shops, a rival.", "City police."])
    label(75, 662, "Ropewalk", ["The port town. Cheap wholesale, cars with", "hidden space, and one bridge to cross."])
    label(640, 165, "Pellmoor", ["The suburb. Quiet houses to hide", "things in and neighbors who notice.", "The sheriff again."])
    label(295, -470, "The Exchange", ["Downtown: court, jail,", "city hall and crowds.", "City police."])
    for x, y, text, turn in ((-250, 375, "The Merrow", -4), (690, 372, "The Merrow", -9)):
        px, py = view.at(x, y)
        svg.text(px, py + 8, text, 17, "middle", "#3f6f83", "bold", extra=f'font-style="italic" transform="rotate({turn} {px:.1f} {py:.1f})"')
    for x, y, text in ((-300, 0, "County Road 9"), (400, 0, "Quarry Road")):
        px, py = view.at(x, y)
        svg.text(px, py - 2, text, 11.5, "middle", "#666", halo=True)
    for x, y, text in ((192, -330, "The Cut"), (192, 215, "Gasworks Road"), (68, -420, "The railway")):
        px, py = view.at(x, y)
        svg.text(px + 6, py, text, 11.5, "start", "#666", halo=True)
    px, py = view.at(520, -600)
    svg.text(px - 8, py, "City police", 12, "end", "#b02a2a", "bold", halo=True)
    svg.text(px + 8, py, "Sheriff", 12, "start", "#b02a2a", "bold", halo=True)
    px, py = view.at(55, 200)
    svg.text(px - 8, py, "Sheriff", 12, "end", "#b02a2a", "bold", halo=True)
    svg.text(px + 8, py, "City police", 12, "start", "#b02a2a", "bold", halo=True)
    px, py = view.at(0, 0)
    svg.add(f'<path d="M{px:.1f} {py - 9:.1f} l2.6 6 6.4 .5 -4.9 4.2 1.5 6.3 -5.6 -3.4 -5.6 3.4 1.5 -6.3 -4.9 -4.2 6.4 -.5z" fill="#1d1d1d"/>')

    legend_x, legend_y = left + width + 24, 130
    svg.text(legend_x, legend_y - 12, "Places outside the first neighborhood", 16, weight="bold")
    svg.text(legend_x, legend_y + 6, "Kilnside and Calder have their own map.", 12.5, color="#555")
    for index, name in enumerate(TOWN_PINS, 1):
        row = places.get(name) or properties[name]
        release = row["EnterRelease"] if name in places and row["EnterRelease"] != "Never" else row["Release"]
        dx, dy = TOWN_PIN_NUDGE.get(name, (0, 0))
        px, py = view.at(val(row, "XM"), val(row, "YM"))
        svg.pin(px + dx, py + dy, index, RELEASE_COLORS[release], 8)
        y = legend_y + 34 + (index - 1) * 27
        svg.pin(legend_x + 9, y - 4, index, RELEASE_COLORS[release], 9)
        svg.text(legend_x + 27, y, row["DisplayName"], 13)
    y = legend_y + 34 + len(TOWN_PINS) * 27 + 4
    svg.add(f'<path d="M{legend_x + 9:.1f} {y - 13:.1f} l2.6 6 6.4 .5 -4.9 4.2 1.5 6.3 -5.6 -3.4 -5.6 3.4 1.5 -6.3 -4.9 -4.2 6.4 -.5z" fill="#1d1d1d"/>')
    svg.text(legend_x + 27, y, "The Halcyon, unit 4B", 13)
    svg.text(legend_x, y + 26, "A pin's color is the release you can first", 12, color="#555")
    svg.text(legend_x, y + 42, "go inside, or first see it if you never can.", 12, color="#555")

    # The county, small, in the empty north-west corner.
    ix, iy, iw, ih = left + 12, top + 18, 378, 268
    svg.box(ix, iy, iw, ih, "#efece2", "#5a5348", 1.2)
    county = View(-2560, -1230, 0.098, ix + 6, iy + 34)
    svg.add(f'<clipPath id="county"><rect x="{ix:.1f}" y="{iy:.1f}" width="{iw:.1f}" height="{ih:.1f}"/></clipPath><g clip-path="url(#county)">')
    draw_roads(svg, county, roads, ("River", "Highway", "Main"), 1.6)
    for block in blocks.values():
        x0, y0, x1, y1 = rect(block)
        (px, py), (qx, qy) = county.at(x0, y0), county.at(x1, y1)
        svg.box(px, py, qx - px, qy - py, RELEASE_COLORS[block["WalkRelease"]], "#5a5348", 0.6)
    svg.add("</g>")
    svg.text(ix + 10, iy + 21, "The whole county", 14, weight="bold")
    (px, py), (qx, qy) = county.at(-480, -735), county.at(1120, 745)
    svg.box(px, py, qx - px, min(qy, iy + ih - 3) - py, "none", "#2b2b2b", 1, 'stroke-dasharray="4 3"')
    svg.text(px + 5, py - 5, "this map", 11, color="#444")
    px, py = county.at(-2300, -1090)
    svg.pin(px, py, "P", RELEASE_COLORS["Update3"], 7)
    svg.text(px + 11, py + 4, "Fallow Ridge State Prison", 11.5, halo=True)
    px, py = county.at(-2100, -40)
    svg.text(px + 2, py + 38, "Harrow Valley", 12.5, "middle", weight="bold", halo=True)
    px, py = county.at(-2430, -190)
    svg.text(px - 2, py - 22, "the county line", 10.5, "start", "#444", halo=True)
    emit(WORLD / "corvale-map.svg", svg.render())


def buildings(name, block):
    """Building footprints for the neighborhood map: enough to read each kit, not a survey."""
    x0, y0, x1, y1 = rect(block)
    out = []          # (x, y, w, d, style)
    if name == "Kilnside_Halcyon":
        cuts = [x0, -31.0, -10.2, 9.6, x1]
        for a, b in zip(cuts, cuts[1:]):
            out.append((a, y1 - 12.6, b - a, 12.6, "hero" if a == -10.2 else "home"))
            out.append((a, y0, b - a, 12.6, "home"))
        out.append((x0 + 8, y0 + 18, x1 - x0 - 16, y1 - y0 - 36, "green"))
    elif name == "Kilnside_Brickyard":
        out += [(-30, y0, 60, 15, "home"), (x0, y1 - 12, 9, 12, "home"), (x0 + 9, y1 - 12, 9, 12, "home"),
                (x0 + 24, y1 - 12, 36, 12, "home"), (x0 + 14, y0 + 21, 44, 21, "yard")]
    elif block["Kit"] == "Terrace":
        count = 13
        step = (x1 - x0) / count
        for index in range(count):
            out.append((x0 + index * step, y0, step, 10, "home"))
            out.append((x0 + index * step, y1 - 10, step, 10, "home"))
            out.append((x0 + index * step, y0 + 11, step, (y1 - y0) / 2 - 14, "green"))
            out.append((x0 + index * step, (y0 + y1) / 2 + 3, step, (y1 - y0) / 2 - 14, "green"))
    elif name == "Calder_Green":
        out += [(x0 + 2, y0 + 3, 40, y1 - y0 - 6, "green"), (x0 + 47, y1 - 20, 33, 18, "civic"), (x0 + 47, y0 + 24, 33, 16, "yard"),
                (x0 + 47, y0 + 2, 33, 18, "civic")]
    elif block["Kit"] == "Shopfront":
        count = 8
        step = (x1 - x0) / count
        for index in range(count):
            out.append((x0 + index * step, y1 - 15, step, 15, "shop"))
            out.append((x0 + index * step, y0, step, 12, "home"))
        for index in range(3):
            depth = (y1 - y0 - 27) / 3
            out.append((x0, y0 + 12 + index * depth, 13, depth, "shop"))
            out.append((x1 - 13, y0 + 12 + index * depth, 13, depth, "shop"))
        out.append((x0 + 17, y0 + 16, x1 - x0 - 34, y1 - y0 - 35, "yard"))
    elif block["Kit"] == "Slab":
        out += [(x0 + 10, y0 + 6, 62, 13, "home"), (x0 + 10, y1 - 19, 62, 13, "home"), (x0 + 10, y0 + 23, 62, 17, "yard")]
    elif name == "Calder_Yard":
        out += [(x0, y0 + 10, 15, 20, "shop"), (x0 + 28, y0, 30, 14, "shop"), (x0 + 62, y0, 20, 24, "shed"),
                (x0 + 40, y1 - 18, 42, 18, "shed"), (x0 + 18, y0 + 18, 40, 24, "yard"), (x0 + 9, y1 - 8, 13, 5, "shop")]
    return out


BUILDING_COLORS = {"hero": "#a83f33", "home": "#fbf8f1", "shop": "#fff3d6", "shed": "#e4ddd0", "civic": "#dfe6ee",
                   "green": "#b9cf9f", "yard": "#cfc6b6"}
NEIGHBORHOOD_PINS = [
    "Halcyon_4B", "BusStop_Tallow", "CornerStore", "Kilnside_StashHouse", "Viaduct", "Calder_House", "Laundromat", "GardenStore",
    "ParoleOffice", "DryCleaner", "TravelAgency", "Calder_NailSalon", "BankMachine", "BusStop_Calder", "Bar", "HardwareStore",
    "Calder_FoodPitch", "Park", "School", "PoliceStation", "Church", "Allotments",
]
NEIGHBORHOOD_PIN_NUDGE = {"Allotments": (-6, 0), "Calder_NailSalon": (4, 0), "BankMachine": (4, 0), "ParoleOffice": (4, 0)}


def draw_neighborhood(blocks, places, properties, roads):
    scale = 3.55
    svg = Svg(1400, 1310, "Kilnside and Calder, the first neighborhood: blocks, buildings and places")
    view = View(-76, -163, scale, 20, 92)
    width, height = 380 * scale, 270 * scale
    svg.text(24, 40, "The first neighborhood: Kilnside and Calder", 26, weight="bold")
    svg.text(24, 63, "Eight blocks, about 350 m from end to end. The band behind each block is the release that lets you walk there.", 14, color="#555")
    key_of_releases(svg, 24, 84, ["Stage2", "Stage3", "Stage4"], 94)
    svg.add(f'<clipPath id="near"><rect x="20" y="96" width="{width:.1f}" height="{height:.1f}"/></clipPath><g clip-path="url(#near)">')
    svg.box(20, 96, width, height, "#e9e4d6")
    near = {name: road for name, road in roads.items() if when(road["Release"]) <= when("Stage3") or name in ("GasworksRoad", "QuarryRoad", "TheCut", "CountyRoad9")}
    draw_roads(svg, view, near, ("Street", "Main", "Highway", "Rail", "CityLine"))
    x, y = view.at(62, -140)
    svg.box(x, y, 8 * scale, 60 * scale, "#b9cf9f", "#7d9468", 0.8)
    for name, block in blocks.items():
        if block["District"] not in ("Kilnside", "Calder"):
            continue
        x0, y0, x1, y1 = rect(block)
        (px, py), (qx, qy) = view.at(x0, y0), view.at(x1, y1)
        svg.box(px, py, qx - px, qy - py, RELEASE_COLORS[block["WalkRelease"]], "#5a5348", 1.2)
        for bx, by, bw, bd, style in buildings(name, block):
            ax, ay = view.at(bx, by)
            svg.box(ax, ay, bw * scale, bd * scale, BUILDING_COLORS[style], "#6b6458", 0.8)
        cx, cy = (px + qx) / 2, (py + qy) / 2
        svg.text(cx, cy + 1, block["DisplayName"], 19, "middle", weight="bold", halo=True)
        svg.text(cx, cy + 19, f"{val(block, 'Residents'):.0f} residents", 13, "middle", "#444", halo=True)
    for x, y, text, turn in ((-28, 14.2, "Tallow Street", 0), (232, 14.2, "Tallow Street", 0), (183, 62, "Calder Street", -90),
                             (68.5, 50, "the viaduct and the city line", -90), (130, -65.8, "Cinder Street", 0), (83, 62, "Sorrel Street", -90),
                             (283, 62, "Market Lane", -90), (43, 66, "Arch Street", -90), (-57, 50, "Kiln Street", -90)):
        px, py = view.at(x, y)
        svg.text(px, py, text, 13, "middle", "#6a6459", extra=f'font-style="italic" transform="rotate({turn} {px:.1f} {py:.1f})"')
    for x, y, text, anchor in ((192, -154, "to the Exchange, Update 3", "start"), (192, 103, "to Ropewalk, Update 1", "start"),
                               (302, 14.2, "to Pellmoor, Update 2", "end"), (-74, 14.2, "to the farms", "start")):
        px, py = view.at(x, y)
        svg.text(px, py, text, 12.5, anchor, "#b02a2a", "bold", halo=True)
    svg.add("</g>")
    svg.box(20, 96, width, height, "none", "#5a5348", 1.2)
    top = 96 + height + 34
    for index, name in enumerate(NEIGHBORHOOD_PINS, 1):
        row = places.get(name) or properties[name]
        release = row["EnterRelease"] if name in places and row["EnterRelease"] != "Never" else row["Release"]
        dx, dy = NEIGHBORHOOD_PIN_NUDGE.get(name, (0, 0))
        px, py = view.at(val(row, "XM") + dx, val(row, "YM") + dy)
        svg.pin(px, py, index, RELEASE_COLORS[release], 10.5)
        column, line = divmod(index - 1, 6)
        x, y = 34 + column * 346, top + line * 29
        svg.pin(x, y - 5, index, RELEASE_COLORS[release], 10)
        text = row["DisplayName"].split(":")[0]
        svg.text(x + 17, y, f"{text} ({'you never go in' if row.get('EnterRelease') == 'Never' else RELEASE_NAMES[release]})", 12.5)
    x, y = 34 + 3 * 346, top + 4 * 29
    svg.text(x - 10, y, "A pin's color is the release you can first go inside.", 12.5, color="#555")
    px, py = view.at(-51.25, 101.5)
    svg.line([(px, py), (px + 50 * scale, py)], "#2b2b2b", 3)
    svg.text(px + 25 * scale, py - 7, "50 m, about 14 seconds on foot", 12, "middle", halo=True)
    emit(WORLD / "first-neighborhood.svg", svg.render())


def draw_halcyon():
    """The Halcyon from the studio's measured layout: ground floor, floors 2 to 4, and a slice through it."""
    svg = Svg(1400, 900, "The Halcyon: ground floor, upper floors and a section")
    svg.text(24, 40, "The Halcyon", 26, weight="bold")
    svg.text(24, 63, "Four floors, 14 homes, one stair. Sizes follow apartment 4B's measured layout (docs/level), so the demo's room fits in unchanged.", 14, color="#555")
    s = 29.0

    def plan(left, top, title, rooms, notes):
        view = View(-10.2, -9.9, s, left, top)
        svg.text(left, top - 14, title, 17, weight="bold")
        svg.box(left, top, 19.8 * s, 12.6 * s, "#fbf8f1", "#2b2b2b", 3)
        for x, y, w, d, name, sub, color in rooms:
            px, py = view.at(x, y)
            svg.box(px, py, w * s, d * s, color, "#2b2b2b", 2)
            svg.text(px + w * s / 2, py + d * s / 2 - (4 if sub else -4), name, 15 if w > 3.2 else 12, "middle", weight="bold")
            if sub:
                for index, line in enumerate(sub.split("|")):
                    svg.text(px + w * s / 2, py + d * s / 2 + 13 + index * 14, line, 11.5, "middle", "#555")
        for x, y, w in notes:
            px, py = view.at(x, y)
            svg.line([(px, py), (px + w * s, py)], "#d9705f", 5)
    hall, home, you, shared = "#efe7d6", "#fbf8f1", "#eda35c", "#dfe6ee"
    upper = [(-10.2, -9.9, 3.0, 12.6, "Stairs", "to the roof", shared), (-7.2, -4.6, 12.5, 2.0, "Hallway", "", hall),
             (5.3, -4.6, 4.3, 2.0, "Storage", "", shared),
             (-7.2, -9.9, 9.0, 5.3, "A", "4A is Doreen's", home), (1.8, -9.9, 7.8, 5.3, "D", "", home),
             (-7.2, -2.6, 4.0, 5.3, "Shaft", "pipes, trash,|boiler flue", shared), (-3.2, -2.6, 6.4, 5.3, "B", "4B is yours|3B gets the leak", you),
             (3.2, -2.6, 6.4, 5.3, "C", "", home)]
    ground = [(-10.2, -9.9, 3.0, 12.6, "Stairs", "", shared), (-7.2, -4.6, 12.5, 2.0, "Hallway", "", hall),
              (5.3, -4.6, 4.3, 2.0, "Storage", "", shared),
              (-7.2, -9.9, 9.0, 5.3, "MGMT", "Mr. Pruitt's office", shared), (1.8, -9.9, 7.8, 5.3, "1D", "", home),
              (-7.2, -2.6, 4.0, 5.3, "Bins", "and the|meters", shared), (-3.2, -2.6, 6.4, 5.3, "Lobby", "mailboxes, the|police flyer", hall),
              (3.2, -2.6, 6.4, 5.3, "1C", "", home)]
    plan(40, 130, "Floors 2 to 4: A, B, C and D on each", upper, [(-1.6, 2.7, 1.2)])
    plan(720, 130, "Ground floor: the way out of the front door", ground, [(-1.0, 2.7, 2.0)])
    svg.text(40, 130 + 12.6 * s + 22, "Red is 4B's window. Tallow Street is below it, on the south side.", 12.5, color="#555")
    svg.text(720, 130 + 12.6 * s + 22, "Red is the front door, straight below 4B's window, where the demo never lets you see who's there.", 12.5, color="#555")

    # A slice through the building and across Tallow Street, looking west.
    left, base, k = 110, 850, 20.5
    svg.text(40, 575, "A slice through the building and across Tallow Street", 17, weight="bold")
    svg.box(40, base, 1320, 6, "#8d8478")
    bx = left
    depth = 12.6 * k
    svg.box(bx, base - 1.0 * k, depth, 1.0 * k, "#b7ae9f", "#2b2b2b", 2)
    for floor in range(4):
        y = base - (1.0 + 3.0 * (floor + 1)) * k
        svg.box(bx, y, depth, 3.0 * k, "#fbf8f1", "#2b2b2b", 2)
        svg.box(bx + 5.3 * k, y, 2.0 * k, 3.0 * k, "#efe7d6", "#2b2b2b", 1.5)
        svg.box(bx + 7.3 * k, y, 5.3 * k, 3.0 * k, "#eda35c" if floor == 3 else ("#efe7d6" if floor == 0 else "#fbf8f1"), "#2b2b2b", 1.5)
        svg.text(bx + 9.95 * k, y + 1.7 * k, ["Lobby", "2B", "3B", "4B"][floor], 14, "middle", weight="bold")
        svg.text(bx + 2.6 * k, y + 1.7 * k, ["MGMT", "2A", "3A", "4A"][floor], 14, "middle")
        svg.text(bx - 10, y + 1.7 * k, ["Ground", "2nd", "3rd", "4th"][floor], 12, "end", "#555")
    street = bx + depth
    svg.box(street, base - 3, 17.5 * k, 3, "#5a5348")
    for name, a, b in (("sidewalk", 0, 3.0), ("parked", 3.0, 5.5), ("lane", 5.5, 8.75), ("lane", 8.75, 12.0), ("parked", 12.0, 14.5), ("bus stop", 14.5, 17.5)):
        svg.text(street + (a + b) / 2 * k, base + 22, name, 11.5, "middle", "#555")
        svg.line([(street + b * k, base), (street + b * k, base + 8)], "#8d8478", 1)
    svg.box(street + 17.5 * k, base - 11 * k, 15 * k, 11 * k, "#e4ddd0", "#2b2b2b", 2)
    svg.text(street + 25 * k, base - 5.2 * k, "The Brickyard row", 14, "middle", weight="bold")
    svg.text(street + 25 * k, base - 5.2 * k + 17, "11 m tall", 12, "middle", "#555")
    eye = (street - 0.35 * k, base - 11.65 * k)
    svg.line([eye, (street + 11.6 * k, base)], "#d9705f", 1.6, 'stroke-dasharray="6 4"')
    svg.line([eye, (street + 17.5 * k, base - 11 * k)], "#d9705f", 1.6, 'stroke-dasharray="6 4"')
    svg.text(street + 9.2 * k, base - 8.4 * k, "what 4B sees", 12, "middle", "#a83f33", halo=True)
    svg.text(street + 8.75 * k, base + 41, "17.5 m: every city street uses this one section", 12, "middle", "#555")
    svg.text(street + 34 * k, base - 9.2 * k, "Every floor is 3 m, every bay is 3 m.", 13)
    svg.text(street + 34 * k, base - 9.2 * k + 20, "The studio is two bays wide, so the", 13)
    svg.text(street + 34 * k, base - 9.2 * k + 38, "same walls build every home here.", 13)
    svg.text(street + 34 * k, base - 9.2 * k + 66, "The ground floor stands 1 m up on", 13)
    svg.text(street + 34 * k, base - 9.2 * k + 84, "steps. Shops start at the sidewalk", 13)
    svg.text(street + 34 * k, base - 9.2 * k + 102, "instead and are 4 m tall, so both", 13)
    svg.text(street + 34 * k, base - 9.2 * k + 120, "kinds line up from the second floor.", 13)
    emit(WORLD / "halcyon.svg", svg.render())


# --- Tables for the doc ---------------------------------------------------------------------

def replace_block(text: str, key: str, body: str) -> str:
    pattern = re.compile(rf"(<!-- BEGIN GENERATED: {key} -->\n).*?(<!-- END GENERATED: {key} -->)", re.S)
    if not pattern.search(text):
        problems.append(f"docs/world/README.md has no generated block named {key}")
        return text
    return pattern.sub(lambda match: match.group(1) + body + "\n" + match.group(2), text)


def money(amount) -> str:
    return f"${amount:,.0f}"


def property_cost(row, unlocks, fronts, bills) -> str:
    parts = []
    grant = [r for r in unlocks.values() if r["Grants"] == row["Grant"] and val(r, "CostUSD")]
    source = row["PriceFrom"]
    if source == "Bills":
        parts.append(f"{money(val(bills['Rent'], 'FixedAmountUSD'))} a week")
    if val(row, "RentPerWeekUSD"):
        upfront = val(row, "UpfrontUSD") or (min(val(r, "CostUSD") for r in grant) if grant else 0)
        parts.append(f"{money(val(row, 'RentPerWeekUSD'))} a week, {money(upfront)} to move in")
    if source == "Unlock" and row["Tenure"] == "Buy":
        parts.append(" or ".join(f"{money(val(r, 'CostUSD'))} {r['MoneyKind'].lower()}" for r in grant))
    if source == "FrontType":
        front = fronts.get(row["FrontType"])
        parts.append(money(val(front, "PriceUSD")) if front else "priced in Update 2")
    if val(row, "PriceUSD"):
        later = f" from {RELEASE_NAMES[row['BuyRelease']]}" if row["Tenure"] == "Either" else ""
        parts.append(f"{'or buy for ' if row['Tenure'] == 'Either' else ''}{money(val(row, 'PriceUSD'))}{later}"
                     + (", mortgage possible" if row["bMortgage"] == "True" else ""))
    return ", ".join(parts) or "nothing: it's assigned"


def main() -> int:
    parser = argparse.ArgumentParser(description="Check the town past the one-room demo, measure it, and draw its maps.", allow_abbrev=False)
    parser.add_argument("--check", action="store_true", help="write nothing, and fail if a picture or the doc's tables are out of date")
    parser.parse_args()     # CHECK_ONLY, at the top, has the answer
    districts, blocks, places, properties, modes = (read(DATA / "World" / f"DT_{name}.csv") for name in
                                                    ("Districts", "Blocks", "Places", "Properties", "TravelModes"))
    release = {"Release": RELEASES}
    rows = read_table(ROADS, "Name", ["WidthM"], {**release, "Kind": ROAD_KINDS}, road_problems)
    roads = Named(ROADS, {road["Name"]: road for road in rows})
    rows = read_table(PLAN, "Item", ["Count", "WeeksEach", "ActualWeeks"], {**release, "Kind": PLAN_KINDS})
    plan = {item["Item"]: item for item in rows}
    rungs, pacing = read(DATA / "Progression" / "DT_Rungs.csv"), read(DATA / "Progression" / "DT_Pacing.csv")
    unlocks, fronts = read(DATA / "Progression" / "DT_Unlocks.csv"), read(DATA / "Money" / "DT_FrontTypes.csv")
    bills = read(DATA / "Economy" / "DT_Bills.csv")
    print("Checking the town past the one-room demo:")

    # 1. Blocks, roads, the river and the railway keep out of each other's way.
    clashes = [f"{a} and {b}" for i, a in enumerate(blocks) for b in list(blocks)[i + 1:] if rects_overlap(rect(blocks[a]), rect(blocks[b]))]
    check(not clashes, "no two blocks overlap" + (": " + ", ".join(clashes) if clashes else ""))
    clashes = []
    for road_name, road in roads.items():
        if road["Kind"] == "CityLine":
            continue
        half, line = val(road, "WidthM") / 2, points(road)
        for name, block in blocks.items():
            if any(segment_to_rect(p, q, rect(block)) < half - 0.05 for p, q in zip(line, line[1:])):
                clashes.append(f"{road_name} and {name}")
    check(not clashes, "no road, river or railway cuts a block" + (": " + ", ".join(clashes) if clashes else ""))

    # 2. Everything stands where its row says.
    astray = [name for table in (places, properties) for name, row in table.items()
              if row["Block"] != "None" and rect_distance(rect(blocks[row["Block"]]), val(row, "XM"), val(row, "YM")) > BLOCK_REACH]
    check(not astray, f"every place and property is within {BLOCK_REACH:.0f} m of its block" + (": " + ", ".join(astray) if astray else ""))
    moved = [name for name, row in properties.items() if row["Place"] != "None"
             and math.dist((val(row, "XM"), val(row, "YM")), (val(places[row["Place"]], "XM"), val(places[row["Place"]], "YM"))) > 1]
    check(not moved, "a front you can buy stands where its shop does" + (": " + ", ".join(moved) if moved else ""))
    wrong = []
    for name, block in blocks.items():
        x, y = val(block, "CenterXM"), val(block, "CenterYM")
        inside = line_x_at(roads["CityLine_West"], y) < x < line_x_at(roads["CityLine_East"], y)
        if (districts[block["District"]]["PatrolAgency"] == "Sheriff") == inside:
            wrong.append(name)
    check(not wrong, "city police patrol inside the city line and the sheriff outside it" + (": " + ", ".join(wrong) if wrong else ""))

    # 3. Size.
    town = [rect(block) for block in blocks.values() if block["District"] != "Harrow"]
    span = max(r[2] for r in town) - min(r[0] for r in town), max(r[3] for r in town) - min(r[1] for r in town)
    check(max(span) <= TOWN_SPAN, f"the town is {span[0]:,.0f} by {span[1]:,.0f} m, inside the tech plan's 2 by 2 km")
    first = [name for name, block in blocks.items() if when(block["WalkRelease"]) <= when("Stage4")]
    check(FIRST_BLOCKS[0] <= len(first) <= FIRST_BLOCKS[1], f"the first neighborhood has {len(first)} blocks at Early Access (6 to 10)")

    # 4. People and what they spend.
    def open_by(release):
        return [b for b in blocks.values() if when(b["Release"]) <= when(release)]

    def spend(rows):
        return sum(val(b, "Residents") * val(b, "CustomerShare") * val(b, "SpendPerCustomerUSD") for b in rows)

    def people(rows):
        return sum(val(b, "Residents") for b in rows)

    demand_md = ["| By | Residents on the map | Who buys | What they spend a week | The rung you're on | Its full week of sales | Share of local spending |",
                 "| --- | --- | --- | --- | --- | --- | --- |"]
    for release in ("Stage2", "Stage3", "Stage4", "Update1", "Update2", "Update3", "Update4", "Later"):
        rows = open_by(release)
        rung = next(((name, r) for name, r in rungs.items() if r["Release"] == release and val(r, "SalesFullPerWeekUSD")), None)
        cells = ["", "", ""]
        if rung:
            share = val(rung[1], "SalesFullPerWeekUSD") / spend(rows)
            cells = [rung[1]["DisplayName"], money(val(rung[1], "SalesFullPerWeekUSD")),
                     f"{share:.0%}" if share <= 1 else f"{share:.1f} times it, so most is sold off the map"]
            if rung[0] in RUNG_SHARE_MAX:
                check(share <= RUNG_SHARE_MAX[rung[0]], f"{rung[1]['DisplayName']}: a full week of sales is {share:.0%} of what the open blocks spend "
                                                        f"(at most {RUNG_SHARE_MAX[rung[0]]:.0%})")
        buyers = sum(val(b, "Residents") * val(b, "CustomerShare") for b in rows)
        demand_md.append(f"| {RELEASE_NAMES[release]} | {people(rows):,.0f} | {buyers:,.0f} | {money(spend(rows))} | " + " | ".join(cells) + " |")
    need = RESIDENTS_PER_PLAYER * COOP_PLAYERS
    check(people(open_by("Stage3")) >= need, f"stage 3 has {people(open_by('Stage3')):,.0f} residents, enough for {COOP_PLAYERS} players ({need})")
    total = people(open_by("Update4"))
    check(SERVER_RESIDENTS[0] <= total <= SERVER_RESIDENTS[1], f"a full server has {total:,.0f} residents (3,000 to 5,000)")

    # 5. What the places you hold cost, against the rung's upkeep.
    for rung in ("Delivery", "Supplier", "Operator"):
        release = rungs[rung]["Release"]
        bill = sum(val(p, "RentPerWeekUSD") or val(p, "UpkeepPerWeekUSD") for n, p in properties.items() if when(p["Release"]) <= when(release))
        upkeep = val(rungs[rung], "UpkeepPerWeekUSD")
        check(bill <= 0.5 * upkeep, f"{rungs[rung]['DisplayName']}: holding every property so far costs {money(bill)} a week, within half of the rung's {money(upkeep)} upkeep")

    # 6. Getting around, on the clock the full game runs on: a 48-minute day, so one real second is half an in-game minute.
    day = val(next(row for row in pacing.values() if row["bDefaultSolo"] == "True"), "RealMinutesPerGameDay")
    hours_per_second = 24 / (day * 60)
    home = properties["Calder_House"]
    start = (val(home, "XM"), val(home, "YM"))
    trips = [("The Halcyon", "Halcyon_4B", "Stage3"), ("The laundromat", "Laundromat", "Stage3"), ("The bar", "Bar", "Stage4"),
             ("The truck stop in Ropewalk", "TruckStop", "Update1"), ("The bungalow in Pellmoor", "Pellmoor_Bungalow", "Update2"),
             ("Courthouse Square", "Courthouse", "Update3"), ("The far end of the Exchange", "PoliceHeadquarters", "Update5"),
             ("The farm in Harrow Valley", "Harrow_Farm", "Later")]
    stops = [name for name in places if name.startswith("BusStop_")]

    def clock(seconds, wait=0.0):
        hours = seconds * hours_per_second + wait / 60
        real = seconds + wait / 60 / hours_per_second
        return f"{real:.0f} s ({hours:.1f} h)"

    travel_md = ["| From the house on Calder to | From | Along the roads | On foot | By bike | By bus | By car |", "| --- | --- | --- | --- | --- | --- | --- |"]
    far_town, far_walk = 0.0, 0.0
    for label, name, release in trips:
        row = places.get(name) or properties[name]
        end = (val(row, "XM"), val(row, "YM"))
        net = Roads(roads, release)
        meters = net.distance(start, end)
        if meters is None:
            check(False, f"a road reaches {label}")
            continue
        cells = [clock(meters / val(modes["Walk"], "SpeedMps")), clock(meters / val(modes["Bike"], "SpeedMps"))]
        ride, running = None, when(modes["Bus"]["Release"]) <= when(release)
        for first_stop in stops:
            for last_stop in stops:
                if first_stop == last_stop or max(when(places[s]["Release"]) for s in (first_stop, last_stop)) > when(release):
                    continue
                a, b = ((val(places[s], "XM"), val(places[s], "YM")) for s in (first_stop, last_stop))
                legs = net.distance(start, a), net.distance(a, b), net.distance(b, end)
                if None in legs:
                    continue
                seconds = (legs[0] + legs[2]) / val(modes["Walk"], "SpeedMps") + legs[1] / val(modes["Bus"], "SpeedMps")
                if ride is None or seconds < ride:
                    ride = seconds
        wait = val(modes["Bus"], "WaitGameMinutes")
        walk_seconds = meters / val(modes["Walk"], "SpeedMps")
        useful = running and ride is not None and ride + wait / 60 / hours_per_second < walk_seconds and name != "Harrow_Farm"
        cells.append(clock(ride, wait) if useful else ("slower than walking" if running and name != "Harrow_Farm" else "no bus"))
        car_seconds = meters / val(modes["Car"], "SpeedMps")
        cells.append(clock(car_seconds))
        travel_md.append(f"| {label} | {RELEASE_NAMES[release]} | {meters:,.0f} m | " + " | ".join(cells) + " |")
        if name != "Harrow_Farm":
            far_town = max(far_town, 2 * car_seconds)
        if when(release) <= when("Stage4"):
            far_walk = max(far_walk, 2 * walk_seconds)
    for seconds, trip in ((far_walk, "walk there and back in the first neighborhood"), (far_town, "drive there and back in town")):
        check(seconds / 60 <= ROUND_TRIP_MINUTES, f"the longest {trip} takes {seconds / 60:.1f} real minutes, {seconds * hours_per_second:.1f} in-game hours "
                                                  f"(at most {ROUND_TRIP_MINUTES:g} minutes)")

    # 7. Build weeks.
    built = {}
    for row in plan.values():
        if row["Kind"] == "Blocks":
            built[row["Release"]] = built.get(row["Release"], 0) + int(val(row, "Count"))
    opened = {}
    for block in blocks.values():
        opened[block["WalkRelease"]] = opened.get(block["WalkRelease"], 0) + 1
    check(built == opened, "the build plan builds every block in the release it opens" + ("" if built == opened else f": plan {built}, blocks {opened}"))
    # Every kit is built by the time its first block opens.
    kit_md, late = ["| Kit | First needed | Blocks it builds | What's new in it |", "| --- | --- | --- | --- |"], []
    users = {kit: [b["WalkRelease"] for b in blocks.values() if b["Kit"] == kit] for kit in KITS}
    for kit in sorted(KITS, key=lambda k: min(map(when, users[k]), default=99)):
        label, words, new = KITS[kit]
        first_use = min(users[kit], key=when, default="Never")
        ready = min((when(r["Release"]) for r in plan.values() if r["Kind"] == "Kit" and words in r["What"].lower()), default=99)
        if ready > when(first_use):
            late.append(label)
        kit_md.append(f"| {label} | {RELEASE_NAMES[first_use]} | {len(users[kit])} | {new} |")
    late += sorted({b["Kit"] for b in blocks.values()} - set(KITS))
    check(not late, "every kit is built by the time its first block opens" + (": not " + ", ".join(late) if late else ""))
    done = [row for row in plan.values() if val(row, "ActualWeeks")]
    pace = sum(val(r, "ActualWeeks") for r in done) / sum(val(r, "Count") * val(r, "WeeksEach") for r in done) if done else 1.0

    def weeks_of(row):
        """What an item took, or its estimate stretched by how far off the finished ones were."""
        return val(row, "ActualWeeks") or val(row, "Count") * val(row, "WeeksEach") * pace

    weeks_md = ["| Slice | New blocks | New kits | Places to go inside | Build weeks | Share of the stage |", "| --- | --- | --- | --- | --- | --- |"]
    total_weeks = 0.0
    for release in RELEASES:
        rows = [row for row in plan.values() if row["Release"] == release]
        if not rows:
            continue
        weeks = sum(map(weeks_of, rows))
        total_weeks += weeks
        kinds = {kind: int(sum(val(r, "Count") for r in rows if r["Kind"] in kind.split("+"))) for kind in ("Blocks", "Kit", "Inside+Set")}
        share = "no dates yet"
        if release in STAGE_MONTHS:
            length = STAGE_MONTHS[release] * WEEKS_PER_MONTH
            share = f"{weeks / length:.0%} of about {length:.0f} weeks"
            line = f"{RELEASE_NAMES[release]}: the town takes {weeks:g} build weeks, {weeks / length:.0%} of the stage (at most {WORLD_SHARE_MAX:.0%})"
            if done and weeks > WORLD_SHARE_MAX * length:
                # Writing down what the work really took must never turn the repository red.
                print(f"  ! {line}. That's your real pace, so cut something: the doc's cut list says what goes first.")
            else:
                check(weeks <= WORLD_SHARE_MAX * length, line)
        weeks_md.append(f"| {RELEASE_NAMES[release]} | {kinds['Blocks'] or 'none'} | {kinds['Kit'] or 'none'} | {kinds['Inside+Set'] or 'none'} | **{weeks:g}** | {share} |")
    launch = sum(weeks_of(r) for r in plan.values() if when(r["Release"]) <= when("Stage4"))
    weeks_md += ["", f"The whole town is about {total_weeks:.0f} build weeks, {launch:g} of them before Early Access. A build week is about 20 hours, as in the [one-room demo plan](../demo/one-room-demo.md)."
                 + (f" So far the work has taken {pace:.2f} times the estimate, and the later slices are scaled by that." if done else "")]
    item_md = []
    for release in RELEASES:
        rows = [row for row in plan.values() if row["Release"] == release]
        if rows:
            weeks = sum(val(r, "Count") * val(r, "WeeksEach") for r in rows)
            item_md += [f"**{RELEASE_NAMES[release]}, {weeks:g} weeks**", "", "| Weeks | What gets built |", "| --- | --- |"]
            item_md += [f"| {val(r, 'Count') * val(r, 'WeeksEach'):g} | {r['What']}{'. ' + r['Notes'] if r['Notes'] else ''} |" for r in rows] + [""]

    # Tables of the town itself.
    block_md = ["| Block | People from | Walk there from | Risk | Residents | Spend a week | Patrols a day | What it's for |", "| --- | --- | --- | --- | --- | --- | --- | --- |"]
    for district_name, district in districts.items():
        agency = "sheriff" if district["PatrolAgency"] == "Sheriff" else "city police"
        block_md.append(f"| **{district['DisplayName']}** ({agency}) | | | | | | | |")
        for block in blocks.values():
            if block["District"] == district_name:
                block_md.append(f"| {block['DisplayName']} | {RELEASE_NAMES[block['Release']]} | {RELEASE_NAMES[block['WalkRelease']]} | {block['RiskZone'].lower()} | "
                                f"{val(block, 'Residents'):,.0f} | {money(spend([block]))} | {block['PatrolsPerDay']} | {block['WhatFor']} |")
    property_md = ["| Property | From | Where | What it costs | What it opens |", "| --- | --- | --- | --- | --- |"]
    for row in properties.values():
        property_md.append(f"| {row['DisplayName']} | {RELEASE_NAMES[row['Release']]} | {blocks[row['Block']]['DisplayName']} | "
                           f"{property_cost(row, unlocks, fronts, bills)} | {row['Unlocks']} |")
    law_md = ["| Place | Where | Outside from | Inside from | What it's for |", "| --- | --- | --- | --- | --- |"]
    for row in places.values():
        if row["Kind"] in ("Police", "Custody", "Court", "Parole"):
            block = blocks.get(row["Block"])
            outside = max(row["Release"], block["WalkRelease"], key=when) if block else row["Release"]
            if row["Name"] == "SheriffSubstation":
                outside = row["EnterRelease"]
            where = block["DisplayName"] if block else {"SheriffSubstation": "County Road 9, west of Kilnside"}.get(row["Name"], "its own map, north-west of town")
            law_md.append(f"| {row['DisplayName']} | {where} | {RELEASE_NAMES[outside]} | "
                          f"{RELEASE_NAMES[row['EnterRelease']]}{', as a set' if block and when(row['EnterRelease']) < when(outside) else ''} | {row['WhatFor']} |")

    draw_town(blocks, places, properties, districts, roads)
    draw_neighborhood(blocks, places, properties, roads)
    draw_halcyon()
    text = DOC_PATH.read_text(encoding="utf-8")
    for key, body in (("blocks", block_md), ("properties", property_md), ("law", law_md), ("demand", demand_md), ("travel", travel_md),
                      ("kits", kit_md), ("weeks", weeks_md), ("items", item_md[:-1])):
        text = replace_block(text, key, "\n".join(body))
    emit(DOC_PATH, text)
    if not CHECK_ONLY:
        print("Drew corvale-map.svg, first-neighborhood.svg and halcyon.svg, and filled the tables in docs/world/README.md")
    elif STALE:
        print("  ✗ Out of date: " + ", ".join(STALE) + "\n    Run python Tools/make-world-map.py and commit what it changes.")
        problems.append("stale")
    if problems:
        print(f"\n{len(problems)} check(s) failed.")
        return 1
    print("\nAll checks passed.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
