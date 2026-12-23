// Automated tests for the check of a product's name (Naming/ProductName.h), against the
// real list in Data/Core/DT_RefusedNames.csv and the names the name screen suggests.
// A name on the list must be refused whatever its capitals, accents, spaces, hyphens and
// apostrophes, and no ordinary name may be.
// Run them with: bash Tools/test-sim.sh

#include "PlantData.h"
#include "TestFramework.h"

#include "Naming/ProductName.h"

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <string_view>
#include <vector>

using namespace NameSim;

namespace
{
	constexpr int Limit = 24; // the name box's length in docs/ui/README.md, screen 5

	std::string Root()
	{
		const char* FromEnvironment = std::getenv("SIM_REPO_ROOT");
		return std::string(FromEnvironment ? FromEnvironment : ".");
	}

	int ColumnOf(const SimTest::FCsvTable& Table, const std::string& Name)
	{
		const auto Found = std::find(Table.Header.begin(), Table.Header.end(), Name);
		return Found == Table.Header.end() ? -1 : static_cast<int>(Found - Table.Header.begin());
	}

	struct FLoaded
	{
		FRefusedList List;
		std::vector<std::string> Problems;
	};

	// Data/Core/DT_RefusedNames.csv, as BuildRefusedNames copies it in Unreal.
	const FLoaded& Real()
	{
		static const FLoaded Loaded = []
		{
			FLoaded Out;
			const SimTest::FCsvTable Table = SimTest::ReadCsv(Root() + "/Data/Core/DT_RefusedNames.csv");
			Out.Problems = Table.Problems;
			const int Words = ColumnOf(Table, "Refused");
			const int Match = ColumnOf(Table, "Match");
			if (Words < 0 || Match < 0)
			{
				Out.Problems.push_back("DT_RefusedNames has no Refused or no Match column");
				return Out;
			}
			std::vector<FRefused> Rows;
			for (const std::vector<std::string>& Row : Table.Rows)
			{
				FRefused Refused;
				Refused.RowName = Row[0];
				Refused.Words = Row[static_cast<std::size_t>(Words)];
				const std::string& How = Row[static_cast<std::size_t>(Match)];
				if (How != "Whole" && How != "Contains")
				{
					Out.Problems.push_back(Refused.RowName + ": Match is " + How);
				}
				Refused.Match = How == "Contains" ? EMatch::Contains : EMatch::Whole;
				Rows.push_back(Refused);
			}
			Out.List = MakeList(Rows);
			return Out;
		}();
		return Loaded;
	}

	// The stash jar's name and the names the name screen suggests (Tools/prototype/names.csv).
	std::vector<std::string> NamesFor(const std::string& Use)
	{
		std::vector<std::string> Names;
		const SimTest::FCsvTable Table = SimTest::ReadCsv(Root() + "/Tools/prototype/names.csv");
		const int UseColumn = ColumnOf(Table, "Use");
		for (const std::vector<std::string>& Row : Table.Rows)
		{
			if (UseColumn >= 0 && Row[static_cast<std::size_t>(UseColumn)] == Use)
			{
				Names.push_back(Row[0]);
			}
		}
		return Names;
	}

	FRefusedList Small()
	{
		return MakeList({ { "Own_Jar", "Plumber's Choice", EMatch::Contains, "" }, { "Brand_Short", "Raw", EMatch::Whole, "" },
			{ "Brand_Long", "Zig-Zag", EMatch::Contains, "" } });
	}

	EVerdict VerdictOf(const std::string& Typed, const FRefusedList& List = Small(), int Most = Limit)
	{
		return Check(Typed, List, Most).Verdict;
	}
}

SIM_TEST("product name: a key has no capitals, accents, spaces, hyphens or apostrophes")
{
	EXPECT_TRUE(Key("Plumber's Choice") == "plumberschoice", "the jar's name: " + Key("Plumber's Choice"));
	EXPECT_TRUE(Key("  PLUMBERS - choice ") == "plumberschoice", "shouted, spaced and hyphenated");
	EXPECT_TRUE(Key("Plumber\xE2\x80\x99s Choice") == "plumberschoice", "with a phone's curly apostrophe");
	EXPECT_TRUE(Key("Pok\xC3\xA9mon") == "pokemon" && Key("POK\xC3\x89MON") == "pokemon", "e with an accent, small and capital");
	EXPECT_TRUE(Key("\xC5\xBD\xC5\xBE\xC3\x80\xC3\xA0\xC3\x91\xC3\xB1\xC3\x87\xC3\xA7") == "zzaanncc", "the ends of the accented range, and n and c");
	EXPECT_TRUE(Key("\xC3\x98\xC3\xB8\xC5\x81\xC5\x82\xC4\x90\xC4\x91\xC4\xB1") == "oollddi", "letters with a stroke, and the dotless i");
	EXPECT_TRUE(Key("\xC3\x86\xC3\xA6") == "\xC3\xA6\xC3\xA6" && Key("\xC5\x92") == "\xC5\x93", "letters with no plain form only become small");
	EXPECT_TRUE(Key("S\xC4\xB8ittles") == "skittles" && Key("A\xC3\x90IDAS") == "adidas" && Key("a\xC3\xB0idas") == "adidas", "the kra and the eth can't stand in for k and d");
	EXPECT_TRUE(Key("Plumber\xC3\x9F Choice") == "plumberschoice" && Key("\xC5\x8A\xC5\x8B") == "nn", "nor the sharp s for s, or the eng for n");
	EXPECT_TRUE(Key("Unit 4B") == "unit4b", "digits stay");
	EXPECT_TRUE(Key(" -'\xE2\x80\x99").empty() && Key("").empty(), "nothing to compare in punctuation");
	EXPECT_TRUE(Key(Key("\xC3\x89t\xC3\xA9 4-B")) == Key("\xC3\x89t\xC3\xA9 4-B"), "a key of a key is the same key");
}

SIM_TEST("product name: every letter from A-grave to z-caron folds to a small letter, and folding twice changes nothing")
{
	int Letters = 0;
	for (std::uint32_t Code = 0x00C0; Code <= 0x017E; ++Code)
	{
		const std::string Letter{ static_cast<char>(0xC0 | (Code >> 6)), static_cast<char>(0x80 | (Code & 0x3F)) };
		const std::string Folded = Key(Letter);
		if (Code == 0x00D7 || Code == 0x00F7)
		{
			EXPECT_TRUE(Folded.empty() && !AllowedCharacters(Letter), "the times and divide signs aren't letters");
			continue;
		}
		++Letters;
		EXPECT_TRUE(AllowedCharacters(Letter), "U+" + std::to_string(Code) + " can be typed");
		EXPECT_TRUE(Characters(Folded) == 1, "U+" + std::to_string(Code) + " folds to one letter");
		EXPECT_TRUE(Key(Folded) == Folded, "U+" + std::to_string(Code) + " folds to something that stays put");
		const bool bPlain = Folded.size() == 1 && Folded[0] >= 'a' && Folded[0] <= 'z';
		static const std::string Kept[] = { "\xC3\xA6", "\xC3\xBE", "\xC4\xB3", "\xC5\x93" };
		EXPECT_TRUE(bPlain || std::find(std::begin(Kept), std::end(Kept), Folded) != std::end(Kept),
			"U+" + std::to_string(Code) + " folds to a to z, or to one of the four letters with no plain form: " + Folded);
	}
	EXPECT_TRUE(Letters == 189, "189 letters in the range: " + std::to_string(Letters));
}

SIM_TEST("product name: tidying trims, joins spaces and straightens apostrophes, and keeps the capitals")
{
	EXPECT_TRUE(Tidy("  Thin   Walls  ") == "Thin Walls", "[" + Tidy("  Thin   Walls  ") + "]");
	EXPECT_TRUE(Tidy("Gran\xE2\x80\x99s Best") == "Gran's Best", "a curly apostrophe becomes a straight one");
	EXPECT_TRUE(Tidy("   ").empty() && Tidy("").empty(), "only spaces is nothing");
	EXPECT_TRUE(Tidy("\xC3\x89t\xC3\xA9") == "\xC3\x89t\xC3\xA9", "accents are kept on the label");
	EXPECT_TRUE(Characters("\xC3\x89t\xC3\xA9") == 3 && Characters("Thin Walls") == 10 && Characters("") == 0, "characters are counted, not bytes");
}

SIM_TEST("product name: the verdicts come in order: empty, too long, a bad character, refused, accepted")
{
	EXPECT_TRUE(VerdictOf("") == EVerdict::Empty && VerdictOf("    ") == EVerdict::Empty, "nothing typed");
	EXPECT_TRUE(VerdictOf("-'-") == EVerdict::Empty, "only hyphens and apostrophes leave nothing to read");
	EXPECT_TRUE(VerdictOf(std::string(24, 'a')) == EVerdict::Accepted, "24 letters fit");
	EXPECT_TRUE(VerdictOf(std::string(25, 'a')) == EVerdict::TooLong, "25 don't");
	EXPECT_TRUE(VerdictOf("  " + std::string(24, 'a') + "  ") == EVerdict::Accepted, "spaces at the ends don't count toward the length");
	std::string Accented;
	for (int Index = 0; Index < 24; ++Index)
	{
		Accented += "\xC3\xA9";
	}
	EXPECT_TRUE(VerdictOf(Accented) == EVerdict::Accepted, "24 accented letters are 48 bytes and still 24 characters");
	EXPECT_TRUE(VerdictOf("abc", Small(), 0) == EVerdict::TooLong && VerdictOf("abc", Small(), -5) == EVerdict::TooLong, "a limit below 1 lets nothing through");
	EXPECT_TRUE(VerdictOf(std::string(25, '!')) == EVerdict::TooLong, "too long is said before a bad character");
	EXPECT_TRUE(VerdictOf("Raw!") == EVerdict::BadCharacter, "a bad character is said before the list is looked at");
	EXPECT_TRUE(VerdictOf("raw") == EVerdict::Refused && VerdictOf("Thin Walls") == EVerdict::Accepted, "then the list decides");

	const FChecked Kept = Check("  Gran\xE2\x80\x99s   Best ", Small(), Limit);
	EXPECT_TRUE(Kept.Verdict == EVerdict::Accepted && Kept.Name == "Gran's Best" && Kept.RefusedBy == -1, "the kept name is the tidy one: [" + Kept.Name + "]");
	const FChecked Turned = Check("ZIG ZAG", Small(), Limit);
	EXPECT_TRUE(Turned.Verdict == EVerdict::Refused && Turned.Name.empty() && Turned.RefusedBy == 2, "a refused name is never kept, and says which row");
}

SIM_TEST("product name: only letters, digits, spaces, hyphens and apostrophes can go on a label")
{
	for (const char* Good : { "Closet Classic", "Unit 4B", "Pickle-Jar Gold", "Gran's", "\xC3\x89t\xC3\xA9 indien", "\xC5\xBDlu\xC5\xA5ou\xC4\x8Dk\xC3\xBD" })
	{
		EXPECT_TRUE(VerdictOf(Good) == EVerdict::Accepted, std::string(Good) + " is a fine name");
	}
	const std::string Bad[] = { "Best!", "a_b", "50%", "<b>bold</b>", "{ProductName}", "line\nbreak", "tab\there", std::string("nul\0l", 5),
		"emoji \xF0\x9F\x8C\xBF", "\xD0\x96", "\xCE\xA9", "\xE4\xB8\xAD", "a\xC2\xA0" "b", "\xC3\x97", "\xC3\xB7", "\xC5\xBF", "\x7F" };
	for (const std::string& Name : Bad)
	{
		EXPECT_TRUE(VerdictOf(Name) == EVerdict::BadCharacter, "[" + Name + "] has something the label can't draw");
	}
}

SIM_TEST("product name: bytes that aren't UTF-8 are refused and never read past the end")
{
	const std::string Broken[] = { "\xC3", "abc\xC3", "\xE2\x80", "\xF0\x9F\x8C", "\x80", "\xBF" "abc", "\xC0\xAF", "\xC1\xBF", "\xE0\x80\xAF",
		"\xED\xA0\x80", "\xF4\x90\x80\x80", "\xF8\x88\x80\x80\x80", "\xFF", "\xC3\x28", "a\xE2\x28\xA1" };
	for (const std::string& Name : Broken)
	{
		EXPECT_TRUE(!AllowedCharacters(Name), "broken bytes aren't allowed");
		EXPECT_TRUE(VerdictOf(Name) == EVerdict::BadCharacter, "and the check says so");
		EXPECT_TRUE(Characters(Name) >= 1 && Characters(Name) <= static_cast<int>(Name.size()), "each is counted without running off the end");
		Key(Name);
		Tidy(Name);
	}
	// The letter a written the long way round, in two bytes and in three, is not the letter a.
	for (const char* Overlong : { "\xC1\xA1", "\xE0\x81\xA1", "\xF0\x80\x81\xA1" })
	{
		EXPECT_TRUE(!AllowedCharacters(Overlong) && Key(Overlong).empty(), "an overlong letter is refused and has no key");
	}
	// A name that ends in half a character, with the other half lying just past its end.
	const std::string Whole = "ab\xC3\xA9";
	const std::string_view Cut(Whole.data(), 3);
	EXPECT_TRUE(!AllowedCharacters(Cut) && Key(Cut) == "ab" && Characters(Cut) == 3 && Tidy(Cut).size() == 3, "nothing past the end is read");
	const std::string Long = "ab\xF0\x9F\x8C\xBF";
	EXPECT_TRUE(!AllowedCharacters(std::string_view(Long.data(), 5)) && Characters(std::string_view(Long.data(), 5)) == 5, "nor three bytes past it");
	// Random bytes, so no start byte can send the reader past the end.
	std::uint32_t Bits = 0x2468ACE1u;
	for (int Round = 0; Round < 200000; ++Round)
	{
		std::string Noise;
		Bits = Bits * 1664525u + 1013904223u;
		const int Length = 1 + static_cast<int>((Bits >> 28) & 7u);
		for (int Index = 0; Index < Length; ++Index)
		{
			Bits = Bits * 1664525u + 1013904223u;
			Noise += static_cast<char>(Bits >> 24);
		}
		const FChecked Checked = Check(Noise, Small(), Limit);
		EXPECT_TRUE(Checked.Verdict != EVerdict::Accepted || (AllowedCharacters(Checked.Name) && !Key(Checked.Name).empty()),
			"whatever is accepted can go on a label");
		EXPECT_TRUE(Tidy(Tidy(Noise)) == Tidy(Noise), "tidying twice changes nothing");
	}
}

SIM_TEST("product name: Whole refuses the name by itself, Contains refuses its words anywhere")
{
	for (const char* Name : { "raw", "RAW", " R a w ", "R-A-W", "r'aw", "R\xC3\xA5w" })
	{
		EXPECT_TRUE(VerdictOf(Name) == EVerdict::Refused, std::string(Name) + " is the short brand");
	}
	for (const char* Name : { "Strawberry", "Raw Deal", "Drawer", "Rawr" })
	{
		EXPECT_TRUE(VerdictOf(Name) == EVerdict::Accepted, std::string(Name) + " only has the letters inside");
	}
	for (const char* Name : { "zigzag", "Zig Zag Gold", "My ZIG-ZAG", "z i g z a g", "Old-Zigzag-Gold", "Plumbers Choice", "plumber's choice 2",
		"Not Plumber\xE2\x80\x99s Choice", "The Plumber's-Choice" })
	{
		EXPECT_TRUE(VerdictOf(Name) == EVerdict::Refused, std::string(Name) + " has a refused name's words inside");
	}
	// The same letters across the edges of other words are somebody's own name.
	const FRefusedList Edges = MakeList({ { "A", "Red Bull", EMatch::Contains, "" }, { "B", "Newport", EMatch::Contains, "" }, { "C", "Raw Garden", EMatch::Contains, "" } });
	for (const char* Name : { "Red Bullet", "Sacred Bull", "Red Bulldog", "New Portal", "Brand New Portion", "Straw Garden", "Raw Gardens", "Zigzagged" })
	{
		EXPECT_TRUE(RefusedBy(Name, Edges) == -1 && VerdictOf(Name) == EVerdict::Accepted, std::string(Name) + " only shares letters with a refused name");
	}
	for (const char* Name : { "Red Bull", "redbull", "Red-Bull Gold", "My Red Bull", "R e d B u l l", "New Port", "newport 100", "RAW GARDEN" })
	{
		EXPECT_TRUE(RefusedBy(Name, Edges) >= 0, std::string(Name) + " has the refused words as words");
	}
	EXPECT_TRUE(Refuses(Edges.Rows[0], "Red Bull") && !Refuses(Edges.Rows[0], "Red Bullet") && !Refuses(Edges.Rows[1], "Red Bull"), "one row answers for itself");
	EXPECT_TRUE(RefusedBy("Plumber", Small()) == -1 && RefusedBy("Choice", Small()) == -1, "half of a refused name is fine");
	EXPECT_TRUE(RefusedBy("", Small()) == -1, "nothing is not on the list");
	EXPECT_TRUE(RefusedBy("anything", FRefusedList{}) == -1, "an empty list refuses nothing");
}

SIM_TEST("product name: a list that would refuse too much, too little or the same thing twice is reported")
{
	const auto Reports = [](const FRefusedList& List)
	{
		std::vector<std::string> Said;
		const bool bGood = ValidateList(List, [&Said](const char* Row, const char*) { Said.emplace_back(Row); });
		EXPECT_TRUE(bGood == Said.empty(), "it returns true exactly when it had nothing to say");
		return Said;
	};
	EXPECT_TRUE(Reports(Small()).empty(), "the small list is sound");
	EXPECT_TRUE(Reports(MakeList({ { "A", "- '", EMatch::Whole, "" } })) == std::vector<std::string>{ "A" }, "a row with no letters");
	EXPECT_TRUE(Reports(MakeList({ { "A", "Raw", EMatch::Contains, "" } })) == std::vector<std::string>{ "A" }, "a short word looked for inside others");
	EXPECT_TRUE(Reports(MakeList({ { "A", "Abcdef", EMatch::Contains, "" } })).empty(), "six letters may be looked for inside others");
	EXPECT_TRUE(Reports(MakeList({ { "A", "Zig-Zag", EMatch::Whole, "" }, { "B", "zig zag", EMatch::Whole, "" } })) == std::vector<std::string>{ "B" },
		"the same name written two ways");
	EXPECT_TRUE(Reports(MakeList({ { "A", "Zig-Zag", EMatch::Contains, "" }, { "B", "Zig-Zag Gold", EMatch::Whole, "" } })) == std::vector<std::string>{ "B" },
		"a name an earlier row already refuses");
	EXPECT_TRUE(Reports(MakeList({ { "A", "Zig-Zag Gold", EMatch::Whole, "" }, { "B", "Zig-Zag", EMatch::Contains, "" } })).empty(),
		"a wider row after a narrower one adds something");
	EXPECT_TRUE(Reports(MakeList({ { "A", "Red Bull", EMatch::Contains, "" }, { "B", "Red Bullet", EMatch::Whole, "" } })).empty(),
		"a name that only shares letters with an earlier row is its own row");
	// One bad row is reported by itself. It refuses nothing, so it can't make the rows after it repeats.
	EXPECT_TRUE(Reports(MakeList({ { "A", "-", EMatch::Contains, "" }, { "B", "Nike", EMatch::Whole, "" }, { "C", "Zig-Zag", EMatch::Contains, "" } }))
		== std::vector<std::string>{ "A" }, "a row with no letters doesn't take the rest of the list with it");
	EXPECT_TRUE(Reports(MakeList({ { "A", "Raw", EMatch::Contains, "" }, { "B", "Raw Garden", EMatch::Contains, "" }, { "C", "Raw", EMatch::Whole, "" } }))
		== std::vector<std::string>{ "A" }, "nor does a row that is too short");
	FRefusedList Unmade;
	Unmade.Rows.push_back({ "A", "Zig-Zag", EMatch::Whole, "" });
	EXPECT_TRUE(Reports(Unmade) == std::vector<std::string>{ "A" }, "a row whose key was never made");
	EXPECT_TRUE(RefusedBy("anything", Unmade) == -1, "and such a row refuses nothing, instead of everything");
	Unmade.Rows[0].Key = "wrong";
	EXPECT_TRUE(Reports(Unmade) == std::vector<std::string>{ "A" }, "a row whose key isn't its words");
}

SIM_TEST("product name: the real list loads, is sound, and refuses the stash jar's name however it is typed")
{
	EXPECT_TRUE(Real().Problems.empty(), "DT_RefusedNames loads: " + (Real().Problems.empty() ? std::string() : Real().Problems.front()));
	EXPECT_GE(Real().List.Rows.size(), std::size_t{ 20 }, "rows in DT_RefusedNames");
	std::string Said;
	EXPECT_TRUE(ValidateList(Real().List, [&Said](const char* Row, const char* Problem) { Said += std::string(Row) + " " + Problem + ". "; }), Said);

	const std::vector<std::string> Jar = NamesFor("Stash");
	EXPECT_TRUE(Jar.size() == 1, "Tools/prototype/names.csv names the stash jar once");
	for (const std::string& Name : Jar)
	{
		const FChecked Checked = Check(Name, Real().List, Limit);
		EXPECT_TRUE(Checked.Verdict == EVerdict::Refused, Name + " belongs to somebody else");
		EXPECT_TRUE(Checked.RefusedBy >= 0 && Real().List.Rows[static_cast<std::size_t>(Checked.RefusedBy)].RowName.rfind("Own_", 0) == 0, "and an Own_ row says so");
		std::string Shouted = Name;
		std::transform(Shouted.begin(), Shouted.end(), Shouted.begin(), [](unsigned char Char) { return static_cast<char>(std::toupper(Char)); });
		std::string Squeezed;
		std::string Spread;
		for (const char Char : Name)
		{
			if (Char != ' ' && Char != '\'')
			{
				Squeezed += Char;
			}
			Spread += Char;
			Spread += ' ';
		}
		for (const std::string& Typed : { Shouted, Squeezed, "  " + Name + "  " })
		{
			EXPECT_TRUE(Check(Typed, Real().List, Limit).Verdict == EVerdict::Refused, "[" + Typed + "] is still the jar's name");
		}
		EXPECT_TRUE(RefusedBy(Spread, Real().List) >= 0, "with a space after every letter it is still on the list");
	}
}

SIM_TEST("product name: every row of the real list refuses its own name shouted, squeezed and spaced, and nothing the name screen suggests")
{
	const FRefusedList& List = Real().List;
	for (const FRefused& Row : List.Rows)
	{
		std::string Shouted = Row.Words;
		std::transform(Shouted.begin(), Shouted.end(), Shouted.begin(), [](unsigned char Char) { return static_cast<char>(std::toupper(Char)); });
		std::string Spread;
		for (const char Char : Row.Key)
		{
			Spread += Char;
			Spread += ' ';
		}
		for (const std::string& Typed : { Row.Words, Shouted, Row.Key, Spread })
		{
			EXPECT_TRUE(RefusedBy(Typed, List) >= 0, Row.RowName + " refuses [" + Typed + "]");
		}
		EXPECT_TRUE(AllowedCharacters(Row.Words), Row.RowName + " can be typed in the name box, so the row is worth having");
		const int Inside = RefusedBy("My " + Row.Words + " Gold", List);
		EXPECT_TRUE((Inside >= 0) == (Row.Match == EMatch::Contains), Row.RowName + " is found inside a longer name only when it is a Contains row");
	}

	const std::vector<std::string> Suggested = NamesFor("Suggestion");
	EXPECT_GE(Suggested.size(), std::size_t{ 10 }, "suggestions in Tools/prototype/names.csv");
	for (const std::string& Name : Suggested)
	{
		const FChecked Checked = Check(Name, List, Limit);
		EXPECT_TRUE(Checked.Verdict == EVerdict::Accepted && Checked.Name == Name, "the suggested name " + Name + " is accepted as it is");
	}
	for (const char* Name : { "Strawberry Fields", "Cookie Jar", "Selection", "Camel Back", "Aurora Borealis", "Dawn Chorus", "Kivas", "Nerdy", "Spritely", "Cokehead",
		"Red Bullet", "Sacred Bull", "New Portal", "Straw Garden", "Spoke Money", "Until Ray", "Acre Score", "Sour Patchouli", "Zigzag Haze", "Backwoods Gold", "Old McDonald" })
	{
		EXPECT_TRUE(Check(Name, List, Limit).Verdict == EVerdict::Accepted, std::string(Name) + " is an ordinary name and is accepted");
	}
}
