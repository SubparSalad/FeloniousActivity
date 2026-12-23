// Saving and loading, tested as the game does it: a pot and a tray that write real
// save files, then a second room that has only those files to go on. The save's format
// has its own tests, which need no Unreal (bash Tools/test-sim.sh).
//
// The files are in Saved/SaveGames/FeloniousTests/, never in the folder of the run
// you're playing. Each test checks that first, and does nothing if it isn't so.

#include "Saving/SaveGameSubsystem.h"

#include "Economy/EconomyComponent.h"
#include "Growing/EquipmentRow.h"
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

	bool SameMoney(const FEconomyView& A, const FEconomyView& B)
	{
		return A.bReady == B.bReady && A.Minute == B.Minute && A.Day == B.Day && A.CashCents == B.CashCents && A.Orders.Num() == B.Orders.Num();
	}

	// What a lamp hears when it asks the pot, on Begin Play, which notch to hang on.
	bool StartsOnNotch(FAutomationTestBase& Test, const TCHAR* What, const UPlantGrowthComponent& Pot, int32 Notch)
	{
		const int32 Told = Pot.GetLampStartNotch(SimTests::FRoom::StarterLamp());
		return Test.TestTrue(FString::Printf(TEXT("%s (notch %d, told %d)"), What, Notch, Told), Told == Notch);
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSaveLampHeightTest, "FeloniousActivity.Save.The lamp hangs where it was left",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSaveLampHeightTest::RunTest(const FString& Parameters)
{
	SimTests::FPlantTables Tables;
	if (!Tables.Read(*this))
	{
		return false;
	}
	constexpr int32 FirstNotch = 11; // 80 cm
	constexpr int32 Raised = 17;     // 110 cm

	// The first evening: a new run, and the player raises the lamp for the plant to grow up to.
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
		// The pot has saved its seed by now, and with it that no lamp has told it anything. That
		// must not read as a lamp left on the lowest notch, where it would burn the seedling.
		StartsOnNotch(*this, TEXT("In a new run the lamp starts on its day-1 notch"), *Pot, FirstNotch);
		SimTests::FRoom::HangLamp(*Pot);
		SimTests::FRoom::MoveLamp(*Pot, Raised);
		SimTests::FRoom::LookAfter(*Pot, 2 * 24);
	}

	// The second evening the pot starts before its lamp, and the third evening after it. Actors
	// in a level start in no fixed order, so both happen.
	FPlantLook AtTheEnd;
	for (const bool bLampFirst : { false, true })
	{
		SimTests::FRoom Evening;
		if (!Evening.Open(*this, Tables, TEXT("ShortNotice"), false))
		{
			return false;
		}
		UPlantGrowthComponent* Pot = Evening.AddPot(*this, Tables, TEXT("ShortNotice"), true, bLampFirst);
		if (Pot == nullptr)
		{
			return false;
		}
		if (!bLampFirst)
		{
			SimTests::FRoom::HangLamp(*Pot);
		}
		StartsOnNotch(*this, bLampFirst ? TEXT("The lamp is where it was left when it starts first") : TEXT("The lamp is where it was left when the pot starts first"),
			*Pot, Raised);
		TestTrue(TEXT("fa.Look says where it hangs"), Pot->DebugDescribeLamp() == TEXT("on, 110 cm above the soil"));
		SimTests::FRoom::LookAfter(*Pot, 24);
		AtTheEnd = Pot->GetLook();
	}

	// What the player would notice: the plant grew on as if the game had never been closed.
	{
		SimTests::FRoom Room;
		if (!Room.Open(*this, Tables, TEXT("ShortNotice"), false))
		{
			return false;
		}
		UPlantGrowthComponent* NeverStopped = Room.AddPot(*this, Tables, TEXT("ShortNotice"), false);
		if (NeverStopped == nullptr)
		{
			return false;
		}
		SimTests::FRoom::HangLamp(*NeverStopped);
		SimTests::FRoom::MoveLamp(*NeverStopped, Raised);
		SimTests::FRoom::LookAfter(*NeverStopped, 4 * 24);
		TestTrue(TEXT("The plant grew just like one whose lamp was raised once and never moved"), SamePlant(AtTheEnd, NeverStopped->GetLook()));
		StartsOnNotch(*this, TEXT("A pot that doesn't save has nothing to tell its lamp"), *NeverStopped, FirstNotch);

		// The lowest notch is a place to leave a lamp too, not a lamp that was never hung.
		UPlantGrowthComponent* Pot = Room.AddPot(*this, Tables, TEXT("ShortNotice"), true);
		if (Pot == nullptr)
		{
			return false;
		}
		SimTests::FRoom::MoveLamp(*Pot, 0);
		StartsOnNotch(*this, TEXT("A lamp left on the lowest notch stays there"), *Pot, 0);

		if (!ClearTestSave(*this, Room))
		{
			return false;
		}
		StartsOnNotch(*this, TEXT("After Delete Save the next run's lamp starts on its day-1 notch"), *Pot, FirstNotch);
	}
	return true;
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

	SimTests::FMoneyTables MoneyTables;
	if (!MoneyTables.Read(*this))
	{
		return false;
	}

	// One room and one game, as when New run is pressed and the level takes a moment to go.
	FPlantLook OldPlant;
	FPlantLook NewPlant;
	FEconomyView NewMoneyLeft;
	{
		SimTests::FRoom Room;
		if (!Room.Open(*this, Tables, TEXT("ShortNotice"), false) || !ClearTestSave(*this, Room))
		{
			return false;
		}

		// The run that is about to be deleted: a harvest on the tray, the next plant two days
		// old in the pot, and two days of texts on the phone.
		UPlantGrowthComponent* Old = Room.AddPot(*this, Tables, TEXT("ShortNotice"), true);
		UProductBatchComponent* OldTray = Room.AddTray(*this, Tables, true);
		UEconomyComponent* OldMoney = Room.AddMoney(*this, MoneyTables, true);
		USaveGameSubsystem* Save = Old ? USaveGameSubsystem::Get(Old) : nullptr;
		if (Save == nullptr || OldTray == nullptr || OldMoney == nullptr)
		{
			return false;
		}
		const FEconomyView DayOne = OldMoney->GetView();
		SimTests::FRoom::HangLamp(*Old);
		SimTests::FRoom::MoveLamp(*Old, 17);
		SimTests::FRoom::GrowUntilRipe(*Old);
		TestTrue(TEXT("The old run has a harvest on its tray"), Old->HarvestInto(OldTray) && OldTray->HasProduct());
		Old->PlantSeed();
		SimTests::FRoom::LookAfter(*Old, 50);
		OldMoney->AdvanceGameMinutes(50 * 60);
		TestTrue(TEXT("There was a run to continue before the delete"), Save->HasLoadedSave());
		TestTrue(TEXT("The save can be deleted for a new run"), Save->DeleteSave());
		TestTrue(TEXT("Deleting it is no trouble to tell the player about, and saving goes on for the new run"), Save->GetProblemRow().IsNone() && Save->CanSave());
		TestFalse(TEXT("Right after the delete there is nothing to continue"), Save->HasLoadedSave());

		// The old room isn't gone the moment the button is pressed. It plays on for a few hours, and
		// the pot, the tray and the money side each save themselves in every one of them, as always.
		const int32 RefusedBefore = Save->GetOldRunWritesRefused();
		SimTests::FRoom::LookAfter(*Old, 5);
		const int32 RefusedPot = Save->GetOldRunWritesRefused();
		OldTray->AdvanceGameHours(5);
		const int32 RefusedTray = Save->GetOldRunWritesRefused();
		OldMoney->AdvanceGameMinutes(5 * 60);
		const int32 RefusedMoney = Save->GetOldRunWritesRefused();
		OldPlant = Old->GetLook();
		TestTrue(TEXT("The old plant grew on after the delete"), OldPlant.bHasPlant && OldPlant.HeightCm > 1.f);
		TestTrue(TEXT("Every one of the pot's saves was refused"), RefusedPot - RefusedBefore >= 5);
		TestTrue(TEXT("The tray's were refused too"), RefusedTray > RefusedPot);
		TestTrue(TEXT("And the money side's"), RefusedMoney > RefusedTray);
		TestFalse(TEXT("So there is still nothing to continue"), Save->HasLoadedSave());

		// What begins play now is the new run: the same room in the level opened again. It finds
		// nothing of the old one in the save...
		UPlantGrowthComponent* New = Room.AddPot(*this, Tables, TEXT("ShortNotice"), true);
		const UPlantGrowthComponent* NeverSaved = Room.AddPot(*this, Tables, TEXT("ShortNotice"), false);
		const UProductBatchComponent* NewTray = Room.AddTray(*this, Tables, true);
		UEconomyComponent* NewMoney = Room.AddMoney(*this, MoneyTables, true);
		if (New == nullptr || NeverSaved == nullptr || NewTray == nullptr || NewMoney == nullptr)
		{
			return false;
		}
		TestTrue(TEXT("The new run's pot starts from its seed, not with the deleted plant"),
			SamePlant(New->GetLook(), NeverSaved->GetLook()) && !SamePlant(New->GetLook(), OldPlant));
		TestTrue(TEXT("Its tray is empty"), !NewTray->HasProduct());
		TestTrue(TEXT("Its money side is back on day 1"), SameMoney(NewMoney->GetView(), DayOne) && !SameMoney(NewMoney->GetView(), OldMoney->GetView()));
		StartsOnNotch(*this, TEXT("Its lamp hangs on the day-1 notch, not where the old run left it"), *New, 11);

		// ...and it saves, while the old room, still playing beside it under the same names, can't write over it.
		SimTests::FRoom::HangLamp(*New);
		SimTests::FRoom::LookAfter(*New, 20);
		NewMoney->AdvanceGameMinutes(20 * 60);
		SimTests::FRoom::LookAfter(*Old, 3);
		OldTray->AdvanceGameHours(3);
		OldMoney->AdvanceGameMinutes(3 * 60);
		NewPlant = New->GetLook();
		NewMoneyLeft = NewMoney->GetView();
		TestTrue(TEXT("The new plant is growing, and is not the old one"), NewPlant.bHasPlant && !SamePlant(NewPlant, Old->GetLook()));
		TestTrue(TEXT("The new run can be continued from the title in this same session"), Save->HasLoadedSave());
	}

	// The game closed and opened again: the save holds the new run, as it was left.
	{
		SimTests::FRoom Room;
		if (!Room.Open(*this, Tables, TEXT("ShortNotice"), true))
		{
			return false;
		}
		const UEconomyComponent* Money = Room.AddMoney(*this, MoneyTables, true);
		if (Money == nullptr)
		{
			return false;
		}
		USaveGameSubsystem* Save = USaveGameSubsystem::Get(Room.Pot);
		TestTrue(TEXT("The next start finds a run to continue"), Save != nullptr && Save->HasLoadedSave());
		TestTrue(TEXT("It is the new run's plant, not the deleted one"), SamePlant(Room.Pot->GetLook(), NewPlant) && !SamePlant(Room.Pot->GetLook(), OldPlant));
		TestTrue(TEXT("The deleted run's harvest is not on the tray"), !Room.Tray->HasProduct());
		TestTrue(TEXT("The jar and the day are the new run's"), SameMoney(Money->GetView(), NewMoneyLeft));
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
