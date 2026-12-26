#!/usr/bin/env python3
"""Checks that every data table fits the C++ row struct Unreal reads it with.

Unreal matches a CSV's columns to the properties of its row struct by name. If the
two drift apart, nobody notices until the table is imported, which can be weeks
after the change. Tools/check-data.py holds the one list of every table's columns
(TABLES) and checks every cell against it. This check compares that list with the
C++: the plugin's headers, and the structs in Data/row-structs.md that are waiting
to be pasted in. A cell that fits TABLES then fits the struct too.

What it checks:
  1. Every row struct says which table it reads ("One row of DT_Customers"), and
     that table is in TABLES.
  2. The table's columns and the struct's properties have the same names, capitals
     included, with none missing on either side.
  3. Every value the column allows fits its property: whole numbers for int32,
     numbers inside ClampMin and ClampMax, only words the enum has, names for
     FName, and asset paths.
  4. Every number, switch and enum property has a starting value. Unreal's editor
     logs an error on startup for one that doesn't.
  5. No two structs or enums share a name, which stops the build. This can't see
     Unreal's own names: before adding a type, search for its name in Epic's API docs.
  6. The import tables in Data/README.md and build week 1 name the right row struct.
  7. A table without a struct says so, in Data/row-structs.md or its folder's README.
  8. The limits the plugin's models put on a number (the lists in its ...Columns.h
     files) are the ones in TABLES. A table outside them doesn't load.

Run it from anywhere:  python3 Tools/check-structs.py
Tools/check-repo.sh runs it too, so GitHub checks every push.
Only the Python standard library is used.
"""

import argparse
import difflib
import importlib
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DATA = ROOT / "Data"
STRUCT_PAGE = DATA / "row-structs.md"
WEEK_1 = ROOT / "docs/guides/build-weeks/weeks-01-04.md"
HEADERS = [*sorted(ROOT.glob("Plugins/*/Source/**/Public/**/*.h")), *sorted(ROOT.glob("Source/**/*.h"))]

# Enums that Unreal defines, for the structs that use them.
UNREAL_ENUMS = {"ETextGender": ["Masculine", "Feminine", "Neuter"]}

STRUCT = re.compile(r"(?P<comment>/\*\*(?:(?!\*/).)*\*/)?\s*USTRUCT\([^)]*\)\s*struct\s+(?:\w+_API\s+)?(?P<name>F\w+)"
                    r"\s*:\s*public\s+FTableRowBase\s*\{(?P<body>.*?)\n\};", re.S)
ENUM = re.compile(r"UENUM\([^)]*\)\s*enum\s+class\s+(?P<name>E\w+)[^{]*\{(?P<body>.*?)\n\};", re.S)
PROPERTY = re.compile(r"UPROPERTY\((?P<specifiers>(?:[^()]|\([^()]*\))*)\)\s*(?P<type>[\w:]+(?:<[^;=]*>)?)\s+(?P<name>\w+)"
                      r"\s*(?P<start>=[^;]+|\{[^;]*\})?;")
TABLE_NAME = re.compile(r"\brow of (DT_\w+)")
CLAMP = re.compile(r'(ClampM(?:in|ax))\s*=\s*"?(-?[\d.]+)"?')

# The lists of number columns in the plugin's ...Columns.h files, and the table each one reads.
MODELS = {
    "PlantModelColumns.h": {"StrainNumberColumns": "DT_PlantStrains", "RulesNumberColumns": "DT_PlantRules"},
    "StrainGeneticsColumns.h": {"GeneticsNumberColumns": "DT_GeneticsRules"},
    "CraftModelColumns.h": {"RecipeNumberColumns": "DT_Recipes", "StepNumberColumns": "DT_RecipeSteps",
                            "RulesNumberColumns": "DT_CraftRules", "SkillCurveColumns": "DT_SkillRules"},
    "SkillModelColumns.h": {"RulesNumberColumns": "DT_SkillRules"},
    "StashModelColumns.h": {"RulesNumberColumns": "DT_StashRules", "SpotNumberColumns": "DT_Equipment"},
    "NerveModelColumns.h": {"RulesNumberColumns": "DT_NerveRules", "EventNumberColumns": "DT_NerveEvents",
                            "BandNumberColumns": "DT_NerveBands"},
    "AwayModelColumns.h": {"RulesNumberColumns": "DT_AwayRules"},
    "CashBricksColumns.h": {"RulesNumberColumns": "DT_CashRules"},
    "SoundscapeModelColumns.h": {"RulesNumberColumns": "DT_SoundRules"},
    "BulkBuyersColumns.h": {"RulesNumberColumns": "DT_BulkBuyers"},
    "PreRollsColumns.h": {"RulesNumberColumns": "DT_PreRollRules"},
    "HaggleColumns.h": {"RulesNumberColumns": "DT_HaggleRules", "ReasonNumberColumns": "DT_HaggleReasons",
                        "PersonNumberColumns": "DT_Customers"},
    "GearModelColumns.h": {"WearNumberColumns": "DT_GearWear"},
    "GrowRoomColumns.h": {"RoomNumberColumns": "DT_GrowRoomRules", "ProblemNumberColumns": "DT_GrowProblems",
                          "RemedyNumberColumns": "DT_GrowRemedies"},
}
NUMBER_LIST = re.compile(r"TNumberColumn<\w+>\s+(\w+)\[\]\s*=\s*\{(.*?)\n\s*\};", re.S)
NUMBER_LIMITS = re.compile(r'\{\s*"(\w+)",\s*&\w+::\w+,\s*(-?[\d.]+)f?,\s*(-?[\d.]+)f?\s*\}')

# The C++ types a column of each kind can go into (TABLES in Tools/check-data.py explains the kinds).
FITS = {"int": ("int32", "float"), "num": ("float",), "bool": ("bool",), "enum": ("E", "FName"), "row": ("FName",), "name": ("FName",),
        "event": ("FName",), "asset": ("TSoftObjectPtr<",), "text": ("FText", "FString", "FName"),
        "vector": ("FVector",), "vectors": ("TArray<FVector>",), "color": ("FLinearColor",)}
MEANING = {"int": "a whole number", "num": "a number", "bool": "True or False", "enum": "one of a list of words", "row": "the name of a row",
           "name": "a name", "event": "an event name", "asset": "an asset path", "text": "text",
           "vector": "a direction", "vectors": "a list of directions", "color": "a color"}

sys.path.insert(0, str(Path(__file__).resolve().parent))
SCHEMA = {Path(path).stem: (path, columns) for path, columns in importlib.import_module("check-data").TABLES.items()}

problems = []


def without_comments(code):
    return re.sub(r"//[^\n]*", "", re.sub(r"/\*.*?\*/", "", code, flags=re.S))


def read_code():
    """Every row struct and enum: {name: (file, table, properties)} and {name: (file, words)}."""
    structs, enums = {}, {name: ("Unreal", words) for name, words in UNREAL_ENUMS.items()}
    for path in [*HEADERS, STRUCT_PAGE]:
        text, where = path.read_text(encoding="utf-8"), path.relative_to(ROOT).as_posix()
        for match in ENUM.finditer(text):
            body = re.sub(r"UMETA\(.*?\)", "", without_comments(match["body"]), flags=re.S)
            words = [word.split("=")[0].strip() for word in body.split(",") if word.strip()]
            add(enums, match["name"], where, words)
        for match in STRUCT.finditer(text):
            body = without_comments(match["body"])
            properties = {m["name"]: m for m in PROPERTY.finditer(body)}
            if len(properties) != body.count("UPROPERTY("):
                problems.append(f"{where}, {match['name']}: this check read {len(properties)} of its "
                                f"{body.count('UPROPERTY(')} properties. One is written twice or in a way it doesn't know.")
            table = TABLE_NAME.search(match["comment"] or "")
            add(structs, match["name"], where, table and table.group(1), properties)
    return structs, enums


def add(found, name, where, *rest):
    if name in found:
        problems.append(f"{where}: {name} is already defined in {found[name][0]}. Two types with one name stop the build.")
    found[name] = (where, *rest)


def misfit(kind, holds, limits, enums):
    """Why a column of this kind doesn't fit a property that holds this C++ type, or None."""
    tag = kind[0]
    if tag == "maybe":
        return "can be empty, and Unreal reads an empty cell as text only" if holds not in ("FText", "FString") else None
    if not holds.startswith(FITS[tag]):
        return f"is {MEANING[tag]}, and the property is {'an' if holds[0] in 'Ei' else 'a'} {holds}"
    if tag in ("int", "num"):
        lowest, highest = kind[1:]
        if lowest < limits.get("ClampMin", lowest) or highest > limits.get("ClampMax", highest):
            return f"goes from {lowest} to {highest}, and the property has {' and '.join(f'{name} {limit:g}' for name, limit in limits.items())}"
    if tag == "enum" and holds.startswith("E"):
        unknown = [word for word in kind[1] if word not in enums[holds][1]]
        if unknown:
            return f"can be {', '.join(unknown)}, and {holds} has no such word: it has {', '.join(enums[holds][1])}"
    return None


def check_table(name, struct, schema, enums):
    """Compares one table's columns in TABLES with its struct. Returns how many it compared."""
    where, _, properties = struct
    path, columns = schema
    table = f"Data/{path}"
    for column in columns:
        if column not in properties:
            near = difflib.get_close_matches(column, properties, 1)
            problems.append(f"{table}: the column {column} isn't in {name} ({where})."
                            + (f" Did you mean {near[0]}?" if near else " Add it to the struct."))
    compared = 0
    for prop, match in properties.items():
        holds = match["type"]
        if holds.startswith("E") and holds not in enums:
            problems.append(f"{where}, {name}.{prop}: the enum {holds} isn't defined in the plugin or in Data/row-structs.md.")
            continue
        if not match["start"] and (holds in ("int32", "float", "bool") or holds.startswith("E")):
            problems.append(f"{where}, {name}.{prop}: needs a starting value, such as = 0.")
        if prop not in columns:
            if not any(column.lower() == prop.lower() for column in columns):     # that one is said above
                problems.append(f"{table}: has no column {prop}, which {name} expects ({where}).")
            continue
        compared += 1
        wrong = misfit(columns[prop], holds, {key: float(value) for key, value in CLAMP.findall(match["specifiers"])}, enums)
        if wrong:
            problems.append(f"{table}, column {prop}: in TABLES (Tools/check-data.py) it {wrong}. "
                            f"Make it match {name}.{prop} in {where}.")
    return compared


def model_headers():
    """The plugin's headers with lists of number columns, by file name."""
    return {path.name: path for path in HEADERS if path.name.endswith("Columns.h")}


def check_limits(file, code, lists, schema):
    """Compares the limits in a ...Columns.h file with the ones in TABLES. Returns how many it compared."""
    compared = 0
    for name, body in NUMBER_LIST.findall(code):
        if name not in lists:
            problems.append(f"{file}: {name} isn't in MODELS in Tools/check-structs.py, so nothing compares its limits. Say which table it reads.")
            continue
        path, columns = schema[lists[name]]
        limits = NUMBER_LIMITS.findall(body)
        if len(limits) != body.count("{"):
            problems.append(f"{file}: this check read {len(limits)} of the {body.count('{')} columns in {name}. One is written in a way it doesn't know.")
        for column, lowest, highest in limits:
            compared += 1
            _, low, high = columns.get(column, ("", None, None))
            if (low, high) != (float(lowest), float(highest)):
                problems.append(f"Data/{path}, column {column}: TABLES (Tools/check-data.py) takes a number from {low} to {high}, and {file} "
                                f"takes one from {float(lowest):g} to {float(highest):g}. Make the two the same.")
    return compared


def check_lost_lists(headers, models):
    """A list that MODELS names and the C++ no longer has, so nothing compares its limits any more."""
    for file, lists in models.items():
        found = {name for name, _ in NUMBER_LIST.findall(headers.get(file, ""))}
        for name in lists:
            if name not in found:
                problems.append(f"{file}: {name} isn't there, and MODELS in Tools/check-structs.py says it holds the limits of {lists[name]}. "
                                "If it was moved or renamed, change MODELS.")


def check_guides(by_table, tables):
    """The import tables people follow by hand, and the note for each table that can't be imported yet."""
    readme, week_1, page = (p.read_text(encoding="utf-8") for p in (DATA / "README.md", WEEK_1, STRUCT_PAGE))
    listed = [("Data/README.md", *pair) for pair in re.findall(r"^\| `(DT_\w+)` \| `(\w+)` \|", readme, re.M)]
    listed += [("docs/guides/build-weeks/weeks-01-04.md", Path(file).stem, row_type.replace(" ", ""))
               for file, row_type in re.findall(r"^\s*\| `([\w/]+\.csv)` \| ([\w ]+?) \|", week_1, re.M)]
    # The structs that the page says are in the plugin already, such as `FCaseRulesRow` (DT_CaseRules).
    listed += [("Data/row-structs.md", table, name) for name, table in re.findall(r"`F(\w+)` \((DT_\w+)\)", page)]
    if len(listed) < 20:
        problems.append(f"Only {len(listed)} import table rows were found in the guides, so this check isn't seeing them.")
    for guide, table, row_type in listed:
        right = by_table.get(table)
        if right != f"F{row_type}":
            problems.append(f"{guide}: has {table} as {row_type}, but its struct is "
                            f"{right[1:] if right else 'not written yet'}.")
    for table, path in tables.items():
        if table.startswith("DT_") and table not in by_table:
            notes = path.parent / "README.md"
            if table not in page and not (notes.exists() and table in notes.read_text(encoding="utf-8")):
                problems.append(f"{path.relative_to(ROOT).as_posix()}: no row struct reads this table. "
                                "Write one, or say in Data/row-structs.md that it's not needed yet.")


def main():
    argparse.ArgumentParser(description="Check that every data table fits its C++ row struct.").parse_args()
    structs, enums = read_code()
    tables = {path.stem: path for path in sorted(DATA.rglob("*.csv"))}
    if len(structs) < 10:
        problems.append(f"Only {len(structs)} row structs were found, so this check isn't seeing the C++ files.")
    by_table, compared = {}, 0
    for name, struct in structs.items():
        where, table, _ = struct
        if not table:
            problems.append(f"{where}, {name}: its comment should name its table, such as \"One row of DT_Customers\".")
        elif table not in SCHEMA:
            problems.append(f"{where}, {name}: reads {table}, which is not in TABLES in Tools/check-data.py.")
        elif table in by_table:
            problems.append(f"{where}, {name}: {by_table[table]} already reads {table}.")
        else:
            by_table[table] = name
            compared += check_table(name, struct, SCHEMA[table], enums)
    check_guides(by_table, tables)
    headers = {name: path.read_text(encoding="utf-8") for name, path in model_headers().items()}
    limits = sum(check_limits(name, code, MODELS.get(name, {}), SCHEMA) for name, code in headers.items())
    check_lost_lists(headers, MODELS)
    if limits < 100:
        problems.append(f"Only {limits} limits were found in the plugin's ...Columns.h files, so this check isn't seeing them.")

    if problems:
        for line in problems:
            print(f"  ✗ {line}")
        print(f"\nFound {len(problems)} place(s) where a data table and its C++ row struct don't fit.")
        return 1
    print(f"  ✓ Row structs: {len(by_table)} tables and their {compared:,} columns fit the C++ that reads them, limits included. "
          f"{len(tables) - len(by_table)} tables have no row struct yet.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
