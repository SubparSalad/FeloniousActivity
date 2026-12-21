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
  4. Design rules, such as every customer being an adult (content rule 5), and
     the character creator's rules (Data/Character/README.md).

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
        "NoticedBy": ("name",),
        "Notes": ("text",),
    },
    "Heat/DT_HeatLevels.csv": {
        "Version": VERSION,
        "DisplayName": ("text",),
        "MinHeat": ("num", 0, 100),
        "ResponseEvent": ("name",),
        "ChancePerDay": SHARE,
        "bOnlyOnce": ("bool",),
        "Notes": ("text",),
    },
}

# Tables owned by other threads of work. Checked for references only, when present.
PLANT_STRAINS = "Growing/DT_PlantStrains.csv"
PLANT_RULES = "Growing/DT_PlantRules.csv"

# The character creator's tables (Data/Character/README.md). Their colors, asset
# paths and cross-links are checked in check_character() below.
SLOTS = ["Body", "Head", "Hair", "FacialHair", "Brows", "Top", "Bottom", "Shoes", "Glasses"]
REQUIRED_SLOTS = ["Body", "Head", "Brows", "Top", "Bottom", "Shoes"]
PALETTES = ["Skin", "Hair", "Eyes", "Clothing"]
SLEEVES = ["None", "Sleeveless", "Short", "Long"]
HEIGHT_CM = ("num", 150, 220)   # the floor keeps every body adult-sized (content rule 5)
NAME_LENGTH = ("int", 1, 24)
TABLES.update({
    "Character/DT_CreatorRules.csv": {
        "bShowCreator": ("bool",),
        "DefaultLook": ("name",),
        "DefaultPronouns": ("name",),
        "DefaultVoice": ("name",),
        "NameMinLength": NAME_LENGTH,
        "NameMaxLength": NAME_LENGTH,
        "bAllowCustomPronouns": ("bool",),
        "CustomPronounMaxLength": NAME_LENGTH,
        "HeightMinCm": HEIGHT_CM,
        "HeightMaxCm": HEIGHT_CM,
        "BaseHeightCm": HEIGHT_CM,
        "VoicePitchMaxSemitones": ("num", 0, 4),
        "Notes": ("text",),
    },
    "Character/DT_PronounSets.csv": {
        "Version": VERSION,
        "DisplayName": ("text",),
        "Subject": ("text",),
        "Object": ("text",),
        "PossessiveAdjective": ("text",),
        "PossessivePronoun": ("text",),
        "Reflexive": ("text",),
        "bPluralVerbs": ("bool",),
        "TextGender": ("enum", ["Masculine", "Feminine", "Neuter"]),
        "Notes": ("text",),
    },
    "Character/DT_AppearanceColors.csv": {
        "Version": VERSION,
        "Palette": ("enum", PALETTES),
        "DisplayName": ("text",),
        "ColorHex": ("text",),
        "Notes": ("text",),
    },
    "Character/DT_AppearanceParts.csv": {
        "Version": VERSION,
        "Slot": ("enum", SLOTS),
        "DisplayName": ("text",),
        "Mesh": ("text",),
        "ColorPalette": ("enum", ["None"] + PALETTES),
        "DefaultColor": ("name",),
        "Sleeves": ("enum", SLEEVES),
        "Notes": ("text",),
    },
    "Character/DT_LookPresets.csv": {
        "Version": VERSION,
        "DisplayName": ("text",),
        "CombinedMesh": ("text",),
        **{slot: ("name",) for slot in SLOTS},
        "SkinTone": ("name",),
        "HairColor": ("name",),
        "EyeColor": ("name",),
        "TopColor": ("name",),
        "BottomColor": ("name",),
        "ShoesColor": ("name",),
        "Height": SHARE,
        "Frame": SHARE,
        "Build": SHARE,
        "Notes": ("text",),
    },
    "Character/DT_VoiceSets.csv": {
        "Version": VERSION,
        "DisplayName": ("text",),
        "VoiceCard": ("text",),
        "VoiceAsset": ("text",),
        "Notes": ("text",),
    },
    "Character/DT_BodySliders.csv": {
        "Version": VERSION,
        "Group": ("enum", ["Body", "Face"]),
        "DisplayName": ("text",),
        "LowLabel": ("text",),
        "HighLabel": ("text",),
        "DefaultValue": SHARE,
        "Notes": ("text",),
    },
})
# Look columns that name a color, and the palette each must come from.
LOOK_COLORS = {"SkinTone": "Skin", "HairColor": "Hair", "EyeColor": "Eyes",
               "TopColor": "Clothing", "BottomColor": "Clothing", "ShoesColor": "Clothing"}
HEX_COLOR = re.compile(r"^[0-9A-Fa-f]{6}$")
PRONOUN_FORMS = ["Subject", "Object", "PossessiveAdjective", "PossessivePronoun", "Reflexive"]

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


def check_asset_path(where, row_name, column, value, prefix):
    """An asset path is None, or /Game/FeloniousActivity/.../<prefix>_Name.<prefix>_Name."""
    if value == "None":
        return
    match = re.match(r"^/Game/FeloniousActivity/(?:[A-Za-z0-9_]+/)+([A-Za-z0-9_]+)\.([A-Za-z0-9_]+)$", value)
    if not match or match.group(1) != match.group(2) or not match.group(1).startswith(prefix + "_"):
        problem(f"{where}, row {row_name}, {column}",
                f"'{value}' should be None or an asset path like "
                f"/Game/FeloniousActivity/<Folder>/{prefix}_Name.{prefix}_Name (the name twice, "
                f"starting with {prefix}_).")


def check_character(rules, creator, pronouns, colors, parts, looks, voices, sliders):
    """Cross-checks for the character creator's tables, explained in Data/Character/README.md."""
    folder = "Data/Character"

    def color_of(where, row_name, column, value, palette, version):
        check_reference(where, row_name, column, value, "DT_AppearanceColors", colors, version=version)
        if colors and value in colors and colors[value].get("Palette") != palette:
            problem(f"{where}, row {row_name}, {column}",
                    f"'{value}' is a {colors[value].get('Palette')} color; this column needs a {palette} color.")

    if colors:
        where = f"{folder}/DT_AppearanceColors.csv"
        for name, row in colors.items():
            if not HEX_COLOR.match(row.get("ColorHex", "")):
                problem(f"{where}, row {name}, ColorHex",
                        f"'{row.get('ColorHex', '')}' should be six hex digits, like 8D5524 (no #).")

    if parts:
        where = f"{folder}/DT_AppearanceParts.csv"
        for name, row in parts.items():
            version = num(row, "Version")
            check_asset_path(where, name, "Mesh", row.get("Mesh", ""), "SK")
            palette, default = row.get("ColorPalette"), row.get("DefaultColor", "")
            if palette == "None" and default != "None":
                problem(f"{where}, row {name}", "has a DefaultColor but ColorPalette is None.")
            elif palette in PALETTES and default != "None":
                color_of(where, name, "DefaultColor", default, palette, version)
            is_top = row.get("Slot") == "Top"
            if is_top and row.get("Sleeves") == "None":
                problem(f"{where}, row {name}",
                        "a Top needs Sleeves set to Sleeveless, Short or Long, so the first-person arms match it.")
            if not is_top and row.get("Sleeves") != "None":
                problem(f"{where}, row {name}", "only a Top has Sleeves; set it to None.")

    if looks:
        where = f"{folder}/DT_LookPresets.csv"
        for name, row in looks.items():
            version = num(row, "Version")
            check_asset_path(where, name, "CombinedMesh", row.get("CombinedMesh", ""), "SK")
            for slot in SLOTS:
                value = row.get(slot, "")
                if value == "None":
                    if slot in REQUIRED_SLOTS:
                        problem(f"{where}, row {name}, {slot}", f"every look needs a part in {slot}; only Hair, FacialHair and Glasses can be None.")
                    continue
                check_reference(where, name, slot, value, "DT_AppearanceParts", parts, version=version)
                if parts and value in parts and parts[value].get("Slot") != slot:
                    problem(f"{where}, row {name}, {slot}",
                            f"'{value}' is a {parts[value].get('Slot')} part, not a {slot} part.")
            for column, palette in LOOK_COLORS.items():
                color_of(where, name, column, row.get(column, ""), palette, version)

    if pronouns:
        where = f"{folder}/DT_PronounSets.csv"
        for name, row in pronouns.items():
            for column in PRONOUN_FORMS:
                value = row.get(column, "")
                if not re.match(r"^[a-z]+$", value):
                    problem(f"{where}, row {name}, {column}",
                            f"'{value}' should be one lowercase word: the game capitalizes it when needed.")

    if voices:
        where = f"{folder}/DT_VoiceSets.csv"
        for name, row in voices.items():
            check_asset_path(where, name, "VoiceAsset", row.get("VoiceAsset", ""), "DA")
            if "adult" not in row.get("VoiceCard", "").lower():
                problem(f"{where}, row {name}, VoiceCard",
                        "a voice card is a prompt for a generated voice, so it must say the voice is an adult (content rule 5).")

    if sliders is not None:
        for needed in ("Height", "Frame", "Build"):
            if needed not in sliders:
                problem(f"{folder}/DT_BodySliders.csv",
                        f"needs a {needed} row: every look in DT_LookPresets sets it.")

    if creator is not None and rules is not None:
        where = f"{folder}/DT_CreatorRules.csv"
        for name in rules:
            if name not in creator:
                problem(where, f"needs a row named {name}, to match the preset in DT_GameRules.")
        for name, row in creator.items():
            if name not in rules:
                problem(where, f"row {name} has no preset of the same name in DT_GameRules.")
                continue
            version = num(rules[name], "DemoVersion")
            shown = row.get("bShowCreator") == "True"
            for column, target, table in (("DefaultLook", "DT_LookPresets", looks),
                                          ("DefaultPronouns", "DT_PronounSets", pronouns),
                                          ("DefaultVoice", "DT_VoiceSets", voices)):
                value = row.get(column, "")
                if shown and value == "None":
                    problem(f"{where}, row {name}, {column}", "the creator is shown, so it needs a default.")
                check_reference(where, name, column, value, target, table, version=version)
            low, high = num(row, "NameMinLength"), num(row, "NameMaxLength")
            if low is not None and high is not None and low > high:
                problem(f"{where}, row {name}", "NameMinLength is longer than NameMaxLength.")
            low, base, high = num(row, "HeightMinCm"), num(row, "BaseHeightCm"), num(row, "HeightMaxCm")
            if None not in (low, base, high) and not low <= base <= high:
                problem(f"{where}, row {name}", "BaseHeightCm should sit between HeightMinCm and HeightMaxCm.")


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

    if levels:
        where = "Data/Heat/DT_HeatLevels.csv"
        thresholds = [num(row, "MinHeat") for row in levels.values()]
        if None not in thresholds:
            if thresholds != sorted(thresholds):
                problem(where, "rows should go from the lowest MinHeat to the highest.")
            if thresholds and thresholds[0] != 0:
                problem(where, "the first level should start at MinHeat 0.")

    check_character(rules,
                    rows_of("Character/DT_CreatorRules.csv"),
                    rows_of("Character/DT_PronounSets.csv"),
                    rows_of("Character/DT_AppearanceColors.csv"),
                    rows_of("Character/DT_AppearanceParts.csv"),
                    rows_of("Character/DT_LookPresets.csv"),
                    rows_of("Character/DT_VoiceSets.csv"),
                    rows_of("Character/DT_BodySliders.csv"))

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
