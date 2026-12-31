#include "Products/PocketScale.h"

#include "Audio/RoomSoundsComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Economy/EconomyDataRows.h"
#include "Engine/DataTable.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Growing/PlantDataRows.h"
#include "Growing/ProductBatchComponent.h"
#include "Interact/TrimTray.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"
#include "Player/FeloniousCharacter.h"
#include "Products/Baggie.h"
#include "Products/Lettering.h"
#include "Products/ScaleUserComponent.h"
#include "Products/StashJar.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	// SM_Scale_Pocket, from its middle: the pan and the screen, in cm.
	const FVector PanMiddle(-2.6f, 0.f, 2.3f);
	const FVector ScreenMiddle(3.6f, -1.25f, 2.1f);
	constexpr float ScreenWideCm = 3.2f;
	constexpr float DigitCm = 1.5f;

	constexpr float GramsPerPanBud = 0.5f; // so a small bag still shows something
	constexpr float BesideCm = 110.f;        // the far corner of the table from the scale
	constexpr float SameSurfaceCm = 15.f;
	constexpr float BeepAfterSeconds = 0.5f;

	// Where bags go, from the scale: two rows right of it, clear of the watering can and the box of baggies.
	const FVector2D BagSpots[] = { { 20.f, -5.f }, { 12.f, -5.f }, { 20.f, -16.f }, { 12.f, -16.f },
		{ 20.f, -27.f }, { 12.f, -27.f }, { 20.f, -38.f }, { 12.f, -38.f } };
	const FVector BagHalf(3.75f, 5.f, 0.8f);
	constexpr float BagApartCm = 1.7f; // stacked
	constexpr int32 MostLayers = 20;
}

APocketScale::APocketScale()
{
	bReplicates = true;
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.25f;
	GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);

	Weighing = CreateDefaultSubobject<UWeighingComponent>(TEXT("Weighing"));

	PanBuds = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("PanBuds"));
	PanBuds->SetupAttachment(GetStaticMeshComponent());
	PanBuds->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// Glowing digits on the dark screen, so it reads at night. The material is the star names', which lights itself.
	Readout = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Readout"));
	Readout->SetupAttachment(GetStaticMeshComponent());
	Lettering::LayFlat(*Readout, ScreenMiddle, DigitCm);
	Readout->SetTextRenderColor(FColor(143, 255, 130));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Glow(TEXT("/Game/FeloniousActivity/Environment/Sky/M_SkyText.M_SkyText"));
	Readout->SetTextMaterial(Glow.Object);

	CloseUp = CreateDefaultSubobject<UCameraComponent>(TEXT("CloseUp"));
	CloseUp->SetupAttachment(GetStaticMeshComponent());
	const FVector From(-10.f, 45.f, 65.f);
	const FVector At(-10.f, -13.f, 0.f);
	CloseUp->SetRelativeLocationAndRotation(From, (At - From).Rotation());
	CloseUp->SetFieldOfView(65.f);
}

void APocketScale::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(APocketScale, User);
}

void APocketScale::BeginPlay()
{
	Super::BeginPlay();
	Weighing->OnViewChanged.AddUniqueDynamic(this, &APocketScale::HandleView);
	Draw(Weighing->GetView());
	if (HasAuthority())
	{
		// The bags from the save. Where they were carried to isn't in it, so they lie by the scale again.
		for (const int32 BagId : Weighing->GetBagIds())
		{
			LayBag(BagId);
		}
	}
}

FText APocketScale::UsePrompt(const FVector& HitAt) const
{
	return NSLOCTEXT("Felonious", "UseScale", "Weigh and bag");
}

FText APocketScale::WhyNot(const APawn* Asking, const FVector& HitAt) const
{
	const AFeloniousCharacter* Who = Cast<AFeloniousCharacter>(Asking);
	if (User && User != Who)
	{
		return NSLOCTEXT("Felonious", "InUse", "In use");
	}
	if (const AHoldable* Held = Who ? Who->GetHolding() : nullptr)
	{
		return FText::Format(NSLOCTEXT("Felonious", "PutDownFirst", "Put down the {0} first"), Held->Name);
	}
	return FindBuds().IsEmpty() ? NSLOCTEXT("Felonious", "NothingToWeigh", "Nothing to weigh yet") : FText::GetEmpty();
}

void APocketScale::UseBy(APawn* Asking, const FVector& HitAt)
{
	AFeloniousCharacter* Who = Cast<AFeloniousCharacter>(Asking);
	if (HasAuthority() && Who && WhyNot(Who, HitAt).IsEmpty())
	{
		SetUser(Who);
	}
}

void APocketScale::Free()
{
	SetUser(nullptr);
}

void APocketScale::SetUser(AFeloniousCharacter* Now)
{
	if (HasAuthority() && User != Now)
	{
		User = Now;
		OnRep_User();
		ForceNetUpdate();
	}
}

void APocketScale::OnRep_User()
{
	AFeloniousCharacter* Before = ShownUser.Get();
	if (Before == User)
	{
		return;
	}
	if (Before && Before->IsLocallyControlled())
	{
		Before->GetScaleUser()->Leave();
	}
	ShownUser = User;
	if (User && User->IsLocallyControlled())
	{
		User->GetScaleUser()->Enter(this);
	}
}

void APocketScale::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!HasAuthority())
	{
		return;
	}
	// Whoever left the game, or was moved away, isn't weighing any more.
	if (User && (!IsValid(User) || !User->GetController() || !User->CanReach(GetActorLocation())))
	{
		Free();
	}
	// A jar carried off takes its buds along.
	UProductBatchComponent* OnPan = Weighing->GetView().Source;
	if (OnPan && !FindBuds().Contains(OnPan))
	{
		Weighing->EmptyPan();
	}
}

bool APocketScale::IsBeside(const AActor& Thing) const
{
	const FVector Apart = Thing.GetActorLocation() - GetActorLocation();
	return Apart.Size2D() <= BesideCm && FMath::Abs(Apart.Z) <= SameSurfaceCm;
}

TArray<UProductBatchComponent*> APocketScale::FindBuds() const
{
	TArray<UProductBatchComponent*> Found;
	for (TActorIterator<ATrimTray> Tray(GetWorld()); Tray; ++Tray)
	{
		if (Tray->GetSnipsLeft() == 0 && Tray->GetBatch()->HasProduct() && IsBeside(**Tray))
		{
			Found.Add(Tray->GetBatch());
		}
	}
	for (TActorIterator<AStashJar> Jar(GetWorld()); Jar; ++Jar)
	{
		if (!Jar->GetState().Holder && Jar->GetBatch()->HasProduct() && IsBeside(**Jar))
		{
			Found.Add(Jar->GetBatch());
		}
	}
	return Found;
}

FText APocketScale::NameOf(FName Product) const
{
	if (Product == AStashJar::Product)
	{
		return AStashJar::ProductName();
	}
	static const FString Context(TEXT("APocketScale"));
	const FPlantStrainRow* Strain = Strains && !Product.IsNone() ? Strains->FindRow<FPlantStrainRow>(Product, Context) : nullptr;
	return Strain ? Strain->DisplayName : FText::FromName(Product);
}

float APocketScale::GramsOnPan(const UProductBatchComponent& Buds)
{
	for (TActorIterator<APocketScale> Scale(Buds.GetWorld()); Scale; ++Scale)
	{
		const FScaleView Seen = Scale->Weighing->GetView();
		if (Seen.Source == &Buds)
		{
			return Seen.bNothingLeft ? Buds.GetView().WeightGrams : Seen.ReadingGrams;
		}
	}
	return 0.f;
}

void APocketScale::Add(UProductBatchComponent* From, EScaleGrab Grab)
{
	if (HasAuthority() && FindBuds().Contains(From))
	{
		Weighing->AddBuds(From, Grab);
	}
}

void APocketScale::TakeBack(EScaleGrab Grab)
{
	if (HasAuthority())
	{
		Weighing->TakeBack(Grab);
	}
}

void APocketScale::Seal(FName Size, float SeenGrams)
{
	int32 BagId = 0;
	if (HasAuthority() && FindBuds().Contains(Weighing->GetView().Source) && Weighing->Seal(Size, SeenGrams, BagId) == EScaleAnswer::Done)
	{
		LayBag(BagId);
	}
}

void APocketScale::LayBag(int32 BagId)
{
	const SaveSim::FBagSave* Bag = Weighing->FindBag(BagId);
	if (!Bag)
	{
		return;
	}
	FActorSpawnParameters How;
	How.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	How.Owner = this;
	ABaggie* Made = GetWorld()->SpawnActor<ABaggie>(FindBagSpot(), FRotator::ZeroRotator, How);
	if (!Made)
	{
		return;
	}
	static const FString Context(TEXT("APocketScale"));
	const FPackageSizeRow* Size = Weighing->PackageSizes->FindRow<FPackageSizeRow>(Weighing->GetSizeOf(*Bag), Context);
	FBagLabel Label;
	Label.Product = NameOf(FName(UTF8_TO_TCHAR(Bag->ProductKey.c_str())));
	Label.Size = Size ? Size->DisplayName : FText::GetEmpty();
	Label.Mesh = BagMesh;
	Made->Fill(Weighing, BagId, Label);
}

FVector APocketScale::FindBagSpot() const
{
	const FVector Home = GetActorLocation();
	FVector Spot = Home;
	for (int32 Layer = 0; Layer < MostLayers; ++Layer)
	{
		for (const FVector2D& From : BagSpots)
		{
			Spot = Home + FVector(From, Layer * BagApartCm);
			const FBox Room = FBox(Spot - FVector(BagHalf.X, BagHalf.Y, 0.f), Spot + FVector(BagHalf.X, BagHalf.Y, 2.f * BagHalf.Z)).ExpandBy(-0.2f);
			bool bFree = true;
			for (TActorIterator<AHoldable> Thing(GetWorld()); Thing && bFree; ++Thing)
			{
				bFree = Thing->GetState().Holder || !Thing->GetStaticMeshComponent()->Bounds.GetBox().Intersect(Room);
			}
			if (bFree)
			{
				return Spot;
			}
		}
	}
	return Spot;
}

void APocketScale::HandleView(const FScaleView& Seen)
{
	if (bDrawn)
	{
		if (Seen.BaggiesLeft < Shown.BaggiesLeft)
		{
			Play(SealSounds);
		}
		else if (Seen.ReadingGrams != Shown.ReadingGrams || Seen.Source != Shown.Source)
		{
			Play(TapSounds);
			GetWorldTimerManager().SetTimer(BeepTimer, this, &APocketScale::Beep, BeepAfterSeconds, false);
		}
	}
	Draw(Seen);
}

void APocketScale::Draw(const FScaleView& Seen)
{
	Shown = Seen;
	bDrawn = true;

	FNumberFormattingOptions Tenths;
	Tenths.MinimumFractionalDigits = 1;
	Tenths.MaximumFractionalDigits = 1;
	Lettering::Write(*Readout, FText::Format(NSLOCTEXT("Felonious", "Grams", "{0} g"), FText::AsNumber(Seen.ReadingGrams, &Tenths)), ScreenWideCm);

	const int32 Buds = Seen.Source ? FMath::Max(1, FMath::RoundToInt32(Seen.ReadingGrams / GramsPerPanBud)) : 0;
	if (PanBuds->GetStaticMesh() != BudMesh)
	{
		PanBuds->SetStaticMesh(BudMesh);
	}
	if (PanBuds->GetInstanceCount() != Buds)
	{
		PanBuds->ClearInstances();
		for (int32 i = 0; i < Buds; ++i)
		{
			// A heap: rings of five on top of each other, each a little smaller, lying every which way.
			const int32 Ring = i / 5;
			const float Turn = 72.f * (i % 5) + 36.f * Ring;
			const FVector Out = FRotator(0.f, Turn, 0.f).Vector() * FMath::Max(1.4f - 0.25f * Ring, 0.3f);
			PanBuds->AddInstance(FTransform(FRotator(90.f, Turn + 100.f, 0.f), PanMiddle + Out + FVector(0.f, 0.f, 0.6f + 0.8f * Ring), FVector(0.6f)));
		}
	}
}

void APocketScale::Play(const TArray<TObjectPtr<USoundBase>>& Sounds) const
{
	if (!Sounds.IsEmpty())
	{
		RoomSounds::PlayWave(this, Sounds[FMath::RandHelper(Sounds.Num())], GetActorLocation());
	}
}

void APocketScale::Beep()
{
	RoomSounds::Play(this, TEXT("ScaleBeep"), GetActorLocation());
}
