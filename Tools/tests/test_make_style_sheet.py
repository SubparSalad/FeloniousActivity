"""Tests for Tools/make-style-sheet.py: that it measures right, and that it notices each thing it's there to notice.

Run them from anywhere:  python3 -m unittest discover -s Tools/tests
"""

import copy
import importlib.util
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

TOOL = Path(__file__).resolve().parent.parent / "make-style-sheet.py"
sys.path.insert(0, str(TOOL.parent))     # for the shared table reader, tablekit.py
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
        for name in ("Tools/make-ui-wireframes.py", "Tools/prototype/web/style.css", "docs/demo/settings-and-accessibility.md"):
            self.assertIn(f"{name} doesn't have Amber", found)

    def test_a_paint_changed_in_one_place_only(self):
        self.palette["Sick leaf"]["R"] = "0.24"
        self.assertIn("docs/level/room-lighting.md doesn't have Sick leaf", self.problems())

    def test_a_guide_or_a_drawing_with_an_old_color(self):
        self.palette["Bad"]["Hex"] = "#e8836c"
        found = self.problems()
        self.assertIn("docs/look/visual-style.md doesn't have Bad", found)
        self.assertRegex(found, r"docs/ui/README\.md:\d+ uses #e8836b")

    def test_a_drawing_with_a_color_its_script_does_not_have(self):
        (self.folder / "icons.svg").write_text('<svg><path fill="#ff0000"/><path fill="#F3F1EC"/><path fill="#abcdef"/></svg>', encoding="utf-8")
        (self.folder / "make.py").write_text('HAIR = "#ABCDEF"', encoding="utf-8")
        found = self.problems(ROOT=self.folder, SCREENS=self.folder, ART=self.folder, ONLY_OURS=(), SAME_SCREEN_COLORS={}, SAME_ROOM_COLORS={},
                              DRAWN_BY={"*.svg": "make.py"})
        self.assertIn("icons.svg uses #ff0000, and make.py doesn't", found)
        self.assertEqual(found.count("icons.svg uses"), 1)

    def screen(self, *rows):
        table = [f"| {number} | {' | '.join(row)} |" for number, row in enumerate(rows, 1)]
        (self.folder / "new-screen.md").write_text("\n".join(table) + "\n", encoding="utf-8")
        return self.problems(SCREENS=self.folder)

    ROOT_ROW = ("Canvas Panel", "the empty **Hierarchy**", "`Root`", "Nothing")

    def test_a_screen_page_with_its_own_shade(self):
        found = self.screen(self.ROOT_ROW, ("Image", "`Root`", "`Line`", "flat color `#123456`"), ("Image", "`Root`", "`Other`", "paste `101299`"))
        self.assertIn("new-screen.md:2 uses #123456", found)
        self.assertIn("new-screen.md:3 uses #101299", found)

    def test_a_thin_panel_however_it_is_written(self):
        for look in ("color `#101215`, **A** 0.6, corners 10", "color `#17191d`, **A** 0.6", "color `#101215`, corners 10<br>**A** 0.6"):
            self.assertIn("new-screen.md:2 has a panel at A 0.6", self.screen(self.ROOT_ROW, ("Border", "`Root`", "`Panel`", look)), look)
        self.assertEqual(self.screen(self.ROOT_ROW, ("Border", "`Root`", "`Panel`", "color `#101215`, **A** 0.88")), "")

    def test_words_need_something_behind_them(self):
        words = ("WBP_Text", "`Rows`", "`Hello`", "**Color** Quiet")
        rows = ("Vertical Box", "`Root`", "`Rows`", "Nothing")
        dim = ("Image", "`Root`", "`Dim`", "**Anchors** fill the screen<br>flat color `#000000`, **A** 0.65")
        full = ("Image", "`Root`", "`Background`", "**Anchors** fill the screen<br>flat color `#0d0e10`")
        self.assertIn("new-screen.md:4 puts Hello straight on the room", self.screen(self.ROOT_ROW, dim, rows, words))
        self.assertEqual(self.screen(self.ROOT_ROW, full, rows, words), "")
        self.assertEqual(self.screen(self.ROOT_ROW, dim, ("Border", "`Root`", "`Card`", "color `#17191d`"),
                                     ("Vertical Box", "`Card`", "`Rows`", "Nothing"), words), "")

    def test_a_font_without_a_license_that_allows_a_sold_game(self):
        # Only the fonts are looked at here, so the pages with colors don't have to exist.
        places = dict(ROOT=self.folder, ART=self.folder, SCREENS=self.folder, ONLY_OURS=(), DRAWN_BY={}, SAME_SCREEN_COLORS={}, SAME_ROOM_COLORS={})
        for font in ("New-Regular.ttf", "New-Regular.otf", "New-Regular.TTF", "deeper/New-Regular.woff2"):
            path = self.folder / font
            path.parent.mkdir(exist_ok=True)
            path.touch()
            paper = path.with_name("New-License.txt")
            self.assertIn(f"{font} has no license beside it", self.problems(**places))
            for words in ("", "All rights reserved, personal use only."):
                paper.write_text(words, encoding="utf-8")
                self.assertIn("New-License.txt isn't the SIL Open Font License", self.problems(**places), words)
            paper.write_text("This Font Software is licensed under the SIL Open\nFont License, Version 1.1.", encoding="utf-8")
            self.assertNotIn("icense", self.problems(**places))
            path.unlink(), paper.unlink()

    def test_a_row_missing_from_the_list(self):
        short = self.folder / "short.csv"
        short.write_text("\n".join(line for line in style.PALETTE.read_text(encoding="utf-8").splitlines() if ",Stem," not in line), encoding="utf-8")
        with self.assertRaises(SystemExit) as stopped:
            style.read_palette(short)
        self.assertIn("no row for Stem", str(stopped.exception))

    def test_an_old_drawing(self):
        sheet = self.folder / "sheet.svg"
        sheet.write_text("<svg><!-- colors 000000000000 --></svg>", encoding="utf-8")
        self.assertIn("was drawn before the colors or fonts changed", self.problems(SHEET=sheet))


if __name__ == "__main__":
    unittest.main()
