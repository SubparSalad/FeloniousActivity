#!/usr/bin/env python3
"""Checks the demo's dialogue tables and rebuilds the files made from them.

The dialogue lives in Data/Story/ as CSV files that Unreal imports as data
tables. This script reads them, reports anything broken, and writes:

  docs/story/demo-script.md   the whole script, readable on a phone
  Data/Story/DT_StoryTags.csv  every event name the dialogue uses, as Gameplay Tags

Usage (works in fish and bash):
  python3 Tools/story.py build   check, then rewrite the two files above
  python3 Tools/story.py check   check only; also fails if the two files are out of date

It uses only Python's standard library. GitHub runs "check" on every push.
"""

from __future__ import annotations

import csv
import io
import re
import sys
from collections import Counter, defaultdict, deque
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
STORY = ROOT / "Data" / "Story"
CHARACTERS = STORY / "DT_Characters.csv"
SCENES = STORY / "DT_StoryScenes.csv"
BARKS = STORY / "DT_Barks.csv"
TOKENS = STORY / "Tokens.csv"
# Owned by the economy tables. When it exists, its people must match DT_Characters.
CUSTOMERS = ROOT / "Data" / "Economy" / "DT_Customers.csv"
# Owned by the heat model. When they exist, every cause of heat and every response
# needs its lines, so the caught ending can always say what gave the player away.
HEAT_EVENTS = ROOT / "Data" / "Heat" / "DT_HeatEvents.csv"
HEAT_LEVELS = ROOT / "Data" / "Heat" / "DT_HeatLevels.csv"
# The event each heat response sends out, and so the scene it starts. NeighborComment
# has no scene: the game shows one of Doreen's Comment lines. A new response in
# DT_HeatLevels needs its event here before the check passes.
HEAT_RESPONSE_EVENTS = {
    "None": None,
    "NeighborComment": None,
    "InspectionNotice": "Building.Inspection.Announced",
    "PatrolSlowsDown": "Heat.Patrol.Slowed",
    "PoliceKnock": "Heat.Knock.Police",
    "WarningEnding": "Heat.Raid.Started",
}
# Responses that end the run, so they get no line on the day's summary.
HEAT_ENDINGS = {"None", "WarningEnding"}
# Fired the first time a heat event adds heat in a run: Heat.Noticed.<row of DT_HeatEvents>.
HEAT_NOTICED = "Heat.Noticed."
# Owned by the regulars' memory. When it exists, every regular needs a line for everything
# they can remember, at every trust level, so none of them ever goes blank or out of character.
TRUST_EVENTS = ROOT / "Data" / "Economy" / "DT_TrustEvents.csv"
# The endings a situation can have, for a regular whose trust is well below or well above
# where they started. The game tries the ending first and falls back to the plain situation.
TRUST_LEVELS = ("_Wary", "_Loyal")
# Fired when a regular remembers something: Customer.<row of DT_Customers, or Anyone>.Remembers.<row of DT_TrustEvents>.
CUSTOMER = "Customer."
ANYONE = "Anyone"
CUSTOMER_MOMENTS = {"Loyal", "Left"}  # Customer.<who>.Loyal and Customer.<who>.Left
# What every regular needs to get through one order: situation and channel.
REGULAR_LINES = [
    ("FirstOrder", "Text"), ("Order", "Text"), ("OrderWindow", "Text"), ("Declined", "Text"),
    ("DoorHello", "Door"), ("Haggle", "Door"), ("MetInMiddle", "Door"), ("HeldPays", "Door"),
    ("HeldLeaves", "Door"), ("TooExpensive", "Door"), ("Thanks", "Door"),
    ("Waiting", "Text"), ("GaveUp", "Text"), ("Tip", "Door"), ("BadBatch", "Text"), ("StopsTexting", "Text"),
]
# The ones that change with how much they trust you, whatever they remember.
LEVEL_LINES = [("Order", "Text"), ("DoorHello", "Door"), ("Thanks", "Door")]
# The memories whose lines may quote a number, and what it is. A line that quotes one
# must only ever play for a memory that has it.
MEMORY_TOKENS = {
    "MemoryWeight": {"FairWeight", "LightBag", "HeavyBag"},
    "MemoryMinutes": {"OnTime", "Late", "MissedMeeting"},
}
CREDIT_EVENTS = {"GaveCredit", "RefusedCredit"}  # only for regulars who ask for credit
TAGS = STORY / "DT_StoryTags.csv"
SCRIPT = ROOT / "docs" / "story" / "demo-script.md"

CHARACTER_COLUMNS = ["Name", "DisplayName", "ContactName", "Role", "Age", "Version", "Voice"]
SCENE_COLUMNS = [
    "Name", "Scene", "Channel", "Speaker", "Line", "Next",
    "Choice1", "Choice1Next", "Choice2", "Choice2Next", "Choice3", "Choice3Next",
    "Event", "Day", "StartsOn", "OnlyIf", "Version", "Note",
]
BARK_COLUMNS = ["Name", "Speaker", "Situation", "Channel", "Line", "Version", "Note"]
TOKEN_COLUMNS = ["Token", "Meaning", "FilledFrom"]

CHANNELS = {
    "Text": "phone text",
    "Voicemail": "voicemail",
    "Door": "at the door",
    "Note": "paper note",
    "Inspect": "looking at something",
    "Thought": "a thought, shown as a subtitle",
    "Goal": "goal list",
    "Prompt": "on-screen prompt",
    "Summary": "end-of-day summary",
    "Ending": "end card",
}
CHOICES = (("Choice1", "Choice1Next"), ("Choice2", "Choice2Next"), ("Choice3", "Choice3Next"))
VERSIONS = range(1, 7)
ROW_NAME = re.compile(r"^[A-Za-z][A-Za-z0-9_]*$")
TAG = re.compile(r"^[A-Z][A-Za-z0-9]*(\.[A-Z][A-Za-z0-9]*)+$")
PLAYER_NAME = ""  # the player character's default name; lines must use {PlayerName} instead
TOKEN = re.compile(r"\{([^{}]*)\}")
MAX_CHOICE = 40     # characters: a choice has to fit on a button
MAX_LINE = 240      # characters: longer than this is hard to read in one bubble or subtitle

# Events the dialogue fires that other systems act on. Everything else under
# Story.* is a story flag: it only records that something happened.
OWNER_BY_PREFIX = [
    ("Story.", "Set by the dialogue: a story flag other scenes can check with OnlyIf"),
    ("Order.", "Fired by the dialogue; the order system creates the order"),
    ("Debt.Pay", "Fired by the dialogue; the economy checks the cash and pays the debt"),
    ("Rent.Pay", "Fired by the dialogue; the economy checks the cash and pays the rent"),
    ("Rent.", "Fired by the dialogue; the economy applies it"),
    ("Debt.", "Debt system"),
    ("Supply.", "Fired by the dialogue; the economy applies it"),
    ("Demo.", "Demo flow: starts or ends an ending"),
    ("Heat.", "Heat system"),
    ("Time.", "Clock: fired at each time of day"),
    ("Grow.", "Plant simulation"),
    ("Product.Batch.", "A harvest gone bad: the plant simulation finds it, the dialogue says what the player did with it"),
    ("Product.", "Harvest, scale and naming"),
    ("Customer.", "The regulars' memory: an event when it happens, and a flag for as long as they remember it"),
    ("Sale.", "Sales at the door"),
    ("Visitor.", "Door: fired when someone knocks"),
    ("Room.", "Room and its objects"),
    ("Cash.", "Cash and the jar"),
    ("Power.", "Power and bills"),
    ("Building.", "Building events"),
    ("Package.", "Package favor"),
    ("Feature.", "Switch: on when this feature is built"),
]

problems: list[str] = []
warnings: list[str] = []


def problem(where: str, message: str) -> None:
    problems.append(f"{where}: {message}")


def warn(where: str, message: str) -> None:
    warnings.append(f"{where}: {message}")


def read_table(path: Path, columns: list[str]) -> list[dict[str, str]]:
    rel = path.relative_to(ROOT)
    if not path.exists():
        problem(str(rel), "file is missing")
        return []
    raw = path.read_bytes()
    if raw.startswith(b"\xef\xbb\xbf"):
        problem(str(rel), "starts with a byte-order mark; save it as plain UTF-8")
    text = raw.decode("utf-8-sig")
    reader = csv.DictReader(io.StringIO(text, newline=""))
    if reader.fieldnames != columns:
        problem(str(rel), f"columns should be {', '.join(columns)}")
        return []
    rows = []
    for number, row in enumerate(reader, start=2):
        if None in row or any(value is None for value in row.values()):
            problem(f"{rel} line {number}", "wrong number of cells (check the quotes)")
            continue
        row = {key: value.strip() for key, value in row.items()}
        key = row.get("Name") or row.get("Token") or ""
        row["_where"] = f"{rel.name} {key or 'line ' + str(number)}"
        rows.append(row)
    return rows


def check_names(rows: list[dict[str, str]], table: str) -> None:
    counts = Counter(row["Name"] for row in rows)
    for row in rows:
        if not ROW_NAME.match(row["Name"]):
            problem(row["_where"], "row name must be letters, digits and underscores, starting with a letter")
        elif counts[row["Name"]] > 1:
            problem(row["_where"], f"row name is used {counts[row['Name']]} times in {table}")


def check_version(row: dict[str, str]) -> None:
    if not row["Version"].isdigit() or int(row["Version"]) not in VERSIONS:
        problem(row["_where"], "Version must be a demo version from 1 to 6")


def check_text(row: dict[str, str], field: str, tokens: dict[str, dict[str, str]], used: Counter) -> None:
    value = row[field]
    for name in TOKEN.findall(value):
        used[name] += 1
        if name not in tokens:
            problem(row["_where"], f"{{{name}}} is not in Tokens.csv")
    if value.count("{") != value.count("}"):
        problem(row["_where"], f"unbalanced braces in {field}")
    if any(ord(ch) > 0xFFFF for ch in value):
        warn(row["_where"], "has an emoji or symbol the game font may not draw")
    if "  " in value:
        warn(row["_where"], f"double space in {field}")
    if PLAYER_NAME and re.search(rf"\b{re.escape(PLAYER_NAME)}\b", value, re.IGNORECASE):
        problem(row["_where"], f"write {{PlayerName}}, not {PLAYER_NAME}, so a player who renames the character still fits the line")


def check_tag(row: dict[str, str], field: str) -> None:
    if row[field] and not TAG.match(row[field]):
        problem(row["_where"], f"{field} must look like Some.Event.Name")


def load() -> tuple[list, list, list, dict]:
    characters = read_table(CHARACTERS, CHARACTER_COLUMNS)
    scenes = read_table(SCENES, SCENE_COLUMNS)
    barks = read_table(BARKS, BARK_COLUMNS)
    token_rows = read_table(TOKENS, TOKEN_COLUMNS)
    tokens = {}
    for row in token_rows:
        if row["Token"] in tokens:
            problem(f"Tokens.csv {row['Token']}", "listed twice")
        tokens[row["Token"]] = row
    return characters, scenes, barks, tokens


def check(characters, scenes, barks, tokens) -> None:
    global PLAYER_NAME
    PLAYER_NAME = next((row["DisplayName"] for row in characters if row["Name"] == "Player"), "")
    check_names(characters, "DT_Characters")
    check_names(scenes, "DT_StoryScenes")
    check_names(barks, "DT_Barks")

    speakers = {row["Name"]: row for row in characters}
    for row in characters:
        check_version(row)
        if row["Name"] == "Narrator":
            continue
        if not row["Age"].isdigit():
            problem(row["_where"], "Age must be a number (content rule 5: every character is an adult)")
        elif int(row["Age"]) < 18:
            problem(row["_where"], "is under 18 (content rule 5: every character is an adult)")

    used_tokens: Counter = Counter()

    # Scenes: rows of one scene sit together, the first row says how it starts.
    by_scene: dict[str, list[dict[str, str]]] = defaultdict(list)
    order: list[str] = []
    for row in scenes:
        if not row["Scene"]:
            problem(row["_where"], "Scene is empty")
            continue
        if row["Scene"] in by_scene and order[-1] != row["Scene"]:
            problem(row["_where"], f"rows of scene {row['Scene']} must sit together")
        if row["Scene"] not in by_scene:
            order.append(row["Scene"])
        by_scene[row["Scene"]].append(row)

    names = {row["Name"]: row for row in scenes}
    for scene in order:
        rows = by_scene[scene]
        first = rows[0]
        if not first["StartsOn"] and first["Channel"] not in ("Note",):
            warn(first["_where"], "scene has no StartsOn, so a prop or another system has to start it by name")
        if first["Day"] and not first["Day"].isdigit():
            problem(first["_where"], "Day must be a whole number (the earliest day the scene can play)")
        for row in rows[1:]:
            for field in ("Day", "StartsOn", "OnlyIf"):
                if row[field]:
                    problem(row["_where"], f"{field} belongs on the scene's first row only")
        versions = {row["Version"] for row in rows}
        if len(versions) > 1:
            problem(first["_where"], "every row of a scene needs the same Version")

        for row in rows:
            check_version(row)
            if row["Channel"] not in CHANNELS:
                problem(row["_where"], f"Channel must be one of {', '.join(CHANNELS)}")
            if row["Speaker"] not in speakers:
                problem(row["_where"], f"Speaker {row['Speaker']} is not in DT_Characters")
            if not row["Line"]:
                problem(row["_where"], "Line is empty")
            if len(row["Line"]) > MAX_LINE:
                warn(row["_where"], f"line is {len(row['Line'])} characters; over {MAX_LINE} is hard to read")
            check_text(row, "Line", tokens, used_tokens)
            for field in ("Event", "StartsOn", "OnlyIf"):
                check_tag(row, field)

            has_choice = False
            for label, target in CHOICES:
                if row[label]:
                    has_choice = True
                    check_text(row, label, tokens, used_tokens)
                    if len(row[label]) > MAX_CHOICE:
                        problem(row["_where"], f"{label} is {len(row[label])} characters; a choice must fit in {MAX_CHOICE}")
                elif row[target]:
                    problem(row["_where"], f"{target} is set but {label} is empty")
                if row[target] and row[target] not in names:
                    problem(row["_where"], f"{target} points at {row[target]}, which doesn't exist")
            if row["Choice2"] and not row["Choice1"] or row["Choice3"] and not row["Choice2"]:
                problem(row["_where"], "fill choices in order: Choice1, then Choice2, then Choice3")
            if has_choice and row["Next"]:
                problem(row["_where"], "a row with choices can't also have Next; each choice says where it goes")
            if row["Next"] and row["Next"] not in names:
                problem(row["_where"], f"Next points at {row['Next']}, which doesn't exist")
            for target in [row["Next"]] + [row[t] for _, t in CHOICES]:
                if target in names and names[target]["Scene"] != scene:
                    problem(row["_where"], f"jumps to {target} in another scene; scenes connect through events instead")

        # Every row should be reachable from the first one.
        seen = {first["Name"]}
        queue = deque([first])
        while queue:
            row = queue.popleft()
            for target in [row["Next"]] + [row[t] for _, t in CHOICES]:
                if target in names and target not in seen:
                    seen.add(target)
                    queue.append(names[target])
        for row in rows:
            if row["Name"] not in seen:
                problem(row["_where"], "can't be reached from the start of its scene")

    for row in barks:
        check_version(row)
        if row["Speaker"] not in speakers:
            problem(row["_where"], f"Speaker {row['Speaker']} is not in DT_Characters")
        if row["Channel"] not in CHANNELS:
            problem(row["_where"], f"Channel must be one of {', '.join(CHANNELS)}")
        if not row["Situation"] or not ROW_NAME.match(row["Situation"]):
            problem(row["_where"], "Situation must be one word, such as Order or LightBag")
        if not row["Line"]:
            problem(row["_where"], "Line is empty")
        if len(row["Line"]) > MAX_LINE:
            warn(row["_where"], f"line is {len(row['Line'])} characters; over {MAX_LINE} is hard to read")
        check_text(row, "Line", tokens, used_tokens)

    for name in tokens:
        if name not in used_tokens:
            warn(f"Tokens.csv {name}", "isn't used by any line")

    check_customers(speakers)
    check_heat(scenes, barks)
    check_memory(scenes, barks)


def read_rows(path: Path) -> dict[str, dict[str, str]]:
    """A table from outside Data/Story, by row name. Its own checker owns its format."""
    with path.open(encoding="utf-8-sig", newline="") as f:
        return {(row.get("Name") or "").strip(): row for row in csv.DictReader(f)}


def check_heat(scenes, barks) -> None:
    """Every cause of heat and every heat response has the lines that explain it to the player."""
    lines = {(row["Speaker"], row["Situation"], row["Channel"]) for row in barks}

    def need(speaker: str, situation: str, channel: str, where: str, why: str) -> None:
        if (speaker, situation, channel) not in lines:
            problem(where, f"needs a {speaker} line in DT_Barks with Situation {situation} and Channel {channel}: {why}")

    events = read_rows(HEAT_EVENTS) if HEAT_EVENTS.exists() else {}
    for name, row in events.items():
        where = f"Heat/DT_HeatEvents.csv row {name}"
        need("Narrator", f"GaveAway_{name}", "Ending", where, "the caught ending's line for this cause")
        need("Deputy", f"CallAbout_{name}", "Door", where, "what Coombs says the call was about")
        if (row.get("NoticedBy") or "").strip() == "Neighbor":
            for channel in ("Door", "Note"):
                need("Doreen", f"Comment_{name}", channel, where, "Doreen's comment when this is what she noticed most")
    if events:
        for row in scenes:
            for field in ("StartsOn", "OnlyIf"):
                if row[field].startswith(HEAT_NOTICED) and row[field][len(HEAT_NOTICED):] not in events:
                    problem(row["_where"], f"{row[field]} names no row of DT_HeatEvents, so it never happens")

    if not HEAT_LEVELS.exists():
        return
    started = {row["StartsOn"] for row in scenes if row["StartsOn"]}
    for name, row in read_rows(HEAT_LEVELS).items():
        response = (row.get("ResponseEvent") or "").strip()
        where = f"Heat/DT_HeatLevels.csv row {name}"
        if response not in HEAT_RESPONSE_EVENTS:
            problem(where, f"the dialogue doesn't know the response {response}; add the event it sends to HEAT_RESPONSE_EVENTS in Tools/story.py")
            continue
        tag = HEAT_RESPONSE_EVENTS[response]
        if tag and tag not in started:
            problem(where, f"{response} sends {tag}, but no scene starts on it")
        if response not in HEAT_ENDINGS:
            need("Narrator", f"Summary_{response}", "Summary", where, "the day's summary line for this close call")


def check_memory(scenes, barks) -> None:
    """Every regular has a line for everything they can remember, at every trust level."""
    if not TRUST_EVENTS.exists() or not CUSTOMERS.exists():
        return
    events = read_rows(TRUST_EVENTS)
    customers = read_rows(CUSTOMERS)

    def cell(row: dict[str, str], column: str) -> str:
        value = (row.get(column) or "").strip()
        return "" if value == "None" else value

    # An undercover buyer pretends to be a regular and remembers nothing, which is one of his tells.
    regulars = {name: row for name, row in customers.items() if cell(row, "bIsUndercover") != "True"}
    lines: dict[tuple[str, str, str], list[dict[str, str]]] = defaultdict(list)
    for row in barks:
        lines[(row["Speaker"], row["Situation"], row["Channel"])].append(row)

    def need(speaker: str, situation: str, channel: str, where: str, why: str) -> None:
        if (speaker, situation, channel) not in lines:
            problem(where, f"needs a {speaker} line in DT_Barks with Situation {situation} and Channel {channel}: {why}")

    # What each regular says anyway.
    for name, row in regulars.items():
        where = f"Economy/DT_Customers.csv row {name}"
        for situation, channel in REGULAR_LINES:
            need(name, situation, channel, where, "every regular needs one")
        for situation, channel in LEVEL_LINES:
            for level in TRUST_LEVELS:
                need(name, situation + level, channel, where, "how they sound once their trust has moved")
        if float(cell(row, "AsksForCreditChance") or 0) > 0:
            need(name, "AsksCredit", "Text", where, "AsksForCreditChance is above 0, so they ask")
            need(name, "CreditRefused", "Text", where, "AsksForCreditChance is above 0, so they can be told no")
        sender = cell(row, "ReferredBy")
        if sender:
            need(sender, "Referral", "Text", where, f"{sender} is their ReferredBy, so {sender} says they're coming")

    # What each regular says about each thing they remember.
    used_by: dict[str, set[str]] = defaultdict(set)
    for event, row in events.items():
        where = f"Economy/DT_TrustEvents.csv row {event}"
        need("Player", f"Notebook_{event}", "Note", where, "what the player's notebook says about it")
        for column, channel in (("OrderLine", "Text"), ("DoorLine", "Door")):
            situation = cell(row, column)
            if not situation:
                continue
            used_by[situation].add(event)
            for name, customer in regulars.items():
                if event in CREDIT_EVENTS and float(cell(customer, "AsksForCreditChance") or 0) <= 0:
                    continue
                for level in ("",) + TRUST_LEVELS:
                    need(name, situation + level, channel, where, f"what {name} says while they remember it")

    for row in barks:
        situation = row["Situation"]
        base = next((situation[:-len(level)] for level in TRUST_LEVELS if situation.endswith(level)), situation)
        if base != situation and (row["Speaker"], base, row["Channel"]) not in lines:
            problem(row["_where"], f"needs a plain {base} line too, for when their trust is about where it started")
        said = set(TOKEN.findall(row["Line"]))
        # These texts replace the usual order text, so they have to place the order.
        if row["Speaker"] in regulars and row["Channel"] == "Text" and (base in ("Order", "AsksCredit") or base.startswith("OrderAfter")):
            for token in ("Amount", "Time"):
                if token not in said:
                    problem(row["_where"], f"is an order text, so it needs {{{token}}}")
        for token, known in MEMORY_TOKENS.items():
            if token in said and not (used_by[base] and used_by[base] <= known):
                problem(row["_where"], f"{{{token}}} only works in a line for {', '.join(sorted(known))}, and this one can play for something else")

    # A misspelled memory would mean a scene that never plays.
    for row in scenes:
        for field in ("StartsOn", "OnlyIf"):
            if not row[field].startswith(CUSTOMER):
                continue
            who, _, what = row[field][len(CUSTOMER):].partition(".")
            if who != ANYONE and who not in regulars:
                problem(row["_where"], f"{row[field]} names no regular of DT_Customers, so it never happens")
            kind, _, event = what.partition(".")
            if kind == "Remembers" and event not in events:
                problem(row["_where"], f"{row[field]} names no row of DT_TrustEvents, so it never happens")
            elif kind != "Remembers" and what not in CUSTOMER_MOMENTS:
                problem(row["_where"], f"{row[field]} should end in Remembers.<row of DT_TrustEvents>, {' or '.join(sorted(CUSTOMER_MOMENTS))}")
            if field == "OnlyIf" and who == ANYONE:
                problem(row["_where"], f"{row[field]} is an event, not a flag: use it in StartsOn, or name one regular")


def check_customers(speakers: dict[str, dict[str, str]]) -> None:
    """Every customer in the economy table is a character, with the same name, age and version."""
    if not CUSTOMERS.exists():
        return
    with CUSTOMERS.open(encoding="utf-8", newline="") as f:
        reader = csv.DictReader(f)
        shared = [c for c in ("DisplayName", "Age", "Version") if c in (reader.fieldnames or [])]
        for number, row in enumerate(reader, start=2):
            name = (row.get("Name") or "").strip()
            where = f"Economy/DT_Customers.csv line {number} ({name})"
            if name not in speakers:
                problem(where, "has no row in DT_Characters with the same Name")
                continue
            for column in shared:
                theirs, ours = (row.get(column) or "").strip(), speakers[name][column]
                if theirs != ours:
                    problem(where, f"{column} is {theirs!r} but DT_Characters says {ours!r}; make them match")


def tags_csv(scenes) -> str:
    fired, heard = defaultdict(set), defaultdict(set)
    for row in scenes:
        if row["Event"]:
            fired[row["Event"]].add(row["Scene"])
        for field in ("StartsOn", "OnlyIf"):
            if row[field]:
                heard[row[field]].add(row["Scene"])

    def owner(tag: str) -> str:
        for prefix, text in OWNER_BY_PREFIX:
            if tag.startswith(prefix):
                return text
        return "Game event"

    out = io.StringIO(newline="")
    writer = csv.writer(out, lineterminator="\n")
    writer.writerow(["Name", "Tag", "DevComment"])
    for number, tag in enumerate(sorted(set(fired) | set(heard)), start=1):
        parts = [owner(tag) + "."]
        if fired[tag]:
            parts.append("Fired in " + ", ".join(sorted(fired[tag])) + ".")
        if heard[tag]:
            parts.append("Starts or gates " + ", ".join(sorted(heard[tag])) + ".")
        writer.writerow([f"Tag{number:03d}", tag, " ".join(parts)])
    return out.getvalue()


def md_escape(text: str) -> str:
    return text.replace("*", "\\*").replace("_", "\\_").replace("<", "&lt;")


def script_md(characters, scenes, barks, tokens) -> str:
    out = []
    w = out.append
    w("# Felonious Activity: one-room demo script")
    w("")
    w("*Made by `python3 Tools/story.py build` from the tables in [Data/Story](../../Data/Story/README.md). "
      "Don't edit this file: change the tables and run the build again.*")
    w("")
    w("Every line of dialogue in the one-room demo. **v1** to **v6** say which version of the "
      "[demo plan](../one-room-demo.md) first needs a scene or line. Words in braces, like {Rent}, "
      "are filled in by the game; the list is at the end.")
    w("")
    counts = Counter(row["Version"] for row in scenes)
    bark_counts = Counter(row["Version"] for row in barks)
    w("| Version | Scene lines | Single lines |")
    w("| --- | --- | --- |")
    for v in VERSIONS:
        w(f"| v{v} | {counts.get(str(v), 0)} | {bark_counts.get(str(v), 0)} |")
    w("")

    w("## Cast")
    w("")
    for row in characters:
        age = "" if row["Name"] == "Narrator" else f", {row['Age']}"
        end = "" if row["ContactName"].endswith(".") else "."
        contact = f" Saved in the phone as **{row['ContactName']}**{end}" if row["ContactName"] else ""
        w(f"**{row['DisplayName']}**{age} · v{row['Version']} · `{row['Name']}`  ")
        w(f"{row['Role']}{contact}  ")
        w(f"*{row['Voice']}*")
        w("")

    w("## Scenes")
    w("")
    w("Scenes play once, in order, starting from their first line. **▸** marks a choice the player "
      "picks; **→** jumps to a numbered line. A scene ends where no line follows.")
    w("")
    names = {row["Name"]: row for row in scenes}
    display = {c["Name"]: c["DisplayName"] for c in characters}
    by_scene: dict[str, list] = defaultdict(list)
    order: list[str] = []
    for row in scenes:
        if row["Scene"] not in by_scene:
            order.append(row["Scene"])
        by_scene[row["Scene"]].append(row)

    def short(name: str) -> str:
        return name.rsplit("_", 1)[-1]

    for scene in order:
        rows = by_scene[scene]
        first = rows[0]
        when = []
        if first["Day"]:
            when.append(f"day {first['Day']}+")
        if first["StartsOn"]:
            when.append(f"on `{first['StartsOn']}`")
        if first["OnlyIf"]:
            when.append(f"only if `{first['OnlyIf']}`")
        w(f"### {scene}")
        w("")
        w(f"*v{first['Version']} · {CHANNELS.get(first['Channel'], first['Channel'])}"
          + (" · " + " · ".join(when) if when else "") + "*")
        w("")
        targets = set()
        for i, row in enumerate(rows):
            following = rows[i + 1]["Name"] if i + 1 < len(rows) else ""
            for t in [row["Next"]] + [row[c] for _, c in CHOICES]:
                if t and (t != following or any(row[c] for c, _ in CHOICES)):
                    targets.add(t)
        for i, row in enumerate(rows):
            if row["Note"]:
                w(f"> *{md_escape(row['Note'])}*")
                w("")
            label = f"`{short(row['Name'])}` " if row["Name"] in targets else ""
            who = display.get(row["Speaker"], row["Speaker"])
            w(f"{label}**{who}:** {md_escape(row['Line'])}"
              + (f"  \n<sub>event `{row['Event']}`</sub>" if row["Event"] else ""))
            w("")
            for c, t in CHOICES:
                if row[c]:
                    goes = f"→ `{short(row[t])}`" if row[t] else "→ ends"
                    w(f"- ▸ *{md_escape(row[c])}* {goes}")
            if any(row[c] for c, _ in CHOICES):
                w("")
            following = rows[i + 1]["Name"] if i + 1 < len(rows) else ""
            if row["Next"] and row["Next"] != following:
                w(f"→ `{short(row['Next'])}`")
                w("")
        w("")

    w("## Single lines")
    w("")
    w("Lines the game picks from when a situation comes up, such as an order text or a light bag. "
      "When a situation has several lines, the game picks one at random.")
    w("")
    groups: dict[str, dict[tuple, list]] = defaultdict(lambda: defaultdict(list))
    speaker_order: list[str] = []
    for row in barks:
        if row["Speaker"] not in speaker_order:
            speaker_order.append(row["Speaker"])
        groups[row["Speaker"]][(row["Situation"], row["Channel"], row["Version"])].append(row)
    for speaker in speaker_order:
        w(f"### {display.get(speaker, speaker)}")
        w("")
        for (situation, channel, version), rows in groups[speaker].items():
            note = next((r["Note"] for r in rows if r["Note"]), "")
            w(f"**{situation}** · {CHANNELS.get(channel, channel)} · v{version}"
              + (f"  \n*{md_escape(note)}*" if note else ""))
            w("")
            for row in rows:
                w(f"- {md_escape(row['Line'])}")
            w("")

    w("## Words the game fills in")
    w("")
    for name, row in sorted(tokens.items()):
        w(f"- **{{{name}}}** {row['Meaning']} *From: {row['FilledFrom']}.*")
    w("")
    return "\n".join(out)


def main() -> int:
    mode = sys.argv[1] if len(sys.argv) > 1 else "check"
    if mode not in ("check", "build"):
        print(__doc__)
        return 2
    characters, scenes, barks, tokens = load()
    if not problems:
        check(characters, scenes, barks, tokens)

    if not problems:
        built = {TAGS: tags_csv(scenes), SCRIPT: script_md(characters, scenes, barks, tokens)}
        for path, text in built.items():
            if mode == "build":
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_text(text, encoding="utf-8", newline="\n")
            elif not path.exists() or path.read_text(encoding="utf-8") != text:
                problem(str(path.relative_to(ROOT)), "is out of date; run: python3 Tools/story.py build")

    for line in warnings:
        print(f"  ! {line}")
    if problems:
        for line in problems:
            print(f"  ✗ {line}")
        print(f"\nFound {len(problems)} problem(s) in the dialogue tables.")
        return 1
    lines = len(scenes) + len(barks)
    print(f"  ✓ Dialogue OK: {len({r['Scene'] for r in scenes})} scenes, {lines} lines, {len(characters)} characters."
          + (" Rebuilt the script and the tag table." if mode == "build" else ""))
    return 0


if __name__ == "__main__":
    sys.exit(main())
