#!/usr/bin/env python3
"""Plays the simulation's speed benchmarks and says whether a change made one much slower.

Tools/sim-speed.sh builds the benchmarks and starts this. How to use it and what the
numbers mean: docs/guides/simulation-speed.md. Its tests are in Tools/tests/.
"""

import argparse
import csv
import json
import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
TABLE = ROOT / "Tools/speed/simulation.csv"
NUMBERS = ("Work", "Busiest", "Did")

MUCH_SLOWER = 1.5  # times the recorded work. Another version of g++ moves it by a few hundredths, and Fronts by a fifth
SLOWER_HOUR = 2.0  # one busiest hour moves more than a whole run when what happens in it changes a little
SHORT_HOUR = 100_000  # steps, about 0.04 milliseconds: nobody notices an hour shorter than this
MUCH_FASTER = 0.5
STOPPED = 0.5  # of what it did when it was recorded
RECORD = "bash Tools/sim-speed.sh --record"


class Failed(Exception):
    pass


def read_table(path):
    with path.open(encoding="utf-8", newline="") as file:
        reader = csv.DictReader(file)
        rows = list(reader)
    for row in rows:
        row.update({column: int(row[column]) for column in NUMBERS})
    return reader.fieldnames, rows


def play(program, row):
    done = subprocess.run([program, row["Plays"], row["Size"], row["Days"]], capture_output=True, text=True)
    if done.returncode != 0:
        raise Failed(done.stderr.strip() or f"it stopped by itself (exit code {done.returncode})")
    return json.loads(done.stdout)


def judge(row, now):
    """What is wrong with this benchmark, or nothing, and a remark, or nothing."""
    if not row["Work"]:
        return f"has no recorded numbers yet. Run: {RECORD} {row['Name']}", ""
    if now["did"] < row["Did"] * STOPPED:
        return f"doesn't play its part any more: {now['did']:,} {now['what']}, and it was {row['Did']:,}", ""
    if now["work"] > row["Work"] * MUCH_SLOWER:
        return f"does {now['work'] / row['Work']:.1f} times the work it did", ""
    if now["busiest"] > max(row["Busiest"] * SLOWER_HOUR, SHORT_HOUR):
        return f"does {now['busiest'] / max(row['Busiest'], 1):.1f} times the work it did in its busiest hour", ""
    if now["work"] < row["Work"] * MUCH_FASTER:
        return "", f"much faster than it was. To keep it that way: {RECORD} {row['Name']}"
    return "", ""


def compare(rows, results):
    print(f"  {'':16} {'steps':>15} {'recorded':>15} {'busiest hour':>14} {'recorded':>12}")
    problems = 0
    for row, now in zip(rows, results):
        if isinstance(now, Failed):
            print(f"✗ {row['Name']} couldn't be played: {now}")
            problems += 1
            continue
        problem, remark = judge(row, now)
        problems += 1 if problem else 0
        numbers = f"{now['work']:15,} {row['Work']:15,} {now['busiest']:14,} {row['Busiest']:12,}"
        print(f"✗ {row['Name']} {problem}\n  {'':16} {numbers}" if problem else f"✓ {row['Name']:16} {numbers}  {remark}".rstrip())
    return problems


def show_time(rows, results):
    print(f"  {'':16} {'all of it':>12} {'an hour':>12} {'slowest hour':>14}   milliseconds of real time on this PC")
    for row, now in zip(rows, results):
        if isinstance(now, Failed):
            raise SystemExit(f"{row['Name']} couldn't be played: {now}")
        print(f"  {row['Name']:16} {now['ms']:12.1f} {now['ms'] / now['hours']:12.3f} {now['slowest']:14.2f}   {row['About']}")


def record(path, columns, table, rows, results):
    for row, now in zip(rows, results):
        change = f"{now['work'] / row['Work']:.1f} times the work it did" if row["Work"] else "new"
        print(f"  {row['Name']:16} {now['work']:15,} steps, {now['did']:,} {now['what']} ({change})")
        row.update(Work=now["work"], Busiest=now["busiest"], Did=now["did"])
    with path.open("w", encoding="utf-8", newline="") as file:
        writer = csv.DictWriter(file, columns, lineterminator="\n")
        writer.writeheader()
        writer.writerows(table)
    print(f"Wrote {path.name}. Commit it with the change that made the difference, and say why in the message.")


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n", 1)[0], allow_abbrev=False)
    parser.add_argument("names", nargs="*", metavar="name", help="play only these rows of Tools/speed/simulation.csv")
    parser.add_argument("--record", action="store_true", help="write the numbers of this run into the table")
    parser.add_argument("--time", action="store_true", help="show real milliseconds instead, and judge nothing")
    parser.add_argument("--program", type=Path, required=True, help=argparse.SUPPRESS)
    parser.add_argument("--table", type=Path, default=TABLE, help=argparse.SUPPRESS)
    options = parser.parse_args()
    if options.record and options.time:
        parser.error("--record writes steps, and --time doesn't count them: use one of the two")

    columns, table = read_table(options.table)
    unknown = [name for name in options.names if name not in [row["Name"] for row in table]]
    if unknown:
        parser.error(f"{', '.join(unknown)} isn't in {options.table.name}. It has: {', '.join(row['Name'] for row in table)}")
    rows = [row for row in table if not options.names or row["Name"] in options.names]

    def attempt(row):
        try:
            return play(options.program, row)
        except Failed as problem:
            return problem

    # Counting gives the same answer however busy the PC is. A clock needs it to itself.
    with ThreadPoolExecutor(1 if options.time else os.cpu_count()) as pool:
        results = list(pool.map(attempt, rows))
    if options.time:
        show_time(rows, results)
        return 0
    if options.record and not any(isinstance(now, Failed) for now in results):
        record(options.table, columns, table, rows, results)
        return 0

    problems = compare(rows, results)
    known = subprocess.run([options.program, "list"], capture_output=True, text=True, check=True).stdout.split()
    for name in known:
        if name not in [row["Plays"] for row in table]:
            print(f"✗ {name} is in Tools/speed/SimSpeed.cpp and has no row in {options.table.name}")
            problems += 1
    if problems:
        print(f"\nIf the extra work is meant to be there, record it: {RECORD}\n"
              "If not, docs/guides/simulation-speed.md says how to find where it comes from.")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
