#!/usr/bin/env python3
"""Checks that no part of the simulation is forgotten by the save.

Everything the simulation remembers is in structs, in the plugin's headers. Each struct has to be on one of the two
lists in Plugins/FeloniousSim/Tests/SaveCoverageLists.h: saved, with every value it holds, or not saved, with the reason
that loses nothing. This reads the headers and fails when:
  - a struct is on neither list, so nobody has thought about whether it should be saved;
  - a list names a struct that is gone, or names it twice;
  - a saved struct's values aren't listed as the header declares them;
  - a kind of section has no version check, or no row in the table in Plugins/FeloniousSim/Saving.md.

The other half is a test (Tests/SaveCoverageTests.cpp): it changes every listed value and checks that it comes back from
the save. Together they mean a new system can't be built and its saving left for later without anyone noticing.

Usage: python3 Tools/check-saves.py

Tools/check-repo.sh runs it, so GitHub does on every push. Its tests are in Tools/tests/. Headers that need Unreal are
left out: what those hold is in the plain structs. Only the Python standard library is used.
"""

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
PLUGIN = "Plugins/FeloniousSim"
HEADERS = f"{PLUGIN}/Source/FeloniousSim/Public"
LISTS = f"{PLUGIN}/Tests/SaveCoverageLists.h"
SECTION_NUMBERS = f"{HEADERS}/Saving/SaveSections.h"
SECTION_CODE = f"{PLUGIN}/Source/FeloniousSim/Private/Saving/SaveSections.cpp"
SECTION_TABLE = f"{PLUGIN}/Saving.md"

NEEDS_UNREAL = re.compile(r'#include\s+"(CoreMinimal\.h|[\w/]*\.generated\.h|Engine/|Components/|Subsystems/)')
COMMENT_OR_TEXT = re.compile(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"', re.S)
OPENING = re.compile(r"\b(?P<kind>namespace|struct)\s+(?P<name>\w+(?:::\w+)*)\s*(?:final\s*)?(?::(?!:)[^{};]*)?$")
SAVED = re.compile(r"^SAVE_FIELDS\(\s*([\w:]+)\s*,([^)]*)\)", re.M)
NOT_SAVED = re.compile(r"^NOT_SAVED\(\s*([\w:]+)\s*,", re.M)
SECTION = re.compile(r"\bconstexpr\s+std::uint16_t\s+(\w+)\s*=\s*(\d+)\s*;")


def without_comments(code):
    """The code with comments and quoted text taken out, so a brace or a semicolon in them can't confuse anything."""
    return COMMENT_OR_TEXT.sub(lambda match: '""' if match[0][0] == '"' else " ", code)


def names_in(declaration):
    """The names a line such as `float Added[EventCount] = {}, Total` declares. Nothing for a function or a type."""
    declaration = declaration.strip()
    if not declaration or re.match(r"(using|static|friend|template|struct|enum|class|union|typedef|static_assert)\b", declaration):
        return []
    if re.search(r"\boperator\b", declaration):  # a comparison, whose own = isn't a value's
        return []
    parts, depth = [""], 0
    for letter in declaration:
        depth += (letter in "<([{") - (letter in ">)]}")
        if letter == "," and depth == 0:
            parts.append("")
        else:
            parts[-1] += letter
    names = []
    for part in parts:
        part = part.partition("=")[0].partition("{")[0]
        if "(" in part:
            return []
        name = re.search(r"(\w+)\s*(?:\[[^\]]*\]\s*)*$", part)
        if name:
            names.append(name[1])
    return names


def structs_in(code):
    """Every struct in a header, in full, with the values it holds in order: {"GearSim::FGear": ["Condition", ...]}."""
    code = without_comments(code)
    found = {}
    stack = []  # what each open brace belongs to: a name for a namespace or a struct, None for anything else
    statement = ""
    held = []  # the statement each open brace interrupted
    for letter in code:
        if letter == "{":
            opening = None if re.search(r"\btemplate\s*<[^;{}]*$", statement) else OPENING.search(statement)
            stack.append((opening["kind"], opening["name"]) if opening else None)
            held.append(statement)
            if opening and opening["kind"] == "struct" and None not in stack:  # one inside a class is that class's own business
                found["::".join(entry[1] for entry in stack if entry)] = []
            statement = ""
        elif letter == "}":
            if not stack:
                break  # not C++ this can read
            closed = stack.pop()
            before = held.pop()
            if closed:
                statement = "struct" if closed[0] == "struct" else ""
            elif "(" in before.partition("=")[0] or re.search(r"\boperator\b", before):
                statement = ""  # the end of a function
            else:
                statement = before + "{}"
        elif letter == ";":
            if stack and stack[-1] and stack[-1][0] == "struct" and None not in stack:
                found["::".join(entry[1] for entry in stack)] += names_in(statement)
            statement = ""
        else:
            statement += letter
    return found


def structs_of_the_simulation():
    """Every struct in the plugin's plain C++ headers: {"GearSim::FGear": ("Gear/GearModel.h", ["Condition", ...])}."""
    found = {}
    for path in sorted((ROOT / HEADERS).rglob("*.h")):
        code = path.read_text(encoding="utf-8")
        if not NEEDS_UNREAL.search(code):
            for name, values in structs_in(code).items():
                found[name] = (path.relative_to(ROOT / HEADERS).as_posix(), values)
    return found


def problems_with_the_lists(structs, lists):
    problems = []
    saved = [(name, [value.strip() for value in values.split(",")]) for name, values in SAVED.findall(lists)]
    listed = [name for name, _ in saved] + NOT_SAVED.findall(lists)
    for name, (header, _) in structs.items():
        if name not in listed:
            problems.append(f"{name} in {header} is on neither list in {LISTS}. If it remembers something the player would "
                            "miss after closing the game, save it and add SAVE_FIELDS with its values. If not, add "
                            "NOT_SAVED with the reason.")
    for name in sorted(set(listed)):
        if name not in structs:
            problems.append(f"{LISTS} names {name}, and no header has a struct with that name. Take the line out.")
        elif listed.count(name) > 1:
            problems.append(f"{LISTS} has {name} more than once. It is either saved or not.")
    for name, values in saved:
        if name in structs and values != structs[name][1]:
            problems.append(f"{LISTS} lists {name}'s values as {', '.join(values)}, but {structs[name][0]} declares "
                            f"{', '.join(structs[name][1])}. They have to be the same, in the same order.")
    return problems


def problems_with_the_sections(numbers, code, table):
    problems = []
    inside = re.search(r"\bnamespace\s+Section\s*\{([^}]*)\}", without_comments(numbers))
    sections = {name: int(number) for name, number in SECTION.findall(inside[1])} if inside else {}
    if not sections:
        problems.append(f"No section numbers were found in {SECTION_NUMBERS}.")
    rows = {int(number) for number in re.findall(r"^\|[^|]+\|\s*(\d+)\b", table, re.M)}
    for name, number in sections.items():
        if not re.search(rf"\bcase\s+Section::{name}\s*:", code):
            problems.append(f"Section {number} ({name}) isn't in CurrentVersionOf in {SECTION_CODE}, so a save from a newer "
                            "game wouldn't be refused. Add a case for it.")
        if number not in rows:
            problems.append(f"Section {number} ({name}) has no row in the table in {SECTION_TABLE}. Add one, so nobody takes "
                            "the number for something else.")
        same = [other for other in sections if sections[other] == number]
        if len(same) > 1 and name == same[0]:
            problems.append(f"{' and '.join(same)} both have section number {number} in {SECTION_NUMBERS}. Each needs its own.")
    return problems


def main():
    read = lambda path: (ROOT / path).read_text(encoding="utf-8")
    structs = structs_of_the_simulation()
    problems = problems_with_the_lists(structs, read(LISTS))
    problems += problems_with_the_sections(read(SECTION_NUMBERS), read(SECTION_CODE), read(SECTION_TABLE))
    if problems:
        print("The save could forget something:")
        for problem in problems:
            print(f"  ✗ {problem}")
        return 1
    print(f"The save: {len(structs)} structs in the simulation, each one saved or with a reason not to be.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
