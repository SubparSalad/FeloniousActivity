// Puts the sky over the level and checks it builds. With -SkyShots it also saves pictures in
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
#include "Sky/SkyModel.h"
#include "UnrealClient.h"
#include "World/NightSky.h"

namespace SkyPictures
{
	// The sort of sky a picture wants: a seed is searched for that gives it.
	enum class EWant { Fair, Overcast, Storm, Rain, Fog };

	struct FView
	{
		const TCHAR* Name;
		int32 Minute; // of the first day
		EWant Want;
		float Yaw; // south is 90
		float Pitch;
		float FieldOfView;
		const TCHAR* Reveal; // a figure to show, or nothing
		const TCHAR* Sight = nullptr; // a rare sight to put up
	};

	constexpr FView Views[] = {
		{ TEXT("01-dawn"), 5 * 60 + 45, EWant::Fair, -25.f, 18.f, 95.f, nullptr },
		{ TEXT("02-morning"), 8 * 60 + 30, EWant::Fair, 10.f, 30.f, 95.f, nullptr },
		{ TEXT("03-noon"), 13 * 60, EWant::Fair, 90.f, 45.f, 100.f, nullptr },
		{ TEXT("04-evening"), 19 * 60 + 15, EWant::Fair, 195.f, 16.f, 95.f, nullptr },
		{ TEXT("05-dusk"), 20 * 60 + 25, EWant::Fair, 205.f, 18.f, 95.f, nullptr },
		{ TEXT("06-midnight"), 0, EWant::Fair, 90.f, 30.f, 90.f, nullptr },
		{ TEXT("07-overcast-noon"), 13 * 60, EWant::Overcast, 90.f, 35.f, 95.f, nullptr },
		{ TEXT("08-storm-dusk"), 19 * 60, EWant::Storm, 190.f, 20.f, 95.f, nullptr },
		{ TEXT("09-four-twenty"), 4 * 60 + 20, EWant::Fair, 35.f, 27.f, 55.f, TEXT("HerbaFelix") },
		{ TEXT("10-rain"), 16 * 60, EWant::Rain, 90.f, 14.f, 80.f, nullptr },
		{ TEXT("11-rain-at-night"), 23 * 60, EWant::Rain, 90.f, 14.f, 80.f, nullptr },
		{ TEXT("12-foggy-morning"), 7 * 60, EWant::Fog, 0.f, 16.f, 90.f, nullptr },
		{ TEXT("13-aurora"), 0, EWant::Fair, -90.f, 20.f, 95.f, nullptr, TEXT("Aurora") },
		{ TEXT("14-comet"), 0, EWant::Fair, -145.f, 26.f, 60.f, nullptr, TEXT("Comet") },
		{ TEXT("15-rainbow"), 17 * 60, EWant::Fair, 10.f, 18.f, 100.f, nullptr, TEXT("Rainbow") },
	};

	int64 SeedFor(const FView& View)
	{
		for (int64 Seed = 1; Seed < 5000; ++Seed)
		{
			const SkySim::FWeather Weather = SkySim::Weather(View.Minute, static_cast<uint64>(Seed));
			const bool bFits = View.Want == EWant::Rain ? Weather.Rain > 0.6 && Weather.Storm < 0.1 && Weather.Fog < 0.4
				: View.Want == EWant::Fog ? Weather.Fog > 0.6
				: View.Want == EWant::Storm ? Weather.Storm > 0.9
				: View.Want == EWant::Overcast ? Weather.Cloud > 0.9 && Weather.Storm < 0.1
				: Weather.Cloud > 0.3 && Weather.Cloud < 0.5 && Weather.Fog < 0.05;
			if (bFits)
			{
				return Seed;
			}
		}
		return 0;
	}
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
		Sky->SetMoment(View.Minute, SkyPictures::SeedFor(View));
		Sky->Reveal(View.Reveal ? FName(View.Reveal) : FName(TEXT("Off")));
		Sky->ShowSight(View.Sight ? FName(View.Sight) : FName(TEXT("Off")));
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
