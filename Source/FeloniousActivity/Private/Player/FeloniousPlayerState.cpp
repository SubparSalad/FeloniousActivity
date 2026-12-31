#include "Player/FeloniousPlayerState.h"

#include "AbilitySystemComponent.h"

AFeloniousPlayerState::AFeloniousPlayerState()
{
	Abilities = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("Abilities"));
	Abilities->SetIsReplicated(true);
	Abilities->SetReplicationMode(EGameplayEffectReplicationMode::Mixed);
	// A player state is sent rarely by default, which makes abilities feel slow to start.
	SetNetUpdateFrequency(100.f);
}
