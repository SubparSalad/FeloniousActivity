#include "Products/ScaleUserComponent.h"

#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Growing/ProductBatchComponent.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "InputTriggers.h"
#include "Player/FeloniousCharacter.h"
#include "Products/PocketScale.h"
#include "UI/PlayerSettings.h"

namespace
{
	constexpr float BlendInSeconds = 0.5f;
	constexpr float BlendOutSeconds = 0.35f;
	constexpr int32 MostAsksASecond = 30;

	APlayerController* PlayerOf(const UActorComponent& Component)
	{
		const APawn* Pawn = Cast<APawn>(Component.GetOwner());
		return Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	}

	UEnhancedInputLocalPlayerSubsystem* KeysOf(const APlayerController* Player)
	{
		return ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(Player ? Player->GetLocalPlayer() : nullptr);
	}
}

UScaleUserComponent::UScaleUserComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true); // so its requests reach the server
}

void UScaleUserComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Leave();
	Super::EndPlay(EndPlayReason);
}

// Made in code, as the walking keys are. E steps away too: it belongs to the character's own Use.
void UScaleUserComponent::MakeKeys()
{
	if (Mapping)
	{
		return;
	}
	Mapping = NewObject<UInputMappingContext>(this, TEXT("IMC_Scale"));
	const auto Make = [this](const TCHAR* Name, EInputActionValueType Type)
	{
		UInputAction* Action = NewObject<UInputAction>(this, Name);
		Action->ValueType = Type;
		return Action;
	};
	AddAction = Make(TEXT("IA_ScaleAdd"), EInputActionValueType::Boolean);
	BackAction = Make(TEXT("IA_ScaleBack"), EInputActionValueType::Boolean);
	SwitchAction = Make(TEXT("IA_ScaleSwitch"), EInputActionValueType::Boolean);
	SealAction = Make(TEXT("IA_ScaleSeal"), EInputActionValueType::Boolean);
	LeaveAction = Make(TEXT("IA_ScaleLeave"), EInputActionValueType::Boolean);
	WheelAction = Make(TEXT("IA_ScaleWheel"), EInputActionValueType::Axis1D);
	SizeAction = Make(TEXT("IA_ScaleSize"), EInputActionValueType::Axis1D);

	Mapping->MapKey(AddAction, EKeys::LeftMouseButton);
	Mapping->MapKey(BackAction, EKeys::RightMouseButton);
	Mapping->MapKey(SwitchAction, EKeys::Tab);
	Mapping->MapKey(LeaveAction, EKeys::Escape);
	Mapping->MapKey(WheelAction, EKeys::MouseWheelAxis);

	UInputTriggerHold* Hold = NewObject<UInputTriggerHold>(Mapping);
	Hold->HoldTimeThreshold = SealSeconds;
	Hold->bIsOneShot = true;
	Mapping->MapKey(SealAction, EKeys::F).Triggers.Add(Hold);

	// The number keys say which size: 1, 2 or 3.
	const FKey Numbers[] = { EKeys::One, EKeys::Two, EKeys::Three };
	for (int32 i = 0; i < UE_ARRAY_COUNT(Numbers); ++i)
	{
		UInputModifierScalar* Which = NewObject<UInputModifierScalar>(Mapping);
		Which->Scalar = FVector(i + 1);
		Mapping->MapKey(SizeAction, Numbers[i]).Modifiers.Add(Which);
	}
}

void UScaleUserComponent::BindKeys(UEnhancedInputComponent& Input)
{
	MakeKeys();
	Input.BindAction(AddAction, ETriggerEvent::Started, this, &UScaleUserComponent::AddPressed);
	Input.BindAction(BackAction, ETriggerEvent::Started, this, &UScaleUserComponent::BackPressed);
	Input.BindAction(WheelAction, ETriggerEvent::Triggered, this, &UScaleUserComponent::WheelTurned);
	Input.BindAction(SizeAction, ETriggerEvent::Started, this, &UScaleUserComponent::SizePressed);
	Input.BindAction(SwitchAction, ETriggerEvent::Started, this, &UScaleUserComponent::SwitchPressed);
	Input.BindAction(SealAction, ETriggerEvent::Started, this, &UScaleUserComponent::SealStarted);
	Input.BindAction(SealAction, ETriggerEvent::Triggered, this, &UScaleUserComponent::SealHeld);
	Input.BindAction(SealAction, ETriggerEvent::Canceled, this, &UScaleUserComponent::SealLetGo);
	Input.BindAction(SealAction, ETriggerEvent::Completed, this, &UScaleUserComponent::SealLetGo);
	Input.BindAction(LeaveAction, ETriggerEvent::Started, this, &UScaleUserComponent::AskLeave);
}

void UScaleUserComponent::Enter(APocketScale* At)
{
	APlayerController* Player = PlayerOf(*this);
	if (!Player || !At)
	{
		return;
	}
	Scale = At;
	Keyboard = Player;
	Chosen = nullptr;
	SealFrom = -1.0;
	SealPresses = SettingsSim::FHold();
	MakeKeys();
	if (UEnhancedInputLocalPlayerSubsystem* Keys = KeysOf(Player))
	{
		Keys->AddMappingContext(Mapping, 1);
	}
	Player->SetViewTargetWithBlend(At, UPlayerSettings::Of(this).CameraBlendSeconds(BlendInSeconds), VTBlend_Cubic);
}

void UScaleUserComponent::Leave()
{
	if (!Scale)
	{
		return;
	}
	Scale = nullptr;
	SealFrom = -1.0;
	// Whoever came, who may have left this character by now.
	APlayerController* Player = Keyboard.Get();
	if (UEnhancedInputLocalPlayerSubsystem* Keys = KeysOf(Player))
	{
		Keys->RemoveMappingContext(Mapping);
	}
	if (Player && Player->GetPawn() == GetOwner())
	{
		Player->SetViewTargetWithBlend(GetOwner(), UPlayerSettings::Of(this).CameraBlendSeconds(BlendOutSeconds), VTBlend_Cubic);
	}
}

void UScaleUserComponent::AskLeave()
{
	if (Scale)
	{
		ServerLeave();
	}
}

UProductBatchComponent* UScaleUserComponent::GetBuds() const
{
	const TArray<UProductBatchComponent*> Buds = Scale ? Scale->FindBuds() : TArray<UProductBatchComponent*>();
	if (Buds.Contains(Chosen.Get()))
	{
		return Chosen.Get();
	}
	UProductBatchComponent* OnPan = Scale ? Scale->GetWeighing()->GetView().Source.Get() : nullptr;
	return OnPan ? OnPan : Buds.IsEmpty() ? nullptr : Buds[0];
}

float UScaleUserComponent::GetSealProgress() const
{
	return SealFrom < 0.0 ? 0.f : FMath::Clamp(static_cast<float>(GetWorld()->GetTimeSeconds() - SealFrom) / SealSeconds, 0.f, 1.f);
}

void UScaleUserComponent::AddPressed()
{
	UProductBatchComponent* Buds = GetBuds();
	if (Scale && Scale->GetWeighing()->WhyNotAdd(Buds) == EScaleAnswer::Done)
	{
		ServerAdd(Buds, Grab);
	}
}

void UScaleUserComponent::BackPressed()
{
	if (Scale && Scale->GetWeighing()->WhyNotTakeBack() == EScaleAnswer::Done)
	{
		ServerTakeBack(Grab);
	}
}

// Up for more at once, down for less.
void UScaleUserComponent::WheelTurned(const FInputActionValue& Value)
{
	const int32 Finer = Value.Get<float>() > 0.f ? -1 : 1;
	Grab = static_cast<EScaleGrab>(FMath::Clamp(static_cast<int32>(Grab) + Finer, 0, static_cast<int32>(EScaleGrab::Crumb)));
}

void UScaleUserComponent::SizePressed(const FInputActionValue& Value)
{
	const int32 Pressed = FMath::RoundToInt32(Value.Get<float>()) - 1;
	if (Scale && Scale->GetWeighing()->GetSizes().IsValidIndex(Pressed))
	{
		SizeIndex = Pressed;
	}
}

void UScaleUserComponent::SwitchPressed()
{
	const TArray<UProductBatchComponent*> Buds = Scale ? Scale->FindBuds() : TArray<UProductBatchComponent*>();
	if (!Buds.IsEmpty())
	{
		Chosen = Buds[(Buds.Find(GetBuds()) + 1) % Buds.Num()];
	}
}

void UScaleUserComponent::SealStarted()
{
	if (!Scale || Scale->GetWeighing()->WhyNotSeal() != EScaleAnswer::Done)
	{
		return;
	}
	const UPlayerSettings& Settings = UPlayerSettings::Of(this);
	if (!Settings.PressesInsteadOfHolds())
	{
		SealFrom = GetWorld()->GetTimeSeconds();
		return;
	}
	// Two presses instead of a hold: "Again to seal", then the bag is sealed.
	if (Settings.Press(SealPresses, TEXT("Seal"), SettingsSim::EHoldKind::Safety) == SettingsSim::EHoldResult::Confirmed)
	{
		SealPresses = SettingsSim::FHold();
		Seal();
	}
}

bool UScaleUserComponent::IsSealArmed() const
{
	return UPlayerSettings::Of(this).IsArmed(SealPresses);
}

void UScaleUserComponent::SealLetGo()
{
	SealFrom = -1.0;
}

void UScaleUserComponent::SealHeld()
{
	if (SealFrom >= 0.0)
	{
		Seal();
	}
	SealFrom = -1.0;
}

void UScaleUserComponent::Seal()
{
	const TArray<FName> Sizes = Scale ? Scale->GetWeighing()->GetSizes() : TArray<FName>();
	if (Sizes.IsValidIndex(SizeIndex))
	{
		ServerSeal(Sizes[SizeIndex], Scale->GetWeighing()->GetView().ReadingGrams);
	}
}

APocketScale* UScaleUserComponent::AtScale() const
{
	for (TActorIterator<APocketScale> Each(GetWorld()); Each; ++Each)
	{
		if (Each->GetUser() && Each->GetUser() == GetOwner())
		{
			return *Each;
		}
	}
	return nullptr;
}

bool UScaleUserComponent::TooFast()
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (Now - SecondBegan >= 1.0)
	{
		SecondBegan = Now;
		AsksThisSecond = 0;
	}
	return ++AsksThisSecond > MostAsksASecond;
}

// Checked on the server, in the order of docs/multiplayer.md. Who and reach: the scale's own user, whom it lets go when
// they are moved away. State: the scale asks its pan, its buds and its baggies. Numbers: a size that isn't sold and a
// reading that isn't the scale's are refused there too. Pace: here.
void UScaleUserComponent::ServerAdd_Implementation(UProductBatchComponent* From, EScaleGrab Size)
{
	if (APocketScale* At = AtScale(); At && !TooFast())
	{
		At->Add(From, Size);
	}
}

void UScaleUserComponent::ServerTakeBack_Implementation(EScaleGrab Size)
{
	if (APocketScale* At = AtScale(); At && !TooFast())
	{
		At->TakeBack(Size);
	}
}

void UScaleUserComponent::ServerSeal_Implementation(FName Size, float SeenGrams)
{
	if (APocketScale* At = AtScale(); At && !TooFast())
	{
		At->Seal(Size, SeenGrams);
	}
}

void UScaleUserComponent::ServerLeave_Implementation()
{
	if (APocketScale* At = AtScale())
	{
		At->Free();
	}
}
