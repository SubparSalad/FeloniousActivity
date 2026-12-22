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


class MistakesInALine(Workshop):
    """A slip on one line, told apart by what was typed, because the fix is a different key each time."""

    def test_a_comma_for_thousands_offers_the_whole_number_too(self):
        self.replace("Economy/DT_Customers.csv", ",170,", ",1,700,")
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
        self.assert_says("Data/Growing/DT_Equipment.csv:4:11\n", "Row Pot_11L", "never closes", count=1)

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
        self.assert_says("Data/Growing/DT_Equipment.csv:4:11\n", "Row Pot_11L", "space before the opening quote", count=1)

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
        for column, value in (("PollenFromFlowerProgress", "1"), ("CloneRootDays", "0"), ("CloneSeedlingShare", "0"),
                              ("RegularFemaleChancePercent", "0"), ("RegularFemaleChancePercent", "100")):
            with self.subTest(column=column, value=value):
                was = check_data.read_table(REPO / "Data/Growing/DT_GeneticsRules.csv").rows["Standard"][column]
                self.set_cell("Growing/DT_GeneticsRules.csv", "Standard", column, value)
                self.assert_says(f"Row Standard, column {column}: ", count=1)
                self.set_cell("Growing/DT_GeneticsRules.csv", "Standard", column, was)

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
    def assert_fine(self, *pieces):
        result = self.run_check()
        self.assertEqual((result.returncode, result.stderr), (0, ""), result.stdout)
        for piece in pieces:
            self.assertIn(piece, result.stdout)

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
    """docs/achievements.md: what the game counts, and what it gives an achievement for."""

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
        page = (REPO / "docs/achievements.md").read_text(encoding="utf-8")
        for name, row in check_data.read_table(REPO / "Data" / self.ACHIEVEMENTS).rows.items():
            self.assertIn(f"| {row['DisplayName']} | {row['Description']} |", page, f"{name} in docs/achievements.md")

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

    def test_every_rule_points_at_a_place_in_a_file(self):
        # Every message of a rule starts with a file, and with a row where there is one.
        self.set_cell("Growing/DT_Equipment.csv", "Lamp_GC75", "LightOutput", "0")
        self.assert_says("Data/Growing/DT_Equipment.csv:3:", "Row Lamp_GC75, column LightOutput", count=1)


class TheLadder(Workshop):
    def test_a_block_asks_for_the_savings_the_ladder_planned(self):
        self.set_cell("Progression/DT_Unlocks.csv", "Block_Hold", "ReqAmount", "20000")
        self.assert_says("Row Boss: DT_Unlocks asks for $20,000 saved to get Block, but the rung before moves up at $45,000.", count=1)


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
                           ("Road/DT_RoadRules.csv", "Update1"), ("World/DT_TravelModes.csv", "Walk")):
            self.delete_row(table, row)
        self.replace("Money/DT_MoneyRules.csv", "\nStandard,", "\nNormal,")
        self.set_cell("Core/DT_GameRules.csv", "FullGame", "MoneyRules", "Normal")
        self.assert_says("needs a row named Stage3", "needs a row named Standard", "needs a row named Hardcore", "needs a row named Update1",
                         "needs a row named Walk", count=5)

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
