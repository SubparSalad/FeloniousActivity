// A batch of harvested buds: hanging to dry, then sealed in a jar to cure.
// Add this component to whatever holds the buds (a drying line, a jar, a tray).
//
// Like the plant, the batch lives only on the server. Players are sent its
// stage, weight and moisture; the quality report stays on the server until the
// game decides what a player can learn about it.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/DataTable.h"
#include "Growing/PlantDataRows.h"
#include "Growing/PlantModel.h"
#include "ProductBatchComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnBatchViewChanged, const FProductBatchView&, View);

UCLASS(ClassGroup = (FeloniousActivity), meta = (BlueprintSpawnableComponent))
class FELONIOUSSIM_API UProductBatchComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UProductBatchComponent();

	/** How fast buds dry here: 1 is ideal, higher is a hot, dry spot (harsh), lower a cold, damp one (mold). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Batch")
	float DryingSpeed = 1.f;

	/** For testing before the game clock drives the batch. See the plant's test clock. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Batch|Test Clock")
	bool bRunOwnClock = false;

	/** Real seconds per in-game hour for the test clock. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Batch|Test Clock")
	float RealSecondsPerGameHour = 0.f;

	/** Whether the game's clock ages these buds. Off for a tray that nothing can empty yet. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Batch")
	bool bFollowsGameClock = true;

	/** Saves the buds whenever they change, and puts them back when the game starts again. Turn on for the end-of-day save (build week 20). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Batch|Save")
	bool bSaveAndLoad = false;

	/** This container's name in the save. Every container needs a different one. Empty uses the actor's name. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Batch|Save")
	FString SaveId;

	/** DT_PlantRules, to look up the saved buds' rules row when the game loads. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Batch|Save")
	TObjectPtr<UDataTable> RulesTable;

	/** Runs drying or curing forward. Call once per in-game hour from the game clock. Server only. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Batch")
	void AdvanceGameHours(int32 Hours = 1);

	/** Seals the buds in a jar. Jarred too wet, they grow mold unless the jar is burped. Server only. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Batch")
	void MoveToJar();

	/** Opens the jar for a moment to let damp air out. Server only. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Batch")
	void Burp();

	/** The batch's report card as it is now. Server only: the server decides what a player learns from it. */
	UFUNCTION(BlueprintCallable, BlueprintPure = false, BlueprintAuthorityOnly, Category = "Batch")
	FPlantQualityReport GetQualityReport() const;

	/**
	 * Takes buds out for weighing and bagging: up to Grams, water included. Returns the weight taken,
	 * and fills Report with the report card of what was taken, for the bag to carry. The batch is
	 * empty again once the last bud is taken. Server only.
	 */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Batch")
	float TakeProduct(float Grams, FPlantQualityReport& Report);

	/** Whether it holds any buds. Works for every player. */
	UFUNCTION(BlueprintPure, Category = "Batch")
	bool HasProduct() const { return View.Stage != EProductBatchStage::Empty; }

	/** Whether buds can be taken out now: it holds some, and its saving hasn't stopped (then Take Product gives none). Works for every player. Ask this before offering to take any. */
	UFUNCTION(BlueprintPure, Category = "Batch")
	bool CanTakeProduct() const { return HasProduct() && !View.bNotBeingSaved; }

	/** Whether a harvest can be hung here now: it's empty, and its saving hasn't stopped (then Harvest Into is refused). Works for every player. Ask this and the pot's Can Harvest before offering a cut. */
	UFUNCTION(BlueprintPure, Category = "Batch")
	bool CanTakeHarvest() const { return !HasProduct() && !View.bNotBeingSaved; }

	/** What every player sees of the batch. */
	UFUNCTION(BlueprintPure, Category = "Batch")
	FProductBatchView GetView() const { return View; }

	/** Fires on the server every in-game hour with the batch's smell, 0 to 10, before any jar, bag or filter. */
	UPROPERTY(BlueprintAssignable, Category = "Batch")
	FOnSimSmell OnSmell;

	/** Fires for every player when the batch's stage, weight or moisture changes. */
	UPROPERTY(BlueprintAssignable, Category = "Batch")
	FOnBatchViewChanged OnViewChanged;

	/** Takes the buds from a harvest, and what they are. Called by UPlantGrowthComponent::HarvestInto. Server only. */
	bool ReceiveHarvest(const PlantSim::FBatch& Cut, const FDataTableRowHandle& RulesRow, FName Product = NAME_None);

	/**
	 * Fills an empty container with dry, jarred buds of a strain, as a careful grower would have made them: the stash
	 * jar a new run starts with. Ask Was Restored first, or a run already begun gets its jar again. Server only.
	 */
	bool FillStartingJar(const FDataTableRowHandle& Strain, const FDataTableRowHandle& RulesRow, const FDataTableRowHandle& LampRow,
		float Grams, FName Product);

	/** Whether Begin Play put this container back from the save, empty or not. */
	bool WasRestored() const { return bRestored; }

	/** The exact weight, water included. 0 on every PC but the server's: what players are sent is rounded. */
	float GetTrueGrams() const;

	/** The buds and the rules they came with, or null when it's empty. For the scale. Server only: players are told no more than the view. */
	const PlantSim::FBatch* GetBuds() const { return bHasBatch ? &Model : nullptr; }
	const PlantSim::FRules& GetBudRules() const { return ModelRules; }

	/** What is left of the buds after the scale took a bag's worth out. Empty again once the last is gone. Server only. */
	bool KeepWhatIsLeft(const PlantSim::FBatch& Left);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** What every player sees. Sent from the server. */
	UPROPERTY(ReplicatedUsing = OnRep_View, BlueprintReadOnly, Category = "Batch")
	FProductBatchView View;

	UFUNCTION()
	void OnRep_View();

private:
	bool HasServerAuthority() const;

	// Writes a mistake in the set-up to the log and, in red, on the screen.
	void ReportProblem(const FString& Message) const;
	void PublishView();
	void StopSaving();
	void EmptyOut();
	void TickTestClock();
	FString GetSaveKey() const;
	bool RestoreFromSave();
	void WriteToSave();

	// The batch model's state. Server only; never sent to players.
	PlantSim::FBatch Model;
	PlantSim::FRules ModelRules;
	FName ModelRulesRow;
	FName ModelProduct;
	bool bHasBatch = false;
	bool bRestored = false;

	// Set when the save holds this container but it couldn't be used, so it isn't overwritten.
	bool bKeepSaveUntouched = false;

	// The run of the save this was read from at Begin Play (the save subsystem's Get Run Number).
	// -1 until then. A write carries it, and is refused once that run has been deleted.
	int32 SaveRun = -1;

	FTimerHandle TestClockTimer;
};
