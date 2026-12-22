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
        self.assert_one(self.problems_with(Colour=("text",)), "Data/Things/DT_Things.csv", "column Colour", "FThingRow", "Rows.h")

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


if __name__ == "__main__":
    unittest.main()
