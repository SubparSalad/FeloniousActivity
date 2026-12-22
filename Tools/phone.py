#!/usr/bin/env python3
"""Shows what the phone would say on each day of the demo, and writes the phone's script.

Who writes, how, what about and when is in Data/Phone. The design is docs/story/phone.md.

Usage (works in fish and bash):
  python3 Tools/phone.py              the 14 days of the demo, as one player might get them
  python3 Tools/phone.py 7            the same for another player: any number is a different game
  python3 Tools/phone.py SmellLeak    who writes to you about something that has happened
  python3 Tools/phone.py Kai          how one of them writes, and everything they can send
  python3 Tools/phone.py list         everybody and everything you can ask for

docs/story/phone-script.md, every message in one place, is written by "python3 Tools/story.py build".

It uses only Python's standard library.
"""

from __future__ import annotations

import importlib
import random
import sys
from dataclasses import dataclass, field
from pathlib import Path
from typing import NamedTuple

sys.path.insert(0, str(Path(__file__).resolve().parent))
check_data = importlib.import_module("check-data")

SCENES = "Story/DT_StoryScenes.csv"
CHARACTERS = "Story/DT_Characters.csv"
GAME_RULES = "Core/DT_GameRules.csv"
CUSTOMERS = "Economy/DT_Customers.csv"
READS = (check_data.PHONE_CONTACTS, check_data.PHONE_ITEMS, check_data.PHONE_LINES, check_data.PHONE_RULES, SCENES, CHARACTERS, GAME_RULES, CUSTOMERS,
         check_data.BRANDS, *(table for table in check_data.PHONE_REACTS.values() if table))
OTHER_LIST = ("Stranger", "Ad")     # whose threads are on the phone's Other list
KIND_WORDS = {"Warning": "a warning", "Tip": "useful", "Notice": "a notice", "Chat": "", "WrongNumber": "a wrong number", "Spam": "an ad"}
WHO_WORDS = {"Anyone": "", "CameByToday": "only if they came by that day", "Them": "only if it was them", "NotTheirFriend": "not if it was somebody they sent"}


def rows_of(table: str) -> dict[str, dict[str, str]]:
    return check_data.tables_read[table].rows


def lines_of(item: str) -> list[dict[str, str]]:
    return [{"Name": name, **row} for name, row in rows_of(check_data.PHONE_LINES).items() if row["Item"] == item]


def demo_days() -> int:
    return int(rows_of(GAME_RULES)["FullDemo"]["DemoLengthDays"])


def story_days(channels: tuple[str, ...] = ("Text", "Voicemail")) -> dict[int, dict[str, list[str]]]:
    """The scenes with a day of their own: day, then who's in it, then the scenes."""
    days: dict[int, dict[str, list[str]]] = {}
    for row in rows_of(SCENES).values():
        if row["Day"] and row["Channel"] in channels:
            days.setdefault(int(row["Day"]), {}).setdefault(row["Speaker"], []).append(row["Scene"])
    return days


class Happened(NamedTuple):
    """Something that somebody could write about: the day it happened, and which regular it was about, if it was about one."""
    day: int
    who: str = ""


@dataclass
class Player:
    """What the server knows about one game when it picks."""
    happened: dict[tuple[str, str], Happened] = field(default_factory=dict)    # such as ("HeatEvent", "SmellLeak")
    true: set[str] = field(default_factory=lambda: {"Story.Stranger.Coming"})   # the story flags that are set. This player said yes to Kai's friend.
    owns: set[str] = field(default_factory=set)         # rows of DT_Equipment
    stayed_away: set[str] = field(default_factory=set)  # the regulars who didn't come to the door on the day it happened
    sent: dict[str, int] = field(default_factory=dict)  # each message that has been sent, and the last day it was


def everyday(item: dict[str, str]) -> bool:
    """True for a message that waits its turn. The others answer something that happened, and nothing everyday can take their place."""
    return item["ReactsTo"] in check_data.PHONE_EVERYDAY


def pick_day(day: int, player: Player, busy: set[str], dice: random.Random, version: int = 6) -> list[str]:
    """What arrives on one day besides orders and scenes: the rules of docs/story/phone.md, in the order the server follows them.

    busy: the names on the screen (ShownAs) of everybody who has a scene today, on the phone or at the door."""
    items, contacts, rules, sent = rows_of(check_data.PHONE_ITEMS), rows_of(check_data.PHONE_CONTACTS), rows_of(check_data.PHONE_RULES), player.sent

    def true_for(item: dict[str, str], what: Happened) -> bool:
        if item["Who"] == "Them":
            return what.who == item["Contact"]
        if item["Who"] == "CameByToday":
            return item["Contact"] not in player.stayed_away
        if item["Who"] == "NotTheirFriend" and what.who:
            return rows_of(CUSTOMERS)[what.who]["ReferredBy"] != item["Contact"]
        return True

    def ready(name: str) -> bool:
        item, contact = items[name], contacts[items[name]["Contact"]]
        if not 0 < int(item["Version"]) <= version or day < max(int(item["FromDay"]), int(contact["FromDay"]), int(rules[item["Kind"]]["FromDay"])):
            return False
        if name in sent and (item["AgainDays"] == "0" or day - sent[name] < int(item["AgainDays"])):
            return False
        if item["Follows"] != "None" and sent.get(item["Follows"], day) >= day:
            return False
        if item["OnlyIf"] != "None" and item["OnlyIf"] not in player.true or item["Unless"] in player.owns:
            return False
        if item["ReactsTo"] in ("None", "Likes"):
            return True
        what = player.happened.get((item["ReactsTo"], item["Trigger"]))
        return what is not None and 0 <= day - what.day - int(item["WaitDays"]) <= int(item["FreshDays"]) and true_for(item, what)

    def order(name: str) -> tuple[int, float]:
        item = items[name]
        turn = (0 if not everyday(item) else 1 if item["ReactsTo"] != "None" else 2 if item["Kind"] == "WrongNumber" and item["FromDay"] != "0"
                else 3 if item["Follows"] != "None" else 4)
        return turn, dice.random()

    def room_for(name: str) -> bool:
        kind, contact = items[name]["Kind"], items[name]["Contact"]
        if not everyday(items[name]):
            same_day = [other for other in sent if sent[other] == day and items[other]["Kind"] == kind and not everyday(items[other])]
            return len(same_day) < int(rules[kind]["MostPerDay"])
        if contacts[contact]["ShownAs"] in busy:
            return False
        for limit, same in ((kind, lambda other: items[other]["Kind"] == kind), ("AnyExtra", lambda other: rules[items[other]["Kind"]]["bCounts"] == "True"),
                            ("SameContact", lambda other: items[other]["Contact"] == contact)):
            rule = rules[limit]
            days = [sent[other] for other in sent if same(other)]
            if days.count(day) >= int(rule["MostPerDay"]) or day < int(rule["FromDay"]):
                return False
            if any(0 < day - then <= int(rule["DaysBetween"]) for then in days):
                return False
        return True

    def as_it_happens(name: str) -> bool:
        what = player.happened.get((items[name]["ReactsTo"], items[name]["Trigger"]))
        return not everyday(items[name]) and items[name]["WaitDays"] == "0" and what.day == day

    today = []
    waiting = sorted(filter(ready, items), key=order)
    # The morning's pick first. What happens later that day comes on top of it.
    for name in sorted(waiting, key=as_it_happens):
        if room_for(name):
            sent[name] = day
            today.append(name)
    return today


def play(seed: int, player: Player | None = None) -> dict[int, list[str]]:
    """Fourteen days of the demo: each day, and the messages that arrive."""
    dice, player, contacts = random.Random(seed), player or Player(), rows_of(check_data.PHONE_CONTACTS)
    scenes = story_days(("Text", "Voicemail", "Door"))
    return {day: pick_day(day, player, {contacts[who]["ShownAs"] for who in scenes.get(day, {}) if who in contacts}, dice)
            for day in range(1, demo_days() + 1)}


def when_sent(item: dict[str, str]) -> str:
    """What makes a message come up, in words. Empty for an everyday one."""
    reacts, trigger, wait = item["ReactsTo"], item["Trigger"], int(item["WaitDays"])
    if reacts == "None":
        return ""
    if reacts == "Likes":
        return "once you can choose what to grow"
    if reacts == "Weather":
        return f"on a day of {trigger.lower()}" if trigger != "Dry" else "on a dry day"
    after = f" `{trigger}`" if reacts != "PhoneCall" else f" getting home, if the one call was `{trigger}`"
    start = f"{-wait} day{'s' if wait < -1 else ''} before" if wait < 0 else "the same day as" if not wait else "the day after" if wait == 1 else f"{wait} days after"
    if reacts == "StoryEvent":
        return start + after
    named = rows_of(check_data.PHONE_REACTS[reacts])[trigger].get("DisplayName", "")
    return start + after + (f": {named[0].lower()}{named[1:]}" if named else "")


def written(item: str) -> list[str]:
    """A message as list lines, with the answers and where each one leads."""
    own = {row["Name"]: row for row in lines_of(item)}
    out: list[str] = []

    def follow(name: str, depth: int) -> None:
        while name:
            row, pad = own[name], "  " * depth
            out.append(f"{pad}- {'(voicemail) ' if row['Channel'] == 'Voicemail' else ''}{row['Line']}")
            for number in "12":
                if row[f"Choice{number}"]:
                    out.append(f"{pad}  - **{row[f'Choice{number}']}**")
                    if row[f"Choice{number}Next"]:
                        follow(row[f"Choice{number}Next"], depth + 2)
            name = row["Next"]
    follow(next(iter(own)), 0)
    return out


def facts_of(item: dict[str, str]) -> list[str]:
    facts = [KIND_WORDS[item["Kind"]] or ("useful" if item["ReactsTo"] == "Likes" else ""), when_sent(item), WHO_WORDS[item["Who"]]]
    if item["Unless"] != "None":
        facts.append(f"not once you own `{item['Unless']}`")
    if item["TimeOfDay"] != "Any":
        facts.append(f"in the {item['TimeOfDay'].lower()}" if item["TimeOfDay"] != "Night" else "at night")
    if item["FromDay"] != "0":
        facts.append(f"from day {item['FromDay']}")
    if item["Follows"] != "None":
        facts.append(f"some days after {item['Follows'].rpartition('_')[2]}")
    if item["OnlyIf"] != "None":
        facts.append(f"only if `{item['OnlyIf']}`")
    if item["AgainDays"] != "0":
        facts.append(f"can come again after {item['AgainDays']} days")
    return [fact for fact in facts if fact]


def script_md() -> str:
    """docs/story/phone-script.md: every message, by who sends it, as cards that fit a phone."""
    items, contacts = rows_of(check_data.PHONE_ITEMS), rows_of(check_data.PHONE_CONTACTS)
    out: list[str] = []
    w = out.append
    w("# Felonious Activity: the phone script")
    w("")
    w("*Made by `python3 Tools/story.py build` from the tables in [Data/Phone](../../Data/Phone/README.md). "
      "Don't edit this file: change the tables and run the build again.*")
    w("")
    w("**Status:** none of this is in the game yet. How the phone decides what to send is in [the phone](phone.md). "
      "The texts that belong to the story are in [the demo script](demo-script.md).")
    w("")
    demo = [name for name, item in items.items() if item["Version"] != "0"]
    w(f"{len(items)} messages, {len(demo)} of them in the demo. **Bold** is something the player can answer. Not answering is always fine.")
    w("")

    def card(name: str) -> None:
        item = items[name]
        facts = facts_of(item)
        w(f"**{name.removeprefix(item['Contact'] + '_')}**" + (f" · {' · '.join(facts)}" if facts else ""))
        w("")
        if item["Helps"]:
            w(f"*{item['Helps']}*")
            w("")
        out.extend(written(name))
        w("")

    def people(names: list[str]) -> None:
        for contact in dict.fromkeys(items[name]["Contact"] for name in names):
            row = contacts[contact]
            w(f"### {row['ShownAs']}" + ("" if row["Kind"] != "Stranger" or not row["ShownAs"].startswith("555") else f": {contact}"))
            w("")
            w(f"{row['Style']} Never: {row['Never'][0].lower()}{row['Never'][1:]}")
            w("")
            for name in names:
                if items[name]["Contact"] == contact:
                    card(name)

    for title, about, kinds in (("People you know", "Their style is the same as in the story's scenes, and the data check holds both to it.", ("Known",)),
                                ("The town", "Notices from people who have never heard of you.", ("Town",)),
                                ("Wrong numbers", "On the Other list, with no buzz. Your number used to be Desmond's.", ("Stranger",)),
                                ("Ads", "On the Other list, with no buzz.", ("Ad",))):
        w(f"## {title}")
        w("")
        w(about)
        w("")
        people([name for name in demo if contacts[items[name]["Contact"]]["Kind"] in kinds])
    for release in check_data.RELEASES:
        names = [name for name, item in items.items() if item["Version"] == "0" and item["Release"] == release]
        if names:
            w(f"## {'One day' if release == 'Later' else release[:-1] + ' ' + release[-1]}")
            w("")
            w("Not in the one-room demo.")
            w("")
            people(names)
    return "\n".join(out).rstrip("\n") + "\n"


def tell(name: str) -> None:
    item = rows_of(check_data.PHONE_ITEMS)[name]
    contact = rows_of(check_data.PHONE_CONTACTS)[item["Contact"]]
    where = " [Other]" if contact["Kind"] in OTHER_LIST else ""
    facts = ", ".join(facts_of(item)).replace("`", "")
    print(f"  {contact['ShownAs']}{where}" + (f"  ({facts})" if facts else ""))
    for line in written(name):
        print(f"    {line.replace('**', '')}")


def main() -> int:
    if any(word in ("-h", "--help") for word in sys.argv[1:]):
        print(__doc__)
        return 0
    check_data.check_cells(check_data.read_tables())
    problems = [found for found in check_data.problems if found.file.removeprefix("Data/") in READS]
    if problems:
        check_data.print_problems(problems)
        return 1
    items, contacts = rows_of(check_data.PHONE_ITEMS), rows_of(check_data.PHONE_CONTACTS)
    word = sys.argv[1] if len(sys.argv) > 1 else "1"
    if len(sys.argv) > 2:
        print('  ✗ Ask for one thing at a time, such as: python3 Tools/phone.py Kai')
        return 2
    if word == "list":
        print("\nWho writes:\n  " + ", ".join(contacts))
        print("\nWhat they write about:\n  " + ", ".join(sorted({item["Trigger"] for item in items.values() if item["Trigger"] != "None"})) + "\n")
        return 0
    if word.isdecimal():
        scenes, characters = story_days(), rows_of(CHARACTERS)
        print("\nThe finished demo, for somebody who said yes to Kai's friend and whose room nobody notices.\nLines with > are the story's. Which of those come depends on what the player does.")
        for day, names in play(int(word)).items():
            print(f"\nDay {day}")
            for who, titles in scenes.get(day, {}).items():
                print(f"  > {characters[who]['ContactName'] or characters[who]['DisplayName']}: {', '.join(dict.fromkeys(titles))}")
            for name in names:
                tell(name)
        print()
        return 0
    contact = next((name for name in contacts if word.lower() in (name.lower(), contacts[name]["ShownAs"].lower())), None)
    names = [name for name, item in items.items() if item["Contact"] == contact or word.lower() in (item["Trigger"].lower(), name.lower())]
    if contact:
        print(f"\n{contacts[contact]['ShownAs']}: {contacts[contact]['Style']} Never: {contacts[contact]['Never'][0].lower()}{contacts[contact]['Never'][1:]}")
    elif not names:
        print(f"  ✗ Nobody is called {word}, and nobody writes about it. To see them all: python3 Tools/phone.py list")
        return 2
    for name in names:
        print()
        tell(name)
    print()
    return 0


if __name__ == "__main__":
    sys.exit(main())
