// A batch of harvested buds. See ProductBatchComponent.h.

#include "Growing/ProductBatchComponent.h"

#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"

UProductBatchComponent::UProductBatchComponent()
{
	// Drying and curing change once per in-game hour, never per frame.
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UProductBatchComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;
	DOREPLIFETIME_WITH_PARAMS_FAST(UProductBatchComponent, View, Params);
}

void UProductBatchComponent::BeginPlay()
{
	Super::BeginPlay();
	if (!HasServerAuthority())
	{
		return;
	}
	PublishView();
	if (bRunOwnClock && RealSecondsPerGameHour > 0.f)
	{
		GetWorld()->GetTimerManager().SetTimer(TestClockTimer, this, &UProductBatchComponent::TickTestClock, RealSecondsPerGameHour, true);
	}
}

void UProductBatchComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(TestClockTimer);
	}
	Super::EndPlay(EndPlayReason);
}

bool UProductBatchComponent::HasServerAuthority() const
{
	const AActor* Owner = GetOwner();
	return Owner != nullptr && Owner->HasAuthority();
}

bool UProductBatchComponent::ReceiveHarvest(const PlantSim::FBatch& Cut, const FDataTableRowHandle& RulesRow)
{
	if (!HasServerAuthority() || bHasBatch)
	{
		return false;
	}
	static const FString Context(TEXT("UProductBatchComponent"));
	const FPlantRulesRow* Row = RulesRow.GetRow<FPlantRulesRow>(Context);
	if (Row == nullptr)
	{
		UE_LOG(LogFeloniousSim, Error, TEXT("%s: the harvest came without a Rules row."), *GetPathNameSafe(this));
		return false;
	}
	ModelRules = Row->ToModel();
	Model = Cut;
	bHasBatch = true;
	PublishView();
	return true;
}

void UProductBatchComponent::AdvanceGameHours(int32 Hours)
{
	if (!HasServerAuthority() || !bHasBatch)
	{
		return;
	}
	for (int32 Hour = 0; Hour < Hours; ++Hour)
	{
		PlantSim::AdvanceBatchGameHour(Model, ModelRules, DryingSpeed);
		OnSmell.Broadcast(PlantSim::SmellOf(Model, ModelRules));
	}
	PublishView();
}

void UProductBatchComponent::MoveToJar()
{
	if (!HasServerAuthority() || !bHasBatch)
	{
		return;
	}
	PlantSim::MoveToJar(Model);
	PublishView();
}

void UProductBatchComponent::Burp()
{
	if (!HasServerAuthority() || !bHasBatch)
	{
		return;
	}
	PlantSim::Burp(Model, ModelRules);
	PublishView();
}

FPlantQualityReport UProductBatchComponent::GetQualityReport() const
{
	if (!bHasBatch)
	{
		return FPlantQualityReport();
	}
	return FPlantQualityReport::FromModel(PlantSim::GradeBatch(Model, ModelRules));
}

float UProductBatchComponent::TakeProduct(float Grams, FPlantQualityReport& Report)
{
	Report = FPlantQualityReport();
	if (!HasServerAuthority() || !bHasBatch)
	{
		return 0.f;
	}
	const FPlantQualityReport Whole = FPlantQualityReport::FromModel(PlantSim::GradeBatch(Model, ModelRules));
	const float Taken = PlantSim::TakeGrams(Model, Grams);
	if (Taken <= 0.f)
	{
		return 0.f;
	}
	Report = Whole;
	Report.WeightGrams = Taken;
	if (Model.DryGrams <= 0.f)
	{
		Model = PlantSim::FBatch();
		bHasBatch = false;
	}
	PublishView();
	return Taken;
}

void UProductBatchComponent::TickTestClock()
{
	AdvanceGameHours(1);
}

void UProductBatchComponent::PublishView()
{
	FProductBatchView NewView;
	if (bHasBatch)
	{
		NewView.Stage = Model.Stage == PlantSim::EBatchStage::Curing ? EProductBatchStage::Curing : EProductBatchStage::Drying;
		NewView.WeightGrams = PlantSim::WeightGrams(Model);
		NewView.Moisture = Model.Moisture;
	}
	View = NewView;
	MARK_PROPERTY_DIRTY_FROM_NAME(UProductBatchComponent, View, this);
	OnViewChanged.Broadcast(View);
}

void UProductBatchComponent::OnRep_View()
{
	OnViewChanged.Broadcast(View);
}
