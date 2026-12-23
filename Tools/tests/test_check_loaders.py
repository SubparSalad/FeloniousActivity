"""The guard that loads the tables with the game's own loaders (Tools/check-loaders.py) keeps up with them.

Run them from anywhere:  python3 -m unittest discover -s Tools/tests
"""

import re
import unittest
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent.parent
# Its checks are expectations of the tests, not refusals by the game, and check-data.py holds DT_RunCard to its bounds.
NOT_LOADERS = {"RunEndData.h"}


class EveryLoader(unittest.TestCase):
    def test_each_one_is_in_the_program(self):
        program = (REPO / "Tools/check-loaders.py").read_text(encoding="utf-8")
        included = set(re.findall(r'#include "(\w+Data\.h)"', program))
        written = {path.name for path in (REPO / "Plugins/FeloniousSim/Tests").glob("*Data.h")}
        self.assertEqual(sorted(written - included - NOT_LOADERS), [], "add these to PROGRAM in Tools/check-loaders.py, and call their loaders")
