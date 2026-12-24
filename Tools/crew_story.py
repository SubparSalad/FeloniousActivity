"""What the crew says (Update 2): its rules, and the script made from its tables.

The people a player can hire are rows of Data/Crew/DT_CrewHires.csv. What they say is in four tables of Data/Story:
DT_CrewCast (a voice each), DT_CrewScenes (being hired, and a favor), DT_CrewLines (everything else) and DT_CrewNames
(names for the people the spare voices speak for). The story is docs/story/crew-story.md, and the rules it is told over are docs/design/crew.md.

There is nothing to run here: "python3 Tools/story.py check" and "build" call this file, and build writes
docs/story/crew-script.md.
"""

from __future__ import annotations

import importlib
import re
import sys
from collections import defaultdict
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
check_data = importlib.import_module("check-data")
problem = check_data.problem

CAST, SCENES, LINES, NAMES = check_data.CREW_CAST, check_data.CREW_SCENES, check_data.CREW_LINES, check_data.CREW_NAMES
HIRES, ROLES, MISTAKES, RULES = (f"Crew/DT_Crew{part}.csv" for part in ("Hires", "Roles", "Mistakes", "Rules"))
PEOPLE = "Story/DT_Characters.csv"
READS = (CAST, SCENES, LINES, NAMES, HIRES, ROLES, MISTAKES, RULES)
SAME = ("Release", "bOnce")     # what every row of one scene has in common

MEET, FAVOR = "Crew.Meet.", "Crew.Favor."       # and then a voice
HIRED, HELPED = "Crew.Hire.Yes", "Crew.Favor.Done"
ANSWERS = {
    HIRED: "the player pays the week up front: `Hire`",
    HELPED: "the player helps with something that isn't work: `HelpOut`",
}

# Every situation, the channel it's said on, and when the game says it. PEOPLE_SAY is in the order the script prints.
SITUATIONS = {
    "FirstShift": ("Text", "their first shift is done, with no mistake in it"),
    "GoodShift": ("Text", "a later shift with work in it and no mistake, now and then"),
    "GoodShift_Warm": ("Text", "the same, once they think more of the player than on the first day"),
    "GoodShift_Cold": ("Text", "the same, once they think less. It's said once, and then they stop writing about good shifts until it's mended"),
    "NoShow": ("Text", "a shift they missed"),
    "AsksRaise": ("Text", "payday, and their wage is under what they're worth"),
    "AsksRaise_Cold": ("Text", "the same, once they think less of the player"),
    "RaiseGiven": ("Text", "the player pays what they asked"),
    "PayCut": ("Text", "the player lowers their wage, by any amount"),
    "PayLate": ("Text", "the day after payday has gone by too, and they're still owed"),
    "PaidLate": ("Text", "everything late is paid"),
    "Guilty": ("Talk", "the player says they took some, and they did"),
    "Innocent": ("Talk", "the player says they took some, and they didn't"),
    "Arrested": ("Call", "police have them. It's their call from the station"),
    "BailedOut": ("Text", "the player paid the bail"),
    "LawyerSent": ("Text", "they were held to the end, with a lawyer the player paid for"),
    "LeftInside": ("Text", "they were held to the end, and nobody did anything"),
    "OutEarly": ("Text", "they're out before the end, and nobody says why. It's this line whether they talked or were only lucky"),
    "TurnedDownOffer": ("Text", "a rival offered them more, and they said no (OfferFromRival gives OutLeaves False)"),
    "Quit": ("Text", "they leave because they've had enough"),
    "Scared": ("Text", "they leave because there are too many police about"),
    "Poached": ("Text", "they leave for a rival's offer"),
    "Fired": ("Talk", "the player lets them go with less than a week's pay, or with wages still owed"),
    "Fired_Paid": ("Talk", "the player lets them go with a week's pay and nothing owed"),
    "CaughtLeft": ("Text", "the player was caught, and they leave"),
    "CaughtStayed": ("Text", "the player was caught, and they stay"),
    "Promoted": ("Talk", "the player makes them the manager"),
    "GoodShift_Manager": ("Text", "a good shift as the manager, whatever their old job was. A manager who has gone cold says nothing about it"),
}
MISTAKE = "Mistake_"            # and then a row of DT_CrewMistakes: their own words for it, under the summary's line
SPARE_MISTAKE = "Mistake"       # a spare voice can have any job, so it has one line for all of them
WRITES_NOTES = {"Doreen"}       # their texts are notes on paper
BY_PHONE = {"GardenHand"}       # their favor is a call
# Never said by an undercover officer: the rules don't let any of it happen to one.
OFFICER_NEVER = {"GoodShift_Warm", "GoodShift_Cold", "AsksRaise_Cold", "NoShow", "Guilty", "Quit", "Scared", "Poached", "CaughtLeft"}
SPARE_NEVER = {"GoodShift_Warm", "AsksRaise_Cold"}
ONE_FOR_BOTH = "OutEarly"       # an informant and somebody who was only lucky come home with the same words
GOOD_SHIFTS = 3                 # lines for an ordinary good shift, so nobody repeats themselves in a month
SPARE_GOOD_SHIFTS = 2
FAVORS = ("Kai", "Lenny", "Doreen", "Wren", "StreetHand", "TrimHand", "GardenHand")

# A number that only exists at one moment: the token, and the situations (or the start of a scene's event) that have it.
MOMENT_TOKENS = {
    "UpFront": {MEET},
    "Raise": {"AsksRaise", "AsksRaise_Cold"},
    "WagesOwed": {"PayLate"},
    "CrewBail": {"Arrested"},
}
SHIFT_TOKEN = "CameBack"        # what a trimmer's shift handed back, in grams: no other job has it

# A habit in how somebody writes, and the moment it goes is how the player finds out. Plain lines have to have it, and the
# cold ones must not. `what` says it in words for whoever broke it.
HABITS = {
    "Kai": (r"[^.]$", "no full stop at the end"),
    "Lenny": (r" - Lenny$", 'signed "- Lenny"'),
    "Doreen": (r"^4B\. .* - D\.$", 'starts with "4B." and ends "- D."'),
    "Wren": (r"^Hi[.,!]", "starts with Hi"),
    "Tobes": (r"\?", "a question in it"),
    "Mitch": (r"!!.*!!", "small letters, with !! at least twice"),
    "StreetHand": (r"\d", "a number, in digits"),
    "TrimHand": (r"(?i)\b(sort of|kind of|or two|maybe|ish|I think|I guess|a bit|or so|around|about)\b", "something vague, such as sort of"),
    "GardenHand": (r"(?i)\b(says?|said|asked|told|thought)\b", "what somebody said, asked or thought, usually a plant"),
    "NightOwl": (r"^\W*\w+(?: \w+)?[.] .*[.] ", "a list of fragments that opens with one or two words"),
    "CounterClerk": (r"!.*!", "exclamation marks"),
    "Bookkeeper": (r"^[^?]*$", "no question"),
    "OddJobs": (r"(?i)\btwenty minutes|\bvan\b", "the van, or twenty minutes"),
    "CityDriver": (r"\b(left|right|[Rr]oute|viaduct|bridge|Tallow|Quarry Road|Merrow|Ropewalk)\b", "a way to go"),
    "LabHand": (r"\bchef\b", "chef"),
    "CuttingHand": (r"\bME: ", "a label for ME"),
    "DoorHand": (r"^Good evening\. ", 'starts with "Good evening."'),
    "SpareFamily": (r"(?i)\b(aunt|uncle|cousins?|brother|sister|mother|grandmother|family|supper|house|home)\b", "somebody at home"),
}
# Good and bad days alike: the habit holds in these, so its absence means something.
HABIT_HOLDS = ("FirstShift", "GoodShift", "GoodShift_Warm")
HABIT_GONE = ("GoodShift_Cold", "AsksRaise_Cold")
SMALL_LETTERS = {"Kai": ("Text", "Talk", "Call"), "Mitch": ("Text",)}    # except for a word shouted in capitals
CAPITAL_START = re.compile(r"(?:^|[.!?] )[A-Z][a-z]")
CONTRACTION = re.compile(r"\w['’](?:t|s|re|ve|ll|d|m)\b", re.IGNORECASE)
MOST_LETTERS = 170              # longer than this is a page and not a text
# Nobody may give the officer away, or say somebody talked. The player has to wonder.
SECRETS = re.compile(r"\b(undercover|informant|officer|wearing a wire|loyalty)\b", re.IGNORECASE)


def rows_of(table: str) -> dict[str, dict[str, str]]:
    return check_data.tables_read[table].rows


def is_spare(voice: str) -> bool:
    return rows_of(CAST)[voice]["Hire"] == "None"


def first_name(voice: str) -> str:
    return rows_of(CAST)[voice]["DisplayName"]


def no_show_lines(hire: dict[str, str]) -> int:
    """More for somebody who misses a lot of shifts: these always come through, so one line would wear out."""
    rules = next(iter(rows_of(RULES).values()))
    in_half_a_year = (1 - float(hire["Reliability"]) / 100) * float(rules["NoShowMaxChance"]) * float(rules["TiredAfterShifts"]) * 26
    return 1 if in_half_a_year < 5 else 2 if in_half_a_year < 15 else 4


def needed_by(voice: str) -> dict[str, int]:
    """Every situation this voice can meet by the rules in Data/Crew, and how many lines it needs there."""
    if is_spare(voice):
        needed = {name: 1 for name in SITUATIONS if name not in SPARE_NEVER}
        return {**needed, "GoodShift": SPARE_GOOD_SHIFTS, "NoShow": 2, SPARE_MISTAKE: 1}
    hire = rows_of(HIRES)[rows_of(CAST)[voice]["Hire"]]
    officer = hire["bIsUndercover"] == "True"
    needed = {name: 1 for name in SITUATIONS if not (officer and name in OFFICER_NEVER)}
    needed["GoodShift"] = GOOD_SHIFTS
    if float(rows_of(ROLES)[hire["Role"]]["SkimMaxPercent"]) == 0:
        needed.pop("Guilty", None)      # nothing goes through their hands
    if "NoShow" in needed:
        needed["NoShow"] = no_show_lines(hire)
    if not officer:
        for name, row in rows_of(MISTAKES).items():
            if row["Role"] in (hire["Role"], "Any", "Manager"):
                needed[MISTAKE + name] = 1
    return needed


def channel_of(voice: str, situation: str) -> str:
    channel = SITUATIONS[situation][0] if situation in SITUATIONS else "Text"
    return "Note" if channel == "Text" and voice in WRITES_NOTES else channel


def check(by_scene: dict[str, list[dict[str, str]]], lines: list[dict[str, str]], always_sent) -> None:
    """Every rule for what the crew says that isn't true of every table of scenes."""
    check_cast()
    check_lines(lines)
    check_scenes(by_scene)
    for row in [*lines, *(row for rows in by_scene.values() for row in rows)]:
        check_line(row)


def check_cast() -> None:
    cast, hires = rows_of(CAST), rows_of(HIRES)
    voices = {row["Hire"]: name for name, row in cast.items() if row["Hire"] != "None"}
    for name, hire in hires.items():
        if name not in voices:
            problem(f"Data/{HIRES}, row {name}", "has no voice. Give them a row in DT_CrewCast")
    for name, row in cast.items():
        where = f"Data/{CAST}, row {name}"
        if row["Hire"] == "None":
            if row["Age"]:
                problem(f"{where}, Age", "should be empty: a spare voice speaks for people of any age over 18")
            continue
        hire = hires[row["Hire"]]
        if name != row["Hire"]:
            problem(f"{where}, Hire", "should be the same as the row's own name")
        if row["Age"] != hire["Age"]:
            problem(f"{where}, Age", f"is {row['Age'] or 'empty'}, and DT_CrewHires says {hire['Age']}")
        if hire["Character"] != "None" and row["DisplayName"] != hire["DisplayName"]:
            problem(f"{where}, DisplayName", f"is {row['DisplayName']}, and DT_CrewHires calls them {hire['DisplayName']}")
        never = float(row["SlipsAfter"]) == 0
        if never != (hire["bIsUndercover"] == "True"):
            problem(f"{where}, SlipsAfter", "is 0 for somebody who never changes, which is an undercover officer and nobody else")
    quits = max(float(row["QuitBelowLoyalty"]) for row in rows_of(RULES).values())
    for name, hire in hires.items():
        if float(hire["Loyalty"]) - float(hire["Spread"]) <= quits:
            problem(f"Data/{HIRES}, row {name}, Loyalty", f"less Spread starts at {quits:g} or under (QuitBelowLoyalty), so they could leave "
                                                         "before a text has a chance to sound cold")
    spare = [name for name in cast if is_spare(name)]
    if any(hire["bRepeats"] == "True" for hire in hires.values()) and len(spare) < 2:
        problem(f"Data/{CAST}", "needs at least two spare voices (Hire None): two people of one kind can work side by side")
    names = rows_of(NAMES)
    most = max(int(row["MaxCrew"]) for row in rows_of(RULES).values())
    if len(names) < most:
        problem(f"Data/{NAMES}", f"has {len(names)} names, and a crew can be {most}")


def check_lines(lines) -> None:
    said: dict[tuple[str, str], list[dict[str, str]]] = defaultdict(list)
    for row in lines:
        said[row["Speaker"], row["Situation"]].append(row)
    for voice in rows_of(CAST):
        needed = needed_by(voice)
        for situation, count in needed.items():
            rows = said.get((voice, situation), [])
            if len(rows) < count:
                why = SITUATIONS[situation][1] if situation in SITUATIONS else "their own words for a mistake"
                have = f", and has {len(rows)}" if rows else ""
                problem(f"Data/{LINES}", f"needs {count} {voice} line{'s' if count > 1 else ''} with Situation {situation}{have}: {why}")
        for (speaker, situation), rows in said.items():
            if speaker != voice:
                continue
            for row in rows:
                if situation not in needed:
                    problem(f"{row['_where']}, Situation", f"the rules never let {situation} happen to {voice}, so this never plays")
                elif row["Channel"] != channel_of(voice, situation):
                    problem(f"{row['_where']}, Channel", f"is {row['Channel']}, and {situation} is said by {channel_of(voice, situation)}")
        for row in said.get((voice, ONE_FOR_BOTH), [])[1:]:
            problem(row["_where"], f"{voice} already has a line for {ONE_FOR_BOTH}. There can only be one, so nobody can tell an informant from "
                                   "somebody who was lucky")
        if voice in HABITS:
            check_habit(voice, said)
    seen: dict[str, dict[str, str]] = {}
    for row in lines:
        other = seen.setdefault(row["Line"], row)
        if other is not row:
            problem(row["_where"], f"is word for word the same as row {other['Name']}")


def check_habit(voice: str, said) -> None:
    pattern, what = HABITS[voice]
    for situation in HABIT_HOLDS:
        for row in said.get((voice, situation), []):
            if not re.search(pattern, row["Line"]):
                problem(f"{row['_where']}, Line", f"breaks {first_name(voice)}'s habit: {what}. When the habit goes, the player should be right to worry")
    for situation in HABIT_GONE:
        for row in said.get((voice, situation), []):
            if re.search(pattern, row["Line"]):
                problem(f"{row['_where']}, Line", f"still has {first_name(voice)}'s habit: {what}. This is a line where it's gone")


def check_line(row) -> None:
    where, line, voice = f"{row['_where']}, Line", row["Line"], row["Speaker"]
    if voice not in rows_of(CAST):
        return
    if row["Channel"] in ("Text", "Note") and len(line) > MOST_LETTERS:
        problem(where, f"is {len(line)} characters, and a text from the crew has {MOST_LETTERS} at most")
    if row["Channel"] in SMALL_LETTERS.get(voice, ()) and CAPITAL_START.search(line):
        problem(where, f"{first_name(voice)} never starts a sentence with a capital here")
    if voice == "Bookkeeper" and CONTRACTION.search(re.sub(r"\w+'s\b", "", line)):
        problem(where, "Ansel never shortens a word: do not, I have, it is")
    found = SECRETS.search(line)
    if found:
        problem(where, f'says "{found[0]}". Nobody on the crew says out loud what the game keeps hidden (docs/design/crew.md)')
    moment = row.get("Situation") or row["Scene"].replace("Meet_", MEET)
    for token, moments in MOMENT_TOKENS.items():
        here = any(moment == each or each.endswith(".") and moment.startswith(each) for each in moments)
        if "{%s}" % token in line and not here:
            problem(where, f"{{{token}}} has no value at this moment. Only {', '.join(sorted(moments))} has one")
        elif here and token != "UpFront" and "{%s}" % token not in line:
            problem(where, f"has to say {{{token}}}, because the player acts on it")
    if "{%s}" % SHIFT_TOKEN in line:
        hire = rows_of(HIRES).get(voice)
        if not hire or rows_of(ROLES)[hire["Role"]]["WorkUnit"] != "grams" or not moment.startswith("GoodShift") or moment == "GoodShift_Manager":
            problem(where, f"{{{SHIFT_TOKEN}}} is grams from a shift, so only a trimmer has it, after a good shift")


def check_scenes(by_scene) -> None:
    started = {rows[0]["StartsOn"]: rows for rows in by_scene.values()}
    for voice in rows_of(CAST):
        for start, wanted, answer in ((MEET, True, HIRED), (FAVOR, voice in FAVORS, HELPED)):
            rows = started.pop(start + voice, None)
            if rows is None:
                if wanted:
                    problem(f"Data/{SCENES}", f"needs a scene with StartsOn {start}{voice}")
                continue
            if not any(row["Event"] == answer for row in rows):
                problem(rows[0]["_where"], f"never sends {answer}, so the player can't say yes")
            if start == MEET:
                asks = [row for row in rows if row["Choice1"]]
                if not asks or any(row["Choice1"] != "(Pay {UpFront})" for row in asks):
                    problem(rows[0]["_where"], "the first choice has to be (Pay {UpFront}), because nobody starts without it")
                if not any("{UpFront}" in row["Line"] for row in rows):
                    problem(rows[0]["_where"], "somebody has to say {UpFront} before the player pays it")
            if (rows[0]["bOnce"] == "True") == is_spare(voice):
                problem(f"{rows[0]['_where']}, bOnce", "is True for a person and False for a spare voice, which speaks for several")
            for row in rows:
                if row["Speaker"] not in (voice, "Player"):
                    problem(f"{row['_where']}, Speaker", f"should be {voice}")
                if row["Channel"] != ("Call" if start == FAVOR and voice in BY_PHONE else "Talk"):
                    problem(f"{row['_where']}, Channel", "a meeting is face to face, and so is a favor, unless they're in BY_PHONE")
                if row["OnlyIf"]:
                    problem(f"{row['_where']}, OnlyIf", "should be empty: the game decides who can be hired or needs a favor")
    for tag, rows in started.items():
        problem(f"{rows[0]['_where']}, StartsOn", f"nothing sends {tag or 'an empty event'}. A crew scene starts on {MEET} or {FAVOR} and a row of DT_CrewCast")
    for rows in by_scene.values():
        for row in rows:
            if row["Event"] and row["Event"] not in ANSWERS:
                problem(f"{row['_where']}, Event", f"nobody listens for {row['Event']}. Add it to ANSWERS in Tools/crew_story.py and say what it means")


def script_md(by_scene, lines, story) -> str:
    """docs/story/crew-script.md. `story` is Tools/story.py, which knows how a script looks."""
    out: list[str] = []
    w = out.append
    escape = story.md_escape
    cast, hires, roles = rows_of(CAST), rows_of(HIRES), rows_of(ROLES)
    display = {**{name: row["DisplayName"] for name, row in rows_of(PEOPLE).items()}, **{name: row["DisplayName"] for name, row in cast.items()}}
    said = defaultdict(list)
    for row in lines:
        said[row["Speaker"], row["Situation"]].append(row)
    w("# Felonious Activity: the crew script")
    w("")
    w("*Made by `python3 Tools/story.py build` from [DT_CrewScenes](../../Data/Story/DT_CrewScenes.csv), [DT_CrewLines](../../Data/Story/DT_CrewLines.csv) "
      "and [DT_CrewCast](../../Data/Story/DT_CrewCast.csv). Don't edit this file: change the tables and run the build again.*")
    w("")
    w("Everything the people who work for you say, one person at a time. Who they are, and how to tell that one of them is about to leave, "
      "is in [the crew's story](crew-story.md). Words in braces, like {Raise}, are filled in by the game.")
    w("")
    w("| Who | Job | Lines |")
    w("| --- | --- | --- |")
    counts = {name: sum(row["Speaker"] == name for row in lines) for name in cast}
    for name, row in cast.items():
        job = roles[hires[row["Hire"]]["Role"]]["DisplayName"] if row["Hire"] != "None" else "Any"
        title = first_name(name) + (" (a spare voice)" if is_spare(name) else "")
        w(f"| [{title}](#{re.sub(r'[^a-z0-9 -]', '', title.lower()).replace(' ', '-')}) | {job} | {counts[name]} |")
    w("")
    for name, row in cast.items():
        w(f"## {first_name(name)}{' (a spare voice)' if is_spare(name) else ''}")
        w("")
        w(f"{escape(row['Role'])}  ")
        w(f"*{escape(row['Voice'])}*  ")
        w(f"**When it's slipping:** {escape(row['Slips'])}")
        w("")
        for start, title in ((MEET, "Being hired"), (FAVOR, "Something that isn't work")):
            rows = next((rows for rows in by_scene.values() if rows[0]["StartsOn"] == start + name), None)
            if rows:
                w(f"### {title}: {first_name(name)}")
                w("")
                out.extend(story.scene_md(rows, display))
        w(f"### On the job: {first_name(name)}")
        w("")
        w("| When | What they say |")
        w("| --- | --- |")
        order = [*SITUATIONS, SPARE_MISTAKE, *(MISTAKE + mistake for mistake in rows_of(MISTAKES))]
        for situation in order:
            for each in said[name, situation]:
                w(f"| `{situation}` | {escape(each['Line'])} |")
        w("")
    w("## When each line plays")
    w("")
    w("| Situation | When |")
    w("| --- | --- |")
    for situation, (_, when) in SITUATIONS.items():
        w(f"| `{situation}` | {when} |")
    w(f"| `{MISTAKE}` and a row of DT_CrewMistakes | something went wrong on a shift. The day's summary says what, and this is how they put it |")
    w(f"| `{SPARE_MISTAKE}` | the same, from a spare voice |")
    w("")
    w("| Event | What it does |")
    w("| --- | --- |")
    w(f"| `{MEET}` and a voice | the player sits down with somebody they could hire |")
    w(f"| `{FAVOR}` and a voice | they ask for something that isn't work |")
    for tag, what in ANSWERS.items():
        w(f"| `{tag}` | sent by the dialogue: {what} |")
    w("")
    return "\n".join(out)
