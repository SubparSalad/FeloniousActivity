#!/usr/bin/env python3
"""Checks that everything a player reads can be translated later.

Unreal can translate a data table's text only if its column is an FText in the
table's row struct. An FString looks the same in the editor and in English, so
the mistake stays hidden until the first translation, when it is spread over
hundreds of lines. docs/translation.md explains the rest of the plan.

What it checks:
  1. Every text column of every row struct (the plugin's headers and the C++ in
     Data/row-structs.md) is an FText, unless it is on the NOT_SHOWN list below.
  2. No text a player reads holds a character that breaks Unreal's fill-in step
     (FText::Format): a backtick, or a | straight after a {Token} that isn't one
     of Unreal's own forms such as {DaysSurvived}|plural(one=day,other=days).

Usage (works in fish and bash):
  python3 Tools/check-text.py           check
  python3 Tools/check-text.py --count   also list how many words there are to translate

Tools/check-repo.sh runs the check, so GitHub runs it on every push.
Only the Python standard library is used.
"""

import csv
import re
import sys
from collections import defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DATA = ROOT / "Data"
STRUCT_FILES = [DATA / "row-structs.md", *sorted(ROOT.glob("Plugins/*/Source/**/Public/**/*.h")),
                *sorted(ROOT.glob("Source/**/*.h"))]

# FString columns that players never see. Add a column here only if that is true of it.
NOT_SHOWN = {
    "Notes",        # designer notes
    "VoiceCard",    # how a voice should sound, for whoever makes it
    "ColorHex",     # a color code
    "SeenAs",       # what the room shows when a sound plays, for the builder
    "DefaultValue", # a setting's starting value, which the code compares
    "Value",        # what a setting's choice saves; DisplayName is what players read
}
# The dialogue tables have no structs yet (Data/Story/README.md lists their types).
STORY_TEXT = {"Line", "Choice1", "Choice2", "Choice3", "DisplayName", "ContactName"}

STRUCT = re.compile(r"struct\s+(?:\w+_API\s+)?(F\w+)\s*:\s*public\s+FTableRowBase\s*\{(.*?)\n\};", re.S)
FIELD = re.compile(r"^\s*(FText|FString)\s+(\w+)\s*(?:=[^;]*)?;", re.M)
BAD_PIPE = re.compile(r"\}\|(?!(?:plural|ordinal|gender|hpp)\()")

problems = []


def row_structs():
    """Every data table row struct: name, file, and its text fields as (type, name)."""
    for path in STRUCT_FILES:
        for match in STRUCT.finditer(path.read_text(encoding="utf-8")):
            yield match.group(1), path.relative_to(ROOT), FIELD.findall(match.group(2))


def main():
    shown, structs = set(), 0
    for name, path, fields in row_structs():
        structs += 1
        for kind, field in fields:
            if kind == "FText":
                shown.add(field)
            elif field not in NOT_SHOWN:
                problems.append(f"{path}, {name}.{field}: is an FString, so Unreal can't translate it. Make it an FText. "
                                "If players never see it, add it to NOT_SHOWN in Tools/check-text.py.")
    if structs < 10:
        problems.append(f"Only {structs} row structs were found, so this check isn't seeing the C++ files.")

    words = defaultdict(lambda: defaultdict(int))
    cells = 0
    for path in sorted(DATA.rglob("*.csv")):
        table = path.relative_to(DATA).as_posix()
        columns = STORY_TEXT if table.startswith("Story/") else shown
        with path.open(encoding="utf-8-sig", newline="") as f:
            for row in csv.DictReader(f):
                key = next(iter(row.values()), "")
                for column in columns & set(row):
                    text = (row[column] or "").strip()
                    if not text or text == "None":
                        continue
                    cells += 1
                    words[table][row.get("Version") or row.get("Release") or "any"] += len(text.split())
                    if "`" in text:
                        problems.append(f"Data/{table}, row {key}, {column}: has a backtick (`). Unreal reads it as a command. Use '.")
                    if BAD_PIPE.search(text):
                        problems.append(f"Data/{table}, row {key}, {column}: has a | straight after a {{Token}}. Unreal reads that as a "
                                        "command, such as {DaysSurvived}|plural(one=day,other=days).")

    if "--count" in sys.argv[1:]:
        for table, by_version in sorted(words.items(), key=lambda item: -sum(item[1].values())):
            split = ", ".join(f"{'v' if v.isdigit() else ''}{v}: {n}" for v, n in sorted(by_version.items()))
            print(f"  {sum(by_version.values()):6,}  {table}  ({split})")
        print(f"  {sum(sum(v.values()) for v in words.values()):6,}  words in all, in {cells:,} cells")

    if problems:
        for line in problems:
            print(f"  ✗ {line}")
        print(f"\nFound {len(problems)} problem(s) that would break translation. docs/translation.md says why.")
        return 1
    print(f"  ✓ Translation: {structs} row structs and {cells:,} pieces of text checked, all ready to translate.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
