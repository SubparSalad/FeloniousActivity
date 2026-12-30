#include "Interact/PottedPlant.h"

#include "Components/StaticMeshComponent.h"
#include "Growing/EquipmentRow.h"
#include "Growing/PlantGrowthComponent.h"
#include "Interact/LightToggle.h"
#include "Interact/TrimTray.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"

namespace
{
	// Droop, yellowing, burn and water level are 0 to 1. Past these the plant or the pot shows it.
	constexpr float HangingDroop = 0.25f;
	constexpr float ShownYellowing = 0.25f;
	constexpr float ShownTipBurn = 0.4f;
	constexpr float SoakedSoil = 0.75f;

	constexpr float StreamLengthCm = 30.f;
	constexpr float PourSeconds = 1.4f;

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

	Stream = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Stream"));
	Puddle = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Puddle"));
	for (UStaticMeshComponent* Water : { Stream.Get(), Puddle.Get() })
	{
		Water->SetupAttachment(GetStaticMeshComponent());
		Water->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Water->SetCastShadow(false);
		Water->SetVisibility(false);
	}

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
	// The water falls a little to one side, so it lands on the soil and not on the stem.
	Stream->SetRelativeLocation(FVector(-6.f, 0.f, SoilHeightCm + StreamLengthCm));
	Stream->SetRelativeScale3D(FVector(1.2f, 1.2f, StreamLengthCm / 100.f));
	Stream->SetStaticMesh(StreamMesh);
	Puddle->SetStaticMesh(PuddleMesh);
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
	if (CanCutNow())
	{
		return NSLOCTEXT("Felonious", "CutRipe", "Cut the ripe plant");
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

bool APottedPlant::CanCutNow() const
{
	const EPlantStage Stage = Growth->GetLook().Stage;
	return (Stage == EPlantStage::Ripe || Stage == EPlantStage::Overripe) && Growth->CanHarvest() && Tray && Tray->CanTake();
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
		if (GetWorld()->GetTimeSeconds() - CutAt > 0.5)
		{
			Growth->PlantSeed();
		}
		return;
	}
	if (CanCutNow())
	{
		if (Tray->TakeCut(*this))
		{
			CutAt = GetWorld()->GetTimeSeconds();
		}
		return;
	}
	Growth->AddWater(PourShare);
	MulticastPoured();
}

void APottedPlant::MulticastPoured_Implementation()
{
	if (PourSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, PourSound, GetActorLocation());
	}
	Stream->SetVisibility(true);
	GetWorldTimerManager().SetTimer(PourEnds, FTimerDelegate::CreateWeakLambda(this, [this] { Stream->SetVisibility(false); }), PourSeconds, false);
}

void APottedPlant::OnRep_Soil()
{
	if (UStaticMesh* Mesh = bSoil ? FilledPot : EmptyPot)
	{
		GetStaticMeshComponent()->SetStaticMesh(Mesh);
	}
	DrawSoil(Growth->GetLook().WaterLevel);
}

void APottedPlant::DrawSoil(float WaterLevel)
{
	Puddle->SetVisibility(bSoil && WaterLevel > SoakedSoil);
	const int32 Slot = bSoil ? GetStaticMeshComponent()->GetMaterialIndex(TEXT("Graybox_Soil")) : INDEX_NONE;
	if (Slot == INDEX_NONE)
	{
		return;
	}
	if (!SoilPaint || GetStaticMeshComponent()->GetMaterial(Slot) != SoilPaint)
	{
		SoilPaint = GetStaticMeshComponent()->CreateDynamicMaterialInstance(Slot);
	}
	if (SoilPaint)
	{
		// Soil that reads "soaked" is as dark as it gets, and wet soil shines a little.
		const float Wet = FMath::Clamp(WaterLevel / SoakedSoil, 0.f, 1.f);
		SoilPaint->SetVectorParameterValue(TEXT("Tint"), FMath::Lerp(DrySoil, WetSoil, Wet));
		SoilPaint->SetScalarParameterValue(TEXT("Roughness"), FMath::Lerp(1.f, 0.75f, Wet));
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
		// The most urgent trouble wins: no water, then cut it now, then burning, then going yellow.
		Mesh =
			Look.Droop > HangingDroop && Stage->Thirsty ? Stage->Thirsty.Get() :
			Look.Stage == EPlantStage::Overripe && OverripePlant ? OverripePlant.Get() :
			Look.TipBurn > ShownTipBurn && Stage->Burnt ? Stage->Burnt.Get() :
			Look.Yellowing > ShownYellowing && Stage->Hungry ? Stage->Hungry.Get() :
			Stage->Well.Get();
		// Sized by the standing plant, so a drooping one doesn't swell to make up its lost height.
		Scale = ScaleForHeight(Stage->Well ? Stage->Well.Get() : Mesh, Look.HeightCm, Stage->MinScale, Stage->MaxScale);
	}
	PlantMesh->SetStaticMesh(Mesh);
	PlantMesh->SetRelativeScale3D(FVector(Scale));
	DrawSoil(Look.WaterLevel);
}
