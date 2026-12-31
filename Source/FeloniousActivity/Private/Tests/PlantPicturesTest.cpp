// Grows the closet's plant from seed to ripe in a few seconds, checks that it is drawn as tall as it has grown,
// and takes a close picture at each step. Run it in the game, without a window (from the repository):
//   ~/UnrealEngine/5.9/Engine/Binaries/Linux/UnrealEditor-Cmd $PWD/FeloniousActivity.uproject /Game/FeloniousActivity/Maps/L_Studio -game -RenderOffscreen -nosound -unattended -ExecCmds="Automation RunTests FeloniousActivity.Plant;Quit"
// The pictures go to Saved/Screenshots/Plant.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Day/GameClockComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Growing/EquipmentRow.h"
#include "Growing/PlantGrowthComponent.h"
#include "Growing/ProductBatchComponent.h"
#include "Interact/LightToggle.h"
#include "Interact/PottedPlant.h"
#include "Interact/SeedBox.h"
#include "Interact/TrimTray.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

namespace PlantPictures
{
	struct FState
	{
		int32 Step = 0;
		double Since = 0.0;
		bool bPosed = false;
		/** The pot's tray, set aside while the pictures are taken: with it free, E on a ripe plant cuts it. */
		TWeakObjectPtr<ATrimTray> Tray;
		/** And what the lamp hangs from: with it, E raises the lamp when the top gets close. */
		TWeakObjectPtr<AActor> Hanger;
		float EarlyGrams = 0.f;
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

	/** Stops the room's clock: these tests move the plant on hour by hour themselves. */
	void HoldClock(const UWorld* Where)
	{
		if (UGameClockComponent* Clock = Where ? UGameClockComponent::Get(Where) : nullptr)
		{
			Clock->SetRunning(false);
		}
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
	PlantPictures::HoldClock(Where);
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
		State->Tray = Pot->Tray.Get();
		Pot->Tray = nullptr;
		State->Hanger = Pot->Hanger.Get();
		Pot->Hanger = nullptr;
		// A pot with soil and a seed in it.
		for (int32 i = 0; i < 2 && (!Pot->HasSoil() || !Pot->GetGrowth()->GetLook().bHasPlant); ++i)
		{
			Pot->Use(Pot->GetActorLocation());
		}
		// A new one, whatever another test left standing.
		Pot->GetGrowth()->PlantSeed();
		State->Since = Now;
		return false;
	}
	if (State->Step >= UE_ARRAY_COUNT(PlantPictures::Snapshots))
	{
		Pot->Tray = State->Tray.Get();
		Pot->Hanger = State->Hanger.Get();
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

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FHarvestSteps, FAutomationTestBase*, Test, TSharedRef<PlantPictures::FState>, State);

/** Cuts the plant early from the tray and ripe at the pot, then trims it, with a picture of the tray before and after. */
bool FHarvestSteps::Update()
{
	const double Now = FPlatformTime::Seconds();
	if (State->Since == 0.0)
	{
		State->Since = Now;
		return false;
	}
	UWorld* Where = PlantPictures::World();
	PlantPictures::HoldClock(Where);
	APottedPlant* Pot = Where ? PlantPictures::Find<APottedPlant>(TEXT("Pot")) : nullptr;
	ATrimTray* Tray = Where ? PlantPictures::Find<ATrimTray>(TEXT("TrimTray")) : nullptr;
	APlayerController* Controller = Where ? Where->GetFirstPlayerController() : nullptr;
	if (!Pot || !Tray || !Controller)
	{
		Test->AddError(TEXT("No pot, tray or player. Run it with -game on L_Studio."));
		return true;
	}
	if (Now - State->Since < (State->Step == 0 ? 2.0 : 4.0))
	{
		return false;
	}
	UProductBatchComponent* Batch = Tray->GetBatch();
	const FVector Here = Pot->GetActorLocation();
	const auto Picture = [](const TCHAR* Name)
	{
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Screenshots/Plant") / FString(Name) + TEXT(".png"), false, false);
	};
	if (State->Step == 0)
	{
		Test->TestTrue(TEXT("the level joins the pot and the tray"), Pot->Tray == Tray && Tray->Pot == Pot);
		// The lamp stays where it hangs: these plants are started without Sow, which is what lowers it again.
		State->Hanger = Pot->Hanger.Get();
		Pot->Hanger = nullptr;
		FPlantQualityReport Report;
		if (Batch->HasProduct())
		{
			Batch->TakeProduct(100000.f, Report);
		}
		for (int32 i = 0; i < 2 && (!Pot->HasSoil() || !Pot->GetGrowth()->GetLook().bHasPlant); ++i)
		{
			Pot->Use(Here);
		}

		// Early: still flowering, so E at the pot waters and the tray offers the cut.
		Test->TestTrue(TEXT("a flowering plant gets there"), PlantPictures::Grow(*Pot, { TEXT("early"), EPlantStage::Flowering, 0.7f, PlantPictures::EThen::Nothing, true }));
		Test->TestFalse(TEXT("the pot doesn't cut a flowering plant"), Pot->CanCutNow());
		Pot->Use(Here);
		Test->TestTrue(TEXT("E at a flowering plant leaves it standing"), Pot->GetGrowth()->GetLook().bHasPlant);
		Test->TestFalse(TEXT("the empty tray offers to cut it"), Tray->UsePrompt(Here).IsEmpty());
		Tray->Use(Here);
		State->EarlyGrams = Batch->GetView().WeightGrams;
		Test->TestTrue(TEXT("an early cut fills the tray and empties the pot"), Batch->HasProduct() && State->EarlyGrams > 0.f && !Pot->GetGrowth()->GetLook().bHasPlant);
		Batch->TakeProduct(100000.f, Report);
		Tray->Tick(0.f);
		Test->TestFalse(TEXT("an emptied tray shows no plant"), Tray->GetBranch()->IsVisible());

		// Ripe: E at the pot cuts it.
		Test->TestTrue(TEXT("a ripe plant gets there"), PlantPictures::Grow(*Pot, { TEXT("ripe"), EPlantStage::Ripe, 0.f, PlantPictures::EThen::Nothing, true }));
		Test->TestTrue(TEXT("the pot offers to cut a ripe plant"), Pot->CanCutNow());
		Pot->Use(Here);
		const float Grams = Batch->GetView().WeightGrams;
		Test->AddInfo(FString::Printf(TEXT("cut early %.1f g, cut ripe %.1f g"), State->EarlyGrams, Grams));
		Test->TestTrue(TEXT("a ripe plant gives more than an early one"), Grams > State->EarlyGrams);
		Test->TestFalse(TEXT("the pot is empty after the cut"), Pot->GetGrowth()->GetLook().bHasPlant);
		Test->TestTrue(TEXT("the plant lies on the tray"), Tray->GetBranch()->IsVisible() && Tray->GetBranch()->GetStaticMesh());
		Test->TestEqual(TEXT("untrimmed"), Tray->GetSnipsLeft(), ATrimTray::Snips);

		State->Camera = Where->SpawnActor<ACameraActor>();
		State->Camera->GetCameraComponent()->bConstrainAspectRatio = false;
		State->Camera->GetCameraComponent()->SetFieldOfView(50.f);
		const FVector At = Tray->GetActorLocation();
		const FVector From = At + FVector(-30.f, 20.f, 55.f);
		State->Camera->SetActorLocationAndRotation(From, (At - From).Rotation());
		Controller->SetViewTarget(State->Camera.Get());
		GEngine->Exec(Where, TEXT("fa.Sky.Time 13"));
	}
	else if (State->Step == 1)
	{
		Picture(TEXT("16-cut"));
	}
	else if (State->Step == 2)
	{
		for (int32 i = 0; i < ATrimTray::Snips; ++i)
		{
			Tray->Use(Here);
		}
		Test->TestEqual(TEXT("trimmed"), Tray->GetSnipsLeft(), 0);
		Test->TestFalse(TEXT("the branch is gone once trimmed"), Tray->GetBranch()->IsVisible());
		Test->TestTrue(TEXT("the buds lie on the tray"), Tray->GetBuds()->IsVisible() && Tray->GetBuds()->GetInstanceCount() >= 3 && Tray->GetBuds()->GetStaticMesh());
		Test->AddInfo(FString::Printf(TEXT("%d buds shown, prompt: %s"), Tray->GetBuds()->GetInstanceCount(), *Tray->UsePrompt(Here).ToString()));

		// A second ripe plant can't be cut onto a full tray.
		Test->TestTrue(TEXT("a second plant grows"), PlantPictures::Grow(*Pot, { TEXT("second"), EPlantStage::Ripe, 0.f, PlantPictures::EThen::Nothing, true }));
		Test->TestFalse(TEXT("a full tray takes no second plant"), Pot->CanCutNow());
		Pot->Use(Here);
		Test->TestTrue(TEXT("the second plant is left standing"), Pot->GetGrowth()->GetLook().bHasPlant);
	}
	else if (State->Step == 3)
	{
		Picture(TEXT("17-trimmed"));
	}
	else
	{
		Pot->Hanger = State->Hanger.Get();
		return true;
	}
	++State->Step;
	State->Since = Now;
	return false;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHarvestTest, "FeloniousActivity.Plant.Harvest",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FHarvestTest::RunTest(const FString&)
{
	ADD_LATENT_AUTOMATION_COMMAND(FHarvestSteps(this, MakeShared<PlantPictures::FState>()));
	return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FMauiSteps, FAutomationTestBase*, Test, TSharedRef<PlantPictures::FState>, State);

/** Picks Maui Wowie from the box, grows it on its lamp timer with the lamp raised, cuts it, and goes back to Northern Lights. */
bool FMauiSteps::Update()
{
	const double Now = FPlatformTime::Seconds();
	if (State->Since == 0.0)
	{
		State->Since = Now;
		return false;
	}
	UWorld* Where = PlantPictures::World();
	PlantPictures::HoldClock(Where);
	APottedPlant* Pot = Where ? PlantPictures::Find<APottedPlant>(TEXT("Pot")) : nullptr;
	ASeedBox* Box = Where ? PlantPictures::Find<ASeedBox>(TEXT("StarterKit_Box")) : nullptr;
	APlayerController* Controller = Where ? Where->GetFirstPlayerController() : nullptr;
	if (!Pot || !Box || !Pot->Tray || !Pot->Lamp || !Controller)
	{
		Test->AddError(TEXT("No pot, seed box, tray, lamp or player. Run it with -game on L_Studio."));
		return true;
	}
	if (Now - State->Since < (State->Step == 0 ? 2.0 : 4.0))
	{
		return false;
	}
	UPlantGrowthComponent* Growth = Pot->GetGrowth();
	UProductBatchComponent* Batch = Pot->Tray->GetBatch();
	const FVector Here = Pot->GetActorLocation();
	FPlantQualityReport Report;
	if (State->Step == 0)
	{
		Test->TestTrue(TEXT("the level joins the pot to the box and the lamp's hanger"), Pot->Seeds == Box && Pot->Hanger);
		// An empty pot and an empty tray, whatever another test left.
		if (Batch->HasProduct())
		{
			Batch->TakeProduct(100000.f, Report);
		}
		if (Growth->GetLook().bHasPlant)
		{
			Growth->HarvestInto(Batch);
			Batch->TakeProduct(100000.f, Report);
		}
		if (!Pot->HasSoil())
		{
			Pot->Use(Here);
		}

		// The box can be aimed at from in front of the closet, under its shelf.
		const FVector Box3 = Box->GetStaticMeshComponent()->Bounds.Origin;
		FCollisionQueryParams Query;
		if (const AActor* Door = PlantPictures::Find<AActor>(TEXT("Closet_Door")))
		{
			Query.AddIgnoredActor(Door);
		}
		if (const APawn* Pawn = Controller->GetPawn())
		{
			Query.AddIgnoredActor(Pawn);
		}
		FHitResult Hit;
		Where->LineTraceSingleByChannel(Hit, FVector(120.f, 190.f, 160.f), Box3, ECC_Visibility, Query);
		Test->TestTrue(TEXT("the seed box can be aimed at"), Hit.GetActor() == Box);

		Box->Use(Here);
		Test->TestTrue(TEXT("the box hands out the big strain"), Box->IsTall());
		Test->AddInfo(FString::Printf(TEXT("box: %s / pot: %s"), *Box->UsePrompt(Here).ToString(), *Pot->UsePrompt(Here).ToString()));
		Pot->Use(Here);
		Test->TestTrue(TEXT("Maui Wowie is sown"), Growth->GetLook().bHasPlant && Pot->IsTall());
		Test->TestTrue(TEXT("its lamp starts on"), Pot->Lamp->IsOn());
		Growth->AdvanceGameHours(11);
		Test->TestTrue(TEXT("still on after 11 hours"), Pot->Lamp->IsOn());
		Growth->AdvanceGameHours(1);
		Test->TestFalse(TEXT("the timer switches it off after 12"), Pot->Lamp->IsOn());
		Growth->AdvanceGameHours(12);
		Test->TestTrue(TEXT("and on again after 24"), Pot->Lamp->IsOn());

		const float HungAt = Pot->Lamp->GetActorLocation().Z;
		bool bRaiseOffered = false;
		for (int32 Hour = 0; Hour < 24 * 200; ++Hour)
		{
			const FPlantLook Look = Growth->GetLook();
			if (Look.Stage == EPlantStage::Dead || Look.Stage >= EPlantStage::Ripe)
			{
				break;
			}
			if (Pot->CanRaiseLamp())
			{
				bRaiseOffered = true;
				Pot->Use(Here);
			}
			if (Look.WaterLevel < 0.45f)
			{
				Growth->AddWater(0.25f);
			}
			Growth->AdvanceGameHours(1);
		}
		const FPlantLook Look = Growth->GetLook();
		const UStaticMeshComponent* Plant = Pot->GetPlantMesh();
		const UStaticMesh* Mesh = Plant->GetStaticMesh();
		const float Drawn = Mesh ? Mesh->GetBoundingBox().Max.Z * Plant->GetRelativeScale3D().Z : 0.f;
		Test->AddInfo(FString::Printf(TEXT("maui: stage %d grown %.1f cm drawn %.1f cm burn %.2f yellow %.2f raises %d lamp +%.0f draws %s"),
			static_cast<int32>(Look.Stage), Look.HeightCm, Drawn, Look.TipBurn, Look.Yellowing, Pot->GetLampRaises(),
			Pot->Lamp->GetActorLocation().Z - HungAt, *GetNameSafe(Mesh)));
		Test->TestTrue(TEXT("on the timer it flowers and ripens"), Look.Stage == EPlantStage::Ripe);
		Test->TestTrue(TEXT("the lamp was offered to be raised, and went up"), bRaiseOffered && Pot->Lamp->GetActorLocation().Z > HungAt);
		Test->TestTrue(TEXT("it grows taller than the little one can"), Look.HeightCm > 70.f);
		Test->TestTrue(TEXT("drawn about as tall as grown"), Drawn >= Look.HeightCm * 0.8f && Drawn <= Look.HeightCm * 1.2f);
		Test->TestTrue(TEXT("drawn as its own strain"), Mesh && Mesh == Pot->TallRipe.Well);

		State->Camera = Where->SpawnActor<ACameraActor>();
		State->Camera->GetCameraComponent()->bConstrainAspectRatio = false;
		State->Camera->GetCameraComponent()->SetFieldOfView(55.f);
		const FVector At = Here + FVector(0.f, 0.f, Pot->SoilHeightCm + Look.HeightCm * 0.55f);
		const FVector From = At + FVector(-1.f, 0.12f, 0.25f).GetSafeNormal() * (40.f + Look.HeightCm * 1.4f);
		State->Camera->SetActorLocationAndRotation(From, (At - From).Rotation());
		Controller->SetViewTarget(State->Camera.Get());
		if (AActor* Door = PlantPictures::Find<AActor>(TEXT("Closet_Door")))
		{
			Door->SetActorHiddenInGame(true);
		}
		Pot->Lamp->SetOn(true);
		GEngine->Exec(Where, TEXT("fa.Sky.Time 13"));
	}
	else if (State->Step == 1)
	{
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Screenshots/Plant/18-maui-ripe.png"), false, false);
	}
	else if (State->Step == 2)
	{
		Test->TestTrue(TEXT("ripe, the pot offers the cut"), Pot->CanCutNow());
		Pot->Use(Here);
		const float Grams = Batch->GetView().WeightGrams;
		Test->AddInfo(FString::Printf(TEXT("maui cut %.1f g"), Grams));
		// Northern Lights under the same lamp gives about 14 g.
		Test->TestTrue(TEXT("the big strain gives more"), Grams > 20.f);
		Batch->TakeProduct(100000.f, Report);
		Box->Use(Here);
	}
	else if (State->Step == 3)
	{
		// As it is left by a plant cut in the timer's night.
		Pot->Lamp->SetOn(false);
		Pot->Use(Here);
		Test->TestTrue(TEXT("Northern Lights is sown again, short"), Growth->GetLook().bHasPlant && !Pot->IsTall());
		Test->TestEqual(TEXT("with the lamp back low"), Pot->GetLampRaises(), 0);
		Test->TestTrue(TEXT("and on"), Pot->Lamp->IsOn());
	}
	else
	{
		return true;
	}
	++State->Step;
	State->Since = Now;
	return false;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMauiWowieTest, "FeloniousActivity.Plant.MauiWowie",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FMauiWowieTest::RunTest(const FString&)
{
	ADD_LATENT_AUTOMATION_COMMAND(FMauiSteps(this, MakeShared<PlantPictures::FState>()));
	return true;
}

#endif
