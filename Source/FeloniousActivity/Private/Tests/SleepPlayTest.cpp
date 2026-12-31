// Sleeps in the studio the way a player would, with their keys: lies down, reads the summary and wakes up, pays the
// rent on day 7, starts the game again, can't pay it on day 14, finds the eviction still there after another start,
// starts over, passes out at two in the morning and loses the room once more, awake this time. Last, it does so with a
// save the game can't read, which starting over must leave alone.
// The screens' keys go through Slate, as a real keyboard's do, which needs -RenderOffscreen.
// Run it in the game, without a window, in a game of its own (from the repository):
//   ~/UnrealEngine/5.9/Engine/Binaries/Linux/UnrealEditor-Cmd $PWD/FeloniousActivity.uproject /Game/FeloniousActivity/Maps/L_Studio -game -RenderOffscreen -nosound -unattended -TestSaves -ExecCmds="Automation RunTests FeloniousActivity.SleepPlay;Quit"
// Add -StudioShots to save pictures in Saved/Screenshots/Sleep.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Day/GameClockComponent.h"
#include "Economy/EconomyComponent.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "Growing/PlantGrowthComponent.h"
#include "InputKeyEventArgs.h"
#include "Interact/PottedPlant.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "Player/FeloniousCharacter.h"
#include "Saving/SaveGameSubsystem.h"
#include "Saving/SaveSections.h"
#include "Sleep/NightUserComponent.h"
#include "Sleep/StudioBed.h"
#include "TestSave.h"
#include "UnrealClient.h"
#include "Widgets/Text/STextBlock.h"

namespace SleepPlay
{
	const FVector HostStart(-120.f, 130.f, 100.f); // PlayerStart_P1 in docs/level/studio-layout.csv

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

	APlayerController* Controller() { return World() ? World()->GetFirstPlayerController() : nullptr; }
	AFeloniousCharacter* Player() { return Controller() ? Cast<AFeloniousCharacter>(Controller()->GetPawn()) : nullptr; }
	UNightUserComponent* Mine() { return Controller() ? Controller()->FindComponentByClass<UNightUserComponent>() : nullptr; }

	template <class T>
	T* First()
	{
		TActorIterator<T> It(World());
		return It ? *It : nullptr;
	}

	AStudioBed& Bed() { return *First<AStudioBed>(); }
	APottedPlant& Pot() { return *First<APottedPlant>(); }
	UGameClockComponent& Clock() { return *UGameClockComponent::Get(World()); }
	UEconomyComponent* Money()
	{
		const AGameStateBase* State = World() ? World()->GetGameState() : nullptr;
		return State ? State->FindComponentByClass<UEconomyComponent>() : nullptr;
	}
	int64 Cash() { return Money()->GetView().CashCents; }
	FString Prompt() { return Player()->CurrentPrompt().ToString(); }

	bool Ready()
	{
		return Player() && Mine() && Money() && Money()->GetView().bReady && UGameClockComponent::Get(World())
			&& First<AStudioBed>() && First<AStudioBed>()->HasActorBegunPlay()
			&& First<APottedPlant>() && First<APottedPlant>()->HasActorBegunPlay();
	}

	/** The minute the clock shows at this hour of this day. */
	int64 At(int32 Day, int32 Hour, int32 Minute = 0) { return ((Day - 1) * 24 + Hour) * 60 + Minute; }

	/** Plays the time until then, hour by hour. */
	void SkipTo(int64 Minute)
	{
		while (Clock().GetMinute() < Minute)
		{
			Clock().SkipMinutes(FMath::Min<int64>(60, Minute - Clock().GetMinute()));
		}
	}

	/** Beside the bed, looking at it. The aim counts from the next frame. */
	void StandAtBed()
	{
		const FVector Spot(-130.f, 130.f, 90.f);
		const FVector Target = Bed().GetComponentsBoundingBox().GetCenter();
		Player()->TeleportTo(Spot, FRotator::ZeroRotator);
		Controller()->SetControlRotation((Target - (Spot + FVector(0.f, 0.f, Player()->BaseEyeHeight))).Rotation());
	}

	/** For the room. */
	void Key(const FKey& Which, EInputEvent Event)
	{
		Controller()->InputKey(FInputKeyEventArgs::CreateSimulated(Which, Event, Event == IE_Released ? 0.f : 1.f));
	}

	/** For a screen: only what has the keyboard gets it. */
	void ScreenKey(const FKey& Which)
	{
		FSlateApplication& Slate = FSlateApplication::Get();
		const FKeyEvent Pressed(Which, FModifierKeysState(), Slate.GetUserIndexForKeyboard(), false, 0, 0);
		Slate.ProcessKeyDownEvent(Pressed);
		Slate.ProcessKeyUpEvent(Pressed);
	}

	TSharedPtr<SWidget> InFocus()
	{
		return FSlateApplication::Get().GetUserFocusedWidget(FSlateApplication::Get().GetUserIndexForKeyboard());
	}

	FString Focused() { return InFocus() ? InFocus()->GetTypeAsString() : TEXT("nothing"); }

	void Words(SWidget& Widget, FString& Out)
	{
		if (Widget.GetType() == TEXT("STextBlock"))
		{
			Out += static_cast<STextBlock&>(Widget).GetText().ToString() + TEXT(" | ");
		}
		FChildren* Children = Widget.GetChildren();
		for (int32 Index = 0; Index < Children->Num(); ++Index)
		{
			Words(*Children->GetChildAt(Index), Out);
		}
	}

	/** Everything written on the open screen, which has the keyboard. */
	FString OnScreen()
	{
		FString Out;
		if (InFocus() && Mine()->IsOpen())
		{
			Words(*InFocus(), Out);
		}
		return Out;
	}

	void Shot(const TCHAR* Name)
	{
		if (FParse::Param(FCommandLine::Get(), TEXT("StudioShots")))
		{
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Screenshots/Sleep") / FString(Name) + TEXT(".png"), true, false);
		}
	}

	struct FStep
	{
		float Wait = 0.f;
		TFunction<bool()> Run; // run again until it says true
		FString What;
	};

	/** Every step of the test. */
	TArray<FStep> Script(FAutomationTestBase* T)
	{
		TArray<FStep> Steps;
		const auto Then = [&Steps](float Wait, TFunction<void()> Run)
		{
			Steps.Add({ Wait, [Once = MoveTemp(Run)] { Once(); return true; }, TEXT("a step") });
		};
		const auto Until = [&Steps](const TCHAR* What, TFunction<bool()> Done) { Steps.Add({ 0.1f, MoveTemp(Done), What }); };
		const auto Use = [&Then]
		{
			Then(0.3f, [] { Key(EKeys::E, IE_Pressed); });
			Then(0.1f, [] { Key(EKeys::E, IE_Released); });
		};
		const TSharedRef<TWeakObjectPtr<UWorld>> Old = MakeShared<TWeakObjectPtr<UWorld>>();
		const auto Restart = [&Then, &Until, Old]
		{
			Then(0.5f, [Old]
			{
				*Old = World();
				UGameplayStatics::OpenLevel(World(), TEXT("/Game/FeloniousActivity/Maps/L_Studio"));
			});
			Until(TEXT("the room to open again"), [Old] { return World() != Old->Get(); });
		};
		// Two presses, and the summary comes up.
		const auto Sleep = [&Then, &Until, &Use]
		{
			Then(0.5f, [] { StandAtBed(); });
			Until(TEXT("the bed's prompt"), [] { return Prompt().StartsWith(TEXT("Sleep")); });
			Use();
			Until(TEXT("the bed to ask again"), [] { return Prompt().StartsWith(TEXT("Again to sleep")); });
			Use();
			Until(TEXT("the night to pass"), [] { return Mine()->IsOpen(); });
		};
		const auto WakeUp = [&Then, &Until, T]
		{
			Then(1.f, [] { ScreenKey(EKeys::Enter); });
			Until(TEXT("the summary to close"), [] { return !Mine()->IsOpen(); });
			Until(TEXT("time to run on"), [] { return Clock().IsRunning() && !Bed().IsMorning(); });
			Then(0.3f, [T] { T->TestEqual(TEXT("the room has the keyboard again"), Focused(), FString(TEXT("SViewport"))); });
		};
		const auto StartOver = [&Then, &Until, Old]
		{
			Then(1.5f, [Old]
			{
				*Old = World();
				ScreenKey(EKeys::Enter);
			});
			Until(TEXT("the new run"), [Old] { return World() != Old->Get(); });
		};

		// A new run, whatever an earlier test left.
		Steps.Add({ 2.f, [T] { return TestSave::Delete(*T, Player()); }, TEXT("the last test's save to be deleted") });
		Restart();

		// One press is not enough, and is forgotten after a moment.
		Then(1.f, [T]
		{
			T->TestEqual(TEXT("a new run is up since day 1"), Bed().GetToday().WokeDay, 1);
			T->TestTrue(TEXT("with rent to pay"), Money()->GetView().DaysUntilRent == 6 && Money()->GetView().RentUSD > 0.f);
			StandAtBed();
		});
		Until(TEXT("the bed's prompt"), [] { return Prompt().StartsWith(TEXT("Sleep")); });
		Use();
		Until(TEXT("the bed to ask again"), [] { return Prompt().StartsWith(TEXT("Again to sleep")); });
		Then(0.f, [T] { T->TestEqual(TEXT("nobody lies down yet"), Bed().GetAsleep(), 0); });
		Until(TEXT("the first press to be forgotten"), [] { return Prompt().StartsWith(TEXT("Sleep")); });

		// The first sleep ends the same morning, so there is no day to count.
		Sleep();
		Then(1.f, [T]
		{
			T->TestEqual(TEXT("it is seven in the morning"), Clock().GetMinute(), At(1, 7));
			T->TestFalse(TEXT("time stands still while the player reads"), Clock().IsRunning());
			T->TestEqual(TEXT("the summary has the keyboard"), Focused(), FString(TEXT("SNightSummaryScreen")));
			const FString Written = OnScreen();
			T->AddInfo(TEXT("First morning: ") + Written);
			T->TestTrue(TEXT("no day has ended"), Written.Contains(TEXT("Morning")) && !Written.Contains(TEXT("End of the day")));
			T->TestTrue(TEXT("and it is saved"), Written.Contains(TEXT("Saved")));
			T->TestTrue(TEXT("the player is where the game starts"), FVector::Dist2D(Player()->GetActorLocation(), HostStart) < 5.0);
			Shot(TEXT("01-first-morning"));
		});
		WakeUp();

		// An ordinary day.
		Then(0.3f, [] { SkipTo(At(1, 22)); });
		Sleep();
		Then(1.f, [T]
		{
			T->TestEqual(TEXT("the second morning"), Clock().GetMinute(), At(2, 7));
			T->TestEqual(TEXT("up since day 2"), Bed().GetToday().WokeDay, 2);
			const FString Written = OnScreen();
			T->AddInfo(TEXT("Day 1: ") + Written);
			T->TestTrue(TEXT("day 1 has ended"), Written.Contains(TEXT("End of the day")) && Written.Contains(TEXT("Day 1")));
			T->TestTrue(TEXT("with the money in it"), Written.Contains(TEXT("In the jar")) && Written.Contains(TEXT("$60")));
			Shot(TEXT("02-end-of-day-1"));
		});
		WakeUp();

		// Day 7, with the rent in the jar and a seed in the pot.
		Then(0.3f, []
		{
			Money()->DebugSetCash(200.f);
			SkipTo(At(7, 22));
			for (int32 Press = 0; Press < 2 && !Pot().GetGrowth()->GetLook().bHasPlant; ++Press)
			{
				Pot().Use(Pot().GetActorLocation());
			}
		});
		Then(0.3f, [T]
		{
			T->TestEqual(TEXT("it is rent day"), Money()->GetView().DaysUntilRent, 0);
			T->TestFalse(TEXT("skipping days knocks nobody out"), Mine()->IsOpen());
		});
		Sleep();
		Then(1.f, [T]
		{
			T->TestFalse(TEXT("the rent was paid"), Mine()->IsShowingEviction() || Money()->GetView().bEvicted);
			T->TestEqual(TEXT("once, out of the jar"), Cash(), static_cast<int64>(4000));
			T->TestEqual(TEXT("it is day 8"), Clock().GetMinute(), At(8, 7));
			const FString Written = OnScreen();
			T->AddInfo(TEXT("Rent day: ") + Written);
			T->TestTrue(TEXT("the next rent is in six days"), Written.Contains(TEXT("is due in 6 days, on Sunday")));
			Shot(TEXT("03-rent-paid"));
		});

		// The game is closed with the summary still up, and opened again.
		Restart();
		Then(1.f, [T]
		{
			T->TestTrue(TEXT("it is still that morning"), Clock().GetMinute() >= At(8, 7) && Clock().GetMinute() < At(8, 8));
			T->TestTrue(TEXT("and time runs"), Clock().IsRunning() && !Mine()->IsOpen());
			T->TestEqual(TEXT("the jar is as it was"), Cash(), static_cast<int64>(4000));
			T->TestEqual(TEXT("up since day 8"), Bed().GetToday().WokeDay, 8);
			T->TestTrue(TEXT("the pot came back with its plant"), Pot().HasSoil() && Pot().GetGrowth()->GetLook().bHasPlant);
		});

		// Day 14, and too little in the jar.
		Then(0.3f, []
		{
			SkipTo(At(14, 22));
			Money()->DebugSetCash(10.f);
		});
		Sleep();
		Until(TEXT("the eviction"), [] { return Mine()->IsShowingEviction(); });
		Then(1.f, [T]
		{
			T->TestEqual(TEXT("the night ends at the midnight the rent was due"), Clock().GetMinute(), At(15, 0));
			T->TestFalse(TEXT("time has stopped"), Clock().IsRunning());
			T->TestEqual(TEXT("the eviction has the keyboard"), Focused(), FString(TEXT("SEvictionScreen")));
			const FString Written = OnScreen();
			T->AddInfo(TEXT("Evicted: ") + Written);
			T->TestTrue(TEXT("the host can start over"), Written.Contains(TEXT("Start over")));
			Shot(TEXT("04-evicted"));
		});

		// Closing the game doesn't undo it.
		Restart();
		Until(TEXT("the eviction to be back"), [] { return Mine()->IsShowingEviction(); });
		Then(0.5f, [T] { T->TestFalse(TEXT("time stands still in a lost run"), Clock().IsRunning()); });

		// Start over.
		StartOver();
		Then(1.f, [T]
		{
			T->TestFalse(TEXT("nobody is evicted"), Money()->GetView().bEvicted || Mine()->IsOpen());
			T->TestEqual(TEXT("a new run's cash"), Cash(), static_cast<int64>(6000));
			T->TestTrue(TEXT("on its first morning"), Clock().GetMinute() < At(1, 5) && Clock().IsRunning());
			T->TestEqual(TEXT("up since day 1"), Bed().GetToday().WokeDay, 1);
			T->TestFalse(TEXT("and an empty pot"), Pot().GetGrowth()->GetLook().bHasPlant);
		});

		// Still up at two in the morning. Time creeps up on it here: a jump would count as the test's own doing.
		Then(0.3f, [] { SkipTo(At(1, 23, 10)); });
		for (int32 Part = 0; Part < 3; ++Part)
		{
			Then(0.2f, [] { Clock().SkipMinutes(56); });
		}
		Until(TEXT("the player to pass out"), [] { return Mine()->IsOpen(); });
		Then(1.f, [T]
		{
			T->TestEqual(TEXT("they wake at seven"), Clock().GetMinute(), At(2, 7));
			T->TestEqual(TEXT("on day 2"), Bed().GetToday().WokeDay, 2);
			T->AddInfo(TEXT("Passed out: ") + OnScreen());
			Shot(TEXT("05-passed-out"));
		});
		WakeUp();

		// Rent that can't be paid ends the run awake, too.
		Then(0.3f, []
		{
			Money()->DebugSetCash(0.f);
			SkipTo(At(8, 0));
		});
		Until(TEXT("the eviction while awake"), [] { return Mine()->IsShowingEviction(); });
		StartOver();
		Then(1.f, [T]
		{
			T->TestFalse(TEXT("and it starts over from that"), Money()->GetView().bEvicted);
			// The money in the save is damaged. The clock stands still, so nothing writes it whole again before the room closes.
			Clock().SetRunning(false);
			USaveGameSubsystem* Save = USaveGameSubsystem::Get(Player());
			const SaveSim::FSection* Whole = Save->FindSection(SaveSim::Section::Money, FString());
			if (T->TestTrue(TEXT("the new run's money is in the save"), Whole != nullptr))
			{
				SaveSim::FSection Damaged = *Whole;
				Damaged.Payload.clear();
				T->TestTrue(TEXT("and can be damaged"), Save->WriteSection(SaveSim::Section::Money, FString(), MoveTemp(Damaged), Save->GetRunNumber()));
			}
		});

		// The run played now isn't the one in the save, so losing it must not cost the save.
		Restart();
		Then(1.f, [T]
		{
			T->TestFalse(TEXT("the run isn't the saved one"), Money()->IsSaving());
			Money()->DebugSetCash(0.f);
			SkipTo(At(8, 0));
		});
		Until(TEXT("the eviction from a run that isn't saved"), [] { return Mine()->IsShowingEviction(); });
		Then(1.f, [T]
		{
			const FString Written = OnScreen();
			T->AddInfo(TEXT("Evicted, not saved: ") + Written);
			T->TestTrue(TEXT("the screen says the old save is kept"), Written.Contains(TEXT("The old save is kept")));
			Shot(TEXT("06-evicted-save-kept"));
		});
		StartOver();
		Then(1.f, [T]
		{
			T->TestFalse(TEXT("a new run begins all the same"), Money()->GetView().bEvicted || Mine()->IsOpen());
			const SaveSim::FSection* Kept = USaveGameSubsystem::Get(Player())->FindSection(SaveSim::Section::Money, FString());
			T->TestTrue(TEXT("and the save still holds what couldn't be read"), Kept && Kept->Payload.empty());
			T->TestTrue(TEXT("tidied up"), TestSave::Delete(*T, Player()));
		});
		return Steps;
	}
}

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FSleepSteps, FAutomationTestBase*, Test, TSharedRef<TArray<SleepPlay::FStep>>, Steps);

bool FSleepSteps::Update()
{
	if (Steps->IsEmpty())
	{
		return true;
	}
	const double Waited = FPlatformTime::Seconds() - StartTime;
	const SleepPlay::FStep& Step = (*Steps)[0];
	if (Waited < Step.Wait)
	{
		return false;
	}
	// The room goes and comes back when the test starts the game again.
	const bool bReady = SleepPlay::Ready();
	if (bReady && !TestSave::IsTheTests(*Test, SleepPlay::Player()))
	{
		return true; // asked before every step: the test ends before it touches somebody's own run
	}
	if (!bReady || !Step.Run())
	{
		if (Waited < 40.0)
		{
			return false;
		}
		Test->AddError(FString::Printf(TEXT("gave up waiting for %s. Run it with -game on L_Studio."), *Step.What));
		return true;
	}
	Steps->RemoveAt(0);
	StartTime = FPlatformTime::Seconds();
	return false;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSleepPlayTest, "FeloniousActivity.SleepPlay",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FSleepPlayTest::RunTest(const FString&)
{
	// The test damages the money in the save itself, near the end.
	AddExpectedError(TEXT("couldn't load the cash and orders from the save"), EAutomationExpectedErrorFlags::Contains, 0);
	ADD_LATENT_AUTOMATION_COMMAND(FSleepSteps(this, MakeShared<TArray<SleepPlay::FStep>>(SleepPlay::Script(this))));
	return true;
}

#endif
