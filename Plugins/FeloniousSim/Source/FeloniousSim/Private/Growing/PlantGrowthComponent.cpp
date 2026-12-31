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

#include "../Saving/SaveLimits.h"

namespace
{
	// Of a full lamp's 1: any light at all breaks a night, and this adds nothing to a day's growing.
	constexpr float FlickedLampIntensity = 0.001f;
}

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
	bRestored = bSaveAndLoad && RestoreFromSave();
	if (bRestored)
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
	// An actor that doesn't replicate has authority on every machine, a guest's too.
	// So also ask that this isn't a guest's copy, or each guest would grow a plant of their own.
	const AActor* Owner = GetOwner();
	return Owner != nullptr && Owner->HasAuthority() && GetNetMode() != NM_Client;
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
	bRoomLightThisHour = false;
	bLampCameOn = false;
	PublishLook();
}

void UPlantGrowthComponent::AdvanceGameHours(int32 Hours)
{
	if (!HasServerAuthority() || !bRowsLoaded || !bHasPlant)
	{
		return;
	}

	// Whatever listens to the news below may harvest the plant there and then. The hours that are
	// left then have no plant to pass over, so the skip ends instead of growing an empty pot.
	for (int32 Hour = 0; Hour < Hours && bHasPlant; ++Hour)
	{
		// The lamp is looked at again every hour, because a listener may have changed it in the hour
		// before. A skip of many hours then comes out as that many single hours would.
		const PlantSim::FLamp ModelLamp{ Lamp.LightOutput, Lamp.BestDistanceCm, Lamp.BurnDistanceCm };
		const float DistanceCm = LampHeightAboveSoilCm - PlantSim::HeightCm(Model, ModelStrain, ModelRules);
		PlantSim::FLight Light = PlantSim::LightAtCanopy(ModelLamp, bLampOn, DistanceCm);
		PlantSim::FSurroundings Surroundings;
		Surroundings.bRoomLight = bRoomLightThisHour;
		// A lamp switched on and off again within the hour still lit up the night: too little to
		// grow on, and enough to break it.
		if (bLampCameOn && !(Light.Intensity > 0.f) && !bRoomLightThisHour)
		{
			Light.Intensity = FlickedLampIntensity;
		}
		bRoomLightThisHour = false; // the next hour is dark until somebody says otherwise
		bLampCameOn = false;
		const uint32 Events = PlantSim::AdvanceGameHour(Model, ModelStrain, ModelRules, Light, Surroundings);
		// A listener may ask Get Look, so the look is brought up to date before the news is told.
		// Players are sent it, and On Look Changed fires, once the whole skip is done.
		Look = CurrentLook();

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
		OnHourPassed.Broadcast();
	}
	PublishLook();
}

bool UPlantGrowthComponent::ChangeStrain(const FDataTableRowHandle& Row)
{
	if (!HasServerAuthority() || (bHasPlant && Look.Stage != EPlantStage::Dead))
	{
		return false;
	}
	const FDataTableRowHandle Before = Strain;
	Strain = Row;
	if (!LoadRows())
	{
		Strain = Before;
		LoadRows();
		return false;
	}
	return true;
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
		// A listener may ask Get Look, so the look is brought up to date before the news is told.
		Look = CurrentLook();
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
	// The lamp is saved with the pot, and the save refuses numbers that aren't real or are bigger
	// than it can hold, so one such number here would stop the pot loading ever again.
	const bool bFitsInASave = SaveSim::Limits::IsNumber(InLamp.LightOutput) && SaveSim::Limits::IsNumber(InLamp.BestDistanceCm)
		&& SaveSim::Limits::IsNumber(InLamp.BurnDistanceCm) && SaveSim::Limits::IsNumber(InLampHeightAboveSoilCm);
	if (!bFitsInASave || !PlantSim::IsUsableLamp(PlantSim::FLamp{ InLamp.LightOutput, InLamp.BestDistanceCm, InLamp.BurnDistanceCm }, InLampHeightAboveSoilCm))
	{
		ReportProblem(TEXT("Set Lamp was given a number that isn't a real number, or is too big for a save to hold, so the lamp was left as it was."));
		return;
	}
	// Only a switch thrown during play: the first word about the lamp is how the room started.
	bLampCameOn |= bInLampOn && !bLampOn && bToldAboutLamp;
	Lamp = InLamp;
	LampHeightAboveSoilCm = InLampHeightAboveSoilCm;
	bLampOn = bInLampOn;
	bToldAboutLamp = true;
	WriteToSave();
}

bool UPlantGrowthComponent::LetRoomLightIn()
{
	if (!HasServerAuthority() || !bRowsLoaded || !bHasPlant || Model.Stage == PlantSim::EStage::Dead || !(ModelRules.RoomLightLevel > 0.f))
	{
		return false;
	}
	bRoomLightThisHour = true;
	return true;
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

float UPlantGrowthComponent::GetLampHeightAfter(const FEquipmentRow& LampRow, float HangsAtCm, int32 Notches)
{
	const PlantSim::FLampChain Chain{ LampRow.HangStartCm, LampRow.HangMinCm, LampRow.HangMaxCm, LampRow.HangStepCm };
	return PlantSim::LampHeightAfter(Chain, HangsAtCm, Notches);
}

bool UPlantGrowthComponent::WaitsForLongNights() const
{
	return bRowsLoaded && ModelStrain.FloweringType == PlantSim::EFloweringType::Photoperiod;
}

int32 UPlantGrowthComponent::GetGameHoursSinceSown() const
{
	// The plant's age is in biological hours, of which BiologySpeed pass in each in-game hour.
	return bHasPlant && ModelRules.BiologySpeed > 0.f ? FMath::RoundToInt32(Model.AgeHours / ModelRules.BiologySpeed) : 0;
}

FString UPlantGrowthComponent::DebugDescribeLamp() const
{
	if (!HasServerAuthority())
	{
		return TEXT("only the host's game knows");
	}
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
	if (bKeepSaveUntouched)
	{
		// The save holds another plant in this pot than the one on screen: one that couldn't be loaded,
		// or this one as it was before a number in it got too big to save. The save would keep that
		// plant while the tray saved these buds, and one plant would have given two crops.
		ReportProblem(TEXT("this pot isn't being saved (an earlier message says why), so its plant can't be harvested: the save would keep the plant, and the tray would save its buds as well. Fix what the earlier message names, then press Play again."));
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

	// The pot is emptied before the tray is told, and the plant is put back if the tray refuses.
	// Whatever listens to the tray acts the moment it fills: it may plant the next seed, which
	// emptying the pot afterwards would throw away, or ask for this harvest again for a second
	// tray, which must find the plant already cut. Get Look shows the empty pot by then too.
	const PlantSim::FPlant Standing = Model;
	const FPlantLook StandingLook = Look;
	Model = PlantSim::FPlant();
	bHasPlant = false;
	Look = FPlantLook();
	if (!Batch->ReceiveHarvest(Cut, Rules, Strain.RowName))
	{
		Model = Standing;
		bHasPlant = true;
		Look = StandingLook;
		return false;
	}
	PublishLook();
	return true;
}

bool UPlantGrowthComponent::CanHarvest() const
{
	// A pot that isn't being saved refuses the cut (Harvest Into says why), so don't offer one.
	if (!Look.bHasPlant || Look.bNotBeingSaved)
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
	// As with the hours above: the look comes before the news, so that a listener who asks
	// Get Look sees the male flowers it is being told of, and the nights end with the plant.
	for (int32 Night = 0; Night < Nights && bHasPlant; ++Night)
	{
		const uint32 Events = PlantSim::NightPassed(Model, ModelStrain, ModelRules, true);
		Look = CurrentLook();
		BroadcastNightEvents(Events);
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
	const bool bSlowBuds = Model.NightTrouble >= 1.f && ModelRules.FullNightTroubleBudGrowth < 1.f;
	const FString Buds = !bSlowBuds ? FString()
		: FString::Printf(TEXT(" Its buds grow at %d%% of the usual speed until it gets a whole night."), FMath::RoundToInt(ModelRules.FullNightTroubleBudGrowth * 100.f));
	return FString::Printf(TEXT("Night trouble %d%%: one broken night adds %d%%. %s %s%s"),
		FMath::RoundToInt(Model.NightTrouble * 100.f), FMath::RoundToInt(Gain * 100.f), *Due, *Flowers, *Buds);
}

void UPlantGrowthComponent::TickTestClock()
{
	AdvanceGameHours(1);
}

void UPlantGrowthComponent::PublishLook()
{
	Look = CurrentLook();
	MARK_PROPERTY_DIRTY_FROM_NAME(UPlantGrowthComponent, Look, this);
	OnLookChanged.Broadcast(Look);

	// Every change to the plant ends here, so this is where it gets saved.
	WriteToSave();
}

FPlantLook UPlantGrowthComponent::CurrentLook() const
{
	FPlantLook Out = bHasPlant ? FPlantLook::FromModel(PlantSim::LookOf(Model, ModelStrain, ModelRules)) : FPlantLook();
	Out.bNotBeingSaved = bKeepSaveUntouched;
	return Out;
}

void UPlantGrowthComponent::StopSaving()
{
	// Only the server knows this, so it is sent with the look: a guest's PC has to know it too.
	bKeepSaveUntouched = true;
	Look.bNotBeingSaved = true;
	MARK_PROPERTY_DIRTY_FROM_NAME(UPlantGrowthComponent, Look, this);
	OnLookChanged.Broadcast(Look);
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
		StopSaving();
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
			ReportProblem(FString::Printf(TEXT("the save's strain %s or rules %s is no longer in the data tables. The save is left as it is."),
				*Strain.RowName.ToString(), *Rules.RowName.ToString()));
			Strain = DetailsStrain;
			Rules = DetailsRules;
			LoadRows();
			StopSaving();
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
	SaveSim::FSection Section = SaveSim::WritePlant(Pot);

	// Loading refuses a number that is bigger than a save can hold (SaveLimits.h), so a pot that
	// wrote one down could never be loaded again. Before anything is written it is read back the
	// way loading would read it. If that fails, the save keeps what it last held.
	SaveSim::FPlantSave ReadBack;
	std::string Problem;
	if (!SaveSim::ReadPlant(Section, ReadBack, Problem))
	{
		StopSaving();
		ReportProblem(FString::Printf(TEXT("a number in this pot got too big for a save to hold (read back, it said: %s). The pot isn't saved again in this run, and the save keeps what it last held. Stop, and press Play again to carry on from there."),
			UTF8_TO_TCHAR(Problem.c_str())));
		return;
	}
	Save->WriteSection(SaveSim::Section::Plant, GetSaveKey(), MoveTemp(Section), SaveRun);
}

void UPlantGrowthComponent::OnRep_Look()
{
	OnLookChanged.Broadcast(Look);
}
