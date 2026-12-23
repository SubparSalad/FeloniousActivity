"""Tests for two parts of Tools/check-docs.py. The row counts it reads in Data/README.md: its first table says how
many rows each data table has in which demo version, and a row added to a table used to leave the number behind.
And the lost pages: a link to a folder reaches the pages in it, unless it has a README, which then does the telling.

Run them from anywhere:  python3 -m unittest discover -s Tools/tests
"""

import importlib
import sys
import tempfile
import unittest
from pathlib import Path

TOOLS = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(TOOLS))
check_docs = importlib.import_module("check-docs")

# Two rows in version one, one in version 2, two in version 4 and one in version 5.
THINGS = "Name,Version,Notes\nLamp,1,x\nPot,1,x\nFan,2,x\nTent,4,x\nFilter,4,x\nTimer,5,x\n"
HEADER = "## What's here\n\n| File | What it holds | Rows in version one | Rows later |\n| --- | --- | --- | --- |\n"


class RowCounts(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        growing = Path(folder.name) / "Data" / "Growing"
        growing.mkdir(parents=True)
        (growing / "DT_Things.csv").write_text(THINGS, encoding="utf-8")
        (growing / "DT_Rules.csv").write_text("Name,Speed\nDemo,18\n", encoding="utf-8")
        self.addCleanup(setattr, check_docs, "ROOT", check_docs.ROOT)
        self.addCleanup(setattr, check_docs, "problems", check_docs.problems)
        check_docs.ROOT = Path(folder.name)

    def said_about(self, first, later, table="Growing/DT_Things.csv", header=HEADER):
        """What the check says about one row of the readme's table, which is on line 5."""
        check_docs.problems = []
        check_docs.check_row_counts({"Data/README.md": f"{header}| [{table}]({table}) | What it holds. | {first} | {later} |\n"})
        return check_docs.problems

    def test_counts_that_are_right(self):
        for first, later in (("2 things", "1 in v2, 2 in v4, 1 in v5"), ("Lamp, Pot", "1 fan (v2), 2 (v4), 1 (v5)"),
                             ("2 things (the lamp is optional)", "4 more (v2 to v5)"), ("2", "1 in v2, 3 more (v4 to v5)")):
            with self.subTest(later=later):
                self.assertEqual(self.said_about(first, later), [])

    def test_a_row_added_to_a_table_and_not_to_the_readme(self):
        self.assertEqual(self.said_about("2 things", "1 in v2, 1 in v4, 1 in v5"),
                         ['Data/README.md:5: it says "1 in v4", but DT_Things has 2 rows with Version 4 now.'])

    def test_a_count_in_brackets(self):
        self.assertEqual(self.said_about("2 things", "2 fans (v2), 2 (v4), 1 (v5)"),
                         ['Data/README.md:5: it says "2 fans (v2)", but DT_Things has 1 row with Version 2 now.'])

    def test_a_count_of_all_the_later_rows(self):
        self.assertEqual(self.said_about("2 things", "3 more (v2 to v5)"),
                         ['Data/README.md:5: it says "3 more (v2 to v5)", but DT_Things has 4 rows with Version 2 to 5 now.'])

    def test_a_count_for_version_one(self):
        self.assertEqual(self.said_about("3 things", "4 more (v2 to v5)"),
                         ['Data/README.md:5: it says "3 things" for version one, but DT_Things has 2 rows with Version 1 now.'])

    def test_a_version_the_readme_leaves_out(self):
        self.assertEqual(self.said_about("2 things", "1 in v2, 2 in v4"),
                         ['Data/README.md:5: "1 in v2, 2 in v4" leaves out the 1 row DT_Things has with Version 5.'])
        self.assertEqual(self.said_about("2 things", "1 more (v2 to v3)"),
                         ['Data/README.md:5: "1 more (v2 to v3)" leaves out the 3 rows DT_Things has with Version 4 and 5.'])

    def test_names_instead_of_counts_are_left_alone(self):
        # Whether a name is a row of the table is another check's work, and a cell without a count promises none.
        self.assertEqual(self.said_about("Lamp, Pot", "Fan (v2), the tent and its filter (v4)"), [])
        self.assertEqual(self.said_about("`VersionOne`", "`Demo` (v4)"), [])

    def test_a_table_without_versions(self):
        self.assertEqual(self.said_about("`VersionOne`", "7 in v2", table="Growing/DT_Rules.csv"), [])

    def test_another_table_of_the_readme(self):
        # Further down the readme has tables with other columns, and a number in those means something else.
        header = "| File | What it holds | Rows | Unit |\n| --- | --- | --- | --- |\n"
        self.assertEqual(self.said_about("9 rows", "5 in v2", header=header), [])



class LostPages(unittest.TestCase):
    def setUp(self):
        self.addCleanup(setattr, check_docs, "problems", check_docs.problems)
        check_docs.problems = []

    def lost(self, pages):
        """The pages the check calls lost, where pages has the text of each. Both leave out the docs/ in front."""
        pages = {"docs/" + name: text for name, text in pages.items()}
        links = check_docs.check_links(pages, set(pages), check_docs.folders_of(pages))
        self.assertEqual(check_docs.problems, [])
        check_docs.check_lost_pages(pages, links)
        return [problem.split(":")[0].removeprefix("docs/") for problem in check_docs.problems]

    def test_a_page_without_a_link(self):
        self.assertEqual(self.lost({"README.md": "# All", "new.md": "# New"}), ["new.md"])

    def test_a_link_to_a_folder_reaches_its_pages(self):
        pages = {"README.md": "[All of them](to-review/)", "to-review/one.md": "[Deeper](../two.md)", "two.md": "# Two"}
        self.assertEqual(self.lost(pages), [])

    def test_a_link_to_a_folder_reaches_no_folder_inside_it(self):
        pages = {"README.md": "[All of them](to-review/)", "to-review/old/one.md": "# One"}
        self.assertEqual(self.lost(pages), ["to-review/old/one.md"])

    def test_a_folder_with_a_readme_lists_its_own_pages(self):
        pages = {"README.md": "[Guides](guides/)", "guides/README.md": "[One](one.md)",
                 "guides/one.md": "# One", "guides/two.md": "# Two"}
        self.assertEqual(self.lost(pages), ["guides/two.md"])


if __name__ == "__main__":
    unittest.main()
