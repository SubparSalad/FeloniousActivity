"""Tests for the balance sweep's list of numbers, which the browser prototype's sliders use too."""

import csv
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

    def test_a_lever_with_a_slider_on_the_phone_page_sets_one_number(self):
        """One column of one table. In several rows, one for each set of rules, they all hold the same number."""
        sliders = [lever for lever in sweep.load_levers() if lever["slider"]]
        self.assertGreater(len(sliders), 0)
        for lever in sliders:
            with self.subTest(lever=lever["id"]):
                self.assertEqual((lever["change"], len(lever["columns"])), ("set", 1))
                self.assertNotIn("*", lever["rows"])
                with (sweep.REPO / lever["table"]).open(encoding="utf-8", newline="") as file:
                    held = {row["Name"]: float(row[lever["columns"][0]]) for row in csv.DictReader(file) if row["Name"] in lever["rows"]}
                self.assertEqual(sorted(held), sorted(lever["rows"]))
                self.assertEqual(len(set(held.values())), 1, held)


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
