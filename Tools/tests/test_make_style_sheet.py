"""Tests for Tools/make-style-sheet.py: that it measures right, and that it notices each thing it's there to notice.

Run them from anywhere:  python3 -m unittest discover -s Tools/tests
"""

import copy
import importlib.util
import tempfile
import unittest
from pathlib import Path
from unittest import mock

TOOL = Path(__file__).resolve().parent.parent / "make-style-sheet.py"
spec = importlib.util.spec_from_file_location("make_style_sheet", TOOL)
style = importlib.util.module_from_spec(spec)
spec.loader.exec_module(style)


class MeasuringTest(unittest.TestCase):
    def test_contrast_matches_the_published_ends_of_the_scale(self):
        self.assertAlmostEqual(style.contrast("#000000", "#ffffff"), 21, places=2)
        self.assertAlmostEqual(style.contrast("#777777", "#777777"), 1, places=2)
        # The usual example of a gray that just misses 4.5 on white.
        self.assertAlmostEqual(style.contrast("#777777", "#ffffff"), 4.48, places=2)

    def test_red_and_green_come_together_for_somebody_who_cannot_tell_them_apart(self):
        red, green = "#c85a4a", "#7a8c3c"
        self.assertGreater(style.difference(red, green), 50)
        self.assertLess(style.difference(red, green, "deutan"), 25)

    def test_grays_look_the_same_to_everybody(self):
        for eyes in ("deutan", "protan", "gray"):
            self.assertLess(style.difference("#808080", style.seen_by("#808080", eyes)), 1)

    def test_a_see_through_panel_mixes_with_what_is_behind_it(self):
        self.assertEqual(style.over("#000000", "#ffffff", 0.75), "#404040")

    def test_numbers_are_found_however_a_page_writes_them(self):
        paint = {"R": "0.50", "G": "1.0", "B": "0.06"}
        for words in ("R 0.5, G 1.0, B 0.06", "`0.50`, `1`, `0.060`", "(0.50, 1.00, 0.06)", "**Color** R 0.50, G 1.0, B 0.06."):
            self.assertTrue(style.same_numbers(paint, words), words)
        for words in ("0.5, 1.0, 0.061", "0.55, 1.0, 0.06", "10.5, 1.0, 0.06", "0.5, 1.5, 0.06", "0.06, 1.0, 0.5"):
            self.assertFalse(style.same_numbers(paint, words), words)


class CheckTest(unittest.TestCase):
    def setUp(self):
        self.palette = copy.deepcopy(style.read_palette())
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.folder = Path(folder.name)

    def problems(self, **places):
        with mock.patch.multiple(style, W=style.W, **places):
            return "\n".join(style.check(self.palette))

    def test_the_real_colors_pass(self):
        self.assertEqual(self.problems(), "")

    def test_words_too_dark_to_read(self):
        self.palette["Faint"]["Hex"] = "#5c636e"
        self.assertIn("Faint on Panel has a contrast of", self.problems())

    def test_good_news_in_green_again(self):
        self.palette["Good"]["Hex"] = "#a3b86c"
        self.assertRegex(self.problems(), r"Good and (Bad|Amber) look too alike")

    def test_a_color_changed_in_one_place_only(self):
        self.palette["Amber"]["Hex"] = "#f2b135"
        found = self.problems()
        for name in ("Tools/make-ui-wireframes.py", "Tools/prototype/web/style.css", "docs/settings-and-accessibility.md"):
            self.assertIn(f"{name} doesn't have Amber", found)

    def test_a_paint_changed_in_one_place_only(self):
        self.palette["Sick leaf"]["R"] = "0.24"
        self.assertIn("docs/level/room-lighting.md doesn't have Sick leaf", self.problems())

    def test_a_screen_page_with_its_own_shade_or_a_thin_panel(self):
        (self.folder / "new-screen.md").write_text(
            "| 1 | Border | rounded box: color `#101215`, **A** 0.6 |\n| 2 | Image | flat color `#123456` |\n", encoding="utf-8")
        found = self.problems(SCREENS=self.folder)
        self.assertIn("new-screen.md:1 has a panel at A 0.6", found)
        self.assertIn("new-screen.md:2 uses #123456", found)

    def test_a_font_without_its_license(self):
        (self.folder / "New-Regular.ttf").touch()
        # Only the fonts are looked at here, so the pages with colors don't have to exist.
        places = dict(ROOT=self.folder, FONTS=self.folder, SCREENS=self.folder, SAME_SCREEN_COLORS={}, SAME_ROOM_COLORS={})
        self.assertIn("New-Regular.ttf has no license beside it", self.problems(**places))
        (self.folder / "New-License.txt").touch()
        self.assertNotIn("no license", self.problems(**places))

    def test_an_old_drawing(self):
        sheet = self.folder / "sheet.svg"
        sheet.write_text("<svg><!-- colors 000000000000 --></svg>", encoding="utf-8")
        self.assertIn("was drawn before the colors or fonts changed", self.problems(SHEET=sheet))


if __name__ == "__main__":
    unittest.main()
