"""Tests for Tools/check-data.py: plants the mistakes people make when they edit a table by hand,
and checks that the message names the file, the row, the column and what to put instead.

Run them from anywhere:  python3 -m unittest discover -s Tools/tests
"""

import csv
import importlib
import io
import random
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

TOOLS = Path(__file__).resolve().parent.parent
REPO = TOOLS.parent
sys.path.insert(0, str(TOOLS))
check_data = importlib.import_module("check-data")

# The tables version one imports (Data/README.md, "Demo versions").
VERSION_ONE = [
    "Core/DT_GameRules.csv", "Economy/DT_Customers.csv", "Economy/DT_PackageSizes.csv", "Economy/DT_GradePrices.csv",
    "Economy/DT_Seeds.csv", "Economy/DT_Bills.csv", "Growing/DT_Equipment.csv", "Growing/DT_PlantStrains.csv",
    "Growing/DT_PlantRules.csv", "Growing/DT_GeneticsRules.csv", "Crafting/DT_CraftItems.csv", "Crafting/DT_CraftRules.csv",
    "Crafting/DT_Recipes.csv", "Crafting/DT_RecipeSteps.csv", "Progression/DT_SkillRules.csv", "Hallway/DT_HallPeople.csv",
    "Audio/DT_Soundscape.csv", "Story/DT_Barks.csv",
]
GIT = ["git", "-c", "user.name=Test", "-c", "user.email=test@example.com", "-c", "commit.gpgsign=false",
       "-c", "core.hooksPath=/dev/null", "-c", "init.defaultBranch=main"]


def cells_of(text):
    return list(csv.reader(io.StringIO(text, newline="")))


class Workshop(unittest.TestCase):
    """A copy of the real tables to break, one mistake at a time."""

    SCRIPT = "check-data.py"
    ARGUMENTS = ()

    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = Path(folder.name)
        shutil.copytree(REPO / "Data", self.root / "Data")
        (self.root / "Tools").mkdir()
        for script in {"check-data.py", self.SCRIPT}:
            shutil.copy(TOOLS / script, self.root / "Tools")
        (self.root / "docs/level").mkdir(parents=True)
        shutil.copy(REPO / "docs/level/studio-layout.csv", self.root / "docs/level")
        (self.root / "SourceArt").symlink_to(REPO / "SourceArt")

    def replace(self, table, old, new):
        """Changes one piece of a table's text, the way somebody typing in VS Code would."""
        path = self.root / "Data" / table
        text = path.read_text(encoding="utf-8")
        self.assertEqual(text.count(old), 1, f"{old!r} should be in {table} once")
        path.write_text(text.replace(old, new), encoding="utf-8")

    def set_cell(self, table, row, column, value):
        path = self.root / "Data" / table
        lines = cells_of(path.read_text(encoding="utf-8"))
        index = lines[0].index(column)
        next(line for line in lines if line[0] == row)[index] = value
        out = io.StringIO()
        csv.writer(out, lineterminator="\n").writerows(lines)
        path.write_text(out.getvalue(), encoding="utf-8")

    def run_check(self):
        return subprocess.run([sys.executable, str(self.root / "Tools" / self.SCRIPT), *self.ARGUMENTS], capture_output=True, text=True)

    def assert_says(self, *pieces, count=None):
        """The check fails, every piece is in what it prints, and Python never shows its own error."""
        result = self.run_check()
        self.assertEqual(result.stderr, "")
        self.assertEqual(result.returncode, 1, result.stdout)
        for piece in pieces:
            self.assertIn(piece, result.stdout)
        if count is not None:
            self.assertEqual(result.stdout.count("✗"), count, result.stdout)
        return result.stdout


class TheRealTables(Workshop):
    def test_have_no_problems(self):
        result = self.run_check()
        self.assertEqual((result.returncode, result.stderr), (0, ""), result.stdout)

    def test_are_all_in_the_schema(self):
        on_disk = {path.relative_to(REPO / "Data").as_posix() for path in (REPO / "Data").rglob("*.csv")}
        self.assertEqual(on_disk, set(check_data.TABLES))


class OneCell(Workshop):
    """One wrong cell gives one message, with the place and the fix."""

    def test_names_the_file_line_row_column_and_fix(self):
        self.replace("Economy/DT_PackageSizes.csv", "Eighth,1,an eighth,3.5,35,", "Eighth,1,an eighth,3.5,$35,")
        # Line 3, and the cell starts at the 24th letter: a click in VS Code's terminal lands on it.
        self.assert_says("Data/Economy/DT_PackageSizes.csv:3:24\n", "Row Eighth, column StreetPriceUSD: ", "Put 35.", count=1)

    def test_a_word_with_a_typo_gets_the_word_it_was_meant_to_be(self):
        self.set_cell("Economy/DT_Customers.csv", "Lenny", "PayDay", "Firday")
        self.assert_says("Row Lenny, column PayDay: ", "Did you mean Friday?", count=1)

    def test_a_link_with_a_typo_gets_the_row_it_was_meant_to_be(self):
        self.set_cell("Economy/DT_Customers.csv", "Kai", "UsualOrder", "Eigth")
        self.assert_says("Row Kai, column UsualOrder: ", 'no row "Eigth" in DT_PackageSizes', "Did you mean Eighth?", count=1)

    def test_a_link_to_a_later_version_says_which_rows_are_there_by_then(self):
        self.set_cell("Economy/DT_Customers.csv", "Kai", "UsualOrder", "Ounce")
        self.assert_says("Row Kai, column UsualOrder: Ounce only arrives in demo version 4", "Gram, Eighth or Quarter", count=1)

    def test_a_link_to_a_later_release_is_caught_too(self):
        self.set_cell("Rivals/DT_RivalBlocks.csv", "Twofers_Rows", "Crew", "Carpool")
        self.assert_says("Row Twofers_Rows, column Crew: Carpool only arrives in Update2, and this row is in Update1.",
                         "Pressers, Twofers or SlipNine", count=1)

    def test_an_empty_name_players_would_see(self):
        self.set_cell("Economy/DT_PackageSizes.csv", "Gram", "DisplayName", "")
        self.assert_says("Row Gram, column DisplayName: is empty.", count=1)

    def test_the_same_mistake_down_a_whole_column_is_said_once(self):
        # LibreOffice saves True as TRUE in every row it touches.
        path = self.root / "Data/Hallway/DT_HallPeople.csv"
        path.write_text(path.read_text(encoding="utf-8").replace(",False,", ",FALSE,").replace(",True,", ",TRUE,"), encoding="utf-8")
        out = self.assert_says("column bPolice", "more rows")
        self.assertLessEqual(out.count("✗"), 4)

    def test_rules_between_cells_wait_until_the_cells_are_readable(self):
        self.set_cell("Economy/DT_Customers.csv", "Lenny", "PotencyWeight", "lots")
        out = self.assert_says("Row Lenny, column PotencyWeight", count=1)
        self.assertNotIn("add up", out)


class TheWholeFile(Workshop):
    """Mistakes that break a line or a file, which Python would otherwise explain in its own words."""

    def test_a_decimal_comma_splits_a_cell_in_two(self):
        self.replace("Economy/DT_Bills.csv", "Landlord,160,0,None", "Landlord,160,50,0,None")
        self.assert_says("Data/Economy/DT_Bills.csv:2", "Row Rent", "one cell too many", "160.50", count=1)

    def test_a_comma_in_text_without_quotes(self):
        self.replace("Growing/DT_Equipment.csv", '"Fabric pot, 11 L"', "Fabric pot, 11 L")
        self.assert_says("Row Pot_11L", "one cell too many", '"Fabric pot, 11 L"', "DisplayName", count=1)

    def test_a_missing_comma(self):
        self.replace("Economy/DT_Bills.csv", "Landlord,160,0,None", "Landlord,1600,None")
        self.assert_says("Data/Economy/DT_Bills.csv:2", "Row Rent", "one cell too few", count=1)

    def test_a_quote_that_never_closes_is_found_where_it_opens(self):
        self.replace("Economy/DT_PackageSizes.csv", 'The most common small bag."', "The most common small bag.")
        self.assert_says("Data/Economy/DT_PackageSizes.csv:3:27", "double quote", count=1)

    def test_a_quote_inside_text(self):
        self.replace("Economy/DT_PackageSizes.csv", "Lenny's usual.", 'Lenny\'s "usual" one.')
        self.assert_says("Data/Economy/DT_PackageSizes.csv:4", 'twice, like ""this""', count=1)

    def test_a_line_break_inside_a_cell(self):
        self.replace("Economy/DT_PackageSizes.csv", "A quarter ounce. Lenny's", "A quarter ounce.\nLenny's")
        self.assert_says("Row Quarter, column Notes", "line break", count=1)

    def test_semicolons_from_a_spreadsheet(self):
        path = self.root / "Data/Economy/DT_GradePrices.csv"
        lines = cells_of(path.read_text(encoding="utf-8"))
        path.write_text("\n".join(";".join(line) for line in lines), encoding="utf-8")
        self.assert_says("Data/Economy/DT_GradePrices.csv", "semicolons", "Field delimiter", count=1)

    def test_the_wrong_letters_encoding(self):
        path = self.root / "Data/Economy/DT_GradePrices.csv"
        path.write_bytes("Name,Version,PriceMultiplier,Notes\nGood,1,1.0,caf\xe9\n".encode("latin-1"))
        self.assert_says("Data/Economy/DT_GradePrices.csv", "UTF-8", count=1)

    def test_a_column_with_a_typo(self):
        self.replace("Economy/DT_PackageSizes.csv", "StreetPriceUSD", "StreetPriceUS")
        self.assert_says("Data/Economy/DT_PackageSizes.csv:1:32", "StreetPriceUS", "Put StreetPriceUSD.", count=1)

    def test_every_column_can_have_a_typo_without_python_falling_over(self):
        # The rules that compare cells used to stop with a Python error when a column they read was gone.
        for table in ("Progression/DT_Unlocks.csv", "Products/DT_ProductListing.csv", "Story/DT_StoryScenes.csv"):
            path = self.root / "Data" / table
            text = path.read_text(encoding="utf-8")
            header = text.split("\n", 1)[0].split(",")
            path.write_text(text.replace(header[2], header[2] + "x", 1), encoding="utf-8")
            with self.subTest(table=table):
                self.assert_says(f"Data/{table}:1", f"Put {header[2]}.", count=1)
            path.write_text(text, encoding="utf-8")

    def test_the_first_column_is_the_row_name(self):
        self.replace("Economy/DT_PackageSizes.csv", "Name,Version", "Nam,Version")
        self.assert_says("Data/Economy/DT_PackageSizes.csv:1:1", "Put Name.", count=1)

    def test_a_row_name_used_twice(self):
        self.replace("Economy/DT_PackageSizes.csv", "Half,2,", "Eighth,2,")
        self.assert_says("Data/Economy/DT_PackageSizes.csv:5", "line 3", "own name")

    def test_a_row_name_that_only_differs_in_capitals(self):
        # Unreal's row names ignore capitals, so it would throw one of the two away.
        self.replace("Economy/DT_PackageSizes.csv", "Half,2,", "eighth,2,")
        self.assert_says("Data/Economy/DT_PackageSizes.csv:5", "capitals", "own name")

    def test_a_row_name_with_a_space_at_the_end(self):
        self.replace("Economy/DT_PackageSizes.csv", "Quarter,1,", "Quarter ,1,")
        self.assert_says("Data/Economy/DT_PackageSizes.csv:4:1", "Put Quarter.")

    def test_a_broken_line_doesnt_blame_the_rows_that_point_at_it(self):
        self.replace("Economy/DT_PackageSizes.csv", "Quarter,1,a quarter,7,65,", "Quarter,1,a quarter,7,65,5,5,")
        self.assert_says("Row Quarter", count=1)

    def test_a_table_that_is_gone(self):
        (self.root / "Data/Economy/DT_Bills.csv").unlink()
        self.assert_says("Data/Economy/DT_Bills.csv", "is missing", count=1)

    def test_a_copy_left_in_the_folder(self):
        folder = self.root / "Data/Economy"
        shutil.copy(folder / "DT_Bills.csv", folder / "DT_Bills_old.csv")
        self.assert_says("Economy/DT_Bills_old.csv", "move it out of Data/", count=1)


class RulesBetweenCells(Workshop):
    def test_a_grade_line_above_the_next_one(self):
        self.set_cell("Growing/DT_PlantRules.csv", "VersionOne", "GradeLoudMin", "95")
        self.assert_says("Row VersionOne, column GradeLoudMin: 95 has to be below GradeExoticMin (90)", count=1)

    def test_a_haggle_limit_below_the_usual_price(self):
        self.set_cell("Economy/DT_Customers.csv", "Lenny", "HaggleLimitPerGramUSD", "8")
        self.assert_says("Row Lenny", "PaysPerGramUSD", "HaggleLimitPerGramUSD (8)", count=1)

    def test_weights_that_dont_add_up(self):
        self.set_cell("Economy/DT_Customers.csv", "Lenny", "LookWeight", "0.4")
        self.assert_says("Row Lenny", "add up to 1.2", count=1)

    def test_every_rule_points_at_a_place_in_a_file(self):
        # Every message of a rule starts with a file, and with a row where there is one.
        self.set_cell("Growing/DT_Equipment.csv", "Lamp_GC75", "LightOutput", "0")
        self.assert_says("Data/Growing/DT_Equipment.csv:3:", "Row Lamp_GC75, column LightOutput", count=1)


class BigChanges(Workshop):
    """An extra zero is still a good number, so the check asks about it instead of failing."""

    def setUp(self):
        super().setUp()
        for arguments in (["init", "-q"], ["add", "Data"], ["commit", "-q", "-m", "the tables"]):
            subprocess.run([*GIT, *arguments], cwd=self.root, check=True, capture_output=True)

    def test_an_extra_zero_is_asked_about(self):
        self.set_cell("Economy/DT_PackageSizes.csv", "Eighth", "StreetPriceUSD", "350")
        result = self.run_check()
        self.assertEqual(result.returncode, 0, result.stdout)
        self.assertIn("Data/Economy/DT_PackageSizes.csv:3:", result.stdout)
        self.assertIn("Row Eighth, column StreetPriceUSD: was 35 and is now 350", result.stdout)

    def test_a_small_change_is_not(self):
        self.set_cell("Economy/DT_PackageSizes.csv", "Eighth", "StreetPriceUSD", "40")
        self.assertNotIn("is now", self.run_check().stdout)

    def test_a_renamed_row_is_asked_about(self):
        self.replace("Economy/DT_Bills.csv", "Rent,1,", "Rents,1,")
        self.assertIn("Row Rent is gone", self.run_check().stdout)


class TheSchema(unittest.TestCase):
    """Every column of every table, without running the whole script each time."""

    @classmethod
    def setUpClass(cls):
        cls.tables = {table: check_data.read_table(REPO / "Data" / table) for table in check_data.TABLES}

    def problem_with(self, table, column, value, row=None):
        first = next(iter(self.tables[table].rows.values()))
        return check_data.cell_problem(check_data.TABLES[table][column], value, row or first, self.tables)

    def each_column(self, *kinds):
        for table, columns in check_data.TABLES.items():
            for column, kind in columns.items():
                if kind[0] in kinds:
                    yield table, column, kind, [row[column] for row in self.tables[table].rows.values()]

    def test_every_number_typed_the_wrong_way_gets_its_own_number_back(self):
        columns = 0
        for table, column, kind, values in self.each_column("int", "num"):
            columns += 1
            value = max(values, key=lambda text: abs(float(text)))
            for typed in (f"${value}", f"{value} USD", f"{value} g", f" {value}", f"{value} ", value.replace("-", "\u2212") + " "):
                with self.subTest(table=table, column=column, typed=typed):
                    self.assertIn(f"Put {value}.", self.problem_with(table, column, typed) or "")
            if "." in value:
                with self.subTest(table=table, column=column, typed="decimal comma"):
                    self.assertIn(f"Put {value}.", self.problem_with(table, column, value.replace(".", ",")) or "")
            for typed in ("", "lots", str(kind[1] - 1), str(kind[2] + 1)):
                with self.subTest(table=table, column=column, typed=typed):
                    self.assertRegex(self.problem_with(table, column, typed) or "", r"[Pp]ut a (whole )?number from ")
        self.assertGreater(columns, 500)

    def test_a_column_left_empty_for_none_doesnt_take_the_word(self):
        self.assertIn("Leave the cell empty", self.problem_with("Story/DT_StoryScenes.csv", "Event", "None"))
        self.assertIsNone(self.problem_with("Story/DT_StoryScenes.csv", "Event", ""))

    def test_text_that_unreal_exported(self):
        self.assertIn("just the words", self.problem_with("Economy/DT_PackageSizes.csv", "DisplayName", 'NSLOCTEXT("", "A1B2", "a gram")'))

    def test_every_yes_or_no(self):
        for table, column, _, _ in self.each_column("bool"):
            for typed, right in (("TRUE", "True"), ("false", "False"), ("yes", "True"), ("No", "False"), ("1", "True"), ("0", "False")):
                with self.subTest(table=table, column=column, typed=typed):
                    self.assertIn(f"Put {right}.", self.problem_with(table, column, typed) or "")

    def test_every_word_from_a_list(self):
        for table, column, kind, values in self.each_column("enum"):
            word = max(kind[1], key=len)
            with self.subTest(table=table, column=column):
                self.assertIn(f"Put {word}.", self.problem_with(table, column, word.upper() if word != word.upper() else word.lower()))
                self.assertIn(word, self.problem_with(table, column, word[:-1] + "zz"))
                self.assertIsNotNone(self.problem_with(table, column, ""))

    def test_every_link(self):
        links = 0
        for table, column, kind, values in self.each_column("row"):
            value = next((value for value in values if value not in ("None", "")), None)
            links += 1
            with self.subTest(table=table, column=column):
                self.assertIn(kind[1][0], self.problem_with(table, column, "Zzyzx") or "")
                if value:
                    self.assertIn(value, self.problem_with(table, column, value[:-1] + value[-1] * 3) or "")
        self.assertGreater(links, 80)

    def test_every_text_a_player_reads_is_filled_in(self):
        for table, column, kind, _ in self.each_column("text"):
            if column in ("DisplayName", "Blurb", "PlayerText"):
                with self.subTest(table=table, column=column):
                    if table != "Story/DT_Characters.csv":    # the narrator has no name
                        self.assertIsNotNone(self.problem_with(table, column, ""))

    def test_a_percent_typed_into_a_share(self):
        self.assertIn("Put 0.4.", self.problem_with("Economy/DT_Customers.csv", "TalkRisk", "40%"))
        self.assertIn("0.4", self.problem_with("Economy/DT_Customers.csv", "TalkRisk", "40"))

    def test_a_fraction_in_a_whole_number(self):
        self.assertIn("2 or 3", self.problem_with("Core/DT_GameRules.csv", "StarterSeedCount", "2.5"))
        self.assertIn("Put 3.", self.problem_with("Core/DT_GameRules.csv", "StarterSeedCount", "3.0"))

    def test_nobody_buying_or_carrying_is_under_18(self):
        for table, column in (("Economy/DT_Customers.csv", "Age"), ("Crew/DT_CrewHires.csv", "Age"), ("Story/DT_Characters.csv", "Age")):
            with self.subTest(table=table):
                self.assertIn("18", self.problem_with(table, column, "17"))

    def test_a_letter_that_looks_like_a_digit_is_not_guessed_at(self):
        for typed in ("1O", "3l", "I0", "1O0"):
            with self.subTest(typed=typed):
                self.assertRegex(self.problem_with("Economy/DT_PackageSizes.csv", "StreetPriceUSD", typed), "letter .*Put a number from ")

    def test_a_comma_for_thousands(self):
        self.assertIn("Put 1000.", self.problem_with("Growing/DT_Equipment.csv", "Uses", "1,000"))
        self.assertIn("Put 1.000 or 1000.", self.problem_with("Economy/DT_Bills.csv", "FixedAmountUSD", "1,000"))

    def test_the_balance_sweep_only_tries_numbers_the_schema_allows(self):
        tried = 0
        with (TOOLS / "balance/levers.csv").open(encoding="utf-8", newline="") as file:
            for lever in csv.DictReader(file):
                if lever["Change"] != "set":
                    continue
                for column in lever["Columns"].split(";"):
                    for value in lever["Values"].split(";"):
                        tried += 1
                        with self.subTest(lever=lever["Lever"], column=column, value=value):
                            self.assertIsNone(self.problem_with(lever["Table"].removeprefix("Data/"), column, value))
        self.assertGreater(tried, 20)


class ReadingCsv(unittest.TestCase):
    """The reader that knows where each cell is agrees with Python's own on what each cell says."""

    def assert_same(self, text):
        mine = [[cell.text for cell in line.cells] for line in check_data.parse_csv(text)]
        self.assertEqual(mine, [line for line in cells_of(text) if line])

    def test_on_every_real_table(self):
        for path in sorted((REPO / "Data").rglob("*.csv")):
            with self.subTest(table=path.name):
                self.assert_same(path.read_text(encoding="utf-8-sig"))

    def test_on_random_ones(self):
        chance = random.Random(1)
        for _ in range(2000):
            rows = [["".join(chance.choice('ab ,"\n;é') for _ in range(chance.randrange(5))) for _ in range(chance.randrange(1, 5))]
                    for _ in range(chance.randrange(1, 5))]
            out = io.StringIO()
            csv.writer(out, lineterminator=chance.choice(["\n", "\r\n"])).writerows(rows)
            self.assert_same(out.getvalue())

    def test_says_where_a_cell_starts(self):
        line = check_data.parse_csv('Name,Text\nA,"one, two"\n')[1]
        self.assertEqual([(cell.line, cell.column, cell.text) for cell in line.cells], [(2, 1, "A"), (2, 3, "one, two")])


if __name__ == "__main__":
    unittest.main()
