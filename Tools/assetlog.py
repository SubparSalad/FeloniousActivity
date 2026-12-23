"""Reads and rewrites SourceArt/asset-log.csv for the scripts that keep their rows in it.

make-icons.py, make-motions.py, meshkit.py and soundkit.py each replace their own rows in the log
and keep everyone else's. The rows typed by hand (a downloaded sound, a model from a service) can't
be made again by any script, so the log is handled with two rules:

- Read strictly. A line whose cells don't fit the first line stops the script with that line's
  number, before anything is written. A comma typed inside a note without double quotes round the
  note is how that happens.
- Written whole or not at all: beside the log first, then moved into its place. A script that is
  stopped halfway leaves the old log, never an empty or a half-written one.

It makes nothing by itself. Only the Python standard library is used.
"""

from __future__ import annotations

import csv
import io
import os
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
LOG = ROOT / "SourceArt" / "asset-log.csv"
FIELDS = ["File", "Kind", "Tool", "Model", "Prompt", "Settings", "Date", "Plan", "GenerationId", "Status", "Notes"]


def shown(log: Path) -> str:
    return log.relative_to(ROOT).as_posix() if log.is_relative_to(ROOT) else log.name


def read_rows(log: Path = LOG) -> list[dict[str, str]]:
    """Every row of the log, by column name. A log that isn't there yet has none.
    Stops the script, with the line's number, if a line can't be read as a row."""
    if not log.exists():
        return []
    name = shown(log)
    try:
        text = log.read_text(encoding="utf-8")
    except UnicodeDecodeError:
        sys.exit(f"  ✗ {name}  isn't saved as UTF-8, so its letters can't be read. Save it again as UTF-8. Nothing was written.")
    reader = csv.reader(io.StringIO(text, newline=""))
    if next(reader, None) != FIELDS:
        sys.exit(f"  ✗ {name}:1  the first line has to name these columns, in this order: {', '.join(FIELDS)}. Nothing was written.")
    rows = []
    for cells in reader:
        if not cells:       # an empty line
            continue
        if len(cells) != len(FIELDS):
            hint = "A comma inside a cell needs double quotes round the whole cell. " if len(cells) > len(FIELDS) else ""
            sys.exit(f"  ✗ {name}:{reader.line_num}  this row has {len(cells)} cells, and the first line names {len(FIELDS)}. {hint}"
                     "Nothing was written.")
        rows.append(dict(zip(FIELDS, cells)))
    return rows


def as_text(rows: list[dict]) -> str:
    """The log these rows make, sorted by file."""
    text = io.StringIO()
    writer = csv.DictWriter(text, fieldnames=FIELDS, lineterminator="\n")
    writer.writeheader()
    for row in sorted(rows, key=lambda r: r["File"]):
        writer.writerow({field: row.get(field, "") for field in FIELDS})
    return text.getvalue()


def write_text(text: str, log: Path = LOG) -> None:
    """Puts the whole log in place, or leaves the old one. The copy beside it ends in ~, which Git doesn't look at."""
    log.parent.mkdir(parents=True, exist_ok=True)
    beside = log.with_name(f".{log.name}.writing~")
    try:
        beside.write_text(text, encoding="utf-8", newline="")
        os.replace(beside, log)
    finally:
        beside.unlink(missing_ok=True)


def write_rows(rows: list[dict], log: Path = LOG) -> None:
    write_text(as_text(rows), log)
