#!/usr/bin/env python3
"""Lists the gray-box props for demo versions 2 to 5, and where the fixed ones go in the studio.

    python3 Tools/later-props.py           fill in the two pages again
    python3 Tools/later-props.py --check   only check them, for GitHub

Reads:   SourceArt/asset-log.csv     what each model is, its size, its pivot and its slots
         docs/level/later-props.csv  where each fixed prop goes
Writes:  the tables marked "made by the script" in SourceArt/later-models.md and
         docs/level/later-props.md

It needs nothing but Python. The models themselves come from Tools/make-later-models.py and
Tools/make-visitor-models.py: run those first after changing a model.
"""

import argparse
import csv
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
LOG = ROOT / "SourceArt" / "asset-log.csv"
PLACES = ROOT / "docs" / "level" / "later-props.csv"
LAYOUT = ROOT / "docs" / "level" / "studio-layout.csv"
MODELS_PAGE = ROOT / "SourceArt" / "later-models.md"
PLACES_PAGE = ROOT / "docs" / "level" / "later-props.md"
MAKERS = ("Tools/make-later-models.py", "Tools/make-visitor-models.py")
VERSIONS = (1, 2, 3, 4, 5)

problems = []


def read(path):
    with open(path, newline="", encoding="utf-8") as file:
        return list(csv.DictReader(file))


def table(head, rows):
    lines = ["| " + " | ".join(head) + " |", "| " + " | ".join("---" for _ in head) + " |"]
    return "\n".join(lines + ["| " + " | ".join(cell.replace("|", "/") for cell in row) + " |" for row in rows])


def models(log):
    """Each new model's version, what it's for, and its facts, from its row in the asset log."""
    found = {}
    for row in log:
        if row["Tool"] not in MAKERS:
            continue
        version, _, purpose = row["Notes"].partition(": ")
        size, pivot, slots = re.fullmatch(r"Real size (.*?) cm; pivot: (.*); slots: (.*)", row["Settings"]).groups()
        path = Path(row["File"]).relative_to("SourceArt")
        found[path.stem] = {
            "version": int(version.removeprefix("Version ")), "for": purpose, "path": path, "what": row["Prompt"],
            "size": size.replace(" x ", " × "), "pivot": pivot, "slots": slots,
        }
    return found


def models_tables(found):
    parts = []
    for version in VERSIONS:
        mine = [(name, m) for name, m in found.items() if m["version"] == version]
        if not mine:
            continue
        parts.append(f"### Version {version}: {len(mine)} models")
        order = list(dict.fromkeys(m["for"] for _, m in sorted(mine, key=lambda item: item[1]["for"].lower())))
        rows = [
            [purpose, f"`{m['path'].parent}/{name}`", m["what"], m["size"], m["pivot"]]
            for purpose in order for name, m in mine if m["for"] == purpose
        ]
        parts.append(table(["For", "Model", "What it is", "Size (cm)", "Pivot"], rows))
    return "\n\n".join(parts)


def places_tables(places):
    parts = []
    for version in VERSIONS:
        mine = [row for row in places if row["Version"] == str(version)]
        if not mine:
            continue
        parts.append(f"### Version {version}")
        rows = []
        for row in mine:
            scale = [row["ScaleX"], row["ScaleY"], row["ScaleZ"]]
            note = row["Note"]
            if row["Replaces"]:
                gone = " and ".join(f"`{name.strip()}`" for name in row["Replaces"].split(";"))
                note = f"**Delete {gone} first.** {note}".strip()
            rows.append([
                f"`{row['Name']}`", f"`{row['Asset']}`", f"{row['X']}, {row['Y']}, {row['Z']}", row["Yaw"],
                "" if scale == ["1", "1", "1"] else ", ".join(scale), note,
            ])
        parts.append(table(["Name", "Model", "Location X, Y, Z", "Yaw", "Scale", "Notes"], rows))
    return "\n\n".join(parts)


def check_places(places, log):
    made = {Path(row["File"]).stem: row for row in log if row["File"].endswith(".glb")}
    room = {row["Name"]: row for row in read(LAYOUT)}
    replaced = {name.strip() for row in places for name in row["Replaces"].split(";") if name.strip()}
    seen = set()
    for number, row in enumerate(places, 2):
        spot = f"docs/level/later-props.csv, line {number} ({row['Name']})"
        if row["Asset"] not in made:
            problems.append(f"{spot}: there is no model called {row['Asset']} in SourceArt/asset-log.csv.")
        if row["Version"] not in ("2", "3", "4", "5"):
            problems.append(f"{spot}: Version is {row['Version']!r}. Put 2, 3, 4 or 5.")
        if row["Name"] in seen:
            problems.append(f"{spot}: another row already has this name.")
        seen.add(row["Name"])
        if row["Name"] in room and row["Name"] not in replaced:
            problems.append(f"{spot}: studio-layout.csv already has something with this name.")
        for name in filter(None, (part.strip() for part in row["Replaces"].split(";"))):
            if name not in room:
                problems.append(f"{spot}: it replaces {name}, which isn't in studio-layout.csv.")
        for column in ("X", "Y", "Z", "Yaw", "ScaleX", "ScaleY", "ScaleZ"):
            try:
                float(row[column])
            except (TypeError, ValueError):
                problems.append(f"{spot}: {column} is {row[column]!r}, which isn't a number.")


def fill(page, body, check):
    start, end = "<!-- made by the script: start -->", "<!-- made by the script: end -->"
    old = page.read_text(encoding="utf-8")
    before, middle, after = old.partition(start)[0], start + "\n\n" + body + "\n\n" + end, old.partition(end)[2]
    if start not in old or end not in old:
        problems.append(f"{page.relative_to(ROOT)}: the two lines that mark the script's tables are gone.")
        return
    new = before + middle + after
    if new == old:
        return
    if check:
        problems.append(f"{page.relative_to(ROOT)} is out of date. Run: python3 Tools/later-props.py")
    else:
        page.write_text(new, encoding="utf-8")
        print(f"Filled in {page.relative_to(ROOT)}")


def main():
    parser = argparse.ArgumentParser(description="Fill in the two pages about the props for demo versions 2 to 5.")
    parser.add_argument("--check", action="store_true", help="only check that they match, and write nothing")
    check = parser.parse_args().check
    log, places = read(LOG), read(PLACES)
    check_places(places, log)
    found = models(log)
    fill(MODELS_PAGE, models_tables(found), check)
    fill(PLACES_PAGE, places_tables(places), check)
    for problem in problems:
        print(f"  ✗ {problem}")
    if problems:
        return 1
    print(f"  ✓ {len(found)} models for later versions and {len(places)} places for them, and both pages match.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
