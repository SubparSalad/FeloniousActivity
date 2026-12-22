"""Tests for Tools/check-structs.py: moves the C++ row structs and the schema in Tools/check-data.py apart, and checks
that the message names both sides.

Run them from anywhere:  python3 -m unittest discover -s Tools/tests
"""

import importlib
import sys
import unittest
from pathlib import Path

TOOLS = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(TOOLS))
check_structs = importlib.import_module("check-structs")

ENUMS = {"EWeekday": ("Rows.h", ["Monday", "Tuesday"])}
STRUCT = '''
/** One row of DT_Things. */
USTRUCT(BlueprintType)
struct FThingRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "1"))
	int32 Version = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "0", ClampMax = "1"))
	float Chance = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	EWeekday Day = EWeekday::Monday;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FName Friend;
};
'''
SCHEMA = {"Version": ("int", 1, 6), "Chance": ("num", 0, 1), "Day": ("enum", ["Monday", "Tuesday"]),
          "Friend": ("row", ("DT_Things",), True, False, ())}


class TheRealStructs(unittest.TestCase):
    def test_fit_the_schema(self):
        self.addCleanup(check_structs.problems.clear)
        structs, enums = check_structs.read_code()
        checked = 0
        for name, (where, table, properties) in structs.items():
            checked += check_structs.check_table(name, (where, table, properties), check_structs.SCHEMA[table], enums)
        self.assertEqual(check_structs.problems, [])
        self.assertGreater(checked, 500)


class OneStruct(unittest.TestCase):
    def problems_with(self, struct=STRUCT, **schema):
        check_structs.problems.clear()
        self.addCleanup(check_structs.problems.clear)
        match = check_structs.STRUCT.search(struct)
        properties = {m["name"]: m for m in check_structs.PROPERTY.finditer(match["body"])}
        columns = {column: kind for column, kind in {**SCHEMA, **schema}.items() if kind}
        check_structs.check_table("FThingRow", ("Rows.h", "DT_Things", properties), ("Things/DT_Things.csv", columns), ENUMS)
        return list(check_structs.problems)

    def assert_one(self, found, *pieces):
        self.assertEqual(len(found), 1, found)
        for piece in pieces:
            self.assertIn(piece, found[0])

    def test_that_fits(self):
        self.assertEqual(self.problems_with(), [])

    def test_a_column_the_struct_doesnt_have(self):
        self.assert_one(self.problems_with(Colour=("text",)), "Things/DT_Things.csv", "column Colour", "FThingRow", "Rows.h")

    def test_a_property_the_table_doesnt_have(self):
        self.assert_one(self.problems_with(Friend=None), "no column Friend")

    def test_capitals_count(self):
        found = self.problems_with(Friend=None, friend=("name",))
        self.assertTrue(any("Did you mean Friend?" in line for line in found), found)

    def test_a_fraction_in_a_whole_number_property(self):
        self.assert_one(self.problems_with(Version=("num", 1, 6)), "Version", "int32")

    def test_a_word_the_enum_doesnt_have(self):
        self.assert_one(self.problems_with(Day=("enum", ["Monday", "Someday"])), "Someday", "EWeekday")

    def test_fewer_words_than_the_enum_is_fine(self):
        self.assertEqual(self.problems_with(Day=("enum", ["Monday"])), [])

    def test_a_wider_range_than_the_property(self):
        self.assert_one(self.problems_with(Chance=("num", 0, 100)), "Chance", "0 to 100", "ClampMax 1")
        self.assert_one(self.problems_with(Version=("int", 0, 6)), "Version", "0 to 6", "ClampMin 1")

    def test_a_name_kept_in_a_number(self):
        self.assert_one(self.problems_with(Chance=("name",)), "Chance", "float")

    def test_a_number_without_a_starting_value(self):
        self.assert_one(self.problems_with(STRUCT.replace("Chance = 0.f", "Chance")), "Chance", "starting value")


class TheGuides(unittest.TestCase):
    def test_a_struct_the_page_says_is_in_the_plugin_and_is_not(self):
        check_structs.problems.clear()
        self.addCleanup(check_structs.problems.clear)
        structs, _ = check_structs.read_code()
        by_table = {table: name for name, (_, table, _) in structs.items()}
        check_structs.check_guides(by_table, {})
        self.assertEqual(check_structs.problems, [])
        del by_table["DT_CaseCharges"]
        check_structs.check_guides(by_table, {})
        (problem,) = check_structs.problems
        self.assertIn("Data/row-structs.md", problem)
        self.assertIn("DT_CaseCharges as CaseChargeRow", problem)


class TheModelsLimits(unittest.TestCase):
    """The plugin refuses a table with a number outside its own limits, so a ✓ from check-data.py has to mean the same ones."""

    CODE = '''
	inline constexpr TNumberColumn<FThing> ThingNumberColumns[] = {
		{ "Chance", &FThing::Chance, 0.f, 0.5f },
	};
'''

    def problems_with(self, code, **schema):
        check_structs.problems.clear()
        self.addCleanup(check_structs.problems.clear)
        compared = check_structs.check_limits("ThingColumns.h", code, {"ThingNumberColumns": "DT_Things"},
                                              {"DT_Things": ("Things/DT_Things.csv", {**SCHEMA, **schema})})
        return compared, list(check_structs.problems)

    def test_are_the_schemas(self):
        check_structs.problems.clear()
        self.addCleanup(check_structs.problems.clear)
        compared = sum(check_structs.check_limits(name, path.read_text(encoding="utf-8"), check_structs.MODELS.get(name, {}), check_structs.SCHEMA)
                       for name, path in check_structs.model_headers().items())
        self.assertEqual(check_structs.problems, [])
        self.assertGreater(compared, 130)

    def test_the_same_limits(self):
        self.assertEqual(self.problems_with(self.CODE, Chance=("num", 0, 0.5)), (1, []))

    def test_a_wider_schema_names_both_sides(self):
        _, (problem,) = self.problems_with(self.CODE)
        for piece in ("DT_Things.csv, column Chance", "from 0 to 1", "from 0 to 0.5", "ThingColumns.h"):
            self.assertIn(piece, problem)

    def test_a_list_that_is_gone(self):
        self.addCleanup(check_structs.problems.clear)
        lists = {"ThingColumns.h": {"ThingNumberColumns": "DT_Things"}}
        for code, problems in ({"ThingColumns.h": self.CODE}, 0), ({"ThingColumns.h": ""}, 1), ({}, 1):
            check_structs.problems.clear()
            check_structs.check_lost_lists(code, lists)
            self.assertEqual(len(check_structs.problems), problems, code)
        self.assertIn("ThingNumberColumns", check_structs.problems[0])
        self.assertIn("ThingColumns.h", check_structs.problems[0])

    def test_a_list_nobody_told_this_check_about(self):
        _, (problem,) = self.problems_with(self.CODE.replace("ThingNumber", "OtherNumber"))
        self.assertIn("OtherNumberColumns", problem)


if __name__ == "__main__":
    unittest.main()
