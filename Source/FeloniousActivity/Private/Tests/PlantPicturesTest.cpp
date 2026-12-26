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
#include "Growing/EquipmentRow.h"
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

	/** What happens to the plant once it has grown, before the picture. */
	enum class EThen : uint8 { Nothing, GoThirsty, Water, GoYellow, Burn };

	struct FSnapshot
	{
		const TCHAR* Name;
		EPlantStage Stage;
		float MinSize; // the share of a full plant to grow to, at least
		EThen Then = EThen::Nothing;
		bool bFresh = false; // start again from a seed
		int32 Hour = 23; // the sky's hour for the picture: the level's lights follow it
		bool bRoom = false; // seen from the room, as a player would, not close up
	};

	const FSnapshot Snapshots[] = {
		{ TEXT("01-seedling"), EPlantStage::Seedling, 0.f },
		{ TEXT("02-vegetative"), EPlantStage::Vegetative, 0.f },
		{ TEXT("03-vegetative-later"), EPlantStage::Vegetative, 0.17f },
		{ TEXT("04-flowering"), EPlantStage::Flowering, 0.f },
		{ TEXT("05-flowering-half"), EPlantStage::Flowering, 0.55f },
		{ TEXT("06-flowering-late"), EPlantStage::Flowering, 0.9f },
		{ TEXT("07-ripe-night"), EPlantStage::Ripe, 0.f },
		{ TEXT("08-ripe-day"), EPlantStage::Ripe, 0.f, EThen::Nothing, false, 13 },
		{ TEXT("09-room-night"), EPlantStage::Ripe, 0.f, EThen::Nothing, false, 23, true },
		{ TEXT("10-room-day"), EPlantStage::Ripe, 0.f, EThen::Nothing, false, 13, true },
		{ TEXT("11-thirsty"), EPlantStage::Ripe, 0.f, EThen::GoThirsty },
		{ TEXT("12-being-watered"), EPlantStage::Ripe, 0.f, EThen::Water },
		{ TEXT("13-overripe"), EPlantStage::Overripe, 0.f, EThen::Nothing, true },
		{ TEXT("14-yellow"), EPlantStage::Flowering, 0.55f, EThen::GoYellow, true },
		{ TEXT("15-burnt"), EPlantStage::Flowering, 0.55f, EThen::Burn, true },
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

	/** Runs the plant forward, an hour at a time, with water, until it looks as the snapshot asks. */
	bool Grow(APottedPlant& Pot, const FSnapshot& Want)
	{
		UPlantGrowthComponent* Growth = Pot.GetGrowth();
		if (Want.bFresh)
		{
			Growth->PlantSeed();
		}
		bool bReached = false;
		for (int32 Hour = 0; Hour < 24 * 200; ++Hour)
		{
			const FPlantLook Look = Growth->GetLook();
			// A dead plant droops all the way, so it is turned away before anything is looked for.
			if (Look.Stage == EPlantStage::Dead)
			{
				return false;
			}
			if (Want.Then == EThen::GoThirsty ? Look.Droop > 0.5f : Look.Stage >= Want.Stage && Look.Size >= Want.MinSize)
			{
				bReached = true;
				break;
			}
			if (Want.Then != EThen::GoThirsty && Look.WaterLevel < 0.45f)
			{
				Growth->AddWater(0.25f);
			}
			Growth->AdvanceGameHours(1);
		}
		if (Want.Then == EThen::Water)
		{
			// E on the pot, twice for soil that is well soaked.
			Growth->AddWater(1.f);
			Pot.Use(Pot.GetActorLocation());
		}
		else if (Want.Then == EThen::GoYellow)
		{
			Growth->AddWater(0.25f);
			Growth->DebugSetStressAndHealth(0.2f, 0.25f);
			Growth->AdvanceGameHours(1);
		}
		else if (Want.Then == EThen::Burn)
		{
			// The lamp all but touching the top, until the tips brown.
			const FEquipmentRow* Row = Pot.LampRow.GetRow<FEquipmentRow>(TEXT("PlantPictures"));
			if (!Row)
			{
				return false;
			}
			FGrowLampLight Light;
			Light.LightOutput = Row->LightOutput;
			Light.BestDistanceCm = Row->BestDistanceCm;
			Light.BurnDistanceCm = Row->BurnDistanceCm;
			for (int32 Hour = 0; Hour < 24 * 20 && Growth->GetLook().TipBurn <= 0.45f; ++Hour)
			{
				Growth->SetLamp(Light, Growth->GetLook().HeightCm + 2.f, true);
				if (Growth->GetLook().WaterLevel < 0.45f)
				{
					Growth->AddWater(0.25f);
				}
				Growth->AdvanceGameHours(1);
			}
		}
		const FPlantLook Look = Growth->GetLook();
		// A healthy picture must be of the stage it is named for, not one that came after.
		const bool bStage = Want.Then == EThen::Nothing ? Look.Stage == Want.Stage : Look.Stage >= Want.Stage;
		return bReached && Look.Stage != EPlantStage::Dead && bStage;
	}

	/** Whether the pot is drawing what the snapshot grew. */
	void Check(FAutomationTestBase& Test, const APottedPlant& Pot, const FSnapshot& Want)
	{
		const UStaticMesh* Mesh = Pot.GetPlantMesh()->GetStaticMesh();
		const FString Name(Want.Name);
		const FPlantLook Look = Pot.GetGrowth()->GetLook();
		Test.AddInfo(FString::Printf(TEXT("%s: stage %d droop %.2f yellow %.2f burn %.2f water %.2f draws %s"), *Name,
			static_cast<int32>(Look.Stage), Look.Droop, Look.Yellowing, Look.TipBurn, Look.WaterLevel, *GetNameSafe(Mesh)));
		if (Want.Then == EThen::GoThirsty)
		{
			Test.TestTrue(Name + TEXT(": drawn drooping"), Mesh == Pot.Ripe.Thirsty || Mesh == Pot.Flowering.Thirsty);
		}
		else if (Want.Then == EThen::Water)
		{
			Test.TestTrue(Name + TEXT(": water pours into the pot"), Pot.GetStream()->IsVisible() && Pot.GetStream()->GetStaticMesh());
			Test.TestTrue(Name + TEXT(": soaked soil drains into a puddle"), Pot.GetPuddle()->IsVisible() && Pot.GetPuddle()->GetStaticMesh());
			FLinearColor Soil = Pot.DrySoil;
			const UStaticMeshComponent* PotMesh = Pot.GetStaticMeshComponent();
			const UMaterialInterface* Material = PotMesh->GetMaterial(PotMesh->GetMaterialIndex(TEXT("Graybox_Soil")));
			Test.TestTrue(Name + TEXT(": the soil has a colour to set"), Material && Material->GetVectorParameterValue(FName("Tint"), Soil));
			Test.TestTrue(Name + TEXT(": wet soil is dark"), Soil.R < Pot.DrySoil.R * 0.5f);
		}
		else if (Want.Stage == EPlantStage::Overripe)
		{
			Test.TestTrue(Name + TEXT(": drawn overripe"), Mesh && Mesh == Pot.OverripePlant);
		}
		else if (Want.Then == EThen::GoYellow)
		{
			Test.TestTrue(Name + TEXT(": drawn yellow"), Mesh && Mesh == Pot.Flowering.Hungry);
		}
		else if (Want.Then == EThen::Burn)
		{
			Test.TestTrue(Name + TEXT(": drawn burnt"), Mesh && (Mesh == Pot.Flowering.Burnt || Mesh == Pot.Ripe.Burnt));
		}
		else
		{
			// A well-kept plant shows nothing wrong, ripe ones under the hanging lamp included.
			const FPlantStageMeshes* Stage =
				Look.Stage == EPlantStage::Seedling ? &Pot.Seedling :
				Look.Stage == EPlantStage::Vegetative ? &Pot.Vegetative :
				Look.Stage == EPlantStage::Flowering ? &Pot.Flowering :
				Look.Stage == EPlantStage::Ripe ? &Pot.Ripe : nullptr;
			if (Stage)
			{
				Test.TestTrue(Name + TEXT(": drawn healthy"), Mesh && Mesh == Stage->Well);
			}
		}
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
			// Heights are checked while it grows; a drooping or reseeded plant is another matter.
			if (Want.Then == PlantPictures::EThen::Nothing)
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
		PlantPictures::Check(*Test, *Pot, Want);
		State->bPosed = true;
		State->Since = Now;
		return false;
	}
	// Give the picture time to settle, take it, then give it time to be written.
	if (Now - State->Since < (PlantPictures::Snapshots[State->Step].Then == PlantPictures::EThen::Water ? 0.4 : 4.0))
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
