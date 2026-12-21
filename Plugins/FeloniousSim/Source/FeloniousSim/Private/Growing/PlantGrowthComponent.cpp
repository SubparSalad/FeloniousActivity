// A plant in a pot. See PlantGrowthComponent.h.

#include "Growing/PlantGrowthComponent.h"

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Growing/PlantModelColumns.h"
#include "Growing/ProductBatchComponent.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"

UPlantGrowthComponent::UPlantGrowthComponent()
{
	// The plant changes once per in-game hour, never per frame.
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UPlantGrowthComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;
	DOREPLIFETIME_WITH_PARAMS_FAST(UPlantGrowthComponent, Look, Params);
}

void UPlantGrowthComponent::BeginPlay()
{
	Super::BeginPlay();
	if (!HasServerAuthority())
	{
		return;
	}

	LoadRows();
	if (bStartPlanted)
	{
		PlantSeed();
	}
	else
	{
		PublishLook();
	}

	if (bRunOwnClock)
	{
		if (RealSecondsPerGameHour > 0.f)
		{
			GetWorld()->GetTimerManager().SetTimer(TestClockTimer, this, &UPlantGrowthComponent::TickTestClock, RealSecondsPerGameHour, true);
		}
		else
		{
			ReportProblem(TEXT("Run Own Clock is on but Real Seconds Per Game Hour is 0, so the plant won't grow."));
		}
	}
}

void UPlantGrowthComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(TestClockTimer);
	}
	Super::EndPlay(EndPlayReason);
}

bool UPlantGrowthComponent::HasServerAuthority() const
{
	const AActor* Owner = GetOwner();
	return Owner != nullptr && Owner->HasAuthority();
}

void UPlantGrowthComponent::ReportProblem(const FString& Message) const
{
	const FString Full = FString::Printf(TEXT("%s: %s"), *GetPathNameSafe(this), *Message);
	UE_LOG(LogFeloniousSim, Error, TEXT("%s"), *Full);
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(INDEX_NONE, 10.f, FColor::Red, Full);
	}
}

bool UPlantGrowthComponent::LoadRows()
{
	bRowsLoaded = false;
	static const FString Context(TEXT("UPlantGrowthComponent"));
	const FPlantStrainRow* StrainRow = Strain.GetRow<FPlantStrainRow>(Context);
	const FPlantRulesRow* RulesRow = Rules.GetRow<FPlantRulesRow>(Context);
	if (StrainRow == nullptr || RulesRow == nullptr)
	{
		ReportProblem(TEXT("pick a Strain row from DT_PlantStrains and a Rules row from DT_PlantRules in the Details panel."));
		return false;
	}

	ModelStrain = StrainRow->ToModel();
	ModelRules = RulesRow->ToModel();

	int32 Problems = 0;
	const auto Report = [this, &Problems](const char* Column, const char* Problem)
	{
		ReportProblem(FString::Printf(TEXT("data table column %s %s."), *FString(Column), *FString(Problem)));
		++Problems;
	};
	PlantSim::ValidateStrain(ModelStrain, Report);
	PlantSim::ValidateRules(ModelRules, Report);
	bRowsLoaded = Problems == 0;
	return bRowsLoaded;
}

void UPlantGrowthComponent::PlantSeed()
{
	if (!HasServerAuthority() || !bRowsLoaded)
	{
		return;
	}
	Model = PlantSim::NewPlant(ModelRules);
	bHasPlant = true;
	PublishLook();
}

void UPlantGrowthComponent::AdvanceGameHours(int32 Hours)
{
	if (!HasServerAuthority() || !bRowsLoaded || !bHasPlant)
	{
		return;
	}

	const PlantSim::FLamp ModelLamp{ Lamp.LightOutput, Lamp.BestDistanceCm, Lamp.BurnDistanceCm };
	for (int32 Hour = 0; Hour < Hours; ++Hour)
	{
		const float DistanceCm = LampHeightAboveSoilCm - PlantSim::HeightCm(Model, ModelStrain, ModelRules);
		const PlantSim::FLight Light = PlantSim::LightAtCanopy(ModelLamp, bLampOn, DistanceCm);
		const uint32 Events = PlantSim::AdvanceGameHour(Model, ModelStrain, ModelRules, Light);

		if (Events & PlantSim::Event::StageChanged)
		{
			OnStageChanged.Broadcast(static_cast<EPlantStage>(Model.Stage));
		}
		if (Events & PlantSim::Event::Died)
		{
			OnPlantDied.Broadcast();
		}
		if (Events & PlantSim::Event::BecameThirsty)
		{
			OnPlantThirsty.Broadcast();
		}
		if (Events & PlantSim::Event::BecameHungry)
		{
			OnPlantHungry.Broadcast();
		}
		OnSmell.Broadcast(PlantSim::SmellOf(Model, ModelStrain, ModelRules));
	}
	PublishLook();
}

void UPlantGrowthComponent::AddWater(float PotShare)
{
	if (!HasServerAuthority() || !bRowsLoaded || !bHasPlant)
	{
		return;
	}
	PlantSim::Water(Model, ModelRules, PotShare);
	PublishLook();
}

void UPlantGrowthComponent::AddFeed(float Amount)
{
	if (!HasServerAuthority() || !bRowsLoaded || !bHasPlant)
	{
		return;
	}
	PlantSim::Feed(Model, Amount);
	PublishLook();
}

void UPlantGrowthComponent::SetLamp(const FGrowLampLight& InLamp, float InLampHeightAboveSoilCm, bool bInLampOn)
{
	if (!HasServerAuthority())
	{
		return;
	}
	Lamp = InLamp;
	LampHeightAboveSoilCm = InLampHeightAboveSoilCm;
	bLampOn = bInLampOn;
}

bool UPlantGrowthComponent::HarvestInto(UProductBatchComponent* Batch, float TrimQuality)
{
	if (!HasServerAuthority() || !bRowsLoaded || !bHasPlant || Batch == nullptr || Batch->HasProduct())
	{
		return false;
	}

	PlantSim::FBatch Cut;
	const float Trim = TrimQuality >= 0.f ? TrimQuality : ModelRules.DefaultTrimQuality;
	if (!PlantSim::Harvest(Model, ModelStrain, ModelRules, Trim, Cut))
	{
		return false;
	}
	if (!Batch->ReceiveHarvest(Cut, Rules))
	{
		return false;
	}

	Model = PlantSim::FPlant();
	bHasPlant = false;
	PublishLook();
	return true;
}

bool UPlantGrowthComponent::CanHarvest() const
{
	if (!Look.bHasPlant)
	{
		return false;
	}
	return (Look.Stage == EPlantStage::Flowering && Look.BudFill > 0.f)
		|| Look.Stage == EPlantStage::Ripe
		|| Look.Stage == EPlantStage::Overripe;
}

void UPlantGrowthComponent::DebugSetStressAndHealth(float Stress, float Health)
{
	if (!HasServerAuthority() || !bHasPlant)
	{
		return;
	}
	Model.Stress = FMath::Clamp(Stress, 0.f, 1.f);
	Model.Health = FMath::Clamp(Health, 0.f, 1.f);
	PublishLook();
}

void UPlantGrowthComponent::TickTestClock()
{
	AdvanceGameHours(1);
}

void UPlantGrowthComponent::PublishLook()
{
	Look = bHasPlant ? FPlantLook::FromModel(PlantSim::LookOf(Model, ModelStrain, ModelRules)) : FPlantLook();
	MARK_PROPERTY_DIRTY_FROM_NAME(UPlantGrowthComponent, Look, this);
	OnLookChanged.Broadcast(Look);
}

void UPlantGrowthComponent::OnRep_Look()
{
	OnLookChanged.Broadcast(Look);
}
