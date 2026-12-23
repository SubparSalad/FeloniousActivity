#!/usr/bin/env python3
"""Gathers the small files in docs/changes/ into the changelog and a draft of the patch notes.

Every pull request used to add its line at the same spot in CHANGELOG.md, so any two of them
collided. Now each change is a file of its own, and only this script writes in CHANGELOG.md.

A change is a file in that folder, such as added-cash-machine.md:

    A cash machine at the corner store, so savings in the bank can pay the rent. Not in the game
    yet, and switched off until stage 3.

    Coming: a bank account you can actually pay the rent from.

  - The name starts with added-, changed- or fixed-.
  - The first paragraph goes into the changelog, for people who work on the project.
  - One more line is for the patch notes, if visitors should hear about it. "Players:" is for
    something they'd notice in what can be played today. "Coming:" is for something that's being
    built. Without either, the change is only in the changelog.

Usage:
  python3 Tools/changes.py                                  what's waiting, as it would come out
  python3 Tools/changes.py --check                          fails if something can't be gathered, or if
                                                            CHANGELOG.md got a line by hand
  python3 Tools/changes.py --gather "Short name"            patch notes without a build, named after the day
  python3 Tools/changes.py --gather "Short name" --build 0.1.0    the notes of a build
  Add --date 2027-03-14 for another day than today.
  python3 Tools/changes.py --link 2027-03-14                a link that opens GitHub's release form with those
                                                            notes filled in, ready for a click on Publish

Tools/check-repo.sh runs --check, so GitHub checks every push. How to write a change, and when
to gather them: docs/changes/README.md. Only the Python standard library is used.
"""

import argparse
import datetime
import os
import re
import subprocess
import sys
from pathlib import Path
from posixpath import join, normpath, relpath
from urllib.parse import unquote, urlencode

ROOT = Path(__file__).resolve().parent.parent
CHANGES = "docs/changes"
NOTES = "docs/patch-notes"
INDEX = f"{NOTES}/README.md"
CHANGELOG = "CHANGELOG.md"
WAITING = "## Unreleased"
# Every page of patch notes ends with who made it (docs/marketing/README.md, the house rules).
CREDIT = ("*Felonious Activity is made by one developer, who designs, directs and tests it. The code is written with Claude, "
          "an AI, which also drafts the dialogue and these notes.*")

# How a file's name starts, its heading in the changelog, and its heading in the patch notes.
KINDS = {"added": ("Added", "New"), "changed": ("Changed", "Changes"), "fixed": ("Fixed", "Fixes")}
NAME = re.compile(rf"({'|'.join(KINDS)})-[a-z0-9]+(-[a-z0-9]+)*\.md")
FOR_VISITORS = re.compile(r"(Players|Coming):\s*(.*)", re.S)
GLUED = re.compile(r"\s*(Players|Coming):")
NOT_IN_A_NAME = re.compile(r"[|\[\]\r\n]")     # each would break the row in the list of patch notes
LINK = re.compile(r"\]\(<?([^)\s>]+)")
ELSEWHERE = re.compile(r"[a-z][a-z0-9+.-]*:|#", re.I)
HOME = "https://github.com/SubparSalad/FeloniousActivity"
LONGEST_LINK = 8000  # GitHub refuses an address much longer than this.
OUR_FILE = re.compile(r"https://github\.com/SubparSalad/FeloniousActivity/(?:blob|tree|raw)/main/([^#?]+)", re.I)
BUILD = re.compile(r"\d+\.\d+\.\d+")
TABLE_TOP = re.compile(r"^\| When \|.*\n\|[ -|]*\|\n", re.M)


class Change:
    """One file: its line in the changelog, and what the patch notes say about it."""

    def __init__(self, name, text, unreadable=None):
        self.name, self.kind, self.entry, self.players, self.coming = name, name.split("-")[0], "", "", ""
        self.problems = []
        if unreadable:      # nothing in it can be checked, so that is the one thing to say
            self.problems.append(unreadable)
            return
        if not NAME.fullmatch(name):
            self.problems.append("a change's name starts with added-, changed- or fixed-, then a few words in small letters "
                                 "with dashes between them, such as added-cash-machine.md.")
        parts = re.split(r"\n\s*\n", text.strip())
        for part in parts:
            for line in part.splitlines()[1:]:
                glued = GLUED.match(line)
                if glued:
                    self.problems.append(f"the line that starts with {glued[1]}: needs an empty line above it. Without one it is "
                                         "read as the end of the paragraph before it, and never reaches the patch notes.")
        paragraphs = [" ".join(part.split()) for part in parts]
        self.entry, rest = paragraphs[0], paragraphs[1:]
        if not self.entry or FOR_VISITORS.match(self.entry):
            self.problems.append("the first paragraph has to say what changed, for the changelog. The line for the patch notes "
                                 "comes under it, after an empty line.")
        elif re.match(r"[-*#]\s?", self.entry) and not self.entry.startswith("**"):
            self.problems.append("write the change as a plain sentence, without a dash or a heading in front. The script adds those.")
        for paragraph in rest:
            line = FOR_VISITORS.fullmatch(paragraph)
            if not line or not line[2]:
                self.problems.append(f"after the first paragraph there can only be a line that starts with Players: or Coming:, "
                                     f"and this isn't one: \"{paragraph[:50]}\". Is it another change? Then it gets a file of its own.")
            elif self.players or self.coming:
                self.problems.append("it has more than one line for the patch notes. Keep one: Players: if it can be noticed in "
                                     "what's playable today, Coming: if it can't yet.")
            else:
                setattr(self, line[1].lower(), line[2][0].upper() + line[2][1:])
                self.problems += wrong_links(line[2])


def wrong_links(text):
    """The patch notes are also a release on GitHub, where a link that starts from a folder goes nowhere."""
    found = []
    for link in LINK.findall(text):
        ours = OUR_FILE.match(link)
        if not ELSEWHERE.match(link):
            found.append(f"the patch notes are pasted into a GitHub release too, where the link to {link} goes nowhere. "
                         "Write it out in full, starting with https://github.com/SubparSalad/FeloniousActivity/blob/main/.")
        elif ours and not (ROOT / unquote(ours[1])).exists():
            found.append(f"the link to {link} goes nowhere: there's no {unquote(ours[1])}. Was it moved or renamed?")
    return found


def read(name):
    return (ROOT / name).read_text(encoding="utf-8")


def cant_read(path, error):
    """Why a file couldn't be read, in plain words."""
    if isinstance(error, UnicodeDecodeError):
        return "it isn't saved as UTF-8, so its letters can't be read. Save it again as UTF-8 (in VS Code: click the encoding at the bottom right)."
    if isinstance(error, FileNotFoundError):
        return f"it is missing. Bring it back with: git checkout -- {path}"
    return f"it can't be read: {error.strerror or error}."


def page(name, problems):
    """The page's text. None, and a line in problems, if it can't be read."""
    try:
        return read(name)
    except (OSError, UnicodeDecodeError) as error:
        problems.append(f"{name}: {cant_read(name, error)}")
        return None


def write(name, text):
    """Writes the page whole or not at all: beside it first, then in its place. Stopped halfway, the old page is still there."""
    path = ROOT / name
    beside = path.with_name(f".{path.name}.writing~")
    try:
        beside.write_text(text, encoding="utf-8")
        os.replace(beside, path)
    finally:
        beside.unlink(missing_ok=True)


def waiting():
    """Every change that hasn't been gathered yet, by name. One that can't be read comes back with that as its problem."""
    changes = []
    for path in sorted((ROOT / CHANGES).glob("*")):
        if path.name == "README.md" or path.name.startswith("."):
            continue
        if path.is_dir():
            changes.append(Change(path.name, "", "it is a folder, and every change is a file of its own. Move it out of "
                                                 f"{CHANGES}/, or move the files in it up."))
            continue
        try:
            changes.append(Change(path.name, path.read_text(encoding="utf-8-sig")))     # a byte order mark isn't part of the sentence
        except (OSError, UnicodeDecodeError) as error:
            changes.append(Change(path.name, "", cant_read(f"{CHANGES}/{path.name}", error)))
    return changes


def from_the_top(text):
    """A link that starts from docs/changes/ as CHANGELOG.md has to write it."""
    def moved(match):
        link = match[1]
        if ELSEWHERE.match(link):
            return match[0]
        path, mark, heading = link.partition("#")
        return match[0].replace(link, relpath(normpath(join("/", CHANGES, path)), "/") + mark + heading)
    return LINK.sub(moved, text)


def bullets(title, lines):
    return f"{title}\n\n" + "".join(f"- {line}\n" for line in lines) + "\n" if lines else ""


def changelog_section(title, changes):
    parts = [bullets(f"### {heading}", [from_the_top(change.entry) for change in changes if change.kind == kind])
             for kind, (heading, _) in KINDS.items()]
    return f"## {title}\n\n" + "".join(parts)


def draft_notes(title, day, build, changes):
    parts = [bullets(f"## {heading}", [change.players for change in changes if change.kind == kind and change.players])
             for kind, (_, heading) in KINDS.items()]
    parts.append(bullets("## Being built, not playable yet", [change.coming for change in changes if change.coming]))
    return (f"# {title}\n\n*{long_date(day)}. {f'Build {build}' if build else 'No build'}.*\n\n"
            f"(One or two sentences on what this is about, and what can be played.)\n\n{''.join(parts)}---\n\n{CREDIT}\n")


def long_date(day):
    return f"{day.day} {day:%B %Y}"


# ------------------------------------------------------------------ The check

def lines_under_headings(text):
    """How many changes the changelog has under each of its versions and days."""
    counts, heading = {}, ""
    for line in text.splitlines():
        if line.startswith("## "):
            heading = line
        elif line.startswith("- "):
            counts[heading] = counts.get(heading, 0) + 1
        counts.setdefault(heading, 0)
    return counts


def on_main():
    """CHANGELOG.md as it was where this branch left main, or None if this copy can't tell."""
    def git(*arguments):
        try:
            done = subprocess.run(["git", *arguments], cwd=ROOT, capture_output=True, encoding="utf-8")
        except OSError:     # no Git on this PC
            return None
        return done.stdout if done.returncode == 0 else None
    base = git("merge-base", "HEAD", "origin/main")
    return git("show", f"{base.strip()}:{CHANGELOG}") if base else None


def written_by_hand(before, now):
    """New lines under a heading that main already had. Gathering makes a new heading, so it never does that."""
    old, new = lines_under_headings(before), lines_under_headings(now)
    return [f"{CHANGELOG}: \"{heading.removeprefix('## ')}\" has {new[heading] - old[heading]} new line(s). Every change is a "
            f"file of its own in {CHANGES}/ now, so pull requests don't collide here. Move each line into one: "
            f"{CHANGES}/README.md says how." for heading in new if heading in old and new[heading] > old[heading]]


def find_problems(changes):
    """What's wrong, and whether CHANGELOG.md could be compared with main's (a copy without main can't tell)."""
    problems = [f"{CHANGES}/{change.name}: {problem}" for change in changes for problem in change.problems]
    text, compared = page(CHANGELOG, problems), False
    if text is not None:
        if f"\n{WAITING}\n" not in text:
            problems.append(f"{CHANGELOG}: it needs a heading \"{WAITING}\". New versions go under it.")
        before = on_main()
        compared = before is not None
        if compared:
            problems += written_by_hand(before, text)
    index = page(INDEX, problems)
    if index is not None and not TABLE_TOP.search(index):
        problems.append(f"{INDEX}: its table of patch notes has to start with a row \"| When | ...\". New rows go under it.")
    for path in sorted((ROOT / NOTES).glob("*.md")):
        if path.name != "README.md":
            notes = page(f"{NOTES}/{path.name}", problems)
            problems += [f"{NOTES}/{path.name}: {problem}" for problem in wrong_links(notes or "")]
    return problems, compared


# ------------------------------------------------------------------ Gathering

def gather(name, build, day, changes):
    """Moves the changes into the changelog, drafts the patch notes and takes the files away. Returns the notes' path."""
    label = build or day.isoformat()
    notes = f"{NOTES}/{label}.md"
    title = f"{build}, {day.isoformat()}: {name}" if build else f"{day.isoformat()}: {name}"
    undo = f"git checkout -- {CHANGELOG} {NOTES} {CHANGES}"
    if not changes:
        raise SystemExit(f"  ✗ Nothing to gather: {CHANGES}/ has no changes in it.")
    if (ROOT / notes).exists():
        raise SystemExit(f"  ✗ {notes} is already there. Notes for one day or one build are gathered once. If an earlier gather "
                         f"stopped halfway, undo what it wrote first (delete {notes}, then: {undo}) and gather again.")
    if not build and not any(change.players or change.coming for change in changes):
        raise SystemExit("  ✗ None of these changes has a line for the patch notes (Players: or Coming:), so there would be "
                         "nothing in them. Leave them until one has.")

    text = read(CHANGELOG)
    if f"\n## {title}\n" in text:
        raise SystemExit(f"  ✗ {CHANGELOG} already has \"## {title}\", so gathering again would write these changes twice. An earlier "
                         f"gather stopped halfway: undo what it wrote ({undo}) and gather again.")
    start = text.index(f"\n{WAITING}\n") + 1
    place = text.find("\n## ", start) + 1 or len(text)
    # Every page is put together before the first is written, so a name that can't be written stops here with nothing
    # changed. The notes go first: a gather stopped at any moment after that leaves them behind, and the next one refuses
    # above instead of writing the section a second time. The changes are taken away last.
    pages = {notes: draft_notes(f"Felonious Activity {build}: {name}" if build else name, day, build, changes),
             INDEX: TABLE_TOP.sub(lambda top: top[0] + f"| {long_date(day)} | [{name}]({label}.md) | {build or 'No build'} |\n",
                                  read(INDEX), count=1),
             CHANGELOG: text[:place] + changelog_section(title, changes) + text[place:]}
    for written in pages.values():
        written.encode("utf-8")
    for path, written in pages.items():
        write(path, written)
    for change in changes:
        (ROOT / CHANGES / change.name).unlink()
    return notes


def release_link(day):
    """GitHub's form for a new release, filled in with the notes of that day."""
    path = ROOT / NOTES / f"{day.isoformat()}.md"
    if not path.is_file():
        there = ", ".join(sorted(page.stem for page in path.parent.glob("*-*-*.md"))) or "none yet"
        raise SystemExit(f"  ✗ There are no patch notes for {day.isoformat()}. There are: {there}.")
    title, _, body = path.read_text(encoding="utf-8").partition("\n")
    form = {"tag": f"notes-{day.isoformat()}", "target": "main", "title": title.removeprefix("# ")}
    link = f"{HOME}/releases/new?{urlencode({**form, 'body': body.strip()})}"
    if len(link) > LONGEST_LINK:
        print(f"  The notes are too long to fit in a link, so paste them in yourself, from {NOTES}/{path.name} without its title.")
        link = f"{HOME}/releases/new?{urlencode(form)}"
    return link


def show(changes):
    if not changes:
        print("Nothing is waiting. Each change gets a file in docs/changes/, and docs/changes/README.md says how.")
        return
    print(changelog_section(f"Waiting for the changelog ({len(changes)})", changes))
    print("-" * 78 + "\n")
    print(draft_notes("The patch notes, if they went out today", datetime.date.today(), None, changes))
    quiet = [change.name for change in changes if not change.players and not change.coming]
    if quiet:
        print(f"Only in the changelog, because they have no Players: or Coming: line: {', '.join(quiet)}")


def main():
    parser = argparse.ArgumentParser(description="Gathers docs/changes/ into the changelog and a draft of the patch notes.")
    parser.add_argument("--check", action="store_true", help="only say whether everything can be gathered")
    parser.add_argument("--gather", metavar="NAME", help="gather everything under this short name")
    parser.add_argument("--build", metavar="0.1.0", help="with --gather: the notes are for this build")
    parser.add_argument("--date", metavar="2027-03-14", type=datetime.date.fromisoformat, default=datetime.date.today(),
                        help="with --gather: another day than today")
    parser.add_argument("--link", metavar="2027-03-14", type=datetime.date.fromisoformat,
                        help="print a link to GitHub's release form, filled in with the notes of that day")
    options = parser.parse_args()
    if options.build and not BUILD.fullmatch(options.build):
        parser.error(f"a build is three numbers, such as 0.1.0, and not \"{options.build}\"")
    if options.build and not options.gather:
        parser.error("--build goes with --gather \"Short name\"")
    if options.gather is not None:
        try:
            options.gather.encode("utf-8")
        except UnicodeEncodeError:
            parser.error("the name has a letter that can't be saved as UTF-8. Type it again, or leave the accent out")
        if not options.gather.strip() or NOT_IN_A_NAME.search(options.gather):
            parser.error("the short name is a few plain words on one line, without | or [ ]: it becomes a row in the table of "
                         "patch notes, and a link's words")
        options.gather = " ".join(options.gather.split())

    if options.link:
        print(release_link(options.link))
        return 0

    changes = waiting()
    problems, compared = find_problems(changes)
    if problems:
        for problem in problems:
            print(f"  ✗ {problem}")
        print(f"\nFound {len(problems)} problem(s) in the changes.")
        return 1
    if options.check:
        if compared:
            print(f"  ✓ Changes: {len(changes)} waiting in {CHANGES}/, and nothing was added to {CHANGELOG} by hand.")
        else:
            print(f"  ✓ Changes: {len(changes)} waiting in {CHANGES}/. This copy couldn't compare {CHANGELOG} with origin/main (no such "
                  "branch here, a shallow copy or no Git), so whether a line was added to it by hand was not checked.")
    elif options.gather:
        notes = gather(options.gather, options.build, options.date, changes)
        print(f"  ✓ Gathered {len(changes)} change(s) into {CHANGELOG}, and drafted {notes}.")
        print(f"  Next: rewrite the draft until a stranger would enjoy it. What to look for, and how to put it on GitHub: "
              f"{CHANGES}/README.md")
    else:
        show(changes)
    return 0


if __name__ == "__main__":
    sys.exit(main())
