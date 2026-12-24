#!/usr/bin/env python3
"""Checks the dialogue tables and rebuilds the files made from them.

The dialogue lives in Data/Story/ as CSV files that Unreal imports as data
tables. This script reads them through the one schema for every table
(TABLES in Tools/check-data.py), checks the rules only dialogue has, and writes:

  docs/story/demo-script.md   the whole script, readable on a phone
  docs/story/caught-script.md  the story after an arrest, stage 2 (Tools/caught_story.py)
  docs/story/rival-script.md  the rival crews, stage 3 and later (Tools/rival_story.py)
  docs/story/crew-script.md    what the people you hire say, Update 2 (Tools/crew_story.py)
  docs/story/radio-script.md  the radio, both stations side by side (Tools/radio.py writes the words)
  docs/story/phone-script.md  the texts and voicemails between the scenes (Tools/phone.py writes the words)
  Data/Story/DT_StoryTags.csv  every event name the dialogue uses, as Gameplay Tags

Usage (works in fish and bash):
  python3 Tools/story.py build   check, then rewrite the files above
  python3 Tools/story.py check   check only; also fails if one of them is out of date
  python3 Tools/story.py early   list what a demo with only versions 1, 2 and 6 takes from version 6

It uses only Python's standard library. GitHub runs "check" on every push.
"""

from __future__ import annotations

import csv
import importlib
import io
import re
import sys
from collections import Counter, defaultdict, deque
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
check_data = importlib.import_module("check-data")
import caught_story  # noqa: E402  (these need the path above)
import crew_story  # noqa: E402
import phone  # noqa: E402
import radio  # noqa: E402
import rival_story  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
CHARACTERS = "Story/DT_Characters.csv"
SCENES = "Story/DT_StoryScenes.csv"
BARKS = "Story/DT_Barks.csv"
TOKENS = "Story/Tokens.csv"
# Owned by the economy tables. Its people must match DT_Characters.
CUSTOMERS = "Economy/DT_Customers.csv"
# Owned by the heat model. Every cause of heat and every response needs its lines,
# so the caught ending can always say what gave the player away.
HEAT_EVENTS = "Heat/DT_HeatEvents.csv"
HEAT_LEVELS = "Heat/DT_HeatLevels.csv"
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
# Owned by the regulars' memory. Every regular needs a line for everything they can remember,
# at every trust level, so none of them ever goes blank or out of character.
TRUST_EVENTS = "Economy/DT_TrustEvents.csv"
# Version 4, "A better grower". Everything a player can grow, buy, spoil or get better at has its lines.
SEEDS = "Economy/DT_Seeds.csv"
GRADES = "Economy/DT_GradePrices.csv"
EQUIPMENT = "Growing/DT_Equipment.csv"
SKILLS = "Progression/DT_Skills.csv"
GROW_PROBLEMS = "Growing/DT_GrowProblems.csv"  # pests, mold and feeding mistakes
READS = (CHARACTERS, SCENES, BARKS, TOKENS, caught_story.CAST, caught_story.SCENES, caught_story.LINES,
         *caught_story.ROWS.values(), *rival_story.READS, *crew_story.READS, CUSTOMERS, HEAT_EVENTS, HEAT_LEVELS, TRUST_EVENTS, SEEDS, GRADES, EQUIPMENT, SKILLS, GROW_PROBLEMS,
         *(table for table in (*radio.READS, *phone.READS) if table != "Story/DT_StoryTags.csv"))  # this script writes that one
# Said for each problem a plant can have: who, the start of the situation, the channel and what it's for.
PROBLEM_LINES = [
    ("Player", "Trouble_", "Thought", "what Ash sees the first time"),
    ("Plumber", "Advice_", "Text", "Plumber's advice"),
    ("GardenClerk", "Advice_", "Text", "Denise's advice"),
    ("Player", "Journal_", "Note", "what the grow journal writes down"),
    ("Narrator", "Summary_Trouble_", "Summary", "the day's plant line"),
]
GROWER_VERSION = 4      # the demo version these lines arrive in
# Fired by a scene that leaves something in the room: Room.Gift.<name>. It needs an Inspect_<name> line.
GIFT = "Room.Gift."
# What may follow PersonalRare_ in a Situation: the moments the game knows (FGame::IsTheMoment in the browser prototype).
MOMENTS = ("RentDay", "LateNight", "RecordPlaying", "OwnHarvest")
# A second version of an Inspect line, for once the room is the player's own (Room.Feels.Home).
HOME = "_Home"
# And a third, for the boxes: after Story.MoveUp.Accepted, until the keys go back.
LEAVING = "_Leaving"
# Version 5 is done when a tester calls the room this unprompted, so no line may say it first.
NEVER_SAID = re.compile(r"\bmy (own )?place\b", re.IGNORECASE)
SCREEN_TEXT = "UI/DT_ScreenText.csv"
# Version 6, "Ready to share". Each of these goes out as Demo.Ending.<name> and has to end on a card,
# whatever the player did, so a stranger always plays to an ending.
ENDINGS = ("MoveUp", "Stayed", "Evicted", "Caught")
ENDING = "Demo.Ending."
ENDING_VERSION = 6
# Version 6 might be built straight after version 2 (docs/proposals/roadmap-order.md). Then nobody from versions
# 3 to 5 exists, and Feature.ShortEnding is on to let in the scenes that stand in for them.
EARLY_VERSION = 2
SHORT_ENDING = "Feature.ShortEnding"
STEAM_PAGE = "Feature.SteamPage"  # off until the page is up, so no ending can count on it
# What OnlyIf can ask that only versions 3 to 5 know: trust, the debt and bought furniture.
LATER_CONDITIONS = ("Customer.", "Debt.", "Room.Upgrades.", "Room.Feels.")
LATER_WORDS = ("debt", "debts", "tuition")  # besides the names of the people who aren't there yet
# How version six's rows are told apart by name, so the check still finds them if the early order gives them Version 2.
ENDING_SCENES = ("MoveUp_", "End_", "Secret_")
ENDING_LINES = ("GoalMoveUp", "Summary_SavingsOnTrack", "Summary_SavingsShort", "Summary_LastDay")
# The other tables whose Version 6 rows come along whole.
EARLY_TABLES = ("Story/DT_Characters.csv", "UI/DT_ScreenText.csv", "UI/DT_Settings.csv", "UI/DT_SettingOptions.csv",
                "Audio/DT_Soundscape.csv", "Progression/DT_TrackedStats.csv", "Progression/DT_Achievements.csv")
TRACKED_STATS = "Progression/DT_TrackedStats.csv"
# The numbers on the end card (docs/design/achievements.md), each a row EndCard_<stat> of DT_ScreenText.
END_CARD = "EndCard_"
END_CARD_STATS = ("DaysInBusiness", "PlantsHarvested", "BagsSold", "CustomersServed",
                  "MoneyEarned", "RentsPaidOnTime", "HighestHeat", "BestGrade")
# What OnlyIf can ask besides an event the dialogue has sent: things another system knows
# (Data/Story/README.md, "How scenes play").
CONDITIONS = ("Cash.", "Customer.", "Debt.", "Feature.", "Room.Grow.", "Room.Upgrades.")
# The endings a situation can have, for a regular whose trust is well below or well above
# where they started. The game tries the ending first and falls back to the plain situation.
TRUST_LEVELS = ("_Wary", "_Loyal")
# The ending for lines only somebody who has been before can say. They join the plain situation from that customer's second knock.
AGAIN = "_Again"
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
    "MemoryMinutes": {"OnTime", "Late", "MissedMeeting", "BroughtLate", "NeverBrought"},
}
CREDIT_EVENTS = {"GaveCredit", "RefusedCredit"}  # only for regulars who ask for credit
TAGS = ROOT / "Data" / "Story" / "DT_StoryTags.csv"
SCRIPT = ROOT / "docs" / "story" / "demo-script.md"
CAUGHT_SCRIPT = ROOT / "docs" / "story" / "caught-script.md"
RIVAL_SCRIPT = ROOT / "docs" / "story" / "rival-script.md"
RADIO_SCRIPT = ROOT / "docs" / "story" / "radio-script.md"
CREW_SCRIPT = ROOT / "docs" / "story" / "crew-script.md"
PHONE_SCRIPT = ROOT / "docs" / "story" / "phone-script.md"

# How the script names each channel. The channels themselves are CAUGHT_CHANNELS in Tools/check-data.py.
CHANNELS = {
    "Text": "phone text",
    "Call": "phone call",
    "Voicemail": "voicemail",
    "Radio": "on the radio",
    "Door": "at the door",
    "Note": "paper note",
    "Inspect": "looking at something",
    "Thought": "a thought, shown as a subtitle",
    "Goal": "goal list",
    "Prompt": "on-screen prompt",
    "Summary": "end-of-day summary",
    "Ending": "end card",
    "Talk": "face to face",
}
STARTS = ("Day", "StartsOn", "OnlyIf")   # on a scene's first row only
CHOICES = (("Choice1", "Choice1Next"), ("Choice2", "Choice2Next"), ("Choice3", "Choice3Next"))
PLAYER_NAME = ""  # the player character's default name; lines must use {PlayerName} instead
TOKEN = re.compile(r"\{([^{}]*)\}")
VERSIONS = range(1, 7)
MAX_CHOICE = 40     # characters: a choice has to fit on a button
MAX_LINE = 240      # characters: longer than this is hard to read in one bubble or subtitle

# Events the dialogue fires that other systems act on. Everything else under
# Story.* is a story flag: it only records that something happened.
OWNER_BY_PREFIX = [
    ("Story.", "Set by the dialogue: a story flag other scenes can check with OnlyIf"),
    ("Order.", "Fired by the dialogue; the order system creates the order"),
    ("Debt.Pay", "Fired by the dialogue; the economy checks the cash and pays the debt"),
    ("Rent.Pay", "Fired by the dialogue; the economy checks the cash and pays the rent"),
    ("Rent.Paid", "Economy: a rent went through"),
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
    ("Room.Gift.", "Fired by the dialogue; the thing appears in the room"),
    ("Room.", "Room and its objects"),
    ("Gear.", "The gear shop: an order placed, or a piece of gear fitted"),
    ("Contact.", "Contacts: when somebody can be met, and what they teach in the dialogue"),
    ("Job.", "Fired by the dialogue; the part-time job starts or stays on offer"),
    ("Cash.", "Cash and the jar"),
    ("Power.", "Power and bills"),
    ("Building.", "Building events"),
    ("Package.", "Package favor"),
    ("Custody.", "After an arrest: Tools/caught_story.py says when"),
    ("Arrest.", "After an arrest: what kind it was"),
    ("Case.Whisper.", "The case file: a sign of the case reaches the player, or a false one"),
    ("Case.Search.Started", "The case file: a search warrant is served"),
    ("Case.Search.Empty", "The case file: a search that ends without an arrest"),
    ("Case.", "The case file: something that is true of it"),
    ("Doreen.", "After an arrest: what she and the player are to each other that night"),
    ("Kai.", "After an arrest: whether he can be asked for a favor"),
    ("Rival.Answer.", "Fired by the dialogue; the rival rules act on it (Tools/rival_story.py)"),
    ("Rival.", "The rival crews: Tools/rival_story.py says when"),
    ("Crew.", "The crew: Tools/crew_story.py says when"),
    ("Feature.", "Switch: on when this feature is built"),
]

problem, problems = check_data.problem, check_data.problems
warnings: list[str] = []


def warn(where: str, message: str) -> None:
    warnings.append(f"{where}: {message}")


def read_rows(table: str) -> list[dict[str, str]]:
    """A table's rows, each with the place a message about it points at."""
    return [{**row, "_where": f"Data/{table}, row {name}"} for name, row in check_data.tables_read[table].rows.items()]


def check_text(row: dict[str, str], field: str, tokens: dict[str, dict[str, str]], used: Counter) -> None:
    value = row[field]
    for name in TOKEN.findall(value):
        used[name] += 1
        if name not in tokens:
            problem(f"{row['_where']}, {field}", f"{{{name}}} is not in Tokens.csv. {check_data.pick(name, list(tokens))}")
    if value.count("{") != value.count("}"):
        problem(f"{row['_where']}, {field}", "has a { without its }, or the other way round.")
    if any(ord(ch) > 0xFFFF for ch in value):
        warn(row["_where"], "has an emoji or symbol the game font may not draw")
    if "  " in value:
        warn(row["_where"], f"double space in {field}")
    if PLAYER_NAME and re.search(rf"\b{re.escape(PLAYER_NAME)}\b", value, re.IGNORECASE):
        problem(f"{row['_where']}, {field}", f"write {{PlayerName}}, not {PLAYER_NAME}, so a player who renames the character still fits the line")


def load() -> tuple[list, list, list, dict]:
    """Reads every table and keeps the problems of the ones used here, so a mistake elsewhere can wait for check-data.py."""
    check_data.check_cells(check_data.read_tables())
    problems[:] = [found for found in problems if found.file.removeprefix("Data/") in READS]
    if problems:
        return [], [], [], {}
    return read_rows(CHARACTERS), read_rows(SCENES), read_rows(BARKS), {row["Token"]: row for row in read_rows(TOKENS)}


def check_scene_shape(scenes, tokens, used_tokens: Counter, same=("Version",)) -> dict[str, list[dict[str, str]]]:
    """The rules every table of scenes has: how rows link up, start and end. Gives back the rows of each scene, in order."""
    # Rows of one scene sit together, and the first row says how it starts.
    by_scene: dict[str, list[dict[str, str]]] = defaultdict(list)
    order: list[str] = []
    for row in scenes:
        if row["Scene"] in by_scene and order[-1] != row["Scene"]:
            problem(f"{row['_where']}, Scene", f"rows of scene {row['Scene']} must sit together")
        if row["Scene"] not in by_scene:
            order.append(row["Scene"])
        by_scene[row["Scene"]].append(row)

    names = {row["Name"]: row for row in scenes}
    for scene in order:
        rows = by_scene[scene]
        first = rows[0]
        if not first["StartsOn"] and first["Channel"] not in ("Note",):
            warn(first["_where"], "scene has no StartsOn, so a prop or another system has to start it by name")
        for row in rows[1:]:
            for field in STARTS:
                if field not in row:
                    continue
                if row[field]:
                    problem(f"{row['_where']}, {field}", "belongs on the scene's first row only. Leave it empty here.")
        for field in same:
            if len({row[field] for row in rows}) > 1:
                problem(f"{first['_where']}, {field}", f"every row of a scene needs the same {field}.")

        for row in rows:
            if len(row["Line"]) > MAX_LINE:
                warn(row["_where"], f"line is {len(row['Line'])} characters; over {MAX_LINE} is hard to read")
            check_text(row, "Line", tokens, used_tokens)

            has_choice = False
            for label, target in CHOICES:
                if row[label]:
                    has_choice = True
                    check_text(row, label, tokens, used_tokens)
                    if len(row[label]) > MAX_CHOICE:
                        problem(f"{row['_where']}, {label}", f"is {len(row[label])} characters; a choice must fit in {MAX_CHOICE}.")
                elif row[target]:
                    problem(f"{row['_where']}, {target}", f"is set but {label} is empty. Write the choice, or leave both empty.")
            if row["Choice2"] and not row["Choice1"] or row["Choice3"] and not row["Choice2"]:
                problem(row["_where"], "fill choices in order: Choice1, then Choice2, then Choice3")
            if has_choice and row["Next"]:
                problem(f"{row['_where']}, Next", "a row with choices can't also have Next: each choice says where it goes. Leave it empty.")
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

        # And the scene should be able to end from every row.
        ends, more = set(), True
        while more:
            more = False
            for row in rows:
                ways = [row[target] for label, target in CHOICES if row[label]] or [row["Next"]]
                if row["Name"] not in ends and any(not way or way in ends or way not in names for way in ways):
                    ends.add(row["Name"])
                    more = True
        for row in rows:
            if row["Name"] not in ends:
                problem(row["_where"], "goes round in a circle, so its scene never ends")
    return by_scene


def check(characters, scenes, barks, tokens) -> None:
    global PLAYER_NAME
    PLAYER_NAME = next((row["DisplayName"] for row in characters if row["Name"] == "Player"), "")
    speakers = {row["Name"]: row for row in characters}
    for row in characters:
        if row["Name"] != "Narrator" and not row["Age"]:
            problem(f"{row['_where']}, Age", "is empty. Put their age, 18 or more: every character is an adult (content rule 5).")

    used_tokens: Counter = Counter()

    by_scene = check_scene_shape(scenes, tokens, used_tokens)
    caught, caught_lines = read_rows(caught_story.SCENES), read_rows(caught_story.LINES)
    caught_by_scene = check_scene_shape(caught, tokens, used_tokens, same=caught_story.SAME)
    crew, crew_lines = read_rows(crew_story.SCENES), read_rows(crew_story.LINES)
    crew_by_scene = check_scene_shape(crew, tokens, used_tokens, same=crew_story.SAME)

    rivals, rival_lines = read_rows(rival_story.SCENES), read_rows(rival_story.LINES)
    rivals_by_scene = check_scene_shape(rivals, tokens, used_tokens, same=rival_story.SAME)

    for row in [*barks, *caught_lines, *rival_lines, *crew_lines]:
        if len(row["Line"]) > MAX_LINE:
            warn(row["_where"], f"line is {len(row['Line'])} characters; over {MAX_LINE} is hard to read")
        check_text(row, "Line", tokens, used_tokens)

    for name in tokens:
        if name not in used_tokens:
            warn(f"Tokens.csv {name}", "isn't used by any line")

    check_customers(speakers)
    check_heat(scenes, barks)
    check_memory(scenes, barks)
    check_grower(barks)
    check_personal(barks)
    check_room(scenes, barks)
    check_endings(speakers, by_scene, barks)
    caught_story.check(caught_by_scene, caught_lines, always_sent)
    crew_story.check(crew_by_scene, crew_lines, always_sent)
    if not problems:
        rival_story.check(rivals_by_scene, rival_lines, always_sent)
    check_never_said([*caught, *caught_lines, *crew, *crew_lines, *rivals, *rival_lines])


def check_grower(barks) -> None:
    """Version 4: every strain, grade, piece of gear, skill and thing that goes wrong with a plant has its lines."""
    lines = {(row["Speaker"], row["Situation"], row["Channel"]) for row in barks}
    tables = check_data.tables_read

    def need(speaker: str, situation: str, channel: str, where: str, why: str) -> None:
        if (speaker, situation, channel) not in lines:
            problem(where, f"needs a {speaker} line in DT_Barks with Situation {situation} and Channel {channel}: {why}")

    def rows_since(table: str, first: int, last: int = GROWER_VERSION):
        """Rows that arrive in versions first to last of the demo, which leaves out the 0 of later stages."""
        return {name: row for name, row in tables[table].rows.items() if first <= int(row["Version"]) <= last}

    for name, row in rows_since(SEEDS, 1).items():
        where = f"Data/{SEEDS}, row {name}"
        # Version one's only packet has the plain situation (docs/ui/screen-text.md).
        need("Player", "Inspect_SeedPacket" + ("" if row["Version"] == "1" else f"_{name}"), "Inspect", where, "looking at the packet")
        need("Player", f"Journal_Strain_{name}", "Note", where, "its page in the grow journal")
    for name in rows_since(GRADES, 1):
        need("Player", f"Graded_{name}", "Thought", f"Data/{GRADES}, row {name}", "the first harvest of this grade")
    for name, row in rows_since(EQUIPMENT, GROWER_VERSION).items():
        where = f"Data/{EQUIPMENT}, row {name}"
        need("Player", f"Inspect_{name}", "Inspect", where, "looking at it")
        if row["SoldBy"] == "Online":
            need("GardenClerk", f"Sells_{name}", "Text", where, "what Denise says when it's ordered")
    for name in rows_since(SKILLS, 1):
        need("Player", f"SkillUp_{name}", "Thought", f"Data/{SKILLS}, row {name}", "the skill went up a level")
    for name, row in tables[CUSTOMERS].rows.items():
        if row["bIsUndercover"] == "True":
            continue
        where = f"Data/{CUSTOMERS}, row {name}"
        for situation, why in (("HighQuality", "after a great bag"), ("LowQuality", "after a weak one"), ("NewProduct", "you sell a second product")):
            need(name, situation, "Text", where, why)
        if row["PreferredScent"] != "Any":
            need(name, "RightScent", "Text", where, f"{row['PreferredScent']} is their PreferredScent, and this line is how a player finds out")

    # Every problem a plant can have needs all five kinds of line, and a line about a problem that isn't in the table never plays.
    problems = tables[GROW_PROBLEMS].rows
    for name in problems:
        for speaker, start, channel, why in PROBLEM_LINES:
            need(speaker, start + name, channel, f"Data/{GROW_PROBLEMS}, row {name}", why)
    # Whoever says it and on whatever channel: a made-up problem is often on the wrong one too. The grow journal is left
    # out, because it has pages about other things as well.
    starts = {start for _, start, _, _ in PROBLEM_LINES} - {"Journal_"}  # a set, so "Advice_" is tried once
    for row in barks:
        for start in starts:
            if row["Situation"].startswith(start) and row["Situation"][len(start):] not in problems:
                problem(row["_where"], f"{row['Situation']} names no row of DT_GrowProblems, so it never plays")


def check_personal(barks) -> None:
    """What a regular tells about themselves: said once each at the door, a Personal row in the table's order."""
    for row in barks:
        situation = row["Situation"]
        if not situation.startswith("Personal"):
            continue
        if row["Channel"] != "Door":
            problem(f"{row['_where']}, Channel", f"a {situation} line is said at the door, so it has to be Door")
        if situation != "Personal" and situation.removeprefix("PersonalRare_") not in MOMENTS:
            problem(f"{row['_where']}, Situation", f"has to be Personal, or PersonalRare_ and the moment it waits for, or it never plays: {', '.join(MOMENTS)}")


def check_room(scenes, barks) -> None:
    """Version 5: what people leave in the room can be looked at. The radio's rules are check_radio() in check-data.py."""
    situations = {(row["Speaker"], row["Situation"]) for row in barks}
    looks = {row["Situation"] for row in barks if row["Speaker"] == "Player" and row["Channel"] == "Inspect"}
    for row in scenes:
        if row["Event"].startswith(GIFT):
            thing = row["Event"][len(GIFT):]
            for situation in (f"Inspect_{thing}", f"Inspect_{thing}{LEAVING}"):
                if situation not in looks:
                    problem(row["_where"], f"leaves {thing} in the room, so DT_Barks needs a Player line with Situation {situation} and Channel Inspect")
    for row in barks:
        situation = row["Situation"]
        for ending, before in ((HOME, "the room is the player's own"), (LEAVING, "the player moves out")):
            if situation.startswith("Inspect_") and situation.endswith(ending) and (row["Speaker"], situation[:-len(ending)]) not in situations:
                problem(row["_where"], f"needs a plain {situation[:-len(ending)]} line too, for before {before}")
    check_never_said([*scenes, *barks])
    for name, row in check_data.tables_read[SCREEN_TEXT].rows.items():
        if NEVER_SAID.search(row["Text"]):
            problem(f"Data/{SCREEN_TEXT}, row {name}", "says \"my place\", which the game never does before the player")

    # A flag that nothing sets, or that a later version sets, is a scene that never plays.
    first_sent = {}  # each event the dialogue sends, and the first demo version that sends it
    for row in scenes:
        if row["Event"]:
            first_sent[row["Event"]] = min(int(row["Version"]), first_sent.get(row["Event"], int(row["Version"])))
    for row in scenes:
        for field in ("StartsOn", "OnlyIf"):
            tag = row[field]
            if not tag:
                continue
            where = f"{row['_where']}, {field}"
            if tag in first_sent:
                if first_sent[tag] > int(row["Version"]):
                    problem(where, f"{tag} is first sent in version {first_sent[tag]}, and this line is for version {row['Version']}")
            elif tag.startswith("Story."):
                problem(where, f"no line of dialogue sends {tag}, so this never plays")
            elif field == "OnlyIf" and not tag.startswith(CONDITIONS):
                problem(where, f"nothing sets {tag}, so this never plays. It has to be an event the dialogue sends, or start with one of {', '.join(CONDITIONS)}")


def check_never_said(rows) -> None:
    for row in rows:
        if NEVER_SAID.search(row["Line"]) or any(NEVER_SAID.search(row.get(label, "")) for label, _ in CHOICES):
            problem(row["_where"], "says \"my place\". Version five's test is whether a player says that unprompted, so the game never does")


def scenes_of(cast: str, by_scene, speakers) -> dict[str, list[dict[str, str]]]:
    """The scenes that can play in the "full" demo, or in the "early" one that has only versions 1, 2 and 6."""
    if cast == "full":
        return {name: rows for name, rows in by_scene.items() if rows[0]["OnlyIf"] != SHORT_ENDING}

    there = (*range(1, EARLY_VERSION + 1), ENDING_VERSION)
    kept = {name: rows for name, rows in by_scene.items()
            if int(rows[0]["Version"]) in there and all(int(speakers[row["Speaker"]]["Version"]) in there for row in rows)}
    sent_at_all = {row["Event"] for rows in by_scene.values() for row in rows}

    def can_happen(tag: str, sent: set[str]) -> bool:
        if not tag or tag in sent or tag in (SHORT_ENDING, STEAM_PAGE):
            return True
        return tag not in sent_at_all and not tag.startswith(("Feature.", *LATER_CONDITIONS))

    while True:  # dropping a scene can take away the flag another one waits for
        sent = {row["Event"] for rows in kept.values() for row in rows}
        left = {name: rows for name, rows in kept.items() if can_happen(rows[0]["StartsOn"], sent) and can_happen(rows[0]["OnlyIf"], sent)}
        if len(left) == len(kept):
            return kept
        kept = left


def always_sent(rows: list[dict[str, str]]) -> set[str]:
    """The events a scene sends whichever choices the player makes."""
    by_name = {row["Name"]: row for row in rows}

    def from_here(name: str, seen: frozenset) -> set[str] | None:
        if name in seen:
            return None  # a loop back: the way out of it decides
        row = by_name[name]
        ways = [row[target] for label, target in CHOICES if row[label]] or [row["Next"]]
        found = [from_here(way, seen | {name}) if way else set() for way in ways]
        found = [events for events in found if events is not None]
        return ({row["Event"]} - {""}) | (set.intersection(*found) if found else set())

    return from_here(rows[0]["Name"], frozenset()) or set()


def early_lines(barks) -> list[dict[str, str]]:
    """The single lines a demo with only versions 1, 2 and 6 takes from version 6."""
    plain = {row["Situation"] for row in barks if row["Speaker"] == "Player" and int(row["Version"]) <= EARLY_VERSION}
    return [row for row in barks if row["Situation"] in ENDING_LINES
            or row["Situation"].endswith(LEAVING) and row["Situation"].removesuffix(LEAVING) in plain]


def check_endings(speakers, by_scene, barks) -> None:
    """Version 6: every ending reaches one card, last, whatever the player did and whichever versions are in the build."""
    said_already = set()  # so a problem both demos have is only told once

    def once(where: str, message: str) -> None:
        if (where, message) not in said_already:
            said_already.add((where, message))
            problem(where, message)

    for cast, build in (("full", "the full demo"), ("early", f"a demo with only versions 1, {EARLY_VERSION} and {ENDING_VERSION}")):
        there = scenes_of(cast, by_scene, speakers)

        def certain(rows) -> bool:
            """Plays for everybody: nothing that depends on how the run went, or on the Steam page."""
            only = rows[0]["OnlyIf"]
            return not only or only.startswith("Feature.") and only != STEAM_PAGE

        for ending in ENDINGS:
            # Everything that could play, in order: scenes that share an event play in the table's order.
            events, sure, playing, sender = [ENDING + ending], {ENDING + ending}, [], {}
            for event in events:
                for name, rows in there.items():
                    first = rows[0]
                    if first["StartsOn"] != event:
                        continue
                    playing.append(rows)
                    if first["Day"]:
                        once(f"{first['_where']}, Day", "is set, and an ending can come on any day. Leave it empty, or this scene might never play")
                    if event in sure and certain(rows):
                        sure |= always_sent(rows)
                    for new in dict.fromkeys(row["Event"] for row in rows if row["Event"]):
                        if new.startswith(ENDING):
                            once(first["_where"], f"sends {new} in the middle of the {ending} ending, so one run would get two endings")
                        elif new in sender:
                            once(first["_where"], f"sends {new}, and so does {sender[new]}. In {build} both can play, so what follows would start twice")
                        else:
                            sender[new] = name
                            events.append(new)

            cards = [rows for rows in playing if rows[0]["Channel"] == "Ending" and rows[0]["OnlyIf"] != STEAM_PAGE]
            if not any(certain(rows) and rows[0]["StartsOn"] in sure for rows in cards):
                problem(f"Data/{SCENES}", f"In {build}, {ENDING}{ending} doesn't always reach an end card. Every player needs one, whatever they chose, "
                                          "so follow it scene by scene from there to a scene with Channel Ending and no OnlyIf")
            for rows in cards[1:]:
                once(rows[0]["_where"], f"is a second end card for the {ending} ending. {cards[0][0]['Scene']} is the first, and a run gets one")
            if cards:
                for rows in playing[next(i for i, rows in enumerate(playing) if rows is cards[0]) + 1:]:
                    if rows[0]["Channel"] != "Ending":
                        once(rows[0]["_where"], f"plays after {cards[0][0]['Scene']}, and nothing follows the card. Move it above the card in the table")

        if cast == "early":
            absent = [row["DisplayName"] for row in speakers.values() if EARLY_VERSION < int(row["Version"]) < ENDING_VERSION]
            missing = re.compile(r"\b(" + "|".join(map(re.escape, (*absent, *LATER_WORDS))) + r")\b", re.IGNORECASE)
            endings = [row for name, rows in there.items() if name.startswith(ENDING_SCENES) for row in rows]
            for row in endings + early_lines(barks):
                said = missing.search(" ".join(row.get(field, "") for field in ("Line", *(label for label, _ in CHOICES))))
                if said:
                    problem(row["_where"], f'says "{said.group()}", and this line also plays in {build}, where nobody has heard of that. '
                                           f"Write around it, or give that demo its own scene with OnlyIf {SHORT_ENDING}")

    # The numbers on the end card.
    screens, stats = check_data.tables_read[SCREEN_TEXT].rows, check_data.tables_read[TRACKED_STATS].rows
    for stat in END_CARD_STATS:
        if END_CARD + stat not in screens:
            problem(f"Data/{SCREEN_TEXT}", f"has no row {END_CARD}{stat}. The end card shows it (docs/design/achievements.md)")
    for name, row in screens.items():
        stat = name.removeprefix(END_CARD)
        if stat != name and "{" in row["Text"]:
            if stat not in stats:
                problem(f"Data/{SCREEN_TEXT}, row {name}", f"names no row of DT_TrackedStats, so there's no number to show. {check_data.pick(stat, list(stats))}")
            elif stat not in END_CARD_STATS:
                problem(f"Data/{SCREEN_TEXT}, row {name}", "isn't one of the end card's eight (END_CARD_STATS in Tools/story.py). Bags sold to Mitch never go on it: they'd say who he is")


def check_heat(scenes, barks) -> None:
    """Every cause of heat and every heat response has the lines that explain it to the player."""
    lines = {(row["Speaker"], row["Situation"], row["Channel"]) for row in barks}

    def need(speaker: str, situation: str, channel: str, where: str, why: str) -> None:
        if (speaker, situation, channel) not in lines:
            problem(where, f"needs a {speaker} line in DT_Barks with Situation {situation} and Channel {channel}: {why}")

    events = check_data.tables_read[HEAT_EVENTS].rows
    for name, row in events.items():
        where = f"Data/{HEAT_EVENTS}, row {name}"
        need("Narrator", f"GaveAway_{name}", "Ending", where, "the caught ending's line for this cause")
        need("Deputy", f"CallAbout_{name}", "Door", where, "what Coombs says the call was about")
        if row["NoticedBy"] == "Neighbor":
            for channel in ("Door", "Note"):
                need("Doreen", f"Comment_{name}", channel, where, "Doreen's comment when this is what she noticed most")
    for row in scenes:
        for field in ("StartsOn", "OnlyIf"):
            if row[field].startswith(HEAT_NOTICED) and row[field][len(HEAT_NOTICED):] not in events:
                problem(f"{row['_where']}, {field}", f"{row[field]} names no row of DT_HeatEvents, so it never happens.")

    started = {row["StartsOn"] for row in scenes if row["StartsOn"]}
    for row in read_rows(HEAT_LEVELS):
        response, where = row["ResponseEvent"], row["_where"]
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
    events, customers = check_data.tables_read[TRUST_EVENTS].rows, check_data.tables_read[CUSTOMERS].rows

    def cell(row: dict[str, str], column: str) -> str:
        return "" if row[column] == "None" else row[column]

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
        where = f"Data/{CUSTOMERS}, row {name}"
        for situation, channel in REGULAR_LINES:
            need(name, situation, channel, where, "every regular needs one")
        for situation, channel in LEVEL_LINES:
            for level in TRUST_LEVELS:
                need(name, situation + level, channel, where, "how they sound once their trust has moved")
        if float(row["AsksForCreditChance"]) > 0:
            need(name, "AsksCredit", "Text", where, "AsksForCreditChance is above 0, so they ask")
            need(name, "CreditRefused", "Text", where, "AsksForCreditChance is above 0, so they can be told no")
        sender = cell(row, "ReferredBy")
        if sender:
            need(sender, "Referral", "Text", where, f"{sender} is their ReferredBy, so {sender} says they're coming")

    # What each regular says about each thing they remember.
    used_by: dict[str, set[str]] = defaultdict(set)
    for event, row in events.items():
        where = f"Data/{TRUST_EVENTS}, row {event}"
        need("Player", f"Notebook_{event}", "Note", where, "what the player's notebook says about it")
        for column, channel in (("OrderLine", "Text"), ("DoorLine", "Door")):
            situation = cell(row, column)
            if not situation:
                continue
            used_by[situation].add(event)
            for name, customer in regulars.items():
                if event in CREDIT_EVENTS and float(customer["AsksForCreditChance"]) <= 0:
                    continue
                for level in ("",) + TRUST_LEVELS:
                    need(name, situation + level, channel, where, f"what {name} says while they remember it")

    for row in barks:
        situation = row["Situation"]
        base = next((situation[:-len(level)] for level in TRUST_LEVELS if situation.endswith(level)), situation)
        if base != situation and (row["Speaker"], base, row["Channel"]) not in lines:
            problem(row["_where"], f"needs a plain {base} line too, for when their trust is about where it started")
        first = situation.removesuffix(AGAIN)
        if first != situation and (row["Speaker"], first, row["Channel"]) not in lines:
            problem(row["_where"], f"needs a plain {first} line too, for their first visit")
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
    for row in read_rows(CUSTOMERS):
        name, where = row["Name"], row["_where"]
        if name not in speakers:
            problem(where, "has no row in DT_Characters with the same Name.")
            continue
        for column in ("DisplayName", "Age", "Version"):
            if row[column] != speakers[name][column]:
                problem(f"{where}, {column}", f'is "{row[column]}", but DT_Characters says "{speakers[name][column]}". Make them match.')


def tags_csv(scenes) -> str:
    fired, heard = defaultdict(set), defaultdict(set)
    for row in scenes:
        if row["Event"]:
            fired[row["Event"]].add(row["Scene"])
        for field in ("StartsOn", "OnlyIf", "Unless"):
            if row.get(field):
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


def scene_md(rows, display: dict[str, str]) -> list[str]:
    """One scene's lines, choices and jumps, for a script."""
    out = []
    w = out.append

    def short(name: str) -> str:
        return name.rsplit("_", 1)[-1]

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
    return out


def tokens_in(rows) -> set[str]:
    return {name for row in rows for field in ("Line", *(label for label, _ in CHOICES)) for name in TOKEN.findall(row.get(field, ""))}


def script_md(characters, scenes, barks, tokens) -> str:
    out = []
    w = out.append
    w("# Felonious Activity: one-room demo script")
    w("")
    w("*Made by `python3 Tools/story.py build` from the tables in [Data/Story](../../Data/Story/README.md). "
      "Don't edit this file: change the tables and run the build again.*")
    w("")
    w("Every line of dialogue in the one-room demo. **v1** to **v6** say which version of the "
      "[demo plan](../demo/one-room-demo.md) first needs a scene or line. Words in braces, like {Rent}, "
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
    display = {c["Name"]: c["DisplayName"] for c in characters}
    by_scene: dict[str, list] = defaultdict(list)
    order: list[str] = []
    for row in scenes:
        if row["Scene"] not in by_scene:
            order.append(row["Scene"])
        by_scene[row["Scene"]].append(row)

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
        out.extend(scene_md(rows, display))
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
    later = tokens_in([row for table in (caught_story.SCENES, caught_story.LINES, rival_story.SCENES, rival_story.LINES, crew_story.SCENES, crew_story.LINES) for row in read_rows(table)])
    later -= tokens_in([*scenes, *barks])
    for name, row in sorted(tokens.items()):
        if name in later:
            continue    # that's in the later story's own script
        w(f"- **{{{name}}}** {row['Meaning']} *From: {row['FilledFrom']}.*")
    w("")
    return "\n".join(out)


def main() -> int:
    mode = sys.argv[1] if len(sys.argv) > 1 else "check"
    if mode not in ("check", "build", "early"):
        print(__doc__)
        return 2
    characters, scenes, barks, tokens = load()
    if not problems:
        check(characters, scenes, barks, tokens)
        check_data.check_radio_lines(lambda table: check_data.tables_read[table].rows)

    if mode == "early" and not problems:
        by_scene = defaultdict(list)
        for row in scenes:
            by_scene[row["Scene"]].append(row)
        early = scenes_of("early", by_scene, {row["Name"]: row for row in characters})
        tables = check_data.tables_read
        later_regulars = set(tables["Economy/DT_Customers.csv"].rows)   # the ones who come after the demo's fortnight, so not with its ending
        later_stats = {END_CARD + stat for stat, row in tables[TRACKED_STATS].rows.items() if EARLY_VERSION < int(row["Version"]) < ENDING_VERSION}
        for table, names in ((SCENES, [name for name in early if name.startswith(ENDING_SCENES)]),
                             (BARKS, [row["_where"].rpartition(" ")[2] for row in early_lines(barks)]),
                             *((table, [name for name, row in tables[table].rows.items() if row["Version"] == str(ENDING_VERSION) and name not in later_stats | later_regulars])
                               for table in EARLY_TABLES)):
            print(f"Data/{table}: " + " ".join(names))
        return 0

    if not problems:
        caught, rivals, crew = (read_rows(module.SCENES) for module in (caught_story, rival_story, crew_story))
        caught_by_scene, rivals_by_scene, crew_by_scene = defaultdict(list), defaultdict(list), defaultdict(list)
        for rows, by_scene in ((caught, caught_by_scene), (rivals, rivals_by_scene), (crew, crew_by_scene)):
            for row in rows:
                by_scene[row["Scene"]].append(row)
        built = {TAGS: tags_csv([*scenes, *caught, *rivals, *crew]), SCRIPT: script_md(characters, scenes, barks, tokens),
                 CAUGHT_SCRIPT: caught_story.script_md(caught_by_scene, read_rows(caught_story.LINES), tokens, sys.modules[__name__]),
                 RIVAL_SCRIPT: rival_story.script_md(rivals_by_scene, read_rows(rival_story.LINES), tokens, sys.modules[__name__], always_sent),
                 CREW_SCRIPT: crew_story.script_md(crew_by_scene, read_rows(crew_story.LINES), sys.modules[__name__]),
                 RADIO_SCRIPT: radio.script_md(), PHONE_SCRIPT: phone.script_md()}
        for path, text in built.items():
            if mode == "build":
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_text(text, encoding="utf-8", newline="\n")
            elif not path.exists() or path.read_text(encoding="utf-8") != text:
                problem(str(path.relative_to(ROOT)), "is out of date; run: python3 Tools/story.py build")

    for line in warnings:
        print(f"  ! {line}")
    if problems:
        check_data.print_problems(problems)
        print(f"\nFound {len(problems)} problem{'s' if len(problems) > 1 else ''} in the dialogue tables.")
        return 1
    lines = len(scenes) + len(barks)
    print(f"  ✓ Dialogue OK: {len({r['Scene'] for r in scenes})} scenes, {lines} lines, {len(characters)} characters.")
    print(f"  ✓ Being caught: {len(caught_by_scene)} scenes, {len(caught) + len(read_rows(caught_story.LINES))} lines, "
          f"{len(read_rows(caught_story.CAST))} more characters.")
    print(f"  ✓ The rival crews: {len(rivals_by_scene)} scenes, {len(rivals) + len(read_rows(rival_story.LINES))} lines, "
          f"{len(read_rows(rival_story.CAST))} more characters.")
    print(f"  ✓ The crew: {len(crew_by_scene)} scenes, {len(crew) + len(read_rows(crew_story.LINES))} lines, {len(read_rows(crew_story.CAST))} voices."
          + (" Rebuilt the scripts and the tag table." if mode == "build" else ""))
    return 0


if __name__ == "__main__":
    sys.exit(main())
