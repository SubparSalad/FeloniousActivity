"""Tests that the scripts which build a program and then play it many times can be stopped.

Ctrl-C, a closed terminal window and `kill` have to end everything the script started, and leave
nothing behind in the folder for scratch files. A stand-in compiler and a stand-in program are used,
so nothing is really built or played: the tests only watch what is started and what is still running.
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

# The stand-in compiler. Asked for its version, it gives one. Asked to build one part (-c), it notes
# that it started and, while the file "slow-compiler" exists, takes half a minute over it. Asked to
# put the parts together, it puts the stand-in program in their place.
COMPILER = """#!/bin/sh
if [ "$1" = "--version" ]; then echo "stand-in compiler 1.0"; exit 0; fi
out=""
part=""
while [ $# -gt 0 ]; do
  case "$1" in
    -o) out="$2"; shift ;;
    -c) part=yes ;;
  esac
  shift
done
if [ -n "$part" ]; then
  echo $$ >> "$STAND_IN/compilers"
  if [ -e "$STAND_IN/slow-compiler" ]; then exec sleep 30; fi
  : > "$out"
else
  cp "$STAND_IN/game" "$out"
fi
"""

# The stand-in program: it notes that it started, and doesn't finish by itself.
GAME = """#!/bin/sh
echo $$ >> "$STAND_IN/games"
exec sleep 30
"""

# Started in the background by a script, a program ignores Ctrl-C from then on, and so does everything
# it starts. The tests may be run that way, so each script is started as a terminal starts one.
AS_A_TERMINAL_DOES = "import os, signal, sys\nsignal.signal(signal.SIGINT, signal.SIG_DFL)\nos.execvp(sys.argv[1], sys.argv[1:])"


def state(pid):
    """One letter for what the program is doing, or None when it is gone."""
    try:
        return Path(f"/proc/{pid}/stat").read_text().rsplit(")", 1)[1].split()[0]
    except (FileNotFoundError, ProcessLookupError):
        return None


def running(pid):
    """A program that ended and wasn't collected yet (Z) is not running."""
    return state(pid) not in (None, "Z")


def children(parent):
    found = []
    for entry in Path("/proc").iterdir():
        if entry.name.isdigit():
            try:
                after_name = (entry / "stat").read_text().rsplit(")", 1)[1].split()
            except (FileNotFoundError, ProcessLookupError):
                continue
            if int(after_name[1]) == parent:
                found.append(int(entry.name))
    return found


class StandIns(unittest.TestCase):
    """A stand-in compiler and program, a folder for scratch files that starts empty, and a script started in it."""

    def setUp(self):
        self.folder = Path(tempfile.mkdtemp(prefix="stopping-"))
        self.addCleanup(shutil.rmtree, self.folder, ignore_errors=True)
        self.scratch = self.folder / "tmp"
        self.scratch.mkdir()
        for name, text in (("compiler", COMPILER), ("game", GAME)):
            (self.folder / name).write_text(text, encoding="utf-8")
            (self.folder / name).chmod(0o755)
        self.environment = dict(os.environ, CXX=str(self.folder / "compiler"), STAND_IN=str(self.folder), TMPDIR=str(self.scratch))
        # No screen for these runs: replay-session.sh opens its page on a desktop, and the page is deleted with the test.
        for screen in ("DISPLAY", "WAYLAND_DISPLAY"):
            self.environment.pop(screen, None)
        self.script = None

    def start(self, *command):
        self.said = (self.folder / "said").open("w+", encoding="utf-8")
        self.script = subprocess.Popen([sys.executable, "-c", AS_A_TERMINAL_DOES, *map(str, command)], env=self.environment,
                                       stdout=self.said, stderr=subprocess.STDOUT, start_new_session=True)
        self.addCleanup(self.end)

    def end(self):
        """Whatever a failed test left running is ended, so that no test leaves half-minute sleepers behind."""
        for pid in self.noted("compilers") + self.noted("games"):
            if running(pid):
                os.kill(pid, signal.SIGKILL)
        try:
            os.killpg(self.script.pid, signal.SIGKILL)
        except ProcessLookupError:
            pass
        self.script.wait()
        self.said.close()

    def noted(self, name):
        path = self.folder / name
        return [int(line) for line in path.read_text(encoding="utf-8").split()] if path.is_file() else []

    def what_it_said(self):
        self.said.flush()
        return (self.folder / "said").read_text(encoding="utf-8")

    def wait_for(self, name, seconds=60):
        """Waits until the first compiler or game has started."""
        deadline = time.monotonic() + seconds
        while not self.noted(name):
            if self.script.poll() is not None or time.monotonic() > deadline:
                self.fail(f"none of the {name} started:\n{self.what_it_said()}")
            time.sleep(0.05)
        time.sleep(0.3)     # the others that start side by side with it get a moment as well

    def press_ctrl_c(self):
        """Ctrl-C goes to everything started from the terminal, not to the script alone."""
        os.killpg(self.script.pid, signal.SIGINT)

    def close_the_terminal(self):
        os.killpg(self.script.pid, signal.SIGHUP)

    def the_python_part(self):
        found = [pid for pid in children(self.script.pid) if "python" in Path(f"/proc/{pid}/comm").read_text()]
        self.assertEqual(len(found), 1, self.what_it_said())
        return found[0]

    def assert_it_ends(self, seconds=10):
        try:
            return self.script.wait(timeout=seconds)
        except subprocess.TimeoutExpired:
            self.fail(f"the script was still running {seconds} seconds after it was told to stop:\n{self.what_it_said()}")

    def assert_nothing_runs_on(self, seconds=3):
        deadline = time.monotonic() + seconds
        started = self.noted("compilers") + self.noted("games")
        while [pid for pid in started if running(pid)] and time.monotonic() < deadline:
            time.sleep(0.05)
        left = {name: [pid for pid in self.noted(name) if running(pid)] for name in ("compilers", "games")}
        self.assertEqual(left, {"compilers": [], "games": []}, "these were still running after the script had ended")

    def assert_nothing_is_left_behind(self):
        self.assertEqual(sorted(path.name for path in self.scratch.iterdir()), [], "left behind in the folder for scratch files")


class StoppedWhileBuildingTest(StandIns):
    def build_and_press_ctrl_c(self, script, *options):
        (self.folder / "slow-compiler").touch()
        self.start("bash", TOOLS / script, *options)
        self.wait_for("compilers")
        self.press_ctrl_c()
        self.assert_it_ends()
        self.assert_nothing_runs_on()
        self.assert_nothing_is_left_behind()

    def test_ctrl_c_stops_the_compilers_of_the_balance_sweep(self):
        self.build_and_press_ctrl_c("balance-sweep.sh", "--no-pairs")

    def test_ctrl_c_stops_the_compilers_of_the_long_game(self):
        self.build_and_press_ctrl_c("long-game.sh", "--quick")

    def test_ctrl_c_stops_the_compilers_of_the_session_replay(self):
        self.build_and_press_ctrl_c("replay-session.sh", "--example", "casual")


class StoppedWhilePlayingTest(StandIns):
    SWEEP = ("bash", TOOLS / "balance-sweep.sh", "--no-pairs")
    LONG_GAME = ("bash", TOOLS / "long-game.sh")

    def play(self, command):
        self.start(*command)
        self.wait_for("games")

    def assert_stopped_cleanly(self):
        code = self.assert_it_ends()
        said = self.what_it_said()
        self.assertNotEqual(code, 0, said)
        self.assertNotIn("Traceback", said)
        self.assertIn("stopped", said.lower())
        self.assert_nothing_runs_on()
        self.assert_nothing_is_left_behind()

    def test_ctrl_c_stops_the_balance_sweep(self):
        """It used to play on: only the weeks being played were stopped, and the hundreds still waiting were played anyway."""
        self.play(self.SWEEP)
        self.press_ctrl_c()
        self.assert_stopped_cleanly()

    def test_ctrl_c_stops_the_long_game(self):
        self.play(self.LONG_GAME)
        self.press_ctrl_c()
        self.assert_stopped_cleanly()

    def test_closing_the_terminal_leaves_no_copies_of_the_tables_behind(self):
        """Every setting is played on a scratch copy of Data/, and those used to stay in /tmp."""
        self.play(self.SWEEP)
        self.assertNotEqual([path.name for path in self.scratch.rglob("DT_GameRules.csv")], [], "the test expects scratch copies of the tables")
        self.close_the_terminal()
        self.assert_it_ends()
        self.assert_nothing_runs_on()
        self.assert_nothing_is_left_behind()

    def test_closing_the_terminal_stops_the_long_game(self):
        self.play(self.LONG_GAME)
        self.close_the_terminal()
        self.assert_it_ends()
        self.assert_nothing_runs_on()
        self.assert_nothing_is_left_behind()

    def test_kill_stops_the_weeks_being_played_too(self):
        """`kill` reaches the Python part alone. The weeks it was playing have to end with it."""
        for command in (self.SWEEP, self.LONG_GAME):
            with self.subTest(script=command[1].name):
                self.play(command)
                os.kill(self.the_python_part(), signal.SIGTERM)
                self.assert_stopped_cleanly()
                (self.folder / "games").unlink()

    def test_killed_outright_its_copies_of_the_tables_still_go(self):
        """Nothing can tidy up after `kill -9` or a machine out of memory, so the copies live in the build's own folder, which the script removes."""
        self.play(self.SWEEP)
        os.kill(self.the_python_part(), signal.SIGKILL)
        self.assertNotEqual(self.assert_it_ends(), 0)
        self.assert_nothing_is_left_behind()


if __name__ == "__main__":
    unittest.main()
