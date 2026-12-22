"""Tests for Tools/rival_story.py: every way of living beside the rival crew gets the whole story, and a mistake in it says what to do.

Run them from anywhere:  python3 -m unittest discover -s Tools/tests
"""

import re
import shutil
import unittest
from collections import defaultdict

from test_story import REPO, StoryWorkshop, story

rival = story.rival_story


class RivalCrews(StoryWorkshop):
    SCENES, LINES, CAST = rival.SCENES, rival.LINES, rival.CAST

    def change_scene(self, scene, **cells):
        """Puts the same cells in every row of one scene."""
        self.edit(self.SCENES, lambda rows: [{**row, **cells} if row["Scene"] == scene else row for row in rows])

    def test_saying_no_gets_the_whole_story_too(self):
        self.drop(self.SCENES, "Scene", "Billie_Trouble")
        self.drop(self.SCENES, "Scene", "Billie_AtTheCorner")
        self.assert_says("never tells a player who says no Billie, in person")

    def test_staying_small_gets_it_as_well(self):
        self.drop(self.SCENES, "Scene", "Jacket_Quiet")
        self.assert_says("never tells a player who stays small what number 114 is")

    def test_outlasting_them_still_says_what_the_number_was(self):
        self.change_scene("Gone_Jacket", Event="")
        self.assert_says("never tells a player who outlasts them on day", "what number 114 is")

    def test_finding_the_note_under_the_floor_loses_nothing(self):
        self.drop(self.SCENES, "Scene", "Rory_Found")
        self.assert_says("never tells a player who found everything there was to find in the demo", "who R. was")

    def test_somebody_who_cannot_make_up_their_mind_still_meets_her(self):
        for scene, way in (("Billie_Quiet", "Quiet"), ("Billie_Deal", "Deal"), ("Billie_Trouble", "Trouble"), ("Billie_AtTheCorner", "Trouble")):
            self.set_cell(self.SCENES, f"{scene}_01", "StartsOn", f"Rival.Now.{way}")       # counted in a row, so every change of mind starts over
        self.assert_says("never tells a player who changes their mind every", "Billie, in person")

    def test_a_player_who_has_moved_gets_the_sign_too(self):
        self.drop(self.SCENES, "Scene", "Osei_WrongDoor")
        self.assert_says("Row Osei_Shirts_01, column OnlyIf", "nothing on Rival.Sign.LandlordWord has Rival.Home.Elsewhere",
                         "nothing happens at that moment if the player has moved out of 4B")

    def test_a_player_who_has_moved_finds_out_who_writes(self):
        self.set_cell(self.SCENES, "Ask_ByMail_01", "OnlyIf", "Rival.Home.Halcyon")
        self.assert_says("column OnlyIf", "nothing on Story.Card.Read has Rival.Home.Elsewhere")

    def test_a_count_of_days_in_all_plays_once(self):
        self.change_scene("Pearl_Quiet", bOnce="False")
        self.assert_says("Row Pearl_Quiet_01, column bOnce", "is due every day from then on")

    def test_no_way_of_playing_it_gets_the_thin_one(self):
        for scene in ("Pearl_Hotel", "Plumber_Fifteen", "Plumber_Graduated", "Rory_Window"):
            self.change_scene(scene, Standing="Trouble")
        self.assert_says("tells the Deal way in", "No way of playing it should get the thin one")

    def test_a_moment_that_comes_again_needs_something_new_to_say(self):
        self.change_scene("Offer_Again", bOnce="True")
        self.assert_says("has nothing for Rival.Deal.Offered the third time, when things stand at Trouble")

    def test_a_scene_waits_for_a_moment_nobody_sends(self):
        self.set_cell(self.SCENES, "Osei_Shirts_01", "StartsOn", "Rival.Shirt.Ready")
        self.assert_says("Row Osei_Shirts_01, column StartsOn", "nothing sends Rival.Shirt.Ready")

    def test_a_moment_that_never_comes_while_things_stand_that_way(self):
        self.change_scene("Plumber_Warning", Standing="Quiet")
        self.assert_says("Row Plumber_Warning_01, column Standing", "Rival.Step.Warning only comes when it's Deal or Trouble, so this never plays")

    def test_a_move_the_crew_does_not_make_yet(self):
        self.set_cell(self.SCENES, "Osei_Shirts_01", "StartsOn", "Rival.Sign.SmashFront")
        self.assert_says("Row Osei_Shirts_01, column StartsOn", "SmashFront is a move for Rival from Update2")

    def test_the_rules_stop_sending_an_event(self):
        rules = (REPO / rival.RULES).read_text(encoding="utf-8")
        self.assertIn('"Rival.Crew.Folded"', rules)
        (self.root / "Plugins").unlink()        # that's a link to the real folder, so the changed file goes in a folder of its own
        (self.root / rival.RULES).parent.mkdir(parents=True)
        case_file = story.caught_story.CASE_CODE.relative_to(REPO)      # the arrest story reads its signs from here, and has to be fine first
        (self.root / case_file).parent.mkdir(parents=True)
        shutil.copy(REPO / case_file, self.root / case_file)
        (self.root / rival.RULES).write_text(rules.replace('"Rival.Crew.Folded"', '"Rival.Crew.Finished"'), encoding="utf-8")
        self.assert_says("Rival.Crew.Folded comes from Rival.Crew.Folded, and the rules send no such event")

    def test_the_dialogue_cannot_send_what_the_rules_decide(self):
        self.set_cell(self.SCENES, "Signed_First_02", "Event", "Rival.Deal.Signed")
        self.assert_says("Row Signed_First_02, column Event", "comes from the rules")

    def test_an_answer_nobody_listens_for(self):
        self.set_cell(self.SCENES, "Deal_ThreeDays_04", "Event", "Rival.Answer.Maybe")
        self.assert_says("nobody listens for Rival.Answer.Maybe", "sends no Rival.Answer.LetItEnd")

    def test_the_crew_never_writes_about_its_own_move(self):
        self.set_cell(self.SCENES, "Easier_Watching_01", "StartsOn", "Rival.Sign.SpreadWord")
        self.change_scene("Easier_Watching", Standing="Trouble")
        self.assert_says("Row Easier_Watching_01, column StartsOn", "has the crew writing about their own move")

    def test_a_conversation_happens_somewhere(self):
        self.change_scene("Rory_Card", Place="None")
        self.assert_says("Row Rory_Card_01, column Place", "Two people have to be standing somewhere")

    def test_words_that_are_a_number_in_a_table(self):
        self.set_cell("World/DT_Places.csv", "DryCleaner", "CloseHour", "20")
        self.assert_says("Row Quiet_Invite_01", 'says "closes at seven", and CloseHour of DryCleaner in DT_Places is 20')

    def test_a_deal_of_another_length(self):
        self.set_cell("Rivals/DT_RivalDeals.csv", "KeepYourSide", "LastsDays", "21")
        self.assert_says("Row Deal_ThreeDays_01, column DaysLater", "should be 18")

    def test_every_crew_has_its_boss(self):
        self.set_cell(self.CAST, "Mags", "Age", "53")
        self.assert_says("Row Mags, column Age", "is 53, and BossAge of SlipNine in DT_RivalCrews is 52")

    def test_nobody_in_a_crew_is_under_21(self):
        self.set_cell(self.CAST, "Rory", "Age", "19")
        self.assert_says("Row Rory, column Age")

    def test_every_regular_has_a_word_for_leaving(self):
        self.drop(self.LINES, "Name", "Referral_RivalBack_01")
        self.assert_says("needs a Referral line with Situation RivalBack")

    def test_a_text_keeps_to_how_that_person_writes(self):
        self.set_cell(self.SCENES, "Offer_Again_01", "Line", "That ticket's still here.")
        self.assert_says("Row Offer_Again_01, column Line", "small letters", "row Billie")

    def test_somebody_who_is_not_in_the_game_yet(self):
        self.set_cell(self.SCENES, "Offer_Again_01", "Speaker", "Dez")
        self.assert_says("Row Offer_Again_01, column Speaker", "Dez isn't in the game before Update1")


class ADayAtATime(unittest.TestCase):
    """The rules for when a scene plays, which the game has to follow too (Data/Story/README.md)."""

    @staticmethod
    def telling(*scenes, way="Quiet"):
        rows = defaultdict(list)
        for name, cells in scenes:
            rows[name].append({"Scene": name, "Release": rival.STAGE, "StartsOn": "", "DaysLater": "0", "Place": "None", "Standing": "Any",
                               "OnlyIf": "", "Unless": "", "bOnce": "True", "Event": "", "Speaker": "", **cells})
        told = rival.Telling(rows, {name: {row["Event"] for row in scene} - {""} for name, scene in rows.items()})
        told.way = way
        return told

    def names(self, told):
        return [name for _, name in told.log]

    def test_scenes_due_together_are_all_asked_first(self):
        told = self.telling(("First", {"StartsOn": "Knock", "Event": "Story.Met"}), ("Second", {"StartsOn": "Knock", "OnlyIf": "Story.Met"}))
        told.happens("Knock")
        self.assertEqual(self.names(told), ["First"])

    def test_one_conversation_a_day(self):
        told = self.telling(("Shop", {"StartsOn": "Knock", "Place": "DryCleaner"}), ("Stop", {"StartsOn": "Knock", "Place": "BusStop"}))
        told.happens("Knock")
        told.next_day()
        self.assertEqual(self.names(told), ["Shop"])
        told.next_day(out=False)
        self.assertEqual(self.names(told), ["Shop"])
        told.next_day()
        self.assertEqual(self.names(told), ["Shop", "Stop"])

    def test_days_of_one_standing_start_over(self):
        told = self.telling(("Late", {"StartsOn": "Rival.Now.Quiet", "DaysLater": "3", "Standing": "Quiet"}))
        told.turn("Quiet")
        for day in range(2):
            told.next_day()
        told.turn("Trouble")
        told.turn("Quiet")
        told.next_day()
        self.assertEqual(self.names(told), [])
        for day in range(2):
            told.next_day()
        self.assertEqual(self.names(told), ["Late"])

    def test_days_in_all_only_wait_while_things_stand_differently(self):
        told = self.telling(("Late", {"StartsOn": "Rival.InAll.Quiet", "DaysLater": "3", "Standing": "Quiet"}))
        told.turn("Quiet")
        for way in ("Trouble", "Quiet"):
            for day in range(2):
                told.next_day()
            self.assertEqual(self.names(told), [])
            told.turn(way)
        told.next_day()
        self.assertEqual(told.log, [(5, "Late")])

    def test_a_conversation_that_counts_days_in_all_comes_round_again(self):
        told = self.telling(("Chair", {"StartsOn": "Rival.InAll.Quiet", "DaysLater": "1", "Standing": "Quiet", "Place": "DryCleaner"}))
        told.turn("Quiet")
        told.next_day(out=False)
        told.turn("Trouble")
        told.next_day()
        self.assertEqual(self.names(told), [])
        told.turn("Quiet")
        told.next_day()
        self.assertEqual(self.names(told), ["Chair"])

    def test_the_boss_goes_before_whoever_has_waited_longer(self):
        told = self.telling(("Stop", {"StartsOn": "Knock", "Place": "BusStop"}), ("Step", {"StartsOn": "Knock", "Place": "DryCleaner", "Speaker": rival.BOSS}))
        told.happens("Knock")
        told.next_day()
        told.next_day()
        self.assertEqual(self.names(told), ["Step", "Stop"])

    def test_a_conversation_nobody_came_for_gives_the_next_one_its_turn(self):
        told = self.telling(("Signed", {"StartsOn": "Story.Met", "DaysLater": "2", "Standing": "Deal", "Place": "DryCleaner"}),
                            ("Angry", {"StartsOn": "Story.Met", "DaysLater": "2", "Standing": "Trouble"}), way="Deal")
        told.happens("Story.Met")
        for day in range(5):
            told.next_day(out=False)
        self.assertEqual(self.names(told), [])
        told.turn("Trouble")
        self.assertEqual(self.names(told), ["Angry"])

    def test_somebody_they_have_met_by_now_gets_the_other_opening(self):
        told = self.telling(("Hello", {"StartsOn": "Knock", "Place": "DryCleaner", "Unless": "Story.Met"}),
                            ("Again", {"StartsOn": "Knock", "Place": "DryCleaner", "OnlyIf": "Story.Met"}))
        told.happens("Knock")
        told.flags.add("Story.Met")
        told.next_day()
        self.assertEqual(self.names(told), ["Again"])

    def test_the_page_names_every_way(self):
        page = (story.ROOT / "docs/story/rival-script.md").read_text(encoding="utf-8")
        for way in rival.WAYS:
            self.assertTrue(re.search(rf"^\| `{way}` \|", page, re.M), way)


if __name__ == "__main__":
    unittest.main()
