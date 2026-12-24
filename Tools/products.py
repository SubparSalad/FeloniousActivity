#!/usr/bin/env python3
"""Plays the numbers behind the invented product line, and shows what each product is good and bad for.

It reads the tables in Data/Products (docs/design/products.md explains them), what each block of the
town spends (Data/World/DT_Blocks), the money of each rung (DT_Rungs), the police lines
(DT_CaseRules) and how loud a sale is (DT_TurfRules), and works out:

  1. Every product on the same ruler: what an hour of your work pays, how much its buyers spend
     in a week, what fits in a bag, what it costs to start, how loud it is and who gets hurt.
  2. The town: what new products add to what each release's districts already spend.
  3. Hands: thousands of batches made by a beginner, a practiced maker and an expert, through the
     steps in DT_LabSteps, and the grade each one lands with each source of silt.
  4. Batch sizes, and a careful maker against one in a hurry.
  5. The fakes: twelve weeks of selling Dry Spell beside twelve weeks of selling Warm Spell.
  6. Last Summer's best age, and Passenger's weeks on both sides of the law.
  7. How many weeks of the earlier recipes it takes to learn each new one.

The police part is a simple stand-in for the real case file (CaseModel), as in Tools/turf.py: good
for comparing products with each other, not for reading exact strengths.

Run it from anywhere:   python3 Tools/products.py
Check the design rules: python3 Tools/products.py --check
  (listed in check() below. Tools/check-repo.sh runs this, so GitHub does too.)
Update the page:        python3 Tools/products.py --write
  (rewrites the tables between the products: markers in docs/design/products.md: the numbers above, and plain
   copies of the data tables so the page can't drift from them. --check fails if they're old.)
Only the Python standard library is used, and the dice are seeded, so the same tables
always give the same numbers.
"""

import argparse
import csv
import random
import re
import sys
from pathlib import Path
from statistics import mean

ROOT = Path(__file__).resolve().parent.parent
DATA = ROOT / "Data"
PAGE = ROOT / "docs" / "design" / "products.md"
RELEASES = ["Stage1", "Stage2", "Stage3", "Stage4", "Update1", "Update2", "Update3", "Update4", "Update5", "Later"]
RUNGS = {"Update1": "Supplier", "Update2": "Operator", "Update3": "Operator", "Update4": "Operator", "Later": "Boss"}
BATCHES = 4000            # how many batches each pair of hands makes
WEEKS = 12

# How far off the mark each maker lands, as a share of a step's Window (one standard deviation), and their Chemistry.
HANDS = {"A beginner": (0.85, 1), "Practiced": (0.5, 4), "An expert": (0.15, 8)}
HURRY = 1.6               # how much worse the same hands get when they rush
ORDINARY = 0.8            # an ordinary player's Loudness, on the scale of DT_RivalCrews
KEPT_PER_DAY = 0.93       # how much of a case is left a day later if nothing's added (Tools/turf.py)
RAID_CHANCE = 0.25        # a day, once a case has probable cause (Tools/turf.py)
LAWYER_USD = 3300         # DT_Unlocks Lawyer_Retainer
SHELF_LOSS = 0.02         # the chance a week that a shelf is found, robbed or lost with the place it's in

# Flower's own work and cost, so it can stand on the same ruler: ten minutes a day on a plant for the 20.6 days
# DT_Pacing's Real pace takes, plus Trim_Hand's 45 minutes, over the 60 g a plant in a proper tent dries to.
FLOWER_MINUTES_PER_GRAM = 4.1
FLOWER_COST_PER_GRAM = 1.2
FLOWER_DAYS = 20.6
CLEAN_ROOM_USD = 2500     # Small Hours needs a clean room, which the growing design hasn't priced yet: a guess
LEGAL = "Passenger, legal"  # Passenger stands on the ruler twice: on the counter, and after it's a crime


def read(relative):
    with (DATA / relative).open(encoding="utf-8-sig", newline="") as handle:
        return {row["Name"]: row for row in csv.DictReader(handle)}


def num(row, column):
    return float(row[column])


class Tables:
    def __init__(self):
        for name in ("Products", "ProductEffects", "ProductBuyers", "ProductRivals", "ProductEvidence", "ProductListing",
                     "ProductAging", "LabItems", "LabStations", "LabRecipes", "LabSteps", "LabHazards", "LabSources",
                     "LabBatches", "LabRules"):
            setattr(self, name, read(f"Products/DT_{name}.csv"))
        self.rules = self.LabRules["Standard"]
        self.blocks = read("World/DT_Blocks.csv")
        self.rungs = read("Progression/DT_Rungs.csv")
        self.case = read("Law/DT_CaseRules.csv")["Stage3"]
        self.evidence = {**read("Law/DT_CaseEvidence.csv"), **self.ProductEvidence}
        self.grades = {name: num(row, "PriceMultiplier") for name, row in read("Economy/DT_GradePrices.csv").items()}
        self.power = num(read("Economy/DT_Bills.csv")["Electricity"], "PricePerUnitUSD")
        self.widen = num(read("Crafting/DT_CraftRules.csv")["Standard"], "WindowBonusPerLevel")
        self.skill = read("Progression/DT_SkillRules.csv")["Standard"]
        self.crews, self.contacts = read("Rivals/DT_RivalCrews.csv"), read("Progression/DT_Contacts.csv")
        self.districts, self.gear = read("World/DT_Districts.csv"), read("Growing/DT_Equipment.csv")
        self.craft_items = read("Crafting/DT_CraftItems.csv")
        self.steps = {}
        for row in sorted(self.LabSteps.values(), key=lambda row: num(row, "StepOrder")):
            self.steps.setdefault(row["Recipe"], []).append(row)
        # Points of case for each $1,000 sold at Loudness 1: turf's rate, in the neighborhood turf measures it in.
        home = sum(self.block_spend(self.blocks[row["Block"]]) for row in read("Rivals/DT_RivalBlocks.csv").values() if row["Crew"] == "Pressers")
        self.case_per_1000 = num(read("Rivals/DT_TurfRules.csv")["Update1"], "CasePerDayAtFullShare") * 7 / (home / 1000)
        self.flower_orders = mean(num(row, "OrdersPerWeek") for row in read("Economy/DT_Customers.csv").values())

    @staticmethod
    def block_spend(row):
        """What a block's customers spend in an in-game week."""
        return num(row, "Residents") * num(row, "CustomerShare") * num(row, "SpendPerCustomerUSD")

    def recipe_for(self, product):
        return next((row for row in self.LabRecipes.values() if row["Product"] == product), None)

    def buyers(self, product, release, channel=None):
        """The buyer rows open by a release: everyone who isn't a reseller, or only one channel."""
        for row in self.ProductBuyers.values():
            if row["Product"] != product or RELEASES.index(row["Release"]) > RELEASES.index(release):
                continue
            if (channel or row["Channel"]) == row["Channel"] and (channel or row["Channel"] != "Wholesale"):
                yield row


def grade_of(score):
    return "Exotic" if score >= 90 else "Loud" if score >= 75 else "Good" if score >= 55 else "Mids" if score >= 35 else "Shake"


# 3. Hands -------------------------------------------------------------------------------------------------------------

def make(tables, recipe, spread, level, size, rng, rework=True):
    """One run of a recipe: (finish from 0 to 1, the hazards it set off, the share of the batch lost)."""
    scale = (1 + tables.widen * level) * num(tables.LabBatches[size], "WindowTimes")
    total, weights, hazards, lost = 0.0, 0.0, [], 0.0
    for step in tables.steps[recipe["Name"]]:
        perfect, window = num(step, "PerfectBand") * scale, num(step, "Window") * scale

        def attempt():
            miss = rng.gauss(0, spread * num(step, "Window"))
            return miss, max(0.0, min(1.0, 1 - (abs(miss) - perfect) / (window - perfect)))

        miss, score = attempt()
        if step["Hazard"] != "None" and miss > num(step, "HazardBeyond") * scale:
            hazards.append(step["Hazard"])
            lost += num(tables.LabHazards[step["Hazard"]], "BatchLostPercent") / 100
        elif rework and score < 0.5 and step["bCanRework"] == "True":
            score = max(score, attempt()[1])
            lost += num(step, "ReworkYieldCostPercent") / 100
        total += score * num(step, "QualityWeight")
        weights += num(step, "QualityWeight")
    floor = num(recipe, "QualityFloor")
    return floor + (1 - floor) * total / weights, hazards, min(1.0, lost)


def batches(tables, product, source, hands, size="Full", hurry=False, count=BATCHES):
    """What a pair of hands makes of a product, averaged over many batches."""
    spread, level = HANDS[hands]
    spread *= HURRY if hurry else 1
    rng = random.Random(f"{product}/{source}/{hands}/{size}/{hurry}")
    recipe, settle = tables.recipe_for(product), tables.LabRecipes["Settle"]
    river = recipe["Input1"] == "SettledSilt"
    silt_share = num(tables.rules, "SiltSharePercent") / 100
    scores, price, kept, hazards, ruined = [], [], [], {}, 0
    for _ in range(count):
        start, found, lost = num(tables.LabSources[source], "Grade") if river else 0.55, [], 0.0
        if river:
            settled, found, lost = make(tables, settle, spread, level, size, rng, not hurry)
            start *= settled
        finish, more, gone = make(tables, recipe, spread, level, size, rng, not hurry)
        found = found + more
        for name in found:
            hazards[name] = hazards.get(name, 0) + 1
        score = 100 * (silt_share * start + (1 - silt_share) * finish)
        scores.append(score)
        cracked = "CrackedBatch" in found
        ruined += cracked
        price.append(0.0 if cracked else tables.grades[grade_of(score)])
        kept.append(0.0 if cracked else (1 - min(1.0, lost)) * (1 - min(1.0, gone)))
    names = [grade_of(score) for score in scores]
    return {"score": mean(scores), "typical": grade_of(sorted(scores)[count // 2]),
            "low": grade_of(sorted(scores)[count // 10]), "high": grade_of(sorted(scores)[count * 9 // 10]),
            "worth": mean(p * k for p, k in zip(price, kept)), "ruined": ruined / count,
            "hazards": {name: times / count for name, times in hazards.items()},
            "grades": {grade: names.count(grade) / count for grade in tables.grades}}


# 1. One ruler ---------------------------------------------------------------------------------------------------------

def batch_cost(tables, product, source, size="Full"):
    """(dollars, minutes, units) for one batch, from collecting the silt to hanging it up."""
    recipe, times = tables.recipe_for(product), tables.LabBatches[size]
    grow, work = num(times, "OutputTimes"), num(times, "WorkTimes")
    dollars, minutes = 0.0, num(recipe, "WorkMinutes") * work
    if recipe["Input1"] == "SettledSilt":
        settle = tables.LabRecipes["Settle"]
        runs = num(recipe, "Input1Amount") / num(settle, "OutputAmount")
        pit = tables.LabSources[source]
        dollars += runs * grow * num(pit, "PriceUSD")
        minutes += runs * (grow * num(pit, "WorkMinutes") + work * num(settle, "WorkMinutes"))
        dollars += runs * tables.power * num(settle, "PowerHours") * num(tables.LabStations["SettlingBench"], "PowerWatts") / 1000
    if recipe["Input2"] in tables.LabItems:
        dollars += grow * num(recipe, "Input2Amount") * num(tables.LabItems[recipe["Input2"]], "PriceUSD")
    if recipe["Station"] in tables.LabStations:
        dollars += tables.power * num(recipe, "PowerHours") * num(tables.LabStations[recipe["Station"]], "PowerWatts") / 1000
    return dollars, minutes, grow * num(recipe, "OutputAmount")


def ruler(tables, product, release):
    """Every number a product is compared on, at Good, made with silt from the docks."""
    legal = product == LEGAL
    product = "Passenger" if legal else product
    row, recipe = tables.Products[product], tables.recipe_for(product)
    price = num(row, "PriceUSD")
    sell = num(row, "OrderMinutes") / num(row, "UnitsPerOrder")
    start, demand, loud = 0.0, 1.0, num(row, "LoudnessTimes")
    if legal:                                                         # sold over a front's counter, by whoever minds it
        counter = tables.ProductListing["OnTheCounter"]
        price, sell = price * num(counter, "PriceTimes"), 0.0
        demand, loud = num(counter, "DemandTimes"), loud * num(counter, "LoudnessTimes")
    bought = RELEASES.index(row["MadeFrom"]) > RELEASES.index(release) or row["Problem"] == "Fake"
    if product == "Flower":
        cost, work, days = 7 * FLOWER_COST_PER_GRAM, 7 * FLOWER_MINUTES_PER_GRAM, FLOWER_DAYS
    elif bought:
        cost, work, days = num(row, "BuyInUSD"), 1.0, 0.0
        start = 50 * cost                                             # Slip Nine sells by the crate of fifty
    elif recipe is None:                                              # grown, and the growing design hasn't priced it
        cost, work, days, start = 5.0, 12.0, 14.0, CLEAN_ROOM_USD
    else:
        dollars, minutes, units = batch_cost(tables, product, "HarborDredge")
        cost, work = dollars / units, minutes / units
        days = (num(recipe, "RestHours") + (num(tables.LabRecipes["Settle"], "RestHours") if recipe["Input1"] == "SettledSilt" else 0)) / 24
        start = dollars
        station = tables.LabStations.get(recipe["Station"])
        if recipe["Input1"] == "SettledSilt":
            start += 5000                                             # DT_Unlocks Lab_OldCook: the room and its first two benches
        if station and station["bWithLabUnlock"] == "False":
            start += num(station, "PriceUSD")
        start += num(recipe, "SheetUSD")
    if product == "LastSummer":                                       # nobody sells it at four weeks if they can wait
        week, times = best_age(tables)
        price, days = price * times, 7 * week
    take = price * (1 - num(row, "SellerSharePercent") / 100)
    per_1000 = 1000 / price
    people = list(tables.buyers(product, release))
    market = demand * sum(num(b, "Buyers") * num(b, "UnitsPerWeek") * price * num(b, "PriceTimes") for b in people)
    if product == "Flower":
        market, again = town_spend(tables, release), 7 / tables.flower_orders
    else:
        again = 7 * num(row, "UnitsPerOrder") * sum(num(b, "Buyers") for b in people) / sum(num(b, "Buyers") * num(b, "UnitsPerWeek") for b in people)
    return {
        "hour": (take - cost) / ((sell + work) / 60),
        "market": market,
        "liter": price / num(row, "LitersPerUnit"),
        "start": start,
        "days": days,
        "case": ORDINARY * loud * tables.case_per_1000,
        "weight": 0.0 if legal else num(row, "GramsCountAs") * per_1000,
        "hurt": num(row, "HurtPer1000") / 1000 * per_1000 * 10,
        "friends": num(row, "NewCustomersPer100") / 100 * per_1000,
        "again": again,
        "slip": num(row, "RegularSlipPercent"),
    }


# column: (what the page calls it, whether more is better, how to print it, what to say about the best and the worst)
RULER = {
    "hour": ("An hour of your work pays", True, lambda v: usd(v), "pays the most for your time", "pays the least for your time"),
    "case": ("Case points per $1,000", False, lambda v: f"{v:.1f}", "the quietest", "the loudest"),
    "hurt": ("People hurt per $10,000", False, lambda v: f"{v:.2f}", "hurts the fewest people", "hurts the most people"),
    "liter": ("A liter of it is worth", True, lambda v: usd(v), "worth the most for its size", "the bulkiest for the money"),
    "market": ("Buyers spend a week", True, lambda v: usd(v), "has the most buyers", "has the fewest buyers"),
    "days": ("Days until you can sell it", False, lambda v: f"{v:.0f}" if v >= 1 else "same day", "the quickest to sell", "the longest wait"),
    "start": ("Cash before the first sale", False, lambda v: usd(v), "costs the least to start", "costs the most to start"),
    "friends": ("New customers per $1,000", True, lambda v: f"{v:.1f}", "brings the most new customers", "brings no new customers"),
    "again": ("Days between one buyer's orders", False, lambda v: f"{v:.0f}", "the same people come back soonest", "the same people take longest to come back"),
    "weight": ("Grams it counts as per $1,000", False, lambda v: f"{v:,.0f}", "counts for the least if you're caught", "counts for the most if you're caught"),
    "slip": ("What a regular loses", False, lambda v: f"{v:.0f}%", "costs regulars the least", "costs regulars the most"),
}
ON_THE_PAGE = ["hour", "market", "liter", "start", "days", "case", "weight", "hurt"]


def in_town(tables, release):
    return [name for name, row in tables.Products.items() if RELEASES.index(row["Release"]) <= RELEASES.index(release)]


def best_and_worst(tables, release):
    """{product: (what it's best at, what it's worst at)} among everything in the game by a release."""
    line = {name: ruler(tables, name, release) for name in in_town(tables, release)}
    if "Passenger" in line:
        line[LEGAL] = ruler(tables, LEGAL, release)
    result = {name: ([], []) for name in line}
    for key, (_, more, *_) in RULER.items():
        top, bottom = (max, min) if more else (min, max)
        for name, numbers in line.items():                            # the eight weeks a card is legal don't count against the rest
            values = [other[key] for rival, other in line.items() if rival != LEGAL or name == LEGAL]
            if numbers[key] == top(values):
                result[name][0].append(key)
            if numbers[key] == bottom(values):
                result[name][1].append(key)
    return line, result


# 2. The town ----------------------------------------------------------------------------------------------------------

def town_spend(tables, release):
    return sum(tables.block_spend(row) for row in tables.blocks.values()
               if RELEASES.index(row["Release"]) <= RELEASES.index(release))


def town(tables, release):
    """What new products are worth in a town: (flower spend, new products' sales, new money, your own week at full reach)."""
    sales = new = mine = 0.0
    reach = num(tables.rules, "MaxMarketSharePercent") / 100
    for product in in_town(tables, release):
        row = tables.Products[product]
        if row["Problem"] in ("Yardstick", "Fake"):
            continue
        times = best_age(tables)[1] if product == "LastSummer" else 1.0
        for buyer in tables.buyers(product, release):
            week = num(buyer, "Buyers") * num(buyer, "UnitsPerWeek") * num(row, "PriceUSD") * num(buyer, "PriceTimes") * times
            sales += week
            new += week * num(buyer, "NewMoneyPercent") / 100
            mine += week * reach * (1 - num(row, "SellerSharePercent") / 100)
        for buyer in tables.buyers(product, release, "Wholesale"):
            mine += num(buyer, "Buyers") * num(buyer, "UnitsPerWeek") * num(row, "WholesaleUSD")     # your own contacts, so all of it
    return town_spend(tables, release), sales, new, mine


def runs_a_week(tables, product, release):
    """Full batches of a product it takes to serve everyone you can reach by a release."""
    recipe = tables.recipe_for(product)
    if not recipe or RELEASES.index(recipe["Release"]) > RELEASES.index(release):
        return 0.0
    units = num(tables.rules, "MaxMarketSharePercent") / 100 * sum(num(b, "Buyers") * num(b, "UnitsPerWeek") for b in tables.buyers(product, release))
    units += sum(num(b, "Buyers") * num(b, "UnitsPerWeek") for b in tables.buyers(product, release, "Wholesale"))
    return units / num(recipe, "OutputAmount")


def silt(tables, release):
    """Buckets a week: (what the whole line needs at full reach, what's free, what the docks sell)."""
    need = 0.0
    for product in in_town(tables, release):
        recipe = tables.recipe_for(product)
        if recipe and recipe["Input1"] == "SettledSilt":
            need += runs_a_week(tables, product, release) * num(recipe, "Input1Amount") / num(tables.LabRecipes["Settle"], "OutputAmount")
    supply = {True: 0.0, False: 0.0}
    for row in tables.LabSources.values():
        if RELEASES.index(row["Release"]) <= RELEASES.index(release):
            supply[row["Crew"] == "None"] += num(row, "BucketsPerWeek")
    return need, supply[True], supply[False]


# 4. Batch sizes and hurry ---------------------------------------------------------------------------------------------

def size_pays(tables, product, size, hands):
    """What an hour at the bench is worth to a maker, before the time it takes to sell."""
    run = batches(tables, product, "HarborDredge", hands, size)
    dollars, minutes, units = batch_cost(tables, product, "HarborDredge", size)
    row = tables.Products[product]
    return (units * run["worth"] * num(row, "PriceUSD") * (1 - num(row, "SellerSharePercent") / 100) - dollars) / (minutes / 60)


def maker(tables, product, careful):
    """A week of one batch, made with practiced hands: carefully, or in a hurry with everything doubled and nothing wiped."""
    size = "Full" if careful else "Double"
    run = batches(tables, product, "HarborDredge", "Practiced", size, hurry=not careful)
    dollars, minutes, units = batch_cost(tables, product, "HarborDredge", size)
    if not careful:                                  # the same week of work, spent on a double batch
        share = batch_cost(tables, product, "HarborDredge")[1] / minutes
        dollars, minutes, units = dollars * share, minutes * share, units * share
    row = tables.Products[product]
    sales = units * run["worth"] * num(row, "PriceUSD") * (1 - num(row, "SellerSharePercent") / 100)
    trail = num(tables.LabBatches[size], "TrailTimes") * ORDINARY * num(row, "LoudnessTimes") * tables.case_per_1000 * sales / 1000
    for hazard, chance in run["hazards"].items():
        kind = tables.LabHazards[hazard]["Evidence"]
        if kind != "None":
            trail += chance * num(tables.evidence[kind], "Strength")
    if not careful:
        trail += num(tables.evidence["SiltTrace"], "Strength") / 4     # a bench nobody wipes leaves this about once a month
    return {"profit": sales - dollars, "trail": trail, "run": run}


# 5. The fakes ---------------------------------------------------------------------------------------------------------

def steady(tables, sales):
    """Where a case settles when this much is sold every week: what a day adds against what a day fades (Tools/turf.py)."""
    return ORDINARY * tables.case_per_1000 * sales / 1000 / 7 / (1 - KEPT_PER_DAY)


def beads(tables, fake, weeks=WEEKS):
    """Week by week for a dealer at the top of the Delivery rung, where Update 1 finds them, who starts buying beads
    from Slip Nine: honest ones, or the ones that cracked."""
    real, dud, rules = tables.Products["WarmSpell"], tables.Products["DrySpell"], tables.rules
    row = dud if fake else real
    rung = tables.rungs["Delivery"]
    people = sum(num(b, "Buyers") for b in tables.buyers("WarmSpell", "Update1"))
    each = sum(num(b, "Buyers") * num(b, "UnitsPerWeek") for b in tables.buyers("WarmSpell", "Update1")) / people
    rise, top = num(rules, "ShareRisePointsPerWeek") / 100, num(rules, "MaxMarketSharePercent") / 100
    report = tables.evidence["HospitalReport"]
    share, regulars, report_pile, out = 0.2, 1.0, 0.0, []
    case = steady(tables, num(rung, "SalesFullPerWeekUSD"))     # what a week like that already leaves
    for week in range(1, weeks + 1):
        flower = num(rung, "SalesFullPerWeekUSD") * regulars
        units = people * share * each
        profit = units * (num(row, "PriceUSD") - num(row, "BuyInUSD")) + flower * num(rung, "MarginPercent") / 100 - num(rung, "UpkeepPerWeekUSD")
        hurt = units * num(row, "HurtPer1000") / 1000
        sold = units * num(row, "PriceUSD") * num(row, "LoudnessTimes") + flower
        case += (steady(tables, sold) - case) * (1 - KEPT_PER_DAY ** 7)
        report_pile = min(num(report, "MaxStrength"), report_pile * (1 - 2 / num(report, "FadeDays")) ** 7 + hurt * num(report, "Strength"))
        total = case + report_pile * num(tables.case, "UnconfirmedShare")
        raid = 0.0
        if total >= num(tables.case, "ProbableCauseAt"):
            raid = 1 - (1 - RAID_CHANCE) ** 7
            profit -= raid * (LAWYER_USD + units * num(row, "BuyInUSD") + flower / 2)
        out.append({"profit": profit, "units": units, "hurt": hurt, "case": total, "regulars": regulars, "raid": raid})
        gone = hurt * (1 + num(rules, "HurtTellsOthers")) / people
        share = max(0.0, min(top, share + rise) - gone)
        regulars = min(1.0, max(0.2, regulars * (1 - hurt * num(rules, "RegularsLostPerHurtPercent") / 100) + 0.002))
    return out


# 6. Waiting, and the law ----------------------------------------------------------------------------------------------

def ages(tables):
    return sorted(((int(num(row, "Week")), num(row, "PriceTimes"), row["BuyersSay"]) for row in tables.ProductAging.values()))


def best_age(tables):
    """The week worth waiting for: price against the chance of losing the shelf first."""
    week, times, _ = max(ages(tables), key=lambda age: age[1] * (1 - SHELF_LOSS) ** age[0])
    return week, times


def listing(tables):
    """(phase, days it lasts, price, units a week you sell, what you keep a week, case points a week)"""
    row, reach = tables.Products["Passenger"], num(tables.rules, "MaxMarketSharePercent") / 100
    phases = sorted(tables.ProductListing.values(), key=lambda phase: num(phase, "StepOrder"))
    demand = sum(num(b, "Buyers") * num(b, "UnitsPerWeek") for b in tables.buyers("Passenger", "Update3"))
    dollars, _, units = batch_cost(tables, "Passenger", "HarborDredge")
    out = []
    for phase, after in zip(phases, phases[1:] + [None]):
        price = num(row, "PriceUSD") * num(phase, "PriceTimes")
        sold = demand * reach * num(phase, "DemandTimes")
        lasts = num(after, "StartsDay") - num(phase, "StartsDay") if after else None
        out.append((phase, lasts, price, sold, sold * (price - dollars / units),
                    ORDINARY * num(row, "LoudnessTimes") * num(phase, "LoudnessTimes") * tables.case_per_1000 * sold * price / 1000))
    return out


def hoard(tables):
    """Cards put by in the week's notice, and what they're worth to sell on afterward, over what they'd have made legally."""
    phases = listing(tables)
    notice = next(phase for phase in phases if phase[0]["Name"] == "Voted")
    after = [phase for phase in phases if phase[0]["bLegal"] == "False"][:2]
    cards = sum(phase[3] * phase[1] / 7 for phase in after)
    return cards, sum((phase[2] - notice[2]) * phase[3] * phase[1] / 7 for phase in after)


# 7. Learning it -------------------------------------------------------------------------------------------------------

def weeks_to_learn(tables, recipe):
    """Weeks of making everything that came before, for the skill level a recipe asks for (Data/Progression/DT_SkillRules)."""
    before = RELEASES[RELEASES.index(recipe["Release"]) - 1]
    a_week = 0.0
    for product in in_town(tables, before):
        earlier = tables.recipe_for(product)
        if earlier and earlier["Skill"] == recipe["Skill"]:
            runs = runs_a_week(tables, product, before)
            settled = num(earlier, "Input1Amount") / num(tables.LabRecipes["Settle"], "OutputAmount") if earlier["Input1"] == "SettledSilt" else 0
            a_week += runs * (num(earlier, "Xp") + settled * num(tables.LabRecipes["Settle"], "Xp"))
    first, growth = num(tables.skill, "XpFirstLevel"), num(tables.skill, "XpGrowth")
    level = num(recipe, "MinSkillLevel")
    needs = first * (growth ** level - 1) / (growth - 1)
    return 0.0 if not needs else needs / (a_week * num(tables.skill, "SkillXpScale")) if a_week else float("inf")


# The page's tables ----------------------------------------------------------------------------------------------------

def usd(amount):
    return f"{'-' if amount < -0.5 else ''}${abs(amount):,.0f}"


def words(keys, best, limit=3):
    """The first few things a product is best or worst at, in the order RULER lists them."""
    says = [RULER[key][3 if best else 4] for key in RULER if key in keys][:limit]
    text = ", ".join(says[:-1]) + " and " + says[-1] if len(says) > 1 else "".join(says)
    return text[:1].upper() + text[1:]


def page_tables(tables):
    """Every table the page shows, as {marker: (title, header, rows)}."""
    show = {**{name: row["DisplayName"] for name, row in tables.Products.items()}, LEGAL: LEGAL}
    order = [name for product in tables.Products for name in ([LEGAL, product] if product == "Passenger" else [product])]
    line, _ = best_and_worst(tables, RELEASES[-1])
    out = {}
    out["ruler"] = ("Every product on the same ruler, with the whole town open",
                    ["Product"] + [RULER[key][0] for key in ON_THE_PAGE],
                    [[show[name]] + [RULER[key][2](line[name][key]) for key in ON_THE_PAGE] for name in order])
    sides = {name: sides_of(tables, name) for name in tables.Products}
    out["sides"] = ("What each one is best and worst at, on the day it arrives or once everything has", ["Product", "Best at", "Worst at"],
                    [[show[name], words(best, True), words(worst, False)] for name, (best, worst) in sides.items()])
    out["town"] = ("What the new products add to the town, a week", ["Release", "The town spends on flower", "New products sell",
                   "Of that, new money", "You sell, at the most", "Next to your rung", "Silt you'd need", "Silt there is"], [])
    for release in ("Update1", "Update2", "Update3", "Update4", "Later"):
        spend, sales, new, mine = town(tables, release)
        rung, (need, free, docks) = tables.rungs[RUNGS[release]], silt(tables, release)
        out["town"][2].append([release.replace("Update", "Update "), usd(spend), usd(sales), f"{new / spend:.0%} of flower's", usd(mine),
                               f"{mine / num(rung, 'SalesFullPerWeekUSD'):.0%} of {rung['DisplayName']}'s full week",
                               f"{need:.1f} buckets", f"{free:.0f} free, {docks:.0f} from the docks"])
    out["hands"] = ("Shore Leave and Warm Spell: the grade a batch lands, by whose hands and whose silt",
                    ["Silt"] + list(HANDS), [])
    for source, row in tables.LabSources.items():
        if row["Release"] == "Later":
            continue
        cells = []
        for hands in HANDS:
            run = batches(tables, "ShoreLeave", source, hands)
            cells.append(f"{run['typical']} ({run['low']} to {run['high']})" if run["low"] != run["high"] else run["typical"])
        out["hands"][2].append([f"{row['DisplayName']} ({num(row, 'Grade'):g})"] + cells)
    out["sizes"] = ("Shore Leave: what an hour at the bench is worth, by batch size", ["Batch"] + list(HANDS),
                    [[row["DisplayName"]] + [usd(size_pays(tables, "ShoreLeave", size, hands)) for hands in HANDS]
                     for size, row in tables.LabBatches.items()])
    body = []
    for product in ("ShoreLeave", "WarmSpell", "Housewarming"):
        good, rushed = maker(tables, product, True), maker(tables, product, False)
        body.append([show[product], usd(good["profit"]), f"{good['trail']:.0f}", usd(rushed["profit"]), f"{rushed['trail']:.0f}"])
    out["hurry"] = ("A week of the same work, done carefully and done in a hurry", ["Product", "Careful: you keep", "Case points",
                    "In a hurry: you keep", "Case points"], body)
    honest, fakes = beads(tables, False), beads(tables, True)
    body, a, b, c = [], 0.0, 0.0, 0.0
    for week, (one, two) in enumerate(zip(honest, fakes), 1):
        a, b, c = a + one["profit"], b + two["profit"], c + two["hurt"]
        if week in (1, 2, 4, 6, 8, 10, 12):
            body.append([str(week), usd(one["profit"]), usd(two["profit"]), usd(b - a) if b < a else "+" + usd(b - a),
                         f"{two['regulars']:.0%}", f"{one['case']:.0f} / {two['case']:.0f}", f"{c:.1f}"])
    out["fakes"] = ("Selling the real thing or the cracked one", ["Week", "Warm Spell: you keep", "Dry Spell: you keep",
                    "Dry Spell so far", "Regulars you still have", "Your case", "People hurt so far"], body)
    out["aging"] = ("What a tin is worth", ["Weeks in the tin", "Price", "Worth waiting for, after the risk", "What the buyer says"],
                    [[str(week), usd(num(tables.Products["LastSummer"], "PriceUSD") * times),
                      usd(num(tables.Products["LastSummer"], "PriceUSD") * times * (1 - SHELF_LOSS) ** week), f"*{says}*"]
                     for week, times, says in ages(tables)])
    out["listing"] = ("Passenger, before and after it's a crime", ["", "Starts", "Legal", "Price", "You sell a week", "You keep a week", "Case points a week"],
                      [[phase["DisplayName"], f"day {phase['StartsDay']}", "yes" if phase["bLegal"] == "True" else "no", usd(price),
                        f"{sold:.0f}", usd(kept), f"{points:.0f}"] for phase, _, price, sold, kept, points in listing(tables)])
    return out


STATS = {"Mood": "mood", "OrderSize": "order size", "MeetingWindow": "time they give you to meet", "Referrals": "word of mouth", "Budget": "money",
         "TalkRisk": "risk they talk", "OrdersPerWeek": "how often they order", "Trust": "trust"}
RELEASE_WORDS = {name: re.sub(r"(\D)(\d)", r"\1 \2", name) for name in RELEASES}


def reference_tables(tables):
    """Plain copies of the data tables, so the page never says something the data doesn't."""
    show = {name: row["DisplayName"] for name, row in tables.Products.items()}
    out = {}
    body = []
    for product in list(tables.Products)[1:]:
        cells = []
        for when in ("Evening", "NextDay", "Regulars"):
            rows = [row for row in tables.ProductEffects.values() if row["Product"] == product and row["When"] == when]
            cells.append(", ".join(f"{STATS[row['Stat']]} {num(row, 'ChangePercent'):+g}%" + (f" for {num(row, 'LastsHours'):g} h" if when != "Regulars" else "")
                                   for row in rows) or "nothing that lasts")
        body.append([show[product]] + cells)
    out["effects"] = ("What it does to the person who bought it", ["Product", "That evening", "The next day", "If they keep buying"], body)
    body = []
    for name, row in tables.districts.items():
        buyers = [b for b in tables.ProductBuyers.values() if b["District"] == name and tables.Products[b["Product"]]["Problem"] != "Fake"]
        for buyer in sorted(buyers, key=lambda b: RELEASES.index(b["Release"])):
            body.append([row["DisplayName"], show[buyer["Product"]], buyer["DisplayName"], buyer["BuysWhen"], f"*{buyer['Why']}*", RELEASE_WORDS[buyer["Release"]]])
    out["buyers"] = ("Who buys what, by district", ["District", "Product", "Who", "When", "Why", "From"], body)
    things = {**tables.gear, **tables.craft_items, **tables.LabItems, **tables.Products}
    places = {**tables.gear, **tables.LabStations}

    def amount(row, column):
        name = row[column]
        return "" if name == "None" else things[name]["DisplayName"] if not num(row, column + "Amount") else f"{num(row, column + 'Amount'):g} × {things[name]['DisplayName']}"

    body = []
    for row in tables.LabRecipes.values():
        teacher = "nobody, it's kitchen work" if row["TaughtBy"] == "None" else tables.contacts[row["TaughtBy"]]["DisplayName"]
        price = f", ${num(row, 'SheetUSD'):,.0f}" if num(row, "SheetUSD") else f", for a favor: *{row['Favor'][0].lower() + row['Favor'][1:]}*" if row["Favor"] != "None" else ""
        rest = num(row, "RestHours")
        body.append([row["DisplayName"], places[row["Station"]]["DisplayName"], " and ".join(filter(None, (amount(row, "Input1"), amount(row, "Input2")))),
                     amount(row, "Output"), f"{num(row, 'WorkMinutes'):g} min", f"{rest / 168:g} weeks" if rest >= 168 else f"{rest:g} h", teacher + price, RELEASE_WORDS[row["Release"]]])
    out["making"] = ("The recipes", ["Recipe", "Where", "Goes in", "Comes out", "Your work", "Then it waits", "Taught by", "From"], body)
    body = []
    for name, row in tables.LabRecipes.items():
        for step in tables.steps[name]:
            hazard = step["Hazard"]
            body.append([row["DisplayName"] if step["StepOrder"] == "1" else "", step["DisplayName"], step["Control"], f"*{step['Cue']}*",
                         tables.LabHazards[hazard]["DisplayName"] if hazard != "None" else "a worse grade"])
    out["steps"] = ("Every step, and how you know it's right", ["Recipe", "Step", "Control", "What tells you", "If you go too far"], body)
    out["sources"] = ("Where silt comes from", ["Source", "Quality", "Buckets a week", "Price", "Your time", "Who might notice", "From"],
                      [[row["DisplayName"], f"{num(row, 'Grade'):g}", f"{num(row, 'BucketsPerWeek'):g}", "free" if not num(row, "PriceUSD") else usd(num(row, "PriceUSD")),
                        f"{num(row, 'WorkMinutes'):g} min", f"{num(row, 'WatchedChance'):.0%}: {tables.evidence[row['WatchedEvidence']]['DisplayName'][0].lower() + tables.evidence[row['WatchedEvidence']]['DisplayName'][1:]}",
                        RELEASE_WORDS[row["Release"]]] for row in tables.LabSources.values()])
    out["rivals"] = ("What the rival crews do with it", ["Crew", "Product", "What you see", "What you can do", "From"],
                     [[tables.crews[row["Crew"]]["DisplayName"], show[row["Product"]], row["PlayerSees"], row["YouCan"], RELEASE_WORDS[row["Release"]]] for row in tables.ProductRivals.values()])
    out["evidence"] = ("New kinds of evidence", ["Evidence", "Strength", "At most", "Fades in", "From"],
                       [[row["DisplayName"], row["Strength"], row["MaxStrength"], f"{row['FadeDays']} days" if num(row, "FadeDays") else "never", RELEASE_WORDS[row["Release"]]]
                        for row in tables.ProductEvidence.values()])
    body = []
    for row in tables.LabRecipes.values():
        if num(row, "MinSkillLevel"):
            weeks = weeks_to_learn(tables, row) if row["Skill"] == "Chemistry" else 0
            body.append([row["DisplayName"], f"{'Chemistry' if row['Skill'] == 'Chemistry' else 'Post-harvest'} {row['MinSkillLevel']}",
                         f"{weeks:.0f} weeks" if weeks else "you have it by then", RELEASE_WORDS[row["Release"]]])
    out["practice"] = ("How long the skill takes", ["Recipe", "Asks for", "Making what came before, that takes", "From"], body)
    return out


# The design rules -----------------------------------------------------------------------------------------------------

def check(tables):
    """The design rules of docs/design/products.md, tested on the tables."""
    found = []

    def rule(holds, message):
        if not holds:
            found.append(message)

    show = {name: row["DisplayName"] for name, row in tables.Products.items()}
    # Every product has a reason to exist, and a reason not to make only that.
    for name, row in tables.Products.items():
        best, worst = sides_of(tables, name)
        rule(best, f"{show[name]} isn't the best at anything, so nobody would pick it.")
        rule(worst, f"{show[name]} isn't the worst at anything, so there's no reason to stop.")
    for release in ("Update1", "Update2", "Update3", "Update4", "Later"):
        numbers = {name: ruler(tables, name, release) for name in in_town(tables, release)}
        for one in numbers:
            for two in numbers:
                if one != two and all((numbers[one][key] >= numbers[two][key]) if RULER[key][1] else (numbers[one][key] <= numbers[two][key]) for key in RULER):
                    rule(False, f"{release}: {show[one]} is at least as good as {show[two]} at everything.")
        honest = [name for name in numbers if tables.Products[name]["Problem"] != "Fake"]
        richest, quietest = max(honest, key=lambda name: numbers[name]["hour"]), min(honest, key=lambda name: numbers[name]["case"])
        rule(richest != quietest, f"{release}: {show[richest]} both pays best and leaves the least, so there's no choice to make.")
        rule(max(honest, key=lambda name: numbers[name]["market"]) == "Flower", f"{release}: flower should still have the most buyers.")
        # The town's money.
        spend, sales, new, mine = town(tables, release)
        rule(new / spend <= num(tables.rules, "MaxNewMoneyPercent") / 100,
             f"{release}: new products add {new / spend:.0%} to what the town spends. Buyers are the only money printer, so keep it under "
             f"{num(tables.rules, 'MaxNewMoneyPercent'):g}%.")
        part = mine / num(tables.rungs[RUNGS[release]], "SalesFullPerWeekUSD")
        if release != "Later":
            rule(0.1 <= part <= 0.5, f"{release}: the whole line sells {part:.0%} of the rung's week. It should be a second leg, between 10% and 50%.")
        need, free, docks = silt(tables, release)
        if release not in ("Update1", "Later"):
            rule(need > free, f"{release}: free silt covers the whole line ({need:.1f} of {free:.0f} buckets), so Slip Nine closing the tap changes nothing.")
        rule(need <= free + docks, f"{release}: the whole line needs {need:.1f} buckets of silt and there are only {free + docks:.0f}.")
    # Hands.
    for source in ("BrickyardPit", "HarborDredge"):
        for hands, allowed in (("A beginner", ("Mids", "Good")), ("Practiced", ("Good", "Loud")), ("An expert", ("Loud", "Exotic"))):
            run = batches(tables, "ShoreLeave", source, hands)
            rule(run["typical"] in allowed, f"{hands} with silt from {source} usually makes {run['typical']}, not {' or '.join(allowed)}.")
    best = batches(tables, "ShoreLeave", "QuarryPond", "An expert")
    rule(best["typical"] == "Exotic", f"an expert with the best silt makes {best['typical']}. That pair is what Exotic is for.")
    rule(batches(tables, "ShoreLeave", "BrickyardPit", "An expert")["high"] != "Exotic", "free silt should never make Exotic, however good the hands.")
    first = batches(tables, "ShoreLeave", "HarborDredge", "A beginner")["hazards"].get("Seep", 0)
    rule(0.08 <= first <= 0.4, f"a beginner lets the feeling out in {first:.0%} of batches. It should happen in the first few, and not in most.")
    for row in tables.LabRecipes.values():
        if row["Skill"] == "Chemistry" and num(row, "MinSkillLevel"):
            weeks = weeks_to_learn(tables, row)
            rule(weeks <= 8, f"{row['DisplayName']} asks for Chemistry {row['MinSkillLevel']}, which takes {weeks:.0f} weeks of making what came before. Keep it to 8, or it's a wall.")
    # Batch sizes.
    for product in ("ShoreLeave", "WarmSpell"):
        rule(size_pays(tables, product, "Double", "A beginner") < size_pays(tables, product, "Full", "A beginner"),
             f"{show[product]}: a double batch already pays a beginner more an hour.")
        rule(size_pays(tables, product, "Double", "An expert") > 1.1 * size_pays(tables, product, "Full", "An expert"),
             f"{show[product]}: a double batch never pays, even in an expert's hands, so nobody would make one.")
    for product in ("ShoreLeave", "WarmSpell", "Housewarming"):
        good, rushed = maker(tables, product, True), maker(tables, product, False)
        rule(rushed["profit"] < 0.75 * good["profit"], f"{show[product]}: hurrying keeps {rushed['profit'] / good['profit']:.0%} of what care does. It should cost at least a quarter.")
        rule(rushed["trail"] > 1.8 * good["trail"], f"{show[product]}: hurrying leaves only {rushed['trail'] / good['trail']:.1f} times the trail.")
    # The line.
    honest, fakes = beads(tables, False), beads(tables, True)
    rule(all(fakes[week]["profit"] > honest[week]["profit"] for week in (0, 1)), "Dry Spell should pay better for the first two weeks, or nobody is tempted.")
    rule(sum(w["profit"] for w in fakes[:8]) < sum(w["profit"] for w in honest[:8]), "Dry Spell should be behind Warm Spell by the end of week 8, everything counted.")
    rule(max(w["case"] for w in honest) < num(tables.case, "ProbableCauseAt"), "a dealer who sells only honest beads should never reach probable cause.")
    # Waiting, and the law.
    weeks = ages(tables)
    rule(weeks[0][0] < best_age(tables)[0] < weeks[-1][0], "Last Summer's best age should be somewhere in the middle: not the first week, and not forever.")
    phases = listing(tables)
    legal = [phase for phase in phases if phase[0]["bLegal"] == "True"]
    rule(legal and legal == phases[:len(legal)], "Passenger should be legal first and illegal afterward, once.")
    rule(phases[-1][4] > phases[0][4], "Passenger should pay better a week once it's settled as illegal than it did on the counter, or listing it is the end of it.")
    rule(all(phase[5] == 0 for phase in legal), "selling Passenger while it's legal should add nothing to the case.")
    cards, gain = hoard(tables)
    week = num(tables.rungs["Operator"], "SalesStartPerWeekUSD") * num(tables.rungs["Operator"], "MarginPercent") / 100
    rule(0 < gain < week, f"putting cards by before the vote makes {usd(gain)}. It should be worth doing and less than a week's margin ({usd(week)}).")
    return list(dict.fromkeys(found))


def sides_of(tables, product):
    """What a product is best and worst at, on the day it arrives or once everything has. Flower is judged from Update 1."""
    best, worst = [], []
    for release in ("Update1" if product == "Flower" else tables.Products[product]["Release"], RELEASES[-1]):
        _, sides = best_and_worst(tables, release)
        for name in [product] + ([LEGAL] if product == "Passenger" else []):
            best += [key for key in sides[name][0] if key not in best]
            worst += [key for key in sides[name][1] if key not in worst]
    return best, worst


def table(header, body, markdown):
    if markdown:
        lines = ["| " + " | ".join(header) + " |", "| " + " | ".join("---" for _ in header) + " |"]
        return "\n".join(lines + ["| " + " | ".join(row) + " |" for row in body])
    widths = [max(len(str(line[i])) for line in [header] + body) for i in range(len(header))]
    return "\n".join("  " + "  ".join(str(cell).ljust(width) for cell, width in zip(line, widths)).rstrip() for line in [header] + body)


def written(page, name, text):
    """The page with one marked table replaced."""
    start, end = f"<!-- products:{name} -->", f"<!-- /products:{name} -->"
    if start not in page or end not in page:
        return None
    return page[:page.index(start) + len(start)] + "\n" + text + "\n" + page[page.index(end):]


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--check", action="store_true", help="fail if a design rule is broken or the page's tables are old")
    parser.add_argument("--write", action="store_true", help="update the tables in docs/design/products.md")
    args = parser.parse_args()
    try:
        tables = Tables()
        shown = page_tables(tables)
        copies = reference_tables(tables)
        broken = check(tables)
    except (OSError, KeyError, StopIteration) as error:
        print(f"  ✗ Products: a table or row could not be read ({error!r}).")
        return 1

    page = PAGE.read_text(encoding="utf-8") if PAGE.exists() else ""
    new = page
    for name, (_, header, body) in {**shown, **copies}.items():
        result = written(new, name, table(header, body, True))
        if result is None:
            if args.check or args.write:
                broken.append(f"docs/design/products.md has no place for the '{name}' table. It goes between <!-- products:{name} --> and <!-- /products:{name} -->.")
        else:
            new = result
    if args.write and new != page:
        PAGE.write_text(new, encoding="utf-8")
        print("  docs/design/products.md: tables updated.")
    elif args.check and new != page:
        broken.append("the tables in docs/design/products.md are out of date. Run: python3 Tools/products.py --write")

    if not args.check and not args.write:
        for title, header, body in shown.values():
            print(f"\n{title}\n\n{table(header, body, False)}")
        cards, gain = hoard(tables)
        print(f"\nPutting {cards:.0f} cards by before the vote is worth {usd(gain)}.\n")
    for line in broken:
        print(f"  ✗ Products: {line}")
    if args.check and not broken:
        print(f"  ✓ Products: {len(tables.Products) - 1} new products against flower, {BATCHES:,} batches a maker, and every design rule in docs/design/products.md holds.")
    return 1 if broken and (args.check or args.write) else 0


if __name__ == "__main__":
    sys.exit(main())
