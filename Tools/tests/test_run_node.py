"""Tests for Tools/prototype/build/run-node.sh, which runs the browser game's tests in Node.

A test once printed that everything passed and then never ended, so GitHub's check waited a quarter of an
hour and was cancelled. A stand-in for Node is used, so nothing is really played.
"""

import os
import re
import subprocess
import tempfile
import time
import unittest
from pathlib import Path

TOOLS = Path(__file__).resolve().parent.parent
RUN_NODE = TOOLS / "prototype" / "build" / "run-node.sh"


class RunNode(unittest.TestCase):
    def run_node(self, stand_in, *words, limit="20"):
        """Runs a stand-in for Node the way test-prototype.sh runs the real one."""
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        node = Path(folder.name) / "node"
        node.write_text("#!/bin/sh\n" + stand_in + "\n", encoding="utf-8")
        node.chmod(0o755)
        return subprocess.run(["bash", "-c", 'source "$1"; shift; run_node "$@"', "bash", RUN_NODE, *words], capture_output=True, text=True,
                              timeout=60, env={**os.environ, "NODE": str(node), "NODE_LIMIT": limit})

    def test_a_program_that_never_ends_is_stopped_and_named(self):
        started = time.monotonic()
        # Deaf to being asked to stop, as a Node that hangs is.
        result = self.run_node("trap '' TERM; echo '  ✓ all of it passed'; while :; do sleep 0.1; done", "goals.test.mjs", "web", limit="1")
        self.assertLess(time.monotonic() - started, 30)
        self.assertNotEqual(result.returncode, 0, "a test that hangs may never count as passed")
        self.assertIn("goals.test.mjs", result.stderr)
        self.assertIn("didn't end", result.stderr)

    def test_the_answer_and_the_words_are_passed_on(self):
        for answer in (0, 1, 2):
            with self.subTest(answer=answer):
                result = self.run_node(f'echo "$@"; exit {answer}', "robot.mjs", "play", "a folder")
                self.assertEqual(result.returncode, answer)
                self.assertTrue(result.stdout.endswith("robot.mjs play a folder\n"), result.stdout)
                self.assertEqual(result.stderr, "")

    def test_the_two_compilers_that_can_hang_node_are_off(self):
        words = self.run_node('echo "$@"', "goals.test.mjs").stdout.split()
        self.assertEqual(words, ["--no-maglev", "--no-concurrent-sparkplug", "goals.test.mjs"])

    def test_every_node_in_the_browser_check_is_started_this_way(self):
        script = (TOOLS / "test-prototype.sh").read_text(encoding="utf-8")
        self.assertGreater(len(re.findall(r"^\s*run_node ", script, re.M)), 5)
        self.assertEqual(re.findall(r'^.*"\$NODE".*$', script, re.M), [], "start Node with run_node, so a hang is stopped")


if __name__ == "__main__":
    unittest.main()
