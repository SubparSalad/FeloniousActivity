"""Tests for two ways a broken table used to pass Tools/check-data.py: an emptied planning table, and a custody row
put off to "Later", which the game's custody loader can't read.

Run them from anywhere:  python3 -m unittest discover -s Tools/tests
"""

import shutil
import unittest

from test_check_data import REPO, Workshop

PLANNING = ["docs/level/studio-layout.csv", "Tools/prototype/names.csv", "Tools/playtest/targets.csv"]
# The custody tables whose Release column the game's loader reads (Plugins/FeloniousSim/Tests/CustodyData.h), and a row of each.
LOADED = {
    "DT_CustodyRules": "Stage3", "DT_PhoneCalls": "Bondsman", "DT_Conditions": "DeputyVisits", "DT_ReleaseRoutes": "Bondsman",
    "DT_WeakSpots": None, "DT_DefenseWork": None, "DT_Lawyers": "Retained", "DT_Deals": "Midweek",
    "DT_SentenceLadder": None, "DT_SentenceFactors": "Severity1", "DT_CustodyEvents": "CourtDay",
}


class PlanningWorkshop(Workshop):
    """The workshop's copy of the game, with all three planning tables in it."""

    def setUp(self):
        super().setUp()
        for table in PLANNING:
            (self.root / table).parent.mkdir(parents=True, exist_ok=True)
            shutil.copy(REPO / table, self.root / table)

    def keep_lines(self, table, keep):
        """Deletes every line of a planning table that `keep` says no to."""
        path = self.root / table
        lines = path.read_text(encoding="utf-8").splitlines(keepends=True)
        path.write_text("".join(line for number, line in enumerate(lines) if keep(number, line)), encoding="utf-8")


class EmptiedPlanningTables(PlanningWorkshop):
    def test_the_real_tables_pass(self):
        self.assert_fine()

    def test_a_table_with_only_its_first_line_is_reported(self):
        for table in PLANNING:
            with self.subTest(table=table):
                original = (self.root / table).read_bytes()
                self.keep_lines(table, lambda number, line: number == 0)
                try:
                    self.assert_says(table, "has no ")
                finally:
                    (self.root / table).write_bytes(original)

    def test_a_table_with_nothing_in_it_is_reported(self):
        for table in PLANNING:
            with self.subTest(table=table):
                original = (self.root / table).read_bytes()
                (self.root / table).write_text("", encoding="utf-8")
                try:
                    self.assert_says(table, "has no ")
                finally:
                    (self.root / table).write_bytes(original)

    def test_names_need_both_the_stash_name_and_a_suggestion(self):
        self.keep_lines("Tools/prototype/names.csv", lambda number, line: ",Stash," not in line)
        self.assert_says("Tools/prototype/names.csv", "has no Stash row")

    def test_names_without_suggestions_are_reported(self):
        self.keep_lines("Tools/prototype/names.csv", lambda number, line: ",Suggestion," not in line)
        self.assert_says("Tools/prototype/names.csv", "has no Suggestion row")


class CustodyRowsSayingLater(Workshop):
    def test_every_table_the_loader_reads_refuses_later(self):
        for table, row in LOADED.items():
            with self.subTest(table=table):
                path = self.root / "Data/Custody" / f"{table}.csv"
                original = path.read_bytes()
                row = row or path.read_text(encoding="utf-8").splitlines()[1].split(",")[0]
                self.set_cell(f"Custody/{table}.csv", row, "Release", "Later")
                try:
                    self.assert_says(f"Data/Custody/{table}.csv", f"Row {row}, column Release", "Later")
                finally:
                    path.write_bytes(original)


if __name__ == "__main__":
    unittest.main()
