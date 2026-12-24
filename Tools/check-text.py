#!/usr/bin/env python3
"""Checks that everything a player reads can be translated later.

Unreal can translate a data table's text only if its column is an FText in the
table's row struct. An FString looks the same in the editor and in English, so
the mistake stays hidden until the first translation, when it is spread over
hundreds of lines. docs/translation/README.md explains the rest of the plan.

What it checks:
  1. Every text column of every row struct (the plugin's headers and the C++ in
     Data/row-structs.md) is an FText, unless it is on the NOT_SHOWN list below.
     A table with no struct yet has its columns listed in NO_STRUCT_YET instead, and
     a column with words in it that is on no list at all is a mistake.
  2. No text a player reads holds a character that breaks Unreal's fill-in step
     (FText::Format): a backtick, a { or } that isn't around a token's name, or a |
     straight after a {Token} that isn't one of Unreal's own forms such as
     {DaysSurvived}|plural(one=day,other=days). A plural is closed, has only forms Unreal
     knows, and always has an "other". Every {Token} is one the game fills in: in the
     dialogue Tools/story.py checks that, and everywhere else this does (SCREEN_TOKENS).
  3. Each character's lines agree on whether "a quarter" gets a capital at the
     start of a sentence, by the capital letter rule in docs/translation/README.md. Kai
     writes in small letters and everyone else doesn't.
  4. The game's fonts can draw every letter (Tools/fontkit.py): Inter, and the
     typewriter or handwriting for the few lines that are drawn with those.
  5. The German machine draft (docs/translation/) kept its {Tokens}. If the English
     has changed since, that's only a note: nobody has to keep a draft up to date.

Usage (works in fish and bash):
  python3 Tools/check-text.py           check
  python3 Tools/check-text.py --count   also list how many words there are to translate

Tools/check-repo.sh runs the check, so GitHub runs it on every push.
Only the Python standard library is used.
"""

import argparse
import csv
import difflib
import importlib
import re
import sys
from collections import defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "Tools"))
import fontkit  # noqa: E402

stretch_text = importlib.import_module("stretch-text")
DATA = ROOT / "Data"
STRUCT_FILES = [DATA / "row-structs.md", *sorted(ROOT.glob("Plugins/*/Source/**/Public/**/*.h")),
                *sorted(ROOT.glob("Source/**/*.h"))]

# FString columns that players never see, or that read the same in every language.
# Add a column here only if one of those is true of it.
NOT_SHOWN = {
    "Notes",        # designer notes
    "Slices",       # the slices a preset plays, by name, for the loaders
    "Slice",        # the slice a row belongs to, by name
    "VoiceCard",    # how a voice should sound, for whoever makes it
    "ColorHex",     # a color code
    "SeenAs",       # what the room shows when a sound plays, for the builder
    "DefaultValue", # a setting's starting value, which the code compares
    "Value",        # what a setting's choice saves; DisplayName is what players read
    "Number",       # a phone number: the same digits in every language
    "HelpedByEvent",# an event's name, for the code
    "Peephole",     # what the peephole shows, for whoever makes the model and pose
    "Wants", "Because", "Look",  # who somebody in a rival crew is, for whoever writes or draws them (Data/Story/README.md)
    "Doing",        # what a routine looks and sounds like, for the builder
    "Plays",        # the event, scene or bark a visit starts, for the code
    "RecordedBy",   # where in the code or the story a stat comes from
    "Missing",      # what the simulation still has to record for a stat
    "WhatFor", "Unlocks",  # why a place, block or home exists, for the designer (Data/World/README.md)
    "Where",        # where a sign hangs, for the builder
    "Does", "WhoElseDoesIt", "StopsWhen",  # a chore in the design's words (Data/Fronts/README.md). PlayerText is the player's
    "Style", "Never", "Ending", "Helps",  # how somebody writes and signs on the phone, and what a text is for (Data/Phone/README.md)
    "Note", "Role", "Voice", "Slips", "DevComment", "Meaning", "FilledFrom",  # the story tables' own notes
    # Story cells that hold a row's name, an event's name or a number, and are text only because they can be empty (Story/StoryRows.h)
    "Next", "Choice1Next", "Choice2Next", "Choice3Next", "Event", "StartsOn", "OnlyIf", "Day", "Age",
    "Refused",      # a name no player may give their product, for the server's check. Never shown
}
# What players read in the dialogue tables (Story/StoryRows.h in the plugin has their row structs).
STORY_TEXT = {"Line", "Choice1", "Choice2", "Choice3", "DisplayName", "ContactName"}
# Columns a player reads in tables of later stages, whose row structs aren't written yet. Make each
# an FText when its struct is written, and take it off this list. When it isn't clear whether a player
# will read a column, it belongs here: words translated for nothing cost a few dollars, and words that
# can't be translated cost a rebuild.
NO_STRUCT_YET = {
    "Crew/DT_CrewRoles.csv": {"WorkUnit"},
    "Deputy/DT_DeputyClaims.csv": {"Says", "Caught", "Shrug"},
    "Deputy/DT_DeputyHides.csv": {"Tell"},
    "Deputy/DT_DeputyJudge.csv": {"Line"},
    "Deputy/DT_DeputyLeads.csv": {"Who", "Card", "FollowUp"},
    "Fronts/DT_FrontFaults.csv": {"WhatYouSee", "WhatYouDo"},
    "Fronts/DT_FrontFinds.csv": {"FindText", "ReturnText"},
    "Fronts/DT_FrontLines.csv": {"Line"},
    "Fronts/DT_FrontQuestions.csv": {"Question", "TrueAnswer", "Story", "GivenAwayLine"},
    "Fronts/DT_FrontRegulars.csv": {"Basket", "FoldOne", "FoldTwo", "FoldThree"},
    "Fronts/DT_FrontUpgrades.csv": {"Saves", "AlsoCosts", "FailsAs"},
    "Fronts/DT_FrontVisit.csv": {"WhatHeDoes", "WhatYouCanDo"},
    "Fronts/DT_FrontVisitRules.csv": {"OfficeName", "VisitorName"},
    "Fronts/DT_FrontWeeks.csv": {"HeardLine", "RoomLooks"},
    "Phone/DT_PhoneContacts.csv": {"ShownAs"},
    "Phone/DT_PhoneLines.csv": {"Line", "Choice1", "Choice2"},
    "Products/DT_LabHazards.csv": {"PlayerSees"},
    "Products/DT_LabItems.csv": {"UnitName"},
    "Products/DT_LabRecipes.csv": {"Favor"},
    "Products/DT_LabSteps.csv": {"Cue"},
    "Products/DT_ProductAging.csv": {"BuyersSay"},
    "Products/DT_ProductBuyers.csv": {"BuysWhen", "Why"},
    "Products/DT_ProductEffects.csv": {"PlayerSees"},
    "Products/DT_ProductListing.csv": {"PlayerSees"},
    "Products/DT_ProductRivals.csv": {"PlayerSees", "YouCan"},
    "Products/DT_Products.csv": {"UnitName", "Feeling", "Tell", "CostToRegulars"},
    "Radio/DT_RadioLines.csv": {"Line"},
    "Rivals/DT_RivalCrews.csv": {"BossName"},
    "Rivals/DT_RivalDeals.csv": {"Offer"},
    "Rivals/DT_RivalMoves.csv": {"Counter", "PlayerSees", "Sign"},
    "Rivals/DT_RivalSteps.csv": {"PlayerSees", "YouCan"},
    "Road/DT_StopReasons.csv": {"Sign", "OfficerText"},
    "World/DT_Brands.csv": {"Sells", "Slogan"},
    "World/DT_Signs.csv": {"SmallText"},
}

# The {Tokens} outside the dialogue, on top of the ones in Data/Story/Tokens.csv. Every token here needs code
# that fills it in, so add one only together with that code.
SCREEN_TOKENS = {
    "Asleep", "Cash", "Contact", "Count", "Day", "DayName", "DaysLeft", "Grade", "GramPrice", "HeatLevel", "Minutes", "Money", "Most",
    "Number", "Pays", "Players", "Reason", "Seconds", "Step",
}

# The game's fonts, by what's written with them.
PRINT = ["Inter-Regular.ttf", "Inter-Bold.ttf", "Inter-Italic.ttf"]
HANDWRITING = ["CaveatBrush-Regular.ttf"]
TYPEWRITER = ["JetBrainsMono-Regular.ttf", "JetBrainsMono-Bold.ttf"]

STRUCT = re.compile(r"struct\s+(?:\w+_API\s+)?(F\w+)\s*:\s*public\s+FTableRowBase\s*\{(.*?)\n\};", re.S)
FIELD = re.compile(r"^\s*(FText|FString)\s+(\w+)\s*(?:=[^;]*)?;", re.M)
TOKEN = re.compile(r"\{\w+\}")
AMOUNT_START = re.compile(r"(?:^|[.!?]\s+)\{Amount\}")    # {Amount} starting a sentence
SMALL_START = re.compile(r"(?:^|[.!?]\s+)[a-z]")          # a sentence starting with a small letter
BAD_PIPE = re.compile(r"\}\|(?!(?:plural|ordinal|gender|hpp)\()")
LOOSE_FORM = re.compile(r"(?<!\})\|\s*(plural|ordinal|gender|hpp)\s*\(")          # "{Day} |plural(": the space breaks it
OPEN_FORM = re.compile(r"\}\|(plural|ordinal|gender|hpp)\([^()]*(?:\(|$)")         # no ) before the line ends or another ( opens
PLURAL = re.compile(r"\}\|(?:plural|ordinal)\(([^()]*)\)")
FORM = re.compile(r'(?:"[^"]*"|[^,"])+')                                            # one=day, or one="a day, at last"
FORM_NAMES = ("zero", "one", "two", "few", "many", "other")
SMALL_WORD = re.compile(r"(?!(?:true|false|none)$)[a-z][a-z'-]+")                   # "jar", but not a name for the code such as "Jar"

problems = []


def row_structs():
    """Every data table row struct: name, file, and its text fields as (type, name)."""
    for path in STRUCT_FILES:
        for match in STRUCT.finditer(path.read_text(encoding="utf-8")):
            yield match.group(1), path.relative_to(ROOT), FIELD.findall(match.group(2))


def check_text(where, text, fonts, letters):
    """One piece of text: what would trip Unreal's fill-in step, and letters its fonts can't draw."""
    if "`" in text:
        problems.append(f"{where}: has a backtick (`). Unreal reads it as a command. Use '.")
    if BAD_PIPE.search(text):
        problems.append(f"{where}: has a | straight after a {{Token}}. Unreal reads that as a command, such as "
                        "{DaysSurvived}|plural(one=day,other=days).")
    if LOOSE_FORM.search(text):
        problems.append(f"{where}: |{LOOSE_FORM.search(text)[1]}( has to come straight after its {{Token}}, with no space, such as "
                        "{DaysSurvived}|plural(one=day,other=days).")
    if OPEN_FORM.search(text):
        problems.append(f"{where}: |{OPEN_FORM.search(text)[1]}( is never closed. It ends with a ), such as "
                        "{DaysSurvived}|plural(one=day,other=days).")
    if re.search(r"[{}]", TOKEN.sub("", text)):
        problems.append(f"{where}: has a {{ or }} that isn't around a token's name, such as {{Amount}}. Unreal can't fill it in.")
    for forms in PLURAL.findall(text):
        if not re.search(r"(?:^|,)\s*other\s*=", forms):
            problems.append(f"{where}: |plural({forms}) has no other=, the form for every number that has no form of its own.")
        for form in FORM.findall(forms):
            name = form.partition("=")[0].strip()
            if "=" not in form or name not in FORM_NAMES:
                problems.append(f"{where}: |plural({forms}) has \"{name}\" where the name of a form belongs. "
                                f"The names are {', '.join(FORM_NAMES)}, each with a = after it.")
    for font in fonts:
        if font not in letters:
            continue                # main() says so once
        missing = "".join(dict.fromkeys(letter for letter in text + text.upper() if ord(letter) not in letters[font] and letter != "\n"))
        if missing:
            problems.append(f"{where}: {font} can't draw {' '.join(missing)}. Use another letter, or give the font one to fall back on "
                            "(docs/translation/README.md, Letters the fonts don't have).")


def known_tokens():
    """Every {Token} the game fills in."""
    with (DATA / "Story/Tokens.csv").open(encoding="utf-8-sig", newline="") as f:
        return SCREEN_TOKENS | {row["Token"] for row in csv.DictReader(f)}


def check_tokens(where, text, known):
    """Every {Token} is one the game fills in."""
    for name in stretch_text.tokens(text):
        if name not in known:
            close = difflib.get_close_matches(name, known, 1)
            problems.append(f"{where}: nothing fills in {{{name}}}, so a player would read it like that. "
                            + (f"Did you mean {{{close[0]}}}? " if close else "")
                            + "A new token goes on SCREEN_TOKENS in Tools/check-text.py, together with the code that fills it in.")


def fonts_for(table, row):
    """The fonts a piece of text is drawn with. Every text can be drawn with Inter: it's also what the others fall back on."""
    fonts = [*PRINT]
    if table.endswith("DT_PackageSizes.csv") or (row.get("Speaker"), row.get("Channel")) == ("Player", "Note"):
        fonts += HANDWRITING         # the bag's label, and what Ash writes
    if row.get("Speaker") == "Pruitt" and row.get("Channel") in ("Text", "Note"):
        fonts += TYPEWRITER
    return fonts


def phone_writers():
    """Who writes each of the phone's texts: DT_PhoneLines names the item, and DT_PhoneItems says whose it is."""
    with (DATA / "Phone/DT_PhoneItems.csv").open(encoding="utf-8-sig", newline="") as f:
        return {row["Name"]: row["Contact"] for row in csv.DictReader(f)}


def check_draft(english, letters):
    """The German machine draft. Gives how many of its lines are older than the English."""
    old = 0
    try:
        rows = stretch_text.read_german()
    except stretch_text.DraftProblem as problem:
        problems.append(str(problem))
        return old
    for row in rows:
        german = row[stretch_text.GERMAN_COLUMN]
        where = f"{stretch_text.GERMAN_NAME}, {row['Row'] or row['English']}"
        now, fonts = english.get((row["Table"], row["Row"], row["Column"]), (None, PRINT))
        if row["Table"] != stretch_text.TYPED and now != row["English"]:
            old += 1
        elif stretch_text.tokens(german) != stretch_text.tokens(row["English"]):
            problems.append(f"{where}: the German has other {{Tokens}} than the English.")
        check_text(where, german, fonts, letters)
    return old


def takes_capital(line):
    """The capital letter rule in docs/translation/README.md: does a filled-in value that starts a sentence get a capital?
    No, if any sentence in the line starts with a small letter, or if the line's own words have no capitals."""
    own_words = TOKEN.sub("", line)
    return not SMALL_START.search(line) and any(letter.isupper() for letter in own_words)


def shown_columns():
    """Every column name that is an FText in some row struct."""
    return {field for _, _, fields in row_structs() for kind, field in fields if kind == "FText"}


def player_columns(table, header, shown):
    """The columns of one table, such as UI/DT_ScreenText.csv, that a player reads."""
    return ((STORY_TEXT if table.startswith("Story/") else shown) | NO_STRUCT_YET.get(table, set())) & set(header)


def check_columns(table, header, rows, shown):
    """Every column that holds words is on one list or the other."""
    for column in sorted(NO_STRUCT_YET.get(table, set()) - set(header)):
        problems.append(f"Data/{table} has no column {column}. Take it off NO_STRUCT_YET in Tools/check-text.py.")
    known = player_columns(table, header, shown) | NOT_SHOWN
    for column in header:
        cells = ((row[column] or "").strip() for row in rows)
        words = next((cell for cell in cells if " " in cell or SMALL_WORD.fullmatch(cell)), None)
        if column not in known and words:
            problems.append(f"Data/{table}, {column}: holds words (\"{words[:40]}\"), and nothing says who reads them. If players do, make it "
                            "an FText in the table's row struct, or add it to NO_STRUCT_YET in Tools/check-text.py until there is one. "
                            "If they don't, add it to NOT_SHOWN there.")


def main():
    parser = argparse.ArgumentParser(description="Check that everything a player reads can be translated later.")
    parser.add_argument("--count", action="store_true", help="also list how many words there are to translate")
    options = parser.parse_args()
    shown, structs = shown_columns(), 0
    for name, path, fields in row_structs():
        structs += 1
        for kind, field in fields:
            if kind == "FString" and field not in NOT_SHOWN:
                problems.append(f"{path}, {name}.{field}: is an FString, so Unreal can't translate it. Make it an FText. "
                                "If players never see it, or it's the same in every language, add it to NOT_SHOWN in Tools/check-text.py.")
    for table in NO_STRUCT_YET:
        if not (DATA / table).is_file():
            problems.append(f"There is no table Data/{table}. Take it off NO_STRUCT_YET in Tools/check-text.py.")
    if structs < 10:
        problems.append(f"Only {structs} row structs were found, so this check isn't seeing the C++ files.")

    letters, wrong = fontkit.load()
    problems.extend(wrong)
    for font in [*PRINT, *HANDWRITING, *TYPEWRITER] if letters else []:
        if font not in letters:
            problems.append(f"SourceArt/UI/Fonts/{font} is on the list of fonts in Tools/check-text.py, but not in letters.json. If the game "
                            "now uses another font, put its name on that list and run: python3 Tools/fontkit.py")
    tokens, writers = known_tokens(), phone_writers()
    words = defaultdict(lambda: defaultdict(int))
    cells, english = 0, {}
    styles = defaultdict(lambda: {True: [], False: []})
    for path in sorted(DATA.rglob("*.csv")):
        table = path.relative_to(DATA).as_posix()
        with path.open(encoding="utf-8-sig", newline="") as f:
            reader = csv.DictReader(f)
            rows, header = list(reader), reader.fieldnames or []
            check_columns(table, header, rows, shown)
            for row in rows:
                key = next(iter(row.values()), "")
                if table == "Phone/DT_PhoneLines.csv":
                    row["Speaker"] = writers.get(row["Item"])
                for column in player_columns(table, header, shown):
                    text = (row[column] or "").strip()
                    if not text or text == "None":
                        continue
                    cells += 1
                    words[table][row.get("Version") or row.get("Release") or "any"] += len(text.split())
                    fonts = fonts_for(table, row)
                    check_text(f"Data/{table}, row {key}, {column}", text, fonts, letters)
                    if not table.startswith("Story/"):
                        check_tokens(f"Data/{table}, row {key}, {column}", text, tokens)
                    english[Path(table).stem, key, column] = text, fonts
                    if table.startswith("Story/") and column == "Line" and AMOUNT_START.search(text):
                        styles[row.get("Speaker")][takes_capital(text)].append(key)

    for speaker, rows in styles.items():
        if rows[True] and rows[False]:
            odd, usual = sorted((True, False), key=lambda capital: len(rows[capital]))
            for key in rows[odd]:
                problems.append(f"Data/Story, row {key}: the game would write {{Amount}} as "
                                f"\"{'A quarter' if odd else 'a quarter'}\", unlike {speaker}'s other lines. Start its sentences "
                                f"with {'capitals' if usual else 'small letters'}, as {speaker} does elsewhere.")

    old = check_draft(english, letters)
    if options.count:
        for table, by_version in sorted(words.items(), key=lambda item: -sum(item[1].values())):
            split = ", ".join(f"{'v' if v.isdigit() else ''}{v}: {n}" for v, n in sorted(by_version.items()))
            print(f"  {sum(by_version.values()):6,}  {table}  ({split})")
        print(f"  {sum(by_version['1'] for by_version in words.values()):6,}  words in demo version one")
        print(f"  {sum(sum(v.values()) for v in words.values()):6,}  words in all, in {cells:,} cells")

    if problems:
        for line in problems:
            print(f"  ✗ {line}")
        print(f"\nFound {len(problems)} problem(s) that would break translation. docs/translation/README.md says why.")
        return 1
    print(f"  ✓ Translation: {structs} row structs and {cells:,} pieces of text checked, all ready to translate."
          + (f" {old} line(s) of the German draft are older than the English, which is fine." if old else ""))
    return 0


if __name__ == "__main__":
    sys.exit(main())
