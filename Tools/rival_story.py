"""The rival crews' story (stage 3 and later): its rules, and the script made from its tables.

The demo's dialogue tables only know the demo's versions, so what the crews say has three tables of its own in Data/Story:
DT_RivalCast, DT_RivalScenes and DT_RivalLines. The story is docs/story/rival-story.md, and the rules it is told over are
docs/design/rivals.md and Plugins/FeloniousSim/Source/FeloniousSim/Public/Rivals/RivalModel.h.

There is nothing to run here: "python3 Tools/story.py check" and "build" call this file, and build writes
docs/story/rival-script.md.
"""

from __future__ import annotations

import importlib
import re
import sys
from collections import Counter, defaultdict
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
check_data = importlib.import_module("check-data")
problem = check_data.problem

CAST, SCENES, LINES = check_data.RIVAL_CAST, check_data.RIVAL_SCENES, check_data.RIVAL_LINES
PEOPLE, STORY, CAUGHT_SCENES, CAUGHT_CAST = "Story/DT_Characters.csv", "Story/DT_StoryScenes.csv", check_data.CAUGHT_SCENES, check_data.CAUGHT_CAST
CREWS, MOVES, DEALS = "Rivals/DT_RivalCrews.csv", "Rivals/DT_RivalMoves.csv", "Rivals/DT_RivalDeals.csv"
PLACES, CUSTOMERS, CONTACTS = "World/DT_Places.csv", "Economy/DT_Customers.csv", check_data.PHONE_CONTACTS
ITEMS, PHONE_LINES = check_data.PHONE_ITEMS, check_data.PHONE_LINES
READS = (CAST, SCENES, LINES, CREWS, MOVES, DEALS, PLACES, CONTACTS, ITEMS, PHONE_LINES)
RULES = Path("Plugins/FeloniousSim/Source/FeloniousSim/Public/Rivals/RivalModel.h")     # the names of the events the rules really send
STAGE = "Stage3"
SAME = ("Release", "bOnce", "Place", "Standing")     # what every row of one scene has in common

# How things stand between the player and the Pressers. It is always exactly one of these, once they know the player's name.
WAYS = {
    "Quiet": "they know the player's name and have no quarrel: the step is Watching, with no deal",
    "Deal": "the deal is on",
    "Trouble": "the step is Notice or Warning, with no deal",
    "Gone": "the crew has folded",
}
OPEN = {"Quiet", "Deal", "Trouble"}
STANDINGS = {**{way: {way} for way in WAYS}, "Open": OPEN, "Any": set(WAYS)}
NOW = "Rival.Now."             # days in a row that things have stood this way
IN_ALL = "Rival.InAll."       # days in all
COUNTS = (NOW, IN_ALL)

# The moments the rules send: the event or call it comes from, when, and how things can stand at that moment.
# A moment that ends in "." goes on with a row of DT_RivalMoves.
MOMENTS = {
    "Rival.Step.Watching": ("Rival.Step.Changed", "they learn the player's name", {"Quiet"}),
    "Rival.Step.Notice": ("Rival.Step.Changed", "trouble goes up a step, to the notice", {"Trouble", "Deal"}),
    "Rival.Step.Warning": ("Rival.Step.Changed", "trouble goes up a step, to the warning", {"Trouble", "Deal"}),
    "Rival.StepDown.Notice": ("Rival.Step.Changed", "trouble goes down a step, to the notice (`Before` is higher)", {"Trouble", "Deal"}),
    "Rival.StepDown.Watching": ("Rival.Step.Changed", "trouble goes down to nothing (`Before` is higher)", {"Quiet", "Deal"}),
    "Rival.Sign.": ("Rival.Sign.Shown", "the day before the crew's move", {"Trouble"}),
    "Rival.Move.": ("Rival.Move.Made", "the crew's move", {"Trouble"}),
    "Rival.Story.OverAboutYou": ("Rival.Story.Ended", "the crew's story about the player has worn off", OPEN),
    "Rival.Story.OverAboutThem": ("Rival.Story.Ended", "the player's story about the crew has worn off (`bByThem`)", OPEN),
    "Rival.Regular.Told": ("Rival.Regular.Told", "the crew made a regular an offer, and they showed the player the text", {"Trouble"}),
    "Rival.Regular.LeftForThem": ("Rival.Regular.Left", "the crew's offer worked (`bByThem`)", {"Trouble"}),
    "Rival.Deal.Offered": ("Rival.Deal.Offered", "there's a deal to be had: with the notice, and again once one is over", {"Trouble"}),
    "Rival.Deal.Signed": ("Rival.Deal.Signed", "the player signed it", {"Deal"}),
    "Rival.Deal.NeedsTwo": ("SignDeal", "with friends online, one of them said yes and nobody else has yet (`NeedsSecondKey`)", OPEN),
    "Rival.Deal.Line": ("Rival.Deal.Line", "the first day over the line", {"Deal"}),
    "Rival.Deal.BrokenByYou": ("Rival.Deal.Broken", "the player broke it: over the line too long, called off early, or a move of theirs was traced", {"Quiet", "Trouble"}),
    "Rival.Deal.BrokenByThem": ("Rival.Deal.Broken", "the crew broke it (`bByThem`)", {"Quiet", "Trouble"}),
    "Rival.Deal.Ended": ("Rival.Deal.Ended", "it ran out, and the player had said it would", {"Quiet", "Trouble"}),
    "Rival.Traced.": ("Rival.Move.Traced", "the crew worked out that a move was the player's", {"Trouble", "Deal", "Quiet"}),
    "Rival.SitDown.Done": ("AskForSitDown", "the player asked to sit down, and they said yes (`Done`)", {"Trouble", "Deal"}),
    "Rival.SitDown.TooSoon": ("AskForSitDown", "the player asked again inside a month (`TooSoon`)", {"Trouble", "Deal"}),
    "Rival.SitDown.NotNow": ("AskForSitDown", "there's nothing to sit down about (`NotNow`)", {"Quiet", "Deal", "Gone"}),
    "Rival.Crew.Folded": ("Rival.Crew.Folded", "two weeks with no money, and the crew is finished", {"Gone"}),
}
CALLS = {"SignDeal", "AskForSitDown"}       # functions, not events: the moment is what they answer
MOVE_MOMENTS = {"Rival.Sign.": ("Rival", "Both"), "Rival.Move.": ("Rival", "Both"), "Rival.Traced.": ("Player", "Both")}
# What OnlyIf and Unless can ask besides a flag the dialogue has set.
# The homes: it's always exactly one of them.
HALCYON, ELSEWHERE = "Rival.Home.Halcyon", "Rival.Home.Elsewhere"
ASKS = {HALCYON: "the player still lives in 4B", ELSEWHERE: "the player has moved out of 4B, to the house on Calder Street or anywhere after it"}
# What the dialogue tells the rules. The game acts on these.
ANSWERS = {
    "Rival.Answer.Sign": "the player said yes to the deal: call `SignDeal`. With friends online, get the second player's yes first",
    "Rival.Answer.LetItEnd": "the player doesn't want the deal renewed: call `RenewDeal` with no",
}
# What every player finds out, whichever way they play it, and however often they change their mind.
SECRETS = {
    "Story.Billie.Named": "who writes the cards",
    "Story.Pearl.Met": "what the bags are paying for",
    "Story.Rory.Told": "who R. was, and where he went",
    "Story.Billie.Met": "Billie, in person",
    "Story.Fifteen.Heard": "Plumber's missing rule",
    "Story.Jacket.Offered": "what number 114 is",
}
GONE_SECRETS = ("Story.Fifteen.Heard", "Story.Jacket.Offered")     # and what they still find out if the crew folds before the rest
# What the demo's story may have left the player knowing, and these scenes ask about.
FROM_THE_DEMO = ("Story.Secret.Found", "Story.Rival.NoteRead", "Story.Doreen.Cold")
# Everybody starts quiet. In plays of the real rules a player who grows gets the first notice 19 to 28 days after the crew learns their name, and the offer
# comes two days after that. So this is what each way of playing it looks like: from which day things stand how.
FIRST_NOTICE, FIRST_OFFER = 21, 2
PLAYED = {
    "Quiet": ((0, "Quiet"),),
    "Deal": ((0, "Quiet"), (FIRST_NOTICE, "Trouble"), (FIRST_NOTICE + FIRST_OFFER, "Deal")),
    "Trouble": ((0, "Quiet"), (FIRST_NOTICE, "Trouble")),
}
FOUND_BY = 84           # days: twelve weeks from the day they learn the player's name
FOUND_BY_ANYBODY = 126  # and eighteen for somebody who can't make up their mind
BALANCE = 0.75          # each way hears at least this share of what the fullest way does
# Moments that come more than once. Something is said every time.
AGAIN = ("Rival.Step.Notice", "Rival.StepDown.Notice", "Rival.StepDown.Watching", "Rival.Deal.Offered", "Rival.Deal.Signed", "Rival.Deal.NeedsTwo",
         "Rival.Deal.Line", "Rival.Deal.BrokenByYou", "Rival.Deal.BrokenByThem", "Rival.Deal.Ended", "Rival.Traced.SpreadWord", "Rival.Traced.LeanOnRegular",
         "Rival.SitDown.Done", "Rival.SitDown.TooSoon", "Rival.SitDown.NotNow", "Rival.Story.OverAboutYou", "Rival.Story.OverAboutThem")
SILENT = {("Rival.Step.Notice", "Deal"), ("Rival.StepDown.Notice", "Deal"), ("Rival.StepDown.Watching", "Deal")}      # a deal says it all
QUIET_MOMENTS = ("Rival.Sign.", "Rival.Move.")      # the crew never writes about its own move: the player notices the sign, and works out the rest
WRITTEN = ("Text", "Note", "Call", "Voicemail")
BOSS = "Billie"
# Single lines the game asks for by name.
REGULAR_LINES = {"RivalWarned": "let down once (Rival.Regular.Warned)", "RivalTookOffer": "the crew's offer worked (Rival.Regular.Left, by them)",
                 "RivalLeft": "let down twice (Rival.Regular.Left)", "RivalBack": "they text again (Rival.Regular.Back)"}
CREW_LINES = {"Hello": "the first time they meet", "Why": "why they do it", "Yes": "the player goes along", "No": "the player doesn't", "Sign": "the day before a move",
              "After": "the day after one", "Goodbye": "they're finished"}
PASSING = "Passing"
# Words in a line that are true because of a number in a table: the row, the words, the table, its row and column, and the number the words stand for.
SAID = [
    ("Quiet_Invite_01", "closes at seven", PLACES, "DryCleaner", "CloseHour", 19),
    ("Deal_Invite_01", "after seven", PLACES, "DryCleaner", "CloseHour", 19),
    ("Billie_Ticket_10", "seven people", CREWS, "Pressers", "Members", 7),
    ("Gone_Billie_05", "seven people", CREWS, "Pressers", "Members", 7),
]


def rows_of(table: str) -> dict[str, dict[str, str]]:
    return check_data.tables_read[table].rows


def order(release: str) -> int:
    return check_data.RELEASES.index(release)


def stage_of(person: str) -> str:
    """The first stage somebody is in: the demo's cast arrives with the demo versions."""
    people = rows_of(PEOPLE)
    return check_data.VERSION_FOLDS[int(people[person]["Version"])] if person in people else rows_of(CAST)[person]["Release"]


def there(row: dict[str, str]) -> bool:
    return row["Release"] == STAGE


def moment(tag: str):
    """What MOMENTS says about a tag, and the move it names if it names one. (None, "") for anything else."""
    if tag in MOMENTS:
        return MOMENTS[tag], ""
    start = next((start for start in MOVE_MOMENTS if tag.startswith(start)), None)
    return (MOMENTS[start], tag[len(start):]) if start else (None, "")


def check(by_scene: dict[str, list[dict[str, str]]], lines: list[dict[str, str]], always_sent) -> None:
    """Every rule for the rival crews' story that isn't true of every table of scenes."""
    check_people(by_scene, lines)
    if check_moments(by_scene):
        check_ways(by_scene, always_sent)
    check_lines(lines)
    check_said(by_scene)
    check_writing(by_scene, lines)


def check_people(by_scene, lines) -> None:
    cast, crews = rows_of(CAST), rows_of(CREWS)
    for name, row in cast.items():
        for other in (PEOPLE, CAUGHT_CAST):
            if name in rows_of(other):
                problem(f"Data/{CAST}, row {name}", f"is in {Path(other).stem} already. One person has one row.")
        if order(row["Release"]) < order(crews[row["Crew"]]["Release"]):
            problem(f"Data/{CAST}, row {name}, Release", f"is {row['Release']}, and the {crews[row['Crew']]['DisplayName']} aren't in the game before {crews[row['Crew']]['Release']}.")
    for name, crew in crews.items():
        boss = next((row for row in cast.values() if row["Crew"] == name and row["DisplayName"] == crew["BossName"]), None)
        if boss is None and name == "Splinter":
            boss = next((row for row in cast.values() if row["Crew"] == name), None)     # whoever is loudest this week
        if boss is None:
            problem(f"Data/{CAST}", f"needs a row for {crew['BossName']}, who runs {crew['DisplayName']} (DT_RivalCrews): a face and a voice for every crew.")
        elif boss["Age"] != crew["BossAge"]:
            problem(f"Data/{CAST}, row {boss['Name']}, Age", f"is {boss['Age']}, and BossAge of {name} in DT_RivalCrews is {crew['BossAge']}.")
    for row in [*(row for rows in by_scene.values() for row in rows), *lines]:
        stage = stage_of(row["Speaker"])
        if order(stage) > order(row["Release"]):
            problem(f"{row['_where']}, Speaker", f"{row['Speaker']} isn't in the game before {stage}, and this line is for {row['Release']}.")


def check_moments(by_scene) -> bool:
    """No scene waits for something that never happens. False if one does."""
    before = len(check_data.problems)
    sends = {row["Event"] for rows in by_scene.values() for row in rows if row["Event"]}
    elsewhere, asked_elsewhere = set(), set()
    for table in (STORY, CAUGHT_SCENES):
        for row in rows_of(table).values():
            elsewhere |= {row["Event"]} - {""}
            asked_elsewhere |= {row["StartsOn"], row["OnlyIf"]} - {""}
    real = check_data.ROOT / RULES
    names = re.search(r"EventNames\[EventCount\] = \{(.*?)\};", real.read_text(encoding="utf-8"), re.S) if real.exists() else None
    names = set(re.findall(r'"([\w.]+)"', names.group(1))) if names else set()
    if not names:
        problem(str(RULES), "has no list called EventNames any more, so nobody can tell which moments are real. Ask Claude.")
    for tag, (source, when, _) in MOMENTS.items():
        if names and source not in CALLS and source not in names:
            problem("Tools/rival_story.py, MOMENTS", f"{tag} comes from {source}, and the rules send no such event (EventNames in {RULES.name}).")
    moves = rows_of(MOVES)
    for scene, rows in by_scene.items():
        first = rows[0]
        where, starts, standing = first["_where"], first["StartsOn"], first["Standing"]
        what, move = moment(starts)
        if not starts:
            problem(f"{where}, StartsOn", "is empty, so this scene never plays")
        elif starts.startswith(COUNTS):
            way = starts.rsplit(".", 1)[1]
            if way not in OPEN:
                problem(f"{where}, StartsOn", f"{starts} isn't a way things can stand. {check_data.pick(way, sorted(OPEN))}")
            elif standing != way:
                problem(f"{where}, Standing", f"is {standing}, and a scene that counts days of {way} needs {way}.")
            elif first["DaysLater"] == "0":
                problem(f"{where}, DaysLater", "is 0, so this plays the moment things change. Start it on the event that changed them.")
            elif starts.startswith(IN_ALL) and first["bOnce"] != "True":
                problem(f"{where}, bOnce", "is False, and a scene that counts days in all is due every day from then on. Put True")
        elif what:
            source, when, possible = what
            if not possible & STANDINGS[standing]:
                problem(f"{where}, Standing", f"is {standing}, and {starts} only comes when it's {' or '.join(sorted(possible))}, so this never plays.")
            if move or starts.endswith("."):
                row, who = moves.get(move), next(who for start, who in MOVE_MOMENTS.items() if starts.startswith(start))
                if row is None:
                    problem(f"{where}, StartsOn", f"{starts} names no row of DT_RivalMoves. {check_data.pick(move, list(moves))}")
                elif row["Who"] not in who or order(row["Release"]) > order(first["Release"]):
                    problem(f"{where}, StartsOn", f"{move} is a move for {row['Who']} from {row['Release']} (DT_RivalMoves), so {starts} never comes in {first['Release']}.")
        elif starts not in sends | elsewhere | asked_elsewhere:
            problem(f"{where}, StartsOn", f"nothing sends {starts}. If the rules do, add it to MOMENTS in Tools/rival_story.py and say when it comes")
        for field in ("OnlyIf", "Unless"):
            tag = first[field]
            if tag and tag not in sends | elsewhere | asked_elsewhere | set(ASKS):
                problem(f"{where}, {field}", f"nothing sets {tag}. It has to be an event the dialogue sends, or one of ASKS in Tools/rival_story.py")
            elif tag and moment(tag)[0]:
                problem(f"{where}, {field}", f"{tag} is a moment, not something that stays true. Use Standing, or a flag the dialogue sets")
        for row in rows:
            tag = row["Event"]
            if tag and (moment(tag)[0] or tag.startswith(COUNTS)):
                problem(f"{row['_where']}, Event", f"{tag} comes from the rules, so the dialogue can't send it")
            elif tag.startswith("Rival.") and tag not in ANSWERS:
                problem(f"{row['_where']}, Event", f"nobody listens for {tag}. Add it to ANSWERS in Tools/rival_story.py and say what it means")
            if row is not first and (row["DaysLater"] != "0" or row["Unless"]):
                problem(row["_where"], "DaysLater and Unless belong on the scene's first row only. Put 0, and leave Unless empty.")
            if row["Speaker"] == BOSS and row["Channel"] in WRITTEN and starts.startswith(QUIET_MOMENTS):
                problem(f"{row['_where']}, StartsOn", "has the crew writing about their own move. They never do: the player notices the sign, or somebody says something.")
        talks = first["Channel"] == "Talk"
        chained = starts in sends or first["OnlyIf"] == HALCYON       # it goes on from another talk, or it's on the Halcyon's own stairs
        if talks and first["Place"] == "None" and not chained:
            problem(f"{where}, Place", "is None. Two people have to be standing somewhere: a row of DT_Places")
        elif not talks and first["Place"] != "None":
            problem(f"{where}, Place", f"is {first['Place']}, and only a Talk happens at a place. Put None")
    # What only happens in one home has a twin for the other: a sign, most of all.
    homes = defaultdict(dict)
    for scene, rows in by_scene.items():
        if rows[0]["OnlyIf"] in ASKS:
            homes[rows[0]["StartsOn"]].setdefault(rows[0]["OnlyIf"], rows[0])
    for starts, found in homes.items():
        for tag in ASKS:
            if tag not in found:
                first = next(iter(found.values()))
                problem(f"{first['_where']}, OnlyIf", f"is {first['OnlyIf']}, and nothing on {starts} has {tag}, so nothing happens at that moment if {ASKS[tag]}")
    for tag in ANSWERS:
        if tag not in sends:
            problem(f"Data/{SCENES}", f"sends no {tag}, and the game listens for it")
    deal = rows_of(DEALS)["KeepYourSide"]
    if float(deal["MinRespect"]) > 0 or float(deal["MaxGrudge"]) < 100:
        problem(f"Data/{DEALS}, row KeepYourSide", "can be refused now (MinRespect, MaxGrudge), and Billie has no line for that. Ask Claude to write one.")
    return len(check_data.problems) == before


class Telling:
    """One player's rival story, a day at a time: what plays, and what it gives away. `sent` is what each scene always sends."""

    def __init__(self, by_scene, sent: dict[str, set[str]], flags=()):
        self.scenes, self.sent = {name: rows for name, rows in by_scene.items() if there(rows[0])}, sent
        # What starts on each event, in the table's order. Looked up every day of every way of playing it, so it's sorted once.
        self.starting: dict[str, list[str]] = {}
        for name, rows in self.scenes.items():
            self.starting.setdefault(rows[0]["StartsOn"], []).append(name)
        self.flags, self.done, self.log = set(flags), set(), []
        self.waiting: list[tuple[int, str]] = []       # the day it's due, and the scene
        self.places: list[str] = []                    # conversations waiting at a place for the player to come by
        self.way, self.day = "", 0
        self.in_all: Counter[str] = Counter()          # days in all that things have stood each way

    def can(self, name: str) -> bool:
        first = self.scenes[name][0]
        return (self.way in STANDINGS[first["Standing"]] and not (first["bOnce"] == "True" and name in self.done)
                and (not first["OnlyIf"] or first["OnlyIf"] in self.flags) and first["Unless"] not in self.flags)

    def happens(self, tag: str) -> None:
        """What starts on this event right now plays, and what comes later is put down for its day."""
        now = self.starting.get(tag, [])
        self.waiting += [(self.day + int(self.scenes[name][0]["DaysLater"]), name) for name in now if self.scenes[name][0]["DaysLater"] != "0"]
        self.due([name for name in now if self.scenes[name][0]["DaysLater"] == "0"])

    def due(self, names) -> None:
        for name in [name for name in names if self.can(name)]:       # all asked before any plays
            if self.scenes[name][0]["Place"] == "None":
                self.play(name)
            elif name not in self.places:
                self.places.append(name)

    def play(self, name: str) -> None:
        self.done.add(name)
        self.log.append((self.day, name))
        for tag in sorted(self.sent[name]):
            self.flags.add(tag)
            self.happens(tag)

    def look_again(self, dropped) -> None:
        """The player never came by, and now it doesn't fit any more: whoever else starts on the same event and day gets their turn."""
        for first in dropped:
            if not first["StartsOn"].startswith(COUNTS):       # those come round by themselves
                self.due([name for name in self.starting[first["StartsOn"]] if self.scenes[name][0]["DaysLater"] == first["DaysLater"]])

    def leave(self) -> None:
        """Nobody goes on waiting for a conversation that doesn't fit any more."""
        dropped = [self.scenes[name][0] for name in self.places if not self.can(name)]
        self.places = [name for name in self.places if self.can(name)]
        self.look_again(dropped)

    def turn(self, way: str) -> None:
        """Things stand differently from today."""
        self.waiting = [(due, name) for due, name in self.waiting if not self.scenes[name][0]["StartsOn"].startswith(NOW)]
        first_time, self.way = not self.way, way
        self.leave()
        if first_time:
            self.happens("Rival.Step.Watching")
        for tag in {"Trouble": ("Rival.Step.Notice", "Rival.Deal.Offered"), "Deal": ("Rival.Deal.Signed",), "Gone": ("Rival.Crew.Folded",)}.get(way, ()):
            self.happens(tag)
        self.happens(NOW + way)

    def next_day(self, out: bool = True) -> None:
        """A day passes. `out`: the player goes by the bus stop and the shop, and one conversation there plays: the boss first, then whoever has waited longest."""
        self.day += 1
        self.in_all[self.way] += 1
        due = [name for day, name in self.waiting if day <= self.day]
        self.waiting = [(day, name) for day, name in self.waiting if day > self.day]
        self.due(due + [name for name in self.starting.get(IN_ALL + self.way, []) if int(self.scenes[name][0]["DaysLater"]) <= self.in_all[self.way]])
        self.leave()
        if out and self.places:
            next_up = next((name for name in self.places if self.scenes[name][0]["Speaker"] == BOSS), self.places[0])
            self.places.remove(next_up)
            self.play(next_up)


def tell(by_scene, sent, days: int, *ways: tuple[int, str], out=lambda told: True, flags=()) -> Telling:
    """Plays the story out for `days` days. `ways` says from which day things stand how, and `out` whether the player goes out that day."""
    told, turns = Telling(by_scene, sent, flags), dict(ways)
    told.turn(turns.get(0, "Quiet"))
    for day in range(1, days + 1):
        told.next_day(out(told))
        if day in turns:
            told.turn(turns[day])
    return told


def heard(told: Telling) -> int:
    """How many lines that player sat through, at most one of each."""
    return sum(len(told.scenes[name]) for name in {name for _, name in told.log})


def check_ways(by_scene, always_sent) -> None:
    where = f"Data/{SCENES}"
    sent = {name: always_sent(rows) for name, rows in by_scene.items()}
    # Whichever way a player keeps to, wherever they live, and however often they change their mind, they find out everything there is to find out.
    said: set[str] = set()

    def complete(told: Telling, story: str, wanted=SECRETS) -> None:
        for flag in wanted:
            if flag not in told.flags and flag not in said:
                said.add(flag)
                problem(where, f"never tells a player who {story} {SECRETS[flag]} ({flag})")
        twice = [name for name, times in Counter(name for _, name in told.log).items() if times > 1 and told.scenes[name][0]["bOnce"] == "True"]
        if twice:
            problem(where, f"plays {twice[0]} twice")

    words = {"Quiet": "stays small", "Deal": "signs the deal", "Trouble": "says no"}
    lengths = {}
    for way, played in PLAYED.items():
        for home in ASKS:
            told = tell(by_scene, sent, FOUND_BY, *played, flags=(home,))
            complete(told, words[way] if home == HALCYON else f"{words[way]} and has moved out of 4B")
            lengths.setdefault(way, heard(told))
            complete(tell(by_scene, sent, FOUND_BY, *played, flags=(*FROM_THE_DEMO, home)), f"found everything there was to find in the demo, and {words[way]},")
    for way, played in PLAYED.items():
        since = played[-1][0]       # the day this way began
        for other in sorted(OPEN - {way}):
            for day in range(since + 1, since + FOUND_BY):
                complete(tell(by_scene, sent, day + FOUND_BY, *played, (day, other), flags=(HALCYON,)), f"goes from {way} to {other} on day {day}")
            # Nobody goes out every day. Staying in until things change can't lose a player anything, before they've met Billie or after.
            for day in range(since + 1, since + FOUND_BY, 7):
                complete(tell(by_scene, sent, day + FOUND_BY, *played, (day, other), out=lambda told, day=day: told.day >= day, flags=(HALCYON,)),
                         f"stays in for {day} days, up to {way}, and then it's {other}")
                complete(tell(by_scene, sent, 2 * FOUND_BY + day, *played, (FOUND_BY + day, other), flags=(HALCYON,),
                              out=lambda told, day=day: "Story.Billie.Met" not in told.flags or told.day >= FOUND_BY + day),
                         f"meets Billie in {way} and stays in for weeks, and then it's {other}")
        for day in range(since + 1, since + FOUND_BY, 7):
            complete(tell(by_scene, sent, day + 30, *played, (day, "Gone"), flags=(HALCYON,)), f"outlasts them on day {day} of {way}", GONE_SECRETS)
    # Somebody who can't make up their mind, changing it again and again, every few days or every few weeks.
    for turns in (("Trouble", "Deal"), ("Trouble", "Quiet"), ("Deal", "Quiet"), ("Trouble", "Deal", "Quiet"), ("Deal", "Trouble", "Quiet")):
        for every in range(1, FOUND_BY // 2):
            days = range(FIRST_NOTICE, FOUND_BY_ANYBODY, every)
            ways = ((0, "Quiet"), *((day, turns[number % len(turns)]) for number, day in enumerate(days)))
            complete(tell(by_scene, sent, FOUND_BY_ANYBODY, *ways, flags=(HALCYON,)), f"changes their mind every {every} days ({', '.join(turns)}, and again)")
    for way, lines in lengths.items():
        if lines < BALANCE * max(lengths.values()):
            problem(where, f"tells the {way} way in {lines} lines and another in {max(lengths.values())}. No way of playing it should get the thin one")
    # Something is said every time a moment comes round again, whatever has been said before.
    known = {"Story.Billie.Named", "Story.Billie.Met"}
    for tag in AGAIN:
        for way in sorted(moment(tag)[0][2]):
            for flags in (set(), {"Story.Billie.Named"}, known):
                told = Telling(by_scene, sent, flags)
                told.way = way
                for time in range(1, 4):
                    log = len(told.log)
                    told.happens(tag)
                    for _ in range(3):
                        told.next_day()
                    if len(told.log) == log and (tag, way) not in SILENT:
                        problem(where, f"has nothing for {tag} the {('first', 'second', 'third')[time - 1]} time, when things stand at {way}")
                        break


def check_lines(lines) -> None:
    said = defaultdict(list)
    for row in lines:
        said[row["Speaker"], row["Situation"]].append(row)
    asked = set()

    def need(who: str, situation: str, why: str) -> None:
        asked.add((who, situation))
        if (who, situation) not in said:
            problem(f"Data/{LINES}", f"needs a {who} line with Situation {situation}: {why}")

    for who, row in rows_of(CUSTOMERS).items():
        if row["bIsUndercover"] != "True":      # the crew never courts an undercover officer
            for situation, why in REGULAR_LINES.items():
                need(who, situation, why)
    for who, row in rows_of(CAST).items():
        if there(row):
            need(who, PASSING, "walking past them once they've met")
            if not any(line["Standing"] in ("Any", "Open") for line in said[who, PASSING]):
                problem(f"Data/{LINES}", f"has no {PASSING} line for {who} that fits however things stand")
        else:
            for situation, why in CREW_LINES.items():
                need(who, situation, why)
    for (who, situation), rows in said.items():
        if (who, situation) not in asked:
            problem(rows[0]["_where"], f"nothing asks for a {who} line called {situation}, so it never plays")


def check_said(by_scene) -> None:
    rows = {row["Name"]: row for scene in by_scene.values() for row in scene}
    for name, words, table, key, column, value in SAID:
        row, now = rows.get(name), rows_of(table)[key][column]
        if row is None or words not in row["Line"]:
            problem("Tools/rival_story.py, SAID", f"says {name} has the words \"{words}\", and it doesn't. Change SAID to match the line.")
        elif float(now) != value:
            problem(row["_where"], f"says \"{words}\", and {column} of {key} in {Path(table).stem} is {now}")
    lasts = int(rows_of(DEALS)["KeepYourSide"]["LastsDays"])
    notice = by_scene.get("Deal_ThreeDays")
    if notice and int(notice[0]["DaysLater"]) != lasts - 3:
        problem(f"{notice[0]['_where']}, DaysLater", f"should be {lasts - 3}, three days before the deal runs out (LastsDays of KeepYourSide is {lasts})")


def check_writing(by_scene, lines) -> None:
    """A text sounds like the person who sends it: the same rules as the phone's own (DT_PhoneContacts)."""
    contacts = {row["Character"]: row for row in rows_of(CONTACTS).values() if row["Character"] != "None" and row["Name"] != "LennysSister"}
    names = {word for table in (PEOPLE, CAUGHT_CAST, CAST) for row in rows_of(table).values() for word in row["DisplayName"].split()}
    for row in [*(row for rows in by_scene.values() for row in rows), *lines]:
        if row["Channel"] != "Text":
            continue
        contact = contacts.get(row["Speaker"])
        if contact is None:
            problem(f"{row['_where']}, Speaker", f"{row['Speaker']} sends a text and has no row in DT_PhoneContacts to say how they write.")
            continue
        wrong = check_data.phone_style_problem(contact, row["Line"], "Text", names)
        if wrong:
            problem(f"{row['_where']}, Line", f"{wrong} Their style is in DT_PhoneContacts, row {contact['Name']}.")
    for row in (row for rows in by_scene.values() for row in rows):
        if row["Speaker"] == BOSS and row["Channel"] == "Note" and row["Line"] != row["Line"].upper():
            problem(f"{row['_where']}, Line", "is one of Billie's cards, and she writes those in capitals.")
        if row["Speaker"] == BOSS and row["Channel"] == "Note" and not row["Line"].startswith("114. "):
            problem(f"{row['_where']}, Line", "is one of Billie's cards, and every one starts with its number, 114.")


def script_md(by_scene, lines, tokens, story, always_sent) -> str:
    """docs/story/rival-script.md. `story` is Tools/story.py, which knows how a script looks."""
    out: list[str] = []
    w = out.append
    md_escape, channels = story.md_escape, story.CHANNELS
    display = {name: row["DisplayName"] for table in (PEOPLE, CAST) for name, row in rows_of(table).items()}
    places = rows_of(PLACES)
    w("# Felonious Activity: the rival crews' script")
    w("")
    w("*Made by `python3 Tools/story.py build` from [DT_RivalScenes](../../Data/Story/DT_RivalScenes.csv), "
      "[DT_RivalLines](../../Data/Story/DT_RivalLines.csv) and [DT_RivalCast](../../Data/Story/DT_RivalCast.csv). "
      "Don't edit this file: change the tables and run the build again.*")
    w("")
    w("Everything the rival crews say, and what people say about them. The Pressers come first and have a whole story, for stage 3. The five later crews have a face, a voice "
      "and seven moments each. Who they are and why is [the rival crews' story](rival-story.md). Words in braces, like {DealShare}, are filled in by the game.")
    w("")
    w("## Who's who")
    w("")
    for name, row in rows_of(CAST).items():
        w(f"**{row['DisplayName']}**, {row['Age']} · {rows_of(CREWS)[row['Crew']]['DisplayName']} · {row['Release'].replace('Stage', 'stage ').replace('Update', 'update ')} · `{name}`  ")
        w(f"{row['Role']}  ")
        w(f"**Wants:** {row['Wants']}  ")
        w(f"**Because:** {row['Because']}  ")
        w(f"**Look:** {row['Look']}  ")
        w(f"**Voice:** {row['Voice']}")
        w("")
    w("## Three ways through")
    w("")
    w(f"Which scenes come on which day, counted from the day the Pressers learn the player's name. Everybody starts quiet. The second and third columns get the first notice "
      f"on day {FIRST_NOTICE}, and the second one signs {FIRST_OFFER} days later. In plays of the real rules a player who grows gets that notice on day 19 to 28. It's for somebody "
      "who still lives in 4B, goes past the bus stop and the shop every day, and never asks to sit down. What happens because of a move, a broken deal or a sit-down comes on top.")
    w("")
    sent = {name: always_sent(rows) for name, rows in by_scene.items()}
    tellings = {way: tell(by_scene, sent, FOUND_BY, *PLAYED[way], flags=(HALCYON,)) for way in ("Quiet", "Deal", "Trouble")}
    w("| Day | Stays small | Signs the deal | Says no |")
    w("| --- | --- | --- | --- |")
    for day in range(FOUND_BY + 1):
        cells = [", ".join(name for when, name in told.log if when == day) for told in tellings.values()]
        if any(cells):
            w(f"| {day} | " + " | ".join(cells) + " |")
    w("| **Lines** | " + " | ".join(str(heard(told)) for told in tellings.values()) + " |")
    w("")
    w("## What the phone says already")
    w("")
    w("These come on the same moments, from the phone's own tables ([DT_PhoneItems](../../Data/Phone/DT_PhoneItems.csv) and [DT_PhoneLines](../../Data/Phone/DT_PhoneLines.csv)). "
      "The crew's first message of a notice and of a warning is here, and not among the scenes.")
    w("")
    told = defaultdict(list)
    for row in rows_of(PHONE_LINES).values():
        told[row["Item"]].append(row)
    for name, item in rows_of(ITEMS).items():
        kind = {"RivalStep": "Rival.Step.", "RivalMove": "Rival.Move."}.get(item["ReactsTo"])
        if kind is None or not told[name]:
            continue
        days = int(item["WaitDays"])
        w(f"### {name}")
        w("")
        w(f"*{channels[told[name][0]['Channel']]} · " + (f"on `{kind}{item['Trigger']}`" if days == 0 else f"{days} day{'s' if days > 1 else ''} after `{kind}{item['Trigger']}`") + "*")
        w("")
        who = rows_of(CONTACTS)[item["Contact"]]["ShownAs"]
        out.extend(story.scene_md([{**row, "Speaker": who, "Event": "", "Choice3": "", "Choice3Next": ""} for row in told[name]], {}))
        w("")
    w("## Scenes")
    w("")
    w("Scenes that start on the same event play one after the other, in this order. **▸** marks a choice the player picks; **→** jumps to a numbered line. "
      "A scene plays once in a run unless it says **every time**.")
    w("")
    for scene, rows in by_scene.items():
        first = rows[0]
        days = int(first["DaysLater"])
        starts = first["StartsOn"]
        when = [channels[first["Channel"]]]
        if starts.startswith(NOW):
            when.append(f"day {days} of `{starts}`")
        elif starts.startswith(IN_ALL):
            when.append(f"from day {days} of `{starts}`")
        else:
            when.append(f"on `{starts}`" if days == 0 else f"{days} day{'s' if days > 1 else ''} after `{starts}`")
        if first["Place"] != "None":
            when.append(f"at {places[first['Place']]['DisplayName']}")
        if first["Standing"] != "Any" and not starts.startswith(COUNTS):
            when.append(f"while it's {first['Standing']}")
        if first["OnlyIf"]:
            when.append(f"only if `{first['OnlyIf']}`")
        if first["Unless"]:
            when.append(f"not if `{first['Unless']}`")
        if first["bOnce"] != "True":
            when.append("**every time**")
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
        groups[row["Speaker"]][row["Situation"], row["Channel"], row["Standing"]].append(row)
    for speaker, situations in groups.items():
        w(f"### {display[speaker]}")
        w("")
        for (situation, channel, standing), rows in situations.items():
            note = next((row["Note"] for row in rows if row["Note"]), "")
            late = "" if there(rows[0]) else f"from {rows[0]['Release'].replace('Stage', 'stage ').replace('Update', 'update ')} · "
            w(f"**{situation}** · {late}{channels[channel]}" + ("" if standing == "Any" else f" · while it's {standing}") + (f"  \n*{md_escape(note)}*" if note else ""))
            w("")
            for row in rows:
                w(f"- {md_escape(row['Line'])}")
            w("")
    w("## What the game tells the story")
    w("")
    w("| Moment | Comes from | When |")
    w("| --- | --- | --- |")
    for tag, (source, when, _) in MOMENTS.items():
        w(f"| `{tag}`{'… and a row of DT_RivalMoves' if tag.endswith('.') else ''} | `{source}` | {when} |")
    w("")
    w("How things stand. `Rival.Now.` and one of the first three counts the days in a row that they've stood that way. `Rival.InAll.` counts those days in all: a change only stops "
      "it for a while, and from its day on the scene is due whenever things stand that way, until it has played. `Open` is any of the first three, and `Any` is all four.")
    w("")
    w("| Standing | True when |")
    w("| --- | --- |")
    for way, when in WAYS.items():
        w(f"| `{way}` | {when} |")
    w("")
    w("A scene can also ask about every `Story.` flag the dialogue has set, and:")
    w("")
    for tag, when in ASKS.items():
        w(f"- `{tag}`: {when}")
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
