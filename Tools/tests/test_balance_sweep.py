"""Tests for the balance sweep's list of numbers, which the browser prototype's sliders use too."""

import importlib.util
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


if __name__ == "__main__":
    unittest.main()
