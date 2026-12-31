// One player's own end of the night: puts the day's summary up on their PC when they wake, or the eviction screen
// when the run is over, and carries what they press to the server. It sits on their player controller, because a
// player may only call the server through something they own. When the night comes and what it does are AStudioBed's.

#pragma once

#include "Components/ActorComponent.h"
#include "CoreMinimal.h"
#include "Economy/EconomyDataRows.h"
#include "Phone/PhoneUserComponent.h"
#include "NightUserComponent.generated.h"

class APlayerController;
class AStudioBed;
class SWidget;

/** A night that is over, as it is sent to every player. */
USTRUCT()
struct FNightSummary
{
	GENERATED_BODY()

	/** The day that ended. Its Day is 0 when none has: a run starts before dawn, and that sleep ends the same morning. */
	UPROPERTY()
	FEconomyDaySummary Ended;

	/** The day they woke up on. */
	UPROPERTY()
	int32 Today = 1;

	/** Rows of DT_Barks, or None for nothing to say. */
	UPROPERTY()
	FName MoneyLine;

	UPROPERTY()
	FName PlantLine;

	UPROPERTY()
	int64 RentCents = 0;

	/** 0 on rent day itself, and below it when there is no rent. */
	UPROPERTY()
	int32 DaysUntilRent = -1;

	/** Whether the night is in the save, and otherwise why not: a row of DT_ScreenText. None in a level that never saves. */
	UPROPERTY()
	bool bSaved = false;

	UPROPERTY()
	FName SaveProblem;
};

/** What Start over does with the save. */
enum class EStartOver : uint8
{
	DeleteSave, // the lost run is the one in the save
	KeepSave,   // the game left the save alone, damaged or not this run's, and so does this
	Stuck       // the save can't be deleted, and the lost run would only be loaded from it again
};

UCLASS()
class FELONIOUSACTIVITY_API UNightUserComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UNightUserComponent();

	/** The player's own, given to them now if they have none yet. Null for no player. Server only. */
	static UNightUserComponent* Give(APlayerController* Player);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Shows this player what the night brought. The bed hears when they get up. Server only. */
	void Show(AStudioBed& From, const FNightSummary& Night);

	/** Whether the summary or the eviction screen is up, on the player's own PC. */
	bool IsOpen() const { return Screen.IsValid(); }
	bool IsShowingEviction() const { return IsOpen() && bEviction; }

	// What the player pressed.
	void WakeUp();
	void Quit();
	void StartOver();

	/** Only whoever has the save can begin a new run. */
	bool CanStartOver() const;

	/** What is wrong with the save, for the screen to show, or empty. */
	FText GetProblem() const { return Problem; }

private:
	UFUNCTION(Client, Reliable)
	void ClientShow(const FNightSummary& Night);

	UFUNCTION(Server, Reliable)
	void ServerWakeUp();

	void ShowEviction();
	void LoadTables();
	void PutUp(const TSharedRef<SWidget>& NewScreen);
	void Close();
	FText ProblemWords(FName Row);
	EStartOver HowToStartOver() const;
	/** What is wrong with the save, and what that means for starting over. */
	FText StartOverWords(EStartOver How);

	TSharedPtr<SWidget> Screen;
	bool bEviction = false;
	bool bToldOfProblem = false; // a second press of Save and quit goes, saved or not
	FText Problem;
	TWeakObjectPtr<AStudioBed> Bed; // the server's own

	UPROPERTY(Transient)
	FPhoneTables Tables;

	/** DT_ScreenText. */
	UPROPERTY(Transient)
	TObjectPtr<UDataTable> ScreenText;
};
