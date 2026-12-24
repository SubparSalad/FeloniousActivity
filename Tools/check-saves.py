#!/usr/bin/env python3
"""Checks that no part of the simulation is forgotten by the save.

Everything the simulation remembers is in structs, in the plugin's headers. Each struct has to be on one of the two
lists in Plugins/FeloniousSim/Tests/SaveCoverageLists.h (or in a save system's own file in Tests/SaveSystems/): saved,
with every value it holds, or not saved, with the reason that loses nothing. This reads the code and fails when:
  - a struct or class is on neither list, so nobody has thought about whether it should be saved;
  - a list names one that is gone, or names it twice;
  - a struct's values aren't listed as the header declares them. That goes for one that isn't saved too, unless it comes
    from the tables or belongs to the save code: a value added to something that used to be handed over and forgotten
    may be the first thing it remembers;
  - something could be remembered outside a struct: in a static or global value, a template, or a plain list with a name
    of its own;
  - a part in Unreal (a component) holds a value that is neither saved nor has a reason not to be;
  - a kind of section has no version check, or no row in the table in Plugins/FeloniousSim/Saving.md;
  - a value number is used twice in one object: two named numbers in one list of them (a namespace such as PlantField, or
    an enum such as EExtra) are the same, or one function writes a number twice into the same object;
  - a kind of section (the browser game's too) is new and the save plan didn't hand its number out: see the table under
    "Section kinds" in docs/proposals/save-plan.md;
  - a kind of section is in no old save kept for the tests, so nothing checks that a newer game still opens it.

The other half is a test (Tests/SaveCoverageTests.cpp): it changes every listed value and checks that it comes back from
the save. Together they mean a new system can't be built and its saving left for later without anyone noticing.

What this can't see: anything kept in a Blueprint, and whether a component really calls the save. Two writes of one
number are missed when only one of them follows an `if` without braces or is inside a `switch`, when the number is worked
out while the game runs or sits inside a cast, or when the two are in different functions. A name that stands for
different numbers in two lists is left alone. A kind written with braces (`Away{68}`) hides itself and the kinds after it. An old save holding a kind doesn't show that it
holds every value of that kind.

Usage: python3 Tools/check-saves.py

Tools/check-repo.sh runs it, so GitHub does on every push. Its tests are in Tools/tests/. Only the Python standard
library is used.
"""

import argparse
import base64
import re
import sys
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
PLUGIN = "Plugins/FeloniousSim"
CODE = f"{PLUGIN}/Source/FeloniousSim"
HEADERS = f"{CODE}/Public"
LISTS = f"{PLUGIN}/Tests/SaveCoverageLists.h"
SYSTEMS = f"{PLUGIN}/Tests/SaveSystems"  # a save system with a file of its own lists its structs in it
SECTION_NUMBERS = f"{HEADERS}/Saving/SaveSections.h"
SECTION_CODE = f"{PLUGIN}/Source/FeloniousSim/Private/Saving/SaveSections.cpp"
SECTION_TABLE = f"{PLUGIN}/Saving.md"
SAVING_CODE = f"{CODE}/Private/Saving"
BROWSER_CODE = "Tools/prototype/core"  # the browser game, which adds kinds of section of its own
SAVE_PLAN = "docs/proposals/save-plan.md"
FIXTURES = f"{PLUGIN}/Tests/Fixtures"  # old saves the plugin's tests open
OLD_SAVES = "Tools/prototype/build/old-saves"  # old saves the browser game's tests open

# The kinds of section in the code when the save plan took over handing numbers out. Don't add to this list: a new kind
# takes a number from the plan's table.
KINDS_BEFORE_THE_PLAN = {1, 2, 3, 4, 10, 11, 12, *range(20, 27), *range(30, 36), 40, 50, *range(60, 68), 70, 60000, 60001}

NEEDS_UNREAL = re.compile(r'#include\s+"(CoreMinimal\.h|[\w/]*\.generated\.h|Engine/|Components/|Subsystems/)')
COMMENT_OR_TEXT = re.compile(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])\'', re.S)
CHOICE = re.compile(r"^[ \t]*#[ \t]*if(?:(?!^[ \t]*#[ \t]*if)[\s\S])*?^[ \t]*#[ \t]*endif\b[^\n]*", re.M)  # an #if to its #endif, with none inside
OTHER_HALF = re.compile(r"^[ \t]*#[ \t]*el(?:se|if)[^\n]*", re.M)
MACRO_LINE = re.compile(r"^[ \t]*[A-Z][A-Z0-9_]*[ \t]*\([^\n;{}]*\)[ \t]*$", re.M)  # such as DECLARE_LOG(Sales), alone on its line
PREPROCESSOR = re.compile(r"^[ \t]*#(?:[^\n]*\\\n)*[^\n]*", re.M)
TYPE = re.compile(r"\b(?P<kind>struct|class|union|enum)\b(?:\s+(?:class|struct)\b)?\s*(?P<name>\w+(?:::\w+)*)?\s*(?:final\s*)?(?::(?!:)[^=()]*)?$")
NAMESPACE = re.compile(r"\bnamespace\b\s*(?P<name>\w+(?:::\w+)*)?\s*$")
NO_VALUE = re.compile(r"(using|friend|template|typedef|static_assert|return|namespace|goto|break|continue|delete|throw)\b")
PLAIN_LIST = re.compile(r"^using\s+(\w+)\s*=\s*std::(?:vector|map|set|multimap|multiset|unordered_\w+|array|deque|list|optional|pair|tuple|variant|string)\b(.*)$", re.S)
NAMES = r"((?:\s*,\s*\w+)*)\s*\)"
REASON = r'(\w+|"[^"\n]*")'
SAVED = re.compile(r"^SAVE_FIELDS\(\s*([\w:]+)" + NAMES, re.M)
NOT_SAVED = re.compile(r"^NOT_SAVED\(\s*([\w:]+)\s*,\s*" + REASON + NAMES, re.M)
NOT_SAVED_OTHER = re.compile(r"^NOT_SAVED_OTHER\(\s*([\w:]+)\s*,", re.M)
UNREAL_SAVES = re.compile(r"^UNREAL_SAVES\(\s*(\w+)" + NAMES, re.M)
UNREAL_FORGETS = re.compile(r"^UNREAL_FORGETS\(\s*(\w+)\s*,\s*" + REASON + NAMES, re.M)
MAY_GROW = {"FromTables", "SaveParts"}  # reasons that hold whatever values such a struct gets
SECTION = re.compile(r"\bconstexpr\s+std::uint16_t\s+(\w+)\s*=\s*(\d+)\s*;")


def without_comments(code):
    """The code with comments and quoted text taken out, so a brace or a semicolon in them can't confuse anything."""
    return COMMENT_OR_TEXT.sub(lambda match: '""' if match[0][0] == '"' else "0" if match[0][0] == "'" else " ", code)


def without_calls(code, name, keep=lambda inside: ""):
    """The code without every `name(...)`, whatever is in its brackets. keep(inside) says what to leave in its place."""
    out, at = "", 0
    for match in re.finditer(rf"\b(?:{name})\s*\(", code):
        if match.start() < at:
            continue
        end, depth = match.end(), 1
        while end < len(code) and depth:
            depth += (code[end] == "(") - (code[end] == ")")
            end += 1
        out += code[at:match.start()] + keep(code[match.end():end - 1])
        at = end
    return out + code[at:]


def one_half(match):
    """An #if ... #else ... #endif as plain code: both halves, or only the first if a brace opens in one and closes after."""
    halves = OTHER_HALF.split(match[0])
    halves = [PREPROCESSOR.sub("", half) for half in halves]
    return "\n".join(halves if all(half.count("{") == half.count("}") for half in halves) else halves[:1])


def plain(code):
    """The code with everything taken out that says nothing about what is remembered."""
    code, left = without_comments(code), 1
    while left:
        code, left = CHOICE.subn(one_half, code)
    code = PREPROCESSOR.sub("", code)
    code = re.sub(r"\[\[[^\]]*\]\]", " ", without_calls(code, "alignas"))
    code = without_calls(code, "decltype", lambda inside: "auto")
    code = without_calls(code, "UPROPERTY", lambda inside: "SETTING " if re.search(r"\bEdit\w+|\bBlueprintAssignable\b", inside) else "")
    code = without_calls(code, "GENERATED_\\w*BODY|UFUNCTION|UCLASS|USTRUCT|UENUM")
    code = MACRO_LINE.sub("", code)
    return re.sub(r"\b[A-Z][A-Z0-9_]*_API\b", " ", code)


def without_brackets(text, opens, closes):
    """The text without what is in one kind of bracket, such as `std::map<int, float> A` without `<int, float>`."""
    out, depth = "", 0
    for at, letter in enumerate(text):
        if letter == opens and (depth or opens != "<" or re.search(r"\w\s*$", text[:at])):
            depth += 1
        elif letter == closes and depth:
            depth -= 1
        elif not depth:
            out += letter
    return out if depth == 0 else text


def is_function(text):
    """True for a function, a macro or a test such as if (...): anything with round brackets before its =, if it has one."""
    text = re.sub(r"\boperator\s*(?:\(\s*\)|[^\s\w(]+)", "operator", text)
    text = without_brackets(without_brackets(text, "<", ">"), "[", "]")
    return "(" in text.partition("=")[0] and not re.search(r"\(\s*[*&]\s*\w+\s*\)\s*\(", text)


class Statement:
    """One statement: its text, with {} for each block in it, and what was in each block, with the text before it."""

    def __init__(self):
        self.text = ""
        self.blocks = []


def statements(code):
    """The statements of a piece of code that has been through plain()."""
    found, stack = [], []
    into, now = found, Statement()
    round_brackets = 0
    at = 0
    while at < len(code):
        letter = code[at]
        at += 1
        round_brackets = max(0, round_brackets + (letter == "(") - (letter == ")"))
        if round_brackets and letter in "{};":
            continue  # a value handed to a function, or for (;;)
        if letter == "{":
            inside = []
            now.blocks.append((now.text, inside))
            stack.append((into, now))
            into, now = inside, Statement()
        elif letter == "}":
            if not stack:
                break  # not C++ this can read
            if now.text.strip() or now.blocks:
                into.append(now)
            into, now = stack.pop()
            before = now.text.strip()
            now.text += "{}"
            following = code[at:].lstrip()[:1]
            ends = NAMESPACE.search(before) or before in ("", "else", "do", "try") or before.endswith(":") or before.startswith("extern")
            if ends or (is_function(before) and not TYPE.search(before) and following not in (",", "{", ";")):
                into.append(now)
                now = Statement()
        elif letter == ";":
            if now.text.strip() or now.blocks:
                into.append(now)
            now = Statement()
        else:
            now.text += letter
    return found


def names_in(declaration):
    """The names a line such as `float Added[EventCount] = {}, Total` declares. Nothing for a function or a type."""
    declaration = re.sub(r"^\s*(?:(?:public|private|protected)\s*:\s*)+", "", declaration).strip()
    if not declaration or NO_VALUE.match(declaration) or re.search(r"\boperator\b", declaration):
        return []
    if re.fullmatch(r"(struct|class|union|enum(\s+class)?)\s+\w+(\s*:\s*[\w:]+)?", declaration):  # only announced here
        return []
    pointer = re.search(r"\(\s*[*&]\s*(\w+)\s*\)\s*\(", declaration.partition("=")[0])
    if pointer:
        return [pointer[1]]
    if is_function(declaration):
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
        part = without_brackets(part.partition("=")[0].partition("{")[0], "[", "]")
        name = re.search(r"(\w+)\s*(?::\s*\w+\s*)?$", part)
        if name and (part is not parts[0] or re.search(r"[\w>*&]\s*[\s>*&]\w+\s*(?::\s*\w+\s*)?$", part) or names):
            names.append(name[1])
    return names


def type_in(statement):
    """The struct, class, union or enum a statement describes: (kind, name, its statements, the text after it), or None."""
    if len(statement.blocks) == 0:
        return None
    before, inside = statement.blocks[0]
    opening = TYPE.search(before)
    if not opening or is_function(before[:opening.start()]):
        return None
    return opening["kind"], opening["name"], inside, statement.text[len(before) + 2:]


def values_of(inside):
    """The names of the values a struct holds, in order, from the statements between its braces."""
    values = []
    for statement in inside:
        described = type_in(statement)
        if described:
            kind, name, deeper, after = described
            if after.strip():
                values += names_in("auto " + after)
            elif kind in ("struct", "union") and not name:
                values += values_of(deeper)  # its values belong to the one around it
        elif not re.search(r"\b(static|SETTING)\b", statement.text):
            values += names_in(statement.text)
    return values


def walk(code):
    """Every statement outside functions, with the names of the namespaces and structs around it and whether one of those
    is a class: (statement, "BrickSim::Deep", False)."""
    def each(inside, around, in_class):
        for statement in inside:
            yield statement, around, in_class
            if not statement.blocks:
                continue
            before, deeper = statement.blocks[0]
            space = NAMESPACE.search(before)
            described = type_in(statement)
            name = space["name"] if space else described[1] if described and described[0] != "enum" else None
            if space or before.strip().startswith("extern") or name:
                template = bool(re.search(r"\btemplate\b", before))
                yield from each(deeper, "::".join(filter(None, (around, name))), in_class or template or bool(described and described[0] == "class"))
    yield from each(statements(plain(code)), "", False)


def structs_in(code):
    """Every struct and class in a header, in full, with the values it holds in order: {"GearSim::FGear": ["Condition", ...]}.
    What a class or a template has inside is its own business."""
    found = {}
    for statement, around, in_class in walk(code):
        described = type_in(statement)
        if not described or in_class or described[0] == "enum" or re.search(r"\btemplate\b", statement.blocks[0][0]):
            continue
        kind, name, inside, after = described
        if not name and re.match(r"\s*typedef\b", statement.text):
            name = after.strip()
        if name:
            found["::".join(filter(None, (around, name)))] = values_of(inside)
    return found


def templates_in(code):
    return ["::".join(filter(None, (around, type_in(statement)[1]))) for statement, around, in_class in walk(code)
            if not in_class and type_in(statement) and re.search(r"\btemplate\b", statement.blocks[0][0])
            and values_of(type_in(statement)[2])]


def plain_lists_in(code, structs):
    """Names given to a list of plain numbers or text, which could hold a system's memory without any struct."""
    known = {name.rpartition("::")[2] for name in structs}
    found = []
    for statement, _, in_class in walk(code):
        match = PLAIN_LIST.match(statement.text.strip())
        if match and not in_class and not known & set(re.findall(r"\w+", match[2])):
            found.append(match[1])
    return found


def loose_values_in(code):
    """Values that belong to no struct and outlive the function they are in: static ones and global ones."""
    found = []

    def look(inside, outside_everything):
        for statement in inside:
            text = re.sub(r"^\s*(?:(?:public|private|protected)\s*:\s*)+", "", statement.text).strip()
            before = statement.blocks[0][0] if statement.blocks else ""
            space = bool(statement.blocks) and bool(NAMESPACE.search(before) or re.match(r'extern\s*""\s*$', before.strip()))
            described = type_in(statement)
            if not space and not re.search(r"\bconst(expr|init)?\b", text):
                stays = re.match(r"(?:inline\s+)?(?:static|thread_local)\b", text)
                if described:
                    if described[3].strip() and (outside_everything or stays) and not text.startswith("typedef"):
                        found.extend(names_in("auto " + described[3]))
                elif outside_everything or stays:
                    found.extend(names_in(text))
            for _, deeper in statement.blocks:
                look(deeper, outside_everything and space)
    look(statements(plain(code)), True)
    return found


def unreal_classes_in(code):
    """What each class in a header for Unreal holds, without the settings made in the editor."""
    return {described[1]: values_of(described[2]) for statement, _, in_class in walk(code)
            for described in [type_in(statement)] if described and described[0] == "class" and not in_class}


def the_code():
    """Every source file of the plugin: (its path inside Source/FeloniousSim, its text)."""
    for path in sorted((ROOT / CODE).rglob("*")):
        if path.suffix in (".h", ".cpp"):
            yield path.relative_to(ROOT / CODE).as_posix(), path.read_text(encoding="utf-8")


def structs_of_the_simulation(files):
    """Every struct in the plugin's plain C++ headers: {"GearSim::FGear": ("Gear/GearModel.h", ["Condition", ...])}."""
    found = {}
    for path, code in files:
        if path.startswith("Public/") and not NEEDS_UNREAL.search(code):
            for name, values in structs_in(code).items():
                found[name] = (path.removeprefix("Public/"), values)
    return found


def names(text):
    return re.findall(r"\w+", text)


def the_lists():
    """The text of SaveCoverageLists.h and of every save system's own file."""
    paths = [ROOT / LISTS, *sorted((ROOT / SYSTEMS).glob("*.h"))]
    return "\n".join(path.read_text(encoding="utf-8") for path in paths)


def problems_with_the_lists(structs, lists):
    problems = []
    saved = [(name, names(values)) for name, values in SAVED.findall(lists)]
    not_saved = [(name, reason, names(values)) for name, reason, values in NOT_SAVED.findall(lists)]
    listed = [name for name, _ in saved] + [name for name, _, _ in not_saved]
    for name, (header, _) in structs.items():
        if name not in listed:
            problems.append(f"{name} in {header} is on neither list in {LISTS}. If it remembers something the player would "
                            "miss after closing the game, save it and add SAVE_FIELDS with its values. If not, add "
                            "NOT_SAVED with the reason. A new system lists its structs in its own file in Tests/SaveSystems/.")
    for name in sorted(set(listed)):
        if name not in structs:
            problems.append(f"{LISTS} names {name}, and no header has a struct with that name. Take the line out.")
        elif listed.count(name) > 1:
            problems.append(f"{LISTS} has {name} more than once. It is either saved or not.")
    for name, reason, values in not_saved:
        if name in structs and reason not in MAY_GROW and not values and structs[name][1]:
            problems.append(f"{LISTS} doesn't name the values of {name}, which isn't saved. Put them after the reason, so a new "
                            f"one gets looked at: {', '.join(structs[name][1])}.")
    for name, values in saved + [(name, values) for name, _, values in not_saved if values]:
        if name in structs and values != structs[name][1]:
            problems.append(f"{LISTS} lists {name}'s values as {', '.join(values)}, but {structs[name][0]} declares "
                            f"{', '.join(structs[name][1])}. They have to be the same, in the same order. If one is new, "
                            "think first: does it remember something?")
    return problems


def problems_outside_structs(files, structs, lists):
    problems = []
    allowed = set(NOT_SAVED_OTHER.findall(lists))
    seen = set()
    for path, code in files:
        found = []
        if path.startswith("Public/") and not NEEDS_UNREAL.search(code):
            found += [(name, "is a template, which can't be on the lists") for name in templates_in(code)]
            found += [(name, "is a plain list with a name of its own, which isn't a struct") for name in plain_lists_in(code, structs)]
        found += [(name, "is a static or global value, which no save can hold") for name in loose_values_in(code)]
        for name, what in found:
            seen.add(name)
            if name not in allowed:
                problems.append(f"{name} in {path} {what}. If it remembers something, keep that in a struct instead. If not, add "
                                f"NOT_SAVED_OTHER({name}, \"the reason\") to {LISTS}.")
    return problems + [f"{LISTS} names {name} with NOT_SAVED_OTHER, and it is gone. Take the line out." for name in sorted(allowed - seen)]


def problems_with_unreal(classes, lists):
    problems = []
    listed = {}
    for name, values in UNREAL_SAVES.findall(lists) + [(name, values) for name, _, values in UNREAL_FORGETS.findall(lists)]:
        listed.setdefault(name, []).extend(names(values))
    for name, values in classes.items():
        for value in values:
            if value not in listed.get(name, []):
                problems.append(f"{name} holds {value}, and {LISTS} doesn't say whether it is saved. Add it to UNREAL_SAVES if the "
                                "component puts it in the save, or to UNREAL_FORGETS with the reason that loses nothing.")
    for name, values in listed.items():
        if name not in classes:
            problems.append(f"{LISTS} names {name}, and no header for Unreal has a class with that name. Take the line out.")
            continue
        for value in dict.fromkeys(values):
            if value not in classes[name]:
                problems.append(f"{LISTS} names {name}'s {value}, and it holds no such value. Take it out.")
            elif values.count(value) > 1:
                problems.append(f"{LISTS} names {name}'s {value} more than once. It is either saved or not.")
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


# ---- A value number used twice ----

CALL = re.compile(r"\b(\w+)\s*(?:\.|->)\s*(\w+)\s*\(\s*((?:\w+::)*\w+)\s*,")  # Fields.Bool(10, ...
HELPER_CALL = re.compile(r"(?<![.>\w])(Write\w*)\s*\(\s*(\w+)\s*,\s*((?:\w+::)*\w+)\s*,")  # WriteStats(Out, RunStat, ...
NUMBER_LIST = re.compile(r"\bnamespace\s+(\w*Fields?)\s*$")
NUMBER_ENUM = re.compile(r"\benum\b(?:\s+class\b)?\s*(\w*)\s*:\s*(?:std::)?uint16_t\s*$")
LAMBDA = re.compile(r"\[[^\[\]]*\]\s*(?:\((?:[^()]|\([^()]*\))*\))?\s*(?:mutable\s*)?(?:->[^{}]*)?$")
FUNCTION = re.compile(r"(\w+)\s*\((?:[^()]|\((?:[^()]|\([^()]*\))*\))*\)\s*(?:(?:const|noexcept|override|final)\s*)*$")
NOT_A_VALUE = {"Must", "Has", "Check"}  # these name a number another line writes


class Block:
    """What is between one { and its }: where it is, the text before it, and what kind of thing it is."""

    def __init__(self, header, start, parent):
        self.header, self.start, self.end, self.parent = header.strip(), start, start, parent
        self.children, self.name, self.chain = [], "", None
        self.kind = "same"  # part of the function around it
        if parent is None:
            self.kind = "function"
            return
        control = re.match(r"(else\s+if|else|if|for|while|switch|do|case|default)\b", self.header)
        if control:
            if control[1] == "switch":
                self.kind = "switch"
            before = parent.children[-1] if parent.children else None
            if control[1].startswith("else") and before and before.chain:
                self.chain = (before.chain[0], before.chain[1] + 1)  # another branch of the same if
            elif control[1] == "if":
                self.chain = (start, 0)
        elif LAMBDA.search(self.header):
            self.kind = "function"
            self.name = parent.name
        elif FUNCTION.search(self.header):
            self.kind = "function"
            self.name = FUNCTION.search(self.header)[1]
        else:
            self.name = parent.name


def readable(code):
    """The code without comments and text, keeping only the first half of each #if, so no line is counted twice."""
    code, left = without_comments(code), 1
    while left:
        code, left = CHOICE.subn(lambda match: PREPROCESSOR.sub("", OTHER_HALF.split(match[0])[0]), code)
    return PREPROCESSOR.sub("", code)


def blocks_in(code):
    """Every block of the code, the whole file first."""
    top = Block("", 0, None)
    top.end = len(code)
    found, inside, starts, brackets = [top], top, [0], [0]
    for at, letter in enumerate(code):
        if letter == "(":
            brackets[-1] += 1
        elif letter == ")":
            brackets[-1] -= 1
        elif letter == "{":
            block = Block(code[starts[-1]:at], at + 1, inside)
            inside.children.append(block)
            found.append(block)
            inside = block
            starts.append(at + 1)
            brackets.append(0)
        elif letter == "}" and inside.parent:
            inside.end = at
            inside = inside.parent
            starts.pop()
            brackets.pop()
            if brackets[-1] <= 0:
                starts[-1] = at + 1
        elif letter == ";" and brackets[-1] <= 0:
            starts[-1] = at + 1
    return found


def numbers_listed(code, blocks):
    """Every list of named numbers in a file: {"PlantField": [("Strain", 1), ("Pot", 2)]}."""
    lists = {}
    for block in blocks:
        space, enum = NUMBER_LIST.search(block.header), NUMBER_ENUM.search(block.header)
        inside = code[block.start:block.end]
        if space:
            pairs = re.findall(r"\bconstexpr\s+(?:std::)?uint16_t\s+(\w+)\s*=\s*(\d+)\s*;", inside)
            lists.setdefault(space[1], []).extend((name, int(number)) for name, number in pairs)
        elif enum:
            number = -1
            for part in inside.split(","):
                name, _, value = (piece.strip() for piece in part.partition("="))
                if not name:
                    continue
                if value and not value.isdigit():
                    number = None  # worked out from another line, such as Last = Card
                    continue
                if value or number is not None:
                    number = int(value) if value else number + 1
                    lists.setdefault(enum[1] or "an enum", []).append((name, number))
    return lists


def block_at(blocks, position):
    """The smallest block that a place in the file is in."""
    return max((block for block in blocks if block.start <= position <= block.end), key=lambda block: block.start)


def path_up(block, top):
    """A block and the ones around it, up to and including `top`."""
    while block is not top:
        yield block
        block = block.parent
    yield top


def written_twice(code, blocks, numbers):
    """(function, object, number, first call, second call) for each number one function writes twice into one object.
    numbers: {"Seed": 1} for the names that mean one number."""
    calls = [(match.start(), match[1], match[2], match[3]) for match in CALL.finditer(code)
             if (match[2].startswith("Write") or match[1] in ("Fields", "Inner")) and match[2] not in NOT_A_VALUE]
    calls += [(match.start(), match[2], match[1], match[3]) for match in HELPER_CALL.finditer(code)]
    declared = {}
    for match in re.finditer(r"\b(?:FFieldWriter|auto)\s+(\w+)\s*[;={(]", code):
        declared.setdefault(match[1], set()).add(block_at(blocks, match.start()))
    seen, found = {}, []
    for position, receiver, method, argument in sorted(calls):
        name = argument.rpartition("::")[2]
        number = int(argument) if argument.isdigit() else numbers.get(name)
        if number is None:
            continue
        # A call after `if (x)` or `else` without braces may not happen, so it can't be compared.
        if code[max(code.rfind(mark, 0, position) for mark in ";{}") + 1:position].strip():
            continue
        inside = block_at(blocks, position)
        home = inside
        while home.kind != "function" and home not in declared.get(receiver, ()):
            home = home.parent
        around = list(path_up(inside, home))
        if any(block.kind == "switch" for block in around):
            continue
        branches = dict(block.chain for block in around if block.chain)
        earlier = seen.setdefault((home, receiver, number), [])
        for other_method, other_around, other_branches in earlier:
            if any(other_branches.get(chain, branch) != branch for chain, branch in branches.items()):
                continue  # one is in the `if` and one in the `else`
            if any(block not in around and block is not home and
                   re.search(r"\b(return\b[^;{}]*|break|continue)\s*;\s*$", code[block.start:block.end]) for block in other_around):
                continue  # the first one leaves before the second is reached
            found.append((home.name or inside.name or "a function", receiver, number, other_method, method))
            break
        earlier.append((method, around, branches))
    return found


def problems_with_value_numbers(root):
    paths = [path for folder in (SAVING_CODE, BROWSER_CODE) for path in sorted((root / folder).glob("*"))
             if path.suffix in (".h", ".cpp")]
    read = [(path.relative_to(root).as_posix(), readable(path.read_text(encoding="utf-8"))) for path in paths]
    read = [(path, code, blocks_in(code)) for path, code in read]
    listed = [(path, numbers_listed(code, blocks)) for path, code, blocks in read]
    meanings = {}
    for _, lists in listed:
        for pairs in lists.values():
            for name, number in pairs:
                meanings.setdefault(name, set()).add(number)
    numbers = {name: min(found) for name, found in meanings.items() if len(found) == 1}
    take = f'Give the new one a number from "Value numbers" in {SAVE_PLAN}.'
    problems = []
    for path, lists in listed:
        for block, pairs in lists.items():
            first = {}
            for name, number in pairs:
                if number in first:
                    problems.append(f"{path}: {block} gives {first[number]} and {name} the same number, {number}. Value numbers "
                                    f"are written into saves, so each value needs its own. {take}")
                first.setdefault(number, name)
    for path, code, blocks in read:
        for function, receiver, number, one, other in written_twice(code, blocks, numbers):
            problems.append(f"{path}: {function} writes value number {number} twice into {receiver} ({one}, then {other}), so "
                            f"only one of the two can be read back. {take}")
    return problems


# ---- A kind of section the save plan didn't hand out ----

def kinds_in_use(root):
    """Every kind of section in the code: (the plugin's {number: name}, the browser game's own {number: name})."""
    header = root / SECTION_NUMBERS
    text = without_comments(header.read_text(encoding="utf-8")) if header.exists() else ""
    inside = re.search(r"\bnamespace\s+Section\s*\{([^}]*)\}", text)
    plugin = {int(number): name for name, number in SECTION.findall(inside[1])} if inside else {}
    browser = {}
    for path in sorted((root / BROWSER_CODE).glob("*")):
        if path.suffix in (".h", ".cpp"):
            for name, number in SECTION.findall(without_comments(path.read_text(encoding="utf-8"))):
                if name.endswith("Type"):
                    browser[int(number)] = name
    return plugin, browser


def kinds_not_written_out(root):
    """The names in `namespace Section` whose number is worked out (A + 68, 0x44) and not written as a plain number."""
    header = root / SECTION_NUMBERS
    text = without_comments(header.read_text(encoding="utf-8")) if header.exists() else ""
    inside = re.search(r"\bnamespace\s+Section\s*\{([^}]*)\}", text)
    if not inside:
        return []
    every = re.findall(r"\bconstexpr\s+std::uint16_t\s+(\w+)\s*=", inside[1])
    plain = {name for name, _ in SECTION.findall(inside[1])}
    return [name for name in every if name not in plain]


def kinds_in_the_plan(plan):
    """(numbers handed out, numbers never to be used) from the table under "### Section kinds". ValueError if it can't
    be read."""
    under = re.search(r"^###[ \t]+Section kinds[ \t]*\n(.*?)(?=^#{1,3}[ \t]|\Z)", plan, re.M | re.S)
    if not under:
        raise ValueError('there is no "### Section kinds" heading')
    handed, never = set(), set()
    for line in under[1].splitlines():
        if not line.startswith("|"):
            continue
        cells = [cell.strip() for cell in line.strip().strip("|").split("|")]
        if cells[0] == "Kind" or re.fullmatch(r"[-: ]+", cells[0]):
            continue
        for part in cells[0].split(","):
            span = re.fullmatch(r"\s*(\d+)(?:\s+to\s+(\d+))?\s*", part)
            if not span or len(cells) < 2:
                raise ValueError(f'this row is not numbers and what they are for: "{line[:80]}"')
            numbers = range(int(span[1]), int(span[2] or span[1]) + 1)
            (never if cells[1].startswith("Never") else handed).update(numbers)
    if not handed:
        raise ValueError("its table hands out no numbers")
    return handed, never


def problems_with_new_kinds(root):
    try:
        handed, never = kinds_in_the_plan((root / SAVE_PLAN).read_text(encoding="utf-8"))
    except (OSError, ValueError) as error:
        return [f"The table of section kinds in {SAVE_PLAN} can't be read, so new kinds can't be checked: {error}."]
    plugin, browser = kinds_in_use(root)
    problems = [] if browser else [f"No kinds of section of the browser game were found in {BROWSER_CODE}."]
    for name in kinds_not_written_out(root):
        problems.append(f"Section kind {name} isn't written as a plain number in {SECTION_NUMBERS}, so none of the checks on "
                        f"kinds can see it. Write the number out, such as 1068 and not FirstMustKnowSection + 68.")
    in_use = {**plugin, **browser}

    def allowed(number):
        if number in never:
            return False
        if number in KINDS_BEFORE_THE_PLAN:
            return True
        if 1000 <= number <= 1899:  # "must know": a feature's own kind plus 1000
            return number - 1000 not in never and (number - 1000 in in_use or allowed(number - 1000))
        return number in handed

    for number, name in sorted(in_use.items()):
        if not allowed(number):
            problems.append(f'Section kind {number} ({name}) is not one the save plan handed out. Take a number from the table '
                            f'under "Section kinds" in {SAVE_PLAN}.')
    return problems


# ---- A kind of section with no old save ----

def number_at(data, at, size):
    if at + size > len(data):
        raise ValueError("it ends too soon")
    return int.from_bytes(data[at:at + size], "little")


def section_at(data, at):
    """One section's kind, and where its key ends: u16 kind, u16 key length, the key."""
    return number_at(data, at, 2), at + 4 + number_at(data, at + 2, 2)


def kinds_in_a_save(data):
    """The kinds of section in a snapshot. ValueError if it isn't a whole one."""
    if data[:4] != b"FASV" or number_at(data, 6, 2) != 1:
        raise ValueError("it doesn't start as a save does")
    if len(data) < 24 or zlib.crc32(data[:-4]) != number_at(data, len(data) - 4, 4):
        raise ValueError("its checksum is wrong")
    kinds, at = set(), 20
    for _ in range(number_at(data, 16, 4)):
        kind, at = section_at(data, at)
        at += 6 + number_at(data, at + 2, 4)  # version, size, what is in it
        kinds.add(kind)
    if at != len(data) - 4:
        raise ValueError("its sections don't fill it")
    return kinds


def kinds_in_a_journal(data):
    """The kinds of section a journal puts in. It stops at a record that is cut off or damaged, as the game does."""
    if data[:4] != b"FASV" or number_at(data, 6, 2) != 2:
        raise ValueError("it doesn't start as a journal does")
    kinds, at = set(), 8 if number_at(data, 4, 2) < 2 else 16  # later layouts say which snapshot they go on from
    while at + 8 <= len(data):
        body = data[at + 8:at + 8 + number_at(data, at, 4)]
        if len(body) != number_at(data, at, 4) or zlib.crc32(body) != number_at(data, at + 4, 4):
            break
        at += 8 + len(body)
        change = 10  # past the record's number and how many changes it holds
        for _ in range(number_at(body, 8, 2)):
            put = number_at(body, change, 1) == 1
            kind, change = section_at(body, change + 1)
            if put:
                change += 6 + number_at(body, change + 2, 4)
                kinds.add(kind)
    return kinds


def from_hex(path):
    return bytes.fromhex("".join(path.read_text(encoding="utf-8").split()))


def from_the_browser(path):
    """A save as the browser game writes it out: base64url, and after a "." something that isn't the save."""
    text = path.read_text(encoding="utf-8").strip().partition(".")[0]
    return base64.urlsafe_b64decode(text + "=" * (-len(text) % 4))


def problems_with_old_saves(root):
    problems = []

    def kinds_of(paths, read, kinds_in):
        found = set()
        for path in paths:
            try:
                found |= kinds_in(read(path))
            except ValueError as error:
                problems.append(f"{path.relative_to(root).as_posix()} can't be read as an old save: {error}.")
        return found

    frozen = kinds_of(sorted((root / FIXTURES).glob("*/Run.fasave.hex")), from_hex, kinds_in_a_save)
    frozen |= kinds_of(sorted((root / FIXTURES).glob("*/Run.fajournal.hex")), from_hex, kinds_in_a_journal)
    in_browser = kinds_of(sorted((root / OLD_SAVES).glob("*.save")), from_the_browser, kinds_in_a_save)
    plugin, browser = kinds_in_use(root)
    for kinds, found, where in ((plugin, frozen, f"{FIXTURES}/*/Run.fasave.hex"), (browser, in_browser, f"{OLD_SAVES}/*.save")):
        for number, name in sorted(kinds.items()):
            if number not in found:
                problems.append(f"Section kind {number} ({name}) is in no old save ({where}), so no test shows that a newer game "
                                "still opens it. Freeze a save that holds it.")
    return problems


def main():
    argparse.ArgumentParser(description="Check that no part of the simulation is forgotten by the save.").parse_args()
    read = lambda path: (ROOT / path).read_text(encoding="utf-8")
    files = list(the_code())
    lists = the_lists()
    structs = structs_of_the_simulation(files)
    classes = {}
    for path, code in files:
        if path.startswith("Public/") and NEEDS_UNREAL.search(code):
            classes.update(unreal_classes_in(code))
    problems = problems_with_the_lists(structs, lists)
    problems += problems_outside_structs(files, structs, lists)
    problems += problems_with_unreal(classes, lists)
    problems += problems_with_the_sections(read(SECTION_NUMBERS), read(SECTION_CODE), read(SECTION_TABLE))
    problems += problems_with_value_numbers(ROOT)
    problems += problems_with_new_kinds(ROOT)
    problems += problems_with_old_saves(ROOT)
    if problems:
        print("The save could forget or mix up something:")
        for problem in problems:
            print(f"  ✗ {problem}")
        return 1
    print(f"The save: {len(structs)} structs in the simulation and {len(classes)} parts in Unreal, everything in them saved or with a reason not to be.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
