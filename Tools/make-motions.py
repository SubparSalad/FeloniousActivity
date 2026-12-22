#!/usr/bin/env python3
"""Make version one's motions from code, for free.

A motion is a small table of keyframes: a time in seconds, and a number that says
how far along the move is at that moment. Unreal imports each one as a curve, and
a Timeline in a Blueprint plays it on a door, a phone, a watering can or a visitor.
docs/animation/README.md lists every motion version one needs and says how.

Every motion uses the same scale, so they all work the same way in a Blueprint:

- "go" motions run from 0 (where it was) to 1 (where it's going).
- "return" motions start at 0, do their thing and come back to 0.
- "loop" motions end where they start, so they can repeat without a jump.

Some pass 1 for a moment and settle, the way real things do. A door never does:
it would go through its frame or its chain.

The Blueprint decides how far 1 is: 8.4 degrees for the door on its chain, 3 for
the phone. That way one file works for a big move and a small one.

The times come from the sounds. A door that hits its chain has to do it on the
clank, so each motion that has a sound is timed to that sound's own recipe in
Tools/make-placeholder-sounds.py, and the knocks are read straight from it.

Run it from the repository root (it works in fish too):

    python Tools/make-motions.py            writes the motions, their picture and the asset log
    python Tools/make-motions.py --check    says whether the files still match this script

It writes .csv files under SourceArt/, in folders that match
Content/FeloniousActivity/, and docs/animation/motions.svg, a picture of every
curve to compare with what Unreal shows. The files have no heading line on
purpose: Unreal would read it as a keyframe. Only the Python standard library is used.
"""

from __future__ import annotations

import argparse
import ast
import csv
import io
import math
import re
import sys
from dataclasses import dataclass, field
from html import escape
from pathlib import Path
from typing import Callable

RECIPE_VERSION = "1"
RECIPE_DATE = "2026-12-22"
TOOL_NAME = "Tools/make-motions.py"
KEYS_PER_SECOND = 60          # Unreal joins the keys with straight lines, so there are plenty of them
CLOSE_ENOUGH = 0.002          # a key is left out when the line without it is this close

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "SourceArt"
LOG = OUT / "asset-log.csv"
PICTURE = ROOT / "docs/animation/motions.svg"
SOUND_SCRIPT = ROOT / "Tools/make-placeholder-sounds.py"
LOG_FIELDS = ["File", "Kind", "Tool", "Model", "Prompt", "Settings", "Date", "Plan", "GenerationId", "Status", "Notes"]


# ---------------------------------------------------------------------------
# Building blocks. Each takes a time in seconds and gives back a number.
# ---------------------------------------------------------------------------

def clamp(x: float) -> float:
    return min(1.0, max(0.0, x))


def smooth(x: float) -> float:
    """0 to 1 with a soft start and a soft stop."""
    x = clamp(x)
    return x * x * (3 - 2 * x)


def reach(x: float) -> float:
    """0 to 1 the way a person's hand travels: the path with the least jerk (Flash and Hogan, 1985)."""
    x = clamp(x)
    return x ** 3 * (10 - 15 * x + 6 * x * x)


def bounces(t: float, hops: list[tuple[float, float]]) -> float:
    """How far something has bounced away, after hitting at t = 0. Each hop is (seconds, height)."""
    for seconds, height in hops:
        if t < seconds:
            u = t / seconds
            return height * 4 * u * (1 - u)
        t -= seconds
    return 0.0


def wobble(t: float, per_second: float, fade: float) -> float:
    """A spring let go: 1 at the start, swinging through 0, and gone after about 4 fades."""
    return math.exp(-t / fade) * math.cos(2 * math.pi * per_second * t) if t >= 0 else 0.0


def between(t: float, points: list[tuple[float, float]]) -> float:
    """Smooth moves from one pose to the next: (time, value) pairs."""
    if t <= points[0][0]:
        return points[0][1]
    for (t0, v0), (t1, v1) in zip(points, points[1:]):
        if t <= t1:
            return v0 + (v1 - v0) * smooth((t - t0) / (t1 - t0))
    return points[-1][1]


def run_up(shape: Callable[[float], float], seconds: float) -> Callable[[float], float]:
    """Turn a speed into a distance: 0 to 1, moving fastest where the speed is highest."""
    steps = 2000
    total, sums = 0.0, [0.0]
    for i in range(steps):
        total += max(0.0, shape((i + 0.5) / steps * seconds))
        sums.append(total)

    def distance(t: float) -> float:
        place = clamp(t / seconds) * steps
        i = min(steps - 1, int(place))
        return (sums[i] + (sums[i + 1] - sums[i]) * (place - i)) / total
    return distance


# ---------------------------------------------------------------------------
# The motions
# ---------------------------------------------------------------------------

@dataclass
class Motion:
    name: str
    folder: str
    week: str                 # the build week that needs it
    kind: str                 # "go", "return" or "loop"
    seconds: float
    shape: Callable[[float], float]
    what: str                 # what moves, and how far 1 is
    sound: str = ""           # the sound it's timed to
    sound_at: float = 0.0     # start the sound this long after the motion starts
    hits: list[float] = field(default_factory=list)   # moments that must land on the sound, in motion time

    @property
    def path(self) -> str:
        return f"{self.folder}/{self.name}.csv"


def knock_times() -> dict[str, list[tuple[float, float]]]:
    """Every regular's knock, as (seconds, strength), read from the sound script so the two can't drift apart."""
    tree = ast.parse(SOUND_SCRIPT.read_text(encoding="utf-8"))
    for node in tree.body:
        if isinstance(node, ast.Assign) and any(getattr(t, "id", "") == "KNOCKS" for t in node.targets):
            return {who: style["hits"] for who, style in ast.literal_eval(node.value).items()}
    raise SystemExit(f"{SOUND_SCRIPT.name} has no KNOCKS table any more. The knock motions are timed from it.")


def door_to_chain(t: float) -> float:
    # Yanked open, then stopped dead by the chain: it can bounce back, never past it.
    taut = 0.11
    return (t / taut) ** 1.6 if t < taut else 1 - bounces(t - taut, [(0.17, 0.2), (0.1, 0.06), (0.05, 0.015)])


def door_shut(t: float) -> float:
    # Pushed, so it's fastest when it meets the frame. The latch gives a hair, then holds.
    shut = 0.3
    return (t / shut) ** 1.8 if t < shut else 1 - bounces(t - shut, [(0.07, 0.03)])


def closet_open(t: float) -> float:
    # The same speed the long creak is made with, then a bump against the stop.
    stop = 1.26
    swing = run_up(lambda x: math.sin(math.pi * clamp(x / 1.25)) ** 0.8, 1.25)
    return swing(t - 0.01) if t < stop else 1 - bounces(t - stop, [(0.14, 0.018), (0.08, 0.005)])


def closet_creak(t: float) -> float:
    # A dry hinge doesn't glide: it catches twice on the way.
    catches = [(0.2, 0.035), (0.37, 0.045)]
    creep = run_up(lambda x: math.sin(math.pi * clamp(x / 0.55)) ** 0.8
                   * (1 - sum(0.95 * math.exp(-((x - at) / width) ** 2) for at, width in catches)), 0.55)
    return creep(t - 0.01)


KNUCKLES = 0.02               # seconds the door takes to give under a knock: too short to hear as late


def knock(hits: list[tuple[float, float]]) -> Callable[[float], float]:
    # A knock from the hall pushes the door a hair into the room. The latch pulls it back and it
    # rattles, so it only ever moves inward. The last hit shakes it longest.
    def shape(t: float) -> float:
        t -= KNUCKLES
        push = 0.0
        for i, (at, strength) in enumerate(hits):
            if t < at:
                continue
            fade = 0.075 if i == len(hits) - 1 else 0.04
            push = max(push, strength * math.exp(-(t - at) / fade) * abs(math.cos(2 * math.pi * 11 * (t - at))))
        rise = max((strength * clamp(1 - (at - t) / KNUCKLES) for at, strength in hits if t < at), default=0.0)
        return max(push, rise)
    return shape


def to_hand(t: float) -> float:
    # Fast at first, a touch too far, then settled.
    u, over = clamp(t / 0.2) - 1, 0.9
    return 1 + (over + 1) * u ** 3 + over * u ** 2


def soil_pour(t: float) -> float:
    # Tip, hold with a slightly unsteady hand while the soil runs, two shakes, and back upright.
    tip = between(t, [(0.0, 0.0), (0.25, 0.9), (1.3, 1.0), (1.72, 1.0), (2.0, 0.0)])
    unsteady = 0.025 * math.sin(2 * math.pi * 1.7 * t) * smooth((t - 0.25) / 0.2) * smooth((1.4 - t) / 0.2)
    shakes = sum(0.16 * math.exp(-((t - at) / 0.03) ** 2) for at in (1.49, 1.66))
    return tip + unsteady + shakes


def soil_slump(t: float) -> float:
    # It hangs for a moment, goes, squashes a little too far and settles. The thump is where it lands.
    land = 0.13
    return (t / land) ** 2.2 if t < land else 1 + 0.18 * math.sin(2 * math.pi * 2.6 * (t - land)) * math.exp(-(t - land) / 0.13)


def packet_rattle(t: float) -> float:
    # Three little jolts, each moving it on: the seeds rattle at every one.
    steps = [(0.04, 0.42), (0.21, 0.33), (0.33, 0.25)]
    return sum(size * (1 - wobble(t - at, 13, 0.035)) for at, size in steps if t >= at)


def seed_pat(t: float) -> float:
    # Press the seed in, lift, and a lighter pat to cover it.
    return between(t, [(0.0, 0.0), (0.12, 1.0), (0.21, 0.35), (0.3, 0.75), (0.5, 0.0)])


def sprout(t: float) -> float:
    # The soil cracks three times and the seedling gains a little at each, then stretches out.
    return between(t, [(0.0, 0.0), (0.04, 0.16), (0.07, 0.2), (0.11, 0.42), (0.15, 0.47),
                       (0.2, 0.68), (0.26, 0.72), (0.5, 1.06), (0.7, 1.0)])


def lamp_notch(t: float) -> float:
    # The chain slides over the hook, the link seats, and the lamp's weight bounces on it.
    seat = 0.08
    return smooth(t / seat) if t < seat else 1 + 0.12 * math.sin(2 * math.pi * 6 * (t - seat)) * math.exp(-(t - seat) / 0.08)


def lamp_sway(t: float) -> float:
    # A lamp on a meter of chain swings about once every 1.8 seconds, a little less each time.
    return 1.25 * math.sin(2 * math.pi * t / 1.8) * math.exp(-t / 1.3) * smooth((5.4 - t) / 1.8)


def snip(t: float) -> float:
    return between(t, [(0.0, 0.0), (0.062, 1.0), (0.1, 1.0), (0.24, 0.0)])


FALL_8_CM = math.sqrt(2 * 8 / 981)          # seconds for something let go 8 cm up to land
FALL_99_CM = math.sqrt(2 * 99 / 981)        # the can's spout hangs past the table's end, 99 cm up


def bud_drop(t: float) -> float:
    if t < FALL_8_CM:
        return (t / FALL_8_CM) ** 2
    # Real bounces: a hop a tenth as high lasts 2 x the square root of a tenth as long.
    return 1 - bounces(t - FALL_8_CM, [(2 * FALL_8_CM * math.sqrt(h), h) for h in (0.1, 0.02)])


def scale_settle(t: float) -> float:
    # A cheap scale runs past the weight and hunts for it before the number stands still.
    return 1 - wobble(t, 2.6, 0.15) if t < 0.72 else 1.0


def phone_buzz(t: float) -> float:
    # Two buzzes. The motor's real 182 turns a second is far too fast to see, so this is 12.
    strength = 0.0
    for start, length in ((0.02, 0.41), (0.68, 0.41)):
        local = t - start
        strength = max(strength, min(clamp(local / 0.045), clamp(1 - (local - length) / 0.08)))
    uneven = 0.85 + 0.15 * math.sin(2 * math.pi * 3.1 * t)
    return strength * uneven * math.sin(2 * math.pi * 12 * (t - 0.02))


def step(t: float) -> float:
    return math.sin(math.pi * t / 0.5) ** 2


def idle(t: float) -> float:
    # Slow looks one way, then the other, never quite the same twice in a loop.
    turn = 2 * math.pi * t / 8
    return 0.62 * math.sin(turn) + 0.3 * math.sin(2 * turn) - 0.16 * math.sin(3 * turn)


def nod(t: float) -> float:
    return between(t, [(0.0, 0.0), (0.09, -0.12), (0.25, 1.0), (0.42, 0.15), (0.52, 0.3), (0.7, 0.0)])


def head_shake(t: float) -> float:
    return between(t, [(0.0, 0.0), (0.18, 1.0), (0.44, -0.9), (0.68, 0.55), (0.95, 0.0)])


def catalog() -> list[Motion]:
    studio, growing, products, economy, player = (
        "Environment/Studio", "Growing", "Products", "Economy", "Characters/Player")
    motions = [
        Motion("Curve_FrontDoor_ToChain", studio, "2", "go", 0.45, door_to_chain,
               "The front door yanked open until the chain stops it. 1 is the chain's angle, 8.4 degrees",
               "SW_DoorChain_Clank", hits=[0.11]),
        Motion("Curve_FrontDoor_Shut", studio, "2", "go", 0.4, door_shut,
               "The front door pushed shut. 1 is shut", "SW_FrontDoor_Close", hits=[0.3]),
        Motion("Curve_ClosetDoor_Swing", studio, "2", "go", 1.5, closet_open,
               "The closet door through its whole swing, to a bump at the end. 1 is where it's going",
               "SW_ClosetCreak_Long", hits=[1.26]),
        Motion("Curve_ClosetDoor_Creak", studio, "2", "go", 0.6, closet_creak,
               "The nudge: the closet door creaks a little wider on its own. 1 is 3 degrees more, about 5 cm at the handle",
               "SW_ClosetCreak_Short"),
        Motion("Curve_Item_ToHand", player, "3", "go", 0.2, to_hand,
               "Anything picked up, from where it was to the hand. Backwards, it's putting it down. 1 is in the hand"),
        Motion("Curve_SoilBag_Pour", growing, "5", "return", 2.0, soil_pour,
               "The soil bag tipped over the pot, held, shaken twice and set upright. 1 is 60 degrees of tip",
               "SW_SoilPour", hits=[1.49, 1.66]),
        Motion("Curve_SoilBag_Slump", growing, "5", "go", 0.8, soil_slump,
               "The nudge: the soil bag slumps on its shelf. 1 is 6 degrees of lean", "SW_SoilBagSlump", 0.11, [0.13]),
        Motion("Curve_SeedPacket_Rattle", growing, "5", "go", 0.6, packet_rattle,
               "The nudge: the seed packet jolts along the shelf three times. 1 is 10 degrees of turn and 2 cm of slide",
               "SW_SeedPacketRattle", hits=[0.04, 0.21, 0.33]),
        Motion("Curve_Seed_Pat", growing, "5", "return", 0.5, seed_pat,
               "The seed pressed in, then patted over. 1 is 3 cm down", "SW_SeedPat_01", 0.1, [0.12, 0.3]),
        Motion("Curve_Sprout_PushUp", growing, "6", "go", 0.7, sprout,
               "The seedling cracking up through the soil. 1 is the size the plant says it is", "SW_SproutCrack", hits=[0.04]),
        Motion("Curve_WateringCan_Tilt", growing, "8", "go", 0.2, lambda t: smooth(t / 0.2),
               "The watering can tipped to pour. Backwards, it's tipped back. 1 is 45 degrees of tip",
               "SW_PourWater_Start", 0.16),
        Motion("Curve_Drip_Fall", growing, "8", "go", round(FALL_99_CM, 4), lambda t: (t / FALL_99_CM) ** 2,
               "One drop falling 99 cm, from the can's spout past the table's end to the floor. 1 is where it lands",
               "SW_CanDrip", round(FALL_99_CM, 2) - 0.01, [round(FALL_99_CM, 4)]),
        Motion("Curve_Lamp_Notch", growing, "9", "go", 0.5, lamp_notch,
               "The grow lamp moved a notch, bouncing on its chain as it settles. 1 is the new height",
               "SW_LampChain_Notch_01", hits=[0.08]),
        Motion("Curve_Lamp_Sway", growing, "9", "return", 5.4, lamp_sway,
               "The grow lamp swinging to a stop after it's moved. 1 is 1.5 degrees"),
        Motion("Curve_Scissors_Snip", growing, "10", "return", 0.24, snip,
               "The trimming scissors closing and springing open. 1 is shut", "SW_Snip_01", hits=[0.062]),
        Motion("Curve_Bud_Drop", products, "11", "go", 0.26, bud_drop,
               "A bud let go 8 cm above the scale's pan, with two small bounces. 1 is on the pan",
               "SW_Scale_Tap_01", round(FALL_8_CM, 2), [round(FALL_8_CM, 4)]),
        Motion("Curve_Scale_Settle", products, "11", "go", 0.75, scale_settle,
               "The scale's number hunting for the weight. 0 is the old reading and 1 the new one"),
        Motion("Curve_Phone_Buzz", "UI", "14", "return", 1.2, phone_buzz,
               "The phone rattling on the table, two buzzes. 1 is 3 degrees of turn", "SW_PhoneBuzz_01", hits=[0.04, 0.69]),
    ]
    for who, hits in knock_times().items():
        motions.append(Motion(
            f"Curve_FrontDoor_Knock_{who}", studio, "15", "return", round(hits[-1][0] + 0.55, 3), knock(hits),
            ("Anybody else's knock" if who == "Generic" else f"{who}'s knock")
            + ", shaking the front door in its frame. 1 is 0.8 degrees into the room",
            f"SW_Knock_{who}_01", hits=[round(at + KNUCKLES, 4) for at, _ in hits]))
    motions += [
        Motion("Curve_HandOver_Reach", economy, "15", "go", 0.45, lambda t: reach(t / 0.45),
               "A hand reaching through the gap. Backwards, it's pulling back. 1 is Spot_Handover",
               "SW_CashTake_01", 0.3),
        Motion("Curve_Visitor_Step", economy, "15", "loop", 0.5, step,
               "The bob of one walking step, for somebody covering 140 cm a second. 1 is 3 cm up"),
        Motion("Curve_Visitor_Idle", economy, "15", "loop", 8.0, idle,
               "A visitor waiting at the gap: slow looks to each side. 1 is 12 degrees of head turn"),
        Motion("Curve_Visitor_Nod", economy, "15", "return", 0.7, nod, "A visitor saying yes. 1 is 14 degrees, chin down"),
        Motion("Curve_Visitor_HeadShake", economy, "15", "return", 0.95, head_shake,
               "A visitor saying no. 1 is 20 degrees of head turn"),
    ]
    return motions


# ---------------------------------------------------------------------------
# Keyframes
# ---------------------------------------------------------------------------

def keys(motion: Motion) -> list[tuple[float, float]]:
    """The motion as keyframes: 60 a second, plus one on every hit, less the ones a straight line replaces."""
    count = int(motion.seconds * KEYS_PER_SECOND)
    times = {round(i / KEYS_PER_SECOND, 4) for i in range(count + 1)} | {round(h, 4) for h in motion.hits}
    times = sorted(t for t in times if t < motion.seconds - 0.004) + [round(motion.seconds, 4)]
    points = [(t, motion.shape(t)) for t in times]
    end = {"go": 1.0, "return": 0.0, "loop": points[0][1]}[motion.kind]
    if abs(points[-1][1] - end) > 0.02:
        raise SystemExit(f"{motion.name} ends at {points[-1][1]:.3f}, not {end:g}. That's a bug in its recipe.")
    points[-1] = (points[-1][0], end)
    kept = [0]
    hits = {round(h, 4) for h in motion.hits}
    for i in range(1, len(points) - 1):
        (t0, v0), (t1, v1) = points[kept[-1]], points[i + 1]
        straight = all(abs(v - (v0 + (v1 - v0) * (t - t0) / (t1 - t0))) < CLOSE_ENOUGH
                       for t, v in points[kept[-1] + 1:i + 1])
        if not straight or points[i][0] in hits:
            kept.append(i)
    kept.append(len(points) - 1)
    return [(points[i][0], round(points[i][1], 4) + 0.0) for i in kept]


def as_csv(points: list[tuple[float, float]]) -> str:
    return "".join(f"{t:g},{v:g}\n" for t, v in points)


# ---------------------------------------------------------------------------
# The picture: every curve, drawn the way Unreal's curve editor shows it
# ---------------------------------------------------------------------------

def draw(motions: list[Motion]) -> str:
    across, wide, tall, top = 3, 380, 214, 92
    rows = math.ceil(len(motions) / across)
    width, height = across * wide + 40, rows * tall + top + 20
    left, plot_w, plot_y, plot_h = 34, wide - 62, 62, 108
    out = [
        f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {width} {height}" width="{width}" height="{height}" '
        'font-family="Noto Sans, Segoe UI, Helvetica, Arial, sans-serif">',
        f'<rect width="{width}" height="{height}" fill="#14161b"/>',
        '<text x="32" y="38" fill="#f2f3f5" font-size="21" font-weight="600">Version one\'s motions</text>',
        '<text x="32" y="64" fill="#a9b0bc" font-size="14">Time runs to the right. 0 is where it started, 1 is '
        'where it\'s going. An orange line is a moment that has to land on its sound.</text>',
    ]
    for n, motion in enumerate(motions):
        points = keys(motion)
        x0, y0 = 20 + (n % across) * wide, top + (n // across) * tall
        low, high = min(0.0, min(v for _, v in points)), max(1.0, max(v for _, v in points))

        def x(t: float) -> float:
            return x0 + left + plot_w * t / motion.seconds

        def y(v: float) -> float:
            return y0 + plot_y + plot_h * (high - v) / (high - low)

        out.append(f'<rect x="{x0 + 6}" y="{y0 + 6}" width="{wide - 12}" height="{tall - 12}" rx="8" fill="#1d2027"/>')
        out.append(f'<text x="{x0 + 18}" y="{y0 + 28}" fill="#f2f3f5" font-size="14" font-weight="600">{escape(motion.name)}</text>')
        out.append(f'<text x="{x0 + 18}" y="{y0 + 46}" fill="#a9b0bc" font-size="12">Week {motion.week} · '
                   f'{motion.kind} · {motion.seconds:.3g} s</text>')
        for v in (0, 1):
            out.append(f'<line x1="{x0 + left}" x2="{x0 + left + plot_w}" y1="{y(v):.1f}" y2="{y(v):.1f}" stroke="#3a404c"/>')
            out.append(f'<text x="{x0 + left - 7}" y="{y(v) + 4:.1f}" fill="#a9b0bc" font-size="12" text-anchor="end">{v}</text>')
        for hit in motion.hits:
            out.append(f'<line x1="{x(hit):.1f}" x2="{x(hit):.1f}" y1="{y0 + plot_y - 4}" y2="{y0 + plot_y + plot_h + 4}" '
                       'stroke="#f59e42" stroke-width="1.5" stroke-dasharray="3 3"/>')
        line = " ".join(f"{x(t):.1f},{y(v):.1f}" for t, v in points)
        out.append(f'<polyline points="{line}" fill="none" stroke="#7cc4ff" stroke-width="2" stroke-linejoin="round"/>')
        if motion.sound:
            late = f", {motion.sound_at:g} s in" if motion.sound_at else ""
            out.append(f'<text x="{x0 + 18}" y="{y0 + tall - 16}" fill="#a9b0bc" font-size="12">{escape(motion.sound)}{late}</text>')
    out.append("</svg>")
    return "\n".join(out) + "\n"


# ---------------------------------------------------------------------------
# Writing and checking
# ---------------------------------------------------------------------------

def log_rows(motions: list[Motion]) -> list[dict]:
    return [{
        "File": f"SourceArt/{m.path}",
        "Kind": "Motion (loop)" if m.kind == "loop" else "Motion",
        "Tool": TOOL_NAME,
        "Model": "Keyframes worked out in code, no AI service",
        "Prompt": m.what,
        "Settings": f"{m.kind}, {m.seconds:.3g} s, {len(keys(m))} keys, no heading line"
                    + (f"; timed to {m.sound}" + (f", started {m.sound_at:g} s in" if m.sound_at else "") if m.sound else ""),
        "Date": RECIPE_DATE,
        "Plan": "Free",
        "GenerationId": f"recipe {RECIPE_VERSION}",
        "Status": "Gray box",
        "Notes": f"Build week {m.week}",
    } for m in motions]


def new_log(motions: list[Motion]) -> str:
    """The asset log with this script's rows replaced and everyone else's kept."""
    with LOG.open(newline="", encoding="utf-8") as f:
        others = [row for row in csv.DictReader(f) if row.get("Tool") != TOOL_NAME]
    text = io.StringIO()
    writer = csv.DictWriter(text, fieldnames=LOG_FIELDS, lineterminator="\n")
    writer.writeheader()
    writer.writerows({k: row.get(k, "") for k in LOG_FIELDS}
                     for row in sorted(others + log_rows(motions), key=lambda r: r["File"]))
    return text.getvalue()


def files(motions: list[Motion]) -> dict[Path, str]:
    made = {OUT / m.path: as_csv(keys(m)) for m in motions}
    made[PICTURE] = draw(motions)
    made[LOG] = new_log(motions)
    return made


def check(motions: list[Motion]) -> list[str]:
    """What no longer matches this script."""
    wrong = []
    for path, text in files(motions).items():
        name = path.relative_to(ROOT)
        if not path.is_file():
            wrong.append(f"{name} is missing.")
        elif path.read_text(encoding="utf-8") != text:
            wrong.append(f"{name} isn't what the script makes.")
    known = {OUT / m.path for m in motions}
    wrong += [f"{path.relative_to(ROOT)} isn't made by the script any more. Delete it."
              for path in sorted(OUT.rglob("Curve_*.csv")) if path not in known]
    return wrong


def main() -> None:
    parser = argparse.ArgumentParser(description="Make version one's motions from code.")
    parser.add_argument("--check", action="store_true", help="only say whether the files match this script")
    arguments = parser.parse_args()
    motions = catalog()
    if arguments.check:
        wrong = check(motions)
        for line in wrong:
            print(f"  ✗ {line}")
        if wrong:
            sys.exit("Run python3 Tools/make-motions.py and commit what it changes.")
        print(f"All {len(motions)} motions match the script.")
        return
    for path, text in files(motions).items():
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text, encoding="utf-8")
    print(f"{'File':52} {'Week':>4} {'Kind':6} {'Length':>7} {'Keys':>5}  Sound")
    for m in motions:
        print(f"{m.path:52} {m.week:>4} {m.kind:6} {m.seconds:6.2f}s {len(keys(m)):5d}  {m.sound}")
    print(f"\nWrote {len(motions)} motions under SourceArt/, {PICTURE.relative_to(ROOT)} and SourceArt/asset-log.csv.")


if __name__ == "__main__":
    main()
