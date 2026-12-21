#!/usr/bin/env python3
"""Checks the game's data tables (the CSV files under Data/) before Unreal imports them.

Unreal matches each CSV column to a property of the table's row struct by name,
so a typo in a header, an empty number or a stray "$" makes an import fail or
quietly load a zero. This script catches those mistakes, and a few design rules,
while they are still easy to fix.

What it checks:
  1. Every CSV under Data/ reads as UTF-8, has a header, the same number of cells
     on every row, and unique, non-empty row names (the first column).
  2. The tables listed in TABLES below have exactly the expected columns, and
     every cell holds the right kind of value: a whole number, a number, True or
     False, or one of a fixed list of words.
  3. Links between tables point at rows that exist, such as a customer's
     UsualOrder naming a row in DT_PackageSizes.
  4. Design rules, such as every customer being an adult (content rule 5).

Tables from other systems (for example Data/Story/ or the plant tables) get the
general checks in step 1 only.

Run it from anywhere:  python3 Tools/check-data.py
Tools/check-repo.sh runs it too, so GitHub checks every push.
Only the Python standard library is used.
"""

import csv
import io
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DATA = ROOT / "Data"

ROW_NAME = re.compile(r"^[A-Za-z][A-Za-z0-9_]*$")
NUMBER = re.compile(r"^-?\d+(\.\d+)?$")
WHOLE = re.compile(r"^-?\d+$")

# Column kinds:
#   ("int", lo, hi)    whole number in [lo, hi]
#   ("num", lo, hi)    number in [lo, hi]
#   ("bool",)          True or False
#   ("enum", [...])    one of the listed words
#   ("name",)          a row name style word, or None
#   ("text",)          any text, may be empty
VERSION = ("int", 1, 6)
MONEY = ("num", 0, 100000)
PERCENT = ("num", 0, 100)
SHARE = ("num", 0, 1)
WEEKDAYS = ["Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday", "Sunday"]
SCENTS = ["Any", "PepperyCitrus", "EarthyPine", "FruityHerbal"]
EFFECTS = [
    "None", "Airflow", "AutoLightSchedule", "BlocksLightLeak", "CoolingWatts",
    "CureCapacityGrams", "DoorSecurity", "HangDrying", "RevealsClimate",
    "RevealsPh", "RevealsTrichomes", "ScaleStepGrams", "SeesVisitor", "WaterQuality",
]
GRADES = ["Exotic", "Loud", "Good", "Mids", "Shake"]
# Heat events, witnesses and responses each need code in the heat model
# (Plugins/FeloniousSim/Source/FeloniousSim/Public/Heat/HeatModel.h). A new one is
# a job for Claude: the name goes there and here in the same commit.
HEAT_EVENTS = [
    "SaleAtDoor", "VisitorAtNight", "ExtraVisitor", "NewFaceAtDoor", "SmellLeak", "LightLeakHour",
    "NoiseHour", "PowerBillSpike", "GrowWasteInTrash", "DeliverySeesGrow", "LandlordSmellsGrow",
    "RepairmanSeesGrow", "CustomerInTrouble", "UndercoverSale",
]
WITNESSES = ["Neighbor", "Landlord", "Police", "Utility", "DeliveryDriver", "Repairman"]
RESPONSES = ["None", "NeighborComment", "InspectionNotice", "PatrolSlowsDown", "PoliceKnock", "WarningEnding"]

TABLES = {
    "Core/DT_GameRules.csv": {
        "DemoVersion": VERSION,
        "PlantRules": ("name",),
        "RealMinutesPerGameDay": ("num", 0.5, 240),
        "StartDayOfWeek": ("enum", WEEKDAYS),
        "WakeUpHour": ("int", 0, 23),
        "NightStartHour": ("int", 0, 23),
        "NightEndHour": ("int", 0, 23),
        "DemoLengthDays": ("int", 0, 365),
        "StartingCashUSD": MONEY,
        "StarterStrain": ("name",),
        "StarterSeedCount": ("int", 0, 20),
        "PlayerMinPricePerGramUSD": MONEY,
        "PlayerMaxPricePerGramUSD": MONEY,
        "StartingPricePerGramUSD": MONEY,
        "OrderTextFirstHour": ("int", 0, 23),
        "VisitFirstHour": ("int", 0, 23),
        "DoorWaitMinutes": ("int", 1, 1440),
        "EvictionDaysLate": ("int", 0, 30),
        "FrontedProductGrams": ("num", 0, 1000),
        "FrontedDebtUSD": MONEY,
        "FrontDueDay": ("int", 0, 365),
        "ContactBuysPerGramUSD": MONEY,
        "ContactOuncePriceUSD": MONEY,
        "ContactPriceRisePercent": PERCENT,
        "MaxVisitorsPerDay": ("int", 0, 100),
        "NightNoiseLimitDb": ("num", 0, 120),
        "PowerSpikePercent": ("num", 0, 1000),
        "CircuitLimitWatts": ("num", 0, 100000),
        "MovingUpSavingsUSD": MONEY,
        "Notes": ("text",),
    },
    "Economy/DT_Customers.csv": {
        "Version": VERSION,
        "DisplayName": ("text",),
        "Age": ("int", 18, 99),
        "Occupation": ("text",),
        "Profile": ("enum", ["Occasional", "Regular", "Heavy"]),
        "UsualOrder": ("name",),
        "OrdersPerWeek": ("num", 0, 14),
        "FirstDay": ("int", 1, 365),
        "PaysPerGramUSD": MONEY,
        "HaggleLimitPerGramUSD": MONEY,
        "WalkAwayChanceAtLimit": SHARE,
        "LightBagToleranceGrams": ("num", 0, 28),
        "WeeklyBudgetUSD": MONEY,
        "PayDay": ("enum", WEEKDAYS),
        "PreferredScent": ("enum", SCENTS),
        "PotencyWeight": SHARE,
        "AromaWeight": SHARE,
        "LookWeight": SHARE,
        "PriceElasticity": ("num", 0, 5),
        "MeetingWindowHours": ("num", 0, 24),
        "StartingTrust": PERCENT,
        "ReferralChancePerWeek": SHARE,
        "AsksForCreditChance": SHARE,
        "TalkRisk": SHARE,
        "FakeBillChance": SHARE,
        "ReferredBy": ("name",),
        "bIsUndercover": ("bool",),
        "Notes": ("text",),
    },
    "Economy/DT_PackageSizes.csv": {
        "Version": VERSION,
        "DisplayName": ("text",),
        "Grams": ("num", 0.1, 1000),
        "StreetPriceUSD": MONEY,
        "Notes": ("text",),
    },
    "Economy/DT_GradePrices.csv": {
        "Version": VERSION,
        "PriceMultiplier": ("num", 0, 10),
        "Notes": ("text",),
    },
    "Economy/DT_Seeds.csv": {
        "Version": VERSION,
        "DisplayName": ("text",),
        "PriceUSD": MONEY,
        "SoldBy": ("enum", ["None", "Online", "Plumber"]),
        "FemaleChancePercent": PERCENT,
        "ScentFamily": ("enum", SCENTS[1:]),
        "ShopBlurb": ("text",),
        "Notes": ("text",),
    },
    "Economy/DT_Bills.csv": {
        "Version": VERSION,
        "DisplayName": ("text",),
        "PaidTo": ("text",),
        "FixedAmountUSD": MONEY,
        "PricePerUnitUSD": MONEY,
        "Unit": ("name",),
        "BaselineUnitsPerDay": ("num", 0, 10000),
        "IntervalDays": ("int", 1, 365),
        "FirstDueDay": ("int", 1, 365),
        "GraceDays": ("int", 0, 30),
        "LateFeeUSD": MONEY,
        "Notes": ("text",),
    },
    "Economy/DT_TrustEvents.csv": {
        "Version": VERSION,
        "TrustChange": ("num", -100, 100),
        "WordOfMouth": ("num", -1, 1),
        "Notes": ("text",),
    },
    "Growing/DT_Equipment.csv": {
        "Version": VERSION,
        "DisplayName": ("text",),
        "Brand": ("text",),
        "Category": ("enum", ["Space", "Light", "Airflow", "Container", "GrowMedium", "Watering",
                              "Tool", "Meter", "Packaging", "Storage", "Security", "Room"]),
        "Kind": ("enum", ["Starter", "Consumable", "Tool", "Upgrade"]),
        "SoldBy": ("enum", ["None", "Online", "Plumber"]),
        "PriceUSD": MONEY,
        "AvailableFromDay": ("int", 1, 365),
        "PowerWatts": ("num", 0, 10000),
        "NoiseDb": ("num", 0, 120),
        "LightOutput": ("num", 0, 1),
        "BestDistanceCm": ("num", 0, 300),
        "BurnDistanceCm": ("num", 0, 300),
        "SmellReductionPercent": PERCENT,
        "PlantSlots": ("int", 0, 100),
        "SizeLiters": ("num", 0, 1000),
        "Uses": ("int", 0, 10000),
        "Effect": ("enum", EFFECTS),
        "EffectAmount": ("num", 0, 10000),
        "Notes": ("text",),
    },
    "Heat/DT_HeatEvents.csv": {
        "Version": VERSION,
        "DisplayName": ("text",),
        "HeatAdded": ("num", 0, 100),
        "FadeDays": ("num", 0.1, 365),
        "NoticedBy": ("enum", WITNESSES),
        "Notes": ("text",),
    },
    "Heat/DT_HeatLevels.csv": {
        "Version": VERSION,
        "DisplayName": ("text",),
        "MinHeat": ("num", 0, 100),
        "ResponseEvent": ("enum", RESPONSES),
        "ChancePerDay": SHARE,
        "bOnlyOnce": ("bool",),
        "Notes": ("text",),
    },
}

# Tables owned by other threads of work. Checked for references only, when present.
PLANT_STRAINS = "Growing/DT_PlantStrains.csv"
PLANT_RULES = "Growing/DT_PlantRules.csv"

problems = []
notes = []


def problem(where, message):
    problems.append(f"{where}: {message}")


def read_table(path):
    """Returns (header, rows) where rows maps row name -> {column: text}, or None."""
    where = path.relative_to(ROOT).as_posix()
    try:
        text = path.read_text(encoding="utf-8-sig")
    except UnicodeDecodeError:
        problem(where, "is not saved as UTF-8. Save it again as CSV with UTF-8 encoding.")
        return None
    try:
        lines = list(csv.reader(io.StringIO(text, newline=""), strict=True))
    except csv.Error as error:
        problem(where, f"cannot be read as CSV ({error}). A double quote is probably not closed.")
        return None
    lines = [line for line in lines if any(cell.strip() for cell in line)]
    if not lines:
        problem(where, "is empty. It needs a header row.")
        return None
    header, body = lines[0], lines[1:]
    rows = {}
    for number, line in enumerate(body, start=2):
        if len(line) != len(header):
            problem(where, f"line {number} has {len(line)} cells but the header has {len(header)}. "
                           "A comma inside text needs the whole cell in double quotes.")
            continue
        name = line[0].strip()
        if not name:
            problem(where, f"line {number} has no row name in the first column.")
            continue
        if name in rows:
            problem(where, f"row name {name} is used twice. Row names must be unique.")
            continue
        rows[name] = dict(zip(header, line))
    return header, rows


def check_cell(where, row, column, value, kind):
    tag = kind[0]
    spot = f"{where}, row {row}, {column}"
    if tag == "text":
        return
    if value != value.strip():
        problem(spot, f"'{value}' has spaces at the start or end.")
        return
    if value == "":
        problem(spot, "is empty. Every number and word column needs a value (use 0 or None).")
        return
    if tag in ("int", "num"):
        if value.startswith("$") or "%" in value:
            problem(spot, f"'{value}' should be a plain number, without $ or %.")
            return
        pattern = WHOLE if tag == "int" else NUMBER
        if not pattern.match(value):
            kind_name = "a whole number" if tag == "int" else "a number with a dot for decimals"
            problem(spot, f"'{value}' should be {kind_name}.")
            return
        number = float(value)
        lo, hi = kind[1], kind[2]
        if not lo <= number <= hi:
            problem(spot, f"{value} is outside the allowed range {lo} to {hi}.")
    elif tag == "bool":
        if value not in ("True", "False"):
            problem(spot, f"'{value}' should be True or False.")
    elif tag == "enum":
        if value not in kind[1]:
            problem(spot, f"'{value}' is not one of: {', '.join(kind[1])}.")
    elif tag == "name":
        if value != "None" and not ROW_NAME.match(value):
            problem(spot, f"'{value}' should be a single word of letters, digits and _ (or None).")


def num(row, column):
    try:
        return float(row[column])
    except (KeyError, ValueError):
        return None


def check_reference(where, row_name, column, value, target, target_rows, allow_none=True,
                    version=None):
    if value == "None" and allow_none:
        return
    if target_rows is None:
        return
    if value not in target_rows:
        problem(f"{where}, row {row_name}, {column}", f"'{value}' is not a row in {target}.")
        return
    if version is not None:
        other = num(target_rows[value], "Version")
        if other is not None and other > version:
            problem(f"{where}, row {row_name}, {column}",
                    f"points at {value}, which only arrives in version {other:g}, "
                    f"later than this row's version {version:g}.")


def main():
    if not DATA.is_dir():
        print("No Data/ folder, nothing to check.")
        return 0

    tables = {}
    for path in sorted(DATA.rglob("*.csv")):
        relative = path.relative_to(DATA).as_posix()
        result = read_table(path)
        if result is not None:
            tables[relative] = result

    # Known tables: exact columns and cell values.
    for relative, columns in TABLES.items():
        where = f"Data/{relative}"
        if relative not in tables:
            problem(where, "is missing.")
            continue
        header, rows = tables[relative]
        expected = list(columns)
        actual = header[1:]
        missing = [c for c in expected if c not in actual]
        extra = [c for c in actual if c not in expected]
        if missing:
            problem(where, f"is missing column(s): {', '.join(missing)}.")
        if extra:
            problem(where, f"has column(s) the row struct does not have: {', '.join(extra)}. "
                           "Check the spelling, or add the property to the struct and to this script.")
        for name, row in rows.items():
            if not ROW_NAME.match(name):
                problem(where, f"row name '{name}' should be a single word of letters, digits and _.")
            for column, kind in columns.items():
                if column in row:
                    check_cell(where, name, column, row[column], kind)

    def rows_of(relative):
        return tables[relative][1] if relative in tables else None

    rules = rows_of("Core/DT_GameRules.csv")
    customers = rows_of("Economy/DT_Customers.csv")
    sizes = rows_of("Economy/DT_PackageSizes.csv")
    grades = rows_of("Economy/DT_GradePrices.csv")
    seeds = rows_of("Economy/DT_Seeds.csv")
    equipment = rows_of("Growing/DT_Equipment.csv")
    levels = rows_of("Heat/DT_HeatLevels.csv")
    plant_strains = rows_of(PLANT_STRAINS)
    plant_rules = rows_of(PLANT_RULES)

    if plant_strains is None:
        notes.append(f"Data/{PLANT_STRAINS} is not in the repository yet, so seed rows were not matched to strains.")
    if plant_rules is None:
        notes.append(f"Data/{PLANT_RULES} is not in the repository yet, so PlantRules was not matched.")

    if rules:
        for name, row in rules.items():
            where = "Data/Core/DT_GameRules.csv"
            version = num(row, "DemoVersion")
            check_reference(where, name, "StarterStrain", row.get("StarterStrain", ""),
                            "DT_Seeds", seeds, version=version)
            check_reference(where, name, "PlantRules", row.get("PlantRules", ""),
                            "DT_PlantRules", plant_rules, allow_none=False)
            low, high = num(row, "PlayerMinPricePerGramUSD"), num(row, "PlayerMaxPricePerGramUSD")
            if low is not None and high is not None and low >= high:
                problem(f"{where}, row {name}", "PlayerMinPricePerGramUSD must be below PlayerMaxPricePerGramUSD.")
            start = num(row, "StartingPricePerGramUSD")
            if None not in (low, high, start) and not low <= start <= high:
                problem(f"{where}, row {name}",
                        "StartingPricePerGramUSD must be between PlayerMinPricePerGramUSD and PlayerMaxPricePerGramUSD.")
            texts, visits, night = (num(row, c) for c in ("OrderTextFirstHour", "VisitFirstHour", "NightStartHour"))
            if None not in (texts, visits, night) and not texts < visits < night:
                problem(f"{where}, row {name}",
                        "the hours must go OrderTextFirstHour, then VisitFirstHour, then NightStartHour: "
                        "texts come first, knocks in the evening, and everyone is gone by night.")

    if customers:
        where = "Data/Economy/DT_Customers.csv"
        for name, row in customers.items():
            version = num(row, "Version")
            check_reference(where, name, "UsualOrder", row.get("UsualOrder", ""),
                            "DT_PackageSizes", sizes, allow_none=False, version=version)
            check_reference(where, name, "ReferredBy", row.get("ReferredBy", ""),
                            "DT_Customers", customers, version=version)
            weights = [num(row, c) for c in ("PotencyWeight", "AromaWeight", "LookWeight")]
            if None not in weights and abs(sum(weights) - 1) > 0.011:
                problem(f"{where}, row {name}",
                        f"PotencyWeight, AromaWeight and LookWeight add up to {sum(weights):.2f}; they should add up to 1.")
            pays, limit = num(row, "PaysPerGramUSD"), num(row, "HaggleLimitPerGramUSD")
            if pays is not None and limit is not None and limit < pays:
                problem(f"{where}, row {name}", "HaggleLimitPerGramUSD is below PaysPerGramUSD.")
            if row.get("ReferredBy") == name:
                problem(f"{where}, row {name}", "a customer cannot refer themselves.")

    if grades is not None and sorted(grades) != sorted(GRADES):
        problem("Data/Economy/DT_GradePrices.csv",
                f"needs exactly one row for each grade the plant sim gives: {', '.join(GRADES)}.")

    if seeds and plant_strains is not None:
        for name in seeds:
            if name not in plant_strains:
                problem("Data/Economy/DT_Seeds.csv", f"row {name} has no matching strain in Data/{PLANT_STRAINS}.")

    if equipment:
        where = "Data/Growing/DT_Equipment.csv"
        for name, row in equipment.items():
            light = num(row, "LightOutput")
            best, burn = num(row, "BestDistanceCm"), num(row, "BurnDistanceCm")
            if row.get("Category") == "Light":
                if not light:
                    problem(f"{where}, row {name}", "a Light needs a LightOutput above 0.")
                if best is not None and burn is not None and not burn < best:
                    problem(f"{where}, row {name}", "BurnDistanceCm must be shorter than BestDistanceCm.")
            elif light:
                problem(f"{where}, row {name}", "only Light rows should have a LightOutput.")
            if row.get("Effect") == "None" and num(row, "EffectAmount"):
                problem(f"{where}, row {name}", "EffectAmount is set but Effect is None.")

    heat_events = rows_of("Heat/DT_HeatEvents.csv")
    if heat_events is not None:
        where = "Data/Heat/DT_HeatEvents.csv"
        for name in heat_events:
            if name not in HEAT_EVENTS:
                problem(where, f"row {name} is not a heat event the game adds, so it would never happen. "
                               "A new heat event needs code: ask Claude to add it to the heat model.")
        for name in HEAT_EVENTS:
            if name not in heat_events:
                problem(where, f"has no row {name}. The heat model adds this event, so it needs its numbers here.")

    if levels:
        where = "Data/Heat/DT_HeatLevels.csv"
        thresholds = [num(row, "MinHeat") for row in levels.values()]
        if None not in thresholds:
            if thresholds != sorted(thresholds):
                problem(where, "rows should go from the lowest MinHeat to the highest.")
            if thresholds and thresholds[0] != 0:
                problem(where, "the first level should start at MinHeat 0.")

    checked = len(tables)
    for line in notes:
        print(f"  - {line}")
    if problems:
        for line in problems:
            print(f"  ✗ {line}")
        print(f"\nFound {len(problems)} problem(s) in the data tables.")
        return 1
    print(f"  ✓ Data tables: {checked} CSV file(s) read, columns and values look right.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
