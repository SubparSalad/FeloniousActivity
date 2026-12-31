#include "Interact/PottedPlant.h"

#include "Audio/RoomSoundsComponent.h"
#include "Interact/Holdable.h"
#include "Player/FeloniousCharacter.h"

#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "Growing/EquipmentRow.h"
#include "Growing/PlantDataRows.h"
#include "Growing/PlantGrowthComponent.h"
#include "Interact/LightToggle.h"
#include "Interact/SeedBox.h"
#include "Interact/TrimTray.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"

namespace
{
	// Droop, yellowing, burn and water level are 0 to 1. Past these the plant or the pot shows it.
	constexpr float HangingDroop = 0.25f;
	constexpr float ShownYellowing = 0.25f;
	// The quick strain passes this within a game day of hanging the lamp on its lowest notch.
	constexpr float ShownTipBurn = 0.25f;
	// One press of E raises the lamp this far, as the chain allows, and it starts to be offered when the top is this close to burning.
	constexpr float RaiseCm = 20.f;
	constexpr float RaiseAheadCm = 2.f;
	constexpr float SameHeightCm = 0.1f;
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
	// The tall strain's models are drawn taller, so the same stretch takes them further.
	TallVegetative.MinScale = Vegetative.MinScale;
	TallFlowering.MinScale = Flowering.MinScale;
	TallFlowering.MaxScale = Flowering.MaxScale;
	TallRipe.MinScale = Ripe.MinScale;
	TallRipe.MaxScale = Ripe.MaxScale;

	Growth = CreateDefaultSubobject<UPlantGrowthComponent>(TEXT("Growth"));
	Growth->bStartPlanted = false;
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
	if (HasAuthority())
	{
		Growth->OnHourPassed.AddUObject(this, &APottedPlant::OnHour);
	}
	if (HasAuthority())
	{
		PickUpWhereItWas();
	}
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
	DOREPLIFETIME(APottedPlant, bTall);
	DOREPLIFETIME(APottedPlant, LampRaises);
}

void APottedPlant::TellPlantAboutLamp()
{
	const FEquipmentRow* Row = LampNumbers();
	if (!Lamp || !Row)
	{
		return;
	}
	FGrowLampLight Light;
	Light.LightOutput = Row->LightOutput;
	Light.BestDistanceCm = Row->BestDistanceCm;
	Light.BurnDistanceCm = Row->BurnDistanceCm;
	Growth->SetLamp(Light, GetLampHeightCm(), Lamp->IsOn());
}

const FEquipmentRow* APottedPlant::LampNumbers() const
{
	static const FString Context(TEXT("APottedPlant"));
	return LampRow.GetRow<FEquipmentRow>(Context);
}

float APottedPlant::GetLampHeightCm() const
{
	return Lamp ? static_cast<float>(Lamp->GetActorLocation().Z - GetActorLocation().Z) - SoilHeightCm : 0.f;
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
		if (!Seeds)
		{
			return NSLOCTEXT("Felonious", "Sow", "Sow a seed");
		}
		return FText::Format(NSLOCTEXT("Felonious", "SowStrain", "Sow a {0} seed"), ASeedBox::NameOf(Seeds->Picked()));
	}
	if (Look.Stage == EPlantStage::Dead)
	{
		return NSLOCTEXT("Felonious", "SowAgain", "It died. Sow a new seed");
	}
	if (CanCutNow())
	{
		return NSLOCTEXT("Felonious", "CutRipe", "Cut the ripe plant");
	}
	if (CanRaiseLamp())
	{
		return NSLOCTEXT("Felonious", "RaiseLamp", "Raise the lamp, the top is getting close");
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

// A loaded pot comes with its plant. The soil, the plant's look, the lamp's height and its switch
// follow from what the save holds, so none of them needs saving a second time.
void APottedPlant::PickUpWhereItWas()
{
	if (!Growth->WasRestored() || !Growth->GetLook().bHasPlant)
	{
		return;
	}
	bSoil = true;
	bTall = Seeds && Growth->Strain.RowName == Seeds->TallSeed.RowName;
	const FEquipmentRow* Row = LampNumbers();
	if (!Lamp || !Row)
	{
		return;
	}
	// Read first: hanging the lamp tells the plant how the level has the switch.
	const float SavedHeight = Growth->GetLampHeightAboveSoilCm();
	const bool bWasOn = Growth->IsLampOn();
	if (CanMoveLamp() && SavedHeight > 0.f)
	{
		// On a notch its chain has, also when the row changed since.
		HangLampAt(UPlantGrowthComponent::GetLampHeightAfter(*Row, SavedHeight, 0));
	}
	// As it was left: by the timer, or by somebody's hand, which holds until the timer next clicks.
	Lamp->SetOn(bWasOn);
}

void APottedPlant::Sow()
{
	if (Seeds && Growth->ChangeStrain(Seeds->Picked()))
	{
		bTall = Seeds->IsTall();
	}
	if (LampRaises != 0)
	{
		LampRaises = 0;
		HangLamp();
	}
	// Whatever the strain: the timer of the last plant may have left it dark.
	if (Lamp)
	{
		Lamp->SetOn(true);
	}
	Growth->PlantSeed();
}

void APottedPlant::OnHour()
{
	// The timer counts from sowing, by the plant's own age, so a loaded game keeps it.
	if (!Lamp || !Growth->WaitsForLongNights() || Growth->GetLook().Stage == EPlantStage::Dead)
	{
		return;
	}
	const int32 Hours = Growth->GetGameHoursSinceSown();
	// A plug timer only acts as it clicks over, so a hand on the switch holds until then.
	if (Hours % 24 == 12)
	{
		Lamp->SetOn(false);
	}
	else if (Hours % 24 == 0)
	{
		Lamp->SetOn(true);
	}
}

bool APottedPlant::CanRaiseLamp() const
{
	const FPlantLook Look = Growth->GetLook();
	if (!CanMoveLamp() || !Look.bHasPlant || Look.Stage == EPlantStage::Dead)
	{
		return false;
	}
	const FEquipmentRow* Row = LampNumbers();
	const float Above = GetLampHeightCm();
	const bool bHasRoom = UPlantGrowthComponent::GetLampHeightAfter(*Row, Above, 1) > Above + SameHeightCm;
	return bHasRoom && Look.HeightCm > Above - Row->BurnDistanceCm - RaiseAheadCm;
}

APottedPlant* APottedPlant::WithLampPart(const AActor* Thing)
{
	if (!Thing || !Thing->GetWorld())
	{
		return nullptr;
	}
	for (TActorIterator<APottedPlant> It(Thing->GetWorld()); It; ++It)
	{
		if (*It == Thing || It->Lamp.Get() == Thing || It->Hanger.Get() == Thing)
		{
			return *It;
		}
	}
	return nullptr;
}

bool APottedPlant::IsLampPartAt(const FVector& Point) const
{
	// One box around all three: the lamp may have moved since the player's PC looked.
	FBox Parts = GetComponentsBoundingBox();
	for (const AActor* Part : { static_cast<const AActor*>(Lamp.Get()), static_cast<const AActor*>(Hanger.Get()) })
	{
		if (Part)
		{
			Parts += Part->GetComponentsBoundingBox();
		}
	}
	return Parts.IsValid && Parts.ExpandBy(10.f).IsInsideOrOn(Point);
}

bool APottedPlant::CanMoveLamp() const
{
	const FEquipmentRow* Row = LampNumbers();
	return Lamp && Hanger && Row && Row->HangStepCm > 0.f && Row->HangMaxCm > Row->HangMinCm;
}

void APottedPlant::MoveLamp(int32 Notches)
{
	if (!HasAuthority() || !CanMoveLamp())
	{
		return;
	}
	const float From = GetLampHeightCm();
	const float To = UPlantGrowthComponent::GetLampHeightAfter(*LampNumbers(), From, Notches);
	if (!FMath::IsNearlyEqual(From, To, SameHeightCm))
	{
		HangLampAt(To);
	}
}

FText APottedPlant::LampLine() const
{
	if (!CanMoveLamp())
	{
		return FText::GetEmpty();
	}
	const FEquipmentRow* Row = LampNumbers();
	const float Above = GetLampHeightCm();
	const FText Height = FText::AsNumber(FMath::RoundToInt(Above));
	if (UPlantGrowthComponent::GetLampHeightAfter(*Row, Above, 1) <= Above + SameHeightCm)
	{
		return FText::Format(NSLOCTEXT("Felonious", "LampHighest", "[Wheel] Lamp {0} cm above the soil, the highest it goes"), Height);
	}
	if (UPlantGrowthComponent::GetLampHeightAfter(*Row, Above, -1) >= Above - SameHeightCm)
	{
		return FText::Format(NSLOCTEXT("Felonious", "LampLowest", "[Wheel] Lamp {0} cm above the soil, the lowest it goes"), Height);
	}
	return FText::Format(NSLOCTEXT("Felonious", "LampHeight", "[Wheel] Lamp {0} cm above the soil"), Height);
}

void APottedPlant::HangLampAt(float HeightCm)
{
	const float HungZ = LampHungZ.Get(static_cast<float>(Lamp->GetActorLocation().Z));
	const float WantedZ = static_cast<float>(GetActorLocation().Z) + SoilHeightCm + HeightCm;
	const int32 Moved = FMath::RoundToInt((WantedZ - HungZ) / LampNumbers()->HangStepCm);
	if (Moved != LampRaises)
	{
		LampRaises = Moved;
		HangLamp();
	}
}

void APottedPlant::HangLamp()
{
	if (!CanMoveLamp())
	{
		return;
	}
	// A new plant's lamp coming down is several notches, and one rattle.
	if (LampRaises != RaisesHeard)
	{
		RoomSounds::Play(this, TEXT("LampChain_Notch"), Lamp->GetActorLocation());
	}
	RaisesHeard = LampRaises;
	FVector At = Lamp->GetActorLocation();
	if (!LampHungZ.IsSet())
	{
		LampHungZ = At.Z;
	}
	At.Z = LampHungZ.GetValue() + LampRaises * LampNumbers()->HangStepCm;
	Lamp->SetActorLocation(At);
	// The hanger is a metre long at scale 1, from its pivot at the ceiling down to the lamp.
	const FVector Scale = Hanger->GetActorScale3D();
	Hanger->SetActorScale3D(FVector(Scale.X, Scale.Y, FMath::Max(Hanger->GetActorLocation().Z - At.Z, 1.f) / 100.f));
	if (HasAuthority())
	{
		TellPlantAboutLamp();
	}
}

void APottedPlant::OnRep_Tall()
{
	Draw(Growth->GetLook());
}

bool APottedPlant::CanCutNow() const
{
	const EPlantStage Stage = Growth->GetLook().Stage;
	return (Stage == EPlantStage::Ripe || Stage == EPlantStage::Overripe) && Growth->CanHarvest() && Tray && Tray->CanTake();
}

bool APottedPlant::WouldWater() const
{
	const FPlantLook Look = Growth->GetLook();
	return bSoil && Look.bHasPlant && Look.Stage != EPlantStage::Dead && !CanCutNow() && !CanRaiseLamp();
}

bool APottedPlant::HasCan(const APawn* User) const
{
	const AFeloniousCharacter* Who = Cast<AFeloniousCharacter>(User);
	return WateringCanTag.IsNone() || (Who && Who->GetHolding() && Who->GetHolding()->ActorHasTag(WateringCanTag));
}

FText APottedPlant::UsePromptFor(const APawn* User, const FVector& HitAt) const
{
	const FText Prompt = UsePrompt(HitAt);
	return WouldWater() && !HasCan(User)
		? FText::Format(NSLOCTEXT("Felonious", "NeedsCan", "{0} (water it with the watering can)"), Prompt)
		: Prompt;
}

void APottedPlant::UseBy(APawn* User, const FVector& HitAt)
{
	if (!WouldWater() || HasCan(User))
	{
		Use(HitAt);
	}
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
			Sow();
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
	if (CanRaiseLamp())
	{
		MoveLamp(FMath::Max(FMath::RoundToInt(RaiseCm / LampNumbers()->HangStepCm), 1));
		return;
	}
	Growth->AddWater(PourShare);
	MulticastPoured();
}

void APottedPlant::MulticastPoured_Implementation()
{
	if (PourSound)
	{
		RoomSounds::PlayWave(this, PourSound, GetActorLocation());
	}
	Stream->SetVisibility(true);
	GetWorldTimerManager().SetTimer(PourEnds, FTimerDelegate::CreateWeakLambda(this, [this]
	{
		Stream->SetVisibility(false);
		RoomSounds::Play(this, TEXT("PourWater_Stop"), GetActorLocation());
	}), PourSeconds, false);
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
	const bool bSpills = bSoil && WaterLevel > SoakedSoil;
	if (bSpills && !Puddle->IsVisible())
	{
		RoomSounds::Play(this, TEXT("PotDrips"), GetActorLocation());
	}
	Puddle->SetVisibility(bSpills);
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
	const bool bSeed = Look.bHasPlant && Look.Stage == EPlantStage::Seed;
	if (bSeed && !bSeedShown)
	{
		RoomSounds::Play(this, TEXT("SeedPat"), GetActorLocation());
	}
	bSeedShown = bSeed;

	const FPlantStageMeshes* Stage = nullptr;
	switch (Look.Stage)
	{
	case EPlantStage::Seedling: Stage = &Seedling; break;
	case EPlantStage::Vegetative: Stage = bTall ? &TallVegetative : &Vegetative; break;
	case EPlantStage::Flowering: Stage = bTall ? &TallFlowering : &Flowering; break;
	case EPlantStage::Ripe:
	case EPlantStage::Overripe: Stage = bTall ? &TallRipe : &Ripe; break;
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
			Look.Stage == EPlantStage::Overripe && (bTall ? TallOverripe : OverripePlant) ? (bTall ? TallOverripe : OverripePlant).Get() :
			Look.TipBurn > ShownTipBurn && Stage->Burnt ? Stage->Burnt.Get() :
			Look.Yellowing > ShownYellowing && Stage->Hungry ? Stage->Hungry.Get() :
			Stage->Well.Get();
		// Sized by the standing plant, so a drooping one doesn't swell to make up its lost height.
		Scale = ScaleForHeight(Stage->Well ? Stage->Well.Get() : Mesh, Look.HeightCm, Stage->MinScale, Stage->MaxScale);
	}
	PlantMesh->SetStaticMesh(Mesh);
	// The height already holds what the stretching added, so only the width shows how thin it got.
	const float Stretched = FMath::Clamp((Look.Legginess - StretchShowsFrom) / FMath::Max(1.f - StretchShowsFrom, UE_KINDA_SMALL_NUMBER), 0.f, 1.f);
	const float Wide = Scale * FMath::Lerp(1.f, StretchedWidth, Stretched);
	PlantMesh->SetRelativeScale3D(FVector(Wide, Wide, Scale));
	DrawSoil(Look.WaterLevel);
}
