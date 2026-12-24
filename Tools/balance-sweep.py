#!/usr/bin/env python3
"""Sweeps version one's balance levers and reports what each does to the first week.

Run it with: bash Tools/balance-sweep.sh   (that builds the week program first)

For every lever in Tools/balance/levers.csv, and every pair of levers, it copies
Data/ to a scratch folder, changes the lever's table cells there, and plays 100
first weeks for each kind of simulated player with the week playthrough's own
code (Tools/balance/WeekSweep.cpp). The real tables are never touched.

It writes:
  docs/balance/week-one.md     the readable report: every lever, one at a time
  Saved/Balance/week-one.html  the interactive page, with every pair of levers (open it in a browser)
  Saved/Balance/page/          the same page with its numbers in week-one.json beside it, for publishing

  --try Lever=Value  plays one combination against the tables as they stand and
                     prints the difference, without writing anything. Repeat it
                     to change several levers at once.
  --comes-back       plays each week twice, never away and back after a real day before
                     every game morning (the browser game's texts while you were out), and
                     prints rent paid and the jar after rent for both, without writing
                     anything. With --try, at those numbers as well as today's.
  --weeks N          weeks per player per setting (default 100)
  --no-pairs         one lever at a time only (faster)
  --quick            a fast check that everything runs: 5 weeks, no pairs, no files
"""

import argparse
import concurrent.futures
import csv
import datetime
import io
import json
import math
import os
import shutil
import statistics
import subprocess
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import sidebyside  # noqa: E402

REPO = Path(__file__).resolve().parent.parent
CONFIG = REPO / "Tools" / "balance"
CHANGES = ("set", "times", "atleast")
FORMATS = ("money", "share", "day", "hour", "grams", "number", "minutes")


class SweepError(Exception):
    pass


# ---------------------------------------------------------------------------
# The config files


def read_config_csv(name):
    path = CONFIG / name
    with open(path, newline="", encoding="utf-8") as handle:
        return list(csv.DictReader(handle))


def number_text(value):
    """A number as it goes into a table cell or a key: no trailing zeros."""
    if abs(value - round(value)) < 1e-9:
        return str(int(round(value)))
    return f"{value:.4f}".rstrip("0").rstrip(".")


def load_levers():
    levers = []
    for row in read_config_csv("levers.csv"):
        lever = {
            "id": row["Lever"].strip(),
            "name": row["Name"].strip(),
            "means": row["Means"].strip(),
            "table": row["Table"].strip(),
            "rows": [cell.strip() for cell in row["Rows"].split(";") if cell.strip()],
            "columns": [cell.strip() for cell in row["Columns"].split(";") if cell.strip()],
            "change": row["Change"].strip(),
            "values": [float(cell) for cell in row["Values"].split(";") if cell.strip()],
            "format": row["Format"].strip(),
            "slider": row["Slider"].strip() == "yes",  # a slider in the browser prototype (Tools/prototype/core/numbers.js)
        }
        if lever["change"] not in CHANGES:
            raise SweepError(f"levers.csv, {lever['id']}: Change must be one of {', '.join(CHANGES)}")
        if lever["format"] not in FORMATS:
            raise SweepError(f"levers.csv, {lever['id']}: Format must be one of {', '.join(FORMATS)}")
        if not (REPO / lever["table"]).is_file():
            raise SweepError(f"levers.csv, {lever['id']}: no table at {lever['table']}")
        levers.append(lever)
    ids = [lever["id"] for lever in levers]
    if len(set(ids)) != len(ids):
        raise SweepError("levers.csv: two levers share a name")
    return levers


def load_targets():
    targets = {}
    for row in read_config_csv("targets.csv"):
        targets[row["Target"].strip()] = {
            "low": float(row["Low"]),
            "high": float(row["High"]),
            "source": row["Source"].strip(),
            "means": row["Means"].strip(),
        }
    for needed in ("FirstSaleDay", "OwnSaleRealMinutes", "RentDayRealMinutes"):
        if needed not in targets:
            raise SweepError(f"targets.csv has no {needed} row")
    return targets


def load_players():
    return {row["Player"].strip(): row["Description"].strip() for row in read_config_csv("players.csv")}


# ---------------------------------------------------------------------------
# Reading and changing table cells


def read_table(path):
    with open(path, newline="", encoding="utf-8") as handle:
        text = handle.read()
    lines = text.splitlines(keepends=True)
    if not lines:
        raise SweepError(f"{path} is empty")
    header = next(csv.reader([lines[0]]))
    return lines, header


def matching_cells(lever, data_root):
    """Yields (line index, row cells, column indexes) for every cell the lever changes."""
    lines, header = read_table(data_root / lever["table"])
    columns = []
    for column in lever["columns"]:
        if column not in header:
            raise SweepError(f"{lever['table']} has no column {column} (levers.csv, {lever['id']})")
        columns.append(header.index(column))
    found = []
    for index in range(1, len(lines)):
        if not lines[index].strip():
            continue
        cells = next(csv.reader([lines[index]]))
        if lever["rows"] != ["*"] and cells[0] not in lever["rows"]:
            continue
        found.append((index, cells, columns))
    named = {cells[0] for _, cells, _ in found}
    missing = [row for row in lever["rows"] if row != "*" and row not in named]
    if missing:
        raise SweepError(f"{lever['table']} has no row {', '.join(missing)} (levers.csv, {lever['id']})")
    if not found:
        raise SweepError(f"{lever['table']} has no rows to change (levers.csv, {lever['id']})")
    return lines, found


def current_values(lever, data_root):
    _, found = matching_cells(lever, data_root)
    return [float(cells[column]) for _, cells, columns in found for column in columns]


def baseline_of(lever, data_root):
    """The lever's value with the tables as they stand."""
    values = current_values(lever, data_root)
    if lever["change"] == "times":
        return 1.0
    if lever["change"] == "atleast":
        return min(values)
    if max(values) - min(values) > 1e-9:
        raise SweepError(f"levers.csv, {lever['id']}: the cells it sets hold different numbers now; use Change times or atleast")
    return values[0]


def sweep_values(lever, baseline):
    values = sorted(set([round(value, 6) for value in lever["values"]] + [round(baseline, 6)]))
    if lever["change"] == "atleast":
        values = [value for value in values if value >= baseline - 1e-9]
    return values


def changed_cell(lever, old_text, value):
    old = float(old_text)
    if lever["change"] == "set":
        new = value
    elif lever["change"] == "times":
        new = old * value
        if "." in old_text:  # keep money in cents and rates readable
            new = round(new, 2)
    else:
        new = max(old, value)
    return number_text(new)


def apply_lever(lever, value, data_root):
    lines, found = matching_cells(lever, data_root)
    for index, cells, columns in found:
        for column in columns:
            cells[column] = changed_cell(lever, cells[column], value)
        out = io.StringIO()
        csv.writer(out, lineterminator="").writerow(cells)
        ending = lines[index][len(lines[index].rstrip("\r\n")):]
        lines[index] = out.getvalue() + ending
    with open(data_root / lever["table"], "w", newline="", encoding="utf-8") as handle:
        handle.write("".join(lines))


# ---------------------------------------------------------------------------
# Playing the weeks


def play(binary, weeks, levers_by_id, setting, words=None):
    """Plays `weeks` first weeks per player with `setting` ({lever id: value}) applied to a scratch copy of Data/.
    `words` are the week program's extra ones, when it isn't to pick them itself."""
    with tempfile.TemporaryDirectory(prefix="balance-sweep-") as scratch:
        root = Path(scratch)
        shutil.copytree(REPO / "Data", root / "Data")
        for lever_id, value in setting.items():
            apply_lever(levers_by_id[lever_id], value, root)
        if words is None:
            # The tables as they stand also get the careful player with one habit changed at a time.
            words = [] if setting else ["choices"]
        result = sidebyside.run([str(binary), str(weeks), *words], env=dict(os.environ, SIM_REPO_ROOT=str(root)))
    if result.returncode not in (0, 3):
        raise SweepError(f"the week program failed for {describe_setting(levers_by_id, setting)}:\n{result.stderr.strip()}")
    try:
        return json.loads(result.stdout)
    except json.JSONDecodeError as error:
        raise SweepError(f"the week program printed something unexpected: {error}") from error


METRICS = [
    # name, what it is (for the JSON's readers)
    ("rent_paid_pct", "share of weeks that paid the rent, in percent"),
    ("margin", "typical money left after rent, in dollars; below 0 is how short the jar was"),
    ("margin_bad", "money left after rent in a bad week (1 in 10 weeks did worse)"),
    ("margin_good", "money left after rent in a good week (1 in 10 weeks did better)"),
    ("first_sale_min", "typical real minutes of play before the first sale, in weeks with one"),
    ("first_sale_day", "typical day of the first sale"),
    ("own_sale_min", "typical real minutes of play before the first sale from the player's own harvest, in weeks with one"),
    ("own_sale_day", "typical day of the first sale from the player's own harvest"),
    ("no_sale_pct", "share of weeks with no sale at all"),
    ("first_sale_target_pct", "share of weeks that met both first-sale targets: the first sale on the target day, and the first from your own harvest inside the target minutes"),
    ("ripe_minute", "typical game minute the first plant turned ripe (minute 0 is midnight before day 1)"),
    ("harvest_g", "typical weight of the first harvest, in grams"),
    ("harvests", "plants cut in the week, on average"),
    ("sales", "bags sold, on average"),
    ("grams_sold", "typical grams sold"),
    ("money_in", "typical money from sales, in dollars"),
    ("grams_left", "typical grams still unsold the morning after rent day"),
    ("turned_down_before_harvest", "order texts turned down before the first harvest, on average"),
    ("turned_down", "order texts turned down in the week, on average"),
    ("missed_asleep", "texts and knocks missed asleep, on average"),
    ("missed_awake", "knocks a waking player didn't get to, on average"),
    ("walked_away", "regulars who walked away at the door, on average"),
    ("weight_remarks", "remarks about a light or heavy bag, on average"),
    ("awake_min", "typical real minutes of play up to rent day"),
    ("busy_pct", "typical share of waking time spent on chores"),
    ("idle_pct", "typical share of waking time with nothing to do"),
    ("waiting_pct", "typical share of waking time waiting for a knock that's coming"),
    ("neglect_pct", "typical share of waking time something needed doing and wasn't done"),
    ("longest_idle_min", "typical longest stretch of nothing to do, in real minutes"),
    ("idle_min", "typical real minutes with nothing at all to do, over the week"),
    ("idle_early_min", "typical real minutes with nothing to do on the days before the first plant is cut"),
    ("died_pct", "share of weeks in which a plant died"),
    ("problems", "disagreements between the systems over all weeks (always 0 when the systems fit)"),
]
METRIC_NAMES = [name for name, _ in METRICS]


def percentile(values, share):
    ordered = sorted(values)
    if not ordered:
        return None
    position = share * (len(ordered) - 1)
    low = math.floor(position)
    high = math.ceil(position)
    return ordered[low] + (ordered[high] - ordered[low]) * (position - low)


def rounded(value, places):
    if value is None:
        return None
    value = round(value, places)
    return int(value) if places == 0 else value


def summarize(raw, targets, group="players"):
    fields = raw["fields"]
    rent = raw["rent_cents"] / 100.0
    day_low, day_high = targets["FirstSaleDay"]["low"], targets["FirstSaleDay"]["high"]
    own_low, own_high = targets["OwnSaleRealMinutes"]["low"], targets["OwnSaleRealMinutes"]["high"]
    summaries = []
    for weeks in raw[group].values():
        column = {name: [week[index] for week in weeks] for index, name in enumerate(fields)}
        count = len(weeks)
        paid = column["rent_paid"]
        margins = [cash / 100.0 - (0.0 if was_paid else rent) for cash, was_paid in zip(column["cash_cents"], paid)]
        sold = [minutes for minutes in column["first_sale_real"] if minutes >= 0]
        sale_days = [math.floor(minute / 1440) + 1 for minute in column["first_sale_minute"] if minute >= 0]
        own_sold = [minutes for minutes in column["own_sale_real"] if minutes >= 0]
        own_days = [math.floor(minute / 1440) + 1 for minute in column["own_sale_minute"] if minute >= 0]
        on_target = sum(1 for first, own in zip(column["first_sale_minute"], column["own_sale_real"])
                        if first >= 0 and day_low <= math.floor(first / 1440) + 1 <= day_high and own >= 0 and own_low <= own <= own_high)
        ripe = [minute for minute in column["ripe_minute"] if minute >= 0]
        harvest = [grams for grams, minute in zip(column["harvest_grams"], column["harvest_minute"]) if minute >= 0]
        missed = [texts + knocks for texts, knocks in zip(column["texts_missed_asleep"], column["knocks_missed_asleep"])]
        median = statistics.median
        mean = statistics.fmean
        summary = {
            "rent_paid_pct": rounded(100.0 * sum(paid) / count, 0),
            "margin": rounded(median(margins), 0),
            "margin_bad": rounded(percentile(margins, 0.1), 0),
            "margin_good": rounded(percentile(margins, 0.9), 0),
            "first_sale_min": rounded(median(sold), 1) if sold else None,
            "first_sale_day": rounded(median(sale_days), 0) if sale_days else None,
            "own_sale_min": rounded(median(own_sold), 1) if own_sold else None,
            "own_sale_day": rounded(median(own_days), 0) if own_days else None,
            "no_sale_pct": rounded(100.0 * (count - len(sold)) / count, 0),
            "first_sale_target_pct": rounded(100.0 * on_target / count, 0),
            "ripe_minute": rounded(median(ripe), 0) if ripe else None,
            "harvest_g": rounded(median(harvest), 1) if harvest else 0.0,
            "harvests": rounded(mean(column["harvests"]), 1),
            "sales": rounded(mean(column["sales"]), 1),
            "grams_sold": rounded(median(column["grams_sold"]), 1),
            "money_in": rounded(median(column["money_in_cents"]) / 100.0, 0),
            "grams_left": rounded(median(column["grams_left"]), 1),
            "turned_down_before_harvest": rounded(mean(column["texts_turned_down_before_harvest"]), 1),
            "turned_down": rounded(mean(column["texts_turned_down"]), 1),
            "missed_asleep": rounded(mean(missed), 1),
            "missed_awake": rounded(mean(column["knocks_missed_awake"]), 1),
            "walked_away": rounded(mean(column["walked_away"]), 1),
            "weight_remarks": rounded(mean(column["weight_remarks"]), 1),
            "awake_min": rounded(median(column["awake_real"]), 1),
            "busy_pct": rounded(100.0 * median(column["busy_share"]), 0),
            "idle_pct": rounded(100.0 * median(column["idle_share"]), 0),
            "waiting_pct": rounded(100.0 * median(column["waiting_share"]), 0),
            "neglect_pct": rounded(100.0 * median(column["neglect_share"]), 0),
            "longest_idle_min": rounded(median(column["longest_idle_real"]), 1),
            "idle_min": rounded(median(column["idle_real"]), 1),
            "idle_early_min": rounded(median(column["idle_real_early"]), 1),
            "died_pct": rounded(100.0 * sum(column["plant_died"]) / count, 0),
            "problems": int(sum(column["problems"])),
        }
        summaries.append([summary[name] for name in METRIC_NAMES])
    return summaries  # one list of metrics per player, in the week program's order


# ---------------------------------------------------------------------------
# Words


def format_value(lever, value):
    kind = lever["format"]
    if kind == "money":
        return f"${number_text(value)}"
    if kind == "share":
        return f"{round(value * 100)}%"
    if kind == "day":
        return f"day {number_text(value)}"
    if kind == "hour":
        return hour_text(int(value))
    if kind == "grams":
        return f"{number_text(value)} g"
    if kind == "minutes":
        return f"{number_text(value)} min"
    return number_text(value)


def describe_setting(levers_by_id, setting):
    if not setting:
        return "the tables as they stand"
    return ", ".join(f"{levers_by_id[lever_id]['name'].lower()} {format_value(levers_by_id[lever_id], value)}"
                     for lever_id, value in setting.items())


def hour_text(hour):
    return f"{hour % 12 or 12} {'a.m.' if hour < 12 else 'p.m.'}"


def clock(minute):
    if minute is None:
        return "never"
    minute = int(minute)
    return f"day {minute // 1440 + 1}, {hour_text((minute % 1440) // 60)}"


def money(dollars):
    if dollars is None:
        return "-"
    return f"${dollars}" if dollars >= 0 else f"-${-dollars}"


def git_text(*args):
    try:
        return subprocess.run(["git", "-C", str(REPO), *args], capture_output=True, text=True, check=True).stdout.strip()
    except (OSError, subprocess.CalledProcessError):
        return ""


# ---------------------------------------------------------------------------
# The sweep


def point_key(levers, setting):
    order = [lever["id"] for lever in levers]
    return "&".join(f"{lever_id}={number_text(setting[lever_id])}" for lever_id in order if lever_id in setting)


def build_settings(levers, values, with_pairs):
    settings = [{}]
    for lever in levers:
        for value in values[lever["id"]]:
            if value != lever["baseline"]:
                settings.append({lever["id"]: value})
    if with_pairs:
        for first in range(len(levers)):
            for second in range(first + 1, len(levers)):
                a, b = levers[first], levers[second]
                for value_a in values[a["id"]]:
                    for value_b in values[b["id"]]:
                        if value_a != a["baseline"] and value_b != b["baseline"]:
                            settings.append({a["id"]: value_a, b["id"]: value_b})
    return settings


def run_all(binary, weeks, levers, settings, targets):
    levers_by_id = {lever["id"]: lever for lever in levers}
    results = {}
    data_problems = {}
    players = None
    done = 0
    with sidebyside.pool() as pool:
        futures = {pool.submit(play, binary, weeks, levers_by_id, setting): setting for setting in settings}
        for future in concurrent.futures.as_completed(futures):
            setting = futures[future]
            raw = future.result()
            key = point_key(levers, setting)
            if raw["data_problems"]:
                data_problems[key] = raw["data_problems"]
            else:
                results[key] = summarize(raw, targets)
                players = players or list(raw["players"].keys())
                if not setting:
                    meta = raw
                    meta["choice_rows"] = dict(zip(raw.get("choices", {}).keys(), summarize(raw, targets, "choices")))
            done += 1
            if done % 100 == 0 or done == len(settings):
                print(f"  {done} of {len(settings)} settings played", file=sys.stderr)
    if "" not in results:
        problems = "\n  ".join(data_problems.get("", ["no result"]))
        raise SweepError(f"the tables as they stand don't load:\n  {problems}")
    return results, data_problems, players, meta


# ---------------------------------------------------------------------------
# The report


def metric(results, key, player_index, name):
    return results[key][player_index][METRIC_NAMES.index(name)] if key in results else None


def rent_cell(results, key, player, players):
    index = players.index(player)
    paid = metric(results, key, index, "rent_paid_pct")
    margin = metric(results, key, index, "margin")
    if paid is None:
        return "-"
    if margin is not None and margin < 0:
        return f"{paid}% · short {money(-margin)}"
    return f"{paid}% · {money(margin)} left"


def sale_cell(results, key, player, players):
    index = players.index(player)
    minutes = metric(results, key, index, "first_sale_min")
    day = metric(results, key, index, "first_sale_day")
    none = metric(results, key, index, "no_sale_pct")
    if minutes is None:
        return "no sale"
    text = f"{minutes:g} min (day {day})"
    if none:
        text += f", {none}% none"
    own = metric(results, key, index, "own_sale_min")
    own_day = metric(results, key, index, "own_sale_day")
    if (own, own_day) != (minutes, day):
        text += "; own harvest " + ("none" if own is None else f"{own:g} min (day {own_day})")
    return text


def minute_target(target):
    """'within 45 real minutes' or 'inside the 30 to 45 real minute target'."""
    if target["low"] <= 0:
        return f"within {target['high']:g} real minutes"
    return f"inside the {target['low']:g} to {target['high']:g} real minute target"


def lever_findings(lever, values, results, players, targets):
    """Plain sentences about what the lever does, worked out from the numbers."""
    lines = []
    keys = [point_key([lever], {lever["id"]: value}) if value != lever["baseline"] else "" for value in values]
    shown = [format_value(lever, value) for value in values]

    unchanged = []
    for index, player in enumerate(players):
        rows = [tuple(results[key][index][:METRIC_NAMES.index("problems")]) for key in keys if key in results]
        if rows and all(row == rows[0] for row in rows):
            unchanged.append(player)
    if len(unchanged) == len(players):
        timing = [(results[key][0][METRIC_NAMES.index("first_sale_min")], results[key][0][METRIC_NAMES.index("own_sale_min")])
                  for key in keys if key in results]
        if len(set(timing)) > 1:
            pass  # only real minutes move; said below
        else:
            lines.append("Changes nothing in the week for any player.")
    elif unchanged:
        lines.append(f"Changes nothing for the {', '.join(unchanged)} player{'s' if len(unchanged) > 1 else ''}.")

    # Players whose rent days look alike get one sentence.
    groups = {}
    for index, player in enumerate(players):
        if player in unchanged:
            continue
        paid = [results[key][index][0] if key in results else None for key in keys]
        always = tuple(shown[i] for i, share in enumerate(paid) if share is not None and share >= 95)
        never = tuple(shown[i] for i, share in enumerate(paid) if share is not None and share <= 5)
        sometimes = tuple(shown[i] for i, share in enumerate(paid) if share is not None and 5 < share < 95)
        groups.setdefault((always, never, sometimes), []).append(player)
    for (always, never, sometimes), group in groups.items():
        names = group[0] if len(group) == 1 else ", ".join(group[:-1]) + " and " + group[-1]
        who = f"The {names} player{'s' if len(group) > 1 else ''}"
        pays = "pays" if len(group) == 1 else "pay"
        if len(always) == len(values):
            lines.append(f"{who} {pays} the rent every time at every value.")
            continue
        if len(never) == len(values):
            lines.append(f"{who} never {pays} the rent at any value.")
            continue
        parts = []
        if always:
            parts.append(f"every time at {join_range(list(always), shown)}")
        if sometimes:
            parts.append(f"only sometimes at {join_range(list(sometimes), shown)}")
        if never:
            parts.append(f"never at {join_range(list(never), shown)}")
        sentence = parts[0] if len(parts) == 1 else ", ".join(parts[:-1]) + " and " + parts[-1]
        lines.append(f"{who} {pays} the rent {sentence}.")

    careful = players.index("careful") if "careful" in players else 0
    day_low, day_high = targets["FirstSaleDay"]["low"], targets["FirstSaleDay"]["high"]
    days = [results[key][careful][METRIC_NAMES.index("first_sale_day")] if key in results else None for key in keys]
    if len(set(days)) > 1:
        on_day = [shown[i] for i, day in enumerate(days) if day is not None and day_low <= day <= day_high]
        when = f"day {day_low:g}" if day_low == day_high else f"days {day_low:g} to {day_high:g}"
        if on_day:
            lines.append(f"The {players[careful]} player's first sale comes on {when} at {join_range(on_day, shown)}.")
        else:
            lines.append(f"The {players[careful]} player's first sale never comes on {when}.")
    own_target = targets["OwnSaleRealMinutes"]
    own = [results[key][careful][METRIC_NAMES.index("own_sale_min")] if key in results else None for key in keys]
    if len(set(own)) > 1:
        inside = [shown[i] for i, minutes in enumerate(own) if minutes is not None and own_target["low"] <= minutes <= own_target["high"]]
        if inside:
            lines.append(f"The {players[careful]} player's first sale from their own harvest is {minute_target(own_target)} at {join_range(inside, shown)}.")
        else:
            lines.append(f"The {players[careful]} player's first sale from their own harvest is never {minute_target(own_target)}.")
    return lines


def join_range(picked, everything):
    """'$100 to $140' when the picked values are side by side, else a list."""
    positions = [everything.index(value) for value in picked]
    if len(picked) > 2 and positions == list(range(positions[0], positions[0] + len(picked))):
        return f"{picked[0]} to {picked[-1]}"
    if len(picked) == 1:
        return picked[0]
    return ", ".join(picked[:-1]) + " and " + picked[-1]


def write_report(path, levers, values, results, data_problems, players, descriptions, targets, meta, weeks, commit, dirty):
    out = []
    write = out.append
    base = ""
    write("# Version one balance sweep")
    write("")
    write("What each of version one's main numbers does to the first week, for each kind of simulated player. "
          "Made by `bash Tools/balance-sweep.sh`, which changes one number at a time on a scratch copy of the tables "
          f"and plays {weeks} first weeks per player with the week playthrough test's own code. "
          "The real tables are never changed. Tuning is the designer's call: this only shows what a number does.")
    write("")
    stamp = f"Tables as of commit `{commit}`" if commit else "Tables as they stood"
    if dirty:
        stamp += ", with uncommitted changes under `Data/`"
    write(f"{stamp}. The interactive page, with every pair of numbers changed together, is at `Saved/Balance/week-one.html` after a run.")
    write("")
    write(f"**How to read it.** \"Rent\" cells say in how many of the {weeks} weeks the rent got paid, and the money left in a typical week "
          "(or how short the jar was). \"First sale\" is the real minutes of play before the first sale in a typical week, "
          "and before the first sale from the player's own harvest when that comes later (the stash jar sells first); "
          "sleeping skips time, so a player who goes to bed early gets there in fewer minutes. "
          f"The targets come from [the demo build order](../demo/one-room-demo.md): {targets['FirstSaleDay']['means'][0].lower()}"
          f"{targets['FirstSaleDay']['means'][1:-1]}, {targets['OwnSaleRealMinutes']['means'][0].lower()}"
          f"{targets['OwnSaleRealMinutes']['means'][1:-1]}, and a first rent that is tight but payable.")
    write("")
    write("## The players")
    write("")
    for player in players:
        write(f"- **{player}**: {descriptions.get(player, '(no description in Tools/balance/players.csv)')}")
    write("")
    write("## The week as the tables stand")
    write("")
    write("| Player | Harvest | Ripe | First sale | Rent | Bad week / good week | Sales | Unsold | Idle | Chores left undone |")
    write("| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |")
    idle_lines = ["| Player | Minutes played | Nothing to do | Of that, before the first cut | Longest stretch | Knocks not answered |",
                  "| --- | --- | --- | --- | --- | --- |"]
    for index, player in enumerate(players):
        row = dict(zip(METRIC_NAMES, results[base][index]))
        write(f"| {player} | {row['harvest_g']:g} g | {clock(row['ripe_minute'])} | {sale_cell(results, base, player, players)} | "
              f"{rent_cell(results, base, player, players)} | {money(row['margin_bad'])} / {money(row['margin_good'])} | "
              f"{row['sales']:g} | {row['grams_left']:g} g | {row['idle_pct']}% | {row['neglect_pct']}% |")
        idle_lines.append(f"| {player} | {row['awake_min']:g} min | {row['idle_min']:g} min | {row['idle_early_min']:g} min | "
                          f"{row['longest_idle_min']:g} min | {row['missed_awake'] + row['missed_asleep']:g} |")
    awake = metric(results, base, 0, "awake_min")
    write("")
    write(f"Rent day ends after about {awake:g} real minutes of play for the careful player. "
          f"{targets['RentDayRealMinutes']['means']}")
    write("")
    write("### Time with nothing to do")
    write("")
    write("Real minutes, in a typical week. \"Nothing to do\" is waking time with no chore, no text to answer and no knock coming that night. "
          "\"Knocks not answered\" counts customers who came and found nobody, asleep or awake, on average.")
    write("")
    for line in idle_lines:
        write(line)
    write("")
    choice_rows = meta.get("choice_rows") or {}
    if choice_rows and "careful" in players:
        careful = dict(zip(METRIC_NAMES, results[base][players.index("careful")]))
        write("## Which single choices decide the week")
        write("")
        write("The careful player with one habit changed, and nothing else. \"Change\" is the money left after rent against the careful player's "
              f"{money(careful['margin'])}; the biggest swings come first. A habit near the bottom is one the week doesn't punish or reward.")
        write("")
        write("| One habit changed | Rent | Change | Harvest | Sales | Unsold | Nothing to do |")
        write("| --- | --- | --- | --- | --- | --- | --- |")
        for name, numbers in sorted(choice_rows.items(), key=lambda item: -abs(dict(zip(METRIC_NAMES, item[1]))["margin"] - careful["margin"])):
            row = dict(zip(METRIC_NAMES, numbers))
            change = row["margin"] - careful["margin"]
            change_text = "none" if change == 0 else ("+" if change > 0 else "-") + money(abs(change))
            paid = f"{row['rent_paid_pct']}% · " + (f"{money(row['margin'])} left" if row["margin"] >= 0 else f"{money(-row['margin'])} short")
            write(f"| {name} | {paid} | {change_text} | {row['harvest_g']:g} g | {row['sales']:g} | {row['grams_left']:g} g | {row['idle_min']:g} min |")
        write("")
        rows = {name: dict(zip(METRIC_NAMES, numbers)) for name, numbers in choice_rows.items()}
        lost = [name for name, row in rows.items() if row["rent_paid_pct"] < 50]
        same = [name for name, row in rows.items() if row["margin"] == careful["margin"]]
        paid_shares = [dict(zip(METRIC_NAMES, results[base][index]))["rent_paid_pct"] for index in range(len(players))]
        write(f"- As the tables stand, every kind of player pays the rent in {min(paid_shares)} to {max(paid_shares)} of 100 weeks.")
        if lost:
            write("- Habits that lose the rent by themselves: " + "; ".join(name[0].lower() + name[1:] for name in lost) + ".")
        if same:
            write("- Habits that don't change the money at all: " + "; ".join(name[0].lower() + name[1:] for name in same) + ".")
        write("- These players never change their price in the middle of a week. One who lowers it after a regular walks away would do better than the "
              "rows for a price that's too high.")
        write("")
    write("## One number at a time")
    write("")
    for lever in levers:
        lever_values = values[lever["id"]]
        cells = ", ".join(f"`{column}`" for column in lever["columns"])
        rows = "every row" if lever["rows"] == ["*"] else ", ".join(f"`{row}`" for row in lever["rows"])
        how = {"set": "set to the value", "times": "multiplied by the value", "atleast": "raised to at least the value"}[lever["change"]]
        write(f"### {lever['name']}")
        write("")
        now = format_value(lever, lever["baseline"])
        write(f"{lever['means']} `{lever['table']}`, {rows}, {cells} ({how}). Now: **{now}**{'' if now.endswith('.') else '.'}")
        write("")
        for line in lever_findings(lever, lever_values, results, players, targets):
            write(f"- {line}")
        write("")
        write("| Value | " + " | ".join(players) + " |")
        write("| --- | " + " | ".join("---" for _ in players) + " |")
        for value in lever_values:
            key = "" if value == lever["baseline"] else point_key([lever], {lever["id"]: value})
            label = format_value(lever, value)
            label = f"**{label} (now)**" if key == "" else label
            if key in data_problems:
                write(f"| {label} | " + " | ".join("tables don't load" for _ in players) + " |")
                continue
            write(f"| {label} | " + " | ".join(rent_cell(results, key, player, players) for player in players) + " |")
        write("")
        timing = {sale_cell(results, "" if value == lever["baseline"] else point_key([lever], {lever["id"]: value}), players[0], players)
                  for value in lever_values}
        if len(timing) > 1:
            write("First sale:")
            write("")
            write("| Value | " + " | ".join(players) + " |")
            write("| --- | " + " | ".join("---" for _ in players) + " |")
            for value in lever_values:
                key = "" if value == lever["baseline"] else point_key([lever], {lever["id"]: value})
                if key in data_problems:
                    continue
                label = format_value(lever, value)
                label = f"**{label}**" if key == "" else label
                write(f"| {label} | " + " | ".join(sale_cell(results, key, player, players) for player in players) + " |")
            write("")
    write("## Checks")
    write("")
    disagreements = sum(row[METRIC_NAMES.index("problems")] for rows in results.values() for row in rows)
    write(f"- {len(results)} settings played, {len(results) * len(players) * weeks:,} weeks in all.")
    write(f"- Disagreements between the systems: {disagreements}." + ("" if disagreements == 0 else
          " Run `bash Tools/test-sim.sh` to see them; these numbers can't be trusted until it passes."))
    if data_problems:
        for key, problems in sorted(data_problems.items()):
            write(f"- `{key}`: the tables don't load: {problems[0]}")
    else:
        write("- Every value in `Tools/balance/levers.csv` loads cleanly.")
    write("")
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text("\n".join(out), encoding="utf-8")


# ---------------------------------------------------------------------------
# The page


def write_page(folder, levers, values, results, data_problems, players, descriptions, targets, meta, weeks, commit, dirty):
    folder.mkdir(parents=True, exist_ok=True)
    data = {
        "made": datetime.datetime.now(datetime.timezone.utc).strftime("%Y-%m-%d %H:%M UTC"),
        "commit": commit,
        "dirty": dirty,
        "weeks": weeks,
        "rent_day": meta["rent_day"],
        "targets": targets,
        "players": [{"id": player, "about": descriptions.get(player, "")} for player in players],
        "metrics": [{"id": name, "about": about} for name, about in METRICS],
        "levers": [{
            "id": lever["id"], "name": lever["name"], "means": lever["means"], "table": lever["table"],
            "rows": lever["rows"], "columns": lever["columns"], "change": lever["change"], "format": lever["format"],
            "now": lever["baseline"], "values": values[lever["id"]],
            "labels": [format_value(lever, value) for value in values[lever["id"]]],
            "keys": [number_text(value) for value in values[lever["id"]]],
            "findings": lever_findings(lever, values[lever["id"]], results, players, targets),
        } for lever in levers],
        "results": results,
        "broken": sorted(data_problems.keys()),
    }
    text = json.dumps(data, separators=(",", ":"))
    template = (CONFIG / "page.html").read_text(encoding="utf-8")
    marker = "/*SWEEP_DATA*/null"
    if marker not in template:
        raise SweepError("Tools/balance/page.html has lost its /*SWEEP_DATA*/null marker")
    # The long game's numbers, if Tools/long-game.sh has made them, go in both copies.
    long_game = REPO / "docs" / "balance" / "long-game.json"
    if long_game.is_file():
        template = template.replace("/*LONG_GAME*/null", long_game.read_text(encoding="utf-8").strip().replace("</", "<\\/"))
    # One file to open on the PC, with the numbers inside it...
    (folder / "week-one.html").write_text(template.replace(marker, text.replace("</", "<\\/")), encoding="utf-8")
    # ...and the page with its numbers beside it, as it's published for the phone.
    (folder / "page").mkdir(exist_ok=True)
    (folder / "page" / "index.html").write_text(template, encoding="utf-8")
    (folder / "page" / "week-one.json").write_text(text, encoding="utf-8")


# ---------------------------------------------------------------------------
# --try


def parse_tries(levers_by_id, asked):
    setting = {}
    for item in asked:
        if "=" not in item:
            raise SweepError(f"--try {item}: write it as Lever=Value, such as GrowSpeed=24")
        lever_id, text = item.split("=", 1)
        if lever_id not in levers_by_id:
            raise SweepError(f"--try {item}: no lever called {lever_id}. Levers: {', '.join(levers_by_id)}")
        try:
            setting[lever_id] = float(text)
        except ValueError:
            setting[lever_id] = math.nan
        if not math.isfinite(setting[lever_id]):
            raise SweepError(f"--try {item}: '{text}' isn't a number. Write it as Lever=Value, such as GrowSpeed=24")
    return setting


def try_setting(binary, weeks, levers, asked, targets):
    levers_by_id = {lever["id"]: lever for lever in levers}
    setting = parse_tries(levers_by_id, asked)
    before = play(binary, weeks, levers_by_id, {})
    after = play(binary, weeks, levers_by_id, setting)
    for raw, label in ((before, "now"), (after, "tried")):
        if raw["data_problems"]:
            raise SweepError(f"the tables ({label}) don't load: " + "; ".join(raw["data_problems"]))
    now, tried = summarize(before, targets), summarize(after, targets)
    print(f"\n{describe_setting(levers_by_id, setting)}, against the tables as they stand ({weeks} weeks per player):\n")
    shown = [("rent paid", "rent_paid_pct", "{}%"), ("money left after rent", "margin", "money"),
             ("first sale, real min", "first_sale_min", "{}"), ("own harvest's first sale, real min", "own_sale_min", "{}"),
             ("harvest", "harvest_g", "{} g"),
             ("unsold at the end", "grams_left", "{} g"), ("idle", "idle_pct", "{}%")]
    width = max(len(label) for label, _, _ in shown)
    for number, player in enumerate(before["players"]):
        print(f"  {player}")
        for label, name, style in shown:
            index = METRIC_NAMES.index(name)
            pair = []
            for value in (now[number][index], tried[number][index]):
                pair.append(money(value) if style == "money" else ("-" if value is None else style.format(f"{value:g}")))
            mark = "" if pair[0] == pair[1] else "   <- changed"
            print(f"    {label:<{width}}  {pair[0]:>9}  ->  {pair[1]:<9}{mark}")
    print()


# ---------------------------------------------------------------------------
# --comes-back


def rent_outcomes(raw, player):
    """For each of the player's weeks: (was the rent paid, dollars left after rent, below 0 how short)."""
    paid_at, cash_at = raw["fields"].index("rent_paid"), raw["fields"].index("cash_cents")
    return [(week[paid_at] == 1, (week[cash_at] - (0 if week[paid_at] else raw["rent_cents"])) / 100.0)
            for week in raw["players"][player]]


def compare_comes_back(binary, weeks, levers, asked):
    """Rent paid and the jar after rent, never away against back after a real day before every game
    morning. The same seeds are played both ways, so each week can be set against itself."""
    levers_by_id = {lever["id"]: lever for lever in levers}
    settings = [{}] + ([parse_tries(levers_by_id, asked)] if asked else [])
    with sidebyside.pool() as pool:
        jobs = [[pool.submit(play, binary, weeks, levers_by_id, setting, words) for words in ([], ["comes-back"])]
                for setting in settings]
        played = [[job.result() for job in pair] for pair in jobs]
    problems = 0
    print(f"\nBack after a real day before every game morning, against never away ({weeks} weeks per player, off -> on):")
    for setting, (off, on) in zip(settings, played):
        for raw in (off, on):
            if raw["data_problems"]:
                raise SweepError(f"the tables don't load for {describe_setting(levers_by_id, setting)}: " + "; ".join(raw["data_problems"]))
            problems += sum(week[raw["fields"].index("problems")] for rows in raw["players"].values() for week in rows)
        print(f"\n  {describe_setting(levers_by_id, setting)} (rent ${number_text(off['rent_cents'] / 100.0)}):")
        print(f"    {'player':<12}{'rent paid':>17}{'weeks won/lost':>16}{'median jar after rent':>23}{'average change':>16}{'weeks changed':>15}")
        for player in off["players"]:
            before, after = rent_outcomes(off, player), rent_outcomes(on, player)
            count = len(before)
            paid = [f"{100.0 * sum(was for was, _ in rows) / count:.1f}%" for rows in (before, after)]
            left = [money(rounded(statistics.median(dollars for _, dollars in rows), 0)) for rows in (before, after)]
            won = sum(now and not was for (was, _), (now, _) in zip(before, after))
            lost = sum(was and not now for (was, _), (now, _) in zip(before, after))
            change = statistics.fmean(now - was for (_, was), (_, now) in zip(before, after))
            shift = f"{'+' if change > 0 else '-' if change < 0 else ''}${abs(change):.2f}"
            differ = 100.0 * sum(one != other for one, other in zip(before, after)) / count
            print(f"    {player:<12}{paid[0] + ' -> ' + paid[1]:>17}{f'+{won} / -{lost}':>16}{left[0] + ' -> ' + left[1]:>23}"
                  f"{shift:>16}{f'{differ:.1f}%':>15}")
    print("\n  Jar after rent: dollars left once rent is paid; below $0 is how short the jar was.")
    if problems:
        print(f"Warning: {problems} disagreements between the systems. Run bash Tools/test-sim.sh.", file=sys.stderr)
    return 1 if problems else 0


# ---------------------------------------------------------------------------


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("--binary", required=True, help="the week program (Tools/balance-sweep.sh builds it)")
    parser.add_argument("--weeks", type=int, default=100)
    parser.add_argument("--no-pairs", action="store_true")
    parser.add_argument("--quick", action="store_true")
    parser.add_argument("--try", dest="tries", action="append", default=[], metavar="LEVER=VALUE")
    parser.add_argument("--comes-back", action="store_true")
    args = parser.parse_args()

    binary = Path(args.binary)
    levers = load_levers()
    targets = load_targets()
    descriptions = load_players()
    values = {}
    for lever in levers:
        lever["baseline"] = round(baseline_of(lever, REPO), 6)
        values[lever["id"]] = sweep_values(lever, lever["baseline"])

    if args.comes_back:
        return compare_comes_back(binary, args.weeks, levers, args.tries)

    if args.tries:
        try_setting(binary, args.weeks, levers, args.tries, targets)
        return 0

    weeks = 5 if args.quick else args.weeks
    with_pairs = not (args.quick or args.no_pairs)
    settings = build_settings(levers, values, with_pairs)
    print(f"Playing {len(settings)} settings x {weeks} weeks per player...", file=sys.stderr)
    results, data_problems, players, meta = run_all(binary, weeks, levers, settings, targets)
    missing = [player for player in players if player not in descriptions]
    if missing:
        print(f"Note: Tools/balance/players.csv has no description for {', '.join(missing)}", file=sys.stderr)

    disagreements = sum(row[METRIC_NAMES.index("problems")] for rows in results.values() for row in rows)
    if args.quick:
        # --comes-back's weeks too, so that they can't stop working unnoticed.
        back = play(binary, weeks, {}, {}, ["comes-back"])
        disagreements += sum(row[METRIC_NAMES.index("problems")] for row in summarize(back, targets))
        print(f"Quick check: {len(results)} settings played, {disagreements} disagreements between the systems, "
              f"{len(data_problems)} settings whose tables don't load.")
        return 1 if disagreements or "" not in results else 0

    commit = git_text("rev-parse", "--short", "HEAD")
    dirty = bool(git_text("status", "--porcelain", "--", "Data/**/*.csv"))  # a changed table, not a changed readme
    report = REPO / "docs" / "balance" / "week-one.md"
    write_report(report, levers, values, results, data_problems, players, descriptions, targets, meta, weeks, commit, dirty)
    page_folder = REPO / "Saved" / "Balance"
    write_page(page_folder, levers, values, results, data_problems, players, descriptions, targets, meta, weeks, commit, dirty)
    print(f"\nWrote {report.relative_to(REPO)} and {(page_folder / 'week-one.html').relative_to(REPO)}")
    print(f"Open the page in a browser: xdg-open {(page_folder / 'week-one.html').relative_to(REPO)}")
    if disagreements:
        print(f"Warning: {disagreements} disagreements between the systems. Run bash Tools/test-sim.sh.", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sidebyside.stop_as_ctrl_c_does()
    try:
        sys.exit(main())
    except SweepError as error:
        print(f"balance sweep: {error}", file=sys.stderr)
        sys.exit(1)
    except KeyboardInterrupt:
        print("balance sweep: stopped before it was done.", file=sys.stderr)
        sys.exit(130)
