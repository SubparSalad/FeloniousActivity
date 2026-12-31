// The mattress in the studio: where a day ends. Everybody in the room lies down, the night is played on the server
// hour by hour (the plant grows, customers come and go, rent falls due), the save is tidied, and each player reads the
// day's summary and wakes up at the start. It also keeps the notes the summary is picked from, section 3 of the save
// (Saving/DaySaveSections.h), and puts to sleep whoever is still up at the pass-out hour. The rules are DaySim's.

#pragma once

#include "CoreMinimal.h"
#include "Day/DayModel.h"
#include "Economy/EconomyModel.h"
#include "Engine/StaticMeshActor.h"
#include "Interact/FeloniousUsable.h"
#include "Saving/DaySaveSections.h"
#include "Story/LinePicker.h"
#include "StudioBed.generated.h"

class AGameModeBase;
class APlayerController;
class APlayerState;
class APottedPlant;
class UEconomyComponent;
class UGameClockComponent;
struct FPlantLook;

/** Somebody at the bed: they pressed E once, or lie down already. */
USTRUCT()
struct FBedUser
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<APlayerState> Who;

	UPROPERTY()
	bool bLying = false;

	double AskedAt = 0.0; // the server's own: when they pressed once
};

UCLASS()
class FELONIOUSACTIVITY_API AStudioBed : public AStaticMeshActor, public IFeloniousUsable
{
	GENERATED_BODY()

public:
	AStudioBed();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void Tick(float DeltaSeconds) override;

	virtual FText UsePrompt(const FVector& HitAt) const override;
	virtual FText UsePromptFor(const APawn* User, const FVector& HitAt) const override;
	virtual FText WhyNot(const APawn* User, const FVector& HitAt) const override;
	virtual void UseBy(APawn* User, const FVector& HitAt) override;

	/** How many lie down, and how many there are. The same on every PC. */
	int32 GetAsleep() const;
	int32 GetPlayers() const;

	/** This player has read the summary. Time runs on once everybody has. Server only. */
	void GotUp(APlayerController& Player);

	/** Whether the night is over and somebody still reads about it. */
	bool IsMorning() const { return bMorning; }

	/** The notes for the day's summary, for tests. Server only. */
	const DaySim::FDay& GetToday() const { return Notes.Day; }

	/** The bed's lines for the debug room. */
	void Describe(TArray<FString>& Out) const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void PlayerJoined(AGameModeBase* GameMode, APlayerController* Player);
	UEconomyComponent* GetEconomy() const;
	UGameClockComponent* GetClock() const;
	const FBedUser* Find(const APawn* User) const;

	/** Reads section 3 once the clock and the money stand. */
	bool Begin(UEconomyComponent& Economy, const UGameClockComponent& Clock);
	void WriteNotes();
	void WatchPot();

	/** The mattress, on every PC. Users can't tell the others: when the last one lies down, the night clears it in the same frame. */
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastLieDown();

	void HeardMoney(const EconomySim::FEvents& Events);

	UFUNCTION()
	void PotLooksNew(const FPlantLook& Look);

	UFUNCTION()
	void PlantDied();

	/** Who walked off gets up again, and a first press is forgotten after a moment. */
	void DropWhoLeft();
	bool CanNightStart() const;
	void Night(UEconomyComponent& Economy, UGameClockComponent& Clock, bool bPassedOut);
	DaySim::EPlantLine TakePlantLine(bool& bOutNoPlant, bool& bOutSoaked);
	FName PickRow(const char* Situation, const char* Fixed);
	void MoveToStart(APlayerController& Player) const;

	UPROPERTY(Replicated)
	TArray<FBedUser> Users;

	/** The night is over, and not everybody has got up from the summary. Time stands still. */
	UPROPERTY(Replicated)
	bool bMorning = false;

	// The rest is the server's own, but for the hours, which every PC reads for itself.
	DaySim::FHours Hours;
	TArray<TWeakObjectPtr<APlayerController>> Reading;
	SaveSim::FDaySave Notes;
	StorySim::FLineBook Lines;
	TWeakObjectPtr<APottedPlant> Pot;
	bool bHadPlant = false; // as the pot last looked, to see a seed go in and water arrive
	float LastWater = 0.f;
	int64 LastMinute = 0;
	int32 SaveRun = -1;
	bool bBegun = false;
	bool bKeepSaveUntouched = false; // the save holds notes this game couldn't read
};
