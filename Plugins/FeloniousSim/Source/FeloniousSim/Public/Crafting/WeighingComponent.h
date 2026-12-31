// The scale on the table: buds go from a tray or a jar onto its pan, by the handful, the pinch
// or the crumb, and what is on the pan is sealed in a bag (features 9 and 10).
// Add this component to the scale.
//
// The rules are CraftModel's: the buds on the pan stay part of their batch until a bag is sealed,
// so grams never appear or vanish. The true weights live only on the server. Players are sent what
// the scale's screen says, and find out the rest from the customer.
//
// It keeps the sealed bags too, and the baggies left to seal them in, because one press changes
// all of it: buds out of the batch, a bag more, a baggie less. They're saved as one change.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Crafting/CraftModel.h"
#include "Engine/DataTable.h"
#include "Growing/PlantDataRows.h"
#include "Saving/ProductSaveSections.h"
#include "WeighingComponent.generated.h"

class UProductBatchComponent;

/** How much one press moves between the tray and the pan. */
UENUM(BlueprintType)
enum class EScaleGrab : uint8
{
	Handful,
	Pinch,
	Crumb
};

/** What the scale answers when it's asked for something. The words for each are in DT_ScreenText. */
UENUM(BlueprintType)
enum class EScaleAnswer : uint8
{
	Done,
	/** Every bud of the tray or the jar is on the pan, or it was empty to begin with. */
	NothingLeft,
	/** The buds on the pan are from another batch. Two batches never share a bag. */
	PanNotEmpty,
	PanEmpty,
	NoBaggies,
	TooDamp,
	/** The scale shows another weight than the player saw when they pressed. Nothing was sealed. */
	ReadingChanged,
	NotBeingSaved,
	/** The scale isn't set up, or was asked for a bag size it doesn't have. */
	NotReady
};

/** What every player can see of the scale. */
USTRUCT(BlueprintType)
struct FELONIOUSSIM_API FScaleView
{
	GENERATED_BODY()

	/** What its screen shows, rounded to the scale's step. Never the true weight. */
	UPROPERTY(BlueprintReadOnly, Category = "Scale")
	float ReadingGrams = 0.f;

	/** The tray or jar the buds on the pan came from. Null while the pan is empty. */
	UPROPERTY(BlueprintReadOnly, Category = "Scale")
	TObjectPtr<UProductBatchComponent> Source;

	/** Every bud of the source is on the pan. */
	UPROPERTY(BlueprintReadOnly, Category = "Scale")
	bool bNothingLeft = false;

	UPROPERTY(BlueprintReadOnly, Category = "Scale")
	int32 BaggiesLeft = 0;

	/** The sealed bags there are. */
	UPROPERTY(BlueprintReadOnly, Category = "Scale")
	int32 SealedBags = 0;

	/** True when the save couldn't be read or can't keep up, so nothing can be weighed out: a red message says why. */
	UPROPERTY(BlueprintReadOnly, Category = "Scale")
	bool bNotBeingSaved = false;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnScaleViewChanged, const FScaleView&, View);

UCLASS(ClassGroup = (FeloniousActivity), meta = (BlueprintSpawnableComponent))
class FELONIOUSSIM_API UWeighingComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UWeighingComponent();

	/** The preset being played: a row of DT_GameRules, such as VersionOne. It picks which bag sizes there are. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scale", meta = (RowType = "/Script/FeloniousSim.GameRulesRow"))
	FDataTableRowHandle GameRules;

	/** How big a handful, a pinch and a crumb are: a row of DT_CraftRules. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scale", meta = (RowType = "/Script/FeloniousSim.CraftRulesRow"))
	FDataTableRowHandle CraftRules;

	/** The weighing step of the bag being made: Bag_Zip_1 in DT_RecipeSteps. A bag this close to its size is exact. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scale", meta = (RowType = "/Script/FeloniousSim.RecipeStepRow"))
	FDataTableRowHandle WeighStep;

	/** This scale's row in DT_Equipment. Its effect is the step it reads in. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scale", meta = (RowType = "/Script/FeloniousSim.EquipmentRow"))
	FDataTableRowHandle ScaleRow;

	/** The pack of baggies in DT_Equipment. A new run has one pack. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scale", meta = (RowType = "/Script/FeloniousSim.EquipmentRow"))
	FDataTableRowHandle BaggieRow;

	/** DT_PackageSizes. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scale")
	TObjectPtr<UDataTable> PackageSizes;

	/** The same number gives the same grabs, for tests. 0 is a new stream every run. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scale")
	int32 Seed = 0;

	/** Saves the bags and the baggies left as they change, and puts them back when the game starts again. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scale|Save")
	bool bSaveAndLoad = false;

	/** This scale's name in the save. Empty uses the actor's name. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scale|Save")
	FString SaveId;

	/** Drops a grab of these buds on the pan. Server only. */
	EScaleAnswer AddBuds(UProductBatchComponent* From, EScaleGrab Grab);

	/** Takes a grab off the pan, back to where it came from. Server only. */
	EScaleAnswer TakeBack(EScaleGrab Grab);

	/** Puts everything on the pan back where it came from. Server only. */
	void EmptyPan();

	/**
	 * Seals what is on the pan in a bag of this size, a row of DT_PackageSizes. SeenGrams is what the player's screen
	 * read when they pressed. If the scale shows something else by now, nothing is sealed. OutBagId is the new bag's
	 * number, for Find Bag. Server only.
	 */
	EScaleAnswer Seal(FName Size, float SeenGrams, int32& OutBagId);

	// Why the player can't do it now, or Done if they can. From what every player sees, so a screen can grey a word
	// before anybody presses. The server asks again.
	EScaleAnswer WhyNotAdd(const UProductBatchComponent* From) const;
	EScaleAnswer WhyNotTakeBack() const;
	EScaleAnswer WhyNotSeal() const;

	UFUNCTION(BlueprintPure, Category = "Scale")
	FScaleView GetView() const { return View; }

	/** The bag sizes there are: rows of DT_PackageSizes, in its order. */
	TArray<FName> GetSizes() const;

	/** The numbers of the sealed bags, in the order they were made. They're given out anew each time the game starts. Server only. */
	TArray<int32> GetBagIds() const;

	/** A sealed bag with its true weight, or null. Server only: a label shows its product and its size, never the rest. */
	const SaveSim::FBagSave* FindBag(int32 BagId) const;

	/**
	 * Takes a sealed bag out of the game for good, such as when a customer walks off with it, and says what was in it.
	 * False, and nothing happens, when there is no such bag or it couldn't be saved. Open an FSaveActionScope around
	 * this and the sale: a crash in between must not leave both the bag and the money. Server only.
	 */
	bool TakeBag(int32 BagId, SaveSim::FBagSave& OutBag);

	/** Whether Take Bag would work right now, for a customer who still has to make up their mind. Server only. */
	bool CanTakeBag(int32 BagId) const;

	/** The size a sealed bag was made for: its row in DT_PackageSizes. */
	FName GetSizeOf(const SaveSim::FBagSave& Bag) const;

	/** The pan and every bag with their true weights, for fa.Look. Only the host's game knows them. */
	TArray<FString> DebugDescribe() const;

	/** Fires for every player when anything they see of the scale changes. */
	UPROPERTY(BlueprintAssignable, Category = "Scale")
	FOnScaleViewChanged OnViewChanged;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UPROPERTY(ReplicatedUsing = OnRep_View, BlueprintReadOnly, Category = "Scale")
	FScaleView View;

	UFUNCTION()
	void OnRep_View();

	/** The buds on the pan lie in a batch that can change under them. */
	UFUNCTION()
	void HandleSourceChanged(const FProductBatchView& SourceView);

private:
	struct FKeptBag
	{
		int32 Id = 0;
		SaveSim::FBagSave Bag;
	};

	bool HasServerAuthority() const;
	void ReportProblem(const FString& Message) const;
	bool LoadRows();
	FString GetSaveKey() const;
	bool RestoreFromSave();
	void StopSaving(const FString& Why);
	void WriteScale();
	void SetSource(UProductBatchComponent* NewSource);
	void PublishView();

	// The model's state. Server only; never sent to players.
	CraftSim::FPan Pan;
	CraftSim::FRandom Random;
	CraftSim::FRules ModelRules;
	CraftSim::FStep ModelStep;
	float StepGrams = 0.f;
	float SmellReductionPercent = 0.f;
	int32 BaggiesLeft = 0;
	TArray<FKeptBag> Bags;
	int32 LastBagId = 0;
	bool bRowsLoaded = false;

	// While a bag is being sealed the source changes because of us, and the pan already knows.
	bool bSealing = false;

	// Set when the save holds something of this scale's that couldn't be used, so it isn't overwritten.
	bool bKeepSaveUntouched = false;

	// The run of the save this was read from at Begin Play (the save subsystem's Get Run Number).
	int32 SaveRun = -1;
};
