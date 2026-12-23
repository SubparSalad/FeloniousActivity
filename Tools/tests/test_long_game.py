"""Tests for what the long game script says it wrote, with the playing itself left out."""

import contextlib
import importlib.util
import io
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

TOOLS = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(TOOLS))
spec = importlib.util.spec_from_file_location("long_game", TOOLS / "long-game.py")
long_game = importlib.util.module_from_spec(spec)
spec.loader.exec_module(long_game)


class WhatItWroteTest(unittest.TestCase):
    def test_it_does_not_say_it_wrote_a_report_that_is_not_there(self):
        """The report's words are written by hand and the script only fills in its tables, so it can't make the page."""
        players = [row["Player"] for row in long_game.read_rows("long-game-players.csv")]
        names = ["now", "same_games"] + [row["Try"] for row in long_game.read_rows("long-game-tries.csv")]
        played = ({}, {name: {player: {} for player in players} for name in names})
        with tempfile.TemporaryDirectory() as folder:
            pages = Path(folder) / "docs" / "balance"
            pages.mkdir(parents=True)
            said = io.StringIO()
            with mock.patch.multiple(long_game, REPO=Path(folder), NUMBERS=pages / "long-game.json", REPORT=pages / "long-game.md",
                                     run_everything=lambda *_: played), \
                 mock.patch.object(sys, "argv", ["long-game.py", "--binary", "none"]), \
                 contextlib.redirect_stdout(said), contextlib.redirect_stderr(said):
                long_game.main()
            self.assertTrue((pages / "long-game.json").is_file())
            self.assertFalse((pages / "long-game.md").exists())
        self.assertNotIn("and the tables in", said.getvalue())
        self.assertIn("long-game.md isn't there", said.getvalue())


if __name__ == "__main__":
    unittest.main()
