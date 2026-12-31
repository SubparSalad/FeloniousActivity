// A plant in a pot. Add this component to the pot Blueprint (BP_Plant).
//
// The plant itself lives only on the server. Every in-game hour the server runs
// the plant model (PlantModel.h) and sends all players a small FPlantLook (stage,
// size, droop, color...) that the Blueprint uses to draw the plant.
//
// Player actions (water, harvest) reach these functions through server-checked
// abilities, so a player's game can ask but never decide.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/DataTable.h"
#include "Growing/EquipmentRow.h"
#include "Growing/PlantDataRows.h"
#include "Growing/PlantModel.h"
#include "PlantGrowthComponent.generated.h"

class UProductBatchComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPlantStageChanged, EPlantStage, NewStage);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnPlantSignal);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPlantLookChanged, const FPlantLook&, Look);

UCLASS(ClassGroup = (FeloniousActivity), meta = (BlueprintSpawnableComponent))
class FELONIOUSSIM_API UPlantGrowthComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPlantGrowthComponent();

	/** The strain: a row of DT_PlantStrains. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Plant", meta = (RowType = "/Script/FeloniousSim.PlantStrainRow"))
	FDataTableRowHandle Strain;

	/** The biology rules: a row of DT_PlantRules, such as VersionOne. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Plant", meta = (RowType = "/Script/FeloniousSim.PlantRulesRow"))
	FDataTableRowHandle Rules;

	/** Start with a seed already in the pot. Turn off to start with an empty pot until Plant Seed is called. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Plant")
	bool bStartPlanted = true;

	/**
	 * For testing before the game clock drives the plant: when on, the plant moves itself
	 * forward one in-game hour every Real Seconds Per Game Hour. Leave off once the game
	 * clock calls Advance Game Hours.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Plant|Test Clock")
	bool bRunOwnClock = false;

	/** Real seconds per in-game hour for the test clock. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Plant|Test Clock")
	float RealSecondsPerGameHour = 0.f;

	/**
	 * Saves the pot whenever it changes, and puts it back as it was when the game starts
	 * again. Leave off while testing growth, so every Play starts from a seed; turn on
	 * for the end-of-day save (build week 20).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Plant|Save")
	bool bSaveAndLoad = false;

	/** This pot's name in the save. Every pot needs a different one. Empty uses the actor's name, such as BP_Plant_C_1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Plant|Save")
	FString SaveId;

	/** Puts a fresh seed in the pot, replacing whatever was there. Server only. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Plant")
	void PlantSeed();

	/** Puts another strain's seeds by for the next sowing. Refused over a living plant, or for a row that doesn't read. Server only. */
	bool ChangeStrain(const FDataTableRowHandle& Row);

	/** Runs the plant forward. Call once per in-game hour from the game clock, or with 8 for a night's sleep. Server only. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Plant")
	void AdvanceGameHours(int32 Hours = 1);

	/**
	 * Pours water, as a share of the pot (1 fills an empty pot). Extra water drains out and washes out some food.
	 * A pour that isn't a real number is refused. Server only.
	 */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Plant")
	void AddWater(float PotShare);

	/** Adds plant food to the soil. An amount that isn't a real number is refused. Server only. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Plant")
	void AddFeed(float Amount);

	/**
	 * Tells the plant about the lamp above it. Call when the lamp is switched, moved or swapped.
	 * Lamp numbers come from the lamp's row in DT_Equipment. The height is from the soil to the lamp.
	 * A lamp with a number that isn't real is refused, and the plant keeps the lamp it had. Server only.
	 */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Plant")
	void SetLamp(const FGrowLampLight& InLamp, float InLampHeightAboveSoilCm, bool bInLampOn);

	/**
	 * Tells the plant that the room's own light reached it during the in-game hour that is passing now: the closet
	 * was open with the room lit, if only for a moment. It counts for this one hour, so say it again at the start
	 * of every hour the light still gets in. A flowering plant takes it as a break in its dark. Returns false when
	 * nothing comes of it: the pot is empty, the plant is dead, or its rules row takes no notice of the room. Server only.
	 */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Plant")
	bool LetRoomLightIn();

	/**
	 * The notch the lamp above this pot hangs on when the level starts: the one it was left on in the save,
	 * or the lamp row's Hang Start Cm in a new run. 0 is the lowest notch. The lamp asks this on Begin Play
	 * and hangs itself there before it calls Set Lamp, because what Set Lamp says wins over the save. It can
	 * ask before this pot has started. Ask on the server: a player's PC has no save, and gets the starting notch.
	 */
	UFUNCTION(BlueprintPure, Category = "Plant")
	int32 GetLampStartNotch(const FEquipmentRow& LampRow) const;

	/** How high a lamp hangs after moving this many notches up, or down when negative, kept within its row's Hang Min and Hang Max. */
	static float GetLampHeightAfter(const FEquipmentRow& LampRow, float HangsAtCm, int32 Notches);

	/** Whether Begin Play put a saved pot back. Server only. */
	bool WasRestored() const { return bRestored; }
	/** The lamp this pot was last told about. Only the server knows. */
	bool IsLampOn() const { return bLampOn; }
	float GetLampHeightAboveSoilCm() const { return LampHeightAboveSoilCm; }

	/** Whether this strain flowers only once its nights are long, so its lamp needs a timer. Server only. */
	bool WaitsForLongNights() const;
	/** Whole in-game hours this plant has lived, by its own age, which the save keeps. Server only. */
	int32 GetGameHoursSinceSown() const;

	/** For the debug room's "fa.Look": how high the lamp this pot was last told about hangs. Only the server knows. */
	FString DebugDescribeLamp() const;

	/**
	 * Cuts the plant and puts the buds into a batch (on a drying line, jar or tray), leaving the pot empty.
	 * Trim Quality is 0 to 1 from the trimming mini-game; below 0, or not a real number, uses the rules' default. Returns false
	 * if there was nothing to harvest or the batch already holds buds. Server only.
	 */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Plant")
	bool HarvestInto(UProductBatchComponent* Batch, float TrimQuality = -1.0f);

	/** Whether there is anything worth cutting. Always no once this pot's saving has stopped, because Harvest Into is refused then. Works for every player. */
	UFUNCTION(BlueprintPure, Category = "Plant")
	bool CanHarvest() const;

	/** The plant itself and the numbers it grows by, for the end of the day's summary. Null for an empty pot. Server only. */
	const PlantSim::FPlant* GetPlant() const { return bRowsLoaded && bHasPlant ? &Model : nullptr; }
	const PlantSim::FStrain& GetModelStrain() const { return ModelStrain; }
	const PlantSim::FRules& GetModelRules() const { return ModelRules; }
	PlantSim::FLamp GetModelLamp() const { return { Lamp.LightOutput, Lamp.BestDistanceCm, Lamp.BurnDistanceCm }; }

	/** What every player sees of the plant. */
	UFUNCTION(BlueprintPure, Category = "Plant")
	FPlantLook GetLook() const { return Look; }

	/**
	 * Picks the male flowers off a plant that grew them after broken nights. Returns false if it has none
	 * or they have already opened. The next broken night brings them back. Server only.
	 */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Plant")
	bool PickMaleFlowers();

	/** Test key for the plant-health checks: sets stress and health, 0 to 1. Server only. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Plant|Debug")
	void DebugSetStressAndHealth(float Stress, float Health);

	/**
	 * Test key for broken nights: counts this many broken nights against a flowering plant at once, by the same
	 * rule a lamp left on in the dark goes through. Fires the same signals. Says why in the log if the rule
	 * doesn't apply to this plant. Server only.
	 */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Plant|Debug")
	void DebugBreakNights(int32 Nights = 1);

	/** Test key for broken nights: one line with the night trouble, the broken nights it takes and the male flowers. Server only. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Plant|Debug")
	FString DebugDescribeNights() const;

#if !UE_BUILD_SHIPPING
	/**
	 * The debug room's "fa.Grow": grows the plant to ripe with good care, without moving the day.
	 * Plants a seed first if the pot is empty or the plant died. Server only.
	 */
	void DebugGrowToRipe();

	/**
	 * The debug room's "fa.Flower": the same, but stops the hour the plant starts flowering, which is
	 * where broken nights begin to count. Does nothing to a plant that is already flowering or past it.
	 */
	void DebugGrowToFlowering();
#endif

	/** Fires on the server when the plant moves to a new stage. */
	UPROPERTY(BlueprintAssignable, Category = "Plant")
	FOnPlantStageChanged OnStageChanged;

	/** Fires on the server when the plant dies. */
	UPROPERTY(BlueprintAssignable, Category = "Plant")
	FOnPlantSignal OnPlantDied;

	/** Fires on the server after each in-game hour the plant lives through, for whatever runs by the clock: a lamp timer. */
	FSimpleMulticastDelegate OnHourPassed;

	/** Fires on the server when the pot water drops below the comfortable level. */
	UPROPERTY(BlueprintAssignable, Category = "Plant")
	FOnPlantSignal OnPlantThirsty;

	/** Fires on the server when the soil food drops below the comfortable level. */
	UPROPERTY(BlueprintAssignable, Category = "Plant")
	FOnPlantSignal OnPlantHungry;

	/** Fires on the server the morning after a flowering plant's night was too short or interrupted. */
	UPROPERTY(BlueprintAssignable, Category = "Plant")
	FOnPlantSignal OnNightBroken;

	/** Fires on the server when broken nights make the plant grow male flowers. They can be picked off until they open. */
	UPROPERTY(BlueprintAssignable, Category = "Plant")
	FOnPlantSignal OnGrewMaleFlowers;

	/** Fires on the server when the male flowers open. From here on the plant sheds pollen. */
	UPROPERTY(BlueprintAssignable, Category = "Plant")
	FOnPlantSignal OnMaleFlowersOpened;

	/** Fires on the server every in-game hour with the plant's smell, 0 to 10, before any filter. For the heat system. */
	UPROPERTY(BlueprintAssignable, Category = "Plant")
	FOnSimSmell OnSmell;

	/** Fires for every player whenever the plant's look changes. Update the mesh and materials from it. */
	UPROPERTY(BlueprintAssignable, Category = "Plant")
	FOnPlantLookChanged OnLookChanged;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** What every player sees. Sent from the server. */
	UPROPERTY(ReplicatedUsing = OnRep_Look, BlueprintReadOnly, Category = "Plant")
	FPlantLook Look;

	UFUNCTION()
	void OnRep_Look();

private:
	bool HasServerAuthority() const;
	bool LoadRows();
	void PublishLook();
	FPlantLook CurrentLook() const;
	void StopSaving();
	void TickTestClock();
	void ReportProblem(const FString& Message) const;
	void BroadcastNightEvents(uint32 Events);
#if !UE_BUILD_SHIPPING
	void DebugGrowTo(PlantSim::EStage Until);
#endif
	FString GetSaveKey() const;
	bool RestoreFromSave();
	void WriteToSave();

	// The plant model's state. Server only; never sent to players.
	PlantSim::FPlant Model;
	PlantSim::FStrain ModelStrain;
	PlantSim::FRules ModelRules;
	bool bRowsLoaded = false;
	bool bHasPlant = false;

	FGrowLampLight Lamp;
	float LampHeightAboveSoilCm = 0.f;
	bool bLampOn = false;
	bool bRoomLightThisHour = false; // Let Room Light In was called since the last in-game hour passed. Not saved
	bool bLampCameOn = false;        // the lamp was switched on since the last in-game hour passed. Not saved
	bool bRestored = false;          // Begin Play put a saved pot back

	// Actors in a level start in no fixed order, so the lamp can speak before this pot has
	// started. What it said then wins over the lamp in the save, as it does the other way round.
	bool bToldAboutLamp = false;

	// Off until Begin Play has read the save. Writing sooner would put an empty pot over the saved plant.
	bool bSaveRead = false;

	// Set when the save holds this pot but it couldn't be used: the save is then left
	// alone instead of being overwritten, so the problem can be fixed without losing it.
	bool bKeepSaveUntouched = false;

	// The run of the save this was read from at Begin Play (the save subsystem's Get Run Number).
	// -1 until then. A write carries it, and is refused once that run has been deleted.
	int32 SaveRun = -1;

	FTimerHandle TestClockTimer;
};
