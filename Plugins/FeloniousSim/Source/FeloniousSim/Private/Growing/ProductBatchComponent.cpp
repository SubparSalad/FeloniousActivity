// A batch of harvested buds. See ProductBatchComponent.h.

#include "Growing/ProductBatchComponent.h"

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Net/UnrealNetwork.h"
#include "Saving/SaveGameSubsystem.h"
#include "Saving/SaveSections.h"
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
	if (!(bSaveAndLoad && RestoreFromSave()))
	{
		PublishView();
	}
	if (bRunOwnClock)
	{
		if (RealSecondsPerGameHour > 0.f)
		{
			GetWorld()->GetTimerManager().SetTimer(TestClockTimer, this, &UProductBatchComponent::TickTestClock, RealSecondsPerGameHour, true);
		}
		else
		{
			ReportProblem(TEXT("Run Own Clock is on but Real Seconds Per Game Hour is 0, so the buds won't dry."));
		}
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
	// An actor that doesn't replicate has authority on every machine, a guest's too.
	// So also ask that this isn't a guest's copy, or each guest would run a game of their own.
	const AActor* Owner = GetOwner();
	return Owner != nullptr && Owner->HasAuthority() && GetNetMode() != NM_Client;
}

void UProductBatchComponent::ReportProblem(const FString& Message) const
{
	const FString Full = FString::Printf(TEXT("%s: %s"), *GetPathNameSafe(this), *Message);
	UE_LOG(LogFeloniousSim, Error, TEXT("%s"), *Full);
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(INDEX_NONE, 10.f, FColor::Red, Full);
	}
}

bool UProductBatchComponent::ReceiveHarvest(const PlantSim::FBatch& Cut, const FDataTableRowHandle& RulesRow)
{
	if (!HasServerAuthority() || bHasBatch)
	{
		return false;
	}
	if (bKeepSaveUntouched)
	{
		// The save still holds the buds that couldn't be loaded, and it is never written over.
		// A harvest taken now would empty the pot in the save and be lost itself.
		ReportProblem(TEXT("the buds saved here couldn't be loaded, so nothing new can be hung here and the plant stays in its pot. Fix what the earlier message names, then press Play again."));
		return false;
	}
	static const FString Context(TEXT("UProductBatchComponent"));
	const FPlantRulesRow* Row = RulesRow.GetRow<FPlantRulesRow>(Context);
	if (Row == nullptr)
	{
		ReportProblem(TEXT("the harvest came without a Rules row."));
		return false;
	}
	if (bSaveAndLoad && (RulesTable == nullptr || RulesTable->FindRow<FPlantRulesRow>(RulesRow.RowName, Context) == nullptr))
	{
		// Loading looks the row up in Rules Table. Without it these buds would be saved and never load back.
		ReportProblem(FString::Printf(TEXT("Save And Load is on, but Rules Table doesn't hold the row %s, so the buds couldn't be loaded back. The plant stays in its pot. Set Rules Table to DT_PlantRules in the Details panel."),
			*RulesRow.RowName.ToString()));
		return false;
	}
	ModelRules = Row->ToModel();
	ModelRulesRow = RulesRow.RowName;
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

	// Every change to the batch ends here, so this is where it gets saved.
	WriteToSave();
}

FString UProductBatchComponent::GetSaveKey() const
{
	return SaveId.IsEmpty() ? GetNameSafe(GetOwner()) : SaveId;
}

bool UProductBatchComponent::RestoreFromSave()
{
	USaveGameSubsystem* Save = USaveGameSubsystem::Get(this);
	SaveRun = Save ? Save->GetRunNumber() : -1; // this is the run the container belongs to from here on
	const SaveSim::FSection* Section = Save ? Save->FindSection(SaveSim::Section::Batch, GetSaveKey()) : nullptr;
	if (Section == nullptr)
	{
		return false; // a new run, or a container that wasn't in the save yet
	}

	SaveSim::FBatchSave Saved;
	std::string Problem;
	if (!SaveSim::ReadBatch(*Section, Saved, Problem))
	{
		bKeepSaveUntouched = true;
		ReportProblem(FString::Printf(TEXT("couldn't load these buds from the save (%s). The save is left as it is."), UTF8_TO_TCHAR(Problem.c_str())));
		return false;
	}

	if (Saved.bHasBatch)
	{
		const FName RowName(UTF8_TO_TCHAR(Saved.RulesRow.c_str()));
		static const FString Context(TEXT("UProductBatchComponent"));
		const FPlantRulesRow* Row = RulesTable ? RulesTable->FindRow<FPlantRulesRow>(RowName, Context) : nullptr;
		if (Row == nullptr)
		{
			bKeepSaveUntouched = true;
			ReportProblem(FString::Printf(TEXT("the saved buds use rules row %s, which isn't in Rules Table. Set Rules Table to DT_PlantRules in the Details panel. The save is left as it is."),
				*RowName.ToString()));
			return false;
		}
		ModelRules = Row->ToModel();
		ModelRulesRow = RowName;
	}

	Model = Saved.Batch;
	bHasBatch = Saved.bHasBatch;
	PublishView();
	return true;
}

void UProductBatchComponent::WriteToSave()
{
	if (!bSaveAndLoad || bKeepSaveUntouched || !HasServerAuthority())
	{
		return;
	}
	USaveGameSubsystem* Save = USaveGameSubsystem::Get(this);
	if (Save == nullptr)
	{
		return;
	}

	SaveSim::FBatchSave Container;
	Container.bHasBatch = bHasBatch;
	Container.RulesRow = bHasBatch ? std::string(TCHAR_TO_UTF8(*ModelRulesRow.ToString())) : std::string();
	Container.Batch = Model;
	Save->WriteSection(SaveSim::Section::Batch, GetSaveKey(), SaveSim::WriteBatch(Container), SaveRun);
}

void UProductBatchComponent::OnRep_View()
{
	OnViewChanged.Broadcast(View);
}
