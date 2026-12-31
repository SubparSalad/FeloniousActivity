// Weighs and bags the way a player would, with their keys: the stash jar is carried to the table, an exact bag, a light
// one and a heavy one are made of it, one is picked up, a plant is cut, trimmed and bagged, and the game starts again.
// Run it in the game, without a window, in a game of its own (from the repository):
//   ~/UnrealEngine/5.9/Engine/Binaries/Linux/UnrealEditor-Cmd $PWD/FeloniousActivity.uproject /Game/FeloniousActivity/Maps/L_Studio -game -RenderOffscreen -nosound -unattended -ExecCmds="Automation RunTests FeloniousActivity.WeighPlay;Quit"
// Add -StudioShots to save pictures in Saved/Screenshots/Weigh.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Audio/RoomSoundsComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Crafting/WeighingComponent.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Growing/PlantGrowthComponent.h"
#include "Growing/ProductBatchComponent.h"
#include "InputKeyEventArgs.h"
#include "Interact/PottedPlant.h"
#include "Interact/TrimTray.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "Player/FeloniousCharacter.h"
#include "Products/Baggie.h"
#include "Products/PocketScale.h"
#include "Products/ScaleUserComponent.h"
#include "Products/StashJar.h"
#include "Saving/SaveGameSubsystem.h"
#include "TestSave.h"
#include "UI/PlayerSettings.h"
#include "UnrealClient.h"

namespace WeighPlay
{
	const FVector ScaleAt(50.f, 55.f, 76.f);
	const FVector JarInCloset(265.f, 225.f, 34.f);
	const FVector JarSpot(38.f, 66.f, 75.f); // on the table, between the tray and the scale
	const FVector PotAt(265.f, 175.f, 12.f);
	const FVector TrayAt(10.f, 45.f, 76.f);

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

	/** What is truly on the tray, which only the server knows. */
	float TrayGrams() { return First<ATrimTray>()->GetBatch()->GetTrueGrams(); }

	UWeighingComponent& Scale() { return *First<APocketScale>()->GetWeighing(); }
	float Reading() { return Scale().GetView().ReadingGrams; }
	FString Prompt() { return Player()->CurrentPrompt().ToString(); }
	FString WhyNot() { return Player()->CurrentWhyNot().ToString(); }

	TArray<ABaggie*> Bags()
	{
		TArray<ABaggie*> Found;
		for (TActorIterator<ABaggie> It(World()); It; ++It)
		{
			Found.Add(*It);
		}
		return Found;
	}

	/** True once the room is in, with its scale, its jar and somebody to play. */
	bool Ready()
	{
		return Player() && First<APocketScale>() && First<AStashJar>() && First<ATrimTray>() && First<APottedPlant>()
			&& First<APocketScale>()->HasActorBegunPlay() && First<AStashJar>()->HasActorBegunPlay();
	}

	void Key(const FKey& Which, EInputEvent Event, float Amount = 1.f)
	{
		Controller()->InputKey(FInputKeyEventArgs::CreateSimulated(Which, Event, Event == IE_Released ? 0.f : Amount));
	}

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
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Screenshots/Weigh") / FString(Name) + TEXT(".png"), true, false);
		}
	}

	struct FStep
	{
		float Wait = 0.f;
		TFunction<bool()> Run; // run again until it says true
		FString What;
	};

	struct FScript
	{
		TArray<FStep> Steps;

		void Then(float Wait, TFunction<void()> Run)
		{
			Steps.Add({ Wait, [Once = MoveTemp(Run)] { Once(); return true; }, TEXT("a step") });
		}

		void Until(float Wait, const FString& What, TFunction<bool()> Done)
		{
			Steps.Add({ Wait, MoveTemp(Done), What });
		}

		void Press(const FKey& Which, float Held = 0.1f)
		{
			Then(0.25f, [Which] { Key(Which, IE_Pressed); });
			Then(Held, [Which] { Key(Which, IE_Released); });
		}

		/** Clicks buds on and off the pan until the scale says this much, turning the wheel for finer grabs near the end. */
		void WeighTo(float Grams)
		{
			const TSharedRef<bool> bDown = MakeShared<bool>(false);
			const TSharedRef<FKey> Button = MakeShared<FKey>(EKeys::LeftMouseButton);
			Until(0.3f, FString::Printf(TEXT("the scale to say %.1f"), Grams), [Grams, bDown, Button]
			{
				// Down one frame and up another, as a finger is.
				if (*bDown)
				{
					Key(*Button, IE_Released);
					*bDown = false;
					return false;
				}
				const float ToGo = Grams - Reading();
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
				*Button = ToGo > 0.f ? EKeys::LeftMouseButton : EKeys::RightMouseButton;
				Key(*Button, IE_Pressed);
				*bDown = true;
				return false;
			});
		}
	};
}

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FWeighSteps, FAutomationTestBase*, Test, TSharedRef<TArray<WeighPlay::FStep>>, Steps);

bool FWeighSteps::Update()
{
	if (Steps->IsEmpty())
	{
		return true;
	}
	const double Waited = FPlatformTime::Seconds() - StartTime;
	const WeighPlay::FStep& Step = (*Steps)[0];
	if (Waited < Step.Wait)
	{
		return false;
	}
	// The room goes and comes back when the test starts the game again.
	const bool bReady = WeighPlay::Ready();
	if (bReady && !TestSave::IsTheTests(*Test, WeighPlay::Player()))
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWeighPlayTest, "FeloniousActivity.WeighPlay",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FWeighPlayTest::RunTest(const FString&)
{
	using WeighPlay::Bags;
	using WeighPlay::Controller;
	using WeighPlay::First;
	using WeighPlay::FScript;
	using WeighPlay::FStep;
	using WeighPlay::JarInCloset;
	using WeighPlay::JarSpot;
	using WeighPlay::Key;
	using WeighPlay::Player;
	using WeighPlay::PotAt;
	using WeighPlay::Prompt;
	using WeighPlay::Reading;
	using WeighPlay::Scale;
	using WeighPlay::ScaleAt;
	using WeighPlay::Shot;
	using WeighPlay::Stand;
	using WeighPlay::TrayAt;
	using WeighPlay::TrayGrams;
	using WeighPlay::WhyNot;
	using WeighPlay::World;
	FScript Script;
	const auto Then = [&Script](float Wait, TFunction<void()> Run) { Script.Then(Wait, MoveTemp(Run)); };
	const auto Use = [&Script] { Script.Press(EKeys::E); };
	// Opens the level afresh, as the game does when it starts. The step after it waits for the new room.
	const auto Restart = [&Script]
	{
		const TSharedRef<TWeakObjectPtr<UWorld>> Old = MakeShared<TWeakObjectPtr<UWorld>>();
		Script.Then(0.5f, [Old]
		{
			*Old = World();
			UGameplayStatics::OpenLevel(World(), TEXT("/Game/FeloniousActivity/Maps/L_Studio"));
		});
		Script.Until(1.f, TEXT("the room to open again"), [Old] { return World() != Old->Get(); });
	};
	const auto Verdict = [](int32 Which) { return Scale().FindBag(Scale().GetBagIds()[Which])->Bag; };
	// Seals what is on the pan and checks the bag that came of it.
	const auto Seal = [this, &Script, Then, Verdict](int32 Count, CraftSim::EBagVerdict Expected, const TCHAR* Kind)
	{
		Script.Press(EKeys::F, UScaleUserComponent::SealSeconds + 0.3f);
		Then(0.5f, [this, Count, Expected, Kind, Verdict]
		{
			if (!TestEqual(FString::Printf(TEXT("bags after the %s one"), Kind), Scale().GetBagIds().Num(), Count))
			{
				return;
			}
			const CraftSim::FBag Bag = Verdict(Count - 1);
			AddInfo(FString::Printf(TEXT("%s: truly %.2f g, the scale said %.1f"), Kind, Bag.TrueGrams, Bag.ShownGrams));
			TestTrue(FString::Printf(TEXT("the server knows it is %s"), Kind), Bag.Verdict == Expected);
			TestEqual(TEXT("and it lies on the table"), Bags().Num(), Count);
			TestEqual(TEXT("the pan is empty again"), Reading(), 0.f);
			TestEqual(TEXT("a baggie each"), Scale().GetView().BaggiesLeft, 100 - Count);
		});
	};

	// A new run.
	Script.Until(2.f, TEXT("the last test's save to be deleted"), [this] { return TestSave::Delete(*this, Player()); });
	Restart();

	// With no buds on the table the scale has nothing to do, and says so.
	Then(3.f, [] { Stand(50.f, 125.f, ScaleAt); });
	Then(1.f, [this]
	{
		TestEqual(TEXT("the scale's prompt"), Prompt(), FString(TEXT("Weigh and bag")));
		TestEqual(TEXT("and why not"), WhyNot(), FString(TEXT("Nothing to weigh yet")));
		Shot(TEXT("01-nothing-to-weigh"));
	});
	Use();
	Then(0.5f, [this] { TestNull(TEXT("E does nothing there"), First<APocketScale>()->GetUser()); });

	// The stash jar, from the closet to the table.
	// From far enough back to see under the closet's shelf.
	Then(0.3f, [] { Stand(150.f, 140.f, JarInCloset); });
	Then(1.f, [this]
	{
		TestEqual(TEXT("the jar's prompt"), Prompt(), FString(TEXT("Pick up the stash jar")));
		TestEqual(TEXT("it starts with 8 g"), First<AStashJar>()->GetBatch()->GetView().WeightGrams, 8.f, 0.05f);
		Shot(TEXT("02-stash-jar"));
	});
	Use();
	Then(0.8f, [this]
	{
		TestTrue(TEXT("it is in hand"), Player()->GetHolding() == First<AStashJar>());
		Stand(50.f, 125.f, ScaleAt);
	});
	Then(0.8f, [this]
	{
		TestEqual(TEXT("with full hands the scale says so"), WhyNot(), FString(TEXT("Put down the stash jar first")));
		Shot(TEXT("03-jar-in-hand"));
	});
	Then(1.f, [] { Stand(50.f, 125.f, JarSpot); });
	Use();
	Then(0.8f, [this]
	{
		TestNull(TEXT("the jar is on the table"), Player()->GetHolding());
		Stand(50.f, 125.f, ScaleAt);
	});
	Then(0.5f, [this] { TestTrue(TEXT("now there is something to weigh"), WhyNot().IsEmpty()); });

	// Three bags.
	Use();
	Then(1.2f, [this]
	{
		TestTrue(TEXT("the player is at the scale"), First<APocketScale>()->GetUser() == Player() && Player()->GetScaleUser()->GetScale());
		TestTrue(TEXT("and sees it from close by"), FVector::Dist(Controller()->PlayerCameraManager->GetCameraLocation(), ScaleAt) < 100.0);
		Shot(TEXT("04-at-the-scale"));
	});
	const TSharedRef<FVector> Was = MakeShared<FVector>();
	Then(0.1f, [Was] { *Was = Player()->GetActorLocation(); Key(EKeys::W, IE_Pressed); });
	Then(0.5f, [this, Was]
	{
		Key(EKeys::W, IE_Released);
		TestTrue(TEXT("nobody walks while weighing"), Player()->GetActorLocation().Equals(*Was, 1.0));
	});
	Script.Press(EKeys::F, UScaleUserComponent::SealSeconds + 0.3f);
	Then(0.3f, [this] { TestEqual(TEXT("an empty pan seals nothing"), Scale().GetBagIds().Num(), 0); });
	Script.Press(EKeys::Two);
	Script.WeighTo(3.5f);
	Then(0.6f, [] { Shot(TEXT("05-three-and-a-half")); });
	Then(1.5f, [] {}); // saving a picture can hold a frame up for longer than F is meant to be held
	Script.Press(EKeys::F, 0.2f);
	Then(0.3f, [this] { TestEqual(TEXT("letting go of F early seals nothing"), Scale().GetBagIds().Num(), 0); });
	Seal(1, CraftSim::EBagVerdict::Exact, TEXT("exact"));
	Script.WeighTo(3.3f);
	Seal(2, CraftSim::EBagVerdict::Light, TEXT("light"));
	Script.Press(EKeys::One);
	const TSharedRef<bool> bDown = MakeShared<bool>(false);
	Script.Until(0.3f, TEXT("the jar to be empty"), [bDown]
	{
		// The rest of the jar, a little over a gram. Down one frame and up another, or it's all one press.
		*bDown = !*bDown && !Scale().GetView().bNothingLeft;
		Key(EKeys::LeftMouseButton, *bDown ? IE_Pressed : IE_Released);
		return Scale().GetView().bNothingLeft;
	});
	Then(0.5f, [this]
	{
		TestTrue(TEXT("nothing left to add"), Scale().WhyNotAdd(First<AStashJar>()->GetBatch()) == EScaleAnswer::NothingLeft);
		Shot(TEXT("06-nothing-left"));
	});
	Seal(3, CraftSim::EBagVerdict::Heavy, TEXT("heavy"));
	Then(0.3f, [this, Verdict]
	{
		TestFalse(TEXT("the jar is empty"), First<AStashJar>()->GetBatch()->HasProduct());
		TestEqual(TEXT("and every gram of it is in a bag"), Verdict(0).TrueGrams + Verdict(1).TrueGrams + Verdict(2).TrueGrams, 8.f, 0.01f);
		for (const ABaggie* Bag : Bags())
		{
			TestEqual(TEXT("the label names the buds"), Bag->GetLabel().Product.ToString(), FString(TEXT("Plumber's Choice")));
		}
		Shot(TEXT("07-three-bags"));
	});
	Script.Press(EKeys::Escape);
	Then(1.f, [this]
	{
		TestNull(TEXT("Esc steps away"), Player()->GetScaleUser()->GetScale());
		TestNull(TEXT("and frees the scale"), First<APocketScale>()->GetUser());
		TestTrue(TEXT("the view is the player's own again"), Controller()->GetViewTarget() == Player());
		Stand(70.f, 125.f, Bags()[0]->GetActorLocation() + FVector(0.f, 0.f, 0.5f));
	});

	// A bag in hand.
	Then(0.8f, [this]
	{
		TestEqual(TEXT("the bag's prompt"), Prompt(), FString(TEXT("Pick up the bag of Plumber's Choice")));
		Shot(TEXT("08-bags-on-the-table"));
	});
	Use();
	Then(0.8f, [this]
	{
		TestTrue(TEXT("a bag can be carried"), Cast<ABaggie>(Player()->GetHolding()) != nullptr);
		Stand(100.f, 125.f, FVector(100.f, 250.f, 120.f));
	});
	Then(0.5f, [] { Shot(TEXT("09-bag-in-hand")); });
	Then(1.f, [] { Stand(100.f, 125.f, FVector(100.f, 170.f, 0.f)); });
	Use();
	Then(0.8f, [this] { TestNull(TEXT("and put down"), Player()->GetHolding()); });

	// The player's own harvest: sown, grown by the debug room, cut, trimmed and bagged under its strain's name.
	Then(0.3f, [] { Stand(170.f, 175.f, PotAt); });
	Use();
	Then(0.5f, [] {});
	Use();
	Then(0.5f, [] { GEngine->Exec(World(), TEXT("fa.Grow")); });
	Then(1.f, [this]
	{
		TestTrue(TEXT("a ripe plant"), First<APottedPlant>()->GetGrowth()->CanHarvest());
	});
	Use();
	Then(1.f, [this]
	{
		TestTrue(TEXT("cut onto the tray"), First<ATrimTray>()->GetBatch()->HasProduct());
		Stand(50.f, 125.f, ScaleAt);
	});
	Then(0.5f, [this] { TestEqual(TEXT("untrimmed buds can't be weighed"), WhyNot(), FString(TEXT("Nothing to weigh yet"))); });
	Then(0.3f, [] { Stand(10.f, 125.f, TrayAt); });
	for (int32 i = 0; i < ATrimTray::Snips; ++i)
	{
		Use();
	}
	const TSharedRef<float> Harvest = MakeShared<float>(0.f);
	Then(0.5f, [this, Harvest]
	{
		*Harvest = TrayGrams();
		TestTrue(TEXT("trimmed"), First<ATrimTray>()->GetSnipsLeft() == 0 && *Harvest > 3.5f);
		Stand(50.f, 125.f, ScaleAt);
	});
	Then(0.5f, [] {});
	Use();
	Then(1.f, [] {});
	Script.Press(EKeys::Two);
	Script.WeighTo(3.5f);
	Then(0.6f, [] { Shot(TEXT("10-own-harvest")); });
	// "Press on and off": the first press asks, and the second one within three seconds seals.
	Then(0.1f, [] { UPlayerSettings::Get(Player())->Change(TEXT("HoldToUse"), TEXT("Toggle")); });
	Script.Press(EKeys::F);
	Then(0.3f, [this]
	{
		TestEqual(TEXT("one press seals nothing with Press on and off"), Scale().GetBagIds().Num(), 3);
		TestTrue(TEXT("and the key asks for a second"), Player()->GetScaleUser()->IsSealArmed());
		Shot(TEXT("10b-again-to-seal"));
	});
	Then(3.f, [this] { TestFalse(TEXT("three seconds later it no longer asks"), Player()->GetScaleUser()->IsSealArmed()); });
	Script.Press(EKeys::F);
	Seal(4, CraftSim::EBagVerdict::Exact, TEXT("exact"));
	Then(0.1f, [] { UPlayerSettings::Get(Player())->Change(TEXT("HoldToUse"), TEXT("Hold")); });
	Then(0.3f, [this, Harvest, Verdict]
	{
		TestEqual(TEXT("the tray lost what the bag holds"), TrayGrams() + Verdict(3).TrueGrams, *Harvest, 0.01f);
		const ABaggie* Newest = nullptr;
		for (const ABaggie* Bag : Bags())
		{
			Newest = !Newest || Bag->GetBagId() > Newest->GetBagId() ? Bag : Newest;
		}
		TestEqual(TEXT("its label has the strain's name"), Newest->GetLabel().Product.ToString(), FString(TEXT("Northern Lights Auto")));
		*Harvest = TrayGrams();
	});
	Script.Press(EKeys::E);
	Then(1.f, [this] { TestNull(TEXT("E steps away too"), First<APocketScale>()->GetUser()); });

	// Everything the hands did since the last start was heard.
	Then(0.3f, [this]
	{
		const URoomSoundsComponent* Sounds = URoomSoundsComponent::Find(World());
		if (TestNotNull(TEXT("the room has its sounds"), Sounds))
		{
			for (const TCHAR* Row : { TEXT("SeedPat"), TEXT("Stem_Snap"), TEXT("Snip"), TEXT("Scale_Tap"), TEXT("ScaleBeep"), TEXT("BagSeal") })
			{
				TestTrue(FString::Printf(TEXT("%s was heard"), Row), Sounds->TimesHeard(Row) > 0);
			}
			TestEqual(TEXT("every snip but the first cut is heard once"), Sounds->TimesHeard(TEXT("Snip")), static_cast<int32>(ATrimTray::Snips));
		}
	});

	// The game is started again.
	Restart();
	Then(2.f, [this, Harvest, Verdict]
	{
		TestEqual(TEXT("four bags are back"), Bags().Num(), 4);
		TestEqual(TEXT("with their weights"), Scale().GetBagIds().Num(), 4);
		TestTrue(TEXT("the light one is still light"), Verdict(1).Verdict == CraftSim::EBagVerdict::Light);
		TestEqual(TEXT("so is the count of baggies"), Scale().GetView().BaggiesLeft, 96);
		TestFalse(TEXT("the stash jar isn't filled again"), First<AStashJar>()->GetBatch()->HasProduct());
		TestEqual(TEXT("the tray is as it was"), TrayGrams(), *Harvest, 0.01f);
		TestEqual(TEXT("and still trimmed"), First<ATrimTray>()->GetSnipsLeft(), 0);
		Stand(50.f, 125.f, ScaleAt);
	});
	Then(1.f, [this]
	{
		TestTrue(TEXT("the harvest can be weighed on"), WhyNot().IsEmpty());
		Shot(TEXT("11-after-a-restart"));
	});
	Then(1.f, [this] { TestTrue(TEXT("tidied up"), TestSave::Delete(*this, Player())); });

	ADD_LATENT_AUTOMATION_COMMAND(FWeighSteps(this, MakeShared<TArray<FStep>>(MoveTemp(Script.Steps))));
	return true;
}

#endif
