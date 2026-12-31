#include "Door/Visitor.h"

#include "Audio/RoomSoundsComponent.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Door/DoorVisitsComponent.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Interact/PeepholeDoor.h"
#include "Net/UnrealNetwork.h"
#include "Player/FeloniousCharacter.h"
#include "Products/Baggie.h"

namespace
{
	constexpr float TurnSpeed = 6.f;
	constexpr float StepCm = 70.f;  // from one foot down to the next
	constexpr float StepUpCm = 1.5f;
	constexpr float ReachSeconds = 0.4f; // one way, with the cash or with the bag

	void NoCollision(UStaticMeshComponent& Part)
	{
		Part.SetMobility(EComponentMobility::Movable);
		Part.SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
}

AVisitor::AVisitor()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;

	USceneComponent* Feet = CreateDefaultSubobject<USceneComponent>(TEXT("Feet"));
	SetRootComponent(Feet);
	Feet->SetMobility(EComponentMobility::Movable);

	// The models look along their own Y.
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(Feet);
	Body->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
	NoCollision(*Body);
	Head = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Head"));
	Head->SetupAttachment(Body);
	NoCollision(*Head);
	Held = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Held"));
	Held->SetupAttachment(Feet);
	NoCollision(*Held);
	Held->SetVisibility(false);

	Gap = CreateDefaultSubobject<UBoxComponent>(TEXT("Gap"));
	Gap->SetupAttachment(Feet);
	Gap->SetUsingAbsoluteLocation(true);
	Gap->SetUsingAbsoluteRotation(true);
	Gap->SetBoxExtent(FVector(14.f, 12.f, 50.f));
	Gap->SetCollisionResponseToAllChannels(ECR_Ignore);
	Gap->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	Gap->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AVisitor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AVisitor, Visits);
	DOREPLIFETIME(AVisitor, Person);
	DOREPLIFETIME(AVisitor, Order);
	DOREPLIFETIME(AVisitor, Walk);
	DOREPLIFETIME(AVisitor, bTrading);
}

void AVisitor::Become(UDoorVisitsComponent* InVisits, FName InPerson, int32 InOrder)
{
	Visits = InVisits;
	Person = InPerson;
	Order = InOrder;
	OnRep_Who();
}

void AVisitor::OnRep_Who()
{
	const FVisitorLook* Look = Visits ? Visits->FindLook(Person) : nullptr;
	if (!Look)
	{
		return; // the other of the two is still on its way
	}
	Body->SetStaticMesh(Look->Body);
	Head->SetStaticMesh(Look->Head);
	Head->SetRelativeLocation(Look->HeadAt);
	Gap->SetWorldLocation(Visits->GetHandover());
}

double AVisitor::ServerSeconds() const
{
	const AGameStateBase* State = GetWorld()->GetGameState();
	return State ? State->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds();
}

FVector AVisitor::WhereNow() const
{
	const double Long = FVector::Dist(Walk.From, Walk.To);
	const double Gone = Walk.CmPerSecond > 0.f ? FMath::Max(0.0, ServerSeconds() - Walk.StartedAt) * Walk.CmPerSecond : Long;
	return Gone >= Long ? Walk.To : FMath::Lerp(Walk.From, Walk.To, Gone / Long);
}

bool AVisitor::HasArrived() const
{
	return WhereNow().Equals(Walk.To, 0.1);
}

void AVisitor::WalkTo(const FTransform& Post, float CmPerSecond)
{
	const FVector Now = WhereNow();
	Walk.To = Post.GetLocation();
	Walk.From = CmPerSecond > 0.f ? Now : Walk.To;
	Walk.FaceYaw = static_cast<float>(Post.Rotator().Yaw);
	Walk.StartedAt = ServerSeconds();
	Walk.CmPerSecond = CmPerSecond;
	if (CmPerSecond <= 0.f)
	{
		SetActorLocationAndRotation(Walk.To, FRotator(0.f, Walk.FaceYaw, 0.f));
	}
	ForceNetUpdate();
}

void AVisitor::SetTrading(bool bInTrading)
{
	if (bTrading != bInTrading)
	{
		bTrading = bInTrading;
		OnRep_Trading();
		ForceNetUpdate();
	}
}

void AVisitor::OnRep_Trading()
{
	Gap->SetCollisionEnabled(bTrading ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
}

void AVisitor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const FVector Now = WhereNow();
	const FVector Ahead = Walk.To - Walk.From;
	const bool bWalking = !Now.Equals(Walk.To, 0.1);
	const float Yaw = bWalking ? static_cast<float>(Ahead.Rotation().Yaw) : Walk.FaceYaw;
	SetActorLocationAndRotation(Now, FMath::RInterpTo(GetActorRotation(), FRotator(0.f, Yaw, 0.f), DeltaSeconds, TurnSpeed));

	const double Stepped = bWalking ? FMath::Abs(FMath::Sin(FVector::Dist(Walk.From, Now) / StepCm * UE_DOUBLE_PI)) : 0.0;
	Body->SetRelativeLocation(FVector(0.0, 0.0, StepUpCm * Stepped));
	// Standing still, they look a little to one side and the other.
	const double Glance = bWalking ? 0.0 : 9.0 * FMath::Sin(GetWorld()->GetTimeSeconds() * 0.7) * FMath::Sin(GetWorld()->GetTimeSeconds() * 0.23);
	Head->SetRelativeRotation(FRotator(0.0, Glance, 0.0));

	if (SwapStartedAt >= 0.0)
	{
		MoveSwap();
	}
}

void AVisitor::MulticastSwap_Implementation(UStaticMesh* Bag)
{
	SwappedBag = Bag;
	SwapStartedAt = GetWorld()->GetTimeSeconds();
	RoomSounds::Play(this, TEXT("CashTake"), Visits ? Visits->GetHandover() : GetActorLocation());
}

void AVisitor::MoveSwap()
{
	const FVisitorLook* Look = Visits ? Visits->FindLook(Person) : nullptr;
	const float Gone = static_cast<float>(GetWorld()->GetTimeSeconds() - SwapStartedAt) / ReachSeconds;
	if (!Look || Gone >= 2.f)
	{
		SwapStartedAt = -1.0;
		Held->SetVisibility(false);
		return;
	}
	const bool bBringsCash = Gone < 1.f;
	Held->SetStaticMesh(bBringsCash ? Visits->Cash : SwappedBag);
	Held->SetVisibility(true);
	const FVector Hand = Body->GetComponentTransform().TransformPosition(Look->HandAt);
	Held->SetWorldLocation(FMath::InterpEaseInOut(Hand, Visits->GetHandover(), bBringsCash ? Gone : 2.f - Gone, 2.f));
}

// Without a bag in hand, the gap is a part of the door.
FText AVisitor::UsePrompt(const FVector& HitAt) const
{
	const APeepholeDoor* Door = Visits ? Visits->GetDoor() : nullptr;
	return Door ? Door->UsePrompt(HitAt) : FText::GetEmpty();
}

FText AVisitor::UsePromptFor(const APawn* User, const FVector& HitAt) const
{
	const AFeloniousCharacter* Player = Cast<AFeloniousCharacter>(User);
	const ABaggie* Bag = Player ? Cast<ABaggie>(Player->GetHolding()) : nullptr;
	return Bag && Visits
		? FText::Format(NSLOCTEXT("Felonious", "HandBag", "Hand {0} the {1}"), Visits->NameOf(Person), Bag->Name)
		: UsePrompt(HitAt);
}

void AVisitor::UseBy(APawn* User, const FVector& HitAt)
{
	const AFeloniousCharacter* Player = Cast<AFeloniousCharacter>(User);
	ABaggie* Bag = Player ? Cast<ABaggie>(Player->GetHolding()) : nullptr;
	if (!Visits)
	{
		return;
	}
	if (Bag)
	{
		Visits->HandBag(*this, *Bag);
	}
	else if (APeepholeDoor* Door = Visits->GetDoor())
	{
		Door->UseBy(User, HitAt);
	}
}
