// Shows that the save keeps every digit, and that a save made yesterday still loads.
// Run it with: bash Tools/test-sim.sh
//
//   - Every number in every example comes back exactly at the lowest and the highest it may be,
//     which are listed in Fixtures/SaveRanges/. A number written into too small a type is
//     found, and so is a load that refuses what a save could hold until now.
//   - Every name in every example is changed in turn, as if the game had renamed that thing
//     since. The save still loads, without it.

#include "SaveExamples.h"
#include "SaveRanges.h"
#include "TestFramework.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <map>
#include <set>
#include <string>
#include <type_traits>
#include <vector>

using namespace SaveSim;
using SimTest::EveryExample;
using SimTest::EverySection;

SIM_TEST("save ranges: every number comes back exactly at the lowest and the highest it may be, and may never be less than before")
{
	const char* Root = std::getenv("SIM_REPO_ROOT");
	const std::string Path = std::string(Root != nullptr ? Root : ".") + "/Plugins/FeloniousSim/Tests/Fixtures/SaveRanges";
	std::string Twice;
	std::string Unreadable;
	const SimTest::FRangeLines Lines = SimTest::ReadAllRanges(Path, Twice, Unreadable);
	EXPECT_TRUE(Unreadable.empty(), "Tests/Fixtures/SaveRanges has lines that aren't a range, such as \"crew: Minute = 0 to 2880000000\". Put them right:\n" + Unreadable);
	EXPECT_TRUE(Twice.empty(), "Tests/Fixtures/SaveRanges has two lines for one number. Take one out (or, if a merge brought the old SaveRanges.txt back, do what Tests/Fixtures/SaveRanges/README.md says):\n" + Twice);
	std::map<std::string, std::vector<std::string>> New; // the lines to add, by example
	std::set<std::string> Names;
	int Checked = 0;
	EveryExample([&](const std::string& Name, const std::vector<std::uint16_t>&, const auto& Sample, const auto& Empty, auto&& Reload)
	{
		EXPECT_TRUE(Names.insert(Name).second, "two examples are called " + Name + ", so their ranges would be mixed up");
		const auto Found = Lines.find(Name);
		const std::map<std::string, SimTest::FSavedRange> Mine = Found != Lines.end() ? Found->second : std::map<std::string, SimTest::FSavedRange>();
		Checked += static_cast<int>(Mine.size());
		SimTest::CheckRanges(Sample, Empty, Reload, Mine,
			[&Name](const std::string& Problem) { EXPECT_TRUE(false, Name + ": " + Problem + " (Tests/Fixtures/SaveRanges)"); },
			[&Name, &New](const std::string& Place, const SimTest::FSavedRange& Range) { New[Name].push_back(SimTest::RangeLine(Name, Place, Range)); });
	});
	for (const auto& [Name, Mine] : Lines)
	{
		EXPECT_TRUE(Names.count(Name) == 1, "Tests/Fixtures/SaveRanges has lines for " + Name + ", which has no example here");
	}
	const char* Write = std::getenv("SAVE_RANGES");
	if (!New.empty() && Write != nullptr && std::string(Write) == "add")
	{
		std::filesystem::create_directories(Path);
		for (const auto& [Name, Added] : New)
		{
			std::string File = Name;
			std::replace(File.begin(), File.end(), ' ', '-');
			File = Path + "/" + File + ".txt";
			const bool bAdded = SimTest::AddRangeLines(File, Added);
			EXPECT_TRUE(bAdded, "couldn't write to " + File + ". Is the disk full, or the folder somebody else's? These lines aren't in it:");
			std::printf("    %s %s:\n", bAdded ? "Added to" : "Not added to", File.c_str());
			for (const std::string& Line : Added)
			{
				std::printf("%s\n", Line.c_str());
			}
		}
		New.clear();
	}
	std::string Missing;
	for (const auto& [Name, Added] : New)
	{
		for (const std::string& Line : Added)
		{
			Missing += Line + "\n";
		}
	}
	EXPECT_TRUE(Missing.empty(), "Tests/Fixtures/SaveRanges has no line for a new value. Check that the game never goes past these, and add them (or run the tests once with SAVE_RANGES=add in front):\n" + Missing);
	std::printf("    %d numbers tried at both ends\n", Checked);
}

SIM_TEST("save ranges: a save with a name the game no longer has still loads, without that one thing")
{
	int Renamed = 0;
	EverySection([&Renamed](const std::string& Name, std::uint16_t Kind, const auto& Sample, auto&& Write, auto&& Read)
	{
		using T = std::remove_cvref_t<decltype(Sample)>;
		FSection Saved = Write(Sample);
		for (const auto& [Text, Payload] : SimTest::WithEachNameChanged(Saved.Payload))
		{
			// A plant means nothing without one of its traits, nor does a seed without its mother's, so their names can never change. The
			// save in Fixtures/LaterVersion1 holds them all, and stops whoever tries.
			const bool bTrait = std::any_of(std::begin(PlantSim::TraitNames), std::end(PlantSim::TraitNames), [&Text](const char* Trait) { return Text == Trait; });
			if ((Kind == Section::Plant || Kind == Section::CrossBook) && bTrait)
			{
				continue;
			}
			++Renamed;
			Saved.Payload = Payload;
			T Out{};
			T Again{};
			std::string Problem;
			const bool bLoads = Read(Saved, Out, Problem);
			EXPECT_TRUE(bLoads, Name + ": without " + Text + " it is refused: " + Problem);
			EXPECT_TRUE(!bLoads || (Read(Write(Out), Again, Problem) && SimTest::Difference(Out, Again).empty()), Name + ": without " + Text + ", what is left saves and loads again");
		}
	});
	EXPECT_TRUE(Renamed > 100, "there were names to change: " + std::to_string(Renamed));
}
