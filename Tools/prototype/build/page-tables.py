#!/usr/bin/env python3
"""Copies the tables the browser prototype reads into a new folder, laid out as in the repository.

A phone downloads every one of them before the game opens, so what the page never reads stays out:

- Tables that its code doesn't name. The compiler notes which files each of the page's programs
  is made from (the .d files beside what it compiled), so a table the code starts to read comes
  along by itself.
- The rows of later versions and other slices in the tables of Data, which the game would
  skip (PresetRows::InPlay), except in the few tables that a loader reads whole (KEEP_EVERY_ROW).
- What's written for whoever edits a table, in its Note or Notes column. The column stays, empty:
  no code asks what it says, and Tools/test-prototype.sh would show it if some did.

Should a table be missing all the same, the page says which one and doesn't start. And
Tools/test-prototype.sh holds every answer of the page against a program for this PC that
reads the repository's own tables.

Usage: python3 page-tables.py <new folder> <folder with the compiled files>
"""

import csv
import io
import re
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parents[3]
# Tables that keep every row. Their loaders read rows of later versions too (the crafting ones, and the customers and
# package sizes it copies), ask for one by name before looking at its version (the trust rules' only row), or the
# playtest report lists every name in them (Walk.h: the customers, packages, strains and bills).
# A table that joins them is one more that a phone downloads rows of for nothing.
KEEP_EVERY_ROW = ("DT_Bills", "DT_CraftItems", "DT_Customers", "DT_Equipment", "DT_PackageSizes", "DT_PlantStrains",
                  "DT_RecipeSteps", "DT_Recipes", "DT_TrustRules")
NOTES = ("Note", "Notes")  # columns for whoever edits the table
# What the page plays beyond its presets' own slices: the loose seeds and what Plumber says about them
# (World.h, BreedingScenes; docs/proposals/your-own-cross.md, steps P1 and P2).
PAGE_SLICES = {"Breeding"}
PAGE_SCENES = {"Plumber_JarSeeds", "Plumber_Seeds", "Plumber_Male"}
PAGE_SITUATIONS = {"Summary_Seeded"}  # DT_Barks, World.h's SeededSituation


def presets():
    """The rows of DT_GameRules that the page plays, as Presets in World.h names them."""
    names = re.findall(r'"(\w+)"', re.search(r"Presets\[\] = \{(.*?)\}", (REPO / "Tools/prototype/core/World.h").read_text()).group(1))
    with open(REPO / "Data/Core/DT_GameRules.csv", newline="") as table:
        return [row for row in csv.DictReader(table) if row["Name"] in names]


def code(compiled):
    """The files of ours that the page is made from, and the list of numbers it has sliders for."""
    files = {*(REPO / "Tools/prototype/core").glob("*.js"), REPO / "Tools/balance/levers.csv"}
    for note in compiled.glob("*.d"):
        # As make reads it: "Game.o: /a/Game.cpp \", one file after another, a space in a name as "\ ".
        names = note.read_text().replace("\\\n", " ").split(": ", 1)[1]
        files.update(Path(name.replace("\\ ", " ")) for name in re.split(r"(?<!\\)\s+", names.strip()))
    return files


def in_play(text, played):
    """A table without the rows that none of these presets has in play, by PresetRows::InPlay's rule."""
    version = max(int(preset["DemoVersion"]) for preset in played)
    slices = {name.strip() for preset in played for name in preset["Slices"].split("+")} - {""}
    slices |= PAGE_SLICES
    header, *rows = text.splitlines(keepends=True)
    columns = next(csv.reader([header]))
    if "Version" not in columns:
        return text

    def kept(row):
        cells = dict(zip(columns, next(csv.reader([row]), [])))
        return int(cells.get("Version") or 0) <= version or cells.get("Slice") in slices or cells.get("Scene") in PAGE_SCENES or cells.get("Situation") in PAGE_SITUATIONS

    return header + "".join(row for row in rows if kept(row))


def without_notes(text):
    """A table with its notes blanked. One without notes is left byte for byte."""
    rows = list(csv.reader(io.StringIO(text, newline="")))
    at = [index for index, name in enumerate(rows[0] if rows else []) if name in NOTES]
    if not at:
        return text
    for row in rows[1:]:
        for index in at:
            if index < len(row):
                row[index] = ""
    out = io.StringIO(newline="")
    csv.writer(out, lineterminator="\n").writerows(rows)
    return out.getvalue()


def main(folder, compiled):
    named = set(re.findall(r"\bDT_\w+|[\w-]+(?=\.csv)", "\n".join(path.read_text() for path in code(compiled))))
    played = presets()
    for part in ("Data", "Tools/prototype", "Tools/playtest", "Tools/balance"):
        for table in sorted((REPO / part).rglob("*.csv")):
            if table.stem not in named:
                continue
            copy = folder / table.relative_to(REPO)
            copy.parent.mkdir(parents=True, exist_ok=True)
            text = table.read_text(newline="")
            trim = part == "Data" and table.stem not in KEEP_EVERY_ROW
            copy.write_text(without_notes(in_play(text, played) if trim else text), newline="")


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    main(Path(sys.argv[1]), Path(sys.argv[2]))
