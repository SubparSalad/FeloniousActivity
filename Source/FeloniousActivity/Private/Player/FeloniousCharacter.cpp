#include "Player/FeloniousCharacter.h"

#include "AbilitySystemComponent.h"
#include "Interact/Holdable.h"
#include "Player/FeloniousPlayerState.h"
#include "Player/HoldAbilities.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Interact/FeloniousUsable.h"
#include "Interact/PottedPlant.h"
#include "Products/PocketScale.h"
#include "Pause/PauseUserComponent.h"
#include "Products/ScaleUserComponent.h"
#include "UI/PlayerSettings.h"

namespace
{
	/** How far off a point sent by a player may be, in cm: it arrives rounded, and their eyes were not quite here. */
	constexpr double HandSlack = 5.0;

	/** What the eyes see toward a point, looking a little past it so the look reaches the surface the point was taken from. */
	bool LookToward(const AFeloniousCharacter& Who, const FVector& Point, FHitResult& OutHit)
	{
		const FVector From = Who.GetPawnViewLocation();
		const FCollisionQueryParams Query(SCENE_QUERY_STAT(FeloniousHand), true, &Who);
		return Who.GetWorld()->LineTraceSingleByChannel(OutHit, From, Point + (Point - From).GetSafeNormal() * HandSlack, ECC_Visibility, Query);
	}
}

AFeloniousCharacter::AFeloniousCharacter()
{
	// The size the floor plan was measured with: 70 cm wide, 176 cm tall, eyes at 165 cm.
	GetCapsuleComponent()->InitCapsuleSize(35.f, 88.f);
	BaseEyeHeight = 77.f;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(GetCapsuleComponent());
	Camera->SetRelativeLocation(FVector(0.f, 0.f, BaseEyeHeight));
	Camera->bUsePawnControlRotation = true;

	ScaleUser = CreateDefaultSubobject<UScaleUserComponent>(TEXT("ScaleUser"));
}

void AFeloniousCharacter::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
	GetCharacterMovement()->JumpZVelocity = JumpSpeed;
	GetCharacterMovement()->AirControl = 0.3f;
}

// A character its player has left takes its keys back. Left on the player, they could claim W A S D and the mouse
// before the next character's do.
void AFeloniousCharacter::NotifyControllerChanged()
{
	const APlayerController* Left = Cast<APlayerController>(PreviousController);
	if (Mapping && Left && Left != GetController())
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(Left->GetLocalPlayer()))
		{
			Subsystem->RemoveMappingContext(Mapping);
		}
	}
	Peeping = nullptr;
	ScaleUser->Leave();
	Super::NotifyControllerChanged();
}

// Made in code so there are no input assets to keep in step: W A S D or the arrows walk, the mouse looks, Space jumps, E uses, the wheel moves a lamp.
void AFeloniousCharacter::MakeInput()
{
	if (Mapping)
	{
		return;
	}

	Mapping = NewObject<UInputMappingContext>(this, TEXT("IMC_Walk"));
	MoveAction = NewObject<UInputAction>(this, TEXT("IA_Move"));
	MoveAction->ValueType = EInputActionValueType::Axis2D;
	LookAction = NewObject<UInputAction>(this, TEXT("IA_Look"));
	LookAction->ValueType = EInputActionValueType::Axis2D;

	// Move is X = right, Y = forward. A key only sets X, so forward and back swap it onto Y.
	auto MapMove = [this](const FKey& Key, bool bForwardAxis, bool bNegative)
	{
		FEnhancedActionKeyMapping& Map = Mapping->MapKey(MoveAction, Key);
		if (bNegative)
		{
			Map.Modifiers.Add(NewObject<UInputModifierNegate>(Mapping));
		}
		if (bForwardAxis)
		{
			Map.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(Mapping));
		}
	};
	MapMove(EKeys::W, true, false);
	MapMove(EKeys::S, true, true);
	MapMove(EKeys::D, false, false);
	MapMove(EKeys::A, false, true);
	MapMove(EKeys::Up, true, false);
	MapMove(EKeys::Down, true, true);
	MapMove(EKeys::Right, false, false);
	MapMove(EKeys::Left, false, true);
	Mapping->MapKey(LookAction, EKeys::Mouse2D);

	JumpAction = NewObject<UInputAction>(this, TEXT("IA_Jump"));
	UseAction = NewObject<UInputAction>(this, TEXT("IA_Use"));
	PauseAction = NewObject<UInputAction>(this, TEXT("IA_Pause"));
	Mapping->MapKey(JumpAction, EKeys::SpaceBar);
	Mapping->MapKey(UseAction, EKeys::E);
	Mapping->MapKey(PauseAction, EKeys::Escape);
	Mapping->MapKey(PauseAction, EKeys::P); // in the editor Esc stops the game before it gets here
	WheelAction = NewObject<UInputAction>(this, TEXT("IA_Wheel"));
	WheelAction->ValueType = EInputActionValueType::Axis1D;
	Mapping->MapKey(WheelAction, EKeys::MouseWheelAxis);
}

void AFeloniousCharacter::PawnClientRestart()
{
	Super::PawnClientRestart();
	MakeInput();

	const APlayerController* PlayerController = Cast<APlayerController>(GetController());
	const ULocalPlayer* LocalPlayer = PlayerController ? PlayerController->GetLocalPlayer() : nullptr;
	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer))
	{
		Subsystem->RemoveMappingContext(Mapping);
		Subsystem->AddMappingContext(Mapping, 0);
	}
}

void AFeloniousCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	MakeInput();

	UEnhancedInputComponent* Input = CastChecked<UEnhancedInputComponent>(PlayerInputComponent);
	Input->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AFeloniousCharacter::Move);
	Input->BindAction(MoveAction, ETriggerEvent::Started, this, &AFeloniousCharacter::MovePressed);
	Input->BindAction(LookAction, ETriggerEvent::Triggered, this, &AFeloniousCharacter::Look);
	Input->BindAction(JumpAction, ETriggerEvent::Started, this, &AFeloniousCharacter::JumpPressed);
	Input->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
	Input->BindAction(UseAction, ETriggerEvent::Started, this, &AFeloniousCharacter::UsePressed);
	Input->BindAction(WheelAction, ETriggerEvent::Triggered, this, &AFeloniousCharacter::WheelTurned);
	Input->BindAction(PauseAction, ETriggerEvent::Started, this, &AFeloniousCharacter::PausePressed);
	ScaleUser->BindKeys(*Input);
}

bool AFeloniousCharacter::IsStandingStill() const
{
	return Peeping || ScaleUser->GetScale();
}

void AFeloniousCharacter::Move(const FInputActionValue& Value)
{
	if (IsStandingStill())
	{
		return;
	}
	const FVector2D Direction = Value.Get<FVector2D>();
	AddMovementInput(GetActorForwardVector(), Direction.Y);
	AddMovementInput(GetActorRightVector(), Direction.X);
}

void AFeloniousCharacter::Look(const FInputActionValue& Value)
{
	if (IsStandingStill())
	{
		return;
	}
	const FVector2D Mouse = Value.Get<FVector2D>() * MouseLookScale * UPlayerSettings::Of(this).LookScale();
	AddControllerYawInput(Mouse.X);
	// The engine's pitch scale is negative, so moving the mouse up (positive Y) has to go in negated.
	AddControllerPitchInput(-Mouse.Y);
}

void AFeloniousCharacter::PausePressed()
{
	UPauseUserComponent::Open(Cast<APlayerController>(GetController()));
}

// Only the player's own eyes: the peephole and the scale's close-up have cameras of their own.
void AFeloniousCharacter::CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult)
{
	Super::CalcCamera(DeltaTime, OutResult);
	OutResult.FOV = UPlayerSettings::Of(this).FieldOfView();
}

FString AFeloniousCharacter::ActionOf(const FText& Prompt)
{
	// The text's own key, which is the same in every language, and for "Put down the {0}" whatever the thing is.
	FText Words = Prompt;
	TArray<FHistoricTextFormatData> Formats;
	FTextInspector::GetHistoricFormatData(Prompt, Formats);
	for (const FHistoricTextFormatData& Each : Formats)
	{
		if (Each.FormattedText.EqualTo(Prompt))
		{
			Words = Each.SourceFmt.GetSourceText();
		}
	}
	const TOptional<FString> Key = FTextInspector::GetKey(Words);
	return Key.IsSet() && !Key->IsEmpty() ? *Key : Words.ToString();
}

// A walk key pressed afresh leaves the peephole. One still held from walking up to the door does not.
void AFeloniousCharacter::MovePressed()
{
	if (Peeping)
	{
		StopPeeping();
	}
}

void AFeloniousCharacter::JumpPressed()
{
	if (Peeping)
	{
		StopPeeping();
		return;
	}
	if (ScaleUser->GetScale())
	{
		return;
	}
	Jump();
}

AActor* AFeloniousCharacter::FindUsable(FHitResult& OutHit) const
{
	const FVector From = GetPawnViewLocation();
	const FVector To = From + GetBaseAimRotation().Vector() * Reach;
	// Against the triangles: an imported model may have no simple collision shape.
	const FCollisionQueryParams Query(SCENE_QUERY_STAT(FeloniousUse), true, this);
	if (GetWorld()->LineTraceSingleByChannel(OutHit, From, To, ECC_Visibility, Query) && Cast<IFeloniousUsable>(OutHit.GetActor()))
	{
		return OutHit.GetActor();
	}
	return nullptr;
}

FText AFeloniousCharacter::CurrentPrompt() const
{
	FHitResult Hit;
	const IFeloniousUsable* Usable = Cast<IFeloniousUsable>(FindUsable(Hit));
	const FText Prompt = Usable ? Usable->UsePromptFor(this, Hit.ImpactPoint) : FText::GetEmpty();
	if (Prompt.IsEmpty() && CanPutDownAt(Hit))
	{
		return FText::Format(NSLOCTEXT("Felonious", "PutDown", "Put down the {0}"), Holding->Name);
	}
	return Prompt;
}

FText AFeloniousCharacter::CurrentWhyNot() const
{
	FHitResult Hit;
	const IFeloniousUsable* Usable = Cast<IFeloniousUsable>(FindUsable(Hit));
	return Usable ? Usable->WhyNot(this, Hit.ImpactPoint) : FText::GetEmpty();
}

void AFeloniousCharacter::UsePressed()
{
	if (Peeping)
	{
		StopPeeping();
		return;
	}
	if (ScaleUser->GetScale())
	{
		ScaleUser->AskLeave();
		return;
	}
	FHitResult Hit;
	AActor* Target = FindUsable(Hit);
	IFeloniousUsable* Usable = Cast<IFeloniousUsable>(Target);
	if (Usable && !Usable->WhyNot(this, Hit.ImpactPoint).IsEmpty())
	{
		return;
	}
	if (const FText Prompt = CurrentPrompt(); !Prompt.IsEmpty())
	{
		if (UPlayerSettings* Settings = UPlayerSettings::Get(this))
		{
			Settings->CountUse(ActionOf(Prompt));
		}
	}
	if (!Holding.IsValid() && Cast<AHoldable>(Target))
	{
		AskHand(TAG_Ability_PickUp, Target, Hit);
		return;
	}
	// Something that can be used comes first; with nothing to do there, the thing carried is put down.
	if (!Usable || Usable->UsePromptFor(this, Hit.ImpactPoint).IsEmpty())
	{
		if (CanPutDownAt(Hit))
		{
			AskHand(TAG_Ability_PutDown, Target, Hit);
		}
		return;
	}
	APlayerController* PlayerController = Cast<APlayerController>(GetController());
	if (AActor* View = PlayerController ? Usable->ViewThrough(Hit.ImpactPoint) : nullptr)
	{
		Peeping = View;
		PlayerController->SetViewTarget(View);
		return;
	}
	ServerUse(Target, Hit.ImpactPoint);
}

AHoldable* AFeloniousCharacter::GetHolding() const
{
	return Holding.Get();
}

void AFeloniousCharacter::SetHolding(AHoldable* Thing)
{
	Holding = Thing;
}

bool AFeloniousCharacter::CanPutDownAt(const FHitResult& Hit) const
{
	return Holding.IsValid() && Hit.bBlockingHit && Hit.ImpactNormal.Z >= 0.7f;
}

void AFeloniousCharacter::AskHand(const FGameplayTag& Tag, AActor* Target, const FHitResult& Hit)
{
	UAbilitySystemComponent* Abilities = GetAbilitySystemComponent();
	if (!Abilities)
	{
		return;
	}
	FGameplayEventData Asked;
	Asked.Instigator = this;
	Asked.Target = Target;
	Asked.TargetData.Add(new FGameplayAbilityTargetData_SingleTargetHit(Hit));
	Abilities->HandleGameplayEvent(Tag, &Asked);
}

UAbilitySystemComponent* AFeloniousCharacter::GetAbilitySystemComponent() const
{
	const AFeloniousPlayerState* Player = GetPlayerState<AFeloniousPlayerState>();
	return Player ? Player->GetAbilitySystemComponent() : nullptr;
}

// The component lives on the player state and acts through this character: told on the server and on the player's own PC.
void AFeloniousCharacter::SetUpAbilities()
{
	UAbilitySystemComponent* Abilities = GetAbilitySystemComponent();
	if (!Abilities)
	{
		return;
	}
	Abilities->InitAbilityActorInfo(GetPlayerState(), this);
	if (HasAuthority() && !bAbilitiesGiven)
	{
		bAbilitiesGiven = true;
		for (const TSubclassOf<UGameplayAbility>& Ability : { TSubclassOf<UGameplayAbility>(UGA_PickUp::StaticClass()), TSubclassOf<UGameplayAbility>(UGA_PutDown::StaticClass()) })
		{
			if (!Abilities->FindAbilitySpecFromClass(Ability))
			{
				Abilities->GiveAbility(FGameplayAbilitySpec(Ability));
			}
		}
	}
}

void AFeloniousCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	SetUpAbilities();
}

void AFeloniousCharacter::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();
	SetUpAbilities();
}

bool AFeloniousCharacter::CanReach(const FVector& Point) const
{
	return FVector::Dist(GetPawnViewLocation(), Point) <= Reach + 50.f;
}

bool AFeloniousCharacter::CanSee(const AActor& Thing, const FVector& Point) const
{
	FHitResult Hit;
	const bool bHit = LookToward(*this, Point, Hit);
	if (bHit && Hit.GetActor() == &Thing)
	{
		return true;
	}
	// A near miss counts, such as just past the edge of a thin handle: the way to the point is clear and the point is on the thing.
	const bool bClear = !bHit || FVector::Dist(Hit.ImpactPoint, Point) <= HandSlack;
	return bClear && Thing.GetComponentsBoundingBox(true).ExpandBy(HandSlack).IsInsideOrOn(Point);
}

bool AFeloniousCharacter::FindSurface(const FVector& Point, FVector& OutNormal) const
{
	FHitResult Hit;
	if (!LookToward(*this, Point, Hit) || !Hit.ImpactPoint.Equals(Point, HandSlack))
	{
		return false;
	}
	OutNormal = Hit.ImpactNormal;
	return true;
}

void AFeloniousCharacter::StopPeeping()
{
	Peeping = nullptr;
	if (APlayerController* PlayerController = Cast<APlayerController>(GetController()))
	{
		PlayerController->SetViewTarget(this);
	}
}

// The player's PC asks; the server checks the thing really is within reach before doing it.
void AFeloniousCharacter::ServerUse_Implementation(AActor* Target, FVector_NetQuantize HitAt)
{
	IFeloniousUsable* Usable = Cast<IFeloniousUsable>(Target);
	if (Usable
		&& FVector::Dist(GetPawnViewLocation(), HitAt) <= Reach + 50.f
		&& Target->GetComponentsBoundingBox().ExpandBy(10.f).IsInsideOrOn(HitAt))
	{
		Usable->UseBy(this, HitAt);
	}
}

APottedPlant* AFeloniousCharacter::FindLamp(FHitResult& OutHit) const
{
	FindUsable(OutHit);
	if (APottedPlant* Pot = APottedPlant::WithLampPart(OutHit.GetActor()))
	{
		return Pot;
	}
	// The cord is half a cm thick, so a look right beside it counts.
	constexpr float NearCord = 3.f;
	const FVector From = GetPawnViewLocation();
	const FVector To = From + GetBaseAimRotation().Vector() * Reach;
	const FCollisionQueryParams Query(SCENE_QUERY_STAT(FeloniousLamp), true, this);
	GetWorld()->SweepSingleByChannel(OutHit, From, To, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(NearCord), Query);
	return APottedPlant::WithLampPart(OutHit.GetActor());
}

FText AFeloniousCharacter::CurrentLampLine() const
{
	FHitResult Hit;
	const APottedPlant* Pot = FindLamp(Hit);
	return Pot ? Pot->LampLine() : FText::GetEmpty();
}

void AFeloniousCharacter::WheelTurned(const FInputActionValue& Value)
{
	const float Turn = Value.Get<float>();
	FHitResult Hit;
	APottedPlant* Pot = IsStandingStill() || Turn == 0.f ? nullptr : FindLamp(Hit);
	if (Pot && Pot->CanMoveLamp())
	{
		ServerMoveLamp(Pot, Hit.ImpactPoint, Turn > 0.f);
	}
}

// As with ServerUse: the server checks the lamp is within reach, and the pot keeps it within its chain.
void AFeloniousCharacter::ServerMoveLamp_Implementation(APottedPlant* Pot, FVector_NetQuantize HitAt, bool bUp)
{
	if (Pot && CanReach(HitAt) && Pot->IsLampPartAt(HitAt))
	{
		Pot->MoveLamp(bUp ? 1 : -1);
	}
}
