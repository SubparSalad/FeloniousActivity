#!/usr/bin/env python3
"""Keeps personal information out of this public repository.

It looks in every tracked file for three general kinds of thing: a home folder path, which
carries somebody's user name, an email address, and a link to a private claude.ai page or
session. It never prints what it found, because a check's log on GitHub is public too.

    python3 Tools/check-private.py          check
    python3 Tools/check-private.py --fix    blank the user name inside binary assets

Unreal writes the full path of an imported file into the asset, so run --fix after an import.
Big files that haven't been downloaded from Git LFS can't be looked at. GitHub doesn't
download them, so for assets this check only works on the computer that made them.
"""

import argparse
import re
import subprocess
import sys
from pathlib import Path

# Made-up names that guides, comments and tests use. A name of only x's is one --fix blanked.
PLACEHOLDERS = re.compile(r"(?i)you|yourname|user|username|someone|somebody(-[a-z]+)?|sam|samples|runner|x+")

ROOTS = ("/home/", "/Users/", "\\Users\\", "\\\\Users\\\\", "C:/Users/")
NAME = r"[A-Za-z0-9._-]+"
# In text, the path has to start there: https://example.com/Users/list is a web address.
HOME_TEXT = re.compile(rf"(?:(?<![A-Za-z0-9._-])(?:/home/|/Users/)|[A-Za-z]:(?:/|\\{{1,2}})Users(?:/|\\{{1,2}}))({NAME})")
# In a binary file any byte can come before the path, and Unreal also writes two bytes a letter.
HOME_BYTES = re.compile(rb"(?:/home/|/Users/|\\Users\\)([A-Za-z0-9._-]+)")
HOME_WIDE = re.compile(
    b"(?:" + b"|".join(re.escape(root.encode("utf-16-le")) for root in ("/home/", "/Users/", "\\Users\\"))
    + b")((?:[A-Za-z0-9._-]\x00)+)")

EMAIL = re.compile(r"[A-Za-z0-9._%+-]+@((?:[A-Za-z0-9-]+\.)+[A-Za-z]{2,})")
EMAIL_FINE = re.compile(r"(.*\.)?(example|test|invalid)|(.*\.)?example\.(com|org|net)|users\.noreply\.github\.com")
EMAIL_WHOLE = ("noreply@anthropic.com", "noreply@github.com", "git@github.com")
NOT_A_DOMAIN = (".png", ".jpg", ".webp", ".svg")  # icon@2x.png is a file name

LINK = re.compile(r"claude\.ai/(?:code/(?:session_|project/|artifact/)|artifact/|share/|public/)[A-Za-z0-9_-]{6,}")
# Made from Tools/status/plan.toml, which is checked, and only rewritten by the weekly run.
LINKS_SKIPPED = ("docs/status.md",)

BINARY_ENDINGS = (".uasset", ".umap")
LFS_POINTER = b"version https://git-lfs"


def is_binary(path, data):
    return path.suffix in BINARY_ENDINGS or b"\0" in data[:8000]


def names_in_binary(data):
    """Where a user name sits in a binary file: (start, end, one blank letter)."""
    for match in HOME_BYTES.finditer(data):
        if not PLACEHOLDERS.fullmatch(match[1].decode()):
            yield match.start(1), match.end(1), b"x"
    for match in HOME_WIDE.finditer(data):
        if not PLACEHOLDERS.fullmatch(match[1].decode("utf-16-le")):
            yield match.start(1), match.end(1), b"x\0"


def blank(data, found):
    """The file with each name turned into x's. Nothing moves, so Unreal can still read it."""
    changed = bytearray(data)
    for start, end, letter in found:
        changed[start:end] = letter * ((end - start) // len(letter))
    return bytes(changed)


def look_in_text(name, text):
    """(line, kind) for everything personal in one text file."""
    licence = re.search(r"(?i)licen[cs]e|OFL", name)  # other people's licenses name their authors
    for number, line in enumerate(text.split("\n"), 1):
        # The plain "in" tests first: they make the whole check many times faster.
        for match in HOME_TEXT.finditer(line) if "home" in line or "Users" in line else ():
            if not PLACEHOLDERS.fullmatch(match[1].rstrip(".")):
                yield number, "a home folder path"
        if "@" in line and not licence:
            for match in EMAIL.finditer(line):
                domain = match[1].lower()
                if not (EMAIL_FINE.fullmatch(domain) or match[0].lower() in EMAIL_WHOLE
                        or domain.endswith(NOT_A_DOMAIN)):
                    yield number, "an email address"
        if "claude.ai" in line and name not in LINKS_SKIPPED and LINK.search(line):
            yield number, "a private claude.ai link"


def main(arguments=None):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter,
                                     allow_abbrev=False)
    parser.add_argument("--fix", action="store_true", help="blank the user name inside binary assets")
    fix = parser.parse_args(arguments).fix
    root = Path(__file__).resolve().parent.parent
    listed = subprocess.run(["git", "-C", str(root), "ls-files", "-z"], capture_output=True, check=True).stdout
    problems, fixed = [], []
    for name in listed.decode().split("\0"):
        path = root / name
        if not name or path.is_symlink() or not path.is_file():
            continue
        data = path.read_bytes()
        if data.startswith(LFS_POINTER):
            continue
        if is_binary(path, data):
            found = list(names_in_binary(data))
            if found and fix:
                path.write_bytes(blank(data, found))
                fixed.append(name)
            elif found:
                problems.append(f"{name} has a home folder path inside. Fix: python3 Tools/check-private.py --fix")
        else:
            text = data.decode("utf-8", "replace")
            problems += [f"{name}:{line} has {kind}. This repository is public: take it out."
                         for line, kind in look_in_text(name, text)]
    for name in fixed:
        print(f"Blanked the user name in {name}")
    for problem in problems:
        print(f"  ✗ {problem}")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
