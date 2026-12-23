#!/usr/bin/env python3
"""Plays the whole game for months at a time and reports where its economy breaks.

Run it with: bash Tools/long-game.sh   (that builds the playthrough first)

Tools/balance/LongGame.cpp plays the game's own code for six kinds of player.
This script runs it, first with the tables as they stand and then once for every
line of Tools/balance/long-game-tries.csv: a system switched off, a lever moved,
a question asked, or the numbers as they were before each change (kind Step). Table changes go on a scratch copy of Data/, never the real
tables.

It writes:
  docs/balance/long-game.json  the numbers behind the report and the phone page
  docs/balance/long-game.md    only the tables between the "made by" markers; the
                               words around them are written by hand

  --games N   playthroughs per player with the tables as they stand (default 40)
  --tries N   playthroughs per player for each try (default 16)
  --only TRY  run one try and print the difference, writing nothing
  --quick     a fast check that everything runs: 2 playthroughs, no files
"""

import argparse
import concurrent.futures
import csv
import io
import json
import os
import shutil
import statistics
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import sidebyside  # noqa: E402

REPO = Path(__file__).resolve().parent.parent
CONFIG = REPO / "Tools" / "balance"
REPORT = REPO / "docs" / "balance" / "long-game.md"
NUMBERS = REPO / "docs" / "balance" / "long-game.json"
HOURS_PER_DAY = 0.8  # Real pace: 48 real minutes to an in-game day (DT_Pacing RealPace)
WEEKS_PER_MONTH = 4
# What is kept of each try. The run with the tables as they stand keeps everything.
TRY_FIELDS = {"rungs", "first_thousand", "first_hire", "hired_pct", "front", "sales", "profit", "end_cash", "end_bank", "end_customers", "end_plants", "arrested_pct", "searched_pct", "evicted_pct", "busy_hours", "wages"}


class LongGameError(Exception):
    pass


def read_rows(name):
    with open(CONFIG / name, newline="", encoding="utf-8") as handle:
        return list(csv.DictReader(handle))


def change_cell(data, where, value):
    """Sets one cell of one scratch table. where is Folder/Table|Row|Column."""
    table, row_name, column = where.split("|")
    path = data / f"{table}.csv"
    if not path.is_file():
        raise LongGameError(f"long-game-tries.csv: no table Data/{table}.csv")
    with open(path, newline="", encoding="utf-8") as handle:
        rows = list(csv.reader(handle))
    if column not in rows[0]:
        raise LongGameError(f"long-game-tries.csv: Data/{table}.csv has no column {column}")
    found = [row for row in rows[1:] if row and row[0] == row_name]
    if not found:
        raise LongGameError(f"long-game-tries.csv: Data/{table}.csv has no row {row_name}")
    found[0][rows[0].index(column)] = value
    out = io.StringIO()
    csv.writer(out, lineterminator="\n").writerows(rows)
    path.write_text(out.getvalue(), encoding="utf-8")


def play(binary, games, player, changes):
    """One player's playthroughs with the changes applied. Returns the program's JSON."""
    arguments = [str(binary), str(games), f"only={player}"]
    tables = []
    for change in (part.strip() for part in changes.split(";")):
        if change.startswith("table:"):
            tables.append(change[len("table:"):].split("="))
        elif change:
            arguments.append(change)
    with tempfile.TemporaryDirectory(prefix="long-game-") as scratch:
        root = REPO
        if tables:
            root = Path(scratch)
            shutil.copytree(REPO / "Data", root / "Data")
            shutil.copytree(CONFIG, root / "Tools" / "balance")
            for where, value in tables:
                change_cell(root / "Data", where, value)
        run = sidebyside.run(arguments, env=dict(os.environ, SIM_REPO_ROOT=str(root)))
    if run.returncode != 0:
        raise LongGameError(f"the playthrough failed for {player} with '{changes}':\n{run.stderr.strip()}")
    return json.loads(run.stdout)


def median(values):
    return statistics.median(values) if values else None


def mean(values):
    return statistics.fmean(values) if values else 0.0


def summarize(raw, player):
    """What the report and the page need from one player's playthroughs."""
    games = raw["players"][player]
    count = len(games)
    broken = [game["books_gap"] for game in games if game["books_gap"] != 0]
    if broken:
        raise LongGameError(f"{player}: the money doesn't add up in {len(broken)} playthroughs (off by {broken[0]} cents)")
    rungs = {}
    for index, name in enumerate(raw["rung_names"]):
        days = [game["rungs"][index] for game in games if game["rungs"][index] >= 0]
        # A typical day only when at least half of the playthroughs got there.
        rungs[name] = {"day": median(days) if 2 * len(days) >= count else None, "reached_pct": round(100 * len(days) / count)}
    weeks = []
    for week in range(len(games[0]["weeks"])):
        weeks.append([round(median([game["weeks"][week][field] for game in games])) for field in range(len(raw["week_fields"]))])
    flow = {name: round(mean([game["flow"][index] for game in games])) for index, name in enumerate(raw["flow_names"])}
    evidence_total = sum(mean([game["evidence"][index] for game in games]) for index in range(len(raw["evidence_names"])))
    evidence = {name: round(100 * mean([game["evidence"][index] for game in games]) / evidence_total) if evidence_total else 0
                for index, name in enumerate(raw["evidence_names"])}
    fields = raw["week_fields"]
    last = [game["weeks"][-1] for game in games]

    def share(name):
        return round(100 * sum(1 for game in games if game[name] >= 0) / count)

    def day(name):
        days = [game[name] for game in games if game[name] >= 0]
        return median(days) if 2 * len(days) >= count else None

    averages = ("searches", "arrests", "road_arrests", "days_inside", "convictions", "workers_arrested", "workers_left", "rival_moves", "stops",
                "inspections", "knocks", "whispers", "false_whispers", "washed", "deposited", "orders", "declined", "declined_no_stock",
                "declined_no_hands", "grams_grown", "grams_wasted")
    out = {name: round(mean([game[name] for game in games]), 1) for name in averages}
    out.update({
        "rungs": rungs,
        "first_thousand": day("first_thousand"),
        "first_crop": day("first_crop"),
        "car": day("car"),
        "front": day("front"),
        "front_pct": share("front"),
        "arrested_pct": share("first_arrest"),
        "first_arrest": day("first_arrest"),
        "first_hire": day("first_hire"),
        "hired_pct": share("first_hire"),
        "searched_pct": share("first_search"),
        "evicted_pct": share("evicted"),
        "busy_hours": round(mean([game["used_minutes"] for game in games]) / 60 / raw["days"], 1),  # in-game hours a day
        "wages": flow["wages"],
        "sales": flow["street"] + flow["off_map"],
        "flow": flow,
        "evidence": evidence,
        "end_cash": round(median([week[fields.index("cash")] for week in last])),
        "end_bank": round(median([week[fields.index("bank")] for week in last])),
        "end_customers": round(median([week[fields.index("customers")] for week in last])),
        "end_plants": round(median([week[fields.index("plants")] for week in last])),
        "peak_case": round(median([max(week[fields.index("case")] for week in game["weeks"]) for game in games])),
        "skills": {name: round(median([game["skills"][index] for game in games])) for index, name in enumerate(raw["skill_names"])},
        "weeks": weeks,
    })
    out["profit"] = out["sales"] - sum(value for name, value in flow.items()
                                       if name not in ("street", "off_map", "day_work", "to_bank", "to_till", "seized", "robbed"))
    return out


def run_everything(binary, games, tries_games, players, tries):
    jobs = {("now", player): (games, player, "") for player in players}
    # The steps are the before and after of each change, so they get as many games as the tables as they stand.
    jobs.update({(row["Try"], player): (games if row["Kind"] == "Step" else tries_games, player, row["Changes"]) for row in tries for player in players})
    results = {}
    heads = None
    with sidebyside.pool() as pool:
        waiting = {pool.submit(play, binary, *job): key for key, job in jobs.items()}
        for future in concurrent.futures.as_completed(waiting):
            name, player = waiting[future]
            raw = future.result()
            heads = heads or {key: raw[key] for key in ("days", "town_customers", "rung_names", "rung_targets", "week_fields")}
            results.setdefault(name, {})[player] = summarize(raw, player)
            if name == "now":
                # The tries play fewer games, so they are compared with the same games played as things stand.
                raw["players"][player] = raw["players"][player][:tries_games]
                results.setdefault("same_games", {})[player] = summarize(raw, player)
    return heads, results


# ---------------------------------------------------------------------------
# The report's tables


def money(value):
    if value is None:
        return "never"
    return f"-${-value:,.0f}" if value < 0 else f"${value:,.0f}"


def whole(value):
    return int(value + 0.5)  # half a day rounds up, as on the page


def on_day(value):
    return "not reached" if value is None else f"day {whole(value)}"


def hours(value):
    return "" if value is None else f" ({whole(value * HOURS_PER_DAY)} h)"


def table(header, rows):
    lines = ["| " + " | ".join(header) + " |", "|" + "|".join([" --- "] * len(header)) + "|"]
    return "\n".join(lines + ["| " + " | ".join(row) + " |" for row in rows])


RUNG_TITLES = {"Closet": "The closet", "Corner": "The door", "Delivery": "On the road", "Supplier": "Supplier", "Operator": "Operator",
               "Boss": "Boss", "WayOut": "The way out"}


def tables(numbers):
    names = {row["id"]: row["name"] for row in numbers["players"]}
    now = numbers["results"]["now"]
    fields = numbers["week_fields"]
    out = {}
    rows = []
    for rung, target in zip(numbers["rung_names"], numbers["rung_targets"]):
        if rung == "Closet":
            continue
        row = [RUNG_TITLES[rung], f"day {target}{hours(target)}"]
        for player in names:
            got = now[player]["rungs"][rung]
            row.append("no" if got["day"] is None else f"{whole(got['day'])}{hours(got['day'])}")
        rows.append(row)
    rows.append(["First $1,000 earned", "day 19 to 26 (15 to 21 h)"] + [
        "no" if now[player]["first_thousand"] is None else f"{whole(now[player]['first_thousand'])}{hours(now[player]['first_thousand'])}" for player in names])
    out["rungs"] = table(["Rung", "Planned"] + list(names.values()), rows)

    rows = []
    for player, name in names.items():
        got = now[player]
        rows.append([name, money(got["sales"]), money(got["profit"]), money(got["end_cash"]), money(got["end_bank"]), str(got["end_customers"]),
                     str(got["end_plants"]), f"{got['arrested_pct']}%", on_day(got["first_arrest"]), f"{got['days_inside']:.0f}"])
    out["ends"] = table(["Player", "Sales", "Kept after costs", "Cash at the end", "In the bank", "Customers", "Plants", "Ever arrested", "First arrest",
                         "Days inside"], rows)

    rows = []
    for player, name in names.items():
        row = [name]
        weeks = now[player]["weeks"]
        for month in range(1, 12):
            index = min(len(weeks) - 1, month * WEEKS_PER_MONTH - 1)
            cash = weeks[index][fields.index("cash")]
            if month in (1, 3, 5, 7, 9, 11):
                row.append(money(cash))
        rows.append(row)
    out["cash"] = table(["Player", "Month 1", "3", "5", "7", "9", "11"], rows)

    same = numbers["results"]["same_games"]
    rows = [["Nothing: the tables as they stand"] + [f"{money(same[player]['sales'])} / {money(same[player]['profit'])}" for player in names]]
    for row in numbers["tries"]:
        if row["kind"] == "Off":
            got = numbers["results"][row["id"]]
            rows.append([row["name"]] + [f"{money(got[player]['sales'])} / {money(got[player]['profit'])}" for player in names])
    out["off"] = table(["Switched off"] + list(names.values()), rows)

    # Each change on top of the one before it, for the five who don't throw it all away.
    rows = []
    five = [player for player in names if player != "careless"]

    def spread(got, pick):
        days = [pick(got[player]) for player in five]
        there = sorted(day for day in days if day is not None)
        if len(there) < 3:
            return f"{len(there)} of {len(five)} get there"
        typical = whole(statistics.median(there))
        return f"day {typical} ({whole(typical * HOURS_PER_DAY)} h), {whole(there[0])} to {whole(there[-1])}" + ("" if len(there) == len(five) else f", {len(there)} of {len(five)}")

    steps = [(row["name"], numbers["results"][row["id"]]) for row in numbers["tries"] if row["kind"] == "Step"]
    for name, got in steps + [("And crew from 100 customers: **the tables now**", now)]:
        rows.append([name, spread(got, lambda one: one["first_thousand"]), spread(got, lambda one: one["rungs"]["Delivery"]["day"]),
                     spread(got, lambda one: one["front"])]
                    + [on_day(got[player]["first_hire"]) for player in ("steady", "hustler")] + [money(got[player]["profit"]) for player in ("steady", "hustler")])
    out["steps"] = table(["Change", "First $1,000", "Car", "Laundromat", "Steady hires", "Hustler hires", "Steady keeps", "Hustler keeps"], rows)

    # The levers, for the player who plays the most ordinary game.
    rows = []
    for row in [{"id": "same_games", "name": "The tables as they stand", "kind": "Lever"}] + [row for row in numbers["tries"] if row["kind"] not in ("Off", "Step")]:
        one = numbers["results"][row["id"]]["steady"]
        days = [one["first_thousand"], one["rungs"]["Delivery"]["day"], one["rungs"]["Supplier"]["day"], one["front"]]
        rows.append([row["name"]] + ["never" if day is None else f"{whole(day)}{hours(day)}" for day in days]
                    + [money(one["profit"]), money(one["end_bank"]), f"{one['searched_pct']}%"])
    out["levers"] = table(["Try", "First $1,000", "On the road", "Supplier", "First front", "Kept after costs", "In the bank", "Ever searched"], rows)
    return out


def fill_report(numbers):
    text = REPORT.read_text(encoding="utf-8")
    for name, body in tables(numbers).items():
        start, end = f"<!-- made by Tools/long-game.sh: {name} -->", f"<!-- end: {name} -->"
        if start not in text or end not in text:
            raise LongGameError(f"docs/balance/long-game.md is missing the markers for {name}")
        head, rest = text.split(start, 1)
        text = head + start + "\n" + body + "\n" + end + rest.split(end, 1)[1]
    REPORT.write_text(text, encoding="utf-8")


def print_difference(name, results, players):
    print(f"{'':12}{'sales':>22}{'kept':>22}{'front':>14}{'arrested':>14}{'cash':>22}{'customers':>14}")
    for player in players:
        a, b = results["same_games"][player], results[name][player]
        cells = [f"{money(a[key])} {money(b[key])}" for key in ("sales", "profit")]
        cells.append(f"{a['front']} {b['front']}")
        cells.append(f"{a['arrested_pct']}% {b['arrested_pct']}%")
        cells.append(f"{money(a['end_cash'])} {money(b['end_cash'])}")
        cells.append(f"{a['end_customers']} {b['end_customers']}")
        print(f"{player:12}{cells[0]:>22}{cells[1]:>22}{cells[2]:>14}{cells[3]:>14}{cells[4]:>22}{cells[5]:>14}")


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--binary", required=True, type=Path)
    parser.add_argument("--games", type=int, default=40)
    parser.add_argument("--tries", type=int, default=16)
    parser.add_argument("--only")
    parser.add_argument("--quick", action="store_true")
    options = parser.parse_args()

    player_rows = read_rows("long-game-players.csv")
    players = [row["Player"] for row in player_rows]
    tries = read_rows("long-game-tries.csv")
    if options.only:
        tries = [row for row in tries if row["Try"] == options.only]
        if not tries:
            raise LongGameError(f"long-game-tries.csv has no {options.only}")
    if options.quick:
        options.games = options.tries = 2

    heads, results = run_everything(options.binary, options.games, options.tries, players, tries)
    if options.quick:
        again = summarize(play(options.binary, options.games, players[0], ""), players[0])
        if again != results["now"][players[0]]:
            raise LongGameError("the same playthrough gave two different answers")
        print(f"The long game plays: {len(players)} players, {len(tries)} tries, every dollar accounted for, same answer twice.")
        return
    if options.only:
        print_difference(options.only, results, players)
        return
    numbers = dict(heads)
    numbers.update({
        "games": options.games, "tries_games": options.tries, "hours_per_day": HOURS_PER_DAY,
        "players": [{"id": row["Player"], "name": row["Name"], "about": row["Description"]} for row in player_rows],
        "tries": [{"id": row["Try"], "kind": row["Kind"], "name": row["Name"], "means": row["Means"]} for row in tries],
        "results": {name: results[name] for name in ["now", "same_games"] + [row["Try"] for row in tries]},
    })
    for name, by_player in numbers["results"].items():
        if name != "now":
            for one in by_player.values():
                for field in set(one) - TRY_FIELDS:
                    del one[field]
    numbers["results"] = {name: {player: by_player[player] for player in players} for name, by_player in numbers["results"].items()}
    NUMBERS.write_text(json.dumps(numbers, separators=(",", ":")) + "\n", encoding="utf-8")
    if REPORT.is_file():
        fill_report(numbers)
        print(f"Wrote {NUMBERS.relative_to(REPO)} and the tables in {REPORT.relative_to(REPO)}")
    else:
        print(f"Wrote {NUMBERS.relative_to(REPO)}. {REPORT.relative_to(REPO)} isn't there, so its tables were not written: "
              "the page's words are written by hand, and this script only fills in the tables.")


if __name__ == "__main__":
    sidebyside.stop_as_ctrl_c_does()
    try:
        main()
    except LongGameError as error:
        print(f"long-game: {error}", file=sys.stderr)
        sys.exit(1)
    except KeyboardInterrupt:
        print("long-game: stopped before it was done.", file=sys.stderr)
        sys.exit(130)
