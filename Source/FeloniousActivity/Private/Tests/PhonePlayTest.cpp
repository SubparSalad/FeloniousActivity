// Plays the phone on the table the way a player would: waits for an order, hears it buzz, picks it up with E,
// raises the price with 4 and lowers it with 3, accepts one order with 1, declines the next with 2, closes the
// screen with E and with Esc, and walks on.
// Every key goes through Slate, as a real keyboard's does, so it reaches only what has the keyboard. That needs
// -RenderOffscreen: under -nullrhi Slate hands no key on to the room.
// Run it in the game, without a window (from the repository):
//   ~/UnrealEngine/5.9/Engine/Binaries/Linux/UnrealEditor-Cmd $PWD/FeloniousActivity.uproject /Game/FeloniousActivity/Maps/L_Studio -game -RenderOffscreen -nosound -unattended -TestSaves -ExecCmds="Automation RunTests FeloniousActivity.Phone.Play;Quit"
// Add -StudioShots to save pictures in Saved/Screenshots/Phone.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/StaticMeshComponent.h"
#include "Core/GameRulesRow.h"
#include "Day/GameClockComponent.h"
#include "Economy/EconomyComponent.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "Misc/Paths.h"
#include "Phone/PhoneComponent.h"
#include "Phone/PhoneHandset.h"
#include "Phone/PhoneLog.h"
#include "Phone/PhoneUserComponent.h"
#include "Player/FeloniousCharacter.h"
#include "TestSave.h"
#include "UnrealClient.h"
#include "Widgets/Text/STextBlock.h"

namespace PhonePlay
{
	struct FStep
	{
		float Wait = 0.2f; // seconds to wait before running it
		TFunction<void()> Run;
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

	APlayerController* Controller() { return World() ? World()->GetFirstPlayerController() : nullptr; }
	AFeloniousCharacter* Player() { return Controller() ? Cast<AFeloniousCharacter>(Controller()->GetPawn()) : nullptr; }
	UPhoneComponent* Phone() { return World() ? UPhoneComponent::Get(World()) : nullptr; }
	UPhoneUserComponent* Mine() { return Controller() ? Controller()->FindComponentByClass<UPhoneUserComponent>() : nullptr; }
	bool IsOpen() { return Mine() && Mine()->IsOpen(); }

	APhoneHandset* Handset()
	{
		const TActorIterator<APhoneHandset> It(World());
		return It ? *It : nullptr;
	}

	const FPhoneCardView* Card(int32 Order)
	{
		return Phone()->GetCards().FindByPredicate([Order](const FPhoneCardView& Each) { return Each.Order == Order; });
	}

	/** The order the screen puts its keys on: the oldest text whose card still waits. 0 if none waits. */
	int32 Waiting()
	{
		for (const FPhoneTextView& Text : Phone()->GetTexts())
		{
			const FPhoneCardView* Found = Text.Order ? Card(Text.Order) : nullptr;
			if (Found && Found->bNeedsAnswer)
			{
				return Found->Order;
			}
		}
		return 0;
	}

	const UEconomyComponent& Economy() { return *World()->GetGameState()->FindComponentByClass<UEconomyComponent>(); }
	int64 PriceCents() { return EconomyRows::ToCents(Economy().GetView().PricePerGramUSD); }
	int64 PriceStep() { return Economy().GameRules.GetRow<FGameRulesRow>(TEXT("PhonePlay"))->PriceStepCents; }

	/** What the selling model says of an order, or nothing once it is over. */
	TOptional<EEconomyOrderStatus> Status(int32 Order)
	{
		for (const FEconomyOrderView& Each : Economy().GetView().Orders)
		{
			if (Each.OrderId == Order)
			{
				return Each.Status;
			}
		}
		return {};
	}

	void Key(const FKey& Which, EInputEvent Event)
	{
		FSlateApplication& Slate = FSlateApplication::Get();
		const FKeyEvent Pressed(Which, FModifierKeysState(), Slate.GetUserIndexForKeyboard(), Event == IE_Repeat, 0, 0);
		if (Event == IE_Released)
		{
			Slate.ProcessKeyUpEvent(Pressed);
		}
		else
		{
			Slate.ProcessKeyDownEvent(Pressed);
		}
	}

	FString Focused()
	{
		const TSharedPtr<SWidget> Widget = FSlateApplication::Get().GetUserFocusedWidget(FSlateApplication::Get().GetUserIndexForKeyboard());
		return Widget ? Widget->GetTypeAsString() : TEXT("nothing");
	}

	void Words(SWidget& Widget, TArray<FString>& Out)
	{
		if (Widget.GetType() == TEXT("STextBlock"))
		{
			Out.Add(static_cast<STextBlock&>(Widget).GetText().ToString());
		}
		FChildren* Children = Widget.GetChildren();
		for (int32 Index = 0; Index < Children->Num(); ++Index)
		{
			Words(*Children->GetChildAt(Index), Out);
		}
	}

	/** Every piece of writing on the open screen, which has the keyboard. */
	TArray<FString> OnScreen()
	{
		TArray<FString> Out;
		if (Focused() == TEXT("SPhoneScreen"))
		{
			Words(*FSlateApplication::Get().GetUserFocusedWidget(FSlateApplication::Get().GetUserIndexForKeyboard()), Out);
		}
		return Out;
	}

	/** Puts the player by the phone, looking at it, with open floor behind them. The aim counts from the next frame. */
	void StandAtPhone()
	{
		const FVector At = Handset()->GetStaticMeshComponent()->Bounds.Origin;
		const FVector Spot(At.X + 110.f, At.Y, 90.f);
		Player()->TeleportTo(Spot, FRotator::ZeroRotator);
		Controller()->SetControlRotation((At - (Spot + FVector(0.f, 0.f, Player()->BaseEyeHeight))).Rotation());
	}

	bool LooksAtPhone()
	{
		FHitResult Hit;
		return Player()->FindUsable(Hit) == Handset();
	}

	/** Turns the player's back on the phone, so that W walks away from the table and not into it. */
	void TurnAway()
	{
		FVector Away = Player()->GetActorLocation() - Handset()->GetStaticMeshComponent()->Bounds.Origin;
		Away.Z = 0.f;
		Controller()->SetControlRotation(Away.Rotation());
	}

	void Shot(const FString& Name)
	{
		if (FParse::Param(FCommandLine::Get(), TEXT("StudioShots")))
		{
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Screenshots/Phone") / Name + TEXT(".png"), true, false);
		}
	}
}

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FPhoneSteps, FAutomationTestBase*, Test, TSharedRef<TArray<PhonePlay::FStep>>, Steps);

bool FPhoneSteps::Update()
{
	if (Steps->IsEmpty())
	{
		return true;
	}
	if (FPlatformTime::Seconds() - StartTime < (*Steps)[0].Wait)
	{
		return false;
	}
	const PhonePlay::FStep Step = (*Steps)[0];
	Steps->RemoveAt(0);
	if (!PhonePlay::Player() || !PhonePlay::Phone() || !PhonePlay::Handset())
	{
		UE_LOG(LogTemp, Error, TEXT("PhonePlay: there is no player or no phone. Run it with -game on L_Studio."));
		return true;
	}
	if (!TestSave::IsTheTests(*Test, PhonePlay::Player()))
	{
		return true; // asked before every step: the test ends before it touches somebody's own run
	}
	Step.Run();
	StartTime = FPlatformTime::Seconds();
	return false;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhonePlayTest, "FeloniousActivity.Phone.Play",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FPhonePlayTest::RunTest(const FString&)
{
	using PhonePlay::Card;
	using PhonePlay::Controller;
	using PhonePlay::FStep;
	using PhonePlay::Focused;
	using PhonePlay::Handset;
	using PhonePlay::IsOpen;
	using PhonePlay::Key;
	using PhonePlay::LooksAtPhone;
	using PhonePlay::OnScreen;
	using PhonePlay::Phone;
	using PhonePlay::Player;
	using PhonePlay::PriceCents;
	using PhonePlay::PriceStep;
	using PhonePlay::Shot;
	using PhonePlay::StandAtPhone;
	using PhonePlay::Status;
	using PhonePlay::TurnAway;
	using PhonePlay::Waiting;
	const TSharedRef<TArray<FStep>> Steps = MakeShared<TArray<FStep>>();
	const auto Then = [Steps](float Wait, TFunction<void()> Run) { Steps->Add({ Wait, MoveTemp(Run) }); };
	const auto Down = [Then](FKey Which) { Then(0.3f, [Which] { Key(Which, IE_Pressed); }); };
	const auto Up = [Then](FKey Which) { Then(0.2f, [Which] { Key(Which, IE_Released); }); };
	const auto Press = [Down, Up](FKey Which) { Down(Which); Up(Which); };

	// W held for half a second, facing away from the phone, moves the player or doesn't.
	const TSharedRef<FVector> From = MakeShared<FVector>();
	const auto Walk = [this, Then](const TCHAR* When, bool bShouldMove)
	{
		const TSharedRef<FVector> Start = MakeShared<FVector>();
		Then(0.3f, [Start] { TurnAway(); *Start = Player()->GetActorLocation(); Key(EKeys::W, IE_Pressed); });
		Then(0.5f, [] { Key(EKeys::W, IE_Released); });
		Then(0.5f, [this, Start, When, bShouldMove]
		{
			const double Moved = FVector::Dist2D(*Start, Player()->GetActorLocation());
			AddInfo(FString::Printf(TEXT("%s: W moved %.0f cm (keyboard on %s)"), When, Moved, *Focused()));
			TestTrue(FString::Printf(TEXT("%s: W %s"), When, bShouldMove ? TEXT("walks") : TEXT("does not walk")),
				bShouldMove ? Moved > 25.0 : Moved < 1.0);
		});
	};

	const TSharedRef<int32> Buzzes = MakeShared<int32>(0);
	Then(3.f, [this, Buzzes]
	{
		UGameClockComponent::Get(Player())->SetRunning(false);
		// The test skips days until somebody texts, and the rent has to be paid meanwhile.
		PhonePlay::World()->GetGameState()->FindComponentByClass<UEconomyComponent>()->DebugSetCash(5000.f);
		Phone()->OnBuzz.AddLambda([Buzzes] { ++*Buzzes; });
		TestEqual(TEXT("the phone has its three buzz sounds"),
			Handset()->BuzzSounds.FilterByPredicate([](const TObjectPtr<USoundBase>& Sound) { return Sound != nullptr; }).Num(), 3);
		StandAtPhone();
		AddInfo(FString::Printf(TEXT("Phone at %s, player at %s, keyboard on %s"), *Handset()->GetActorLocation().ToString(),
			*Player()->GetActorLocation().ToString(), *Focused()));
	});
	Then(1.f, [this] { TestTrue(TEXT("the player can look at the phone"), LooksAtPhone()); });
	Walk(TEXT("before the phone"), true);

	const TSharedRef<int32> Order = MakeShared<int32>(0);
	const TSharedRef<float> Rest = MakeShared<float>(0.f);
	const TSharedRef<float> Turned = MakeShared<float>(0.f);

	// Skips hours until an order waits for an answer, then watches it buzz.
	const auto NextOrder = [this, Then, Steps, Buzzes, Order, Rest, Turned](const FString& Picture)
	{
		Then(2.f, []
		{
			StandAtPhone();
			// A saved run from an earlier test may still have orders waiting. Those get a no, so the next one is new.
			while (Waiting() != 0 && Phone()->Answer(Waiting(), false))
			{
			}
		});
		Then(2.f, [this, Steps, Buzzes, Order, Rest, Turned]
		{
			TestTrue(TEXT("back at the phone"), LooksAtPhone());
			*Rest = Handset()->GetActorRotation().Yaw;
			*Turned = 0.f;
			const int32 Before = *Buzzes;
			int32 Hours = 0;
			while (Hours < 240 && Waiting() == 0)
			{
				UGameClockComponent::Get(Player())->SkipMinutes(60);
				++Hours;
			}
			*Order = Waiting();
			AddInfo(FString::Printf(TEXT("Order %d came after %d hours, %d buzzes, %d unread"), *Order, Hours, *Buzzes - Before, Phone()->GetUnread()));
			if (!TestTrue(TEXT("an order came"), *Order != 0))
			{
				Steps->Reset(); // everything after this needs one
				return;
			}
			TestTrue(TEXT("it buzzed"), *Buzzes > Before);
			TestTrue(TEXT("the handset is rattling"), Handset()->IsActorTickEnabled());
		});
		for (int32 i = 0; i < 20; ++i)
		{
			Then(0.02f, [Rest, Turned]
			{
				*Turned = FMath::Max(*Turned, FMath::Abs(FMath::FindDeltaAngleDegrees(*Rest, static_cast<float>(Handset()->GetActorRotation().Yaw))));
			});
		}
		Then(2.f, [this, Rest, Turned, Picture]
		{
			AddInfo(FString::Printf(TEXT("It turned up to %.2f degrees"), *Turned));
			TestTrue(TEXT("it turned while it rattled"), *Turned > 0.5f);
			TestEqual(TEXT("and lies as before afterwards"), static_cast<float>(Handset()->GetActorRotation().Yaw), *Rest, 0.1f);
			TestEqual(TEXT("the prompt counts the unread texts"), Player()->CurrentPrompt().ToString(),
				FString::Printf(TEXT("Pick up phone (%d unread)"), Phone()->GetUnread()));
			Shot(Picture);
		});
	};

	// E, held long enough to repeat, opens the screen and leaves it open.
	const auto Open = [this, Then, Down, Up, Order](const FString& Picture)
	{
		const TSharedRef<int32> Unread = MakeShared<int32>(0);
		Then(0.3f, [Unread] { *Unread = Phone()->GetUnread(); });
		Down(EKeys::E);
		Then(0.6f, [] { Key(EKeys::E, IE_Repeat); });
		Then(0.1f, [this] { TestTrue(TEXT("the screen stays up while E is held"), IsOpen()); });
		Up(EKeys::E);
		Then(1.f, [this, Unread, Order, Picture]
		{
			TestTrue(TEXT("E opens the screen"), IsOpen());
			TestEqual(TEXT("the screen has the keyboard"), Focused(), FString(TEXT("SPhoneScreen")));
			TestTrue(TEXT("the mouse shows"), Controller()->ShouldShowMouseCursor());
			TestTrue(TEXT("no prompt behind the screen"), Player()->CurrentPrompt().IsEmpty());
			const TArray<FString> Written = OnScreen();
			AddInfo(TEXT("On screen: ") + FString::Join(Written, TEXT(" | ")));
			TestTrue(TEXT("the order has its [1] Accept button"), Written.Contains(TEXT("[1] Accept")));
			TestTrue(TEXT("and its [2] Decline button"), Written.Contains(TEXT("[2] Decline")));
			AddInfo(FString::Printf(TEXT("Unread %d before opening, %d now"), *Unread, Phone()->GetUnread()));
			TestTrue(TEXT("the shown thread is read"), Phone()->GetUnread() < *Unread);
			Shot(Picture);
		});
	};

	// First order: accept with 1, close with E.
	NextOrder(TEXT("01-first-order-on-the-table"));
	Open(TEXT("02-open-first-order"));
	Walk(TEXT("with the screen up"), false);
	const TSharedRef<int64> Price = MakeShared<int64>(0);
	Then(0.f, [Price] { *Price = PriceCents(); });
	Press(EKeys::Four);
	Then(0.5f, [this, Price]
	{
		TestEqual(TEXT("4 raises the price by the rules' step"), PriceCents(), *Price + PriceStep());
		const FString Now = PriceCents() % 100 == 0 ? FString::Printf(TEXT("$%lld a gram"), PriceCents() / 100)
			: FString::Printf(TEXT("$%.2f a gram"), static_cast<double>(PriceCents()) / 100.0);
		TestTrue(FString::Printf(TEXT("the screen says %s"), *Now), OnScreen().Contains(Now));
		Shot(TEXT("02-price-raised"));
	});
	Press(EKeys::Three);
	Then(0.5f, [this, Price] { TestEqual(TEXT("3 lowers it again"), PriceCents(), *Price); });
	Press(EKeys::One);
	Then(1.f, [this, Order]
	{
		const FPhoneCardView* Found = Card(*Order);
		if (TestNotNull(TEXT("the card is still there"), Found))
		{
			TestFalse(TEXT("1 answered it"), Found->bNeedsAnswer);
			TestEqual(TEXT("as a yes"), static_cast<int32>(Found->Ended), static_cast<int32>(PhoneSim::EEnding::Open));
		}
		const TOptional<EEconomyOrderStatus> Now = Status(*Order);
		TestTrue(TEXT("the selling model has it accepted"), Now.IsSet() && Now.GetValue() == EEconomyOrderStatus::Accepted);
		const TArray<FString> Written = OnScreen();
		AddInfo(TEXT("On screen: ") + FString::Join(Written, TEXT(" | ")));
		TestTrue(TEXT("the card says Accepted"), Written.Contains(TEXT("Accepted")));
		Shot(TEXT("03-accepted"));
	});
	Down(EKeys::E);
	Then(0.3f, [this] { TestTrue(TEXT("E closes only when it comes up"), IsOpen()); });
	Up(EKeys::E);
	Then(1.f, [this]
	{
		TestFalse(TEXT("E closes the screen, and it stays closed"), IsOpen());
		TestFalse(TEXT("the mouse is hidden again"), Controller()->ShouldShowMouseCursor());
		TestEqual(TEXT("the game has the keyboard again"), Focused(), FString(TEXT("SViewport")));
		Shot(TEXT("04-closed-with-e"));
	});
	Walk(TEXT("after closing with E"), true);

	// Next order: decline with 2, close with Esc.
	NextOrder(TEXT("05-second-order-on-the-table"));
	Open(TEXT("06-open-second-order"));
	Press(EKeys::Two);
	Then(1.f, [this, Order]
	{
		const FPhoneCardView* Found = Card(*Order);
		if (TestNotNull(TEXT("the second card is still there"), Found))
		{
			TestFalse(TEXT("2 answered it"), Found->bNeedsAnswer);
			TestEqual(TEXT("as a no"), static_cast<int32>(Found->Ended), static_cast<int32>(PhoneSim::EEnding::Declined));
		}
		TestFalse(TEXT("the selling model has dropped it"), Status(*Order).IsSet());
		const TArray<FString> Written = OnScreen();
		AddInfo(TEXT("On screen: ") + FString::Join(Written, TEXT(" | ")));
		TestTrue(TEXT("the card says Declined"), Written.Contains(TEXT("Declined")));
		Shot(TEXT("07-declined"));
	});
	Press(EKeys::Escape);
	Then(1.f, [this]
	{
		TestFalse(TEXT("Esc closes the screen"), IsOpen());
		TestFalse(TEXT("the mouse is hidden once more"), Controller()->ShouldShowMouseCursor());
		TestEqual(TEXT("the game has the keyboard once more"), Focused(), FString(TEXT("SViewport")));
	});
	Walk(TEXT("after closing with Esc"), true);
	Then(1.f, [] {});

	ADD_LATENT_AUTOMATION_COMMAND(FPhoneSteps(this, Steps));
	return true;
}

#endif
