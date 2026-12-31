// One sitting from a seed to cash in the jar, with a player's keys: soil, seed and water, cut, trimmed, weighed and
// bagged, the price raised and Lenny's orders accepted on the phone, and three haggles at the door. The first ends with
// the door shut, the second with your price held, and the third is cut off by starting the game again.
// Only growing and waiting are skipped. The keyboard goes through Slate, as a real one's does, so it reaches only what
// has it. That needs -RenderOffscreen: under -nullrhi Slate hands no key on to the room.
// Run it in the game, without a window, in a game of its own (from the repository):
//   ~/UnrealEngine/5.9/Engine/Binaries/Linux/UnrealEditor-Cmd $PWD/FeloniousActivity.uproject /Game/FeloniousActivity/Maps/L_Studio -game -RenderOffscreen -nosound -unattended -TestSaves -ExecCmds="Automation RunTests FeloniousActivity.SeedToJar;Quit"
// Add -StudioShots to save pictures in Saved/Screenshots/SeedToJar.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Cash/CashJar.h"
#include "Components/StaticMeshComponent.h"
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
#include "Growing/PlantGrowthComponent.h"
#include "Growing/ProductBatchComponent.h"
#include "Haggle/HaggleUserComponent.h"
#include "InputKeyEventArgs.h"
#include "Interact/PeepholeDoor.h"
#include "Interact/PottedPlant.h"
#include "Interact/TrimTray.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "Phone/PhoneComponent.h"
#include "Phone/PhoneHandset.h"
#include "Phone/PhoneUserComponent.h"
#include "Player/FeloniousCharacter.h"
#include "Products/Baggie.h"
#include "Products/PocketScale.h"
#include "Products/ScaleUserComponent.h"
#include "Products/StashJar.h"
#include "ShaderCompiler.h"
#include "TestSave.h"
#include "UnrealClient.h"
#include "Widgets/Text/STextBlock.h"

namespace SeedToJar
{
	const FVector PotAt(265.f, 175.f, 12.f);
	const FVector CanAt(88.f, 40.f, 86.f);
	const FVector TrayAt(10.f, 45.f, 76.f);
	const FVector ScaleAt(50.f, 55.f, 76.f);
	const FVector JarInCloset(265.f, 225.f, 34.f);
	const FVector JarSpot(38.f, 66.f, 75.f);  // on the table, between the tray and the scale
	const FVector FloorSpot(100.f, 170.f, 0.f);
	const FVector CashAt(-60.f, -238.f, 158.f);
	const FVector HandleAt(-180.f, -250.f, 95.f);
	const FVector GapAt(-152.f, -246.f, 110.f);
	constexpr float QuarterGrams = 7.f;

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

	template <class T>
	bool HasBegun()
	{
		const T* Found = First<T>();
		return Found && Found->HasActorBegunPlay();
	}

	bool Ready()
	{
		return Player() && HasBegun<APeepholeDoor>() && HasBegun<APocketScale>() && HasBegun<AStashJar>() && HasBegun<ATrimTray>()
			&& HasBegun<APottedPlant>() && HasBegun<ACashJar>() && HasBegun<APhoneHandset>() && UPhoneComponent::Get(World());
	}

	APeepholeDoor& Door() { return *First<APeepholeDoor>(); }
	UDoorVisitsComponent& Visits() { return *Door().FindComponentByClass<UDoorVisitsComponent>(); }
	UEconomyComponent& Economy() { return *World()->GetGameState()->FindComponentByClass<UEconomyComponent>(); }
	const EconomySim::FOrder* Order(int32 Id) { return EconomySim::FindOrder(Economy().GetModel(), Id); }
	int64 Cash() { return Economy().GetModel().Cash; }
	UWeighingComponent& Scale() { return *First<APocketScale>()->GetWeighing(); }
	UGameClockComponent& Clock() { return *UGameClockComponent::Get(World()); }
	FString Prompt() { return Player()->CurrentPrompt().ToString(); }

	/** Skips ahead with the rent money in the jar, and puts the cash back as it was, so the jar shows only the sales. */
	void Skip(int64 Minutes)
	{
		const float Before = Economy().GetView().CashUSD;
		Economy().DebugSetCash(5000.f);
		Clock().SkipMinutes(Minutes);
		Economy().DebugSetCash(Before);
	}

	bool PhoneIsUp()
	{
		const UPhoneUserComponent* Mine = Controller()->FindComponentByClass<UPhoneUserComponent>();
		return Mine && Mine->IsOpen();
	}

	bool Haggles()
	{
		const UHaggleUserComponent* Mine = Controller()->FindComponentByClass<UHaggleUserComponent>();
		return Mine && Mine->IsOpen();
	}

	/** The order the phone puts its keys on: the oldest text whose card still waits. 0 if none waits. */
	int32 Waiting()
	{
		const UPhoneComponent* Phone = UPhoneComponent::Get(World());
		for (const FPhoneTextView& Text : Phone->GetTexts())
		{
			if (Text.Order && Phone->GetCards().ContainsByPredicate([&Text](const FPhoneCardView& Card) { return Card.Order == Text.Order && Card.bNeedsAnswer; }))
			{
				return Text.Order;
			}
		}
		return 0;
	}

	ABaggie* BagBy(int32 Id)
	{
		for (TActorIterator<ABaggie> It(World()); It; ++It)
		{
			if (It->GetBagId() == Id)
			{
				return *It;
			}
		}
		return nullptr;
	}

	void Key(const FKey& Which, EInputEvent Event)
	{
		FSlateApplication& Slate = FSlateApplication::Get();
		const FKeyEvent Pressed(Which, FModifierKeysState(), Slate.GetUserIndexForKeyboard(), Event == IE_Repeat, 0, 0);
		Event == IE_Released ? Slate.ProcessKeyUpEvent(Pressed) : Slate.ProcessKeyDownEvent(Pressed);
	}

	/** The mouse has no window to be over, so its buttons and wheel go straight to the player. */
	void Mouse(const FKey& Which, EInputEvent Event, float Amount = 1.f)
	{
		Controller()->InputKey(FInputKeyEventArgs::CreateSimulated(Which, Event, Event == IE_Released ? 0.f : Amount));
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

	/** Every piece of writing on the screen that has the keyboard, in one line. */
	FString OnScreen()
	{
		TArray<FString> Out;
		FSlateApplication& Slate = FSlateApplication::Get();
		if (const TSharedPtr<SWidget> Widget = Slate.GetUserFocusedWidget(Slate.GetUserIndexForKeyboard()); Widget && (PhoneIsUp() || Haggles()))
		{
			Words(*Widget, Out);
		}
		return FString::Join(Out, TEXT(" | "));
	}

	void Stand(float X, float Y, const FVector& Target)
	{
		Player()->TeleportTo(FVector(X, Y, 90.f), FRotator::ZeroRotator);
		const FVector Eyes(X, Y, 90.f + Player()->BaseEyeHeight);
		Controller()->SetControlRotation((Target - Eyes).Rotation());
	}

	void StandAtPhone()
	{
		const FVector At = First<APhoneHandset>()->GetStaticMeshComponent()->Bounds.Origin;
		Stand(At.X + 110.f, At.Y, At);
	}

	void StandAtBag(int32 Id)
	{
		if (const ABaggie* Bag = BagBy(Id))
		{
			const FVector At = Bag->GetActorLocation() + FVector(0.f, 0.f, 0.5f);
			Stand(At.Z > 50.f ? 70.f : 100.f, 125.f, At); // on the table, or on the floor
		}
	}

	void Shot(const TCHAR* Name)
	{
		if (FParse::Param(FCommandLine::Get(), TEXT("StudioShots")))
		{
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Screenshots/SeedToJar") / FString(Name) + TEXT(".png"), true, false);
		}
	}

	struct FStep
	{
		float Wait = 0.f;
		TFunction<bool()> Run; // run again until it says true
		FString What;
	};

	/** What the test remembers from one step to the next. */
	struct FSeen
	{
		int32 Harvested = 0; // the two bags, by their numbers
		int32 Stashed = 0;
		int32 Bags = 0; // how many the scale keeps
		int32 Order = 0;
		int64 Cash = 0;
		int64 Offer = 0;
		int64 Ask = 0;
		int64 Middle = 0;
		int64 PriceCents = 0;
		float Fill = 0.f;
		float Wet = 0.f;
	};

	struct FScript
	{
		FAutomationTestBase* T;
		TSharedRef<FSeen> Seen = MakeShared<FSeen>();
		TArray<FStep> Steps;

		void Then(float Wait, TFunction<void()> Run)
		{
			Steps.Add({ Wait, [Once = MoveTemp(Run)] { Once(); return true; }, TEXT("a step") });
		}

		void Until(const TCHAR* What, TFunction<bool()> Done, float Wait = 0.1f)
		{
			Steps.Add({ Wait, MoveTemp(Done), What });
		}

		void Press(const FKey& Which, float Held = 0.1f)
		{
			Then(0.4f, [Which] { Key(Which, IE_Pressed); });
			Then(Held, [Which] { Key(Which, IE_Released); });
		}

		void Use() { Press(EKeys::E); }

		/** Goes there, checks what E would do, and does it. */
		void UseAt(float X, float Y, const FVector& Target, const TCHAR* Expected)
		{
			Then(0.3f, [=] { Stand(X, Y, Target); });
			Then(0.4f, [T = T, Expected] { T->TestEqual(TEXT("the prompt"), Prompt(), FString(Expected)); });
			Use();
		}

		/** The game is closed and opened again. */
		void Restart()
		{
			const TSharedRef<TWeakObjectPtr<UWorld>> Old = MakeShared<TWeakObjectPtr<UWorld>>();
			Then(0.5f, [Old]
			{
				*Old = World();
				UGameplayStatics::OpenLevel(World(), TEXT("/Game/FeloniousActivity/Maps/L_Studio"));
			});
			Until(TEXT("the room to open again"), [Old] { return World() != Old->Get(); }, 1.f);
		}

		/** Weighs a quarter with the mouse, seals it with F, and writes down which bag it became. */
		void BagAQuarter(int32 FSeen::* Which, bool bFromJar)
		{
			UseAt(50.f, 125.f, ScaleAt, TEXT("Weigh and bag"));
			Then(1.2f, [T = T] { T->TestNotNull(TEXT("at the scale"), Player()->GetScaleUser()->GetScale()); });
			if (bFromJar)
			{
				Press(EKeys::Tab); // it starts with what is left on the tray
				Then(0.2f, [T = T]
				{
					const UProductBatchComponent* Buds = Player()->GetScaleUser()->GetBuds();
					T->TestTrue(TEXT("Tab turned to the stash jar"), Buds && Buds->GetOwner() == First<AStashJar>());
				});
			}
			Press(EKeys::Three);
			const TSharedRef<FKey> Held = MakeShared<FKey>(EKeys::Invalid);
			Until(TEXT("the scale to say 7.0"), [Held]
			{
				// Down one frame and up another, as a finger is.
				if (Held->IsValid())
				{
					Mouse(*Held, IE_Released);
					*Held = EKeys::Invalid;
					return false;
				}
				const float ToGo = QuarterGrams - Scale().GetView().ReadingGrams;
				if (FMath::Abs(ToGo) < 0.01f)
				{
					return true;
				}
				const EScaleGrab Wanted = ToGo > 1.5f ? EScaleGrab::Handful : ToGo > 0.45f ? EScaleGrab::Pinch : EScaleGrab::Crumb;
				const EScaleGrab Now = Player()->GetScaleUser()->GetGrab();
				if (Now != Wanted)
				{
					Mouse(EKeys::MouseWheelAxis, IE_Axis, Now > Wanted ? 1.f : -1.f);
					return false;
				}
				*Held = ToGo > 0.f ? EKeys::LeftMouseButton : EKeys::RightMouseButton;
				Mouse(*Held, IE_Pressed);
				return false;
			});
			Press(EKeys::F, UScaleUserComponent::SealSeconds + 0.3f);
			Then(0.5f, [T = T, Seen = Seen, Which]
			{
				const TArray<int32> Ids = Scale().GetBagIds();
				if (T->TestFalse(TEXT("a bag is sealed"), Ids.IsEmpty()))
				{
					(*Seen).*Which = Ids.Last();
				}
			});
			Press(EKeys::Escape);
			Then(0.8f, [T = T] { T->TestNull(TEXT("away from the scale"), First<APocketScale>()->GetUser()); });
		}

		void PickUp(int32 FSeen::* Which)
		{
			Then(0.3f, [Seen = Seen, Which] { StandAtBag((*Seen).*Which); });
			Use();
			Then(0.6f, [T = T, Seen = Seen, Which]
			{
				T->TestTrue(TEXT("the bag is in the hand"), Player()->GetHolding() && Player()->GetHolding() == BagBy((*Seen).*Which));
			});
		}

		/** Reads the phone until Lenny has texted and is told yes. Everybody else is told no. */
		void AcceptLenny(bool bRaise)
		{
			Then(0.3f, [Seen = Seen]
			{
				StandAtPhone();
				Seen->Order = 0;
				Seen->PriceCents = Economy().GetModel().PricePerGram;
			});
			if (bRaise)
			{
				Until(TEXT("the first text"), [] { return Waiting() != 0 || (Skip(60), false); }, 0.5f);
				Use();
				Then(0.6f, [T = T] { T->TestTrue(TEXT("the phone is up"), PhoneIsUp()); });
				Press(EKeys::Four);
				Then(0.6f, [T = T, Seen = Seen]
				{
					T->TestTrue(TEXT("4 raises the price"), Economy().GetModel().PricePerGram > Seen->PriceCents);
					T->AddInfo(TEXT("Phone: ") + OnScreen());
					Shot(TEXT("04-price-on-the-phone"));
				});
				Then(1.f, [] {});
			}
			struct FHand
			{
				FKey Down = EKeys::Invalid;
				double Next = 0.0;
				bool bAnswered = false; // since the phone was picked up
			};
			const TSharedRef<FHand> Hand = MakeShared<FHand>();
			Until(TEXT("a yes to Lenny on the phone"), [Hand, Seen = Seen]
			{
				const double Now = FPlatformTime::Seconds();
				if (Now < Hand->Next)
				{
					return false;
				}
				if (Hand->Down.IsValid())
				{
					Key(Hand->Down, IE_Released);
					Hand->Down = EKeys::Invalid;
					Hand->Next = Now + 0.5;
					return false;
				}
				const int32 Asked = Waiting();
				if (Seen->Order != 0 || Asked == 0 || Hand->bAnswered)
				{
					Hand->bAnswered = false;
					if (!PhoneIsUp())
					{
						if (Seen->Order == 0)
						{
							Skip(60);
						}
						return Seen->Order != 0;
					}
					Hand->Down = EKeys::E; // back on the table: it opens again on whoever waits next
				}
				else if (!PhoneIsUp())
				{
					Hand->Down = EKeys::E;
				}
				else
				{
					const EconomySim::FOrder* Theirs = Order(Asked);
					const bool bLenny = Theirs && Economy().GetSetup().Customers[static_cast<size_t>(Theirs->Customer)].Name == "Lenny";
					Seen->Order = bLenny ? Asked : 0;
					Hand->Down = bLenny ? EKeys::One : EKeys::Two;
					Hand->bAnswered = true;
				}
				Key(Hand->Down, IE_Pressed);
				Hand->Next = Now + 0.1;
				return false;
			});
			Then(0.3f, [T = T, Seen = Seen]
			{
				const EconomySim::FOrder* Said = Order(Seen->Order);
				if (T->TestNotNull(TEXT("Lenny's order is open"), Said))
				{
					T->TestTrue(TEXT("and accepted"), Said->Status == EconomySim::EOrderStatus::Accepted);
					T->TestEqual(TEXT("at the price on the phone"), static_cast<double>(Said->AskPrice), Economy().GetModel().PricePerGram * 7.0, 50.0);
				}
			});
		}

		/** Waits for the knock and opens on the chain. The clock stops then, so nobody runs out of patience. */
		void OpenToLenny()
		{
			Until(TEXT("Lenny to be on the floor"), [Seen = Seen]
			{
				return Visits().GetVisitors().Contains(Seen->Order) || (Skip(10), false);
			});
			Until(TEXT("Lenny to stand at the door"), [Seen = Seen] { return Visits().GetAtDoor() && Visits().GetAtDoor()->GetOrder() == Seen->Order; });
			OpenDoor();
		}

		void OpenDoor()
		{
			Then(0.3f, []
			{
				Clock().SetRunning(false);
				Stand(-180.f, -150.f, HandleAt);
			});
			Use();
			Then(1.2f, [T = T]
			{
				T->TestTrue(TEXT("the door is open"), Door().IsOpen());
				Stand(-112.f, -190.f, GapAt);
			});
		}

		/** Hands the bag over. With bKeepDown, E stays down. */
		void HandOver(const TCHAR* Expected, bool bKeepDown = false)
		{
			Then(0.4f, [T = T, Seen = Seen, Expected]
			{
				T->TestEqual(TEXT("the prompt at the gap"), Prompt(), FString(Expected));
				Seen->Cash = Cash();
				Seen->Fill = static_cast<float>(First<ACashJar>()->GetFill()->GetRelativeScale3D().Z);
				Key(EKeys::E, IE_Pressed);
			});
			if (!bKeepDown)
			{
				Then(0.1f, [] { Key(EKeys::E, IE_Released); });
			}
			Until(TEXT("Lenny to haggle"), [] { return Haggles(); });
		}

		/** Nothing has moved: he haggles, the bag is in the hand and the cash is as it was. */
		void CheckHaggling(int32 FSeen::* Which)
		{
			Then(0.3f, [T = T, Seen = Seen, Which]
			{
				const EconomySim::FOrder* Now = Order(Seen->Order);
				T->TestTrue(TEXT("he haggles"), Now && Now->Status == EconomySim::EOrderStatus::Haggling);
				T->TestTrue(TEXT("the bag is still in the hand"), Player()->GetHolding() && Player()->GetHolding() == BagBy((*Seen).*Which));
				T->TestEqual(TEXT("nothing is paid yet"), Cash(), Seen->Cash);
				T->AddInfo(TEXT("Haggle: ") + OnScreen());
			});
		}

		/** The cash in the jar stands as high as the money. */
		void CheckJar(const TCHAR* When)
		{
			Then(0.3f, [T = T, When]
			{
				const UStaticMeshComponent* Fill = First<ACashJar>()->GetFill();
				const float Expected = FMath::Clamp(static_cast<float>(Cash()) / 100.f / First<ACashJar>()->FullAtUSD, 0.f, 1.f);
				T->TestEqual(FString::Printf(TEXT("%s: the jar is as full as the money"), When), static_cast<float>(Fill->GetRelativeScale3D().Z), Expected, 0.001f);
				T->TestTrue(FString::Printf(TEXT("%s: the cash shows"), When), Fill->IsVisible() && Fill->GetStaticMesh() != nullptr);
				T->AddInfo(FString::Printf(TEXT("%s: %lld cents, %.3f full"), When, Cash(), Fill->GetRelativeScale3D().Z));
			});
		}

		void ShootJar(const TCHAR* Name)
		{
			Then(0.3f, [] { Stand(-60.f, -165.f, CashAt); });
			// Just after loading, what isn't ready to be drawn is left out: the jar's glass, for one.
			Until(TEXT("everything to be ready to draw"), [] { return !GShaderCompilingManager || !GShaderCompilingManager->IsCompiling(); }, 1.f);
			Then(1.f, [Name] { Shot(Name); });
			Then(1.f, [] {});
		}

		void WaitUntilHeLeft()
		{
			Until(TEXT("Lenny to leave"), [Seen = Seen] { return !Visits().GetVisitors().Contains(Seen->Order); });
		}

		void ShutTheDoor()
		{
			Then(0.3f, [] { Stand(-180.f, -150.f, HandleAt); });
			Use();
			Then(0.8f, [T = T]
			{
				T->TestFalse(TEXT("the door is shut"), Door().IsOpen());
				Clock().SetRunning(true);
			});
		}
	};

	TArray<FStep> Script(FAutomationTestBase* T)
	{
		FScript S{ T };
		const TSharedRef<FSeen> Seen = S.Seen;

		S.Then(2.f, [T]
		{
			T->TestTrue(TEXT("the last test's save is deleted"), TestSave::Delete(*T, Player()));
		});
		S.Restart();
		S.Then(2.f, [T] { T->TestTrue(TEXT("a new run has some cash"), Cash() > 0); });
		S.CheckJar(TEXT("a new run"));
		S.ShootJar(TEXT("01-jar-in-a-new-run"));
		// Enough for a rent that falls due between two skips, and little enough that the jar can still rise with two sales.
		S.Then(0.f, [] { Economy().DebugSetCash(300.f); });

		// The pot: soil, a seed, and water from the can.
		S.UseAt(170.f, 175.f, PotAt, TEXT("Fill the pot with soil"));
		S.UseAt(170.f, 175.f, PotAt, TEXT("Sow a Northern Lights Auto seed"));
		S.UseAt(90.f, 130.f, CanAt, TEXT("Pick up the watering can"));
		S.Then(0.5f, [Seen]
		{
			Seen->Wet = First<APottedPlant>()->GetGrowth()->GetLook().WaterLevel;
			Stand(170.f, 175.f, PotAt);
		});
		S.Use();
		S.Then(0.5f, [T, Seen] { T->TestTrue(TEXT("the seed is watered"), First<APottedPlant>()->GetGrowth()->GetLook().WaterLevel > Seen->Wet); });
		S.UseAt(90.f, 130.f, CanAt, TEXT("Put down the watering can"));
		S.Then(0.5f, [] { GEngine->Exec(World(), TEXT("fa.Grow")); });
		S.Then(0.5f, [T]
		{
			T->TestTrue(TEXT("the plant is ripe"), First<APottedPlant>()->GetGrowth()->CanHarvest());
			Stand(170.f, 175.f, PotAt);
		});
		S.Use();
		S.Then(0.8f, [T]
		{
			T->TestTrue(TEXT("cut onto the tray"), First<ATrimTray>()->GetBatch()->HasProduct());
			Stand(10.f, 125.f, TrayAt);
		});
		for (int32 Snip = 0; Snip < ATrimTray::Snips; ++Snip)
		{
			S.Use();
		}
		S.Then(0.5f, [T]
		{
			T->TestEqual(TEXT("trimmed"), First<ATrimTray>()->GetSnipsLeft(), 0);
			T->AddInfo(FString::Printf(TEXT("The harvest: %.1f g"), First<ATrimTray>()->GetBatch()->GetTrueGrams()));
		});
		S.BagAQuarter(&FSeen::Harvested, false);

		// A second bag, from the stash jar.
		S.UseAt(150.f, 140.f, JarInCloset, TEXT("Pick up the stash jar"));
		S.UseAt(50.f, 125.f, JarSpot, TEXT("Put down the stash jar"));
		S.BagAQuarter(&FSeen::Stashed, true);
		S.Then(0.3f, [T, Seen] { T->TestTrue(TEXT("two bags"), Seen->Harvested != 0 && Seen->Stashed != 0 && Seen->Harvested != Seen->Stashed); });

		// The first haggle. E is held on after handing the bag over: that is no answer. Pressed again, it shuts the door.
		S.AcceptLenny(true);
		S.PickUp(&FSeen::Harvested);
		S.OpenToLenny();
		S.HandOver(TEXT("Hand Lenny the bag of Northern Lights Auto"), true);
		for (int32 Repeat = 0; Repeat < 12; ++Repeat)
		{
			S.Then(0.05f, [] { Key(EKeys::E, IE_Repeat); });
		}
		S.CheckHaggling(&FSeen::Harvested);
		S.Then(0.1f, [T]
		{
			T->TestTrue(TEXT("the choice stays up while E is held"), Haggles());
			T->TestTrue(TEXT("and the door stays open"), Door().IsOpen());
			Key(EKeys::E, IE_Released);
		});
		S.Then(0.5f, [T]
		{
			T->TestTrue(TEXT("letting go of E shuts nothing"), Haggles() && Door().IsOpen());
			Shot(TEXT("05-first-haggle"));
		});
		S.Then(1.f, [] {});
		S.Use();
		S.Then(0.8f, [T, Seen]
		{
			T->TestFalse(TEXT("pressed again, E takes the choice down"), Haggles());
			T->TestFalse(TEXT("and shuts the door, which stays shut"), Door().IsOpen());
			T->TestNull(TEXT("the order is off"), Order(Seen->Order));
			T->TestTrue(TEXT("the bag is kept"), Player()->GetHolding() && Player()->GetHolding() == BagBy(Seen->Harvested));
			T->TestEqual(TEXT("and nothing was paid"), Cash(), Seen->Cash);
			Clock().SetRunning(true);
		});
		S.WaitUntilHeLeft();
		S.UseAt(100.f, 125.f, FloorSpot, TEXT("Put down the bag of Northern Lights Auto"));

		// The second: you hold your price. He nearly always pays it, and may walk away.
		S.AcceptLenny(false);
		S.PickUp(&FSeen::Harvested);
		S.OpenToLenny();
		S.HandOver(TEXT("Hand Lenny the bag of Northern Lights Auto"));
		S.CheckHaggling(&FSeen::Harvested);
		S.Then(0.3f, [Seen]
		{
			const EconomySim::FOrder* Now = Order(Seen->Order);
			Seen->Ask = Now ? Now->AskPrice : 0;
		});
		S.Press(EKeys::One);
		S.Then(0.5f, [T, Seen]
		{
			T->TestFalse(TEXT("the choice is gone"), Haggles());
			T->TestNull(TEXT("the order is over"), Order(Seen->Order));
			const bool bSold = Cash() != Seen->Cash;
			T->AddInfo(bSold ? TEXT("He paid the price you held.") : TEXT("He walked away from the price you held."));
			T->TestEqual(TEXT("he paid your whole price, or nothing"), Cash(), bSold ? Seen->Cash + Seen->Ask : Seen->Cash);
			T->TestEqual(TEXT("the bag went with the cash, or stayed with you"), BagBy(Seen->Harvested) == nullptr, bSold);
			const float Fill = static_cast<float>(First<ACashJar>()->GetFill()->GetRelativeScale3D().Z);
			T->TestTrue(TEXT("the jar rose with a sale, and only then"), bSold ? Fill > Seen->Fill : Fill == Seen->Fill);
		});
		S.CheckJar(TEXT("after holding"));
		S.WaitUntilHeLeft();
		S.ShutTheDoor();
		// If he walked away the bag is put down. With empty hands, E does nothing here.
		S.Then(0.3f, [] { Stand(100.f, 125.f, FloorSpot); });
		S.Use();
		S.Then(0.4f, [T] { T->TestNull(TEXT("the hand is empty for the next bag"), Player()->GetHolding()); });
		S.ShootJar(TEXT("06-jar-after-the-first-sale"));

		// The third: the game is closed in the middle of it. Opened again, he is at the door and offers the same.
		S.AcceptLenny(false);
		S.PickUp(&FSeen::Stashed);
		S.OpenToLenny();
		S.HandOver(TEXT("Hand Lenny the bag of Plumber's Choice"));
		S.CheckHaggling(&FSeen::Stashed);
		S.Then(0.3f, [Seen]
		{
			if (const EconomySim::FOrder* Now = Order(Seen->Order))
			{
				Seen->Offer = Now->OfferPrice;
				Seen->Ask = Now->AskPrice;
				Seen->Middle = Now->MiddlePrice;
			}
			Seen->Bags = Scale().GetBagIds().Num();
		});
		S.Restart();
		S.Until(TEXT("Lenny to be back"), [] { return Visits().GetAtDoor() != nullptr; }, 1.f);
		S.Then(0.5f, [T, Seen]
		{
			Clock().SetRunning(false);
			const EconomySim::FOrder* Now = Order(Seen->Order);
			T->TestTrue(TEXT("the same order is at the door, as before the offer"), Now && Now->Status == EconomySim::EOrderStatus::AtDoor);
			T->TestEqual(TEXT("it is him"), Visits().GetAtDoor()->GetOrder(), Seen->Order);
			T->TestFalse(TEXT("no choice is up"), Haggles());
			// Loaded bags are numbered again from 1, in the order they were sealed. The stash jar's was the last.
			const TArray<int32> Ids = Scale().GetBagIds();
			T->TestEqual(TEXT("no bag is lost, and none is there twice"), Ids.Num(), Seen->Bags);
			Seen->Stashed = Ids.IsEmpty() ? 0 : Ids.Last();
			const ABaggie* Bag = BagBy(Seen->Stashed);
			T->TestTrue(TEXT("the bag is in the room"), Bag && Bag->GetLabel().Product.ToString() == TEXT("Plumber's Choice"));
			T->TestEqual(TEXT("the cash is as it was"), Cash(), Seen->Cash);
		});
		S.CheckJar(TEXT("loaded in the middle of a haggle"));
		S.PickUp(&FSeen::Stashed);
		S.OpenDoor();
		S.HandOver(TEXT("Hand Lenny the bag of Plumber's Choice"));
		S.CheckHaggling(&FSeen::Stashed);
		S.Then(0.3f, [T, Seen]
		{
			if (const EconomySim::FOrder* Now = Order(Seen->Order))
			{
				T->TestEqual(TEXT("the same offer"), static_cast<int64>(Now->OfferPrice), Seen->Offer);
				T->TestEqual(TEXT("for the same price"), static_cast<int64>(Now->AskPrice), Seen->Ask);
				T->TestEqual(TEXT("and the same middle"), static_cast<int64>(Now->MiddlePrice), Seen->Middle);
			}
		});
		// They finish what they are saying first.
		S.Until(TEXT("Lenny's words about the price"), [] { return Visits().GetLastLine().ToString().StartsWith(TEXT("Lenny_Haggle")); });
		S.Then(0.2f, [] { Shot(TEXT("07-haggle-after-loading")); });
		S.Then(1.f, [] {});
		S.Press(EKeys::Two);
		S.Then(0.5f, [T, Seen]
		{
			T->TestFalse(TEXT("the choice is gone"), Haggles());
			T->TestEqual(TEXT("he paid the middle, once"), Cash(), Seen->Cash + Seen->Middle);
			T->TestNull(TEXT("and has the bag"), BagBy(Seen->Stashed));
			T->TestNull(TEXT("the hand is empty"), Player()->GetHolding());
			T->TestTrue(TEXT("the jar rose"), First<ACashJar>()->GetFill()->GetRelativeScale3D().Z > Seen->Fill);
			Seen->Cash = Cash();
		});
		S.CheckJar(TEXT("after the last sale"));
		S.WaitUntilHeLeft();
		S.ShutTheDoor();

		// Once more: the sale is there once, and the jar shows it.
		S.Restart();
		S.Then(2.f, [T, Seen]
		{
			T->TestEqual(TEXT("the cash is the same after loading"), Cash(), Seen->Cash);
			T->TestEqual(TEXT("the sold bag stays sold"), Scale().GetBagIds().Num(), Seen->Bags - 1);
			T->TestNull(TEXT("and his order over"), Order(Seen->Order));
		});
		S.CheckJar(TEXT("after loading"));
		S.ShootJar(TEXT("08-jar-after-loading"));
		S.Then(0.5f, [T] { T->TestTrue(TEXT("tidied up"), TestSave::Delete(*T, Player())); });
		return MoveTemp(S.Steps);
	}
}

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FSeedToJarSteps, FAutomationTestBase*, Test, TSharedRef<TArray<SeedToJar::FStep>>, Steps);

bool FSeedToJarSteps::Update()
{
	if (Steps->IsEmpty())
	{
		return true;
	}
	const double Waited = FPlatformTime::Seconds() - StartTime;
	const SeedToJar::FStep& Step = (*Steps)[0];
	if (Waited < Step.Wait)
	{
		return false;
	}
	// The room goes and comes back when the test starts the game again.
	const bool bReady = SeedToJar::Ready();
	if (bReady && !TestSave::IsTheTests(*Test, SeedToJar::Player()))
	{
		return true; // asked before every step: the test ends before it touches somebody's own run
	}
	if (!bReady || !Step.Run())
	{
		if (Waited < 120.0)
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSeedToJarPlayTest, "FeloniousActivity.SeedToJar",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FSeedToJarPlayTest::RunTest(const FString&)
{
	ADD_LATENT_AUTOMATION_COMMAND(FSeedToJarSteps(this, MakeShared<TArray<SeedToJar::FStep>>(SeedToJar::Script(this))));
	return true;
}

#endif
