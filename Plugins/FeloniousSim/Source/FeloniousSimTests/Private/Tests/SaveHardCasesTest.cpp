// The save at the moments nobody plans for: a game that was only opened and closed, a run
// started since the game opened, a delete that couldn't finish, and a game that never got
// to close. SaveGameSubsystemTest.cpp has the everyday cases.
//
// The files are in Saved/SaveGames/FeloniousTests/, never in the folder of the run
// you're playing. Each test checks that first, and does nothing if it isn't so.

#include "Saving/SaveGameSubsystem.h"

#include "GenericPlatform/GenericPlatformFile.h"
#include "Growing/PlantDataRows.h"
#include "Growing/PlantGrowthComponent.h"
#include "HAL/PlatformFileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/Paths.h"
#include "Tests/TestRoom.h"

namespace
{
	IPlatformFile& Files()
	{
		return FPlatformFileManager::Get().GetPlatformFile();
	}

	// The fresh file a save is written into before it takes the place of the old one.
	FString NextFile()
	{
		return FPaths::Combine(USaveGameSubsystem::GetSaveFolder(), TEXT("Run.fasave.next"));
	}

	// Empties the tests' own save folder before a room opens, whatever the last test left in
	// it, so every test starts as on a first launch. This doesn't ask the save subsystem, so a
	// save it refuses to open (one from a newer branch, say) can't stop the tests for good.
	bool EmptyTestSaveFolder(FAutomationTestBase& Test)
	{
		const FString Folder = USaveGameSubsystem::GetSaveFolder();
		if (!Test.TestTrue(FString::Printf(TEXT("The save folder is the tests' own (%s)"), *Folder), Folder.EndsWith(TEXT("FeloniousTests"))))
		{
			return false;
		}
		TArray<FString> Left;
		Files().FindFilesRecursively(Left, *Folder, nullptr);
		for (const FString& File : Left)
		{
			Files().DeleteFile(*File);
		}
		Files().DeleteDirectory(*NextFile()); // see FBlockedFreshFile
		return true;
	}

	// While it exists, the save's fresh file can't be written: a folder has its name. This is
	// what a full disk or a file held by another program does to the game, made to order.
	class FBlockedFreshFile
	{
	public:
		FBlockedFreshFile()
		{
			Files().CreateDirectory(*NextFile());
		}
		~FBlockedFreshFile()
		{
			Files().DeleteDirectory(*NextFile());
		}
		FBlockedFreshFile(const FBlockedFreshFile&) = delete;
		FBlockedFreshFile& operator=(const FBlockedFreshFile&) = delete;
	};

	bool SamePlant(const FPlantLook& A, const FPlantLook& B)
	{
		return A.bHasPlant == B.bHasPlant && A.Stage == B.Stage && A.HeightCm == B.HeightCm && A.BudFill == B.BudFill && A.WaterLevel == B.WaterLevel;
	}

	// The room's save, once it is certain that it is the tests' own and can be written.
	USaveGameSubsystem* OpenTestSave(FAutomationTestBase& Test, const SimTests::FRoom& Room)
	{
		USaveGameSubsystem* Save = USaveGameSubsystem::Get(Room.Pot);
		const bool bReady = Test.TestTrue(TEXT("The room has a save, and it can be written"), Save != nullptr && Save->CanSave())
			&& Test.TestTrue(FString::Printf(TEXT("The open save is the tests' own (%s)"), *Save->GetOpenFolder()), Save->GetOpenFolder() == USaveGameSubsystem::GetSaveFolder());
		return bReady ? Save : nullptr;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSaveOnlyOpenedTest, "FeloniousActivity.Save.A game that was only opened and closed leaves nothing to continue",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSaveOnlyOpenedTest::RunTest(const FString& Parameters)
{
	SimTests::FPlantTables Tables;
	if (!Tables.Read(*this) || !EmptyTestSaveFolder(*this))
	{
		return false;
	}

	// The first launch: the game opens its save, nobody starts a run, and the game closes.
	{
		SimTests::FRoom FirstLaunch;
		if (!FirstLaunch.Open(*this, Tables, TEXT("ShortNotice"), false))
		{
			return false;
		}
		USaveGameSubsystem* Save = OpenTestSave(*this, FirstLaunch);
		if (Save == nullptr)
		{
			return false;
		}
		TestTrue(TEXT("A first launch has nothing to continue"), !Save->HasLoadedSave());
	}

	// The second launch finds the files the first one left. They hold no run.
	{
		SimTests::FRoom SecondLaunch;
		if (!SecondLaunch.Open(*this, Tables, TEXT("ShortNotice"), false))
		{
			return false;
		}
		USaveGameSubsystem* Save = OpenTestSave(*this, SecondLaunch);
		if (Save == nullptr)
		{
			return false;
		}
		TestTrue(TEXT("Nobody started a run, so there is still nothing to continue"), !Save->HasLoadedSave());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSaveRunStartedNowTest, "FeloniousActivity.Save.A run started since the game opened can be continued",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSaveRunStartedNowTest::RunTest(const FString& Parameters)
{
	SimTests::FPlantTables Tables;
	if (!Tables.Read(*this) || !EmptyTestSaveFolder(*this))
	{
		return false;
	}

	{
		SimTests::FRoom Room;
		if (!Room.Open(*this, Tables, TEXT("ShortNotice"), false))
		{
			return false;
		}
		USaveGameSubsystem* Save = OpenTestSave(*this, Room);
		if (Save == nullptr)
		{
			return false;
		}
		TestTrue(TEXT("Before the run starts there is nothing to continue"), !Save->HasLoadedSave());

		// New run: a pot that saves, looked after for a few hours. The game hasn't closed since.
		UPlantGrowthComponent* Pot = Room.AddPot(*this, Tables, TEXT("ShortNotice"), true);
		if (Pot == nullptr)
		{
			return false;
		}
		SimTests::FRoom::HangLamp(*Pot);
		SimTests::FRoom::LookAfter(*Pot, 5);
		TestTrue(TEXT("Back on the title, the run that was just played can be continued"), Save->HasLoadedSave());

		TestTrue(TEXT("The save can be deleted for a new run"), Save->DeleteSave());
		TestTrue(TEXT("And then there is nothing to continue again"), !Save->HasLoadedSave());
	}

	// The game closes before the new run starts. The next launch finds the emptied save.
	{
		SimTests::FRoom NextLaunch;
		if (!NextLaunch.Open(*this, Tables, TEXT("ShortNotice"), false))
		{
			return false;
		}
		USaveGameSubsystem* Save = OpenTestSave(*this, NextLaunch);
		if (Save == nullptr)
		{
			return false;
		}
		TestTrue(TEXT("The deleted run left nothing to continue after a restart either"), !Save->HasLoadedSave());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSaveDeleteHalfWorkedTest, "FeloniousActivity.Save.After a delete that could not finish the save still reads back what is saved next",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSaveDeleteHalfWorkedTest::RunTest(const FString& Parameters)
{
	SimTests::FPlantTables Tables;
	if (!Tables.Read(*this) || !EmptyTestSaveFolder(*this))
	{
		return false;
	}

	SimTests::FRoom Room;
	if (!Room.Open(*this, Tables, TEXT("ShortNotice"), false))
	{
		return false;
	}
	USaveGameSubsystem* Save = OpenTestSave(*this, Room);
	UPlantGrowthComponent* OldPot = Save ? Room.AddPot(*this, Tables, TEXT("ShortNotice"), true) : nullptr;
	if (OldPot == nullptr)
	{
		return false;
	}
	SimTests::FRoom::HangLamp(*OldPot);
	SimTests::FRoom::LookAfter(*OldPot, 50);

	// New run, at a bad moment: the old files go, but the fresh one can't be written.
	{
		FBlockedFreshFile Blocked;
		TestTrue(TEXT("The delete says it could not finish"), !Save->DeleteSave());
		TestTrue(TEXT("The game says the save is in trouble"), !Save->GetProblemRow().IsNone());
	}

	// The disk works again, and the new run is played in the same launch.
	UPlantGrowthComponent* NewPot = Room.AddPot(*this, Tables, TEXT("ShortNotice"), true);
	if (NewPot == nullptr)
	{
		return false;
	}
	TestTrue(TEXT("The old plant is gone: the new run starts from a seed"), NewPot->GetLook().HeightCm < OldPot->GetLook().HeightCm);
	SimTests::FRoom::HangLamp(*NewPot);
	SimTests::FRoom::LookAfter(*NewPot, 50);
	TestTrue(TEXT("Saving works again, and the trouble line clears"), Save->CanSave() && Save->GetProblemRow().IsNone());

	// The level opens again without the game closing: a pot that has only the save to go on.
	const UPlantGrowthComponent* Reloaded = Room.AddPot(*this, Tables, TEXT("ShortNotice"), true);
	if (Reloaded == nullptr)
	{
		return false;
	}
	TestTrue(TEXT("The new run's plant comes back as it was left, not as a seed"), SamePlant(Reloaded->GetLook(), NewPot->GetLook()));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSaveJournalAloneTest, "FeloniousActivity.Save.A game that never closed comes back from its journal",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSaveJournalAloneTest::RunTest(const FString& Parameters)
{
	SimTests::FPlantTables Tables;
	if (!Tables.Read(*this) || !EmptyTestSaveFolder(*this))
	{
		return false;
	}

	// This room is still open when the next one reads the save, as after a crash or a power
	// cut: nothing was tidied into the main file, so its hours are in the journal and nowhere else.
	SimTests::FRoom Crashed;
	if (!Crashed.Open(*this, Tables, TEXT("ShortNotice"), true) || OpenTestSave(*this, Crashed) == nullptr)
	{
		return false;
	}
	SimTests::FRoom::HangLamp(*Crashed.Pot);
	SimTests::FRoom::LookAfter(*Crashed.Pot, 50);
	const FPlantLook Left = Crashed.Pot->GetLook();
	TestTrue(TEXT("The plant grew before the crash"), Left.bHasPlant && Left.HeightCm > 1.f);

	SimTests::FRoom NextLaunch;
	if (!NextLaunch.Open(*this, Tables, TEXT("ShortNotice"), true))
	{
		return false;
	}
	TestTrue(TEXT("The plant comes back from the journal alone"), SamePlant(NextLaunch.Pot->GetLook(), Left));
	return true;
}
