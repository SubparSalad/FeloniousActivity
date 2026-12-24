#!/usr/bin/env python3
"""Works out what happens after an arrest, and checks that getting caught stays fair.

It reads the custody tables in Data/Custody plus the law, bill and gear tables, and
answers four questions from docs/design/after-the-arrest.md:

  1. How long is it from the handcuffs to the street, the first time and later on?
  2. Can a player with no money always get out, pay the rent and start again, without the arrest paying them?
  3. How does each way of playing the week on bail end, for a few typical cases?
  4. How long is each sentence, in in-game days and real time on the full game's clock?

The typical cases below are the usual arrests from 2,000 simulated stage 2 cases played
with the case file's own code (docs/design/after-the-arrest.md, "How the numbers were chosen").
Their strength is worked out here with the same rule as the case file: each kind up to its
MaxStrength, plus CorroborationPercent for each independent source past the first.

Run it from anywhere:   python3 Tools/caught.py
Markdown for the doc:   python3 Tools/caught.py --markdown
Check the promises:     python3 Tools/caught.py --check
  (Tools/check-repo.sh runs this, so GitHub checks every push.)
Only the Python standard library is used.
"""

import argparse
import csv
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DATA = ROOT / "Data"

# The promises docs/design/after-the-arrest.md makes.
FIRST_ARREST_MAX_MINUTES = 12
REPEAT_ARREST_MAX_MINUTES = 6
MAX_HOURS_AT_HOME = 6       # the week on bail, or a sentence served at home, on the default clock
FULL_WORK_MAX_RUNG = 3      # probation: a first street case with a week's honest work
NO_WORK_WORST_KIND = "County"  # a first arrest with no work at all never ends in prison

SEIZED = ("ProductSeized", "GrowSeized", "PackagingSeized", "CashSeized", "PhoneSeized", "NotebookSeized")
RELEASES = ["Stage1", "Stage2", "Stage3", "Stage4", "Update1", "Update2", "Update3", "Update4", "Update5", "Later"]

# Typical cases: the evidence in the file, and what the search warrant was built from.
# Fading, waiting on the lab and older evidence are already taken off.
CASES = {
    "Two sales to Mitch": {
        "file": {"UndercoverBuy": 40, "SmellComplaint": 6, "NeighborTip": 3}, "warrant": {}, "priors": 0},
    "Three sales to Mitch": {
        "file": {"UndercoverBuy": 60, "SmellComplaint": 6, "NeighborTip": 3}, "warrant": {}, "priors": 0},
    "First raid": {
        "file": {"UndercoverBuy": 40, "SmellComplaint": 9, "NeighborTip": 3,
                 "ProductSeized": 40, "GrowSeized": 40, "PackagingSeized": 15},
        "warrant": {"UndercoverBuy": 35, "SmellComplaint": 7, "NeighborTip": 1.6}, "priors": 0},
    "Second raid, one conviction": {
        "file": {"UndercoverBuy": 40, "SmellComplaint": 9, "NeighborTip": 3,
                 "ProductSeized": 40, "GrowSeized": 40, "PackagingSeized": 15},
        "warrant": {"UndercoverBuy": 35, "SmellComplaint": 7, "NeighborTip": 1.6}, "priors": 1},
}


def read(relative):
    with (DATA / relative).open(encoding="utf-8-sig", newline="") as handle:
        return {row["Name"]: row for row in csv.DictReader(handle)}


def number(row, column):
    return float(row[column])


class Tables:
    """Every table the sums need, for one stage (a DT_CustodyRules row)."""

    def __init__(self, stage="Stage2"):
        self.stage = stage
        self.rules = read("Custody/DT_CustodyRules.csv")[stage]
        self.scenes = read("Custody/DT_CustodyScenes.csv")
        self.routes = read("Custody/DT_ReleaseRoutes.csv")
        self.conditions = read("Custody/DT_Conditions.csv")
        self.spots = read("Custody/DT_WeakSpots.csv")
        self.work = read("Custody/DT_DefenseWork.csv")
        self.lawyers = read("Custody/DT_Lawyers.csv")
        self.deals = read("Custody/DT_Deals.csv")
        self.ladder = read("Custody/DT_SentenceLadder.csv")
        self.factors = read("Custody/DT_SentenceFactors.csv")
        self.evidence = read("Law/DT_CaseEvidence.csv")
        self.charges = read("Law/DT_CaseCharges.csv")
        self.warrants = read("Law/DT_CaseWarrants.csv")
        self.case_rules = read("Law/DT_CaseRules.csv").get(stage) or read("Law/DT_CaseRules.csv")["Stage3"]
        self.skill_rules = read("Progression/DT_SkillRules.csv")["Standard"]
        self.bills = read("Economy/DT_Bills.csv")
        self.packages = read("Economy/DT_PackageSizes.csv")
        self.pacing = read("Progression/DT_Pacing.csv")
        self.equipment = read("Growing/DT_Equipment.csv")
        self.game = read("Core/DT_GameRules.csv")["FullGame"]

    def here(self, row):
        """Is this row's release already in the game at this stage?"""
        return RELEASES.index(row["Release"]) <= RELEASES.index(self.rules["Release"])


# ---- The case ---------------------------------------------------------------------------

def strength(tables, kinds):
    """The case's strength, the case file's rule (CaseModel.cpp, CaseStrength)."""
    total, sources = 0.0, {}
    for kind, amount in kinds.items():
        row = tables.evidence[kind]
        counted = min(amount, number(row, "MaxStrength"))
        total += counted
        sources[row["Source"]] = sources.get(row["Source"], 0.0) + counted
    counts_from = number(tables.case_rules, "SourceCountsFrom")
    independent = sum(1 for amount in sources.values() if amount > 0 and amount >= counts_from)
    extra = min(max(independent - 1, 0), number(tables.case_rules, "MaxCorroboratingSources"))
    return total * (1 + extra * number(tables.case_rules, "CorroborationPercent") / 100)


def filed(tables, kinds):
    """The charges the evidence carries: the most severe one of each group."""
    best = {}
    for name, row in tables.charges.items():
        if not tables.here(row) or number(row, "MinGrams") > 0 or number(row, "MinTrackStrength") > 0:
            continue  # typical cases are never a kilogram, and money charges are stage 3
        needs = [row[column] for column in ("NeedsEvidence", "AlsoNeeds") if row[column] != "None"]
        if all(kinds.get(kind, 0) > 0 for kind in needs):
            group = row["Group"]
            if group not in best or number(row, "Severity") > number(tables.charges[best[group]], "Severity"):
                best[group] = name
    return list(best.values())


def bail(tables, charges, priors, ties=0, missed_court=False):
    rules = tables.rules
    total = sum(number(tables.charges[name], "BailUSD") for name in charges)
    total *= 1 + priors * number(rules, "BailPerPriorPercent") / 100
    if missed_court:
        total *= 1 + number(rules, "BailMissedCourtPercent") / 100
    off = min(ties * number(rules, "BailPerTiePercent"), number(rules, "BailMaxTiesPercent"))
    return total * (1 - off / 100)


def flat_no(tables):
    """Where a judge stops saying "come back with more" and says no. A search whose warrant
    falls under it falls too, and so does a case with less than this left."""
    return number(tables.case_rules, "ProbableCauseAt") * number(tables.warrants["Search"], "ComeBackShare")


def argue(tables, case, worked):
    """What is left after the rulings. worked maps an evidence kind to True when something
    from before the arrest helps it. Returns (evidence left, did the search fall)."""
    def share(kind):
        if kind not in worked:
            return 1.0
        return number(tables.spots[kind], "KeepsShareHelped" if worked[kind] else "KeepsShare")

    def after(kinds):
        return {kind: min(amount, number(tables.evidence[kind], "MaxStrength")) * share(kind)
                for kind, amount in kinds.items()}

    left, fell = after(case["file"]), False
    if case["warrant"]:
        fell = strength(tables, after(case["warrant"])) < flat_no(tables)
        if fell:
            left = {kind: amount for kind, amount in left.items() if kind not in SEIZED}
    return left, fell


# ---- The sentence -----------------------------------------------------------------------

def guilty_chance(tables, left, lawyer):
    rules, lines = tables.rules, tables.case_rules
    low, high = number(lines, "ProbableCauseAt"), number(lines, "BeyondDoubtAt")
    at_low, at_high = number(rules, "GuiltyAtProbableCausePercent"), number(rules, "GuiltyAtBeyondDoubtPercent")
    chance = at_low + (left - low) / (high - low) * (at_high - at_low)
    chance = min(chance, at_high) - number(tables.lawyers[lawyer], "GuiltyCutPercent")
    return min(max(chance, number(rules, "GuiltyMinPercent")), number(rules, "GuiltyMaxPercent"))


def view_rungs(tables, points):
    rules = tables.rules
    if points < number(rules, "ViewRungUpBelow"):
        return number(tables.factors["BadView"], "Rungs")
    down = min(max(points, 0) // number(rules, "ViewPointsPerRung"), number(rules, "ViewMaxRungsDown"))
    return down * number(tables.factors["GoodView"], "Rungs")


def rung(tables, charges, priors, points=0, deal=0, lost=False, on_bail=False):
    if not charges:
        return 0
    worst = max(int(number(tables.charges[name], "Severity")) for name in charges)
    value = number(tables.factors[f"Severity{worst}"], "Rungs")
    value += number(tables.factors["MoreCharges"], "Rungs") if len(charges) > 1 else 0
    value += min(priors, number(tables.factors["Prior"], "MaxTimes")) * number(tables.factors["Prior"], "Rungs")
    value += number(tables.factors["ArrestedOnBail"], "Rungs") if on_bail else 0
    value += number(tables.factors["LostInCourt"], "Rungs") if lost else 0
    value += view_rungs(tables, points) - deal
    top = max(int(number(row, "Rung")) for row in tables.ladder.values() if tables.here(row))
    if priors == 0 and worst <= 3:
        top = min(top, number(tables.rules, "FirstArrestMaxRung"))
    return int(min(max(value, 1), top))


def sentence(tables, step, priors=0):
    """The ladder row for a rung: the newest one this stage has that the player qualifies for."""
    fits = [(RELEASES.index(row["Release"]), -number(row, "MaxPriors"), name) for name, row in tables.ladder.items()
            if tables.here(row) and int(number(row, "Rung")) == step and priors <= number(row, "MaxPriors")]
    return max(fits)[2] if fits else None


def endings(tables, case, worked, points, lawyer):
    """Every way the case can end, as {choice: (rung expected, what it says)}."""
    priors = case["priors"]
    before = filed(tables, case["file"])
    left, fell = argue(tables, case, worked)
    after_strength = strength(tables, left)
    after = filed(tables, left) if after_strength >= flat_no(tables) else []
    weak = after_strength < number(tables.case_rules, "BeyondDoubtAt")
    severity = max(number(tables.charges[name], "Severity") for name in before)
    result = {}

    def deal(name, charges, points_then):
        row = tables.deals[name]
        if not tables.here(row) or severity > number(row, "MaxSeverity"):
            return None
        down = number(row, "RungsDownWeak" if weak else "RungsDownStrong")
        return rung(tables, charges, priors, points_then, deal=down)

    today = deal("Today", before, 0)
    if today is not None:
        result["Take it today"] = (today, today, None)
    midweek = deal("Midweek", before, points)
    if midweek is not None:
        result["Take the midweek call"] = (midweek, midweek, None)
    if not after:
        for choice in ("Take the last offer", "Make them prove it"):
            result[choice] = (0, 0, None)
    else:
        steps = deal("CourthouseSteps", after, points)
        if steps is not None:
            result["Take the last offer"] = (steps, steps, None)
        chance = guilty_chance(tables, after_strength, lawyer)
        lost = rung(tables, after, priors, points, lost=True)
        result["Make them prove it"] = (chance / 100 * lost, lost, chance)
    return {"before": strength(tables, case["file"]), "after": after_strength, "fell": fell,
            "charges": before, "choices": result}


# ---- Time and money ---------------------------------------------------------------------

def custody_minutes(tables, column):
    return sum(number(row, column) for row in tables.scenes.values()
               if row["Phase"] == "Custody" and tables.here(row))


def restart_cost(tables):
    """One plant's worth of starter gear, bought new, and a week's rent."""
    gear = sum(number(row, "PriceUSD") for row in tables.equipment.values()
               if int(number(row, "Version")) == 1 and row["Kind"] in ("Starter", "Consumable"))
    return gear, number(tables.bills["Rent"], "FixedAmountUSD")


def play_hours(tables, days, pacing=None):
    """Real hours that in-game days at home take, on the full game's default solo clock."""
    rows = tables.pacing.values()
    row = tables.pacing[pacing] if pacing else next(row for row in rows if row["bDefaultSolo"] == "True")
    return days * number(row, "RealMinutesPerGameDay") * number(row, "AwakeShare") / 60


def appointments(tables, route):
    """Free appointments in the week on bail, after the ones the route's rules take."""
    rules = tables.rules
    total = number(rules, "FirstDayAppointments") + (number(rules, "BailWeekDays") - 1) * number(rules, "AppointmentsPerDay")
    column = {"PayInFull": "bPaidInFull", "Bondsman": "bBond", "Supervised": "bSupervised"}[route]
    taken = sum(number(row, "TimesPerWeek") * number(row, "Appointments") for row in tables.conditions.values()
                if row[column] == "True" and tables.here(row))
    return int(total), int(total - taken)


def full_week(tables, case, helped):
    """The work a careful first-timer fits in: every weak spot in the file a public
    defender can argue, and enough good marks to move the judge."""
    kinds = [kind for kind in case["file"] if number(tables.spots[kind], "Appointments") > 0]
    kinds.sort(key=lambda kind: -case["file"][kind])
    kinds = kinds[:int(number(tables.lawyers["PublicDefender"], "SpotsArgued"))]
    return {kind: helped for kind in kinds}


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--check", action="store_true", help="fail if a promise is broken")
    parser.add_argument("--markdown", action="store_true", help="print markdown tables for docs/design/after-the-arrest.md")
    args = parser.parse_args()
    try:
        tables, later = Tables("Stage2"), Tables("Update3")
    except (OSError, KeyError, ValueError) as error:
        print(f"  ✗ Getting caught: a table could not be read ({error}).")
        return 1
    problems, out, md = [], [], args.markdown

    def table(headers, rows):
        if md:
            out.append("| " + " | ".join(headers) + " |")
            out.append("| " + " | ".join("---" for _ in headers) + " |")
            out.extend("| " + " | ".join(str(cell) for cell in row) + " |" for row in rows)
        else:
            widths = [max(len(str(row[i])) for row in [headers, *rows]) for i in range(len(headers))]
            for row in [headers, *rows]:
                out.append("  " + "  ".join(str(cell).ljust(width) for cell, width in zip(row, widths)).rstrip())
        out.append("")

    # 1. Handcuffs to the street.
    first, repeat = custody_minutes(tables, "FirstMinutes"), custody_minutes(tables, "RepeatMinutes")
    out.append(f"Handcuffs to the street: {first:g} real minutes the first time, {repeat:g} after that.")
    out.append("")
    if first > FIRST_ARREST_MAX_MINUTES:
        problems.append(f"the first arrest takes {first:g} real minutes from cuffs to street; the promise is {FIRST_ARREST_MAX_MINUTES}.")
    if repeat > REPEAT_ARREST_MAX_MINUTES:
        problems.append(f"a repeat arrest takes {repeat:g} real minutes; the promise is {REPEAT_ARREST_MAX_MINUTES}.")

    week = number(tables.rules, "BailWeekDays")
    out.append(f"The week on bail: {week:g} in-game days, " + ", ".join(
        f"{play_hours(tables, week, name):.1f} real hours on {name}" for name in tables.pacing) + ".")
    out.append("")
    if play_hours(tables, week) > MAX_HOURS_AT_HOME:
        problems.append(f"the week on bail takes {play_hours(tables, week):.1f} real hours on the default clock; the promise is {MAX_HOURS_AT_HOME}.")

    # An appointment takes hours off the day, but never the evening, and it never breaks a curfew by itself.
    hours = number(tables.rules, "AppointmentHours")
    away = hours * number(tables.rules, "AppointmentsPerDay")
    daytime = number(tables.game, "VisitFirstHour") - number(tables.game, "WakeUpHour")
    clock = next(row for row in tables.pacing.values() if row["bDefaultSolo"] == "True")
    out.append(f"An appointment takes {hours:g} in-game hours, {hours * number(clock, 'RealMinutesPerGameDay') / 24:g} real minutes on the default clock. "
               f"A full day of them takes {away:g} of the {daytime:g} hours between waking up and the first knock.")
    out.append("")
    if away * 2 > daytime:
        problems.append(f"a full day of appointments takes {away:g} hours, more than half of the {daytime:g} between waking up and the first knock.")
    curfew = number(later.conditions["Curfew"], "FromHour")
    for name, row in later.conditions.items():
        if number(row, "Appointments") and later.here(row) and number(row, "ToHour") + number(row, "Appointments") * hours > curfew:
            problems.append(f"{name}: somebody who goes at the last minute is home at {number(row, 'ToHour') + number(row, 'Appointments') * hours:g}, "
                            f"after the {curfew:g} o'clock curfew.")

    # 2. Money and time for a player with nothing.
    for stage in (tables, later):
        for severity in range(1, 6):
            for priors in range(0, 7):
                free = [name for name, row in stage.routes.items() if stage.here(row) and row["Needs"] == "Nothing"
                        and not number(row, "PayNowPercent") and not number(row, "PayLaterPercent")
                        and severity <= number(row, "MaxSeverity") and priors <= number(row, "MaxPriors")]
                if not free:
                    problems.append(f"{stage.stage}: severity {severity} with {priors} prior(s) has no free way out.")
    gear, rent = restart_cost(tables)
    pay = number(tables.rules, "OddJobPayUSD")
    most = number(tables.work["OddJob"], "MaxTimes")
    broke = number(tables.rules, "BrokeBelowUSD")
    costs = number(tables.rules, "CourtCostsUSD")
    rows = []
    raid = CASES["First raid"]
    raid_bail = bail(tables, filed(tables, raid["file"]), 0)
    for route in ("PayInFull", "Bondsman", "Supervised"):
        total, free = appointments(tables, route)
        row = tables.routes[route]
        now, then = (raid_bail * number(row, column) / 100 for column in ("PayNowPercent", "PayLaterPercent"))
        rows.append([row["DisplayName"], f"${now:,.0f}", f"${then:,.0f}", f"{free} of {total}", f"${min(free, most) * pay:,.0f}"])
    out.append(f"A first raid's bail is ${raid_bail:,.0f}. A week's rent is ${rent:g} and one plant's gear, bought new, is ${gear:g}.")
    out.append("")
    table(["Way out", "Pay now", "Pay before court", "Free appointments", "The most day work pays"], rows)
    free = appointments(tables, "Supervised")[1]
    shifts = -(-(rent + gear) // pay)
    spots = int(number(tables.lawyers["PublicDefender"], "SpotsArgued"))
    if tables.routes["Supervised"]["MaxPriors"] == "0" or number(tables.routes["Supervised"], "MaxSeverity") < 3:
        problems.append("supervised release must take a first-timer with a serious charge (MaxSeverity 3, MaxPriors 1).")
    if shifts > most:
        problems.append(f"rent and new gear take {shifts:g} shifts, but OddJob's MaxTimes only allows {most:g}.")
    if broke < rent + gear:
        problems.append(f"BrokeBelowUSD is ${broke:g}, but rent and new gear cost ${rent + gear:g}, so day work or a collected "
                        f"fine would stop a broke player short of a new start.")
    if costs <= most * pay:
        problems.append(f"CourtCostsUSD is ${costs:g} and day work on bail pays up to ${most * pay:g}, so an arrest could pay "
                        f"a broke player more than it costs.")
    if shifts + spots > free:
        problems.append(f"a broke player on supervised release needs {shifts:g} shifts for rent and new gear and {spots} "
                        f"appointments for their lawyer, but only has {free}.")
    # Off bail, day work is a few shifts a week for anybody who's broke, arrested or not. It doesn't have
    # to pay the whole rent, but with one eighth sold it does: a single customer is a way back.
    sale = number(tables.packages["Eighth"], "StreetPriceUSD")
    weekly = number(tables.rules, "DayWorkPerWeek")
    after_stay = min(number(tables.rules, "GraceDaysAfterRelease") * number(tables.rules, "AppointmentsPerDay"), weekly) * pay
    owed = number(tables.rules, "RentWeeksOwedAfterStay") * rent
    if owed > after_stay + sale:
        problems.append(f"after a stay in county a player owes ${owed:g} rent, but day work and one eighth sold only make "
                        f"${after_stay + sale:g} before the landlord's grace runs out.")
    if owed + gear > after_stay + sale + weekly * pay:
        problems.append(f"after a stay in county the rent and new gear cost ${owed + gear:g}, but day work and one eighth "
                        f"sold only make ${after_stay + sale + weekly * pay:g} by the end of the week after.")
    out.append(f"With nothing: {shifts:g} shifts cover the rent and new gear in the week on bail. After a stay in county, "
               f"day work pays ${after_stay:g} before the ${owed:g} rent is late, one eighth sold is ${sale:g} more, and new gear comes the week after. The court's ${costs:g} comes in parts and never takes the last ${broke:g}.")
    out.append("")
    if number(tables.work["OddJob"], "PaysUSD") != pay:
        problems.append("OddJob in DT_DefenseWork must pay OddJobPayUSD from DT_CustodyRules.")

    # 3. How a week ends.
    def name_of(step, priors):
        row = sentence(tables, step, priors)
        return tables.ladder[row]["DisplayName"] if row else "?"

    plans = [("No work, bad week", None, -2, "PublicDefender"), ("Some work", False, 3, "PublicDefender"),
             ("Full week, nothing helped", False, 6, "PublicDefender"), ("Full week, and it helped", True, 6, "PublicDefender"),
             ("Full week, own lawyer", True, 6, "Retained")]
    best_seen, rows = {}, []
    for case_name, case in CASES.items():
        for plan, helped, points, lawyer in plans:
            worked = {} if helped is None else full_week(tables, case, helped)
            ending = endings(tables, case, worked, points, lawyer)
            choices = ending["choices"]
            low = min(value[0] for value in choices.values())
            best = [choice for choice, value in choices.items() if value[0] <= low + 1e-9]
            if low > 0:
                for choice in best[:1]:
                    best_seen.setdefault(choice, []).append(f"{case_name} / {plan}")
            cells = [case_name, plan, f"{ending['before']:.0f}", f"{ending['after']:.0f}" + (" (search fell)" if ending["fell"] else "")]
            for choice in ("Take it today", "Take the midweek call", "Take the last offer", "Make them prove it"):
                expected, worst, chance = choices.get(choice, (None, None, None))
                if expected is None:
                    cells.append("not offered")
                elif chance is None:
                    cells.append(name_of(worst, case["priors"]))
                else:
                    cells.append(f"{chance:.0f}%: {name_of(worst, case['priors'])}")
                if choice == best[0] and low > 0:
                    cells[-1] = f"**{cells[-1]}**" if md else cells[-1] + " *"
            rows.append(cells)
            if case["priors"] == 0 and helped is None:
                worst = max(value[1] for value in choices.values())
                kind = tables.ladder[sentence(later, worst, 0)]["Kind"]
                if kind not in ("Free", "Program", "Fine", "Probation", "HouseArrest", NO_WORK_WORST_KIND):
                    problems.append(f"{case_name}: a first arrest with no work can end in {kind}.")
            if not case["warrant"] and case["priors"] == 0 and helped is not None and points >= 6:
                if min(value[1] for value in choices.values()) > FULL_WORK_MAX_RUNG:
                    problems.append(f"{case_name}: a full week's work on a first street case ends worse than probation.")
    out.append("How a week ends (the choice marked is the best on average; a percentage is the chance of losing at the end):")
    out.append("")
    table(["Case", "The week", "Strength", "After the rulings", "Today", "Midweek", "Last offer", "Make them prove it"], rows)
    for choice in ("Take the midweek call", "Take the last offer", "Make them prove it"):
        if choice not in best_seen:
            problems.append(f"'{choice}' is never the best choice in any typical case, so it isn't a real choice.")
    if len(best_seen) == 1:
        problems.append(f"'{next(iter(best_seen))}' is always the best choice, so there is no choice.")

    # 4. Sentences.
    rows = []
    per_year, most = number(later.rules, "PrisonMinutesPerYear"), number(later.rules, "PrisonMaxMinutes")
    outside = number(later.skill_rules, "InsideDaysPerYear")
    for name, row in sorted(later.ladder.items(), key=lambda pair: (number(pair[1], "Rung"), RELEASES.index(pair[1]["Release"]))):
        years, minutes = number(row, "Years"), number(row, "RealMinutes")
        days = number(row, "DaysOutside")
        at_home = row["Kind"] in ("Program", "Probation", "HouseArrest")
        time = f"{play_hours(tables, days):.1f} hours of normal play" if at_home else f"{minutes:g} minutes inside" if minutes else "none"
        rows.append([f"{number(row, 'Rung'):g}", row["DisplayName"], row["Release"], f"{days:g}", time])
        if at_home and play_hours(tables, days) > MAX_HOURS_AT_HOME:
            problems.append(f"{name}: {days:g} in-game days is {play_hours(tables, days):.1f} real hours on the default clock; the promise is {MAX_HOURS_AT_HOME}.")
        if row["Kind"] == "Prison":
            if minutes != min(years * per_year, most):
                problems.append(f"{name}: RealMinutes should be {min(years * per_year, most):g} ({years:g} years at {per_year:g} minutes, {most:g} at most).")
            if number(row, "DaysOutside") != years * outside:
                problems.append(f"{name}: DaysOutside should be {years * outside:g} (InsideDaysPerYear in DT_SkillRules).")
    out.append("The ladder:")
    out.append("")
    table(["Rung", "Sentence", "From", "In-game days it lasts", "Real time"], rows)

    if not args.check or md:
        print("\n".join(out).rstrip())
    if args.check:
        if problems:
            for line in problems:
                print(f"  ✗ Getting caught: {line}")
            return 1
        print(f"  ✓ Getting caught: {len(CASES)} typical cases, no dead ends, {first:g} minutes from cuffs to street.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
