// The game's one clock, on the game state. The server runs it: every in-game hour it grows the pots, ages
// the batches and tells the economy, and it saves the time (section 2) with what that hour changed, and
// once more when play ends. Players' PCs are sent the minute and the run's seed, which is all a sky or a
// wall clock needs. The arithmetic is in GameClock.h.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/DataTable.h"
#include "GameClockComponent.generated.h"

UCLASS(ClassGroup = (FeloniousActivity), meta = (BlueprintSpawnableComponent))
class FELONIOUSSIM_API UGameClockComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UGameClockComponent();

	/** The clock of the world the object is in, or null: a level with another game state has none. */
	static UGameClockComponent* Get(const UObject* WorldContextObject);

	/** The length of a day and where a new run's clock starts: a row of DT_GameRules. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clock", meta = (RowType = "/Script/FeloniousSim.GameRulesRow"))
	FDataTableRowHandle GameRules;

	/** Game minutes since midnight at the start of day 1. The same on every PC. */
	UFUNCTION(BlueprintPure, Category = "Clock")
	int64 GetMinute() const { return Minute; }

	/** The run's one seed, for the sky's weather and sights. 0 until the server has it. */
	int64 GetSeed() const { return Seed; }

	/** Whether time passes by itself. */
	bool IsRunning() const { return bRunning; }

	/** Plays this many game minutes at once, every hour among them as if it had been waited out. Server only. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Clock")
	void SkipMinutes(int64 Minutes);

	/** Stops time, or lets it run on. Server only. */
	void SetRunning(bool bRun);

	/** Sets the clock without playing the time in between: for pictures and tests. Server only. */
	void DebugSetMinute(int64 NewMinute);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	bool HasServerAuthority() const;
	void LoadRules();
	void Restore();
	void PickSeed();
	void Advance(int64 Minutes);
	void PassHour();
	void SetMinute(int64 NewMinute);
	void WriteToSave();

	UPROPERTY(Replicated)
	int64 Minute = 0;

	UPROPERTY(Replicated)
	int64 Seed = 0;

	double RealMinutesPerGameDay = 0.0; // 0 until the rules are read, and then no time passes
	double Part = 0.0;                  // of the next game minute
	bool bRunning = true;
	bool bStarted = false;              // Begin Play has read the save: writing sooner would reset the saved day
	bool bKeepSaveUntouched = false;    // the save holds a clock this game couldn't read
	int32 SaveRun = -1;
};
