"""Tests for Tools/check-saves.py: reads structs written in every style the models use, and leaves things out of the
lists on purpose to see that the check names them.

Run them from anywhere:  python3 -m unittest discover -s Tools/tests
"""

import importlib
import sys
import unittest
from pathlib import Path

TOOLS = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(TOOLS))
check_saves = importlib.import_module("check-saves")

HEADER = '''
#include <vector>
// struct FOnlyInAComment { int Nothing = 0; };
namespace BrickSim
{
	using FCents = std::int64_t;
	enum class EStep : std::uint8_t { None, Count };
	inline constexpr const char* StepNames[1] = { "None; {struct FText" };

	template <typename T>
	struct TColumn
	{
		T Value;
	};

	struct FBrick; // only announced here

	// One brick.
	struct FBrick
	{
		FCents Cash = 0;          // what's in it; "all" of it
		float Finish = 1.f, Weight = 0.f;
		EStep Steps[4] = { EStep::None, EStep::None };
		std::map<int, std::string> Labels{};
		static constexpr int Most = 4;

		bool IsFull() const { return Cash > 0; }
		FCents Half() const;
		bool operator<(const FBrick& Other) const { return Cash < Other.Cash; }
		bool operator==(const FBrick&) const = default;
		int Stamp = 0;
	};

	struct FPile : FBrick
	{
		std::vector<FBrick> Bricks;
	};

	class FCounter
	{
		struct FPrivate { int Hidden = 0; };
	};

	inline int Sum(const FPile& Pile) { int Total = 0; for (const FBrick& Brick : Pile.Bricks) { Total += 1; } return Total; }
	namespace Deep { struct FInner { int Number = 0; }; }
}
'''
LISTS = '''
SAVE_FIELDS(BrickSim::FBrick, Cash, Finish, Weight,
	Steps, Labels, Stamp)
SAVE_FIELDS(BrickSim::FPile, Bricks)
NOT_SAVED(BrickSim::Deep::FInner, FromTables) // a table row
'''
NUMBERS = '''
namespace Section
{
	inline constexpr std::uint16_t Clock = 2; // when = 7;
	inline constexpr std::uint16_t Bricks = 35;
}
inline constexpr std::uint16_t ClockVersion = 1;
'''
CODE = "case Section::Clock:\n\treturn ClockVersion;\ncase Section::Bricks:\n\treturn BricksVersion;\n"
TABLE = "| Section | Number |\n| --- | --- |\n| Clock | 2 | none |\n| Bricks | 35 (36 to 39 kept) | the home |\n"


def structs(header=HEADER):
    return {name: ("Cash/BrickModel.h", values) for name, values in check_saves.structs_in(header).items()}


class TheRealGame(unittest.TestCase):
    def test_forgets_nothing(self):
        found = check_saves.structs_of_the_simulation()
        self.assertGreater(len(found), 150)
        self.assertIn("Condition", found["GearSim::FGear"][1])
        lists = (check_saves.ROOT / check_saves.LISTS).read_text(encoding="utf-8")
        self.assertEqual(check_saves.problems_with_the_lists(found, lists), [])


class ReadingAHeader(unittest.TestCase):
    def test_finds_each_struct_with_its_values_in_order(self):
        self.assertEqual(check_saves.structs_in(HEADER), {
            "BrickSim::FBrick": ["Cash", "Finish", "Weight", "Steps", "Labels", "Stamp"],
            "BrickSim::FPile": ["Bricks"],
            "BrickSim::Deep::FInner": ["Number"],
        })


class TheLists(unittest.TestCase):
    def problems(self, lists, header=HEADER):
        return check_saves.problems_with_the_lists(structs(header), lists)

    def test_are_fine_when_everything_is_on_one(self):
        self.assertEqual(self.problems(LISTS), [])

    def test_a_struct_on_neither_is_named(self):
        problems = self.problems(LISTS.replace("NOT_SAVED(BrickSim::Deep::FInner", "// NOT_SAVED(BrickSim::Deep::FInner"))
        self.assertEqual(len(problems), 1)
        self.assertIn("BrickSim::Deep::FInner in Cash/BrickModel.h is on neither list", problems[0])

    def test_a_struct_that_is_gone_is_named(self):
        problems = self.problems(LISTS + "NOT_SAVED(BrickSim::FGone, HandedOver)\n")
        self.assertEqual(len(problems), 1)
        self.assertIn("names BrickSim::FGone, and no header has", problems[0])

    def test_a_struct_on_both_is_named(self):
        problems = self.problems(LISTS + "NOT_SAVED(BrickSim::FPile, HandedOver)\n")
        self.assertEqual(len(problems), 1)
        self.assertIn("has BrickSim::FPile more than once", problems[0])

    def test_a_new_value_and_two_swapped_values_are_named(self):
        grown = self.problems(LISTS, HEADER.replace("std::vector<FBrick> Bricks;", "std::vector<FBrick> Bricks;\n\t\tint NextId = 1;"))
        self.assertEqual(len(grown), 1)
        self.assertIn("declares Bricks, NextId", grown[0])
        swapped = self.problems(LISTS.replace("Cash, Finish", "Finish, Cash"))
        self.assertEqual(len(swapped), 1)
        self.assertIn("in the same order", swapped[0])


class TheSections(unittest.TestCase):
    def problems(self, numbers=NUMBERS, code=CODE, table=TABLE):
        return check_saves.problems_with_the_sections(numbers, code, table)

    def test_are_fine_with_a_version_check_and_a_row_each(self):
        self.assertEqual(self.problems(), [])

    def test_one_without_a_version_check_or_a_row_is_named(self):
        self.assertIn("Section 35 (Bricks) isn't in CurrentVersionOf", self.problems(code=CODE.replace("Section::Bricks", "Section::Other"))[0])
        self.assertIn("Section 35 (Bricks) has no row", self.problems(table=TABLE.replace("35", "36"))[0])

    def test_two_with_one_number_are_named_once(self):
        problems = self.problems(numbers=NUMBERS.replace("35", "2"))
        self.assertEqual(len(problems), 1)
        self.assertIn("Clock and Bricks both have section number 2", problems[0])

    def test_finding_none_at_all_is_a_problem(self):
        self.assertIn("No section numbers were found", self.problems(numbers="namespace Section {}")[0])


if __name__ == "__main__":
    unittest.main()
