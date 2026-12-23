"""Reads the planning tables in docs/ for the scripts that draw from them.

make-studio-plan.py, make-world-map.py, make-storyboard.py and make-style-sheet.py
each read a table that you change by hand, so a typo has to come back as "this cell,
in this row", not as a Python error. It makes nothing by itself. The game's own
tables, in Data/, have Tools/check-data.py for this.
"""

from __future__ import annotations

import contextlib
import csv
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
NUMBER = re.compile(r"-?\d+(\.\d+)?\Z", re.ASCII)


class Named(dict):
    """A table's rows by name. A script that looks up a row that's gone says so, and stops."""

    def __init__(self, path: Path, rows):
        super().__init__(rows)
        self.path = path

    def __missing__(self, name):
        sys.exit(f"  ✗ {shown(self.path)} has no row called {name}, and Tools/{Path(sys.argv[0]).name} needs it. Was it renamed?")


def shown(path: Path) -> str:
    return path.relative_to(ROOT).as_posix() if path.is_relative_to(ROOT) else path.name


@contextlib.contextmanager
def reading(path: Path):
    """A damaged table gets one line that names it, not a Python error."""
    try:
        yield
    except (OSError, UnicodeError, csv.Error, KeyError):
        sys.exit(f"  \u2717 {shown(path)} can't be read as a table. Bring it back: in VS Code's Source Control panel, "
                 "right-click it and pick Discard Changes.")


def number_problem(cell: str) -> str | None:
    """What's wrong with a cell that has to hold a number. None if nothing is."""
    if NUMBER.match(cell):
        return None
    if not cell:
        return "is empty, and it needs a number."
    point = cell.replace(",", ".")
    return f'"{cell}" isn\'t a number.' + (f" Put {point}." if NUMBER.match(point) else "")


def read_table(path: Path, name: str, numbers=(), words=None, rules=None, repeats=False) -> list[dict[str, str]]:
    """The table's rows. If a cell can't be right, says which ones and stops.

    name is the column that tells the rows apart, numbers the columns that always hold a number, and
    words the columns that hold one word of a list. rules(row) gives the rest: pairs of a column and
    what's wrong with it. It's only asked about a row whose numbers and words are fine. With repeats,
    rows may share a name.
    """
    words = words or {}
    file_name, rows, wrong, lines = shown(path), [], [], {}
    with reading(path), path.open(encoding="utf-8-sig", newline="") as file:
        reader = csv.DictReader(file)
        if lost := [column for column in (name, *numbers, *words) if column not in (reader.fieldnames or [])]:
            sys.exit(f"  ✗ {file_name}:1  has no column called {' or '.join(lost)}. Was its first line changed?")
        for row in reader:
            where = f"{file_name}:{reader.line_num}  Row {row[name]}"
            if None in row:
                wrong.append(f"{where} has more cells than there are columns. Put quotes around the text that has a comma in it.")
                continue
            if None in row.values():
                wrong.append(f"{where} has fewer cells than there are columns. Is a comma or the end of the line gone?")
                continue
            if not repeats and row[name] in lines:
                wrong.append(f"{where} is already on line {lines[row[name]]}. Give one of the two another {name}.")
            lines[row[name]] = reader.line_num
            found = [(column, trouble) for column in numbers if (trouble := number_problem(row[column]))]
            for column, allowed in words.items():
                if row[column] not in allowed:
                    meant = next((f" Put {word}." for word in allowed if word.lower() == row[column].strip().lower()), "")
                    found.append((column, f'"{row[column]}" isn\'t one of {", ".join(allowed)}.{meant}'))
            wrong += [f"{where}, {column}: {trouble}" for column, trouble in found or (rules(row) if rules else ())]
            rows.append(row)
    if not rows and not wrong:
        wrong.append(f"{file_name}  has no rows.")
    if wrong:
        sys.exit("\n".join(f"  ✗ {line}" for line in wrong))
    return rows
