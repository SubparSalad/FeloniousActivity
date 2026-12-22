#!/usr/bin/env python3
"""Copies the tables the browser prototype reads into a new folder, with some numbers changed.

The balance sweep's own code changes them (Tools/balance-sweep.py), not the page's numbers.js,
so Tools/test-prototype.sh can hold a week played on the page against one played on this PC.

Usage: python3 changed-tables.py <new folder> Rent=200 DayLength=20
"""

import importlib.util
import shutil
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parents[3]


def main(folder, changes):
    spec = importlib.util.spec_from_file_location("balance_sweep", REPO / "Tools" / "balance-sweep.py")
    sweep = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(sweep)
    levers = {lever["id"]: lever for lever in sweep.load_levers()}
    for part in ("Data", "Tools/prototype", "Tools/playtest"):
        for table in (REPO / part).rglob("*.csv"):
            copy = folder / table.relative_to(REPO)
            copy.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(table, copy)
    for change in changes:
        name, value = change.split("=")
        sweep.apply_lever(levers[name], float(value), folder)


if __name__ == "__main__":
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    main(Path(sys.argv[1]), sys.argv[2:])
