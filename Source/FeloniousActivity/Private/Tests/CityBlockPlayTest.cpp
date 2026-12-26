// Plays the city block: takes the keys down to the street, walks right round the block on foot,
// tries to leave it, and comes home by the Halcyon's front door.
// Run it in the game, without a window (from the repository):
//   ~/UnrealEngine/5.9/Engine/Binaries/Linux/UnrealEditor-Cmd $PWD/FeloniousActivity.uproject /Game/FeloniousActivity/Maps/L_Studio -game -RenderOffscreen -nosound -unattended -ExecCmds="Automation RunTests FeloniousActivity.CityBlock;Quit"
// Add -CityShots to save pictures in Saved/Screenshots.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "Player/FeloniousCharacter.h"
#include "UnrealClient.h"

namespace CityBlockPlay
{
	AFeloniousCharacter* Player()
	{
		for (const FWorldContext& Context : GEngine->GetWorldContexts())
		{
			if (Context.WorldType == EWorldType::Game || Context.WorldType == EWorldType::PIE)
			{
				APlayerController* Controller = Context.World()->GetFirstPlayerController();
				return Controller ? Cast<AFeloniousCharacter>(Controller->GetPawn()) : nullptr;
			}
		}
		return nullptr;
	}

	APlayerController* Controller() { return Cast<APlayerController>(Player()->GetController()); }

	void Key(const FKey& Which, EInputEvent Event)
	{
		Controller()->InputKey(FInputKeyEventArgs::CreateSimulated(Which, Event, Event == IE_Released ? 0.f : 1.f));
	}

	void LookAt(const FVector& Target)
	{
		Controller()->SetControlRotation((Target - Player()->GetPawnViewLocation()).Rotation());
	}

	void Shot(const TCHAR* Name)
	{
		if (FParse::Param(FCommandLine::Get(), TEXT("CityShots")))
		{
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Screenshots/CityBlock") / Name + TEXT(".png"), true, false);
		}
	}

	// A step is run every frame until it says it is done. It gets the seconds since it began.
	using FStep = TFunction<bool(float)>;
}

DEFINE_LATENT_AUTOMATION_COMMAND_ONE_PARAMETER(FCityBlockSteps, TSharedRef<TArray<CityBlockPlay::FStep>>, Steps);

bool FCityBlockSteps::Update()
{
	if (Steps->IsEmpty())
	{
		return true;
	}
	// The level and its street take a moment to arrive.
	if (!CityBlockPlay::Player() && FPlatformTime::Seconds() - StartTime < 30.0)
	{
		return false;
	}
	if (!CityBlockPlay::Player())
	{
		UE_LOG(LogTemp, Error, TEXT("CityBlockPlay: there is no player. Run it with -game on L_Studio."));
		return true;
	}
	if ((*Steps)[0](static_cast<float>(FPlatformTime::Seconds() - StartTime)))
	{
		Steps->RemoveAt(0);
		StartTime = FPlatformTime::Seconds();
	}
	return false;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCityBlockPlayTest, "FeloniousActivity.CityBlock.Play",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FCityBlockPlayTest::RunTest(const FString&)
{
	using CityBlockPlay::Controller;
	using CityBlockPlay::FStep;
	using CityBlockPlay::Key;
	using CityBlockPlay::LookAt;
	using CityBlockPlay::Player;
	using CityBlockPlay::Shot;
	const TSharedRef<TArray<FStep>> Steps = MakeShared<TArray<FStep>>();
	const auto After = [Steps](float Wait, TFunction<void()> Run)
	{
		Steps->Add([Wait, Run = MoveTemp(Run)](float Since) { if (Since < Wait) { return false; } Run(); return true; });
	};
	// Walks on foot toward X, Y, and fails if it gets stuck or falls.
	const auto Walk = [this, Steps](const TCHAR* Leg, float X, float Y, float Seconds)
	{
		Steps->Add([this, Leg, X, Y, Seconds](float Since)
		{
			const FVector At = Player()->GetActorLocation();
			const FVector Left(X - At.X, Y - At.Y, 0.f);
			if (Left.Size() < 120.f)
			{
				return true;
			}
			if (Since > Seconds || At.Z < -1100.f)
			{
				AddError(FString::Printf(TEXT("%s: stopped at %s on the way to %.0f, %.0f"), Leg, *At.ToString(), X, Y));
				return true;
			}
			Controller()->SetControlRotation(Left.Rotation());
			Player()->AddMovementInput(Left.GetSafeNormal());
			return false;
		});
	};
	const auto Use = [After]()
	{
		After(0.3f, [] { Key(EKeys::E, IE_Pressed); });
		After(0.1f, [] { Key(EKeys::E, IE_Released); });
	};
	const auto Prompt = [this, After](const TCHAR* Where, FVector Target, const TCHAR* Expected)
	{
		After(0.3f, [Target] { LookAt(Target); });
		After(1.0f, [this, Where, Expected]
		{
			TestEqual(FString::Printf(TEXT("%s: prompt"), Where), Player()->CurrentPrompt().ToString(), FString(Expected));
			Shot(Where);
		});
	};

	// The keys, left of the front door.
	After(3.f, [] { Player()->TeleportTo(FVector(-240.f, -150.f, 90.f), FRotator::ZeroRotator); });
	Prompt(TEXT("Keys"), FVector(-278.f, -247.f, 135.f), TEXT("Go down to Tallow Street"));
	Use();
	After(1.5f, [this]
	{
		const FVector At = Player()->GetActorLocation();
		TestTrue(FString::Printf(TEXT("down on the street (%s)"), *At.ToString()), FMath::IsNearlyEqual(At.Z, -910.0, 25.0));
		Shot(TEXT("Street"));
	});

	// Look around.
	After(0.3f, [] { LookAt(FVector(-4000.f, 1100.f, -700.f)); });
	After(1.f, [] { Shot(TEXT("LookWest")); });
	After(0.3f, [] { LookAt(FVector(3000.f, 1100.f, -700.f)); });
	After(1.f, [] { Shot(TEXT("LookEast")); });

	// Right round the block: Tallow Street west, Kiln Street south, Mortar Lane east, Arch Street north.
	Walk(TEXT("into the road"), -150.f, 1100.f, 10.f);
	Walk(TEXT("Tallow Street west"), -5975.f, 1100.f, 60.f);
	After(0.3f, [] { LookAt(FVector(-5975.f, -2400.f, -800.f)); });
	After(1.f, [] { Shot(TEXT("KilnStreet")); });
	Walk(TEXT("Kiln Street"), -5975.f, -2350.f, 45.f);
	Walk(TEXT("Mortar Lane"), 4025.f, -2350.f, 100.f);
	After(0.3f, [] { LookAt(FVector(4025.f, 2000.f, -800.f)); });
	After(1.f, [] { Shot(TEXT("ArchStreet")); });
	Walk(TEXT("Arch Street"), 4025.f, 1100.f, 45.f);
	Walk(TEXT("Tallow Street home"), -150.f, 1100.f, 45.f);

	// The buildings round the outside keep the player in.
	Walk(TEXT("back to the east end"), 4025.f, 1100.f, 45.f);
	Steps->Add([](float Since)
	{
		Player()->AddMovementInput(FVector::ForwardVector);
		return Since > 6.f;
	});
	After(0.2f, [this]
	{
		TestTrue(TEXT("the far wall holds"), Player()->GetActorLocation().X < 4900.f);
	});

	// Home by the front door, up the stoop.
	Walk(TEXT("toward the Halcyon"), -150.f, 800.f, 45.f);
	Walk(TEXT("up the stoop"), -150.f, 340.f, 20.f);
	Prompt(TEXT("HalcyonDoor"), FVector(-150.f, 270.f, -760.f), TEXT("Go back up to 4B"));
	Use();
	After(1.5f, [this]
	{
		const FVector At = Player()->GetActorLocation();
		TestTrue(FString::Printf(TEXT("home in the room (%s)"), *At.ToString()),
			FMath::IsNearlyEqual(At.Z, 90.0, 20.0) && FMath::Abs(At.X) < 300.0 && FMath::Abs(At.Y) < 250.0);
		Shot(TEXT("Home"));
	});

	ADD_LATENT_AUTOMATION_COMMAND(FCityBlockSteps(Steps));
	return true;
}

#endif
