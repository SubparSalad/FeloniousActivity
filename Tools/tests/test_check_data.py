"""Tests for Tools/check-data.py: plants the mistakes people make when they edit a table by hand,
and checks that the message names the file, the row, the column and what to put instead.

Run them from anywhere:  python3 -m unittest discover -s Tools/tests
"""

import csv
import importlib
import io
import random
import re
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
    "Crafting/DT_Recipes.csv", "Crafting/DT_RecipeSteps.csv", "Crafting/DT_RecipeLearning.csv", "Progression/DT_SkillRules.csv", "Hallway/DT_HallPeople.csv",
    "Audio/DT_Soundscape.csv", "Story/DT_Barks.csv",
]
GIT = ["git", "-c", "user.name=Test", "-c", "user.email=test@example.com", "-c", "commit.gpgsign=false",
       "-c", "core.hooksPath=/dev/null", "-c", "init.defaultBranch=main"]


def cells_of(text):
    return list(csv.reader(io.StringIO(text, newline="")))


def cells(*texts):
    return [check_data.Cell(text, 1, 1) for text in texts]


def cut_at_semicolons(text):
    """A table the way LibreOffice saves it after opening it with Semicolon ticked next to Comma. That was how its Text
    Import window came until version 25.2, and it still is once somebody picks "Separated by" there. A cell without
    quotes is cut in two at each semicolon, and every line gets empty cells at its end until all are as long as the
    longest."""
    lines = [[piece for cell in line.cells for piece in ([cell.text] if cell.quoted else cell.text.split(";"))]
             for line in check_data.parse_csv(text)]
    width = max(map(len, lines))
    out = io.StringIO()
    csv.writer(out, lineterminator="\n").writerows(line + [""] * (width - len(line)) for line in lines)
    return out.getvalue()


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
        (self.root / "Plugins").symlink_to(REPO / "Plugins")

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
        # The browser game's Phone row has to be GrowersCut at a phone's pace, so a change to one goes to
        # the other unless the test is about the Phone row or a column that may differ.
        if table == "Core/DT_GameRules.csv" and row == "GrowersCut" and column not in ("RealMinutesPerGameDay", "DoorWaitMinutes",
                                                                                         "FirstVisitHoursAfterText", "Notes"):
            next(line for line in lines if line[0] == "Phone")[index] = value
        out = io.StringIO()
        csv.writer(out, lineterminator="\n").writerows(lines)
        path.write_text(out.getvalue(), encoding="utf-8")

    def run_check(self):
        return subprocess.run([sys.executable, str(self.root / "Tools" / self.SCRIPT), *self.ARGUMENTS], capture_output=True, text=True)

    def assert_fine(self, *pieces):
        result = self.run_check()
        self.assertEqual((result.returncode, result.stderr), (0, ""), result.stdout)
        for piece in pieces:
            self.assertIn(piece, result.stdout)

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
        self.assert_says("Data/Economy/DT_PackageSizes.csv:3:30", "double quote", count=1)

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

    def test_a_spreadsheet_that_cut_cells_in_two_at_semicolons(self):
        # Every table went through LibreOffice 24.2 and back, opened the way its window came. Nine came back with a cell
        # cut in two, and for each the check said to delete a comma in the first line, which helps nobody: every other
        # line has that comma too. Whichever tables have such a cell today, each gets one message with the way out.
        cut = {}
        for path in sorted((self.root / "Data").rglob("*.csv")):
            before = path.read_text(encoding="utf-8")
            after = cut_at_semicolons(before)
            rows = [new[0] for old, new in zip(cells_of(before), cells_of(after)) if len(new) > len(old) and any(new[len(old):])]
            if rows:
                path.write_text(after, encoding="utf-8")
                cut[path.relative_to(self.root).as_posix()] = rows
        self.assertIn("Data/Story/Tokens.csv", cut, "no cell of Tokens.csv has a semicolon and no quotes any more: plant one here")
        said = self.assert_says("Discard Changes", "only Comma", count=len(cut))
        self.assertNotIn("comma too many", said)
        for table, rows in cut.items():
            with self.subTest(table=table):
                message = next(lines for lines in said.split("  ✗ ")[1:] if lines.startswith(f"{table}:1:"))
                self.assertIn("semicolon", message)
                self.assertIn(f"row {rows[0]}" if len(rows) == 1 else f"{len(rows)} rows, {rows[0]} first", message)

    def test_a_comma_too_many_after_the_column_names(self):
        self.replace("Economy/DT_GradePrices.csv", "PriceMultiplier,Notes", "PriceMultiplier,Notes,")
        said = self.assert_says("Data/Economy/DT_GradePrices.csv:1:", "comma too many", count=1)
        self.assertNotIn("spreadsheet", said)

    def test_an_empty_column_a_spreadsheet_left_behind(self):
        # A column somebody emptied in a spreadsheet is still saved, as a comma at the end of every line. Nothing was
        # cut in two, so the advice stays what it was.
        path = self.root / "Data/Economy/DT_GradePrices.csv"
        path.write_text("".join(line + ",\n" for line in path.read_text(encoding="utf-8").splitlines()), encoding="utf-8")
        said = self.assert_says("Data/Economy/DT_GradePrices.csv:1:", "comma too many", count=1)
        self.assertNotIn("cut", said)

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


class MistakesInALine(Workshop):
    """A slip on one line, told apart by what was typed, because the fix is a different key each time."""

    def test_a_comma_for_thousands_offers_the_whole_number_too(self):
        self.replace("Economy/DT_Customers.csv", ",170,Friday,", ",1,700,Friday,")
        self.assert_says("Row Lenny: has one cell too many", "Put 1.700 or 1700 in WeeklyBudgetUSD.", count=1)

    def test_a_comma_in_a_whole_number_of_thousands(self):
        self.assertEqual(check_data.wrong_count(["Name", "Uses"], {"Uses": ("int", 0, 5000)}, cells("A", "1", "000")),
                         "has one cell too many, because Uses has a comma in it. Put 1000 in Uses.")

    def test_the_number_to_type_isnt_followed_by_a_comma(self):
        self.replace("Economy/DT_PackageSizes.csv", "an eighth,3.5,35,", "an eighth,3.5,35,50,")
        self.assert_says("Row Eighth", "because StreetPriceUSD has a comma in it. Put 35.50 in StreetPriceUSD.", count=1)

    def test_two_commas_in_a_row(self):
        self.replace("Economy/DT_PackageSizes.csv", "an eighth,3.5,35,", "an eighth,3.5,,35,")
        self.assert_says("Row Eighth", "Delete one of the two commas after Grams.", count=1)

    def test_a_comma_deleted_between_two_numbers(self):
        self.replace("Economy/DT_PackageSizes.csv", "an eighth,3.5,35,", "an eighth,3.535,")
        self.assert_says("Row Eighth", "A comma is missing. Look between Grams and StreetPriceUSD.", count=1)

    def test_a_missing_closing_quote_when_the_line_has_more_text(self):
        self.replace("Growing/DT_Equipment.csv", '"Fabric pot, 11 L"', '"Fabric pot, 11 L')
        self.assert_says("Data/Growing/DT_Equipment.csv:4:12\n", "Row Pot_11L", "never closes", count=1)

    def test_a_comma_too_many_between_the_column_names(self):
        self.replace("Economy/DT_PackageSizes.csv", "DisplayName,Grams,", "DisplayName,,Grams,")
        self.assert_says("Data/Economy/DT_PackageSizes.csv:1:26", "Delete the comma", count=1)

    def test_a_missing_opening_quote(self):
        self.replace("Growing/DT_Equipment.csv", '"Fabric pot, 11 L"', 'Fabric pot, 11 L"')
        self.assert_says("Row Pot_11L", "opening quote is missing", 'Put "Fabric pot, 11 L" in DisplayName.', count=1)

    def test_a_missing_opening_quote_on_text_without_a_comma(self):
        self.replace("Economy/DT_PackageSizes.csv", '"Single grams cost', "Single grams cost")
        self.assert_says("Data/Economy/DT_PackageSizes.csv:2:", "Row Gram, column Notes: the opening quote is missing",
                         'Put "Single grams cost the most per gram."', count=1)

    def test_a_quote_in_the_middle_of_text_without_quotes(self):
        self.replace("Economy/DT_PackageSizes.csv", "an eighth,", 'an "eighth" bag,')
        self.assert_says("Row Eighth, column DisplayName", "Use ' instead", count=1)

    def test_curly_quotes(self):
        self.replace("Economy/DT_PackageSizes.csv", '"Single grams cost the most per gram."', "“Single grams cost the most per gram.”")
        self.assert_says("Row Gram, column Notes", "curly quotes", 'Put "Single grams cost the most per gram."', count=1)

    def test_curly_quotes_around_a_comma(self):
        self.replace("Growing/DT_Equipment.csv", '"Fabric pot, 11 L"', "“Fabric pot, 11 L”")
        self.assert_says("Row Pot_11L", "curly quotes", 'Put "Fabric pot, 11 L" in DisplayName.', count=1)

    def test_a_space_before_the_opening_quote(self):
        self.replace("Growing/DT_Equipment.csv", ',"Fabric pot, 11 L"', ', "Fabric pot, 11 L"')
        self.assert_says("Data/Growing/DT_Equipment.csv:4:12\n", "Row Pot_11L", "space before the opening quote", count=1)

    def test_a_comma_at_the_end_of_the_line(self):
        self.replace("Economy/DT_PackageSizes.csv", 'per gram."', 'per gram.",')
        self.assert_says("Row Gram", "Delete the comma at the end of the line", count=1)

    def test_a_dot_or_semicolon_where_the_comma_goes(self):
        for typed in ("3.5.35", "3.5;35"):
            with self.subTest(typed=typed):
                self.replace("Economy/DT_PackageSizes.csv", "an eighth,3.5,35,", f"an eighth,{typed},")
                self.assert_says("Row Eighth", "one cell too few", "3.5,35", "Grams and StreetPriceUSD", count=1)
                self.replace("Economy/DT_PackageSizes.csv", f"an eighth,{typed},", "an eighth,3.5,35,")

    def test_two_rows_on_one_line(self):
        self.replace("Economy/DT_PackageSizes.csv", '"A quarter ounce. Lenny\'s usual."\nHalf,', "Half,")
        self.assert_says("Data/Economy/DT_PackageSizes.csv:4:1", "two rows", "in front of Half and press Enter", count=1)

    def test_two_rows_on_one_line_after_a_quote(self):
        self.replace("Economy/DT_PackageSizes.csv", 'per gram."\nEighth,', 'per gram."Eighth,')
        self.assert_says("Data/Economy/DT_PackageSizes.csv:2", "in front of Eighth and press Enter", count=1)

    def test_a_line_that_isnt_a_row(self):
        for typed, says in (("   ", "only spaces"), ("# cheaper for the demo", "no comments"), ("// cheaper", "no comments")):
            with self.subTest(typed=typed):
                self.replace("Economy/DT_PackageSizes.csv", "\nEighth,", f"\n{typed}\nEighth,")
                self.assert_says("Data/Economy/DT_PackageSizes.csv:3:1", says, "Delete", count=1)
                self.replace("Economy/DT_PackageSizes.csv", f"\n{typed}\nEighth,", "\nEighth,")

    def test_both_versions_of_a_git_conflict(self):
        self.replace("Economy/DT_PackageSizes.csv", "Eighth,1,an eighth,3.5,35,",
                     "<<<<<<< HEAD\nEighth,1,an eighth,3.5,40,\n=======\nEighth,1,an eighth,3.5,35,\n>>>>>>> main\n")
        self.assert_says("Data/Economy/DT_PackageSizes.csv:3", "Git left two versions", "Ask Claude", count=1)


class OneMistakeOneMessage(Workshop):
    """A slip in one file doesn't send anybody to change a cell that was right."""

    def test_a_row_that_cant_be_read_isnt_missed_by_other_tables(self):
        self.replace("Growing/DT_PlantRules.csv", "\nVersionOne,", "\nVersion One,")
        self.assert_says("Data/Growing/DT_PlantRules.csv", "Put VersionOne.", count=1)

    def test_a_damaged_first_line_comes_first(self):
        self.replace("Economy/DT_PackageSizes.csv", "DisplayName,Grams,", "DisplayName,")
        out = self.assert_says("Data/Economy/DT_PackageSizes.csv:1:1", "the column Grams is missing", count=1)
        self.assertNotIn("1.12", out)

    def test_a_first_line_that_is_gone(self):
        path = self.root / "Data/Economy/DT_PackageSizes.csv"
        path.write_text(path.read_text(encoding="utf-8").split("\n", 1)[1], encoding="utf-8")
        self.assert_says("Data/Economy/DT_PackageSizes.csv:1:1", "Name,Version,DisplayName", count=1)

    def test_one_more_row_is_a_row(self):
        self.set_cell("Economy/DT_PackageSizes.csv", "Gram", "StreetPriceUSD", "$1")
        for row in ("Eighth", "Quarter", "Half"):
            self.set_cell("Economy/DT_PackageSizes.csv", row, "StreetPriceUSD", "$1")
        self.assert_says("1 more row has a problem in column StreetPriceUSD: Half.")


class WhatTheGameNeeds(Workshop):
    """Each of these used to pass the check, and then the game refused the table when it started."""

    def test_a_price_nobody_can_pay(self):
        self.set_cell("Core/DT_GameRules.csv", "VersionOne", "PlayerMinPricePerGramUSD", "0")
        self.assert_says("Row VersionOne, column PlayerMinPricePerGramUSD: 0 is too low.", count=1)

    def test_a_customer_who_pays_nothing(self):
        self.set_cell("Economy/DT_Customers.csv", "Lenny", "PaysPerGramUSD", "0")
        self.assert_says("Row Lenny, column PaysPerGramUSD: 0 is too low.", count=1)

    def test_a_bill_by_the_unit_in_version_one(self):
        self.set_cell("Economy/DT_Bills.csv", "Rent", "PricePerUnitUSD", "2")
        self.assert_says("Row Rent, column PricePerUnitUSD", "version 2", "Put 0", count=1)

    def test_a_pot_that_is_never_too_wet(self):
        self.set_cell("Growing/DT_PlantRules.csv", "VersionOne", "WaterComfortMax", "1")
        self.assert_says("Row VersionOne, column WaterComfortMax: 1 has to be below 1.", count=1)

    def test_a_room_that_never_dries_a_jar(self):
        self.set_cell("Growing/DT_PlantRules.csv", "Standard", "RoomMoisture", "0.5")
        self.assert_says("Row Standard, column RoomMoisture: 0.5 has to be below DryMoisture", count=1)

    def test_quality_that_nothing_counts_toward(self):
        for column in ("WeightPotency", "WeightAroma", "WeightLook", "WeightSmoothness", "WeightSafety", "WeightConsistency"):
            self.set_cell("Growing/DT_PlantRules.csv", "VersionOne", column, "0")
        self.assert_says("Row VersionOne, column WeightPotency", "above 0", count=1)

    def test_genetics_that_couldnt_work(self):
        for column, value in (("PollenFromFlowerProgress", "1"), ("AutoflowerYieldShare", "0"), ("CloneRootDays", "0"), ("CloneSeedlingShare", "0"),
                              ("RegularFemaleChancePercent", "0"), ("RegularFemaleChancePercent", "100")):
            with self.subTest(column=column, value=value):
                was = check_data.read_table(REPO / "Data/Growing/DT_GeneticsRules.csv").rows["Standard"][column]
                self.set_cell("Growing/DT_GeneticsRules.csv", "Standard", column, value)
                self.assert_says(f"Row Standard, column {column}: ", count=1)
                self.set_cell("Growing/DT_GeneticsRules.csv", "Standard", column, was)

    def test_packets_true_to_type_without_genes(self):
        self.set_cell("Growing/DT_GeneticsRules.csv", "VersionOne", "bTrueToType", "True")
        self.assert_says("Row VersionOne, column bTrueToType: is True, and only plants with genes can come true to type", count=1)

    def test_two_heat_levels_that_start_together(self):
        self.set_cell("Heat/DT_HeatLevels.csv", "Noticed", "MinHeat", "0")
        self.assert_says("Row Noticed, column MinHeat: 0 has to be above", count=1)

    def test_a_top_skill_level_below_a_milestone(self):
        self.set_cell("Progression/DT_SkillRules.csv", "VersionOne", "MaxSkillLevel", "9")
        self.assert_says("Row VersionOne, column MaxSkillLevel: 9 is below", "DT_SkillMilestones", "Put 10", count=1)

    def test_people_in_the_hallway(self):
        people, routines = "Hallway/DT_HallPeople.csv", "Hallway/DT_HallRoutines.csv"
        visits, reactions = "Hallway/DT_HallVisits.csv", "Hallway/DT_HallReactions.csv"
        for table, row, column, value, says in (
                (people, "Lenny", "IfBusy", "Home", "ComesFrom is Stairs"),
                (people, "Lenny", "ComesFrom", "Unit4A", "Put Home"),
                (routines, "Doreen_Paper", "FromHour", "8", "has to be below ToHour (7.5)"),
                (routines, "Doreen_SleepsLate", "VaryMinutes", "10", "past midnight"),
                (routines, "Doreen_Paper", "FromHour", "6", "overlaps Doreen_SleepsLate"),
                (visits, "Doreen_Welcome", "FromHour", "12", "Doreen can be away then, in her routine Doreen_Route"),
                (visits, "Doreen_Welcome", "WaitMinutes", "0", "answer the door"),
                (visits, "Plumber_Collect", "Day", "3", "Cause is"),
                (visits, "Doreen_Comment", "Cause", "StoryDay", "Put the day"),
                (reactions, "Lenny_Smell", "Where", "Asleep", "notice")):
            with self.subTest(row=row, column=column, value=value):
                path = self.root / "Data" / table
                was = path.read_text(encoding="utf-8")
                self.set_cell(table, row, column, value)
                self.assert_says(f"Row {row}, column ", says.replace("her routine", "the routine"))
                path.write_text(was, encoding="utf-8")

    def test_a_knock_needs_its_caption(self):
        people, captions = "Hallway/DT_HallPeople.csv", "UI/DT_SoundCaptions.csv"
        for table, row, column, value, says in (
                (people, "Lenny", "Knock", "Leny", "needs a row Knock_Leny in DT_SoundCaptions, for players who can't hear it. Did you mean Knock_Lenny?"),
                (people, "Lenny", "Knock", "Police", "Knock_Police only arrives in demo version 2"),
                (captions, "Knock_Lenny", "Version", "3", "Knock_Lenny only arrives in demo version 3")):
            with self.subTest(row=row, column=column, value=value):
                path = self.root / "Data" / table
                was = path.read_text(encoding="utf-8")
                self.set_cell(table, row, column, value)
                self.assert_says("Row Lenny, column Knock: ", says, count=1)
                path.write_text(was, encoding="utf-8")

    def test_a_caption_needs_its_sound(self):
        for row, sound, wanted in (("PhoneBuzz", "MS_PhoneBuz", "SW_PhoneBuz_01.wav"), ("ScaleBeep", "SW_ScaleBeep", "SW_ScaleBeep.wav"),
                                   ("ScaleBeep", "MS_Scale_Beep", "SW_Scale_Beep_01.wav")):
            with self.subTest(sound=sound):
                self.set_cell("UI/DT_SoundCaptions.csv", row, "Sound", sound)
                self.assert_says(f"Row {row}, column Sound: there is no {wanted} under SourceArt", count=1)
                shutil.copy(REPO / "Data/UI/DT_SoundCaptions.csv", self.root / "Data/UI")

    def test_a_hiding_spot(self):
        gear, rules = "Growing/DT_Equipment.csv", "Crafting/DT_StashRules.csv"
        for table, row, column, value, says in (
                (gear, "Stash_Floorboard", "SizeLiters", "0", "holds nothing"),
                (gear, "Stash_Floorboard", "EffectAmount", "0", "hides nothing"),
                (gear, "Stash_Floorboard", "EffectAmount", "100", "below 100"),
                (rules, "Demo", "Version", "3", "Stash_Floorboard arrives in version 2. Put 2"),
                (rules, "Demo", "LitersPer100Grams", "2", "DT_RoadRules (Stage3 and Update1) says 1. Put 1")):
            with self.subTest(column=column, value=value):
                path = self.root / "Data" / table
                was = path.read_text(encoding="utf-8")
                self.set_cell(table, row, column, value)
                self.assert_says(f"Row {row}, column {column}: ", says, count=1)
                path.write_text(was, encoding="utf-8")

    def test_a_hiding_spot_without_its_rules(self):
        self.replace("Crafting/DT_StashRules.csv", "\nDemo,", "\nDemos,")
        self.assert_says("Data/Crafting/DT_StashRules.csv", "needs a row named Demo", count=1)

    def test_new_work_that_looks_new(self):
        stash, recipes = "Crafting/DT_StashRules.csv", "Crafting/DT_Recipes.csv"
        for table, row, column, value, where, says in (
                (stash, "Demo", "FreshConcealmentPercent", "100", "Demo, column FreshConcealmentPercent", "as hard to find as old work"),
                (recipes, "Age_FloorStash", "Input1", "PryBar", "Stash_Floorboard: ", "no Build recipe takes it in and gives it back")):
            with self.subTest(column=column, value=value):
                path = self.root / "Data" / table
                was = path.read_text(encoding="utf-8")
                self.set_cell(table, row, column, value)
                self.assert_says(f"Row {where}", says, count=1)
                path.write_text(was, encoding="utf-8")

    def test_new_work_that_never_looks_new_needs_no_aging(self):
        self.set_cell("Crafting/DT_StashRules.csv", "Demo", "FreshDays", "0")
        self.set_cell("Crafting/DT_StashRules.csv", "Demo", "FreshConcealmentPercent", "100")
        result = self.run_check()
        self.assertEqual((result.returncode, result.stderr), (0, ""), result.stdout)

    def test_aging_a_stash_doesnt_count_as_building_it(self):
        self.set_cell("Crafting/DT_Recipes.csv", "Build_FloorStash", "Output", "SmallBox")
        self.assert_says("Row Stash_Floorboard, column Kind", "nobody could make it", count=1)

    def test_cash_bricks(self):
        cash, recipes, stash = "Economy/DT_CashRules.csv", "Crafting/DT_Recipes.csv", "Crafting/DT_StashRules.csv"
        for table, row, column, value, where, says in (
                (cash, "Demo", "Version", "4", "Demo, column Version", "Band_Cash arrives in version 3. Put 3"),
                (cash, "Demo", "BrickLitersPer1000USD", "0.12", "Demo, column BrickLitersPer1000USD", "0.12 loose (DT_StashRules)"),
                (stash, "Demo", "LitersPer1000USD", "0.05", "Demo, column BrickLitersPer1000USD", "0.05 loose (DT_StashRules)"),
                (cash, "Demo", "CountMinutesPerBrick", "2", "Demo, column CountMinutesPerBrick", "takes 2 minutes loose"),
                (recipes, "Band_Cash", "Input1Amount", "10", "Demo, column CountMinutesPerBrick", "takes 0.2 minutes loose"),
                (recipes, "Band_Cash", "Input1", "SmallBox", "Band_Cash, column Input1", "Put LooseCash")):
            with self.subTest(table=table, column=column, value=value):
                path = self.root / "Data" / table
                was = path.read_text(encoding="utf-8")
                self.set_cell(table, row, column, value)
                self.assert_says(f"Row {where}: ", says, count=1)
                path.write_text(was, encoding="utf-8")

    def test_cash_bricks_without_their_rules_or_their_recipe(self):
        self.replace("Economy/DT_CashRules.csv", "\nDemo,", "\nDemos,")
        self.replace("Crafting/DT_Recipes.csv", "\nBand_Cash,", "\nBand_Money,")
        self.replace("Crafting/DT_RecipeSteps.csv", ",3,Band_Cash,", ",3,Band_Money,")
        self.replace("Crafting/DT_RecipeLearning.csv", ",3,Band_Cash,", ",3,Band_Money,")
        self.assert_says("Data/Economy/DT_CashRules.csv", "needs a row named Demo", "Data/Crafting/DT_Recipes.csv", "needs a recipe named Band_Cash", count=2)

    def test_free_samples(self):
        trust, recipes, steps = "Economy/DT_TrustRules.csv", "Crafting/DT_Recipes.csv", "Crafting/DT_RecipeSteps.csv"
        for table, row, column, value, where, says in (
                (trust, "Demo", "SampleMinGrams", "0.6", "Demo, column SampleMinGrams", "Bag_Sample aims for 0.5 g"),
                (trust, "Demo", "SampleMinGrams", "0.47", "Demo, column SampleMinGrams", "0.45 or less"),
                (recipes, "Bag_Sample", "Input1Amount", "1", "Bag_Sample, column Input1Amount", "Put 0.5"),
                (steps, "Bag_Sample_1", "Target", "0.8", "Bag_Sample, column Input1Amount", "Put 0.8")):
            with self.subTest(table=table, column=column, value=value):
                path = self.root / "Data" / table
                was = path.read_text(encoding="utf-8")
                self.set_cell(table, row, column, value)
                self.assert_says(f"Row {where}: ", says, count=1)
                path.write_text(was, encoding="utf-8")

    def test_free_samples_without_their_recipe(self):
        for table in ("Crafting/DT_Recipes.csv", "Crafting/DT_RecipeSteps.csv", "Crafting/DT_RecipeLearning.csv"):
            path = self.root / "Data" / table
            path.write_text(path.read_text(encoding="utf-8").replace("Bag_Sample", "Bag_Free"), encoding="utf-8")
        self.assert_says("Data/Crafting/DT_Recipes.csv", "needs a recipe named Bag_Sample", count=1)

    def test_pre_rolls(self):
        rules, recipes, grades = "Economy/DT_PreRollRules.csv", "Crafting/DT_Recipes.csv", "Economy/DT_GradePrices.csv"
        for table, row, column, value, where, says in (
                (rules, "Demo", "Version", "5", "Demo, column Version", "Roll_PreRolls arrives in version 4"),
                (rules, "Demo", "PriceUSD", "4.5", "Demo, column PriceUSD", "up to $4.6 for it in a bag"),
                (rules, "Demo", "PriceUSD", "6.5", "Demo, column PriceUSD", "Mids bring $6.3 in a bag"),
                (recipes, "Roll_PreRolls", "Input1Amount", "12", "Demo, column PriceUSD", "is 5, which is $2.5 for a gram of Shake"),
                (grades, "Shake", "PriceMultiplier", "0.5", "Demo, column PriceUSD", "up to $5.75 for it in a bag"),
                (recipes, "Roll_PreRolls", "Input1", "TrimWaste", "Roll_PreRolls, column Input1", "Put Buds"),
                (recipes, "Roll_PreRolls", "Output", "Bag", "Roll_PreRolls, column Output", "Put PreRoll")):
            with self.subTest(table=table, column=column, value=value):
                path = self.root / "Data" / table
                was = path.read_text(encoding="utf-8")
                self.set_cell(table, row, column, value)
                self.assert_says(f"Row {where}: ", says, count=1)
                path.write_text(was, encoding="utf-8")

    def test_pre_rolls_without_their_rules_or_their_recipe(self):
        self.replace("Economy/DT_PreRollRules.csv", "\nDemo,", "\nDemos,")
        for table in ("Crafting/DT_Recipes.csv", "Crafting/DT_RecipeSteps.csv", "Crafting/DT_RecipeLearning.csv", "Progression/DT_SkillXp.csv"):
            path = self.root / "Data" / table
            path.write_text(path.read_text(encoding="utf-8").replace("Roll_PreRolls", "Roll_Something"), encoding="utf-8")
        self.assert_says("Data/Economy/DT_PreRollRules.csv", "needs a row named Demo", "Data/Crafting/DT_Recipes.csv", "needs a recipe named Roll_PreRolls", count=2)

    def test_bigger_bags_go_up_and_cost_less(self):
        customers, sizes = "Economy/DT_Customers.csv", "Economy/DT_PackageSizes.csv"
        for table, row, column, value, where, says in (
                (customers, "Lenny", "TopOrder", "Eighth", "Lenny, column TopOrder", "no bigger than their usual"),
                (customers, "Undercover", "TopOrder", "Ounce", "Undercover, column TopOrder", "has to be None"),
                (sizes, "Ounce", "PriceShare", "0.7", "Ounce, column PriceShare", "a bigger bag would cost more a gram")):
            with self.subTest(table=table, column=column, value=value):
                path = self.root / "Data" / table
                was = path.read_text(encoding="utf-8")
                self.set_cell(table, row, column, value)
                self.assert_says(f"Row {where}: ", says, count=1)
                path.write_text(was, encoding="utf-8")

    def test_haggling(self):
        reasons, customers = "Economy/DT_HaggleReasons.csv", "Economy/DT_Customers.csv"
        for table, row, column, value, where, says in (
                (reasons, "Regular", "OfferOff", "0", "Regular, column OfferOff", "they'd push for nothing"),
                (reasons, "LooksSmall", "bCanBluff", "False", "LooksSmall, column bCanBluff", "Put True"),
                (reasons, "LooksSmall", "Where", "Either", "LooksSmall, column Where", "Put Door"),
                (customers, "Undercover", "DiscountTryChance", "0.2", "Undercover, column DiscountTryChance", "bNeverHaggles is True"),
                (customers, "Undercover", "bNeverHaggles", "False", "Undercover, column bNeverHaggles", "how the player can tell")):
            with self.subTest(table=table, column=column, value=value):
                path = self.root / "Data" / table
                was = path.read_text(encoding="utf-8")
                self.set_cell(table, row, column, value)
                self.assert_says(f"Row {where}: ", says, count=1)
                path.write_text(was, encoding="utf-8")

    def test_haggling_lines(self):
        self.set_cell("Economy/DT_Customers.csv", "Kai", "PayDay", "Monday")
        self.assert_says("Data/Story/DT_Barks.csv", "a Kai line for Push_ShortOnCash that doesn't say Monday", count=2)
        self.assert_says("Data/Story/DT_Barks.csv", "a Kai line for Push_ShortOnCashText that doesn't say Monday", count=2)
        self.set_cell("Economy/DT_Customers.csv", "Nadia", "BluffShare", "0.1")
        self.assert_says("Data/Story/DT_Barks.csv", "needs a Nadia line with Situation Push_LooksSmall and Channel Door", count=3)

    def test_haggling_with_no_reason_that_can_be_true(self):
        table = "Economy/DT_HaggleReasons.csv"
        for row in ("ShortOnCash", "Regular", "LastWasLight", "NotAsGood", "RoundBills"):
            self.set_cell(table, row, "Weight", "0")
        self.assert_says("Data/Economy/DT_HaggleReasons.csv", "needs a reason with a Weight above 0 that can be true", count=1)

    def test_haggling_switched_on_needs_something_to_push_with_and_somebody_who_does(self):
        rules, reasons, customers = "Core/DT_GameRules.csv", "Economy/DT_HaggleReasons.csv", "Economy/DT_Customers.csv"
        self.set_cell(rules, "GrowersCut", "bDiscountTries", "True")
        where = "Row GrowersCut, column bDiscountTries: "
        path = self.root / "Data" / reasons
        was = path.read_text(encoding="utf-8")
        for row in ("ShortOnCash", "Regular", "LooksSmall", "LastWasLight", "NotAsGood", "RoundBills"):
            self.set_cell(reasons, row, "Version", "2")
        self.assert_says(where, "nothing to push with", count=2) # the Phone row follows GrowersCut's
        path.write_text(was, encoding="utf-8")
        with open(self.root / "Data" / customers, newline="", encoding="utf-8") as table:
            names = [row["Name"] for row in csv.DictReader(table) if row["Version"] == "1"]
        for name in names:
            self.set_cell(customers, name, "DiscountTryChance", "0")
        self.assert_says(where, "nobody would ever push", count=2)

    def test_haggling_numbers_and_words_stay_in_the_models_ranges(self):
        for table, row, column, value in (("Economy/DT_HaggleReasons.csv", "Regular", "Offer", "Half"),
                                          ("Economy/DT_HaggleRules.csv", "Demo", "ThinBagUrge", "0.5"),
                                          ("Economy/DT_Customers.csv", "Lenny", "BluffShare", "1.5")):
            with self.subTest(table=table, column=column):
                path = self.root / "Data" / table
                was = path.read_text(encoding="utf-8")
                self.set_cell(table, row, column, value)
                self.assert_says(f"Row {row}, column {column}: ", count=1)
                path.write_text(was, encoding="utf-8")

    def test_a_row_version_one_cant_do_without(self):
        # Nothing else in the tables points at it, and after a commit git doesn't miss it either.
        self.replace("Economy/DT_Bills.csv", "Rent,1,", "Rents,1,")
        self.assert_says("Data/Economy/DT_Bills.csv", "has no row Rent, and version one needs it", "put Rent back", count=1)

    def test_every_row_version_one_cant_do_without(self):
        for table, rows in check_data.NEEDED.items():
            path = self.root / "Data" / table
            text = path.read_text(encoding="utf-8")
            for row in rows:
                with self.subTest(table=table, row=row):
                    path.write_text("".join(line for line in text.splitlines(True) if not line.startswith(f"{row},")), encoding="utf-8")
                    self.assertIn(f"has no row {row}", self.assert_says(f"Data/{table}"))
                    path.write_text(text.replace(f"\n{row},1,", f"\n{row},2,"), encoding="utf-8")
                    self.assert_says(f"Row {row}, column Version", "Put 1")
            path.write_text(text, encoding="utf-8")


class NotTooStrict(Workshop):
    def test_rent_every_two_weeks_is_only_a_note(self):
        # The week on bail comes in stage 2. Version one has no use for it, so it can't stop anybody tuning the rent.
        self.set_cell("Economy/DT_Bills.csv", "Rent", "IntervalDays", "14")
        self.assert_fine("Rent in Data/Economy/DT_Bills.csv", "14 days", "BailWeekDays")

    def test_one_fixed_price(self):
        self.set_cell("Core/DT_GameRules.csv", "VersionOne", "PlayerMinPricePerGramUSD", "10")
        self.set_cell("Core/DT_GameRules.csv", "VersionOne", "PlayerMaxPricePerGramUSD", "10")
        self.set_cell("Core/DT_GameRules.csv", "VersionOne", "StartingPricePerGramUSD", "10")
        self.assert_fine()


class StatsAndAchievements(Workshop):
    """docs/design/achievements.md: what the game counts, and what it gives an achievement for."""

    STATS = "Progression/DT_TrackedStats.csv"
    ACHIEVEMENTS = "Progression/DT_Achievements.csv"

    def add_achievements(self, count, **cells):
        """More rows like The Usual, each with its own name."""
        path = self.root / "Data" / self.ACHIEVEMENTS
        header, *lines = cells_of(path.read_text(encoding="utf-8"))
        usual = next(line for line in lines if line[0] == "TheUsual")
        out = io.StringIO()
        for index in range(count):
            row = {**dict(zip(header, usual)), "Name": f"Extra{index}", "DisplayName": f"Extra {index}", **cells}
            csv.writer(out, lineterminator="\n").writerow(row.values())
        path.write_text(path.read_text(encoding="utf-8") + out.getvalue(), encoding="utf-8")

    def test_the_design_page_lists_every_achievement_as_the_table_has_it(self):
        page = (REPO / "docs/design/achievements.md").read_text(encoding="utf-8")
        for name, row in check_data.read_table(REPO / "Data" / self.ACHIEVEMENTS).rows.items():
            self.assertIn(f"| {row['DisplayName']} | {row['Description']} |", page, f"{name} in docs/design/achievements.md")

    def test_a_title_about_a_stat_nobody_keeps(self):
        self.set_cell("Progression/DT_Titles.csv", "FairWeight", "Stat", "FullBagsShare")
        self.assert_says("DT_Titles.csv", 'there is no row "FullBagsShare" in DT_TrackedStats', "FullBagShare", count=1)

    def test_a_stat_from_a_name_the_code_no_longer_has(self):
        self.set_cell(self.STATS, "BagsSold", "RecordedBy", "Economy/EconomyModel.h:SaleFinished")
        self.assert_says("Row BagsSold, column RecordedBy", '"SaleFinished" is not in Economy/EconomyModel.h any more', count=1)

    def test_a_stat_from_a_header_that_isnt_there(self):
        self.set_cell(self.STATS, "BagsSold", "RecordedBy", "Economy/SalesModel.h:SaleCompleted")
        self.assert_says('no header "Economy/SalesModel.h"', count=1)

    def test_a_stat_from_a_story_event_with_a_typo(self):
        self.set_cell(self.STATS, "SecretFound", "RecordedBy", "Story:Story.Secret.Fuond")
        self.assert_says('no event "Story.Secret.Fuond" in DT_StoryTags', "Story.Secret.Found", count=1)

    def test_a_stat_from_words(self):
        self.set_cell(self.STATS, "BagsSold", "RecordedBy", "the selling model")
        self.assert_says('"the selling model" is not a place a stat can come from', count=1)

    def test_a_stat_nothing_records_has_to_say_so(self):
        self.set_cell(self.STATS, "LicenseHeld", "Missing", "")
        self.assert_says("Row LicenseHeld, column Missing", "Say what the simulation still has to record", count=1)

    def test_a_stat_nothing_uses(self):
        self.set_cell(self.STATS, "BagsSold", "bOnEndCard", "False")
        self.set_cell(self.ACHIEVEMENTS, "OpenForBusiness", "Stat", "PlantsHarvested")
        self.assert_says("Row BagsSold", "kept but never used", count=1)

    def test_an_achievement_that_comes_before_its_stat(self):
        self.set_cell(self.ACHIEVEMENTS, "StillHere", "Stat", "ProblemsCured")
        self.assert_says("Row StillHere, column Stat", "ProblemsCured only arrives in demo version 4", count=1)

    def test_an_achievement_everybody_would_earn_on_the_first_night(self):
        self.set_cell(self.ACHIEVEMENTS, "SomethingAboutMitch", "JudgedAt", "DayEnd")
        self.assert_says("Row SomethingAboutMitch, column JudgedAt", "earned on the first night", count=1)

    def test_an_achievement_that_needs_nothing(self):
        self.set_cell(self.ACHIEVEMENTS, "FirstThousand", "Threshold", "0")
        self.assert_says("Row FirstThousand, column Threshold", "reached before anybody plays", count=1)

    def test_an_achievement_for_an_average(self):
        self.set_cell(self.ACHIEVEMENTS, "TenGrand", "Stat", "FullBagShare")
        self.assert_says("Row TenGrand, column Stat", "Averages are for titles", count=1)

    def test_a_yes_or_no_with_a_number(self):
        self.set_cell(self.ACHIEVEMENTS, "HiMom", "Threshold", "3")
        self.assert_says("Row HiMom, column Threshold", "is a yes or no", count=1)

    def test_a_closest_call_the_wrong_way_round(self):
        self.set_cell(self.ACHIEVEMENTS, "CuttingItFine", "Comparison", "AtLeast")
        self.assert_says("Row CuttingItFine, column Comparison", "keeps the lowest", count=1)

    def test_moving_up_before_the_demo_can_end_that_way(self):
        self.set_cell(self.ACHIEVEMENTS, "Enough", "JudgedAt", "MoveUp")
        self.assert_says("Row Enough, column Version", "endings arrive in demo version 6", count=1)

    def test_no_achievement_for_selling_to_someone_in_trouble(self):
        self.set_cell(self.STATS, "TroubleEased", "RecordedBy", "Story:Story.Lenny.SoldAnyway")
        self.assert_says("Row NotTonight, column Stat", "no achievement is ever given for that", count=1)

    def test_no_achievement_for_using_product(self):
        self.set_cell(self.STATS, "TroubleEased", "RecordedBy", "Story:Smoke.Shared")
        self.assert_says("Row NotTonight, column Stat", "no achievement is ever given for that", count=2)     # the story has no such event either

    def test_names_suit_all_ages(self):
        self.set_cell(self.ACHIEVEMENTS, "TopShelf", "DisplayName", "High Times")
        self.assert_says("Row TopShelf, column DisplayName", 'says "High"', count=1)

    def test_two_achievements_with_one_name(self):
        self.set_cell(self.ACHIEVEMENTS, "TopShelf", "DisplayName", "enough")
        self.assert_says('is also the name of', count=1)

    def test_a_description_that_doesnt_fit(self):
        self.set_cell(self.ACHIEVEMENTS, "TopShelf", "Description", "Grow " + "and grow " * 12 + "a batch.")
        self.assert_says("Row TopShelf, column Description", "100 is the most that fits", count=1)

    def test_more_achievements_than_steam_gives_a_new_game(self):
        self.add_achievements(43, Release="Update2")
        self.assert_says("has 101 rows, and Steam gives a new game 100", count=1)

    def test_a_launch_that_leaves_the_updates_no_room(self):
        self.add_achievements(7)
        self.assert_says("has 61 achievements by Early Access", count=1)

    def test_mostly_about_money(self):
        for row in ("ItsSunday", "HiMom", "GoodForIt", "WhatSmell", "ColdCase", "PlantDoctor"):
            self.set_cell(self.ACHIEVEMENTS, row, "Path", "Money")
        self.assert_says("has 11 Money achievements out of 54", "At most 20% are for money", count=1)

    def test_a_way_to_play_that_is_left_out(self):
        for row in ("OnTheBooks", "Enough"):
            self.set_cell(self.ACHIEVEMENTS, row, "Path", "GettingBy")
        self.assert_says("has only 3 achievements for StayingSmall", count=1)


class TablesThatArentFiles(Workshop):
    def test_a_folder_or_a_looping_link_where_a_table_goes(self):
        table = self.root / "Data/Economy/DT_Bills.csv"
        for put_there in (table.mkdir, lambda: table.symlink_to(table.name)):
            table.unlink()
            put_there()
            self.assert_says("Data/Economy/DT_Bills.csv", "is a folder or a broken link, not a table")
            table.rmdir() if table.is_dir() else table.unlink()
            table.touch()


class RowsTheScriptsLookUp(Workshop):
    def test_every_one_is_in_its_table(self):
        for relative, needed in check_data.LOOKED_UP.items():
            names = [line[0] for line in cells_of((REPO / "Data" / relative).read_text(encoding="utf-8"))[1:]]
            self.assertEqual([name for name in needed if name not in names], [], relative)

    def test_a_renamed_one_is_named(self):
        for relative, needed in check_data.LOOKED_UP.items():
            path = self.root / "Data" / relative
            original = path.read_text(encoding="utf-8")
            name = list(needed)[-1]
            with self.subTest(table=relative, row=name):
                self.replace(relative, f"\n{name},", f"\n{name}Zz,")
                try:
                    self.assert_says(Path(relative).stem, name)     # the table and the row, however it is put
                finally:
                    path.write_text(original, encoding="utf-8")

    def test_the_word_the_game_reads_as_no_name(self):
        self.replace("Economy/DT_Customers.csv", "\nLenny,", "\nnone,")
        self.assert_says('the row name "none" has to be one word')


class WhatCustodyRefuses(Workshop):
    def test_hours_that_run_backwards(self):
        for name in ("BondCalls", "DeputyVisits"):
            self.set_cell("Custody/DT_Conditions.csv", name, "FromHour", "22")
            self.set_cell("Custody/DT_Conditions.csv", name, "ToHour", "22")
            self.assert_says(f"Row {name}, column FromHour: is 22, and it has to be before ToHour (22)")

    def test_one_hour_is_enough(self):
        self.set_cell("Custody/DT_Conditions.csv", "DeputyVisits", "FromHour", "21")
        self.set_cell("Custody/DT_Conditions.csv", "DeputyVisits", "ToHour", "22")
        self.assertEqual(self.run_check().returncode, 0)

    def test_a_bond_that_takes_more_than_the_whole_bail_off(self):
        self.set_cell("Custody/DT_PhoneCalls.csv", "Bondsman", "EffectAmount", "101")
        self.assert_says("Data/Custody/DT_PhoneCalls.csv", "Row Bondsman, column EffectAmount: is 101", "at most 100 percent", count=1)
        self.set_cell("Custody/DT_PhoneCalls.csv", "Bondsman", "EffectAmount", "100")
        self.assertEqual(self.run_check().returncode, 0)


class VisitsPastMidnight(Workshop):
    VISITS, ROUTINES = "Hallway/DT_HallVisits.csv", "Hallway/DT_HallRoutines.csv"

    def comment(self, **cells):
        for column, value in cells.items():
            self.set_cell(self.VISITS, "Doreen_Comment", column, value)

    def assert_allowed(self):
        result = self.run_check()
        self.assertEqual(result.returncode, 0, result.stdout)

    def test_a_wait_meets_the_next_nights_sleep(self):
        self.comment(FromHour="23.5", ToHour="23.9", WaitMinutes="30")   # until 00:24, and Doreen_SleepsLate starts at 00:00
        self.assert_says("Row Doreen_Comment, column FromHour", "past midnight", "Doreen_SleepsLate")

    def test_the_minute_the_next_nights_sleep_starts(self):
        self.set_cell(self.ROUTINES, "Doreen_LightsOut", "Place", "Peephole")
        self.set_cell(self.ROUTINES, "Doreen_SleepsLate", "FromHour", "0.1")     # 00:06
        self.comment(FromHour="23", ToHour="23.5", WaitMinutes="36", IfNoAnswer="Leaves")
        self.assert_allowed()
        self.comment(WaitMinutes="37")
        self.assert_says("Row Doreen_Comment, column FromHour", "past midnight")

    def test_a_note_takes_a_minute(self):
        self.set_cell(self.ROUTINES, "Doreen_Paper", "Place", "Out")    # from 07:10, VaryMinutes counted
        for column, value in (("FromHour", "7"), ("ToHour", str(429 / 60))):
            self.set_cell(self.VISITS, "Doreen_CommentNote", column, value)
        self.assert_allowed()
        self.set_cell(self.VISITS, "Doreen_CommentNote", "ToHour", str(430 / 60))
        self.assert_says("Row Doreen_CommentNote, column FromHour", "Doreen_Paper")

    def test_a_note_after_the_wait_takes_a_minute_too(self):
        self.comment(FromHour="22", ToHour="22.75", WaitMinutes="30", IfNoAnswer="Leaves")   # gone by 23:15, as her lights go out
        self.assert_allowed()
        self.comment(IfNoAnswer="Note")
        self.assert_says("Row Doreen_Comment, column FromHour", "Doreen_LightsOut")

    def test_half_a_minute_rounds_up_as_in_the_game(self):
        self.comment(FromHour="22", ToHour="22.875", WaitMinutes="23", IfNoAnswer="Leaves")  # 22:53 and 23 minutes is 23:16
        self.assert_says("Row Doreen_Comment, column FromHour", "Doreen_LightsOut")


class RulesBetweenCells(Workshop):
    def test_a_grade_line_above_the_next_one(self):
        self.set_cell("Growing/DT_PlantRules.csv", "VersionOne", "GradeLoudMin", "95")
        self.assert_says("Row VersionOne, column GradeLoudMin: 95 has to be below GradeExoticMin (90)", count=1)

    def test_a_haggle_limit_below_the_usual_price(self):
        self.set_cell("Economy/DT_Customers.csv", "Lenny", "HaggleLimitPerGramUSD", "8")
        self.assert_says("Row Lenny", "PaysPerGramUSD", "HaggleLimitPerGramUSD (8)", count=1)

    def test_a_first_text_that_cant_come_before_its_hour(self):
        for hour in ("10", "19"):       # texts start at 10, and the first knock can come at 18
            self.set_cell("Core/DT_GameRules.csv", "VersionOne", "FirstTextBeforeHour", hour)
            self.assert_says(f"Row VersionOne, column FirstTextBeforeHour: {hour} has to be later than OrderTextFirstHour (10) and no later than "
                             "VisitFirstHour (18)", "Put 0 for not used", count=1)

    def test_weights_that_dont_add_up(self):
        self.set_cell("Economy/DT_Customers.csv", "Lenny", "LookWeight", "0.4")
        self.assert_says("Row Lenny", "add up to 1.2", count=1)

    def test_screen_text_that_doesnt_fit_its_box(self):
        rows = check_data.read_table(REPO / "Data/UI/DT_ScreenText.csv").rows
        verb = next(name for name, row in rows.items() if row["Kind"] == "Verb")
        self.set_cell("UI/DT_ScreenText.csv", verb, "Text", "Pick this up and put it down again")
        self.assert_says(f"Row {verb}, column Text: is 34 characters", "room for 24", count=1)

    def test_a_front_that_is_priced_in_two_tables(self):
        plan = (self.root / "Data/Fronts/DT_FrontPlans.csv").read_text(encoding="utf-8").splitlines()[1]
        name, _, rest = plan.split(",", 2)
        with (self.root / "Data/Money/DT_FrontTypes.csv").open("a", encoding="utf-8") as table:
            table.write(f"{name},{rest}\n")
        self.assert_says(f"Row {name}", "is in Data/Money/DT_FrontTypes.csv now", count=1)

    def test_a_front_to_run_in_the_demo(self):
        self.set_cell("Core/DT_GameRules.csv", "FullDemo", "FrontVisitRules", "Stage3")
        self.assert_says("Row FullDemo, column FrontVisitRules", "nobody runs a front in the one-room demo", count=1)

    def test_a_visit_that_ends_after_closing_time(self):
        self.set_cell("Fronts/DT_FrontVisitRules.csv", "Stage3", "VisitHour", "20")
        self.assert_says("Row Stage3, column VisitHour", "his wash takes 2 hours", count=1)

    def test_a_chore_that_finds_things_nowhere(self):
        self.set_cell("Fronts/DT_FrontChores.csv", "Mop", "FindPercent", "10")
        self.assert_says("Row Mop, column FindPercent", "Give both, or None and 0", count=1)

    def test_front_news_from_somebody_who_doesnt_know_it(self):
        self.set_cell("Fronts/DT_FrontWeeks.csv", "BoilerOut", "HeardFrom", "NightNurse")
        self.assert_says("Row Caretaker, column HearsAbout: BoilerOut isn't heard from Caretaker", count=1)

    def test_a_shop_whose_hours_dont_add_up_to_a_week(self):
        self.set_cell("Fronts/DT_FrontHours.csv", "Laundromat_10", "SundayPercent", "40")
        self.assert_says("Laundromat is open 7 to 21", "They should add up to 100", count=1)

    def test_an_investigator_whose_way_round_has_a_gap(self):
        self.set_cell("Fronts/DT_FrontVisit.csv", next(iter(check_data.read_table(REPO / "Data/Fronts/DT_FrontVisit.csv").rows)), "Order", "20")
        self.assert_says("Order must count 1, 2, 3 and so on", count=1)

    def test_an_attendant_who_lies(self):
        self.set_cell("Fronts/DT_FrontQuestions.csv", "Lorna_Good", "Story", "Best week ever.")
        self.assert_says("Row Lorna_Good, column Story", "The attendant never lies", count=1)

    def test_a_lamp_hangs_inside_its_chains_travel(self):
        self.set_cell("Growing/DT_Equipment.csv", "Lamp_GC75", "HangStartCm", "20")
        self.assert_says("Row Lamp_GC75, column HangStartCm", "has to be from HangMinCm (25) to HangMaxCm (140)", count=1)

    def test_a_chain_has_whole_notches(self):
        self.set_cell("Growing/DT_Equipment.csv", "Lamp_GC75", "HangStepCm", "7")
        self.assert_says("Row Lamp_GC75, column HangStepCm", "a whole number of notches", count=1)

    def test_only_a_lamp_hangs_and_only_a_can_pours(self):
        self.set_cell("Growing/DT_Equipment.csv", "Pot_11L", "HangMaxCm", "140")
        self.set_cell("Growing/DT_Equipment.csv", "Pot_11L", "PourPotSharePerSecond", "0.25")
        self.assert_says("Row Pot_11L, column HangMaxCm", "only a Light hangs on a chain", "Row Pot_11L, column PourPotSharePerSecond",
                         "only Watering gear pours", count=2)

    def test_the_can_has_to_pour(self):
        self.set_cell("Growing/DT_Equipment.csv", "WateringCan", "PourPotSharePerSecond", "0")
        self.assert_says("Row WateringCan, column PourPotSharePerSecond", "the can would never water the pot", count=1)

    def test_the_sun_sets_after_it_rises(self):
        self.set_cell("Core/DT_GameRules.csv", "VersionOne", "SunsetHour", "5")
        self.assert_says("Row VersionOne, column SunsetHour", "has to be later than SunriseHour (6)", count=1)

    def test_passing_out_comes_before_the_morning(self):
        self.set_cell("Core/DT_GameRules.csv", "VersionOne", "PassOutHour", "9")
        self.assert_says("Row VersionOne, column PassOutHour", "has to be earlier than WakeUpHour (7)", count=1)

    def test_the_phone_row_is_the_growers_cut_at_a_phones_pace(self):
        self.set_cell("Core/DT_GameRules.csv", "Phone", "StartingCashUSD", "80")
        self.assert_says("Row Phone, column StartingCashUSD: 80 differs from GrowersCut's 60", count=1)
        self.set_cell("Core/DT_GameRules.csv", "Phone", "StartingCashUSD", "60")
        self.set_cell("Core/DT_GameRules.csv", "Phone", "RealMinutesPerGameDay", "10")  # the pace may differ
        self.assert_fine()

    def test_an_early_first_visit_is_before_night(self):
        self.set_cell("Core/DT_GameRules.csv", "Phone", "FirstVisitHoursAfterText", "11")
        self.assert_says("Row Phone, column FirstVisitHoursAfterText", "is after NightStartHour (22)", count=1)

    def test_the_trim_game_asks_for_cuts(self):
        self.set_cell("Crafting/DT_RecipeSteps.csv", "Trim_Hand_1", "Repeats", "0")
        self.assert_says("Row Trim_Hand_1, column Repeats", "would ask for no cuts", count=1)

    def test_every_rule_points_at_a_place_in_a_file(self):
        # Every message of a rule starts with a file, and with a row where there is one.
        self.set_cell("Growing/DT_Equipment.csv", "Lamp_GC75", "LightOutput", "0")
        self.assert_says("Data/Growing/DT_Equipment.csv:3:", "Row Lamp_GC75, column LightOutput", count=1)


class PlacesToRentAndBuy(Workshop):
    """DT_PropertyRules, and what DT_Properties says about each place."""

    PLACES, RULES = "World/DT_Properties.csv", "World/DT_PropertyRules.csv"

    def test_the_demo_has_one_room(self):
        self.set_cell("Core/DT_GameRules.csv", "FullDemo", "PropertyRules", "Stage3")
        self.assert_says("Row FullDemo, column PropertyRules", "the one-room demo has one room", count=1)

    def test_plants_where_nothing_grows(self):
        self.set_cell(self.PLACES, "Ropewalk_LockUp", "PlantSpotsWired", "4")
        self.assert_says("Row Ropewalk_LockUp, column PlantSpots:", "tier 0 is nowhere to grow", "Row Ropewalk_LockUp, column PlantSpotsWired:")

    def test_a_grow_space_with_no_plants(self):
        for column in ("PlantSpots", "PlantSpotsWired"):
            self.set_cell(self.PLACES, "Ropewalk_GrowHouse", column, "0")
        self.assert_says("Row Ropewalk_GrowHouse, column PlantSpots", "every other tier has room for some", count=1)

    def test_fewer_plants_once_its_wired(self):
        self.set_cell(self.PLACES, "Calder_House", "PlantSpotsWired", "5")
        self.assert_says("Row Calder_House, column PlantSpotsWired", count=1)

    def test_money_to_move_in_that_is_all_deposit(self):
        self.set_cell(self.PLACES, "Ropewalk_LockUp", "UpfrontUSD", "170")
        self.assert_says("Row Ropewalk_LockUp, column UpfrontUSD", "less than a week's rent after the deposit", "Ask for $180 or more", count=1)
        for row in ("Stage3", "Update1", "Update2"):
            self.set_cell(self.RULES, row, "DepositPercent", "100")
        self.assert_says("Row Ropewalk_LockUp, column UpfrontUSD", "is all deposit")

    def test_a_letter_before_the_fee(self):
        self.set_cell(self.RULES, "Stage3", "LateFeeAfterDays", "8")
        self.assert_says("Row Stage3", "LateFeeAfterDays", "A landlord adds the fee before the letter", count=1)

    def test_a_first_search_that_takes_the_place(self):
        self.set_cell(self.RULES, "Stage3", "SearchesToLose", "1")
        self.assert_says("Row Stage3, column SearchesToLose", count=1)

    def test_a_bank_nobody_can_take_you_to_yet(self):
        self.set_cell(self.RULES, "Stage3", "LoanContact", "Realtor")
        self.assert_says("Row Stage3, column LoanContact", "only arrives in Update2", count=1)


class TheDeputysHour(Workshop):
    """The tables of the one-hour deputy test."""

    RULES, LEADS, HIDES, SPOTS = (f"Deputy/DT_Deputy{name}.csv" for name in ("Rules", "Leads", "Hides", "Spots"))

    def test_nobody_plays_the_other_side_in_the_game_itself(self):
        for preset in ("FullDemo", "FullGame"):
            self.set_cell("Core/DT_GameRules.csv", preset, "DeputyRules", "TestHour")
        self.assert_says("Row FullDemo, column DeputyRules", "Row FullGame, column DeputyRules", "in a preset of its own", count=2)

    def test_a_warning_after_everything_has_moved(self):
        self.set_cell(self.RULES, "TestHour", "NoticeWaryAt", "4")
        self.assert_says("Row TestHour, column NoticeWaryAt", "NoticeMovesAt (4)", count=1)

    def test_a_shift_past_midnight(self):
        self.set_cell(self.RULES, "TestHour", "ShiftStartHour", "20")
        self.assert_says("Row TestHour, column ShiftStartHour", "26:00", "18 or earlier", count=1)

    def test_a_witness_who_is_a_child(self):
        self.set_cell(self.LEADS, "Neighbor_2D", "WhoAge", "17")
        self.assert_says("Row Neighbor_2D, column WhoAge", "Everybody in the game is an adult", count=1)

    def test_a_neighbor_of_two_ages(self):
        self.set_cell(self.LEADS, "Doreen_4A", "WhoAge", "71")
        self.assert_says("Row Doreen_4A, column Who:", "make the name and the age the same", count=1)

    def test_a_card_checked_with_no_words_for_it(self):
        self.set_cell(self.LEADS, "Neighbor_2D", "FollowUp", "")
        self.assert_says("Row Neighbor_2D, column FollowUp", "what checking it finds", count=1)

    def test_two_stashes_told_by_one_lead(self):
        self.set_cell(self.HIDES, "Bath", "ToldBy", "Bin")
        self.assert_says("Row Bath, column ToldBy", "Bin already gives away Cereal", count=1)

    def test_a_stash_in_with_the_plants(self):
        self.set_cell(self.HIDES, "Bed", "CashSpot", "Closet")
        self.assert_says("Row Bed, column CashSpot", "with the plants", count=1)

    def test_a_stash_that_moves_nowhere(self):
        self.set_cell(self.HIDES, "Bed", "MovesTo", "Mattress")
        self.assert_says("Row Bed, column MovesTo", "somewhere else than ProductSpot", count=1)

    def test_the_loose_board_hides_as_well_as_it_does_for_you(self):
        self.set_cell("Growing/DT_Equipment.csv", "Stash_Floorboard", "EffectAmount", "60")
        self.assert_says("Row Floorboard, column Concealment", "Put 60", count=1)

    def test_a_judge_with_nothing_to_say(self):
        path = self.root / "Data/Deputy/DT_DeputyJudge.csv"
        lines = path.read_text(encoding="utf-8").splitlines(keepends=True)
        path.write_text("".join(line for line in lines if not line.startswith("Stale,")), encoding="utf-8")
        self.assert_says("Data/Deputy/DT_DeputyJudge.csv", "needs a row named Stale", count=1)


class TheLadder(Workshop):
    def test_a_block_asks_for_the_savings_the_ladder_planned(self):
        self.set_cell("Progression/DT_Unlocks.csv", "Block_Hold", "ReqAmount", "20000")
        self.assert_says("Row Boss: DT_Unlocks asks for $20,000 saved to get Block, but the rung before moves up at $45,000.", count=1)


class PlacesToGrow(Workshop):
    """DT_GrowSpots, where pots stand and lamps hang, and the lamp's spread in DT_Equipment."""

    SPOTS, GEAR = "Growing/DT_GrowSpots.csv", "Growing/DT_Equipment.csv"

    def test_a_place_is_in_the_closet_or_the_tent(self):
        self.set_cell(self.SPOTS, "TentHook_One", "Space", "Lamp_GC75")
        self.assert_says("Row TentHook_One, column Space", "Lamp_GC75 is a Light, not a place to grow in", count=1)

    def test_a_place_is_for_a_pot_or_a_lamp(self):
        self.set_cell(self.SPOTS, "TentHook_One", "Kind", "Shelf")
        self.assert_says("Row TentHook_One, column Kind", "Pot or Hook", count=1)

    def test_a_space_has_as_many_pots_as_its_slots(self):
        self.set_cell(self.GEAR, "GrowTent_2x4", "PlantSlots", "3")
        self.assert_says("Row GrowTent_2x4, column PlantSlots", "is 3, and DT_GrowSpots has 4 Pot rows for it", count=1)

    def test_a_missing_pot_is_noticed(self):
        self.replace(self.SPOTS, 'ClosetPot_Left,4,GrowersCut,ClosetSpot,Pot,-28,0,"One pot\'s width left of the middle."\n', "")
        self.assert_says("Row ClosetSpot, column PlantSlots", "is 3, and DT_GrowSpots has 2 Pot rows for it", count=1)

    def test_two_pots_cant_stand_in_one_place(self):
        self.set_cell(self.SPOTS, "TentPot_EndLeft", "SideCm", "-14")
        self.assert_says("Row TentPot_EndLeft, column SideCm", "TentPot_InnerLeft is a pot -14 cm along GrowTent_2x4 already", count=1)

    def test_no_lamp_hangs_where_a_pot_stands(self):
        self.set_cell(self.SPOTS, "ClosetPot_Left", "LampsHung", "1")
        self.assert_says("Row ClosetPot_Left, column LampsHung", "Put 0.", count=1)

    def test_a_hook_is_for_a_lamp(self):
        self.set_cell(self.SPOTS, "ClosetHook_One", "LampsHung", "0")
        self.assert_says("Row ClosetHook_One, column LampsHung", "a hook is there for a lamp", count=1)

    def test_a_pair_of_lamps_has_two_hooks(self):
        self.set_cell(self.SPOTS, "ClosetHook_PairLeft", "LampsHung", "1")
        self.assert_says("ClosetSpot needs two hooks for a pair of lamps, and has 1.", count=1)

    def test_a_pair_of_lamps_has_no_third_hook(self):
        self.set_cell(self.SPOTS, "TentHook_One", "LampsHung", "2")
        self.assert_says("GrowTent_2x4 needs two hooks for a pair of lamps, and has 3.", count=1)

    def test_a_lamp_spreads_its_light(self):
        self.set_cell(self.GEAR, "Lamp_SP100", "LightSpreadPercent", "0")
        self.assert_says("Row Lamp_SP100, column LightSpreadPercent", "Put 100", count=1)

    def test_only_a_lamp_spreads_light(self):
        self.set_cell(self.GEAR, "Pot_11L", "LightSpreadPercent", "100")
        self.assert_says("Row Pot_11L, column LightSpreadPercent", "only a Light spreads light", count=1)


class GearThatWears(Workshop):
    """A home repair is cheaper than new and fails sooner, and nothing quits without a sign."""

    WEAR = "Growing/DT_GearWear.csv"

    def test_wear_that_starts_before_the_gear_is_sold(self):
        self.set_cell(self.WEAR, "Timer_Outlet", "Version", "3")
        self.assert_says("Row Timer_Outlet, column Version", "only arrives in version 4", count=1)

    def test_wear_on_something_that_isnt_gear(self):
        self.replace(self.WEAR, "Fan_Clip,", "Fan_Clp,")
        self.assert_says("Row Fan_Clp", "isn't a row of DT_Equipment", "Fan_Clip")

    def test_a_repair_that_could_outlast_new_gear(self):
        self.set_cell(self.WEAR, "Fan_Clip", "RepairsTo", "0.7")
        self.assert_says("Row Fan_Clip, column RepairsTo", "below 0.667", count=1)

    def test_gear_that_quits_without_a_sign(self):
        self.set_cell(self.WEAR, "Fan_Clip", "SignsFrom", "0")
        self.assert_says("Row Fan_Clip, column SignsFrom", count=1)

    def test_gear_that_quits_and_says_nothing(self):
        self.set_cell(self.WEAR, "Fan_Clip", "FailedLine", "")
        self.assert_says("Row Fan_Clip, column FailedLine", count=1)

    def test_wear_that_changes_nothing(self):
        self.set_cell(self.WEAR, "Timer_Outlet", "Fails", "None")
        self.set_cell(self.WEAR, "Timer_Outlet", "FailedLine", "")
        self.assert_says("Row Timer_Outlet, column WornShare", count=1)

    def test_a_repair_dearer_than_new_counting_whole_boxes(self):
        self.set_cell("Crafting/DT_Recipes.csv", "Repair_Timer", "Input2Amount", "5")
        self.assert_says("Row Repair_Timer, column Input2Amount", "2 of Parts_Box", "$12", "$9", count=1)

    def test_a_repair_that_makes_gear_out_of_nothing(self):
        self.set_cell("Crafting/DT_Recipes.csv", "Repair_Timer", "Input1", "Fan_Clip")
        self.assert_says("Row Repair_Timer, column Input1", "Put Timer_Outlet", count=1)

    def test_a_repair_of_gear_that_never_wears(self):
        self.replace(self.WEAR, "Timer_Outlet,", "Lamp_SP100,")
        self.assert_says("Row Repair_Timer, column Output", "never wears out", count=1)

    def test_practice_that_would_count_twice(self):
        self.set_cell("Crafting/DT_Recipes.csv", "Repair_Timer", "Xp", "8")
        self.assert_says("Row Repair_Timer, column Xp", "Gear.Repaired", count=1)

    def test_a_cleaning_that_gives_something_else_back(self):
        self.set_cell("Crafting/DT_Recipes.csv", "Clean_TrimKit", "Input1", "Scale_Pocket")
        self.assert_says("Row Clean_TrimKit, column Input1", "Put TrimKit", count=1)

    def test_cleaning_practice_that_would_count_twice(self):
        self.set_cell("Crafting/DT_Recipes.csv", "Clean_TrimKit", "Xp", "3")
        self.assert_says("Row Clean_TrimKit, column Xp", "Gear.Repaired", count=1)

    def test_a_fan_that_drifts_like_a_scale(self):
        self.set_cell(self.WEAR, "Fan_Clip", "DriftGrams", "0.2")
        self.assert_says("Row Fan_Clip, column DriftGrams", "isn't a scale", "Put 0", count=1)

    def test_a_scale_that_drifts_while_nobody_uses_it(self):
        self.set_cell(self.WEAR, "Scale_Pocket", "WearsBy", "Days")
        self.assert_says("Row Scale_Pocket, column WearsBy", "Put DaysUsed", count=1)

    def test_a_scale_that_wears_and_never_drifts(self):
        self.set_cell(self.WEAR, "Scale_Pocket", "DriftGrams", "0")
        self.assert_says("Row Scale_Pocket, column WornShare", "DriftGrams", count=1)

    def test_a_scale_that_drifts_before_anything_can_set_it_right(self):
        self.set_cell("Crafting/DT_Recipes.csv", "Calibrate_Scale", "Version", "5")
        self.set_cell("Crafting/DT_RecipeSteps.csv", "Calibrate_Scale_1", "Version", "5")
        self.set_cell("Crafting/DT_RecipeLearning.csv", "CalibrateScale_Start", "Version", "5")
        self.assert_says("Row Scale_Pocket, column DriftGrams", "no Repair recipe", "version 4", count=1)


class TrashThatTalks(Workshop):
    """The heat an item raises in the building's bin."""

    ITEMS = "Crafting/DT_CraftItems.csv"

    def test_a_heat_event_that_isnt_one(self):
        self.set_cell(self.ITEMS, "TrimWaste", "HeatIfBinned", "GrowWasteInTrsh")
        self.assert_says("Row TrimWaste, column HeatIfBinned", "GrowWasteInTrash", count=1)

    def test_a_weighed_item(self):
        self.set_cell(self.ITEMS, "Buds", "HeatIfBinned", "GrowWasteInTrash")
        self.assert_says("Row Buds, column HeatIfBinned", "every gram", "Put None", count=1)

    def test_a_pile_of_cash(self):
        self.set_cell(self.ITEMS, "LooseCash", "HeatIfBinned", "GrowWasteInTrash")
        self.assert_says("Row LooseCash, column HeatIfBinned", "every dollar", "Put None", count=1)


class ThingsYouBuild(Workshop):
    """Something the player builds needs a recipe that makes it, and no shop sells it."""

    GEAR = "Growing/DT_Equipment.csv"

    def test_a_built_thing_nobody_can_build(self):
        self.replace("Crafting/DT_Recipes.csv", ",Window_Foil,1,", ",Meal,1,")
        self.assert_says("Row Window_Foil, column Kind", "no Build recipe", count=1)

    def test_a_built_thing_that_arrives_before_its_recipe(self):
        self.set_cell(self.GEAR, "Window_Foil", "Version", "4")
        self.assert_says("Row Window_Foil, column Version", "Build_WindowFoil", "version 5", count=1)

    def test_a_built_thing_with_a_price(self):
        self.set_cell(self.GEAR, "Exhaust_FanBox", "SoldBy", "Online")
        self.assert_says("Row Exhaust_FanBox, column SoldBy", "Put None", count=1)
        self.set_cell(self.GEAR, "Exhaust_FanBox", "SoldBy", "None")
        self.set_cell(self.GEAR, "Exhaust_FanBox", "PriceUSD", "20")
        self.assert_says("Row Exhaust_FanBox, column PriceUSD", "Put 0", count=1)


class WhatGoesWrongWithAGrow(Workshop):
    """Every problem can be seen in shape, can start, can be cured, and stays out of the versions before it."""

    ROOM = "Growing/DT_GrowRoomRules.csv"
    PROBLEMS = "Growing/DT_GrowProblems.csv"
    REMEDIES = "Growing/DT_GrowRemedies.csv"

    def test_a_problem_you_could_only_see_in_color(self):
        self.set_cell(self.PROBLEMS, "PowderyMildew", "ShapeSign", "None")
        self.assert_says("Row PowderyMildew, column ShapeSign", "PowderPatches", count=1)

    def test_a_problem_the_code_doesnt_know(self):
        self.replace(self.PROBLEMS, "SpiderMites,4,", "SpiderMite,4,")
        self.assert_says("Row SpiderMite: is not a problem", "has no row SpiderMites", count=2)

    def test_a_problem_that_is_cured_the_moment_it_shows(self):
        self.set_cell(self.PROBLEMS, "BudRot", "GoneBelow", "0.12")
        self.assert_says("Row BudRot, column GoneBelow", "has to be below SeenFrom", count=1)

    def test_a_loupe_that_sees_less_than_the_eye(self):
        self.set_cell(self.PROBLEMS, "SpiderMites", "LoupeFrom", "0.3")
        self.assert_says("Row SpiderMites, column LoupeFrom", "SeenFrom", count=1)

    def test_a_hungry_plant_and_nothing_to_feed_it(self):
        self.set_cell("Growing/DT_Equipment.csv", "Food_Plant", "Version", "5")
        self.assert_says("DT_GrowProblems.csv", "Row Hungry", "no plant food", "version 4", count=1)

    def test_a_pest_that_can_never_start(self):
        self.set_cell(self.PROBLEMS, "FungusGnats", "AlwaysAround", "0")
        self.assert_says("Row FungusGnats, column AlwaysAround", "never start", count=1)

    def test_a_pest_that_can_never_be_cured(self):
        self.set_cell(self.PROBLEMS, "FungusGnats", "AlwaysAround", "0.06")
        self.assert_says("Row FungusGnats, column AlwaysAround", "never be cured", count=1)

    def test_problems_before_the_version_that_adds_them(self):
        self.set_cell(self.ROOM, "VersionOne", "bGrowProblems", "True")
        self.assert_says("Row VersionOne, column bGrowProblems", "version 4", count=1)

    def test_a_closet_that_would_heat_up_without_end(self):
        self.set_cell(self.ROOM, "Demo", "HeatLossShut", "0")
        self.assert_says("Row Demo, column HeatLossShut", count=1)

    def test_a_shut_door_that_airs_better_than_an_open_one(self):
        self.set_cell(self.ROOM, "Demo", "AirSwapsShut", "30")
        self.assert_says("Row Demo, column AirSwapsShut", "AirSwapsOpen (25)", count=1)

    def test_fresh_soil_a_plant_cant_feed_from(self):
        self.set_cell(self.ROOM, "Demo", "StartPh", "7.4")
        self.assert_says("Row Demo, column StartPh", "between PhLow (6) and PhHigh (7)", count=1)

    def test_a_second_packet_that_never_comes(self):
        self.set_cell("Core/DT_GameRules.csv", "GrowersCut", "SecondSeedCount", "0")
        self.assert_says("Row GrowersCut, column SecondSeedCount", "never comes", count=2)  # the Phone row plays the same

    def test_a_second_packet_after_the_run_is_over(self):
        self.set_cell("Core/DT_GameRules.csv", "GrowersCut", "SecondSeedsDay", "15")
        self.assert_says("Row GrowersCut, column SecondSeedsDay", "over after day 14", count=2)  # the Phone row plays the same

    def test_a_second_packet_of_the_starter_strain(self):
        self.set_cell("Core/DT_GameRules.csv", "GrowersCut", "SecondStrain", "ShortNotice")
        self.assert_says("Row GrowersCut, column SecondStrain", "starter kit already", count=2)  # the Phone row plays the same

    def test_half_a_second_packet(self):
        self.set_cell("Core/DT_GameRules.csv", "VersionOne", "SecondSeedsDay", "3")
        self.assert_says("Row VersionOne, column SecondSeedsDay", "no second packet", count=1)

    def test_a_shelf_of_envelopes_that_hold_nothing(self):
        self.set_cell("Core/DT_GameRules.csv", "GrowersCut", "SeedsPerEnvelope", "0")
        self.assert_says("Row GrowersCut, column SeedsPerEnvelope", "keeps 3 envelopes", count=2)  # the Phone row plays the same

    def test_envelopes_with_no_place_on_the_shelf(self):
        self.set_cell("Core/DT_GameRules.csv", "GrowersCut", "EnvelopesKept", "0")
        self.assert_says("Row GrowersCut, column EnvelopesKept", "envelopes of 10 seeds", count=2)  # the Phone row plays the same

    def test_a_run_without_envelopes(self):
        for column in ("SeedsPerEnvelope", "EnvelopesKept"):
            self.set_cell("Core/DT_GameRules.csv", "FullDemo", column, "0")
        self.assert_fine()

    def test_a_second_packet_whose_slice_the_preset_doesnt_play(self):
        self.set_cell("Economy/DT_Seeds.csv", "RentParty", "Slice", "")
        self.assert_says("Row GrowersCut, column SecondStrain", "only arrives in demo version 4", count=2)  # the Phone row plays the same

    def test_a_slice_that_a_run_adds_by_itself(self):
        # Breeding is on no preset's list: a run adds it the morning after its second pot. A misspelled one is still caught.
        self.set_cell("Economy/DT_Seeds.csv", "Bagseed", "Slice", "Breding")
        self.assert_says("Row Bagseed, column Slice: no preset in DT_GameRules lists the slice Breding", "Breeding", count=1)

    def test_a_seed_of_a_strain_that_isnt_there(self):
        self.set_cell("Economy/DT_Seeds.csv", "QuietNeighborRegular", "Strain", "QuietNeighbour")
        self.assert_says("Row QuietNeighborRegular, column Strain", "QuietNeighbor", count=1)

    def test_a_half_male_packet_that_would_come_out_all_female(self):
        self.set_cell("Economy/DT_Seeds.csv", "QuietNeighborRegular", "bMixed", "False")
        self.assert_says("Row QuietNeighborRegular, column bMixed", "all female", count=1)

    def test_a_packet_that_grows_another_strain(self):
        self.set_cell("Economy/DT_Seeds.csv", "QuietNeighbor", "Strain", "Bagseed")
        self.assert_says("Row QuietNeighbor, column Strain", "put QuietNeighbor", count=1)

    def test_a_second_packet_that_isnt_named_after_its_strain(self):
        self.set_cell("Economy/DT_Seeds.csv", "RentParty", "bMixed", "True")
        self.set_cell("Economy/DT_Seeds.csv", "RentParty", "Strain", "Bagseed")
        self.assert_says("Row GrowersCut, column SecondStrain", "Put Bagseed.", count=2)  # the Phone row plays the same

    def test_a_starter_packet_that_isnt_named_after_its_strain(self):
        self.set_cell("Core/DT_GameRules.csv", "FullDemo", "StarterStrain", "QuietNeighborRegular")
        self.assert_says("Row FullDemo, column StarterStrain", "QuietNeighbor", count=1)

    def test_a_plant_preset_without_a_room(self):
        self.replace(self.ROOM, "Standard,4,", "Standrd,4,")
        self.assert_says("has no row Standard", "Row Standrd", count=2)

    def test_a_bag_that_sickens_people_and_looks_fine(self):
        self.set_cell(self.ROOM, "Demo", "BadBatchSafety", "40")
        self.assert_says("Row Demo, column BadBatchSafety", "SickBelowSafety (50)", count=1)

    def test_a_remedy_nobody_sells(self):
        self.set_cell(self.REMEDIES, "LeafSpray", "Item", "Spray_Leef")
        self.assert_says("Row LeafSpray, column Item", "Spray_Leaf", count=1)

    def test_a_remedy_that_does_nothing(self):
        self.set_cell(self.REMEDIES, "WipeLeaves", "SpiderMites", "0")
        self.set_cell(self.REMEDIES, "WipeLeaves", "PowderyMildew", "0")
        self.assert_says("Row WipeLeaves", "does nothing", count=1)

    def test_a_remedy_used_at_once_that_takes_more_than_everything(self):
        self.set_cell(self.REMEDIES, "StickyTraps", "WorksDays", "0")
        self.assert_says("Row StickyTraps, column WorksDays", "FungusGnats", count=1)


class LearningARecipe(Workshop):
    """Every recipe needs a way to learn it, and a way to learn one has to really happen (C14)."""

    LEARNING = "Crafting/DT_RecipeLearning.csv"

    def test_a_recipe_nobody_can_learn(self):
        self.set_cell(self.LEARNING, "ClipFan_Start", "Recipe", "Repair_Timer")
        self.assert_says("Row Repair_ClipFan: ", "DT_RecipeLearning", count=1)

    def test_a_recipe_learned_after_it_arrives(self):
        self.set_cell(self.LEARNING, "FloorStash_Board", "Version", "3")
        self.assert_says("Row Build_FloorStash: ", "version 2", "version 3", count=1)

    def test_a_recipe_learned_before_it_arrives(self):
        self.set_cell(self.LEARNING, "Noodles_HotPlate", "Version", "4")
        self.assert_says("Row Noodles_HotPlate, column Recipe", "only arrives in demo version 5", count=1)

    def test_a_starting_recipe_with_an_event(self):
        self.set_cell(self.LEARNING, "Bag_Zip_Start", "Event", "Room.Closet.Opened")
        self.assert_says("Row Bag_Zip_Start, column Event", "Put None", count=1)

    def test_a_starting_recipe_with_a_second_way_to_learn_it(self):
        self.set_cell(self.LEARNING, "ClipFan_Start", "Recipe", "Repair_Timer")
        self.set_cell(self.LEARNING, "ClipFan_Start", "LearnedFrom", "Room")
        self.set_cell(self.LEARNING, "ClipFan_Start", "Event", "Room.Closet.Opened")
        self.assert_says("Row ClipFan_Start, column Recipe", "known from the start (row Timer_Start)")

    def test_the_room_teaching_with_no_event_or_somebody_elses(self):
        for event in ("None", "Contact.Plumber.SmellProofBags"):
            self.set_cell(self.LEARNING, "FloorStash_Board", "Event", event)
            self.assert_says("Row FloorStash_Board, column Event", "Room.", count=1)

    def test_the_room_with_a_teacher(self):
        self.set_cell(self.LEARNING, "FloorStash_Board", "Teacher", "Doorman")
        self.assert_says("Row FloorStash_Board, column Teacher", "there is no row", count=1)
        self.set_cell(self.LEARNING, "FloorStash_Board", "Teacher", "None")
        self.set_cell(self.LEARNING, "Noodles_HotPlate", "Teacher", "Plumber")
        self.assert_says("Row Noodles_HotPlate, column Teacher", "Put None", count=1)

    def test_a_person_with_no_name(self):
        self.set_cell(self.LEARNING, "Mylar_Plumber", "Teacher", "None")
        self.assert_says("Row Mylar_Plumber, column Teacher", "who teaches it", count=1)

    def test_a_teacher_whose_event_is_about_somebody_else(self):
        self.set_cell(self.LEARNING, "Mylar_Plumber", "Event", "Contact.GardenClerk.Lesson")
        self.assert_says("Row Mylar_Plumber, column Event", "Contact.Plumber.", count=1)

    def test_a_lesson_no_line_of_dialogue_gives(self):
        self.set_cell(self.LEARNING, "Mylar_Plumber", "Event", "Contact.Plumber.SmelProofBags")
        self.assert_says("Row Mylar_Plumber, column Event", "no line of dialogue", "Contact.Plumber.SmellProofBags", count=1)

    def test_a_person_and_the_unlocks_that_disagree(self):
        self.set_cell("Progression/DT_Unlocks.csv", "Mylar_Plumber", "Through", "GardenClerk")
        self.assert_says("Row Mylar_Plumber, column Teacher", "DT_Unlocks", "Data/Progression/DT_Unlocks.csv", "DT_RecipeLearning", count=2)


class ShakyHands(Workshop):
    """The player's Nerve (C13 and M9): what rattles them, and what never calms them."""
    EVENTS, BANDS, RULES = "Nerve/DT_NerveEvents.csv", "Nerve/DT_NerveBands.csv", "Nerve/DT_NerveRules.csv"

    def calmed_by(self, name, tag):
        path = self.root / "Data" / self.EVENTS
        path.write_text(path.read_text(encoding="utf-8").rstrip("\n") + f"\n{name},5,{tag},-8,0,A test row.\n", encoding="utf-8")

    def tagged(self, tag):
        path = self.root / "Data/Story/DT_StoryTags.csv"
        path.write_text(path.read_text(encoding="utf-8").rstrip("\n") + f"\nTag999,{tag},A test tag.\n", encoding="utf-8")

    def test_no_product_ever_calms_anyone(self):
        # Content rule 3, by the tag it listens to or by the row's own name.
        path = self.root / "Data" / self.EVENTS
        was = path.read_text(encoding="utf-8")
        for name, tag in (("LightUp", "Use.Buds"), ("Relax", "Smoke.Evening"), ("Relax", "Product.Named"), ("QuietNeighborEvening", "Room.Gift.NameTag"),
                          ("Relax", "Room.Buds.Tried"), ("SecondHelping", "Room.Gift.NameTag")):
            with self.subTest(name=name, tag=tag):
                self.calmed_by(name, tag)
                self.assert_says(f"Row {name}, column NerveChange", "content rule 3", count=1)
                path.write_text(was, encoding="utf-8")

    def test_a_product_may_still_rattle_someone(self):
        self.set_cell(self.EVENTS, "PatrolSlows", "Event", "Product.Named")
        self.assertEqual(self.run_check().returncode, 0, "only calming is refused")

    def test_ordinary_life_may_calm(self):
        self.tagged("Room.Bagpipes.Played")     # not a Bag
        self.calmed_by("Bagpipes", "Room.Bagpipes.Played")
        result = self.run_check()
        self.assertEqual(result.returncode, 0, result.stdout)

    def test_what_a_row_does(self):
        self.set_cell(self.EVENTS, "PoliceKnock", "NerveChange", "-8")
        self.assert_says("Row PoliceKnock, column Jolt: ", "calming", "Put 0", count=1)
        self.set_cell(self.EVENTS, "PoliceKnock", "NerveChange", "0")
        self.set_cell(self.EVENTS, "PoliceKnock", "Jolt", "0")
        self.assert_says("Row PoliceKnock, column NerveChange", "does nothing", count=1)

    def test_an_event_nothing_sends_or_listed_twice(self):
        self.set_cell(self.EVENTS, "PatrolSlows", "Event", "Heat.Patrol.Slowd")
        self.assert_says("Row PatrolSlows, column Event", "DT_StoryTags", "Heat.Patrol.Slowed", count=1)
        self.set_cell(self.EVENTS, "PatrolSlows", "Event", "Heat.Knock.Police")
        self.assert_says("Row PoliceKnock, column Event", "PatrolSlows", count=1)

    def test_bands(self):
        path = self.root / "Data" / self.BANDS
        was = path.read_text(encoding="utf-8")
        for row, column, value, says in (
                ("Steady", "MinNerve", "5", "has to start at 0"),
                ("Steady", "Steadiness", "0.9", "calm hands are steady"),
                ("Rattled", "MinNerve", "30", "has to be above OnEdge"),
                ("Shaking", "Steadiness", "0.7", "can't be above Rattled"),
                ("Shaking", "SleepRestore", "0", "too low")):
            with self.subTest(row=row, column=column):
                self.set_cell(self.BANDS, row, column, value)
                self.assert_says(f"Row {row}, column {column}: ", says, count=1)
                path.write_text(was, encoding="utf-8")

    def test_no_rules_row(self):
        self.replace(self.RULES, "\nDemo,", "\nDemos,")
        self.assert_says("Data/Nerve/DT_NerveRules.csv", "needs a row named Demo", count=1)

    def test_bands_and_events_that_come_after_nerve_does(self):
        self.set_cell(self.BANDS, "Steady", "Version", "3")
        self.assert_says("Row Steady, column Version", "Nerve arrives in version 2. Put 2", count=1)


class NamesAndSigns(Workshop):
    """The invented brands and the words on the walls (docs/world/town-guide.md)."""

    BRANDS, SIGNS = "World/DT_Brands.csv", "World/DT_Signs.csv"

    def test_one_name_is_one_brand(self):
        self.set_cell(self.BRANDS, "Hushfoot", "DisplayName", "glowcrate")
        self.assert_says("Row Hushfoot, column DisplayName: ", "already the name in row Glowcrate", count=1)

    def test_a_brand_cant_have_a_strains_name(self):
        self.set_cell(self.BRANDS, "Kilnwater", "DisplayName", "Northern Lights")
        self.assert_says("Row Kilnwater, column DisplayName: ", "DT_Seeds, row ShortNotice", count=1)

    def test_a_shop_is_called_the_same_on_the_map(self):
        self.set_cell("World/DT_Places.csv", "CornerStore", "DisplayName", "Sundown Grocery")
        self.assert_says("Row SunupGrocery, column DisplayName: ", '"Sundown Grocery"', count=1)

    def test_a_name_nobody_looked_up_is_refused(self):
        self.set_cell(self.BRANDS, "Nowish", "CheckedOn", "yes")
        self.assert_says("Row Nowish, column CheckedOn: ", "the day somebody searched", count=1)

    def test_a_name_was_looked_up_on_a_real_day_that_has_been(self):
        for day in ("2099-01-01", "2026-02-31"):
            with self.subTest(day=day):
                self.set_cell(self.BRANDS, "Nowish", "CheckedOn", day)
                self.assert_says("Row Nowish, column CheckedOn: ", count=1)

    def test_a_shop_sign_says_the_shops_name(self):
        self.set_cell(self.SIGNS, "Brick_Grocery", "Text", "SUNSET GROCERY")
        self.assert_says("Row Brick_Grocery, column Text: ", 'the brand is called "Sunup Grocery"', count=1)

    def test_a_phone_number_on_a_wall_is_nobodys(self):
        self.set_cell(self.SIGNS, "Yard_Pizza", "SmallText", "Call 555-2368")
        self.assert_says("Row Yard_Pizza, column SmallText: ", "Use one from 555-0100 to 555-0199", count=1)

    def test_the_bench_has_the_number_you_ring_from_the_station(self):
        self.set_cell(self.SIGNS, "Brick_Bench", "SmallText", "Night Heron Bail Bonds, 555-0134")
        self.assert_says("Row Brick_Bench, column SmallText: ", "answers 555-0133", count=1)

    def test_a_new_gear_brand_has_to_be_checked_first(self):
        self.set_cell("Growing/DT_Equipment.csv", "Lamp_GC75", "Brand", "Windly")
        self.assert_says("Data/Growing/DT_Equipment.csv", "Row Lamp_GC75, column Brand: ", '"Windly" has no row in DT_Brands', count=1)

    def test_a_sign_comes_down_after_it_goes_up(self):
        self.set_cell(self.SIGNS, "Market_LetParole", "ComesDown", "Stage3")
        self.assert_says("Row Market_LetParole, column ComesDown: ", "Put a later one, or Never", count=1)

    def test_a_sign_nobody_can_walk_up_to_yet(self):
        self.set_cell(self.SIGNS, "Towers_Name", "Release", "Stage3")
        self.assert_says("Row Towers_Name, column Release: ", "nobody can walk on Calder_Towers", "Put Stage4 or later", count=1)

    def test_a_sign_hangs_on_its_own_block(self):
        self.set_cell(self.SIGNS, "Brick_Change", "Block", "Kilnside_Halcyon")
        self.assert_says("Row Brick_Change, column Block: ", "CornerStore stands on Kilnside_Brickyard", count=1)

    def test_a_sign_too_long_to_read_in_passing(self):
        self.set_cell(self.SIGNS, "Shops_CarWash", "Text", "QUARRY ROAD CAR WASH AND DETAILING CENTER")
        self.assert_says("Row Shops_CarWash, column Text: ", "32 is what fits on a ShopSign", count=1)

    def test_every_place_you_can_see_has_a_sign(self):
        path = self.root / "Data" / self.SIGNS
        path.write_text("".join(line for line in path.read_text(encoding="utf-8").splitlines(True) if ",BankMachine," not in line),
                        encoding="utf-8")
        self.assert_says("Data/World/DT_Places.csv", "Row BankMachine: ", "has no sign in DT_Signs", count=1)


class TwoPeopleOneName(Workshop):
    """Nobody in town shares a name with somebody else by accident."""
    CAUGHT = "Story/DT_CaughtCast.csv"

    def test_the_first_name_of_a_regular(self):
        self.set_cell(self.CAUGHT, "CellQuiet", "DisplayName", "Walt")
        self.assert_says("Row CellQuiet, column DisplayName", "Walt shares a name with Walt Amory", "Give one of them another name", count=1)

    def test_the_surname_of_a_rival(self):
        self.set_cell(self.CAUGHT, "HiredLawyer", "DisplayName", "Mr. Vail")
        self.assert_says("Row HiredLawyer, column DisplayName", "Mr. Vail shares a name with Gretchen Vail", count=1)

    def test_somebody_who_is_only_in_the_town_guide(self):
        (self.root / "docs/world").mkdir()
        shutil.copy(REPO / "docs/world/town-guide.md", self.root / "docs/world")
        self.set_cell(self.CAUGHT, "Judge", "DisplayName", "Judge Ostrander")
        self.assert_says("Row Judge, column DisplayName", "Gil Ostrander (docs/world/town-guide.md)", count=1)

    def test_a_first_name_for_a_later_hire(self):
        self.set_cell(check_data.CREW_NAMES, "Rosa", "DisplayName", "Kai")
        self.assert_says("Row Rosa, column DisplayName", "Kai shares a name with Kai", count=1)

    def test_the_same_name_at_another_age_is_somebody_else(self):
        self.set_cell(self.CAUGHT, "BookingClerk", "DisplayName", "Doreen")
        self.assert_says("Row BookingClerk, column DisplayName", "Doreen shares a name with Doreen", count=1)


class TheRadio(Workshop):
    """What may be on the news, when, and in whose words (docs/audio/radio.md)."""

    ITEMS, LINES, BARKS = "Radio/DT_RadioItems.csv", "Radio/DT_RadioLines.csv", "Story/DT_Barks.csv"

    def without(self, table, start):
        path = self.root / "Data" / table
        path.write_text("".join(line for line in path.read_text(encoding="utf-8").splitlines(True) if not line.startswith(start)),
                        encoding="utf-8")

    def test_both_stations_have_every_story(self):
        self.without(self.BARKS, "NewsAngry_News_Smell_")
        self.assert_says("Data/Radio/DT_RadioItems.csv", "Row News_Smell: ", "has no line for NewsAngry", count=1)

    def test_a_line_with_no_item_would_never_play(self):
        self.set_cell(self.BARKS, "NewsCalm_News_Bus_01", "Situation", "News_Buss")
        self.assert_says("Row NewsCalm_News_Bus_01, column Situation: ", "Did you mean News_Bus?")

    def test_later_lines_dont_go_in_the_demos_table(self):
        self.set_cell(self.ITEMS, "News_Pothole", "Version", "0")
        self.assert_says("Row NewsCalm_News_Pothole_01: ", "its lines go in DT_RadioLines", count=2)

    def test_only_a_newsreader_is_on_the_radio(self):
        self.set_cell(self.BARKS, "NewsCalm_News_Bus_01", "Channel", "Door")
        self.assert_says("Row NewsCalm_News_Bus_01, column Speaker: ", "NewsCalm and NewsAngry are on the radio")

    def test_a_story_too_long_for_a_bulletin(self):
        self.set_cell(self.BARKS, "NewsCalm_News_Bus_01", "Line", " ".join(["bus"] * 21))
        self.assert_says("Row NewsCalm_News_Bus_01, column Line: ", "is 21 words, and 20 is the most for Story", count=1)

    def test_a_number_is_written_the_way_its_said(self):
        self.set_cell(self.BARKS, "NewsCalm_News_Bus_01", "Line", "The number 9 bus is late.")
        self.assert_says("Row NewsCalm_News_Bus_01, column Line: ", "has a number in digits", count=1)

    def test_odile_never_shouts_and_buck_always_does(self):
        self.set_cell(self.BARKS, "NewsCalm_News_Bus_01", "Line", "The bus is LATE.")
        self.set_cell(self.BARKS, "NewsAngry_News_Bus_01", "Line", "The bus is late.")
        self.assert_says("The calm station never raises its voice", "has 0 words in capitals", count=2)

    def test_nobody_shouts_a_serious_story(self):
        self.set_cell(self.ITEMS, "News_Smell", "bSerious", "True")
        self.assert_says("Row NewsAngry_News_Smell_01, column Line: ", "This one is serious", count=1)

    def test_a_story_about_something_the_game_doesnt_have(self):
        self.set_cell(self.ITEMS, "News_Smell", "Trigger", "SmellLeek")
        self.assert_says("Row News_Smell, column Trigger: ", "Did you mean SmellLeak?", "no story for the heat event SmellLeak", count=2)

    def test_a_story_cant_come_before_its_cause(self):
        self.set_cell(self.ITEMS, "News_Bridge", "Release", "Stage2")
        self.assert_says("Row News_Bridge, column Trigger: ", "Checkpoint", "Stage2")

    def test_the_news_never_gives_away_an_undercover_buyer(self):
        self.set_cell(self.ITEMS, "News_Friendly", "Trigger", "UndercoverSale")
        self.assert_says("Row News_Friendly, column Trigger: ", "can never be on the news", "who they had just sold to")

    def test_the_day_summary_says_it_first(self):
        self.set_cell(self.ITEMS, "News_Smell", "WaitDays", "0")
        self.assert_says("Row News_Smell, column WaitDays: ", "the day's summary tells the player first", count=1)

    def test_a_regular_says_it_before_the_radio_does(self):
        self.set_cell(self.ITEMS, "News_Boiler", "WaitDays", "0")
        self.assert_says("Row News_Boiler, column WaitDays: ", "Caretaker tells the player", count=1)

    def test_the_radio_warns_when_nobody_else_does(self):
        self.set_cell(self.ITEMS, "News_WetWeek", "ReactsTo", "None")
        self.set_cell(self.ITEMS, "News_WetWeek", "Trigger", "None")
        self.set_cell(self.ITEMS, "News_WetWeek", "FreshDays", "0")
        self.assert_says("no story for the week Rain", "the radio has to", count=1)

    def test_the_last_legal_day_is_always_announced(self):
        self.set_cell(self.ITEMS, "News_Vote", "Trigger", "Announced")
        self.assert_says("no story for Voted", "The player is always told the date", count=1)

    def test_what_happens_at_the_players_own_door_stays_there(self):
        for tag in ("Visitor.Arrived.Undercover", "Room.Gift.MitchCard", "Story.Mom.Knows", "Customer.Nadia.Loyal"):
            with self.subTest(tag=tag):
                self.set_cell(self.ITEMS, "News_Pipes", "Trigger", tag)
                self.assert_says("Row News_Pipes, column Trigger: ", f"{tag} can never be on the news")

    def test_a_tip_to_the_police_isnt_news(self):
        self.set_cell(self.ITEMS, "News_Cheap", "Trigger", "CallItIn")
        self.assert_says("Row News_Cheap, column Trigger: ", "it's only a tip", count=1)

    def test_the_player_sees_it_before_the_radio_says_it(self):
        self.set_cell(self.ITEMS, "News_Inspector", "WaitDays", "0")
        self.assert_says("Row News_Inspector, column WaitDays: ", "sees it for themselves", count=1)

    def test_a_new_law_and_a_checkpoint_are_said_at_once(self):
        self.set_cell(self.ITEMS, "News_Vote", "WaitDays", "14")
        self.set_cell(self.ITEMS, "News_Bridge", "WaitDays", "5")
        self.assert_says("Row News_Vote, column WaitDays: ", "Row News_Bridge, column WaitDays: ", "while there's still time", count=2)

    def test_a_story_cant_wait_for_something_a_later_version_adds(self):
        scenes = "Story/DT_StoryScenes.csv"
        for name, row in check_data.read_table(REPO / "Data" / scenes).rows.items():
            if "Room.Pipe.Burst" in (row["Event"], row["StartsOn"], row["OnlyIf"]):
                self.set_cell(scenes, name, "Version", "6")
        self.assert_says("Row News_Pipes, column Trigger: ", "Room.Pipe.Burst first happens in demo version 6, and this row is in 5")

    def test_every_bulletin_has_a_start_an_end_and_the_weather(self):
        for item, piece in (("News_Close", "no row with Kind Close"), ("News_Rain", "when it's Rain")):
            with self.subTest(item=item):
                for table, start in ((self.ITEMS, item + ","), (self.BARKS, f"NewsCalm_{item}_"), (self.BARKS, f"NewsAngry_{item}_")):
                    self.without(table, start)
                self.assert_says("Data/Radio/DT_RadioItems.csv", piece)

    def test_a_row_says_the_same_thing_everywhere(self):
        self.set_cell(self.ITEMS, "News_Bus", "Release", "Stage2")
        self.set_cell(self.BARKS, "NewsCalm_News_Goose_01", "Version", "6")
        self.set_cell(self.ITEMS, "Ident_Dial", "Kind", "Story")
        self.assert_says("Row News_Bus, column Release: has to be Stage3", "Row NewsCalm_News_Goose_01, column Version: is 6",
                         "Row Ident_Dial: is a Story, so its name starts with News_", count=3)

    def test_the_radio_isnt_there_before_version_five(self):
        self.set_cell(self.ITEMS, "News_Bus", "Version", "1")
        self.assert_says("Row News_Bus, column Version: ", "the radio arrives in version 5")

    def test_the_news_never_knows_anybodys_name(self):
        for name in ("Lenny", "Pruitt", "Halcyon"):
            with self.subTest(name=name):
                self.set_cell(self.BARKS, "NewsCalm_News_Bus_01", "Line", f"The bus is late. So is {name}.")
                self.assert_says("Row NewsCalm_News_Bus_01, column Line: ", f"names {name}", count=1)

    def test_a_story_cant_follow_one_that_may_never_happen(self):
        self.set_cell(self.ITEMS, "News_GooseMoved", "Follows", "News_Smell")
        self.assert_says("Row News_GooseMoved, column Follows: ", "might never be heard", count=1)

    def test_a_story_cant_follow_itself(self):
        self.set_cell(self.ITEMS, "News_GooseMoved", "Follows", "News_GooseMoved")
        self.assert_says("Row News_GooseMoved, column Follows: ", "not the same one", count=1)

    def test_an_ad_is_for_a_brand(self):
        self.set_cell(self.ITEMS, "Ad_Nowish", "Brand", "None")
        self.assert_says("Row Ad_Nowish, column Brand: ", "An ad is for a brand", count=1)


class ThePhone(Workshop):
    """How everybody writes, and when: the texts and voicemails between the scenes (docs/story/phone.md)."""

    CONTACTS, ITEMS, LINES, RULES = (f"Phone/DT_Phone{name}.csv" for name in ("Contacts", "Items", "Lines", "Rules"))

    def without(self, *starts):
        for table in (self.ITEMS, self.LINES):
            path = self.root / "Data" / table
            path.write_text("".join(line for line in path.read_text(encoding="utf-8").splitlines(True) if not line.startswith(starts)),
                            encoding="utf-8")

    def test_everybody_writes_the_way_they_write(self):
        for row, line, piece in (("Lenny_Cushion_01", "The cushion is back.", 'has to end in " - Lenny"'),
                                 ("Pruitt_Pigeons_01", "PIGEONS. Many. -MGMT", "has small letters in it"),
                                 ("Nadia_Pines_02", "I'd like more of that!", "has an exclamation mark in it"),
                                 ("Kai_Grape_01", "Yo. i just delivered a grape", "starts a sentence with Yo"),
                                 ("Kai_Grape_01", "yo" + " yo" * 50, "the most for them (MostLetters)")):
            with self.subTest(piece=piece):
                self.set_cell(self.LINES, row, "Line", line)
                self.assert_says(f"Row {row}, column Line: ", piece, f"DT_PhoneContacts, row {row.split('_')[0]}")

    def test_a_name_keeps_its_capital(self):
        self.set_cell(self.LINES, "Plumber_Sink_01", "Line", "Denise called. actual sink today")
        self.assertEqual(self.run_check().returncode, 0)

    def test_the_story_keeps_to_the_same_style(self):
        self.set_cell("Story/DT_StoryScenes.csv", "Kai_Hello_02", "Line", "Why is a man named lenny telling everyone")
        self.assert_says("Data/Story/DT_StoryScenes.csv", "Row Kai_Hello_02, column Line: ", "starts a sentence with Why", count=1)

    def test_somebody_new_in_the_story_needs_a_style(self):
        self.set_cell("Story/DT_StoryScenes.csv", "Kai_Hello_02", "Speaker", "Doreen")
        self.assert_says("Data/Phone/DT_PhoneContacts.csv", "has no row Doreen", count=1)

    def test_a_number_that_could_be_somebodys(self):
        self.set_cell(self.CONTACTS, "Arlo", "ShownAs", "555-0274")
        self.set_cell(self.CONTACTS, "Bettina", "ShownAs", "555-0104")
        self.assert_says("Row Arlo, column ShownAs: ", "could be somebody's number", "Row Bettina, column ShownAs: ", "that's Mom's number", count=2)

    def test_no_web_address(self):
        for line in ("Claim it at prizes.com before Friday.", "Claim it at bit.ly/xyz.", "Claim it at likely.insurance today."):
            with self.subTest(line=line):
                self.set_cell(self.LINES, "Prizes_3_01", "Line", line)
                self.assert_says("Row Prizes_3_01, column Line: ", "has a web or mail address", count=1)

    def test_no_number_that_somebody_could_answer(self):
        for number in ("212-555-0133", "(212) 736 5000", "212.736.5000", "2127365000", "1-800-FLOWERS", "62951"):
            with self.subTest(number=number):
                self.set_cell(self.LINES, "Prizes_3_01", "Line", f"Call {number} today.")
                self.assert_says("Row Prizes_3_01, column Line: ", "has the number ", count=1)
        self.set_cell(self.LINES, "Prizes_3_01", "Line", "Call 555-0170 before 9. Ask for 2A.")
        self.assertEqual(self.run_check().returncode, 0)
        self.set_cell(self.LINES, "Kai_Grape_02", "Choice1", "Call me on 736-5000")
        self.assert_says("Row Kai_Grape_02, column Choice1: ", "has the number 736-5000", count=1)

    def test_an_ad_is_from_a_company_that_was_looked_up(self):
        self.set_cell(self.CONTACTS, "TillFriday", "Brand", "None")
        self.assert_says("Row TillFriday, column Brand: ", "somebody has looked its name up", count=1)

    def test_a_stranger_is_an_adult(self):
        self.set_cell(self.CONTACTS, "Arlo", "Age", "")
        self.assert_says("Row Arlo, column Age: ", "A stranger is an adult", count=1)
        self.set_cell(self.CONTACTS, "Arlo", "Age", "12")
        self.assert_says("Row Arlo, column Age: ", "Put a whole number from 18", count=1)

    def test_a_stranger_has_never_heard_of_you(self):
        for line, name in (("Hello. Is that Lenny?", "Lenny"), ("Hello. Is that 4B?", "4B"), ("Hello, {PlayerName}.", "{PlayerName}"),
                           ("hey is kai there", "kai"), ("hey you in 4b", "4b"), ("is this the halcyon", "halcyon")):
            with self.subTest(name=name):
                self.set_cell(self.LINES, "Dentist_Reminder_01", "Line", line)
                self.assert_says("Row Dentist_Reminder_01, column Line: ", f"says {name}, and 555-0141 has never heard of the player", count=1)

    def test_a_tip_is_only_sent_when_its_true(self):
        for column, value in (("ReactsTo", "None"), ("Trigger", "None")):
            self.set_cell(self.ITEMS, "Kai_Window", column, value)
        self.set_cell(self.ITEMS, "Pruitt_Hum", "Helps", "")
        self.assert_says("Row Kai_Window, column ReactsTo: ", "is about something that happened", "Row Pruitt_Hum, column Helps: ", count=2)

    def test_nobody_is_told_to_buy_what_they_have(self):
        self.set_cell(self.ITEMS, "Lenny_Smell", "Unless", "None")
        self.assert_says("Row Lenny_Smell, column Unless: ", "Put Exhaust_FilterKit", count=1)

    def test_only_somebody_who_could_know_writes(self):
        for row, who, piece in (("Kai_Offer", "Anyone", "has to be Them"), ("Pruitt_Hum", "Them", "this doesn't happen to one regular"),
                                ("Kai_Grape", "CameByToday", "saw something at the door"), ("Lenny_Smell", "NotTheirFriend", "is for a visit")):
            with self.subTest(row=row):
                before = (self.root / "Data" / self.ITEMS).read_bytes()
                self.set_cell(self.ITEMS, row, "Who", who)
                self.assert_says(f"Row {row}, column Who: ", piece, count=1)
                (self.root / "Data" / self.ITEMS).write_bytes(before)

    def test_a_message_that_could_never_come(self):
        self.set_cell(self.ITEMS, "Kai_Window", "TimeOfDay", "Morning")
        self.set_cell(self.ITEMS, "Kai_Grape", "FromDay", "40")
        self.set_cell(self.CONTACTS, "Vera", "Version", "5")
        self.set_cell(self.CONTACTS, "Vera", "FromDay", "20")
        self.assert_says("Row Kai_Window, column TimeOfDay: ", "sent as soon as it happens", "Row Kai_Grape, column FromDay: ",
                         "the demo is over after day 14", "Row Vera, column FromDay: ", count=3)

    def test_the_number_before_a_robbery_is_never_the_only_one(self):
        self.set_cell(self.ITEMS, "Vera_Knee", "AgainDays", "0")
        self.set_cell(self.ITEMS, "CardNight_Chips", "AgainDays", "0")
        self.assert_says("has 2 everyday wrong numbers that can come again, and it needs 3", count=1)

    def test_a_hint_about_a_smell_is_the_right_one(self):
        self.set_cell("Economy/DT_Customers.csv", "Nadia", "PreferredScent", "FruityHerbal")
        self.assert_says("Row Nadia_Pines, column Trigger: ", "PreferredScent is FruityHerbal", "has no hint about the smell Nadia likes", count=2)

    def test_the_phone_leaves_the_storm_to_the_radio(self):
        self.set_cell(self.ITEMS, "Kai_RainingOnMe", "Trigger", "Storm")
        self.assert_says("Row Kai_RainingOnMe, column Trigger: ", "Storm is never on the phone", count=1)

    def test_what_other_tables_promise_is_there(self):
        self.without("QuietNumber_", "QuietDelivery_", "QuietMike_", "Kai_Offer")
        self.assert_says("has nothing about StashRobbery", "one of its signs", "has nothing from Kai about another crew courting them", count=2)

    def test_nobody_knows_before_it_happens(self):
        self.set_cell(self.ITEMS, "Kai_Window", "WaitDays", "-1")
        self.assert_says("Row Kai_Window, column WaitDays: ", "nobody can write about LightLeakHour before it happens", count=1)

    def test_a_trigger_with_a_typo(self):
        self.set_cell(self.ITEMS, "Kai_Window", "Trigger", "LightLeekHour")
        self.assert_says("Row Kai_Window, column Trigger: ", "Did you mean LightLeakHour?", count=1)

    def test_a_circle_would_never_start(self):
        self.set_cell(self.ITEMS, "Prizes_1", "Follows", "Prizes_3")
        self.assert_says("Row Prizes_1, column Follows: ", "goes round in a circle")

    def test_it_doesnt_follow_what_may_never_come(self):
        self.set_cell(self.ITEMS, "Kai_SeatFound", "Follows", "Kai_Window")
        self.assert_says("Row Kai_SeatFound, column Follows: ", "is only sent if something happens", count=1)

    def test_every_bubble_can_be_reached(self):
        self.set_cell(self.LINES, "Kai_Grape_01", "Next", "")
        self.assert_says("is never reached from Kai_Grape_01", count=1)
        self.set_cell(self.LINES, "Kai_Grape_01", "Next", "Kai_Seat_01")
        self.assert_says("leads to Kai_Seat_01, which belongs to Kai_Seat", "is never reached", count=2)

    def test_a_message_with_no_words(self):
        path = self.root / "Data" / self.LINES
        path.write_text("".join(line for line in path.read_text(encoding="utf-8").splitlines(True) if not line.startswith("Prizes_3_")), encoding="utf-8")
        self.assert_says("Row Prizes_3: ", "has no words", count=1)

    def test_nobody_sends_more_in_a_row_than_they_do(self):
        self.set_cell(self.CONTACTS, "Kai", "MostInARow", "1")
        self.assert_says("Row Kai_Grape_02: ", "is number 2 in a row, and Kai sends 1 at most")

    def test_a_voicemail_has_no_buttons_and_a_button_is_short(self):
        self.set_cell(self.LINES, "Mom_Scissors_03", "Choice1", "Call back")
        self.set_cell(self.LINES, "Kai_Grape_02", "Choice1", "Who on earth would order just the one grape?")
        self.assert_says("Row Mom_Scissors_03, column Choice1: ", "nobody can answer a voicemail", "Row Kai_Grape_02, column Choice1: ", "40 fit on a button", count=2)

    def test_the_wrong_sort_of_sender(self):
        self.set_cell(self.ITEMS, "Arlo_Ladder", "Kind", "Tip")
        self.assert_says("Row Arlo_Ladder, column Kind: ", "Arlo is a Stranger", "They can send WrongNumber")

    def test_an_ad_never_rings_like_an_order(self):
        self.set_cell(self.RULES, "Spam", "Buzz", "Full")
        self.set_cell(self.RULES, "Warning", "bCounts", "True")
        self.assert_says("Row Spam, column Buzz: ", "a full buzz means somebody needs an answer", "Row Warning, column bCounts: ", "nothing may crowd out a warning", count=2)

    def test_every_kind_has_its_limits(self):
        self.replace(self.RULES, "\nSpam,", "\nSpan,")
        self.assert_says("has no row Spam", "Row Span: isn't a kind of message", count=2)

    def test_a_brand_and_a_character_have_one_name(self):
        self.set_cell(self.CONTACTS, "TillFriday", "ShownAs", "Till Monday")
        self.set_cell(self.CONTACTS, "Nadia", "ShownAs", "Nadia")
        self.assert_says("the brand is called Till Friday", "DT_Characters calls that contact N.", count=2)

    def test_the_phone_only_has_orders_before_version_three(self):
        self.set_cell(self.ITEMS, "Kai_Grape", "Version", "2")
        self.assert_says("Row Kai_Grape, column Version: ", "until version 3 the phone only has orders on it", count=1)

    def test_a_cell_the_game_would_fill_with_nothing(self):
        self.set_cell(self.LINES, "Unknown_Warning_01", "Line", "{Custommer} was at your door again")
        self.assert_says("Row Unknown_Warning_01, column Line: ", "{Custommer} is not in Tokens.csv", "Did you mean Customer?", count=1)


class APhone(unittest.TestCase):
    """Tools/phone.py plays the phone of a whole demo. The limits have to hold in every game, and nothing may be lost for good."""

    @classmethod
    def setUpClass(cls):
        cls.phone = importlib.import_module("phone")
        check_data.check_cells(check_data.read_tables())
        cls.items = cls.phone.rows_of(check_data.PHONE_ITEMS)
        cls.rules = cls.phone.rows_of(check_data.PHONE_RULES)
        cls.games = [cls.phone.play(seed) for seed in range(300)]

    def on_day(self, day, reacts, trigger, who="", **player):
        """A game where one thing happened, to somebody who has said yes to Kai's friend."""
        return self.phone.Player(happened={(reacts, trigger): self.phone.Happened(day, who)}, **player)

    def test_a_day_never_fills_up(self):
        most, scenes = int(self.rules["AnyExtra"]["MostPerDay"]), self.phone.story_days(("Text", "Voicemail", "Door"))
        for game in self.games:
            last = {}
            for day, names in game.items():
                self.assertLessEqual(len(names), most)
                kinds = [self.items[name]["Kind"] for name in names]
                for name, kind in zip(names, kinds):
                    contact = self.items[name]["Contact"]
                    self.assertLessEqual(kinds.count(kind), int(self.rules[kind]["MostPerDay"]))
                    self.assertGreaterEqual(day, int(self.rules[kind]["FromDay"]))
                    self.assertGreater(day - last.get(kind, -99), int(self.rules[kind]["DaysBetween"]))
                    self.assertGreater(day - last.get(contact, -99), int(self.rules["SameContact"]["DaysBetween"]))
                    self.assertNotIn(contact, scenes.get(day, {}))
                    last[contact] = last[kind] = day

    def test_the_first_day_belongs_to_the_story(self):
        self.assertEqual({tuple(game[1]) for game in self.games}, {()})

    def test_every_everyday_message_turns_up_in_some_game(self):
        seen = {name for game in self.games for names in game.values() for name in names}
        everyday = {name for name, item in self.items.items() if item["Version"] != "0" and item["OnlyIf"] == "None" and item["ReactsTo"] in ("None", "Likes")}
        self.assertEqual(everyday - seen, set())

    def test_a_story_is_told_in_order_and_once(self):
        for game in self.games:
            order = [name for names in game.values() for name in names]
            self.assertEqual(len(order), len(set(order)))
            for place, name in enumerate(order):
                first = self.items[name]["Follows"]
                if first != "None":
                    self.assertIn(first, order[:place])

    def test_what_somebody_promised_always_comes(self):
        """Plumber says both regulars will tell you what they like. Desmond is the end of the wrong numbers, and he mentions the ladder."""
        for name in ("Kai_Fruity", "Nadia_Pines", "Arlo_Ladder", "Maureen_Birthday", "Desmond_Himself"):
            with self.subTest(name=name):
                self.assertGreater(sum(name in names for game in self.games for names in game.values()), 0.95 * len(self.games))

    def test_lenny_says_nothing_while_his_sister_has_his_phone(self):
        for game in self.games:
            self.assertEqual([name for name in game[13] if name.startswith("Lenny")], [])

    def test_a_tip_comes_the_day_it_happens(self):
        for reacts, trigger, name, day in (("HeatEvent", "SmellLeak", "Lenny_Smell", 6), ("HeatEvent", "LightLeakHour", "Kai_Window", 6),
                                           ("HeatEvent", "ExtraVisitor", "Kai_Line", 6), ("HeatEvent", "VisitorAtNight", "Nadia_Stairs", 6),
                                           ("StoryEvent", "Power.Outage", "PowerAndLight_NotUs", 6), ("HeatEvent", "NoiseHour", "Pruitt_Hum", 7)):
            with self.subTest(trigger=trigger):
                self.assertEqual([seed for seed in range(40) if name not in self.phone.play(seed, self.on_day(6, reacts, trigger))[day]], [])

    def test_a_tip_is_true_for_whoever_gets_it(self):
        def told(name, player):
            return any(name in names for names in self.phone.play(3, player).values())
        self.assertFalse(told("Lenny_Smell", self.on_day(6, "HeatEvent", "SmellLeak", owns={"Exhaust_FilterKit"})))
        self.assertFalse(told("Kai_Window", self.on_day(6, "HeatEvent", "LightLeakHour", owns={"Curtains_Blackout"})))
        self.assertFalse(told("Lenny_Smell", self.on_day(6, "HeatEvent", "SmellLeak", stayed_away={"Lenny"})))
        self.assertFalse(told("Nadia_Stairs", self.on_day(9, "HeatEvent", "VisitorAtNight", who="Referral")))
        self.assertTrue(told("Nadia_Stairs", self.on_day(9, "HeatEvent", "VisitorAtNight", who="Stranger")))

    def everything(self):
        """The rows of every later stage, as if all of it was in the game."""
        rows = [*self.items.values(), *self.phone.rows_of(check_data.PHONE_CONTACTS).values()]
        for row in rows:
            if row["Version"] == "0":
                self.addCleanup(row.update, Version="0")
                row["Version"] = "6"

    def test_a_warning_gets_through_a_full_day(self):
        self.everything()
        names = self.phone.play(1, self.on_day(8, "RivalStep", "Notice"))[8]
        self.assertIn("Unknown_Notice", names)
        self.assertEqual(len(names), 1 + int(self.rules["AnyExtra"]["MostPerDay"]))

    def test_only_the_regular_it_happened_to_says_so(self):
        self.everything()
        true = {"Customer.Lenny.Loyal", "Customer.Nadia.Loyal", "Customer.Referral.Loyal", "Story.Kai.Friend"}
        for who in ("Lenny", "Kai", "Nadia", "Referral", "Stranger"):
            with self.subTest(who=who):
                game = self.phone.play(1, self.on_day(9, "RivalMove", "LeanOnRegular", who=who, true=true))
                self.assertEqual([name for names in game.values() for name in names if name.endswith("_Offer")], [f"{who}_Offer"])

    def test_the_sign_before_a_robbery(self):
        """It comes the day before, every time, and harmless wrong numbers never run out around it."""
        self.everything()
        robberies = (45, 75, 105)
        for seed in range(20):
            dice, player, signs, harmless = random.Random(seed), self.phone.Player(), [], 0
            for day in range(1, 121):
                if day + 3 in robberies:
                    player.happened["RivalMove", "StashRobbery"] = self.phone.Happened(day + 3)
                for name in self.phone.pick_day(day, player, set(), dice):
                    if self.items[name]["Trigger"] == "StashRobbery":
                        signs.append(day)
                    harmless += day > 50 and self.items[name]["Kind"] == "WrongNumber" and self.items[name]["ReactsTo"] == "None"
            self.assertEqual(signs, [day - 1 for day in robberies])
            self.assertGreaterEqual(harmless, 2 * len(robberies))

    def ask(self, *words):
        return subprocess.run([sys.executable, str(TOOLS / "phone.py"), *words], capture_output=True, text=True)

    def test_the_tool_prints_what_you_ask_for(self):
        for words, code, piece in (([], 0, "Day 14"), (["7"], 0, "> Plumber: "), (["Kai"], 0, "i just delivered a grape"), (["smellleak"], 0, "two floors down"),
                                   (["N."], 0, "in the pines"), (["list"], 0, "Desmond"), (["Kia"], 2, "Nobody is called Kia"), (["Kai", "Lenny"], 2, "one thing at a time")):
            with self.subTest(words=words):
                result = self.ask(*words)
                self.assertEqual((result.returncode, result.stderr), (code, ""), result.stdout)
                self.assertIn(piece, result.stdout)


class ABulletin(unittest.TestCase):
    """Tools/radio.py prints what the two stations would say."""

    def say(self, *words):
        return subprocess.run([sys.executable, str(TOOLS / "radio.py"), *words], capture_output=True, text=True)

    def test_has_two_stories_and_the_weather_on_both_stations(self):
        result = self.say("SmellLeak", "Rain")
        self.assertEqual((result.returncode, result.stderr), (0, ""))
        for piece in ("Corvale Radio, 109.1", "Corvale Louder, 109.5", "It isn't gas.", "The garden show", "RAIN!"):
            self.assertIn(piece, result.stdout)

    def test_takes_about_half_a_minute(self):
        radio = importlib.import_module("radio")
        check_data.check_cells(check_data.read_tables())
        shortest, longest = radio.lengths()
        self.assertGreater(shortest, 15)
        self.assertLess(longest, 32)
        self.assertEqual(radio.bulletin(["News_LookIn", "News_Bus"], "News_Dry"),
                         ["News_Open", "News_Bus", "News_LookIn", "News_Dry", "News_Close"])

    def test_says_what_it_cant_do(self):
        for words, answer in ((["Smel"], "no story or weather called Smel"), (["Rain", "Storm"], "one kind of weather"),
                              (["Bus", "bus"], "never says the same thing twice"), (["Bus", "Goose", "Rent"], "has 2 stories")):
            with self.subTest(words=words):
                result = self.say(*words)
                self.assertEqual((result.returncode, result.stderr), (2, ""))
                self.assertIn(answer, result.stdout)


class WhatTheGameRefuses(Workshop):
    """Tables that look fine cell by cell, and that the game's own code won't load."""

    def delete_row(self, table, row):
        path = self.root / "Data" / table
        lines = cells_of(path.read_text(encoding="utf-8"))
        kept = [line for line in lines if line[0] != row]
        self.assertEqual(len(kept), len(lines) - 1, f"{table} should have the row {row}")
        out = io.StringIO()
        csv.writer(out, lineterminator="\n").writerows(kept)
        path.write_text(out.getvalue(), encoding="utf-8")

    def test_any_table_with_no_rows_left(self):
        for table in ("Audio/DT_Soundscape.csv", "Law/DT_CaseCharges.csv", "Story/Tokens.csv"):
            path = self.root / "Data" / table
            path.write_text(path.read_text(encoding="utf-8").split("\n")[0] + "\n", encoding="utf-8")
        self.assert_says("Data/Audio/DT_Soundscape.csv", "Data/Law/DT_CaseCharges.csv", "Data/Story/Tokens.csv",
                         "has its column names and no rows", count=3)

    def test_no_data_folder(self):
        shutil.rmtree(self.root / "Data")
        self.assert_says("The Data folder is missing", "Discard Changes", count=1)

    def test_a_hiding_spot_that_does_something_else(self):
        self.set_cell("Growing/DT_Equipment.csv", "Stash_Floorboard", "Effect", "PlantFood")
        self.assert_says("Row Stash_Floorboard, column Effect", "Put Concealment.", count=1)

    def test_rules_that_code_plays_by(self):
        for table, row in (("Law/DT_CaseRules.csv", "Stage3"), ("Progression/DT_SkillRules.csv", "Hardcore"),
                           ("Road/DT_RoadRules.csv", "Update1"), ("World/DT_TravelModes.csv", "Walk"),
                           ("World/DT_PropertyRules.csv", "Stage3")):
            self.delete_row(table, row)
        self.replace("Money/DT_MoneyRules.csv", "\nStandard,", "\nNormal,")
        self.set_cell("Core/DT_GameRules.csv", "FullGame", "MoneyRules", "Normal")
        self.assert_says("needs a row named Stage3", "needs a row named Standard", "needs a row named Hardcore", "needs a row named Update1",
                         "needs a row named Walk", "DT_PropertyRules: needs a row named Stage3", count=6)

    def test_a_deposit_report_with_no_amount(self):
        self.set_cell("Money/DT_MoneyLaws.csv", "CashDepositReport", "AmountUSD", "0")
        self.assert_says("Row CashDepositReport, column AmountUSD", "Structuring", "above 0", count=1)

    def test_a_deposit_report_with_no_amount_in_a_place_without_structuring(self):
        self.set_cell("Money/DT_MoneyLaws.csv", "CashDepositReport", "AmountUSD", "0")
        self.set_cell("Money/DT_MoneyLaws.csv", "Structuring", "bInForce", "False")
        self.assertEqual(self.run_check().returncode, 0)

    def test_something_an_arrest_doesnt_mention(self):
        self.delete_row("Progression/DT_CaughtCarryover.csv", "Turf")
        self.assert_says("Data/Progression/DT_CaughtCarryover.csv", "needs a row named Turf", count=1)

    def test_something_an_arrest_cant_know(self):
        self.replace("Progression/DT_CaughtCarryover.csv", "\nTurf,", "\nPlanes,")
        self.assert_says("Row Planes", "needs a row named Turf", count=2)

    def test_a_milestone_the_code_looks_for(self):
        self.delete_row("Progression/DT_SkillMilestones.csv", "Hort_Thirst")
        self.assert_says("Data/Progression/DT_SkillMilestones.csv", "needs a row named Hort_Thirst", count=1)

    def test_a_top_skill_level_that_makes_crews_too_careful(self):
        self.set_cell("Progression/DT_SkillRules.csv", "Standard", "MaxSkillLevel", "100")
        self.assert_says("Row Update2, column CarePerLevelPercent", "100", count=1)

    def test_pockets_that_come_after_the_road(self):
        self.set_cell("Road/DT_CarryPlaces.csv", "OnYou", "Release", "Update1")
        self.assert_says("Row OnYou, column Release", "Put Stage3", count=1)

    def test_a_rival_in_the_one_room_demo(self):
        self.set_cell("Core/DT_GameRules.csv", "FullDemo", "RivalRules", "Stage3")
        self.assert_says("Row FullDemo, column RivalRules", "The first rival crew arrives in stage 3", count=1)

    def test_a_move_that_comes_back_within_the_week(self):
        self.set_cell("Rivals/DT_RivalMoves.csv", "LeanOnRegular", "CooldownDays", "3")
        self.assert_says("Row LeanOnRegular, column CooldownDays", "at least 7", count=1)

    def test_a_deal_with_nothing_to_give_up(self):
        self.set_cell("Rivals/DT_TurfRules.csv", "Stage3", "ToleratedSharePercent", "30")
        self.assert_says("Row Stage3, column ToleratedSharePercent", "allows 30", count=1)

    def test_a_second_chance_before_the_first(self):
        self.set_cell("Rivals/DT_TurfRules.csv", "Stage3", "SecondChanceDays", "7")
        self.assert_says("Row Stage3, column SecondChanceDays", "less than AwayDays (14)", count=1)

    def test_respect_for_nothing_every_day(self):
        self.set_cell("Rivals/DT_RivalStanding.csv", "KeptADeal", "EveryDays", "0")
        self.assert_says("Row KeptADeal, column EveryDays", "above 0", count=1)

    def test_a_dog_with_a_worse_nose_than_an_officer(self):
        self.set_cell("Road/DT_RoadRules.csv", "Update1", "DogLimitGrams", "50")
        self.assert_says("Row Update1, column DogLimitGrams", "SmellLimitGrams (28)", count=1)

    def test_a_tag_that_runs_out_before_its_warning(self):
        self.set_cell("Road/DT_RoadRules.csv", "Stage3", "TagRenewDays", "3")
        self.assert_says("Row Stage3, column TagWarnDays", "TagRenewDays (3)", count=1)

    def test_a_no_that_comes_too_late(self):
        self.set_cell("Road/DT_StopAnswers.csv", "Look_No", "Release", "Update1")
        self.assert_says("Data/Road/DT_StopAnswers.csv", "refuse a search", "Stage3", count=1)

    def test_feet_and_a_car_with_no_room(self):
        self.set_cell("World/DT_TravelModes.csv", "Walk", "CarryLiters", "0")
        self.set_cell("World/DT_TravelModes.csv", "Car", "CarryLiters", "0")
        self.assert_says("Row Walk, column CarryLiters", "Row Car, column CarryLiters", count=2)

    def test_a_bus_has_no_room_of_its_own(self):
        """Nobody drives the bus, so what it carries is only a design note."""
        self.set_cell("World/DT_TravelModes.csv", "Bus", "CarryLiters", "0")
        self.assertEqual(self.run_check().returncode, 0)


class LettersNobodySees(Workshop):
    """Characters that look like nothing, or like something else, in the editor and in the game."""

    def test_a_character_with_no_width(self):
        self.replace("Economy/DT_PackageSizes.csv", "Eighth,1,an eighth,", "Eighth,1,an\u200b eighth,")
        self.assert_says("Row Eighth, column DisplayName", "nobody can see", "Put an eighth.", count=1)

    def test_a_control_character(self):
        self.replace("Economy/DT_PackageSizes.csv", "Eighth,1,an eighth,", "Eighth,1,an eighth\x07,")
        self.assert_says("Row Eighth, column DisplayName", "nobody can see", "Put an eighth.", count=1)

    def test_text_saved_in_the_wrong_character_set(self):
        for broken in ("caf\u00c3\u00a9", "it\u00e2\u20ac\u2122s", "caf\ufffd"):
            with self.subTest(broken):
                self.set_cell("Economy/DT_PackageSizes.csv", "Eighth", "DisplayName", broken)
                self.assert_says("Row Eighth, column DisplayName", broken, "wrong character set", count=1)

    def test_letters_from_other_languages(self):
        self.set_cell("Economy/DT_PackageSizes.csv", "Eighth", "DisplayName", "un huiti\u00e8me \u00c3 \u00c2 \u20ac \u65e5\u672c")
        self.assertEqual(self.run_check().returncode, 0, self.run_check().stdout)

    def test_digits_from_another_keyboard(self):
        """Unreal only reads 0 to 9. Python's own idea of a digit is wider."""
        for digits in ("\u0663\u0665", "\uff13\uff15"):
            with self.subTest(digits):
                self.set_cell("Economy/DT_PackageSizes.csv", "Eighth", "StreetPriceUSD", digits)
                self.assert_says("Row Eighth, column StreetPriceUSD", "is not a plain number", count=1)

    def test_a_line_break_after_a_name_or_a_number(self):
        self.set_cell("Economy/DT_PackageSizes.csv", "Eighth", "StreetPriceUSD", "35\n")
        self.assert_says("Row Eighth, column StreetPriceUSD", count=1)

    def test_a_line_break_in_a_row_name(self):
        self.replace("Economy/DT_PackageSizes.csv", "\nEighth,1,", '\n"Eighth\n",1,')
        self.assert_says("has to be one word of letters", "Put Eighth.")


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
        self.replace("Economy/DT_Bills.csv", "Electricity,", "Power,")
        self.assertIn("Row Electricity is gone", self.run_check().stdout)

    def test_a_number_that_became_nothing_is_asked_about(self):
        self.set_cell("Economy/DT_Bills.csv", "Rent", "FixedAmountUSD", "0")
        self.set_cell("Economy/DT_Bills.csv", "Rent", "LateFeeUSD", "20")
        self.assertIn("Row Rent, column FixedAmountUSD: was 160 and is now 0", self.run_check().stdout)

    def test_a_misspelled_row_name_is_fixed_where_it_was_typed(self):
        # The rows that point at it are right, so they shouldn't be told to copy the typo.
        self.replace("Economy/DT_PackageSizes.csv", "\nEighth,", "\nEigth,")
        out = self.assert_says("Data/Economy/DT_PackageSizes.csv:3:1", "Row Eigth: was called Eighth", "DT_Customers",
                               "Put Eighth back", count=1)
        self.assertNotIn("Did you mean Eigth", out)
        self.assertNotIn("Row Eighth is gone", out)

    def test_the_rent_under_another_name(self):
        self.replace("Economy/DT_Bills.csv", "Rent,1,", "Rents,1,")
        out = self.assert_says("Data/Economy/DT_Bills.csv:2:1", "Row Rents: was called Rent", "Put Rent back", count=1)
        self.assertNotIn("is gone", out)

    def test_a_row_other_tables_use_is_deleted(self):
        path = self.root / "Data/Economy/DT_PackageSizes.csv"
        path.write_text("".join(line for line in path.read_text(encoding="utf-8").splitlines(True) if not line.startswith("Eighth,")),
                        encoding="utf-8")
        self.assert_says("Data/Economy/DT_PackageSizes.csv", "Row Eighth is gone", "DT_Customers", count=1)

    def test_a_seed_with_a_typo_isnt_copied_into_the_rules(self):
        self.replace("Economy/DT_Seeds.csv", "\nShortNotice,", "\nShortnotice,")
        self.assert_says("Data/Economy/DT_Seeds.csv", "Row Shortnotice: was called ShortNotice", "Put ShortNotice back", count=1)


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

    def test_a_time_a_percent_and_a_power_of_ten(self):
        for table, column, typed, says in (
                ("Core/DT_GameRules.csv", "WakeUpHour", "7:00", "Put 7."), ("Core/DT_GameRules.csv", "WakeUpHour", "7:30", "Put 7 or 8."),
                ("Hallway/DT_HallVisits.csv", "FromHour", "7:30", "Put 7.5."), ("Economy/DT_Bills.csv", "FixedAmountUSD", "1e3", "Put 1000."),
                ("Economy/DT_GradePrices.csv", "PriceMultiplier", "100%", "Put 1."),
                ("Growing/DT_PlantStrains.csv", "FrameGrowthPerDay", "12.5%", "Put 0.125."),
                ("Growing/DT_PlantStrains.csv", "PotencyPercent", "20%", "Put 20.")):
            with self.subTest(column=column, typed=typed):
                self.assertIn(says, self.problem_with(table, column, typed))

    def test_names_the_code_looks_for(self):
        code = REPO / "Plugins/FeloniousSim/Source/FeloniousSim/Public/Progression"
        holdings = (code / "Carryover.h").read_text(encoding="utf-8").split("HoldingNames[HoldingCount] = {")[1].split("}")[0]
        self.assertEqual(re.findall(r'"(\w+)"', holdings), check_data.HOLDINGS)
        milestones = (code / "SkillModel.h").read_text(encoding="utf-8").split("namespace MilestoneRow")[1].split("\n\t}")[0]
        self.assertEqual(re.findall(r'"(\w+)"', milestones), check_data.MILESTONES_READ)

    def test_just_over_1_in_a_share_isnt_a_percent(self):
        self.assertNotIn("%", self.problem_with("Growing/DT_Equipment.csv", "LightOutput", "1.2"))

    def test_a_link_with_nothing_there_by_then(self):
        rows = {"Economy/DT_Seeds.csv": {"ShortNotice": {"Version": "2"}}}
        seeds = check_data.Table("Economy/DT_Seeds.csv")
        seeds.rows = rows["Economy/DT_Seeds.csv"]
        says = check_data.cell_problem(check_data.row_of("DT_Seeds"), "ShortNotice", {"DemoVersion": "1"}, {"Economy/DT_Seeds.csv": seeds})
        self.assertIn("ShortNotice only arrives in demo version 2, and this row is in version 1.", says)
        self.assertIn("give ShortNotice an earlier one in DT_Seeds", says)
        self.assertNotIn("  ", says)
        self.assertNotIn("None", says)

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
