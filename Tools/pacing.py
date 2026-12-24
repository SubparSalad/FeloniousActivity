#!/usr/bin/env python3
"""Works out how long the climb from a broke start to the way out takes, in real hours.

It reads the progression tables in Data/Progression (DT_Pacing, DT_Rungs,
DT_SkillRules, DT_SkillXp, DT_Skills, DT_Backgrounds) plus DT_Recipes and
DT_PlantStrains, and answers three questions for each pacing in DT_Pacing:

  1. When does each rung of the ladder start, and when is the first $1,000 earned?
     Money is simulated one in-game day at a time: weekly sales ramp from a rung's
     SalesStartPerWeekUSD to SalesFullPerWeekUSD over RampWeeks, the rung keeps
     MarginPercent of sales, pays UpkeepPerWeekUSD, and moves up once savings
     reach MoveUpUSD and MinWeeks have passed (the step up spends MoveUpUSD).
  2. When does the first plant you grew yourself come in?
  3. How long does practice take to reach skill levels 2, 5, 7 and 10, self-taught
     and with a teacher, and what does a sentenced year inside give?

Both pacings share one economy per in-game day: only the clock differs. Real hours
are in-game days x RealMinutesPerGameDay x AwakeShare / 60.

Run it from anywhere:   python3 Tools/pacing.py
Markdown for the doc:   python3 Tools/pacing.py --markdown
Check the targets:      python3 Tools/pacing.py --check
  (each rung must start within 25% of its TargetStartDay, and the first $1,000 must
  land inside the pacing's FirstThousandMinHours to FirstThousandMaxHours band.
  Tools/check-repo.sh runs this, so GitHub checks every push.)
Only the Python standard library is used.
"""

import argparse
import csv
import math
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DATA = ROOT / "Data"
TOLERANCE = 0.25
MAX_DAYS = 2000
LEVELS = (2, 5, 7, 10)


def read(relative):
    path = DATA / relative
    with path.open(encoding="utf-8-sig", newline="") as handle:
        rows = list(csv.DictReader(handle))
    return {row["Name"]: row for row in rows}, [row["Name"] for row in rows]


def number(row, column):
    return float(row[column])


def xp_for_level(rules, level):
    """Total practice to reach a level, the crafting model's curve (CraftModel.cpp)."""
    first, growth = number(rules, "XpFirstLevel"), number(rules, "XpGrowth")
    if level <= 0:
        return 0.0
    if growth == 1:
        return first * level
    return first * (growth ** level - 1) / (growth - 1)


def repeated_xp(xp, times, repeats, falloff):
    """XP from doing one thing `times` times in a day: full XP for the first
    `repeats`, then each repeat is worth `falloff` times the last."""
    full = min(times, repeats)
    extra = max(0.0, times - repeats)
    total = full * xp
    if extra > 0:
        whole = int(extra)
        total += xp * sum(falloff ** k for k in range(1, whole + 1))
        total += xp * (falloff ** (whole + 1)) * (extra - whole)
    return total


def daily_xp(skill, rules, xp_rows, recipes, inside):
    """Practice per in-game day in one skill, for a player doing it as their main job.
    Lessons are counted separately (they lift the self-taught cap)."""
    scale = number(rules, "SkillXpScale")
    repeats, falloff = number(rules, "RepeatsBeforeFalloff"), number(rules, "RepeatFalloff")
    total = 0.0
    for row in xp_rows.values():
        if row["Skill"] != skill or row["Kind"] == "Lesson":
            continue
        if (row["bInside"] == "True") != inside:
            continue
        times = number(row, "TypicalPerDay")
        if row["Kind"] == "Recipe":
            xp = number(recipes[row["Source"]], "Xp")
        else:
            xp = number(row, "Xp")
        if row["Kind"] in ("Event", "Recipe"):
            total += repeated_xp(xp, times, repeats, falloff)
        else:
            total += xp * times  # study is per in-game hour and doesn't fall off
    return total * scale


def days_to_level(level, per_day, rules, taught):
    """In-game days of practice from level 0. Self-taught practice above SelfTaughtCap
    counts at AboveCapShare; a teacher's lessons lift the cap, one level per lesson."""
    if per_day <= 0:
        return math.inf
    cap = int(number(rules, "SelfTaughtCap"))
    share = number(rules, "AboveCapShare")
    if taught or level <= cap:
        return xp_for_level(rules, level) / per_day
    below = xp_for_level(rules, cap) / per_day
    above = (xp_for_level(rules, level) - xp_for_level(rules, cap)) / (per_day * share) if share > 0 else math.inf
    return below + above


def climb(pacing, rungs, order, backgrounds):
    """Simulates the money, one in-game day at a time. Returns (rung start days, first $1,000 day)."""
    savings = number(backgrounds[pacing["Background"]], "StartingCashUSD")
    earned = 0.0
    starts = {}
    first_thousand = None
    index, entered = 0, 0
    starts[order[0]] = 0
    for day in range(MAX_DAYS):
        rung = rungs[order[index]]
        since = day - entered
        ramp_days = max(1.0, number(rung, "RampWeeks") * 7)
        start, full = number(rung, "SalesStartPerWeekUSD"), number(rung, "SalesFullPerWeekUSD")
        weekly = start + (full - start) * min(1.0, since / ramp_days)
        profit = weekly / 7 * number(rung, "MarginPercent") / 100 - number(rung, "UpkeepPerWeekUSD") / 7
        savings += profit
        earned += profit
        if first_thousand is None and earned >= 1000:
            first_thousand = day + 1
        last = index + 1 >= len(order)
        if not last and savings >= number(rung, "MoveUpUSD") and since + 1 >= number(rung, "MinWeeks") * 7:
            savings -= number(rung, "MoveUpUSD")
            index += 1
            entered = day + 1
            starts[order[index]] = entered
            if index + 1 >= len(order):
                break
    return starts, first_thousand


def hours(days, pacing):
    if days is None or days == math.inf:
        return math.inf
    return days * number(pacing, "RealMinutesPerGameDay") * number(pacing, "AwakeShare") / 60


def crop_days(pacing, strains):
    strain = strains[pacing["StarterStrain"]]
    bio = sum(number(strain, c) for c in ("GerminationDays", "SeedlingDays", "VegDays", "FloweringDays"))
    return bio / number(pacing, "BiologySpeed")


def fmt(value, digits=1):
    if value is None or value == math.inf:
        return "never"
    return f"{value:.{digits}f}"


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--check", action="store_true", help="fail if a target is missed")
    parser.add_argument("--markdown", action="store_true", help="print markdown tables for docs/design/progression.md")
    args = parser.parse_args()

    try:
        pacings, pacing_order = read("Progression/DT_Pacing.csv")
        rungs, _ = read("Progression/DT_Rungs.csv")
        skill_rules, _ = read("Progression/DT_SkillRules.csv")
        xp_rows, _ = read("Progression/DT_SkillXp.csv")
        skills, skill_order = read("Progression/DT_Skills.csv")
        backgrounds, _ = read("Progression/DT_Backgrounds.csv")
        recipes, _ = read("Crafting/DT_Recipes.csv")
        strains, _ = read("Growing/DT_PlantStrains.csv")
    except (OSError, KeyError) as error:
        print(f"  ✗ Pacing: a table could not be read ({error}).")
        return 1

    order = sorted(rungs, key=lambda name: number(rungs[name], "Order"))
    problems = []
    md = args.markdown
    out = []

    # 1. The climb.
    results = {}
    for name in pacing_order:
        pacing = pacings[name]
        starts, first = climb(pacing, rungs, order, backgrounds)
        results[name] = (starts, first)
        low, high = number(pacing, "FirstThousandMinHours"), number(pacing, "FirstThousandMaxHours")
        got = hours(first, pacing)
        if not low <= got <= high:
            problems.append(f"{name}: the first $1,000 comes at {fmt(got)} real hours, outside {low:g} to {high:g}.")
        for rung in order:
            target = number(rungs[rung], "TargetStartDay")
            day = starts.get(rung)
            if day is None:
                problems.append(f"{name}: rung {rung} is never reached in {MAX_DAYS} in-game days.")
            elif target > 0 and abs(day - target) > TOLERANCE * target:
                problems.append(f"{name}: rung {rung} starts on day {day}, more than 25% from its target day {target:g}.")

    if md:
        out.append("| Rung | Target day | Starts on day | " + " | ".join(f"{p} hours" for p in pacing_order) + " |")
        out.append("| --- | --- | --- | " + " | ".join("---" for _ in pacing_order) + " |")
    else:
        out.append("The climb (in-game days are the same in every pacing; hours differ):")
    first_name = pacing_order[0]
    for rung in order:
        day = results[first_name][0].get(rung)
        cells = [fmt(hours(results[p][0].get(rung), pacings[p])) for p in pacing_order]
        target = number(rungs[rung], "TargetStartDay")
        if md:
            out.append(f"| {rungs[rung]['DisplayName']} | {target:g} | {day} | " + " | ".join(cells) + " |")
        else:
            out.append(f"  {rung:<10} target day {target:>4g}, starts day {day!s:>4}: "
                       + ", ".join(f"{p} {c} h" for p, c in zip(pacing_order, cells)))
    first_day = results[first_name][1]
    cells = [fmt(hours(results[p][1], pacings[p])) for p in pacing_order]
    if md:
        out.append(f"| First $1,000 earned | | {first_day} | " + " | ".join(cells) + " |")
    else:
        out.append(f"  First $1,000 earned on day {first_day}: "
                   + ", ".join(f"{p} {c} h" for p, c in zip(pacing_order, cells)))
    for p in pacing_order:
        crop = crop_days(pacings[p], strains)
        weeks = hours(order and results[p][0].get(order[-1]), pacings[p]) / number(pacings[p], "PlayHoursPerWeek")
        line = (f"{p}: first own {pacings[p]['StarterStrain']} crop after {crop:.1f} in-game days "
                f"({fmt(hours(crop, pacings[p]))} h); the way out after about {weeks:.0f} weeks "
                f"at {number(pacings[p], 'PlayHoursPerWeek'):g} hours a week.")
        out.append(("- " if md else "  ") + line)
    out.append("")

    # 2. Skills.
    for p in pacing_order:
        pacing = pacings[p]
        rules = skill_rules[pacing["SkillRules"]]
        if md:
            out.append(f"**{p}** (skill rules {pacing['SkillRules']}): real hours of play to each level, "
                       "self-taught / with a teacher's lessons.")
            out.append("")
            out.append("| Skill | XP per in-game day | " + " | ".join(f"Level {l}" for l in LEVELS) + " | A year inside |")
            out.append("| --- | --- | " + " | ".join("---" for _ in LEVELS) + " | --- |")
        else:
            out.append(f"Skills, {p} (real hours to each level, self-taught / taught):")
        per_year = number(rules, "InsideDaysPerYear")
        for skill in skill_order:
            per_day = daily_xp(skill, rules, xp_rows, recipes, inside=False)
            inside = daily_xp(skill, rules, xp_rows, recipes, inside=True) * per_year
            level_inside = 0
            while level_inside < int(number(rules, "MaxSkillLevel")) and xp_for_level(rules, level_inside + 1) <= inside:
                level_inside += 1
            if per_day <= 0 and inside <= 0:
                note = "no practice rows yet (its recipes come with its release)"
                if md:
                    out.append(f"| {skills[skill]['DisplayName']} | 0 | " + " | ".join("" for _ in LEVELS) + f" | {note} |")
                else:
                    out.append(f"  {skill:<13} {note}")
                continue
            cells = []
            for level in LEVELS:
                alone = hours(days_to_level(level, per_day, rules, taught=False), pacing)
                taught = hours(days_to_level(level, per_day, rules, taught=True), pacing)
                cells.append(fmt(alone, 0) if alone == taught else f"{fmt(alone, 0)} / {fmt(taught, 0)}")
            inside_text = f"{inside:.0f} XP, level {level_inside}" if inside > 0 else "nothing"
            if md:
                out.append(f"| {skills[skill]['DisplayName']} | {per_day:.1f} | " + " | ".join(cells) + f" | {inside_text} |")
            else:
                out.append(f"  {skill:<13} {per_day:5.1f} XP/day  " + "  ".join(
                    f"L{l} {c}" for l, c in zip(LEVELS, cells)) + f"  inside: {inside_text}")
        out.append("")

    if not args.check or md:
        print("\n".join(out).rstrip())
    if args.check:
        if problems:
            for line in problems:
                print(f"  ✗ Pacing: {line}")
            return 1
        print(f"  ✓ Pacing: {len(pacing_order)} pacing(s) meet their targets.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
