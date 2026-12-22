"""Tests for Tools/crew_story.py: everybody on the crew has words for whatever the rules do to them, and their habits mean something.

Run them from anywhere:  python3 -m unittest discover -s Tools/tests
"""

import unittest

from test_story import StoryWorkshop, story

crew = story.crew_story


class TheCrew(StoryWorkshop):
    CAST, SCENES, LINES, NAMES = crew.CAST, crew.SCENES, crew.LINES, crew.NAMES

    def test_a_hire_without_a_voice(self):
        self.edit(crew.HIRES, lambda rows: [*rows, {**rows[-1], "Name": "RoofHand"}])
        self.assert_says("Row RoofHand", "has no voice")

    def test_a_voice_is_as_old_as_the_hire(self):
        self.set_cell(self.CAST, "TrimHand", "Age", "25")
        self.assert_says("Row TrimHand, column Age", "DT_CrewHires says 24")

    def test_a_missing_line(self):
        self.drop(self.LINES, "Name", "Lenny_PayCut_01")
        self.assert_says("needs 1 Lenny line with Situation PayCut", "lowers their wage")

    def test_somebody_who_misses_a_lot_of_shifts_has_more_to_say_about_it(self):
        self.set_cell(crew.HIRES, "Wren", "Reliability", "40")
        self.assert_says("needs 4 Wren lines with Situation NoShow, and has 1")

    def test_a_new_mistake_needs_words_from_everybody_who_can_make_it(self):
        self.edit(crew.MISTAKES, lambda rows: [*rows, {**next(r for r in rows if r["Name"] == "Trimmer_WrongBin"), "Name": "Trimmer_Sneezed"}])
        self.assert_says("needs 1 TrimHand line with Situation Mistake_Trimmer_Sneezed", count=1)

    def test_a_job_that_cannot_take_anything_never_owns_up(self):
        self.edit(self.LINES, lambda rows: [*rows, {**next(r for r in rows if r["Name"] == "Kai_Guilty_01"), "Name": "Doreen_Guilty_01",
                                                    "Speaker": "Doreen", "Line": "I took it, dear."}])
        self.assert_says("Row Doreen_Guilty_01", "the rules never let Guilty happen to Doreen")

    def test_the_officer_never_sounds_cold(self):
        self.edit(self.LINES, lambda rows: [*rows, {**rows[0], "Name": "Mitch_GoodShift_Cold_01", "Speaker": "Mitch",
                                                    "Situation": "GoodShift_Cold", "Line": "done."}])
        self.assert_says("Row Mitch_GoodShift_Cold_01", "the rules never let GoodShift_Cold happen to Mitch")

    def test_only_the_officer_never_changes(self):
        self.set_cell(self.CAST, "Kai", "SlipsAfter", "0")
        self.assert_says("Row Kai, column SlipsAfter", "an undercover officer and nobody else")

    def test_a_habit_holds_on_an_ordinary_day(self):
        self.set_cell(self.LINES, "Lenny_GoodShift_01", "Line", "Everything works that didn't.")
        self.assert_says("Row Lenny_GoodShift_01", "breaks Lenny's habit")

    def test_a_habit_is_gone_from_the_cold_line(self):
        self.set_cell(self.LINES, "LabHand_GoodShift_Cold_01", "Line", "It's done, chef.")
        self.assert_says("Row LabHand_GoodShift_Cold_01", "still has Dario's habit")

    def test_nobody_leaves_before_a_text_can_sound_cold(self):
        self.set_cell(crew.HIRES, "LabHand", "Loyalty", "34")
        self.assert_says("Row LabHand, column Loyalty", "before a text has a chance to sound cold")

    def test_coming_home_early_gives_nothing_away(self):
        self.edit(self.LINES, lambda rows: [*rows, {**next(r for r in rows if r["Name"] == "Wren_OutEarly_01"), "Name": "Wren_OutEarly_02",
                                                    "Line": "Hi. Don't ask me anything."}])
        self.assert_says("Row Wren_OutEarly_02", "There can only be one")

    def test_nobody_says_what_the_game_hides(self):
        self.set_cell(self.LINES, "Tobes_OutEarly_01", "Line", "They let me go! Do I look like an informant?")
        self.assert_says("Row Tobes_OutEarly_01", 'says "informant"')

    def test_a_number_that_does_not_exist_at_that_moment(self):
        self.set_cell(self.LINES, "NightOwl_Quit_01", "Line", "Last one. {Raise}. That's all.")
        self.assert_says("Row NightOwl_Quit_01", "{Raise} has no value at this moment")

    def test_a_number_the_player_needs(self):
        self.set_cell(self.LINES, "CityDriver_Arrested_01", "Line", "It's Cabot. They've got me.")
        self.assert_says("Row CityDriver_Arrested_01", "has to say {CrewBail}")

    def test_only_a_trimmer_hands_back_grams(self):
        self.set_cell(self.LINES, "StreetHand_GoodShift_01", "Line", "{CameBack} today. That's 1 more than yesterday.")
        self.assert_says("Row StreetHand_GoodShift_01", "only a trimmer has it")

    def test_nobody_starts_without_the_week_up_front(self):
        self.set_cell(self.SCENES, "Meet_Lenny_02", "Choice1", "You're hired")
        self.assert_says("Row Meet_Lenny_01", "the first choice has to be (Pay {UpFront})")

    def test_a_meeting_has_to_end_in_a_hire(self):
        self.set_cell(self.SCENES, "Meet_DoorHand_04", "Event", "")
        self.assert_says("Row Meet_DoorHand_01", "never sends Crew.Hire.Yes")

    def test_somebody_nobody_can_meet(self):
        self.drop(self.SCENES, "Scene", "Meet_NightOwl")
        self.assert_says("needs a scene with StartsOn Crew.Meet.NightOwl")

    def test_a_crew_scene_that_never_starts(self):
        self.set_cell(self.SCENES, "Favor_Wren_01", "StartsOn", "Crew.Favor.Wern")
        self.assert_says("Row Favor_Wren_01", "nothing sends Crew.Favor.Wern")

    def test_a_full_crew_needs_enough_names(self):
        self.drop(self.NAMES, "Name", "Pilar")
        self.assert_says("DT_CrewNames", "has 11 names, and a crew can be 12")


if __name__ == "__main__":
    unittest.main()
