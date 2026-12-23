"""Tests for where the session replay puts its pages and its example log.

The replay itself is a stand-in that notes what it was asked for, so nothing is built or played.
"""

import shutil
import subprocess
import unittest

from test_stopping import TOOLS, StandIns

# The stand-in replay: it notes what it was asked, and writes the example's log when asked for one.
REPLAY = """#!/bin/sh
echo "$@" >> "$STAND_IN/asked"
if [ "$1" = "--example" ]; then echo "an example log" > "$3"; fi
"""


class SessionReplayTest(StandIns):
    def setUp(self):
        super().setUp()
        (self.folder / "game").write_text(REPLAY, encoding="utf-8")
        # A repository of its own, so that what the script keeps in Saved/ doesn't land in the real one.
        self.repo = self.folder / "repo"
        (self.repo / "Tools").mkdir(parents=True)
        shutil.copy(TOOLS / "replay-session.sh", self.repo / "Tools")
        subprocess.run(["git", "init", "-q", str(self.repo)], check=True)
        self.logs = self.folder / "logs"
        self.logs.mkdir()

    def replay(self, *options):
        done = subprocess.run(["bash", str(self.repo / "Tools" / "replay-session.sh"), *options], cwd=self.logs, env=self.environment,
                              capture_output=True, text=True)
        self.assertEqual(done.returncode, 0, done.stdout + done.stderr)
        return [line.split() for line in (self.folder / "asked").read_text(encoding="utf-8").splitlines()]

    def test_logs_that_share_a_name_keep_a_page_each(self):
        """F1.log and F1 used to get the same page, so the second tester's walk replaced the first one's."""
        names = ["F1.log", "F1.txt", "F1", "F1.log"]
        for name in names:
            (self.logs / name).write_text("a log\n", encoding="utf-8")
        pages = [asked[1] for asked in self.replay("--walk", *names) if asked[0] == "--walk"]
        self.assertEqual(len(pages), len(names))
        self.assertEqual(len(set(pages)), len(names), pages)
        self.assertEqual(pages[0], str(self.logs / "F1.walk.html"))

    def test_sandbox_runs_at_two_paces_are_reported_apart(self):
        """Both said Rent=200, so one heading, the first log's, stood over the phone run and the PC run."""
        build = self.repo / "Tools" / "prototype" / "build"
        build.mkdir(parents=True)
        (self.repo / "Tools" / "playtest").mkdir()
        (self.repo / "Tools" / "prototype" / "web").mkdir()
        (self.repo / "Tools" / "prototype" / "web" / "plant.js").write_text("", encoding="utf-8")
        (build / "changed-tables.py").write_text("import pathlib, sys\npathlib.Path(sys.argv[1], 'Data').mkdir(parents=True)\n", encoding="utf-8")
        logs = {"phone.log": "# numbers Rent=200\n# At phone pace\nfelonious-session 2 rules=Phone seed=7\n",
                "pc.log": "# numbers Rent=200\nfelonious-session 2 rules=GrowersCut seed=7\n"}
        for name, text in logs.items():
            (self.logs / name).write_text(text, encoding="utf-8")
        self.assertEqual(self.replay(*logs), [["phone.log"], ["pc.log"]])

    def test_the_example_report_names_a_log_that_is_still_there(self):
        """It named a file in the build's scratch folder, which is removed when the script ends."""
        asked = self.replay("--example", "casual")
        self.assertEqual(asked[0][:2], ["--example", "casual"])
        log = asked[0][2]
        self.assertEqual(asked[1], [log])
        self.assertEqual(log, str(self.repo / "Saved" / "Playtest" / "examples" / "casual.log"))
        self.assertEqual((self.repo / "Saved" / "Playtest" / "examples" / "casual.log").read_text(encoding="utf-8"), "an example log\n")

    def test_the_example_walk_goes_beside_the_example_log(self):
        pages = [asked[1] for asked in self.replay("--walk", "--example", "casual") if asked[0] == "--walk"]
        self.assertEqual(pages, [str(self.repo / "Saved" / "Playtest" / "examples" / "casual.walk.html")])


if __name__ == "__main__":
    unittest.main()
