// The settings as the game keeps them: read from the project's own tables, written to a file of their own, handed to
// Unreal's window settings, and read back at the next start. The rules themselves have tests that need no Unreal
// (bash Tools/test-sim.sh).
//
// The file is Saved/SaveGames/SettingsUnitTests.sav, never the one you play with, and a stand-in takes the window
// settings, so your own window stays as it is.

#include "UI/PlayerSettings.h"

#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "GameFramework/GameUserSettings.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "Tests/TestRoom.h"
#include "UI/SettingsRows.h"

namespace
{
	// One PC with the game on it, started as often as a test likes.
	struct FSettingsPc
	{
		const TCHAR* const Slot = TEXT("SettingsUnitTests");
		TStrongObjectPtr<UDataTable> Rows;
		TStrongObjectPtr<UDataTable> Options;
		TStrongObjectPtr<UGameUserSettings> Window;
		TStrongObjectPtr<UGameInstance> Game;
		TStrongObjectPtr<UPlayerSettings> Mine;

		bool Read(FAutomationTestBase& Test)
		{
			Rows = SimTests::ReadTable(Test, TEXT("UI/DT_Settings.csv"), FSettingRow::StaticStruct());
			Options = SimTests::ReadTable(Test, TEXT("UI/DT_SettingOptions.csv"), FSettingOptionRow::StaticStruct());
			Window.Reset(NewObject<UGameUserSettings>());
			UGameplayStatics::DeleteGameInSlot(Slot, 0);
			return Rows.IsValid() && Options.IsValid();
		}

		/** Closes the game if it runs, which writes what isn't written yet, and starts it. */
		UPlayerSettings& Start(int32 DemoVersion = 1)
		{
			Close();
			Game.Reset(NewObject<UGameInstance>(GEngine));
			Mine.Reset(NewObject<UPlayerSettings>(Game.Get()));
			Mine->Open(Rows.Get(), Options.Get(), DemoVersion, Slot, Window.Get());
			return *Mine;
		}

		void Close()
		{
			if (Mine)
			{
				Mine->Deinitialize();
				Mine.Reset();
			}
		}

		~FSettingsPc()
		{
			Close();
			UGameplayStatics::DeleteGameInSlot(Slot, 0);
			UGameplayStatics::DeleteGameInSlot(FString(Slot) + TEXT("-damaged"), 0);
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlayerSettingsKeptTest, "FeloniousActivity.PlayerSettings.Kept over a restart",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPlayerSettingsKeptTest::RunTest(const FString&)
{
	FSettingsPc Pc;
	if (!Pc.Read(*this))
	{
		return false;
	}
	UPlayerSettings& First = Pc.Start();
	TestEqual(TEXT("every setting of version one is there"), First.RowsOf(SettingsSim::ETab::Controls).Num() + First.RowsOf(SettingsSim::ETab::Sound).Num()
		+ First.RowsOf(SettingsSim::ETab::Display).Num() + First.RowsOf(SettingsSim::ETab::Captions).Num(), 21);
	for (const FName Row : First.NotHandled())
	{
		AddError(FString::Printf(TEXT("nothing in the game follows %s"), *Row.ToString()));
	}
	TestEqual(TEXT("a new player's text is Normal"), First.ValueText(TEXT("TextSize")).ToString(), FString(TEXT("Normal")));
	TestTrue(TEXT("the first start hands Unreal the table's window"), Pc.Window->GetFullscreenMode() == EWindowMode::WindowedFullscreen);
	TestEqual(TEXT("and its frame limit"), Pc.Window->GetFrameRateLimit(), 60.f);
	TestTrue(TEXT("and its screen refresh"), Pc.Window->IsVSyncEnabled());

	int32 Told = 0;
	First.OnChanged.AddLambda([&Told] { ++Told; });
	TestTrue(TEXT("a choice goes to the next answer"), First.Nudge(TEXT("TextSize"), 1));
	TestTrue(TEXT("a slider takes a value"), First.Change(TEXT("FieldOfView"), TEXT("104")));
	TestTrue(TEXT("a switch turns"), First.Nudge(TEXT("InvertLook"), 1));
	TestTrue(TEXT("Unreal's own settings too"), First.Change(TEXT("FrameLimit"), TEXT("120")));
	TestTrue(TEXT("and the render scale"), First.Change(TEXT("RenderScale"), TEXT("70")));
	TestEqual(TEXT("everybody is told each time"), Told, 5);
	TestEqual(TEXT("the slider stands on a step"), First.FieldOfView(), 105.f);
	TestEqual(TEXT("larger text"), First.TextScale(), 1.3f, 0.001f);
	TestEqual(TEXT("up is down"), First.LookScale().Y, -1.0);
	TestFalse(TEXT("a value that isn't an answer is refused"), First.Change(TEXT("TextSize"), TEXT("131")));
	for (int32 Time = 0; Time < 3; ++Time)
	{
		First.CountUse(TEXT("Open"));
	}

	UPlayerSettings& Second = Pc.Start();
	TestEqual(TEXT("the text is as it was after a restart"), Second.ValueOf(TEXT("TextSize")), FString(TEXT("130")));
	TestEqual(TEXT("so is the view"), Second.FieldOfView(), 105.f);
	TestEqual(TEXT("and the mouse"), Second.LookScale().Y, -1.0);
	TestEqual(TEXT("and what Unreal keeps"), Second.ValueOf(TEXT("FrameLimit")), FString(TEXT("120")));
	TestEqual(TEXT("and the render scale"), Second.ValueOf(TEXT("RenderScale")), FString(TEXT("70")));
	Second.Change(TEXT("InteractionHints"), TEXT("FirstTime"));
	TestFalse(TEXT("an action done three times has lost its hint"), Second.ShowsHint(TEXT("Open")));
	TestTrue(TEXT("one that wasn't has not"), Second.ShowsHint(TEXT("Close")));

	// A file nobody can read is no reason to stop: the settings start afresh.
	AddExpectedMessage(TEXT("SettingsUnitTests.sav could not be read"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 0);
	Pc.Close();
	TArray<uint8> Whole;
	UGameplayStatics::LoadDataFromSlot(Whole, Pc.Slot, 0);
	const TArray<uint8> Broken[] = { { 1, 2, 3 }, TArray<uint8>(Whole.GetData(), Whole.Num() / 2) };
	for (const TArray<uint8>& Bytes : Broken)
	{
		Pc.Close();
		UGameplayStatics::SaveDataToSlot(Bytes, Pc.Slot, 0);
		UPlayerSettings& Again = Pc.Start();
		TestEqual(FString::Printf(TEXT("the text is a size there is after a file of %d bytes"), Bytes.Num()),
			Again.ValueOf(TEXT("TextSize")), FString(TEXT("100")));
		TestTrue(TEXT("the broken file is kept"), UGameplayStatics::DoesSaveGameExist(FString(Pc.Slot) + TEXT("-damaged"), 0));
		TestEqual(TEXT("the window settings, which Unreal keeps, are still there"), Again.ValueOf(TEXT("FrameLimit")), FString(TEXT("120")));
		TestTrue(TEXT("and can be changed"), Again.Change(TEXT("TextSize"), TEXT("160")));
		TestEqual(TEXT("for good"), Pc.Start().ValueOf(TEXT("TextSize")), FString(TEXT("160")));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlayerSettingsWindowTest, "FeloniousActivity.PlayerSettings.Keep or change back",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPlayerSettingsWindowTest::RunTest(const FString&)
{
	FSettingsPc Pc;
	if (!Pc.Read(*this))
	{
		return false;
	}
	UPlayerSettings& Mine = Pc.Start();
	TestFalse(TEXT("Borderless has the screen's own resolution"), Mine.IsEnabled(TEXT("Resolution")));
	TestTrue(TEXT("the window can change"), Mine.Change(TEXT("WindowMode"), TEXT("Windowed")));
	TestTrue(TEXT("Unreal has it at once"), Pc.Window->GetFullscreenMode() == EWindowMode::Windowed);
	TestTrue(TEXT("and the player is asked"), Mine.IsAsking());
	TestTrue(TEXT("with ten seconds to say"), Mine.SecondsToAnswer() >= 9 && Mine.SecondsToAnswer() <= 10);
	Mine.TickQuestion();
	TestTrue(TEXT("time still left"), Mine.IsAsking());
	Mine.Undo();
	TestTrue(TEXT("Change back does"), Pc.Window->GetFullscreenMode() == EWindowMode::WindowedFullscreen);
	TestFalse(TEXT("and the question is gone"), Mine.IsAsking());

	Mine.Change(TEXT("WindowMode"), TEXT("Windowed"));
	Mine.Keep();
	TestTrue(TEXT("Keep them keeps it"), Pc.Window->GetFullscreenMode() == EWindowMode::Windowed && !Mine.IsAsking());
	TestTrue(TEXT("a size of its own"), Mine.Change(TEXT("Resolution"), TEXT("1280x720")));
	TestTrue(TEXT("reaches Unreal"), Pc.Window->GetScreenResolution() == FIntPoint(1280, 720));
	Mine.Keep();
	// The player drags the window's edge, which Unreal writes into the same settings. Nothing else may put it back.
	Pc.Window->SetScreenResolution(FIntPoint(1111, 777));
	Mine.Change(TEXT("MasterVolume"), TEXT("40"));
	Mine.Change(TEXT("RenderScale"), TEXT("80"));
	TestTrue(TEXT("a window dragged to a new size stays so"), Pc.Window->GetScreenResolution() == FIntPoint(1111, 777));
	Mine.Change(TEXT("Resolution"), TEXT("1600x900"));
	Mine.Undo();
	TestTrue(TEXT("and Change back goes back to it"), Pc.Window->GetScreenResolution() == FIntPoint(1111, 777));
	Mine.Change(TEXT("Resolution"), TEXT("1280x720"));
	Mine.Keep();
	TestEqual(TEXT("and reads the same after a restart"), Pc.Start().ValueOf(TEXT("Resolution")), FString(TEXT("1280x720")));

	Pc.Mine->ResetTab(SettingsSim::ETab::Display);
	TestTrue(TEXT("Defaults goes back to Borderless without asking"),
		Pc.Window->GetFullscreenMode() == EWindowMode::WindowedFullscreen && !Pc.Mine->IsAsking());
	return true;
}
