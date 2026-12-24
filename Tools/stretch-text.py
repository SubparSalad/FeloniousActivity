#!/usr/bin/env python3
"""Stands in for another language, before anyone has translated a word.

Two stand-ins, both explained in docs/translation/README.md:

  stretched  Every sentence in made-up accented letters, between [ and ], and as much longer as a
             translation usually gets: "Accept" becomes "[Åççéþťéöüå]". Anything on a screen that is
             still plain English, cut off or missing its last ] would go wrong in a real language too.
  german     A machine draft of the first in-game day, in docs/translation/german-machine-draft.csv.
             It is NOT for release. It's here because German has the longest words.

Tools/draw-screens.py draws the demo's screens with either one.

Once the screens exist in Unreal, this fills in the file Unreal exports for translators, so the real
game can be played stretched. docs/translation/README.md has the steps. Not tried in Unreal yet:
  python3 Tools/stretch-text.py Game.po            stretched, written over the file's empty translations
  python3 Tools/stretch-text.py Game.po --german   the machine draft, and English where it has no line

Only the Python standard library is used.
"""

import argparse
import csv
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
GERMAN_NAME = "docs/translation/german-machine-draft.csv"
GERMAN = ROOT / GERMAN_NAME
GERMAN_COLUMN = "German_MachineDraft_NotForRelease"
TYPED = "typed in the widget"      # the draft's Table for words that are in no table, such as a button's label

# A {Token}, with its plural form if it has one. Everything else in a line is words.
TOKEN = re.compile(r"(\{\w+\}(?:\|\w+\([^)]*\))?)")
LETTERS = str.maketrans("acdeghijklnoprstuvwxyzACDEGHIJKLNOPRSTUVWXYZ",
                        "åçđéğĥíĵķłñöþřşťüvŵxýžÅÇĐÉĞĤÍĴĶŁÑÖÞŘŞŤÜVŴXÝŽ")
MORE_WORDS = "wörd łõñger šömé çhära ňext èveń mąny īnto".split()
MORE_LETTERS = "éöüåíßñş"
# How many times as long a translation gets, by the English length: the low end of IBM's figures, which the W3C
# passes on (docs/translation/README.md links them). Every other length grows 1.3 times.
GROWTH = ((10, 2.0), (20, 1.8), (30, 1.6), (50, 1.4), (70, 1.5))


def growth(length):
    return next((times for most, times in GROWTH if length <= most), 1.3)


def stretch(text):
    """The text in made-up letters and longer, with its {Tokens} as they were. A number or a sign stays as it is."""
    pieces = TOKEN.split(text)
    words = "".join(pieces[::2])
    if sum(letter.isalpha() for letter in words) < 2:
        return text
    more = round(len(words) * growth(len(words))) - len(words) - 2     # the [ and ] take two
    out = "".join(piece if i % 2 else piece.translate(LETTERS) for i, piece in enumerate(pieces))
    if " " not in text.strip():
        # One word stays one word, as it does in German.
        out += "".join(MORE_LETTERS[i % len(MORE_LETTERS)] for i in range(more))
    else:
        i = 0
        while more >= 3:
            word = MORE_WORDS[i % len(MORE_WORDS)][:more - 1]
            out += " " + word
            more -= len(word) + 1
            i += 1
    return f"[{out}]"


def tokens(text):
    """The names of the {Tokens} in a text, sorted. A translation must have the same ones."""
    return sorted(re.findall(r"\{(\w+)\}", text))


class DraftProblem(Exception):
    """What's wrong with the machine draft's file, in plain words."""


def read_german():
    """The machine draft's rows. A program that saves a mark at the start of the file (Excel does) doesn't matter."""
    if not GERMAN.is_file():
        raise DraftProblem(f"{GERMAN_NAME} is missing. Bring it back with: git restore {GERMAN_NAME}")
    try:
        with GERMAN.open(encoding="utf-8-sig", newline="") as f:
            reader = csv.DictReader(f)
            rows, header = list(reader), reader.fieldnames or []
    except (OSError, UnicodeError, csv.Error):
        raise DraftProblem(f"{GERMAN_NAME} can't be read as a table. Bring it back with: git restore {GERMAN_NAME}") from None
    missing = [column for column in ("Table", "Row", "Column", "English", GERMAN_COLUMN) if column not in header]
    if missing:
        raise DraftProblem(f"{GERMAN_NAME} has no column {missing[0]}. If a spreadsheet program saved it, save it again with commas between "
                           "the columns.")
    return rows


# ---------------------------------------------------------------- the file Unreal exports

def po_quote(text):
    return '"' + text.replace("\\", "\\\\").replace('"', '\\"').replace("\n", "\\n").replace("\r", "\\r").replace("\t", "\\t") + '"'


def po_read(quoted):
    """What is written in one or more quoted lines."""
    text = "".join(re.findall(r'"((?:[^"\\]|\\.)*)"', quoted))
    return re.sub(r"\\(.)", lambda m: {"n": "\n", "r": "\r", "t": "\t"}.get(m[1], m[1]), text)


ENTRY = re.compile(r'^(?P<id>msgid (?:"(?:[^"\\]|\\.)*"\s*)+)^msgstr (?:"(?:[^"\\]|\\.)*"[ \t]*(?:\r?\n|$))+', re.M)


def fill_po(content, translate):
    """The .po file with every translation written by translate(english). Gives the new file and how many it filled in."""
    filled = 0

    def one(entry):
        nonlocal filled
        english = po_read(entry["id"])
        if not english:              # the file's own header
            return entry[0]
        filled += 1
        end = "\r\n" if entry[0].endswith("\r\n") else "\n"
        return f"{entry['id']}msgstr {po_quote(translate(english))}{end}"

    return ENTRY.sub(one, content), filled


def main():
    parser = argparse.ArgumentParser(description="Fill the .po file Unreal exports with stretched text.")
    parser.add_argument("po", type=Path, help="the file Unreal exported, such as Content/Localization/Game/de/Game.po")
    parser.add_argument("--german", action="store_true", help="the machine draft instead, for looking at only: never release it")
    options = parser.parse_args()
    if not options.po.is_file():
        print(f"There is no file {options.po}. In Unreal's Localization Dashboard, export the language first.")
        return 1
    raw = options.po.read_bytes()
    code = "utf-16" if raw[:2] in (b"\xff\xfe", b"\xfe\xff") else "utf-8-sig" if raw[:3] == b"\xef\xbb\xbf" else "utf-8"
    try:
        german = {row["English"]: row[GERMAN_COLUMN] for row in read_german()} if options.german else {}
    except DraftProblem as problem:
        print(problem)
        return 1
    content, filled = fill_po(raw.decode(code), (lambda text: german.get(text, text)) if options.german else stretch)
    options.po.write_bytes(content.encode(code))
    print(f"Filled in {filled:,} translations in {options.po}. Import it in the Localization Dashboard, then Compile.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
