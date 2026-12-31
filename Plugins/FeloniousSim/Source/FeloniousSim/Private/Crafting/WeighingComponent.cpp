// The scale on the table. See WeighingComponent.h.

#include "Crafting/WeighingComponent.h"

#include "Core/GameRulesRow.h"
#include "Core/PresetRows.h"
#include "Crafting/CraftingRows.h"
#include "Debug/DebugRoom.h"
#include "Economy/EconomyDataRows.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Growing/EquipmentRow.h"
#include "Growing/ProductBatchComponent.h"
#include "Misc/DateTime.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Net/UnrealNetwork.h"
#include "Saving/SaveGameSubsystem.h"
#include "Saving/SaveSections.h"
#include "UObject/UObjectIterator.h"

namespace
{
	const FName ScaleStepEffect(TEXT("ScaleStepGrams"));

	// Half a milligram: what the arithmetic leaves behind, not buds.
	constexpr float NoBudsGrams = 0.0005f;

	CraftSim::EGrab ToModel(EScaleGrab Grab)
	{
		switch (Grab)
		{
		case EScaleGrab::Handful: return CraftSim::EGrab::Handful;
		case EScaleGrab::Pinch: return CraftSim::EGrab::Pinch;
		case EScaleGrab::Crumb: return CraftSim::EGrab::Crumb;
		}
		return CraftSim::EGrab::Crumb;
	}

	const TCHAR* VerdictName(CraftSim::EBagVerdict Verdict)
	{
		switch (Verdict)
		{
		case CraftSim::EBagVerdict::Exact: return TEXT("exact");
		case CraftSim::EBagVerdict::Light: return TEXT("light");
		case CraftSim::EBagVerdict::Heavy: return TEXT("heavy");
		}
		return TEXT("?");
	}

	std::string Utf8(FName Name)
	{
		return Name.IsNone() ? std::string() : std::string(TCHAR_TO_UTF8(*Name.ToString()));
	}
}

UWeighingComponent::UWeighingComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UWeighingComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;
	DOREPLIFETIME_WITH_PARAMS_FAST(UWeighingComponent, View, Params);
}

void UWeighingComponent::BeginPlay()
{
	Super::BeginPlay();
	if (!HasServerAuthority())
	{
		return;
	}
	bRowsLoaded = LoadRows();
	if (!bRowsLoaded)
	{
		return;
	}
	const uint32 RunSeed = Seed != 0 ? static_cast<uint32>(Seed) : static_cast<uint32>(FDateTime::UtcNow().GetTicks());
	Random = CraftSim::SeededRandom(RunSeed);
	if (bSaveAndLoad && !RestoreFromSave())
	{
		Bags.Reset();
	}
	PublishView();
}

void UWeighingComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	SetSource(nullptr);
	Super::EndPlay(EndPlayReason);
}

bool UWeighingComponent::HasServerAuthority() const
{
	const AActor* Owner = GetOwner();
	return Owner != nullptr && Owner->HasAuthority() && GetNetMode() != NM_Client;
}

void UWeighingComponent::ReportProblem(const FString& Message) const
{
	const FString Full = FString::Printf(TEXT("%s: %s"), *GetPathNameSafe(this), *Message);
	UE_LOG(LogFeloniousSim, Error, TEXT("%s"), *Full);
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(INDEX_NONE, 10.f, FColor::Red, Full);
	}
}

bool UWeighingComponent::LoadRows()
{
	static const FString Context(TEXT("UWeighingComponent"));
	const FCraftRulesRow* Craft = CraftRules.GetRow<FCraftRulesRow>(Context);
	const FRecipeStepRow* Step = WeighStep.GetRow<FRecipeStepRow>(Context);
	const FEquipmentRow* Scale = ScaleRow.GetRow<FEquipmentRow>(Context);
	const FEquipmentRow* Baggie = BaggieRow.GetRow<FEquipmentRow>(Context);
	if (Craft == nullptr || Step == nullptr || Scale == nullptr || Baggie == nullptr)
	{
		ReportProblem(TEXT("pick rows of DT_CraftRules, DT_RecipeSteps and DT_Equipment (the scale and the baggies) in the Details panel."));
		return false;
	}
	if (Scale->Effect != ScaleStepEffect || !(Scale->EffectAmount > 0.f))
	{
		ReportProblem(FString::Printf(TEXT("the row %s of DT_Equipment isn't a scale: its Effect has to be ScaleStepGrams, with the step in Effect Amount."),
			*ScaleRow.RowName.ToString()));
		return false;
	}
	if (GetSizes().IsEmpty())
	{
		ReportProblem(TEXT("there are no bag sizes. Set Package Sizes to DT_PackageSizes and Game Rules to a row of DT_GameRules."));
		return false;
	}
	ModelRules.HandfulGrams = Craft->HandfulGrams;
	ModelRules.PinchGrams = Craft->PinchGrams;
	ModelRules.CrumbGrams = Craft->CrumbGrams;
	ModelRules.GrabVariation = Craft->GrabVariation;
	ModelStep.PerfectBand = Step->PerfectBand;
	StepGrams = Scale->EffectAmount;
	SmellReductionPercent = Baggie->SmellReductionPercent;
	BaggiesLeft = Baggie->Uses; // the starter kit's pack
	return true;
}

TArray<FName> UWeighingComponent::GetSizes() const
{
	TArray<FName> Sizes;
	static const FString Context(TEXT("UWeighingComponent"));
	const FGameRulesRow* Preset = GameRules.GetRow<FGameRulesRow>(Context);
	if (Preset == nullptr || PackageSizes == nullptr)
	{
		return Sizes;
	}
	const std::string Slices(TCHAR_TO_UTF8(*Preset->Slices));
	for (const FName Name : PackageSizes->GetRowNames())
	{
		const FPackageSizeRow* Row = PackageSizes->FindRow<FPackageSizeRow>(Name, Context);
		if (Row && PresetRows::InPlay(Row->Version, std::string(TCHAR_TO_UTF8(*Row->Slice)), Preset->DemoVersion, Slices))
		{
			Sizes.Add(Name);
		}
	}
	return Sizes;
}

EScaleAnswer UWeighingComponent::WhyNotAdd(const UProductBatchComponent* From) const
{
	if (View.bNotBeingSaved)
	{
		return EScaleAnswer::NotBeingSaved;
	}
	if (View.Source != nullptr && View.Source != From)
	{
		return EScaleAnswer::PanNotEmpty;
	}
	if (From == nullptr || !From->HasProduct() || View.bNothingLeft)
	{
		return EScaleAnswer::NothingLeft;
	}
	if (!From->CanTakeProduct())
	{
		return EScaleAnswer::NotBeingSaved;
	}
	return From->GetView().bTooDamp ? EScaleAnswer::TooDamp : EScaleAnswer::Done;
}

EScaleAnswer UWeighingComponent::WhyNotTakeBack() const
{
	return View.Source != nullptr ? EScaleAnswer::Done : EScaleAnswer::PanEmpty;
}

EScaleAnswer UWeighingComponent::WhyNotSeal() const
{
	if (View.Source == nullptr)
	{
		return EScaleAnswer::PanEmpty;
	}
	if (View.bNotBeingSaved || !View.Source->CanTakeProduct())
	{
		return EScaleAnswer::NotBeingSaved;
	}
	if (View.Source->GetView().bTooDamp)
	{
		return EScaleAnswer::TooDamp;
	}
	// A crumb the scale can't show isn't a bag, unless it's all there is: then this is the way to be rid of it.
	if (View.ReadingGrams <= 0.f && !View.bNothingLeft)
	{
		return EScaleAnswer::PanEmpty;
	}
	return View.BaggiesLeft > 0 ? EScaleAnswer::Done : EScaleAnswer::NoBaggies;
}

EScaleAnswer UWeighingComponent::AddBuds(UProductBatchComponent* From, EScaleGrab Grab)
{
	if (!HasServerAuthority() || !bRowsLoaded || From == nullptr)
	{
		return EScaleAnswer::NotReady;
	}
	if (bSaveAndLoad && !From->bSaveAndLoad)
	{
		// The bag would be saved and its buds wouldn't be gone: the next load would give them back as well.
		ReportProblem(FString::Printf(TEXT("this scale saves its bags, but the buds in %s aren't saved, so none can be weighed out. Turn on Save And Load there."),
			*GetNameSafe(From->GetOwner())));
		return EScaleAnswer::NotReady;
	}
	const EScaleAnswer Answer = WhyNotAdd(From);
	if (Answer != EScaleAnswer::Done)
	{
		return Answer;
	}
	const PlantSim::FBatch* Buds = From->GetBuds();
	if (Buds == nullptr || !(CraftSim::AddToPan(Pan, *Buds, ModelRules, ToModel(Grab), Random) > 0.f))
	{
		return EScaleAnswer::NothingLeft;
	}
	SetSource(From);
	PublishView();
	return EScaleAnswer::Done;
}

EScaleAnswer UWeighingComponent::TakeBack(EScaleGrab Grab)
{
	if (!HasServerAuthority() || !bRowsLoaded)
	{
		return EScaleAnswer::NotReady;
	}
	const EScaleAnswer Answer = WhyNotTakeBack();
	if (Answer != EScaleAnswer::Done)
	{
		return Answer;
	}
	if (const PlantSim::FBatch* Buds = View.Source->GetBuds())
	{
		CraftSim::TakeFromPan(Pan, *Buds, ModelRules, ToModel(Grab), Random);
	}
	PublishView();
	return EScaleAnswer::Done;
}

void UWeighingComponent::EmptyPan()
{
	if (!HasServerAuthority() || View.Source == nullptr)
	{
		return;
	}
	Pan = CraftSim::FPan();
	PublishView();
	WriteScale();
}

EScaleAnswer UWeighingComponent::Seal(FName Size, float SeenGrams, int32& OutBagId)
{
	OutBagId = 0;
	static const FString Context(TEXT("UWeighingComponent"));
	if (!HasServerAuthority() || !bRowsLoaded || !GetSizes().Contains(Size))
	{
		return EScaleAnswer::NotReady;
	}
	const EScaleAnswer Answer = WhyNotSeal();
	if (Answer != EScaleAnswer::Done)
	{
		return Answer;
	}
	// Written this way round so that a number that isn't one is refused too.
	if (!(FMath::Abs(SeenGrams - View.ReadingGrams) < 0.5f * StepGrams))
	{
		return EScaleAnswer::ReadingChanged;
	}
	UProductBatchComponent* Source = View.Source;
	const PlantSim::FBatch* Buds = Source->GetBuds();
	if (Buds == nullptr)
	{
		return EScaleAnswer::PanEmpty;
	}

	// Worked out on copies first: until the bag is known to fit in a save, nothing has happened.
	PlantSim::FBatch Left = *Buds;
	CraftSim::FPan After = Pan;
	// Less than the scale can show goes in with the last bag. Left behind, it would keep the tray from taking the next
	// harvest, with nothing on it anybody could weigh.
	const float Dust = CraftSim::GramsLeftOffPan(Left, After);
	if (Dust < 0.5f * StepGrams)
	{
		After.TrueGrams += Dust;
	}
	FKeptBag Made;
	if (!CraftSim::SealBag(After, Left, Source->GetBudRules(), ModelStep, PackageSizes->FindRow<FPackageSizeRow>(Size, Context)->Grams,
			StepGrams, SmellReductionPercent, Made.Bag.Bag))
	{
		Pan = After;
		PublishView();
		return EScaleAnswer::ReadingChanged;
	}
	Made.Bag.Bag.ShownGrams = View.ReadingGrams; // what the player saw, without the dust
	Made.Bag.ProductKey = Utf8(Source->GetView().Product);
	Made.Bag.PackagingRow = Utf8(BaggieRow.RowName);

	SaveSim::FBagsSave Shelf;
	for (const FKeptBag& Kept : Bags)
	{
		Shelf.Bags.push_back(Kept.Bag);
	}
	Shelf.Bags.push_back(Made.Bag);
	SaveSim::FSection BagsSection = SaveSim::WriteBags(Shelf);
	SaveSim::FBagsSave ReadBack;
	std::string Problem;
	if (!SaveSim::ReadBags(BagsSection, ReadBack, Problem))
	{
		ReportProblem(FString::Printf(TEXT("a save couldn't hold this bag (read back, it said: %s), so it wasn't sealed."), UTF8_TO_TCHAR(Problem.c_str())));
		return EScaleAnswer::NotBeingSaved;
	}

	// The buds leave their batch, the bag appears and a baggie is gone, as one save action: a crash
	// in between can't leave the buds in both, or in neither.
	USaveGameSubsystem* Save = bSaveAndLoad ? USaveGameSubsystem::Get(this) : nullptr;
	FSaveActionScope SaveAction(Save);
	bSealing = true;
	const bool bTaken = Source->KeepWhatIsLeft(Left);
	bSealing = false;
	if (!bTaken)
	{
		return EScaleAnswer::NotBeingSaved;
	}
	Pan = After;
	--BaggiesLeft;
	Made.Id = ++LastBagId;
	OutBagId = Made.Id;
	Bags.Add(MoveTemp(Made));

	if (Save)
	{
		Save->WriteSection(SaveSim::Section::Bags, GetSaveKey(), MoveTemp(BagsSection), SaveRun);

		// The seeds left are in the same section and belong to somebody else, so they're put back as they are.
		SaveSim::FSuppliesSave Supplies;
		const SaveSim::FSection* Before = Save->FindSection(SaveSim::Section::Supplies, FString());
		if (Before == nullptr || SaveSim::ReadSupplies(*Before, Supplies, Problem))
		{
			Supplies.Items[Utf8(BaggieRow.RowName)] = BaggiesLeft;
			Save->WriteSection(SaveSim::Section::Supplies, FString(), SaveSim::WriteSupplies(Supplies), SaveRun);
		}
	}
	PublishView();
	WriteScale();
	return EScaleAnswer::Done;
}

TArray<int32> UWeighingComponent::GetBagIds() const
{
	TArray<int32> Ids;
	for (const FKeptBag& Kept : Bags)
	{
		Ids.Add(Kept.Id);
	}
	return Ids;
}

bool UWeighingComponent::CanTakeBag(int32 BagId) const
{
	// A bag that stays in the save would be back on the table after the next load, sold and all.
	return HasServerAuthority() && FindBag(BagId) && !(bSaveAndLoad && bKeepSaveUntouched);
}

bool UWeighingComponent::TakeBag(int32 BagId, SaveSim::FBagSave& OutBag)
{
	if (!CanTakeBag(BagId))
	{
		return false;
	}
	const int32 Index = Bags.IndexOfByPredicate([BagId](const FKeptBag& Kept) { return Kept.Id == BagId; });
	OutBag = Bags[Index].Bag;
	Bags.RemoveAt(Index);
	if (USaveGameSubsystem* Save = bSaveAndLoad ? USaveGameSubsystem::Get(this) : nullptr)
	{
		SaveSim::FBagsSave Shelf;
		for (const FKeptBag& Kept : Bags)
		{
			Shelf.Bags.push_back(Kept.Bag);
		}
		Save->WriteSection(SaveSim::Section::Bags, GetSaveKey(), SaveSim::WriteBags(Shelf), SaveRun);
	}
	PublishView();
	return true;
}

const SaveSim::FBagSave* UWeighingComponent::FindBag(int32 BagId) const
{
	for (const FKeptBag& Kept : Bags)
	{
		if (Kept.Id == BagId)
		{
			return &Kept.Bag;
		}
	}
	return nullptr;
}

FName UWeighingComponent::GetSizeOf(const SaveSim::FBagSave& Bag) const
{
	static const FString Context(TEXT("UWeighingComponent"));
	FName Nearest;
	float NearestMiss = 0.f;
	for (const FName Name : GetSizes())
	{
		const float Miss = FMath::Abs(PackageSizes->FindRow<FPackageSizeRow>(Name, Context)->Grams - Bag.Bag.TargetGrams);
		if (Nearest.IsNone() || Miss < NearestMiss)
		{
			Nearest = Name;
			NearestMiss = Miss;
		}
	}
	return Nearest;
}

void UWeighingComponent::SetSource(UProductBatchComponent* NewSource)
{
	UProductBatchComponent* Before = View.Source;
	if (Before == NewSource)
	{
		return;
	}
	if (Before)
	{
		Before->OnViewChanged.RemoveDynamic(this, &UWeighingComponent::HandleSourceChanged);
	}
	View.Source = NewSource;
	if (NewSource)
	{
		NewSource->OnViewChanged.AddDynamic(this, &UWeighingComponent::HandleSourceChanged);
	}
}

void UWeighingComponent::HandleSourceChanged(const FProductBatchView& SourceView)
{
	if (!bSealing)
	{
		PublishView();
	}
}

void UWeighingComponent::PublishView()
{
	// The pan settles first, so the screen never shows buds that are gone.
	const PlantSim::FBatch* Buds = View.Source ? View.Source->GetBuds() : nullptr;
	if (Buds)
	{
		CraftSim::SettlePan(Pan, *Buds);
	}
	if (Buds == nullptr || Pan.TrueGrams <= NoBudsGrams)
	{
		Pan = CraftSim::FPan();
		SetSource(nullptr);
		Buds = nullptr;
	}
	View.ReadingGrams = CraftSim::ScaleReading(Pan.TrueGrams, StepGrams);
	View.bNothingLeft = Buds != nullptr && CraftSim::GramsLeftOffPan(*Buds, Pan) <= NoBudsGrams;
	View.BaggiesLeft = BaggiesLeft;
	View.SealedBags = Bags.Num();
	View.bNotBeingSaved = bKeepSaveUntouched;
	MARK_PROPERTY_DIRTY_FROM_NAME(UWeighingComponent, View, this);
	OnViewChanged.Broadcast(View);
}

void UWeighingComponent::OnRep_View()
{
	OnViewChanged.Broadcast(View);
}

FString UWeighingComponent::GetSaveKey() const
{
	return SaveId.IsEmpty() ? GetNameSafe(GetOwner()) : SaveId;
}

void UWeighingComponent::StopSaving(const FString& Why)
{
	bKeepSaveUntouched = true;
	ReportProblem(Why);
}

bool UWeighingComponent::RestoreFromSave()
{
	USaveGameSubsystem* Save = USaveGameSubsystem::Get(this);
	if (Save == nullptr)
	{
		return false;
	}
	SaveRun = Save->GetRunNumber(); // this is the run the scale belongs to from here on

	std::string Problem;
	SaveSim::FBagsSave Shelf;
	SaveSim::FSuppliesSave Supplies;
	SaveSim::FScaleSave Scale;
	const SaveSim::FSection* BagsSection = Save->FindSection(SaveSim::Section::Bags, GetSaveKey());
	const SaveSim::FSection* SuppliesSection = Save->FindSection(SaveSim::Section::Supplies, FString());
	const SaveSim::FSection* ScaleSection = Save->FindSection(SaveSim::Section::Scale, GetSaveKey());
	if ((BagsSection && !SaveSim::ReadBags(*BagsSection, Shelf, Problem))
		|| (SuppliesSection && !SaveSim::ReadSupplies(*SuppliesSection, Supplies, Problem))
		|| (ScaleSection && !SaveSim::ReadScale(*ScaleSection, Scale, Problem)))
	{
		StopSaving(FString::Printf(TEXT("couldn't load the scale, the bags or the baggies from the save (%s), so nothing can be weighed out. The save is left as it is."),
			UTF8_TO_TCHAR(Problem.c_str())));
		return false;
	}
	for (const SaveSim::FBagSave& Saved : Shelf.Bags)
	{
		Bags.Add({ ++LastBagId, Saved });
	}
	const auto Left = Supplies.Items.find(Utf8(BaggieRow.RowName));
	if (Left != Supplies.Items.end())
	{
		BaggiesLeft = FMath::Max(Left->second, 0);
	}
	if (ScaleSection)
	{
		Random = Scale.Random;
	}
	return true;
}

// The pan is saved empty. Its buds never left their tray or jar, so that's where a load finds them.
// The random stream is saved when a bag is sealed or the pan is emptied, not at every grab: each
// save waits for the disk, and a grab can be taken back and tried again for nothing anyway.
void UWeighingComponent::WriteScale()
{
	USaveGameSubsystem* Save = bSaveAndLoad && !bKeepSaveUntouched && HasServerAuthority() ? USaveGameSubsystem::Get(this) : nullptr;
	if (Save)
	{
		SaveSim::FScaleSave Scale;
		Scale.Random = Random;
		Save->WriteSection(SaveSim::Section::Scale, GetSaveKey(), SaveSim::WriteScale(Scale), SaveRun);
	}
}

TArray<FString> UWeighingComponent::DebugDescribe() const
{
	TArray<FString> Lines;
	const FString Name = GetNameSafe(GetOwner());
	if (!HasServerAuthority())
	{
		Lines.Add(FString::Printf(TEXT("Scale %s: reads %.1f g. Only the host's game knows the true weight."), *Name, View.ReadingGrams));
		return Lines;
	}
	Lines.Add(FString::Printf(TEXT("Scale %s: reads %.1f g, truly %.3f g, from %s. %d baggies left%s"), *Name, View.ReadingGrams, Pan.TrueGrams,
		View.Source ? *GetNameSafe(View.Source->GetOwner()) : TEXT("nothing"), BaggiesLeft, bKeepSaveUntouched ? TEXT(", NOT BEING SAVED") : TEXT("")));
	for (const FKeptBag& Kept : Bags)
	{
		const CraftSim::FBag& Bag = Kept.Bag.Bag;
		Lines.Add(FString::Printf(TEXT("Bag %d, %s, %s: %s, truly %.2f g, the scale said %.1f"), Kept.Id, UTF8_TO_TCHAR(Kept.Bag.ProductKey.c_str()),
			*GetSizeOf(Kept.Bag).ToString(), VerdictName(Bag.Verdict), Bag.TrueGrams, Bag.ShownGrams));
	}
	return Lines;
}

#if FA_WITH_DEBUG_ROOM
namespace
{
	void ScaleLines(UWorld& World, TArray<FString>& Lines)
	{
		for (TObjectIterator<UWeighingComponent> It; It; ++It)
		{
			if (IsValid(*It) && It->IsRegistered() && It->GetWorld() == &World)
			{
				Lines.Append(It->DebugDescribe());
			}
		}
	}

	const struct FScaleDebug
	{
		FScaleDebug()
		{
			FeloniousDebug::AddReadout(&ScaleLines);
		}
	} ScaleDebug;
}
#endif
