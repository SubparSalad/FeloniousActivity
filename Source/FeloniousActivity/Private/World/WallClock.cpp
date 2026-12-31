#include "World/WallClock.h"

#include "Components/SceneComponent.h"
#include "Day/GameClock.h"
#include "Day/GameClockComponent.h"

AWallClock::AWallClock()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.1f; // the hands step a game minute at a time
}

void AWallClock::BeginPlay()
{
	Super::BeginPlay();
	ShownMinute = PlacedAtMinute;
	for (AActor* Hand : { HourHand.Get(), MinuteHand.Get() })
	{
		if (Hand && Hand->GetRootComponent())
		{
			Hand->GetRootComponent()->SetMobility(EComponentMobility::Movable);
		}
	}
	if (HourHand)
	{
		HourPlaced = HourHand->GetActorQuat();
	}
	if (MinuteHand)
	{
		MinutePlaced = MinuteHand->GetActorQuat();
	}
}

void AWallClock::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const UGameClockComponent* Clock = UGameClockComponent::Get(this);
	if (Clock && Clock->GetMinute() != ShownMinute)
	{
		Show(Clock->GetMinute());
	}
}

void AWallClock::Show(int64 Minute)
{
	ShownMinute = Minute;
	const FVector Axis = ClockwiseAxis.GetSafeNormal();
	const auto Turn = [&Axis](AActor* Hand, const FQuat& Placed, double Degrees)
	{
		if (Hand)
		{
			Hand->SetActorRotation(FQuat(Axis, FMath::DegreesToRadians(Degrees)) * Placed);
		}
	};
	Turn(HourHand, HourPlaced, ClockSim::HourHandDegrees(Minute) - ClockSim::HourHandDegrees(PlacedAtMinute));
	Turn(MinuteHand, MinutePlaced, ClockSim::MinuteHandDegrees(Minute) - ClockSim::MinuteHandDegrees(PlacedAtMinute));
}
