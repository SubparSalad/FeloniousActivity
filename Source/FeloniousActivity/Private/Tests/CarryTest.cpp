// Picking up, carrying and putting down, through the player's own E, and watering with the can in hand.
// Run it with -game on L_Studio. It sows the level's pot, so run it in a game of its own.

#include "Misc/AutomationTest.h"
#include "AbilitySystemComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Growing/PlantGrowthComponent.h"
#include "Interact/Holdable.h"
#include "Interact/PottedPlant.h"
#include "Player/FeloniousCharacter.h"
#include "Player/HoldAbilities.h"
#include "TestSave.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace Carrying
{
	struct FState
	{
		int32 Step = 0;
		double Since = 0.0;
		TWeakObjectPtr<AHoldable> Can;
		FVector Floor = FVector::ZeroVector;
		/** Where the thing is to be put down. Worked out once, since looking there turns the player. */
		FVector Spot = FVector::ZeroVector;
	};

	UWorld* World()
	{
		for (const FWorldContext& Context : GEngine->GetWorldContexts())
		{
			if (Context.WorldType == EWorldType::Game || Context.WorldType == EWorldType::PIE)
			{
				return Context.World();
			}
		}
		return nullptr;
	}

	void LookAt(const AFeloniousCharacter& Who, const FVector& Point)
	{
		Who.GetController()->SetControlRotation((Point - Who.GetPawnViewLocation()).Rotation());
	}

	// The floor straight below a point.
	FVector FloorUnder(const AFeloniousCharacter& Who, const FVector& Point)
	{
		FHitResult Hit;
		const FCollisionQueryParams Query(NAME_None, true, &Who);
		return Who.GetWorld()->LineTraceSingleByChannel(Hit, Point, Point - FVector(0.f, 0.f, 400.f), ECC_Visibility, Query) ? Hit.ImpactPoint : Point;
	}
}

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FCarrySteps, FAutomationTestBase*, Test, TSharedRef<Carrying::FState>, State);

bool FCarrySteps::Update()
{
	const double Now = FPlatformTime::Seconds();
	if (State->Since == 0.0)
	{
		State->Since = Now;
		return false;
	}
	// Long enough between steps for the hand to be free again, and for the level to have settled at the start.
	if (Now - State->Since < (State->Step == 0 ? 3.0 : 0.5))
	{
		return false;
	}
	State->Since = Now;

	UWorld* Where = Carrying::World();
	APlayerController* Controller = Where ? Where->GetFirstPlayerController() : nullptr;
	AFeloniousCharacter* Who = Controller ? Cast<AFeloniousCharacter>(Controller->GetPawn()) : nullptr;
	APottedPlant* Pot = nullptr;
	for (TActorIterator<APottedPlant> It(Where); Where && It; ++It)
	{
		Pot = *It;
	}
	if (!Who || !Pot)
	{
		Test->AddError(TEXT("No player or pot. Run it with -game on L_Studio."));
		return true;
	}
	if (!TestSave::IsTheTests(*Test, Who))
	{
		return true; // the pot is in the save, so sowing it would change somebody's own run
	}
	AHoldable* Can = State->Can.Get();
	const FVector Ahead = Who->GetActorForwardVector();
	const FVector Side = Who->GetActorRightVector();

	switch (State->Step++)
	{
	case 0:
	{
		State->Floor = Carrying::FloorUnder(*Who, Who->GetActorLocation() + Ahead * 90.f);
		Can = Where->SpawnActor<AHoldable>(AHoldable::StaticClass(), FTransform(FQuat::Identity, State->Floor + FVector(0.f, 0.f, 10.f), FVector(0.2f)));
		Can->Name = FText::FromString(TEXT("test crate"));
		Can->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
		State->Can = Can;
		Test->TestNotNull(TEXT("the player has an ability component"), Who->GetAbilitySystemComponent());
		Carrying::LookAt(*Who, Can->GetActorLocation());
		return false;
	}
	case 1:
	{
		Test->TestEqual(TEXT("prompt on the crate"), Who->CurrentPrompt().ToString(), FString(TEXT("Pick up the test crate")));
		// From across the room: the crate is named, but the point is out of reach.
		FHitResult Far(Can, Can->GetStaticMeshComponent(), Can->GetActorLocation() + Ahead * 600.f, -Ahead);
		FGameplayEventData Asked;
		Asked.Target = Can;
		Asked.TargetData.Add(new FGameplayAbilityTargetData_SingleTargetHit(Far));
		Who->GetAbilitySystemComponent()->HandleGameplayEvent(TAG_Ability_PickUp, &Asked);
		Test->TestNull(TEXT("grabbing from across the room does nothing"), Who->GetHolding());
		Who->UsePressed();
		return false;
	}
	case 2:
		Test->TestTrue(TEXT("E picks it up"), Who->GetHolding() == Can);
		Test->TestTrue(TEXT("and it rides on the player"), Can && Can->GetAttachParentActor() == Who);
		State->Spot = Carrying::FloorUnder(*Who, State->Floor + Side * 40.f + FVector(0.f, 0.f, 50.f));
		Carrying::LookAt(*Who, State->Spot);
		return false;
	case 3:
		Test->TestEqual(TEXT("prompt on the floor"), Who->CurrentPrompt().ToString(), FString(TEXT("Put down the test crate")));
		Who->UsePressed();
		return false;
	case 4:
	{
		Test->TestNull(TEXT("E puts it down"), Who->GetHolding());
		const FVector At = Can->GetActorLocation();
		Test->TestTrue(TEXT("standing on the floor"), FMath::IsNearlyEqual(At.Z, State->Floor.Z + 10.f, 2.0));
		Test->TestTrue(TEXT("where the player looked"), FVector::Dist2D(At, State->Spot) < 5.f);

		// A pot with a can of its own is only watered with that can in hand.
		const FName WasTag = Pot->WateringCanTag;
		Test->AddInfo(FString::Printf(TEXT("the pot asked for '%s' before"), *WasTag.ToString()));
		Can->Tags.Add(TEXT("TestCan"));
		Pot->WateringCanTag = TEXT("TestCan");
		for (int32 Press = 0; Press < 2 && !Pot->FindComponentByClass<UPlantGrowthComponent>()->GetLook().bHasPlant; ++Press)
		{
			Pot->Use(Pot->GetActorLocation());
			Test->AddInfo(TEXT("filled or sown"));
		}
		// A new one: the pot is saved, so an earlier game may have left a plant here with all the water it can hold.
		Pot->FindComponentByClass<UPlantGrowthComponent>()->PlantSeed();
		return false;
	}
	case 5:
	{
		UPlantGrowthComponent* Growth = Pot->FindComponentByClass<UPlantGrowthComponent>();
		Test->TestTrue(TEXT("a plant to water"), Growth->GetLook().bHasPlant);
		Growth->AdvanceGameHours(24);
		const float Dry = Growth->GetLook().WaterLevel;
		Test->TestTrue(TEXT("the pot asks for the can"), Pot->UsePromptFor(Who, Pot->GetActorLocation()).ToString().Contains(TEXT("water it with the watering can")));
		Pot->UseBy(Who, Pot->GetActorLocation());
		Test->TestEqual(TEXT("no water without it"), Growth->GetLook().WaterLevel, Dry);
		Carrying::LookAt(*Who, Can->GetActorLocation());
		Who->UsePressed();
		return false;
	}
	default:
	{
		UPlantGrowthComponent* Growth = Pot->FindComponentByClass<UPlantGrowthComponent>();
		const float Dry = Growth->GetLook().WaterLevel;
		Test->TestTrue(TEXT("picked up again"), Who->GetHolding() == Can);
		Pot->UseBy(Who, Pot->GetActorLocation());
		Test->TestTrue(TEXT("watered with the can"), Growth->GetLook().WaterLevel > Dry);
		Pot->WateringCanTag = NAME_None;
		Can->Destroy();
		return true;
	}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCarryTest, "FeloniousActivity.Carry.Hands",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FCarryTest::RunTest(const FString&)
{
	ADD_LATENT_AUTOMATION_COMMAND(FCarrySteps(this, MakeShared<Carrying::FState>()));
	return true;
}

#endif
