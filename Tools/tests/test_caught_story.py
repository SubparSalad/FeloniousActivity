"""Tests for Tools/caught_story.py: the story after an arrest reaches its end for every player, and a mistake in it says what to do.

Run them from anywhere:  python3 -m unittest discover -s Tools/tests
"""

import csv
import unittest

from test_story import StoryWorkshop, story

caught = story.caught_story


class AfterAnArrest(StoryWorkshop):
    SCENES, LINES, CAST = caught.SCENES, caught.LINES, caught.CAST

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

    def test_every_player_has_to_get_something(self):
        self.drop(self.SCENES, "Scene", "File_GuessWrong")
        self.assert_says("has nothing for Custody.Guess.Checked", "with Case.Guess.Wrong", "Every player gets here")

    def test_a_scene_that_plays_once_leaves_a_later_arrest_with_nothing(self):
        self.edit(self.SCENES, lambda rows: [{**row, "bOnce": "True"} if row["Scene"] == "Photo_Feet" else row for row in rows])
        self.assert_says("has nothing for Custody.Scene.Mugshot", "on a later arrest")

    def test_a_doreen_who_is_neither_friend_nor_cold_says_something_too(self):
        self.drop(self.SCENES, "Scene", "Doreen_NotesNew")
        self.assert_says("has nothing for Custody.Week.DoreenKnows", "with Arrest.First and Doreen.Stranger")

    def test_the_smallest_build_stands_alone(self):
        self.edit(self.SCENES, lambda rows: [{**row, "Build": "Full"} if row["Scene"] == "Hearing_Speak" else row for row in rows])
        self.assert_says("has nothing for Custody.Bail.Added in the smallest version")

    def test_the_game_waits_for_the_guess(self):
        self.set_cell(self.SCENES, "SmallHours_Light_02", "Event", "")
        self.assert_says("doesn't always send Custody.Guess.Open after Custody.Scene.CellSmallHours")

    def test_a_scene_waits_for_an_event_nobody_sends(self):
        self.set_cell(self.SCENES, "Prints_Done_01", "StartsOn", "Custody.Prints.Dry")
        self.assert_says("Row Prints_Done_01", "nothing sends Custody.Prints.Dry")

    def test_an_event_named_after_a_row_that_does_not_exist(self):
        self.set_cell(self.SCENES, "Call_Kai_01", "StartsOn", "Custody.Call.Kia")
        self.assert_says("Row Call_Kai_01", "names no row of DT_PhoneCalls", "Kai")

    def test_the_dialogue_cannot_send_what_the_rules_decide(self):
        self.set_cell(self.SCENES, "Rulings_Left_01", "Event", "Custody.Dropped")
        self.assert_says("Row Rulings_Left_01", "comes from the rules")

    def test_a_call_opens_with_what_the_table_says(self):
        self.set_cell(self.SCENES, "Call_Lenny_01", "Line", "Hello, kid.")
        self.assert_says("Row Call_Lenny_01", "has to open with what DT_PhoneCalls says")

    def test_a_missing_single_line(self):
        self.drop(self.LINES, "Situation", "Explains_TrashPull")
        self.assert_says("needs a Defender line with Situation Explains_TrashPull", "needs a HiredLawyer line")

    def test_a_single_line_nothing_asks_for(self):
        self.edit(self.LINES, lambda rows: [{**row, "Situation": "Tray_Hat"} if row["Name"] == "BookingClerk_Tray_Phone_01" else row for row in rows])
        self.assert_says("nothing asks for a BookingClerk line called Tray_Hat", "Tray_Phone")

    def test_somebody_who_is_not_in_the_game_yet(self):
        self.edit(self.SCENES, lambda rows: [{**row, "Release": "Stage2"} if row["Scene"] == "Call_Mom" else row for row in rows])
        self.assert_says("Row Call_Mom_01", "Mom isn't in the game before Stage3")

    def test_a_ruling_agrees_with_the_weak_spots_table(self):
        self.set_cell(caught.SPOTS, "PatrolSighting", "KeepsShare", "0.4")
        self.assert_says("Row Defender_Ruling_PatrolSighting_01", 'says "in half"')

    def test_one_person_has_one_row(self):
        self.edit(self.CAST, lambda rows: [*rows, {**rows[0], "Name": "Kai"}])
        self.assert_says("Row Kai", "is in DT_Characters already")


if __name__ == "__main__":
    unittest.main()
