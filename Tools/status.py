#!/usr/bin/env python3
"""Shows where the whole project stands, from what is really in the repository.

For every part of the game it looks for the proof: a design page, data tables, code with
tests, dialogue and drawings, sounds and models, and the assets in the Unreal project. From
that it works out what comes next for each part and whether it needs you at your PC. It also
finds every choice that is still open in the docs, and where you are on the path to the fun
check. It counts the percentages too: each stage's groundwork and how much of it is built in
3D, and how far the browser version is through its plan.

What it reads:
  Tools/status/systems.toml  every part of the game and where its proof lives
  Tools/status/plan.toml     what can be played today, the stages, the path, when each choice
                             matters, a reading order
  docs/roadmap.md            which stage is being built (the heading with the hammer)
  docs/mobile-game.md        the browser version's build order, and which steps are marked *Built*

What it writes:
  docs/status.md             the summary, kept in the repository. It is a public page, so it says
                             first what can be played today and how far each stage has got
  README.md                  the percentages, between its two number markers and nowhere else
  Saved/Status/index.html    the developer's page for a phone, from Tools/status/page.html

Run it from anywhere:
  python3 Tools/status.py --check   says whether the list of parts and the plan still fit the repository
  python3 Tools/status.py           writes the summary and README.md's numbers (the weekly checks do this)
  python3 Tools/status.py --page    builds the phone page, and leaves both alone

Pull requests don't commit docs/status.md. The summary is made from the whole repository, so
every pull request that committed its own copy collided with every other one. A pull request
changes Tools/status/systems.toml or plan.toml, and the summary is brought up to date in one
place: the weekly checks run the second line and commit the page with what they found.

Tools/check-repo.sh runs the check, so GitHub runs it on every push. The check fails when the
list of parts or the plan names something that isn't there, and when a branch changed the
summary and left it wrong. A summary that is only behind, because it is still main's copy,
never fails it, and neither does progress in Unreal: the check says what's new. README.md's
numbers are treated the same way, but lines that a branch changed have to be exactly right.
Only the Python standard library is used, and only --page looks at GitHub.
"""

import argparse
import html
import json
import re
import subprocess
import sys
import tomllib
from pathlib import Path, PurePosixPath
from posixpath import normpath, relpath
from urllib.parse import unquote

ROOT = Path(__file__).resolve().parent.parent
SYSTEMS = "Tools/status/systems.toml"
PLAN = "Tools/status/plan.toml"
TEMPLATE = "Tools/status/page.html"
ROADMAP = "docs/roadmap.md"
SUMMARY = "docs/status.md"
PAGE = "Saved/Status/index.html"
PLUGIN = "Plugins/FeloniousSim"
CODE = f"{PLUGIN}/Source/FeloniousSim/Public"
TESTS = f"{PLUGIN}/Tests"
REPOSITORY = "SubparSalad/FeloniousActivity"
GITHUB = f"https://github.com/{REPOSITORY}"
COMMAND = "python3 Tools/status.py"
MAIN = "origin/main"
TAKE_MAINS = f"git checkout {MAIN} -- {SUMMARY}"
FRONT = "README.md"
NUMBERS_START = f"<!-- The numbers from here to the next marker are made by {COMMAND}. Don't change them by hand. -->"
NUMBERS_END = f"<!-- End of the numbers made by {COMMAND}. -->"
BROWSER_PLAN = "docs/mobile-game.md#the-build-order"

# What a part can have, in the order it usually gets made.
FACETS = {"design": "Design", "numbers": "Numbers", "code": "Code",
          "content": "Words and drawings", "art": "Art and sound", "unreal": "In Unreal"}
BEFORE_UNREAL = [facet for facet in FACETS if facet != "unreal"]
SHORT = {"design": "Design", "numbers": "Numbers", "code": "Code", "content": "Words", "art": "Art"}  # the summary's columns
CAN_COME = {"numbers": "its numbers", "code": "its code", "content": "its words and drawings", "art": "its art"}
FIELDS = {"name", "about", "stage", "version", "tests", "coming", "next", "short", "weeks", "guide", *FACETS}
# The row of links every public page starts with. This page is in bold.
NAV = ("[Home](../README.md) · **Project status** · [Roadmap](roadmap.md) · [Patch notes](patch-notes/README.md) · "
       "[Bug hunt](bug-hunt/README.md) · [All docs](README.md)")
# The small coloured pictures the summary uses for a later part's state. Their words are the alt text.
LABELS = {"tested": "docs/pictures/label-tested.svg", "planned": "docs/pictures/label-planned.svg"}

CHOICES = re.compile(r"\b(decisions?|choices?|questions?|settled)\b", re.I)
FENCE = re.compile(r"^[ \t]*(```|~~~).*?^[ \t]*\1[ \t]*$", re.S | re.M)
HEADING = re.compile(r"^(#{1,6})\s+(.*?)\s*#*$")
LINK = re.compile(r"\[([^\]]*)\]\(<?([^)\s>]+)>?(?:\s+\"[^\"]*\")?\)")
INLINE = re.compile(r"`([^`]+)`|\[([^\]]*)\]\(<?([^)\s>]+)>?\)|\*\*(.+?)\*\*|(?<![\w*])\*([^*\s](?:[^*]*[^*\s])?)\*(?![\w*])")
SIM_TEST = re.compile(r"^\s*SIM_TEST\(", re.M)
MERGED = re.compile(r"(?:Merge pull request )?#(\d+)|\(#(\d+)\)$")
BUILT_STEP = re.compile(r"(?<!\*)\*Built\*(?!\*)")
BUILT_CELL = re.compile(r"(?<=% \| )\d+%(?= \|$)", re.M)  # "Built in 3D", the cell after a row's groundwork

# Between these two lines the summary follows the Unreal project, and the check only reports it.
UNREAL_STARTS = "<!-- The part up to the next marker follows the Unreal project. -->"
UNREAL_ENDS = "<!-- End of the part that follows the Unreal project. -->"

problems = []


def problem(where, message):
    problems.append(f"{where}: {message}")


# ------------------------------------------------------------------ The repository

def no_repository(trouble):
    """What to say when Git fails, in place of a Python error: a copy downloaded as a zip has no .git folder."""
    said = (getattr(trouble, "stderr", "") or str(trouble)).strip()
    return (f"This script gets its list of files from Git, and Git can't read this repository:\n  {said}\n"
            "A copy downloaded as a zip has no Git in it. Clone the repository instead.")


class Repository:
    """The files git tracks or would add, and the text and headings of the pages."""

    def __init__(self):
        try:
            listed = subprocess.run(["git", "ls-files", "-z", "--cached", "--others", "--exclude-standard"],
                                    cwd=ROOT, check=True, capture_output=True, text=True).stdout
        except (OSError, subprocess.CalledProcessError) as trouble:
            sys.exit(no_repository(trouble))
        self.files = sorted({name for name in listed.split("\0") if name and (ROOT / name).is_file()})
        self.known = set(self.files)
        self.folders = {str(parent) for name in self.files for parent in PurePosixPath(name).parents}
        self.assets = {PurePosixPath(name).stem for name in self.files if name.startswith("Content/")}
        self.assets |= {name for name in self.files if name.endswith(".uproject")}
        self.texts, self.outlines = {}, {}

    def text(self, name):
        if name not in self.texts:
            try:
                self.texts[name] = (ROOT / name).read_text(encoding="utf-8")
            except UnicodeDecodeError:  # saved in another encoding by another editor: said once, then read as an empty page
                problem(name, "isn't saved as UTF-8, so it can't be read. In VS Code: click the encoding at the bottom right, then Save with Encoding, then UTF-8.")
                self.texts[name] = ""
        return self.texts[name]

    def outline(self, name):
        """A page's headings: level, title in plain text, GitHub's name for it, and the lines under it."""
        if name not in self.outlines:
            blanked = FENCE.sub(lambda block: "\n" * block.group(0).count("\n"), self.text(name))
            lines, found, seen = blanked.split("\n"), [], {}
            for number, line in enumerate(lines):
                if match := HEADING.match(line):
                    title = plain(match.group(2))
                    anchor = re.sub(r"[^\w\- ]", "", title.lower()).replace(" ", "-")
                    repeats = seen.get(anchor, 0)
                    seen[anchor] = repeats + 1
                    found.append((len(match.group(1)), title, f"{anchor}-{repeats}" if repeats else anchor, number))
            self.outlines[name] = []
            for index, (level, title, anchor, start) in enumerate(found):
                end = next((later[3] for later in found[index + 1:] if later[0] <= level), len(lines))
                self.outlines[name].append((level, title, anchor, lines[start + 1:end]))
        return self.outlines[name]

    def section(self, place):
        page, _, anchor = place.partition("#")
        return next((entry for entry in self.outline(page) if entry[2] == anchor), None)

    def exists(self, place, where):
        """Whether a file, folder or page#heading is there. Reports it when it isn't."""
        name, _, anchor = place.partition("#")
        if name not in self.known and name not in self.folders:
            problem(where, f"{name} doesn't exist. Was it moved or renamed?")
            return False
        if anchor and not self.section(place):
            problem(where, f"{name} has no heading called #{anchor}. Was it reworded?")
            return False
        return True


def plain(text):
    """Markdown without its marks: links become their text, and code and bold lose their signs."""
    text = LINK.sub(r"\1", text)
    return re.sub(r"\*\*|`|(?<!\w)\*(?=\S)|(?<=\S)\*(?!\w)", "", text).strip()


def read_settings(repository):
    settings = []
    for name in (SYSTEMS, PLAN):
        try:
            settings.append(tomllib.loads(repository.text(name)))
        except tomllib.TOMLDecodeError as trouble:
            sys.exit(f"  ✗ {name} can't be read. Look for a missing quote, bracket or comma there: {trouble}.")
    systems, plan = settings
    return systems.get("system", []), plan


# ------------------------------------------------------------- What each part has

def find_place(repository, plan, place, where):
    """A design, table or folder as (what to call it, where it is), or None when it's missing."""
    if place.startswith("private:"):
        doc = plan["private"].get(place.removeprefix("private:"))
        if not doc:
            problem(where, f"{place} isn't listed under [private] in {PLAN}.")
            return None
        return f"{doc['title']} (private)", doc["link"]
    if not repository.exists(place, where):
        return None
    name, _, anchor = place.partition("#")
    if name.endswith(".md"):
        outline = repository.outline(name)
        return (repository.section(place)[1] if anchor else outline[0][1] if outline else name), place
    return (f"{name}/" if name in repository.folders else name), place


def look_at(repository, plan, system, stages):
    """What one part of the game has, what is still to come, and what comes next."""
    where = f"{SYSTEMS}, \"{system.get('name', 'a part without a name')}\""
    for field in sorted(set(system) - FIELDS):
        problem(where, f"{field} isn't a field this file knows. The top of the file lists them.")
    for field in ("name", "about", "stage", "design"):
        if not system.get(field):
            problem(where, f"it has no {field}.")
    if system.get("short") and not system.get("next"):
        problem(where, "`short` is `next` said for docs/status.md, so it needs a `next` too.")
    if system.get("stage") not in stages:
        problem(where, f"stage \"{system.get('stage')}\" isn't a [[group]] in {PLAN}.")
    coming = system.get("coming", [])
    for facet in coming:
        if facet not in CAN_COME:
            problem(where, f"\"{facet}\" can't be in `coming`. Use one of: {', '.join(CAN_COME)}.")
        elif system.get(facet):
            problem(where, f"{facet} is listed and still to come. If it has arrived, take it out of `coming`.")

    has = {}
    for facet in ("design", "numbers", "content", "art"):
        has[facet] = [found for place in system.get(facet, []) if (found := find_place(repository, plan, place, where))]
    has["code"] = [(name, f"{CODE}/{name}") for name in system.get("code", [])
                   if repository.exists(f"{CODE}/{name}", where)]
    tests = [f"{TESTS}/{name}" for name in system.get("tests", []) if repository.exists(f"{TESTS}/{name}", where)]
    wanted = system.get("unreal", [])
    found = [name for name in wanted if name in repository.assets]
    guide = system.get("guide")
    if guide:
        repository.exists(guide, where)

    state = {facet: "there" if has[facet] else "coming" if facet in coming else "none" for facet in BEFORE_UNREAL}
    # An empty list says the part has nothing of its own to make in Unreal. No list says nobody named it yet.
    state["unreal"] = "there" if wanted and len(found) == len(wanted) else "none" if "unreal" in system and not wanted else "coming"
    return {**system, "has": has, "tests": tests, "wanted": wanted, "found": found, "state": state,
            "missing": [facet for facet in BEFORE_UNREAL if state[facet] == "coming"],
            "test_count": sum(len(SIM_TEST.findall(repository.text(name))) for name in tests)}


def next_step(part, current):
    """What comes next, and who does it: "pc" is the person at their computer."""
    if part["wanted"] and len(part["found"]) == len(part["wanted"]):
        return "It's in Unreal: play it and say how it feels", "pc"
    if part["stage"] == current:
        return part.get("weeks", "In its build week"), "pc"
    if part.get("next"):
        return part["next"], "wait"
    if part["missing"]:
        return f"Claude can prepare {join([CAN_COME[facet] for facet in part['missing']])}", "claude"
    return "Prepared, waiting for its stage", "wait"


def join(words):
    return words[0] if len(words) == 1 else f"{', '.join(words[:-1])} and {words[-1]}" if words else ""


def not_sorted(repository, plan, systems):
    """Design pages, data folders, code folders and tests that no part of the game claims."""
    claimed = set()
    for system in systems:
        for facet in ("design", "numbers", "content", "art"):
            claimed.update(place.partition("#")[0] for place in system.get(facet, []))
        claimed.update(f"{CODE}/{name}" for name in system.get("code", []))
        claimed.update(f"{TESTS}/{name}" for name in system.get("tests", []))
    ignored = plan["ignore"]["pages"]
    for name in ignored:
        repository.exists(name.rstrip("/"), f"{PLAN}, [ignore]")

    def is_claimed(name):
        return any(name == place or name.startswith(f"{place}/") for place in claimed)

    left = [name for name in repository.files if name.startswith("docs/") and name.endswith(".md")
            and name != SUMMARY and not is_claimed(name) and not any(name == page or (page.endswith("/") and name.startswith(page))
                                                 for page in ignored)]
    for folder in sorted(repository.folders):
        parent = str(PurePosixPath(folder).parent)
        inside = [place for place in claimed if place.startswith(f"{folder}/")]
        if parent == "Data" and not is_claimed(folder) and not inside:
            left.append(folder)
        if parent == CODE and folder != f"{CODE}/Core" and not is_claimed(folder):
            left.append(folder)
    left += [name for name in repository.files if name.startswith(f"{TESTS}/") and name.endswith(".cpp")
             and SIM_TEST.search(repository.text(name)) and not is_claimed(name)]
    return left


# ----------------------------------------------------------------- Percentages

def percent(there, needed):
    """Rounded down, so that 100% means everything."""
    return f"{100 * there // needed if needed else 0}%"


def groundwork(parts):
    """How many of the things the parts need before the 3D build are there, and how many they need.
    Code is only there when it has tests."""
    needed = [(part, facet) for part in parts for facet in BEFORE_UNREAL if part["state"][facet] != "none"]
    there = [part for part, facet in needed
             if part["state"][facet] == "there" and (facet != "code" or part["test_count"])]
    return len(there), len(needed)


def built_in_3d(parts):
    """How many of the assets the parts want are in the repository, and how many they want. A part that
    names none yet (no `unreal` list) counts as one still to come, so a few names can't add up to 100%."""
    return (sum(len(part["found"]) for part in parts),
            sum(len(part["wanted"]) if "unreal" in part else 1 for part in parts))


def browser_steps(repository):
    """How many steps of the browser version's build order are marked *Built*, and how many there are."""
    if not repository.exists(BROWSER_PLAN, "Tools/status.py, the browser version"):
        return 0, 0
    lines = repository.section(BROWSER_PLAN)[3]
    start = next((index for index, line in enumerate(lines) if line.startswith("|")), len(lines))
    end = next((index for index in range(start, len(lines)) if not lines[index].startswith("|")), len(lines))
    table = lines[start:end]
    if len(table) < 3 or not re.match(r"\|[ |:-]+$", table[1]):
        problem(BROWSER_PLAN.partition("#")[0], "the table under \"The build order\" can't be read, so the browser "
                "version can't be counted. It needs a heading row, a row of dashes and a row for each step.")
        return 0, 0
    return sum(bool(BUILT_STEP.search(row)) for row in table[2:]), len(table) - 2


def browser_line(state):
    built, steps = state["browser"]
    return (f"**The browser version is {percent(built, steps)} of the way** through its plan as a phone game: "
            f"{built} of {steps} steps {'is' if built == 1 else 'are'} built.")


def write_numbers(state):
    """What goes between README.md's two number markers. No date, or the check would fail the next morning."""
    lines = [browser_line(state), "",
             "| The 3D game, stage by stage | Groundwork | Built in 3D |", "| --- | ---: | ---: |"]
    for group in state["plan"]["group"]:
        inside = [part for part in state["parts"] if part["stage"] == group["stage"]]
        lines.append(f"| {group['row']} | {percent(*groundwork(inside))} | {percent(*built_in_3d(inside))} |")
    lines += ["", "Groundwork is what a stage needs before it can be built in 3D: designs, numbers, tested rules, words "
                  "and art. A script counts what is in this repository, about once a week."]
    return "\n\n" + "\n".join(lines) + "\n\n"


def between_markers(text):
    """The lines between README.md's two number markers, or None unless each is there once, in order."""
    _, start, rest = text.partition(NUMBERS_START)
    inside, end, _ = rest.partition(NUMBERS_END)
    once = text.count(NUMBERS_START) == 1 and text.count(NUMBERS_END) == 1
    return inside if start and end and once else None


# -------------------------------------------------------------- The path in Unreal

def current_stage(repository, plan):
    building = [title for level, title, _, _ in repository.outline(ROADMAP) if level == 3 and "🔨" in title]
    match = re.match(r"Stage (\d+)", building[0]) if len(building) == 1 else None
    if not match:
        problem(ROADMAP, "exactly one stage heading should carry the 🔨 of the stage being built.")
        return plan["group"][0]["stage"]
    return match.group(1)


def walk_path(repository, plan):
    """The steps to the fun check, each with whether it's done, and the one to do next (None after the last)."""
    ticked = [line[6:] for line in repository.text(ROADMAP).split("\n") if line.lower().startswith("- [x] ")]
    boxes = [line[6:] for line in repository.text(ROADMAP).split("\n") if re.match(r"- \[[ xX]\] ", line)]
    steps = []
    for step in plan["step"]:
        where = f"{PLAN}, step \"{step['name']}\""
        repository.exists(step["guide"], where)
        repository.exists(step["start"], where)
        box = step.get("box")
        if box and not any(line.startswith(box) for line in boxes):
            problem(where, f"{ROADMAP} has no checkbox that starts with \"{box}\".")
        found = step.get("found", [])
        steps.append({**step, "done": bool(found) and all(name in repository.assets for name in found)
                      or bool(box) and any(line.startswith(box) for line in ticked)})
    for index in range(len(steps) - 2, -1, -1):
        steps[index]["done"] = steps[index]["done"] or steps[index + 1]["done"]
    return steps, next((step for step in steps if not step["done"]), None)


# ------------------------------------------------------------ Choices still open

def cells(line):
    return [cell.strip().replace("\\|", "|") for cell in re.split(r"(?<!\\)\|", line.strip().strip("|"))]


def table_choices(lines):
    header, rows = cells(lines[0]), [cells(line) for line in lines[2:]]
    names = [plain(name).lower() for name in header]

    def column(pattern):
        return next((index for index, name in enumerate(names) if re.search(pattern, name)), None)

    title, answer = column(CHOICES.pattern), column(r"recommend")
    by, who, issue = column(r"decide by"), column(r"who decides"), column(r"issue")
    if title is None:
        return
    for row in rows:
        if len(row) != len(header) or any(re.search(r"\bdecided\b", cell, re.I) for cell in row):
            continue
        if who is not None and not re.search(r"\b(you|director)\b", row[who], re.I):
            continue  # Somebody else's to settle.
        label = plain(row[0]) if title else ""
        yield {"label": label if re.search(r"[A-Za-z]", label) else "",
               "title": plain(row[title]), "lead": row[title],
               "rest": (f"Recommended: {row[answer]}" if answer is not None else "")
               + (f"{'' if answer is None or row[answer].endswith(('.', '?')) else '.'} Decide by: {row[by]}." if by is not None else ""),
               "link": LINK.search(row[issue]).group(2) if issue is not None and LINK.search(row[issue]) else ""}


def list_choices(lines):
    items = []
    for line in lines:
        if match := re.match(r"(?:[-*]|\d+\.)\s+(.*)", line):
            items.append(match.group(1))
        elif items and re.match(r"\s+\S", line):
            items[-1] += " " + line.strip()
        elif items and not line.strip():
            continue
        elif items:
            break  # The paragraph after the list.
    for item in items:
        if re.search(r"\bDecided\b", item):
            continue
        bold = re.match(r"\*\*(.+?)\*\*\s*(.*)", item, re.S)
        lead, rest = bold.groups() if bold else re.match(r"(.+?[.?!](?=\s|$)|.+)\s*(.*)", item, re.S).groups()
        yield {"label": "", "title": plain(lead).rstrip(".,:"), "lead": lead, "rest": rest, "link": ""}


def find_choices(repository, plan):
    """Every list of choices in the docs with something still open, with when it starts to matter."""
    ignored = set(plan["ignore"].get("headings", []))
    for place in ignored:
        repository.exists(place, f"{PLAN}, [ignore]")
    places = {}
    for name in repository.files:
        if name.startswith("docs/") and name.endswith(".md") and name != SUMMARY \
                and not any(page.endswith("/") and name.startswith(page) for page in plan["ignore"]["pages"]):
            for level, title, anchor, lines in repository.outline(name):
                if level in (2, 3) and CHOICES.search(title) and f"{name}#{anchor}" not in ignored:
                    places[f"{name}#{anchor}"] = (title, lines)

    times = {time["key"] for time in plan["time"]}
    known = {}
    for entry in plan["list"]:
        where = f"{PLAN}, the list {entry['heading']}"
        if entry["heading"] not in places and repository.exists(entry["heading"], where):
            problem(where, "that heading doesn't sound like a list of choices any more, or [ignore] covers it.")
        for time in (entry["time"], *entry.get("later", {}).values()):
            if time not in times:
                problem(where, f"\"{time}\" isn't the key of a [[time]].")
        known[entry["heading"]] = entry

    found = []
    order = list(known)
    for place in sorted(places, key=lambda place: (order.index(place) if place in known else len(order), place)):
        title, lines = places[place]
        page = place.partition("#")[0]
        if any(re.match(r"All (are )?decided\b", line) for line in lines):
            continue
        table = [line for line in lines if line.startswith("|")]
        items = list(table_choices(table) if len(table) > 2 else list_choices(lines))
        # An item that only points at another list would be counted twice.
        items = [item for item in items if not any(
            normpath(str(PurePosixPath(page).parent / target)) in places
            for _, target in LINK.findall(item["lead"] + item["rest"]) if "://" not in target)]
        entry = known.get(place, {})
        for time in dict.fromkeys(entry.get("later", {}).get(item["label"], entry.get("time")) for item in items):
            found.append({"place": place, "page": page, "title": repository.outline(page)[0][1], "heading": title,
                          "time": time, "note": entry.get("note", "") if time == entry.get("time") else "",
                          "items": [item for item in items
                                    if entry.get("later", {}).get(item["label"], entry.get("time")) == time]})
    for choice in plan.get("choice", []):
        where = f"{PLAN}, choice \"{choice['title']}\""
        repository.exists(choice["page"], where)
        if choice["time"] not in times:
            problem(where, f"\"{choice['time']}\" isn't the key of a [[time]].")
    for keep in plan.get("keep", []):
        find_place(repository, plan, keep["page"], f"{PLAN}, \"{keep['title']}\"")
    return found


# ------------------------------------------------------------------- The summary

def from_docs(place):
    """A link as docs/status.md has to write it."""
    if "://" in place:
        return place
    name, mark, anchor = place.partition("#")
    return f"{relpath(name, 'docs')}{mark}{anchor}"


def write_summary(state):
    """The page a stranger reads: what can be played, how far each stage is, then the detail."""
    lines = [
        "# Where everything stands", "",
        "What can be played today, what is built and tested but switched off, and what is only planned.", "",
        NAV, "",
        "## What can be played today", "", write_today(state["plan"]), "",
        *write_glance(state), "",
        *write_parts(state), "",
        UNREAL_STARTS, "", *write_unreal(state), "", UNREAL_ENDS, "",
        *write_choices(state), "",
        *write_reading(state),
    ]
    if state["left"]:
        lines += ["## Not sorted yet", "",
                  "These arrived without being added to a part of the game in `Tools/status/systems.toml`.", "",
                  *(f"- [{name}]({from_docs(name)})" for name in state["left"]), ""]
    lines += ["## How this page is made", "",
              f"`{COMMAND}` makes it from what is really in the repository, with "
              "[the list of parts](../Tools/status/systems.toml) and [the plan](../Tools/status/plan.toml).", "",
              "Don't edit it by hand, and leave it out of pull requests. The weekly checks bring it up to date, "
              "so it can be a week behind."]
    return "\n".join(lines).rstrip("\n") + "\n"


def write_today(plan):
    """[today] from the plan, with its links rewritten from the repository's root to docs/."""
    text = plan.get("today", {}).get("text", "").strip()
    return LINK.sub(lambda link: f"[{link.group(1)}]({from_docs(link.group(2))})", text)


def counted(number, word):
    return f"{number} {word}{'' if number == 1 else 's'}"


def folded(title, lines):
    """A list that only some readers need, closed until tapped. The empty lines let GitHub read the Markdown inside."""
    return ["<details>", f"<summary>{title}</summary>", "", *lines, "", "</details>"]


def by_stage(state):
    """Each stage that has parts, in the plan's order: the group, its parts, and whether its turn is still to come."""
    stages = [group["stage"] for group in state["plan"]["group"]]
    now = stages.index(state["current"]) if state["current"] in stages else 0
    for number, group in enumerate(state["plan"]["group"]):
        inside = [part for part in state["parts"] if part["stage"] == group["stage"]]
        if inside:
            yield group, inside, number > now


def tested(parts):
    """The parts whose code is there and has tests of its own. A folder of bare table rows has none."""
    return [part for part in parts if part["state"]["code"] == "there" and part["test_count"]]


def write_glance(state):
    """For each stage, how much of what its parts need is there. Counted here, never typed in."""
    parts = state["parts"]
    designed = sum(part["state"]["design"] == "there" for part in parts)
    lead = f"All {len(parts)}" if designed == len(parts) else f"{designed} of the {len(parts)}"
    def short_name(group):
        return re.split(r"[:,]", group["title"])[0] + (", now" if group["stage"] == state["current"] else "")

    lines = ["## At a glance", "", browser_line(state), "",
             "| Stage | Groundwork | Built in 3D |", "| --- | ---: | ---: |",
             *(f"| {short_name(group)} | {percent(*groundwork(inside))} | {percent(*built_in_3d(inside))} |"
               for group, inside, _ in by_stage(state)), "",
             "Groundwork is how much of the designs, numbers, tested code, words and art a stage needs is here. "
             "Built in 3D counts the Unreal assets its parts name, and a part that names none yet counts as one still "
             "to come. Both round down.", "",
             f"{lead} parts of the game have a design. Each count below is out of the parts that need that thing.", "",
             "| Stage | Numbers | Tested code |", "| --- | --- | --- |"]
    for group, inside, _ in by_stage(state):
        cells = []
        for facet in ("numbers", "code"):
            need = [part for part in inside if part["state"][facet] != "none"]
            done = tested(need) if facet == "code" else [part for part in need if part["state"][facet] == "there"]
            cells.append(f"{len(done)} of {len(need)}" if need else "None needed")
        lines.append(f"| {short_name(group)} ({counted(len(inside), 'part')}) | {' | '.join(cells)} |")
    return lines + ["", "Numbers means data tables and helper scripts. Tested code is C++ simulation code that has tests "
                        "of its own. Code for later stages stays switched off until their turn."]


def write_parts(state):
    """A table for each stage, with a mark for each thing a part has. Stages still to come are folded away.

    Where a later part stands comes right after its name, so a phone shows it without scrolling sideways."""
    lines = ["## What exists for each part", "",
             "✅ means it's in the repository, ⬜ means it's still to come, and an empty cell means the part doesn't need it.", "",
             "Words means dialogue and other writing, drawings and maps. Art means models, sounds and pictures. "
             "Months are estimates.", "",
             f"Tap the line under a later stage to open it. There, {label('tested', 'Tested, switched off')} means written, "
             f"tested and switched off, and {label('planned', 'Only planned')} means still to be made."]
    heads = " | ".join(SHORT[facet] for facet in BEFORE_UNREAL)
    dashes = " | ".join(":---:" for _ in BEFORE_UNREAL)
    for group, inside, later in by_stage(state):
        table = ([f"| Part | Where it stands | {heads} |", f"| --- | --- | {dashes} |"] if later else
                 [f"| Part | {heads} | Unreal guide |", f"| --- | {dashes} | --- |"])
        for part in inside:
            marks = " | ".join({"there": "✅", "coming": "⬜", "none": ""}[part["state"][facet]] for facet in BEFORE_UNREAL)
            if later:
                table.append(f"| {name_link(part)} | {stands(part)} | {marks} |")
            else:
                link = f"[{part.get('weeks', 'Its build week')}]({from_docs(part['guide'])})" if part.get("guide") else ""
                table.append(f"| {name_link(part)} | {marks} | {link} |")
        if later:
            table = folded(f"{counted(len(inside), 'part')}, {len(tested(inside)) or 'none'} with tested code", table)
        lines += ["", f"### {group['title']}", "", f"{group['when']}.", "", *table]
    return lines


def label(kind, words):
    """One of the LABELS pictures, with the words as its alt text."""
    return f"![{words}]({from_docs(LABELS[kind])})"


def stands(part):
    """Where a part of a later stage stands: written and switched off, or only planned, then what it waits for.

    A part with nothing left to make, such as a research page, says what it waits for, or that it's written. Nothing
    here may depend on which assets have arrived: only the part between the Unreal markers follows the project."""
    waits = part.get("short") or part.get("next")
    if part["state"]["code"] == "there":
        if not part["test_count"]:
            return "Written, switched off"
        picture = label("tested", "Tested, switched off")
    elif part["missing"] or part["state"]["unreal"] != "none":
        picture = label("planned", "Only planned")
    else:
        return waits or "Written, nothing to build"
    return f"{picture} {waits}" if waits else picture


def name_link(part):
    """A part's name, leading to its first design anybody can open. One that only the owner can open is marked."""
    places = [place for _, place in part["has"]["design"]]
    public = next((place for place in places if "://" not in place), None)
    if public or not places:
        return f"[{part['name']}]({from_docs(public or SUMMARY)})"
    return f"[{part['name']}]({places[0]}) (private)"


def waiting_for_unreal(state):
    """Until there is a project file, the browser game goes first and the Unreal steps wait their turn."""
    return not any(name.endswith(".uproject") for name in state["repository"].assets)


def write_unreal(state):
    steps = state["steps"]
    done = sum(step["done"] for step in steps)
    started = [part for part in state["parts"] if part["found"]]
    lines = ["## The Unreal build, when its turn comes", ""]
    if waiting_for_unreal(state):
        lines += ["There is no Unreal project file yet, and nothing has run in the real Unreal editor. The browser game goes much "
                  "further before the engine is touched ([decided on 23 December 2026](proposals/perfect-weed-simulator.md"
                  "#where-the-game-stands-today)).", ""]
    else:
        lines += ["The Unreal project is in the repository."
                  + (" The parts it has something of are listed under the steps." if started else ""), ""]
    so_far = (f"None of the {len(steps)} steps to the fun check is done yet." if not done else
              f"All {len(steps)} steps to the fun check are done." if done == len(steps) else
              f"{done} of the {len(steps)} steps to the fun check {'is' if done == 1 else 'are'} done.")
    unseen = (" This page can't see any work before [session 5](guides/first-month/week-1.md#session-5-make-the-real-project), "
              "which makes the project.") if waiting_for_unreal(state) else ""
    lines.append(f"{so_far} The fun check asks whether selling the first harvest is fun.{unseen}")
    rows = ["| Guide | What it ends with | Status |", "| --- | --- | --- |"]
    for step in steps:
        rows.append(f"| [{step['part']}]({from_docs(step['guide'])}) | {step['name']} | {'Done' if step['done'] else 'Not yet'} |")
    lines += ["", *folded(f"The {len(steps)} steps to the fun check", rows)]
    if started:
        lines.append("")
    for part in started:
        left = [name for name in part["wanted"] if name not in part["found"]]
        lines.append(f"- {part['name']}: {join([f'`{name}`' for name in part['found']])}"
                     + (f". Still to come: {join([f'`{name}`' for name in left])}" if left else ""))
    return lines


def write_choices(state):
    plan = state["plan"]
    lines = ["## Choices still open", "",
             "Nothing is held up by these: the designs already follow the suggested answers. They are listed by when a change "
             "would start to cost something.", "",
             f"More of them, mostly about code, are [questions on GitHub]({GITHUB}/issues?q=is%3Aissue+is%3Aopen+label%3Aquestion)."]
    for time in [*plan["time"], {"key": None, "title": "No date yet"}]:
        lists = [entry for entry in state["choices"] if entry["time"] == time["key"]]
        alone = [choice for choice in plan.get("choice", []) if choice["time"] == time["key"]]
        if not lists and not alone:
            continue
        rows = [f"- [{choice['title']}]({from_docs(choice['page'])})" for choice in alone]
        for entry in lists:
            rows.append(f"- [{entry['title']}]({from_docs(entry['place'])})" + (f". {entry['note']}" if entry["note"] else ""))
            rows += [f"  - {' '.join(filter(None, (item['label'], item['title'])))}" for item in entry["items"]]
        number = len(alone) + sum(len(entry["items"]) for entry in lists)
        lines += ["", f"### {time['title']}", "", *folded(counted(number, "choice"), rows)]
    if plan.get("keep"):
        lines += ["", "### Ideas to keep or cut, any time", "",
                  "New ideas, by number. One gets built after the developer keeps it. A link marked private opens only for "
                  "the project's owner.", "",
                  *(f"- [{keep['title']}]({from_docs(find_place(state['repository'], plan, keep['page'], PLAN)[1])}): "
                    f"{keep['which']}" + (" (private)" if keep["page"].startswith("private:") else "")
                    for keep in plan["keep"])]
    return lines


def write_reading(state):
    lines, number = ["## A reading order for somebody new", ""], 0
    for shelf in state["plan"]["read"]:
        lines += [f"**{shelf['title']}**", ""]
        for entry in shelf["pages"]:
            number += 1
            title = state["repository"].outline(entry["page"])[0][1]
            lines.append(f"{number}. [{title}]({from_docs(entry['page'])}): {entry['why']}")
        lines.append("")
    return lines


def without_unreal(text):
    """The summary without what follows the Unreal project, and what was taken out."""
    start, end = text.find(UNREAL_STARTS), text.find(UNREAL_ENDS)
    kept, taken = (text, "") if start < 0 or end < 0 else (text[:start] + text[end:], text[start:end])
    return BUILT_CELL.sub("", kept), taken + " ".join(BUILT_CELL.findall(kept))


def changed_here(old, page=SUMMARY, part=lambda text: text):
    """Whether this branch changed a page, or one `part` of it: it is neither what main had when the branch
    started nor what main's newest copy has. Without an origin/main to compare with, nobody can tell."""
    def on_main(commit):
        done = subprocess.run(["git", "show", f"{commit}:{page}"], cwd=ROOT, capture_output=True)
        return done.stdout.decode("utf-8", "replace") if done.returncode == 0 else None

    newest = on_main(MAIN)
    if newest is None:
        return False
    started = on_main(git("merge-base", MAIN, "HEAD").strip() or MAIN)
    return old not in {part(copy or "") for copy in (newest, started)}


def check_front(numbers):
    old = between_markers((ROOT / FRONT).read_text(encoding="utf-8"))
    if old == numbers:
        print(f"  ✓ Status: {FRONT}'s numbers match the repository.")
    elif not changed_here(old, FRONT, between_markers):
        print(f"  ✓ Status: {FRONT}'s numbers are behind, which is fine: the weekly checks bring them up to date.")
    else:
        print(f"  ✗ The numbers in {FRONT} were changed on this branch and don't match the repository. Run {COMMAND}, "
              f"commit {FRONT}, and take main's copy of the summary back: {TAKE_MAINS}")
        return 1
    return 0


def check_summary(summary):
    path = ROOT / SUMMARY
    old = path.read_bytes().decode("utf-8") if path.exists() else ""
    (kept, in_unreal), (now, now_in_unreal) = without_unreal(old), without_unreal(summary)
    if kept != now:
        before, after = kept.split("\n"), now.split("\n")
        gone, new = [line for line in before if line not in after], [line for line in after if line not in before]
        if not changed_here(old):
            print(f"  ✓ Status: the list of parts and the plan fit the repository. {SUMMARY} is {len(gone) + len(new)} "
                  "line(s) behind, which is fine: the weekly checks bring it up to date, and pull requests leave it alone.")
            return 0
        print(f"  ✗ {SUMMARY} was changed on this branch and doesn't match the repository. Pull requests leave that "
              f"page alone, so that they can't collide on it. Take main's copy back: {TAKE_MAINS}")
        print(f"    (The weekly checks are the ones that bring it up to date: {COMMAND}, then commit the page.)")
        for sign, changed in (("-", gone), ("+", new)):
            for line in changed[:4]:
                print(f"      {sign} {line[:150]}")
        return 1
    if in_unreal != now_in_unreal:
        print(f"  ✓ Status: up to date. Something new is in the Unreal project: {COMMAND} ticks it off.")
    else:
        print("  ✓ Status: the summary matches the repository.")
    return 0


# ---------------------------------------------------------------- The phone page

def web(place, repository=None):
    if "://" in place:
        return place
    name, mark, anchor = place.partition("#")
    kind = "tree" if repository and name in repository.folders else "blob"
    return f"{GITHUB}/{kind}/main/{name}{mark}{anchor}"


def esc(text):
    return html.escape(str(text), quote=True)


def inline(text, page):
    """One line of Markdown from a page as HTML, with its links pointing at GitHub."""
    out, last = [], 0
    for match in INLINE.finditer(text):
        out.append(esc(text[last:match.start()]))
        code, label, target, bold, italic = match.groups()
        if code is not None:
            out.append(f"<code>{esc(code)}</code>")
        elif target is not None:
            if "://" not in target:
                path, mark, anchor = target.partition("#")
                target = web((normpath(str(PurePosixPath(page).parent / unquote(path))) if path else page) + mark + anchor)
            safe = target.startswith(("https://", "http://"))
            out.append(f'<a href="{esc(target)}">{inline(label, page)}</a>' if safe else inline(label, page))
        elif bold is not None:
            out.append(f"<b>{inline(bold, page)}</b>")
        else:
            out.append(f"<i>{inline(italic, page)}</i>")
        last = match.end()
    return "".join(out) + esc(text[last:])


def git(*arguments):
    done = subprocess.run(["git", *arguments], cwd=ROOT, capture_output=True, text=True)
    return done.stdout if done.returncode == 0 else ""


def landed(count=12):
    """The newest pull requests on main, and when the last one landed."""
    branch = "origin/main" if git("rev-parse", "--verify", "--quiet", "origin/main") else "HEAD"
    changes = []
    for entry in git("log", "--first-parent", f"-{count * 3}", "--format=%cI%x1f%s%x1f%b%x1e", branch).split("\x1e"):
        if entry.strip():
            when, subject, body = entry.strip("\n").split("\x1f")
            number = MERGED.search(subject)
            title = next((line for line in body.split("\n") if line.strip()), subject) if number and number.group(1) else subject
            changes.append((when, next(filter(None, number.groups()), "") if number else "", title.strip()))
    return [change for change in changes if change[1]][:count], changes[0][0] if changes else ""


def questions_on_github(plan, linked):
    """Open issues with the label `question`, or None when GitHub can't be asked from here."""
    try:
        done = subprocess.run(["gh", "api", f"repos/{REPOSITORY}/issues?state=open&labels=question&per_page=100"],
                              cwd=ROOT, capture_output=True, text=True, timeout=30)
        issues = json.loads(done.stdout) if done.returncode == 0 else None
    except (OSError, ValueError, subprocess.TimeoutExpired):
        issues = None
    if issues is None:
        return None
    times, found = plan.get("issues", {}), []
    for issue in issues:
        if "pull_request" in issue or issue["html_url"].lower() in linked:
            continue
        title = re.sub(r"^Decide:\s*", "", issue["title"])
        named = re.search(r"\s*\((?:demo )?(stage|version|update) (\d)\)$", title, re.I)
        if named:
            title = title[:named.start()]
            kind, number = named.group(1).lower(), named.group(2)
            time = "after" if kind == "update" else {"1": "now", "4": "3" if kind == "version" else "4",
                                                      "5": "3", "6": "4"}.get(number, number)
        else:
            time = "now"
        suggested = re.findall(r"\*\*([^*]+?) \((?:suggested|recommended)\)", issue.get("body") or "")
        found.append({"time": times.get(str(issue["number"]), time), "title": title[:1].upper() + title[1:],
                      "number": issue["number"], "link": issue["html_url"],
                      "rest": f"Suggested: {suggested[0]}." if len(suggested) == 1 else ""})
    return sorted(found, key=lambda issue: issue["number"])


def minutes(repository, page):
    return max(1, round(len(plain(repository.text(page)).split()) / 220))


def button(place, words, repository=None, quiet=False):
    inside = place.startswith("#")
    return (f'<a class="go{" quiet" if quiet else ""}" href="{esc(place if inside else web(place, repository))}">'
            f"{esc(words)}</a>")


def page_next(state, play, count):
    """The cards under "Next for you". Until the Unreal project exists, the browser game is first and Unreal is last."""
    here, early = state["here"], waiting_for_unreal(state)
    cards = []
    if play:
        cards.append("<h3>On your phone: play the first week</h3><p>Version one runs in your browser, on the game's real "
                     "numbers. What's fun and what drags is the most useful thing you can tell us now.</p>"
                     f"<p>{button(play, 'Play it')}</p>")
    elif early:
        cards.append("<h3>On your phone: the browser version comes first</h3><p>Version one runs in a phone browser, on the "
                     "game's real numbers. Open it from your private link, and say what's fun and what drags.</p>")
    if here:
        unreal = (
            f"<h3>{'Later, at your PC' if early else 'At your PC'}: {esc(here['first'][:1].lower() + here['first'][1:])}</h3>"
            f"<p>{esc(here['part'])}. "
            + ("It waits while the browser game goes much further. This page can't see your work until session 5 makes the project."
               if early else f"You end it with: {esc(here['name'][:1].lower() + here['name'][1:])}.")
            + f"</p><p>{button(here['start'], 'Open the guide', quiet=early)}</p>")
    else:
        unreal = "<h3>The fun check is done</h3><p>Every step of version one is ticked off.</p>"
    choices = (f"<h3>When you have a minute: {count} choices about version one</h3><p>Nothing is held up by them: the "
               f"designs follow the suggested answers. Mark the ones you'd like to change.</p><p>{button('#choices', 'See them', quiet=True)}</p>")
    cards += [choices, unreal] if early else [unreal, choices]
    return "".join(f'<div class="card">{card}</div>' for card in cards)


def page_picture(state):
    first = [part for part in state["parts"] if part["stage"] == state["current"]]
    later = [part for part in state["parts"] if part["stage"] != state["current"]]
    rows, said = [], []
    for facet, title in FACETS.items():
        counts = []
        strips = []
        for parts in (first, later):
            need = [part for part in parts if part["state"][facet] != "none"]
            done = [part for part in need if part["state"][facet] == "there"]
            counts.append((len(done), len(need)))
            strips.append(f'<span class="half" style="flex-grow:{len(parts)}">{len(done)} of {len(need)}<span class="strip">'
                          + "".join(f'<i class="{part["state"][facet]}"></i>' for part in parts) + "</span></span>")
        said.append(f"{title}: {counts[0][0]} of {counts[0][1]} for version one, {counts[1][0]} of {counts[1][1]} for later.")
        rows.append(f'<div class="fact"><b>{esc(title)}</b><div class="strips">{"".join(strips)}</div></div>')
    return (f'<div class="picture" role="img" aria-label="{esc(" ".join(said))}"><div class="strips heads">'
            f'<span class="half" style="flex-grow:{len(first)}">Version one</span>'
            f'<span class="half" style="flex-grow:{len(later)}">Later versions</span></div>{"".join(rows)}</div>')


def page_path(state):
    items = []
    for step in state["steps"]:
        kind = "done" if step["done"] else "here" if step is state["here"] else "ahead"
        said = {"done": "Done", "here": "Next in Unreal" if waiting_for_unreal(state) else "You are here", "ahead": ""}[kind]
        items.append(f'<li class="{kind}"><a href="{esc(web(step["guide"]))}"><span class="part-name">{esc(step["name"])}</span>'
                     f'<span class="when">{esc(step["part"])}</span></a>' + (f'<span class="tag">{said}</span>' if said else "") + "</li>")
    return f'<ol class="path">{"".join(items)}</ol>'


def page_parts(state):
    repository, out = state["repository"], []
    who = {"pc": "Unreal, later" if waiting_for_unreal(state) else "At your PC", "claude": "Claude", "wait": ""}
    for group in state["plan"]["group"]:
        inside = [part for part in state["parts"] if part["stage"] == group["stage"]]
        if not inside:
            continue
        rows = []
        for part in inside:
            words, by = next_step(part, state["current"])
            marks = "".join(f'<i class="{part["state"][facet]}"></i>' for facet in FACETS)
            facts = []
            for facet, title in FACETS.items():
                kind = part["state"][facet]
                if kind == "none":
                    continue
                if facet == "unreal":
                    if part["wanted"]:
                        left = [name for name in part["wanted"] if name not in part["found"]]
                        said = " ".join(filter(None, (
                            f"In: {join([f'<code>{esc(name)}</code>' for name in part['found']])}." if part["found"] else "",
                            f"Not yet: {join([f'<code>{esc(name)}</code>' for name in left])}." if left else "")))
                    else:
                        said = "Not yet."
                elif kind == "coming":
                    said = "Still to come."
                else:
                    said = ", ".join(f'<a href="{esc(web(place, repository))}">{esc(name)}</a>' for name, place in part["has"][facet])
                    if facet == "code" and part["test_count"]:
                        said += f", {part['test_count']} tests"
                facts.append(f'<div class="has {kind}"><dt><i class="{kind}"></i>{esc(title)}</dt><dd>{said}</dd></div>')
            go = button(part["guide"], "How it's built", quiet=True) if part.get("guide") else ""
            rows.append(
                f'<details class="part"><summary><span class="part-text"><span class="part-name">{esc(part["name"])}</span>'
                f'<span class="when">{esc(words)}{f" · {who[by]}" if by == "pc" and part["stage"] == state["current"] else ""}'
                f'</span></span><span class="marks" aria-hidden="true">{marks}</span></summary><div class="inside">'
                f'<p>{esc(part["about"])}</p><dl>{"".join(facts)}</dl>{f"<p>{go}</p>" if go else ""}</div></details>')
        out.append(f'<h3>{esc(group["title"])}</h3><p class="when">{esc(group["when"])}</p>{"".join(rows)}')
    return "".join(out)


def choice_item(title, words, say, link="", link_words=""):
    more = f' <a href="{esc(link)}">{esc(link_words)}</a>' if link else ""
    return (f'<li><label><input type="checkbox" data-say="{esc(say)}"><span>{words}{more}</span></label></li>')


def page_choices(state, issues):
    """The choices as HTML, and how many there are about version one."""
    plan, out, first = state["plan"], [], 0
    for time in [*plan["time"], {"key": None, "title": "No date yet"}]:
        blocks, count = [], 0
        alone = [choice for choice in plan.get("choice", []) if choice["time"] == time["key"]]
        if alone:
            blocks.append('<ul class="choices">' + "".join(
                choice_item(choice["title"], f"<b>{esc(choice['title'])}.</b> {esc(choice['detail'])}", choice["title"],
                            web(choice["page"]), "Read more") for choice in alone) + "</ul>")
            count += len(alone)
        for entry in state["choices"]:
            if entry["time"] != time["key"]:
                continue
            items = []
            for item in entry["items"]:
                name = " ".join(filter(None, (item["label"], item["title"])))
                lead = inline(item["lead"], entry["page"])
                words = f"<b>{esc(item['label'])} {lead}</b>" if item["label"] else f"<b>{lead}</b>"
                number = re.search(r"/issues/(\d+)$", item["link"])
                items.append(choice_item(name, f"{words} {inline(item['rest'], entry['page'])}".rstrip(),
                                         f"{name} ({entry['title']})", item["link"],
                                         f"Issue {number.group(1)}" if number else "More"))
            count += len(items)
            note = f" {esc(entry['note'])}" if entry["note"] else ""
            blocks.append(f'<h4><a href="{esc(web(entry["place"]))}">{esc(entry["title"])}</a></h4>'
                          + (f'<p class="when">{note.strip()}</p>' if note else "") + f'<ul class="choices">{"".join(items)}</ul>')
        mine = [issue for issue in issues or [] if issue["time"] == time["key"]]
        if mine:
            blocks.append("<h4>Questions on GitHub</h4>" + '<ul class="choices">' + "".join(
                choice_item(issue["title"], f"<b>{esc(issue['title'])}</b> {esc(issue['rest'])}".rstrip(),
                            f"{issue['title']} (issue {issue['number']})", issue["link"], f"Issue {issue['number']}")
                for issue in mine) + "</ul>")
            count += len(mine)
        if blocks:
            if time["key"] == plan["time"][0]["key"]:
                first = count
            out.append(f'<details class="when-group"{" open" if time["key"] == plan["time"][0]["key"] else ""}><summary>'
                       f'<span class="part-name">{esc(time["title"])}</span><span class="when">{count}</span></summary>'
                       f'<div class="inside">{"".join(blocks)}</div></details>')
    if plan.get("keep"):
        rows = "".join(f'<li><a href="{esc(web(find_place(state["repository"], plan, keep["page"], PLAN)[1]))}">'
                       f'{esc(keep["title"])}</a>, {esc(keep["which"])}</li>' for keep in plan["keep"])
        out.append('<details class="when-group"><summary><span class="part-name">Ideas to keep or cut, any time</span>'
                   f'<span class="when">{len(plan["keep"])} lists</span></summary><div class="inside"><p>New ideas, by number. One gets built after you keep it.</p>'
                   f'<ul class="plain">{rows}</ul></div></details>')
    return "".join(out), first


def page_reading(state):
    out, number = [], 1
    for shelf in state["plan"]["read"]:
        rows = "".join(
            f'<li><a href="{esc(web(entry["page"]))}"><span class="part-name">{esc(state["repository"].outline(entry["page"])[0][1])}'
            f'</span></a><span class="when">{minutes(state["repository"], entry["page"])} min</span><p>{esc(entry["why"])}</p></li>'
            for entry in shelf["pages"])
        out.append(f'<h3>{esc(shelf["title"])}</h3><ol class="reading" start="{number}">{rows}</ol>')
        number += len(shelf["pages"])
    return "".join(out)


def page_landed(changes):
    rows = []
    for _, number, title in changes:
        kind, words = re.match(r"(?:(\w+):\s*)?(.*)", title).groups()
        rows.append(f'<li><a href="{GITHUB}/pull/{esc(number)}">{esc(words[:1].upper() + words[1:])}</a>'
                    + (f' <span class="when">{esc(kind)}</span>' if kind else "") + "</li>")
    return f'<ul class="plain landed">{"".join(rows)}</ul>' if rows else "<p>Nothing to show: this copy has no history.</p>"


def build_page(state, play):
    parts = [part for part in state["parts"] if part["stage"] == state["current"]]
    ready = [part for part in parts if not part["missing"]]
    needed = [part for part in parts if part["wanted"]]
    built = [part for part in needed if len(part["found"]) == len(part["wanted"])]
    if built:
        lede = f"{len(built)} of the {len(needed)} parts of version one that go into Unreal are there."
        heading = "What each part has so far"
    else:
        lede = (f"{len(ready)} of version one's {len(parts)} parts are ready to build. None of them is in Unreal yet, "
                + ("and that waits while the browser game goes further." if waiting_for_unreal(state)
                   else "and that part needs you at your PC."))
        heading = "Ready on paper, empty in Unreal"
    linked = {item["link"].lower() for entry in state["choices"] for item in entry["items"] if item["link"]}
    issues = questions_on_github(state["plan"], linked)
    choices, count = page_choices(state, issues)
    changes, when = landed()
    slots = {
        "lede": esc(lede), "heading": esc(heading), "when": esc(when), "next": page_next(state, play, count),
        "picture": page_picture(state), "path": page_path(state), "parts": page_parts(state), "choices": choices,
        "reading": page_reading(state), "landed": page_landed(changes), "summary": esc(web(SUMMARY)),
        "questions": esc(f"{GITHUB}/issues?q=is%3Aissue+is%3Aopen+label%3Aquestion"),
        "pulls": esc(f"{GITHUB}/pulls?q=is%3Apr+is%3Amerged"),
    }
    template = state["repository"].text(TEMPLATE)
    path = ROOT / PAGE
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(re.sub(r"\{\{(\w+)\}\}", lambda slot: slots[slot.group(1)], template), encoding="utf-8")
    print(f"  ✓ {PAGE} is ready to publish." + ("" if issues is not None else
          " GitHub couldn't be asked from here, so its questions are only a link."))


# -------------------------------------------------------------------------- Main

def main():
    arguments = argparse.ArgumentParser(description="Shows where the whole project stands.")
    arguments.add_argument("--check", action="store_true",
                           help="only say whether the list of parts and the plan fit the repository")
    arguments.add_argument("--page", action="store_true",
                           help="build the phone page in Saved/Status/ and leave docs/status.md and README.md alone")
    arguments.add_argument("--play", default="", metavar="LINK",
                           help="with --page: the private link to the browser prototype, for a button that opens it")
    options = arguments.parse_args()

    repository = Repository()
    systems, plan = read_settings(repository)
    stages = [group["stage"] for group in plan["group"]]
    current = current_stage(repository, plan)
    names = [system.get("name") for system in systems]
    for name in sorted({name for name in names if names.count(name) > 1}):
        problem(SYSTEMS, f"\"{name}\" is in there twice.")
    for shelf in plan["read"]:
        for entry in shelf["pages"]:
            repository.exists(entry["page"], f"{PLAN}, the reading order")
    today = plan.get("today", {}).get("text", "").strip()
    if not today:
        problem(PLAN, "[today] has no text, and it's the first thing docs/status.md says.")
    for _, target in LINK.findall(today):
        if "://" not in target:
            repository.exists(target, f"{PLAN}, [today]")
    for picture in LABELS.values():
        repository.exists(picture, "Tools/status.py, the labels")
    for group in plan["group"]:
        if not group.get("row"):
            problem(PLAN, f"the [[group]] \"{group['stage']}\" has no row: the words for it in {FRONT}'s table.")
    if repository.exists(FRONT, "Tools/status.py, the numbers") and between_markers(repository.text(FRONT)) is None:
        problem(FRONT, "the numbers need these two lines, once each and in this order. Put them back where the numbers go:"
                       f"\n      {NUMBERS_START}\n      {NUMBERS_END}")
    browser = browser_steps(repository)
    steps, here = walk_path(repository, plan)
    state = {"repository": repository, "plan": plan, "current": current, "steps": steps, "here": here, "browser": browser,
             "parts": [look_at(repository, plan, system, stages) for system in systems],
             "choices": find_choices(repository, plan), "left": not_sorted(repository, plan, systems)}
    if problems:
        for line in problems:
            print(f"  ✗ {line}")
        print(f"\nFound {len(problems)} problem(s) in the project's status.")
        return 1

    summary = write_summary(state)
    if options.check:
        return max(check_summary(summary), check_front(write_numbers(state)))
    if options.page:
        build_page(state, options.play)
        return 0
    (ROOT / SUMMARY).write_text(summary, encoding="utf-8")
    print(f"  ✓ {SUMMARY} is up to date." + (f" {len(state['left'])} new thing(s) aren't sorted into a part yet: "
          f"see the end of the page." if state["left"] else ""))
    front, numbers = repository.text(FRONT), write_numbers(state)
    old = between_markers(front)
    if old != numbers:
        (ROOT / FRONT).write_text(front.replace(NUMBERS_START + old + NUMBERS_END, NUMBERS_START + numbers + NUMBERS_END),
                                  encoding="utf-8")
        print(f"  ✓ The numbers in {FRONT} changed: commit {FRONT} together with {SUMMARY}.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
