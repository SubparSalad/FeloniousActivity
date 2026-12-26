#include "Interact/PottedPlant.h"

#include "Components/StaticMeshComponent.h"
#include "Growing/EquipmentRow.h"
#include "Growing/PlantGrowthComponent.h"
#include "Interact/LightToggle.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"

namespace
{
	// Droop and water level are 0 to 1. Past this much droop the leaves hang.
	constexpr float HangingDroop = 0.25f;

	// How big to draw a plant mesh so it stands as tall as the plant has grown. The mesh's pivot is its stem's foot.
	float ScaleForHeight(const UStaticMesh* Mesh, float HeightCm, float Min, float Max)
	{
		const float MeshHeight = Mesh ? Mesh->GetBoundingBox().Max.Z : 0.f;
		return MeshHeight > 0.f ? FMath::Clamp(HeightCm / MeshHeight, Min, Max) : 1.f;
	}
}

APottedPlant::APottedPlant()
{
	bReplicates = true;
	GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);

	PlantMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Plant"));
	PlantMesh->SetupAttachment(GetStaticMeshComponent());
	PlantMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// The sizes each stage's model is made for (SIZES in Tools/make-demo-plant.py).
	Vegetative.MinScale = 0.17f;
	Flowering.MinScale = 0.3f;
	Flowering.MaxScale = 1.3f;
	Ripe.MinScale = 0.5f;
	Ripe.MaxScale = 1.2f; // 72 cm: a hair under the closet lamp

	Growth = CreateDefaultSubobject<UPlantGrowthComponent>(TEXT("Growth"));
	Growth->bStartPlanted = false;
	// The demo's clock, until the day's clock is in: a seedling in seconds, ripe in some minutes.
	Growth->bRunOwnClock = true;
	Growth->RealSecondsPerGameHour = 5.f;
}

void APottedPlant::BeginPlay()
{
	Super::BeginPlay();

	PlantMesh->SetRelativeLocation(FVector(0.f, 0.f, SoilHeightCm));
	Growth->OnLookChanged.AddUniqueDynamic(this, &APottedPlant::Draw);
	if (HasAuthority() && Lamp)
	{
		Lamp->OnThrown.AddUObject(this, &APottedPlant::TellPlantAboutLamp);
		TellPlantAboutLamp();
	}
	OnRep_Soil();
	Draw(Growth->GetLook());
}

void APottedPlant::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(APottedPlant, bSoil);
}

void APottedPlant::TellPlantAboutLamp()
{
	static const FString Context(TEXT("APottedPlant"));
	const FEquipmentRow* Row = LampRow.GetRow<FEquipmentRow>(Context);
	if (!Lamp || !Row)
	{
		return;
	}
	FGrowLampLight Light;
	Light.LightOutput = Row->LightOutput;
	Light.BestDistanceCm = Row->BestDistanceCm;
	Light.BurnDistanceCm = Row->BurnDistanceCm;
	const float Height = Lamp->GetActorLocation().Z - (GetActorLocation().Z + SoilHeightCm);
	Growth->SetLamp(Light, Height, Lamp->IsOn());
}

FText APottedPlant::UsePrompt(const FVector& HitAt) const
{
	if (!bSoil)
	{
		return NSLOCTEXT("Felonious", "FillPot", "Fill the pot with soil");
	}
	const FPlantLook Look = Growth->GetLook();
	if (!Look.bHasPlant)
	{
		return NSLOCTEXT("Felonious", "Sow", "Sow a seed");
	}
	if (Look.Stage == EPlantStage::Dead)
	{
		return NSLOCTEXT("Felonious", "SowAgain", "It died. Sow a new seed");
	}

	const FText Stage =
		Look.Stage == EPlantStage::Seed ? NSLOCTEXT("Felonious", "StageSeed", "seed") :
		Look.Stage == EPlantStage::Seedling ? NSLOCTEXT("Felonious", "StageSeedling", "seedling") :
		Look.Stage == EPlantStage::Vegetative ? NSLOCTEXT("Felonious", "StageVeg", "growing") :
		Look.Stage == EPlantStage::Flowering ? NSLOCTEXT("Felonious", "StageFlower", "flowering") :
		Look.Stage == EPlantStage::Ripe ? NSLOCTEXT("Felonious", "StageRipe", "ripe") :
		NSLOCTEXT("Felonious", "StageOverripe", "overripe");
	const FText Soil =
		Look.WaterLevel < 0.3f ? NSLOCTEXT("Felonious", "SoilDry", "dry") :
		Look.WaterLevel <= 0.75f ? NSLOCTEXT("Felonious", "SoilDamp", "damp") :
		NSLOCTEXT("Felonious", "SoilSoaked", "soaked");
	return FText::Format(NSLOCTEXT("Felonious", "Water", "Water the plant ({0}, soil {1})"), Stage, Soil);
}

void APottedPlant::Use(const FVector& HitAt)
{
	if (!bSoil)
	{
		bSoil = true;
		OnRep_Soil();
		return;
	}
	const FPlantLook Look = Growth->GetLook();
	if (!Look.bHasPlant || Look.Stage == EPlantStage::Dead)
	{
		Growth->PlantSeed();
		return;
	}
	Growth->AddWater(PourShare);
	if (PourSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, PourSound, GetActorLocation());
	}
}

void APottedPlant::OnRep_Soil()
{
	if (UStaticMesh* Mesh = bSoil ? FilledPot : EmptyPot)
	{
		GetStaticMeshComponent()->SetStaticMesh(Mesh);
	}
}

void APottedPlant::Draw(const FPlantLook& Look)
{
	const FPlantStageMeshes* Stage = nullptr;
	switch (Look.Stage)
	{
	case EPlantStage::Seedling: Stage = &Seedling; break;
	case EPlantStage::Vegetative: Stage = &Vegetative; break;
	case EPlantStage::Flowering: Stage = &Flowering; break;
	case EPlantStage::Ripe:
	case EPlantStage::Overripe: Stage = &Ripe; break;
	default: break; // a seed is under the soil
	}

	UStaticMesh* Mesh = nullptr;
	float Scale = 1.f;
	if (Look.bHasPlant && Look.Stage == EPlantStage::Dead)
	{
		Mesh = DeadPlant;
		Scale = ScaleForHeight(Mesh, Look.HeightCm, Seedling.MinScale, 1.f);
	}
	else if (Look.bHasPlant && Stage)
	{
		Mesh = Look.Droop > HangingDroop && Stage->Thirsty ? Stage->Thirsty : Stage->Well;
		// Sized by the standing plant, so a drooping one doesn't swell to make up its lost height.
		Scale = ScaleForHeight(Stage->Well ? Stage->Well.Get() : Mesh, Look.HeightCm, Stage->MinScale, Stage->MaxScale);
	}
	PlantMesh->SetStaticMesh(Mesh);
	PlantMesh->SetRelativeScale3D(FVector(Scale));
}
