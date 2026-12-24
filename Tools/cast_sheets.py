#!/usr/bin/env python3
"""The cast's character sheets: how everybody looks, and the prompts that would make them.

You change a person in two tables, and nowhere else:
  SourceArt/Characters/cast-looks.csv    a row for each person: body, hair, face, how they stand, what never changes
  SourceArt/Characters/cast-clothes.csv  what they wear, one piece on each row, with its color

From those, "build" writes:
  SourceArt/prompts/cast-demo.md         sheets and prompts for everybody the demo shows
  SourceArt/prompts/cast-block.md        the same for the regulars who come after the first fortnight
  SourceArt/prompts/cast-crew.md         for the other people you can hire
  SourceArt/prompts/cast-rivals.md       and for the rival crews
  SourceArt/Characters/cast-lineup.svg   all of them side by side, at their real heights

"check" says when a sheet and the game disagree: a person with no sheet, a gray-box model of
another height, clothes louder than the style guide allows, two people who look too much alike,
or a word that asks for somebody famous or somebody young. Ages come from the story's tables, so a
sheet can't get one wrong. How to use the prompts is in SourceArt/prompts/characters.md.

Nothing here generates a picture, goes online or spends anything. Run it from anywhere:
  python3 Tools/cast_sheets.py build
  python3 Tools/cast_sheets.py check
"""

from __future__ import annotations

import argparse
import ast
import csv
import importlib
import math
import re
import sys
from pathlib import Path
from xml.sax.saxutils import escape

sys.path.insert(0, str(Path(__file__).resolve().parent))
from tablekit import read_table, reading

style = importlib.import_module("make-style-sheet")

ROOT = Path(__file__).resolve().parent.parent
LOOKS, CLOTHES = ROOT / "SourceArt/Characters/cast-looks.csv", ROOT / "SourceArt/Characters/cast-clothes.csv"
LINEUP = ROOT / "SourceArt/Characters/cast-lineup.svg"
PAGES = {"Demo": ROOT / "SourceArt/prompts/cast-demo.md", "Block": ROOT / "SourceArt/prompts/cast-block.md", "Crew": ROOT / "SourceArt/prompts/cast-crew.md",
         "Rivals": ROOT / "SourceArt/prompts/cast-rivals.md"}
STORY, HIRED, RIVALS, HALL = (ROOT / "Data" / name for name in ("Story/DT_Characters.csv", "Story/DT_CrewCast.csv", "Story/DT_RivalCast.csv", "Hallway/DT_HallPeople.csv"))
CASTS = {"Demo": STORY, "Block": STORY, "Crew": HIRED, "Rivals": RIVALS}        # the table each page's people, and their ages, come from
SWATCHES, MODELS = ROOT / "Data/Character/DT_AppearanceColors.csv", ROOT / "Tools/make-visitor-models.py"

USUAL = "Usual"
NO_SHEET = {"Unknown"}                          # a number nobody has met yet. Whoever writes from it has a sheet under their own name
SHAPES = ("Bob", "Braids", "Cap", "Curls", "Fringe", "Hat", "Knot", "Locs", "Long", "Messy", "Quiff", "Scarf", "Shaved", "Short", "Tail")
SLOTS = ("Head", "Main", "Under", "Apron", "Legs", "Feet", "Extra", "Apart")
WORN = ("Main", "Under", "Apron", "Legs", "Feet", "Head", "Extra")      # the order a prompt says them in
APART = "Apart"         # glasses, a scarf, a bag: thin or loose things, left off the model and made by themselves
PRONOUNS = {"he": ("man", "his", "him"), "she": ("woman", "her", "her")}

# The style guide in numbers. The plant is the only strong green, and nothing in the room is shiny or loud.
LOUDEST, LOUDEST_GREEN, GREENS = 36, 18, (95, 185)
ALIKE = 3               # two people have to differ in at least this many of the eight things in differences()
YOUNG = re.compile(r"\b(young\w*|youth\w*|teen\w*|girls?|boys?|boyish|girlish|kids?|child\w*|baby|babies|schoolgirl|schoolboy|petite)\b", re.I)
FAMOUS = re.compile(r"\b(looks? (just )?like (an?|the) (actor|actress|star|singer)|lookalike|celebrity|famous|movie star|in the style of|resembl\w+)\b", re.I)

# What the art plan measured or read on 21 December 2026, for the estimate at the top of each page.
IMAGE_CREDITS, MODEL_CREDITS = 190, 35          # a picture; a textured model (30) and its skeleton (5)
TAKES = {"Face": 4, "Front": 2, "Side": 2, "Back": 2, "Game": 2, "Outfit": 2}


# ---------------------------------------------------------------------------
# Reading
# ---------------------------------------------------------------------------

def rows_of(path: Path) -> dict[str, dict]:
    with reading(path), path.open(encoding="utf-8-sig", newline="") as file:
        return {row["Name"]: row for row in csv.DictReader(file)}


def read_cast(looks: Path = LOOKS, clothes: Path = CLOTHES) -> list[dict]:
    """Everybody with a sheet, in the table's order, with their name, their age and their clothes by outfit."""
    people = read_table(looks, "Name", numbers=("HeightCm", "Build", "Hem"),
                        words={"Page": tuple(PAGES), "Pronoun": tuple(PRONOUNS), "HairShape": SHAPES})
    pieces = read_table(clothes, "Who", words={"Slot": SLOTS}, repeats=True, rules=lambda row: [] if re.fullmatch(r"[0-9A-F]{6}", row["Hex"]) else
                        [("Hex", f'"{row["Hex"]}" isn\'t a color. Write six of 0 to 9 and A to F, such as 4F6178.')])
    casts = {which: rows_of(path) for which, path in CASTS.items()}
    for person in people:
        known = casts[person["Page"]].get(person["Name"])
        person["DisplayName"], person["Age"] = (known["DisplayName"], int(known["Age"])) if known else (person["Name"], None)
        person["Role"], person["Look"] = (known["Role"], known.get("Look", "")) if known else ("", "")
        person["Outfits"] = {}
        for piece in pieces:
            if piece["Who"] == person["Name"]:
                person["Outfits"].setdefault(piece["Outfit"], []).append(piece)
        # A + marks something that isn't on the model's pictures: glasses, or a thing they carry.
        things = [thing.strip() for thing in person["Never"].split(";") if thing.strip()]
        person["Never"] = [thing.lstrip("+") for thing in things]
        person["OnTheModel"] = [thing for thing in things if not thing.startswith("+")]
    strangers = sorted({piece["Who"] for piece in pieces} - {person["Name"] for person in people})
    if strangers:
        sys.exit("\n".join(f"  ✗ cast-clothes.csv has clothes for {name}, who has no row in cast-looks.csv. Is the name spelled the same?" for name in strangers))
    return people


def gray_boxes() -> dict[str, dict]:
    """Height, build and hem of every gray-box visitor, read from the script's own list without running it (it needs numpy)."""
    for node in ast.parse(MODELS.read_text(encoding="utf-8")).body:
        if isinstance(node, ast.Assign) and getattr(node.targets[0], "id", "") == "PEOPLE":
            return {row[0]: dict(zip(("HeightCm", "Build", "Hem"), row[2:5])) for row in ast.literal_eval(node.value)}
    sys.exit("  ✗ Tools/make-visitor-models.py has no list called PEOPLE anymore, and the sheets are checked against it.")


def swatches() -> dict[str, dict]:
    return rows_of(SWATCHES)


def piece_in(person: dict, slot: str, outfit: str = USUAL) -> dict | None:
    return next((piece for piece in person["Outfits"].get(outfit, ()) if piece["Slot"] == slot), None)


# ---------------------------------------------------------------------------
# Checking
# ---------------------------------------------------------------------------

def glasses(person: dict) -> dict | None:
    return next((piece for piece in person["Outfits"].get(USUAL, ()) if piece["Slot"] == APART and "glasses" in piece["Piece"]), None)


def loudness(color: str) -> tuple[float, float]:
    """How strong a color is, and its hue in degrees. The plant's healthy leaf is a hue of about 125."""
    _, a, b = style.lab("#" + color)
    return math.hypot(a, b), math.degrees(math.atan2(b, a)) % 360


def differences(one: dict, other: dict) -> list[str]:
    """What tells two people apart from a few steps away."""
    main, others = (piece_in(person, "Main") for person in (one, other))
    skins = [int(re.sub(r"\D", "", person["Skin"])) for person in (one, other)]
    found = {
        "height": abs(float(one["HeightCm"]) - float(other["HeightCm"])) >= 6,
        "build": abs(float(one["Build"]) - float(other["Build"])) >= 0.10,
        "hair": one["HairShape"] != other["HairShape"] or style.difference(*("#" + swatches_now()[person["HairColor"]]["ColorHex"] for person in (one, other))) >= 20,
        "clothes": bool(main and others) and style.difference("#" + main["Hex"], "#" + others["Hex"]) >= 15,
        "skin": abs(skins[0] - skins[1]) >= 2,
        "age": abs(one["Age"] - other["Age"]) >= 12,
        "man or woman": one["Pronoun"] != other["Pronoun"],
        "a hat, glasses or a beard": extras(one) != extras(other),
    }
    return [thing for thing, differs in found.items() if differs]


def extras(person: dict) -> set[str]:
    """What's on their head besides hair."""
    beard = re.search(r"\b(beard|goatee|mustache)\b", person["Face"] + " " + person["Hair"])
    found = {"hat": piece_in(person, "Head"), "glasses": glasses(person), "beard": beard and beard.group() != "mustache", "mustache": beard and beard.group() == "mustache"}
    return {thing for thing, there in found.items() if there}


_swatches: dict[str, dict] = {}


def swatches_now() -> dict[str, dict]:
    if not _swatches:
        _swatches.update(swatches())
    return _swatches


def check(cast: list[dict]) -> list[str]:
    problems: list[str] = []
    names = {person["Name"] for person in cast}
    story, hired, hall, boxes, colors = rows_of(STORY), rows_of(HIRED), rows_of(HALL), gray_boxes(), swatches_now()

    for name in hall:
        if name not in names | NO_SHEET:
            problems.append(f"{name} comes to the door (DT_HallPeople) and has no sheet. Add a row to cast-looks.csv.")
    for name, row in hired.items():
        if row["Age"] and name not in names and story_name(row["DisplayName"], story) not in names:
            problems.append(f"{row['DisplayName']} can be hired (DT_CrewCast) and has no sheet. Add a row to cast-looks.csv.")

    for name, row in rows_of(RIVALS).items():
        if name not in names:
            problems.append(f"{row['DisplayName']} is in a rival crew's story (DT_RivalCast) and has no sheet. Add a row to cast-looks.csv.")

    for person in cast:
        who = f"cast-looks.csv  {person['Name']}"
        if person["Age"] is None:
            problems.append(f"{who}: {CASTS[person['Page']].stem} has no row called {person['Name']}, and that's where the {person['Page']} page gets a name and an age.")
            continue
        if person["Age"] < 18:
            problems.append(f"{who}: is {person['Age']}. Everybody in the game is an adult (content rule 5).")
        for column, palette in (("Skin", "Skin"), ("HairColor", "Hair"), ("Eyes", "Eyes")):
            if colors.get(person[column], {}).get("Palette") != palette:
                problems.append(f"{who}, {column}: DT_AppearanceColors has no {palette.lower()} color called {person[column]}.")
        for column in ("Body", "Hair", "Face", "Stands", "InTheGame"):
            if not person[column].strip():
                problems.append(f"{who}, {column}: is empty.")
        if not 3 <= len(person["Never"]) <= 5:
            problems.append(f"{who}, Never: has {len(person['Never'])} things. Three to five is what a picture can hold on to.")
        box = boxes.get(short_name(person))
        if person["Page"] == "Demo" and not box:
            problems.append(f"{who}: Tools/make-visitor-models.py makes no gray box called {short_name(person)}.")
        for column in ("HeightCm", "Build", "Hem") if box else ():
            if float(person[column]) != float(box[column]):
                problems.append(f"{who}, {column}: is {person[column]}, and the gray-box model has {box[column]}. Change one of the two.")
        for slot in ("Main", "Feet"):
            for outfit in person["Outfits"] or {USUAL: ()}:
                if not piece_in(person, slot, outfit):
                    problems.append(f"cast-clothes.csv  {person['Name']}, {outfit}: has no {slot} piece.")
        if USUAL not in person["Outfits"]:
            problems.append(f"cast-clothes.csv  {person['Name']}: has no outfit called {USUAL}.")
        for outfit, pieces in person["Outfits"].items():
            for piece in pieces:
                strong, hue = loudness(piece["Hex"])
                green = GREENS[0] <= hue <= GREENS[1]
                if strong > (LOUDEST_GREEN if green else LOUDEST):
                    why = "The plant is the only strong green" if green else "Clothes are muted"
                    problems.append(f"cast-clothes.csv  {person['Name']}, {outfit}, {piece['Slot']}: #{piece['Hex']} is too strong a color. {why} (docs/look/visual-style.md).")
        words = " ".join([*(person[c] for c in ("Body", "Hair", "Face", "Stands", "InTheGame", "ForTheModel")), *person["Never"],
                          *(piece["Piece"] for pieces in person["Outfits"].values() for piece in pieces)])
        if found := YOUNG.search(words):
            problems.append(f'{who}: says "{found.group()}". A picture generator takes that as an age. Say what you mean another way.')
        if found := FAMOUS.search(words):
            problems.append(f'{who}: says "{found.group()}". Nobody here looks like anybody real. Describe the face itself.')

    grown = [person for person in cast if person["Age"] is not None and person["Skin"] in colors and person["HairColor"] in colors]
    for i, one in enumerate(grown):
        for other in grown[i + 1:]:
            if len(found := differences(one, other)) < ALIKE:
                problems.append(f"cast-looks.csv  {one['DisplayName']} and {other['DisplayName']} look alike: only {' and '.join(found) or 'nothing'} tells them apart. "
                                f"Change one of the two, so {ALIKE} of height, build, hair, clothes, skin, age, man or woman, and a hat, glasses or a beard do.")
    return problems


def story_name(display: str, story: dict[str, dict]) -> str | None:
    """The row in DT_Characters of somebody who is called something else there: Wren is Referral."""
    return next((name for name, row in story.items() if row["DisplayName"] == display), None)


def short_name(person: dict) -> str:
    """Mr. Pruitt is Pruitt in the models' names."""
    return person["DisplayName"].split()[-1]


# ---------------------------------------------------------------------------
# Prompts
# ---------------------------------------------------------------------------

LOOK = "Photorealistic, muted colors, natural skin with pores, lines and small asymmetries, no retouching."
CLEAN = "No text, no logos."
PLAIN = "Plain mid-gray background, soft overcast light from the front, almost no shadows."
INVENTED = "This is an invented person with an ordinary face, not anybody real."


def low(words: str) -> str:
    return words[:1].lower() + words[1:]


def listed(things: list[str]) -> str:
    return things[0] if len(things) == 1 else ", ".join(things[:-1]) + " and " + things[-1]


def wearing(person: dict, outfit: str = USUAL, slots=WORN) -> str:
    pieces = [piece for slot in slots for piece in person["Outfits"][outfit] if piece["Slot"] == slot]
    return "; ".join(f"{piece['Piece']} ({piece['ColorName']}, #{piece['Hex'].lower()})" for piece in pieces)


def colored(person: dict, column: str) -> str:
    row = swatches_now()[person[column]]
    return f"#{row['ColorHex'].lower()}"


def identity(person: dict, body: bool = True) -> str:
    """The words that are the same in every prompt for this person."""
    man, *_ = PRONOUNS[person["Pronoun"]]
    size = f", {float(person['HeightCm']):.0f} cm tall. {person['Body']}. " if body else ". "
    return (f"{person['Age']}-year-old adult {man}{size}{person['Hair']} (hair {colored(person, 'HairColor')}). {person['Face']}. "
            f"Skin about {colored(person, 'Skin')}, {eye_color(person)} eyes.")


def eye_color(person: dict) -> str:
    return swatches_now()[person["Eyes"]]["DisplayName"].lower()


def keep(person: dict) -> str:
    return "Keep exactly as they are: " + "; ".join(low(thing) for thing in person["OnTheModel"]) + "."


def prompts(person: dict) -> list[tuple[str, str, str]]:
    """(name, what to give it, the words) for every picture, in the order they're made."""
    man, his, him = PRONOUNS[person["Pronoun"]]
    apart = piece_in(person, APART)
    top = ("Main", "Under", "Head", APART) if glasses(person) else ("Main", "Under", "Head")
    note = f" {person['ForTheModel']}." if person["ForTheModel"] else ""
    off = f" Take off the glasses, and leave {his} face as it is." if glasses(person) else ""
    mouth = "A small, relaxed smile that shows the front teeth." if re.search(r"\b(tooth|teeth)\b", person["Face"]) else "A resting face, mouth closed."
    too = f" {person['Pronoun'].capitalize()} also wears {wearing(person, slots=(APART,))}." if apart else ""
    pose = (f"Standing straight and facing the camera, arms straight and held away from the body at about 40 degrees, empty hands with the fingers slightly apart, "
            f"feet a little apart. The whole body is in the picture from the top of the head to the soles, with space around it. Camera at chest height, 85 mm lens, 2:3 portrait.")
    out = [
        ("Face", "Nothing: this one comes first. Make 4 and keep 1",
         f"{LOOK} Head and shoulders of an invented {identity(person, body=False)} Wearing {wearing(person, slots=top)}. {mouth} Looking into the camera. "
         f"{PLAIN} 85 mm lens, square picture. {INVENTED} {CLEAN}"),
        ("Front", "Reference 1: the face you kept",
         f"Reference 1 gives this person's face and hair: keep them exactly. {LOOK} Full-body picture of the same invented {identity(person)} "
         f"Wearing {wearing(person)}.{note}{off} {pose} {PLAIN} {CLEAN}"),
        ("Side", "Reference 1: the front picture you kept",
         f"Edit reference 1. Change only the angle: the same {man} is now seen exactly from {his} left side, facing the left edge of the picture, in the same pose. "
         f"{keep(person)} Also keep the clothes, colors, light, background, distance and picture size. {CLEAN}"),
        ("Back", "Reference 1: the front picture you kept",
         f"Edit reference 1. Change only the angle: the same {man} is now seen exactly from behind, in the same pose, and {his} face can't be seen. "
         f"Keep {his} hair, build, clothes and colors exactly as they are, and the light, background, distance and picture size too. {CLEAN}"),
        ("In the game", "Reference 1: the face. Reference 2: the front picture",
         f"Reference 1 gives this person's face, reference 2 {his} body and clothes: keep both exactly. {LOOK} {scene(person)}{too} {CLEAN}"),
    ]
    for outfit in person["Outfits"]:
        if outfit != USUAL:
            out.append((outfit, "Reference 1: the front picture you kept",
                        f"Edit reference 1. Change only the clothes. The same {man} now wears {wearing(person, outfit)}. "
                        f"Keep {his} face, hair, body, pose, light, background, distance and picture size exactly the same. {CLEAN}"))
    return out


def scene(person: dict) -> str:
    man, _, _ = PRONOUNS[person["Pronoun"]]
    if person["Page"] in ("Demo", "Block"):         # the people who come to the door
        return (f"The same {man} seen through the peephole of an apartment door: a round, wide-angle picture with bent edges and black around it. "
                f"{person['Pronoun'].capitalize()} is {person['InTheGame']}. {person['Pronoun'].capitalize()} is about a meter from the door, in a narrow, worn hallway with old cream walls and one weak ceiling light.")
    light = "Overcast daylight, everything a little worn." if re.search(r"daylight|morning\b(?<!four in the morning)", person["InTheGame"]) else "Worn, lived-in and dim, lit only by what's in the picture."
    return f"The same {man}, {person['InTheGame']}. {light} Camera at eye height, 35 mm lens."


# ---------------------------------------------------------------------------
# The pages
# ---------------------------------------------------------------------------

INTRO = {
    "Demo": ("# Character sheets: the demo's people",
             "Everybody the one-room demo ever shows, in the order the demo's versions need them. Seven of them can join your crew later, and they look the same when they do."),
    "Block": ("# Character sheets: the regulars who come later",
              "The four new faces who bring the block to nine regulars, one a week after the first fortnight. Who they are is in [the characters' page](../../docs/story/characters.md#opal). "
              "They have no gray boxes yet, and they're asleep in the game's tables until the block is built."),
    "Crew": ("# Character sheets: the crew you can hire",
             "The eleven people a contact sends you in Update 2. The other seven you can hire are already in [the demo's sheets](cast-demo.md): Kai, Lenny, Doreen, Wren, Tobes, Sal and Mitch."),
    "Rivals": ("# Character sheets: the rival crews",
               "**This page gives some of [the rivals' story](../../docs/story/rival-story.md) away.** The Pressers come first, in stage 3, and then a boss from each later crew. Rory and Faye wear the same jacket "
               "in two sizes, and so does whoever gets number 114, so make that jacket once. Pearl is Billie's mother: when you make Pearl's face, give the generator Billie's as a reference too, "
               "and say *\"reference 1 is her daughter: the same nose and eyebrows, a different person\"*."),
}


def anchor(person: dict) -> str:
    return re.sub(r"[^a-z0-9 -]", "", person["DisplayName"].lower()).replace(" ", "-")


def page(cast: list[dict], which: str) -> str:
    people = [person for person in cast if person["Page"] == which]
    heading, about = INTRO[which]
    pictures = sum(TAKES.get("Game" if name == "In the game" else name, TAKES["Outfit"]) for person in people for name, *_ in prompts(person))
    out = [heading, "",
           "*Made by `python3 Tools/cast_sheets.py build` from [cast-looks.csv](../Characters/cast-looks.csv) and [cast-clothes.csv](../Characters/cast-clothes.csv). "
           "Change those, not this page.*", "",
           about, "",
           "**Nothing here has been made, and nothing was spent.** Read [how to use the prompts](characters.md) first. "
           f"All of this page would be about {pictures} pictures and {len(people)} models: roughly {round(pictures * IMAGE_CREDITS, -2):,} ElevenLabs credits and "
           f"{round(len(people) * MODEL_CREDITS, -1):,} Meshy credits before any second tries, at the rates the art plan read on 21 December 2026. Check the price on the day.", "",
           "![Everybody side by side, at their real heights and in their real colors](../Characters/cast-lineup.svg)", "",
           "| Who | Age | Height | From across the room |", "| --- | --- | --- | --- |"]
    for person in people:
        out.append(f"| [{person['DisplayName']}](#{anchor(person)}) | {person['Age']} | {float(person['HeightCm']):.0f} cm | {person['Never'][0]} |")
    for person in people:
        out += ["", f"## {person['DisplayName']}", "", person["Role"], "", *([f"The story says: *{person['Look']}*", ""] if person["Look"] else []),
                "| | |", "| --- | --- |",
                f"| **Age and size** | {person['Age']}, {person['Pronoun']}, {float(person['HeightCm']):.0f} cm. {person['Body']} |",
                f"| **Hair** | {person['Hair']} (`{person['HairColor']}`) |",
                f"| **Face** | {person['Face']}. Skin `{person['Skin']}`, eyes `{person['Eyes']}` |"]
        for outfit, pieces in person["Outfits"].items():
            label = "Clothes" if outfit == USUAL else f"Clothes: {low(outfit)}"
            worn = "<br>".join(f"{piece['Piece'][:1].upper() + piece['Piece'][1:]}: {piece['ColorName']} `#{piece['Hex'].lower()}`"
                               for slot in (*WORN, APART) for piece in pieces if piece["Slot"] == slot)
            out.append(f"| **{label}** | {worn} |")
        out.append(f"| **How {person['Pronoun']} stands** | {person['Stands']} |")
        if apart := [piece["Piece"] for pieces in person["Outfits"].values() for piece in pieces if piece["Slot"] == APART]:
            out.append(f"| **Made by itself** | {listed(apart)[:1].upper() + listed(apart)[1:]} |")
        if person["ForTheModel"]:
            out.append(f"| **For the model only** | {person['ForTheModel']} |")
        out += ["", "**Never changes:**", "", *[f"- {thing[:1].upper() + thing[1:]}" for thing in person["Never"]], "",
                "<details>", f"<summary>The prompts for {person['DisplayName']}</summary>"]
        for number, (name, give, words) in enumerate(prompts(person), 1):
            out += ["", f"**{number}. {name}.** {give}.", "", "```text", words, "```"]
        out += ["", "</details>"]
    return "\n".join(out) + "\n"


# ---------------------------------------------------------------------------
# The lineup
# ---------------------------------------------------------------------------

def lineup(cast: list[dict]) -> str:
    """Everybody as a simple figure: their real height and width, hair, hem and colors. 1 cm is 1.5 units."""
    unit, step, floor, wide = 1.5, 118, 380, 13
    rows = [[person for person in cast if person["Page"] == which] for which in PAGES]
    width, height = 120 + step * wide, 150 + 440 * len(rows)
    out = [f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {width} {height}" font-family="Inter, sans-serif">',
           "<!-- Made by python3 Tools/cast_sheets.py build. Change cast-looks.csv or cast-clothes.csv, not this. -->",
           f'<rect width="{width}" height="{height}" fill="#a9a49a"/>',
           '<text x="36" y="58" font-size="34" font-weight="700" fill="#26221c">The cast, side by side</text>',
           '<text x="36" y="90" font-size="19" fill="#26221c">Real heights and planned colors. Simple shapes stand in for the pictures, which nobody has made yet.</text>']
    for index, people in enumerate(rows):
        ground = 100 + 440 * index + floor
        title = ("The demo", "The regulars who come later", "The crew you can hire", "The rival crews")[index]
        for cm in (160, 180, 200):
            y = ground - cm * unit
            out.append(f'<line x1="36" x2="{width - 24}" y1="{y:g}" y2="{y:g}" stroke="#26221c" stroke-opacity=".22"/>'
                       f'<text x="{width - 26}" y="{y - 5:g}" font-size="15" text-anchor="end" fill="#26221c">{cm} cm</text>')
        out.append(f'<text x="36" y="{ground - 200 * unit - 14:g}" font-size="21" font-weight="700" fill="#26221c">{title}</text>')
        out.append(f'<line x1="24" x2="{width - 24}" y1="{ground}" y2="{ground}" stroke="#26221c" stroke-width="2"/>')
        for place, person in enumerate(people):
            x = 88 + step * place
            out += figure(person, x, ground, unit)
            out.append(f'<text x="{x}" y="{ground + 24}" font-size="17" font-weight="700" text-anchor="middle" fill="#26221c">{escape(person["DisplayName"])}</text>'
                       f'<text x="{x}" y="{ground + 44}" font-size="15" text-anchor="middle" fill="#26221c">{person["Age"]}, {float(person["HeightCm"]):.0f} cm</text>')
    return "\n".join(out) + "\n</svg>\n"


def figure(person: dict, x: float, ground: float, unit: float) -> list[str]:
    h, build, hem = float(person["HeightCm"]) * unit, float(person["Build"]), float(person["Hem"])
    skin, hair = colored(person, "Skin"), colored(person, "HairColor")
    color = {piece["Slot"]: "#" + piece["Hex"].lower() for piece in person["Outfits"][USUAL]}
    main, legs, feet = color["Main"], color.get("Legs", color["Main"]), color["Feet"]
    at = lambda share: ground - share * h
    chest, arm, leg = 0.118 * h * build, 0.036 * h * (0.5 + build / 2), 0.040 * h * (0.5 + build / 2)
    out = []
    add = lambda shape: out.append(shape)
    for side in (-1, 1):
        add(f'<path d="M{x + side * 0.045 * h:.1f} {at(0.50):.1f}L{x + side * 0.058 * h:.1f} {at(0.03):.1f}" stroke="{legs}" stroke-width="{2 * leg:.1f}"/>')
        add(f'<ellipse cx="{x + side * 0.066 * h:.1f}" cy="{at(0.018):.1f}" rx="{0.044 * h:.1f}" ry="{0.02 * h:.1f}" fill="{feet}"/>')
        sleeve = color.get("Under", main) if re.search("sleeveless|overalls", piece_in(person, "Main")["Piece"]) else main
        add(f'<path d="M{x + side * chest * 0.86:.1f} {at(0.785):.1f}L{x + side * (chest * 0.98 + 0.03 * h):.1f} {at(0.49):.1f}" stroke="{sleeve}" stroke-width="{2 * arm:.1f}" stroke-linecap="round"/>')
        add(f'<circle cx="{x + side * (chest * 0.98 + 0.031 * h):.1f}" cy="{at(0.455):.1f}" r="{0.021 * h:.1f}" fill="{skin}"/>')
    flare = chest * (0.90 if hem > 0.43 else 1.08)
    add(f'<path d="M{x - chest:.1f} {at(0.79):.1f}Q{x:.1f} {at(0.85):.1f} {x + chest:.1f} {at(0.79):.1f}L{x + flare:.1f} {at(hem):.1f}H{x - flare:.1f}Z" fill="{main}"/>')
    if "Apron" in color:
        add(f'<path d="M{x - chest * 0.6:.1f} {at(0.62):.1f}H{x + chest * 0.6:.1f}V{at(max(hem - 0.06, 0.30)):.1f}H{x - chest * 0.6:.1f}Z" fill="{color["Apron"]}"/>')
    add(f'<rect x="{x - 0.024 * h:.1f}" y="{at(0.87):.1f}" width="{0.048 * h:.1f}" height="{0.06 * h:.1f}" fill="{skin}"/>')
    if "Under" in color:
        add(f'<path d="M{x - 0.036 * h:.1f} {at(0.822):.1f}L{x:.1f} {at(0.70):.1f}L{x + 0.036 * h:.1f} {at(0.822):.1f}Z" fill="{color["Under"]}"/>')
    rx, ry, mid = 0.045 * h, 0.066 * h, at(0.934)
    top = lambda low_, extra=1.12: (f'<path d="M{x - rx * extra:.1f} {mid + low_ * ry:.1f}V{mid - 0.25 * ry:.1f}C{x - rx * extra:.1f} {mid - 1.5 * ry:.1f} {x + rx * extra:.1f} {mid - 1.5 * ry:.1f} '
                                    f'{x + rx * extra:.1f} {mid - 0.25 * ry:.1f}V{mid + low_ * ry:.1f}Z" fill="{hair}"/>')
    shape = person["HairShape"]
    behind = {"Bob": 0.75, "Long": 1.55, "Curls": 1.35 if "Shoulder" in person["Hair"] else 0.55, "Braids": 0.5, "Locs": 1.2, "Tail": 0.6, "Knot": 0.35, "Scarf": 0.4}.get(shape)
    if behind:
        add(top(behind, 1.35 if shape in ("Curls", "Long", "Bob") else 1.12))
    if shape == "Knot":
        dx, dy = (1.05 * rx, 0.55 * ry) if "low knot" in person["Hair"] else (0, -1.22 * ry)
        add(f'<circle cx="{x + dx:.1f}" cy="{mid + dy:.1f}" r="{0.026 * h:.1f}" fill="{hair}"/>')
    if shape == "Fringe":
        add(f'<ellipse cx="{x:.1f}" cy="{mid + 0.1 * ry:.1f}" rx="{rx * 1.22:.1f}" ry="{ry * 0.42:.1f}" fill="{hair}"/>')
    if shape in ("Cap", "Hat"):
        add(top(0.0, 1.08))
    add(f'<ellipse cx="{x:.1f}" cy="{mid:.1f}" rx="{rx:.1f}" ry="{ry:.1f}" fill="{skin}"/>')
    crown = lambda paint, down=0.38, up=1.12: (f'<path d="M{x - rx * 1.06:.1f} {mid - down * ry:.1f}C{x - rx * 1.1:.1f} {mid - up * 1.25 * ry:.1f} {x + rx * 1.1:.1f} {mid - up * 1.25 * ry:.1f} '
                                               f'{x + rx * 1.06:.1f} {mid - down * ry:.1f}Z" fill="{paint}"/>')
    if shape not in ("Fringe", "Shaved", "Cap", "Hat", "Scarf"):
        add(crown(hair, 0.42 if shape != "Bob" else 0.30, 1.45 if shape == "Quiff" else 1.25 if shape in ("Messy", "Curls") else 1.1))
    if "Head" in color:
        add(crown(color["Head"], 0.30, 1.2))
        if person["Name"] == "Deputy":
            add(f'<rect x="{x - rx * 2.1:.1f}" y="{mid - 0.42 * ry:.1f}" width="{rx * 4.2:.1f}" height="{0.16 * ry:.1f}" rx="3" fill="{color["Head"]}"/>')
    if re.search(r"\bbeard|goatee", person["Face"] + person["Hair"]):
        add(f'<path d="M{x - rx * 0.95:.1f} {mid + 0.18 * ry:.1f}Q{x:.1f} {mid + 0.72 * ry:.1f} {x + rx * 0.95:.1f} {mid + 0.18 * ry:.1f}Q{x + rx * 0.7:.1f} {mid + 1.12 * ry:.1f} {x:.1f} {mid + 1.12 * ry:.1f}'
            f'Q{x - rx * 0.7:.1f} {mid + 1.12 * ry:.1f} {x - rx * 0.95:.1f} {mid + 0.18 * ry:.1f}Z" fill="{"#8d8a86" if "gray beard" in person["Face"] else hair}"/>')
    if "mustache" in person["Face"]:
        add(f'<path d="M{x - rx * 0.55:.1f} {mid + 0.45 * ry:.1f}Q{x:.1f} {mid + 0.18 * ry:.1f} {x + rx * 0.55:.1f} {mid + 0.45 * ry:.1f}" stroke="{hair}" stroke-width="5" fill="none"/>')
    if worn := glasses(person):
        for side in (-1, 1):
            add(f'<circle cx="{x + side * 0.42 * rx:.1f}" cy="{mid:.1f}" r="{0.32 * rx:.1f}" fill="none" stroke="#{worn["Hex"].lower()}" stroke-width="1.6"/>')
    return out


# ---------------------------------------------------------------------------

def made(cast: list[dict]) -> dict[Path, str]:
    return {**{path: page(cast, which) for which, path in PAGES.items()}, LINEUP: lineup(cast)}


def main() -> int:
    parser = argparse.ArgumentParser(description="The cast's character sheets and prompts. Generates no pictures and spends nothing.")
    parser.add_argument("what", choices=("build", "check"), help="build writes the pages and the lineup, check looks for mistakes")
    what = parser.parse_args().what
    cast = read_cast()
    problems = check(cast)
    if not problems:
        for path, words in made(cast).items():
            if what == "build":
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_text(words, encoding="utf-8")
            elif not path.exists() or path.read_text(encoding="utf-8") != words:
                problems.append(f"{path.relative_to(ROOT).as_posix()} isn't up to date. Run: python3 Tools/cast_sheets.py build")
    if problems:
        print("\n".join(f"  ✗ {line}" for line in problems))
        return 1
    print(f"  ✓ {len(cast)} people have a sheet, and it fits the story, the gray boxes and the style guide.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
