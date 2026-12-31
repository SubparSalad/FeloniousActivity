// The two-player test with no windows: a second player joins, checks that the whole room came with them, and carries
// the watering can. The script then checks that the host's game showed the can in the same hands and places.
// Run it from the repository with `bash Tools/two-player-test.sh`, which starts both games.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Door/DoorVisitsComponent.h"
#include "Door/Visitor.h"
#include "Economy/EconomyComponent.h"
#include "Engine/Engine.h"
#include "Engine/LevelStreaming.h"
#include "EngineUtils.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "Growing/PlantGrowthComponent.h"
#include "Growing/ProductBatchComponent.h"
#include "InputKeyEventArgs.h"
#include "Interact/Holdable.h"
#include "Interact/LightToggle.h"
#include "Interact/PottedPlant.h"
#include "Interact/StudioDoor.h"
#include "Player/FeloniousCharacter.h"
#include "Products/Baggie.h"
#include "Products/PocketScale.h"
#include "Products/ScaleUserComponent.h"
#include "Products/StashJar.h"

namespace TwoPlayer
{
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

	AActor* Find(const FName Tag)
	{
		for (TActorIterator<AActor> It(Joined()); It; ++It)
		{
			if (It->Tags.Contains(Tag))
			{
				return *It;
			}
		}
		return nullptr;
	}

	AHoldable* Can() { return Cast<AHoldable>(Find(TEXT("WateringCan"))); }
	APottedPlant* Pot() { return Cast<APottedPlant>(Find(TEXT("Pot"))); }
	FString Prompt() { return Player()->CurrentPrompt().ToString(); }

	/** For the script, which looks for the same change in the host's log. */
	void LogCan() { UE_LOG(LogTemp, Display, TEXT("Guest sees %s"), *Can()->Describe()); }

	/** True once every level hung on the map is in and shown. */
	bool LevelsIn()
	{
		const TArray<ULevelStreaming*>& Levels = Joined()->GetStreamingLevels();
		return !Levels.IsEmpty() && !Levels.ContainsByPredicate([](const ULevelStreaming* Level) { return !Level->IsLevelVisible(); });
	}

	void Aim(const FVector& At)
	{
		Controller()->SetControlRotation((At - Player()->GetPawnViewLocation()).Rotation());
	}

	void Key(const FKey& Which, EInputEvent Event, float Amount = 1.f)
	{
		Controller()->InputKey(FInputKeyEventArgs::CreateSimulated(Which, Event, Event == IE_Released ? 0.f : Amount));
	}

	struct FStep
	{
		float Wait = 0.f; // seconds to wait before running it
		TFunction<bool()> Run; // run again every frame until it says true
		FString What; // what it waits for
	};

	/** Adds the steps of a test. */
	struct FScript
	{
		TArray<FStep> Steps;

		void Then(float Wait, TFunction<void()> Run)
		{
			Steps.Add({ Wait, [Once = MoveTemp(Run)] { Once(); return true; }, FString() });
		}

		void Until(const TCHAR* What, TFunction<bool()> Done)
		{
			Steps.Add({ 0.f, MoveTemp(Done), What });
		}

		/** Presses E and lets go. */
		void Use()
		{
			Then(0.5f, [] { Key(EKeys::E, IE_Pressed); });
			Then(0.1f, [] { Key(EKeys::E, IE_Released); });
		}

		/** Holds W, facing the spot, until the player is there. */
		void WalkTo(float X, float Y)
		{
			Then(0.1f, [] { Key(EKeys::W, IE_Pressed); });
			Until(TEXT("the second player to walk across the room"), [X, Y]
			{
				const FVector Spot(X, Y, Player()->GetPawnViewLocation().Z);
				if (FVector::Dist2D(Player()->GetActorLocation(), Spot) > 30.0)
				{
					Aim(Spot);
					return false;
				}
				Key(EKeys::W, IE_Released);
				return true;
			});
		}
	};

	/** The second player is refused the can once, then carries it, waters with it and puts it down. */
	void AddCarrying(FAutomationTestBase& Test, FScript& Script)
	{
		struct FSeen
		{
			FVector Home = FVector::ZeroVector;
			/** A spot on the can's body, from its pivot. */
			FVector Body = FVector::ZeroVector;
			FVector Shown = FVector::ZeroVector;
			float Wet = 0.f;
			bool bBackInHand = false;
		};
		const TSharedRef<FSeen> Seen = MakeShared<FSeen>();
		FAutomationTestBase* const T = &Test;

		// Refused: on this screen only, the can hangs in front of the player. The server knows it is on the table.
		Script.Then(0.5f, [Seen]
		{
			Seen->Home = Can()->GetActorLocation();
			Seen->Body = FVector(88.f, 40.f, 86.f) - Seen->Home;
			Aim(FVector(20.f, -50.f, 110.f));
		});
		Script.Then(0.5f, [Seen]
		{
			const FVector Ahead = Controller()->GetControlRotation().Vector();
			Can()->SetActorLocation(Player()->GetPawnViewLocation() + Ahead * 100.f - Seen->Body);
		});
		Script.Then(0.5f, [T]
		{
			T->TestEqual(TEXT("the can seems to be within reach"), Prompt(), FString(TEXT("Pick up the watering can")));
			// Pressed and looked at within one frame, before any answer can come in.
			Player()->UsePressed();
			T->TestTrue(TEXT("it is in the second player's hand at once"), Player()->GetHolding() == Can());
		});
		Script.Until(TEXT("the server to refuse the can"), [] { return Player()->GetHolding() == nullptr; });
		Script.Then(0.5f, [T, Seen]
		{
			T->TestNull(TEXT("the refused can is in nobody's hand"), Can()->GetAttachParentActor());
			T->TestTrue(TEXT("and back on the table"), Can()->GetActorLocation().Equals(Seen->Home, 1.0));
			T->TestEqual(TEXT("and the server changed nothing"), Can()->GetState().Change, 0);
		});

		// Picked up from the table.
		Script.WalkTo(88.f, -45.f);
		Script.Then(0.5f, [Seen] { Aim(Can()->GetActorLocation() + Seen->Body); });
		Script.Then(0.5f, [T]
		{
			T->TestEqual(TEXT("prompt on the can"), Prompt(), FString(TEXT("Pick up the watering can")));
			Player()->UsePressed();
			T->TestTrue(TEXT("the can is in hand before the server answers"), Player()->GetHolding() == Can());
			T->TestNull(TEXT("and the server has not answered yet"), Can()->GetState().Holder.Get());
		});
		Script.Until(TEXT("the server to hand over the can"), [] { return Can()->GetState().Change == 1; });
		Script.Then(0.5f, [T]
		{
			T->TestTrue(TEXT("the server says the second player holds it"), Can()->GetState().Holder.Get() == Player());
			T->TestTrue(TEXT("it is still in hand"), Player()->GetHolding() == Can() && Can()->GetAttachParentActor() == Player());
			LogCan();
		});

		// The pot: soil, seed, water.
		Script.WalkTo(175.f, -10.f);
		Script.WalkTo(165.f, 150.f);
		Script.Then(0.5f, [] { Aim(FVector(265.f, 175.f, 12.f)); });
		Script.Until(TEXT("the pot to ask for soil"), [] { return Prompt().Contains(TEXT("Fill the pot")); });
		Script.Use();
		Script.Until(TEXT("the pot to ask for a seed"), [] { return Prompt().Contains(TEXT("Sow ")); });
		Script.Use();
		Script.Until(TEXT("the plant to ask for water"), [] { return Prompt().Contains(TEXT("Water the plant")); });
		Script.Then(0.5f, [T, Seen]
		{
			T->TestFalse(TEXT("the pot is content with the can in hand"), Prompt().Contains(TEXT("watering can")));
			Seen->Wet = Pot()->GetGrowth()->GetLook().WaterLevel;
		});
		Script.Use();
		Script.Until(TEXT("the second player's water to reach the plant"), [Seen]
		{
			return Pot()->GetGrowth()->GetLook().WaterLevel > Seen->Wet + 0.1f;
		});

		// Put down on the floor.
		const FVector Floor(100.f, 140.f, 0.f);
		Script.Then(0.5f, [Floor] { Aim(Floor); });
		Script.Then(0.5f, [T, Seen, Floor]
		{
			T->TestEqual(TEXT("prompt on the floor"), Prompt(), FString(TEXT("Put down the watering can")));
			Player()->UsePressed();
			T->TestNull(TEXT("the can is down before the server answers"), Player()->GetHolding());
			T->TestTrue(TEXT("and the server has not answered yet"), Can()->GetState().Holder.Get() == Player());
			Seen->Shown = Can()->GetActorLocation();
			T->TestTrue(TEXT("it stands where the player looked"), FVector::Dist2D(Seen->Shown, Floor) < 10.0);
		});
		Script.Until(TEXT("the server to put the can down"), [] { return Can()->GetState().Change == 2; });
		Script.Then(0.5f, [T, Seen]
		{
			T->TestNull(TEXT("the server says nobody holds it"), Can()->GetState().Holder.Get());
			T->TestTrue(TEXT("it stands where it was shown"), Can()->GetActorLocation().Equals(Seen->Shown, 2.0));
			LogCan();
		});

		// Up and straight down again on a slow connection: the answer to the first must not undo the second.
		Script.Then(0.1f, [Seen]
		{
			Aim(Can()->GetActorLocation() + Seen->Body);
			GEngine->Exec(Joined(), TEXT("NetEmulation.PktLag 600"));
		});
		Script.Then(1.5f, [T]
		{
			Player()->UsePressed();
			T->TestTrue(TEXT("up again"), Player()->GetHolding() == Can());
		});
		Script.Then(0.3f, [T]
		{
			T->TestEqual(TEXT("the server's answer to the pick-up is still on its way"), Can()->GetState().Change, 2);
			Player()->UsePressed();
			T->TestNull(TEXT("and down again"), Player()->GetHolding());
		});
		Script.Until(TEXT("the server to answer both"), [Seen]
		{
			Seen->bBackInHand |= Player()->GetHolding() != nullptr;
			return Can()->GetState().Change == 4;
		});
		Script.Then(0.f, [T, Seen]
		{
			T->TestFalse(TEXT("the can never jumped back into the hand"), Seen->bBackInHand);
			GEngine->Exec(Joined(), TEXT("NetEmulation.PktLag 0"));
		});
		Script.Then(1.5f, [T]
		{
			T->TestNull(TEXT("nobody holds the can at the end"), Can()->GetAttachParentActor());
			T->TestEqual(TEXT("and the server made four changes"), Can()->GetState().Change, 4);
			LogCan();
		});
	}

	/** The second player carries the stash jar to the table, weighs an eighth, seals it and picks the bag up. */
	void AddWeighing(FAutomationTestBase& Test, FScript& Script)
	{
		FAutomationTestBase* const T = &Test;
		const auto Scale = [] { return Cast<APocketScale>(Find(TEXT("Scale"))); };
		const auto Jar = [] { return Cast<AStashJar>(Find(TEXT("StashJar"))); };
		const auto Bag = [] { TActorIterator<ABaggie> It(Joined()); return It ? *It : nullptr; };
		const FVector ScaleAt(50.f, 55.f, 76.f);

		// From far enough back to see under the closet's shelf.
		Script.WalkTo(150.f, 140.f);
		Script.Then(0.5f, [T, Scale, Jar]
		{
			T->TestNotNull(TEXT("the second player has the scale"), Scale());
			T->TestNotNull(TEXT("and the stash jar"), Jar());
			Aim(FVector(265.f, 225.f, 34.f));
		});
		Script.Until(TEXT("the stash jar to be in reach"), [] { return Prompt() == TEXT("Pick up the stash jar"); });
		Script.Use();
		Script.Until(TEXT("the server to hand over the jar"), [Jar] { return Jar()->GetState().Holder.Get() == Player(); });
		Script.WalkTo(50.f, 125.f);
		Script.Then(0.5f, [] { Aim(FVector(38.f, 66.f, 75.f)); });
		Script.Use();
		Script.Until(TEXT("the jar to stand on the table"), [Jar] { return Jar()->GetState().Change == 2; });
		Script.Then(0.5f, [ScaleAt] { Aim(ScaleAt); });
		Script.Until(TEXT("the scale to have something to weigh"), []
		{
			return Prompt() == TEXT("Weigh and bag") && Player()->CurrentWhyNot().IsEmpty();
		});
		Script.Use();
		Script.Until(TEXT("the server to give the second player the scale"), [Scale]
		{
			return Scale()->GetUser() == Player() && Player()->GetScaleUser()->GetScale() == Scale();
		});
		Script.Then(0.3f, [] { Key(EKeys::Two, IE_Pressed); });
		Script.Then(0.1f, [] { Key(EKeys::Two, IE_Released); });
		const TSharedRef<double> Pressed = MakeShared<double>(0.0);
		Script.Until(TEXT("the scale to say 3.5"), [Scale, Pressed]
		{
			// One press, then time for the answer to come back.
			const double Since = FPlatformTime::Seconds() - *Pressed;
			if (Since < 0.3)
			{
				Key(EKeys::LeftMouseButton, IE_Released);
				Key(EKeys::RightMouseButton, IE_Released);
				return false;
			}
			const float ToGo = 3.5f - Scale()->GetWeighing()->GetView().ReadingGrams;
			if (FMath::Abs(ToGo) < 0.01f)
			{
				return true;
			}
			const EScaleGrab Wanted = ToGo > 1.5f ? EScaleGrab::Handful : ToGo > 0.45f ? EScaleGrab::Pinch : EScaleGrab::Crumb;
			const EScaleGrab Now = Player()->GetScaleUser()->GetGrab();
			if (Now != Wanted)
			{
				Key(EKeys::MouseWheelAxis, IE_Axis, Now > Wanted ? 1.f : -1.f);
				return false;
			}
			Key(ToGo > 0.f ? EKeys::LeftMouseButton : EKeys::RightMouseButton, IE_Pressed);
			*Pressed = FPlatformTime::Seconds();
			return false;
		});
		Script.Then(0.3f, [] { Key(EKeys::F, IE_Pressed); });
		Script.Then(UScaleUserComponent::SealSeconds + 0.3f, [] { Key(EKeys::F, IE_Released); });
		Script.Until(TEXT("the sealed bag to reach the second player"), [Bag] { return Bag() && !Bag()->GetLabel().Product.IsEmpty(); });
		Script.Then(0.5f, [T, Scale, Bag]
		{
			T->TestEqual(TEXT("its label names the buds"), Bag()->GetLabel().Product.ToString(), FString(TEXT("Plumber's Choice")));
			T->TestEqual(TEXT("one baggie is gone"), Scale()->GetWeighing()->GetView().BaggiesLeft, 99);
			T->TestEqual(TEXT("the pan is empty"), Scale()->GetWeighing()->GetView().ReadingGrams, 0.f);
			T->TestTrue(TEXT("what the bag truly weighs never leaves the server"), Scale()->GetWeighing()->GetBagIds().IsEmpty() && Bag()->GetBagId() == 0);
		});
		Script.Use();
		Script.Until(TEXT("the server to free the scale"), [Scale] { return !Scale()->GetUser() && !Player()->GetScaleUser()->GetScale(); });
		Script.Then(0.8f, [T, Bag]
		{
			T->TestTrue(TEXT("the second player looks through their own eyes again"), Controller()->GetViewTarget() == Player());
			Aim(Bag()->GetActorLocation() + FVector(0.f, 0.f, 0.5f));
		});
		Script.Until(TEXT("the bag to be in reach"), [] { return Prompt() == TEXT("Pick up the bag of Plumber's Choice"); });
		Script.Use();
		Script.Until(TEXT("the server to hand over the bag"), [Bag] { return Bag()->GetState().Holder.Get() == Player(); });
	}

	AVisitor* Visitor() { TActorIterator<AVisitor> It(Joined()); return It ? *It : nullptr; }
	UDoorVisitsComponent* Visits() { return Find(TEXT("FrontDoor"))->FindComponentByClass<UDoorVisitsComponent>(); }

	/** Kai, who the host's script has let come, buys the bag from the second player. */
	void AddSelling(FAutomationTestBase& Test, FScript& Script)
	{
		FAutomationTestBase* const T = &Test;
		const FVector GapAt(-152.f, -246.f, 110.f);
		const auto Cash = [] { return Joined()->GetGameState()->FindComponentByClass<UEconomyComponent>()->GetView().CashUSD; };
		const TSharedRef<float> Before = MakeShared<float>(0.f);
		Script.Then(0.1f, [T]
		{
			if (T->TestNotNull(TEXT("the second player sees somebody at the door"), Visitor()))
			{
				T->TestEqual(TEXT("it is Kai"), Visitor()->GetPerson(), FName(TEXT("Kai")));
				T->TestTrue(TEXT("he stands outside the door"), FVector::Dist2D(Visitor()->GetActorLocation(), FVector(-205.f, -330.f, 0.f)) < 5.0);
			}
			T->TestTrue(TEXT("what he said when the door opened was heard here too"), Visits()->GetLastLine().ToString().StartsWith(TEXT("Kai_")));
		});
		Script.WalkTo(20.f, 120.f);
		Script.WalkTo(-60.f, -60.f);
		Script.WalkTo(-150.f, -140.f);
		Script.Then(0.5f, [GapAt, Cash, Before]
		{
			*Before = Cash();
			Aim(GapAt);
		});
		Script.Until(TEXT("the prompt to hand Kai the bag"), [] { return Prompt() == TEXT("Hand Kai the bag of Plumber's Choice"); });
		Script.Use();
		Script.Until(TEXT("the bag to be gone from the second player's hand"), [] { return !Player()->GetHolding() && !TActorIterator<ABaggie>(Joined()); });
		Script.Until(TEXT("the cash to reach the second player's game"), [Cash, Before] { return Cash() > *Before + 1.f; });
		Script.Until(TEXT("Kai to leave"), [] { return !Visitor(); });
	}
}

/** Runs the steps in turn, each after its wait, once the game has joined and has its levels. */
class FTwoPlayerSteps : public IAutomationLatentCommand
{
public:
	FTwoPlayerSteps(FAutomationTestBase* InTest, TArray<TwoPlayer::FStep> InSteps)
		: Test(InTest), Steps(MoveTemp(InSteps))
	{
	}

	virtual bool Update() override
	{
		if (!TwoPlayer::Player() || !TwoPlayer::LevelsIn() || !TwoPlayer::Can() || !TwoPlayer::Pot())
		{
			if (FPlatformTime::Seconds() - StartTime < 180.0)
			{
				return false;
			}
			Test->AddError(TEXT("the second player never got into the room with its pot and watering can"));
			return true;
		}
		if (Waited == 0.0)
		{
			Waited = FPlatformTime::Seconds();
		}
		const TwoPlayer::FStep& Step = Steps[Next];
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
	TArray<TwoPlayer::FStep> Steps;
	int32 Next = 0;
	double Waited = 0.0;
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTwoPlayerTest, "FeloniousActivity.TwoPlayer.Join",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FTwoPlayerTest::RunTest(const FString&)
{
	TwoPlayer::FScript Script;

	Script.Then(3.f, [this]
	{
		// One thing from each of the room's levels, and the street.
		for (const TCHAR* Name : { TEXT("Floor"), TEXT("Pot"), TEXT("Table"), TEXT("FrontDoor"), TEXT("Mattress"),
				TEXT("WallClock"), TEXT("Phone"), TEXT("WateringCan") })
		{
			TestNotNull(FString::Printf(TEXT("the second player has %s"), Name), TwoPlayer::Find(Name));
		}
		const AActor* Start = nullptr;
		for (TActorIterator<APlayerStart> It(TwoPlayer::Joined()); It; ++It)
		{
			Start = It->PlayerStartTag == TEXT("Guest") ? *It : Start;
		}
		if (TestNotNull(TEXT("there is a start for the second player"), Start))
		{
			TestTrue(TEXT("the second player starts there"), FVector::Dist2D(TwoPlayer::Player()->GetActorLocation(), Start->GetActorLocation()) < 50.f);
		}
		TestTrue(TEXT("and stands on the floor"), TwoPlayer::Player()->GetActorLocation().Z > 50.f);
		TwoPlayer::Aim(FVector(-137.f, -249.f, 120.f)); // the light switch
	});
	Script.Use();
	Script.Then(2.f, [this]
	{
		const ALightToggle* Switch = Cast<ALightToggle>(TwoPlayer::Find(TEXT("LightSwitch")));
		TestTrue(TEXT("the second player turned the ceiling light off"), Switch && !Switch->IsOn());
		TwoPlayer::Aim(FVector(-180.f, -250.f, 95.f)); // the front door's handle
	});
	Script.Use();
	Script.Then(3.f, [this]
	{
		const AActor* Door = TwoPlayer::Find(TEXT("FrontDoor"));
		if (TestNotNull(TEXT("the front door"), Door))
		{
			TestEqual(TEXT("the second player opened the front door to the chain"), static_cast<float>(Door->GetActorRotation().Yaw), 8.f, 0.5f);
		}
	});

	TwoPlayer::AddCarrying(*this, Script);
	TwoPlayer::AddWeighing(*this, Script);
	TwoPlayer::AddSelling(*this, Script);

	ADD_LATENT_AUTOMATION_COMMAND(FTwoPlayerSteps(this, MoveTemp(Script.Steps)));
	return true;
}

#endif
