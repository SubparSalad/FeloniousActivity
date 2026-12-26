#include "Interact/TrimTray.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Growing/PlantGrowthComponent.h"
#include "Growing/ProductBatchComponent.h"
#include "Interact/PottedPlant.h"
#include "Net/UnrealNetwork.h"

namespace
{
	// The tray's inside is 40 x 30 cm and its floor about 1 cm above its base.
	constexpr float FloorCm = 1.f;
	constexpr float BranchLongCm = 34.f;
	constexpr float GramsPerBudShown = 1.2f; // about what a bud of that size weighs dry
	constexpr int32 MostBudsShown = 30;
}

ATrimTray::ATrimTray()
{
	bReplicates = true;
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.5f;
	GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);

	Branch = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Branch"));
	Leaves = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Leaves"));
	Buds = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Buds"));
	for (UStaticMeshComponent* Part : { Branch.Get(), Leaves.Get(), static_cast<UStaticMeshComponent*>(Buds.Get()) })
	{
		Part->SetupAttachment(GetStaticMeshComponent());
		Part->SetMobility(EComponentMobility::Movable);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetVisibility(false);
	}

	Batch = CreateDefaultSubobject<UProductBatchComponent>(TEXT("Batch"));
	// The demo's clock, as the pot has: the buds dry while you play.
	Batch->bRunOwnClock = true;
	Batch->RealSecondsPerGameHour = 5.f;
}

void ATrimTray::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ATrimTray, CutMesh);
	DOREPLIFETIME(ATrimTray, SnipsLeft);
	DOREPLIFETIME(ATrimTray, BudCount);
}

bool ATrimTray::CanTake() const
{
	return Batch->CanTakeHarvest();
}

bool ATrimTray::TakeCut(APottedPlant& From)
{
	UPlantGrowthComponent* Growth = From.GetGrowth();
	if (!HasAuthority() || !CanTake() || !Growth->CanHarvest())
	{
		return false;
	}
	// Read before the cut: it empties the pot, and the pot draws that at once.
	UStaticMesh* Standing = From.GetPlantMesh()->GetStaticMesh();
	if (!Growth->HarvestInto(Batch))
	{
		return false;
	}
	CutMesh = Standing;
	SnipsLeft = Snips;
	BudCount = FMath::Clamp(FMath::RoundToInt(Batch->GetView().WeightGrams / GramsPerBudShown), 3, MostBudsShown);
	Draw();
	return true;
}

FText ATrimTray::UsePrompt(const FVector& HitAt) const
{
	if (!Batch->HasProduct())
	{
		if (!Pot || !CanTake() || !Pot->GetGrowth()->CanHarvest())
		{
			return FText::GetEmpty();
		}
		return Pot->GetGrowth()->GetLook().Stage == EPlantStage::Flowering
			? NSLOCTEXT("Felonious", "CutEarly", "Cut the plant early (still flowering)")
			: NSLOCTEXT("Felonious", "CutRipe", "Cut the ripe plant");
	}
	if (SnipsLeft > 0)
	{
		return FText::Format(NSLOCTEXT("Felonious", "Trim", "Trim the buds ({0} to go)"), SnipsLeft);
	}
	const FProductBatchView View = Batch->GetView();
	FNumberFormattingOptions OneDecimal;
	OneDecimal.MaximumFractionalDigits = 1;
	return FText::Format(NSLOCTEXT("Felonious", "TrayWeight", "Buds on the tray: {0} g, {1}"),
		FText::AsNumber(View.WeightGrams, &OneDecimal),
		View.Moisture > 0.15f ? NSLOCTEXT("Felonious", "BudsWet", "still drying") : NSLOCTEXT("Felonious", "BudsDry", "dry"));
}

void ATrimTray::Use(const FVector& HitAt)
{
	if (!HasAuthority())
	{
		return;
	}
	if (!Batch->HasProduct())
	{
		if (Pot)
		{
			TakeCut(*Pot);
		}
	}
	else if (SnipsLeft > 0)
	{
		--SnipsLeft;
		Draw();
	}
}

void ATrimTray::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Draw();
}

void ATrimTray::Draw()
{
	const bool bFull = Batch->HasProduct();
	const bool bUncut = bFull && SnipsLeft > 0;

	Branch->SetVisibility(bUncut);
	if (bUncut && CutMesh)
	{
		// Laid on its side, top toward the tray's far end, pressed flat by its own weight.
		const FBox Box = CutMesh->GetBoundingBox();
		const float Size = BranchLongCm / FMath::Max(Box.Max.Z, 1.f);
		Branch->SetStaticMesh(CutMesh);
		Branch->SetRelativeScale3D(FVector(0.3f * Size, 0.8f * Size, Size));
		Branch->SetRelativeLocationAndRotation(FVector(-0.5f * BranchLongCm, 0.f, FloorCm - 0.3f * Size * Box.Min.X),
			FRotator(-90.f, 0.f, 0.f));
	}

	// The trimmed leaves heap up in a corner as you go.
	const float Trimmed = bFull ? 1.f - static_cast<float>(SnipsLeft) / Snips : 0.f;
	Leaves->SetVisibility(Trimmed > 0.f);
	Leaves->SetStaticMesh(TrimPileMesh);
	Leaves->SetRelativeScale3D(FVector(FMath::Max(Trimmed, 0.1f)));
	Leaves->SetRelativeLocation(FVector(11.f, -6.f, FloorCm));

	// Buds come off as you trim, laid out in rows. The heap keeps off them.
	const int32 Shown = bFull ? FMath::RoundToInt(BudCount * Trimmed) : 0;
	Buds->SetVisibility(Shown > 0);
	Buds->SetStaticMesh(BudMesh);
	if (Buds->GetInstanceCount() != Shown)
	{
		Buds->ClearInstances();
		for (int32 i = 0; i < Shown; ++i)
		{
			const FVector At(-15.f + 5.f * (i % 5) + 0.6f * (i % 3), -10.f + 3.8f * (i / 5), FloorCm + 1.2f);
			Buds->AddInstance(FTransform(FRotator(90.f, 37.f * i, 0.f), At));
		}
	}
}
