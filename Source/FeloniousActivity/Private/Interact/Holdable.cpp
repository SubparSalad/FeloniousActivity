#include "Interact/Holdable.h"

#include "Audio/RoomSoundsComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerState.h"
#include "Net/UnrealNetwork.h"
#include "Player/FeloniousCharacter.h"

DEFINE_LOG_CATEGORY_STATIC(LogHoldable, Log, All);

AHoldable::AHoldable()
{
	bReplicates = true;
	UStaticMeshComponent* Mesh = GetStaticMeshComponent();
	Mesh->SetMobility(EComponentMobility::Movable);
	// A placed mesh takes its model's collision by default, which would undo the lines below.
	Mesh->bUseDefaultCollision = false;
	// Looked at and stood things on, never in the player's way.
	Mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Mesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	Mesh->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	Name = NSLOCTEXT("Felonious", "Thing", "thing");
}

void AHoldable::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHoldable, State);
}

void AHoldable::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority())
	{
		State.At = GetActorTransform();
	}
}

FText AHoldable::UsePrompt(const FVector& HitAt) const
{
	return State.Holder ? FText::GetEmpty() : FText::Format(NSLOCTEXT("Felonious", "PickUp", "Pick up the {0}"), Name);
}

FText AHoldable::UsePromptFor(const APawn* User, const FVector& HitAt) const
{
	const AFeloniousCharacter* Who = Cast<AFeloniousCharacter>(User);
	return Who && Who->GetHolding() ? FText::GetEmpty() : UsePrompt(HitAt);
}

float AHoldable::PivotHeight() const
{
	const UStaticMesh* Model = GetStaticMeshComponent()->GetStaticMesh();
	return Model ? -Model->GetBoundingBox().Min.Z * GetActorScale3D().Z : 0.f;
}

void AHoldable::SetState(const FHoldState& New)
{
	if (State.Holder != New.Holder)
	{
		if (State.Holder)
		{
			State.Holder->OnDestroyed.RemoveDynamic(this, &AHoldable::OnHolderLeft);
		}
		if (New.Holder)
		{
			New.Holder->OnDestroyed.AddUniqueDynamic(this, &AHoldable::OnHolderLeft);
		}
	}
	const int32 Change = State.Change + 1;
	State = New;
	State.Change = Change;
	Show(State);
	UE_LOG(LogHoldable, Log, TEXT("%s"), *Describe());
	ForceNetUpdate();
}

void AHoldable::Expect(const FHoldState& New)
{
	ExpectedChange = FMath::Max(ExpectedChange, State.Change) + 1;
	Show(New);
}

void AHoldable::ShowActual()
{
	ExpectedChange = 0;
	Show(State);
}

// Picked up and put straight down again, the answer to the pick-up can arrive after the put-down is already shown.
// It is older than what this player did last, so it is not shown.
void AHoldable::OnRep_State()
{
	if (State.Change >= ExpectedChange)
	{
		ShowActual();
	}
}

FString AHoldable::Describe() const
{
	// By its name in the room, which its last tag has: the same on every PC, and a test can look for it.
	const FString Which = FString::Printf(TEXT("%s change %d"), Tags.IsEmpty() ? *GetName() : *Tags.Last().ToString(), State.Change);
	if (const AFeloniousCharacter* Who = Cast<AFeloniousCharacter>(GetAttachParentActor()))
	{
		const APlayerState* Player = Who->GetPlayerState();
		return FString::Printf(TEXT("%s: held by player %d"), *Which, Player ? Player->GetPlayerId() : -1);
	}
	const FVector Where = GetActorLocation();
	return FString::Printf(TEXT("%s: stands at %.1f %.1f %.1f"), *Which, Where.X, Where.Y, Where.Z);
}

void AHoldable::OnHolderLeft(AActor* Holder)
{
	FHoldState Down = State;
	Down.Holder = nullptr;
	SetState(Down);
}

void AHoldable::Show(const FHoldState& New)
{
	AFeloniousCharacter* Before = ShownHolder.Get();
	if (Before && Before != New.Holder && Before->GetHolding() == this)
	{
		Before->SetHolding(nullptr);
	}
	if (Before != New.Holder)
	{
		RoomSounds::PlayFor(*this, New.Holder ? TEXT("PickUp") : TEXT("PutDown"));
	}
	ShownHolder = New.Holder.Get();

	if (New.Holder)
	{
		GetStaticMeshComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		AttachToActor(New.Holder, FAttachmentTransformRules::KeepWorldTransform);
		SetActorRelativeLocation(HandOffset);
		// Its resting turn never changes, so it sits the same in the hand whichever way it was picked up from.
		SetActorRelativeRotation(New.At.Rotator());
		New.Holder->SetHolding(this);
		return;
	}
	DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	SetActorTransform(New.At);
	GetStaticMeshComponent()->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
}
