// Opens the pause menu and the settings the way a player would: Esc stops the room, the arrows and Enter go through
// every tab, each change shows in the room, a new window that nobody keeps goes back, and Esc twice walks on.
// Every key goes through Slate, as in PhonePlayTest.cpp, so it needs -RenderOffscreen.
// Run it in the game, without a window (from the repository):
//   ~/UnrealEngine/5.9/Engine/Binaries/Linux/UnrealEditor-Cmd $PWD/FeloniousActivity.uproject /Game/FeloniousActivity/Maps/L_Studio -game -RenderOffscreen -nosound -unattended -TestSaves -ExecCmds="Automation RunTests FeloniousActivity.Settings.Play;Quit"
// With SDL_AUDIODRIVER=dummy in front and without -nosound it also asks the sound engine for the volumes, in silence.
// Add -StudioShots to save pictures in Saved/Screenshots/Settings.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AudioDevice.h"
#include "AudioThread.h"
#include "Camera/PlayerCameraManager.h"
#include "Day/GameClockComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "EngineUtils.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "Interact/LightToggle.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/Paths.h"
#include "Pause/PauseUserComponent.h"
#include "Player/FeloniousCharacter.h"
#include "Sound/SoundClass.h"
#include "TestSave.h"
#include "UI/Captions.h"
#include "UI/PlayerSettings.h"
#include "UnrealClient.h"

namespace SettingsPlay
{
	struct FStep
	{
		float Wait = 0.2f; // seconds to wait before running it
		TFunction<void()> Run;
	};

	UWorld* World() { return GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr; }
	APlayerController* Controller() { return World() ? World()->GetFirstPlayerController() : nullptr; }
	AFeloniousCharacter* Player() { return Controller() ? Cast<AFeloniousCharacter>(Controller()->GetPawn()) : nullptr; }
	UPlayerSettings& Mine() { return *UPlayerSettings::Get(World()); }
	bool IsOpen() { return UPauseUserComponent::IsOpenFor(Controller()); }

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

	/** Takes a picture and says how bright it was on average, 0 to 255, or -1 if no picture came. */
	void MeasureLight(const TSharedRef<double>& Out)
	{
		*Out = -1.0;
		static FDelegateHandle Waiting;
		UGameViewportClient::OnScreenshotCaptured().Remove(Waiting);
		Waiting = UGameViewportClient::OnScreenshotCaptured().AddLambda([Out](int32, int32, const TArray<FColor>& Pixels)
		{
			double Sum = 0.0;
			for (const FColor& Pixel : Pixels)
			{
				Sum += Pixel.R + Pixel.G + Pixel.B;
			}
			*Out = Pixels.IsEmpty() ? -1.0 : Sum / (3.0 * Pixels.Num());
			UGameViewportClient::OnScreenshotCaptured().Remove(Waiting);
		});
		FScreenshotRequest::RequestScreenshot(false);
	}

	/** What the sound engine multiplies a group of sounds by now, put in Out a moment later. */
	void AskVolume(const TCHAR* Group, const TSharedRef<float, ESPMode::ThreadSafe>& Out)
	{
		FAudioDevice* Device = World()->GetAudioDeviceRaw();
		USoundClass* Class = LoadObject<USoundClass>(nullptr, *FString::Printf(TEXT("/Game/FeloniousActivity/Audio/Classes/%s.%s"), Group, Group));
		if (Device && Class)
		{
			FAudioThread::RunCommandOnAudioThread([Device, Class, Out]
			{
				const FSoundClassProperties* Now = Device->GetSoundClassCurrentProperties(Class);
				*Out = Now ? Now->Volume : -1.f;
			});
		}
	}

	void Shot(const FString& Name)
	{
		if (FParse::Param(FCommandLine::Get(), TEXT("StudioShots")))
		{
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Screenshots/Settings") / Name + TEXT(".png"), true, false);
		}
	}

	ALightToggle* Switch()
	{
		for (TActorIterator<ALightToggle> It(World()); It; ++It)
		{
			if (It->ActorHasTag(TEXT("LightSwitch")) || It->GetName().Contains(TEXT("LightSwitch")))
			{
				return *It;
			}
		}
		return nullptr;
	}
}

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FSettingsSteps, FAutomationTestBase*, Test, TSharedRef<TArray<SettingsPlay::FStep>>, Steps);

bool FSettingsSteps::Update()
{
	if (Steps->IsEmpty())
	{
		return true;
	}
	if (FPlatformTime::Seconds() - StartTime < (*Steps)[0].Wait)
	{
		return false;
	}
	const SettingsPlay::FStep Step = (*Steps)[0];
	Steps->RemoveAt(0);
	if (!SettingsPlay::Player())
	{
		UE_LOG(LogTemp, Error, TEXT("SettingsPlay: there is no player. Run it with -game on L_Studio."));
		return true;
	}
	if (!TestSave::IsTheTests(*Test, SettingsPlay::Player()))
	{
		return true; // without -TestSaves these would be the player's own run and settings
	}
	Step.Run();
	StartTime = FPlatformTime::Seconds();
	return false;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSettingsPlayTest, "FeloniousActivity.Settings.Play",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FSettingsPlayTest::RunTest(const FString&)
{
	using SettingsPlay::Controller;
	using SettingsPlay::Focused;
	using SettingsPlay::FStep;
	using SettingsPlay::IsOpen;
	using SettingsPlay::Key;
	using SettingsPlay::AskVolume;
	using SettingsPlay::MeasureLight;
	using SettingsPlay::Mine;
	using SettingsPlay::Player;
	using SettingsPlay::Shot;
	using SettingsPlay::World;
	const TSharedRef<TArray<FStep>> Steps = MakeShared<TArray<FStep>>();
	const auto Then = [Steps](float Wait, TFunction<void()> Run) { Steps->Add({ Wait, MoveTemp(Run) }); };
	const auto Press = [Then](FKey Which, int32 Times = 1)
	{
		for (int32 Time = 0; Time < Times; ++Time)
		{
			Then(0.1f, [Which] { Key(Which, IE_Pressed); });
			Then(0.1f, [Which] { Key(Which, IE_Released); });
		}
	};
	const auto Is = [this, Then](const TCHAR* Setting, const TCHAR* Value)
	{
		Then(0.1f, [this, Setting, Value] { TestEqual(Setting, Mine().ValueOf(Setting), FString(Value)); });
	};
	const auto Walk = [this, Then](const TCHAR* When, bool bShouldMove, FKey Which = EKeys::W)
	{
		const TSharedRef<FVector> Start = MakeShared<FVector>();
		Then(0.3f, [Start, Which] { *Start = Player()->GetActorLocation(); Key(Which, IE_Pressed); });
		Then(0.5f, [Which] { Key(Which, IE_Released); });
		Then(0.4f, [this, Start, When, bShouldMove, Which]
		{
			const double Moved = FVector::Dist2D(*Start, Player()->GetActorLocation());
			TestTrue(FString::Printf(TEXT("%s: %s moved %.0f cm (keyboard on %s)"), When, *Which.ToString(), Moved, *Focused()), bShouldMove ? Moved > 25.0 : Moved < 1.0);
		});
	};

	// Everything at its normal, whatever the last test left.
	Then(3.f, [this]
	{
		for (int32 Tab = 0; Tab < static_cast<int32>(SettingsSim::ETab::Count); ++Tab)
		{
			Mine().ResetTab(static_cast<SettingsSim::ETab>(Tab));
		}
		Mine().ForgetHints();
		TestEqual(TEXT("every row of the table is followed by something"), Mine().NotHandled().Num(), 0);
		Player()->TeleportTo(FVector(20.f, 0.f, 90.f), FRotator::ZeroRotator);
		Controller()->SetControlRotation(FRotator(0.f, 180.f, 0.f));
	});
	Walk(TEXT("before the menu"), true);

	// Esc stops the room.
	const TSharedRef<double> Stopped = MakeShared<double>(0.0);
	const TSharedRef<int64> Minute = MakeShared<int64>(0);
	Then(0.1f, [] { Key(EKeys::Escape, IE_Pressed); });
	Then(0.5f, [] { Key(EKeys::Escape, IE_Repeat); });
	Then(0.1f, [] { Key(EKeys::Escape, IE_Released); });
	Then(0.3f, [this, Stopped, Minute]
	{
		TestTrue(TEXT("Esc, held a while, opens the menu and leaves it open"), IsOpen());
		TestEqual(TEXT("it has the keyboard"), Focused(), FString(TEXT("SPauseMenu")));
		TestTrue(TEXT("the mouse shows"), Controller()->ShouldShowMouseCursor());
		TestTrue(TEXT("alone, the room stops"), UGameplayStatics::IsGamePaused(World()));
		*Stopped = World()->GetTimeSeconds();
		*Minute = UGameClockComponent::Get(Player())->GetMinute();
		Shot(TEXT("01-pause"));
	});
	Walk(TEXT("behind the menu"), false, EKeys::D); // W would move the menu's own choice
	Then(1.f, [this, Stopped, Minute]
	{
		TestEqual(TEXT("no time has passed"), World()->GetTimeSeconds(), *Stopped, 0.001);
		TestEqual(TEXT("on the clock either"), UGameClockComponent::Get(Player())->GetMinute(), *Minute);
	});

	// Settings: the controls.
	Press(EKeys::Down);
	Press(EKeys::Enter);
	Then(0.3f, [this]
	{
		TestEqual(TEXT("the second button opens the settings"), Focused(), FString(TEXT("SSettingsScreen")));
		TestTrue(TEXT("the room still stands still"), UGameplayStatics::IsGamePaused(World()));
	});
	Press(EKeys::Right, 5);
	Is(TEXT("LookSpeed"), TEXT("1.5"));
	Press(EKeys::Down);
	Press(EKeys::Right);
	Is(TEXT("InvertLook"), TEXT("True"));
	Press(EKeys::Down);
	Press(EKeys::Right, 2);
	Is(TEXT("FieldOfView"), TEXT("100"));
	Press(EKeys::Down);
	Press(EKeys::Right);
	Is(TEXT("CameraMovement"), TEXT("Reduced"));
	Press(EKeys::Down);
	Press(EKeys::Enter);
	Is(TEXT("HoldToUse"), TEXT("Toggle"));
	Press(EKeys::Down);
	Press(EKeys::Left);
	Is(TEXT("InteractionHints"), TEXT("Off"));
	Then(0.3f, [this]
	{
		TestEqual(TEXT("Reduced cuts to the close-ups"), Mine().CameraBlendSeconds(0.5f), 0.f);
		Shot(TEXT("02-controls"));
	});

	// Sound.
	Press(EKeys::E);
	Press(EKeys::Left, 10);
	Is(TEXT("MasterVolume"), TEXT("50"));
	Press(EKeys::Down);
	Press(EKeys::Left, 4);
	Is(TEXT("CuesVolume"), TEXT("80"));
	Then(0.3f, [this]
	{
		TestEqual(TEXT("a group's volume counts Everything in"), Mine().Volume(SettingsSim::EVolume::Cues), 0.4f, 0.001f);
		Shot(TEXT("03-sound"));
	});

	// Display: a window nobody keeps goes back.
	Press(EKeys::E);
	Press(EKeys::Right);
	Then(0.4f, [this]
	{
		TestTrue(TEXT("a new window asks to be kept"), Mine().IsAsking());
		TestEqual(TEXT("and is there already"), Mine().ValueOf(TEXT("WindowMode")), FString(TEXT("Windowed")));
		Shot(TEXT("04-keep-these-settings"));
	});
	Press(EKeys::Enter);
	Is(TEXT("WindowMode"), TEXT("Borderless"));
	Press(EKeys::Right);
	Press(EKeys::Escape);
	Is(TEXT("WindowMode"), TEXT("Borderless"));
	Then(0.1f, [this] { TestEqual(TEXT("Esc at the question stays in the settings"), Focused(), FString(TEXT("SSettingsScreen"))); });
	Press(EKeys::Right);
	Then(10.5f, [this] { TestFalse(TEXT("after ten seconds the question is gone, with the room paused"), Mine().IsAsking()); });
	Is(TEXT("WindowMode"), TEXT("Borderless"));
	Press(EKeys::Right);
	Press(EKeys::Right);
	Press(EKeys::Enter);
	Is(TEXT("WindowMode"), TEXT("Windowed"));
	Then(0.1f, [this] { TestFalse(TEXT("Keep them is an answer"), Mine().IsAsking()); });

	// Captions and text size, which draws the screen again.
	Press(EKeys::E);
	Press(EKeys::Right);
	Is(TEXT("SoundCaptions"), TEXT("True"));
	Press(EKeys::Down);
	Press(EKeys::Right, 2);
	Is(TEXT("TextSize"), TEXT("160"));
	Then(0.5f, [this]
	{
		TestEqual(TEXT("the larger screen kept the keyboard"), Focused(), FString(TEXT("SSettingsScreen")));
		Shot(TEXT("05-captions-largest"));
	});
	Then(1.f, [this]
	{
		const USettingsSave* File = Cast<USettingsSave>(UGameplayStatics::LoadGameFromSlot(TEXT("SettingsTests"), 0));
		const FString* Size = File ? File->Values.Find(TEXT("TextSize")) : nullptr;
		TestTrue(TEXT("a second later the change is on disk, with the game still open and paused"), Size && *Size == TEXT("160"));
	});
	Press(EKeys::Q, 3);
	Then(0.5f, [] { Shot(TEXT("06-controls-largest")); });
	Press(EKeys::Escape);
	Then(0.5f, [this]
	{
		TestEqual(TEXT("Esc goes back to the menu"), Focused(), FString(TEXT("SPauseMenu")));
		Shot(TEXT("07-pause-largest"));
	});
	Press(EKeys::Escape);
	Then(0.5f, [this]
	{
		TestFalse(TEXT("and Esc again to the room"), IsOpen());
		TestFalse(TEXT("which runs again"), UGameplayStatics::IsGamePaused(World()));
		TestFalse(TEXT("without a mouse"), Controller()->ShouldShowMouseCursor());
		TestEqual(TEXT("seen as wide as asked"), Controller()->PlayerCameraManager->GetFOVAngle(), 100.f, 0.1f);
	});
	Walk(TEXT("after the menu"), true);
	Press(EKeys::P);
	Then(0.3f, [this] { TestTrue(TEXT("P opens the menu too"), IsOpen()); });
	Press(EKeys::P);
	Then(0.3f, [this] { TestFalse(TEXT("and closes it"), IsOpen()); });

	// The mouse turns one and a half times as far, and up is down.
	const TSharedRef<FRotator> Aim = MakeShared<FRotator>(FRotator::ZeroRotator);
	const TSharedRef<FRotator> Plain = MakeShared<FRotator>(FRotator::ZeroRotator);
	const auto Mouse = [Then, Aim](TFunction<void(FRotator)> Turned)
	{
		Then(0.3f, [Aim]
		{
			Controller()->SetControlRotation(FRotator(0.f, 180.f, 0.f));
			*Aim = Controller()->GetControlRotation();
			Controller()->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::MouseX, IE_Axis, 8.f, 1));
			Controller()->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::MouseY, IE_Axis, 8.f, 1));
		});
		Then(0.3f, [Aim, Turned] { Turned((Controller()->GetControlRotation() - *Aim).GetNormalized()); });
	};
	Mouse([Plain](FRotator Turned) { *Plain = Turned; });
	Then(0.1f, []
	{
		Mine().Change(TEXT("LookSpeed"), TEXT("1"));
		Mine().Change(TEXT("InvertLook"), TEXT("False"));
	});
	Mouse([this, Plain](FRotator Turned)
	{
		AddInfo(FString::Printf(TEXT("the mouse turned %s with the settings, %s without"), *Plain->ToString(), *Turned.ToString()));
		TestTrue(TEXT("the mouse turns the view"), FMath::Abs(Turned.Yaw) > 0.1 && FMath::Abs(Turned.Pitch) > 0.1);
		TestEqual(TEXT("look speed 1.5 turns one and a half times as far"), Plain->Yaw, Turned.Yaw * 1.5, 0.05);
		TestEqual(TEXT("and with Invert, up is down"), Plain->Pitch, Turned.Pitch * -1.5, 0.05);
	});

	// Captions of sounds, over speech at the largest text.
	Then(0.3f, [this]
	{
		UCaptionSubsystem* Captions = World()->GetSubsystem<UCaptionSubsystem>();
		Captions->ShowSound(TEXT("NoSuchSound"));
		TestEqual(TEXT("a sound without a caption shows nothing"), Captions->GetShown().Num(), 0);
		Captions->ShowSound(TEXT("PhoneBuzz"));
		TestEqual(TEXT("a sound shows as words"), Captions->GetShown().Num(), 1);
		Captions->Show(INVTEXT("Lenny"), INVTEXT("You got the usual? I brought exact change this time, mostly in quarters."));
		Shot(TEXT("08-captions-largest"));
	});
	Then(0.5f, [this]
	{
		Mine().Change(TEXT("SoundCaptions"), TEXT("False"));
		UCaptionSubsystem* Captions = World()->GetSubsystem<UCaptionSubsystem>();
		const int32 Before = Captions->GetShown().Num();
		Captions->ShowSound(TEXT("Knock_Kai"));
		TestEqual(TEXT("with sound captions off a knock shows nothing"), Captions->GetShown().Num(), Before);
		const float Normal = UCaptionSubsystem::SecondsFor(INVTEXT("Fifteen letters"));
		Mine().Change(TEXT("CaptionTime"), TEXT("200"));
		TestEqual(TEXT("Longest is twice as long"), UCaptionSubsystem::SecondsFor(INVTEXT("Fifteen letters")), Normal * 2.f, 0.001f);
	});

	// "First time only": three uses of the light switch, and its hint is gone.
	Then(0.2f, [this]
	{
		Mine().Change(TEXT("InteractionHints"), TEXT("FirstTime"));
		Mine().Change(TEXT("TextSize"), TEXT("100"));
		ALightToggle* Switch = SettingsPlay::Switch();
		if (!TestNotNull(TEXT("there is a light switch"), Switch))
		{
			return;
		}
		const FVector At = Switch->GetComponentsBoundingBox().GetCenter();
		const FVector Out = (FVector(0.f, 0.f, At.Z) - At).GetSafeNormal2D() * 90.f;
		Player()->TeleportTo(FVector(At.X + Out.X, At.Y + Out.Y, 90.f), FRotator::ZeroRotator);
		Controller()->SetControlRotation((At - (Player()->GetActorLocation() + FVector(0.f, 0.f, Player()->BaseEyeHeight))).Rotation());
	});
	const TSharedRef<FString> Turn = MakeShared<FString>();
	Then(0.5f, [this, Turn]
	{
		*Turn = Player()->CurrentPrompt().ToString();
		AddInfo(FString::Printf(TEXT("the switch says \"%s\", known as %s"), **Turn, *AFeloniousCharacter::ActionOf(Player()->CurrentPrompt())));
		TestTrue(TEXT("the switch has a hint"), !Turn->IsEmpty() && Mine().ShowsHint(AFeloniousCharacter::ActionOf(Player()->CurrentPrompt())));
	});
	Press(EKeys::E, 6); // off and on three times
	Then(0.5f, [this]
	{
		TestFalse(TEXT("after three uses it hasn't"), Mine().ShowsHint(AFeloniousCharacter::ActionOf(Player()->CurrentPrompt())));
		TestTrue(TEXT("something never done still has one"), Mine().ShowsHint(TEXT("SomethingElse")));
	});

	// Brightness changes the picture itself.
	const TSharedRef<double> Dark = MakeShared<double>(0.0);
	const TSharedRef<double> Normal = MakeShared<double>(0.0);
	const TSharedRef<double> Bright = MakeShared<double>(0.0);
	Then(0.2f, [] { Controller()->SetControlRotation(FRotator(0.f, 180.f, 0.f)); });
	const auto Measure = [Then](const TCHAR* Percent, const TSharedRef<double>& Out)
	{
		Then(0.2f, [Percent] { Mine().Change(TEXT("Brightness"), Percent); });
		Then(2.f, [Percent] { Shot(FString(TEXT("09-brightness-")) + Percent); });
		Then(0.5f, [Out] { MeasureLight(Out); });
	};
	Measure(TEXT("50"), Dark);
	Measure(TEXT("100"), Normal);
	Measure(TEXT("150"), Bright);
	Then(1.f, [this, Dark, Normal, Bright]
	{
		TestTrue(FString::Printf(TEXT("the picture gets brighter: %.1f at 50%%, %.1f at 100%%, %.1f at 150%%"), *Dark, *Normal, *Bright),
			*Dark > 0.0 && *Dark < *Normal * 0.95 && *Bright > *Normal * 1.05);
	});

	// The sliders reach the sound engine. Without one (-nosound) there is nothing to ask.
	const TSharedRef<float, ESPMode::ThreadSafe> Cues = MakeShared<float, ESPMode::ThreadSafe>(-1.f);
	const TSharedRef<float, ESPMode::ThreadSafe> Music = MakeShared<float, ESPMode::ThreadSafe>(-1.f);
	const TSharedRef<float, ESPMode::ThreadSafe> CuesFull = MakeShared<float, ESPMode::ThreadSafe>(-1.f);
	Then(0.2f, []
	{
		Mine().Change(TEXT("MasterVolume"), TEXT("100"));
		Mine().Change(TEXT("CuesVolume"), TEXT("100"));
		Mine().Change(TEXT("MusicVolume"), TEXT("0"));
	});
	Then(1.f, [CuesFull] { AskVolume(TEXT("SC_Cues"), CuesFull); });
	Then(0.2f, []
	{
		Mine().Change(TEXT("MasterVolume"), TEXT("50"));
		Mine().Change(TEXT("CuesVolume"), TEXT("80"));
	});
	Then(1.f, [Cues, Music] { AskVolume(TEXT("SC_Cues"), Cues); AskVolume(TEXT("SC_Music"), Music); });
	Then(1.f, [this, Cues, Music, CuesFull]
	{
		if (!World()->GetAudioDeviceRaw())
		{
			AddInfo(TEXT("No sound engine, so the volumes were not checked. Leave out -nosound and put SDL_AUDIODRIVER=dummy in front"));
			return;
		}
		AddInfo(FString::Printf(TEXT("phone and knocks at full: %.3f, at 80%% of 50%%: %.3f. Music at 0: %.3f"), *CuesFull, *Cues, *Music));
		TestTrue(TEXT("a group plays at full to begin with"), *CuesFull > 0.f);
		TestEqual(TEXT("80% of 50% is 40% of that"), *Cues, *CuesFull * 0.4f, 0.01f);
		TestEqual(TEXT("and 0% is silent"), *Music, 0.f, 0.001f);
	});
	Then(0.5f, []
	{
		for (int32 Tab = 0; Tab < static_cast<int32>(SettingsSim::ETab::Count); ++Tab)
		{
			Mine().ResetTab(static_cast<SettingsSim::ETab>(Tab));
		}
	});
	Then(0.5f, [] {});

	ADD_LATENT_AUTOMATION_COMMAND(FSettingsSteps(this, Steps));
	return true;
}

#endif
