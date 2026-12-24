"""Tests for Tools/story.py: a line about a plant problem that doesn't exist is named, whoever says it and wherever.

Run them from anywhere:  python3 -m unittest discover -s Tools/tests
"""

import unittest

from test_story import StoryWorkshop

BARKS = "Story/DT_Barks.csv"


class MadeUpPlantProblem(StoryWorkshop):
    def say(self, speaker, situation, channel):
        """Adds a copy of the first line with this speaker, situation and channel, in place of the last one added."""
        self.edit(BARKS, lambda rows: [*(row for row in rows if row["Name"] != "Made_Up_01"), {**rows[0], "Name": "Made_Up_01", "Speaker": speaker, "Situation": situation, "Channel": channel}])

    def test_it_is_named_on_any_channel_and_from_any_speaker(self):
        for speaker, situation, channel in (("Player", "Trouble_Aphids", "Text"),          # wrong channel
                                            ("Plumber", "Trouble_Aphids", "Thought"),      # wrong speaker
                                            ("Lenny", "Advice_Aphids", "Text"),
                                            ("Narrator", "Summary_Trouble_Aphids", "Thought")):
            with self.subTest(speaker=speaker, situation=situation, channel=channel):
                self.say(speaker, situation, channel)
                self.assert_says("Data/Story/DT_Barks.csv:", "Row Made_Up_01", f"{situation} names no row of DT_GrowProblems", count=1)


if __name__ == "__main__":
    unittest.main()
