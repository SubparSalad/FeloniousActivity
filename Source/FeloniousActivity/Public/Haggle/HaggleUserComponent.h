// One player's own end of a haggle at the front door: puts the choice up on their PC, and carries what they press to the
// server. It sits on their player controller, because a player may only call the server through something they own.
// Who is asked and what an answer does are UHaggleComponent's.

#pragma once

#include "Components/ActorComponent.h"
#include "CoreMinimal.h"
#include "HaggleUserComponent.generated.h"

class APlayerController;
class SWidget;
class UDoorVisitsComponent;
class UHaggleComponent;

/** One counter-offer, as it is sent to the player who chooses. */
USTRUCT()
struct FHaggleView
{
	GENERATED_BODY()

	UPROPERTY()
	int32 OrderId = 0;

	/** The row in DT_Characters. */
	UPROPERTY()
	FName Person;

	/** What they offer, what you get if they pay your price, and what you get in the middle. */
	UPROPERTY()
	int64 OfferCents = 0;

	UPROPERTY()
	int64 HoldCents = 0;

	UPROPERTY()
	int64 MiddleCents = 0;
};

UCLASS()
class FELONIOUSACTIVITY_API UHaggleUserComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UHaggleUserComponent();

	/** The player's own, given to them now if they have none yet. Null for no player. Server only. */
	static UHaggleUserComponent* Give(APlayerController* Player);

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Asks this player, for that door. Server only. */
	void Ask(UHaggleComponent& From, UDoorVisitsComponent& Visits, const FHaggleView& Offer);

	/** The haggle is over, or somebody else's. */
	UFUNCTION(Client, Reliable)
	void ClientClose();

	/** Whether the choice is up, on the player's own PC. */
	bool IsOpen() const { return Screen.IsValid(); }

	/** What the player pressed. Takes the choice down, and gives the keys and the mouse back to walking. */
	void Choose(int32 OrderId, bool bHold);
	void ShutDoor(int32 OrderId);

	/** Takes the choice down, on the player's own PC, and answers nothing. */
	void Close();

private:
	UFUNCTION(Client, Reliable)
	void ClientOpen(UDoorVisitsComponent* Visits, const FHaggleView& Offer);

	UFUNCTION(Server, Reliable)
	void ServerAnswer(int32 OrderId, bool bHold);

	UFUNCTION(Server, Reliable)
	void ServerShutDoor(int32 OrderId);

	TSharedPtr<SWidget> Screen;
	TWeakObjectPtr<UHaggleComponent> Asker; // the server's own
};
