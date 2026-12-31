// Sells at the front door the way a player would, with their keys: Lenny comes, knocks, is let see a bag through the
// chain and meets you in the middle over its price, one customer finds nobody in, one is shut out, two come at once, and the game starts again with somebody outside.
// Run it in the game, without a window, in a game of its own (from the repository):
//   ~/UnrealEngine/5.9/Engine/Binaries/Linux/UnrealEditor-Cmd $PWD/FeloniousActivity.uproject /Game/FeloniousActivity/Maps/L_Studio -game -RenderOffscreen -nosound -unattended -TestSaves -ExecCmds="Automation RunTests FeloniousActivity.DoorPlay;Quit"
// Add -StudioShots to save pictures in Saved/Screenshots/Door.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Crafting/WeighingComponent.h"
#include "Day/GameClockComponent.h"
#include "Door/DoorVisitsComponent.h"
#include "Door/Visitor.h"
#include "Economy/EconomyComponent.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "Haggle/HaggleUserComponent.h"
#include "InputKeyEventArgs.h"
#include "Interact/PeepholeDoor.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "Phone/PhoneComponent.h"
#include "Player/FeloniousCharacter.h"
#include "Products/Baggie.h"
#include "Products/PocketScale.h"
#include "Products/StashJar.h"
#include "TestSave.h"
#include "UI/Captions.h"
#include "UnrealClient.h"

namespace DoorPlay
{
	const FVector HandleAt(-180.f, -250.f, 95.f);
	const FVector PeepholeAt(-200.f, -250.f, 154.f);
	const FVector JarSpot(38.f, 66.f, 75.f); // on the table, beside the scale
	const FVector2D ToSeeOut(-112.0, -190.0); // from here one looks out past the door's edge
	const FVector LennysFace(-205.f, -330.f, 150.f);
	const FVector GapAt(-152.f, -246.f, 110.f);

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

	template <class T>
	T* First()
	{
		TActorIterator<T> It(World());
		return It ? *It : nullptr;
	}

	APeepholeDoor& Door() { return *First<APeepholeDoor>(); }
	UDoorVisitsComponent& Visits() { return *Door().FindComponentByClass<UDoorVisitsComponent>(); }
	UEconomyComponent& Economy() { return *World()->GetGameState()->FindComponentByClass<UEconomyComponent>(); }
	UWeighingComponent& Scale() { return *First<APocketScale>()->GetWeighing(); }
	FString Prompt() { return Player()->CurrentPrompt().ToString(); }
	FString LastLine() { return Visits().GetLastLine().ToString(); }
	int32 Outside() { return Visits().GetVisitors().Num(); }
	void Console(const TCHAR* Command) { GEngine->Exec(World(), Command); }

	bool Ready()
	{
		return Player() && First<APeepholeDoor>() && First<APocketScale>() && First<AStashJar>()
			&& First<APeepholeDoor>()->HasActorBegunPlay() && First<APocketScale>()->HasActorBegunPlay() && First<AStashJar>()->HasActorBegunPlay();
	}

	void Key(const FKey& Which, EInputEvent Event)
	{
		Controller()->InputKey(FInputKeyEventArgs::CreateSimulated(Which, Event, Event == IE_Released ? 0.f : 1.f));
	}

	/** A key for the haggle's screen. It has the keyboard, which only Slate hands on: InputKey goes past it, to the room. */
	void ScreenKey(const FKey& Which, EInputEvent Event)
	{
		FSlateApplication& Slate = FSlateApplication::Get();
		const FKeyEvent Pressed(Which, FModifierKeysState(), Slate.GetUserIndexForKeyboard(), false, 0, 0);
		Event == IE_Released ? Slate.ProcessKeyUpEvent(Pressed) : Slate.ProcessKeyDownEvent(Pressed);
	}

	bool Haggles()
	{
		const UHaggleUserComponent* Mine = Controller()->FindComponentByClass<UHaggleUserComponent>();
		return Mine && Mine->IsOpen();
	}

	const EconomySim::FOrder* Order(int32 Id) { return EconomySim::FindOrder(Economy().GetModel(), Id); }

	void Stand(float X, float Y, const FVector& Target)
	{
		Player()->TeleportTo(FVector(X, Y, 90.f), FRotator::ZeroRotator);
		const FVector Eyes(X, Y, 90.f + Player()->BaseEyeHeight);
		Controller()->SetControlRotation((Target - Eyes).Rotation());
	}

	void Shot(const TCHAR* Name)
	{
		if (FParse::Param(FCommandLine::Get(), TEXT("StudioShots")))
		{
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Screenshots/Door") / FString(Name) + TEXT(".png"), true, false);
		}
	}

	ABaggie* BagOf(float TargetGrams)
	{
		for (TActorIterator<ABaggie> It(World()); It; ++It)
		{
			if (It->GetContents() && FMath::IsNearlyEqual(static_cast<float>(It->GetContents()->Bag.TargetGrams), TargetGrams, 0.01f))
			{
				return *It;
			}
		}
		return nullptr;
	}

	/** Weighs and seals this much from the stash jar, give or take, without the keys: those have their own test. */
	bool MakeBag(FName Size, float Grams, float GiveOrTake = 0.01f)
	{
		AStashJar* const OnTable = First<AStashJar>();
		FHoldState Stands = OnTable->GetState();
		Stands.At = FTransform(JarSpot);
		OnTable->SetState(Stands);
		UProductBatchComponent* Jar = OnTable->GetBatch();
		for (int32 Tries = 0; Tries < 400; ++Tries)
		{
			const float Reading = Scale().GetView().ReadingGrams;
			const float ToGo = Grams - Reading;
			if (FMath::Abs(ToGo) <= GiveOrTake)
			{
				First<APocketScale>()->Seal(Size, Reading);
				return BagOf(Grams) != nullptr;
			}
			const EScaleGrab Grab = FMath::Abs(ToGo) > 1.5f ? EScaleGrab::Handful : FMath::Abs(ToGo) > 0.45f ? EScaleGrab::Pinch : EScaleGrab::Crumb;
			ToGo > 0.f ? Scale().AddBuds(Jar, Grab) : Scale().TakeBack(Grab);
		}
		return false;
	}

	/** The bag goes into the player's hand. Carrying has its own test. */
	void Take(ABaggie* Bag)
	{
		if (!Bag)
		{
			return; // the checks on what is in the hand say so
		}
		FHoldState Held = Bag->GetState();
		Held.Holder = Player();
		Bag->SetState(Held);
	}

	/** Says yes to everything and lets time pass until this many customers are at the door at once. */
	bool WaitForTogether(int32 HowMany)
	{
		for (int32 Tens = 0; Tens < 6 * 24 * 90; ++Tens)
		{
			if (Economy().GetVisitorsAtDoor().Num() >= HowMany)
			{
				return true;
			}
			const FEconomyView Seen = Economy().GetView();
			for (const FEconomyOrderView& Order : Seen.Orders)
			{
				if (Order.Status == EEconomyOrderStatus::Texted)
				{
					Economy().AnswerOrder(Order.OrderId, true);
				}
			}
			UGameClockComponent::Get(World())->SkipMinutes(10);
		}
		return false;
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
			Then(0.4f, [] { Key(EKeys::E, IE_Pressed); });
			Then(0.1f, [] { Key(EKeys::E, IE_Released); });
		};
		struct FSeen
		{
			int64 Cash = 0;
			int64 Middle = 0;
			int32 Knocks = 0;
			int32 Order = 0;
			int32 Outside = 0;
			TArray<int32> Bags;
			FName Person;
			FString Line;
			bool bWentOn = false;
		};
		const TSharedRef<FSeen> Seen = MakeShared<FSeen>();

		// A new run, whatever an earlier test left behind.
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
		Then(1.f, [T]
		{
			T->TestTrue(TEXT("the last test's save is deleted"), TestSave::Delete(*T, Player()));
		});
		Restart();

		// Lenny knocks, and is seen through the peephole.
		Then(2.f, [T]
		{
			Economy().DebugSetCash(5000.f); // the test waits for weeks of customers, and the rent has to be paid meanwhile
			T->TestEqual(TEXT("nobody is outside at first"), Outside(), 0);
			T->TestFalse(TEXT("the door is shut"), Door().IsOpen());
			T->TestTrue(TEXT("a quarter is sealed"), MakeBag(TEXT("Quarter"), 7.f));
			T->TestTrue(TEXT("and what is left of the jar's 8 g, as a gram"), MakeBag(TEXT("Gram"), 1.f, 0.35f));
			Stand(-180.f, -150.f, PeepholeAt);
			Console(TEXT("fa.NextVisitor Lenny"));
		});
		Until(TEXT("Lenny to be on his way"), [] { return Outside() == 1; });
		Then(0.f, [T] { T->TestNull(TEXT("he walks to the door first"), Visits().GetAtDoor()); });
		Until(TEXT("Lenny to knock"), [] { return Visits().GetKnocksHeard() == 1; });
		Then(0.f, [T]
		{
			if (T->TestNotNull(TEXT("he stands at the door"), Visits().GetAtDoor()))
			{
				T->TestEqual(TEXT("it is Lenny"), Visits().GetAtDoor()->GetPerson(), FName(TEXT("Lenny")));
			}
			T->TestEqual(TEXT("nothing is said through a shut door"), LastLine(), FString(TEXT("None")));
		});
		Use();
		Then(1.f, [T]
		{
			T->TestTrue(TEXT("the player looks through the peephole"), Player()->IsPeeping());
			Shot(TEXT("01-lenny-in-the-peephole"));
		});
		Use();
		Until(TEXT("Lenny to knock again"), [] { return Visits().GetKnocksHeard() == 2; });
		// From here nobody runs out of patience while the test looks around.
		Then(0.f, [] { UGameClockComponent::Get(World())->SetRunning(false); });

		// The door opens on the chain: his first visit's lines, until the bag cuts them short.
		Then(0.3f, [] { Stand(-180.f, -150.f, HandleAt); });
		Use();
		Until(TEXT("Lenny's first words"), [] { return LastLine() == TEXT("Lenny_FirstDoor_01"); });
		Then(0.5f, [T]
		{
			const TArray<FCaption>& Shown = World()->GetSubsystem<UCaptionSubsystem>()->GetShown();
			if (T->TestEqual(TEXT("one caption"), Shown.Num(), 1))
			{
				T->TestEqual(TEXT("with his name"), Shown[0].Speaker.ToString(), FString(TEXT("Lenny")));
				T->TestTrue(TEXT("and his words"), Shown[0].Words.ToString().StartsWith(TEXT("It's Lenny.")));
			}
			Stand(ToSeeOut.X, ToSeeOut.Y, LennysFace);
		});
		Then(0.5f, [] { Shot(TEXT("02-lenny-at-the-gap")); });
		Until(TEXT("the second of his first visit's lines"), [] { return LastLine() == TEXT("Lenny_FirstDoor_02"); });

		// A bag that is too small stays in the hand.
		Then(0.3f, []
		{
			Take(BagOf(1.f));
			Stand(-150.f, -150.f, GapAt);
		});
		Then(0.4f, [T, Seen]
		{
			T->TestEqual(TEXT("the prompt at the gap"), Prompt(), FString(TEXT("Hand Lenny the bag of Plumber's Choice")));
			Seen->Cash = Economy().GetModel().Cash;
			Seen->Order = Visits().GetAtDoor() ? Visits().GetAtDoor()->GetOrder() : 0;
		});
		Use();
		Then(0.5f, [T, Seen]
		{
			T->TestTrue(TEXT("a gram is no quarter, so it stays in the hand"), Player()->GetHolding() && Player()->GetHolding() == BagOf(1.f));
			T->TestEqual(TEXT("and nothing is paid"), static_cast<int64>(Economy().GetModel().Cash), Seen->Cash);
			T->TestNotNull(TEXT("he still waits"), Visits().GetAtDoor());
			if (ABaggie* Gram = BagOf(1.f))
			{
				FHoldState Down = Gram->GetState();
				Down.Holder = nullptr;
				Gram->SetState(Down);
			}
			Take(BagOf(7.f));
			Stand(ToSeeOut.X, ToSeeOut.Y, GapAt);
		});

		// The right one costs more than he usually pays, so he offers less. Nothing moves until he is answered.
		Use();
		Until(TEXT("Lenny to haggle"), [] { return Haggles(); });
		Then(0.5f, [T, Seen]
		{
			const EconomySim::FOrder* Asked = Order(Seen->Order);
			if (T->TestNotNull(TEXT("his order is still open"), Asked))
			{
				T->TestTrue(TEXT("and he haggles over it"), Asked->Status == EconomySim::EOrderStatus::Haggling);
				T->TestTrue(TEXT("he offers less than you ask"), Asked->OfferPrice < Asked->AskPrice);
				Seen->Middle = Asked->MiddlePrice;
			}
			T->TestTrue(TEXT("the bag is still in the hand"), Player()->GetHolding() && Player()->GetHolding() == BagOf(7.f));
			T->TestEqual(TEXT("and nothing is paid yet"), static_cast<int64>(Economy().GetModel().Cash), Seen->Cash);
			Shot(TEXT("03-lenny-haggles"));
		});
		Then(1.f, [] { ScreenKey(EKeys::Two, IE_Pressed); });

		// Met in the middle, it is sold.
		Then(0.25f, [T, Seen]
		{
			ScreenKey(EKeys::Two, IE_Released);
			T->TestFalse(TEXT("the choice is gone from the screen"), Haggles());
			T->TestNull(TEXT("the bag is gone from the hand"), Player()->GetHolding());
			T->TestNull(TEXT("and from the room"), BagOf(7.f));
			T->TestEqual(TEXT("and from what is kept"), Scale().GetBagIds().Num(), 1);
			T->TestEqual(TEXT("he paid the price in the middle"), static_cast<int64>(Economy().GetModel().Cash), Seen->Cash + Seen->Middle);
			T->TestNotNull(TEXT("he stays for his last words"), Visits().GetAtDoor());
			Shot(TEXT("04-cash-through-the-gap"));
		});
		Until(TEXT("Lenny to leave"), [Seen]
		{
			Seen->bWentOn |= LastLine() == TEXT("Lenny_FirstDoor_03");
			return Outside() == 0;
		});
		Then(0.f, [T, Seen]
		{
			T->TestFalse(TEXT("he stopped introducing himself"), Seen->bWentOn);
			T->TestTrue(TEXT("he had something to say about the bag"), !LastLine().Contains(TEXT("FirstDoor")) && LastLine().StartsWith(TEXT("Lenny_")));
		});

		// Nobody opens: they give up, and text about it.
		Then(0.f, [] { UGameClockComponent::Get(World())->SetRunning(true); });
		Then(0.3f, [] { Stand(-180.f, -150.f, HandleAt); });
		Use();
		Then(1.f, [T, Seen]
		{
			T->TestFalse(TEXT("the door is shut again"), Door().IsOpen());
			Seen->Knocks = Visits().GetKnocksHeard();
			Seen->Line = LastLine();
			Console(TEXT("fa.NextVisitor"));
		});
		Until(TEXT("the next one to knock"), [Seen] { return Visits().GetKnocksHeard() > Seen->Knocks; });
		Then(0.5f, [T, Seen]
		{
			if (T->TestNotNull(TEXT("they stand at the door"), Visits().GetAtDoor()))
			{
				Seen->Person = Visits().GetAtDoor()->GetPerson();
			}
			UGameClockComponent::Get(World())->SkipMinutes(180);
		});
		Until(TEXT("them to give up and go"), [] { return Outside() == 0 || !Visits().GetAtDoor(); });
		Then(0.f, [T, Seen]
		{
			T->TestEqual(TEXT("they said nothing"), LastLine(), Seen->Line);
			T->TestTrue(TEXT("and texted that nobody answered"), UPhoneComponent::Get(World())->GetTexts().ContainsByPredicate(
				[Seen](const FPhoneTextView& Text) { return Text.Thread == Seen->Person && Text.Row.ToString().Contains(TEXT("NoAnswer")); }));
		});

		// Opened, and shut in their face.
		Then(0.5f, [Seen]
		{
			Seen->Knocks = Visits().GetKnocksHeard();
			Console(TEXT("fa.NextVisitor"));
		});
		Until(TEXT("another knock"), [Seen] { return Visits().GetKnocksHeard() > Seen->Knocks; });
		Then(0.f, [Seen] { Seen->Order = Visits().GetAtDoor() ? Visits().GetAtDoor()->GetOrder() : 0; });
		Use();
		Until(TEXT("a hello"), [Seen] { return LastLine() != Seen->Line; });
		Use();
		Then(0.5f, [T, Seen]
		{
			T->TestFalse(TEXT("the door is shut"), Door().IsOpen());
			T->TestFalse(TEXT("and their order is off"), Economy().GetView().Orders.ContainsByPredicate(
				[Seen](const FEconomyOrderView& Order) { return Order.OrderId == Seen->Order && Order.Status == EEconomyOrderStatus::AtDoor; }));
		});
		Until(TEXT("them to walk off"), [Seen] { return !Visits().GetVisitors().Contains(Seen->Order); });

		// Two at once: one has the door, the other waits their turn.
		Then(0.5f, [T] { T->TestTrue(TEXT("two customers come at once some evening"), WaitForTogether(2)); });
		Until(TEXT("one of the two at the door"), [] { return Visits().GetAtDoor() != nullptr; });
		Then(3.f, [T, Seen]
		{
			UGameClockComponent::Get(World())->SetRunning(false);
			T->TestTrue(TEXT("both are on the floor"), Outside() >= 2);
			AVisitor* const AtDoor = Visits().GetAtDoor();
			if (!T->TestNotNull(TEXT("one of them still has the door"), AtDoor))
			{
				return;
			}
			for (const TPair<int32, TObjectPtr<AVisitor>>& Each : Visits().GetVisitors())
			{
				T->TestTrue(TEXT("nobody stands inside another"), Each.Value == AtDoor
					|| FVector::Dist2D(Each.Value->GetActorLocation(), AtDoor->GetActorLocation()) > 50.0);
			}
			Seen->Order = AtDoor->GetOrder();
			Seen->Outside = Outside();
			Seen->Cash = Economy().GetModel().Cash;
			Seen->Bags = Scale().GetBagIds();
			Console(TEXT("fa.Look"));
		});

		// The game is started again: whoever was there stands there.
		Restart();
		Until(TEXT("somebody outside"), [] { return Outside() > 0; });
		Then(0.f, [T, Seen]
		{
			// Already there the moment they are seen, and not walking up from the stairs.
			const AVisitor* const AtDoor = Visits().GetAtDoor();
			if (T->TestNotNull(TEXT("whoever had the door has it still, at once"), AtDoor))
			{
				T->TestEqual(TEXT("it is the same one"), AtDoor->GetOrder(), Seen->Order);
				T->TestTrue(TEXT("on their spot"), FVector::Dist2D(AtDoor->GetActorLocation(), FVector(-205.f, -330.f, 0.f)) < 5.0);
			}
			T->TestEqual(TEXT("and everybody else is there too, once"), Outside(), Seen->Outside);
			T->TestEqual(TEXT("nobody knocks because of it"), Visits().GetKnocksHeard(), 0);
			T->TestEqual(TEXT("the cash is all there"), static_cast<int64>(Economy().GetModel().Cash), Seen->Cash);
			T->TestEqual(TEXT("and the sold bag didn't come back"), Scale().GetBagIds().Num(), Seen->Bags.Num());
			UGameClockComponent::Get(World())->SetRunning(false);
			Stand(-180.f, -150.f, HandleAt);
		});
		Use();
		Until(TEXT("a hello after the restart"), [] { return LastLine() != TEXT("None"); });
		Then(0.5f, [T]
		{
			Shot(TEXT("05-after-a-restart"));
			T->TestTrue(TEXT("tidied up"), TestSave::Delete(*T, Player()));
		});
		return Steps;
	}
}

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FDoorSteps, FAutomationTestBase*, Test, TSharedRef<TArray<DoorPlay::FStep>>, Steps);

bool FDoorSteps::Update()
{
	if (Steps->IsEmpty())
	{
		return true;
	}
	const double Waited = FPlatformTime::Seconds() - StartTime;
	const DoorPlay::FStep& Step = (*Steps)[0];
	if (Waited < Step.Wait)
	{
		return false;
	}
	// The room goes and comes back when the test starts the game again.
	const bool bReady = DoorPlay::Ready();
	if (bReady && !TestSave::IsTheTests(*Test, DoorPlay::Player()))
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDoorPlayTest, "FeloniousActivity.DoorPlay",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FDoorPlayTest::RunTest(const FString&)
{
	ADD_LATENT_AUTOMATION_COMMAND(FDoorSteps(this, MakeShared<TArray<DoorPlay::FStep>>(DoorPlay::Script(this))));
	return true;
}

#endif
