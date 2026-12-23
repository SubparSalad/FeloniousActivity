#!/usr/bin/env python3
"""Copies the tables the browser prototype reads into a new folder, with some numbers changed.

The balance sweep's own code changes them (Tools/balance-sweep.py), not the page's numbers.js,
so Tools/test-prototype.sh can hold a week played on the page against one played on this PC.

Tools/replay-session.sh uses it too, for the log of a run that changed numbers.

Usage: python3 changed-tables.py <new folder> Rent=200 DayLength=20
       SIM_REPO_ROOT=<folder> starts from the tables in that folder instead of the project's.
"""

import importlib.util
import math
import os
import shutil
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parents[3]


def main(folder, changes):
    spec = importlib.util.spec_from_file_location("balance_sweep", REPO / "Tools" / "balance-sweep.py")
    sweep = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(sweep)
    levers = {lever["id"]: lever for lever in sweep.load_levers()}
    tables = Path(os.environ.get("SIM_REPO_ROOT") or REPO)
    for part in ("Data", "Tools/prototype", "Tools/playtest"):
        for table in (tables / part).rglob("*.csv"):
            copy = folder / table.relative_to(tables)
            copy.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(table, copy)
    for change in changes:
        name, _, value = change.partition("=")
        if name not in levers:
            sys.exit(f"No number is called {name}. Tools/balance/levers.csv has them all: {', '.join(levers)}")
        try:
            number = float(value)
        except ValueError:
            number = math.nan
        if not math.isfinite(number):
            sys.exit(f"{change}: write it as a name and a number, such as Rent=200")
        try:
            sweep.apply_lever(levers[name], number, folder)
            phone_row(sweep, levers[name], number, folder)
        except sweep.SweepError as error: # an older commit's table without that row or column
            sys.exit(str(error))


def phone_row(sweep, lever, number, folder):
    """A run at phone pace plays by the Phone row of the game rules, so a change to GrowersCut's goes there too."""
    rules = "Data/Core/DT_GameRules.csv"
    if lever["table"] != rules or "GrowersCut" not in lever["rows"]:
        return
    if any(line.startswith("Phone,") for line in (folder / rules).read_text(encoding="utf-8").splitlines()):
        sweep.apply_lever({**lever, "rows": ["Phone"]}, number, folder)


if __name__ == "__main__":
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    main(Path(sys.argv[1]), sys.argv[2:])
