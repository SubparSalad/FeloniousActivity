"""Tests for Tools/draw-screens.py without a browser: it still understands the guides' build tables, and every screen gets
its words. What fits is measured by running the tool itself.

Run them from anywhere:  python3 -m unittest discover -s Tools/tests
"""

import html
import importlib
import re
import sys
import unittest
from pathlib import Path

TOOLS = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(TOOLS))
draw_screens = importlib.import_module("draw-screens")

WIDGETS = draw_screens.read_widgets()


def draw(name, scale=1.0):
    language = draw_screens.Language(name)
    return dict(draw_screens.screens(draw_screens.Drawer(WIDGETS, language, scale))), language


def words(page):
    return re.sub(r"<[^>]+>", "|", page)


class TheGuides(unittest.TestCase):
    def test_every_piece_goes_onto_one_that_exists(self):
        self.assertGreaterEqual(len(WIDGETS), 20)
        for name, pieces in WIDGETS.items():
            names = [piece.name for piece in pieces]
            for piece in pieces[1:]:
                self.assertIn(piece.onto, names, f"{name}: {piece.name} goes onto {piece.onto}")

    def test_a_piece_keeps_its_settings(self):
        price = next(piece for piece in WIDGETS["WBP_PhonePrice"] if piece.name == "BigPrice")
        self.assertEqual(price.kind, "WBP_Text")
        self.assertTrue(price.ticked("Bold"))
        self.assertIsNone(price.get("Not A Setting"))


class TheScreens(unittest.TestCase):
    def test_english(self):
        pages, language = draw("english")
        self.assertGreater(len(pages), 25)
        # The words come from the guide and the tables, so rewording one there never breaks this.
        accept = next(piece.get("Label") for piece in WIDGETS["WBP_OrderCard"] if piece.name == "Accept")
        self.assertIn(f"|{accept}|", words(pages["phone-order"]))
        for page, row, values in (("phone-order", "Order_BagSize", {"Amount": draw_screens.capital(language.size("Quarter")),
                                                                    "Weight": language.grams(7)}),
                                  ("end-of-the-day", "Summary_RentDue", {"Rent": "$160", "DaysLeft": 6, "RentDay": "Sunday"})):
            text = draw_screens.fill(language.rows["DT_ScreenText"][row]["Text"], values)
            self.assertIn(f"|{html.escape(text)}|", words(pages[page]))
        for name, page in pages.items():
            self.assertNotRegex(words(page), r"\{\w+\}", f"{name} has a token nobody filled in")

    def test_a_token_the_screen_does_not_fill_in(self):
        with self.assertRaisesRegex(KeyError, "Dya.*Day .Dya. of the run"):
            draw_screens.fill("Day {Dya} of the run", {"Day": 3})

    def test_stretched_leaves_no_english_behind(self):
        pages, _ = draw("stretched", 1.6)
        for name, page in pages.items():
            for text in words(page).split("|"):
                own = text.replace(draw_screens.PRODUCT, "").replace("PM", "").strip()
                if own not in draw_screens.Language.SAME and " " in own and re.search("[a-z]{3}", own) and not own.startswith("["):
                    self.fail(f"{name}: \"{text}\" was never stretched, so it's in no table and no guide")

    def test_german_has_every_word_of_the_first_day(self):
        pages, language = draw("german")
        self.assertIn("|Die Miete von 160\u00a0$ ist in 6 Tagen fällig, am Sonntag|", words(pages["end-of-the-day"]))
        self.assertIn("|3,5 g|", words(pages["scale"]))
        # A new button is allowed to be missing. The whole draft going missing isn't.
        self.assertLess(len(language.missing), 20)


if __name__ == "__main__":
    unittest.main()
