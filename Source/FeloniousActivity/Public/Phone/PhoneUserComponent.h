// One player's own end of the room's phone: puts the screen up on their PC, and carries what they press to
// the server. It sits on their player controller, because a player may only call the server through
// something they own. The texts themselves are UPhoneComponent's, the same for everybody.

#pragma once

#include "Components/ActorComponent.h"
#include "CoreMinimal.h"
#include "PhoneUserComponent.generated.h"

class APlayerController;
class SWidget;
class UDataTable;

/** Where the screen's words come from. */
USTRUCT()
struct FPhoneTables
{
	GENERATED_BODY()

	/** DT_Barks. */
	UPROPERTY()
	TObjectPtr<UDataTable> Lines;

	/** DT_PackageSizes. */
	UPROPERTY()
	TObjectPtr<UDataTable> Sizes;

	/** DT_Characters. Without it, a thread is called by its row's name. */
	UPROPERTY()
	TObjectPtr<UDataTable> People;

	/** DT_GameRules, for the day of the week. */
	UPROPERTY()
	TObjectPtr<UDataTable> Rules;
};

UCLASS()
class FELONIOUSACTIVITY_API UPhoneUserComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPhoneUserComponent();

	/** The player's own, given to them now if they have none yet. Null for no player. Server only. */
	static UPhoneUserComponent* Give(APlayerController* Player);

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Puts the screen up on the player's own PC. */
	UFUNCTION(Client, Reliable)
	void ClientOpen();

	/** Yes or no to an order. The selling model checks that it still waits for one. */
	UFUNCTION(Server, Reliable)
	void ServerAnswer(int32 OrderId, bool bAccept);

	UFUNCTION(Server, Reliable)
	void ServerReadThread(FName Thread);

	/** Your price per gram, one step of the game rules higher or lower. The selling model keeps it within their limits. */
	UFUNCTION(Server, Reliable)
	void ServerStepPrice(bool bHigher);

	/** Whether the screen is up, on the player's own PC. */
	bool IsOpen() const { return Screen.IsValid(); }

	/** Takes the screen down and gives the keys and the mouse back to walking. */
	void Close();

	const FPhoneTables& GetTables() const { return Tables; }

private:
	TSharedPtr<SWidget> Screen;

	UPROPERTY(Transient)
	FPhoneTables Tables;
};
