// One per player, on the server and on every screen. It holds the player's Gameplay Ability System component,
// which outlives the character (docs/multiplayer.md).

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "GameFramework/PlayerState.h"
#include "FeloniousPlayerState.generated.h"

class UAbilitySystemComponent;

UCLASS()
class FELONIOUSACTIVITY_API AFeloniousPlayerState : public APlayerState, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	AFeloniousPlayerState();

	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override { return Abilities; }

private:
	UPROPERTY(VisibleAnywhere, Category = "Player")
	TObjectPtr<UAbilitySystemComponent> Abilities;
};
