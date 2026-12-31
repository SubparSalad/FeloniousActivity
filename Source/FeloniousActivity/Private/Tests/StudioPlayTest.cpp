// Plays the studio the way a player would: stands somewhere, looks at a thing, presses a key, checks what happened.
// Run it in the game, without a window (from the repository):
//   ~/UnrealEngine/5.9/Engine/Binaries/Linux/UnrealEditor-Cmd $PWD/FeloniousActivity.uproject /Game/FeloniousActivity/Maps/L_Studio -game -RenderOffscreen -nosound -unattended -ExecCmds="Automation RunTests FeloniousActivity.Studio;Quit"
// Add -StudioShots to save a picture of each step in Saved/Screenshots.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Camera/PlayerCameraManager.h"
#include "Components/LightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Day/GameClockComponent.h"
#include "Engine/Engine.h"
#include "Engine/Light.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Growing/PlantGrowthComponent.h"
#include "InputKeyEventArgs.h"
#include "Interact/Holdable.h"
#include "Interact/LightToggle.h"
#include "Interact/PeepholeDoor.h"
#include "Interact/PottedPlant.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "Player/FeloniousCharacter.h"
#include "Saving/SaveGameSubsystem.h"
#include "TestSave.h"
#include "UnrealClient.h"
#include "World/WallClock.h"

namespace StudioPlay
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

	template <class T>
	T* Find(const FName Name)
	{
		for (TActorIterator<T> It(World()); It; ++It)
		{
			if (It->Tags.Contains(Name))
			{
				return *It;
			}
		}
		return nullptr;
	}

	void Key(const FKey& Which, EInputEvent Event)
	{
		Controller()->InputKey(FInputKeyEventArgs::CreateSimulated(Which, Event, Event == IE_Released ? 0.f : 1.f));
	}

	/** One click of the mouse wheel: 1 is up, -1 is down. */
	void Wheel(float Turn)
	{
		Controller()->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::MouseWheelAxis, IE_Axis, Turn, 1));
	}

	/** Puts the player's feet at X, Y and turns their eyes to the target. */
	void Stand(float X, float Y, const FVector& Target)
	{
		Player()->TeleportTo(FVector(X, Y, 90.f), FRotator::ZeroRotator);
		const FVector Eyes(X, Y, 90.f + Player()->BaseEyeHeight);
		Controller()->SetControlRotation((Target - Eyes).Rotation());
	}

	void Shot(const FString& Name)
	{
		if (FParse::Param(FCommandLine::Get(), TEXT("StudioShots")))
		{
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Screenshots/Studio") / Name + TEXT(".png"), true, false);
		}
	}
}

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FStudioSteps, FAutomationTestBase*, Test, TSharedRef<TArray<StudioPlay::FStep>>, Steps);

bool FStudioSteps::Update()
{
	if (Steps->IsEmpty())
	{
		return true;
	}
	if (FPlatformTime::Seconds() - StartTime < (*Steps)[0].Wait)
	{
		return false;
	}
	if (!StudioPlay::Player())
	{
		// The room goes and comes back when the test begins a new run.
		if (FPlatformTime::Seconds() - StartTime < 40.0)
		{
			return false;
		}
		UE_LOG(LogTemp, Error, TEXT("StudioPlay: there is no player. Run it with -game on L_Studio."));
		return true;
	}
	if (!TestSave::IsTheTests(*Test, StudioPlay::Player()))
	{
		return true; // asked before every step: the test ends before it touches somebody's own run
	}
	const StudioPlay::FStep Step = (*Steps)[0];
	Steps->RemoveAt(0);
	Step.Run();
	StartTime = FPlatformTime::Seconds();
	return false;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStudioPlayTest, "FeloniousActivity.Studio.Play",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FStudioPlayTest::RunTest(const FString&)
{
	using StudioPlay::FStep;
	using StudioPlay::Controller;
	using StudioPlay::Find;
	using StudioPlay::Key;
	using StudioPlay::Player;
	using StudioPlay::Shot;
	using StudioPlay::Stand;
	using StudioPlay::Wheel;
	const TSharedRef<TArray<FStep>> Steps = MakeShared<TArray<FStep>>();
	const auto Then = [Steps](float Wait, TFunction<void()> Run) { Steps->Add({ Wait, MoveTemp(Run) }); };
	// Press E and let go.
	const auto Use = [Then]()
	{
		Then(0.3f, [] { Key(EKeys::E, IE_Pressed); });
		Then(0.1f, [] { Key(EKeys::E, IE_Released); });
	};
	const auto Look = [this, Then](const TCHAR* Picture, float X, float Y, FVector Target, FName Expected, const TCHAR* Prompt)
	{
		Then(0.3f, [=] { Stand(X, Y, Target); });
		Then(1.0f, [=, this]
		{
			FHitResult Hit;
			const AActor* Seen = Player()->FindUsable(Hit);
			TestTrue(FString::Printf(TEXT("%s: looking at %s (saw %s)"), Picture, *Expected.ToString(), *GetNameSafe(Hit.GetActor())),
				Seen && Seen->Tags.Contains(Expected));
			TestEqual(FString::Printf(TEXT("%s: prompt"), Picture), Player()->CurrentPrompt().ToString(), FString(Prompt));
			Shot(Picture);
		});
	};

	// A new run, with the pot empty: it is in the save.
	Then(2.f, [this, Steps]
	{
		if (!TestTrue(TEXT("the last test's save can be deleted"), TestSave::Delete(*this, Player())))
		{
			Steps->Empty(); // the test ends here
			return;
		}
		UGameplayStatics::OpenLevel(StudioPlay::World(), TEXT("/Game/FeloniousActivity/Maps/L_Studio"));
	});

	// Jump.
	const TSharedRef<float> Floor = MakeShared<float>(0.f);
	const TSharedRef<float> Highest = MakeShared<float>(0.f);
	Then(3.f, [] { Stand(0.f, -100.f, FVector(0.f, 100.f, 150.f)); });
	Then(1.f, [Floor] { *Floor = Player()->GetActorLocation().Z; Key(EKeys::SpaceBar, IE_Pressed); });
	for (int32 i = 0; i < 12; ++i)
	{
		Then(0.04f, [Highest] { *Highest = FMath::Max(*Highest, Player()->GetActorLocation().Z); });
	}
	Then(1.f, [this, Floor, Highest]
	{
		Key(EKeys::SpaceBar, IE_Released);
		AddInfo(FString::Printf(TEXT("Jumped %.0f cm"), *Highest - *Floor));
		TestTrue(TEXT("Space jumps between 30 and 60 cm"), *Highest - *Floor > 30.f && *Highest - *Floor < 60.f);
		TestEqual(TEXT("and lands again"), static_cast<float>(Player()->GetActorLocation().Z), *Floor, 2.f);
	});

	// The closet door starts ajar, so the first E shuts it.
	const FVector ClosetAjar(174.f, 214.f, 110.f);
	const FVector ClosetShut(216.f, 185.f, 110.f);
	Look(TEXT("01-closet-open"), 150.f, 130.f, ClosetAjar, TEXT("Closet_Door"), TEXT("Close the closet"));
	Use();
	Look(TEXT("02-closet-shut"), 110.f, 185.f, ClosetShut, TEXT("Closet_Door"), TEXT("Open the closet"));
	Use();
	Then(1.5f, [this]
	{
		const float Yaw = Find<AStudioDoor>(TEXT("Closet_Door"))->GetActorRotation().Yaw;
		TestEqual(TEXT("the closet door swung wide"), Yaw, -165.f, 1.f);
	});

	// The pot: soil, seed, water.
	const FVector Pot(265.f, 175.f, 12.f);
	Look(TEXT("03-pot-empty"), 170.f, 175.f, Pot, TEXT("Pot"), TEXT("Fill the pot with soil"));
	Use();
	Look(TEXT("04-pot-soil"), 170.f, 175.f, Pot, TEXT("Pot"), TEXT("Sow a Northern Lights Auto seed"));
	Use();
	Then(1.f, [this]
	{
		const APottedPlant* Plant = Find<APottedPlant>(TEXT("Pot"));
		TestTrue(TEXT("a seed is in the pot"), Plant->GetGrowth()->GetLook().bHasPlant);
		Shot(TEXT("05-pot-sown"));
	});
	// The pot is only watered with the can in hand: it says so, and the can is fetched from the table.
	const FVector CanOnTable(88.f, 40.f, 86.f);
	Then(0.5f, [this] { TestTrue(TEXT("the pot asks for the can"), Player()->CurrentPrompt().ToString().Contains(TEXT("water it with the watering can"))); });
	Look(TEXT("05a-can"), 90.f, 130.f, CanOnTable, TEXT("WateringCan"), TEXT("Pick up the watering can"));
	Use();
	Then(1.f, [this]
	{
		TestNotNull(TEXT("E picks up the can"), Player()->GetHolding());
		Shot(TEXT("05b-can-in-hand"));
		Stand(170.f, 175.f, FVector(265.f, 175.f, 12.f));
	});
	const TSharedRef<float> Wet = MakeShared<float>(0.f);
	Then(0.3f, [Wet] { *Wet = Find<APottedPlant>(TEXT("Pot"))->GetGrowth()->GetLook().WaterLevel; });
	Use();
	Then(0.5f, [this, Wet, CanOnTable]
	{
		TestTrue(TEXT("E waters the plant"), Find<APottedPlant>(TEXT("Pot"))->GetGrowth()->GetLook().WaterLevel > *Wet + 0.1f);
		Stand(90.f, 130.f, CanOnTable);
	});
	Then(1.f, [this]
	{
		TestEqual(TEXT("over the table it offers to put the can down"), Player()->CurrentPrompt().ToString(), FString(TEXT("Put down the watering can")));
		Shot(TEXT("05c-put-down"));
	});
	Use();
	Then(1.f, [this] { TestNull(TEXT("E puts the can back"), Player()->GetHolding()); });
	// The room's clock: time passes by itself. Eight hours of it, waited out at once, bring up the
	// seedling. The clock then stays at 4:20, so the pictures are the same every run.
	Then(3.f, [this]
	{
		Stand(170.f, 175.f, FVector(265.f, 175.f, 12.f)); // back from the table, for the seedling's picture
		UGameClockComponent* Clock = UGameClockComponent::Get(Player());
		if (!TestNotNull(TEXT("the level has a clock"), Clock))
		{
			return;
		}
		TestTrue(TEXT("time passes by itself"), Clock->GetMinute() > 260);
		Clock->SkipMinutes(8 * 60);
		TestTrue(TEXT("the pot grew by the clock's hours"), Find<APottedPlant>(TEXT("Pot"))->GetGrowth()->GetGameHoursSinceSown() >= 8);
		Clock->SetRunning(false);
		Clock->DebugSetMinute(260);
	});
	Then(1.f, [this]
	{
		const APottedPlant* Plant = Find<APottedPlant>(TEXT("Pot"));
		TestTrue(TEXT("the seedling is showing"), Plant->GetPlantMesh()->GetStaticMesh() != nullptr);
		Shot(TEXT("06-seedling"));
	});

	// The grow lamp and the ceiling light.
	const auto Lit = [](FName Light)
	{
		return Find<ALight>(Light)->GetLightComponent()->IsVisible();
	};
	Look(TEXT("07-grow-lamp"), 170.f, 175.f, FVector(265.f, 175.f, 95.f), TEXT("GrowLamp"), TEXT("Turn off the grow lamp"));
	Use();
	Then(0.5f, [this] { TestFalse(TEXT("the grow lamp is off"), Find<ALightToggle>(TEXT("GrowLamp"))->IsOn()); Shot(TEXT("08-grow-lamp-off")); });
	Use();
	// The wheel lowers the lamp a notch and raises it again.
	const TSharedRef<float> Hung = MakeShared<float>(0.f);
	Then(0.5f, [this, Hung]
	{
		*Hung = Find<APottedPlant>(TEXT("Pot"))->GetLampHeightCm();
		TestFalse(TEXT("looking at the lamp says how high it hangs"), Player()->CurrentLampLine().IsEmpty());
		Wheel(-1.f);
	});
	Then(0.5f, [this, Hung]
	{
		TestTrue(TEXT("the wheel lowers the lamp a notch"), FMath::IsNearlyEqual(Find<APottedPlant>(TEXT("Pot"))->GetLampHeightCm(), *Hung - 5.f, 0.5f));
		Shot(TEXT("08b-lamp-lower"));
	});
	// The picture is taken on a later frame, so the lamp is raised again in a step of its own.
	Then(0.5f, [this] { Wheel(1.f); });
	Then(0.5f, [this, Hung]
	{
		TestTrue(TEXT("and raises it again"), FMath::IsNearlyEqual(Find<APottedPlant>(TEXT("Pot"))->GetLampHeightCm(), *Hung, 0.5f));
	});
	Look(TEXT("09-switch"), -125.f, -170.f, FVector(-137.f, -249.f, 120.f), TEXT("LightSwitch"), TEXT("Turn off the ceiling light"));
	Use();
	Then(1.f, [this] { TestFalse(TEXT("the ceiling light is off"), Find<ALightToggle>(TEXT("LightSwitch"))->IsOn()); Shot(TEXT("10-light-off")); });
	Use();

	// The front door: peephole up high, the chain lower down.
	const FVector PeepholeAt(-200.f, -250.f, 155.f);
	const FVector HandleAt(-180.f, -250.f, 95.f);
	Look(TEXT("11-peephole-aim"), -200.f, -170.f, PeepholeAt, TEXT("FrontDoor"), TEXT("Look through the peephole"));
	Use();
	Then(1.f, [this]
	{
		TestTrue(TEXT("looking through the peephole"), Player()->IsPeeping());
		const FVector Eye = Controller()->PlayerCameraManager->GetCameraLocation();
		TestTrue(FString::Printf(TEXT("from the hallway (at %s)"), *Eye.ToString()), Eye.Y < -270.f);
		Shot(TEXT("12-through-the-peephole"));
	});
	Use();
	Then(0.5f, [this] { TestFalse(TEXT("E steps back"), Player()->IsPeeping()); });
	// A walk key still held from walking up to the door leaves you looking; pressing one afresh steps back.
	Then(0.3f, [] { Stand(-200.f, -170.f, FVector(-200.f, -250.f, 155.f)); });
	Then(0.3f, [] { Key(EKeys::W, IE_Pressed); });
	Use();
	Then(0.5f, [this] { TestTrue(TEXT("still peeping with W held"), Player()->IsPeeping()); Key(EKeys::W, IE_Released); });
	Then(0.3f, [] { Key(EKeys::S, IE_Pressed); });
	Then(0.1f, [this] { TestFalse(TEXT("a walk key steps back"), Player()->IsPeeping()); Key(EKeys::S, IE_Released); });
	Look(TEXT("13-door"), -180.f, -160.f, HandleAt, TEXT("FrontDoor"), TEXT("Open the door on the chain"));
	Use();
	Then(1.f, [this]
	{
		TestEqual(TEXT("open as far as the chain"), static_cast<float>(Find<AStudioDoor>(TEXT("FrontDoor"))->GetActorRotation().Yaw), 8.f, 0.5f);
		Shot(TEXT("14-on-the-chain"));
	});

	// Too far away, nothing happens.
	Then(0.5f, [] { Stand(0.f, 0.f, FVector(265.f, 175.f, 12.f)); });
	Then(0.5f, [this] { TestTrue(TEXT("no prompt from across the room"), Player()->CurrentPrompt().IsEmpty()); });
	// The wall clock: at three o'clock the hour hand has turned back 40 degrees from 4:20 and the
	// minute hand 120, to point at the twelve. The picture shows which way they went.
	const TSharedRef<FQuat> HourAt = MakeShared<FQuat>();
	const TSharedRef<FQuat> MinuteAt = MakeShared<FQuat>();
	Then(0.3f, [] { Stand(60.f, 115.f, FVector(220.f, 115.f, 190.f)); });
	Then(0.5f, [this, HourAt, MinuteAt]
	{
		const AWallClock* Wall = Find<AWallClock>(TEXT("WallClock"));
		if (!TestNotNull(TEXT("the wall clock is in the room"), Wall) || !TestNotNull(TEXT("with its hour hand"), Wall->HourHand.Get())
			|| !TestNotNull(TEXT("and its minute hand"), Wall->MinuteHand.Get()))
		{
			return;
		}
		Shot(TEXT("11-wall-clock-4-20"));
		*HourAt = Wall->HourHand->GetActorQuat();
		*MinuteAt = Wall->MinuteHand->GetActorQuat();
		UGameClockComponent::Get(Player())->DebugSetMinute(24 * 60 + 3 * 60);
	});
	Then(0.5f, [this, HourAt, MinuteAt]
	{
		const AWallClock* Wall = Find<AWallClock>(TEXT("WallClock"));
		if (!Wall || !Wall->HourHand || !Wall->MinuteHand)
		{
			return;
		}
		TestEqual(TEXT("the hands follow the clock"), Wall->GetShownMinute(), static_cast<int64>(24 * 60 + 3 * 60));
		TestEqual(TEXT("the hour hand turned 40 degrees"), FMath::RadiansToDegrees(Wall->HourHand->GetActorQuat().AngularDistance(*HourAt)), 40.0, 0.5);
		TestEqual(TEXT("the minute hand turned 120 degrees"), FMath::RadiansToDegrees(Wall->MinuteHand->GetActorQuat().AngularDistance(*MinuteAt)), 120.0, 0.5);
		Shot(TEXT("12-wall-clock-3-00"));
		UGameClockComponent::Get(Player())->DebugSetMinute(260);
	});
	Then(1.f, [this] { TestTrue(TEXT("tidied up"), TestSave::Delete(*this, Player())); });

	ADD_LATENT_AUTOMATION_COMMAND(FStudioSteps(this, Steps));
	return true;
}

#endif
