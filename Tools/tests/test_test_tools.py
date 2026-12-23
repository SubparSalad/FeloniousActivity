"""Tests for Tools/test-tools.py, the script that runs these tests, on a small folder of tests of its own.

Run them from anywhere:  python3 -m unittest discover -s Tools/tests
"""

import os
import shutil
import signal
import subprocess
import sys
import tempfile
import time
import unittest
from pathlib import Path

TOOLS = Path(__file__).resolve().parent.parent

PASSES = "import unittest\n\nclass A(unittest.TestCase):\n    def test_fine(self):\n        self.assertTrue(True)\n"
SKIPS = ("import unittest\n\nclass B(unittest.TestCase):\n    def test_needs_the_fonts(self):\n"
         "        self.skipTest(\"the fonts aren't downloaded\")\n")
SLEEPS = "import time, unittest\n\nclass C(unittest.TestCase):\n    def test_slow(self):\n        time.sleep(60)\n"


class TestToolsTest(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = Path(folder.name)
        (self.root / "Tools/tests").mkdir(parents=True)
        shutil.copy(TOOLS / "test-tools.py", self.root / "Tools/test-tools.py")

    def write(self, name, text):
        (self.root / "Tools/tests" / name).write_text(text, encoding="utf-8")

    def run_tests(self):
        done = subprocess.run([sys.executable, "Tools/test-tools.py"], cwd=self.root, capture_output=True, text=True)
        return done.returncode, done.stdout + done.stderr

    def test_tests_that_pass_are_all_counted(self):
        self.write("test_a.py", PASSES)
        code, output = self.run_tests()
        self.assertEqual(code, 0, output)
        self.assertIn("All 1 tests", output)
        self.assertNotIn("skipped", output)

    def test_a_skipped_test_is_not_called_passed(self):
        self.write("test_a.py", PASSES)
        self.write("test_b.py", SKIPS)
        code, output = self.run_tests()
        self.assertEqual(code, 0, output)
        self.assertNotIn("All 2 tests", output)
        self.assertIn("1 test passed", output)
        self.assertIn("1 was skipped", output)
        self.assertIn("the fonts aren't downloaded", output)
        self.assertIn("test_needs_the_fonts", output)

    def workers(self):
        """The processes still running this folder's copy of the script."""
        found = []
        for entry in Path("/proc").iterdir():
            if entry.name.isdigit():
                try:
                    working_in = os.readlink(entry / "cwd")
                    command = (entry / "cmdline").read_bytes()
                except OSError:
                    continue
                if working_in == str(self.root.resolve()) and b"test-tools.py" in command:
                    found.append(int(entry.name))
        return found

    @unittest.skipUnless(Path("/proc/self/cwd").exists(), "needs Linux's /proc to find the processes")
    def test_its_workers_stop_when_the_runner_is_killed(self):
        self.write("test_c.py", SLEEPS)
        runner = subprocess.Popen([sys.executable, "Tools/test-tools.py"], cwd=self.root, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        self.addCleanup(lambda: [os.kill(worker, signal.SIGKILL) for worker in self.workers()])
        deadline = time.monotonic() + 20
        while len(self.workers()) < 2 and time.monotonic() < deadline:    # the runner and at least one worker
            time.sleep(0.1)
        self.assertGreaterEqual(len(self.workers()), 2, "the workers never started")
        runner.kill()
        runner.wait()
        deadline = time.monotonic() + 10
        while self.workers() and time.monotonic() < deadline:
            time.sleep(0.1)
        self.assertEqual(self.workers(), [], "workers were left running after their runner was killed")


if __name__ == "__main__":
    unittest.main()
