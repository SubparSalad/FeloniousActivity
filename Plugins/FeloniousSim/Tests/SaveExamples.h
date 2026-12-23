// Every kind of section with its example from SaveSamples.h and its two functions, for the tests
// that do the same to all of them (SaveCoverageTests.cpp and SaveRangesTests.cpp). A new kind of
// section gets a file of its own in SaveSystems/, whose README.md shows what goes in it.

#pragma once

#include "SaveCoverageLists.h"
#include "SaveSamples.h"
#include "SaveSystemList.h" // made in the build folder by sim_save_list in Tools/sim-files.sh

#include <cstddef>
#include <cstdint>
#include <string>
#include <type_traits>
#include <vector>

namespace SimTest
{
	using namespace SaveSim;

	// Today's repeat counts are saved by the name of their DT_SkillXp row, and there is room for
	// more rows than the table has. Made-up rows fill the rest, so every place has a name.
	inline SkillSim::FData FullSkills()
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

	// The same for work on a case, which is saved by its DT_DefenseWork row.
	inline FCustodyNames FullArrest()
	{
		FCustodyNames Names = SimTest::SaveTables().CustodyNames;
		while (Names.Work.size() < static_cast<std::size_t>(CustodySim::MaxWork))
		{
			Names.Work.push_back("MadeUp_" + std::to_string(Names.Work.size()));
		}
		return Names;
	}

	// And for the deputy's leads, which are saved by their DT_DeputyLeads row.
	inline FDeputyNames FullDeputy()
	{
		FDeputyNames Names = SimTest::SaveTables().DeputyNames;
		while (Names.Leads.size() < static_cast<std::size_t>(DeputySim::MaxLeads))
		{
			Names.Leads.push_back("MadeUp_" + std::to_string(Names.Leads.size()));
		}
		return Names;
	}

	// Every kind of section that is read by itself, with its example and its own two functions:
	// Each(Name, Section, Example, Write, Read). Selling's four are read together, in the test below.
	template <typename TEach>
	void EverySection(TEach&& Each)
	{
		using namespace SimTest::SaveSample;
#define SIM_EXAMPLE(System) Each(SaveSystem::System::Name, SaveSystem::System::Kind, SaveSystem::System::Example(), &SaveSystem::System::Write, &SaveSystem::System::Read);
		SIM_SAVE_SYSTEMS(SIM_EXAMPLE) // the ones with files of their own
#undef SIM_EXAMPLE
		Each("run info", Section::RunInfo, FRunInfoSave{ "FullDemo", "build 12", 0x5C11D00Dull << 30 }, &WriteRunInfo, &ReadRunInfo);
		Each("clock", Section::Clock, FClockSave{ Now }, &WriteClock, &ReadClock);
		Each("day", Section::Day, Day(), &WriteDay, &ReadDay);
		Each("phone", Section::Phone, Phone(), &WritePhone, &ReadPhone);
		Each("pot", Section::Plant, Pot(), &WritePlant, &ReadPlant);
		Each("tray", Section::Batch, Tray(), &WriteBatch, &ReadBatch);
		Each("grow room", Section::GrowRoom, Closet(), &WriteGrowRoom, &ReadGrowRoom);
		Each("product", Section::Product, FProductSave{ "Hallway Haze", "ShortNotice" }, &WriteProduct, &ReadProduct);
		Each("supplies", Section::Supplies, Supplies(), &WriteSupplies, &ReadSupplies);
		Each("bags", Section::Bags, Shelf(), &WriteBags, &ReadBags);
		Each("scale", Section::Scale, Scale(), &WriteScale, &ReadScale);
		Each("gear", Section::Gear, Gear(), &WriteHomeGear, &ReadHomeGear);
		Each("stash", Section::Stash, Stash(), &WriteStash, &ReadStash);
		Each("pre-rolls", Section::PreRolls, PreRolls(), &WritePreRolls, &ReadPreRolls);

		const std::vector<std::string>& Levels = SimTest::SaveTables().Heat.LevelNames;
		Each("heat", Section::Heat, Heat(), [&Levels](const FHeatSave& In) { return WriteHeat(In, Levels); },
			[&Levels](const FSection& Saved, FHeatSave& Out, std::string& Problem) { return ReadHeat(Saved, Levels, Out, Problem); });

		const SkillSim::FData Skills = FullSkills();
		Each("player", Section::Player, Player(), [&Skills](const FPlayerSave& In) { return WritePlayer(In, Skills); },
			[&Skills](const FSection& Saved, FPlayerSave& Out, std::string& Problem) { return ReadPlayer(Saved, Skills, Out, Problem); });

		const LaunderingSim::FSetup& Money = SimTest::SaveTables().Money.Setup;
		Each("bank", Section::Bank, Bank(), [&Money](const LaunderingSim::FMoney& In) { return WriteBank(In, Money); },
			[&Money](const FSection& Saved, LaunderingSim::FMoney& Out, std::string& Problem) { return ReadBank(Saved, Money, Out, Problem); });

		Each("cash bricks", Section::Bricks, Bricks(), &WriteBricks, &ReadBricks);
		Each("case file", Section::Case, Case(), &WriteCase, &ReadCase);
		Each("investigator", Section::Investigator, Investigator(), &WriteInvestigator, &ReadInvestigator);

		const std::vector<std::string>& Hires = SimTest::SaveTables().Crew.HireNames;
		Each("crew", Section::Crew, Crew(), [&Hires](const CrewSim::FCrew& In) { return WriteCrew(In, Hires); },
			[&Hires](const FSection& Saved, CrewSim::FCrew& Out, std::string& Problem) { return ReadCrew(Saved, Hires, Out, Problem); });

		const FCustodyNames Rows = FullArrest();
		Each("arrest", Section::Custody, SimTest::SaveSample::Custody(), [&Rows](const CustodySim::FCustody& In) { return WriteCustody(In, Rows); },
			[&Rows](const FSection& Saved, CustodySim::FCustody& Out, std::string& Problem) { return ReadCustody(Saved, Rows, Out, Problem); });

		const FRoadNames& Names = SimTest::SaveTables().RoadNames;
		Each("road", Section::Road, Road(), [&Names](const RoadSim::FRoad& In) { return WriteRoad(In, Names); },
			[&Names](const FSection& Saved, RoadSim::FRoad& Out, std::string& Problem) { return ReadRoad(Saved, Names, Out, Problem); });

		const FRivalNames& Streets = SimTest::SaveTables().RivalNames;
		Each("rivals", Section::Rivals, Rivals(), [&Streets](const RivalSim::FRivals& In) { return WriteRivals(In, Streets); },
			[&Streets](const FSection& Saved, RivalSim::FRivals& Out, std::string& Problem) { return ReadRivals(Saved, Streets, Out, Problem); });

		const std::vector<std::string>& Places = SimTest::SaveTables().Property.PlaceNames;
		Each("places", Section::Property, Property(), [&Places](const PropertySim::FProperty& In) { return WriteProperty(In, Places); },
			[&Places](const FSection& Saved, PropertySim::FProperty& Out, std::string& Problem) { return ReadProperty(Saved, Places, Out, Problem); });

		const FFrontNames& Businesses = SimTest::SaveTables().FrontNames;
		Each("fronts", Section::Fronts, SimTest::SaveSample::Fronts(), [&Businesses](const FrontSim::FFronts& In) { return WriteFronts(In, Businesses); },
			[&Businesses](const FSection& Saved, FrontSim::FFronts& Out, std::string& Problem) { return ReadFronts(Saved, Businesses, Out, Problem); });
		const FDeputyNames Leads = FullDeputy();
		Each("deputy", Section::Deputy, SimTest::SaveSample::Deputy(), [&Leads](const DeputySim::FHour& In) { return WriteDeputy(In, Leads); },
			[&Leads](const FSection& Saved, DeputySim::FHour& Out, std::string& Problem) { return ReadDeputy(Saved, Leads, Out, Problem); });
	}

	// The same, and selling's four sections as the one model they are:
	// Each(Name, Sections, Example, Empty, Reload).
	template <typename TEach>
	void EveryExample(TEach&& Each)
	{
		EverySection([&Each](const std::string& Name, std::uint16_t Kind, const auto& Sample, auto&& Write, auto&& Read)
		{
			using T = std::remove_cvref_t<decltype(Sample)>;
			Each(Name, std::vector<std::uint16_t>{ Kind }, Sample, T{}, [&](const T& In, T& Out)
			{
				std::string Problem;
				return Read(Write(In), Out, Problem);
			});
		});
		const EconomySim::FSetup& Setup = SimTest::SaveTables().Economy.Setup;
		Each("selling", std::vector<std::uint16_t>{ Section::Money, Section::Orders, Section::Bills, Section::Regulars },
			SimTest::SaveSample::Selling(SimTest::SaveTables()), SimTest::SaveSample::FreshEconomy(SimTest::SaveTables()),
			[&Setup](const EconomySim::FEconomy& In, EconomySim::FEconomy& Out)
			{
				const FEconomySave Saved = WriteEconomy(In, Setup);
				std::vector<std::string> Notes;
				std::string Problem;
				return ReadEconomy(&Saved.Money, &Saved.Orders, &Saved.Bills, &Saved.Regulars, Setup, Out, Notes, Problem) && Notes.empty();
			});
		// The regulars once more as they are written, so a value only their section has is tried too.
		Each("regulars", std::vector<std::uint16_t>{ Section::Regulars }, CaptureRegulars(SimTest::SaveSample::Selling(SimTest::SaveTables()), Setup), FRegularsSave{},
			[](const FRegularsSave& In, FRegularsSave& Out)
			{
				std::string Problem;
				return ReadRegulars(WriteRegulars(In), Out, Problem);
			});
	}
}
