#!/usr/bin/env python3
"""Reads a news bulletin out loud, on paper, and writes the radio's script.

What can be on the radio, and what makes it come up, is Data/Radio/DT_RadioItems.csv. The words are in
Data/Story/DT_Barks.csv for the demo and Data/Radio/DT_RadioLines.csv for what comes later. The design is
docs/audio/radio.md.

Usage (works in fish and bash):
  python3 Tools/radio.py                    a bulletin on an ordinary dry morning, on both stations
  python3 Tools/radio.py Smell Rain         one with the story about the smell, on a wet day
  python3 Tools/radio.py SmellLeak Storm    the same story, by what caused it
  python3 Tools/radio.py list               everything you can ask for

docs/story/radio-script.md, every line side by side, is written by "python3 Tools/story.py build".

It uses only Python's standard library.
"""

from __future__ import annotations

import importlib
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
check_data = importlib.import_module("check-data")

READS = (check_data.RADIO_ITEMS, check_data.RADIO_LINES, check_data.BARKS, check_data.BRANDS,
         *(table for table in check_data.RADIO_REACTS.values() if table))
STATIONS = {"Calm": "Corvale Radio, 109.1", "Angry": "Corvale Louder, 109.5"}
HOSTS = {"Calm": "Odile", "Angry": "Buck"}
WORDS_A_MINUTE = 170    # how fast a newsreader talks
STORIES = 2             # in one bulletin
EVERYDAY = "GardenShow", "Goose"    # what the bulletins printed here say when nothing has happened


def rows_of(table: str) -> dict[str, dict[str, str]]:
    return check_data.tables_read[table].rows


def lines_by_item() -> dict[tuple[str, str], str]:
    """What each station says for each item."""
    station = {reader: name for name, reader in check_data.RADIO_READERS.items()}
    return {(row["Situation"], station[row["Speaker"]]): row["Line"]
            for table in (check_data.BARKS, check_data.RADIO_LINES) for row in rows_of(table).values()
            if row["Speaker"] in station}


def seconds(text: str) -> float:
    return len(text.split()) * 60 / WORDS_A_MINUTE


def bulletin(stories: list[str], weather: str) -> list[str]:
    """The items of one bulletin in the order they're read. A serious story goes last, so nothing funny follows it but the weather."""
    items = rows_of(check_data.RADIO_ITEMS)
    stories = sorted(stories, key=lambda name: items[name]["bSerious"] == "True")
    return ["News_Open", *stories, weather, "News_Close"]


def lengths() -> tuple[float, float]:
    """The shortest and the longest a bulletin can be, on either station, with the stories there are."""
    items, said = rows_of(check_data.RADIO_ITEMS), lines_by_item()
    all_of = {kind: [name for name, row in items.items() if row["Kind"] == kind] for kind in ("Open", "Story", "Weather", "Close")}
    shortest, longest = [], []
    for station in STATIONS:
        length = {kind: sorted(seconds(said[name, station]) for name in names) for kind, names in all_of.items()}
        shortest.append(length["Open"][0] + sum(length["Story"][:STORIES]) + length["Weather"][0] + length["Close"][0])
        longest.append(length["Open"][-1] + sum(length["Story"][-STORIES:]) + length["Weather"][-1] + length["Close"][-1])
    return min(shortest), max(longest)


def what_happened(row: dict[str, str]) -> str:
    """What an item answers to, in words, with the row's own name so it can be found."""
    reacts, trigger = row["ReactsTo"], row["Trigger"]
    if reacts == "None":
        return ""
    if reacts == "Weather":
        return {"Dry": "a dry day", "Rain": "a wet day", "Storm": "a storm on the way"}[trigger]
    wait = int(row["WaitDays"])
    start = "right after" if not wait else "the day after" if wait == 1 else f"{wait} days after"
    if reacts == "StoryEvent":
        return f"{start} `{trigger}`"
    named = rows_of(check_data.RADIO_REACTS[reacts])[trigger].get("DisplayName", "")
    if reacts == "HeatFell":
        return f"{start} the heat drops back to {named.lower()}"
    return f"{start} `{trigger}`" + (f": {named[0].lower()}{named[1:]}" if named else "")


def script_md() -> str:
    """docs/story/radio-script.md: every line, both stations side by side, as cards that fit a phone."""
    items, brands, said = rows_of(check_data.RADIO_ITEMS), rows_of(check_data.BRANDS), lines_by_item()
    out: list[str] = []
    w = out.append
    w("# Felonious Activity: the radio script")
    w("")
    w("*Made by `python3 Tools/story.py build` from [DT_RadioItems](../../Data/Radio/DT_RadioItems.csv), "
      "[DT_RadioLines](../../Data/Radio/DT_RadioLines.csv) and [DT_Barks](../../Data/Story/DT_Barks.csv). "
      "Don't edit this file: change the tables and run the build again.*")
    w("")
    w("**Status:** none of this is in the game yet. How the news chooses what to say is in [the radio](../audio/radio.md).")
    w("")
    w(f"**Odile** reads the news on {STATIONS['Calm']}. **Buck** reads the same news on {STATIONS['Angry']}.")
    w("")
    short, long = lengths()
    w(f"A bulletin is the opening, {STORIES} stories, the weather and the close. With these lines the shortest takes {short:.0f} seconds "
      f"and the longest {long:.0f}, at {WORDS_A_MINUTE} words a minute.")
    w("")

    def card(name: str) -> None:
        row = items[name]
        facts = [what_happened(row)]
        if row["Station"] != "Both":
            facts.append(f"only on {STATIONS[row['Station']].split(',')[0]}")
        if row["Brand"] != "None" and row["Kind"] == "Ad":
            facts.append(brands[row["Brand"]]["DisplayName"])
        if row["Follows"] != "None":
            facts.append(f"after {row['Follows'].split('_', 1)[1]} has been read")
        if row["bOnce"] == "True":
            facts.append("only once in a game")
        if row["bSerious"] == "True":
            facts.append("read straight, and no ad after it")
        facts = [fact for fact in facts if fact]
        w(f"**{name.split('_', 1)[1]}**" + (f" · {' · '.join(facts)}" if facts else ""))
        w("")
        for station, host in HOSTS.items():
            if (name, station) in said:
                w(f"- **{host}:** {said[name, station]}")
        w("")

    def section(title: str, about: str, names: list[str]) -> None:
        if names:
            w(title)
            w("")
            w(about)
            w("")
            for name in names:
                card(name)

    demo = [name for name, row in items.items() if row["Version"] != "0"]

    def of(*kinds: str, answers: bool | None = None) -> list[str]:
        return [name for name in demo if items[name]["Kind"] in kinds
                and (answers is None or (items[name]["ReactsTo"] != "None") == answers)]

    w("## Three bulletins")
    w("")
    for title, picked, sky in (("An ordinary dry morning", [f"News_{name}" for name in EVERYDAY], "News_Dry"),
                               ("A wet day, after somebody on the stairs smelled something", ["News_Smell", "News_Bus"], "News_Rain"),
                               ("The day after a customer got into trouble", ["News_LookIn", "News_Robot"], "News_Dry")):
        w(f"**{title}**")
        w("")
        for station, host in HOSTS.items():
            read = [said[name, station] for name in bulletin(picked, sky)]
            w(f"- **{host}**, {sum(map(seconds, read)):.0f} seconds: {' '.join(read)}")
        w("")

    section("## Every bulletin", "The opening, the weather and the close.", of("Open", "Weather", "Close"))
    section("## Stories that answer something", "Each one waits for something to happen. It never says who did it.", of("Story", answers=True))
    section("## Everyday stories", "These fill the bulletin the rest of the time.", of("Story", answers=False))
    section("## The stations' own voices", "Between things, and before each record at night.", of("Ident", "Song"))
    section("## Ads", "Every shop and brand is invented. They're in [DT_Brands](../../Data/World/DT_Brands.csv).", of("Ad"))
    for release in check_data.RELEASES:
        names = [name for name, row in items.items() if row["Version"] == "0" and row["Release"] == release]
        section(f"## {'One day' if release == 'Later' else release[:-1] + ' ' + release[-1]}", "Not in the one-room demo.", names)
    return "\n".join(out).rstrip("\n") + "\n"


def find(word: str) -> str | None:
    """The item somebody means by a word: its name, the end of its name, or what makes it come up."""
    items = rows_of(check_data.RADIO_ITEMS)
    wanted = word.lower()
    for match in (lambda name: name.lower(), lambda name: name.split("_", 1)[1].lower(), lambda name: items[name]["Trigger"].lower()):
        for name in items:
            if match(name) == wanted:
                return name
    return None


def main() -> int:
    if any(word in ("-h", "--help") for word in sys.argv[1:]):
        print(__doc__)
        return 0
    check_data.check_cells(check_data.read_tables())
    problems = [found for found in check_data.problems if found.file.removeprefix("Data/") in READS]
    if problems:
        check_data.print_problems(problems)
        return 1
    check_data.check_radio_lines(rows_of)
    if check_data.problems:
        check_data.print_problems(check_data.problems)
        return 1
    items, said = rows_of(check_data.RADIO_ITEMS), lines_by_item()
    if sys.argv[1:] == ["list"]:
        for name, row in items.items():
            if row["Kind"] in ("Story", "Weather"):
                print(f"  {name.split('_', 1)[1]:<14} {what_happened(row).replace('`', '') or 'any day'}")
        return 0
    stories, weather = [], None
    for word in sys.argv[1:]:
        name = find(word)
        if name is None or items[name]["Kind"] not in ("Story", "Weather"):
            print(f"  ✗ There's no story or weather called {word}. To see them all: python3 Tools/radio.py list")
            return 2
        if items[name]["Kind"] == "Weather":
            if weather not in (None, name):
                print("  ✗ A day has one kind of weather, and you asked for two. Leave one out.")
                return 2
            weather = name
        elif name in stories:
            print(f"  ✗ You asked for {word} twice. A bulletin never says the same thing twice.")
            return 2
        else:
            stories.append(name)
    if len(stories) > STORIES:
        print(f"  ✗ A bulletin has {STORIES} stories, and you asked for {len(stories)}. Leave one out.")
        return 2
    for word in EVERYDAY:
        if len(stories) < STORIES and f"News_{word}" not in stories:
            stories.append(f"News_{word}")
    for station, title in STATIONS.items():
        read = [said[name, station] for name in bulletin(stories, weather or "News_Dry")]
        print(f"\n{title} ({sum(map(seconds, read)):.0f} seconds)\n")
        for line in read:
            print(f"  {line}")
    print()
    return 0


if __name__ == "__main__":
    sys.exit(main())
