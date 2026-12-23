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
			&& Test.TestTrue(TEXT("The tests' last save can be deleted"), Save->DeleteSave() && Save->CanSave());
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSaveDeletedStaysDeletedTest, "FeloniousActivity.Save.A deleted save is not brought back by what plays on",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSaveDeletedStaysDeletedTest::RunTest(const FString& Parameters)
{
	SimTests::FPlantTables Tables;
	if (!Tables.Read(*this))
	{
		return false;
	}

	// One room and one game, as when New run is pressed and the level takes a moment to go.
	FPlantLook OldPlant;
	FPlantLook NewPlant;
	{
		SimTests::FRoom Room;
		if (!Room.Open(*this, Tables, TEXT("ShortNotice"), false) || !ClearTestSave(*this, Room))
		{
			return false;
		}

		// The run that is about to be deleted: a pot that saves, two days into its plant.
		UPlantGrowthComponent* Old = Room.AddPot(*this, Tables, TEXT("ShortNotice"), true);
		USaveGameSubsystem* Save = Old ? USaveGameSubsystem::Get(Old) : nullptr;
		if (Save == nullptr)
		{
			return false;
		}
		SimTests::FRoom::HangLamp(*Old);
		SimTests::FRoom::LookAfter(*Old, 50);
		TestTrue(TEXT("There was a run to continue before the delete"), Save->HasLoadedSave());
		TestTrue(TEXT("The save can be deleted for a new run"), Save->DeleteSave());
		TestTrue(TEXT("Deleting it is no trouble to tell the player about, and saving goes on for the new run"), Save->GetProblemRow().IsNone() && Save->CanSave());
		TestFalse(TEXT("Right after the delete there is nothing to continue"), Save->HasLoadedSave());

		// The old pot isn't gone the moment the button is pressed. It grows on for a few hours and
		// would save itself in every one of them, as it always does.
		SimTests::FRoom::LookAfter(*Old, 5);
		OldPlant = Old->GetLook();
		TestTrue(TEXT("The old plant grew on after the delete"), OldPlant.bHasPlant && OldPlant.HeightCm > 1.f);
		TestTrue(TEXT("Every one of its saves was refused"), Save->GetOldRunWritesRefused() >= 5);
		TestFalse(TEXT("So there is still nothing to continue"), Save->HasLoadedSave());

		// What begins play now is the new run: the same pot in the level opened again. It finds
		// nothing of the old plant in the save...
		UPlantGrowthComponent* New = Room.AddPot(*this, Tables, TEXT("ShortNotice"), true);
		const UPlantGrowthComponent* NeverSaved = Room.AddPot(*this, Tables, TEXT("ShortNotice"), false);
		if (New == nullptr || NeverSaved == nullptr)
		{
			return false;
		}
		TestTrue(TEXT("The new run's pot starts from its seed, not with the deleted plant"),
			SamePlant(New->GetLook(), NeverSaved->GetLook()) && !SamePlant(New->GetLook(), OldPlant));

		// ...and it saves, while the old pot, still growing beside it under the same name, can't write over it.
		SimTests::FRoom::HangLamp(*New);
		SimTests::FRoom::LookAfter(*New, 20);
		SimTests::FRoom::LookAfter(*Old, 3);
		NewPlant = New->GetLook();
		TestTrue(TEXT("The new plant is growing, and is not the old one"), NewPlant.bHasPlant && !SamePlant(NewPlant, Old->GetLook()));
		TestTrue(TEXT("The new run can be continued from the title in this same session"), Save->HasLoadedSave());
	}

	// The game closed and opened again: the save holds the new run's plant, as it was left.
	{
		SimTests::FRoom Room;
		if (!Room.Open(*this, Tables, TEXT("ShortNotice"), true))
		{
			return false;
		}
		USaveGameSubsystem* Save = USaveGameSubsystem::Get(Room.Pot);
		TestTrue(TEXT("The next start finds a run to continue"), Save != nullptr && Save->HasLoadedSave());
		TestTrue(TEXT("It is the new run's plant, not the deleted one"), SamePlant(Room.Pot->GetLook(), NewPlant) && !SamePlant(Room.Pot->GetLook(), OldPlant));
		if (!ClearTestSave(*this, Room))
		{
			return false;
		}
	}

	// And after a delete with nothing begun since, there is no run to continue.
	{
		SimTests::FRoom Room;
		if (!Room.Open(*this, Tables, TEXT("ShortNotice"), false))
		{
			return false;
		}
		USaveGameSubsystem* Save = USaveGameSubsystem::Get(Room.Pot);
		TestTrue(TEXT("A deleted save offers nothing to continue at the next start"), Save != nullptr && Save->CanSave() && !Save->HasLoadedSave());
		return ClearTestSave(*this, Room);
	}
}
