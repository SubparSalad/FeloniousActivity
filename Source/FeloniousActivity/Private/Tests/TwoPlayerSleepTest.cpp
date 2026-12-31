// The two-player test's sleep part: the second player lies down, nothing happens until the host does too, both read the
// summary, and time waits for the slower of the two.
// `bash Tools/two-player-test.sh` runs it after the rest, and starts the host with -TwoPlayerSleep, which makes the
// host lie down a moment after the second player does, and get up a moment after the night.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Audio/RoomSoundsComponent.h"
#include "Day/GameClockComponent.h"
#include "Economy/EconomyComponent.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Player/FeloniousCharacter.h"
#include "Sleep/NightUserComponent.h"
#include "Sleep/StudioBed.h"
#include "TimerManager.h"

namespace TwoPlayerSleep
{
	AStudioBed* BedIn(const UWorld* World)
	{
		if (!World)
		{
			return nullptr;
		}
		const TActorIterator<AStudioBed> It(World);
		return It ? *It : nullptr;
	}

	/** What the host does, twice a second. */
	void HostTurn(UWorld& World)
	{
		AStudioBed* Bed = BedIn(&World);
		APlayerController* Host = World.GetFirstPlayerController();
		if (!Bed || !Host || !Host->GetPawn())
		{
			return;
		}
		static int32 Turns = 0; // since the second player lay down
		if (Bed->GetAsleep() == 1 && ++Turns == 4)
		{
			// The night may be a rent night, which has a test of its own.
			World.GetGameState()->FindComponentByClass<UEconomyComponent>()->DebugSetCash(5000.f);
			Bed->UseBy(Host->GetPawn(), Bed->GetActorLocation());
			Bed->UseBy(Host->GetPawn(), Bed->GetActorLocation());
		}
		UNightUserComponent* Mine = Host->FindComponentByClass<UNightUserComponent>();
		if (Mine && Mine->IsOpen())
		{
			Mine->WakeUp();
		}
	}

	// The host's part.
	const FDelegateHandle HostSleeps = FGameModeEvents::OnGameModePostLoginEvent().AddLambda([](AGameModeBase*, APlayerController* Guest)
	{
		if (FParse::Param(FCommandLine::Get(), TEXT("TwoPlayerSleep")) && Guest && !Guest->IsLocalController())
		{
			UWorld* World = Guest->GetWorld();
			static FTimerHandle Watch;
			World->GetTimerManager().SetTimer(Watch, FTimerDelegate::CreateWeakLambda(World, [World] { HostTurn(*World); }), 0.5f, true);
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

	APlayerController* Controller() { return Joined() ? Joined()->GetFirstPlayerController() : nullptr; }
	AFeloniousCharacter* Player() { return Controller() ? Cast<AFeloniousCharacter>(Controller()->GetPawn()) : nullptr; }
	UNightUserComponent* Mine() { return Controller() ? Controller()->FindComponentByClass<UNightUserComponent>() : nullptr; }
	AStudioBed* Bed() { return BedIn(Joined()); }
	int64 Minute() { return UGameClockComponent::Get(Joined())->GetMinute(); }
	FString Prompt() { return Player()->CurrentPrompt().ToString(); }

	void Aim(const FVector& At)
	{
		Controller()->SetControlRotation((At - Player()->GetPawnViewLocation()).Rotation());
	}

	struct FStep
	{
		float Wait = 0.f; // seconds to wait before running it
		TFunction<bool()> Run; // run again every frame until it says true
		FString What; // what it waits for
	};
}

/** Runs the steps in turn, each after its wait, once the game has joined and has its bed. */
class FTwoPlayerSleepSteps : public IAutomationLatentCommand
{
public:
	FTwoPlayerSleepSteps(FAutomationTestBase* InTest, TArray<TwoPlayerSleep::FStep> InSteps)
		: Test(InTest), Steps(MoveTemp(InSteps))
	{
	}

	virtual bool Update() override
	{
		if (!TwoPlayerSleep::Player() || !TwoPlayerSleep::Bed() || !TwoPlayerSleep::Mine() || !UGameClockComponent::Get(TwoPlayerSleep::Joined()))
		{
			if (FPlatformTime::Seconds() - StartTime < 180.0)
			{
				return false;
			}
			Test->AddError(TEXT("the second player never got into the room with its bed"));
			return true;
		}
		if (Waited == 0.0)
		{
			Waited = FPlatformTime::Seconds();
		}
		const TwoPlayerSleep::FStep& Step = Steps[Next];
		const double Since = FPlatformTime::Seconds() - Waited;
		if (Since < Step.Wait)
		{
			return false;
		}
		if (!Step.Run())
		{
			if (Since < 20.0)
			{
				return false;
			}
			Test->AddError(FString::Printf(TEXT("gave up waiting for %s"), *Step.What));
			return true;
		}
		Waited = FPlatformTime::Seconds();
		return ++Next == Steps.Num();
	}

private:
	FAutomationTestBase* Test;
	TArray<TwoPlayerSleep::FStep> Steps;
	int32 Next = 0;
	double Waited = 0.0;
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTwoPlayerSleepTest, "FeloniousActivity.TwoPlayer.Sleep",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FTwoPlayerSleepTest::RunTest(const FString&)
{
	using TwoPlayerSleep::Aim;
	using TwoPlayerSleep::Bed;
	using TwoPlayerSleep::Controller;
	using TwoPlayerSleep::FStep;
	using TwoPlayerSleep::Mine;
	using TwoPlayerSleep::Minute;
	using TwoPlayerSleep::Player;
	using TwoPlayerSleep::Prompt;
	TArray<FStep> Steps;
	const auto Then = [&Steps](float Wait, TFunction<void()> Run)
	{
		Steps.Add({ Wait, [Once = MoveTemp(Run)] { Once(); return true; }, FString() });
	};
	const auto Until = [&Steps](const TCHAR* What, TFunction<bool()> Done) { Steps.Add({ 0.f, MoveTemp(Done), What }); };
	const auto Use = [Then]
	{
		Then(0.5f, [] { Controller()->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::E, IE_Pressed, 1.f)); });
		Then(0.1f, [] { Controller()->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::E, IE_Released, 0.f)); });
	};

	// From the phone round the table to the foot of the bed. The host stands on the bed's other side.
	for (const FVector2D& Spot : { FVector2D(175.0, -10.0), FVector2D(120.0, -70.0), FVector2D(-60.0, -60.0), FVector2D(-150.0, 20.0) })
	{
		Then(0.1f, [] { Controller()->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::W, IE_Pressed, 1.f)); });
		Until(TEXT("the second player to walk to the bed"), [Spot]
		{
			const FVector To(Spot.X, Spot.Y, Player()->GetPawnViewLocation().Z);
			if (FVector::Dist2D(Player()->GetActorLocation(), To) > 30.0)
			{
				Aim(To);
				return false;
			}
			Controller()->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::W, IE_Released, 0.f));
			return true;
		});
	}
	Then(0.5f, []
	{
		// The half of it nearest to the second player.
		const FBox Box = Bed()->GetComponentsBoundingBox();
		Aim(FVector(Box.GetCenter().X, Box.GetCenter().Y - Box.GetExtent().Y * 0.5, Box.GetCenter().Z));
	});

	const TSharedRef<int64> Before = MakeShared<int64>(0);
	Until(TEXT("the bed's prompt"), [] { return Prompt().StartsWith(TEXT("Sleep")); });
	Use();
	Until(TEXT("the bed to ask again"), [] { return Prompt().StartsWith(TEXT("Again to sleep")); });
	Use();
	Until(TEXT("the second player to lie down"), [] { return Bed()->GetAsleep() == 1; });
	Then(0.5f, [this, Before]
	{
		*Before = Minute();
		TestTrue(FString::Printf(TEXT("one of two is asleep (%s)"), *Prompt()), Prompt().Contains(TEXT("1 of 2 asleep")));
		TestFalse(TEXT("and the night waits for the host"), Mine()->IsOpen());
	});
	Until(TEXT("the night to pass once the host lies down"), [] { return Mine()->IsOpen(); });
	Then(2.f, [this, Before]
	{
		TestFalse(TEXT("nobody was evicted"), Mine()->IsShowingEviction());
		TestTrue(TEXT("it is seven in the morning for the second player too"), Minute() > *Before && Minute() % (24 * 60) == 7 * 60);
		TestTrue(TEXT("the host is up, and waits for the second player"), Bed()->IsMorning());
		const URoomSoundsComponent* Sounds = URoomSoundsComponent::Find(Bed());
		TestEqual(TEXT("they heard the mattress twice, also under the last one to lie down"), Sounds ? Sounds->TimesHeard(TEXT("Mattress_Shift")) : 0, 2);
		TestTrue(TEXT("the second player is where a guest starts"), FVector::Dist2D(Player()->GetActorLocation(), FVector(-80.f, -150.f, 0.f)) < 10.0);
		*Before = Minute();
		FSlateApplication& Slate = FSlateApplication::Get();
		const FKeyEvent Pressed(EKeys::Enter, FModifierKeysState(), Slate.GetUserIndexForKeyboard(), false, 0, 0);
		Slate.ProcessKeyDownEvent(Pressed);
		Slate.ProcessKeyUpEvent(Pressed);
	});
	Until(TEXT("the second player's summary to close"), [] { return !Mine()->IsOpen(); });
	Until(TEXT("time to run on"), [Before] { return !Bed()->IsMorning() && Minute() > *Before; });

	ADD_LATENT_AUTOMATION_COMMAND(FTwoPlayerSleepSteps(this, MoveTemp(Steps)));
	return true;
}

#endif
