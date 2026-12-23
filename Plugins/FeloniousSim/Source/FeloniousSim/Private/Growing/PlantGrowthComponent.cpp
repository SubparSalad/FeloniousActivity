// A plant in a pot. See PlantGrowthComponent.h.

#include "Growing/PlantGrowthComponent.h"

#include "Debug/DebugGrower.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Growing/PlantModelColumns.h"
#include "Growing/ProductBatchComponent.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Net/UnrealNetwork.h"
#include "Saving/SaveGameSubsystem.h"
#include "Saving/SaveSections.h"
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
	bSaveRead = true;
	if (bSaveAndLoad && RestoreFromSave())
	{
		// The pot is back as it was when the game was last played.
	}
	else if (bStartPlanted)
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
		BroadcastNightEvents(Events);
		OnSmell.Broadcast(PlantSim::SmellOf(Model, ModelStrain, ModelRules));
	}
	PublishLook();
}

#if !UE_BUILD_SHIPPING
void UPlantGrowthComponent::DebugGrowToRipe()
{
	DebugGrowTo(PlantSim::EStage::Ripe);
}

void UPlantGrowthComponent::DebugGrowToFlowering()
{
	DebugGrowTo(PlantSim::EStage::Flowering);
}

void UPlantGrowthComponent::DebugGrowTo(PlantSim::EStage Until)
{
	if (!HasServerAuthority() || !bRowsLoaded)
	{
		return;
	}
	if (!bHasPlant || Model.Stage == PlantSim::EStage::Dead)
	{
		PlantSeed();
	}
	const PlantSim::EStage Before = Model.Stage;
	PlantSim::GrowToStage(Model, ModelStrain, ModelRules, 24 * 200, Until);
	if (Model.Stage != Before)
	{
		OnStageChanged.Broadcast(static_cast<EPlantStage>(Model.Stage));
	}
	PublishLook();
}
#endif

void UPlantGrowthComponent::AddWater(float PotShare)
{
	if (!HasServerAuthority() || !bRowsLoaded || !bHasPlant)
	{
		return;
	}
	if (!FMath::IsFinite(PotShare))
	{
		// The model refuses it too; this says where it came from.
		ReportProblem(TEXT("Add Water was given a pour that isn't a real number, so nothing was poured."));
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
	if (!FMath::IsFinite(Amount))
	{
		ReportProblem(TEXT("Add Feed was given an amount that isn't a real number, so nothing was added."));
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
	// The lamp is saved with the pot, and the save refuses numbers that aren't real, so one
	// such number here would stop the pot loading for the rest of the run.
	if (!PlantSim::IsUsableLamp(PlantSim::FLamp{ InLamp.LightOutput, InLamp.BestDistanceCm, InLamp.BurnDistanceCm }, InLampHeightAboveSoilCm))
	{
		ReportProblem(TEXT("Set Lamp was given a number that isn't a real number, so the lamp was left as it was."));
		return;
	}
	Lamp = InLamp;
	LampHeightAboveSoilCm = InLampHeightAboveSoilCm;
	bLampOn = bInLampOn;
	bToldAboutLamp = true;
	WriteToSave();
}

int32 UPlantGrowthComponent::GetLampStartNotch(const FEquipmentRow& LampRow) const
{
	// Read from the save and not from this pot's own lamp, because the lamp can start first and
	// ask before this pot's Begin Play has read anything.
	SaveSim::FPlantSave Saved;
	if (bSaveAndLoad && HasServerAuthority())
	{
		USaveGameSubsystem* Save = USaveGameSubsystem::Get(this);
		const SaveSim::FSection* Section = Save ? Save->FindSection(SaveSim::Section::Plant, GetSaveKey()) : nullptr;
		std::string Problem;
		if (Section != nullptr && !SaveSim::ReadPlant(*Section, Saved, Problem))
		{
			Saved = SaveSim::FPlantSave(); // Begin Play says what is wrong with it, and leaves it alone
		}
	}
	const PlantSim::FLampChain Chain{ LampRow.HangStartCm, LampRow.HangMinCm, LampRow.HangMaxCm, LampRow.HangStepCm };
	return PlantSim::LampStartNotch(Chain, Saved.LampHeightAboveSoilCm);
}

FString UPlantGrowthComponent::DebugDescribeLamp() const
{
	if (LampHeightAboveSoilCm <= 0.f)
	{
		return TEXT("none yet");
	}
	return FString::Printf(TEXT("%s, %.0f cm above the soil"), bLampOn ? TEXT("on") : TEXT("off"), LampHeightAboveSoilCm);
}

bool UPlantGrowthComponent::HarvestInto(UProductBatchComponent* Batch, float TrimQuality)
{
	if (!HasServerAuthority() || !bRowsLoaded || !bHasPlant || Batch == nullptr || Batch->HasProduct())
	{
		return false;
	}

	// The tray fills and the pot empties as one save action, so a crash in between
	// can't leave the buds in both (or in neither).
	FSaveActionScope SaveAction(USaveGameSubsystem::Get(this));

	PlantSim::FBatch Cut;
	const float Trim = FMath::IsFinite(TrimQuality) && TrimQuality >= 0.f ? TrimQuality : ModelRules.DefaultTrimQuality;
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
	// The same rule as PlantSim::CanHarvest: even a ripe plant needs buds on it to be cut.
	return Look.BudFill > 0.f
		&& (Look.Stage == EPlantStage::Flowering || Look.Stage == EPlantStage::Ripe || Look.Stage == EPlantStage::Overripe);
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

bool UPlantGrowthComponent::PickMaleFlowers()
{
	if (!HasServerAuthority() || !bHasPlant || !PlantSim::PickMaleFlowers(Model))
	{
		return false;
	}
	PublishLook();
	return true;
}

void UPlantGrowthComponent::BroadcastNightEvents(uint32 Events)
{
	if (Events & PlantSim::Event::NightBroken)
	{
		OnNightBroken.Broadcast();
	}
	if (Events & PlantSim::Event::GrewMaleFlowers)
	{
		OnGrewMaleFlowers.Broadcast();
	}
	if (Events & PlantSim::Event::MaleFlowersOpened)
	{
		OnMaleFlowersOpened.Broadcast();
	}
}

void UPlantGrowthComponent::DebugBreakNights(int32 Nights)
{
	if (!HasServerAuthority() || !bRowsLoaded || !bHasPlant)
	{
		return;
	}
	if (Model.Stage != PlantSim::EStage::Flowering || !(PlantSim::BrokenNightGain(ModelStrain, ModelRules) > 0.f))
	{
		ReportProblem(FString::Printf(TEXT("Debug Break Nights did nothing. %s"), *DebugDescribeNights()));
		return;
	}
	for (int32 Night = 0; Night < Nights; ++Night)
	{
		BroadcastNightEvents(PlantSim::NightPassed(Model, ModelStrain, ModelRules, true));
	}
	PublishLook();
}

FString UPlantGrowthComponent::DebugDescribeNights() const
{
	if (!bRowsLoaded || !bHasPlant)
	{
		return TEXT("There is no plant in this pot.");
	}
	const float Gain = PlantSim::BrokenNightGain(ModelStrain, ModelRules);
	if (!(Gain > 0.f))
	{
		return ModelRules.BrokenNightsToMaleFlowers > 0.f
			? TEXT("Broken nights don't apply to this plant: it is an autoflower.")
			: TEXT("Broken nights are switched off: BrokenNightsToMaleFlowers is 0 in this plant's rules row.");
	}
	if (Model.Stage != PlantSim::EStage::Flowering)
	{
		return TEXT("Broken nights only count while the plant is flowering.");
	}
	FString Flowers = TEXT("No male flowers.");
	if (PlantSim::HasOpenMaleFlowers(Model))
	{
		Flowers = TEXT("Its male flowers are open and shedding pollen.");
	}
	else if (Model.bMaleFlowers)
	{
		const float HoursLeft = (1.f - Model.MaleFlowersOpen) * ModelRules.MaleFlowersOpenGameDays * static_cast<float>(PlantSim::HoursPerDay);
		Flowers = FString::Printf(TEXT("Male flowers, open in %d in-game hours unless picked off."), FMath::CeilToInt32(HoursLeft));
	}
	// The plant must finish a whole night within 24 hours of the end of its last one.
	const FString Due = Model.NightHours < 0
		? FString(TEXT("Its nights count from the next light it sees."))
		: FString::Printf(TEXT("Its next whole night is due within %d in-game hours."), PlantSim::HoursPerDay - Model.NightHours);
	return FString::Printf(TEXT("Night trouble %d%%: one broken night adds %d%%. %s %s"),
		FMath::RoundToInt(Model.NightTrouble * 100.f), FMath::RoundToInt(Gain * 100.f), *Due, *Flowers);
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

	// Every change to the plant ends here, so this is where it gets saved.
	WriteToSave();
}

FString UPlantGrowthComponent::GetSaveKey() const
{
	return SaveId.IsEmpty() ? GetNameSafe(GetOwner()) : SaveId;
}

bool UPlantGrowthComponent::RestoreFromSave()
{
	USaveGameSubsystem* Save = USaveGameSubsystem::Get(this);
	SaveRun = Save ? Save->GetRunNumber() : -1; // this is the run the pot belongs to from here on
	const SaveSim::FSection* Section = Save ? Save->FindSection(SaveSim::Section::Plant, GetSaveKey()) : nullptr;
	if (Section == nullptr)
	{
		return false; // a new run, or a pot that wasn't in the save yet
	}

	SaveSim::FPlantSave Saved;
	std::string Problem;
	if (!SaveSim::ReadPlant(*Section, Saved, Problem))
	{
		bKeepSaveUntouched = true;
		ReportProblem(FString::Printf(TEXT("couldn't load this pot from the save (%s). The save is left as it is."), UTF8_TO_TCHAR(Problem.c_str())));
		return false;
	}

	if (Saved.bHasPlant)
	{
		// The saved rows win over the Details panel, so the pot keeps the strain it was planted with.
		const FDataTableRowHandle DetailsStrain = Strain;
		const FDataTableRowHandle DetailsRules = Rules;
		Strain.RowName = FName(UTF8_TO_TCHAR(Saved.StrainRow.c_str()));
		Rules.RowName = FName(UTF8_TO_TCHAR(Saved.RulesRow.c_str()));
		if (!LoadRows())
		{
			bKeepSaveUntouched = true;
			ReportProblem(FString::Printf(TEXT("the save's strain %s or rules %s is no longer in the data tables. The save is left as it is."),
				*Strain.RowName.ToString(), *Rules.RowName.ToString()));
			Strain = DetailsStrain;
			Rules = DetailsRules;
			LoadRows();
			return false;
		}
	}

	Model = Saved.Plant;
	bHasPlant = Saved.bHasPlant;
	if (!bToldAboutLamp)
	{
		Lamp.LightOutput = Saved.LampLightOutput;
		Lamp.BestDistanceCm = Saved.LampBestDistanceCm;
		Lamp.BurnDistanceCm = Saved.LampBurnDistanceCm;
		LampHeightAboveSoilCm = Saved.LampHeightAboveSoilCm;
		bLampOn = Saved.bLampOn;
	}
	PublishLook();
	return true;
}

void UPlantGrowthComponent::WriteToSave()
{
	if (!bSaveAndLoad || !bSaveRead || bKeepSaveUntouched || !HasServerAuthority())
	{
		return;
	}
	USaveGameSubsystem* Save = USaveGameSubsystem::Get(this);
	if (Save == nullptr)
	{
		return;
	}

	SaveSim::FPlantSave Pot;
	Pot.bHasPlant = bHasPlant;
	Pot.StrainRow = std::string(TCHAR_TO_UTF8(*Strain.RowName.ToString()));
	Pot.RulesRow = std::string(TCHAR_TO_UTF8(*Rules.RowName.ToString()));
	Pot.Plant = Model;
	Pot.LampLightOutput = Lamp.LightOutput;
	Pot.LampBestDistanceCm = Lamp.BestDistanceCm;
	Pot.LampBurnDistanceCm = Lamp.BurnDistanceCm;
	Pot.LampHeightAboveSoilCm = LampHeightAboveSoilCm;
	Pot.bLampOn = bLampOn;
	Save->WriteSection(SaveSim::Section::Plant, GetSaveKey(), SaveSim::WritePlant(Pot), SaveRun);
}

void UPlantGrowthComponent::OnRep_Look()
{
	OnLookChanged.Broadcast(Look);
}
