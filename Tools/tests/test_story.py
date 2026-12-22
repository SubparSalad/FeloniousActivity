"""Tests for Tools/story.py: a mistake in the dialogue tables gets the same kind of message as in every other table.

Run them from anywhere:  python3 -m unittest discover -s Tools/tests
"""

import importlib
import shutil
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from test_check_data import REPO, Workshop, check_data  # noqa: E402

story = importlib.import_module("story")


class Dialogue(Workshop):
    SCRIPT = "story.py"
    ARGUMENTS = ("check",)
    SCENES = "Story/DT_StoryScenes.csv"
    BARKS = "Story/DT_Barks.csv"

    def setUp(self):
        super().setUp()
        (self.root / "docs/story").mkdir()
        shutil.copy(REPO / "docs/story/demo-script.md", self.root / "docs/story")

    def first_row(self, table):
        return next(iter(check_data.read_table(REPO / "Data" / table).rows))

    def test_the_real_dialogue_has_no_problems(self):
        result = self.run_check()
        self.assertEqual((result.returncode, result.stderr), (0, ""), result.stdout)

    def test_a_channel_with_a_typo(self):
        row = self.first_row(self.BARKS)
        self.set_cell(self.BARKS, row, "Channel", "Dor")
        self.assert_says("Data/Story/DT_Barks.csv:2:", f"Row {row}, column Channel: ", "Did you mean Door?", count=1)

    def test_a_speaker_with_a_typo(self):
        row = self.first_row(self.SCENES)
        self.set_cell(self.SCENES, row, "Speaker", "Lennny")
        self.assert_says("Data/Story/DT_StoryScenes.csv:2:", f"Row {row}, column Speaker: ", "Did you mean Lenny?", count=1)

    def test_a_missing_column(self):
        self.replace(self.BARKS, "Name,Speaker,Situation", "Name,Speaker,Situations")
        self.assert_says("Data/Story/DT_Barks.csv:1:14", "Put Situation.", count=1)

    def test_a_rule_of_the_dialogue_points_at_the_line_too(self):
        row = self.first_row(self.BARKS)
        self.set_cell(self.BARKS, row, "Line", "Hello {Nobody}.")
        self.assert_says("Data/Story/DT_Barks.csv:2:", f"Row {row}, column Line: ", "{Nobody} is not in Tokens.csv")

    def test_everyone_but_the_narrator_has_an_age(self):
        self.set_cell("Story/DT_Characters.csv", "Doreen", "Age", "")
        self.assert_says("Row Doreen, column Age: ", "adult", count=1)

    def test_a_mistake_in_another_folder_doesnt_stop_a_rebuild(self):
        self.set_cell("Economy/DT_Bills.csv", "Rent", "FixedAmountUSD", "$160")
        result = self.run_check()
        self.assertEqual(result.returncode, 0, result.stdout)

    def test_a_rebuild_brings_back_the_tag_table(self):
        tags = self.root / "Data/Story/DT_StoryTags.csv"
        before = tags.read_text(encoding="utf-8")
        tags.unlink()
        self.ARGUMENTS = ("build",)
        result = self.run_check()
        self.assertEqual(result.returncode, 0, result.stdout)
        self.assertEqual(tags.read_text(encoding="utf-8"), before)

    def test_the_script_has_a_name_for_every_channel(self):
        self.assertEqual(list(story.CHANNELS), check_data.STORY_CHANNELS)


if __name__ == "__main__":
    unittest.main()
