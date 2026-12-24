"""Tools/prototype/build/make-fonts.py cuts the game's three fonts down for the browser game.

Cutting needs fontTools, brotli and the real fonts from Git LFS. Those tests are skipped where any of it is missing,
as in GitHub's checks, which don't fetch from LFS. Everything is written to temporary folders. What runs everywhere:
a font that isn't the right one is refused, and the fonts in the page are the ones its list describes.
"""

import hashlib
import importlib.util
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent.parent
sys.path.insert(0, str(ROOT / "Tools"))
import fontkit  # noqa: E402

SCRIPT = ROOT / "Tools/prototype/build/make-fonts.py"
SOURCES = ROOT / "SourceArt/UI/Fonts"
PAGE = ROOT / "Tools/prototype/web"
ALL_WEIGHTS = "Inter-Variable.woff2"
CUT = {  # the file made: the font it is cut from
    "inter.woff2": ALL_WEIGHTS, "inter-more.woff2": ALL_WEIGHTS,
    "inter-italic.woff2": "Inter-Italic.ttf", "inter-italic-more.woff2": "Inter-Italic.ttf",
    "jetbrains-mono-regular.woff2": "JetBrainsMono-Regular.ttf", "jetbrains-mono-bold.woff2": "JetBrainsMono-Bold.ttf",
    "caveat-brush.woff2": "CaveatBrush-Regular.ttf", "caveat-brush-more.woff2": "CaveatBrush-Regular.ttf"}
FIRST = ("inter.woff2", "inter-italic.woff2", "caveat-brush.woff2")     # an English keyboard and the game's own marks
MORE = {"inter-more.woff2": "inter.woff2", "inter-italic-more.woff2": "inter-italic.woff2",   # the rest, and its first file
        "caveat-brush-more.woff2": "caveat-brush.woff2"}
WHOLE = ("jetbrains-mono-regular.woff2", "jetbrains-mono-bold.woff2")   # both in one file
LICENCES = {"inter-license.txt": "Inter-License.txt", "jetbrains-mono-license.txt": "JetBrainsMono-License.txt",
            "caveat-brush-license.txt": "CaveatBrush-License.txt"}
KEYBOARD = set(range(0x20, 0x7F)) | {0xA0}
POINTER = "version https://git-lfs.github.com/spec/v1\noid sha256:{}\nsize {}\n"
START, END = "/* fonts:", "/* end of fonts */"


def real(path):
    """Whether the file itself is here, not only its place in Git LFS."""
    return path.exists() and not path.read_bytes().startswith(b"version https://git-lfs")


NEEDS_FONTS = unittest.skipUnless(
    importlib.util.find_spec("fontTools") and importlib.util.find_spec("brotli") and all(real(SOURCES / name) for name in CUT.values()),
    "needs fontTools, brotli and the fonts from Git LFS")


def load():
    spec = importlib.util.spec_from_file_location("make_fonts", SCRIPT)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def run(*arguments, seed="0"):
    return subprocess.run([sys.executable, str(SCRIPT), *map(str, arguments)], capture_output=True, text=True,
                          env={**os.environ, "PYTHONHASHSEED": seed})


def temporary_folder(case):
    folder = tempfile.TemporaryDirectory()
    case.addCleanup(folder.cleanup)
    return Path(folder.name)


def faces(css):
    """The @font-face rules between the two marks of a kit.css, each as a dict of what it says."""
    block = css[css.index(START):css.index(END)]
    return [dict((key.strip(), value.strip()) for key, value in re.findall(r"([a-z-]+):([^;]+);", rule))
            for rule in re.findall(r"@font-face\s*\{([^}]*)\}", block)]


class ASourceThatIsNotTheFont(unittest.TestCase):
    """Needs no fontTools and no downloaded fonts: the script refuses before it opens a font.

    On GitHub every font in SourceArt is only its place in Git LFS. So each test makes one source of its own and
    asks about that one alone.
    """

    def refusal(self, name, contents=None):
        make_fonts, sources = load(), temporary_folder(self)
        if contents is not None:
            (sources / name).write_bytes(contents)
        listed = json.loads((SOURCES / "letters.json").read_text(encoding="utf-8"))
        with self.assertRaises(make_fonts.Refused) as refused:
            make_fonts.checked_source(sources, name, listed)
        return str(refused.exception)

    def test_nothing_is_written_when_a_source_is_refused(self):
        make_fonts, sources, page = load(), temporary_folder(self), temporary_folder(self)
        for source in SOURCES.iterdir():
            shutil.copy(source, sources / source.name)
        # The script looks at its sources in the order of their names and stops at the first that isn't the font.
        first = min(font.source for font in make_fonts.FONTS.values())
        (sources / first).write_bytes(b"another font" * 200)
        with self.assertRaises(make_fonts.Refused) as refused:
            make_fonts.make(page / "fonts", sources)
        self.assertIn(first, str(refused.exception))
        self.assertEqual(list(page.iterdir()), [], "nothing may be written when a source is refused")

    def test_a_source_that_is_not_there_is_refused(self):
        words = self.refusal("Inter-Italic.ttf")
        self.assertIn("Inter-Italic.ttf", words)
        self.assertIn("git restore", words)

    def test_a_git_lfs_pointer_is_refused(self):
        listed = json.loads((SOURCES / "letters.json").read_text())["Inter-Italic.ttf"]["sha256"]
        words = self.refusal("Inter-Italic.ttf", POINTER.format(listed, 417388).encode())
        self.assertIn("Inter-Italic.ttf", words)
        self.assertIn("git lfs pull", words)

    def test_a_font_that_changed_is_refused(self):
        words = self.refusal("Inter-Italic.ttf", b"another font" * 200)
        self.assertIn("Inter-Italic.ttf", words)
        self.assertIn("python3 Tools/fontkit.py", words)

    def test_the_all_weights_inter_is_refused_as_a_pointer_or_when_it_changed(self):
        fingerprint = load().OWN_FINGERPRINTS[ALL_WEIGHTS]
        words = self.refusal(ALL_WEIGHTS, POINTER.format(fingerprint, 352240).encode())
        self.assertIn(ALL_WEIGHTS, words)
        self.assertIn("git lfs pull", words)
        words = self.refusal(ALL_WEIGHTS, b"another font" * 200)
        self.assertIn(ALL_WEIGHTS, words)
        self.assertIn("git restore", words)
        self.assertNotIn("fontkit", words, "letters.json doesn't list this one, so fontkit.py can't help")

    @unittest.skipUnless(real(SOURCES / ALL_WEIGHTS), "needs the fonts from Git LFS")
    def test_the_all_weights_inter_is_the_one_the_script_was_written_for(self):
        self.assertEqual(load().OWN_FINGERPRINTS[ALL_WEIGHTS], hashlib.sha256((SOURCES / ALL_WEIGHTS).read_bytes()).hexdigest())


class TheFontsInThePage(unittest.TestCase):
    """Needs no fontTools either, and runs on GitHub, where each font is only its place in Git LFS."""

    def test_they_are_the_ones_the_list_describes(self):
        checked = run("--check")
        self.assertEqual(checked.returncode, 0, checked.stdout + checked.stderr)

    def test_the_list_knows_every_font_the_script_makes(self):
        listed = json.loads((ROOT / "Tools/prototype/web/fonts/fonts.json").read_text())
        self.assertEqual(sorted(listed["fonts"]), sorted(CUT))
        self.assertEqual(sorted(listed["licences"]), sorted(LICENCES))


class TheCheckOfThePagesFonts(unittest.TestCase):
    """Runs on GitHub too: it needs no fontTools, and a font may be only its place in Git LFS.

    Each test spoils a copy of the page's own fonts in one way and wants the check to say so.
    """

    def copy(self):
        page = temporary_folder(self)
        shutil.copytree(PAGE / "fonts", page / "fonts")
        shutil.copy(PAGE / "kit.css", page / "kit.css")
        return page / "fonts"

    def check(self, folder):
        return run("--check", "--out", folder)

    def refused(self, folder, *named):
        checked = self.check(folder)
        self.assertEqual(checked.returncode, 1, checked.stdout + checked.stderr)
        for name in named:
            self.assertIn(name, checked.stdout)

    def relisted(self, folder, change):
        """Changes the list by hand and writes kit.css's rules to match, as somebody who skips the script might."""
        script = load()
        record = json.loads((folder / "fonts.json").read_text(encoding="utf-8"))
        change(record)
        (folder / "fonts.json").write_text(json.dumps(record, indent=2, sort_keys=True, ensure_ascii=False) + "\n", encoding="utf-8")
        css = folder.parent / "kit.css"
        css.write_text(script.with_rules(css.read_text(encoding="utf-8"), script.rules(record["fonts"], folder.name)), encoding="utf-8")

    def test_a_copy_of_the_page_passes(self):
        checked = self.check(self.copy())
        self.assertEqual(checked.returncode, 0, checked.stdout + checked.stderr)
        self.assertIn("fonts.json", checked.stdout)

    def test_one_changed_byte_is_noticed(self):
        for name in ("inter.woff2", "inter-license.txt"):
            folder = self.copy()
            contents = bytearray((folder / name).read_bytes())
            contents[-1] ^= 1
            (folder / name).write_bytes(contents)
            self.refused(folder, name)

    def test_a_rule_in_kit_css_changed_by_hand_is_noticed(self):
        folder = self.copy()
        css = folder.parent / "kit.css"
        for changed in (css.read_text().replace("font-display: block", "font-display: swap", 1), "body { margin: 0; }\n"):
            css.write_text(changed)
            self.refused(folder, "kit.css")
        css.unlink()
        self.refused(folder, "kit.css")

    def test_a_rule_of_its_own_for_a_font_outside_the_marks_is_noticed(self):
        folder = self.copy()
        css = folder.parent / "kit.css"
        css.write_text(css.read_text() + '\n@font-face { font-family: "Inter"; src: url("fonts/other.woff2") format("woff2"); }\n')
        self.refused(folder, "kit.css")

    def test_a_correct_git_lfs_pointer_counts_as_the_file(self):
        folder, name = self.copy(), "inter.woff2"
        made = json.loads((folder / "fonts.json").read_text())["fonts"][name]
        (folder / name).write_text(POINTER.format(made["sha256"], made["bytes"]))
        checked = self.check(folder)
        self.assertEqual(checked.returncode, 0, checked.stdout + checked.stderr)
        for wrong in (POINTER.format("0" * 64, made["bytes"]), POINTER.format(made["sha256"], made["bytes"] + 1)):
            (folder / name).write_text(wrong)
            self.refused(folder, name)

    def test_a_missing_or_extra_file_is_noticed(self):
        missing, extra = self.copy(), self.copy()
        (missing / "inter-italic.woff2").unlink()
        (extra / "old.woff2").write_bytes(b"left over")
        self.refused(missing, "inter-italic.woff2")
        self.refused(extra, "old.woff2")

    def test_a_list_changed_by_hand_is_noticed_even_with_rules_to_match(self):
        for key, value in (("weight", "100 200"), ("with_the_title", False), ("display", "block"), ("family", "Arial"),
                           ("style", "italic"), ("source", "Inter-Bold.ttf")):
            folder = self.copy()
            self.relisted(folder, lambda record: record["fonts"]["inter.woff2"].__setitem__(key, value))
            self.refused(folder, "inter.woff2", key)

    def test_new_settings_in_the_script_are_noticed_until_it_has_run_again(self):
        folder = self.copy()
        self.assertEqual(load().check(folder), [])
        for name, change in (("a new mark", lambda script: setattr(script, "GAME_MARKS", script.GAME_MARKS + "§")),
                             ("a lighter weight", lambda script: script.KEPT.__setitem__("wght", (300, 900))),
                             ("another feature", lambda script: script.SLANTED.append("calt")),
                             ("another letter set", lambda script: setattr(script, "REST", script.REST + " 400-45F"))):
            script = load()
            change(script)
            self.assertIn("make-fonts.py", " ".join(script.check(folder)), name)

    def test_a_source_that_changed_since_the_fonts_were_made_is_noticed(self):
        folder, sources = self.copy(), temporary_folder(self)
        listed = json.loads((SOURCES / "letters.json").read_text(encoding="utf-8"))
        (sources / "letters.json").write_text(json.dumps(listed), encoding="utf-8")
        self.assertEqual(load().check(folder, sources), [])
        listed["Inter-Italic.ttf"]["sha256"] = "0" * 64
        (sources / "letters.json").write_text(json.dumps(listed), encoding="utf-8")
        said = " ".join(load().check(folder, sources))
        self.assertIn("inter-italic.woff2", said)
        self.assertIn("Inter-Italic.ttf", said)

    def test_it_needs_no_source_fonts(self):
        self.assertEqual(load().check(self.copy(), temporary_folder(self)), [])


@NEEDS_FONTS
class TheCutFonts(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        folder = tempfile.TemporaryDirectory()
        cls.addClassCleanup(folder.cleanup)
        cls.page = Path(folder.name)
        cls.out = cls.page / "fonts"
        cls.made = run("--out", cls.out)
        cls.script = load()

    def setUp(self):
        self.assertEqual(self.made.returncode, 0, self.made.stdout + self.made.stderr)

    def font(self, path):
        from fontTools.ttLib import TTFont
        font = TTFont(path)
        self.addCleanup(font.close)
        return font

    def letters(self, path):
        return {code for table in self.font(path)["cmap"].tables if table.isUnicode() for code in table.cmap}

    def features(self, name):
        font = self.font(self.out / name)
        return {record.FeatureTag for table in ("GSUB", "GPOS") if table in font and font[table].table.FeatureList
                for record in font[table].table.FeatureList.FeatureRecord}

    def copy(self):
        page = temporary_folder(self)
        shutil.copytree(self.out, page / "fonts")
        shutil.copy(self.page / "kit.css", page / "kit.css")
        return page / "fonts"

    def listed(self):
        return json.loads((self.out / "fonts.json").read_text())

    # ---- What is made

    def test_the_folder_holds_eight_fonts_three_licences_and_the_list(self):
        self.assertEqual(sorted(path.name for path in self.out.iterdir()), sorted([*CUT, *LICENCES, "fonts.json"]))
        for name, source in LICENCES.items():
            self.assertEqual((self.out / name).read_bytes(), (SOURCES / source).read_bytes(), name)
        self.assertEqual(sorted(path.name for path in self.page.iterdir()), ["fonts", "kit.css"])

    def test_a_first_file_holds_an_english_keyboard_and_the_games_own_marks(self):
        marks = {ord(mark) for mark in self.script.GAME_MARKS}
        self.assertLessEqual({ord(mark) for mark in "’…×→✓"}, marks, "marks the game's words use today")
        self.assertFalse(marks & KEYBOARD, "a mark that is on the keyboard anyway")
        for name in FIRST:
            self.assertEqual(self.letters(self.out / name), (KEYBOARD | marks) & self.letters(SOURCES / CUT[name]), name)

    def test_a_second_file_holds_the_rest_and_nothing_the_first_has(self):
        for name, first in MORE.items():
            held, source = self.letters(self.out / name), self.letters(SOURCES / CUT[name])
            self.assertFalse(held & self.letters(self.out / first), name)
            self.assertEqual(held, (self.script.letters("more")) & source, name)
            self.assertLessEqual({ord(letter) for letter in "éñüßÆŁžő½€"} & source, held, f"{name}: letters of typed names")
            self.assertLess(len(held), 700, f"{name}: Greek and Cyrillic aren't asked for yet")

    def test_the_landlords_font_holds_both_in_one_file(self):
        both = self.script.letters("first") | self.script.letters("more")
        for name in WHOLE:
            self.assertEqual(self.letters(self.out / name), both & self.letters(SOURCES / CUT[name]), name)

    # ---- Inter's weights

    def test_inter_holds_every_weight_from_regular_to_black_and_one_optical_size(self):
        for name in CUT:
            font = self.font(self.out / name)
            axes = [(axis.axisTag, axis.minValue, axis.defaultValue, axis.maxValue) for axis in font["fvar"].axes] if "fvar" in font else []
            self.assertEqual(axes, [("wght", 400, 400, 900)] if CUT[name] == ALL_WEIGHTS else [], name)

    def test_its_regular_and_bold_are_as_wide_as_the_fonts_the_pc_game_uses(self):
        from fontTools.varLib import instancer
        for weight, static in ((400, "Inter-Regular.ttf"), (700, "Inter-Bold.ttf")):
            one = instancer.instantiateVariableFont(self.font(self.out / "inter.woff2"), {"wght": weight})
            other = self.font(SOURCES / static)
            for code, glyph in one.getBestCmap().items():
                ours, theirs = one["hmtx"][glyph][0], other["hmtx"][other.getBestCmap()[code]][0]
                self.assertLessEqual(abs(ours - theirs), 1, f"U+{code:04X} at weight {weight}: {ours} wide, and {theirs} in {static}")

    # ---- Features

    def test_the_slanted_inter_is_for_a_line_of_words(self):
        # It draws a tagline, a smell or a caption, never a clock or a counter. The forms calt swaps in
        # (a raised colon between digits, an arrow for ->) and the even-width digits would cost every
        # player 3.6 KB before the title, where the slanted font is needed for one line.
        for name in ("inter-italic.woff2", "inter-italic-more.woff2"):
            kept = self.features(name)
            self.assertIn("kern", kept, name)
            self.assertLessEqual(kept, {"kern", "mark", "mkmk", "ccmp"}, name)

    def test_inter_keeps_its_six_features(self):
        for name in ("inter.woff2", "inter-more.woff2"):
            kept = self.features(name)
            self.assertLessEqual(kept, {"kern", "mark", "mkmk", "ccmp", "calt", "tnum"}, name)
            # A first file has no accents to place or letters to build, so mark, mkmk and ccmp have nothing to do there.
            self.assertLessEqual({"kern", "calt", "tnum"} if name in FIRST else {"kern", "calt", "ccmp", "mark"}, kept, name)

    def test_jetbrains_mono_has_no_programming_ligatures(self):
        for name in WHOLE:
            kept = self.features(name)
            self.assertLessEqual(kept, {"mark", "mkmk", "ccmp"}, name)
            self.assertIn("ccmp", kept, name)

    def test_caveat_brush_keeps_the_default_features(self):
        from fontTools import subset
        source = self.font(SOURCES / "CaveatBrush-Regular.ttf")
        offered = {record.FeatureTag for table in ("GSUB", "GPOS") if table in source
                   for record in source[table].table.FeatureList.FeatureRecord}
        self.assertEqual(self.features("caveat-brush.woff2"), offered & set(subset.Options().layout_features))
        self.assertLessEqual(self.features("caveat-brush-more.woff2"), offered & set(subset.Options().layout_features))

    # ---- What stays of the font's own papers

    def test_copyright_and_licence_names_survive(self):
        for name, source in CUT.items():
            before, after = self.font(SOURCES / source)["name"], self.font(self.out / name)["name"]
            for number in (0, 13, 14):
                was = before.getName(number, 3, 1, 0x409)
                if was:
                    self.assertEqual(str(after.getName(number, 3, 1, 0x409)), str(was), f"{name} name {number}")
            self.assertTrue(after.getName(0, 3, 1, 0x409), f"{name} has no copyright")
            self.assertTrue(after.getName(13, 3, 1, 0x409), f"{name} has no licence")
            # From 256 on a font names its own things: here the weights of the file that holds them all.
            self.assertLessEqual({record.nameID for record in after.names if record.nameID < 256}, {0, 1, 2, 3, 4, 5, 6, 13, 14}, name)

    def test_hinting_and_glyph_names_are_dropped_and_times_are_the_sources(self):
        for name, source in CUT.items():
            font = self.font(self.out / name)
            self.assertEqual(font.flavor, "woff2", name)
            self.assertFalse({"fpgm", "prep", "cvt "} & set(font.keys()), name)
            self.assertEqual(font["post"].formatType, 3.0, name)
            was = self.font(SOURCES / source)["head"]
            self.assertEqual((font["head"].created, font["head"].modified), (was.created, was.modified), name)

    # ---- The list and the page's rules

    def test_the_list_describes_each_font(self):
        import fontTools
        text = (self.out / "fonts.json").read_text()
        data = json.loads(text)
        self.assertEqual(text, json.dumps(data, indent=2, sort_keys=True, ensure_ascii=False) + "\n")
        self.assertEqual(data["fonttools"], fontTools.version)
        self.assertEqual(sorted(data["fonts"]), sorted(CUT))
        for name, source in CUT.items():
            entry, contents = data["fonts"][name], (self.out / name).read_bytes()
            self.assertEqual(entry["source"], source)
            self.assertEqual(entry["source_sha256"], hashlib.sha256((SOURCES / source).read_bytes()).hexdigest())
            self.assertEqual((entry["bytes"], entry["sha256"]), (len(contents), hashlib.sha256(contents).hexdigest()))
            self.assertEqual(entry["features"], sorted(self.features(name)), name)
            self.assertRegex(entry["letters"], r"^U\+[0-9A-F]+(-[0-9A-F]+)?(, U\+[0-9A-F]+(-[0-9A-F]+)?)*$")
            listed = fontkit.read_ranges(entry["letters"].replace("U+", "").replace(",", " "))
            self.assertEqual(listed, set(self.font(self.out / name).getBestCmap()), name)
        for name, source in LICENCES.items():
            contents = (SOURCES / source).read_bytes()
            self.assertEqual(data["licences"][name], {"bytes": len(contents), "sha256": hashlib.sha256(contents).hexdigest(), "source": source})

    def test_the_list_says_what_the_page_calls_each_font(self):
        fonts = self.listed()["fonts"]
        said = {name: (entry["family"], entry["weight"], entry["style"], entry["display"], entry["with_the_title"]) for name, entry in fonts.items()}
        self.assertEqual(said, {
            "inter.woff2": ("Inter", "400 900", "normal", "swap", True),
            "inter-more.woff2": ("Inter", "400 900", "normal", "swap", False),
            "inter-italic.woff2": ("Inter", "400", "italic", "swap", True),
            "inter-italic-more.woff2": ("Inter", "400", "italic", "swap", False),
            "jetbrains-mono-regular.woff2": ("JetBrains Mono", "400", "normal", "swap", False),
            "jetbrains-mono-bold.woff2": ("JetBrains Mono", "700", "normal", "swap", False),
            "caveat-brush.woff2": ("Caveat Brush", "400", "normal", "block", False),
            "caveat-brush-more.woff2": ("Caveat Brush", "400", "normal", "block", False)})

    def test_kit_css_gets_a_rule_for_each_font(self):
        fonts, rules = self.listed()["fonts"], faces((self.page / "kit.css").read_text())
        self.assertEqual(len(rules), len(CUT))
        for rule in rules:
            name = re.fullmatch(r'url\("fonts/([a-z-]+\.woff2)"\) format\("woff2"\)', rule["src"])[1]
            entry = fonts.pop(name)
            self.assertEqual(rule, {"font-family": f'"{entry["family"]}"', "font-style": entry["style"], "font-weight": entry["weight"],
                                    "font-display": entry["display"], "src": rule["src"], "unicode-range": entry["letters"]}, name)
        self.assertEqual(fonts, {}, "fonts without a rule")

    def test_kit_css_keeps_what_was_written_by_hand(self):
        for before in (":root { --hand: \"Caveat Brush\"; }\n",
                       f"/* mine */\n{START} old */\n@font-face {{ font-family: \"Gone\"; }}\n{END}\n.card {{ color: red; }}\n"):
            page = temporary_folder(self)
            (page / "kit.css").write_text(before)
            self.assertEqual(run("--out", page / "fonts").returncode, 0)
            after = (page / "kit.css").read_text()
            mine = after[:after.index(START)] + after[after.index(END) + len(END):]
            self.assertEqual(mine.replace("\n", ""), re.sub(r"/\* fonts:.*end of fonts \*/", "", before, flags=re.S).replace("\n", ""))
            self.assertEqual(faces(after), faces((self.page / "kit.css").read_text()))
            self.assertNotIn("Gone", after)
            self.assertEqual(after.count(START), 1)

    def test_two_runs_give_the_same_bytes(self):
        page = temporary_folder(self)
        second = run("--out", page / "fonts", seed="12345")
        self.assertEqual(second.returncode, 0, second.stdout + second.stderr)
        for path in self.out.iterdir():
            self.assertEqual((page / "fonts" / path.name).read_bytes(), path.read_bytes(), path.name)
        self.assertEqual((page / "kit.css").read_bytes(), (self.page / "kit.css").read_bytes())
        again = run("--out", page / "fonts")
        self.assertEqual((page / "kit.css").read_bytes(), (self.page / "kit.css").read_bytes(), again.stdout + again.stderr)

    # ---- --check

    def check(self, folder):
        return run("--check", "--out", folder)

    def test_check_passes_on_what_was_just_made(self):
        checked = self.check(self.out)
        self.assertEqual(checked.returncode, 0, checked.stdout + checked.stderr)
        self.assertIn("fonts.json", checked.stdout)


if __name__ == "__main__":
    unittest.main()
