#!/usr/bin/env python3
"""Makes the bug hunt pages from the small files in docs/bug-hunt/bugs/.

Every bug is a file of its own, so two pull requests that each add a bug never collide. Nobody
edits the pages by hand: the weekly bug checks run this script and commit the pages with their
findings.

A bug is a file in that folder, such as scale-says-tray-empty.md:

    The scale said "Nothing left on the tray" when a tray was still full. Now it always lets
    you back to your buds.

    Found: 2026-12-22
    Fixed: 2026-12-22
    Where: browser prototype
    Link: https://github.com/SubparSalad/FeloniousActivity/pull/153
    Commit: e7c96633f15d
    Title: The scale thought a full tray was empty
    Page: browser-controls

    ## What was broken

    ```diff
    @@ Game.cpp @@
      the code as it was, with a - in front of every line the fix took out,
      and a ! in front of a line where the trouble was that is still there
    ```

    In plain words, what that code did and why it was wrong.

    ## What fixed it

    ```diff
    @@ Game.cpp @@
      the code as it became, with a + in front of every new line
    ```

    In plain words, what the new code does.

  - The first paragraph says in plain words what went wrong, and once it's fixed, what happens now.
  - "Found:" is the day somebody noticed it. "Fixed:" is the day the fix was written; leave the
    line out while the bug is still open.
  - "Where:" is one of the places in WHERE below.
  - "Link:" is optional: the pull request, written out in full.
  - The two "##" parts explain the fix, with a "Title:" and one of the pages in PAGES below. A
    fixed bug without them is listed as not explained yet.
  - "Commit:" is optional: the commit with the fix in it. --code compares the quoted code with it.

What it makes:
  docs/bug-hunt/README.md          every bug, by date
  docs/bug-hunt/fixes/<page>.md    the explained fixes, a page for each part of the game
  docs/bug-hunt/fixes/README.md    only the list between its two markers; the rest is written by hand

Usage:
  python3 Tools/bugs.py                 writes the pages
  python3 Tools/bugs.py --check         fails if a bug file can't be read; doesn't mind an old page
  python3 Tools/bugs.py --show          prints the bug hunt page instead of writing anything
  python3 Tools/bugs.py --show NAME     prints one bug as its page will show it
  python3 Tools/bugs.py --code [NAME…]  checks that the code the explanations quote is really in
                                        the commits they name (all of them, or these bugs)

Tools/check-repo.sh runs --check. How to write a bug down: docs/bug-hunt/how-to.md. Only the
Python standard library is used.
"""

import argparse
import datetime
import pathlib
import posixpath
import re
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
BUGS = "docs/bug-hunt/bugs"
HUNT = "docs/bug-hunt"
PAGE = "docs/bug-hunt/README.md"
FIXES = "docs/bug-hunt/fixes"
HOW_TO = "docs/bug-hunt/how-to.md"
COMMITS = "https://github.com/SubparSalad/FeloniousActivity/commit"

WHERE = {
    "browser prototype": "The version the developer tests with on a phone or in a browser",
    "game rules": "How plants, people, police and money behave. Most of these are for later versions, not playable yet",
    "saves": "Keeping your game and opening it again",
    "art and sound": "Models, pictures and sounds",
    "guides": "The written guides and plans",
    "tools": "The project's own scripts and checks",
}

# The pages of explained fixes: the name of the file, its title, what is on it, and the places
# (from WHERE) its bugs come from.
PAGES = {
    "browser-controls": ("Browser prototype: touch, keys and screen",
                         "Taps, keys, buttons and sound in the browser version the developer tests with.",
                         ["browser prototype"]),
    "browser-runs": ("Browser prototype: warnings, words and your run",
                     "What the browser version tells you, and how it keeps the run you are playing.",
                     ["browser prototype"]),
    "growing": ("Growing, drying and bagging",
                "The rules for the plant, the lamp, the jar, the scale and the bags.",
                ["game rules"]),
    "people-and-words": ("People, texts and the game's words",
                         "The rules for who knocks, who texts and when, and lines that said the wrong thing.",
                         ["game rules"]),
    "police": ("Heat, police and arrests",
               "The rules for how much the police notice, and for what happens when they come. Most of this is for later versions.",
               ["game rules"]),
    "money": ("Money, crew and rivals",
              "The rules for cash, the bank, the people you pay and the crew across town. Most of this is for later versions.",
              ["game rules"]),
    "saves-lost": ("Saves that lost something",
                   "Ordinary play, quitting and loading, where something was missing or changed afterwards.",
                   ["saves"]),
    "saves-damaged": ("Damaged saves and impossible numbers",
                      "What the game does with a save file that was damaged or edited by hand, and with numbers too wild for any save to hold.",
                      ["saves"]),
    "balance-tools": ("Balance tools, the long game and playtest logs",
                      "The scripts that play the game thousands of times to see whether its numbers are fair, and the ones that play a tester's sitting again.",
                      ["tools"]),
    "checks-and-scripts": ("Checks and scripts",
                           "The scripts that test, check and package the project.",
                           ["tools"]),
    "guides-and-art": ("Guides, art and sound",
                       "Written guides with wrong instructions, and pictures and models that looked wrong.",
                       ["guides", "art and sound"]),
}

NAME = re.compile(r"^[a-z0-9]+(-[a-z0-9]+)*\.md$")
LINE = re.compile(r"^(Found|Fixed|Where|Link|Commit|Title|Page):\s*(.*)$")
LINK = re.compile(r"^https://\S+$")
PULL = re.compile(r"/pull/(\d+)$")
COMMIT = re.compile(r"^[0-9a-f]{12,64}$")
FENCE = re.compile(r"^```(\w*)[ \t]*\n(.*?)^```[ \t]*$", re.S | re.M)
FILE = re.compile(r"^@@ (\S+) @@$")
BROKEN, FIX = "## What was broken", "## What fixed it"
# The signs a quoted line can start with. GitHub colors them: - red, + green, ! orange.
SIGNS = {BROKEN: "-! ", FIX: "+ "}

TOP = """<!-- Made by Tools/bugs.py from the files in docs/bug-hunt/bugs/. Don't edit this page: add or change a bug file instead. -->

# Bug hunt

Every bug found in Felonious Activity so far: what went wrong, what was done about it, and what is still open.

[Home](../../README.md) · [Project status](../status.md) · [Roadmap](../roadmap.md) · [Patch notes](../patch-notes/README.md) · **Bug hunt** · [All docs](../README.md)

**[How each bug was fixed](fixes/README.md)** shows the code that was broken and the code that replaced it, in plain words.

{counts}

> [!NOTE]
> Nothing here was found by a player yet, because there is no build to play. These bugs were found by tests, by the bug checks and by the developer in the browser version. No fix has been tried in Unreal Engine.
"""

BOTTOM = """
---

*A script makes this page from one small file for each bug, once a week. [How to add a bug](how-to.md).*
"""

FIXES_TOP = """<!-- Made by Tools/bugs.py from the files in docs/bug-hunt/bugs/. Don't edit this page: change a bug file instead. -->

# {title}

{about}

[Home](../../../README.md) · [Project status](../../status.md) · [Roadmap](../../roadmap.md) · [Patch notes](../../patch-notes/README.md) · [Bug hunt](../README.md) · [How each bug was fixed](README.md) · [All docs](../../README.md)

**{count}, newest first.** Red lines were taken out, green lines were put in, and orange marks where the trouble was. New to reading code? [Start here](README.md#how-to-read-a-fix).

{contents}
"""

FIXES_BOTTOM = """
---

*A script makes this page from one small file for each bug, once a week. [How to explain a fix](../how-to.md#explain-the-fix).*
"""

LIST_START, LIST_END = "<!-- The list: made by Tools/bugs.py -->", "<!-- End of the list -->"


class Bug:
    def __init__(self, name, text):
        self.name = name
        self.problems = []
        self.found = self.fixed = self.where = self.link = self.commit = self.title = self.page = None
        if not NAME.match(name):
            self.problems.append("its name should be small words with dashes between them, ending in .md, "
                                 "such as scale-says-tray-empty.md.")
        top, *parts = re.split(r"^(?=## )", text.strip(), maxsplit=1, flags=re.M)
        words = []
        for line in top.splitlines():
            match = LINE.match(line.strip())
            if not match:
                words.append(line)
                continue
            self.read_line(match[1], match[2].strip())
        self.words = " ".join(" ".join(words).split())
        if not self.words:
            self.problems.append("it doesn't say what went wrong. Start with a paragraph in plain words.")
        if self.found is None and not any('"Found' in problem for problem in self.problems):
            self.problems.append('it has no "Found:" line with the day somebody noticed it, such as "Found: 2026-12-23".')
        if self.where is None:
            self.problems.append(f'it has no "Where:" line. Use one of: {", ".join(WHERE)}.')
        if self.found and self.fixed and self.fixed < self.found:
            self.problems.append("it was fixed before it was found. Check the two dates.")
        self.broken = self.mended = None
        if parts or self.title or self.page:
            self.read_explanation(parts[0].strip() if parts else "")

    def read_line(self, key, value):
        if getattr(self, key.lower()) is not None:
            self.problems.append(f'it has two "{key}:" lines.')
        elif key in ("Found", "Fixed"):
            try:
                setattr(self, key.lower(), datetime.date.fromisoformat(value))
            except ValueError:
                self.problems.append(f'"{key}: {value}" isn\'t a date. Write it as 2026-12-23.')
        else:
            setattr(self, key.lower(), value)
            if key == "Where" and value not in WHERE:
                self.problems.append(f'"Where: {value}" isn\'t one of: {", ".join(WHERE)}.')
            if key == "Link" and not LINK.match(value):
                self.problems.append('the "Link:" line should be one full link that starts with https://.')
            if key == "Commit" and not all(COMMIT.match(one) for one in self.commits):
                self.problems.append('the "Commit:" line should be the first 12 or more characters of the commit, '
                                     "from: git log -1 --format=%H")

    def read_explanation(self, text):
        """The two parts that explain the fix. All of it or nothing, so a page never shows half an explanation."""
        if not self.fixed:
            self.problems.append(f'it explains a fix but has no "Fixed:" line. Leave the title, the page and the "##" parts '
                                 "out until the bug is fixed.")
        if not self.title:
            self.problems.append('its fix is explained, so it needs a "Title:" line: a few words that say what went wrong.')
        elif re.search(r"[`*\[\]<>#]", self.title) or self.title.endswith("."):
            self.problems.append('its "Title:" should be plain words, with no code marks and no full stop.')
        if self.page not in PAGES:
            allowed = [name for name, (_, _, places) in PAGES.items() if self.where in places] or list(PAGES)
            self.problems.append(f'its fix is explained, so it needs a "Page:" line with one of: {", ".join(allowed)}.')
        elif self.where in WHERE and self.where not in PAGES[self.page][2]:
            self.problems.append(f'"Page: {self.page}" is for {" and ".join(PAGES[self.page][2])}, and this bug says "Where: {self.where}".')
        headings = re.findall(r"^## .*$", FENCE.sub("", text), re.M)
        if [heading.strip() for heading in headings] != [BROKEN, FIX]:
            self.problems.append(f'its explanation should have two parts, "{BROKEN}" and "{FIX}", in that order.')
            return
        self.broken, self.mended = (part.strip() for part in text[len(BROKEN):].split(f"\n{FIX}", 1))
        for heading, part in ((BROKEN, self.broken), (FIX, self.mended)):
            self.problems += [f'under "{heading}", {problem}' for problem in block_problems(heading, part)]
        signs = {line[0] for part in (self.broken, self.mended) for _, line in quoted_lines(part)}
        if not self.problems and not signs & set("-+"):
            self.problems.append("its code has no line with a - or a + in front, so nobody can see what changed.")

    @property
    def commits(self):
        return [one.strip() for one in (self.commit or "").split(",") if one.strip()]

    @property
    def explained(self):
        return bool(self.broken and self.mended and self.title and self.page in PAGES)

    @property
    def anchor(self):
        """The name GitHub gives this bug's heading on its page."""
        return re.sub(r"[^\w\- ]", "", self.title.lower()).replace(" ", "-")

    def bullet(self):
        """This bug in full, for the list of open ones."""
        link = f" ([more]({self.link}))" if self.link else ""
        return f"- **{named(self.where)}.** {moved(self.words, HUNT)}{link}"

    def line(self):
        """This bug in one line, once it's fixed. One that isn't explained yet still says everything here."""
        if self.explained:
            return f"- [{self.title}](fixes/{self.page}.md#{self.anchor})"
        return f"- {moved(self.words, HUNT)}" + (f" ([how]({self.link}))" if self.link else "")

    def entry(self):
        """This bug as its page of fixes shows it."""
        day = f"Fixed {long_date(self.fixed)}."
        if self.found and self.found != self.fixed:
            day = f"Found {long_date(self.found)}, fixed {long_date(self.fixed)}."
        links = []
        if self.link:
            pull = PULL.search(self.link)
            links.append(f"[Pull request {pull[1]}]({self.link})" if pull else f"[The whole change]({self.link})")
        if len(self.commits) == 1:
            links.append(f"[every line of the change]({COMMITS}/{self.commits[0]})")
        elif self.commits:
            parts = [f"[{number}]({COMMITS}/{commit})" for number, commit in enumerate(self.commits, 1)]
            links.append(f"every line of the change in {len(parts)} parts: {', '.join(parts)}")
        links = f" {', '.join(links)}." if links else ""
        return (f"## {self.title}\n\n{moved(self.words, FIXES)}\n\n*{day}*{links}\n\n"
                f"**What was broken**\n\n{moved(self.broken, FIXES)}\n\n**What fixed it**\n\n{moved(self.mended, FIXES)}\n")


def moved(text, folder):
    """A bug file's words with their links leading to the same place from a page in another folder. Quoted code stays as it is."""
    def move(match):
        path, hash_, heading = match[1].partition("#")
        if not path or "://" in path or path.startswith(("/", "mailto:")):
            return match[0]
        place = posixpath.normpath(posixpath.join(BUGS, path))
        return f"]({posixpath.relpath(place, folder)}{hash_}{heading})"
    parts = re.split(r"(^```.*?^```)", text, flags=re.MULTILINE | re.DOTALL)
    return "".join(part if part.startswith("```") else re.sub(r"\]\(([^)\s]+)\)", move, part) for part in parts)


def quoted_lines(part):
    """The code quoted in one part of an explanation: the file each line is from, and the line with its sign."""
    file = None
    for kind, code in FENCE.findall(part):
        if kind != "diff":
            continue
        for line in code.splitlines():
            named = FILE.match(line)
            if named:
                file = named[1]
            elif line.strip():
                yield file, line


def block_problems(heading, part):
    words = FENCE.sub("", part)
    if "```" in words:
        return ["a code block isn't closed. It needs a line with only ``` after it."]
    problems = []
    if not words.strip():
        problems.append("there is code without a word about it. Say in plain words what it does.")
    blocks = FENCE.findall(part)
    if not any(kind == "diff" for kind, _ in blocks):
        problems.append("there is no code. Quote the lines that matter between a line ```diff and a line ```.")
    for kind, code in blocks:
        if kind not in ("diff", "text"):
            problems.append(f"a code block starts with ```{kind}. Use ```diff for code, or ```text for words somebody saw on a screen.")
        elif kind == "diff" and not FILE.match(code.split("\n")[0]):
            problems.append("a code block doesn't say which file it is from. Its first line should be the file's name, such as: @@ Game.cpp @@")
    allowed = SIGNS[heading]
    for _, line in quoted_lines(part):
        if line[0] not in allowed or line[1:2] not in ("", " "):
            problems.append(f"this line should start with {' or '.join(repr(sign) for sign in allowed)} and then a space: {line}")
    return problems


def read_bugs():
    folder = ROOT / BUGS
    return [Bug(path.name, path.read_text(encoding="utf-8")) for path in sorted(folder.glob("*"))
            if not path.name.startswith(".")]


def twins(bugs):
    """Two fixes with the same title on one page would share one address, so a link would find the wrong one."""
    seen, problems = {}, []
    for bug in bugs:
        if bug.explained:
            first = seen.setdefault((bug.page, bug.anchor), bug)
            if first is not bug:
                problems.append((bug.name, f'its "Title:" is the same as in {first.name}. Give each its own.'))
    return problems


def long_date(day):
    return f"{day.day} {day.strftime('%B %Y')}"


def many(count, one, more=None):
    return f"{count} {one}" if count == 1 else f"{count} {more or one + 's'}"


def named(where):
    return where[0].upper() + where[1:]


def counts(bugs):
    """The table at the top: how many bugs each part had."""
    lines = ["| Part | What it is | Fixed | Still open |", "| --- | --- | ---: | ---: |"]
    for where, about in WHERE.items():
        mine = [bug for bug in bugs if bug.where == where]
        fixed = sum(1 for bug in mine if bug.fixed)
        lines.append(f"| {named(where)} | {about} | {fixed} | {len(mine) - fixed} |")
    fixed = sum(1 for bug in bugs if bug.fixed)
    return "\n".join([*lines, f"| **All** | | **{fixed}** | **{len(bugs) - fixed}** |"])


def page(bugs):
    open_bugs = sorted((bug for bug in bugs if not bug.fixed), key=lambda bug: (bug.found, bug.name), reverse=True)
    parts = [TOP.format(counts=counts(bugs)), "## Still open\n"]
    if open_bugs:
        parts.extend(f"{bug.bullet()} *Found {long_date(bug.found)}.*" for bug in open_bugs)
    else:
        parts.append("Nothing that anybody knows of.")
    for day in sorted({bug.fixed for bug in bugs if bug.fixed}, reverse=True):
        mended = [bug for bug in bugs if bug.fixed == day]
        parts.append(f"\n## Fixed on {long_date(day)} ({len(mended)})")
        for where in WHERE:
            mine = sorted((bug for bug in mended if bug.where == where), key=lambda bug: (not bug.explained, (bug.title or bug.name).lower()))
            if mine:
                parts.append(f"\n**{named(where)}**\n")
                parts.extend(bug.line() for bug in mine)
    return "\n".join(parts) + "\n" + BOTTOM


def on_page(bugs, name):
    mine = sorted((bug for bug in bugs if bug.explained and bug.page == name), key=lambda bug: bug.title.lower())
    return sorted(mine, key=lambda bug: bug.fixed, reverse=True)


def fixes_page(bugs, name):
    """One page of explained fixes, newest first."""
    title, about, _ = PAGES[name]
    mine = on_page(bugs, name)
    contents = "\n".join(f"- [{bug.title}](#{bug.anchor})" for bug in mine) or "Nothing here yet."
    top = FIXES_TOP.format(title=title, about=about, count=many(len(mine), "fix", "fixes"), contents=contents)
    return "\n".join([top, *(bug.entry() for bug in mine)]) + FIXES_BOTTOM


def fixes_list(bugs):
    """The list of those pages, for the page in front of them."""
    lines = ["| Page | What's on it | Fixes |", "| --- | --- | --- |"]
    lines += [f"| [{title}]({name}.md) | {about} | {len(on_page(bugs, name))} |" for name, (title, about, _) in PAGES.items()]
    waiting = [bug for bug in bugs if bug.fixed and not bug.explained]
    if waiting:
        lines.append(f"\n**Fixed, but not explained yet ({len(waiting)}):**\n")
        lines += [f"- [{bug.words.split('. ')[0].rstrip('.')}](../bugs/{bug.name})" for bug in waiting]
    return "\n".join(lines)


def between_markers(text, made):
    """The page with a new list between its two markers, and every word around them left alone."""
    if text.count(LIST_START) != 1 or text.count(LIST_END) != 1 or text.index(LIST_START) > text.index(LIST_END):
        raise SystemExit(f"  ✗ {FIXES}/README.md needs the lines \"{LIST_START}\" and \"{LIST_END}\" once each, in that order. "
                         "The list of pages goes between them.")
    before, after = text.split(LIST_START)[0], text.split(LIST_END)[1]
    return f"{before}{LIST_START}\n\n{made}\n\n{LIST_END}{after}"


# ------------------------------------------------------------------ Checking the quoted code

def squeezed(line):
    return " ".join(line.split())


def lines_of(commit):
    """Every file a commit changed: its lines before, its lines after, those it took out and those it put in."""
    done = subprocess.run(["git", "diff", "--no-ext-diff", "--no-renames", "--no-color", "-U1000000", f"{commit}^1", commit],
                          cwd=ROOT, capture_output=True, encoding="utf-8", errors="replace")
    if done.returncode != 0:
        return None
    files, inside = {}, False
    for line in done.stdout.splitlines():
        if line.startswith("diff --git "):
            inside = False
            name = line.rsplit(" b/", 1)[1]
            before, after, out, put = files.setdefault(name, (set(), set(), set(), set()))
        elif line.startswith("@@ "):
            inside = True
        elif inside and line[1:].strip():
            text = squeezed(line[1:])
            if line[0] in " -":
                before.add(text)
            if line[0] in " +":
                after.add(text)
            if line[0] == "-":
                out.add(text)
            if line[0] == "+":
                put.add(text)
    return files


def is_in(quoted, lines):
    """Whether a quoted line is one of these. A … stands for something left out."""
    if "…" not in quoted:
        return quoted in lines
    pattern = re.compile(".*".join(re.escape(piece.strip()) for piece in quoted.split("…")))
    return any(pattern.fullmatch(line) for line in lines)


def code_problems(bug, read=lines_of):
    """Quoted lines that aren't in the commits the bug names, in the file they say, on the side their sign says."""
    if not bug.commits:
        return ['it has no "Commit:" line, so its code can\'t be compared.']
    changes = [read(commit) for commit in bug.commits]
    if None in changes:
        return ["this copy of the repository doesn't have its commit. Fetch the whole history first: git fetch --unshallow"]
    problems, unknown = [], set()
    for heading, part, side in ((BROKEN, bug.broken, 0), (FIX, bug.mended, 1)):
        for file, line in quoted_lines(part):
            quoted = squeezed(line[1:])
            if not quoted.replace("…", "").strip():
                continue
            sides = [lines for change in changes for name, lines in change.items() if f"/{name}".endswith(f"/{file}")]
            if not sides:
                unknown.add(file)
                continue
            where = {"-": 2, "+": 3}.get(line[0], side)
            if not any(is_in(quoted, lines[where]) for lines in sides):
                said = {"-": "took out", "+": "put in"}.get(line[0], "had before" if side == 0 else "had after")
                problems.append(f'under "{heading}", this isn\'t a line the commit {said} in {file}: {quoted}')
    return [f"its commit didn't change a file called {file}." for file in sorted(unknown)] + problems


def check_code(bugs, names):
    wanted = {name.removesuffix(".md") for name in names}
    unknown = wanted - {bug.name.removesuffix(".md") for bug in bugs}
    if unknown:
        raise SystemExit(f"  ✗ There is no bug called {', '.join(sorted(unknown))} in {BUGS}/.")
    chosen = [bug for bug in bugs if (bug.name.removesuffix(".md") in wanted if wanted else bug.explained)]
    wrong = 0
    known = {}

    def read(commit):
        if commit not in known:
            known[commit] = lines_of(commit)
        return known[commit]

    for bug in chosen:
        problems = code_problems(bug, read) if bug.explained else ["its fix isn't explained yet."]
        wrong += bool(problems)
        for problem in problems:
            print(f"  ✗ {BUGS}/{bug.name}: {problem}")
    if not wrong:
        print(f"  ✓ The code quoted for {many(len(chosen), 'fix', 'fixes')} is really in the commits.")
    return 1 if wrong else 0


def main():
    parser = argparse.ArgumentParser(description="Makes the bug hunt pages from the files in docs/bug-hunt/bugs/.")
    parser.add_argument("--check", action="store_true", help="only say whether every bug file can be read")
    parser.add_argument("--show", nargs="?", const="", metavar="NAME", help="print the bug hunt page, or one bug's fix, instead of writing")
    parser.add_argument("--code", nargs="*", metavar="NAME", help="check that the quoted code is really in the commits")
    arguments = parser.parse_args()

    bugs = read_bugs()
    wrong = [(bug.name, problem) for bug in bugs for problem in bug.problems] + twins(bugs)
    for name, problem in wrong:
        print(f"  ✗ {BUGS}/{name}: {problem}")
    if wrong:
        print(f"  How to write a bug down: {HOW_TO}")
        return 1
    if arguments.code is not None:
        return check_code(bugs, arguments.code)
    waiting = [bug for bug in bugs if bug.fixed and not bug.explained]
    if arguments.check:
        print(f"  ✓ {many(len(bugs), 'bug')} in {BUGS}/ can be read.")
        if waiting:
            print(f"    {many(len(waiting), 'fix', 'fixes')} not explained yet ({HOW_TO}#explain-the-fix): "
                  f"{', '.join(bug.name.removesuffix('.md') for bug in waiting[:5])}{', …' if len(waiting) > 5 else ''}")
        return 0
    if arguments.show is not None:
        if not arguments.show:
            print(page(bugs), end="")
            return 0
        one = next((bug for bug in bugs if bug.name.removesuffix(".md") == arguments.show.removesuffix(".md")), None)
        if one is None:
            raise SystemExit(f"  ✗ There is no bug called {arguments.show} in {BUGS}/.")
        print(one.entry() if one.explained else one.bullet(), end="" if one.explained else "\n")
        return 0
    front = ROOT / FIXES / "README.md"
    pages = {PAGE: page(bugs), f"{FIXES}/README.md": between_markers(front.read_text(encoding="utf-8"), fixes_list(bugs))}
    pages.update({f"{FIXES}/{name}.md": fixes_page(bugs, name) for name in PAGES})
    for name, text in pages.items():
        (ROOT / name).write_text(text, encoding="utf-8")
    print(f"  ✓ Wrote {PAGE} with {many(len(bugs), 'bug')}, and {many(len(PAGES), 'page')} of fixes in {FIXES}/.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
