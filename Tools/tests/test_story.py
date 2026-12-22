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

    def test_something_left_in_the_room_has_a_line_for_looking_at_it(self):
        self.set_cell(self.BARKS, "Player_Inspect_Wrench_01", "Situation", "Inspect_Spanner")
        self.assert_says("Row Lenny_Wrench_04", "leaves Wrench in the room", "Situation Inspect_Wrench", count=1)

    def test_both_radio_stations_have_every_story(self):
        self.set_cell(self.BARKS, "NewsAngry_News_Goose_01", "Situation", "News_Bus")
        self.assert_says("Row NewsCalm_News_Goose_01", "needs the same story from NewsAngry", count=1)

    def test_no_line_calls_the_room_my_place_first(self):
        self.set_cell(self.BARKS, "Player_Inspect_Rug_01", "Line", "A rug. It really makes My Place.")
        self.assert_says("Row Player_Inspect_Rug_01", 'says "my place"', count=1)

    def test_every_grow_problem_has_advice(self):
        self.set_cell(self.BARKS, "GardenClerk_Advice_BudRot_01", "Situation", "Advice_Rot")
        self.assert_says("problem BudRot", "needs a GardenClerk line", "Situation Advice_BudRot", count=1)

    def test_gear_denise_sells_has_her_line(self):
        self.set_cell(self.BARKS, "GardenClerk_Sells_Kit_pH_01", "Situation", "Sells_Kit_PH")
        self.assert_says("DT_Equipment.csv", "Row Kit_pH", "Situation Sells_Kit_pH", count=1)

    def test_a_story_flag_nothing_sets(self):
        self.set_cell(self.SCENES, "Lenny_Wrench_01", "OnlyIf", "Story.Lenny.Steadyer")
        self.assert_says("Row Lenny_Wrench_01, column OnlyIf: ", "no line of dialogue sends Story.Lenny.Steadyer", count=1)

    def test_the_script_has_a_name_for_every_channel(self):
        self.assertEqual(list(story.CHANNELS), check_data.STORY_CHANNELS)


if __name__ == "__main__":
    unittest.main()
