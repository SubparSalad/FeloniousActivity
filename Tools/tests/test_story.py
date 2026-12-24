"""Tests for Tools/story.py: a mistake in the dialogue tables gets the same kind of message as in every other table.

Run them from anywhere:  python3 -m unittest discover -s Tools/tests
"""

import csv
import importlib
import shutil
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from test_check_data import REPO, Workshop, check_data  # noqa: E402

story = importlib.import_module("story")


class StoryWorkshop(Workshop):
    """A copy of the repository with everything Tools/story.py needs."""
    SCRIPT = "story.py"
    ARGUMENTS = ("check",)

    def setUp(self):
        super().setUp()
        for module in ("radio.py", "phone.py", "caught_story.py", "rival_story.py", "crew_story.py"):
            shutil.copy(REPO / "Tools" / module, self.root / "Tools")
        (self.root / "docs/story").mkdir()
        for script in ("demo-script.md", "radio-script.md", "phone-script.md", "caught-script.md", "rival-script.md", "crew-script.md"):
            shutil.copy(REPO / "docs/story" / script, self.root / "docs/story")

    def edit(self, table, change):
        """Rewrites a table with the rows `change` gives back."""
        path = self.root / "Data" / table
        with path.open(encoding="utf-8", newline="") as f:
            rows = list(csv.DictReader(f))
        head = list(rows[0])
        with path.open("w", encoding="utf-8", newline="") as f:
            writer = csv.DictWriter(f, head, lineterminator="\n")
            writer.writeheader()
            writer.writerows(change(rows))

    def drop(self, table, column, value):
        self.edit(table, lambda rows: [row for row in rows if row[column] != value])


class Dialogue(StoryWorkshop):
    SCENES = "Story/DT_StoryScenes.csv"
    BARKS = "Story/DT_Barks.csv"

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
        self.assert_says("Row Lenny_Wrench_04", "leaves Wrench in the room", "Situation Inspect_Wrench",
                         "Row Player_Inspect_Wrench_Leaving_01", count=2)

    def test_both_radio_stations_have_every_story(self):
        self.set_cell(self.BARKS, "NewsAngry_News_Goose_01", "Situation", "News_Bus")
        self.assert_says("DT_RadioItems.csv", "Row News_Goose: ", "has no line for NewsAngry", count=1)

    def test_no_line_calls_the_room_my_place_first(self):
        self.set_cell(self.BARKS, "Player_Inspect_Rug_01", "Line", "A rug. It really makes My Place.")
        self.assert_says("Row Player_Inspect_Rug_01", 'says "my place"', count=1)

    def test_every_grow_problem_has_advice(self):
        self.set_cell(self.BARKS, "GardenClerk_Advice_BudRot_01", "Situation", "Advice_Rot")
        self.assert_says("DT_GrowProblems.csv", "Row BudRot", "needs a GardenClerk line", "Situation Advice_BudRot", "Advice_Rot names no row of DT_GrowProblems", count=2)

    def test_gear_denise_sells_has_her_line(self):
        self.set_cell(self.BARKS, "GardenClerk_Sells_Kit_pH_01", "Situation", "Sells_Kit_PH")
        self.assert_says("DT_Equipment.csv", "Row Kit_pH", "Situation Sells_Kit_pH", count=1)

    def test_a_story_flag_nothing_sets(self):
        self.set_cell(self.SCENES, "Lenny_Wrench_01", "OnlyIf", "Story.Lenny.Steadyer")
        self.assert_says("Row Lenny_Wrench_01, column OnlyIf: ", "no line of dialogue sends Story.Lenny.Steadyer", count=1)

    def test_a_grow_problem_without_its_first_line_is_still_a_problem(self):
        self.set_cell(self.BARKS, "Player_Trouble_BudRot_01", "Situation", "Recovered")
        self.assert_says("Row BudRot", "needs a Player line", "Situation Trouble_BudRot", count=1)

    def test_a_gift_is_looked_at_and_not_thought_about(self):
        self.set_cell(self.BARKS, "Player_Inspect_Wrench_01", "Channel", "Thought")
        self.assert_says("Row Lenny_Wrench_04", "Situation Inspect_Wrench and Channel Inspect", count=1)

    def test_my_own_place_counts_too(self):
        self.set_cell(self.BARKS, "Player_Inspect_Rug_01", "Line", "A rug, in my own place.")
        self.assert_says("Row Player_Inspect_Rug_01", 'says "my place"', count=1)

    def test_the_screens_dont_say_it_either(self):
        self.set_cell("UI/DT_ScreenText.csv", "Verb_Open", "Text", "Open my place")
        self.assert_says("DT_ScreenText.csv:2:", "Row Verb_Open", 'says "my place"', count=1)

    def test_a_condition_with_a_typo(self):
        self.set_cell(self.SCENES, "Mom_GardenJob_01", "OnlyIf", "Job.Acepted")
        self.assert_says("Row Mom_GardenJob_01, column OnlyIf: ", "nothing sets Job.Acepted", count=1)

    def test_a_flag_from_a_later_version(self):
        self.set_cell(self.SCENES, "Plumber_Jealous_01", "OnlyIf", "Story.Mom.Knows")
        self.assert_says("Row Plumber_Jealous_01, column OnlyIf: ", "first sent in version 5", "for version 4", count=1)

    def test_every_gift_has_a_line_for_packing_it(self):
        self.set_cell(self.BARKS, "Player_Inspect_Wrench_Leaving_01", "Situation", "Inspect_Lamp_Leaving")
        self.assert_says("Row Lenny_Wrench_04", "Situation Inspect_Wrench_Leaving and Channel Inspect", count=1)

    def test_a_line_for_leaving_needs_a_plain_one(self):
        self.set_cell(self.BARKS, "Player_Inspect_Lamp_Leaving_01", "Situation", "Inspect_Lampp_Leaving")
        self.assert_says("Row Player_Inspect_Lamp_Leaving_01", "needs a plain Inspect_Lampp line too, for before the player moves out", count=1)

    def test_an_ending_only_some_players_finish(self):
        self.set_cell(self.SCENES, "End_Stayed_Card_01", "OnlyIf", "Story.Kai.Visited")
        self.assert_says("In the full demo, Demo.Ending.Stayed doesn't always reach an end card",
                         "In a demo with only versions 1, 2 and 6, Demo.Ending.Stayed doesn't always reach an end card", count=2)

    def test_one_answer_that_leads_nowhere(self):
        self.set_cell(self.SCENES, "End_MoveUp_Plumber_07", "Event", "")
        self.assert_says("In the full demo, Demo.Ending.MoveUp doesn't always reach an end card", count=1)

    def test_the_wishlist_line_is_no_ending(self):
        # The Steam page may not be up, so a card nobody reaches without it doesn't count.
        self.set_cell(self.SCENES, "End_Stayed_Card_01", "OnlyIf", "Feature.SteamPage")
        self.assert_says("Demo.Ending.Stayed doesn't always reach an end card", count=2)

    def test_two_people_offering_the_same_rooms(self):
        self.set_cell(self.SCENES, "End_MoveUp_Cousin_01", "OnlyIf", "")
        self.assert_says("Row End_MoveUp_Cousin_01", "sends Story.MoveUp.Accepted, and so does End_MoveUp_Plumber", "In the full demo both can play", count=1)

    def test_the_early_demo_needs_its_own_offer(self):
        self.set_cell(self.SCENES, "End_MoveUp_Cousin_01", "OnlyIf", "Debt.Paid")
        self.assert_says("In a demo with only versions 1, 2 and 6, Demo.Ending.MoveUp doesn't always reach an end card",
                         "In the full demo both can play", count=2)

    def test_the_early_demo_doesnt_mention_people_it_hasnt_got(self):
        self.set_cell(self.SCENES, "End_MoveUp_Card_02", "Line", "You paid every rent and cleared your debt.")
        self.assert_says("Row End_MoveUp_Card_02", 'says "debt"', "OnlyIf Feature.ShortEnding", count=1)

    def test_the_end_card_has_its_eight_numbers(self):
        self.replace("UI/DT_ScreenText.csv", "EndCard_BagsSold", "EndCard_SoldToUndercover")
        self.assert_says("has no row EndCard_BagsSold", "Row EndCard_SoldToUndercover", "they'd say who he is", count=2)

    def test_an_ending_scene_waits_for_no_day(self):
        self.set_cell(self.SCENES, "End_Stayed_Card_01", "Day", "20")
        self.assert_says("Row End_Stayed_Card_01, column Day: ", "this scene might never play", count=1)

    def move_above(self, scene, other):
        """Puts a scene's rows above another scene's, because the table's order is the playing order."""
        path = self.root / "Data" / self.SCENES
        lines = path.read_text(encoding="utf-8").splitlines(keepends=True)
        moving = [line for line in lines if line.startswith(f"{scene}_0")]
        rest = [line for line in lines if not line.startswith(f"{scene}_0")]
        at = next(i for i, line in enumerate(rest) if line.startswith(f"{other}_0"))
        path.write_text("".join(rest[:at] + moving + rest[at:]), encoding="utf-8")

    def test_nothing_plays_after_the_card(self):
        self.move_above("End_MoveUp_Card", "End_MoveUp_Window")
        self.assert_says("Row End_MoveUp_Window_01: plays after End_MoveUp_Card", "Row End_MoveUp_Tease_01: plays after End_MoveUp_Card", count=2)

    def test_one_card_for_each_ending(self):
        self.set_cell(self.SCENES, "End_Stayed_Wishlist_01", "OnlyIf", "")
        self.assert_says("Row End_Stayed_Wishlist_01: is a second end card for the Stayed ending", count=1)

    def test_a_scene_that_goes_round_in_a_circle(self):
        self.set_cell(self.SCENES, "End_Stayed_Card_05", "Next", "End_Stayed_Card_01")
        self.assert_says("Row End_Stayed_Card_05: goes round in a circle, so its scene never ends", count=5)

    def test_one_run_gets_one_ending(self):
        self.set_cell(self.SCENES, "End_MoveUp_Boxes_02", "Event", "Demo.Ending.Evicted")
        self.assert_says("Row End_MoveUp_Boxes_01: sends Demo.Ending.Evicted in the middle of the MoveUp ending", count=1)

    def test_a_goodbye_doesnt_start_the_move_again(self):
        self.set_cell(self.SCENES, "End_MoveUp_Kai_02", "Event", "Story.MoveUp.Accepted")
        self.assert_says("Row End_MoveUp_Kai_01: sends Story.MoveUp.Accepted, and so does End_MoveUp_Plumber", count=1)

    def test_the_early_demos_single_lines_are_read_too(self):
        self.set_cell(self.BARKS, "Narrator_Summary_LastDay_01", "Line", "That was day {LastDay}. Call Mom.")
        self.assert_says("Row Narrator_Summary_LastDay_01", 'says "Mom"', count=1)

    def early(self):
        self.ARGUMENTS = ("early",)
        listed = {}
        for line in self.run_check().stdout.splitlines():
            table, _, names = line.partition(": ")
            listed[table.removeprefix("Data/")] = names.split()
        return listed

    def test_the_early_demo_can_be_listed(self):
        listed = self.early()
        self.assertIn("End_MoveUp_Cousin", listed[self.SCENES])
        self.assertNotIn("End_MoveUp_Plumber", listed[self.SCENES])
        self.assertNotIn("End_MoveUp_Mom", listed[self.SCENES])
        self.assertIn("Narrator_GoalMoveUp_01", listed[self.BARKS])
        self.assertIn("EndCard_BagsSold", listed["UI/DT_ScreenText.csv"])
        self.assertNotIn("EndCard_BestGrade", listed["UI/DT_ScreenText.csv"])
        self.assertIn("PreviousTenant", listed["Story/DT_Characters.csv"])
        self.assertNotIn("Opal", listed["Story/DT_Characters.csv"])     # a regular who comes after the fortnight

    def test_the_early_order_can_be_picked(self):
        """Giving the listed rows Version 2 is all the dialogue needs, and the check still finds them afterwards."""
        before = self.early()
        for table in (self.SCENES, self.BARKS, "Story/DT_Characters.csv"):
            path = self.root / "Data" / table
            with path.open(encoding="utf-8", newline="") as f:
                rows = list(csv.DictReader(f))
            for row in rows:
                if row.get("Scene", row["Name"]) in before[table]:
                    row["Version"] = "2"
            with path.open("w", encoding="utf-8", newline="") as f:
                writer = csv.DictWriter(f, rows[0], lineterminator="\n")
                writer.writeheader()
                writer.writerows(rows)
        self.ARGUMENTS = ("build",)
        result = self.run_check()
        self.assertEqual(result.returncode, 0, result.stdout)
        after = self.early()
        self.assertEqual([after[self.SCENES], after[self.BARKS]], [before[self.SCENES], before[self.BARKS]])
        self.ARGUMENTS = ("build",)
        self.set_cell(self.SCENES, "End_MoveUp_Boxes_02", "Line", "The Plumber gets his own.")
        self.assert_says("Row End_MoveUp_Boxes_02", 'says "Plumber"', count=1)

    def test_the_script_has_a_name_for_every_channel(self):
        self.assertEqual(list(story.CHANNELS), check_data.CAUGHT_CHANNELS)


if __name__ == "__main__":
    unittest.main()
