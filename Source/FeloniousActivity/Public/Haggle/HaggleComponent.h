// The front door's side of a haggle: which bag was handed to whom, and who chooses. It lives on the server only.
// The bag stays in the room until it is sold: only then is it handed over, in the same save as the cash. A haggle that
// ends any other way (they walk off, they give up waiting, the door is shut) only closes the choice.

#pragma once

#include "Components/ActorComponent.h"
#include "CoreMinimal.h"
#include "Economy/EconomyModel.h"
#include "HaggleComponent.generated.h"

class ABaggie;
class AGameModeBase;
class APlayerController;
class AVisitor;
class UDoorVisitsComponent;
class UEconomyComponent;

UCLASS()
class FELONIOUSACTIVITY_API UHaggleComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UHaggleComponent();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** The visitor was handed this bag and offered less. Whoever holds the bag chooses. */
	void Begin(AVisitor& With, ABaggie& Offered);

	/** Hold your price, or meet in the middle. Only from the player who was asked, and only while the bag is there to hand over. */
	void Answer(const APlayerController& Player, int32 OfOrder, bool bHold);

	/** Shuts the door on them, from the player who was asked. */
	void ShutDoor(const APlayerController& Player, int32 OfOrder);

private:
	void PlayerJoined(AGameModeBase* GameMode, APlayerController* Player);
	UDoorVisitsComponent* GetVisits() const;
	UEconomyComponent* GetEconomy() const;
	/** Whether they still wait for an answer, and the bag is as it was offered. */
	bool CanAnswer() const;
	APlayerController* FindSomebodyAtTheDoor() const;
	void Ask(APlayerController* Player);
	void Forget();

	int32 OrderId = 0; // 0: nobody haggles
	TWeakObjectPtr<AVisitor> Visitor;
	TWeakObjectPtr<ABaggie> Bag;
	EconomySim::FBag Contents; // what they made their offer for
	TWeakObjectPtr<APlayerController> Chooser;
};
