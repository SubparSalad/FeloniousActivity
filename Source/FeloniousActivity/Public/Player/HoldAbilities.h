// Picking up and putting down, through the Gameplay Ability System. The player's own game asks with a gameplay
// event, shows the result at once, and takes it back if the server says no (docs/multiplayer.md).

#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "NativeGameplayTags.h"
#include "HoldAbilities.generated.h"

class AFeloniousCharacter;
class AHoldable;
struct FHoldState;

FELONIOUSACTIVITY_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Ability_PickUp);
FELONIOUSACTIVITY_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Ability_PutDown);

UCLASS(Abstract)
class FELONIOUSACTIVITY_API UHoldAbility : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UHoldAbility();

	/** Asked in the player's own game and again on the server, before anything changes. */
	virtual bool ShouldAbilityRespondToEvent(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayEventData* Payload) const override;
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

protected:
	void ListenFor(const FGameplayTag& Tag);

	/** Whether the request may be done, and if so which thing changes and what its state becomes. */
	virtual bool Decide(const AFeloniousCharacter& Who, const FGameplayEventData& Asked, AHoldable*& OutThing, FHoldState& OutState) const
		PURE_VIRTUAL(UHoldAbility::Decide, return false;);
};

UCLASS()
class FELONIOUSACTIVITY_API UGA_PickUp : public UHoldAbility
{
	GENERATED_BODY()

public:
	UGA_PickUp();

protected:
	virtual bool Decide(const AFeloniousCharacter& Who, const FGameplayEventData& Asked, AHoldable*& OutThing, FHoldState& OutState) const override;
};

UCLASS()
class FELONIOUSACTIVITY_API UGA_PutDown : public UHoldAbility
{
	GENERATED_BODY()

public:
	UGA_PutDown();

protected:
	virtual bool Decide(const AFeloniousCharacter& Who, const FGameplayEventData& Asked, AHoldable*& OutThing, FHoldState& OutState) const override;
};
