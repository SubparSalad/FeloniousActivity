#!/usr/bin/env python3
"""Checks that the docs still match the repository.

Docs go stale quietly: a file gets renamed, a heading changes, a test is added,
and a page somewhere still says the old thing. This script catches the kinds of
staleness a script can see.

What it checks, in every Markdown page (and paths in scripts too):
  1. Links: every link to a file in the repository points at a file that exists,
     with the same upper and lower case (Linux cares), and every link to a
     heading points at a heading that exists.
  2. File names: every path written out, such as Tools/story.py or
     Data/Core/DT_GameRules.csv, is a real file or folder.
  3. Table and asset names: every DT_, SM_, SW_ and Curve_ name is a real file in Data/ or
     SourceArt/, or is listed below in PROPOSED as an idea that isn't built yet.
     Where a page says `Something` in `DT_SomeTable`, the table has it.
  4. Lost pages: every page can be reached by following links from docs/README.md. A link to a
     folder without a README reaches every page in it, since GitHub then lists them all: that's how
     a new page in docs/to-review/ needs no line anywhere, so two new ones can't collide.
  5. The folder tree in CONTRIBUTING.md lists every top-level folder.
  6. The simulation plugin's README doesn't say how many tests there are. Every pull
     request with a new test used to change that number, so any two of them collided.
  7. The playtest targets: the printed sheet and the first ten minutes' page give
     the same times as Tools/playtest/targets.csv.
  8. Row counts: where the first table of Data/README.md says how many rows a data
     table has in a demo version, the table has that many.

It can't tell whether two pages describe a design differently. That still takes
a reader.

Run it from anywhere:  python3 Tools/check-docs.py
Tools/check-repo.sh runs it too, so GitHub checks every push.
Only the Python standard library is used.
"""

import argparse
import csv
import os
import re
import subprocess
import sys
from collections import Counter
from pathlib import Path, PurePosixPath
from posixpath import normpath
from urllib.parse import unquote

from tablekit import reading

ROOT = Path(__file__).resolve().parent.parent
INDEX = "docs/README.md"
FRONT_PAGE = "README.md"
FOLDER_TREE = "CONTRIBUTING.md"
PLUGIN = "Plugins/FeloniousSim"
TARGETS = "Tools/playtest/targets.csv"
DATA_README = "Data/README.md"

# Tables and models that a design proposes and nobody has made yet. Add a name here when
# a doc proposes one, and take it out when it arrives in Data/ or SourceArt/.
PROPOSED = {
    # docs/mechanics/
    "DT_BuyerClues", "DT_Chores", "DT_CoverStories", "DT_HaggleReasons", "DT_HaggleRules",
    "DT_HidingSpots", "DT_Items",
    "DT_Noses", "DT_SearchProfiles", "DT_SmellLinks",
    "DT_SmellRooms", "DT_SmellSources", "DT_TenantLessons", "DT_TenantRules", "DT_Wallets",
    "DT_WarmthEvents", "DT_Witnesses",
    # docs/proposals/lamps-and-gear.md
    "DT_GrowSpots",
    # docs/guides/build-weeks/weeks-39-43.md
    "DT_StreetPeople",
    # docs/guides/build-weeks/weeks-44-47.md
    "DT_PatrolRules",
    # docs/guides/build-weeks/weeks-48-52.md
    "SM_CaseFolder",
    # docs/proposals/cheap-buyer-and-offers.md
    "DT_BulkBuyers",
}

# Pages that GitHub or a tool shows on its own, so nothing needs to link to them.
STANDALONE = re.compile(r"^(CLAUDE\.md$|\.github/|docs/changes/|docs/bug-hunt/bugs/|docs/resume/)")

FENCE = re.compile(r"^[ \t]*(```|~~~).*?^[ \t]*\1[ \t]*$", re.S | re.M)
CODE = re.compile(r"`[^`\n]*`")
LINK = re.compile(r"\]\(<?([^)\s>]+)>?(?:\s+\"[^\"]*\")?\)|(?:src|href)=\"([^\"]+)\"")
HEADING = re.compile(r"^#{1,6}\s+(.*?)\s*#*$", re.M)
HTML_ANCHOR = re.compile(r"(?:id|name)=\"([^\"]+)\"")
EXTERNAL = re.compile(r"^[a-z][a-z0-9+.-]*:", re.I)
WRITTEN_PATH = re.compile(r"(?<![\w/.~$-])((?:Tools|Data|docs|Plugins|SourceArt|\.github)/[\w./-]*\w)")
ASSET = re.compile(r"\b(?:DT|SM|SW|Curve)_\w+")
# `Column` in `DT_Table`, or `Column` in the `Row` row of `DT_Table`.
IN_TABLE = re.compile(
    r"`(\w+)`(?: \([^)]*\))?(?: (?:columns?|row|preset))? (?:in|of|from) (?:the )?"
    r"(?:`(\w+)` (?:row|rows|rules|preset) (?:in|of) (?:the )?)?`(?:\w+/)*(DT_\w+)`")
COUNT_CLAIM = re.compile(r"\b(\d+)(?: of (\d+))? tests\b")
# In Data/README.md's first table: the link to a data table, and what its last cell can say between two commas.
TABLE_LINK = re.compile(r"\[((?:\w+/)+\w+\.csv)\]\(")
ROWS_IN_VERSION = re.compile(r"(\d+)\b[^()]*?(?: in v(\d+)|\(v(\d+)\))$")      # "3 in v6", "12 problems (v4)"
ROWS_IN_VERSIONS = re.compile(r"(\d+) more \(v(\d+) to v(\d+)\)$")              # "21 more (v2 to v5)"

problems = []


def problem(where, message):
    problems.append(f"{where}: {message}")


def no_repository(trouble):
    """What to say when Git fails, in place of a Python error: a copy downloaded as a zip has no .git folder."""
    said = (getattr(trouble, "stderr", "") or str(trouble)).strip()
    return (f"This script gets its list of files from Git, and Git can't read this repository:\n  {said}\n"
            "A copy downloaded as a zip has no Git in it. Clone the repository instead.")


def repository_files():
    """Every file git tracks or would add, so a page is checked before it's committed."""
    try:
        listed = subprocess.run(["git", "ls-files", "-z", "--cached", "--others", "--exclude-standard"],
                                cwd=ROOT, check=True, capture_output=True, text=True).stdout
    except (OSError, subprocess.CalledProcessError) as trouble:
        sys.exit(no_repository(trouble))
    return sorted({name for name in listed.split("\0") if name
                   and ((ROOT / name).is_file() or name.startswith("Data/") and os.path.lexists(ROOT / name))})


def read_texts(files):
    """The text of every page and script. One that another editor saved in another encoding is a problem to report."""
    texts = {}
    for name in files:
        if name.endswith((".md", ".py", ".sh", ".yml")):
            try:
                texts[name] = (ROOT / name).read_text(encoding="utf-8")
            except UnicodeDecodeError:
                problem(name, "isn't saved as UTF-8, so it can't be read. In VS Code: click the encoding at the bottom right, then Save with Encoding, then UTF-8.")
    return texts


def folders_of(files):
    folders = set()
    for name in files:
        folders.update(str(parent) for parent in PurePosixPath(name).parents if str(parent) != ".")
    return folders


def blank_fences(text):
    """Blanks fenced code but keeps its line breaks, so line numbers stay right."""
    return FENCE.sub(lambda block: "\n" * block.group(0).count("\n"), text)


def heading_anchors(text):
    """The names GitHub gives a page's headings: lower case, no punctuation, dashes for spaces."""
    anchors, seen = set(HTML_ANCHOR.findall(text)), {}
    for heading in HEADING.findall(text):
        plain = re.sub(r"\[([^\]]*)\]\([^)]*\)", r"\1", heading)
        name = re.sub(r"[^\w\- ]", "", plain.replace("*", "").strip().lower()).replace(" ", "-")
        repeats = seen.get(name, 0)
        seen[name] = repeats + 1
        anchors.add(f"{name}-{repeats}" if repeats else name)
    return anchors


def check_links(pages, files, folders):
    """Returns the pages each page links to, for the lost pages check."""
    anchors = {name: heading_anchors(text) for name, text in pages.items()}
    links = {name: set() for name in pages}
    for name, text in pages.items():
        for number, line in enumerate(text.split("\n"), 1):
            for match in LINK.finditer(CODE.sub("", line)):
                link = match.group(1) or match.group(2)
                if EXTERNAL.match(link):
                    continue
                path, _, anchor = link.partition("#")
                target = normpath(str(PurePosixPath(name).parent / unquote(path))) if path else name
                if target not in files and target not in folders and target != ".":
                    same = next((f for f in files if f.lower() == target.lower()), None)
                    problem(f"{name}:{number}", f"the link to {link} goes nowhere"
                            + (f"; the file is {same}, and upper and lower case must match." if same
                               else ". Was the file moved or renamed?"))
                    continue
                if target in folders and f"{target}/README.md" in files:
                    target = f"{target}/README.md"
                if anchor and target in anchors and anchor not in anchors[target]:
                    problem(f"{name}:{number}", f"the link to {link} names a heading that isn't in {target}.")
                if target in pages:
                    links[name].add(target)
                elif target in folders:
                    links[name].update(page for page in pages if str(PurePosixPath(page).parent) == target)
    return links


def check_written_paths(texts, files, folders):
    without_ending = {str(PurePosixPath(name).with_suffix("")) for name in files}
    for name, text in texts.items():
        for number, line in enumerate(text.split("\n"), 1):
            for path in WRITTEN_PATH.findall(line):
                if path not in files and path not in folders and path not in without_ending:
                    problem(f"{name}:{number}", f"{path} doesn't exist. Was it moved or renamed?")


def read_tables(files):
    tables = {}
    for name in files:
        if name.startswith("Data/") and name.endswith(".csv"):
            try:
                with open(ROOT / name, encoding="utf-8-sig", newline="") as handle:
                    rows = [row for row in csv.reader(handle) if row]
            except (OSError, UnicodeError, csv.Error):
                continue
            if rows:
                tables[PurePosixPath(name).stem] = (
                    {row[0] for row in rows[1:]}, {cell for row in rows for cell in row})
    return tables


def check_names(pages, files):
    made = {PurePosixPath(name).stem for name in files if name.startswith(("Data/", "SourceArt/"))}
    for name in sorted(PROPOSED & made):
        problem("Tools/check-docs.py", f"{name} exists now, so take it out of PROPOSED.")
    tables = read_tables(files)
    for name, text in pages.items():
        for number, line in enumerate(text.split("\n"), 1):
            for asset in sorted(set(ASSET.findall(line)) - made - PROPOSED):
                problem(f"{name}:{number}", f"{asset} isn't in Data/ or SourceArt/. Fix the name, or if the "
                        "page proposes it for later, add it to PROPOSED in Tools/check-docs.py.")
            for thing, row, table in IN_TABLE.findall(line):
                if table not in tables:
                    continue  # Reported above, or proposed.
                row_names, everything = tables[table]
                if row and row not in row_names:
                    problem(f"{name}:{number}", f"{table} has no row called {row}.")
                if thing not in everything:
                    problem(f"{name}:{number}", f"{table} has no column, row or value called {thing}.")


def check_lost_pages(pages, links):
    reached, waiting = set(), [INDEX, FRONT_PAGE]
    while waiting:
        name = waiting.pop()
        if name in reached or name not in links:
            continue
        reached.add(name)
        waiting.extend(links[name])
    for name in pages:
        if name not in reached and not STANDALONE.match(name) and "/Fixtures/" not in name:
            problem(name, f"no page leads here. Add a link to it in {INDEX}.")


def check_folder_tree(files):
    text = (ROOT / FOLDER_TREE).read_text(encoding="utf-8")
    for folder in sorted({name.split("/")[0] for name in files if "/" in name}):
        if not re.search(rf"^[├└]── {re.escape(folder)}/", text, re.M):
            problem(FOLDER_TREE, f"the folder tree doesn't list {folder}/. Add a line that says what it's for.")


def check_test_count(pages, files):
    readme = f"{PLUGIN}/README.md"
    for number, line in enumerate(pages.get(readme, "").split("\n"), 1):
        for claim in COUNT_CLAIM.finditer(line):
            problem(f"{readme}:{number}", f"it says \"{claim.group(0)}\". Leave the number of tests out: two pull requests "
                    "that each add a test would collide on it. `bash Tools/test-sim.sh` prints the number.")


def check_playtest_targets():
    """How soon a new player should get to each first step is written in one file, and two pages repeat it."""
    with reading(ROOT / TARGETS), open(ROOT / TARGETS, encoding="utf-8", newline="") as file:
        steps = [step for step in csv.DictReader(file) if step["TargetReal"]]
    for page, needs_all in (("docs/playtest/sheets.html", True), ("docs/first-ten-minutes.md", False)):
        lines = (ROOT / page).read_text(encoding="utf-8").split("\n")
        for step in steps:
            row = re.compile(rf"\s*(?:\| |<tr><td>){re.escape(step['Name'])}(?: \||</td>)")
            found = [(number, line) for number, line in enumerate(lines, 1) if row.match(line)]
            if not found and needs_all:
                problem(page, f"it has no row called \"{step['Name']}\", which {TARGETS} has a target for.")
            for number, line in found:
                times = re.findall(r"\b\d+:\d\d\b", line)
                expected = [time for time in (step["TargetReal"], step["WorryReal"]) if time]
                if (times or needs_all) and times != expected:
                    problem(f"{page}:{number}", f"\"{step['Name']}\" says {' and '.join(times) or 'nothing'}, "
                            f"but {TARGETS} says {' and '.join(expected)}.")


def check_row_counts(pages):
    """Data/README.md says how many rows each data table has in which demo version. Somebody adds a row to a table,
    and the number here stays behind. Only numbers are checked: a cell that names its rows promises no count."""
    def rows(count):
        return f"{count} row{'' if count == 1 else 's'}"

    counted = False
    for number, line in enumerate(pages.get(DATA_README, "").split("\n"), 1):
        cells = [cell.strip() for cell in line.strip().strip("|").split("|")] if line.startswith("|") else []
        if cells[-2:] == ["Rows in version one", "Rows later"] or not cells:
            counted = bool(cells)       # the tables further down have other columns
            continue
        link = TABLE_LINK.match(cells[0])
        if not counted or not link or not (ROOT / "Data" / link.group(1)).is_file():
            continue
        try:
            with open(ROOT / "Data" / link.group(1), encoding="utf-8-sig", newline="") as file:
                versions = Counter(row.get("Version") for row in csv.DictReader(file))
        except (OSError, UnicodeError, csv.Error):
            continue
        if None in versions:
            continue                    # no Version column, so nothing to count by
        where, table = f"{DATA_README}:{number}", PurePosixPath(link.group(1)).stem
        first, later = cells[-2], cells[-1]
        if re.match(r"\d+\b", first) and int(re.match(r"\d+", first).group()) != versions["1"]:
            problem(where, f'it says "{first}" for version one, but {table} has {rows(versions["1"])} with Version 1 now.')
        told = set()
        for piece in later.split(", "):
            one, many = ROWS_IN_VERSION.match(piece), ROWS_IN_VERSIONS.match(piece)
            if one:
                version = one.group(2) or one.group(3)
                told.add(version)
                if int(one.group(1)) != versions[version]:
                    problem(where, f'it says "{piece}", but {table} has {rows(versions[version])} with Version {version} now.')
            elif many:
                span = [str(version) for version in range(int(many.group(2)), int(many.group(3)) + 1)]
                told.update(span)
                if int(many.group(1)) != sum(versions[version] for version in span):
                    problem(where, f'it says "{piece}", but {table} has {rows(sum(versions[version] for version in span))} '
                                   f"with Version {span[0]} to {span[-1]} now.")
        left_out = sorted((version for version in versions if version.isdigit() and version != "1"
                           and not re.search(rf"\bv{version}\b", later) and version not in told), key=int)
        if told and left_out:
            problem(where, f'"{later}" leaves out the {rows(sum(versions[version] for version in left_out))} {table} has '
                           f"with Version {' and '.join(left_out)}.")


def main():
    argparse.ArgumentParser(description="Check that the docs still match the repository.").parse_args()
    files = repository_files()
    known = set(files)
    folders = folders_of(files)
    texts = read_texts(files)
    pages = {name: blank_fences(text) for name, text in texts.items() if name.endswith(".md")}

    links = check_links(pages, known, folders)
    check_written_paths(texts, known, folders)
    check_names(pages, files)
    check_lost_pages(pages, links)
    check_folder_tree(files)
    check_test_count(pages, files)
    check_playtest_targets()
    check_row_counts(pages)

    if problems:
        for line in problems:
            print(f"  ✗ {line}")
        print(f"\nFound {len(problems)} problem(s) in the docs.")
        return 1
    print(f"  ✓ Docs: {len(pages)} pages read, links, names, the playtest targets and the row counts are right, and no test count is written down.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
