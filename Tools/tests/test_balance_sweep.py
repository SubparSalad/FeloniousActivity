"""Tests for the balance sweep's list of numbers, which the browser prototype's sliders use too."""

import importlib.util
import subprocess
import sys
import unittest
from pathlib import Path

TOOL = Path(__file__).resolve().parent.parent / "balance-sweep.py"
spec = importlib.util.spec_from_file_location("balance_sweep", TOOL)
sweep = importlib.util.module_from_spec(spec)
spec.loader.exec_module(sweep)


class LeversTest(unittest.TestCase):
    def test_an_hour_reads_the_way_the_report_writes_a_time(self):
        lever = {"format": "hour"}
        self.assertEqual([sweep.format_value(lever, hour) for hour in (0, 11, 12, 18)], ["12 a.m.", "11 a.m.", "12 p.m.", "6 p.m."])

    def test_a_lever_with_a_slider_on_the_phone_page_sets_one_cell(self):
        sliders = [lever for lever in sweep.load_levers() if lever["slider"]]
        self.assertGreater(len(sliders), 0)
        for lever in sliders:
            with self.subTest(lever=lever["id"]):
                self.assertEqual((lever["change"], len(lever["rows"]), len(lever["columns"])), ("set", 1, 1))
                self.assertNotEqual(lever["rows"], ["*"])


class TryTest(unittest.TestCase):
    def try_it(self, value):
        lever = sweep.load_levers()[0]["id"]
        return subprocess.run([sys.executable, str(TOOL), "--binary", "no-such-program", "--try", f"{lever}={value}"], capture_output=True, text=True)

    def test_a_value_that_is_not_a_number_is_refused_in_plain_words(self):
        for value in ("abc", "", "2,5", "nan", "inf", "-inf", "1e999"):
            with self.subTest(value=value):
                done = self.try_it(value)
                self.assertEqual(done.returncode, 1, done.stderr)
                self.assertNotIn("Traceback", done.stderr)
                self.assertIn("isn't a number", done.stderr)


if __name__ == "__main__":
    unittest.main()
