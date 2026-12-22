"""Tests for Tools/measure-speed.py, on logs whose right answers are easy to work out by hand.

The stand-in for MangoHud writes a log the way the real one does. Its two formats are copied
from logs and source code of MangoHud 0.6.9 and 0.8.5.
"""

import os
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

TOOL = Path(__file__).resolve().parent.parent / "measure-speed.py"
PC = ("os,cpu,gpu,ram,kernel,driver,cpuscheduler\n"
      "CachyOS Linux,AMD Ryzen 7 3700X,AMD Radeon RX 6700 XT,65779284,7.1.2-1-cachyos,Mesa 26.3.1,powersave\n")
COLUMNS = ("fps,frametime,cpu_load,cpu_power,gpu_load,cpu_temp,gpu_temp,gpu_core_clock,gpu_mem_clock,"
           "gpu_vram_used,gpu_power,ram_used,swap_used,process_rss,cpu_mhz,elapsed")
OLDER_COLUMNS = ("fps,frametime,cpu_load,gpu_load,cpu_temp,gpu_temp,gpu_core_clock,gpu_mem_clock,gpu_vram_used,"
                 "gpu_power,ram_used,elapsed")


def log(frame_times, columns=COLUMNS, before="", between="", **values):
    """A log with these frame times in milliseconds. Everything else stays the same in every row."""
    values = {"gpu_load": 97, "gpu_vram_used": 4.5, "process_rss": 2.5, **values}
    rows, elapsed = [], 0
    for time in frame_times:
        elapsed += int(time * 1_000_000)
        row = {"fps": 1000 / time, "frametime": time, "elapsed": elapsed, **values}
        rows.append(",".join(str(row.get(column, 0)) for column in columns.split(",")))
    return before + PC + between + columns + "\n" + "\n".join(rows) + "\n"


class MeasureSpeedTest(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.folder = Path(folder.name)

    def measure(self, *arguments, **environment):
        done = subprocess.run([sys.executable, TOOL, *arguments], capture_output=True, text=True,
                              env={**os.environ, **environment})
        self.output = done.stdout + done.stderr
        return done.returncode

    def judge(self, text, *arguments):
        path = self.folder / "FeloniousActivity_2027-03-14_15-30-08.csv"
        path.write_text(text, encoding="utf-8")
        return self.measure(*arguments, path)

    def line(self, start):
        found = [line for line in self.output.splitlines() if start in line]
        self.assertEqual(len(found), 1, f"{start} in:\n{self.output}")
        return found[0]

    # Working out the numbers

    def test_a_fast_steady_minute_passes(self):
        self.assertEqual(self.judge(log([10] * 6000)), 0, self.output)
        self.assertIn("100 fps", self.line("Average"))
        self.assertIn("100 fps", self.line("Slowest"))

    def test_the_average_counts_time_not_frames(self):
        # 3,000 frames of 5 ms and 3,000 of 15 ms take 60 seconds: 100 a second, though most seconds feel faster.
        self.judge(log([5, 15] * 3000))
        self.assertIn("100 fps", self.line("Average"))

    def test_a_slow_average_fails(self):
        self.assertEqual(self.judge(log([14] * 4500)), 1)
        self.assertIn("✗", self.line("Average"))

    def test_one_slow_frame_in_a_hundred_shows_up_behind_a_good_average(self):
        self.assertEqual(self.judge(log(([8] * 98 + [25] * 2) * 80)), 1)
        self.assertIn("✓", self.line("Average"))
        self.assertIn("40 fps", self.line("Slowest"))
        self.assertIn("✗", self.line("Slowest"))

    def test_a_single_freeze_fails(self):
        self.assertEqual(self.judge(log([10] * 3000 + [250] + [10] * 3000)), 1)
        self.assertIn("250 ms", self.line("Freezes"))
        self.assertIn("✗", self.line("Freezes"))

    def test_too_much_memory_fails(self):
        self.assertEqual(self.judge(log([10] * 6000, gpu_vram_used=7.2)), 1)
        self.assertIn("7.2 GB", self.line("Video memory"))
        self.assertEqual(self.judge(log([10] * 6000, process_rss=5.1)), 1)
        self.assertIn("5.1 GB", self.line("Game's memory"))

    def test_memory_that_was_not_recorded_is_not_judged(self):
        self.assertEqual(self.judge(log([10] * 6000, gpu_vram_used=0, process_rss=0)), 0, self.output)
        self.assertNotIn("0.0 GB", self.output)

    def test_judges_a_deck_by_its_own_target(self):
        self.assertEqual(self.judge(log([25] * 2400), "--target", "Deck"), 0, self.output)
        self.assertEqual(self.judge(log([25] * 2400)), 1)

    # Saying what to look at

    def test_says_whether_the_graphics_card_or_the_processor_is_the_limit(self):
        self.judge(log([14] * 4500, gpu_load=97))
        self.assertIn("The graphics card", self.output)
        self.judge(log([14] * 4500, gpu_load=55))
        self.assertIn("The processor", self.output)

    def test_notices_a_frame_rate_limit_instead_of_calling_it_slow(self):
        self.assertEqual(self.judge(log([16.7, 16.6] * 1800, gpu_load=60)), 1)
        self.assertIn("limit", self.output)

    # Reading what MangoHud writes

    def test_reads_an_older_mangohuds_log(self):
        self.assertEqual(self.judge(log([10] * 6000, columns=OLDER_COLUMNS)), 0, self.output)
        self.assertIn("4.5 GB", self.line("Video memory"))

    def test_reads_a_log_with_version_lines(self):
        text = log([10] * 6000, before="v1\nv0.8.5\n---------------------SYSTEM INFO---------------------\n",
                   between="--------------------FRAME METRICS--------------------\n")
        self.assertEqual(self.judge(text), 0, self.output)
        self.assertIn("RX 6700 XT", self.output)

    def test_ignores_a_last_line_cut_short(self):
        self.assertEqual(self.judge(log([10] * 6000) + "99.8,10.0"), 0, self.output)
        whole = log([10] * 6001)
        self.assertEqual(self.judge(whole[:whole.rindex(",") + 1]), 0, self.output)     # cut right after the last comma

    def test_refuses_to_judge_a_few_seconds(self):
        self.assertEqual(self.judge(log([10] * 500)), 1)
        self.assertIn("5 seconds", self.output)

    def test_says_so_when_the_file_is_something_else(self):
        self.assertEqual(self.judge("Name,Price\nApples,2\n"), 2)
        self.assertIn("MangoHud", self.output)

    # Playing a build and recording it

    def build(self, records=True, minutes_of=10):
        """A packaged build, and a stand-in for MangoHud that plays it and records a minute."""
        game = self.folder / "0.1.0" / "Linux"
        game.mkdir(parents=True)
        (game / "FeloniousActivity.sh").write_text(f"#!/bin/sh\necho played > '{self.folder}/played'\n")
        (game / "FeloniousActivity.sh").chmod(0o755)
        (self.folder / "ready.csv").write_text(log([minutes_of] * (60_000 // minutes_of)), encoding="utf-8")
        programs = self.folder / "programs"
        programs.mkdir()
        (programs / "mangohud").write_text(
            "#!/usr/bin/env bash\n"
            'folder="$(sed -n "s/^output_folder=//p" "$MANGOHUD_CONFIGFILE")"\n'
            + (f'cp "{self.folder}/ready.csv" "$folder/FeloniousActivity_2027-03-14_15-30-08.csv"\n'
               'echo "0.1% Min FPS,1% Min FPS" > "$folder/FeloniousActivity_2027-03-14_15-30-08_summary.csv"\n'
               if records else "")
            + 'exec "$@"\n')
        (programs / "mangohud").chmod(0o755)
        return self.folder / "0.1.0", f"{programs}:{os.environ['PATH']}"

    def test_plays_a_build_and_judges_what_was_recorded(self):
        build, path = self.build()
        self.assertEqual(self.measure(build, PATH=path), 0, self.output)
        self.assertTrue((self.folder / "played").exists())
        self.assertIn("100 fps", self.line("Average"))
        self.assertEqual(len(list((build / "Speed").glob("*[0-9].csv"))), 1)

    def test_says_how_to_record_when_nothing_was(self):
        build, path = self.build(records=False)
        self.assertEqual(self.measure(build, PATH=path), 1)
        self.assertIn("Left Shift + F2", self.output)

    def test_says_how_to_get_mangohud(self):
        build, _ = self.build()
        self.assertEqual(self.measure(build, PATH=str(self.folder)), 2)
        self.assertIn("sudo pacman -S mangohud", self.output)

    def test_says_so_when_the_folder_holds_no_game(self):
        self.assertEqual(self.measure(self.folder), 2)
        self.assertIn(str(self.folder), self.output)


if __name__ == "__main__":
    unittest.main()
