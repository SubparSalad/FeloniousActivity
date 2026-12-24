"""The story of being caught (stage 2): its rules, and the script made from its tables.

The demo's dialogue tables only know the demo's versions, so what is said from the first sign that somebody's asking
about the player to the last day of a sentence has three tables of its own in Data/Story: DT_CaughtCast, DT_CaughtScenes and DT_CaughtLines.
The story is docs/story/caught-story.md, and the rules it is told over are docs/design/after-the-arrest.md.

There is nothing to run here: "python3 Tools/story.py check" and "build" call this file, and build writes
docs/story/caught-script.md.
"""

from __future__ import annotations

import importlib
import re
import sys
from collections import Counter, defaultdict
from itertools import product
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
check_data = importlib.import_module("check-data")
problem = check_data.problem

CAST, SCENES, LINES = check_data.CAUGHT_CAST, check_data.CAUGHT_SCENES, check_data.CAUGHT_LINES
SPOTS, WORK, PEOPLE, STORY = "Custody/DT_WeakSpots.csv", "Custody/DT_DefenseWork.csv", "Story/DT_Characters.csv", "Story/DT_StoryScenes.csv"
CALLS, WEEK, LADDER = "Custody/DT_PhoneCalls.csv", "Custody/DT_CustodyEvents.csv", "Custody/DT_SentenceLadder.csv"
STAGE = "Stage2"            # the stage this is all built in: its rows need their lines, and later stages' can wait
WRITTEN_TO = "Stage3"       # and the last stage anything is written for: Mom and Plumber
SAME = ("Release", "Build", "bOnce")     # what every row of one scene has in common

# Events named after a row of a table: the start of the event, and the table. Each stage 2 row needs a scene.
ROWS = {
    "Custody.Scene.": "Custody/DT_CustodyScenes.csv",
    "Custody.Week.": WEEK,
    "Custody.County.": WEEK,
    "Custody.Call.": CALLS,
    "Custody.Out.": "Custody/DT_ReleaseRoutes.csv",
    "Custody.Rule.": "Custody/DT_Conditions.csv",
    "Custody.Spot.": SPOTS,
    "Custody.Work.": WORK,
    "Custody.Deal.": "Custody/DT_Deals.csv",
    "Custody.Sentence.": LADDER,
    "Custody.Routine.": "Custody/DT_InsideRoutines.csv",
}
# Rows that say their piece another way: at another event.
ELSEWHERE = {
    "Custody.Scene.Rulings": "Custody.Week.RulingsCall",
    "Custody.Week.HomeAgain": "Custody.Home.Arrived",     # not on the clock: the hearing can run past seven
    "Custody.Rule.ShowUp": "Custody.Court.Late",
    "Custody.Sentence.Dropped": "Custody.Dropped",      # and Custody.Verdict.Won
}
# The one rule that is only single lines: Maxine's BondCall.
RULES_AS_LINES = {"Custody.Rule.BondCalls"}
# The signs of a case that reach the player (EWhisper in the case file's code), and when each one comes. On one of these the game
# plays one scene, not all of them: the first in the table that fits and hasn't played for SIGN_RESTS days.
SIGN = "Case.Whisper."
SIGNS = {
    "AskingAround": "a sign: somebody has been asking about the player. True while a case is open and still thin, and now and then false",
    "SameCarTwice": "a sign: the same car, two nights running. True once police may follow the player, and now and then false",
    "RecordsPulled": "a sign: the power bills or the trash. Only once one of those is in the file",
    "NewCustomerTooKeen": "a sign: a customer who asks too much. Only once the player has sold to him",
    "FriendOnTheForce": "a sign: a judge has signed a warrant, and it's for tomorrow morning. Never false",
}
MAYBE_FALSE = ("AskingAround", "SameCarTwice")      # the two the rules also send with no case open. Their lines can't know which it is
SIGN_RESTS = 28         # days before the same scene can come again
SIGN_FROM_ANYBODY = 2   # scenes each sign needs from people who are always there, so a player with no regulars left still gets it
KNOWS_TOO_MUCH = re.compile(r"\b(police|deput\w+|sheriff\w*|detectives?|cops?|warrants?|badges?|undercover|arrest\w*)\b", re.I)
CASE_CODE = Path(__file__).resolve().parent.parent / "Plugins/FeloniousSim/Source/FeloniousSim/Public/Case/CaseModel.h"
# The other moments the game tells the story about, and when each one comes.
MOMENTS = {
    **{SIGN + name: when for name, when in SIGNS.items()},
    "Case.Search.Started": "six in the morning, with a search warrant for the player's home",
    "Case.Search.Empty": "the search found nothing, and what's left in the file isn't enough for an arrest, so they leave",
    "Custody.Property.Listed": "the last thing is in the tray",
    "Custody.Prints.Done": "the tenth finger is clean",
    **{f"Custody.Photo.{face}": f"the photo is taken with the {face.lower()} face" for face in ("Blank", "Tired", "Smiling", "Sorry")},
    "Custody.Answer.Lawyer": "the player presses \"I want a lawyer\", the first button on screen from the first question to the last",
    "Custody.Guess.Made": "the player has picked the memory they think gave them away",
    "Custody.Guess.Checked": "the file has shown which line it really was: the strongest lead that has a weak spot, so a right guess is a place to start",
    "Custody.File.Open": "the whole file is on the table",
    "Custody.File.Closed": "the lawyer's questions are used up, or the player closes the file",
    "Custody.Bail.Added": "the last step of the bail sum is on screen",
    "Custody.Out.Arrived": "the player is outside the Halcyon again",
    "Custody.Home.Arrived": "in through the player's own door with the week ahead, whatever time it is",
    "Custody.Home.Later": "in through the player's own door for the first time since the latest arrest, after no week out: they waited inside, or took the deal at the hearing",
    "Custody.LetGo": "there isn't enough for a charge, so the player goes home before the phone call",
    "Custody.Box.Collected": "the morning after the box was kept",
    "Custody.Search.Fell": "the rulings threw out the search, straight after the weak spots are read out",
    "Custody.Rulings.Done": "every ruling has been read out and there is still a case",
    "Custody.Dropped": "every ruling has been read out and there is no case left",
    "Custody.Lie.Found": "the rulings are over, there is still a case, and something the player said in the questions wasn't true",
    "Custody.Visit.Found": "a deputy's visit ends with something seen",
    "Custody.CheckIn.Later": "the second check-in, and each one after it",
    "Custody.Strike.First": "the first rule is broken",
    "Custody.Strike.Second": "the second rule is broken",
    "Custody.Revoked": "the third strike, when it came from a broken rule: the rest of the week is spent inside. Not after an arrest on bail or a missed court, which have their own scenes",
    "Custody.PaymentMissed": "the rest of the bond money is late",
    "Custody.ArrestedAgain": "an arrest while already out on bail",
    "Custody.ChargesAdded": "a sale from the week catches up while the player is waiting inside, in court or in county: the same case, with more in it",
    "Custody.Inside.Waiting": "the week starts in county, because the player waited inside. The moments in county can play in this week too",
    "Custody.Court.Late": "the player gets to court after nine",
    "Custody.Court.Missed": "court is over for the day and the player never came",
    "Custody.Court.Brought": "the next morning, after a missed court",
    "Custody.Court.Over": "still at the courthouse, after a verdict or a sentence that lets the player walk out",
    "Custody.Court.Home": "on the way home from the courthouse",
    "Custody.Plead": "the player pleads guilty without a deal",
    "Custody.Verdict.Won": "the player made them prove it, and they couldn't",
    "Custody.Verdict.Lost": "the player made them prove it, and they did",
    "Custody.LastWord.Written": "the sentence comes next, and the player wrote something in the week",
    "Custody.LastWord.Unwritten": "the sentence comes next, and the player wrote nothing",
    "Custody.Served.FirstOffender": "the last day of the program",
    "Custody.Served.Probation": "the last day of probation",
    "Custody.Served.County": "the last morning of a county stay",
    "Custody.Broken": "too many rules broken on a program or probation, so county after all. Not when a new arrest ended it",
    "Custody.Fine.Call": "part of a fine is late",
    "Custody.FineCollected": "a late part of a fine is taken from the bank or the jar",
    "Custody.CourtCosts": "a case has ended, a dropped one too, and the court costs are owed",
    "Custody.BondOwed": "a case has ended with some of the bondsman's fee still to pay",
    "Custody.Fine.Paid": "the last part of a fine is in",
    "Custody.County.Arrived": "a county sentence starts",
    "Custody.Soup.Due": "Friday, with a soup still owed",
    "Custody.Home.FromInside": "home after a county stay",
}
# What the dialogue tells the rules. The game acts on these.
ANSWERS = {
    "Custody.Questions.Ready": "the first question can be asked",
    "Custody.Questions.One": "the first question has its answer",
    "Custody.Questions.Two": "the second question has its answer",
    "Custody.Answer.Answer": "the player answered",
    "Custody.Answer.Dodge": "the player dodged, so Pike says one of his Reveals lines",
    "Custody.Guess.Open": "the memories are over: show them side by side and let the player pick",
    "Custody.Phone.Back": "the phone is on again, and everything arrives",
    "Custody.Call.TookMoney": "the player let Mom send the money",
    "Custody.Box.Kept": "the player keeps the box for a night",
    "Custody.Box.Refused": "the player says no to the box",
    "Custody.List.Answered": "the player answered somebody on the stay-away list",
    "Custody.List.Ignored": "the player didn't",
    "Custody.Soup.Borrowed": "the player borrowed a soup",
    "Custody.Statement.Detective": "the player told Pike something real",
    "Custody.Statement.Phone": "the player said something real on the recorded phone",
    "Custody.Statement.Cell": "the player told Denny something real",
}
# What OnlyIf can ask about the arrest and the case. A pair or a trio in one list is always one of them and never two.
ONE_OF = [
    ("Arrest.Raid", "Arrest.Door", "Arrest.Warrant", "Arrest.Gate"),
    ("Arrest.First", "Arrest.Again"),
    ("Case.Searched.Never", "Case.Searched.Before"),
    ("Custody.Lawyer.Defender", "Custody.Lawyer.Hired"),
    ("Case.Guess.Right", "Case.Guess.Wrong", "Case.Guess.Buyer"),
    ("Case.Paperwork.Gap", "Case.Paperwork.Whole"),
    ("Case.Weak", "Case.Strong", "Case.NoOffer"),
    ("Case.Cut.Some", "Case.Cut.None"),
    ("Doreen.Friend", "Doreen.Cold", "Doreen.Stranger"),
    ("Kai.Near", "Kai.Away"),
]
ASKS = {
    "Arrest.Raid": "it was a raid",
    "Arrest.Door": "a deputy saw too much at the door",
    "Arrest.Warrant": "nobody searched the room: the arrest comes from the sales alone",
    "Arrest.Gate": "it came on the morning the player left county, for a sale from before court",
    "Arrest.First": "it is the player's first arrest",
    "Arrest.Again": "the player has been arrested before",
    "Case.Searched.Never": "nobody has searched the player's home in this run",
    "Case.Searched.Before": "somebody has, whatever they found",
    "Custody.Lawyer.Defender": "the public defender has the case",
    "Custody.Lawyer.Hired": "the player's own lawyer has it",
    "Case.Guess.Right": "the player guessed the strongest lead that has a weak spot",
    "Case.Guess.Wrong": "the player guessed something else",
    "Case.Guess.Buyer": "the player guessed the undercover buyer: true, and nothing to work on",
    "Arrest.Searched": "the police searched the room at this arrest, not on an earlier day",
    "Case.Paperwork.Gap": "two times on one bag don't match",
    "Case.Paperwork.Whole": "the paperwork is right",
    "Case.Weak": "there is a last offer, and less than beyond a reasonable doubt is left when court opens",
    "Case.Strong": "there is no missed court, and the case is still beyond a reasonable doubt",
    "Case.NoOffer": "court was missed yesterday, so there is no last offer, and neither of the two above is true",
    "Case.Cut.Some": "the rulings took something out of the file or made it count for less",
    "Case.Cut.None": "the rulings changed nothing",
    "Case.Search.Fell": "the rulings threw out the search",
    "Doreen.Friend": "`Story.Doreen.Friendly` is set",
    "Doreen.Cold": "`Story.Doreen.Cold` is set",
    "Doreen.Stranger": "neither: the two of them never got that far",
    "Doreen.NotesGiven": "her day 2 scene for what she is now has already played, on an earlier arrest",
    "Kai.Near": "Kai has been to the door, still comes round, and isn't on the stay-away list",
    "Kai.Away": "one of those isn't true",
}
# Doreen's three are worked out once, when a new case opens, so mending things on the last night changes the next case and not this one.
# A sign with no case open goes by how the two of them stand that day.
HAS, TALKED, SPEAKS = "Case.Has.", "Case.Talked.", "Custody.Speaks."    # and then a kind of evidence, a regular, a regular
# Switches other systems own (Data/Story/README.md).
SWITCHES = ("Feature.Front", "Feature.ShortEnding")
# Where the story has to go on for every player: some scene plays whatever happened, on the first arrest and on every later one.
# DT_CustodyScenes leaves the small hours out of a later arrest, and the game goes straight to the file.
ALWAYS = [
    "Case.Search.Started", "Case.Search.Empty",
    "Custody.Scene.Arrest", "Custody.Scene.Mugshot", "Custody.Scene.CellSmallHours", "Custody.Guess.Open", "Custody.Guess.Made",
    "Custody.Scene.LawyerVisit", "Custody.Guess.Checked", "Custody.File.Open", "Custody.File.Closed", "Custody.Scene.BailHearing",
    "Custody.Bail.Added", "Custody.Scene.WaysOut", "Custody.Out.Arrived", "Custody.LetGo", "Custody.Home.Arrived", "Custody.Home.Later", "Custody.Week.TheOffer",
    "Custody.Week.RulingsCall", "Custody.Search.Fell", "Custody.Rulings.Done", "Custody.Dropped", "Custody.Week.CourtDay",
    "Custody.Scene.CourtMorning", "Custody.Court.Late", "Custody.Court.Missed", "Custody.Court.Brought", "Custody.Scene.LastOffer",
    "Custody.Deal.Midweek", "Custody.Deal.CourthouseSteps", "Custody.Plead", "Custody.Scene.Verdict", "Custody.Verdict.Won",
    "Custody.Verdict.Lost", "Custody.Scene.Sentencing", "Custody.Court.Over", "Custody.Court.Home", "Custody.Inside.Waiting",
    "Custody.Strike.First", "Custody.Strike.Second", "Custody.Revoked", "Custody.Broken", "Custody.County.Arrived", "Custody.Served.County",
    "Custody.Served.FirstOffender", "Custody.Served.Probation", "Custody.Fine.Call", "Custody.Fine.Paid", "Custody.Home.FromInside",
    "Custody.Rule.NoNewArrests", "Custody.ChargesAdded", "Custody.FineCollected", "Custody.CourtCosts", "Custody.BondOwed",
    "Custody.Rule.CheckIn", "Custody.CheckIn.Later", "Custody.ArrestedAgain", "Custody.Rule.Classes",
]
# The same, in the parts that only the full stage 2 has.
ALWAYS_FULL = [
    "Custody.Scene.Property", "Custody.Property.Listed", "Custody.Scene.Fingerprints", "Custody.Scene.Questions", "Custody.Questions.Ready",
    "Custody.Questions.One", "Custody.Questions.Two", "Custody.Answer.Lawyer", "Custody.Scene.PhoneCall", "Custody.Scene.CellEvening",
    "Custody.Scene.CellDawn", "Custody.Scene.PropertyBack", "Custody.Phone.Back", "Custody.Week.NewsTravels", "Custody.Week.DoreenKnows",
    "Custody.Week.OneBox", "Custody.Week.LastNight", "Custody.Lie.Found", "Custody.PaymentMissed", "Story.Key.Doreen", "Custody.Week.BriefFame", "Custody.Week.DetectiveSaysHi",
]
# The game waits for these, so they have to come from a scene every player sees, whichever choices they make.
MUST_SEND = {"Custody.Scene.CellSmallHours": "Custody.Guess.Open", "Custody.Scene.Questions": "Custody.Questions.Ready",
             "Custody.Questions.Ready": "Custody.Questions.One", "Custody.Questions.One": "Custody.Questions.Two",
             "Custody.Scene.PropertyBack": "Custody.Phone.Back"}

# Single lines the game asks for by name: speaker, situation, channel, build and what it's for.
LINES_NEEDED = [
    *(("BookingClerk", f"Tray_{thing}", "Talk", "Full", "a thing that can be in the player's pockets")
      for thing in ("Phone", "Keys", "Cash", "Bag", "Card", "Nothing", "Again")),
    ("BookingClerk", "Prints_Smudge", "Talk", "Full", "a smudged finger"),
    *(("Judge", f"Bail_{step}", "Talk", "Smallest", "a step of the bail sum")
      for step in ("Charges", "Prior", "MissedCourt", "TieRent", "TieJob", "TieSpeaker", "NoTies")),
    *(("Defender", f"Ruling_{what}", "Call", "Smallest", "a ruling that isn't about one kind") for what in ("NotArgued", "PaperworkGap", "Stands", "AllStands")),
    *(("HiredLawyer", f"Ruling_{what}", "Call", "Full", "a ruling, whichever kind it's about")
      for what in ("Cut", "Out", "NotArgued", "PaperworkGap", "Stands", "AllStands")),
    ("Player", "DayWork", "Thought", "Full", "a day's work"),
    *((who, "LetterYes", "Text", "Full", "asked to speak for the player") for who in ("Kai", "Lenny", "Nadia", "Stranger", "Referral")),
    ("Bondsman", "BondCall", "Call", "Smallest", "the bondsman's daily call"),
    ("Bondsman", "BondMissed", "Text", "Smallest", "nobody picked up, and it makes no strike"),
    ("Bondsman", "BondStrike", "Text", "Smallest", "nobody picked up, and it makes a strike"),
    ("Deputy", "VisitKnock", "Door", "Smallest", "a deputy's visit on supervised release"),
    ("Deputy", "VisitClean", "Door", "Smallest", "a visit that finds nothing"),
    ("Player", "CountyDays", "Thought", "Full", "days going by in county"),
]
# Things in the file that are leads. A guess is always about one of these, never about what a search found (Report.TopKinds).
LEADS = ("NeighborTip", "SmellComplaint", "WitnessStatement", "UtilityRecords", "TrashPull", "PatrolSighting", "CustomerTalks",
         "UndercoverBuy", "PlainView")
FIGHTER = {"NeighborTip": "Investigator"}       # who reports what the work on a weak spot found. Everything else is the player's own thought
BUILDS = {"Smallest": "in the smallest version", "Full": "in the full stage 2"}


def rows_of(table: str) -> dict[str, dict[str, str]]:
    return check_data.tables_read[table].rows


def there(row: dict[str, str]) -> bool:
    return row["Release"] == STAGE


def order(release: str) -> int:
    return check_data.RELEASES.index(release)


def speaker_stage(name: str) -> str:
    """The first stage somebody is in: the demo's cast arrives with the demo versions."""
    people = rows_of(PEOPLE)
    return check_data.VERSION_FOLDS[int(people[name]["Version"])] if name in people else rows_of(CAST)[name]["Release"]


def lines_needed() -> list[tuple[str, str, str, str, str]]:
    """Every single line the game can ask for in stage 2, worked out from the tables."""
    needed = list(LINES_NEEDED)
    for kind, row in rows_of(SPOTS).items():
        if not there(row):
            continue
        for lawyer, build in (("Defender", "Smallest"), ("HiredLawyer", "Full")):
            needed.append((lawyer, f"Explains_{kind}", "Talk", build, "the lawyer explains this line of the file"))
        if kind in LEADS:
            needed.append(("Player", f"Memory_{kind}", "Thought", "Smallest", "the memory of it, in the small hours"))
            needed.append(("Detective", f"Reveals_{kind}", "Talk", "Full", "what Pike lets slip after a dodge, unless the guess is about it"))
        if float(row["Appointments"]) > 0:
            helped = row["HelpedByEvent"] != "None" or row["HelpedByItem"] != "None"
            for ending in ("", "_Helped") if helped else ("",):
                who = FIGHTER.get(kind, "Player")
                needed.append((who, f"Found_{kind}{ending}", "Text" if who == "Investigator" else "Thought", "Smallest", "what the work on it turned up"))
                needed.append(("Defender", f"Ruling_{kind}{ending}", "Call", "Smallest", "how the judge ruled on it"))
    for who, row in rows_of(CALLS).items():
        if row["WhatTheySay"] and order(row["Release"]) <= order(WRITTEN_TO):
            speaker = "Defender" if who == "PublicDefender" else who
            needed.append((speaker, "MailFrom", "Note", "Full", "the letter in county, from whoever the one call was to"))
    return needed


def check(by_scene: dict[str, list[dict[str, str]]], lines: list[dict[str, str]], always_sent) -> None:
    """Every rule for the story after an arrest that isn't true of every table of scenes."""
    scenes = {name: rows[0] for name, rows in by_scene.items()}
    demo_sends: dict[str, int] = {}     # each event the demo's dialogue sends, and the first stage that has it
    for row in rows_of(STORY).values():
        if row["Event"]:
            stage = order(check_data.VERSION_FOLDS[int(row["Version"])])
            demo_sends[row["Event"]] = min(stage, demo_sends.get(row["Event"], stage))
    check_people(by_scene, lines)
    check_events(by_scene, demo_sends)
    check_rows(by_scene)
    check_lines(lines)
    check_signs(by_scene)
    for build in BUILDS:
        check_plays(build, by_scene, scenes, always_sent)


def check_people(by_scene, lines) -> None:
    demo = rows_of(PEOPLE)
    for name in rows_of(CAST):
        if name in demo:
            problem(f"Data/{CAST}, row {name}", "is in DT_Characters already. One person has one row.")
    for row in [*(row for rows in by_scene.values() for row in rows), *lines]:
        stage = speaker_stage(row["Speaker"])
        if order(stage) > order(row["Release"]):
            problem(f"{row['_where']}, Speaker", f"{row['Speaker']} isn't in the game before {stage}, and this line is for {row['Release']}.")


def check_events(by_scene, demo_sends) -> None:
    """An event nothing sends, or a flag nothing sets, is a scene that never plays."""
    sends: dict[str, list[dict[str, str]]] = defaultdict(list)
    for rows in by_scene.values():
        for row in rows:
            if row["Event"]:
                sends[row["Event"]].append(row)
    regulars = rows_of("Economy/DT_Customers.csv")

    def unknown(tag: str) -> str:
        """Why the game never sends this event or sets this flag, or nothing if it does."""
        if tag in MOMENTS or tag in ASKS or tag in SWITCHES or tag in sends:
            return ""
        for start, table in (*ROWS.items(), (HAS, SPOTS), (TALKED, "Economy/DT_Customers.csv"), (SPEAKS, "Economy/DT_Customers.csv")):
            if tag.startswith(start):
                name, rows = tag[len(start):], rows_of(table)
                if name not in rows:
                    return f"{tag} names no row of {Path(table).stem}. {check_data.pick(name, list(rows))}"
                if table == WEEK and (rows[name]["Where"] == "County") != (start == "Custody.County."):
                    return f"{name} happens in {rows[name]['Where']}, so its event doesn't start with {start}"
                if rows is regulars and rows[name]["bIsUndercover"] == "True":
                    return f"{name} is undercover, and never talks to the police about the player or for them in court"
                return ""
        if tag in demo_sends:
            return ""
        return f"nothing sends {tag}. If the game should, add it to MOMENTS or ASKS in Tools/caught_story.py and say when it comes"

    for rows in by_scene.values():
        first = rows[0]
        for field in ("StartsOn", "OnlyIf"):
            tag, where = first[field], f"{first['_where']}, {field}"
            if not tag:
                if field == "StartsOn":
                    problem(where, "is empty, so this scene never plays")
                continue
            why = unknown(tag)
            if why:
                problem(where, why)
            elif tag in demo_sends and tag not in sends and demo_sends[tag] > order(first["Release"]):
                problem(where, f"{tag} isn't in the game before {check_data.RELEASES[demo_sends[tag]]}, and this scene is for {first['Release']}")
            elif tag in sends and first["Build"] == "Smallest" and all(row["Build"] == "Full" for row in sends[tag]):
                problem(where, f"only the full stage 2 sends {tag}, so in the smallest version this never plays")
            elif field == "OnlyIf" and tag in MOMENTS and not tag.startswith("Custody.Photo."):
                problem(where, f"{tag} is a moment, not something that stays true. Use it in StartsOn")
    for tag, rows in sends.items():
        for row in rows:
            if tag in MOMENTS:
                problem(f"{row['_where']}, Event", f"{tag} comes from the rules, so the dialogue can't send it")
            elif tag.startswith("Custody.") and tag not in ANSWERS:
                problem(f"{row['_where']}, Event", f"nobody listens for {tag}. Add it to ANSWERS in Tools/caught_story.py and say what it means")
    for tag in ANSWERS:
        if tag not in sends:
            problem(f"Data/{SCENES}", f"sends no {tag}, and the game listens for it")


def check_rows(by_scene) -> None:
    """Every row of the custody tables that stage 2 can reach has a scene, and a call opens the way its table says."""
    started = {rows[0]["StartsOn"] for rows in by_scene.values()}
    for start, table in ROWS.items():
        for name, row in rows_of(table).items():
            if not there(row) or start == "Custody.Week." and row["Where"] != "BailWeek" or start == "Custody.County." and row["Where"] != "County":
                continue
            if table == SPOTS and float(row["Appointments"]) == 0 or table == WORK and row["Kind"] != "Appointment":
                continue    # nothing to do there
            tag = start + name
            if tag not in RULES_AS_LINES and ELSEWHERE.get(tag, tag) not in started:
                problem(f"Data/{table}, row {name}", f"needs a scene in DT_CaughtScenes with StartsOn {ELSEWHERE.get(tag, tag)}")
    for tag in MOMENTS:
        if tag not in started:
            problem(f"Data/{SCENES}", f"has no scene for {tag}, when {MOMENTS[tag]}")
    for rows in by_scene.values():
        who = rows[0]["StartsOn"].removeprefix("Custody.Call.")
        if who in rows_of(CALLS):
            says = rows_of(CALLS)[who]["WhatTheySay"]
            answer = next((row for row in rows if row["Speaker"] != "Player"), rows[0])
            if answer["Line"] != says:
                problem(answer["_where"], f'has to open with what DT_PhoneCalls says: "{says}"')


def check_lines(lines) -> None:
    said = {(row["Speaker"], row["Situation"], row["Channel"]): row for row in lines}
    asked = set()
    for speaker, situation, channel, build, why in lines_needed():
        asked.add((speaker, situation, channel))
        row = said.get((speaker, situation, channel))
        if row is None:
            problem(f"Data/{LINES}", f"needs a {speaker} line with Situation {situation} and Channel {channel}: {why}")
        elif build == "Smallest" and row["Build"] != "Smallest":
            problem(f"{row['_where']}, Build", "should be Smallest: the smallest version of stage 2 asks for this line too")
    for kind, row in rows_of(SPOTS).items():        # a ruling says out loud how much of the evidence is left
        for ending, column in (("", "KeepsShare"), ("_Helped", "KeepsShareHelped")):
            line = said.get(("Defender", f"Ruling_{kind}{ending}", "Call"))
            share = float(row[column])
            for words, right in ((": out", share == 0), ("in half", share == 0.5)):
                if line and (words in line["Line"]) and not right:
                    problem(line["_where"], f'says "{words.strip(": ")}", and {column} of {kind} in DT_WeakSpots is {row[column]}')
            if line and share == 0 and ": out" not in line["Line"]:
                problem(line["_where"], f"should say it's out: {column} of {kind} in DT_WeakSpots is 0")
    for key, row in said.items():
        if key not in asked:
            problem(row["_where"], f"nothing asks for a {key[0]} line called {key[1]} on {key[2]}, so it never plays. If the game should, "
                                   "add it to LINES_NEEDED in Tools/caught_story.py")


def signs_in_code() -> list[str]:
    """The signs the case file can send, read from its own list of names."""
    code = CASE_CODE.read_text(encoding="utf-8") if CASE_CODE.exists() else ""
    found = re.search(r"WhisperNames\[WhisperCount\] = \{(.*?)\}", code, re.S)
    return [name for name in re.findall(r'"(\w+)"', found[1]) if name != "None"] if found else []


def check_signs(by_scene) -> None:
    """Every sign reaches every player, whoever is left to tell them, and a false one can't be told from a true one."""
    where, code = f"Data/{SCENES}", signs_in_code()
    if code != list(SIGNS):
        problem("Tools/caught_story.py", f"SIGNS has {', '.join(SIGNS)}, and WhisperNames in {CASE_CODE.name} has {', '.join(code) or 'nothing'}. They have to be the same")
    regulars = rows_of("Economy/DT_Customers.csv")
    records = [HAS + kind for kind, row in rows_of("Law/DT_CaseEvidence.csv").items() if there(row) and row["bNeedsOpenCase"] == "True"]
    for sign in SIGNS:
        scenes = [rows for rows in by_scene.values() if rows[0]["StartsOn"] == SIGN + sign and there(rows[0])]
        for rows in scenes:
            first = rows[0]
            if first["bOnce"] == "True":
                problem(f"{first['_where']}, bOnce", f"has to be False: a sign can come again after {SIGN_RESTS} days")
            if sign == "RecordsPulled" and first["OnlyIf"] not in records:
                problem(f"{first['_where']}, OnlyIf", f"has to say which records they pulled: {' or '.join(records)}")
            if sign in MAYBE_FALSE:
                if first["OnlyIf"].startswith(("Case.", "Custody.", "Arrest.")):
                    problem(f"{first['_where']}, OnlyIf", f"{first['OnlyIf']} is only true with a case, and {sign} can be false. Then the player could tell the two apart")
                for row in rows:
                    if found := KNOWS_TOO_MUCH.search(row["Line"]):
                        problem(f"{row['_where']}, Line", f'says "{found.group()}". {sign} is sometimes false, so nobody who tells the player can know who it was')
        for kind in records if sign == "RecordsPulled" else [""]:
            for doreen in ("Doreen.Friend", "Doreen.Cold", "Doreen.Stranger"):
                always = [rows for rows in scenes if rows[0]["OnlyIf"] in ("", kind, doreen) and rows[0]["Speaker"] not in regulars]
                if len(always) < SIGN_FROM_ANYBODY:
                    problem(where, f"has {len(always)} of the {SIGN_FROM_ANYBODY} scenes {SIGN}{sign} needs{f' with {kind}' if kind else ''} from people who are always there, "
                                   f"with {doreen}. A player whose regulars have all left gets no other sign")
                    break


def check_plays(build: str, by_scene, scenes, always_sent) -> None:
    """Whoever the player is, something plays at every step that has to go on, on the first arrest and on later ones."""
    kept = {name: row for name, row in scenes.items() if there(row) and (build == "Full" or row["Build"] == "Smallest")}
    groups = [("Custody.Lawyer.Defender",) if build == "Smallest" and group[0] == "Custody.Lawyer.Defender" else group for group in ONE_OF]
    where = f"Data/{SCENES}"
    for moment in ALWAYS + (ALWAYS_FULL if build == "Full" else []):
        here = [(name, row) for name, row in kept.items() if row["StartsOn"] == moment]
        asked = {row["OnlyIf"] for _, row in here}
        matter = [group for group in groups if asked & set(group) or group[0] == "Arrest.First"]
        for case in product(*matter):
            again = "Arrest.Again" in case
            true = {*case, "Feature.ShortEnding", *(["Doreen.NotesGiven"] if again else [])}    # the worst case: every scene that plays once has played
            plays = [name for name, row in here if (not row["OnlyIf"] or row["OnlyIf"] in true)
                     and not (again and row["bOnce"] == "True")]
            matters = [tag for group, tag in zip(matter, case) if asked & set(group)]
            player = " with " + " and ".join(matters) if matters else ""
            if not plays:
                problem(where, f"has nothing for {moment} {BUILDS[build]}{player}{' on a later arrest' if again else ''}. Every player gets here, so somebody has to say something")
                break
            must = MUST_SEND.get(moment)
            if must and not any(must in always_sent(by_scene[name]) for name in plays):
                problem(where, f"doesn't always send {must} after {moment} {BUILDS[build]}{player}, and the game waits for it")
                break


def script_md(by_scene, lines, tokens, story) -> str:
    """docs/story/caught-script.md. `story` is Tools/story.py, which knows how a script looks."""
    out: list[str] = []
    w = out.append
    md_escape, channels = story.md_escape, story.CHANNELS
    display = {name: row["DisplayName"] for table in (PEOPLE, CAST) for name, row in rows_of(table).items()}
    w("# Felonious Activity: the arrest and court script")
    w("")
    w("*Made by `python3 Tools/story.py build` from [DT_CaughtScenes](../../Data/Story/DT_CaughtScenes.csv), "
      "[DT_CaughtLines](../../Data/Story/DT_CaughtLines.csv) and [DT_CaughtCast](../../Data/Story/DT_CaughtCast.csv). "
      "Don't edit this file: change the tables and run the build again.*")
    w("")
    w("Everything said in stage 2 from the first sign that somebody's asking about the player to the last day of a sentence. The story it tells, and why, is "
      "[the arrest and court story](caught-story.md). **Smallest** marks what the first, four-week build of it needs, and **full** the rest of stage 2. "
      "Words in braces, like {RentDay}, are filled in by the game.")
    w("")
    count = Counter()
    for row in [*(row for rows in by_scene.values() for row in rows), *lines]:
        count[row["Release"], row["Build"], "Scene" in row] += 1
    w("| Build | Scene lines | Single lines |")
    w("| --- | --- | --- |")
    for release, build in sorted({key[:2] for key in count}, key=lambda key: (order(key[0]), key[1] != "Smallest")):
        w(f"| {release.replace('Stage', 'Stage ')}, {build.lower()} | {count[release, build, True]} | {count[release, build, False]} |")
    w("")
    w("## New people")
    w("")
    for name, row in rows_of(CAST).items():
        w(f"**{row['DisplayName']}**, {row['Age']} · `{name}`  ")
        w(f"{row['Role']}  ")
        w(f"*{row['Voice']}*")
        w("")
    w("## Scenes")
    w("")
    w("Scenes that start on the same event play one after the other, in this order. **▸** marks a choice the player picks; **→** jumps to a numbered line. "
      "A scene plays again on a later arrest unless it says **once**.")
    w("")
    w(f"**The signs are different.** On a `{SIGN}` event only one scene plays: the first one here that fits, from somebody who's still around, that hasn't played for "
      f"{SIGN_RESTS} days. If none is left, nothing comes.")
    w("")
    for scene, rows in by_scene.items():
        first = rows[0]
        when = [first["Build"].lower(), channels[first["Channel"]], f"on `{first['StartsOn']}`"]
        if first["Release"] != STAGE:
            when.insert(0, f"from {first['Release'].replace('Stage', 'stage ')}")
        if first["OnlyIf"]:
            when.append(f"only if `{first['OnlyIf']}`")
        if first["bOnce"] == "True":
            when.append("**once**")
        w(f"### {scene}")
        w("")
        w("*" + " · ".join(when) + "*")
        w("")
        out.extend(story.scene_md(rows, display))
        w("")
    w("## Single lines")
    w("")
    w("Lines the game picks when it needs one. When a situation has several, it never picks the same one twice running.")
    w("")
    groups: dict[str, dict[tuple, list]] = defaultdict(lambda: defaultdict(list))
    for row in lines:
        groups[row["Speaker"]][row["Situation"], row["Channel"], row["Release"], row["Build"]].append(row)
    for speaker, situations in groups.items():
        w(f"### {display[speaker]}")
        w("")
        for (situation, channel, release, build), rows in situations.items():
            note = next((row["Note"] for row in rows if row["Note"]), "")
            late = "" if release == STAGE else f"from {release.replace('Stage', 'stage ')} · "
            w(f"**{situation}** · {late}{build.lower()} · {channels[channel]}" + (f"  \n*{md_escape(note)}*" if note else ""))
            w("")
            for row in rows:
                w(f"- {md_escape(row['Line'])}")
            w("")
    w("## What the game tells the story")
    w("")
    w("Every scene starts on an event. Most are named after a row of a table in [Data/Custody](../../Data/Custody/):")
    w("")
    w("| Event | Rows of |")
    w("| --- | --- |")
    for start, table in ROWS.items():
        w(f"| `{start}`… | {Path(table).stem} |")
    w("")
    w("The rest are these.")
    w("")
    w("| Event | When it comes |")
    w("| --- | --- |")
    for tag, when in MOMENTS.items():
        w(f"| `{tag}` | {when} |")
    w("")
    w("And a scene can ask about these. Besides them there are `Case.Has.` with a kind of evidence that is in the file, `Case.Talked.` with a regular who "
      "talked to the police, `Custody.Speaks.` with a regular who will speak for the player, and every `Story.` flag the dialogue has set.")
    w("")
    w("| Asks | True when |")
    w("| --- | --- |")
    for tag, when in ASKS.items():
        w(f"| `{tag}` | {when} |")
    w("")
    w("## What the story tells the game")
    w("")
    w("| Event | What it means |")
    w("| --- | --- |")
    for tag, what in ANSWERS.items():
        w(f"| `{tag}` | {what} |")
    w("")
    w("## Words the game fills in")
    w("")
    used = story.tokens_in([*(row for rows in by_scene.values() for row in rows), *lines])
    for name, row in sorted(tokens.items()):
        if name in used:
            w(f"- **{{{name}}}** {row['Meaning']} *From: {row['FilledFrom']}.*")
    w("")
    return "\n".join(out)
