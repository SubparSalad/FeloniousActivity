// Automated tests for saving and loading gear that wears, gear the player built, the
// floorboard stash and a plant's own genes (sections 24 and 25, and the genes in section 10).
// Run them with: bash Tools/test-sim.sh
//
// That every value of these comes back, and that damaged copies are refused, is checked for
// every section at once in SaveCoverageTests.cpp. Here:
//   - months of running, wearing out, repairing and replacing, and weeks of filling and
//     emptying the stash, end the same with the game closed and opened again all along;
//   - a cross grows into the very same plant, and gives the very same seeds;
//   - numbers that would break a model are refused, and what was loaded stays as it was;
//   - a plant without genes of its own saves exactly as it did before there were any.

#include "GearData.h"
#include "GeneticsData.h"
#include "SaveCoverageLists.h"
#include "SavePlays.h"
#include "SaveSamples.h"
#include "StashData.h"
#include "TestFramework.h"

#include "Gear/GearModel.h"
#include "Growing/StrainGenetics.h"
#include "Saving/GearSaveSections.h"
#include "Saving/SaveSections.h"
#include "Storage/StashModel.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <string>
#include <vector>

using namespace SaveSim;
using SimTest::Difference;
namespace PlayGear = SimTest::PlayGear;
namespace PlayStash = SimTest::PlayStash;
namespace PlayPot = SimTest::PlayPot;

// ---------------------------------------------------------------------------
// Gear
// ---------------------------------------------------------------------------

SIM_TEST("gear save: a year of gear wearing out, being fixed and replaced ends the same with the game closed every 1, 3 or 10 days")
{
	for (const std::string& Problem : PlayGear::WearRows().Problems)
	{
		EXPECT_TRUE(false, Problem);
	}
	FHomeGearSave Home;
	Home.Random = CraftSim::SeededRandom(5);
	for (const int Every : { 1, 3, 10 })
	{
		const std::string Different = SimTest::DiffersAfterReloads(Home, 365, Every, &PlayGear::Step, &PlayGear::Reload);
		EXPECT_TRUE(Different.empty(), "closed every " + std::to_string(Every) + " days: " + Different);
	}
	// The year was worth comparing, and the check can tell: a new fan rolled from the start of
	// the stream again would be a different fan.
	std::string Log;
	FHomeGearSave Played = Home;
	std::string All;
	for (int Day = 1; Day <= 365; ++Day)
	{
		PlayGear::Step(Played, Day, All);
	}
	EXPECT_TRUE(All.find("repaired") != std::string::npos && All.find("built") != std::string::npos && All.find(" on; ") != std::string::npos,
		"gear was repaired and built, and a timer stuck with the lamp on");
	const std::string Forgetful = SimTest::DiffersAfterReloads(Home, 365, 3, &PlayGear::Step, [](const FHomeGearSave& In, FHomeGearSave& Out)
	{
		const bool bLoaded = PlayGear::Reload(In, Out);
		Out.Random = CraftSim::SeededRandom(5);
		return bLoaded;
	});
	EXPECT_TRUE(!Forgetful.empty(), "a save that forgot the luck of the next new piece would be noticed");
}

SIM_TEST("gear save: gear with broken numbers is refused, and what was loaded stays as it was")
{
	const auto Refused = [](const std::string& What, auto&& Break)
	{
		FHomeGearSave Home = SimTest::SaveSample::Gear();
		Break(Home);
		FHomeGearSave Out;
		Out.Random.State = 77;
		std::string Problem;
		EXPECT_TRUE(!ReadHomeGear(WriteHomeGear(Home), Out, Problem) && !Problem.empty(), What + " is refused");
		EXPECT_TRUE(Out.Random.State == 77 && Out.Pieces.empty(), What + ": nothing was changed");
	};
	constexpr float NotANumber = std::numeric_limits<float>::quiet_NaN();
	Refused("a condition that isn't a number", [](FHomeGearSave& Home) { Home.Pieces[0].Gear.Condition = NotANumber; });
	Refused("a condition below nothing", [](FHomeGearSave& Home) { Home.Pieces[0].Gear.Condition = -0.5f; });
	Refused("endless luck", [](FHomeGearSave& Home) { Home.Pieces[1].Gear.LifeScale = std::numeric_limits<float>::infinity(); });
	Refused("a finish that isn't a number", [](FHomeGearSave& Home) { Home.Pieces[1].Gear.Finish = NotANumber; });
	Refused("one piece twice", [](FHomeGearSave& Home) { Home.Pieces[2].SaveId = Home.Pieces[0].SaveId; });
	Refused("a piece with no save id", [](FHomeGearSave& Home) { Home.Pieces[2].SaveId.clear(); });
	Refused("a piece of nothing", [](FHomeGearSave& Home) { Home.Pieces[2].EquipmentRow.clear(); });
}

// ---------------------------------------------------------------------------
// The stash
// ---------------------------------------------------------------------------

SIM_TEST("stash save: weeks of bags and cash going in and out end the same with the game closed after every 1, 7 or 30 reaches")
{
	EXPECT_TRUE(PlayStash::Tables().bEnabled, "the full demo has a stash");
	for (const int Every : { 1, 7, 30 })
	{
		const std::string Different = SimTest::DiffersAfterReloads(FStashSave(), 2000, Every, &PlayStash::Step, &PlayStash::Reload);
		EXPECT_TRUE(Different.empty(), "closed after every " + std::to_string(Every) + " reaches: " + Different);
	}
	const std::string Forgetful = SimTest::DiffersAfterReloads(FStashSave(), 2000, 7, &PlayStash::Step, [](const FStashSave& In, FStashSave& Out)
	{
		const bool bLoaded = PlayStash::Reload(In, Out);
		Out.Stash.NextBagId = 1;
		return bLoaded;
	});
	EXPECT_TRUE(!Forgetful.empty(), "a save that forgot the number of the next bag would be noticed");
}

SIM_TEST("stash save: a stash you aged looks no newer after a reload, and one saved before aging existed is as new as the day it was built says")
{
	const StashSim::FData& Data = PlayStash::Tables();
	FStashSave Spot = SimTest::SaveSample::Stash();
	const auto NewLook = [&Data](const FStashSave& Save) { return StashSim::FreshLook(Save.Stash, Data, Save.Stash.BuiltAtMinute); };
	FStashSave Back;
	EXPECT_TRUE(PlayStash::Reload(Spot, Back), "it loads");
	EXPECT_TRUE(NewLook(Spot) == 0.625f && NewLook(Back) == 0.625f, "three eighths of the new look is still gone");

	// Field 8 is Aged. The very first saves of a stash don't have it.
	FSection Older = WriteStash(Spot);
	const std::size_t Whole = Older.Payload.size();
	Older.Payload = SimTest::WithoutField(Older.Payload, { 8 });
	FStashSave Out;
	std::string Problem;
	EXPECT_TRUE(Older.Payload.size() < Whole && ReadStash(Older, Out, Problem), "a save without it still loads: " + Problem);
	EXPECT_TRUE(Out.Stash.Aged == 0.f && NewLook(Out) == 1.f, "with all of its new look");
}

SIM_TEST("stash save: a new bag never takes the number of one still inside, and a bag nobody labeled stays")
{
	FStashSave Spot = SimTest::SaveSample::Stash();
	Spot.Stash.NextBagId = 1; // as if the count were lost
	Spot.Labels[99] = { "Product9", "Baggies_100" }; // for a bag that is long gone
	FStashSave Back;
	EXPECT_TRUE(PlayStash::Reload(Spot, Back), "it loads");
	EXPECT_TRUE(Back.Stash.NextBagId == 5, "the next bag is number 5, after bag 4");
	EXPECT_TRUE(Back.Stash.Bags.size() == 2 && Back.Labels.size() == 1 && Back.Labels.count(2) == 1, "both bags are there, and only the label of a bag in there");

	const auto Refused = [](const std::string& What, auto&& Break)
	{
		FStashSave Broken = SimTest::SaveSample::Stash();
		Break(Broken.Stash);
		FStashSave Out;
		Out.Stash.Cash = 5;
		std::string Problem;
		EXPECT_TRUE(!ReadStash(WriteStash(Broken), Out, Problem) && !Problem.empty() && Out.Stash.Cash == 5, What + " is refused");
	};
	Refused("one bag twice", [](StashSim::FStash& Stash) { Stash.Bags[1].Id = Stash.Bags[0].Id; });
	Refused("a bag with no number", [](StashSim::FStash& Stash) { Stash.Bags[0].Id = 0; });
	Refused("a bag that weighs no number", [](StashSim::FStash& Stash) { Stash.Bags[0].Bag.TrueGrams = std::numeric_limits<float>::quiet_NaN(); });
	Refused("a brick of nothing", [](StashSim::FStash& Stash) { Stash.Bricks[0].Cash = 0; });
	Refused("a brick as neat as no number", [](StashSim::FStash& Stash) { Stash.Bricks[1].Finish = std::numeric_limits<float>::quiet_NaN(); });
	Refused("more in bricks than the cash in there", [](StashSim::FStash& Stash) { Stash.Cash = 19999; });
	Refused("a new look taken off by no number", [](StashSim::FStash& Stash) { Stash.Aged = std::numeric_limits<float>::quiet_NaN(); });
	Refused("less than none of the new look taken off", [](StashSim::FStash& Stash) { Stash.Aged = -0.5f; });
	Refused("cash below nothing", [](StashSim::FStash& Stash) { Stash.Cash = -1; });
	Refused("more cash than there is", [](StashSim::FStash& Stash) { Stash.Cash = std::numeric_limits<std::int64_t>::max(); });
}

// ---------------------------------------------------------------------------
// Genes
// ---------------------------------------------------------------------------

SIM_TEST("strain save: a plant with genes of its own grows, gets pollinated and seeds the same with the game closed every 1, 5 or 24 hours")
{
	EXPECT_TRUE(PlayPot::Genetics().Genes.Problems.empty() && PlayPot::Genetics().Plants.Problems.empty(), "the tables load");
	EXPECT_TRUE(PlayPot::Genetics().Rules.bStrainGenetics, "strains differ in this row");
	const FPlantSave Start = PlayPot::NewPot("ShortNotice");
	EXPECT_TRUE(Start.Genes.bHasGenome, "the plant has genes of its own");
	const int Hours = 90 * 24;
	for (const int Every : { 1, 5, 24 })
	{
		const std::string Different = SimTest::DiffersAfterReloads(Start, Hours, Every, &PlayPot::Step, &PlayPot::Reload);
		EXPECT_TRUE(Different.empty(), "closed every " + std::to_string(Every) + " hours: " + Different);
	}

	FPlantSave Grown = Start;
	std::string Log;
	for (int Hour = 1; Hour <= Hours && Grown.Plant.FlowerProgress < 0.9f; ++Hour)
	{
		PlayPot::Step(Grown, Hour, Log);
	}
	EXPECT_TRUE(Grown.Genes.bSeeded && Grown.Plant.BudGrams > 1.f, "it flowered and was pollinated");
	FPlantSave Back;
	EXPECT_TRUE(PlayPot::Reload(Grown, Back), "the seeded plant loads");
	// Everything that depends on the genes comes out the same: the plant, its harvest and its children.
	const PlayPot::FGenetics& G = PlayPot::Genetics();
	PlantSim::FBatch Before;
	PlantSim::FBatch After;
	EXPECT_TRUE(PlantSim::Harvest(Grown.Plant, PlantSim::Express(Grown.Genes, G.Rules), G.PlantRules, 0.9f, Before)
		&& PlantSim::Harvest(Back.Plant, PlantSim::Express(Back.Genes, G.Rules), G.PlantRules, 0.9f, After), "both can be cut");
	EXPECT_TRUE(Difference(Before, After).empty(), "the harvest is the same: " + Difference(Before, After));
	const std::uint64_t Lot = 1234;
	for (int Seed = 0; Seed < 20; ++Seed)
	{
		const std::uint64_t SeedId = PlantSim::SeedIdFor(Lot, Seed);
		const std::string Different = Difference(PlantSim::SeedFromSeededPlant(Grown.Genes, G.Rules, SeedId), PlantSim::SeedFromSeededPlant(Back.Genes, G.Rules, SeedId));
		EXPECT_TRUE(Different.empty(), "seed " + std::to_string(Seed) + " is the same: " + Different);
	}

	// And the check can tell: without its father's genes the seeds would be somebody else's.
	Back.Genes.Father = PlantSim::FGenome();
	EXPECT_TRUE(!Difference(PlantSim::SeedFromSeededPlant(Grown.Genes, G.Rules, 1), PlantSim::SeedFromSeededPlant(Back.Genes, G.Rules, 1)).empty(),
		"forgetting the pollen would be noticed");
}

SIM_TEST("strain save: cuttings, a tired mother, and a plant sprayed into seeding herself go the same with the game closed every 1, 7 or 24 hours")
{
	const FPlantSave Start = PlayPot::NewPot("QuietNeighbor");
	const int Hours = 40 * 24;
	for (const int Every : { 1, 7, 24 })
	{
		const std::string Different = SimTest::DiffersAfterReloads(Start, Hours, Every, &PlayPot::BreederStep, &PlayPot::Reload);
		EXPECT_TRUE(Different.empty(), "closed every " + std::to_string(Every) + " hours: " + Different);
	}

	// All of it happened along the way.
	FPlantSave Pot = Start;
	std::string Log;
	bool bWasTired = false;
	bool bWasWeakClone = false;
	for (int Hour = 1; Hour <= Hours; ++Hour)
	{
		PlayPot::BreederStep(Pot, Hour, Log);
		bWasTired = bWasTired || Pot.Genes.MotherFatigue > 0.f;
		bWasWeakClone = bWasWeakClone || (Pot.Genes.bClone && Pot.Genes.CloneVigor < 1.f);
	}
	EXPECT_TRUE(bWasTired && bWasWeakClone, "a mother got tired, and a clone of a tired mother was planted");
	EXPECT_TRUE(Log.find("sprayed ") != std::string::npos && Log.find("seeded herself ") != std::string::npos, "and the last one seeded herself");
	EXPECT_TRUE(Pot.Genes.bSexReversed && Pot.Genes.bSeeded && Pot.Genes.bFatherSexReversed, "which her genes remember");
}

SIM_TEST("strain save: the strain row's numbers are never in the save, so a balance change reaches a plant that is already growing")
{
	const PlayPot::FGenetics& G = PlayPot::Genetics();
	FPlantSave Pot = PlayPot::NewPot("ShortNotice");
	FPlantSave Back;
	std::string Problem;
	EXPECT_TRUE(ReadPlant(WritePlant(Pot), Back, Problem), "it loads: " + Problem);
	EXPECT_TRUE(Back.Genes.Line.MaxDryYieldGrams == PlantSim::FStrain().MaxDryYieldGrams, "straight from the save, the strain's numbers are missing");
	PlantSim::FStrainLine Retuned = G.Genes.Line("ShortNotice");
	Retuned.Strain.MaxDryYieldGrams = 99.f;
	PlantSim::RestoreLine(Back.Genes, Retuned);
	EXPECT_TRUE(Back.Genes.Line.MaxDryYieldGrams == 99.f && Back.Genes.Scent == Pot.Genes.Scent, "RestoreLine puts today's in, and leaves the scent its genes gave it");

	// A plant with no genes of its own is exactly its strain row, scent included.
	FPlantSave Plain = Pot;
	Plain.Genes = PlantSim::FPlantGenes();
	const FSection Saved = WritePlant(Plain);
	EXPECT_TRUE(ReadPlant(Saved, Back, Problem) && !Back.Genes.bHasGenome, "a plant without genes loads without them");
	PlantSim::RestoreLine(Back.Genes, G.Genes.Line("RentParty"));
	EXPECT_TRUE(Back.Genes.Scent == G.Genes.Line("RentParty").Scent, "and smells as its strain does");
	FFieldReader Fields(Saved.Payload.data(), Saved.Payload.size());
	EXPECT_TRUE(!Fields.Has(11), "and its save has no word about genes, just as before there were any");
	FSection Empty = WritePlant(FPlantSave());
	EXPECT_TRUE(!FFieldReader(Empty.Payload.data(), Empty.Payload.size()).Has(11), "nor does an empty pot's");
}

SIM_TEST("strain save: the traits are saved under the names of their columns in DT_PlantStrains, and the scents under those in DT_Seeds")
{
	const SimTest::FCsvTable Strains = SimTest::ReadCsv(SimTest::DataFolder() + "/Growing/DT_PlantStrains.csv");
	for (const char* Trait : PlantSim::TraitNames)
	{
		EXPECT_TRUE(SimTest::ColumnIndex(Strains, Trait) >= 0, std::string("DT_PlantStrains has a column ") + Trait);
	}
	const SimTest::FCsvTable Seeds = SimTest::ReadCsv(SimTest::DataFolder() + "/Economy/DT_Seeds.csv");
	const int Column = SimTest::ColumnIndex(Seeds, "ScentFamily");
	for (int Scent = 0; Scent < PlantSim::ScentCount; ++Scent)
	{
		PlantSim::EScent Parsed = PlantSim::EScent::EarthyPine;
		EXPECT_TRUE(SimTest::ParseScent(PlantSim::ScentNames[Scent], Parsed) && static_cast<int>(Parsed) == Scent,
			std::string(PlantSim::ScentNames[Scent]) + " is the name the tables use");
	}
	EXPECT_TRUE(Column >= 0, "DT_Seeds has its scent column");
}

SIM_TEST("strain save: genes with broken numbers are refused with the whole pot")
{
	const auto Refused = [](const std::string& What, auto&& Break)
	{
		FPlantSave Pot = SimTest::SaveSample::Pot();
		Break(Pot.Genes);
		FPlantSave Out;
		Out.StrainRow = "Before";
		std::string Problem;
		EXPECT_TRUE(!ReadPlant(WritePlant(Pot), Out, Problem) && !Problem.empty() && Out.StrainRow == "Before", What + " is refused");
	};
	constexpr float NotANumber = std::numeric_limits<float>::quiet_NaN();
	Refused("a gene that isn't a number", [](PlantSim::FPlantGenes& Genes) { Genes.Genome.Copies[3][2][1] = NotANumber; });
	Refused("an endless gene in the pollen", [](PlantSim::FPlantGenes& Genes) { Genes.Father.Copies[12][7][1] = std::numeric_limits<float>::infinity(); });
	Refused("luck that isn't a number", [](PlantSim::FPlantGenes& Genes) { Genes.Luck[0] = NotANumber; });
	Refused("a cutting stronger than numbers go", [](PlantSim::FPlantGenes& Genes) { Genes.CloneVigor = std::numeric_limits<float>::infinity(); });
	Refused("a mother less tired than not at all", [](PlantSim::FPlantGenes& Genes) { Genes.MotherFatigue = -1.f; });
}
