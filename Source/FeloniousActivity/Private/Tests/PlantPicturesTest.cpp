// Grows the closet's plant from seed to ripe in a few seconds, checks that it is drawn as tall as it has grown,
// and takes a close picture at each step. Run it in the game, without a window (from the repository):
//   ~/UnrealEngine/5.9/Engine/Binaries/Linux/UnrealEditor-Cmd $PWD/FeloniousActivity.uproject /Game/FeloniousActivity/Maps/L_Studio -game -RenderOffscreen -nosound -unattended -ExecCmds="Automation RunTests FeloniousActivity.Plant;Quit"
// The pictures go to Saved/Screenshots/Plant.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Growing/PlantGrowthComponent.h"
#include "Interact/LightToggle.h"
#include "Interact/PottedPlant.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

namespace PlantPictures
{
	struct FState
	{
		int32 Step = 0;
		double Since = 0.0;
		bool bPosed = false;
		float LastHeight = 0.f;
		TWeakObjectPtr<ACameraActor> Camera;
	};

	struct FSnapshot
	{
		const TCHAR* Name;
		EPlantStage Stage;
		float MinSize; // the share of a full plant to grow to, at least
		bool bThirsty;
		int32 Hour = 23; // the sky's hour for the picture: the level's lights follow it
		bool bRoom = false; // seen from the room, as a player would, not close up
	};

	const FSnapshot Snapshots[] = {
		{ TEXT("1-seedling"), EPlantStage::Seedling, 0.f, false },
		{ TEXT("2-vegetative"), EPlantStage::Vegetative, 0.f, false },
		{ TEXT("3-vegetative-later"), EPlantStage::Vegetative, 0.17f, false },
		{ TEXT("4-flowering"), EPlantStage::Flowering, 0.f, false },
		{ TEXT("5-flowering-half"), EPlantStage::Flowering, 0.55f, false },
		{ TEXT("6-flowering-late"), EPlantStage::Flowering, 0.9f, false },
		{ TEXT("7-ripe-a-night"), EPlantStage::Ripe, 0.f, false },
		{ TEXT("7-ripe-b-day"), EPlantStage::Ripe, 0.f, false, 13 },
		{ TEXT("7-ripe-c-room-night"), EPlantStage::Ripe, 0.f, false, 23, true },
		{ TEXT("7-ripe-d-room-day"), EPlantStage::Ripe, 0.f, false, 13, true },
		{ TEXT("8-thirsty"), EPlantStage::Ripe, 0.f, true },
	};

	UWorld* World()
	{
		for (const FWorldContext& Context : GEngine->GetWorldContexts())
		{
			if (Context.WorldType == EWorldType::Game || Context.WorldType == EWorldType::PIE)
			{
				return Context.World();
			}
		}
		return nullptr;
	}

	template <class T>
	T* Find(const FName Name)
	{
		for (TActorIterator<T> It(World()); It; ++It)
		{
			if (It->Tags.Contains(Name))
			{
				return *It;
			}
		}
		return nullptr;
	}

	/** Runs the plant forward, an hour at a time, until it looks as the snapshot asks. */
	bool Grow(APottedPlant& Pot, const FSnapshot& Want)
	{
		UPlantGrowthComponent* Growth = Pot.GetGrowth();
		for (int32 Hour = 0; Hour < 24 * 200; ++Hour)
		{
			const FPlantLook Look = Growth->GetLook();
			// A dead plant droops all the way, so it is turned away before the thirsty one is looked for.
			if (Look.Stage == EPlantStage::Dead)
			{
				return false;
			}
			if (Want.bThirsty ? Look.Droop > 0.5f : Look.Stage == Want.Stage && Look.Size >= Want.MinSize)
			{
				return true;
			}
			if (!Want.bThirsty && Look.WaterLevel < 0.45f)
			{
				Growth->AddWater(0.25f);
			}
			Growth->AdvanceGameHours(1);
		}
		return false;
	}
}

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FPlantPictureSteps, FAutomationTestBase*, Test, TSharedRef<PlantPictures::FState>, State);

bool FPlantPictureSteps::Update()
{
	const double Now = FPlatformTime::Seconds();
	if (State->Since == 0.0)
	{
		State->Since = Now;
		return false;
	}
	UWorld* Where = PlantPictures::World();
	APottedPlant* Pot = Where ? PlantPictures::Find<APottedPlant>(TEXT("Pot")) : nullptr;
	APlayerController* Controller = Where ? Where->GetFirstPlayerController() : nullptr;
	if (!Pot || !Controller)
	{
		Test->AddError(TEXT("No pot or player. Run it with -game on L_Studio."));
		return true;
	}
	if (!State->Camera.IsValid())
	{
		if (Now - State->Since < 2.0)
		{
			return false;
		}
		State->Camera = Where->SpawnActor<ACameraActor>();
		State->Camera->GetCameraComponent()->SetFieldOfView(50.f);
		State->Camera->GetCameraComponent()->bConstrainAspectRatio = false;
		Controller->SetViewTarget(State->Camera.Get());
		// The closet open, and the lights as the game starts with them.
		if (AActor* Door = PlantPictures::Find<AActor>(TEXT("Closet_Door")))
		{
			Door->SetActorHiddenInGame(true);
		}
		// A pot with soil and a seed in it.
		for (int32 i = 0; i < 2 && (!Pot->HasSoil() || !Pot->GetGrowth()->GetLook().bHasPlant); ++i)
		{
			Pot->Use(Pot->GetActorLocation());
		}
		State->Since = Now;
		return false;
	}
	if (State->Step >= UE_ARRAY_COUNT(PlantPictures::Snapshots))
	{
		return Now - State->Since > 1.0;
	}

	const PlantPictures::FSnapshot& Want = PlantPictures::Snapshots[State->Step];
	if (!State->bPosed)
	{
		Test->TestTrue(FString::Printf(TEXT("%s: the plant gets there"), Want.Name), PlantPictures::Grow(*Pot, Want));
		const FPlantLook Look = Pot->GetGrowth()->GetLook();
		const UStaticMeshComponent* Plant = Pot->GetPlantMesh();
		const UStaticMesh* Mesh = Plant->GetStaticMesh();
		Test->TestNotNull(FString::Printf(TEXT("%s: there is a plant to see"), Want.Name), Mesh);
		if (Mesh)
		{
			const float Drawn = Mesh->GetBoundingBox().Max.Z * Plant->GetRelativeScale3D().Z;
			Test->AddInfo(FString::Printf(TEXT("%s: grown %.1f cm, drawn %.1f cm, size %.2f, scale %.2f"),
				Want.Name, Look.HeightCm, Drawn, Look.Size, Plant->GetRelativeScale3D().Z));
			if (Want.bThirsty)
			{
				Test->TestTrue(FString::Printf(TEXT("%s: it is drawn drooping"), Want.Name),
					Mesh == Pot->Ripe.Thirsty || Mesh == Pot->Flowering.Thirsty);
			}
			else
			{
				// Drawn as tall as it has grown, within a fifth, and never smaller than the step before.
				Test->TestTrue(FString::Printf(TEXT("%s: drawn about as tall as grown"), Want.Name),
					Drawn >= Look.HeightCm * 0.8f - 1.f && Drawn <= Look.HeightCm * 1.2f + 1.f);
				Test->TestTrue(FString::Printf(TEXT("%s: no shorter than before"), Want.Name), Drawn >= State->LastHeight - 0.1f);
				State->LastHeight = Drawn;
			}
		}
		// Close in on small plants, stand back from big ones.
		const float Tall = FMath::Max(Look.HeightCm, 6.f);
		const FVector Foot = Pot->GetActorLocation() + FVector(0.f, 0.f, Pot->SoilHeightCm);
		const FVector At = Foot + FVector(0.f, 0.f, Tall * 0.45f);
		const FVector From = At + FVector(-1.f, 0.12f, 0.45f).GetSafeNormal() * (26.f + Tall * 1.25f);
		const FVector Eyes(75.f, 140.f, 160.f);
		if (Want.bRoom)
		{
			State->Camera->GetCameraComponent()->SetFieldOfView(70.f);
			State->Camera->SetActorLocationAndRotation(Eyes, (At - Eyes).Rotation());
		}
		else
		{
			State->Camera->GetCameraComponent()->SetFieldOfView(50.f);
			State->Camera->SetActorLocationAndRotation(From, (At - From).Rotation());
		}
		GEngine->Exec(Where, *FString::Printf(TEXT("fa.Sky.Time %d"), Want.Hour));
		State->bPosed = true;
		State->Since = Now;
		return false;
	}
	// Give the picture time to settle, take it, then give it time to be written.
	if (Now - State->Since < 4.0)
	{
		return false;
	}
	FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Screenshots/Plant") / FString(Want.Name) + TEXT(".png"), false, false);
	++State->Step;
	State->bPosed = false;
	State->Since = Now;
	return false;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlantPicturesTest, "FeloniousActivity.Plant.Pictures",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FPlantPicturesTest::RunTest(const FString&)
{
	ADD_LATENT_AUTOMATION_COMMAND(FPlantPictureSteps(this, MakeShared<PlantPictures::FState>()));
	return true;
}

#endif
