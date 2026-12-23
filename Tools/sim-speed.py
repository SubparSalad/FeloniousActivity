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

# How much more work than recorded is too much. A step is about 0.4 millionths of a millisecond.
MUCH_SLOWER = 0.5  # half as much again. Another version of g++ moves the count by a few hundredths, and Fronts by a fifth
SMALL = 5_000  # steps an hour more, or 0.002 milliseconds: nobody notices, however many times the work it is
BIG = 2_500_000  # steps an hour more, or a millisecond: too much, though it can be a small part of a big benchmark...
BIG_SHARE = 0.15  # ...but never less than this, or a harmless change to the biggest ones would fail
SLOWER_HOUR = 2.0  # times. One busiest hour moves more than a whole run when what happens in it changes a little
SHORT_HOUR = 100_000  # steps, or 0.04 milliseconds: nobody notices an hour shorter than this
MUCH_FASTER = 0.5
STOPPED = 0.5  # of what it did when it was recorded
RECORD = "bash Tools/sim-speed.sh --record"


FINE, FASTER, SLOWER, STOPPED_WORKING, NEW = "fine", "faster", "slower", "stopped", "new"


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


def allowed(work, hours):
    """The most work that still passes, for a benchmark recorded with this much."""
    return work + max(SMALL * hours, min(MUCH_SLOWER * work, max(BIG_SHARE * work, BIG * hours)))


def judge(row, now):
    """One word for how this benchmark did (FINE, FASTER, SLOWER, STOPPED or NEW), and what to say about it."""
    if not row["Work"] or not row["Did"]:
        return NEW, "has no recorded numbers yet"
    if now["did"] < row["Did"] * STOPPED:
        return STOPPED_WORKING, f"doesn't play its part any more: {now['did']:,} {now['what']}, and it was {row['Did']:,}"
    if now["work"] > allowed(row["Work"], now["hours"]):
        return SLOWER, f"does {now['work'] / row['Work']:.1f} times the work it did"
    if now["busiest"] > max(row["Busiest"] * SLOWER_HOUR, SHORT_HOUR):
        return SLOWER, f"does {now['busiest'] / max(row['Busiest'], 1):.1f} times the work it did in its busiest hour"
    if now["work"] < row["Work"] * MUCH_FASTER:
        return FASTER, f"much faster than it was. To keep it that way: {RECORD} {row['Name']}"
    return FINE, ""


def compare(rows, results, compiler):
    """Prints how every benchmark did, and returns whether they all passed."""
    print(f"  {'':16} {'steps':>15} {'recorded':>15} {'busiest hour':>14} {'recorded':>12}")
    record, stopped, others = [], [], set()
    for row, now in zip(rows, results):
        if isinstance(now, Failed):
            print(f"✗ {row['Name']} couldn't be played: {now}")
            stopped.append(row["Name"])
            continue
        verdict, words = judge(row, now)
        numbers = f"{now['work']:15,} {row['Work']:15,} {now['busiest']:14,} {row['Busiest']:12,}"
        if verdict in (FINE, FASTER):
            print(f"✓ {row['Name']:16} {numbers}  {words}".rstrip())
            continue
        print(f"✗ {row['Name']} {words}\n  {'':16} {numbers}")
        (stopped if verdict == STOPPED_WORKING else record).append(row["Name"])
        if verdict == SLOWER and row["With"] != compiler:
            others.add(row["With"])
    if record:
        print(f"\nIf the extra work is meant to be there, record it: {RECORD} {' '.join(record)}\n"
              "If not, docs/guides/simulation-speed.md says how to find where it comes from.")
    if stopped:
        print(f"\nNew numbers don't help {' and '.join(stopped)}: the benchmark itself has to be mended (docs/guides/simulation-speed.md).")
    if others:
        print(f"\nThis PC counts with {compiler}, and those numbers were recorded with {' and '.join(sorted(others))}. If GitHub's\n"
              "\"Simulation speed\" check passes, nothing is slower: the two compilers count differently.")
    return not record and not stopped


def show_time(rows, results):
    print(f"  {'':16} {'all of it':>12} {'an hour':>12} {'slowest hour':>14}   milliseconds of real time on this PC")
    for row, now in zip(rows, results):
        if isinstance(now, Failed):
            raise SystemExit(f"{row['Name']} couldn't be played: {now}")
        print(f"  {row['Name']:16} {now['ms']:12.1f} {now['ms'] / now['hours']:12.3f} {now['slowest']:14.2f}   {row['About']}")


def record(path, columns, table, rows, results, named, compiler):
    """Writes new numbers: for the named benchmarks, or else for those that aren't within their limits.

    One that is within them keeps its old numbers. If every run wrote every number, five
    changes that each cost a little would go by without anybody seeing them. One that got much
    faster keeps them too, until it is named: a model that stopped doing its work is faster as well."""
    refused = False
    for row, now in zip(rows, results):
        verdict, words = judge(row, now)
        if not now["did"] or (verdict == STOPPED_WORKING and not named):
            print(f"✗ {row['Name']} isn't written: it did {now['did']:,} {now['what']}, and it was {row['Did']:,}. "
                  "The benchmark itself has to be mended (docs/guides/simulation-speed.md).")
            refused = True
            continue
        if verdict == FASTER and not named:
            print(f"  {row['Name']:16} keeps its numbers, though it is {words}")
            continue
        if verdict == FINE and not named:
            print(f"  {row['Name']:16} keeps its numbers")
            continue
        change = f"{now['work'] / row['Work']:.1f} times the work it did" if row["Work"] else "new"
        print(f"✓ {row['Name']:16} {now['work']:15,} steps, {now['did']:,} {now['what']} ({change})")
        row.update(Work=now["work"], Busiest=now["busiest"], Did=now["did"], With=compiler)
    with path.open("w", encoding="utf-8", newline="") as file:
        writer = csv.DictWriter(file, columns, lineterminator="\n")
        writer.writeheader()
        writer.writerows(table)
    print(f"If {path.name} changed, commit it with the change that made the difference, and say why in the message.")
    return not refused


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n", 1)[0], allow_abbrev=False)
    parser.add_argument("names", nargs="*", metavar="name", help="play only these rows of Tools/speed/simulation.csv")
    parser.add_argument("--record", action="store_true", help="write new numbers for the named rows, or for all that aren't within their limits")
    parser.add_argument("--time", action="store_true", help="show real milliseconds instead, and judge nothing")
    parser.add_argument("--program", type=Path, required=True, help=argparse.SUPPRESS)
    parser.add_argument("--compiler", required=True, help=argparse.SUPPRESS)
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
        return 0 if record(options.table, columns, table, rows, results, options.names, options.compiler) else 1

    passed = compare(rows, results, options.compiler)
    known = subprocess.run([options.program, "list"], capture_output=True, text=True, check=True).stdout.split()
    for name in known:
        if name not in [row["Plays"] for row in table]:
            print(f"✗ {name} is in Tools/speed/SimSpeed.cpp and has no row in {options.table.name}")
            passed = False
    return 0 if passed else 1


if __name__ == "__main__":
    sys.exit(main())
