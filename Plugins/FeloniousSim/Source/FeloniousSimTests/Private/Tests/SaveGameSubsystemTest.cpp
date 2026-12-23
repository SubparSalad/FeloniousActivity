// Saving and loading, tested as the game does it: a pot and a tray that write real
// save files, then a second room that has only those files to go on. The save's format
// has its own tests, which need no Unreal (bash Tools/test-sim.sh).
//
// The files are in Saved/SaveGames/FeloniousTests/, never in the folder of the run
// you're playing. Each test checks that first, and does nothing if it isn't so.

#include "Saving/SaveGameSubsystem.h"

#include "Growing/PlantDataRows.h"
#include "Growing/PlantGrowthComponent.h"
#include "Growing/ProductBatchComponent.h"
#include "Misc/AutomationTest.h"
#include "Tests/TestRoom.h"

namespace
{
	bool SamePlant(const FPlantLook& A, const FPlantLook& B)
	{
		return A.bHasPlant == B.bHasPlant && A.Stage == B.Stage && A.HeightCm == B.HeightCm && A.BudFill == B.BudFill
			&& A.WaterLevel == B.WaterLevel && A.Yellowing == B.Yellowing && A.TipBurn == B.TipBurn;
	}

	// Deletes the tests' own save, so nothing is left from the last test. False if the save
	// subsystem isn't there or isn't using the tests' folder.
	bool ClearTestSave(FAutomationTestBase& Test, const SimTests::FRoom& Room)
	{
		const FString Folder = USaveGameSubsystem::GetSaveFolder();
		if (!Test.TestTrue(FString::Printf(TEXT("The save folder is the tests' own (%s)"), *Folder), Folder.EndsWith(TEXT("FeloniousTests"))))
		{
			return false;
		}
		USaveGameSubsystem* Save = USaveGameSubsystem::Get(Room.Pot);
		if (!Test.TestTrue(TEXT("The room has a save, and it can be written"), Save != nullptr && Save->CanSave()))
		{
			return false;
		}
		// Deletes nothing unless the save that is open is in that folder too.
		return Test.TestTrue(FString::Printf(TEXT("The open save is the tests' own (%s)"), *Save->GetOpenFolder()), Save->GetOpenFolder() == Folder)
			&& Test.TestTrue(TEXT("The tests' last save can be deleted"), Save->ClearSave() && Save->CanSave());
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSaveComesBackTest, "FeloniousActivity.Save.The pot and the tray come back",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSaveComesBackTest::RunTest(const FString& Parameters)
{
	SimTests::FPlantTables Tables;
	if (!Tables.Read(*this))
	{
		return false;
	}

	// The first evening: a pot that saves, stopped in the middle of growing.
	FPlantLook AtTheEnd;
	{
		SimTests::FRoom Evening;
		if (!Evening.Open(*this, Tables, TEXT("ShortNotice"), false) || !ClearTestSave(*this, Evening))
		{
			return false;
		}
		UPlantGrowthComponent* Pot = Evening.AddPot(*this, Tables, TEXT("ShortNotice"), true);
		if (Pot == nullptr)
		{
			return false;
		}
		SimTests::FRoom::HangLamp(*Pot);
		SimTests::FRoom::LookAfter(*Pot, 50);
		AtTheEnd = Pot->GetLook();
		TestTrue(TEXT("The pot has a growing plant when the game closes"), AtTheEnd.bHasPlant && AtTheEnd.HeightCm > 1.f);
	}

	// Opened again, and this time the lamp starts before the pot does. The pot must read its
	// plant from the save before it writes anything there.
	{
		SimTests::FRoom Evening;
		if (!Evening.Open(*this, Tables, TEXT("ShortNotice"), false))
		{
			return false;
		}
		const UPlantGrowthComponent* Pot = Evening.AddPot(*this, Tables, TEXT("ShortNotice"), true, true);
		if (Pot == nullptr)
		{
			return false;
		}
		TestTrue(TEXT("The plant is still there when the lamp starts first"), SamePlant(Pot->GetLook(), AtTheEnd));
	}

	// The next evening: nobody hangs the lamp again, because the save knows it.
	float Grams = 0.f;
	{
		SimTests::FRoom Evening;
		if (!Evening.Open(*this, Tables, TEXT("ShortNotice"), true))
		{
			return false;
		}
		TestTrue(TEXT("The plant is just as it was"), SamePlant(Evening.Pot->GetLook(), AtTheEnd));
		TestTrue(TEXT("The tray is still empty"), !Evening.Tray->HasProduct());

		// Beside it, one that never stopped: the same care must give the same plant.
		UPlantGrowthComponent* NeverStopped = Evening.AddPot(*this, Tables, TEXT("ShortNotice"), false);
		if (NeverStopped == nullptr)
		{
			return false;
		}
		SimTests::FRoom::HangLamp(*NeverStopped);
		SimTests::FRoom::LookAfter(*NeverStopped, 50);
		for (int32 Hour = 0; Hour < 100 * 24 && Evening.Pot->GetLook().Stage != EPlantStage::Ripe; ++Hour)
		{
			SimTests::FRoom::LookAfter(*Evening.Pot, 1);
			SimTests::FRoom::LookAfter(*NeverStopped, 1);
		}
		TestTrue(TEXT("It ripens exactly like a plant that was never saved"), SamePlant(Evening.Pot->GetLook(), NeverStopped->GetLook()));
		TestTrue(TEXT("It can be harvested"), Evening.Pot->HarvestInto(Evening.Tray));
		Grams = Evening.Tray->GetView().WeightGrams;
	}

	// The third evening: the harvest moved from one to the other, and stayed there.
	{
		SimTests::FRoom Evening;
		if (!Evening.Open(*this, Tables, TEXT("ShortNotice"), true))
		{
			return false;
		}
		TestTrue(TEXT("The pot is empty"), !Evening.Pot->GetLook().bHasPlant);
		TestTrue(FString::Printf(TEXT("The tray holds the same %.1f g"), Grams), Grams > 1.f && Evening.Tray->GetView().WeightGrams == Grams);
		return ClearTestSave(*this, Evening);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSaveMissingStrainTest, "FeloniousActivity.Save.A renamed strain does not lose the plant",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSaveMissingStrainTest::RunTest(const FString& Parameters)
{
	SimTests::FPlantTables Tables;
	SimTests::FPlantTables Renamed;
	if (!Tables.Read(*this) || !Renamed.Read(*this))
	{
		return false;
	}
	Renamed.Strains = SimTests::ReadTable(*this, TEXT("Growing/DT_PlantStrains.csv"), FPlantStrainRow::StaticStruct(), TEXT("ShortNotice,"), TEXT("NewName,"));
	if (!Renamed.Strains.IsValid())
	{
		return false;
	}

	// The pot is meant to complain here, in red. Anything else that goes wrong still fails the test.
	AddExpectedError(TEXT("pick a Strain row from DT_PlantStrains"), EAutomationExpectedErrorFlags::Contains, 0);
	AddExpectedError(TEXT("is no longer in the data tables"), EAutomationExpectedErrorFlags::Contains, 0);

	FPlantLook AtTheEnd;
	{
		SimTests::FRoom Room;
		if (!Room.Open(*this, Tables, TEXT("ShortNotice"), false) || !ClearTestSave(*this, Room))
		{
			return false;
		}
		UPlantGrowthComponent* Pot = Room.AddPot(*this, Tables, TEXT("ShortNotice"), true);
		if (Pot == nullptr)
		{
			return false;
		}
		SimTests::FRoom::HangLamp(*Pot);
		SimTests::FRoom::LookAfter(*Pot, 50);
		AtTheEnd = Pot->GetLook();
	}

	// Someone renames the strain in the CSV. The pot can't be loaded, so it starts over on screen...
	{
		SimTests::FRoom Room;
		if (!Room.Open(*this, Renamed, TEXT("NewName"), true))
		{
			return false;
		}
		TestTrue(TEXT("The pot starts from a seed"), Room.Pot->GetLook().bHasPlant && Room.Pot->GetLook().Stage == EPlantStage::Seed);
		SimTests::FRoom::LookAfter(*Room.Pot, 10);
	}

	// ...and once the name is put back, the plant is still in the save.
	{
		SimTests::FRoom Room;
		if (!Room.Open(*this, Tables, TEXT("ShortNotice"), true))
		{
			return false;
		}
		TestTrue(TEXT("The plant is back as it was"), SamePlant(Room.Pot->GetLook(), AtTheEnd));
		return ClearTestSave(*this, Room);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSaveDeletedStaysDeletedTest, "FeloniousActivity.Save.A deleted save is not brought back by the level that plays on",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSaveDeletedStaysDeletedTest::RunTest(const FString& Parameters)
{
	SimTests::FPlantTables Tables;
	if (!Tables.Read(*this))
	{
		return false;
	}

	// A run with a plant in it, and then New Run: Delete Save, with the level still open.
	FPlantLook OldPlant;
	{
		SimTests::FRoom Evening;
		if (!Evening.Open(*this, Tables, TEXT("ShortNotice"), false) || !ClearTestSave(*this, Evening))
		{
			return false;
		}
		UPlantGrowthComponent* Pot = Evening.AddPot(*this, Tables, TEXT("ShortNotice"), true);
		USaveGameSubsystem* Save = Pot ? USaveGameSubsystem::Get(Pot) : nullptr;
		if (Save == nullptr)
		{
			return false;
		}
		SimTests::FRoom::HangLamp(*Pot);
		SimTests::FRoom::LookAfter(*Pot, 50);
		TestTrue(TEXT("The save can be deleted for a new run"), Save->DeleteSave());

		// The level isn't gone the moment the button is pressed. Here it plays on for a few
		// hours, and the pot saves itself every one of them, as it always does.
		SimTests::FRoom::LookAfter(*Pot, 5);
		OldPlant = Pot->GetLook();
		TestTrue(TEXT("The old plant grew on in the level that stayed open"), OldPlant.bHasPlant && OldPlant.HeightCm > 1.f);
		TestTrue(TEXT("That level saves nothing more"), !Save->CanSave());
		TestTrue(TEXT("And that is no problem to tell the player about"), Save->GetProblemRow().IsNone());
	}

	// The level opened again: the new run.
	{
		SimTests::FRoom Morning;
		if (!Morning.Open(*this, Tables, TEXT("ShortNotice"), true))
		{
			return false;
		}
		const UPlantGrowthComponent* NeverSaved = Morning.AddPot(*this, Tables, TEXT("ShortNotice"), false);
		USaveGameSubsystem* Save = NeverSaved ? USaveGameSubsystem::Get(Morning.Pot) : nullptr;
		if (Save == nullptr)
		{
			return false;
		}
		TestTrue(TEXT("No save was found, so the title screen offers no Continue"), !Save->HasLoadedSave());
		TestTrue(TEXT("The new run's pot starts from its seed, not with the deleted plant"),
			SamePlant(Morning.Pot->GetLook(), NeverSaved->GetLook()) && !SamePlant(Morning.Pot->GetLook(), OldPlant));
		TestTrue(TEXT("The new run saves as usual"), Save->CanSave());
		return ClearTestSave(*this, Morning);
	}
}
