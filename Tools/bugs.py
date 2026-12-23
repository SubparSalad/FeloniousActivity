#!/usr/bin/env python3
"""Makes the bug hunt page, docs/bug-hunt/README.md, from the small files in docs/bug-hunt/bugs/.

Every bug is a file of its own, so two pull requests that each add a bug never collide. Nobody
edits the page by hand: the daily bug checks run this script and commit the page with their findings.

A bug is a file in that folder, such as scale-says-tray-empty.md:

    The scale said "Nothing left on the tray" when a tray was still full. Now it always lets
    you back to your buds.

    Found: 2026-12-22
    Fixed: 2026-12-22
    Where: browser prototype

  - The first paragraph says in plain words what went wrong, and once it's fixed, what happens now.
  - "Found:" is the day somebody noticed it. "Fixed:" is the day the fix was written; leave the
    line out while the bug is still open.
  - "Where:" is one of the places in WHERE below.
  - "Link:" is optional: the pull request or commit, written out in full.

Usage:
  python3 Tools/bugs.py            writes the page
  python3 Tools/bugs.py --check    fails if a bug file can't be read; doesn't mind an old page
  python3 Tools/bugs.py --show     prints the page instead of writing it

Tools/check-repo.sh runs --check. How to write a bug down: docs/bug-hunt/how-to.md. Only the
Python standard library is used.
"""

import argparse
import datetime
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
BUGS = "docs/bug-hunt/bugs"
PAGE = "docs/bug-hunt/README.md"

WHERE = ["browser prototype", "game rules", "saves", "art and sound", "guides", "tools"]
NAME = re.compile(r"^[a-z0-9]+(-[a-z0-9]+)*\.md$")
LINE = re.compile(r"^(Found|Fixed|Where|Link):\s*(.*)$")
LINK = re.compile(r"^https://\S+$")

TOP = """<!-- Made by Tools/bugs.py from the files in docs/bug-hunt/bugs/. Don't edit this page: add or change a bug file instead. -->

# Bug hunt

Every bug found in Felonious Activity and what was done about it, by date, newest first.

**Nothing here was found by a player yet.** There is no build to play. These bugs were found by tests, by daily checks and by the developer in the browser version, and no fix has been tried in Unreal Engine.

{counts} [What's new](../patch-notes/README.md) is in the patch notes. [How to add a bug](how-to.md).

**Where** says which part the bug was in: the *browser prototype* the developer tests with, the *game rules* (most of them for later versions, not playable yet), *saves*, *art and sound*, *guides*, or the project's own *tools*.
"""


class Bug:
    def __init__(self, name, text):
        self.name = name
        self.problems = []
        self.found = self.fixed = self.where = self.link = None
        if not NAME.match(name):
            self.problems.append("its name should be small words with dashes between them, ending in .md, "
                                 "such as scale-says-tray-empty.md.")
        words = []
        for line in text.strip().splitlines():
            match = LINE.match(line.strip())
            if not match:
                words.append(line)
                continue
            key, value = match[1], match[2].strip()
            if getattr(self, key.lower()) is not None:
                self.problems.append(f'it has two "{key}:" lines.')
            elif key in ("Found", "Fixed"):
                try:
                    setattr(self, key.lower(), datetime.date.fromisoformat(value))
                except ValueError:
                    self.problems.append(f'"{key}: {value}" isn\'t a date. Write it as 2026-12-23.')
            elif key == "Where":
                self.where = value
                if value not in WHERE:
                    self.problems.append(f'"Where: {value}" isn\'t one of: {", ".join(WHERE)}.')
            else:
                self.link = value
                if not LINK.match(value):
                    self.problems.append('the "Link:" line should be one full link that starts with https://.')
        self.words = " ".join(" ".join(words).split())
        if not self.words:
            self.problems.append("it doesn't say what went wrong. Start with a paragraph in plain words.")
        if self.found is None and not any('"Found' in problem for problem in self.problems):
            self.problems.append('it has no "Found:" line with the day somebody noticed it, such as "Found: 2026-12-23".')
        if self.where is None:
            self.problems.append(f'it has no "Where:" line. Use one of: {", ".join(WHERE)}.')
        if self.found and self.fixed and self.fixed < self.found:
            self.problems.append("it was fixed before it was found. Check the two dates.")

    def bullet(self):
        link = f" ([how]({self.link}))" if self.link else ""
        return f"- **{self.where[0].upper()}{self.where[1:]}.** {self.words}{link}"


def read_bugs():
    folder = ROOT / BUGS
    return [Bug(path.name, path.read_text(encoding="utf-8")) for path in sorted(folder.glob("*"))
            if not path.name.startswith(".")]


def long_date(day):
    return f"{day.day} {day.strftime('%B %Y')}"


def many(count, one):
    return f"{count} {one}" if count == 1 else f"{count} {one}s"


def page(bugs):
    open_bugs = sorted((bug for bug in bugs if not bug.fixed), key=lambda bug: (bug.found, bug.name), reverse=True)
    fixed = [bug for bug in bugs if bug.fixed]
    counts = f"**{many(len(fixed), 'bug')} fixed, {len(open_bugs)} still open.**"
    parts = [TOP.format(counts=counts)]
    parts.append("## Still open\n")
    if open_bugs:
        parts.extend(f"{bug.bullet()} *Found {long_date(bug.found)}.*" for bug in open_bugs)
    else:
        parts.append("Nothing that anybody knows of.")
    for day in sorted({bug.fixed for bug in fixed}, reverse=True):
        mended = sorted((bug for bug in fixed if bug.fixed == day), key=lambda bug: (WHERE.index(bug.where), bug.name))
        if not mended:
            continue
        parts.append(f"\n## {long_date(day)}\n")
        parts.append(f"### Fixed ({len(mended)})\n")
        for bug in mended:
            earlier = f" *Found {long_date(bug.found)}.*" if bug.found != day else ""
            parts.append(bug.bullet() + earlier)
    return "\n".join(parts) + "\n"


def main():
    parser = argparse.ArgumentParser(description="Makes the bug hunt page from the files in docs/bug-hunt/bugs/.")
    parser.add_argument("--check", action="store_true", help="only say whether every bug file can be read")
    parser.add_argument("--show", action="store_true", help="print the page instead of writing it")
    arguments = parser.parse_args()

    bugs = read_bugs()
    wrong = [(bug.name, problem) for bug in bugs for problem in bug.problems]
    for name, problem in wrong:
        print(f"  ✗ {BUGS}/{name}: {problem}")
    if wrong:
        print(f"  How to write a bug down: docs/bug-hunt/how-to.md")
        return 1
    if arguments.check:
        print(f"  ✓ {many(len(bugs), 'bug')} in {BUGS}/ can be read.")
        return 0
    text = page(bugs)
    if arguments.show:
        print(text, end="")
        return 0
    (ROOT / PAGE).write_text(text, encoding="utf-8")
    print(f"  ✓ Wrote {PAGE} with {many(len(bugs), 'bug')}.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
