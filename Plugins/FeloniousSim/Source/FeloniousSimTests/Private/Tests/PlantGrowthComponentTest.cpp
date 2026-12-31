// The pot, tested as the game uses it: through the Plant Growth component, with its
// numbers coming out of data tables. The plant's biology has its own tests, which
// need no Unreal (bash Tools/test-sim.sh). These catch what those can't: a table row
// that doesn't reach the plant, a component that never starts, buds that go missing
// between the pot and the tray.

#include "Growing/PlantGrowthComponent.h"

#include "Growing/EquipmentRow.h"
#include "Growing/PlantDataRows.h"
#include "Growing/ProductBatchComponent.h"
#include "Misc/AutomationTest.h"
#include "Tests/TestRoom.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPotGrows100DaysTest, "FeloniousActivity.Pot.Grows for 100 in-game days",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FPotGrows100DaysTest::RunTest(const FString& Parameters)
{
	SimTests::FPlantTables Tables;
	SimTests::FRoom Room;
	if (!Tables.Read(*this) || !Room.Open(*this, Tables, TEXT("ShortNotice"), false))
	{
		return false;
	}
	UPlantGrowthComponent& Pot = *Room.Pot;
	TestTrue(TEXT("The pot starts with a seed in it"), Pot.GetLook().bHasPlant && Pot.GetLook().Stage == EPlantStage::Seed);
	SimTests::FRoom::HangLamp(Pot);

	const float Before = Pot.GetLook().WaterLevel;
	Pot.AddWater(0.1f);
	TestTrue(TEXT("Pouring a tenth of a pot makes the soil a tenth wetter"), FMath::Abs(Pot.GetLook().WaterLevel - Before - 0.1f) < 0.001f);

	// When it should be ripe, worked out from the two rows it was given.
	const FPlantStrainRow* Strain = Tables.Strains->FindRow<FPlantStrainRow>(TEXT("ShortNotice"), TEXT("Test"));
	const FPlantRulesRow* Rules = Tables.Rules->FindRow<FPlantRulesRow>(TEXT("VersionOne"), TEXT("Test"));
	if (Strain == nullptr || Rules == nullptr)
	{
		return false;
	}
	const float DaysToRipe = Strain->GerminationDays + Strain->SeedlingDays + Strain->VegDays + Strain->FloweringDays;
	const float ExpectedHours = 24.f * DaysToRipe / Rules->BiologySpeed;

	int32 RipeHour = 0;
	int32 StageChanges = 0;
	EPlantStage LastStage = EPlantStage::Seed;
	bool bOnlyForwards = true;
	bool bRealNumbers = true;
	const int32 Hours = 100 * 24;
	for (int32 Hour = 1; Hour <= Hours; ++Hour)
	{
		SimTests::FRoom::LookAfter(Pot, 1);
		const FPlantLook Look = Pot.GetLook();
		bRealNumbers = bRealNumbers && FMath::IsFinite(Look.HeightCm) && FMath::IsFinite(Look.BudFill) && FMath::IsFinite(Look.WaterLevel);
		if (Look.Stage != LastStage)
		{
			bOnlyForwards = bOnlyForwards && Look.Stage > LastStage;
			LastStage = Look.Stage;
			++StageChanges;
			if (Look.Stage == EPlantStage::Ripe)
			{
				RipeHour = Hour;
			}
		}
	}
	TestTrue(FString::Printf(TEXT("Ripe after about %.0f in-game hours, as its rows say (it took %d)"), ExpectedHours, RipeHour),
		FMath::Abs(static_cast<float>(RipeHour) - ExpectedHours) <= 1.f);
	TestTrue(FString::Printf(TEXT("Went through every stage once, in order (%d changes)"), StageChanges), bOnlyForwards && StageChanges == 6);
	TestTrue(TEXT("Every height, bud and water level was a real number"), bRealNumbers);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPotHarvestTest, "FeloniousActivity.Pot.Harvest fills the tray and empties the pot",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FPotHarvestTest::RunTest(const FString& Parameters)
{
	SimTests::FPlantTables Tables;
	SimTests::FRoom Room;
	if (!Tables.Read(*this) || !Room.Open(*this, Tables, TEXT("ShortNotice"), false))
	{
		return false;
	}
	UPlantGrowthComponent& Pot = *Room.Pot;
	UProductBatchComponent& Tray = *Room.Tray;
	SimTests::FRoom::HangLamp(Pot);

	TestFalse(TEXT("A seed can't be harvested"), Pot.HarvestInto(&Tray));
	TestTrue(TEXT("The tray starts empty"), !Tray.HasProduct());

	SimTests::FRoom::GrowUntilRipe(Pot);
	if (!TestTrue(TEXT("The plant got ripe"), Pot.CanHarvest()))
	{
		return false;
	}

	TestTrue(TEXT("A ripe plant can be harvested"), Pot.HarvestInto(&Tray));
	const float Grams = SimTests::TrueGrams(Tray);
	TestTrue(FString::Printf(TEXT("The tray holds the buds (%.1f g)"), Grams), Tray.HasProduct() && Grams > 1.f);
	TestTrue(TEXT("The pot is empty"), !Pot.GetLook().bHasPlant);

	// The next plant is just as ripe, so only the full tray can be why it's refused.
	Pot.PlantSeed();
	SimTests::FRoom::GrowUntilRipe(Pot);
	if (!TestTrue(TEXT("The next plant got ripe too"), Pot.CanHarvest()))
	{
		return false;
	}
	TestFalse(TEXT("A harvest into a full tray is refused"), Pot.HarvestInto(&Tray));
	TestTrue(TEXT("The first harvest is still all there"), SimTests::TrueGrams(Tray) == Grams);
	TestTrue(TEXT("The plant that was refused is still in the pot, and ripe"), Pot.CanHarvest());

	FPlantQualityReport Report;
	const float Taken = Tray.TakeProduct(Grams * 2.f, Report);
	TestTrue(FString::Printf(TEXT("Everything can be taken out, and no more (%.1f g)"), Taken), FMath::Abs(Taken - Grams) < 0.01f && !Tray.HasProduct());
	return true;
}

namespace
{
	// The starter lamp where it starts for this pot, switched on or off.
	void SwitchLamp(UPlantGrowthComponent& Pot, float HeightCm, bool bOn)
	{
		const FEquipmentRow Row = SimTests::FRoom::StarterLamp();
		FGrowLampLight Lamp;
		Lamp.LightOutput = Row.LightOutput;
		Lamp.BestDistanceCm = Row.BestDistanceCm;
		Lamp.BurnDistanceCm = Row.BurnDistanceCm;
		Pot.SetLamp(Lamp, HeightCm, bOn);
	}

	float StartHeight(const UPlantGrowthComponent& Pot)
	{
		const FEquipmentRow Row = SimTests::FRoom::StarterLamp();
		return Row.HangMinCm + static_cast<float>(Pot.GetLampStartNotch(Row)) * Row.HangStepCm;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPotFlickTest, "FeloniousActivity.Pot.A flick of the lamp within an hour breaks the night",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FPotFlickTest::RunTest(const FString& Parameters)
{
	SimTests::FPlantTables Tables;
	SimTests::FRoom Room;
	if (!Tables.Read(*this) || !Room.Open(*this, Tables, TEXT("QuietNeighbor"), false))
	{
		return false;
	}
	UPlantGrowthComponent* Left = Room.Pot;
	UPlantGrowthComponent* Flicked = Room.AddPot(*this, Tables, TEXT("QuietNeighbor"), false);
	if (Flicked == nullptr)
	{
		return false;
	}
	const float Height = StartHeight(*Left);
	TestTrue(TEXT("This strain waits for long nights"), Left->WaitsForLongNights());

	// Twelve hours on and twelve off for both, until the pot left alone flowers. In the middle of
	// every night, somebody flicks the other one's lamp on and straight off again.
	for (int32 Hour = 0; Hour < 60 * 24 && Left->GetLook().Stage < EPlantStage::Flowering; ++Hour)
	{
		for (UPlantGrowthComponent* Pot : { Left, Flicked })
		{
			if (Pot->GetLook().WaterLevel < 0.4f)
			{
				Pot->AddWater(0.4f);
			}
			SwitchLamp(*Pot, Height, Hour % 24 < 12);
			if (Pot == Flicked && Hour % 24 == 18)
			{
				SwitchLamp(*Pot, Height, true);
				SwitchLamp(*Pot, Height, false);
			}
			Pot->AdvanceGameHours(1);
		}
	}
	TestTrue(TEXT("Left in the dark, it flowered"), Left->GetLook().Stage == EPlantStage::Flowering);
	TestTrue(TEXT("With its nights broken by a flick, it didn't"), Flicked->GetLook().Stage < EPlantStage::Flowering);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPotLoadedTest, "FeloniousActivity.Pot.A loaded pot knows its age and how its lamp was left",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FPotLoadedTest::RunTest(const FString& Parameters)
{
	SimTests::FPlantTables Tables;
	if (!Tables.Read(*this))
	{
		return false;
	}
	float Height = 0.f;
	{
		SimTests::FRoom Room;
		if (!Room.Open(*this, Tables, TEXT("QuietNeighbor"), false) || !SimTests::ClearTestSave(*this, Room))
		{
			return false;
		}
		UPlantGrowthComponent* Pot = Room.AddPot(*this, Tables, TEXT("QuietNeighbor"), true);
		if (Pot == nullptr)
		{
			return false;
		}
		TestFalse(TEXT("A new pot has nothing to put back"), Pot->WasRestored());
		Height = StartHeight(*Pot);
		SwitchLamp(*Pot, Height, true);
		SimTests::FRoom::LookAfter(*Pot, 30);
		SwitchLamp(*Pot, Height, false);
	}
	{
		SimTests::FRoom Room;
		if (!Room.Open(*this, Tables, TEXT("QuietNeighbor"), false))
		{
			return false;
		}
		UPlantGrowthComponent* Pot = Room.AddPot(*this, Tables, TEXT("QuietNeighbor"), true);
		if (Pot == nullptr)
		{
			return false;
		}
		TestTrue(TEXT("The saved pot came back"), Pot->WasRestored());
		TestTrue(TEXT("Its age in game hours"), Pot->GetGameHoursSinceSown() == 30);
		TestFalse(TEXT("The lamp was left off"), Pot->IsLampOn());
		TestTrue(TEXT("And hangs where it did"), Pot->GetLampHeightAboveSoilCm() == Height);
		TestTrue(TEXT("Its strain still waits for long nights"), Pot->WaitsForLongNights());
		SimTests::ClearTestSave(*this, Room);
	}
	return true;
}
