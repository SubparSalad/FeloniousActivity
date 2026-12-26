// Puts the night sky over the level and checks it builds. With -SkyShots it also saves pictures in
// Saved/Screenshots/Sky. Run it in the game, without a window (from the repository):
//   ~/UnrealEngine/5.9/Engine/Binaries/Linux/UnrealEditor-Cmd $PWD/FeloniousActivity.uproject /Game/FeloniousActivity/Maps/L_Studio -game -RenderOffscreen -nosound -unattended -ResX=1920 -ResY=1080 -ForceRes -SkyShots -ExecCmds="Automation RunTests FeloniousActivity.Sky;Quit"

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "World/NightSky.h"

namespace SkyPictures
{
	struct FView
	{
		const TCHAR* Name;
		float Hour;
		float Yaw; // south is 90
		float Pitch;
		float FieldOfView;
		const TCHAR* Reveal; // a figure to show, or nothing
	};

	constexpr FView Views[] = {
		{ TEXT("01-south"), 0.f, 90.f, 28.f, 90.f, nullptr },
		{ TEXT("02-west"), 0.f, 180.f, 25.f, 90.f, nullptr },
		{ TEXT("03-north"), 0.f, -90.f, 28.f, 90.f, nullptr },
		{ TEXT("04-east-moon"), 0.f, 18.f, 18.f, 75.f, nullptr },
		{ TEXT("05-overhead"), 0.f, 90.f, 89.f, 100.f, nullptr },
		{ TEXT("06-finger-hidden"), 0.f, 123.f, 32.f, 55.f, nullptr },
		{ TEXT("07-finger-shown"), 0.f, 123.f, 32.f, 55.f, TEXT("Impudicus") },
		{ TEXT("08-doughnut"), 0.f, 164.f, 52.f, 55.f, TEXT("TorusVigilum") },
		{ TEXT("09-four-twenty-leaf"), 4.f + 20.5f / 60.f, 125.f, 27.f, 55.f, nullptr },
	};
}

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FSkyPictureViews, FAutomationTestBase*, Test, int32, Next);

bool FSkyPictureViews::Update()
{
	UWorld* World = nullptr;
	for (const FWorldContext& Context : GEngine->GetWorldContexts())
	{
		if (Context.WorldType == EWorldType::Game || Context.WorldType == EWorldType::PIE)
		{
			World = Context.World();
		}
	}
	APlayerController* Controller = World ? World->GetFirstPlayerController() : nullptr;
	if (!Controller)
	{
		Test->AddError(TEXT("there is no player: run it with -game on a level"));
		return true;
	}
	ANightSky* Sky = nullptr;
	for (TActorIterator<ANightSky> It(World); It; ++It)
	{
		Sky = *It;
	}
	if (!Sky)
	{
		Sky = World->SpawnActor<ANightSky>();
		StartTime = FPlatformTime::Seconds();
		return false;
	}
	// The game gets time to start, then each view gets time to settle before its picture:
	// the odd steps point the camera, the even steps save what it sees.
	const double Waited = FPlatformTime::Seconds() - StartTime;
	if (Waited < (Next == 0 ? 6.0 : Next % 2 == 0 ? 0.5 : 2.5))
	{
		return false;
	}
	const int32 Index = Next / 2;
	if (Index == UE_ARRAY_COUNT(SkyPictures::Views))
	{
		return true;
	}
	const SkyPictures::FView& View = SkyPictures::Views[Index];
	if (Next % 2 == 0)
	{
		ACameraActor* Camera = Cast<ACameraActor>(Controller->GetViewTarget());
		if (!Camera)
		{
			// Well above the room, so nothing stands in the way.
			Camera = World->SpawnActor<ACameraActor>(FVector(0, 0, 3000), FRotator::ZeroRotator);
			Camera->GetCameraComponent()->bConstrainAspectRatio = false;
			Controller->SetViewTarget(Camera);
		}
		Camera->SetActorRotation(FRotator(View.Pitch, View.Yaw, 0.f));
		Camera->GetCameraComponent()->SetFieldOfView(View.FieldOfView);
		Sky->SetClock(View.Hour);
		Sky->Reveal(View.Reveal ? FName(View.Reveal) : FName(TEXT("Off")));
	}
	else if (FParse::Param(FCommandLine::Get(), TEXT("SkyShots")))
	{
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Screenshots/Sky") / FString(View.Name) + TEXT(".png"), false, false);
	}
	++Next;
	StartTime = FPlatformTime::Seconds();
	return false;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSkyPicturesTest, "FeloniousActivity.Sky.Pictures",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FSkyPicturesTest::RunTest(const FString&)
{
	ADD_LATENT_AUTOMATION_COMMAND(FSkyPictureViews(this, 0));
	return true;
}
#endif
