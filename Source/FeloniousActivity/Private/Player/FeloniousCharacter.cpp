#include "Player/FeloniousCharacter.h"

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

AFeloniousCharacter::AFeloniousCharacter()
{
	// The size the floor plan was measured with: 70 cm wide, 176 cm tall, eyes at 165 cm.
	GetCapsuleComponent()->InitCapsuleSize(35.f, 88.f);
	BaseEyeHeight = 77.f;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(GetCapsuleComponent());
	Camera->SetRelativeLocation(FVector(0.f, 0.f, BaseEyeHeight));
	Camera->bUsePawnControlRotation = true;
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
	Super::NotifyControllerChanged();
}

// Made in code so there are no input assets to keep in step: W A S D or the arrows walk, the mouse looks, Space jumps, E uses.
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
	Mapping->MapKey(JumpAction, EKeys::SpaceBar);
	Mapping->MapKey(UseAction, EKeys::E);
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
}

void AFeloniousCharacter::Move(const FInputActionValue& Value)
{
	if (Peeping)
	{
		return;
	}
	const FVector2D Direction = Value.Get<FVector2D>();
	AddMovementInput(GetActorForwardVector(), Direction.Y);
	AddMovementInput(GetActorRightVector(), Direction.X);
}

void AFeloniousCharacter::Look(const FInputActionValue& Value)
{
	if (Peeping)
	{
		return;
	}
	const FVector2D Mouse = Value.Get<FVector2D>() * MouseLookScale;
	AddControllerYawInput(Mouse.X);
	// The engine's pitch scale is negative, so moving the mouse up (positive Y) has to go in negated.
	AddControllerPitchInput(-Mouse.Y);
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
	return Usable ? Usable->UsePrompt(Hit.ImpactPoint) : FText::GetEmpty();
}

void AFeloniousCharacter::UsePressed()
{
	if (Peeping)
	{
		StopPeeping();
		return;
	}
	FHitResult Hit;
	AActor* Target = FindUsable(Hit);
	IFeloniousUsable* Usable = Cast<IFeloniousUsable>(Target);
	if (!Usable)
	{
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
