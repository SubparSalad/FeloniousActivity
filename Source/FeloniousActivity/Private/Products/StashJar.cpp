#include "Products/StashJar.h"

#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Core/GameRulesRow.h"
#include "Growing/EquipmentRow.h"
#include "Growing/PlantDataRows.h"
#include "Growing/ProductBatchComponent.h"
#include "Products/Lettering.h"
#include "Products/PocketScale.h"
#include "Saving/SaveGameSubsystem.h"

namespace
{
	// The label is on SM_StashJar's lid, 5.6 by 2.2 cm.
	const FVector LidMiddle(0.f, 0.f, 8.6f);
	constexpr float LidWideCm = 5.2f;
	constexpr float LidLetterCm = 0.9f;
}

const FName AStashJar::Product(TEXT("PlumbersChoice"));

FText AStashJar::ProductName()
{
	return NSLOCTEXT("Felonious", "PlumbersChoice", "Plumber's Choice");
}

AStashJar::AStashJar()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.25f;
	Name = NSLOCTEXT("Felonious", "StashJar", "stash jar");
	HandOffset = FVector(40.f, 16.f, 40.f);

	Batch = CreateDefaultSubobject<UProductBatchComponent>(TEXT("Batch"));
	// Dry and jarred already. Curing on the game's clock comes with the version that has it.
	Batch->bFollowsGameClock = false;

	Buds = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Buds"));
	Buds->SetupAttachment(GetStaticMeshComponent());
	Buds->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	Writing = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Writing"));
	Writing->SetupAttachment(GetStaticMeshComponent());
	Lettering::LayFlat(*Writing, LidMiddle, LidLetterCm);
}

void AStashJar::BeginPlay()
{
	// A jar the save doesn't have yet writes itself down empty at Begin Play, and is filled right after. As one save
	// action: a crash in between would otherwise leave a run whose jar never had anything in it.
	FSaveActionScope SaveAction(HasAuthority() ? USaveGameSubsystem::Get(this) : nullptr);
	static const FString Context(TEXT("AStashJar"));
	const FGameRulesRow* Rules = GameRules.GetRow<FGameRulesRow>(Context);
	if (!Rules || !Strains || !Strains->FindRow<FPlantStrainRow>(Rules->StarterStrain, Context) || !PlantRules.GetRow<FPlantRulesRow>(Context)
		|| !LampRow.GetRow<FEquipmentRow>(Context))
	{
		// It can't be filled, so it isn't saved either: the run would otherwise keep its empty jar once the row is put right.
		UE_LOG(LogTemp, Error, TEXT("%s: a table row it is filled from is missing, so it stays empty and isn't saved."), *GetPathName());
		Batch->bSaveAndLoad = false;
		Rules = nullptr;
	}
	Super::BeginPlay();

	Buds->SetStaticMesh(BudsMesh);
	Lettering::Write(*Writing, ProductName(), LidWideCm);
	if (!Rules)
	{
		return;
	}
	FullGrams = Rules->FrontedProductGrams;
	if (HasAuthority() && FullGrams > 0.f && !Batch->WasRestored() && Batch->CanTakeHarvest())
	{
		FDataTableRowHandle Strain;
		Strain.DataTable = Strains;
		Strain.RowName = Rules->StarterStrain;
		Batch->FillStartingJar(Strain, PlantRules, LampRow, FullGrams, Product);
	}
	Draw();
}

void AStashJar::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Draw();
}

void AStashJar::Draw()
{
	const float Left = Batch->GetView().WeightGrams - APocketScale::GramsOnPan(*Batch);
	const float Full = FullGrams > 0.f ? FMath::Clamp(Left / FullGrams, 0.f, 1.f) : 0.f;
	Buds->SetVisibility(Full > 0.01f);
	Buds->SetRelativeScale3D(FVector(1.f, 1.f, FMath::Max(Full, 0.05f)));
}
