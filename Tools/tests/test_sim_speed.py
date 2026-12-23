"""Tests for Tools/sim-speed.py, with a stand-in for the benchmark program, and for the
counter that the real program counts with (Tools/speed/StepCounter.cpp)."""

import csv
import json
import os
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent.parent
TOOL = ROOT / "Tools/sim-speed.py"
SPEED = ROOT / "Tools/speed"
COLUMNS = ["Name", "Plays", "Size", "Days", "Work", "Busiest", "Did", "About"]
SELLING = {"work": 100_000_000, "busiest": 2_000_000, "did": 2000, "what": "sales", "hours": 672, "ms": 40.0, "slowest": 0.9}
CREW = {"work": 350_000, "busiest": 3_500, "did": 200, "what": "shifts", "hours": 672, "ms": 0.2, "slowest": 0.01}

# Answers from a file, the way the real program answers from the simulation.
STAND_IN = """#!{python}
import json, pathlib, sys
answers = json.loads(pathlib.Path({answers!r}).read_text())
if sys.argv[1] == "list":
    print("\\n".join(sorted({{key.split()[0] for key in answers}})))
elif " ".join(sys.argv[1:]) in answers:
    print(json.dumps(answers[" ".join(sys.argv[1:])]))
else:
    sys.exit("the closet caught fire")
"""


class SimSpeedTest(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.folder = Path(folder.name)
        self.table = self.folder / "simulation.csv"
        self.program = self.folder / "sim-speed"
        self.program.write_text(STAND_IN.format(python=sys.executable, answers=str(self.folder / "answers.json")), encoding="utf-8")
        self.program.chmod(0o755)
        self.recorded(["Town", "Selling", 600, 28, 100_000_000, 2_000_000, 2000, "The whole town"],
                      ["Crew", "Crew", 12, 28, 350_000, 3_500, 200, "Everyone on shift"])

    def recorded(self, *rows):
        with self.table.open("w", encoding="utf-8", newline="") as file:
            csv.writer(file, lineterminator="\n").writerows([COLUMNS, *rows])

    def run_tool(self, *arguments, selling=None, crew=None, answers=None):
        if answers is None:
            answers = {"Selling 600 28": {**SELLING, **(selling or {})}, "Crew 12 28": {**CREW, **(crew or {})}}
        (self.folder / "answers.json").write_text(json.dumps(answers), encoding="utf-8")
        done = subprocess.run([sys.executable, TOOL, "--program", self.program, "--table", self.table, *arguments],
                              capture_output=True, text=True)
        self.output = done.stdout + done.stderr
        self.assertNotIn("Traceback", self.output)
        return done.returncode

    def line(self, start):
        found = [line for line in self.output.splitlines() if start in line]
        self.assertEqual(len(found), 1, f"{start} in:\n{self.output}")
        return found[0]

    # Comparing with the recorded numbers

    def test_the_same_work_passes(self):
        self.assertEqual(self.run_tool(), 0, self.output)
        self.assertIn("✓", self.line("Town"))
        self.assertIn("✓", self.line("Crew"))

    def test_much_more_work_fails_and_says_how_much(self):
        self.assertEqual(self.run_tool(selling={"work": 160_000_000}), 1)
        self.assertIn("1.6 times", self.line("✗ Town"))
        self.assertIn("✓", self.line("Crew"))
        self.assertIn("--record", self.output)

    def test_a_little_more_work_passes(self):
        self.assertEqual(self.run_tool(selling={"work": 140_000_000, "busiest": 2_800_000}), 0, self.output)

    def test_one_slow_hour_fails_though_the_whole_run_is_as_quick_as_ever(self):
        self.assertEqual(self.run_tool(selling={"busiest": 5_000_000}), 1)
        self.assertIn("busiest hour", self.line("✗ Town"))
        self.assertIn("2.5 times", self.line("✗ Town"))

    def test_an_hour_too_short_to_notice_never_fails(self):
        self.assertEqual(self.run_tool(crew={"busiest": 20_000}), 0, self.output)

    def test_a_benchmark_that_stops_doing_its_job_fails(self):
        self.assertEqual(self.run_tool(selling={"did": 3, "work": 60_000_000}), 1)
        self.assertIn("3 sales", self.line("✗ Town"))
        self.assertIn("2,000", self.line("✗ Town"))

    def test_much_less_work_passes_and_asks_for_new_numbers(self):
        self.assertEqual(self.run_tool(selling={"work": 30_000_000}), 0, self.output)
        self.assertIn("--record", self.output)

    def test_a_row_without_numbers_yet_fails(self):
        self.recorded(["Town", "Selling", 600, 28, 0, 0, 0, ""], ["Crew", "Crew", 12, 28, 350_000, 3_500, 200, ""])
        self.assertEqual(self.run_tool(), 1)
        self.assertIn("--record", self.line("✗ Town"))

    def test_a_benchmark_without_a_row_fails(self):
        self.recorded(["Town", "Selling", 600, 28, 100_000_000, 2_000_000, 2000, ""])
        self.assertEqual(self.run_tool(), 1)
        self.assertIn("Crew", self.line("✗"))

    def test_a_crash_fails_with_its_message(self):
        self.assertEqual(self.run_tool(answers={"Selling 600 28": SELLING, "Crew 99 28": CREW}), 1)
        self.assertIn("✗ Crew", self.output)
        self.assertIn("the closet caught fire", self.output)

    # Playing some of them

    def test_only_the_named_rows_are_played(self):
        self.assertEqual(self.run_tool("Crew", selling={"work": 900_000_000}), 0, self.output)
        self.assertNotIn("Town", self.output)

    def test_a_name_that_is_not_in_the_table_is_an_error(self):
        self.assertEqual(self.run_tool("Twon"), 2)
        self.assertIn("Town", self.output)

    # New numbers

    def test_record_writes_the_new_numbers_and_leaves_the_rest_alone(self):
        self.assertEqual(self.run_tool("--record", selling={"work": 160_000_000, "busiest": 3_000_000, "did": 2100}), 0, self.output)
        self.assertIn("1.6 times", self.output)
        with self.table.open(encoding="utf-8", newline="") as file:
            rows = list(csv.reader(file))
        self.assertEqual(rows, [COLUMNS, ["Town", "Selling", "600", "28", "160000000", "3000000", "2100", "The whole town"],
                                ["Crew", "Crew", "12", "28", "350000", "3500", "200", "Everyone on shift"]])
        self.assertEqual(self.run_tool(selling={"work": 160_000_000, "busiest": 3_000_000, "did": 2100}), 0, self.output)

    def test_record_changes_only_the_named_rows(self):
        self.run_tool("--record", "Crew", selling={"work": 160_000_000}, crew={"work": 400_000})
        text = self.table.read_text(encoding="utf-8")
        self.assertIn("100000000", text)
        self.assertIn("400000", text)

    def test_record_leaves_the_table_alone_after_a_crash(self):
        before = self.table.read_text(encoding="utf-8")
        self.assertEqual(self.run_tool("--record", answers={"Selling 600 28": {**SELLING, "work": 1}, "Crew 99 28": CREW}), 1)
        self.assertEqual(self.table.read_text(encoding="utf-8"), before)

    # Real time

    def test_time_shows_milliseconds_and_never_judges(self):
        self.assertEqual(self.run_tool("--time", selling={"work": 0, "did": 0, "ms": 43.2, "slowest": 1.25}), 0, self.output)
        self.assertIn("43.2", self.line("Town"))
        self.assertIn("1.25", self.line("Town"))
        self.assertNotIn("✗", self.output)


@unittest.skipUnless(shutil.which("g++"), "needs g++")
class StepCounterTest(unittest.TestCase):
    MODEL = """
        #include <cstring>
        #include <vector>
        int Busy(int Times) { int Sum = 0; for (int I = 0; I < Times; ++I) { if (I % 3 != 1) { Sum += I; } } return Sum; }
        void Ask(int Times) { for (int I = 0; I < Times; ++I) { delete new int(I); } }
        void Move(char* To, const char* From, unsigned long Size) { std::memcpy(To, From, Size); }
        void Grow(std::vector<unsigned char>& Bytes, const unsigned char* From, int Times)
        {
            for (int I = 0; I < Times; ++I) { Bytes.insert(Bytes.end(), From, From + 100); }
        }
    """
    PROGRAM = """
        #include "StepCounter.h"
        #include <cstdio>
        #include <vector>
        int Busy(int Times); void Ask(int Times); void Move(char* To, const char* From, unsigned long Size);
        void Grow(std::vector<unsigned char>& Bytes, const unsigned char* From, int Times);
        static void Print(const SimSpeed::FTally& Tally)
        {
            std::printf("%llu %llu %llu\\n", (unsigned long long)Tally.Steps, (unsigned long long)Tally.Allocations, (unsigned long long)Tally.BytesMoved);
        }
        int main()
        {
            using namespace SimSpeed;
            StartCounting(); Busy(1000); Print(StopCounting());
            Busy(1000); // nobody is counting
            StartCounting(); Busy(4000); Print(StopCounting());
            StartCounting(); Ask(70); Print(StopCounting());
            std::vector<char> From(100000), To(100000);
            StartCounting(); Move(To.data(), From.data(), 64000); Print(StopCounting());
            const std::vector<unsigned char> Page(100);
            std::vector<unsigned char> Bytes;
            StartCounting(); Grow(Bytes, Page.data(), 1000); Print(StopCounting());
        }
    """

    @classmethod
    def setUpClass(cls):
        with tempfile.TemporaryDirectory() as name:
            folder = Path(name)
            (folder / "Model.cpp").write_text(cls.MODEL, encoding="utf-8")
            (folder / "Program.cpp").write_text(cls.PROGRAM, encoding="utf-8")
            flags = subprocess.run(["bash", ROOT / "Tools/sim-speed.sh", "--flags"], capture_output=True, text=True, check=True).stdout.split("\n")
            counted, link = flags[0].split(), flags[1].split()
            subprocess.run(["g++", *counted, "-c", "Model.cpp"], cwd=folder, check=True)
            subprocess.run(["g++", "-std=c++20", "-DSIM_SPEED_COUNTS", "-I", SPEED, "Program.cpp", SPEED / "StepCounter.cpp", "Model.o", *link, "-o", "program"],
                           cwd=folder, check=True)
            lines = subprocess.run([folder / "program"], capture_output=True, text=True, check=True).stdout.splitlines()
        cls.short, cls.long, cls.asking, cls.moving, cls.growing = [[int(number) for number in line.split()] for line in lines]

    def test_it_counts_steps_and_only_while_it_is_told_to(self):
        self.assertGreater(self.short[0], 1000)
        self.assertAlmostEqual(self.long[0] / self.short[0], 4, delta=0.05)
        self.assertEqual(self.short[1:], [0, 0])

    def test_it_counts_memory_asked_for_and_moved(self):
        self.assertEqual(self.asking[1], 70)
        self.assertEqual(self.moving[2], 64000)

    def test_a_growing_list_of_bytes_costs_moves_and_not_a_step_for_every_byte(self):
        # From g++ 15 on, the C++ library moves these one at a time. Before, it asked for all of them at once.
        self.assertLess(self.growing[0], 60_000)
        self.assertGreater(self.growing[2], 100_000)


if __name__ == "__main__":
    unittest.main()
