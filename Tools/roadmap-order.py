#!/usr/bin/env python3
"""Add up the roadmap's build weeks, as it is now and as the proposal would have it.

The pieces are in docs/proposals/roadmap-order.csv: what each one is, how many
build weeks it takes and where that number comes from, which stage it's in on the
roadmap today (Now), where the proposal puts it (Proposed), and what has to be
built before it (Needs). Pieces of the town take their weeks from
docs/world/build-plan.csv (TownItems), so the two can't disagree. Weeks is what
a piece takes besides those.

    python3 Tools/roadmap-order.py           checks, and fills the tables in the page
    python3 Tools/roadmap-order.py --check   checks only, and fails if the page is old

It fails when the proposal fills a stage past FULLEST, builds something before what
it needs, or leaves out a piece of the town from before launch.
"""

from __future__ import annotations

import argparse
import csv
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
TABLE = ROOT / "docs" / "proposals" / "roadmap-order.csv"
PAGE = ROOT / "docs" / "proposals" / "roadmap-order.md"
TOWN = ROOT / "docs" / "world" / "build-plan.csv"

WEEKS_PER_MONTH = 52 / 12
FULLEST = 0.85  # a stage keeps about one week in seven for what goes wrong
ORDER = ["Stage2", "Test", "Stage3", "Stage4", "Small1", "Small2", "Small3", "Update1", "Update2", "Update3"]
NAMES = {"Stage2": "Stage 2", "Test": "The deputy test", "Stage3": "Stage 3", "Stage4": "Stage 4",
         "Small1": "Small update 1", "Small2": "Small update 2", "Small3": "Small update 3",
         "Update1": "Update 1", "Update2": "Update 2", "Update3": "Update 3"}
# First and last month of each stage. The proposal does the deputy test inside stage 3.
NOW = {"Stage2": (9, 15), "Test": (15, 16), "Stage3": (16, 26), "Stage4": (26, 38)}
PROPOSED = {"Stage2": (9, 15), "Stage3": (15, 26), "Stage4": (26, 38)}

problems: list[str] = []


def show(weeks: float) -> str:
    return f"{weeks:.1f}".removesuffix(".0")


def load() -> list[dict]:
    with TOWN.open(encoding="utf-8", newline="") as file:
        town = {row["Item"]: row for row in csv.DictReader(file)}
    with TABLE.open(encoding="utf-8", newline="") as file:
        rows = list(csv.DictReader(file))
    used: list[str] = []
    for row in rows:
        weeks = float(row["Weeks"] or 0)
        for item in filter(None, row["TownItems"].split(";")):
            if item not in town:
                problems.append(f"{row['Id']}: {item} isn't in docs/world/build-plan.csv")
                continue
            used.append(item)
            weeks += int(town[item]["Count"]) * float(town[item]["WeeksEach"])
            if town[item]["Release"] != row["Now"]:
                problems.append(f"{row['Id']}: the town builds {item} in {town[item]['Release']}, not {row['Now']}")
        row["Total"] = weeks
        if weeks <= 0:
            problems.append(f"{row['Id']} has no weeks")
        for column in ("Now", "Proposed"):
            if row[column] not in ORDER:
                problems.append(f"{row['Id']}: {column} is {row[column]}, which isn't a stage")
    for item, row in town.items():
        if row["Release"].startswith("Stage") and used.count(item) != 1:
            problems.append(f"The town's {item} is in the table {used.count(item)} times, not once")
    return rows


def check_order(rows: list[dict]) -> None:
    place = {row["Id"]: (ORDER.index(row["Proposed"]), number) for number, row in enumerate(rows)}
    if len(place) != len(rows):
        problems.append("Two pieces have the same Id")
    for row in rows:
        for need in filter(None, row["Needs"].split(";")):
            if need not in place:
                problems.append(f"{row['Id']} needs {need}, which isn't in the table")
            elif place[need] >= place[row["Id"]]:
                problems.append(f"{row['Id']} is built before {need}, which it needs")


def fill(rows: list[dict], column: str, months: dict) -> list[tuple]:
    result = []
    for stage, (first, last) in months.items():
        planned = sum(row["Total"] for row in rows if row[column] == stage)
        result.append((stage, first, last, planned, (last - first) * WEEKS_PER_MONTH))
    return result


def month_after(rows: list[dict], column: str, last_id: str = "") -> float:
    """The month a piece is done, working down the list and keeping the spare weeks. Without a
    piece, the month everything before launch is."""
    listed = sorted((row for row in rows if row[column] in ORDER[:ORDER.index("Small1")]), key=lambda row: ORDER.index(row[column]))
    weeks = 0.0
    for row in listed:
        weeks += row["Total"]
        if row["Id"] == last_id:
            break
    return 9 + weeks / FULLEST / WEEKS_PER_MONTH


def stage_table(stages: list[tuple]) -> str:
    lines = ["| | Months | Weeks there are | Weeks planned | How full |", "| --- | --- | --- | --- | --- |"]
    for stage, first, last, planned, there in stages:
        lines.append(f"| {NAMES[stage]} | {first} to {last} | {there:.0f} | {show(planned)} | {planned / there:.0%} |")
    planned, there = sum(s[3] for s in stages), sum(s[4] for s in stages)
    lines.append(f"| **Until Early Access** | 9 to 38 | **{there:.0f}** | **{show(planned)}** | **{planned / there:.0%}** |")
    return "\n".join(lines)


def piece_table(rows: list[dict], stages: list[str]) -> str:
    lines = ["| Where | What | Weeks | Now in |", "| --- | --- | --- | --- |"]
    for stage in stages:
        for row in (row for row in rows if row["Proposed"] == stage):
            before = "the same" if row["Now"] == stage else NAMES[row["Now"]].replace("The deputy", "the deputy")
            mark = "*" if row["Source"] == "guess" else ""
            lines.append(f"| {NAMES[stage]} | {row['Piece']} | {show(row['Total'])}{mark} | {before} |")
    return "\n".join(lines)


def main() -> int:
    parser = argparse.ArgumentParser(description="Add up the roadmap's build weeks, as it is now and as proposed.")
    parser.add_argument("--check", action="store_true", help="write nothing, and fail if the page is old")
    options = parser.parse_args()
    rows = load()
    check_order(rows)
    now, proposed = fill(rows, "Now", NOW), fill(rows, "Proposed", PROPOSED)
    for stage, _, _, planned, there in proposed:
        if planned > there * FULLEST + 0.001:
            problems.append(f"{NAMES[stage]} would hold {show(planned)} weeks, more than {there * FULLEST:.1f}")
    before = [row for row in rows if row["Now"] in NOW]
    guessed = sum(row["Total"] for row in before if row["Source"] == "guess")
    print(f"Before launch now: {show(sum(r['Total'] for r in before))} weeks, {show(guessed)} of them guessed here")
    halved = {row["Id"]: row["Total"] / (2 if row["Source"] == "guess" else 1) for row in rows}
    crowded = sum(halved[row["Id"]] for row in rows if row["Now"] == "Stage3")
    print(f"Stage 3 now, if every guess here were half the size: {crowded / (10 * WEEKS_PER_MONTH):.0%} full")
    print(f"Moved after launch: {show(sum(r['Total'] for r in before if r['Proposed'] not in PROPOSED))} weeks")
    print(f"Launch: month {month_after(rows, 'Now'):.0f} in today's order, {month_after(rows, 'Proposed'):.0f} proposed")
    for piece in ("FirstDemo", "Raid", "Deputy", "V3", "OnFoot", "Coop"):
        print(f"{piece} done: month {month_after(rows, 'Now', piece):.1f} in today's order, {month_after(rows, 'Proposed', piece):.1f} proposed")
    for stage in ("Small1", "Small2", "Small3", "Update1"):
        print(f"{NAMES[stage]}: {show(sum(r['Total'] for r in rows if r['Proposed'] == stage))} weeks")

    parts = {"now": stage_table(now), "proposed": stage_table(proposed), "before": piece_table(rows, list(PROPOSED)),
             "after": piece_table(rows, ["Small1", "Small2", "Small3", "Update1", "Update2", "Update3"])}
    old = PAGE.read_text(encoding="utf-8")
    new = old
    for key, body in parts.items():
        pattern = re.compile(rf"(<!-- BEGIN GENERATED: {key} -->\n).*?(<!-- END GENERATED: {key} -->)", re.S)
        if not pattern.search(new):
            problems.append(f"The page has no place for the table '{key}'")
        new = pattern.sub(lambda match: match[1] + body + "\n" + match[2], new)
    if options.check:
        if new != old:
            problems.append("The page's tables are old. Run: python3 Tools/roadmap-order.py")
    elif new != old:
        PAGE.write_text(new, encoding="utf-8")
    for problem in problems:
        print(f"  ✗ {problem}")
    if not problems:
        print("  ✓ Every stage fits, nothing comes before what it needs, and all of the town before launch is in it")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
