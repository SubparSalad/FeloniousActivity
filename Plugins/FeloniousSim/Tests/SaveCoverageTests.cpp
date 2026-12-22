// Shows that the save forgets nothing. Run it with: bash Tools/test-sim.sh
//
// Every struct that remembers something is listed in SaveCoverageLists.h with every value it
// holds, and there is an example of each in SaveSamples.h. What this checks:
//   - every example comes back from the save bit for bit;
//   - every single value of every example comes back when it is changed, one at a time: a value
//     that is in the model and not in the save is named here;
//   - every struct on the saved list is in one of the examples, and every kind of section the
//     game can write has one, so neither list can go out of date.
// Tools/check-saves.py checks the other half: that no struct is missing from the lists.

#include "SaveCoverageLists.h"
#include "SaveSamples.h"
#include "TestFramework.h"

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <set>
#include <string>
#include <vector>

using namespace SaveSim;

namespace
{
	// Today's repeat counts are saved by the name of their DT_SkillXp row, and there is room for
	// more rows than the table has. Made-up rows fill the rest, so every place has a name.
	SkillSim::FData FullSkills()
	{
		SkillSim::FData Data = SimTest::SaveTables().Skills.Data;
		while (Data.Sources.size() < static_cast<std::size_t>(SkillSim::MaxSources))
		{
			SkillSim::FSource Row = Data.Sources[0];
			Row.Name = "MadeUp_" + std::to_string(Data.Sources.size());
			Data.Sources.push_back(Row);
		}
		return Data;
	}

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

	// Write and Read are the section's own two functions.
	template <typename T, typename TWrite, typename TRead>
	void CheckSection(FCovered& Covered, const std::string& Name, std::uint16_t Section, const T& Sample, TWrite&& Write, TRead&& Read)
	{
		Check(Covered, Name, { Section }, Sample, T{}, [&](const T& In, T& Out)
		{
			std::string Problem;
			return Read(Write(In), Out, Problem);
		});
	}
}

SIM_TEST("save coverage: every value every system remembers comes back from the save, changed one at a time")
{
	const auto Start = std::chrono::steady_clock::now();
	for (const std::string& Problem : SimTest::SaveTables().Problems)
	{
		EXPECT_TRUE(false, Problem);
	}
	using namespace SimTest::SaveSample;
	FCovered Covered;
	CheckSection(Covered, "run info", Section::RunInfo, FRunInfoSave{ "FullDemo", "build 12" }, &WriteRunInfo, &ReadRunInfo);
	CheckSection(Covered, "clock", Section::Clock, FClockSave{ Now }, &WriteClock, &ReadClock);
	CheckSection(Covered, "pot", Section::Plant, Pot(), &WritePlant, &ReadPlant);
	CheckSection(Covered, "tray", Section::Batch, Tray(), &WriteBatch, &ReadBatch);
	CheckSection(Covered, "product", Section::Product, FProductSave{ "Hallway Haze", "ShortNotice" }, &WriteProduct, &ReadProduct);
	CheckSection(Covered, "supplies", Section::Supplies, Supplies(), &WriteSupplies, &ReadSupplies);
	CheckSection(Covered, "bags", Section::Bags, Shelf(), &WriteBags, &ReadBags);
	CheckSection(Covered, "scale", Section::Scale, Scale(), &WriteScale, &ReadScale);
	CheckSection(Covered, "gear", Section::Gear, Gear(), &WriteGear, &ReadGear);
	CheckSection(Covered, "stash", Section::Stash, Stash(), &WriteStash, &ReadStash);

	const EconomySim::FSetup& Setup = SimTest::SaveTables().Economy.Setup;
	Check(Covered, "selling", { Section::Money, Section::Orders, Section::Bills, Section::Regulars }, Selling(SimTest::SaveTables()),
		FreshEconomy(SimTest::SaveTables()),
		[&Setup](const EconomySim::FEconomy& In, EconomySim::FEconomy& Out)
		{
			const FEconomySave Saved = WriteEconomy(In, Setup);
			std::vector<std::string> Notes;
			std::string Problem;
			return ReadEconomy(&Saved.Money, &Saved.Orders, &Saved.Bills, &Saved.Regulars, Setup, Out, Notes, Problem) && Notes.empty();
		});

	const std::vector<std::string>& Levels = SimTest::SaveTables().Heat.LevelNames;
	CheckSection(Covered, "heat", Section::Heat, Heat(), [&Levels](const FHeatSave& In) { return WriteHeat(In, Levels); },
		[&Levels](const FSection& Saved, FHeatSave& Out, std::string& Problem) { return ReadHeat(Saved, Levels, Out, Problem); });

	const SkillSim::FData Skills = FullSkills();
	CheckSection(Covered, "player", Section::Player, Player(), [&Skills](const FPlayerSave& In) { return WritePlayer(In, Skills); },
		[&Skills](const FSection& Saved, FPlayerSave& Out, std::string& Problem) { return ReadPlayer(Saved, Skills, Out, Problem); });

	const LaunderingSim::FSetup& Money = SimTest::SaveTables().Money.Setup;
	CheckSection(Covered, "bank", Section::Bank, Bank(), [&Money](const LaunderingSim::FMoney& In) { return WriteBank(In, Money); },
		[&Money](const FSection& Saved, LaunderingSim::FMoney& Out, std::string& Problem) { return ReadBank(Saved, Money, Out, Problem); });

	CheckSection(Covered, "case file", Section::Case, Case(), &WriteCase, &ReadCase);

	const std::vector<std::string>& Hires = SimTest::SaveTables().Crew.HireNames;
	CheckSection(Covered, "crew", Section::Crew, Crew(), [&Hires](const CrewSim::FCrew& In) { return WriteCrew(In, Hires); },
		[&Hires](const FSection& Saved, CrewSim::FCrew& Out, std::string& Problem) { return ReadCrew(Saved, Hires, Out, Problem); });

	const FRoadNames& Names = SimTest::SaveTables().RoadNames;
	CheckSection(Covered, "road", Section::Road, Road(), [&Names](const RoadSim::FRoad& In) { return WriteRoad(In, Names); },
		[&Names](const FSection& Saved, RoadSim::FRoad& Out, std::string& Problem) { return ReadRoad(Saved, Names, Out, Problem); });

	// Neither list may go out of date.
	for (int Type = 1; Type <= 0xFFFF; ++Type)
	{
		const std::uint16_t Kind = static_cast<std::uint16_t>(Type);
		EXPECT_TRUE(CurrentVersionOf(Kind) == 0 || Covered.Sections.count(Kind) == 1,
			"the game can save section " + std::to_string(Type) + ", but this test has no example of it: add one to SaveSamples.h and check it here");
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
