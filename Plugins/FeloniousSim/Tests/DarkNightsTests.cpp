// Dark nights in the PC game's room, on the real tables: the row the room's pot plays by
// (VersionOne), at its plant speed, under a plug timer of 12 hours on and 12 off from sowing.
// The rule itself is tested in PlantModelTests.cpp and, on the grower's cut, BrokenNightsTests.cpp.

#include "TestFramework.h"
#include "GeneticsData.h"
#include "PlantData.h"

#include "Growing/PlantModel.h"
#include "Growing/StrainGenetics.h"

#include <cstdlib>
#include <string>

using namespace PlantSim;

namespace
{
	std::string DataFolder()
	{
		const char* Root = std::getenv("SIM_REPO_ROOT");
		return std::string(Root ? Root : ".") + "/Data";
	}

	const SimTest::FPlantData& Tables()
	{
		static const SimTest::FPlantData Loaded = SimTest::LoadPlantData(DataFolder() + "/Growing");
		return Loaded;
	}

	constexpr int TimerOff = 12; // hours after sowing, each day, at which the timer switches the lamp off

	enum class ELamp
	{
		Timer,          // nobody touches it
		SwitchedOnOnce, // switched on in the middle of one night of flowering
		SwitchedOnTwice, // ... of the first two
		LeftOn,         // the timer is out of the wall from the start of flowering
		AlwaysOn        // never on a timer at all
	};

	struct FGrow
	{
		FPlant Plant;
		FBatch Batch;
		bool bCut = false;
		int FlowerHour = -1;
		int BrokenNights = 0;
		bool bOpened = false;
	};

	// Grows one seed until it is ripe and cuts it. A hand on the switch holds until the timer's next
	// click, as the room's timer does.
	FGrow Grow(const FRules& Rules, const char* StrainName, ELamp Lamp, bool bPick = false)
	{
		const FStrain& Strain = Tables().Strain(StrainName);
		FGrow Out;
		Out.Plant = NewPlant(Rules);
		bool bOn = true;
		int Night = -1;
		for (int Hour = 0; Hour < HoursPerDay * 30; ++Hour)
		{
			if (Hour % HoursPerDay == 0)
			{
				bOn = true;
			}
			else if (Hour % HoursPerDay == TimerOff)
			{
				bOn = false;
				Night += Out.FlowerHour >= 0 ? 1 : 0;
			}
			const bool bFlowering = Out.FlowerHour >= 0;
			if (Hour % HoursPerDay == 18
				&& ((Lamp == ELamp::SwitchedOnOnce && Night == 0) || (Lamp == ELamp::SwitchedOnTwice && (Night == 0 || Night == 1))))
			{
				bOn = true;
			}
			const bool bLit = Lamp == ELamp::AlwaysOn || (Lamp == ELamp::LeftOn && bFlowering) || bOn;
			if (Out.Plant.Water < 0.45f)
			{
				Water(Out.Plant, Rules, 0.5f);
			}
			const std::uint32_t Events = AdvanceGameHour(Out.Plant, Strain, Rules, FLight{ bLit ? 1.f : 0.f, 0.f });
			if (Out.FlowerHour < 0 && Out.Plant.Stage == EStage::Flowering)
			{
				Out.FlowerHour = Hour;
			}
			Out.BrokenNights += (Events & Event::NightBroken) ? 1 : 0;
			if (bPick && (Events & Event::GrewMaleFlowers))
			{
				PickMaleFlowers(Out.Plant);
			}
			Out.bOpened |= (Events & Event::MaleFlowersOpened) != 0;
			if (Out.Plant.Stage == EStage::Ripe)
			{
				Out.bCut = Harvest(Out.Plant, Strain, Rules, 1.f, Out.Batch);
				break;
			}
		}
		return Out;
	}

	const FRules& Room()
	{
		static const FRules Rules = Tables().RulesRow("VersionOne");
		return Rules;
	}
}

SIM_TEST("dark nights in the PC room: a plant left to its timer is never troubled")
{
	const FGrow Clean = Grow(Room(), "RentParty", ELamp::Timer);
	EXPECT_TRUE(Clean.bCut, "Maui Wowie flowers and ripens on 12 and 12");
	EXPECT_NEAR(Clean.BrokenNights, 0, 0, "and no night is broken");
}

SIM_TEST("dark nights in the PC room: one broken night warns, two bring male flowers that cost bud")
{
	const FGrow Clean = Grow(Room(), "RentParty", ELamp::Timer);

	const FGrow Once = Grow(Room(), "RentParty", ELamp::SwitchedOnOnce);
	EXPECT_NEAR(Once.BrokenNights, 1, 0, "switching the lamp on in the dark is a broken night");
	EXPECT_TRUE(!Once.Plant.bMaleFlowers && Once.bCut, "one costs nothing");
	EXPECT_NEAR(Once.Batch.DryGrams, Clean.Batch.DryGrams, 1e-3f, "not even weight");

	const FGrow Picked = Grow(Room(), "RentParty", ELamp::SwitchedOnTwice, true);
	const FGrow Left = Grow(Room(), "RentParty", ELamp::SwitchedOnTwice);
	EXPECT_TRUE(Left.Plant.bMaleFlowers && Left.bOpened, "two in a row grow male flowers, and left alone they open");
	EXPECT_TRUE(Picked.bCut && Left.bCut, "both ripen");
	EXPECT_LT(Picked.Batch.DryGrams, 0.95f * Clean.Batch.DryGrams, "the buds fill slower even with them picked");
	EXPECT_LT(Left.Batch.DryGrams, 0.95f * Picked.Batch.DryGrams, "and open ones seed the plant, which costs more");
	EXPECT_TRUE(Left.Batch.WorstTrouble == ETrouble::Seeded, "the harvest says it was seeded");
}

SIM_TEST("dark nights in the PC room: a lamp left on in flower ruins nights, and one never off never flowers")
{
	const FGrow Clean = Grow(Room(), "RentParty", ELamp::Timer);
	const FGrow LeftOn = Grow(Room(), "RentParty", ELamp::LeftOn);
	EXPECT_GE(LeftOn.BrokenNights, 2, "each day without a night counts");
	EXPECT_TRUE(LeftOn.bOpened && LeftOn.bCut, "the plant seeds itself");
	EXPECT_LT(LeftOn.Batch.DryGrams, 0.85f * Clean.Batch.DryGrams, "and weighs much less");

	const FGrow AlwaysOn = Grow(Room(), "RentParty", ELamp::AlwaysOn);
	EXPECT_NEAR(AlwaysOn.FlowerHour, -1, 0, "with no night it stays in leaf");
}

SIM_TEST("dark nights in the PC room: an autoflower grows the same plant whatever the lamp does in its nights")
{
	FRules Off = Room();
	Off.BrokenNightsToMaleFlowers = 0.f;
	Off.OpenMaleFlowersBudGrowth = 1.f;
	for (const ELamp Lamp : { ELamp::Timer, ELamp::SwitchedOnTwice, ELamp::LeftOn, ELamp::AlwaysOn })
	{
		const FGrow With = Grow(Room(), "ShortNotice", Lamp);
		const FGrow Without = Grow(Off, "ShortNotice", Lamp);
		EXPECT_NEAR(With.BrokenNights, 0, 0, "no night of an autoflower counts");
		EXPECT_TRUE(With.bCut && !With.Plant.bMaleFlowers, "and it grows no male flowers");
		EXPECT_TRUE(With.Batch.DryGrams == Without.Batch.DryGrams && With.Batch.PotencyPercent == Without.Batch.PotencyPercent,
			"its harvest is the same to the last digit");
	}
}

SIM_TEST("dark nights: a row with genes leaves the cost of open male flowers to its seeds")
{
	const SimTest::FGeneticsData Genetics = SimTest::LoadGeneticsData(DataFolder(), Tables());
	for (const char* Name : { "Demo", "Standard", "GrowersCut" })
	{
		EXPECT_TRUE(Genetics.RulesRow(Name).bStrainGenetics, "this row's plants have genes");
		EXPECT_NEAR(Tables().RulesRow(Name).OpenMaleFlowersBudGrowth, 1.f, 0.f, "so it is charged once, not twice");
	}
	EXPECT_TRUE(!Genetics.RulesRow("VersionOne").bStrainGenetics, "the PC room's plants have none");
}
