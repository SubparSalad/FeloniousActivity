// The Display settings on a real window, which the other tests leave alone: a size that is asked for, an edge that is
// dragged, a question nobody answers, full screen and back, and the same window after a restart.
// `bash Tools/window-test.sh` runs both halves on a screen that doesn't exist, so nothing opens on yours.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/GameUserSettings.h"
#include "TestSave.h"
#include "UI/PlayerSettings.h"
#include "UnrealClient.h"
#include "Widgets/SWindow.h"

namespace WindowTest
{
	const FIntPoint Dragged(1000, 700);

	UPlayerSettings* Mine() { return GEngine->GameViewport ? UPlayerSettings::Get(GEngine->GameViewport->GetWorld()) : nullptr; }
	FIntPoint Drawn() { return GEngine->GameViewport->Viewport->GetSizeXY(); }
	bool IsWindowed() { return GEngine->GameViewport->GetWindow()->GetWindowMode() == EWindowMode::Windowed; }

	struct FStep
	{
		float Wait = 1.f; // seconds to wait before running it
		TFunction<void()> Run;
	};
}

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FWindowSteps, FAutomationTestBase*, Test, TSharedRef<TArray<WindowTest::FStep>>, Steps);

bool FWindowSteps::Update()
{
	if (Steps->IsEmpty())
	{
		return true;
	}
	if (FPlatformTime::Seconds() - StartTime < (*Steps)[0].Wait)
	{
		return false;
	}
	const WindowTest::FStep Step = (*Steps)[0];
	Steps->RemoveAt(0);
	if (!WindowTest::Mine() || !TestSave::IsTheTests(*Test, GEngine->GameViewport->GetWorld())
		|| !Test->TestTrue(TEXT("started with -RealWindow and with a window"), FParse::Param(FCommandLine::Get(), TEXT("RealWindow")) && GEngine->GameViewport->GetWindow().IsValid()))
	{
		return true;
	}
	Step.Run();
	Test->AddInfo(FString::Printf(TEXT("%d steps left: %d x %d, mode %d"), Steps->Num(), WindowTest::Drawn().X, WindowTest::Drawn().Y,
		static_cast<int32>(GEngine->GameViewport->GetWindow()->GetWindowMode())));
	StartTime = FPlatformTime::Seconds();
	return false;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWindowChangeTest, "FeloniousActivity.RealWindow.1 Change",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FWindowChangeTest::RunTest(const FString&)
{
	using WindowTest::Dragged;
	using WindowTest::Drawn;
	using WindowTest::FStep;
	using WindowTest::IsWindowed;
	using WindowTest::Mine;
	const TSharedRef<TArray<FStep>> Steps = MakeShared<TArray<FStep>>();
	const auto Then = [Steps](float Wait, TFunction<void()> Run) { Steps->Add({ Wait, MoveTemp(Run) }); };
	const auto Size = [this](const TCHAR* What, FIntPoint Wanted)
	{
		TestEqual(FString::Printf(TEXT("%s: width"), What), Drawn().X, Wanted.X);
		TestEqual(FString::Printf(TEXT("%s: height"), What), Drawn().Y, Wanted.Y);
	};

	Then(4.f, [this]
	{
		TestEqual(TEXT("the first start is Borderless"), Mine()->ValueOf(TEXT("WindowMode")), FString(TEXT("Borderless")));
		TestFalse(TEXT("and so is the window"), IsWindowed());
		Mine()->Change(TEXT("WindowMode"), TEXT("Windowed"));
		Mine()->Keep();
		TestTrue(TEXT("Resolution has more than one answer"), Mine()->Nudge(TEXT("Resolution"), 1)
			&& Mine()->ValueOf(TEXT("Resolution")) != TEXT("Native"));
		Mine()->Undo();
		Mine()->Change(TEXT("Resolution"), TEXT("1280x720"));
		Mine()->Keep();
	});
	Then(3.f, [this, Size]
	{
		TestTrue(TEXT("it became a window"), IsWindowed());
		Size(TEXT("the size asked for"), FIntPoint(1280, 720));
		GEngine->GameViewport->GetWindow()->Resize(FVector2D(Dragged)); // as dragging its edge does
	});
	Then(3.f, [Size]
	{
		Size(TEXT("dragged"), Dragged);
		Mine()->Change(TEXT("MasterVolume"), TEXT("40"));
		Mine()->Change(TEXT("RenderScale"), TEXT("80"));
	});
	Then(3.f, [this, Size]
	{
		Size(TEXT("after other settings changed"), Dragged);
		TestEqual(TEXT("the frame limit counts"), GEngine->GetMaxFPS(), 60.f);
		Mine()->Change(TEXT("Resolution"), TEXT("1600x900"));
	});
	Then(3.f, [Size] { Size(TEXT("a size on trial"), FIntPoint(1600, 900)); });
	Then(8.f, [this]
	{
		Mine()->TickQuestion(); // the settings screen does this
		TestFalse(TEXT("ten seconds are up"), Mine()->IsAsking());
	});
	Then(3.f, [Size]
	{
		Size(TEXT("nobody said yes, so back to the dragged size"), Dragged);
		Mine()->Change(TEXT("WindowMode"), TEXT("Fullscreen"));
	});
	Then(3.f, [this]
	{
		TestFalse(TEXT("full screen"), IsWindowed());
		Mine()->Undo();
	});
	Then(3.f, [this, Size]
	{
		TestTrue(TEXT("Change back makes it a window again"), IsWindowed());
		Size(TEXT("of the size it had"), Dragged);
	});
	Then(1.f, [] {});
	ADD_LATENT_AUTOMATION_COMMAND(FWindowSteps(this, Steps));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWindowRestartTest, "FeloniousActivity.RealWindow.2 Restart",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FWindowRestartTest::RunTest(const FString&)
{
	using WindowTest::Dragged;
	using WindowTest::Drawn;
	using WindowTest::FStep;
	using WindowTest::IsWindowed;
	using WindowTest::Mine;
	const TSharedRef<TArray<FStep>> Steps = MakeShared<TArray<FStep>>();
	Steps->Add({ 4.f, [this]
	{
		TestTrue(TEXT("still a window after a restart"), IsWindowed());
		TestEqual(TEXT("as wide as it was left"), Drawn().X, Dragged.X);
		TestEqual(TEXT("and as high"), Drawn().Y, Dragged.Y);
		TestEqual(TEXT("the volume stayed too"), Mine()->ValueOf(TEXT("MasterVolume")), FString(TEXT("40")));
		TestEqual(TEXT("and the render scale"), Mine()->ValueOf(TEXT("RenderScale")), FString(TEXT("80")));
		for (int32 Tab = 0; Tab < static_cast<int32>(SettingsSim::ETab::Count); ++Tab)
		{
			Mine()->ResetTab(static_cast<SettingsSim::ETab>(Tab));
		}
	} });
	Steps->Add({ 3.f, [this] { TestFalse(TEXT("Defaults goes back to Borderless"), IsWindowed()); } });
	ADD_LATENT_AUTOMATION_COMMAND(FWindowSteps(this, Steps));
	return true;
}

#endif
