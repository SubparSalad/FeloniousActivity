// Every request is checked on the server, in this order (docs/multiplayer.md):
// 1. Who: the asking player's character exists. 2. Reach: within reach of where the server has it, not through a wall.
// 3. State: the thing is free, or the player really holds it. 4. Numbers: the point asked for is a real point.
// 5. Pace: no faster than a hand. 6. First come, first served: the second to ask for one thing finds it taken.

#include "Player/HoldAbilities.h"

#include "AbilitySystemComponent.h"
#include "Interact/Holdable.h"
#include "Player/FeloniousCharacter.h"

UE_DEFINE_GAMEPLAY_TAG(TAG_Ability_PickUp, "Ability.PickUp");
UE_DEFINE_GAMEPLAY_TAG(TAG_Ability_PutDown, "Ability.PutDown");

namespace
{
	constexpr double BetweenActions = 0.2;   // seconds
	constexpr double Jitter = 0.1;           // seconds two requests may arrive closer together than they were sent
	constexpr float LevelEnough = 0.7f;      // the surface's normal points at least this much up: under about 45 degrees

	// The point the player aimed at, if they sent a usable one that their character can reach.
	bool AimedAt(const AFeloniousCharacter& Who, const FGameplayEventData& Asked, FVector& OutPoint)
	{
		const FGameplayAbilityTargetData* Data = Asked.TargetData.Get(0);
		const FHitResult* Hit = Data ? Data->GetHitResult() : nullptr;
		if (!Hit)
		{
			return false;
		}
		OutPoint = Hit->ImpactPoint;
		return !OutPoint.ContainsNaN() && Who.CanReach(OutPoint);
	}
}

UHoldAbility::UHoldAbility()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;
}

void UHoldAbility::ListenFor(const FGameplayTag& Tag)
{
	FAbilityTriggerData Trigger;
	Trigger.TriggerTag = Tag;
	Trigger.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;
	AbilityTriggers.Add(Trigger);
}

bool UHoldAbility::ShouldAbilityRespondToEvent(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayEventData* Payload) const
{
	const AFeloniousCharacter* Who = ActorInfo ? Cast<AFeloniousCharacter>(ActorInfo->AvatarActor.Get()) : nullptr;
	AHoldable* Thing = nullptr;
	FHoldState State;
	if (!Who || !Payload)
	{
		return false;
	}
	// The player's own game keeps the full pause. The server, asked from another PC, allows for an uneven connection.
	const double Pause = Who->IsLocallyControlled() ? BetweenActions : BetweenActions - Jitter;
	return Who->GetWorld()->GetTimeSeconds() - Who->HandUsedAt >= Pause && Decide(*Who, *Payload, Thing, State);
}

void UHoldAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	AFeloniousCharacter* Who = ActorInfo ? Cast<AFeloniousCharacter>(ActorInfo->AvatarActor.Get()) : nullptr;
	AHoldable* Thing = nullptr;
	FHoldState State;
	if (!Who || !TriggerEventData || !Decide(*Who, *TriggerEventData, Thing, State))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}
	Who->HandUsedAt = Who->GetWorld()->GetTimeSeconds();
	if (HasAuthority(&ActivationInfo))
	{
		Thing->SetState(State);
	}
	else
	{
		Thing->Expect(State);
		FPredictionKey Key = ActivationInfo.GetActivationPredictionKey();
		Key.NewRejectedDelegate().BindUObject(Thing, &AHoldable::ShowActual);
	}
	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}

UGA_PickUp::UGA_PickUp()
{
	ListenFor(TAG_Ability_PickUp);
}

bool UGA_PickUp::Decide(const AFeloniousCharacter& Who, const FGameplayEventData& Asked, AHoldable*& OutThing, FHoldState& OutState) const
{
	OutThing = Cast<AHoldable>(const_cast<AActor*>(ToRawPtr(Asked.Target)));
	FVector At;
	if (!OutThing || OutThing->GetState().Holder || Who.GetHolding() || !AimedAt(Who, Asked, At) || !Who.CanSee(*OutThing, At))
	{
		return false;
	}
	OutState = OutThing->GetState();
	OutState.Holder = const_cast<AFeloniousCharacter*>(&Who);
	return true;
}

UGA_PutDown::UGA_PutDown()
{
	ListenFor(TAG_Ability_PutDown);
}

bool UGA_PutDown::Decide(const AFeloniousCharacter& Who, const FGameplayEventData& Asked, AHoldable*& OutThing, FHoldState& OutState) const
{
	OutThing = Who.GetHolding();
	FVector At;
	FVector Surface;
	if (!OutThing || !AimedAt(Who, Asked, At) || !Who.FindSurface(At, Surface) || Surface.Z < LevelEnough)
	{
		return false;
	}
	OutState = OutThing->GetState();
	OutState.Holder = nullptr;
	OutState.At.SetLocation(At + FVector(0.f, 0.f, OutThing->PivotHeight()));
	return true;
}
