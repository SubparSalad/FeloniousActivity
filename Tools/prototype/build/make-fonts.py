#!/usr/bin/env python3
"""Cuts the game's three fonts down for the browser game, so every phone draws it in the same letters.

The full fonts in SourceArt/UI/Fonts hold thousands of letters. The page needs a few hundred, so this script keeps
those, drops what a screen doesn't use, and writes small WOFF2 files into Tools/prototype/web/fonts, with each font's
licence beside it. It writes the rules that tell a browser about them into Tools/prototype/web/kit.css, between two
marks, and fonts.json, which says what was made. The same fonts and the same lists give the same bytes every time.

A font is cut into a first file and, for two of them, a second:
  first   the letters on an English keyboard and the marks the game's own words use (GAME_MARKS, below)
  more    accents and rarer marks, for a name somebody types. A browser fetches it only when such a letter shows

Usage (works in fish and bash):
  python3 Tools/prototype/build/make-fonts.py                  cut the fonts and write kit.css's rules
  python3 Tools/prototype/build/make-fonts.py --check          make nothing: are the files the ones fonts.json describes?
  python3 Tools/prototype/build/make-fonts.py --out <folder>   write to another folder (with --check: look at that one)

Cutting needs fontTools and brotli (sudo pacman -S python-fonttools python-brotli). --check doesn't.
"""

import argparse
import hashlib
import io
import json
import logging
import re
import sys
from collections import namedtuple
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT / "Tools"))
import fontkit  # noqa: E402

SOURCES = ROOT / "SourceArt/UI/Fonts"
OUT = ROOT / "Tools/prototype/web/fonts"

# ---- Which letters

# The letters on an English keyboard, and the space that keeps two words on one line. By their Unicode numbers.
KEYBOARD = "20-7E A0"
# Marks the game's own words use, typed in as they are. When the game starts writing a new one, add it here and run
# this script, so that it comes with the first file.
GAME_MARKS = "©°·×÷‘’“”–—…•‹›←→↑↓−✓★"
# The rest: what Google Fonts calls "latin" and most of its "latin-ext", for names such as Zoë and Łukasz.
REST = "A1-17F 2BB-2BC 2C6 2DA 2DC 304 308 329 2000-206F 20AC 2122 2212 2215 FEFF FFFD"


def letters(which):
    """The Unicode numbers a "first" file, a "more" file or one with "all" of them is asked for."""
    first = fontkit.read_ranges(KEYBOARD) | {ord(mark) for mark in GAME_MARKS}
    more = fontkit.read_ranges(REST) - first
    return {"first": first, "more": more, "all": first | more}[which]


# ---- Which fonts

# "Features" are a font's own tricks: kern moves pairs of letters closer, tnum makes numbers the same width, mark and
# mkmk place accents, ccmp builds letters from parts and calt swaps a letter for one that fits its neighbours.
INTER = ["kern", "mark", "mkmk", "ccmp", "calt", "tnum"]
# The slanted Inter draws a line of words (the title's tagline, a smell, a caption), never a clock or a
# counter, and it comes with the title. Without calt and tnum it is 3.6 KB lighter there.
SLANTED = ["kern", "mark", "mkmk", "ccmp"]
# No calt or liga: in JetBrains Mono they draw -> and != as one programming sign, and a text message must not do that.
MONO = ["mark", "mkmk", "ccmp"]
DEFAULT = None      # whatever fontTools keeps when nobody says

# Inter's upright letters come from one file that holds every weight ("variable"), because the page asks for many:
# regular, medium, semi-bold, bold and black. It is Inter 4.1's own, from https://rsms.me/inter/, and the same release
# as the three Inter files beside it. Of its weights only regular (400) to black (900) are kept, and of its two
# optical sizes only the one for text, which is what those three files are. That makes it smaller than two of them.
ALL_WEIGHTS = "Inter-Variable.woff2"
KEPT = {"opsz": 14, "wght": (400, 900)}
# letters.json lists only the .ttf files, which the PC game uses too. This one is the browser game's alone.
OWN_FINGERPRINTS = {ALL_WEIGHTS: "693b77d4f32ee9b8bfc995589b5fad5e99adf2832738661f5402f9978429a8e3"}

Font = namedtuple("Font", "source features letters family weight style display with_the_title")
#   source           the font it is cut from
#   family, weight, style   what the page's CSS asks for to get it
#   display          what a browser shows while the file is on its way: "swap" the phone's own font, "block" nothing
#   with_the_title   True where the title screen shows it, so index.html fetches it at once
FONTS = {
    "inter.woff2": Font(ALL_WEIGHTS, INTER, "first", "Inter", "400 900", "normal", "swap", True),
    "inter-more.woff2": Font(ALL_WEIGHTS, INTER, "more", "Inter", "400 900", "normal", "swap", False),
    "inter-italic.woff2": Font("Inter-Italic.ttf", SLANTED, "first", "Inter", "400", "italic", "swap", True),
    "inter-italic-more.woff2": Font("Inter-Italic.ttf", SLANTED, "more", "Inter", "400", "italic", "swap", False),
    "jetbrains-mono-regular.woff2": Font("JetBrainsMono-Regular.ttf", MONO, "all", "JetBrains Mono", "400", "normal", "swap", False),
    "jetbrains-mono-bold.woff2": Font("JetBrainsMono-Bold.ttf", MONO, "all", "JetBrains Mono", "700", "normal", "swap", False),
    # A label is empty for a moment rather than typed first and handwritten after.
    "caveat-brush.woff2": Font("CaveatBrush-Regular.ttf", DEFAULT, "first", "Caveat Brush", "400", "normal", "block", False),
    "caveat-brush-more.woff2": Font("CaveatBrush-Regular.ttf", DEFAULT, "more", "Caveat Brush", "400", "normal", "block", False),
}
LICENCES = {
    "inter-license.txt": "Inter-License.txt",
    "jetbrains-mono-license.txt": "JetBrainsMono-License.txt",
    "caveat-brush-license.txt": "CaveatBrush-License.txt",
}
# The names kept inside each font: 0 is the copyright, 1 to 6 name the font, 13 and 14 are the licence.
NAMES = [0, 1, 2, 3, 4, 5, 6, 13, 14]

# The marks in kit.css that the rules are written between. Everything outside them is written by hand and kept.
START = ("/* fonts: written by Tools/prototype/build/make-fonts.py from fonts/fonts.json."
         " Run it again instead of changing these rules by hand. */")
END = "/* end of fonts */"


class Refused(Exception):
    """Why nothing was made, in words for the person who ran the script."""


def measure(data):
    """A file's size and SHA-256. Where Git LFS has left only a pointer, they are read from the pointer."""
    pointer = re.match(rb"version https://git-lfs\S*\noid sha256:([0-9a-f]{64})\nsize ([0-9]+)\n", data)
    return (int(pointer[2]), pointer[1].decode()) if pointer else (len(data), hashlib.sha256(data).hexdigest())


def checked_source(sources, name, listed):
    """The path of a font, once it is certain to be the one this script and letters.json describe."""
    path = sources / name
    if not path.exists():
        raise Refused(f"{name} is missing from {sources}. Bring it back with: git restore SourceArt/UI/Fonts/{name}")
    data = path.read_bytes()
    if data.startswith(b"version https://git-lfs"):
        raise Refused(f"{name} is only its place in Git LFS, not the font itself. Run git lfs pull, then this script again.")
    fingerprint = hashlib.sha256(data).hexdigest()
    if name in OWN_FINGERPRINTS and fingerprint != OWN_FINGERPRINTS[name]:
        raise Refused(f"{name} isn't the file this script was written for. Bring it back with: git restore SourceArt/UI/Fonts/{name}")
    if name not in OWN_FINGERPRINTS and fingerprint != listed.get(name, {}).get("sha256"):
        raise Refused(f"{name} isn't the font that letters.json describes. If you changed it on purpose, run "
                      f"python3 Tools/fontkit.py and then this script again. If not, run: git restore SourceArt/UI/Fonts/{name}")
    return path


def opened(path):
    """A source font as the bytes of a plain .ttf. Of Inter's all-weights file, only what KEPT says."""
    from fontTools.ttLib import TTFont

    font = TTFont(str(path), recalcTimestamp=False)    # or every run would give different bytes
    if "fvar" in font:
        from fontTools.varLib import instancer
        font = instancer.instantiateVariableFont(font, KEPT)
    font.flavor = None
    plain = io.BytesIO()
    font.save(plain)
    font.close()
    return plain.getvalue()


def cut(plain, features, asked):
    """One font with only these letters, as the bytes of a WOFF2 file."""
    from fontTools import subset

    options = subset.Options()
    options.flavor = "woff2"
    options.hinting = False             # instructions for old low-resolution screens
    options.glyph_names = False         # names for font editors
    options.name_IDs = NAMES
    options.recalc_timestamp = False
    if features is not None:
        options.layout_features = features
    font = subset.load_font(io.BytesIO(plain), options)
    subsetter = subset.Subsetter(options)
    subsetter.populate(unicodes=asked)
    subsetter.subset(font)
    made = io.BytesIO()
    subset.save_font(font, made, options)
    font.close()
    return made.getvalue()


def describe(contents):
    """What a cut font really holds: its letters, written as CSS writes a unicode-range, and its features."""
    from fontTools.ttLib import TTFont

    font = TTFont(io.BytesIO(contents))
    held = fontkit.write_ranges(font.getBestCmap())
    features = {record.FeatureTag for table in ("GSUB", "GPOS") if table in font and font[table].table.FeatureList
                for record in font[table].table.FeatureList.FeatureRecord}
    return ", ".join(f"U+{part}" for part in held.split()), sorted(features)


def rules(described, folder):
    """What kit.css tells a browser: one @font-face rule for each font file, between the two marks.

    unicode-range is the list of letters a file holds. A browser fetches the file only when one of them is on screen.
    """
    lines = [START]
    for name, entry in sorted(described.items()):
        lines.append(f'@font-face {{ font-family: "{entry["family"]}"; font-style: {entry["style"]}; font-weight: {entry["weight"]}; '
                     f'font-display: {entry["display"]}; src: url("{folder}/{name}") format("woff2"); unicode-range: {entry["letters"]}; }}')
    return "\n".join([*lines, END])


def with_rules(css, block):
    """A kit.css with the rules between its two marks replaced. One that has no marks yet gets them at its top."""
    start, end = css.find(START[:9]), css.find(END)
    if 0 <= start < end:
        return css[:start] + block + css[end + len(END):]
    return block + "\n" + css


def recipe():
    """A fingerprint of every setting above that decides what the fonts hold.

    fonts.json keeps the one its fonts were made with. So --check can tell that a letter, a feature or a weight
    was changed here and nobody has run the script since, even where the fonts themselves can't be opened.
    """
    said = {
        "fonts": {name: font._asdict() for name, font in FONTS.items()},
        "letters": {which: sorted(letters(which)) for which in ("first", "more", "all")},
        "kept": KEPT,
        "names": NAMES,
        "licences": LICENCES,
        "own": OWN_FINGERPRINTS,
    }
    return hashlib.sha256(json.dumps(said, sort_keys=True).encode()).hexdigest()


def make(out=OUT, sources=SOURCES):
    """Writes the fonts, their licences and fonts.json into `out`, and the rules into the kit.css beside that folder.

    Writes nothing unless every font can be made.
    """
    listed = json.loads((sources / "letters.json").read_text(encoding="utf-8"))
    paths = {source: checked_source(sources, source, listed) for source in sorted({font.source for font in FONTS.values()})}
    try:
        import brotli  # noqa: F401  (fontTools needs it to write WOFF2)
        import fontTools
    except ImportError as missing:
        raise Refused(f"Cutting fonts needs {missing.name}. Install it with: sudo pacman -S python-fonttools python-brotli")
    logging.getLogger("fontTools").setLevel(logging.ERROR)   # it thinks aloud about each font otherwise
    plain = {source: opened(path) for source, path in paths.items()}
    files, described = {}, {}
    for name, font in FONTS.items():
        files[name] = cut(plain[font.source], font.features, letters(font.letters))
        held, kept = describe(files[name])
        size, fingerprint = measure(files[name])
        described[name] = {"source": font.source, "source_sha256": measure(paths[font.source].read_bytes())[1], "bytes": size,
                           "sha256": fingerprint, "letters": held, "features": kept, "family": font.family, "weight": font.weight,
                           "style": font.style, "display": font.display, "with_the_title": font.with_the_title}
    licences = {}
    for name, source in LICENCES.items():
        files[name] = (sources / source).read_bytes()
        size, fingerprint = measure(files[name])
        licences[name] = {"source": source, "bytes": size, "sha256": fingerprint}
    record = {"fonttools": fontTools.version, "recipe": recipe(), "fonts": described, "licences": licences}
    files["fonts.json"] = (json.dumps(record, indent=2, sort_keys=True, ensure_ascii=False) + "\n").encode()
    out.mkdir(parents=True, exist_ok=True)
    for name, contents in files.items():
        (out / name).write_bytes(contents)
    css = out.parent / "kit.css"
    css.write_text(with_rules(css.read_text(encoding="utf-8") if css.exists() else "", rules(described, out.name)), encoding="utf-8")
    return described


RUN_IT = "Run: python3 Tools/prototype/build/make-fonts.py"
# What the script and the list both say about a font. The list is only ever written by the script.
SAID_TWICE = ("source", "family", "weight", "style", "display", "with_the_title")


def check(folder=OUT, sources=SOURCES):
    """What is wrong with the files in `folder` and the rules beside it, one sentence each. An empty list when nothing is.

    It opens no font, so it also works where a font is only its place in Git LFS, and without the sources.
    """
    try:
        record = json.loads((folder / "fonts.json").read_text(encoding="utf-8"))
        described = record["fonts"]
        wanted = {name: (entry["bytes"], entry["sha256"]) for name, entry in [*described.items(), *record["licences"].items()]}
        block = rules(described, folder.name)
    except (OSError, ValueError, KeyError, TypeError, AttributeError):
        return [f"fonts.json in {folder} is missing or can't be read."]
    wrong = [f"fonts.json doesn't describe {name}." for name in sorted({*FONTS, *LICENCES} - set(wanted))]
    there = {path.name for path in folder.iterdir()} - {"fonts.json"}
    wrong += [f"{name} is missing." for name in sorted(set(wanted) - there)]
    wrong += [f"{name} is in the folder, and fonts.json doesn't describe it." for name in sorted(there - set(wanted))]
    for name in sorted(there & set(wanted)):
        if not (folder / name).is_file() or measure((folder / name).read_bytes()) != wanted[name]:
            wrong.append(f"{name} is not the file that was made: its contents changed.")

    # The list against this script: was the list changed by hand, or the script changed and not run?
    if record.get("recipe") != recipe():
        wrong.append(f"The script's settings (its letters, features, weights or sources) aren't the ones these fonts were made with. {RUN_IT}")
    try:
        listed = json.loads((sources / "letters.json").read_text(encoding="utf-8"))
    except (OSError, ValueError):
        listed = {}     # a folder that holds only the page has no sources to compare with
    for name in sorted(set(FONTS) & set(described)):
        font, entry = FONTS[name], described[name]
        for key in SAID_TWICE:
            if entry.get(key) != getattr(font, key):
                wrong.append(f"fonts.json says the {key} of {name} is {entry.get(key)!r}, and the script says {getattr(font, key)!r}. "
                             f"Don't change the list by hand. {RUN_IT}")
        fingerprint = OWN_FINGERPRINTS.get(font.source) or listed.get(font.source, {}).get("sha256")
        if fingerprint and entry.get("source_sha256") != fingerprint:
            wrong.append(f"{name} was cut from another {font.source} than the one SourceArt/UI/Fonts describes now. {RUN_IT}")

    # The rules: the block as the script writes it, and no other rule for a font anywhere in kit.css.
    css = folder.parent / "kit.css"
    text = css.read_text(encoding="utf-8") if css.is_file() else ""
    active = [line.strip() for line in re.sub(r"/\*.*?\*/", "", text, flags=re.S).splitlines() if "@font-face" in line]
    if block not in text or active != [line for line in block.splitlines() if line.startswith("@font-face")]:
        wrong.append("kit.css doesn't hold the rules for these fonts, and no others, between its two marks, as this script writes them.")
    return wrong


def main():
    parser = argparse.ArgumentParser(description="Cuts the game's fonts down for the browser game.")
    parser.add_argument("--check", action="store_true", help="make nothing, only say whether the files are the ones fonts.json describes")
    parser.add_argument("--out", type=Path, default=OUT, metavar="FOLDER", help="the folder to write to, or to check")
    arguments = parser.parse_args()
    if arguments.check:
        wrong = check(arguments.out)
        for problem in wrong:
            print(f"  ✗ {problem}")
        if wrong:
            print("  Make the fonts again with: python3 Tools/prototype/build/make-fonts.py")
            return 1
        print(f"  ✓ The {len(FONTS)} fonts, {len(LICENCES)} licences and kit.css's rules are the ones fonts.json describes.")
        return 0
    try:
        made = make(arguments.out)
    except Refused as why:
        print(f"  ✗ {why}")
        return 1
    for name, entry in made.items():
        print(f"  ✓ {name:30} {entry['bytes'] / 1024:5.1f} KB{'   comes with the title' if entry['with_the_title'] else ''}")
    print(f"  With the title: {sum(entry['bytes'] for entry in made.values() if entry['with_the_title']) / 1024:.1f} KB."
          f" Written to {arguments.out}, and the rules to {arguments.out.parent / 'kit.css'}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
