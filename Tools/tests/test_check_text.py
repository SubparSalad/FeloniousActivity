"""Tests for Tools/check-text.py and Tools/fontkit.py: text that would break in Unreal or in another language is found.

Run them from anywhere:  python3 -m unittest discover -s Tools/tests
"""

import contextlib
import importlib
import io
import shutil
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

TOOLS = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(TOOLS))
check_text = importlib.import_module("check-text")
import fontkit  # noqa: E402

LETTERS, WRONG = fontkit.load()


class OneText(unittest.TestCase):
    def setUp(self):
        check_text.problems.clear()
        self.addCleanup(check_text.problems.clear)

    def problems_with(self, text, table="UI/DT_ScreenText.csv", **row):
        check_text.problems.clear()
        check_text.check_text("Here", text, check_text.fonts_for(table, row), LETTERS)
        return " ".join(check_text.problems)

    def test_the_games_own_forms_are_fine(self):
        for text in ("Rent {Rent} is due in {DaysLeft} {DaysLeft}|plural(one=day,other=days)", "✓ Saved", "‹ 1.0× ›", "−{Money}"):
            self.assertEqual(self.problems_with(text), "")

    def test_what_breaks_the_fill_in_step(self):
        self.assertIn("backtick", self.problems_with("Press `E`"))
        self.assertIn("| straight after", self.problems_with("{Rent}|{Day}"))
        self.assertIn("isn't around a token's name", self.problems_with("Around {Time"))
        self.assertIn("isn't around a token's name", self.problems_with("Around {the time}"))
        self.assertIn("no other=", self.problems_with("{Days} {Days}|plural(one=day,few=days)"))

    def test_a_plural_with_a_mistake_in_it(self):
        self.assertIn("never closed", self.problems_with("{Day} {Day}|plural(one=day,other=days"))
        self.assertIn("never closed", self.problems_with("{Day}|plural(one=day,other=days, on {RentDay} (soon)"))
        self.assertIn("straight after its {Token}", self.problems_with("{Day} {Day} |plural(one=day,other=days)"))
        self.assertIn("\"on\"", self.problems_with("{Day}|plural(on=day,other=days)"))
        self.assertIn("\"day\"", self.problems_with("{Day}|plural(day,other=days)"))
        for text in ("{Day}|plural(one=a day,few=dni,many=dnej,other=days)", "{Place}|ordinal(one=st,two=nd,few=rd,other=th)",
                     '{Day}|plural(one="a day, at last",other=days)', "{Name}|gender(le,la)"):
            self.assertEqual(self.problems_with(text), "")

    def test_a_token_nobody_fills_in(self):
        for text, said in (("Day {Dya}", "{Dya}"), ("Day {Day}", "")):
            check_text.problems.clear()
            check_text.check_tokens("Here", text, check_text.known_tokens())
            self.assertIn(said, " ".join(check_text.problems))
            self.assertEqual(bool(check_text.problems), bool(said))

    def test_a_letter_the_font_does_not_have(self):
        self.assertIn("Inter-Regular.ttf can't draw 日", self.problems_with("日 Sunday"))
        self.assertEqual(self.problems_with("Привет ₽"), "")

    def test_only_what_ash_writes_needs_the_handwriting(self):
        note = {"Speaker": "Player", "Channel": "Note"}
        self.assertIn("CaveatBrush-Regular.ttf can't draw П", self.problems_with("П", "Story/DT_Barks.csv", **note))
        self.assertIn("CaveatBrush-Regular.ttf can't draw П", self.problems_with("П", "Economy/DT_PackageSizes.csv"))
        # Capitals too, because a label can be written in them.
        self.assertIn("CaveatBrush-Regular.ttf can't draw", self.problems_with("ω", "Economy/DT_PackageSizes.csv"))


    def test_the_landlords_texts_need_the_typewriter(self):
        self.assertIn("JetBrainsMono-Regular.ttf", check_text.fonts_for("Story/DT_Barks.csv", {"Speaker": "Pruitt", "Channel": "Text"}))
        self.assertNotIn("JetBrainsMono-Regular.ttf", check_text.fonts_for("Story/DT_Barks.csv", {"Speaker": "Lenny", "Channel": "Text"}))
        self.assertIn("Pruitt", check_text.phone_writers().values())


class TheColumns(unittest.TestCase):
    def problems_with(self, table, **row):
        check_text.problems.clear()
        self.addCleanup(check_text.problems.clear)
        check_text.check_columns(table, list(row), [row], {"DisplayName"})
        return " ".join(check_text.problems)

    def test_words_nobody_listed(self):
        self.assertIn("Slogan", self.problems_with("New/DT_New.csv", Name="Kiosk", Slogan="Open late"))
        self.assertIn("Unit", self.problems_with("New/DT_New.csv", Name="Kiosk", Unit="jar"))
        self.assertEqual(self.problems_with("New/DT_New.csv", Name="Kiosk", Kind="Shop", Open="true", Price="4.5", DisplayName="Late shop"), "")


class WhenAFileIsWrong(unittest.TestCase):
    """The whole check, with one file changed: it says what's wrong in a plain line, and never stops with a Python error."""

    def said(self):
        check_text.problems.clear()
        self.addCleanup(check_text.problems.clear)
        out = io.StringIO()
        with mock.patch.object(sys, "argv", ["check-text.py"]), contextlib.redirect_stdout(out):
            code = check_text.main()
        return code, out.getvalue()

    def changed(self, module, name, content):
        """The file that module.name points at, swapped for a copy with other content. None takes it away."""
        folder = Path(tempfile.mkdtemp())
        self.addCleanup(shutil.rmtree, folder)
        copy = folder / getattr(module, name).name
        if content is not None:
            copy.write_bytes(content)
        swap = mock.patch.object(module, name, copy)
        swap.start()
        self.addCleanup(swap.stop)

    def test_nothing_is_wrong(self):
        self.assertEqual(self.said()[0], 0)

    def test_the_font_list_is_missing_or_broken(self):
        for content in (None, b"{"):
            self.changed(fontkit, "LETTERS", content)
            code, said = self.said()
            self.assertEqual(code, 1)
            self.assertEqual(said.count("✗"), 1, said)
            self.assertIn("python3 Tools/fontkit.py", said)

    def test_a_font_was_swapped_for_another(self):
        with mock.patch.object(check_text, "HANDWRITING", ["NewHand-Regular.ttf"]):
            code, said = self.said()
        self.assertEqual(code, 1)
        self.assertEqual(said.count("✗"), 1, said)
        self.assertIn("NewHand-Regular.ttf", said)

    def test_the_german_draft(self):
        draft = check_text.stretch_text.GERMAN.read_bytes()
        for content, problems in ((None, 1), (draft.replace(b",", b";"), 1), (b"\xef\xbb\xbf" + draft, 0)):
            self.changed(check_text.stretch_text, "GERMAN", content)
            code, said = self.said()
            self.assertEqual((code, said.count("✗")), (min(problems, 1), problems), said)


class TheFonts(unittest.TestCase):
    def test_the_list_belongs_to_the_font_files(self):
        self.assertEqual(WRONG, [])

    def test_ranges_come_back_the_same(self):
        letters = {0x20, 0x21, 0x22, 0xA0, 0x1F600}
        self.assertEqual(fontkit.write_ranges(letters), "20-22 A0 1F600")
        self.assertEqual(fontkit.read_ranges("20-22 A0 1F600"), letters)

    def test_the_list_is_what_the_fonts_hold(self):
        for path in fontkit.FONTS.glob("*.ttf"):
            if path.stat().st_size < 1000:
                self.skipTest("the fonts aren't downloaded from Git LFS")
            self.assertEqual(fontkit.read_letters(path), LETTERS[path.name], path.name)


if __name__ == "__main__":
    unittest.main()
