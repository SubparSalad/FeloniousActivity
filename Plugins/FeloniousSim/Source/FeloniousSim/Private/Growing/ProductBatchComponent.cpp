// A batch of harvested buds. See ProductBatchComponent.h.

#include "Growing/ProductBatchComponent.h"

#include "Day/DayModel.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Growing/EquipmentRow.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Net/UnrealNetwork.h"
#include "Saving/SaveGameSubsystem.h"
#include "Saving/SaveSections.h"
#include "TimerManager.h"

namespace
{
	// Half a milligram: what the arithmetic leaves behind when the last buds are taken, not buds.
	constexpr float NothingLeftGrams = 0.0005f;
}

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

bool UProductBatchComponent::ReceiveHarvest(const PlantSim::FBatch& Cut, const FDataTableRowHandle& RulesRow, FName Product)
{
	if (!HasServerAuthority() || bHasBatch)
	{
		return false;
	}
	if (bSaveAndLoad && !HasBegunPlay())
	{
		// Actors in a level start in no fixed order, so a harvest can arrive before this tray's own
		// Begin Play. The tray hasn't read its save by then. It would a moment later, and put the buds
		// that are saved here back over the new ones, while the pot has already been saved empty.
		// After End Play it is no longer in the game at all.
		ReportProblem(TEXT("a harvest came while this tray wasn't in play (its Begin Play hadn't run yet, or its End Play already had), so it was refused and the plant stays in its pot. Before Begin Play the tray hasn't read its save, and reading it a moment later could have wiped the new buds away. Harvest a moment after Begin Play, not from another actor's Begin Play."));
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
	ModelProduct = Product;
	Model = Cut;
	bHasBatch = true;
	PublishView();
	return true;
}

bool UProductBatchComponent::FillStartingJar(const FDataTableRowHandle& Strain, const FDataTableRowHandle& RulesRow,
	const FDataTableRowHandle& LampRow, float Grams, FName Product)
{
	if (!HasServerAuthority() || bHasBatch)
	{
		return false;
	}
	static const FString Context(TEXT("UProductBatchComponent"));
	const FPlantStrainRow* StrainRow = Strain.GetRow<FPlantStrainRow>(Context);
	const FPlantRulesRow* Rules = RulesRow.GetRow<FPlantRulesRow>(Context);
	const FEquipmentRow* Lamp = LampRow.GetRow<FEquipmentRow>(Context);
	if (StrainRow == nullptr || Rules == nullptr || Lamp == nullptr)
	{
		ReportProblem(TEXT("the starting jar needs a row of DT_PlantStrains, one of DT_PlantRules and a lamp of DT_Equipment."));
		return false;
	}
	PlantSim::FBatch Jar;
	const PlantSim::FLamp ModelLamp{ Lamp->LightOutput, Lamp->BestDistanceCm, Lamp->BurnDistanceCm };
	if (!DaySim::StartingJar(StrainRow->ToModel(), Rules->ToModel(), ModelLamp, Grams, Jar))
	{
		ReportProblem(FString::Printf(TEXT("the strain %s gives no buds to start the jar with."), *Strain.RowName.ToString()));
		return false;
	}
	return ReceiveHarvest(Jar, RulesRow, Product);
}

bool UProductBatchComponent::KeepWhatIsLeft(const PlantSim::FBatch& Left)
{
	if (!HasServerAuthority() || !CanTakeProduct())
	{
		return false;
	}
	Model = Left;
	if (PlantSim::WeightGrams(Model) <= NothingLeftGrams)
	{
		EmptyOut();
	}
	PublishView();
	return true;
}

void UProductBatchComponent::EmptyOut()
{
	Model = PlantSim::FBatch();
	ModelProduct = NAME_None;
	bHasBatch = false;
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
	PlantSim::MoveToJar(Model, ModelRules);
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
	if (bKeepSaveUntouched)
	{
		// A number in these buds got too big to save, and the save kept them as they were before.
		// Whatever was taken now would be bagged, and be back in the tray as well after a load.
		ReportProblem(TEXT("these buds aren't being saved (an earlier message says why), so none can be taken: the save would give them back as well. Stop, and press Play again to carry on from the last save."));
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
		EmptyOut();
	}
	PublishView();
	return Taken;
}

void UProductBatchComponent::TickTestClock()
{
	AdvanceGameHours(1);
}

float UProductBatchComponent::GetTrueGrams() const
{
	return bHasBatch ? PlantSim::WeightGrams(Model) : 0.f;
}

void UProductBatchComponent::PublishView()
{
	FProductBatchView NewView;
	if (bHasBatch)
	{
		NewView.Stage = Model.Stage == PlantSim::EBatchStage::Curing ? EProductBatchStage::Curing : EProductBatchStage::Drying;
		// To the tenth of a gram, as a scale would say. The exact weight stays here: what a jar loses when a bag is
		// sealed is what that bag truly weighs, and that's for the customer to find out.
		const float Grams = PlantSim::WeightGrams(Model);
		NewView.WeightGrams = Grams > 0.f ? FMath::Max(FMath::RoundToFloat(Grams * 10.f) / 10.f, 0.1f) : 0.f;
		NewView.Moisture = Model.Moisture;
		NewView.Product = ModelProduct;
		NewView.bTooDamp = !PlantSim::GradeBatch(Model, ModelRules).bReadyToSell;
	}
	NewView.bNotBeingSaved = bKeepSaveUntouched;
	View = NewView;
	MARK_PROPERTY_DIRTY_FROM_NAME(UProductBatchComponent, View, this);
	OnViewChanged.Broadcast(View);

	// Every change to the batch ends here, so this is where it gets saved.
	WriteToSave();
}

void UProductBatchComponent::StopSaving()
{
	// Only the server knows this, so it is sent with the view: a guest's PC has to know it too.
	bKeepSaveUntouched = true;
	View.bNotBeingSaved = true;
	MARK_PROPERTY_DIRTY_FROM_NAME(UProductBatchComponent, View, this);
	OnViewChanged.Broadcast(View);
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
		StopSaving();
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
			StopSaving();
			ReportProblem(FString::Printf(TEXT("the saved buds use rules row %s, which isn't in Rules Table. Set Rules Table to DT_PlantRules in the Details panel. The save is left as it is."),
				*RowName.ToString()));
			return false;
		}
		ModelRules = Row->ToModel();
		ModelRulesRow = RowName;
	}

	Model = Saved.Batch;
	ModelProduct = Saved.ProductKey.empty() ? FName() : FName(UTF8_TO_TCHAR(Saved.ProductKey.c_str()));
	bHasBatch = Saved.bHasBatch;
	bRestored = true;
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
	Container.ProductKey = ModelProduct.IsNone() ? std::string() : std::string(TCHAR_TO_UTF8(*ModelProduct.ToString()));
	SaveSim::FSection Section = SaveSim::WriteBatch(Container);

	// Loading refuses a number that is bigger than a save can hold (SaveLimits.h), so buds that
	// were written down with one could never be loaded again. Before anything is written it is
	// read back the way loading would read it. If that fails, the save keeps what it last held.
	SaveSim::FBatchSave ReadBack;
	std::string Problem;
	if (!SaveSim::ReadBatch(Section, ReadBack, Problem))
	{
		StopSaving();
		ReportProblem(FString::Printf(TEXT("a number in these buds got too big for a save to hold (read back, it said: %s). Is Drying Speed set far too high? The buds aren't saved again in this run, and the save keeps what it last held. Stop, and press Play again to carry on from there."),
			UTF8_TO_TCHAR(Problem.c_str())));
		return;
	}
	Save->WriteSection(SaveSim::Section::Batch, GetSaveKey(), MoveTemp(Section), SaveRun);
}

void UProductBatchComponent::OnRep_View()
{
	OnViewChanged.Broadcast(View);
}
