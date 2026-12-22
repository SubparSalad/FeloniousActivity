#!/usr/bin/env python3
"""Plays twelve weeks of owning the laundromat, and shows what each way of running it is worth.

It reads the tables in Data/Fronts (docs/fronts.md explains them). Customers come by the hour, find a
machine that works or leave, and tell people about it. Every week's books go through the game's own
money code, by way of the small program in Tools/fronts.cpp, so the money can't drift from the game.
It works out:

  1. What a week can hide at each level of busy, and why a full shop can't hide anything.
  2. Eight owners side by side: from one who never comes to one who writes in far too much.
  3. Twelve weeks of the owner this design is built for: three short visits a week.
  4. What holds the shop back as it fills, and what more machines are worth.
  5. Opening late, with today's rules and with the ones the page proposes (issue #96).
  6. What the investigator's visit does to a week that didn't add up.
  7. The later fronts of Update 2, run through the same books.

It needs a C++ compiler (on CachyOS: sudo pacman -S --needed base-devel).

Run it from anywhere:   python3 Tools/fronts.py
Check the design rules: python3 Tools/fronts.py --check
  (listed in check() below. Tools/check-repo.sh runs this, so GitHub does too.)
Update the page:        python3 Tools/fronts.py --write
  (rewrites the tables between the fronts: markers in docs/fronts.md. --check fails if they're old.)
Only the Python standard library is used, and the dice are seeded, so the same tables
always give the same numbers.
"""

import argparse
import csv
import math
import os
import random
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path
from statistics import mean

ROOT = Path(__file__).resolve().parent.parent
DATA = ROOT / "Data"
PAGE = ROOT / "docs" / "fronts.md"
SIM = ROOT / "Plugins" / "FeloniousSim"
DAYS = ["Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday", "Sunday"]
WEEKS = 12
RUNS = 150                # how many times each owner's twelve weeks are played
LONG = 40                 # and how many weeks it takes to see when Lorna has been paid
FRONT = "Laundromat"
MOST_ATTENTION = 0.05     # of a week's real minutes

# How a player who can't see the line yet finds it from Lorna's Monday words: a share of the week's real
# sales, moved up while she's easy about it, left alone at the edge, and moved down when she isn't.
FEEL_START, FEEL_UP, FEEL_DOWN = 0.10, 0.05, 0.10

# Who owns it: the days they drop by (0 is Monday), what they write on Sunday, and the week they have every
# upgrade of the front's own stage by (0 for never).
OWNERS = {
    "You never come": ((), "nothing", 0),
    "Sundays only": ((6,), "line", 0),
    "Three visits a week": ((2, 4, 6), "line", 0),
    "Every day": ((0, 1, 2, 3, 4, 5, 6), "line", 0),
    "Three visits, going by Lorna's face": ((2, 4, 6), "feel", 0),
    "Three visits, only real sales": ((2, 4, 6), "nothing", 0),
    "Three visits, only real sales, every upgrade": ((2, 4, 6), "nothing", 5),
    "Three visits, all the soap on the truck": ((2, 4, 6), "greedy", 0),
}
MAIN = "Three visits a week"


def read(relative):
    with (DATA / relative).open(encoding="utf-8-sig", newline="") as handle:
        return {row["Name"]: row for row in csv.DictReader(handle)}


def num(row, column):
    return float(row[column])


class Tables:
    def __init__(self):
        for name in ("Rules", "Hours", "Chores", "Faults", "Finds", "Regulars", "Weeks", "Lines", "Visit", "VisitRules", "Questions",
                     "Upgrades", "Plans"):
            setattr(self, name, read(f"Fronts/DT_Front{name}.csv"))
        self.rules, self.visit_rules = self.Rules[FRONT], next(iter(self.VisitRules.values()))
        self.type = read("Money/DT_FrontTypes.csv")[FRONT]
        self.shares = [[0.0] * 24 for _ in DAYS]    # what part of a full week comes in each hour, day by day
        for row in self.Hours.values():
            if row["FrontType"] == FRONT:
                for day, name in enumerate(DAYS):
                    self.shares[day][int(row["Hour"])] = num(row, f"{name}Percent") / 100
        place = read("World/DT_Places.csv")[FRONT]
        self.opens, self.closes = int(place["OpenHour"]), int(place["CloseHour"])
        self.week_minutes = 7 * num(read("Progression/DT_Pacing.csv")["RealPace"], "RealMinutesPerGameDay")
        role, crew = read("Crew/DT_CrewRoles.csv")["Attendant"], read("Crew/DT_CrewRules.csv")["Update2"]
        self.attendant_hour = num(role, "WagePerShiftUSD") / num(role, "ShiftHours") * (1 + num(crew, "PayrollTaxPercent") / 100)
        self.case = read("Law/DT_CaseRules.csv")["Stage3"]
        self.audit, self.per_size = read("Law/DT_CaseEvidence.csv")["FrontAudit"], num(read("Law/DT_CaseFeeds.csv")["FrontDoesntAddUp"], "StrengthPerUnit")
        self.full = num(self.type, "TypicalWeeklySalesUSD")
        self.full_visits = self.full / num(self.rules, "SpendPerVisitUSD")
        self.machines, self.hours = int(self.type["StandardMachines"]), int(self.type["StandardOpenHoursPerWeek"])
        self.takings_per_box = num(self.rules, "BoxPriceUSD") * 100 / num(self.type, "SupplyCostPercent")


class Books:
    """The game's money code, built once and asked one line at a time. Dollars in, dollars out."""

    def __init__(self, tables):
        compiler = os.environ.get("CXX") or next((c for c in ("c++", "g++", "clang++") if shutil.which(c)), None)
        if not compiler:
            raise FileNotFoundError("no C++ compiler")
        self.folder = tempfile.TemporaryDirectory()
        program = Path(self.folder.name) / "books"
        subprocess.run([compiler, "-std=c++20", "-O1", "-I", str(SIM / "Source/FeloniousSim/Public"), "-I", str(SIM / "Tests"),
                        str(ROOT / "Tools/fronts.cpp"), str(SIM / "Source/FeloniousSim/Private/Laundering/LaunderingModel.cpp"),
                        "-o", str(program)], check=True)
        self.process = subprocess.Popen([str(program), str(DATA)], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True)
        self.laundromat = tables.type

    def tell(self, *words):
        self.process.stdin.write(" ".join(str(word) for word in words) + "\n")

    def ask(self, *words):
        self.tell(*words)
        self.process.stdin.flush()
        return [float(word) for word in self.process.stdout.readline().split()]

    def kind(self, front, fixed=None):
        """What kind of front it is from now on: a row with DT_FrontTypes' columns, and weekly costs if they aren't the row's own."""
        self.tell("type", cents(num(front, "TypicalWeeklySalesUSD")), front["StandardOpenHoursPerWeek"], front["StandardMachines"], front["SupplyCostPercent"],
                  front["UncountedTradePercent"], cents(num(front, "WeeklyFixedCostsUSD") if fixed is None else fixed))

    def start(self, front=None, fixed=None):
        """A fresh start with money in the bank and one front of this kind."""
        self.kind(front or self.laundromat, fixed)
        self.tell("new", cents(1000000))

    def open(self, machines, hours, real, supplies):
        """The week so far: how much cash the books could still take without looking wrong."""
        return self.ask("open", machines, hours, cents(real), cents(supplies))[0] / 100

    def close(self, cash):
        """The books close: (clean money the week left you, the size of what doesn't add up)."""
        _, _, _, paid, paid_in, debt, _, size = self.ask("close", cents(cash))
        return (paid - paid_in - debt) / 100, size

    def week(self, machines, hours, real, supplies=0.0, fill=0.0, **front):
        """One whole week on its own. fill is how much of the room to use: 1 for all of it."""
        self.start(**front)
        room = self.open(machines, hours, real, supplies)
        clean, size = self.close(room * fill)
        return {"room": room, "clean": clean - supplies, "size": size}


def cents(dollars):
    return round(dollars * 100)


def hideable(front, real, machines, hours):
    """What a week could hide if there were soap for it: the least of size and customers. The soap to buy follows from it."""
    capacity = num(front, "TypicalWeeklySalesUSD") * machines / num(front, "StandardMachines") * hours / num(front, "StandardOpenHoursPerWeek")
    return max(0.0, min(capacity - real, real * num(front, "UncountedTradePercent") / 100))


def filled(books, front, real, machines=None, hours=None, fixed=None):
    """The best a week can do: the soap for everything it could hide, and all of it written in."""
    machines, hours = machines or int(front["StandardMachines"]), hours or int(front["StandardOpenHoursPerWeek"])
    hides = hideable(front, real, machines, hours)
    return {"hides": hides, "supplies": hides * num(front, "SupplyCostPercent") / 100,
            **books.week(machines, hours, real, hides * num(front, "SupplyCostPercent") / 100, 1.0, front=front, fixed=fixed)}


def poisson(rng, expected):
    limit, count, product = math.exp(-expected), 0, rng.random()
    while product > limit:
        count += 1
        product *= rng.random()
    return count


# The shop ---------------------------------------------------------------------------------------------------------------

def day_of_customers(tables, rng, wanted, day, machines, opens=None, closes=None):
    """One day, hour by hour: (visits served, visits that found no machine)."""
    each, stay = int(tables.rules["MachinesPerVisit"]), int(tables.rules["HoursPerVisit"])
    busy, served, away = [0] * stay, 0, 0
    for hour in range(tables.opens if opens is None else opens, tables.closes if closes is None else closes):
        came = poisson(rng, wanted * tables.shares[day][hour])
        busy = busy[1:] + [0]
        took = min(came, max(0, machines - sum(busy)) // each)
        busy[-1] = took * each
        served += took
        away += came - took
    return served, away


def true_or_not(condition, shop):
    """Whether an answer to the investigator holds up, from what they can see (Conditions in Data/Fronts/README.md)."""
    return {
        "Always": True,
        "Never": False,
        "LateCard": False,                                      # late opening waits for Update 2
        "AllMachinesWork": shop["broken"] == 0,
        "NoOldFaults": shop["old"] == 0,
        "NoSparePile": shop["pile"] <= shop["spare"],
        "TableHasSoap": shop["table"],
        "ChairsBusy": shop["chairs"],
        "BagsOnShelf": shop["busy"],
        "WeekWasBusy": shop["busy"],
        "WeekHadNews": shop["news"],
    }[condition]


def investigate(tables, rng, shop, weakest):
    """The three questions: how many get an answer that helps. The player is truthful, or says something the room backs up."""
    helped = 0
    yours = [row for row in tables.Questions.values() if row["AskedOf"] == "You"]
    for about in weakest[:int(tables.visit_rules["QuestionsToYou"])]:
        row = rng.choice([row for row in yours if row["AsksAbout"] == about])
        helped += true_or_not(row["TrueHelpsWhen"], shop) or true_or_not(row["StoryHoldsWhen"], shop)
    for _ in range(int(tables.visit_rules["QuestionsToAttendant"])):
        row = rng.choice([row for row in tables.Questions.values() if row["AskedOf"] == "Attendant"])
        helped += true_or_not(row["TrueHelpsWhen"], shop)
    return helped


def counts_for(tables, good=0, caught=0):
    """What the investigator writes down, as a share of what the books said."""
    return max(0.0, 1 - good * num(tables.visit_rules, "GoodAnswerShare") + caught * num(tables.visit_rules, "CaughtLieShare"))


def with_upgrades(tables):
    """What every upgrade of the front's own stage adds: (customers as a share, uncounted points, weekly costs)."""
    mine = [row for row in tables.Upgrades.values() if row["Release"] == tables.rules["Release"]]
    return [sum(num(row, column) for row in mine) for column in ("VisitsPercentAdded", "UncountedPointsAdded", "WeeklyCostUSD")]


def visit_seconds(tables, broken, pile, sunday, folds):
    """How long one drop-by takes, walking there and back included."""
    chores = ["SayHello", "Mop", "Lint"] + ["Repair"] * bool(broken) + ["TakeOne"] * bool(pile) + ["Fold"] * folds + ["CoinRun", "SundayPage"] * sunday
    return 2 * num(tables.rules, "WalkThereSeconds") + sum(num(tables.Chores[chore], "Seconds") for chore in chores)


def play(tables, books, days, writes, upgraded, rng, weeks=WEEKS):
    """One owner's twelve weeks, from the day they buy it. Returns what each week looked like."""
    rules, visits, chores, front = tables.rules, tables.visit_rules, tables.Chores, dict(tables.type)
    books.start()
    word, care, liked = num(rules, "StartWordPercent"), num(rules, "AttendantCare"), 1.0
    old, faults, pile, on_table, ordered = int(rules["BrokenAtStart"]), [], 0, 0, 0
    owed = num(tables.type, "PriceUSD") - num(rules, "DownPaymentUSD")
    held, last_visit, evidence, share, forecast_real = [], None, [], FEEL_START, 0.0
    ordinary, news = tables.Weeks["Ordinary"], list(tables.Weeks.values())
    event, log = ordinary, []
    for week in range(weeks):
        # The first two weeks are ordinary ones, so nobody's first page is a disaster.
        upcoming = ordinary if week < 1 else rng.choices(news, [num(row, "Weight") for row in news])[0]
        teller = upcoming["HeardFrom"]          # None is the radio, which anybody who comes in can hear
        heard = bool(days) if teller == "None" else DAYS.index(tables.Regulars[teller]["DayOfWeek"]) in days
        if week + 1 == upgraded:
            more, uncounted, costs = with_upgrades(tables)
            liked = 1 + more / 100
            front["UncountedTradePercent"], front["WeeklyFixedCostsUSD"] = num(front, "UncountedTradePercent") + uncounted, num(front, "WeeklyFixedCostsUSD") + costs
            books.kind(front)
        pile += ordered
        wanted = tables.full_visits * word / 100 * num(event, "VisitsPercent") / 100 * liked
        served = away = given = seconds = 0
        cared, working = [], []
        for day in range(7):
            if rng.random() < num(rules, "NewFaultsPerWeek") / 7:
                faults.append(int(rules["AttendantFixDays"]))
            working.append(tables.machines - old - len(faults))
            came, left = day_of_customers(tables, rng, wanted, day, working[-1])
            served, away = served + came, away + left
            cared.append(care)
            taken = min(on_table, int(rules["TableTakenPerDay"]))
            on_table, given = on_table - taken, given + taken
            if day in days:
                seconds += visit_seconds(tables, old + len(faults), pile, day == 6, 1)
                care = min(100.0, care + num(chores["Mop"], "CarePoints") + num(chores["Lint"], "CarePoints"))
                if faults:
                    faults.pop()
                elif old:
                    old -= 1
                    owed = max(0.0, owed - num(rules, "OffPerOldMachineUSD"))
                boxes = min(pile, int(rules["TableBoxes"]) - on_table)
                pile, on_table = pile - boxes, on_table + boxes
            care = max(num(rules, "AttendantCare"), care - num(rules, "CareFadePerDay"))
            faults = [left_days - 1 for left_days in faults if left_days > 1]
        # The page.
        real = served * num(rules, "SpendPerVisitUSD")
        soap = ordered * num(rules, "BoxPriceUSD")
        machines = round(mean(working))
        room = books.open(machines, tables.hours, real, soap)
        paid_for = ordered * tables.takings_per_box     # no box, no lie: the page stops where the soap does
        cash = {"nothing": 0.0, "line": room, "greedy": paid_for, "feel": min(real * share, paid_for)}[writes]
        clean, size = books.close(cash)
        clean -= soap
        # Lorna knows who came in and what ran, so her Monday words go by those. The soap is printed on its box.
        seen = hideable(front, real, machines, tables.hours)
        face = "Honest" if cash == 0 else "Under" if cash <= seen * num(rules, "EdgeFromShare") else "Edge" if cash <= seen else "Over"
        share = max(0.0, share + (FEEL_UP if face == "Under" else -FEEL_DOWN if face == "Over" else 0.0))
        lorna = min(owed, max(0.0, clean) * num(rules, "SellerSharePercent") / 100)
        owed -= lorna
        busy = 100 * served / tables.full_visits
        # The office. What doesn't add up waits for the visit, which covers every page since the last one.
        letter = size > 0.005
        if letter:
            held.append(size)
        since = week - last_visit if last_visit is not None else 99
        routine = week + 1 == int(visits["FirstVisitWeek"]) or last_visit is not None and since >= int(visits["RoutineEveryWeeks"])
        good = None
        if routine or held and since >= int(visits["LeastWeeksBetween"]):
            supports = {"Machines": tables.full * machines / tables.machines, "Supplies": real + ordered * tables.takings_per_box,
                        "Customers": real * (1 + num(front, "UncountedTradePercent") / 100)}
            shop = {"broken": old + len(faults), "old": old, "pile": pile, "spare": num(visits, "SparePileBoxes"), "table": on_table > 0,
                    "chairs": wanted * tables.shares[3][17] * 2 >= num(visits, "ChairsBusyFrom"), "busy": busy >= num(visits, "BusyWeekPercent"),
                    "news": event is not ordinary}
            good = investigate(tables, rng, shop, sorted(supports, key=supports.get))
            evidence.append((week, sum(held) * tables.per_size * counts_for(tables, good)))
            held, last_visit = [], week
            seconds += sum(num(row, "Seconds") for row in tables.Visit.values()) if days else 0
        fade = num(tables.audit, "FadeDays")
        points = min(num(tables.audit, "MaxStrength"), sum(amount * max(0.0, 1 - 7 * (week - when) / fade) for when, amount in evidence))
        log.append({"wanted": 100 * wanted / tables.full_visits, "busy": busy, "away": 100 * away / max(1, served + away), "machines": machines, "real": real,
                    "room": room, "cash": cash, "clean": clean, "lorna": lorna, "owed": owed, "size": size, "letter": letter, "seconds": seconds,
                    "pile": pile, "ordered": ordered, "good": good, "points": points, "word": word, "care": mean(cared), "face": face})
        # What the town says about it by next week.
        target = num(rules, "WordUntendedPercent") + num(rules, "WordPerCare") * (mean(cared) - num(rules, "AttendantCare"))
        target += num(rules, "WordPerTableBox") * given - num(rules, "WordLostPerWalkout") * log[-1]["away"]
        word += num(rules, "WordMoveShare") * (max(0.0, min(100.0, target)) - word)
        # The order for next week: about what it will be able to hide, going by this week and the news.
        forecast_real = real / num(event, "VisitsPercent") * (num(upcoming, "VisitsPercent") if heard else 100)
        most = int(rules["MostBoxesAnOrder"])
        hides = {"nothing": 0.0, "feel": forecast_real * share, "greedy": most * tables.takings_per_box}.get(writes, hideable(front, forecast_real, machines, tables.hours))
        ordered = min(most, round(hides / tables.takings_per_box))
        event = upcoming
    return log


def owners(tables, books):
    """Every owner's twelve weeks, played many times."""
    found = {}
    for name, how in OWNERS.items():
        found[name] = [play(tables, books, *how, random.Random(f"{name} {run}")) for run in range(RUNS)]
    return found


def over(logs, key, first=0, last=WEEKS, how=mean):
    """The average, over every run, of something about its weeks."""
    return mean(how([week[key] for week in log[first:last]]) for log in logs)


# What holds it back, and opening late -------------------------------------------------------------------------------------

def held_back(tables, wanted, machines, weeks=400):
    """(how full it gets, the share of customers turned away) when this many people want to come."""
    rng = random.Random(f"held {wanted} {machines}")
    served = away = 0
    for _ in range(weeks):
        for day in range(7):
            came, left = day_of_customers(tables, rng, tables.full_visits * wanted / 100, day, machines)
            served, away = served + came, away + left
    return 100 * served / weeks / tables.full_visits, 100 * away / max(1, served + away)


def late(tables, books, busy, closes, machines=None):
    """A week open from 7 until this hour (31 is around the clock): clean money with today's rules, and with the ones proposed."""
    hours = 7 * (closes - tables.opens)
    extra = sum(tables.shares[day][hour % 24] for day in range(7) for hour in range(tables.closes, closes))
    real = tables.full * busy / 100 * (1 + extra)
    machines = machines or tables.machines
    today = filled(books, tables.type, real, machines, hours)
    wages = num(tables.rules, "ExtraHourCostUSD") * max(0, hours - tables.hours)
    proposed = filled(books, tables.type, real, machines, hours, fixed=num(tables.type, "WeeklyFixedCostsUSD") + wages)
    return {"hours": hours, "extra": 100 * extra, "today": today["clean"], "proposed": proposed["clean"], "room": today["room"]}


def grown(tables, books, wanted, machines):
    """A shop this many people want to come to, with this many machines: (how full, clean money a week with everything hidden)."""
    busy, _ = held_back(tables, wanted, machines)
    return busy, filled(books, tables.type, tables.full * busy / 100, machines)["clean"]


def written_too_much(tables, books, times):
    """The size of what doesn't add up, in the week with the most to hide, after writing in this many times the room."""
    real = tables.full / (1 + num(tables.type, "UncountedTradePercent") / 100)
    soap = hideable(tables.type, real, tables.machines, tables.hours) * num(tables.type, "SupplyCostPercent") / 100
    return books.week(tables.machines, tables.hours, real, soap, times)["size"]


FRONT_NUMBERS = {   # what a front is compared on: (heading, whether more is better)
    "price": ("Price", False),
    "even": ("Pays its way at", False),
    "hides": ("Hides at most, a week", True),
    "kept": ("Kept of $100 washed", True),
    "clean": ("Clean money, a full week", True),
    "weeks": ("Weeks to earn its price", False),
}


def front_numbers(books, row):
    """One kind of front on the same ruler, at its usual size and hours."""
    full, supplies = num(row, "TypicalWeeklySalesUSD"), num(row, "SupplyCostPercent") / 100
    best = full / (1 + num(row, "UncountedTradePercent") / 100)     # the busiest a week can be and still hide all it could
    machines, hours = int(row["StandardMachines"]), int(row["StandardOpenHoursPerWeek"])
    plain, hidden = books.week(machines, hours, best, front=row), filled(books, row, best)
    return {"price": num(row, "PriceUSD"), "sales": full, "even": 100 * num(row, "WeeklyFixedCostsUSD") / (full * (1 - supplies)), "hides": hidden["room"],
            "kept": 100 * (hidden["clean"] - plain["clean"]) / hidden["room"], "clean": books.week(machines, hours, full, front=row)["clean"],
            "weeks": num(row, "PriceUSD") / hidden["clean"]}


# The page ---------------------------------------------------------------------------------------------------------------

def usd(amount):
    amount = round(amount)
    return f"\u2212${-amount:,}" if amount < 0 else f"${amount:,}"


def about(amount, step=10):
    """Dollars to the nearest ten: the dice don't deserve more than that."""
    return usd(step * round(amount / step))


def percent(amount):
    return f"{amount:.0f}%"


def clock(hour):
    return "around the clock" if hour >= 31 else "midnight" if hour == 24 else f"{hour - 12} p.m."


class Results:
    """Everything the page and the rules need, worked out once."""

    def __init__(self, tables, books):
        self.tables, self.books, rules = tables, books, tables.rules
        self.room = {}
        for busy in range(40, 101, 10):
            real = tables.full * busy / 100
            self.room[busy] = {"real": real, "plain": books.week(tables.machines, tables.hours, real)["clean"], **filled(books, tables.type, real)}
        self.peak = 100 / (1 + num(tables.type, "UncountedTradePercent") / 100)
        self.best = filled(books, tables.type, tables.full * self.peak / 100)
        self.owners = owners(tables, books)
        long = [play(tables, books, *OWNERS[MAIN], random.Random(f"long {run}"), LONG) for run in range(RUNS // 5)]
        self.paid_off = mean(next((week + 1 for week, row in enumerate(log) if row["owed"] <= 0), LONG) for log in long)
        self.minutes = {name: over(logs, "seconds") / 60 for name, logs in self.owners.items()}
        self.clean = {name: over(logs, "clean", 8) for name, logs in self.owners.items()}
        self.worst = {name: min(min(sum(week["clean"] for week in log[:end]) for end in range(1, WEEKS + 1)) for log in logs) for name, logs in self.owners.items()}
        self.points = {name: max(week["points"] for log in logs for week in log) for name, logs in self.owners.items()}
        self.letters = {name: over(logs, "letter", how=sum) for name, logs in self.owners.items()}
        self.good = {name: mean(week["good"] for log in logs for week in log if week["good"] is not None) for name, logs in self.owners.items()}
        self.stops = sum(num(row, "Seconds") for row in tables.Visit.values())
        self.pile = {name: over(logs, "pile", 11) for name, logs in self.owners.items()}
        most = int(tables.type["MaxMachines"])
        self.sizes = (tables.machines - int(rules["BrokenAtStart"]), tables.machines, (tables.machines + most) // 2, most)
        self.grown = {wanted: {machines: (*held_back(tables, wanted, machines), grown(tables, books, wanted, machines)[1]) for machines in self.sizes}
                      for wanted in (60, 75, 90, 105, 120)}
        self.late = {closes: {busy: late(tables, books, busy, closes) for busy in (50, 75, 100, 115)} for closes in (21, 22, 23, 24, 31)}
        self.sizes_written = {times: written_too_much(tables, books, times) for times in (1, 1.5, 2, 3)}
        self.fronts = {tables.type["DisplayName"]: front_numbers(books, tables.type), **{row["DisplayName"]: front_numbers(books, row) for row in tables.Plans.values()}}


def page_tables(results):
    """The tables in docs/fronts.md: name -> (title, header, rows)."""
    tables, shown = results.tables, {}
    shown["room"] = ("What a week can hide, with 24 machines working", ["How full", "Real sales", "It can hide", "Soap for that", "Clean money, nothing hidden", "Clean money, everything hidden"],
                     [[percent(busy), usd(row["real"]), usd(row["hides"]), f"{row['hides'] / tables.takings_per_box:.0f} boxes", usd(row["plain"]), usd(row["clean"])]
                      for busy, row in results.room.items()])
    shown["owners"] = (f"{len(OWNERS)} owners, {WEEKS} weeks each, {RUNS} times over", ["Who", "Real minutes a week", "How full by week 12", "Clean money a week, by then", "Cash washed a week", "Boxes in the back", "Letters in 12 weeks", "Worst it got in the case file"],
                       [[name, f"{results.minutes[name]:.0f}", percent(over(logs, "busy", 10)), about(results.clean[name]), about(over(logs, "cash", 8)), f"{results.pile[name]:.0f}", f"{results.letters[name]:.1f}" if results.letters[name] else "None",
                         f"{results.points[name]:.0f} points" if results.points[name] else "Nothing"]
                        for name, logs in results.owners.items()])
    main = results.owners[MAIN]
    shown["weeks"] = ("Three visits a week, week by week", ["Week", "How full", "Machines that work", "Soap ordered for it", "Cash written in", "Clean money", "Lorna's half", "Still owed to Lorna"],
                      [[str(week + 1), percent(over(main, "busy", week, week + 1)), f"{over(main, 'machines', week, week + 1):.0f}", f"{over(main, 'ordered', week, week + 1):.0f} boxes",
                        about(over(main, "cash", week, week + 1)), about(over(main, "clean", week, week + 1)), about(over(main, "lorna", week, week + 1)), about(over(main, "owed", week, week + 1), 50)] for week in range(WEEKS)])
    shown["size"] = ("What more machines are worth: how full it gets, who finds no machine, and the most a week leaves", ["People who want to come"] + [f"{machines} machines" for machines in results.sizes],
                     [[f"{wanted}% of a full week"] + [f"{percent(busy)} full, {percent(away)} turned away, {about(clean)}" for busy, away, clean in row.values()] for wanted, row in results.grown.items()])
    shown["late"] = ("Opening late: clean money a week, everything hidden", ["Open until", "Hours a week", "More customers", "Three quarters full, today", "Three quarters full, proposed", "Full, today", "Full, proposed"],
                     [[clock(closes), f"{row[100]['hours']}", f"{row[100]['extra']:.1f}%", usd(row[75]["today"]), usd(row[75]["proposed"]), usd(row[100]["today"]), usd(row[100]["proposed"])] for closes, row in results.late.items()])
    outcomes = (("Nothing helps", 0, 0), ("One good answer", 1, 0), ("Two", 2, 0), ("Three", 3, 0), ("One lie the room gives away", 0, 1), ("Two", 0, 2))
    shown["visit"] = ("What goes in the case file after one week that didn't add up", ["You wrote in"] + [name for name, _, _ in outcomes],
                      [[f"{times:g} times what the week could hide" if times != 1 else "Everything the week could hide"] + [f"{size * tables.per_size * counts_for(tables, good, caught):.1f}" if size > 0.005 else "0" for _, good, caught in outcomes]
                       for times, size in results.sizes_written.items()])
    shown["plans"] = ("Every front on the same ruler", ["Front", "Sells in a full week"] + [heading for heading, _ in FRONT_NUMBERS.values()],
                      [[name, usd(row["sales"]), usd(row["price"]), f"{percent(row['even'])} full", about(row["hides"]), usd(row["kept"]), about(row["clean"]), f"{row['weeks']:.0f}"] for name, row in results.fronts.items()])
    return shown


def reference_tables(tables):
    """Plain copies of the data tables the page explains, so it can't drift from them."""
    who = {name: row["DisplayName"] for name, row in tables.Regulars.items()}

    def often(times):
        return "Once a week" if int(times) == 1 else "Any visit"

    edge, far = 100 * num(tables.rules, "EdgeFromShare"), num(tables.rules, "FarOverFromShare")
    wrote = {"HonestQuiet": "Only what came in, a quiet week", "HonestBusy": "Only what came in, a busy week", "Under": f"Up to {edge:.0f}% of what the week could hide",
             "Edge": "More than that, up to the line", "Over": "Past the line", "FarOver": f"More than {far:g} times the line"}
    when = {"Always": "Always", "Never": "Never", "LateCard": "You open late (Update 2)", "AllMachinesWork": "They all do", "NoOldFaults": "The old ones are fixed",
            "NoSparePile": "The back room is nearly empty", "TableHasSoap": "There's soap on the table by the door", "ChairsBusy": "People are sitting there", "BagsOnShelf": "There are bags on the shelf",
            "WeekWasBusy": "Last week was busy", "WeekHadNews": "Something did happen last week"}

    return {
        "words": ("", ["What you wrote in", "On Monday she says"],
                  [[text, " ".join(f"*{row['Line']}*" for row in tables.Lines.values() if row["Moment"] == moment)] for moment, text in wrote.items()]),
        "questions": ("", ["He asks", "The truth", "It helps when", "Or a story", "It holds when", "What gives it away"],
                      [[f"*{row['Question']}*", row["TrueAnswer"], when[row["TrueHelpsWhen"]], row["Story"], when[row["StoryHoldsWhen"]], row["GivenAwayLine"]] for row in tables.Questions.values() if row["AskedOf"] == "You" and row["Release"] == tables.rules["Release"]]),
        "chores": ("", ["Job", "Real time", "When", "What it does", "Who else does it", "When you can stop"],
                   [[row["DisplayName"], f"{row['Seconds']} s", often(row["TimesAWeek"]), row["Does"], row["WhoElseDoesIt"], row["StopsWhen"]] for row in tables.Chores.values()]),
        "regulars": ("", ["Who", "When", "What's in the bag", "What they know early"],
                     [[f"**{row['DisplayName']}**, {row['Age']}", f"{row['DayOfWeek']}, {int(row['Hour']) % 12 or 12} {'a.m.' if int(row['Hour']) < 12 else 'p.m.'}", row["Basket"], tables.Weeks[row["HearsAbout"]]["DisplayName"]] for row in tables.Regulars.values()]),
        "events": ("", ["The week", "Customers", "How often", "You hear it from", "What the room looks like"],
                   [[row["DisplayName"], f"{int(row['VisitsPercent']) - 100:+d}%".replace("-", "\u2212") if row["VisitsPercent"] != "100" else "As usual", f"{row['Weight']} in 100", who.get(row["HeardFrom"], "The radio" if name != "Ordinary" else "Nobody"), row["RoomLooks"]]
                    for name, row in tables.Weeks.items()]),
        "stops": ("", ["", "Real time", "What he does", "What he's reading", "What you can do"],
                  [[f"{row['Order']}. {row['DisplayName']}", f"{row['Seconds']} s", row["WhatHeDoes"], row["Reads"] if row["Reads"] != "Nothing" else "", row["WhatYouCanDo"]] for row in sorted(tables.Visit.values(), key=lambda row: int(row["Order"]))]),
        "upgrades": ("", ["Upgrade", "Price", "Customers", "What it saves", "What else it costs", "How it fails", "Release"],
                     [[row["DisplayName"], f"${int(row['PriceUSD']):,}", f"+{row['VisitsPercentAdded']}%" if row["VisitsPercentAdded"] != "0" else "", row["Saves"], row["AlsoCosts"], row["FailsAs"], row["Release"].replace("Stage", "Stage ").replace("Update", "Update ")] for row in tables.Upgrades.values()]),
    }


def check(results):
    """The design rules of docs/fronts.md, tested on the tables and on the twelve weeks."""
    tables, found = results.tables, []
    rules, visits, clean = tables.rules, tables.visit_rules, results.clean
    never, sundays, every, feel, honest, upgraded, greedy = (name for name in OWNERS if name != MAIN)

    def rule(holds, message):
        if not holds:
            found.append(message)

    # Drop by, never clock in.
    attention = results.minutes[MAIN] / tables.week_minutes
    rule(attention <= MOST_ATTENTION, f"three visits a week take {results.minutes[MAIN]:.0f} real minutes, {attention:.1%} of the week. Keep it to {MOST_ATTENTION:.0%}, or it's a second job.")
    longest = visit_seconds(tables, 1, 1, True, 1) / 60
    rule(longest <= 7, f"a Sunday visit with everything in it takes {longest:.1f} real minutes. Keep it to 7.")
    rule(over(results.owners[never], "clean", how=sum) > 0, "an owner who never comes should still end twelve weeks a little ahead.")
    rule(results.worst[never] > -num(tables.type, "WeeklyFixedCostsUSD"), f"an owner who never comes can end up {usd(-results.worst[never])} behind. Staying away should never cost more than a week's bills.")
    rule(clean[MAIN] >= 3 * clean[never], f"three visits a week make {clean[MAIN] / clean[never]:.1f} times what never coming does. Dropping by should be worth it: at least 3.")
    rule(clean[every] <= 1.25 * clean[MAIN], f"coming every day makes {clean[every] / clean[MAIN]:.2f} times what three visits do. Keep it under 1.25, or the daily visit is a chore.")
    rule(clean[sundays] >= 0.5 * clean[MAIN], "one visit a week should be worth at least half of three, so a busy week in the rest of the game costs little.")
    rule(clean[upgraded] >= 1.2 * clean[honest], "having every upgrade should be worth at least 20% more a week to an owner who writes only real sales.")
    rule(clean[upgraded] >= 0.7 * clean[MAIN], "an honest owner with every upgrade should make most of what a careful liar does, or honesty is only a lesson.")
    # How it fills up.
    full = {name: over(logs, "busy", 10) for name, logs in results.owners.items()}
    rule(45 <= full[never] <= 55, f"left alone, the shop settles {full[never]:.0f}% full. The other designs count on about 50%.")
    rule(70 <= full[MAIN] <= 80, f"with three visits a week it's {full[MAIN]:.0f}% full by week 12. The other designs count on about 75%.")
    few, usual, _, most = results.sizes
    rule(results.grown[90][few][0] <= results.grown[90][usual][0] - 10, "the machines that are broken when you buy it should hold a popular shop back by at least 10 points.")
    rule(6 <= results.paid_off <= 26, f"Lorna is paid off in week {results.paid_off:.0f}. Keep it between 6 and 26.")
    # A full shop can't hide anything, and neither can an empty one.
    rule(60 <= results.peak <= 85, f"the week that can hide the most is {results.peak:.0f}% full. It should be busy and not full: 60 to 85%.")
    rule(abs(results.room[100]["plain"] - results.best["clean"]) < 0.01 * results.best["clean"], "a full, honest week should leave as much clean money as the best week of hiding.")
    rule(results.letters[MAIN] == 0, "writing in only what the week can hide should never bring a letter.")
    pile = results.pile
    rule(pile[MAIN] <= num(visits, "SparePileBoxes") < pile[greedy] / 5, f"the soap nobody used should stay small for a careful owner ({pile[MAIN]:.0f} boxes by week 12) and fill the back room of a greedy one ({pile[greedy]:.0f}).")
    rule(over(results.owners[feel], "cash", 8) >= 0.5 * over(results.owners[MAIN], "cash", 8) and results.letters[feel] <= 1.5,
         f"going by Lorna's face washes {over(results.owners[feel], 'cash', 8) / over(results.owners[MAIN], 'cash', 8):.0%} of what the line allows, with {results.letters[feel]:.1f} letters. "
         "Her words should be enough: at least half, and at most 1.5 letters in 12 weeks.")
    rule(clean[feel] > clean[honest], "going by Lorna's face should beat writing only real sales.")
    # The office.
    rule(max(results.points.values()) < num(tables.case, "ProbableCauseAt"), "the front alone can reach probable cause. A bad page should never be an arrest by itself.")
    rule(results.points[greedy] >= num(tables.case, "ReasonableSuspicionAt"), "writing in all the soap on the truck, week after week, never gets anyone looking at you.")
    rule(2 <= results.stops / 60 <= 4, f"the investigator's visit takes {results.stops / 60:.1f} real minutes. Keep it between 2 and 4: one wash.")
    three = int(visits["QuestionsToYou"]) + int(visits["QuestionsToAttendant"])
    rule(counts_for(tables, good=three) >= 0.25, "three good answers make a bad page go away. They should only make it smaller.")
    rule(results.good[MAIN] > results.good[never], "a shop that's looked after should answer the investigator better than one nobody comes to.")
    for row in tables.Questions.values():
        if row["AskedOf"] == "You":
            rule(row["StoryHoldsWhen"] != "Always", f"the story for \"{row['Question']}\" always holds, so nobody would ever tell the truth.")
    # Late nights (#96).
    rule(abs(num(rules, "ExtraHourCostUSD") - tables.attendant_hour) < 0.01, f"ExtraHourCostUSD is {num(rules, 'ExtraHourCostUSD'):g}, but an attendant's hour in the crew tables costs {tables.attendant_hour:g}.")
    for busy in results.late[31]:
        rule(results.late[31][busy]["proposed"] <= 1.05 * results.late[21][busy]["proposed"], f"opening around the clock still pays for a shop that's {busy}% full, even with the proposed costs.")
    rule(any(results.late[closes][100]["proposed"] > results.late[21][100]["proposed"] for closes in (22, 23, 24)), "opening late never pays, even for a full shop, so it isn't a choice.")
    # The later fronts.
    for one, first in results.fronts.items():
        for two, second in results.fronts.items():
            if one != two:
                rule(not all((first[key] >= second[key]) if more else (first[key] <= second[key]) for key, (_, more) in FRONT_NUMBERS.items()), f"{one} is at least as good as {two} at everything, so nobody would buy {two}.")
        rule(first["clean"] > 0, f"{one} loses money in a full week.")
        rule(first["weeks"] <= 30, f"{one} takes {first['weeks']:.0f} weeks to earn its price. Keep it to 30.")
    return list(dict.fromkeys(found))


def table(header, body, markdown):
    if markdown:
        lines = ["| " + " | ".join(header) + " |", "| " + " | ".join("---" for _ in header) + " |"]
        return "\n".join(lines + ["| " + " | ".join(row) + " |" for row in body])
    widths = [max(len(str(line[i])) for line in [header] + body) for i in range(len(header))]
    return "\n".join("  " + "  ".join(str(cell).ljust(width) for cell, width in zip(line, widths)).rstrip() for line in [header] + body)


def written(page, name, text):
    """The page with one marked table replaced."""
    start, end = f"<!-- fronts:{name} -->", f"<!-- /fronts:{name} -->"
    if start not in page or end not in page:
        return None
    return page[:page.index(start) + len(start)] + "\n" + text + "\n" + page[page.index(end):]


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--check", action="store_true", help="fail if a design rule is broken or the page's tables are old")
    parser.add_argument("--write", action="store_true", help="update the tables in docs/fronts.md")
    args = parser.parse_args()
    if not (os.environ.get("CXX") or any(shutil.which(c) for c in ("c++", "g++", "clang++"))):
        print("  - Fronts: no C++ compiler here, so the laundromat's twelve weeks weren't played. On CachyOS: sudo pacman -S --needed base-devel")
        return 0
    try:
        tables = Tables()
        results = Results(tables, Books(tables))
        shown, copies = page_tables(results), reference_tables(tables)
        broken = check(results)
    except (OSError, KeyError, StopIteration, IndexError, ValueError, subprocess.CalledProcessError) as error:
        print(f"  \u2717 Fronts: a table or row could not be read ({error!r}).")
        return 1

    page = PAGE.read_text(encoding="utf-8") if PAGE.exists() else ""
    new = page
    for name, (_, header, body) in {**shown, **copies}.items():
        result = written(new, name, table(header, body, True))
        if result is None:
            if args.check or args.write:
                broken.append(f"docs/fronts.md has no place for the '{name}' table. It goes between <!-- fronts:{name} --> and <!-- /fronts:{name} -->.")
        else:
            new = result
    if args.write and new != page:
        PAGE.write_text(new, encoding="utf-8")
        print("  docs/fronts.md: tables updated.")
    elif args.check and new != page:
        broken.append("the tables in docs/fronts.md are out of date. Run: python3 Tools/fronts.py --write")

    if not args.check and not args.write:
        for title, header, body in shown.values():
            print(f"\n{title}\n\n{table(header, body, False)}")
        print(f"\nWith three visits a week, Lorna has been paid by week {results.paid_off:.0f}. The investigator gets {results.good[MAIN]:.1f} good answers of 3 there,"
              f" {results.good['You never come']:.1f} where nobody comes. The worst twelve weeks of never coming were {usd(-results.worst['You never come'])} behind at one point.\n")
    for line in broken:
        print(f"  \u2717 Fronts: {line}")
    if args.check and not broken:
        print(f"  \u2713 Fronts: {len(OWNERS)} owners, {WEEKS} weeks and {RUNS} tries each through the game's own money code, and every design rule in docs/fronts.md holds.")
    return 1 if broken and (args.check or args.write) else 0


if __name__ == "__main__":
    sys.exit(main())
