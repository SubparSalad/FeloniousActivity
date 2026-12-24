"""The gear catalogue's one rule of its own in Tools/check-data.py."""

import importlib
import sys
import unittest
from pathlib import Path
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
check_data = importlib.import_module("check-data")


class GearCatalog(unittest.TestCase):
    def test_an_item_the_game_already_has_is_reported(self):
        with mock.patch.object(check_data, "problems", []), mock.patch.object(check_data, "tables_read", {}):
            check_data.check_gear_catalog({"Lamp_GC75": {}, "Tent_4x4": {}}, {"Lamp_GC75": {}})
            found = [str(problem) for problem in check_data.problems]
        self.assertEqual(len(found), 1)
        self.assertIn("Lamp_GC75", found[0])


if __name__ == "__main__":
    unittest.main()
