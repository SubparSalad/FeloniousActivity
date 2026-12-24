#!/usr/bin/env python3
"""Plays twelve weeks beside each rival crew and shows what each way of answering them costs.

It reads the rival tables in Data/Rivals (docs/design/rivals.md explains them), the delivery
rung's money from DT_Rungs, the police lines from DT_CaseRules and each neighborhood's
customers from Data/World/DT_Blocks, and simulates one in-game day at a time:

  1. Customers. A few percent shop around each day and pick a seller by who they know,
     price and reliability. The player starts with the regulars they bring along.
  2. Money. The crew keeps a ledger: sales, costs, tribute. A crew with no cash can't
     make a move, and one that stays broke folds.
  3. Grudge. Every point of share above what the crew tolerates adds grudge. Grudge
     climbs the steps in DT_RivalSteps one at a time, never skipping one.
  4. Moves. From the Warning step the crew makes at most HostileMovesPerWeek moves
     from DT_RivalMoves, each after a sign the day before.
  5. Police. Crew and player each have a case. One detective works the stronger one,
     so evidence against the other counts for UnconfirmedShare. A crew under suspicion
     goes quieter by its Caution and loses some customers for it. This is a simple
     stand-in for the real case file (CaseModel), good for comparing answers with
     each other, not for reading exact strengths.

Run it from anywhere:   python3 Tools/turf.py
Markdown for the doc:   python3 Tools/turf.py --markdown
Change one number:       python3 Tools/turf.py --shake
  (moves the loud crew's numbers up and down, one at a time, to see if its cover holds)
Check the design rules: python3 Tools/turf.py --check
  (listed in check() below. Tools/check-repo.sh runs this, so GitHub does too.)
Only the Python standard library is used, and the dice are seeded, so the same tables
always give the same numbers.
"""

import argparse
import csv
import random
import sys
from pathlib import Path
from statistics import mean

ROOT = Path(__file__).resolve().parent.parent
DATA = ROOT / "Data"
RELEASES = ["Stage1", "Stage2", "Stage3", "Stage4", "Update1", "Update2", "Update3", "Update4", "Update5", "Later"]
DAYS = 84
RUNS = 120

# The player this plays: a delivery dealer who arrives with regulars and grows for eight weeks.
PLAYER_RELIABILITY = 0.95
ORDINARY, CARELESS = 0.8, 1.6   # Loudness, on the same scale as DT_RivalCrews
LOUD = [("Ordinary", ORDINARY), ("Sloppy", 1.2), ("Careless", CARELESS), ("Reckless", 2.0)]
CAUGHT_INFORMING_DAYS = 28     # how long regulars hold it against you
CAUGHT_INFORMING_LOSS = 0.15   # and how much reliability it costs meanwhile
LAWYER_USD = 3300              # DT_Unlocks Lawyer_Retainer, paid when the player is raided

# What the player does about the rival.
ANSWERS = {
    "Stay small": "sells only as much as the crew tolerates",
    "Keep your side": "takes the KeepYourSide deal at the first notice",
    "Pay the tax": "grows, and says yes when terms come",
    "Say no": "grows, refuses, and rides out whatever follows",
    "Price war": "says no, and sells 25% under the market two weeks in four",
    "Call it in": "says no, and tips the police about them",
}
MODELED_MOVES = {"SpreadWord", "LeanOnRegular", "LandlordWord", "UndercutBlock", "CallItIn", "StashRobbery", "FileComplaints"}


def read(relative):
    with (DATA / relative).open(encoding="utf-8-sig", newline="") as handle:
        return {row["Name"]: row for row in csv.DictReader(handle)}


def num(row, column):
    return float(row[column])


class Tables:
    def __init__(self):
        self.crews = read("Rivals/DT_RivalCrews.csv")
        self.crew_blocks = read("Rivals/DT_RivalBlocks.csv")
        self.steps = read("Rivals/DT_RivalSteps.csv")
        self.moves = read("Rivals/DT_RivalMoves.csv")
        self.deals = read("Rivals/DT_RivalDeals.csv")
        self.standing = read("Rivals/DT_RivalStanding.csv")
        self.evidence = read("Rivals/DT_RivalEvidence.csv")
        self.rules = read("Rivals/DT_TurfRules.csv")
        self.case = read("Law/DT_CaseRules.csv")["Stage3"]
        self.law_evidence = read("Law/DT_CaseEvidence.csv")
        self.rung = read("Progression/DT_Rungs.csv")["Delivery"]
        self.blocks = read("World/DT_Blocks.csv")
        self.step_order = sorted(self.steps, key=lambda name: num(self.steps[name], "Order"))

    def spending(self, block):
        """What a block's customers spend in an in-game week."""
        row = self.blocks[block]
        return num(row, "Residents") * num(row, "CustomerShare") * num(row, "SpendPerCustomerUSD")

    def neighborhood(self, crew):
        """(weekly demand in dollars, the crew's starting share of it) over the crew's blocks."""
        demand = held = 0.0
        for row in self.crew_blocks.values():
            if row["Crew"] != crew:
                continue
            spend = self.spending(row["Block"])
            demand += spend
            held += spend * num(row, "StartSharePercent") / 100
        return demand, held / demand if demand else 0.0


def day_fade(days):
    """An item that fades evenly over `days` loses about this share of a steady pile each day."""
    return min(1.0, 2.0 / days) if days > 0 else 0.0


def play(tables, crew_name, rules_name, answer, seed, loudness=ORDINARY, one_detective=None, days=DAYS):
    """One run. answer None means the player isn't there at all."""
    rng = random.Random(f"{crew_name}/{answer}/{seed}")
    rules, crew, case_rules = tables.rules[rules_name], tables.crews[crew_name], tables.case
    release = RELEASES.index(rules["Release"])
    live = lambda row: RELEASES.index(row["Release"]) <= release
    one_detective = rules["bOneDetective"] == "True" if one_detective is None else one_detective
    demand, crew_start = tables.neighborhood(crew_name)

    # The rung's money: what a week costs, and what each dollar of normal-price sales costs to supply.
    # The rung is played in the first rival's neighborhood. Beside another crew the player has the
    # same share of that neighborhood, so the money is what the neighborhood adds, whatever its size.
    home, _ = tables.neighborhood(SCENES[0][0])
    upkeep = num(tables.rung, "UpkeepPerWeekUSD") / 7 * demand / home
    supply = 1 - num(tables.rung, "MarginPercent") / 100
    top_share = num(tables.rung, "SalesFullPerWeekUSD") / home

    here = answer is not None
    share = {"player": num(tables.rung, "SalesStartPerWeekUSD") / home if here else 0.0}
    share["crew"] = crew_start * (1 - share["player"])
    share["others"] = 1 - share["player"] - share["crew"]
    known = {"crew": crew_start, "others": 1 - crew_start}
    normal_price = num(crew, "PriceFactor")
    crew_supply = normal_price * (1 - num(crew, "MarginPercent") / 100)

    cash, broke_days, folded = num(crew, "StartingCashUSD"), 0, False
    week = num(crew, "FixedCostPerWeekUSD")     # they never spend their last week of costs, or start a price war on less than three
    crew_case = 0.0
    piles = {"own": 0.0, "RivalTip": 0.0, "WitnessStatement": 0.0, "NeighborTip": 0.0, "SeenWithCrew": 0.0, "RivalTalks": 0.0}
    fade = {"own": 0.07}
    for kind in piles:
        if kind != "own":
            row = tables.evidence.get(kind) or tables.law_evidence[kind]
            fade[kind] = day_fade(num(row, "FadeDays"))
    grudge = respect = 0.0
    tolerated = num(rules, "ToleratedSharePercent")
    step, on_step = 0, 0
    deal, deal_ends = None, 0
    last_move, moves_made, pending = {}, [], None
    war = {"crew": 0, "player": 0}
    story = shunned = drought = 0
    profit, sales, peak = 0.0, [], 0.0
    log = {"raided": 0, "crew_raids": 0, "robbed": 0, "steps": {0: 0}, "moves": [], "signs": [], "suspect_days": 0}

    def stand(event):
        nonlocal grudge, respect
        row = tables.standing[event]
        grudge = max(0.0, min(100.0, grudge + num(row, "GrudgeChange")))
        respect = max(0.0, min(100.0, respect + num(row, "RespectChange")))

    for day in range(days):
        # 1. Customers.
        price = {"others": 1.0, "crew": normal_price * (0.75 if war["crew"] > 0 else 1.0),
                 "player": 0.75 if war["player"] > 0 else 1.0}
        lift = 1 + num(rules, "DroughtPriceRisePercent") / 100 if drought > 0 else 1.0
        reliability = PLAYER_RELIABILITY * (0.9 if story > 0 else 1) * (1 - CAUGHT_INFORMING_LOSS if shunned > 0 else 1)
        wary = crew_case >= num(case_rules, "ReasonableSuspicionAt")     # they hear the same whispers you would
        quiet = num(crew, "Caution") if wary else 0.0
        start_reach = num(rules, "ReachStartPercent") / 100     # who has heard of you on day 1
        reach = min(1.0, start_reach + (1 - start_reach) * day / num(rules, "ReachDays")) if here else 0.0
        power = num(rules, "PricePower")
        pull = {"others": known["others"],
                "crew": 0.0 if folded else known["crew"] * (1 - quiet / 2) * (price["crew"] / normal_price) ** -power,
                "player": reach * reliability ** num(rules, "ReliabilityPower") * price["player"] ** -power}
        total = sum(pull.values())
        moving = num(rules, "ShopAroundPercentPerDay") / 100
        for who in share:
            share[who] += moving * (pull[who] / total - share[who])
        cap = top_share
        if answer == "Stay small":
            cap = min(cap, num(rules, "ToleratedSharePercent") / 100)
        if deal:
            cap = min(cap, num(tables.deals[deal], "ShareCapPercent") / 100)
        if share["player"] > cap:
            spare = share["player"] - cap
            share["player"] = cap
            both = pull["crew"] + pull["others"]
            share["crew"] += spare * pull["crew"] / both
            share["others"] += spare * pull["others"] / both
        usual = crew_start * normal_price + 1 - crew_start
        average = share["crew"] * price["crew"] + share["others"] + share["player"] * price["player"]
        volume = demand / 7 / usual * (average / usual) ** -0.9     # the economy design's elasticity
        sold = {who: volume * share[who] * price[who] * lift for who in share}

        # 2. Money.
        tax = 0.0
        if deal and tables.deals[deal]["bPaysCrewTax"] == "True":
            tax = num(crew, "TaxPercent") / 100 * max(0.0, 1 - respect / 80) * sold["player"]
        earned = sold["player"] - volume * share["player"] * supply - upkeep - tax if here else 0.0
        profit += earned
        sales.append(sold["player"])
        if not folded:
            kept = (sold["crew"] * (1 - num(crew, "TributePercent") / 100) - volume * share["crew"] * crew_supply
                    - num(crew, "FixedCostPerWeekUSD") / 7 + tax)
            cash += kept
            broke_days = broke_days + 1 if cash <= 0 else 0
            cash = max(0.0, cash)
            if broke_days >= num(rules, "FoldAfterBrokeDays"):
                folded, deal, pending, step, grudge = True, None, None, 0, 0.0

        # 3. Police: one detective works the stronger case.
        counted = sorted((value for value in piles.values()), reverse=True)
        sources = sum(value >= num(case_rules, "SourceCountsFrom") for value in counted)
        extra = min(num(case_rules, "MaxCorroboratingSources"), max(0, sources - 1))
        my_case = sum(counted) * (1 + num(case_rules, "CorroborationPercent") / 100 * extra)
        worked = None
        if max(crew_case, my_case) >= num(case_rules, "OpenCaseAt"):
            worked = "player" if my_case > crew_case else "crew"
        unconfirmed = num(case_rules, "UnconfirmedShare")
        on_me = 1.0 if worked == "player" or not one_detective else unconfirmed
        on_them = 1.0 if worked == "crew" or not one_detective else unconfirmed
        rate = num(rules, "CasePerDayAtFullShare") / (demand / 7)
        crew_case = crew_case * 0.93 + num(crew, "Loudness") * (1 - quiet) * sold["crew"] * rate * on_them
        for kind in piles:
            piles[kind] *= 1 - fade[kind]
        piles["own"] += loudness * sold["player"] * rate * on_me
        peak = max(peak, my_case)
        log["suspect_days"] += my_case >= num(case_rules, "ReasonableSuspicionAt")
        line = num(case_rules, "ProbableCauseAt")
        if crew_case >= line and not folded and rng.random() < 0.25:
            log["crew_raids"] += 1
            crew_case /= 2
            cash *= 1 - num(rules, "CrewRaidCashLossPercent") / 100
            lost = share["crew"] * num(rules, "CrewRaidShareLossPercent") / 100
            share["crew"] -= lost
            known["crew"] *= 1 - num(rules, "CrewRaidShareLossPercent") / 100
            share["player" if here else "others"] += lost / 2
            share["others"] += lost / 2
            drought = int(num(rules, "DroughtDays"))
            if (step > 0 or deal) and rng.random() < num(crew, "TalkRisk"):
                piles["RivalTalks"] += num(tables.evidence["RivalTalks"], "Strength")
        known["crew"] = min(crew_start, known["crew"] + crew_start / 100)
        if my_case >= line and rng.random() < 0.25:
            log["raided"] += 1
            profit -= LAWYER_USD + max(0.0, sum(sales[-7:]))     # the week's cash and product at home
            share["others"] += share["player"] * 0.2             # DT_CaughtCarryover keeps 80% of regulars
            share["player"] *= 0.8
            for kind in piles:
                piles[kind] /= 2

        # 4. Grudge and steps.
        if folded or not here:
            continue
        over = max(0.0, share["player"] * 100 - tolerated)
        gain = over * num(rules, "GrudgePerPointPerDay") * num(crew, "GrudgeScale")
        if deal:
            gain = gain / 2 + num(tables.deals[deal], "GrudgePerDay")
            respect = min(100.0, respect + num(tables.deals[deal], "RespectPerWeek") / 7)
        grudge = max(0.0, min(100.0, grudge + gain - num(rules, "GrudgeFadePerDay")))
        respect = max(0.0, respect - num(rules, "RespectFadePerWeek") / 7)
        if step >= 1:
            tolerated += num(rules, "ToleranceRisePointsPerWeek") / 7
        on_step += 1
        if step + 1 < len(tables.step_order):
            above = tables.steps[tables.step_order[step + 1]]
            allowed = num(above, "Order") <= num(tables.steps[crew["MaxStep"]], "Order")
            if live(above) and allowed and grudge >= num(above, "MinGrudge") and on_step >= num(above, "MinDaysOnStepBefore"):
                step, on_step = step + 1, 0
                log["steps"].setdefault(step, day)
                if tables.step_order[step] == "Terms":
                    if answer == "Pay the tax":
                        deal, deal_ends = "PayTheTax", day + int(num(tables.deals["PayTheTax"], "LastsDays"))
                        grudge = max(0.0, grudge + num(tables.deals["PayTheTax"], "GrudgeAtSigning"))
                    else:
                        stand("SaidNoToTerms")
        if step and grudge <= max(0.0, num(tables.steps[tables.step_order[step]], "MinGrudge") - num(rules, "StepDownGrudge")):
            step, on_step = step - 1, 0
        if answer == "Keep your side" and step >= 1 and not deal:
            deal, deal_ends = "KeepYourSide", day + int(num(tables.deals["KeepYourSide"], "LastsDays"))
            grudge = max(0.0, grudge + num(tables.deals["KeepYourSide"], "GrudgeAtSigning"))
        if deal:
            terms = tables.deals[deal]
            if worked == "crew" and rng.random() < num(terms, "MeetingsPerWeek") / 7:
                piles["SeenWithCrew"] += num(tables.evidence["SeenWithCrew"], "Strength") * on_me
            if rng.random() < (1 - num(crew, "KeepsWord")) / 28:      # they break it, about once a deal at worst
                deal = None
            elif day >= deal_ends:                                    # and it is renewed when it runs out
                deal_ends = day + int(num(terms, "LastsDays"))

        # 5. Their move: a sign today, the move tomorrow.
        name_of_step = tables.step_order[step]
        moves_made = [when for when in moves_made if day - when < 7]
        if pending:
            name, pending = pending, None
            move = tables.moves[name]
            cash = max(0.0, cash - num(move, "CostUSD"))
            log["moves"].append((day, name, step))
            hit = num(move, "VictimStrength") * on_me
            if name == "SpreadWord":
                story = num(move, "LastsDays")
            elif name == "LeanOnRegular":
                taken = min(num(move, "SharePointsTaken") / 100, share["player"])
                share["player"] -= taken
                share["crew"] += taken
            elif name == "UndercutBlock":
                war["crew"] = num(move, "LastsDays")
            elif name == "LandlordWord":
                profit -= 2 * sold["player"] * (1 - supply)     # two days with nothing going out
            elif name == "StashRobbery":
                log["robbed"] += 1
                taken = num(move, "VictimLosesPercent") / 100 * sum(sales[-7:])
                profit -= taken
                cash += taken / 2
                crew_case += num(move, "OwnStrength") * on_them
            if move["VictimEvidence"] in piles:
                piles[move["VictimEvidence"]] += hit
        elif tables.steps[name_of_step]["bHostile"] == "True" and not deal and len(moves_made) < num(rules, "HostileMovesPerWeek"):
            choices = []
            for name, move in tables.moves.items():
                if name not in MODELED_MOVES or not live(move):
                    continue
                if move["Who"] == "Rival" and crew["SignatureMove"] != name:
                    continue
                if num(tables.steps[move["MinStep"]], "Order") > step or day - last_move.get(name, -999) < num(move, "CooldownDays"):
                    continue
                if cash < num(move, "CostUSD") + week or (name == "UndercutBlock" and cash < 3 * week):
                    continue
                choices.append(name)
            if choices and rng.random() < num(crew, "Boldness") / 2:
                weights = [num(rules, "SignatureTimes") if crew["SignatureMove"] == name else 1 for name in choices]
                pending = rng.choices(choices, weights)[0]
                last_move[pending] = day
                moves_made.append(day)
                log["signs"].append((day, pending))
        for who in war:
            war[who] -= 1
        story, shunned, drought = story - 1, shunned - 1, drought - 1

        # 6. The player's own moves.
        if answer == "Price war" and step >= 1 and day - last_move.get("mine", -999) >= num(tables.moves["UndercutBlock"], "CooldownDays"):
            war["player"], last_move["mine"] = num(tables.moves["UndercutBlock"], "LastsDays"), day
            stand("UndercutThem")
        if answer == "Call it in" and step >= 1 and day - last_move.get("mine", -999) >= num(tables.moves["CallItIn"], "CooldownDays"):
            last_move["mine"] = day
            crew_case += num(tables.moves["CallItIn"], "VictimStrength") * on_them
            if rng.random() < num(tables.moves["CallItIn"], "TraceChance"):
                stand("CaughtInforming")
                shunned = CAUGHT_INFORMING_DAYS

    log.update(profit=profit, peak=peak, share=share["player"], crew_share=share["crew"], cash=cash, folded=folded)
    return log


def average(tables, crew, rules, answer, **options):
    runs = [play(tables, crew, rules, answer, seed, **options) for seed in range(RUNS)]
    keys = ("profit", "peak", "raided", "crew_raids", "robbed", "share", "crew_share", "cash", "folded", "suspect_days")
    result = {key: mean(run[key] for run in runs) for key in keys}
    result["runs"] = runs
    return result


def idle_share(rules, idle_days):
    """How much of your turf share is left after this many days without a sale on the block:
    turf counts the last SalesWindowDays, so idle days empty the window."""
    window = num(rules, "SalesWindowDays")
    return max(0.0, window - idle_days) / window


def block_upkeep(rules, blocks):
    return num(rules, "UpkeepPerBlockUSD") * blocks ** num(rules, "UpkeepPower")


def home_heat(tables, crew):
    """The BlockHeat a crew's own sales put on its home block, once steady."""
    row = next(r for r in tables.crew_blocks.values() if r["Crew"] == crew and r["bHome"] == "True")
    weekly = tables.spending(row["Block"]) * num(row, "StartSharePercent") / 100 * num(tables.crews[crew], "PriceFactor")
    return num(tables.crews[crew], "Loudness") * weekly / 1000 * num(tables.rules["Update1"], "BlockHeatPerThousandSales")


SCENES = [("Pressers", "Stage3"), ("Pressers", "Update1"), ("Twofers", "Update1"), ("Carpool", "Update2")]


def answers_in(rules):
    """Terms only come from Update 1, so there's nothing to pay, no price war and no tip line before it."""
    return ["Stay small", "Keep your side", "Say no"] if rules == "Stage3" else list(ANSWERS)


def check(tables, results, loud, alone):
    """The design rules of docs/design/rivals.md, tested on the tables."""
    found = []

    def rule(holds, message):
        if not holds:
            found.append(message)

    suspicion = num(tables.case, "ReasonableSuspicionAt")
    for crew, rules in SCENES:
        name = f"{tables.crews[crew]['DisplayName']} ({rules} rules)"
        mine = {answer: results[crew, rules, answer] for answer in answers_in(rules)}
        left = alone[crew, rules]
        rule(left["cash"] > 0 and left["folded"] == 0, f"{name}: left alone, the crew goes broke. A rival has to be able to live.")
        richest = max(mine, key=lambda answer: mine[answer]["profit"])
        quietest = min(mine, key=lambda answer: mine[answer]["peak"])
        rule(richest != quietest, f"{name}: '{richest}' is best for both money and police risk, so there's no choice to make.")
        side = mine["Keep your side"]
        rule(side["peak"] < suspicion, f"{name}: keeping your side peaks at {side['peak']:.0f}, at or over the suspicion line of {suspicion:g}. "
                                       "There must always be a peaceful answer.")
        rule(side["profit"] > 2 * mine["Stay small"]["profit"], f"{name}: keeping your side pays less than twice staying small.")
        if "Price war" in mine:
            war, calm = mine["Price war"], mine["Say no"]
            rule(war["profit"] < 0.9 * calm["profit"] and war["cash"] < 1.05 * calm["cash"],
                 f"{name}: a price war should cost the player at least a tenth of what they keep, and not make the crew richer.")
        limit = num(tables.rules[rules], "HostileMovesPerWeek")
        for answer, result in mine.items():
            for run in result["runs"]:
                days = [run["steps"][step] for step in sorted(run["steps"])]
                if sorted(run["steps"]) != list(range(len(days))) or days != sorted(days):
                    rule(False, f"{name}, {answer}: a step was skipped.")
                signs = {(day + 1, move) for day, move in run["signs"]}
                for day, move, step in run["moves"]:
                    rule((day, move) in signs, f"{name}, {answer}: {move} came without a sign the day before.")
                    rule(day >= run["steps"].get(1, DAYS) + 6, f"{name}, {answer}: {move} came within 6 days of the first notice.")
                    close = sum(1 for other, _, _ in run["moves"] if day <= other < day + 7)
                    rule(close <= limit + 1, f"{name}, {answer}: {close} moves inside one week.")
    best = {crew: max(ANSWERS, key=lambda answer: results[crew, rules, answer]["profit"]) for crew, rules in SCENES if rules != "Stage3"}
    best_loud = {crew: max(ANSWERS, key=lambda answer: loud[crew, answer]["profit"]) for crew, rules in SCENES if rules != "Stage3"}
    rule(len(set(best.values()) | set(best_loud.values())) >= 3,
         f"the best-paid answer hardly changes with the crew or the player (ordinary {best}, careless {best_loud}).")
    second = loud["Twofers", "Say no"]["raided"], loud["Pressers", "Say no"]["raided"]
    rule(second[0] < second[1] / 2, "a careless player should be raided less than half as often beside the loud crew as beside the quiet one.")
    rule(home_heat(tables, "Twofers") > 3 * home_heat(tables, "Pressers"), "the Twofers' home block should be far hotter than the Pressers'.")
    for name, rules in tables.rules.items():
        rule(idle_share(rules, 7) == 0.5, f"DT_TurfRules {name}: a block nobody works for 7 days should lose half its share (economy design).")
        if num(rules, "UpkeepPerBlockUSD"):
            times = block_upkeep(rules, 10) / block_upkeep(rules, 1)
            rule(18 <= times <= 22, f"DT_TurfRules {name}: ten blocks cost {times:.1f} times one; the economy design says about 20.")
    return list(dict.fromkeys(found))


def usd(amount):
    return f"{'-' if amount < 0 else ''}${abs(amount):,.0f}"


def rows(tables, results, crew, rules):
    out = []
    for answer in answers_in(rules):
        r = results[crew, rules, answer]
        out.append([answer, f"{usd(r['profit'])}", f"{r['share']:.0%}", f"{r['crew_share']:.0%}", f"{r['peak']:.0f}",
                    f"{r['raided']:.1f}", f"{r['crew_raids']:.1f}", f"{r['robbed']:.1f}"])
    return out


SHAKES = [("Loudness", 0.9), ("Loudness", 1.1), ("PriceFactor", 0.95), ("PriceFactor", 1.05), ("Caution", 0), ("Caution", 2),
          ("StartingCashUSD", 0.75), ("StartingCashUSD", 1.25), ("MarginPercent", 0.95), ("MarginPercent", 1.05)]


def shake(tables, crew, rules):
    """The cover beside the loud crew comes from being second, so it can flip when two cases are close.
    This moves one of the crew's numbers at a time and shows whether the careless player still has it."""
    row, body = tables.crews[crew], []
    for column, times in [(None, 1)] + SHAKES:
        was = row.get(column)
        if column:
            row[column] = f"{float(was) * times:g}"
        line = [f"{column} {was} to {row[column]}" if column else "As it is"]
        for answer in ("Say no", "Call it in"):
            r = average(tables, crew, rules, answer, loudness=CARELESS)
            line.append(f"{usd(r['profit'])} / {r['raided']:.1f}")
        body.append(line)
        if column:
            row[column] = was
    return body


def table(header, body, markdown):
    if markdown:
        lines = ["| " + " | ".join(header) + " |", "| " + " | ".join("---" for _ in header) + " |"]
        return "\n".join(lines + ["| " + " | ".join(row) + " |" for row in body])
    widths = [max(len(str(line[i])) for line in [header] + body) for i in range(len(header))]
    return "\n".join("  " + "  ".join(str(cell).ljust(width) for cell, width in zip(line, widths)).rstrip() for line in [header] + body)


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--check", action="store_true", help="fail if a design rule is broken")
    parser.add_argument("--markdown", action="store_true", help="print markdown tables for docs/design/rivals.md")
    parser.add_argument("--shake", action="store_true", help="change the loud crew's numbers one at a time")
    args = parser.parse_args()
    try:
        tables = Tables()
        if args.shake:
            print("\nA careless player beside the Twofers: what they keep / how often they're raided\n")
            print(table(["Change", "Say no", "Call it in"], shake(tables, "Twofers", "Update1"), args.markdown))
            return 0
        results = {(crew, rules, answer): average(tables, crew, rules, answer)
                   for crew, rules in SCENES for answer in answers_in(rules)}
        loud = {(crew, answer): average(tables, crew, rules, answer, loudness=CARELESS)
                for crew, rules in SCENES if rules != "Stage3" for answer in ANSWERS}
        alone = {(crew, rules): average(tables, crew, rules, None) for crew, rules in SCENES}
    except (OSError, KeyError) as error:
        print(f"  ✗ Turf: a table or row could not be read ({error}).")
        return 1

    if not args.check:
        name_of = {scene: f"{tables.crews[scene[0]]['DisplayName']}, {scene[1]}" for scene in SCENES}
        if not args.markdown:
            header = ["Your answer", "You keep", "Your share", "Their share", "Your case peaks at", "You're raided", "They're raided", "You're robbed"]
            for crew, rules in SCENES:
                demand, held = tables.neighborhood(crew)
                left = alone[crew, rules]
                print(f"\n{name_of[crew, rules]} rules. ${demand:,.0f} a week is spent on their blocks and they start with {held:.0%}. "
                      f"Left alone for 12 weeks they hold {left['crew_share']:.0%}, have ${left['cash']:,.0f} and are raided {left['crew_raids']:.1f} times.\n")
                print(table(header, rows(tables, results, crew, rules), False))
        print("\nTwelve weeks for an ordinary player: what you keep, and what your case peaks at:\n")
        body = [[answer] + [f"{usd(results[crew, rules, answer]['profit'])} / {results[crew, rules, answer]['peak']:.0f}"
                            if answer in answers_in(rules) else "" for crew, rules in SCENES] for answer in ANSWERS]
        print(table(["Your answer"] + [name_of[scene] for scene in SCENES], body, args.markdown))
        print("\nThe same for a careless player, twice as loud: what you keep, and how often you're raided:\n")
        scenes = [scene for scene in SCENES if scene[1] != "Stage3"]
        print(table(["Your answer"] + [name_of[scene] for scene in scenes],
                    [[answer] + [f"{usd(loud[crew, answer]['profit'])} / {loud[crew, answer]['raided']:.1f}" for crew, _ in scenes]
                     for answer in ANSWERS], args.markdown))
        print("\nHow loud can you be? Times raided in twelve weeks for a player who says no, with one detective in town:\n")
        body = []
        for words, loudness in LOUD:
            line = [f"{words} ({loudness:g})"]
            for crew, rules in scenes:
                line.append(f"{average(tables, crew, rules, 'Say no', loudness=loudness)['raided']:.1f}")
            line.append(f"{average(tables, 'Twofers', 'Update1', 'Say no', loudness=loudness, one_detective=False)['raided']:.1f}")
            body.append(line)
        print(table(["How loud you are"] + [f"Beside {tables.crews[crew]['DisplayName'].replace('The', 'the')} ({num(tables.crews[crew], 'Loudness'):g})"
                                            for crew, _ in scenes] + ["Beside the Twofers, with a detective for each case"], body, args.markdown))
        print("\nHow the steps land when you say no (typical day of each step):\n")
        body = []
        for crew, rules in SCENES:
            runs = results[crew, rules, "Say no"]["runs"]
            line = [name_of[crew, rules]]
            for index in range(1, len(tables.step_order) - 1):
                days = [run["steps"][index] for run in runs if index in run["steps"]]
                line.append(f"day {mean(days):.0f}" if days else "")
            first = [run["moves"][0][0] for run in runs if run["moves"]]
            body.append(line + [f"day {mean(first):.0f}"])
        print(table(["Crew"] + [tables.steps[name]["DisplayName"] for name in tables.step_order[1:-1]] + ["First move"], body, args.markdown))
        print("\nUpkeep for blocks you lead: " + ", ".join(
            f"{count} cost ${block_upkeep(tables.rules['Update2'], count):,.0f} a week" for count in (1, 3, 5, 10)) + ".")
        print("Heat a crew's own sales put on its home block: " + ", ".join(
            f"{tables.crews[crew]['DisplayName']} {home_heat(tables, crew):.0f}" for crew in ("Pressers", "Twofers", "Carpool")) + ".\n")

    broken = check(tables, results, loud, alone)
    for line in broken:
        print(f"  ✗ Turf: {line}")
    if args.check and not broken:
        print(f"  ✓ Turf: {len(SCENES)} crews played for twelve weeks, and every design rule in docs/design/rivals.md holds.")
    return 1 if args.check and broken else 0


if __name__ == "__main__":
    sys.exit(main())
