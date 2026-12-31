// The two-player test's sound part: somebody who joins doesn't hear what happened before they came, and hears what the
// host does from then on. `bash Tools/two-player-test.sh` runs it after the rest, and starts the host with
// -TwoPlayerSounds, which makes the host pick the other seeds as the second player joins and pick the first ones again later.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Audio/RoomSoundsComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "Interact/SeedBox.h"
#include "Misc/CommandLine.h"
#include "TimerManager.h"

namespace TwoPlayerSounds
{
	void PickOtherSeeds(UWorld* World)
	{
		for (TActorIterator<ASeedBox> Seeds(World); Seeds; ++Seeds)
		{
			Seeds->Use(FVector::ZeroVector);
		}
	}

	// The host's part.
	const FDelegateHandle HostRattles = FGameModeEvents::OnGameModePostLoginEvent().AddLambda([](AGameModeBase*, APlayerController* Joined)
	{
		if (!FParse::Param(FCommandLine::Get(), TEXT("TwoPlayerSounds")) || !Joined || Joined->IsLocalController())
		{
			return;
		}
		UWorld* World = Joined->GetWorld();
		PickOtherSeeds(World);
		static FTimerHandle Later;
		World->GetTimerManager().SetTimer(Later, FTimerDelegate::CreateWeakLambda(World, [World] { PickOtherSeeds(World); }), 15.f, false);
	});

	URoomSoundsComponent* GuestSounds()
	{
		for (const FWorldContext& Context : GEngine->GetWorldContexts())
		{
			if (Context.World() && Context.World()->GetNetMode() == NM_Client)
			{
				return URoomSoundsComponent::Find(Context.World());
			}
		}
		return nullptr;
	}
}

DEFINE_LATENT_AUTOMATION_COMMAND_ONE_PARAMETER(FHearTheHost, FAutomationTestBase*, Test);

bool FHearTheHost::Update()
{
	const URoomSoundsComponent* Sounds = TwoPlayerSounds::GuestSounds();
	const int32 Rattles = Sounds ? Sounds->TimesHeard(TEXT("SeedPacketRattle")) : 0;
	if (Rattles == 0 && FPlatformTime::Seconds() - StartTime < 60.0)
	{
		return false;
	}
	if (Test->TestNotNull(TEXT("the second player has the room's sounds"), Sounds))
	{
		Test->TestTrue(TEXT("what happened before they came is held back"), Sounds->GetHeldBack() > 0);
		Test->TestEqual(TEXT("they hear the host pick seeds once: the time after they came"), Rattles, 1);
		Test->TestTrue(TEXT("the room's own sounds run"), Sounds->GetRunning().Contains(TEXT("RoomTone")));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTwoPlayerSoundsTest, "FeloniousActivity.TwoPlayer.Sounds",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FTwoPlayerSoundsTest::RunTest(const FString&)
{
	ADD_LATENT_AUTOMATION_COMMAND(FHearTheHost(this));
	return true;
}

#endif
