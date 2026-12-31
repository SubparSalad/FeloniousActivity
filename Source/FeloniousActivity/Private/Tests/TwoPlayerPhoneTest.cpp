// The two-player test's phone part: the second player sees the host's texts, picks the phone up, sets the
// price and accepts an order.
// `bash Tools/two-player-test.sh` runs it after the rest, and starts the host with -TwoPlayerPhone, which makes the
// host skip ahead to a new order when the second player joins.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Day/GameClockComponent.h"
#include "Economy/EconomyComponent.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Phone/PhoneComponent.h"
#include "Phone/PhoneHandset.h"
#include "Phone/PhoneLog.h"
#include "Phone/PhoneUserComponent.h"
#include "Player/FeloniousCharacter.h"
#include "Products/PocketScale.h"
#include "UI/ScaleStationView.h"

namespace TwoPlayerPhone
{
	/** The order waiting for a yes or a no, or 0. */
	int32 Waiting(const UPhoneComponent* Phone)
	{
		const FPhoneCardView* Card = Phone->GetCards().FindByPredicate([](const FPhoneCardView& Each) { return Each.bNeedsAnswer; });
		return Card ? Card->Order : 0;
	}

	/** Skips ahead with the rent money in the jar, however many weeks that takes, and puts the cash back as it was. */
	void SkipWithRentPaid(UEconomyComponent& Economy, TFunctionRef<void()> Skip)
	{
		const float Before = Economy.GetView().CashUSD;
		Economy.DebugSetCash(5000.f);
		Skip();
		Economy.DebugSetCash(Before);
	}

	void LetAnOrderCome(UPhoneComponent& Phone, UGameClockComponent& Clock)
	{
		// Orders left in the test save could run out while the second player is busy, so they get a no.
		while (Waiting(&Phone) != 0 && Phone.Answer(Waiting(&Phone), false))
		{
		}
		int32 Hours = 0;
		while (Hours < 240 && Waiting(&Phone) == 0)
		{
			Clock.SkipMinutes(60);
			++Hours;
		}
		UE_LOG(LogTemp, Display, TEXT("TwoPlayerPhone: the host skipped %d hours, order %d waits."), Hours, Waiting(&Phone));
	}

	// The host's part.
	const FDelegateHandle HostSkips = FGameModeEvents::OnGameModePostLoginEvent().AddLambda([](AGameModeBase*, APlayerController* Joined)
	{
		if (!FParse::Param(FCommandLine::Get(), TEXT("TwoPlayerPhone")) || !Joined || Joined->IsLocalController())
		{
			return;
		}
		UPhoneComponent* Phone = UPhoneComponent::Get(Joined);
		UGameClockComponent* Clock = UGameClockComponent::Get(Joined);
		if (!Phone || !Clock)
		{
			return;
		}
		// First Kai comes to the door, and time stands still until the second player has sold him a bag. Skipping ahead to
		// an order while he waits would send him home.
		SkipWithRentPaid(*Phone->GetOwner()->FindComponentByClass<UEconomyComponent>(),
			[Joined] { GEngine->Exec(Joined->GetWorld(), TEXT("fa.NextVisitor Kai")); });
		Clock->SetRunning(false);
		static FTimerHandle Watch;
		Joined->GetWorldTimerManager().SetTimer(Watch, FTimerDelegate::CreateWeakLambda(Phone, [Phone, Clock]
		{
			UEconomyComponent* Economy = Phone->GetOwner()->FindComponentByClass<UEconomyComponent>();
			if (Economy->GetVisitorsAtDoor().IsEmpty())
			{
				Clock->SetRunning(true);
				SkipWithRentPaid(*Economy, [Phone, Clock] { LetAnOrderCome(*Phone, *Clock); });
				Phone->GetWorld()->GetTimerManager().ClearTimer(Watch); // last: it takes this function away with it
			}
		}), 0.5f, true);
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
	UPhoneComponent* Phone() { return Joined() ? UPhoneComponent::Get(Joined()) : nullptr; }

	/** As the second player's own PC has it from the host. */
	float Price()
	{
		return Phone()->GetOwner()->FindComponentByClass<UEconomyComponent>()->GetView().PricePerGramUSD;
	}

	bool IsOpen()
	{
		const UPhoneUserComponent* Mine = Controller()->FindComponentByClass<UPhoneUserComponent>();
		return Mine && Mine->IsOpen();
	}

	FVector PhoneAt()
	{
		const TActorIterator<APhoneHandset> It(Joined());
		return It ? It->GetComponentsBoundingBox().GetCenter() : FVector::ZeroVector;
	}

	void Aim(const FVector& At)
	{
		Controller()->SetControlRotation((At - Player()->GetPawnViewLocation()).Rotation());
	}

	/** Through Slate, as a real keyboard's, so it reaches only what has the keyboard. */
	void Key(const FKey& Which, bool bDown)
	{
		FSlateApplication& Slate = FSlateApplication::Get();
		const FKeyEvent Pressed(Which, FModifierKeysState(), Slate.GetUserIndexForKeyboard(), false, 0, 0);
		if (bDown)
		{
			Slate.ProcessKeyDownEvent(Pressed);
		}
		else
		{
			Slate.ProcessKeyUpEvent(Pressed);
		}
	}

	struct FStep
	{
		float Wait = 0.f; // seconds to wait before running it
		TFunction<bool()> Run; // run again every frame until it says true
		FString What; // what it waits for
	};
}

/** Runs the steps in turn, each after its wait, once the game has joined and has its phone. */
class FTwoPlayerPhoneSteps : public IAutomationLatentCommand
{
public:
	FTwoPlayerPhoneSteps(FAutomationTestBase* InTest, TArray<TwoPlayerPhone::FStep> InSteps)
		: Test(InTest), Steps(MoveTemp(InSteps))
	{
	}

	virtual bool Update() override
	{
		if (!TwoPlayerPhone::Player() || !TwoPlayerPhone::Phone() || TwoPlayerPhone::PhoneAt().IsZero())
		{
			if (FPlatformTime::Seconds() - StartTime < 180.0)
			{
				return false;
			}
			Test->AddError(TEXT("the second player never got into the room with its phone"));
			return true;
		}
		if (Waited == 0.0)
		{
			Waited = FPlatformTime::Seconds();
		}
		const TwoPlayerPhone::FStep& Step = Steps[Next];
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
	TArray<TwoPlayerPhone::FStep> Steps;
	int32 Next = 0;
	double Waited = 0.0;
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTwoPlayerPhoneTest, "FeloniousActivity.TwoPlayer.Phone",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FTwoPlayerPhoneTest::RunTest(const FString&)
{
	using TwoPlayerPhone::Aim;
	using TwoPlayerPhone::Controller;
	using TwoPlayerPhone::FStep;
	using TwoPlayerPhone::IsOpen;
	using TwoPlayerPhone::Key;
	using TwoPlayerPhone::Phone;
	using TwoPlayerPhone::PhoneAt;
	using TwoPlayerPhone::Player;
	using TwoPlayerPhone::Price;
	using TwoPlayerPhone::Waiting;
	TArray<FStep> Steps;
	const auto Then = [&Steps](float Wait, TFunction<void()> Run)
	{
		Steps.Add({ Wait, [Once = MoveTemp(Run)] { Once(); return true; }, FString() });
	};
	const auto Until = [&Steps](const TCHAR* What, TFunction<bool()> Done) { Steps.Add({ 0.f, MoveTemp(Done), What }); };
	const auto Press = [Then](FKey Which)
	{
		Then(0.5f, [Which] { Key(Which, true); });
		Then(0.1f, [Which] { Key(Which, false); });
	};
	const TSharedRef<int32> Order = MakeShared<int32>(0);

	Until(TEXT("the host's order to reach the second player"), [Order] { *Order = Waiting(Phone()); return *Order != 0; });
	Then(0.f, [this, Order]
	{
		TestTrue(TEXT("with the text that goes with it"),
			Phone()->GetTexts().ContainsByPredicate([Order](const FPhoneTextView& Text) { return Text.Order == *Order; }));
		AddInfo(FString::Printf(TEXT("The second player has %d texts, %d unread; order %d waits"), Phone()->GetTexts().Num(), Phone()->GetUnread(), *Order));
	});

	// Across to the phone, by way of the open floor beside the table.
	for (const FVector2D& Spot : { FVector2D(175.0, -10.0), FVector2D(155.0, 22.0) })
	{
		Then(0.1f, [] { Controller()->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::W, IE_Pressed, 1.f)); });
		Until(TEXT("the second player to walk to the phone"), [Spot]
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
	Then(0.5f, [] { Aim(PhoneAt()); });
	Then(0.5f, [this]
	{
		TestTrue(TEXT("the second player is offered the phone"), Player()->CurrentPrompt().ToString().StartsWith(TEXT("Pick up phone")));
	});
	// The two games draw nothing, and then Slate hands no key on to the room, so this E goes in as the walking does.
	Then(0.5f, [] { Controller()->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::E, IE_Pressed, 1.f)); });
	Then(0.1f, [] { Controller()->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::E, IE_Released, 0.f)); });
	Until(TEXT("the screen to open for the second player"), [] { return IsOpen(); });
	const TSharedRef<float> Before = MakeShared<float>(0.f);
	Then(0.f, [Before] { *Before = Price(); });
	Press(EKeys::Four);
	Until(TEXT("the host to raise the second player's price"), [Before] { return Price() > *Before; });
	Press(EKeys::Three);
	Until(TEXT("the host to lower it again"), [Before] { return Price() == *Before; });
	Press(EKeys::One);
	Until(TEXT("the host to take the second player's yes"), [Order] { return Waiting(Phone()) != *Order; });
	Then(0.5f, [this, Order]
	{
		const FPhoneCardView* Card = Phone()->GetCards().FindByPredicate([Order](const FPhoneCardView& Each) { return Each.Order == *Order; });
		TestTrue(TEXT("and the order shows as accepted"), Card && Card->Ended == static_cast<uint8>(PhoneSim::EEnding::Open));
	});
	Press(EKeys::E);
	Until(TEXT("the second player's screen to close"), [] { return !IsOpen(); });
	Then(0.5f, [this]
	{
		TActorIterator<APocketScale> Scale(Player()->GetWorld());
		const TArray<FText> ToFill = Scale ? ScaleOrderLines(**Scale) : TArray<FText>();
		TestEqual(TEXT("the second player's scale lists the order to fill"), ToFill.Num(), 1);
		AddInfo(ToFill.IsEmpty() ? FString(TEXT("no orders to fill")) : ToFill[0].ToString());
	});

	ADD_LATENT_AUTOMATION_COMMAND(FTwoPlayerPhoneSteps(this, MoveTemp(Steps)));
	return true;
}

#endif
