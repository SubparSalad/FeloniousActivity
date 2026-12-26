// Checks that the level's lights follow the sky, and takes pictures of the room and the street at chosen
// hours to judge the light by. Run it in the game, without a window (from the repository):
//   ~/UnrealEngine/5.9/Engine/Binaries/Linux/UnrealEditor-Cmd $PWD/FeloniousActivity.uproject /Game/FeloniousActivity/Maps/L_Studio -game -RenderOffscreen -nosound -unattended -ResX=1280 -ResY=720 -ForceRes -LightShots=after -ExecCmds="Automation RunTests FeloniousActivity.Lighting;Quit"
// The pictures land in Saved/Screenshots/Light, their names starting with the word after -LightShots=.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/LightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/RectLight.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/Engine.h"
#include "Engine/Light.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Interact/LightToggle.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "Sky/SkyModel.h"
#include "UnrealClient.h"
#include "World/NightSky.h"

namespace LightPictures
{
	struct FView
	{
		const TCHAR* Name;
		int32 Minute; // of the first day
		bool bCeiling;
		bool bGrowLamp;
		FVector Eye;
		FVector At;
		float FieldOfView;
	};

	constexpr int32 Night = 23 * 60;

	const FView Views[] = {
		{ TEXT("01-whole-room"), Night, true, true, { -285, -235, 190 }, { 100, 90, 80 }, 95 },
		{ TEXT("02-front-door"), Night, true, true, { 60, 60, 160 }, { -190, -250, 110 }, 90 },
		{ TEXT("03-closet"), Night, true, true, { 10, 140, 150 }, { 265, 175, 85 }, 80 },
		{ TEXT("04-bed-and-window"), Night, true, true, { 60, -80, 165 }, { -180, 250, 90 }, 90 },
		{ TEXT("05-table"), Night, true, true, { -90, -70, 170 }, { 50, 50, 75 }, 75 },
		{ TEXT("06-kitchen"), Night, true, true, { -60, 60, 165 }, { 270, -100, 95 }, 85 },
		{ TEXT("07-closet-only"), Night, false, true, { -285, -235, 190 }, { 100, 90, 80 }, 95 },
		{ TEXT("08-all-off"), Night, false, false, { -285, -235, 190 }, { 100, 90, 80 }, 95 },
		{ TEXT("09-noon"), 13 * 60, false, true, { -285, -235, 190 }, { 100, 90, 80 }, 95 },
		{ TEXT("10-evening"), 19 * 60 + 15, true, true, { -285, -235, 190 }, { 100, 90, 80 }, 95 },
		{ TEXT("11-street-night"), Night, true, true, { -1500, 900, -830 }, { 1500, 1300, -750 }, 95 },
		{ TEXT("12-window-from-street"), Night, true, true, { 250, 1650, -840 }, { -100, 260, 0 }, 80 },
		{ TEXT("13-street-noon"), 13 * 60, true, true, { -1500, 900, -830 }, { 1500, 1300, -750 }, 95 },
		{ TEXT("14-street-dawn"), 6 * 60 + 15, true, true, { -1500, 900, -830 }, { 1500, 1300, -750 }, 95 },
		{ TEXT("15-under-the-door"), Night, false, false, { -150, -100, 110 }, { -205, -250, 20 }, 70 },
		{ TEXT("16-out-the-window"), Night, false, false, { -100, 200, 165 }, { -100, 900, -150 }, 90 },
	};

	// A sky with some cloud and no fog or rain, the same every run.
	int64 FairSeed(int32 Minute)
	{
		for (int64 Seed = 1; Seed < 5000; ++Seed)
		{
			const SkySim::FWeather Weather = SkySim::Weather(Minute, static_cast<uint64>(Seed));
			if (Weather.Cloud > 0.3 && Weather.Cloud < 0.5 && Weather.Fog < 0.05 && Weather.Rain <= 0.0)
			{
				return Seed;
			}
		}
		return 0;
	}

	void SetSwitch(UWorld* World, FName Name, bool bOn)
	{
		for (TActorIterator<ALightToggle> It(World); It; ++It)
		{
			if (It->ActorHasTag(Name) && It->IsOn() != bOn)
			{
				It->Use(It->GetActorLocation());
			}
		}
	}
}

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FLightPictureViews, FAutomationTestBase*, Test, int32, Next);

bool FLightPictureViews::Update()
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
		Test->AddError(TEXT("there is no sky over the level"));
		return true;
	}
	// The game gets time to start and load its textures; then each view gets time to settle before its
	// picture: the even steps set the scene, the odd steps save what the camera sees.
	const double Waited = FPlatformTime::Seconds() - StartTime;
	if (Waited < (Next == 0 ? 20.0 : Next % 2 == 0 ? 0.5 : 4.0))
	{
		return false;
	}
	const int32 Index = Next / 2;
	if (Index == UE_ARRAY_COUNT(LightPictures::Views))
	{
		return true;
	}
	const LightPictures::FView& View = LightPictures::Views[Index];
	if (Next % 2 == 0)
	{
		ACameraActor* Camera = Cast<ACameraActor>(Controller->GetViewTarget());
		if (!Camera)
		{
			Camera = World->SpawnActor<ACameraActor>(View.Eye, FRotator::ZeroRotator);
			Camera->GetCameraComponent()->bConstrainAspectRatio = false;
			Controller->SetViewTarget(Camera);
		}
		Camera->SetActorLocationAndRotation(View.Eye, (View.At - View.Eye).Rotation());
		Camera->GetCameraComponent()->SetFieldOfView(View.FieldOfView);
		Sky->SetMoment(View.Minute, LightPictures::FairSeed(View.Minute));
		LightPictures::SetSwitch(World, TEXT("LightSwitch"), View.bCeiling);
		LightPictures::SetSwitch(World, TEXT("GrowLamp"), View.bGrowLamp);
	}
	else
	{
		FString Word;
		if (FParse::Value(FCommandLine::Get(), TEXT("LightShots="), Word))
		{
			FScreenshotRequest::RequestScreenshot(
				FPaths::ProjectSavedDir() / TEXT("Screenshots/Light") / Word + TEXT("-") + View.Name + TEXT(".png"), false, false);
		}
	}
	++Next;
	StartTime = FPlatformTime::Seconds();
	return false;
}

namespace LightPictures
{
	struct FSeen
	{
		float Sun = 0.f;
		float Window = 0.f;
		int32 LampsLit = 0;
		int32 Lamps = 0;
		int32 PanesLit = 0;
		int32 Panes = 0;
	};

	FSeen Look(UWorld* World)
	{
		FSeen Seen;
		for (TActorIterator<ADirectionalLight> It(World); It; ++It)
		{
			Seen.Sun = It->GetLightComponent()->IsVisible() ? It->GetLightComponent()->Intensity : 0.f;
		}
		for (TActorIterator<ALight> It(World); It; ++It)
		{
			if (It->ActorHasTag(TEXT("Window_Light")))
			{
				Seen.Window = It->GetLightComponent()->Intensity;
			}
			if (It->ActorHasTag(TEXT("StreetLamp")))
			{
				++Seen.Lamps;
				Seen.LampsLit += It->GetLightComponent()->IsVisible() ? 1 : 0;
			}
		}
		for (TActorIterator<AStaticMeshActor> It(World); It; ++It)
		{
			if (It->ActorHasTag(TEXT("NightWindow")))
			{
				++Seen.Panes;
				const UStaticMeshComponent* Mesh = It->GetStaticMeshComponent();
				for (const UMaterialInterface* Material : Mesh->OverrideMaterials)
				{
					if (Material)
					{
						++Seen.PanesLit;
						break;
					}
				}
			}
		}
		return Seen;
	}
}

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FLightDayAndNight, FAutomationTestBase*, Test, double, From);

bool FLightDayAndNight::Update()
{
	if (FPlatformTime::Seconds() - From < 3.0)
	{
		return false;
	}
	UWorld* World = nullptr;
	for (const FWorldContext& Context : GEngine->GetWorldContexts())
	{
		if (Context.WorldType == EWorldType::Game || Context.WorldType == EWorldType::PIE)
		{
			World = Context.World();
		}
	}
	ANightSky* Sky = nullptr;
	for (TActorIterator<ANightSky> It(World); It; ++It)
	{
		Sky = *It;
	}
	if (!Sky)
	{
		Test->AddError(TEXT("there is no sky: run it with -game on L_Studio"));
		return true;
	}
	LightPictures::SetSwitch(World, TEXT("LightSwitch"), false);

	Sky->SetMoment(13 * 60, LightPictures::FairSeed(13 * 60));
	const LightPictures::FSeen Noon = LightPictures::Look(World);
	Sky->SetMoment(23 * 60, LightPictures::FairSeed(23 * 60));
	const LightPictures::FSeen Night = LightPictures::Look(World);

	Test->TestTrue(TEXT("the sun is up at noon"), Noon.Sun > 10.f);
	Test->TestTrue(TEXT("at night there is at most moonlight"), Night.Sun < 1.f);
	Test->TestTrue(TEXT("the window lets in far more light at noon than at night"), Noon.Window > 3.f * Night.Window && Night.Window > 0.f);
	Test->TestTrue(TEXT("the street has lamps"), Night.Lamps > 0);
	Test->TestEqual(TEXT("every street lamp burns at night"), Night.LampsLit, Night.Lamps);
	Test->TestEqual(TEXT("no street lamp burns at noon"), Noon.LampsLit, 0);
	Test->TestTrue(TEXT("some windows across the street are lit at night"), Night.Panes > 0 && Night.PanesLit == Night.Panes);
	Test->TestEqual(TEXT("no window glows at noon"), Noon.PanesLit, 0);
	for (TActorIterator<ALightToggle> It(World); It; ++It)
	{
		if (It->ActorHasTag(TEXT("LightSwitch")))
		{
			Test->TestFalse(TEXT("the hour leaves the player's switch off"), It->IsOn());
			Test->TestFalse(TEXT("and its bulb dark"), It->Lights[0]->GetLightComponent()->IsVisible());
		}
	}
	LightPictures::SetSwitch(World, TEXT("LightSwitch"), true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLightDayAndNightTest, "FeloniousActivity.Lighting.DayAndNight",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FLightDayAndNightTest::RunTest(const FString&)
{
	ADD_LATENT_AUTOMATION_COMMAND(FLightDayAndNight(this, FPlatformTime::Seconds()));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLightPicturesTest, "FeloniousActivity.Lighting.Pictures",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FLightPicturesTest::RunTest(const FString&)
{
	ADD_LATENT_AUTOMATION_COMMAND(FLightPictureViews(this, 0));
	return true;
}
#endif
