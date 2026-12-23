// Shows that the save forgets nothing. Run it with: bash Tools/test-sim.sh
//
// Every struct that remembers something is listed in SaveCoverageLists.h with every value it
// holds, and there is an example of each in SaveSamples.h. What this checks:
//   - every example comes back from the save bit for bit;
//   - every single value of every example comes back when it is changed, one at a time: a value
//     that is in the model and not in the save is named here;
//   - every struct on the saved list is in one of the examples, and every kind of section the
//     game can write has one, so neither list can go out of date.
// SaveRangesTests.cpp goes on with how far each number can go, and with names that change.
// Tools/check-saves.py checks the other half: that no struct is missing from the lists.

#include "SaveExamples.h"
#include "TestFramework.h"

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <set>
#include <string>
#include <type_traits>
#include <vector>

using namespace SaveSim;
using SimTest::EveryExample;
using SimTest::EverySection;

namespace
{
	struct FCovered
	{
		std::set<std::uint16_t> Sections; // the kinds of section the examples went through
		int Values = 0;
	};

	// Checks one example. Reload writes it to the save and reads it back into Empty.
	template <typename T, typename TReload>
	void Check(FCovered& Covered, const std::string& Name, const std::vector<std::uint16_t>& Sections, const T& Sample, const T& Empty, TReload&& Reload)
	{
		T Back = Empty;
		EXPECT_TRUE(Reload(Sample, Back), Name + ": the example loads");
		const std::string Different = SimTest::Difference(Sample, Back);
		EXPECT_TRUE(Different.empty(), Name + ": the example comes back as it was, but " + Different);
		for (const std::string& Forgotten : SimTest::ForgottenValues(Sample, Empty, Reload))
		{
			EXPECT_TRUE(false, Name + ": " + Forgotten + " is in the model but doesn't come back from the save. Save it, or say why not with LEFT_OUT in SaveCoverageLists.h");
		}
		SimTest::FNamesVisitor All;
		SimTest::Walk(All, SimTest::FPlaceInStruct{}, Sample);
		Covered.Values += static_cast<int>(std::set<std::string>(All.Names.begin(), All.Names.end()).size());
		Covered.Sections.insert(Sections.begin(), Sections.end());
	}
}

SIM_TEST("save coverage: every value every system remembers comes back from the save, changed one at a time")
{
	const auto Start = std::chrono::steady_clock::now();
	for (const std::string& Problem : SimTest::SaveTables().Problems)
	{
		EXPECT_TRUE(false, Problem);
	}
	FCovered Covered;
	EveryExample([&Covered](const std::string& Name, const std::vector<std::uint16_t>& Kinds, const auto& Sample, const auto& Empty, auto&& Reload)
	{
		Check(Covered, Name, Kinds, Sample, Empty, Reload);
	});

	// Neither list may go out of date.
	for (int Type = 1; Type <= 0xFFFF; ++Type)
	{
		const std::uint16_t Kind = static_cast<std::uint16_t>(Type);
		EXPECT_TRUE(CurrentVersionOf(Kind) == 0 || Covered.Sections.count(Kind) == 1,
			"the game can save section " + std::to_string(Type) + ", but this test has no example of it: give it a file in Tests/SaveSystems/ (see the README.md there)");
		EXPECT_TRUE(CurrentVersionOf(Kind) != 0 || Covered.Sections.count(Kind) == 0,
			"CurrentVersionOf doesn't know section " + std::to_string(Type) + ", so a newer game's save wouldn't be refused");
	}
	for (const auto& [Struct, bWalked] : SimTest::SavedStructs())
	{
		EXPECT_TRUE(bWalked, Struct + " is on the saved list, but no example holds one: save it and put one in SaveSamples.h");
	}
	for (const auto& [Value, LeftOut] : SimTest::LeftOutValues())
	{
		EXPECT_TRUE(LeftOut.bSeen, Value + " is left out of the save, but no saved struct holds it any more: remove the line from SaveCoverageLists.h");
	}
	const double Seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - Start).count();
	std::printf("    %d values in %zu structs and %zu kinds of section, each changed and found again in %.1f s\n", Covered.Values,
		SimTest::SavedStructs().size(), Covered.Sections.size(), Seconds);
}

SIM_TEST("save coverage: a damaged copy of any section is refused with a reason, or loads as something that saves and loads again")
{
	int Refused = 0;
	int Loaded = 0;
	EverySection([&](const std::string& Name, std::uint16_t, const auto& Sample, auto&& Write, auto&& Read)
	{
		using T = std::remove_cvref_t<decltype(Sample)>;
		const std::string Wrong = SimTest::TryDamagedCopies(Write(Sample), 400, [&](const FSection& Damaged) -> std::string
		{
			T Out = Sample;
			std::string Problem;
			if (!Read(Damaged, Out, Problem))
			{
				++Refused;
				const std::string Changed = SimTest::Difference(Sample, Out);
				return Problem.empty() ? "it was refused without a reason" : Changed.empty() ? "" : "it was refused, and still changed what was loaded: " + Changed;
			}
			++Loaded;
			const FSection Again = Write(Out);
			T Back{};
			return Read(Again, Back, Problem) && Write(Back) == Again ? "" : "it loads, but what it loads as can't be saved and loaded again";
		});
		EXPECT_TRUE(Wrong.empty(), Name + ", " + Wrong);
	});
	EXPECT_TRUE(Refused > 1000 && Loaded > 1000, "both happened often: " + std::to_string(Refused) + " refused, " + std::to_string(Loaded) + " loaded");
}

SIM_TEST("save coverage: a section without the values every save has is refused, never taken for a fresh start")
{
	EverySection([](const std::string& Name, std::uint16_t Kind, const auto& Sample, auto&& Write, auto&& Read)
	{
		using T = std::remove_cvref_t<decltype(Sample)>;
		const auto Loads = [&](const FBytes& Payload)
		{
			FSection Saved = Write(Sample);
			Saved.Payload = Payload;
			T Out{};
			std::string Problem;
			return Read(Saved, Out, Problem);
		};
		// These five can really hold nothing: a shelf with no bags, a product with no name yet.
		const bool bMayBeEmpty = Kind == Section::RunInfo || Kind == Section::Product || Kind == Section::Supplies || Kind == Section::Bags || Kind == Section::Player;
		EXPECT_TRUE(Loads({}) == bMayBeEmpty, Name + (bMayBeEmpty ? ": an empty section still loads" : ": an empty section is refused"));
		// And the values inside it that the rest means nothing without.
		const FBytes Whole = Write(Sample).Payload;
		if (Kind == Section::Plant)
		{
			EXPECT_TRUE(!Loads(SimTest::WithoutField(Whole, { 11, 1 })), "genes that don't say whether there are any");
		}
		else if (Kind == Section::Gear)
		{
			EXPECT_TRUE(!Loads(SimTest::WithoutField(Whole, { 2, 3 })), "a piece of gear that doesn't say how worn it is");
		}
	});
}
