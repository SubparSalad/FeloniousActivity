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
ALL_WEIGHTS = "Inter-Variable.woff2"
CUT = {  # the file made: the font it is cut from
    "inter.woff2": ALL_WEIGHTS, "inter-more.woff2": ALL_WEIGHTS, "inter-italic.woff2": "Inter-Italic.ttf",
    "jetbrains-mono-regular.woff2": "JetBrainsMono-Regular.ttf", "jetbrains-mono-bold.woff2": "JetBrainsMono-Bold.ttf",
    "caveat-brush.woff2": "CaveatBrush-Regular.ttf", "caveat-brush-more.woff2": "CaveatBrush-Regular.ttf"}
FIRST = ("inter.woff2", "inter-italic.woff2", "caveat-brush.woff2")     # an English keyboard and the game's own marks
MORE = {"inter-more.woff2": "inter.woff2", "caveat-brush-more.woff2": "caveat-brush.woff2"}  # the rest, and its first file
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
    """Needs no fontTools: the script refuses before it opens the font."""

    def refusal(self, name, contents):
        make_fonts, sources, page = load(), temporary_folder(self), temporary_folder(self)
        for source in SOURCES.iterdir():
            shutil.copy(source, sources / source.name)
        (sources / name).write_bytes(contents)
        with self.assertRaises(make_fonts.Refused) as refused:
            make_fonts.make(page / "fonts", sources)
        self.assertEqual(list(page.iterdir()), [], "nothing may be written when a source is refused")
        return str(refused.exception)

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

    def test_the_folder_holds_seven_fonts_three_licences_and_the_list(self):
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
        kept = self.features("inter-italic.woff2")
        self.assertIn("kern", kept)
        self.assertLessEqual(kept, {"kern", "mark", "mkmk", "ccmp"})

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

    def test_check_fails_after_one_byte_changed(self):
        for name in ("inter.woff2", "inter-license.txt"):
            folder = self.copy()
            contents = bytearray((folder / name).read_bytes())
            contents[-1] ^= 1
            (folder / name).write_bytes(contents)
            checked = self.check(folder)
            self.assertEqual(checked.returncode, 1, checked.stdout + checked.stderr)
            self.assertIn(name, checked.stdout)

    def test_check_fails_when_a_rule_in_kit_css_was_changed_by_hand(self):
        folder = self.copy()
        css = folder.parent / "kit.css"
        for changed in (css.read_text().replace("font-display: block", "font-display: swap", 1), "body { margin: 0; }\n"):
            css.write_text(changed)
            checked = self.check(folder)
            self.assertEqual(checked.returncode, 1, checked.stdout + checked.stderr)
            self.assertIn("kit.css", checked.stdout)
        css.unlink()
        checked = self.check(folder)
        self.assertEqual(checked.returncode, 1, checked.stdout + checked.stderr)
        self.assertIn("kit.css", checked.stdout)

    def test_check_counts_a_correct_git_lfs_pointer_as_the_file(self):
        folder, name = self.copy(), "inter.woff2"
        contents = (folder / name).read_bytes()
        digest = hashlib.sha256(contents).hexdigest()
        (folder / name).write_text(POINTER.format(digest, len(contents)))
        checked = self.check(folder)
        self.assertEqual(checked.returncode, 0, checked.stdout + checked.stderr)
        for wrong in (POINTER.format("0" * 64, len(contents)), POINTER.format(digest, len(contents) + 1)):
            (folder / name).write_text(wrong)
            checked = self.check(folder)
            self.assertEqual(checked.returncode, 1, checked.stdout + checked.stderr)
            self.assertIn(name, checked.stdout)

    def test_check_fails_for_a_missing_or_extra_file(self):
        missing, extra = self.copy(), self.copy()
        (missing / "inter-italic.woff2").unlink()
        (extra / "old.woff2").write_bytes(b"left over")
        for folder, name in ((missing, "inter-italic.woff2"), (extra, "old.woff2")):
            checked = self.check(folder)
            self.assertEqual(checked.returncode, 1, checked.stdout + checked.stderr)
            self.assertIn(name, checked.stdout)

    def test_check_needs_no_source_fonts(self):
        nowhere = temporary_folder(self)
        checked = subprocess.run([sys.executable, "-c",
                                  "import importlib.util, sys\n"
                                  f"spec = importlib.util.spec_from_file_location('make_fonts', {str(SCRIPT)!r})\n"
                                  "module = importlib.util.module_from_spec(spec); spec.loader.exec_module(module)\n"
                                  f"module.SOURCES = __import__('pathlib').Path({str(nowhere)!r})\n"
                                  f"sys.exit(1 if module.check(__import__('pathlib').Path({str(self.out)!r})) else 0)"],
                                 capture_output=True, text=True)
        self.assertEqual(checked.returncode, 0, checked.stdout + checked.stderr)


if __name__ == "__main__":
    unittest.main()
