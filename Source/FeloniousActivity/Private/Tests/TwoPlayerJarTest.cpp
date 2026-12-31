// The two-player test's cash jar part: the second player's jar is filled to what the money is, and the second player
// can't add to it. `bash Tools/two-player-test.sh` runs it with the rest, and starts the host with -TwoPlayerJar, which
// makes the host put the cash back to a new run's when the second player joins, so that Kai's sale raises the jar even
// after many runs. The script then compares the levels the two games drew.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Cash/CashJar.h"
#include "Components/StaticMeshComponent.h"
#include "Economy/EconomyComponent.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"

namespace TwoPlayerJar
{
	UEconomyComponent* Money(const UWorld* World)
	{
		const AGameStateBase* State = World ? World->GetGameState() : nullptr;
		return State ? State->FindComponentByClass<UEconomyComponent>() : nullptr;
	}

	// The host's part.
	const FDelegateHandle HostResets = FGameModeEvents::OnGameModePostLoginEvent().AddLambda([](AGameModeBase*, APlayerController* Joined)
	{
		if (FParse::Param(FCommandLine::Get(), TEXT("TwoPlayerJar")) && Joined && !Joined->IsLocalController())
		{
			if (UEconomyComponent* Cash = Money(Joined->GetWorld()))
			{
				Cash->DebugSetCash(60.f);
			}
		}
	});

	// The second player's part.
	UWorld* Joined()
	{
		for (const FWorldContext& Context : GEngine->GetWorldContexts())
		{
			if (Context.World() && Context.World()->GetNetMode() == NM_Client)
			{
				return Context.World();
			}
		}
		return nullptr;
	}

	ACashJar* Jar()
	{
		if (!Joined())
		{
			return nullptr;
		}
		const TActorIterator<ACashJar> It(Joined());
		return It ? *It : nullptr;
	}

	float Level() { return Jar()->GetFill()->IsVisible() ? static_cast<float>(Jar()->GetFill()->GetRelativeScale3D().Z) : 0.f; }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTwoPlayerJarTest, "FeloniousActivity.TwoPlayer.Jar",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FTwoPlayerJarTest::RunTest(const FString&)
{
	struct FSeen
	{
		double Since = FPlatformTime::Seconds();
		bool bTried = false;
		int64 Cents = 0;
		float Full = 0.f;
	};
	const TSharedRef<FSeen> Seen = MakeShared<FSeen>();

	TFunction<bool()> Run = [this, Seen]
	{
		using TwoPlayerJar::Jar;
		using TwoPlayerJar::Joined;
		using TwoPlayerJar::Level;
		UEconomyComponent* Cash = TwoPlayerJar::Money(Joined());
		if (!Jar() || !Cash || !Cash->GetView().bReady)
		{
			if (FPlatformTime::Seconds() - Seen->Since < 180.0)
			{
				return false;
			}
			AddError(TEXT("the second player never got a cash jar with the money in it"));
			return true;
		}
		if (!Seen->bTried)
		{
			Seen->bTried = true;
			Seen->Since = FPlatformTime::Seconds();
			Seen->Cents = Cash->GetView().CashCents;
			Seen->Full = Level();
			TestEqual(TEXT("the second player's jar is as full as the money says"),
				Seen->Full, FMath::Clamp(Cash->GetView().CashUSD / Jar()->FullAtUSD, 0.f, 1.f), 0.001f);
			// The only call that sets the cash, made from the second player's side.
			Cash->DebugSetCash(Cash->GetView().CashUSD + 100.f);
			return false;
		}
		// Time for the server to have sent something, if it had taken any notice.
		if (FPlatformTime::Seconds() - Seen->Since < 1.0)
		{
			return false;
		}
		TestEqual(TEXT("the second player can't add cash"), Cash->GetView().CashCents, Seen->Cents);
		TestEqual(TEXT("and the jar stays where it was"), Level(), Seen->Full, 0.001f);
		return true;
	};
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand(MoveTemp(Run)));
	return true;
}

#endif
