"""Tests for Tools/cast_sheets.py: the real cast passes, and each mistake it's there to notice gets noticed.

Run them from anywhere:  python3 -m unittest discover -s Tools/tests
"""

import contextlib
import copy
import io
import re
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
import cast_sheets as sheets  # noqa: E402

CAST = sheets.read_cast()


class CastTest(unittest.TestCase):
    def setUp(self):
        self.cast = copy.deepcopy(CAST)

    def who(self, name):
        return next(person for person in self.cast if person["Name"] == name)

    def piece(self, name, slot, outfit=sheets.USUAL):
        return sheets.piece_in(self.who(name), slot, outfit)

    def assert_says(self, *words):
        problems = sheets.check(self.cast)
        self.assertTrue(any(all(word in problem for word in words) for problem in problems), f"Nothing said {words}. It said: {problems}")


class BuildTest(unittest.TestCase):
    def test_it_makes_the_folder_for_its_pages(self):
        """A fresh copy without SourceArt/prompts used to end in a Python error."""
        with tempfile.TemporaryDirectory() as folder:
            pages = Path(folder) / "SourceArt" / "prompts"
            with mock.patch.multiple(sheets, ROOT=Path(folder), read_cast=lambda: CAST, check=lambda cast: [],
                                     made=lambda cast: {pages / "cast-demo.md": "a page\n"}), \
                 mock.patch.object(sys, "argv", ["cast_sheets.py", "build"]), contextlib.redirect_stdout(io.StringIO()):
                self.assertEqual(sheets.main(), 0)
            self.assertEqual((pages / "cast-demo.md").read_text(encoding="utf-8"), "a page\n")


class NoticingTest(CastTest):
    def test_the_real_cast_is_fine(self):
        self.assertEqual(sheets.check(self.cast), [])

    def test_somebody_without_a_sheet(self):
        for name, words in (("Lenny", "comes to the door"), ("GardenHand", "can be hired"), ("Pearl", "is in a rival crew's story")):
            with self.subTest(name):
                self.cast = [person for person in copy.deepcopy(CAST) if person["Name"] != name]
                self.assert_says(words, "has no sheet")

    def test_a_height_the_gray_box_does_not_have(self):
        self.who("Lenny")["HeightCm"] = 190
        self.assert_says("Lenny, HeightCm", "is 190, and the gray-box model has 175")

    def test_a_loud_color(self):
        self.piece("Kai", "Main")["Hex"] = "FF2020"
        self.assert_says("Kai, Usual, Main", "Clothes are muted")

    def test_a_green_as_strong_as_the_plant(self):
        self.piece("Kai", "Main")["Hex"] = "4F8A3C"
        self.assert_says("Kai, Usual, Main", "The plant is the only strong green")

    def test_two_people_who_look_alike(self):
        twin = copy.deepcopy(self.who("Faye"))
        for column in ("Name", "DisplayName", "Age", "Face"):
            twin[column] = self.who("Billie")[column]
        self.cast[self.cast.index(self.who("Billie"))] = twin
        self.assert_says("Billie Marsh and Faye look alike")

    def test_words_a_picture_generator_takes_as_an_age(self):
        self.who("Rory")["Face"] = "A boyish face"
        self.assert_says("Rory", '"boyish"')

    def test_somebody_real(self):
        self.who("Dez")["Face"] = "Looks like an actor"
        self.assert_says("Dez", "Nobody here looks like anybody real")

    def test_somebody_too_young(self):
        self.who("Teddy")["Age"] = 17
        self.assert_says("Teddy", "Everybody in the game is an adult")

    def test_a_color_the_game_does_not_have(self):
        self.who("Mags")["Eyes"] = "HairGrey"
        self.assert_says("Mags, Eyes", "no eyes color called HairGrey")

    def test_too_little_to_hold_on_to(self):
        self.who("Fred")["Never"] = ["The suit"]
        self.assert_says("Fred, Never", "has 1 things")

    def test_no_shoes(self):
        outfit = self.who("Doreen")["Outfits"]["Outside"]
        outfit[:] = [piece for piece in outfit if piece["Slot"] != "Feet"]
        self.assert_says("Doreen, Outside", "has no Feet piece")

    def test_a_name_the_story_does_not_have(self):
        self.who("Osei")["Age"] = None
        self.assert_says("Osei", "DT_RivalCast has no row called Osei")

    def test_a_page_somebody_forgot_to_build(self):
        made = {path: words + "." for path, words in sheets.made(self.cast).items()}
        with mock.patch.object(sheets, "made", return_value=made), mock.patch.object(sys, "argv", ["cast_sheets.py", "check"]), \
                contextlib.redirect_stdout(io.StringIO()) as said:
            self.assertEqual(sheets.main(), 1)
        self.assertIn("SourceArt/prompts/cast-rivals.md isn't up to date. Run: python3 Tools/cast_sheets.py build", said.getvalue())


class PromptTest(CastTest):
    def test_every_picture_that_shows_a_face_says_the_age_or_keeps_a_picture_that_did(self):
        for person in self.cast:
            for title, _, prompt in sheets.prompts(person):
                with self.subTest(person=person["Name"], picture=title):
                    self.assertTrue(f"{person['Age']}-year-old adult" in prompt or "eference 1" in prompt)

    def test_every_prompt_keeps_words_and_brands_out(self):
        for person in self.cast:
            for title, _, prompt in sheets.prompts(person):
                self.assertIn("No text, no logos.", prompt, f"{person['Name']}, {title}")

    def test_glasses_come_off_for_the_model_and_go_back_on_in_the_game(self):
        prompts = {title: prompt for title, _, prompt in sheets.prompts(self.who("Pruitt"))}
        front = next(prompt for title, prompt in prompts.items() if "Front" in title)
        game = next(prompt for title, prompt in prompts.items() if "In the game" in title)
        self.assertIn("Take off the glasses", front)
        self.assertRegex(game, r"glasses")

    def test_everybody_is_in_the_lineup_once(self):
        drawn = sheets.lineup(self.cast)
        for person in self.cast:
            self.assertEqual(len(re.findall(f">{re.escape(person['DisplayName'])}<", drawn)), 1, person["Name"])


if __name__ == "__main__":
    unittest.main()
