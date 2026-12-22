"""Tests for Tools/check-text.py and Tools/fontkit.py: text that would break in Unreal or in another language is found.

Run them from anywhere:  python3 -m unittest discover -s Tools/tests
"""

import importlib
import sys
import unittest
from pathlib import Path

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

    def test_a_letter_the_font_does_not_have(self):
        self.assertIn("Inter-Regular.ttf can't draw 日", self.problems_with("日 Sunday"))
        self.assertEqual(self.problems_with("Привет ₽"), "")

    def test_only_what_ash_writes_needs_the_handwriting(self):
        note = {"Speaker": "Player", "Channel": "Note"}
        self.assertIn("CaveatBrush-Regular.ttf can't draw П", self.problems_with("П", "Story/DT_Barks.csv", **note))
        self.assertIn("CaveatBrush-Regular.ttf can't draw П", self.problems_with("П", "Economy/DT_PackageSizes.csv"))
        # Capitals too, because a label can be written in them.
        self.assertIn("CaveatBrush-Regular.ttf can't draw", self.problems_with("ω", "Economy/DT_PackageSizes.csv"))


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
