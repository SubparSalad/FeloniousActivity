"""Tests for Tools/check-saves.py: reads structs written in every style the models use, and leaves things out of the
lists on purpose to see that the check names them. The checks on the save's numbers get small made-up projects.

Run them from anywhere:  python3 -m unittest discover -s Tools/tests
"""

import base64
import importlib
import sys
import tempfile
import unittest
import zlib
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
		int Count = 0;
	};
	enum class ESide : int { Left, Right };

	template <typename T>
	struct TColumn
	{
		T Value;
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
NOT_SAVED(BrickSim::FCounter, "it counts, for the log (never for the game)", Count)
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
        files = list(check_saves.the_code())
        found = check_saves.structs_of_the_simulation(files)
        self.assertGreater(len(found), 150)
        self.assertIn("Condition", found["GearSim::FGear"][1])
        lists = check_saves.the_lists()
        self.assertEqual(check_saves.problems_with_the_lists(found, lists), [])
        self.assertEqual(check_saves.problems_outside_structs(files, found, lists), [])


class ReadingAHeader(unittest.TestCase):
    def test_finds_each_struct_with_its_values_in_order(self):
        self.assertEqual(check_saves.structs_in(HEADER), {
            "BrickSim::FBrick": ["Cash", "Finish", "Weight", "Steps", "Labels", "Stamp"],
            "BrickSim::FPile": ["Bricks"],
            "BrickSim::FCounter": ["Count"],
            "BrickSim::Deep::FInner": ["Number"],
        })

    def test_finds_a_struct_however_it_is_written(self):
        for start in ("struct FELONIOUSSIM_API FOdd", "struct [[nodiscard]] FOdd", "struct alignas(8) FOdd", "struct FOdd final",
                      "struct FOdd final : public FBase, IThing", "class FOdd", "class FELONIOUSSIM_API FOdd : FBase"):
            found = check_saves.structs_in("namespace Odd {\n#define SOMETHING 1\n" + start + "\n{\n\tint Kept = 0;\n};\n}")
            self.assertEqual(list(found), ["Odd::FOdd"], start)
        self.assertEqual(check_saves.structs_in("typedef struct { int Kept; } FOdd;"), {"FOdd": ["Kept"]})
        self.assertEqual(check_saves.structs_in("typedef struct FTag { int Kept; } FOdd;"), {"FTag": ["Kept"]})
        self.assertEqual(check_saves.structs_in("DECLARE_ODD(FOdd)\nstruct FOdd { int Kept = 0; };"), {"FOdd": ["Kept"]})

    def test_reads_both_halves_of_an_if_even_with_a_brace_in_each(self):
        self.assertEqual(check_saves.structs_in("#if WITH_EDITOR\nstruct FOdd : FBase {\n#else\nstruct FOdd {\n#endif\n\tint Kept = 0;\n};"), {"FOdd": ["Kept"]})
        self.assertEqual(check_saves.structs_in("struct FOdd {\n#if A\n\tint One = 0;\n#elif B\n#if C\n\tint Two = 0;\n#endif\n#else\n\tint Three = 0;\n#endif\n};"),
                         {"FOdd": ["One", "Two", "Three"]})
        self.assertEqual(check_saves.structs_in("#ifdef A\nstruct FOne { int Kept = 0; };\n#else\nstruct FTwo { int Kept = 0; };\n#endif"), {"FOne": ["Kept"], "FTwo": ["Kept"]})

    def test_finds_a_value_however_it_is_written(self):
        for value in ("std::function<int(int, float)> Kept;", "alignas(8) int Kept = 3;", "decltype(Sum(1)) Kept{};", "int Kept : 3 = 0;",
                      "std::map<int, std::pair<int, int>> Kept = { { 1, { 2, 3 } } };", "[[maybe_unused]] int Kept;", "mutable int Kept[Most(3)] = {};",
                      "union { int Kept; };", "struct { int Kept = 0; };", "struct { int Low; } Kept;", "enum class EMood { Good, Bad } Kept = EMood::Good;",
                      "struct FPart { int Low; } Kept;", "int (*Kept)(int) = nullptr;", "const FBrick* Kept = nullptr;", "int Kept = Sum(1) + 2;"):
            found = check_saves.structs_in("struct FOdd\n{\n\t" + value + "\n\tvoid Do(int A = Sum(3)) const { int Local = 0; }\n\tint Last = 0;\n};")
            self.assertEqual(found["FOdd"], ["Kept", "Last"], value)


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

    def test_a_value_of_a_struct_that_is_handed_over_is_looked_at_too(self):
        header = HEADER + "namespace BrickSim { struct FCount { int Loose = 0; float Seconds = 0.f; }; }"
        start = LISTS + "NOT_SAVED(BrickSim::FCount, HandedOver"
        self.assertEqual(self.problems(start + ", Loose, Seconds)\n", header), [])
        self.assertIn("doesn't name the values of BrickSim::FCount", self.problems(start + ")\n", header)[0])
        self.assertIn("declares Loose, Seconds", self.problems(start + ", Loose)\n", header)[0])
        self.assertIn("doesn't name the values", self.problems(LISTS + 'NOT_SAVED(BrickSim::FCount, "it (really) goes, at once")\n', header)[0])

    def test_a_struct_on_both_is_named(self):
        problems = self.problems(LISTS + "NOT_SAVED(BrickSim::FPile, FromTables)\n")
        self.assertEqual(len(problems), 1)
        self.assertIn("has BrickSim::FPile more than once", problems[0])

    def test_a_new_value_and_two_swapped_values_are_named(self):
        grown = self.problems(LISTS, HEADER.replace("std::vector<FBrick> Bricks;", "std::vector<FBrick> Bricks;\n\t\tint NextId = 1;"))
        self.assertEqual(len(grown), 1)
        self.assertIn("declares Bricks, NextId", grown[0])
        swapped = self.problems(LISTS.replace("Cash, Finish", "Finish, Cash"))
        self.assertEqual(len(swapped), 1)
        self.assertIn("in the same order", swapped[0])


class ValuesOutsideStructs(unittest.TestCase):
    def loose(self, code):
        return check_saves.loose_values_in(code)

    def test_a_value_that_outlives_its_function_or_belongs_to_nobody_is_found(self):
        for code in ("namespace A { int Kept = 0; }", "namespace { std::vector<int> Kept; }", "namespace A { inline std::int64_t Kept{ 3 }; }",
                     "static float Kept;", "int Sum() { static int Kept = 0; return ++Kept; }", "thread_local int Kept = 0;",
                     "struct FA { static int Kept; };", "struct FA { inline static int Kept = 0; };", "extern int Kept;",
                     "int Sum() { if (true) { static std::map<int, int> Kept; } return 0; }"):
            self.assertEqual(self.loose(code), ["Kept"], code)

    def test_what_never_changes_and_what_is_no_value_is_fine(self):
        for code in ("#include <map>\n#define KEPT int Kept = 0;\nnamespace A { constexpr int Most = 4; }", "namespace A { inline constexpr char Text[] = \"x\"; }",
                     "namespace { const std::vector<int> Rows = { 1, 2 }; }", "int Sum(int A = 3);", "static bool Is(int A) { int Local = 0; return A > Local; }",
                     "namespace A { using FCents = int; struct FB; enum class EC { D }; }", "int Sum() { static const int Most = Work(3); return Most; }",
                     "struct FA { int Kept = 0; static FA Make(); static constexpr int Most = 3; };", "template <typename T> T Zero = T{};",
                     "extern \"C\" { int Sum(int A); }", "static_assert(sizeof(int) == 4, \"four\");", "FOut Write(const FIn& In, int B)\n{\n\tFOut Out;\n\treturn Out;\n}",
                     "bool FA::operator==(const FA& B) const { return true; }", "FA::FA() : Kept(0), Other{ 1 } { Kept = 2; }"):
            self.assertEqual(self.loose(code), [], code)

    def test_a_name_for_a_plain_list_is_found(self):
        self.assertEqual(check_saves.plain_lists_in("namespace A { struct FB { int C; }; using FList = std::vector<FB>; using FCents = std::int64_t; "
                                                    "using FCash = std::map<int, FCents>; using FCheck = bool (*)(const std::vector<int>&); }", {"A::FB"}), ["FCash"])


    def test_a_template_is_found_if_it_holds_anything(self):
        self.assertEqual(check_saves.templates_in(HEADER + "namespace A { template <typename T> struct TIs { static constexpr bool Yes = true; }; }"), ["BrickSim::TColumn"])

    def test_each_needs_a_reason_and_a_reason_needs_one(self):
        files = [("Public/Cash/BrickModel.h", HEADER), ("Private/Cash/BrickModel.cpp", "namespace { int Kept = 0; }")]
        reasons = LISTS + 'NOT_SAVED_OTHER(BrickSim::TColumn, "a column (of a table)")\nNOT_SAVED_OTHER(Kept, "for the log")\n'
        self.assertEqual(check_saves.problems_outside_structs(files, structs(), reasons), [])
        problems = check_saves.problems_outside_structs(files, structs(), LISTS + 'NOT_SAVED_OTHER(Gone, "for the log")\n')
        self.assertEqual(len(problems), 3)
        self.assertIn("BrickSim::TColumn in Public/Cash/BrickModel.h is a template", problems[0])
        self.assertIn("Kept in Private/Cash/BrickModel.cpp is a static or global value", problems[1])
        self.assertIn("names Gone", problems[2])


class ThePartsInUnreal(unittest.TestCase):
    HEADER = '''
UCLASS()
class FELONIOUSSIM_API UJarComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	/** Rows; "all" of them. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Jar", meta = (ClampMin = "0"))
	float Shown = 1.f;

	UPROPERTY(BlueprintAssignable, Category = "Jar")
	FOnJar OnJar;

	UFUNCTION(BlueprintCallable)
	void Fill(int32 Cents = 3);
	virtual void BeginPlay() override { Super::BeginPlay(); }

private:
	UPROPERTY(ReplicatedUsing = OnRep_View)
	FJarView View;
	CashSim::FBricks Model;
	FTimerHandle Timer;
};
USTRUCT()
struct FJarView { GENERATED_BODY() UPROPERTY() int32 Cents = 0; };
class UJarComponent;
'''

    def problems(self, lists):
        return check_saves.problems_with_unreal(check_saves.unreal_classes_in(self.HEADER), lists)

    def test_what_a_class_holds_is_found_without_its_settings(self):
        self.assertEqual(check_saves.unreal_classes_in(self.HEADER), {"UJarComponent": ["View", "Model", "Timer"]})

    def test_each_value_is_saved_or_has_a_reason(self):
        good = 'UNREAL_SAVES(UJarComponent, Model)\nUNREAL_FORGETS(UJarComponent, "it is (only) shown, and a clock", View, Timer)\n'
        self.assertEqual(self.problems(good), [])
        self.assertIn("UJarComponent holds Timer", self.problems(good.replace(", Timer", ""))[0])
        self.assertIn("names UJarComponent's Gone", self.problems(good.replace("Model)", "Model, Gone)"))[0])
        self.assertIn("names UJarComponent's Model more than once", self.problems(good.replace("View,", "View, Model,"))[0])
        self.assertIn("names UGone", self.problems(good + "UNREAL_SAVES(UGone, Model)\n")[0])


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


class AMadeUpProject(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = Path(folder.name)

    def write(self, path, text):
        (self.root / path).parent.mkdir(parents=True, exist_ok=True)
        (self.root / path).write_text(text, encoding="utf-8")


class ValueNumbers(AMadeUpProject):
    def problems(self, code, path=check_saves.SAVING_CODE + "/BrickSaveSections.cpp"):
        self.write(path, code)
        return check_saves.problems_with_value_numbers(self.root)

    def test_two_names_with_one_number_in_one_list_are_named(self):
        problems = self.problems("namespace BrickField\n{\n\tconstexpr std::uint16_t Cash = 1;\n\tconstexpr std::uint16_t Finish = 1;\n}\n")
        self.assertEqual(len(problems), 1)
        self.assertIn("BrickField gives Cash and Finish the same number, 1", problems[0])
        game = check_saves.BROWSER_CODE + "/GameSave.cpp"
        problems = self.problems("enum EExtra : std::uint16_t\n{\n\tSeed = 1,\n\tSoil, // 2\n\tDoor = 2,\n};\n", game)
        self.assertIn("EExtra gives Soil and Door the same number, 2", problems[-1])

    def test_the_same_number_in_two_lists_is_fine(self):
        self.assertEqual(self.problems(
            "namespace BrickField { constexpr std::uint16_t Cash = 1; }\nnamespace PileField { constexpr std::uint16_t Bricks = 1; }\n"
            "enum EExtra : std::uint16_t { Seed = 1, Soil = 2, Last = Soil };\n"
            "constexpr std::uint16_t ClockVersion = 1; constexpr std::uint16_t MoneyVersion = 1; // not value numbers\n"), [])

    def test_one_function_writing_a_number_twice_is_named(self):
        for second in ("Fields.Bool(1, bBanded);",
                       "if (bBanded)\n\t{\n\t\tFields.Bool(1, bBanded);\n\t}",  # how a new value that is left out looks
                       "Fields.Bool(BrickField::Cash, bBanded);"):
            problems = self.problems("namespace BrickField { constexpr std::uint16_t Cash = 1; }\n"
                                     "void BrickFields(TFields& Fields)\n{\n\tFields.Cents(1, Cash);\n\t" + second + "\n}\n")
            self.assertEqual(len(problems), 1, second)
            self.assertIn("BrickFields writes value number 1 twice into Fields (Cents, then Bool)", problems[0])
        problems = self.problems("void Write(FFieldWriter& Out)\n{\n\tWriteStats(Out, 3, A);\n\tOut.WriteBool(3, B);\n}\n")
        self.assertIn("writes value number 3 twice into Out", problems[0])

    def test_a_number_written_again_for_a_good_reason_is_fine(self):
        self.assertEqual(self.problems('''
void BrickFields(TFields& Fields)
{
	Fields.Must(1);
	Fields.Cents(1, Cash);
	Fields.List(2, Bricks, Count, [](auto& Inner, auto& Brick)
	{
		Inner.Cents(1, Brick.Cash);
		Inner.List(2, Brick.Marks, Marks, [](auto& Inner, auto& Mark) { Inner.Count(1, Mark); });
	});
	if constexpr (TFields::bReading)
	{
		Fields.Count(3, Old);
	}
	else if (bNew)
	{
		Fields.Count(3, New);
	}
	else
		Fields.Count(3, Newest); // no braces: can't be compared
	switch (Kind)
	{
	case 1: Fields.Bool(4, A); break;
	default: Fields.Bool(4, B); break;
	}
	if (bShort)
	{
		Fields.Bool(5, A);
		return;
	}
	Fields.Bool(5, B);
#if WITH_EDITOR
	Fields.Bool(6, A);
#else
	Fields.Bool(6, B);
#endif
}
void PileFields(TFields& Fields) { Fields.Cents(1, Cash); }
void Write(FFieldWriter& Out)
{
	for (const FPile& Pile : Piles)
	{
		FFieldWriter Object;
		Object.WriteInt32(1, Pile.Count); // once for every pile, each into its own object
		Out.WriteObject(2, Object);
	}
	for (const FBrick& Brick : Loose)
	{
		FFieldWriter Object;
		Object.WriteInt32(1, Brick.Count);
		Out.WriteObject(3, Object);
	}
}
void Read(const FFieldReader& In) { In.ReadInt32(1, A); In.ReadInt64(1, B); } // reading again does no harm
'''), [])


class NewKinds(AMadeUpProject):
    PLAN = ('## Reserved numbers\n\n### Section kinds\n\n| Kind | For | Taken by |\n| --- | --- | --- |\n| 5 | The last tenant | 12 |\n'
            '| 13, 14 | The cross book | |\n| 71 to 79 | Police | |\n| 200 to 203, 250, 777 | Never. The tests use them | |\n'
            "| 1000 to 1899 | \"Must know\": a feature's own kind plus 1000 | |\n| 60010 to 60099 | Browser | |\n\n### Value numbers\n\n"
            "| Block | Feature |\n| --- | --- |\n| 500 to 519 | Never |\n")

    def problems(self, plugin=(), browser=(), plan=PLAN):
        kinds = {"Clock": 2, "Heat": 40, **dict(plugin)}
        self.write(check_saves.SECTION_NUMBERS, "namespace Section\n{\n" +
                   "".join(f"\tinline constexpr std::uint16_t {name} = {number};\n" for name, number in kinds.items()) + "}\n")
        self.write(check_saves.BROWSER_CODE + "/GameSave.cpp", "".join(
            f"constexpr std::uint16_t {name} = {number};\n" for name, number in {"ExtrasType": 60000, **dict(browser)}.items()))
        self.write(check_saves.SAVE_PLAN, plan)
        return check_saves.problems_with_new_kinds(self.root)

    def test_kinds_from_before_and_from_the_table_are_fine(self):
        self.assertEqual(self.problems(), [])
        self.assertEqual(self.problems({"Tenant": 5, "Cross": 14, "Police": 79, "MustHeat": 1040, "MustCross": 1013},
                                       {"SkinType": 60099}), [])

    def test_a_kind_nobody_handed_out_is_named(self):
        for kind in (6, 70 + 10, 500, 1006, 1200, 60002):
            problems = self.problems({"Odd": kind})
            self.assertEqual(len(problems), 1, kind)
            self.assertIn(f"Section kind {kind} (Odd) is not one the save plan handed out. Take a number from the table", problems[0])
        self.assertIn("Section kind 60002 (SkinType)", self.problems(browser={"SkinType": 60002})[0])

    def test_a_kind_that_is_not_a_plain_number_is_named(self):
        for value in ("FirstMustKnowSection + 68", "0x44", "Heat + 1"):
            problems = self.problems({"Away": value})
            self.assertEqual(len(problems), 1, value)
            self.assertIn("Section kind Away isn't written as a plain number", problems[0])

    def test_a_kind_on_a_never_row_is_named(self):
        for kind in (200, 777, 1250):
            self.assertIn(f"Section kind {kind} (Odd)", self.problems({"Odd": kind})[0])

    def test_a_table_that_cannot_be_read_is_a_problem(self):
        for plan in ("", "### Section kinds\n\nSoon.\n", self.PLAN.replace("### Section kinds", "### Kinds"),
                     self.PLAN.replace("| 13, 14 |", "| 13 and 14 |")):
            problems = self.problems(plan=plan)
            self.assertEqual(len(problems), 1, plan)
            self.assertIn("can't be read", problems[0])
        (self.root / check_saves.SAVE_PLAN).unlink()
        self.assertIn("can't be read", check_saves.problems_with_new_kinds(self.root)[0])


def number(value, size):
    return value.to_bytes(size, "little")


def a_section(kind):
    """A section as a file holds it: its kind, the key "a", version 1, and three bytes in it."""
    return number(kind, 2) + number(1, 2) + b"a" + number(1, 2) + number(3, 4) + b"xyz"


def a_save(*kinds):
    body = b"FASV" + number(2, 2) + number(1, 2) + number(7, 8) + number(len(kinds), 4) + b"".join(map(a_section, kinds))
    return body + number(zlib.crc32(body), 4)


def a_journal(*kinds):
    """One record that removes a section of kind 9 and puts one of each of the kinds."""
    removed = number(2, 1) + number(9, 2) + number(0, 2)
    body = number(8, 8) + number(len(kinds) + 1, 2) + removed + b"".join(number(1, 1) + a_section(kind) for kind in kinds)
    return b"FASV" + number(2, 2) + number(2, 2) + bytes(8) + number(len(body), 4) + number(zlib.crc32(body), 4) + body


class OldSaves(AMadeUpProject):
    FIXTURE = check_saves.FIXTURES + "/Version1/Run."

    def setUp(self):
        super().setUp()
        self.write(check_saves.SECTION_NUMBERS, "namespace Section\n{\n\tinline constexpr std::uint16_t Clock = 2;\n"
                                                "\tinline constexpr std::uint16_t Heat = 40;\n}\n")
        self.write(check_saves.BROWSER_CODE + "/Stickers.h", "inline constexpr std::uint16_t StickersType = 60001;\n")

    def browser_save(self, *kinds):
        text = base64.urlsafe_b64encode(a_save(*kinds)).decode().rstrip("=")
        self.write(check_saves.OLD_SAVES + "/day.save", text + ".not-part-of-it\n")

    def problems(self):
        return check_saves.problems_with_old_saves(self.root)

    def test_every_kind_in_a_save_or_a_journal_is_fine(self):
        self.write(self.FIXTURE + "fasave.hex", a_save(2).hex() + "\n")
        self.write(self.FIXTURE + "fajournal.hex", a_journal(40).hex() + "\n")
        self.browser_save(60001)
        self.assertEqual(self.problems(), [])

    def test_a_kind_in_no_old_save_is_named(self):
        self.write(self.FIXTURE + "fasave.hex", a_save(2, 60001).hex())  # a browser kind counts only in the browser's saves
        self.write(self.FIXTURE + "fajournal.hex", a_journal(40).hex()[:-2])  # a cut-off record doesn't count
        self.browser_save(2, 40)
        problems = self.problems()
        self.assertEqual(len(problems), 2)
        self.assertIn("Section kind 40 (Heat) is in no old save", problems[0])
        self.assertIn("Section kind 60001 (StickersType) is in no old save", problems[1])

    def test_a_damaged_save_is_named(self):
        self.write(self.FIXTURE + "fasave.hex", a_save(2, 40).hex()[:-2] + "00")
        self.browser_save(60001)
        problems = self.problems()
        self.assertIn("Run.fasave.hex can't be read as an old save", problems[0])
        self.assertEqual(len(problems), 3)


if __name__ == "__main__":
    unittest.main()
