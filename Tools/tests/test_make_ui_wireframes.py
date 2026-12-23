"""Tests for Tools/make-ui-wireframes.py: that the pictures are the ones it draws, and that it notices words that don't fit.

Run them from anywhere:  python3 -m unittest discover -s Tools/tests
"""

import importlib.util
import unittest
from pathlib import Path

TOOL = Path(__file__).resolve().parent.parent / "make-ui-wireframes.py"
spec = importlib.util.spec_from_file_location("make_ui_wireframes", TOOL)
draw = importlib.util.module_from_spec(spec)
spec.loader.exec_module(draw)


class WireframesTest(unittest.TestCase):
    def setUp(self):
        self.screen = draw.Screen("test", "", "", "", "")

    def tearDown(self):
        draw.Screen.scale, draw.Screen.longer = 1.0, False

    def test_the_pictures_are_the_ones_the_script_draws(self):
        for make in draw.SCREENS + draw.ROOM_FOR_MORE:
            screen = make()
            with self.subTest(screen.slug):
                saved = (draw.OUT / f"{screen.slug}.svg").read_text(encoding="utf-8")
                self.assertTrue(saved == screen.svg(), "This picture is out of date. Run python3 Tools/make-ui-wireframes.py and commit it.")

    def test_the_arrest_screens_have_room_for_longer_words_and_large_text(self):
        for draw.Screen.scale in (1.0, 1.6):
            for draw.Screen.longer in (False, True):
                for make in draw.ROOM_FOR_MORE:
                    with self.subTest(make.__name__, scale=draw.Screen.scale, longer=draw.Screen.longer):
                        make()

    def test_words_taller_than_their_box_stop_the_script(self):
        words = [draw.say("A long line that needs three lines of its own in a box as narrow as this", 24)]
        with self.assertRaisesRegex(ValueError, "need .* px and have 40"):
            self.screen.flow(0, 0, 300, 40, words)

    def test_a_box_that_scrolls_cuts_them_off_and_gets_a_bar(self):
        words = [draw.say("Many words that go on and on " * 12, 24)]
        self.assertEqual(self.screen.flow(0, 0, 300, 200, words, scrolls=True), 200)
        self.assertIn("clipPath", "".join(self.screen.parts))

    def test_a_box_too_small_to_scroll_in_stops_the_script(self):
        words = [draw.say("Many words that go on and on " * 12, 24)]
        with self.assertRaisesRegex(ValueError, "too little to read"):
            self.screen.flow(0, 0, 300, 50, words, scrolls=True)

    def test_one_word_wider_than_its_box_stops_the_script(self):
        with self.assertRaisesRegex(ValueError, "wider than its box"):
            self.screen.lines("Probation", 24, 80)

    def test_a_translation_needs_more_room_than_the_english(self):
        words = [draw.say("Ask about this line, and then about the next one", 24)]
        english = self.screen.tall(400, words)
        draw.Screen.longer = True
        self.assertGreater(self.screen.tall(400, words), english)

    def test_a_line_of_the_script_that_is_gone_is_an_error(self):
        with self.assertRaisesRegex(KeyError, "No line called Nobody_Said_This"):
            draw.line_said("Nobody_Said_This")


if __name__ == "__main__":
    unittest.main()
