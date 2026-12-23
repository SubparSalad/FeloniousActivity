// The hallway outside the front door, for the tests. It follows the rule the real one is built
// by in build week 15 (docs/guides/build-weeks/weeks-14-18.md), and nothing else, so a test can
// see whether that rule is enough: who stands there always follows the economy's Get Visitors At
// Door, asked on Begin Play and on every On View Changed. The Visitor Arrived event only plays
// the knock. While the door is open, whoever stands there gets an Answer Door.
//
// A figure here is a line in a list instead of a body in a level, so the tests can count them.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Economy/EconomyDataRows.h"
#include "TestHallway.generated.h"

class UEconomyComponent;

/** Somebody standing in the hallway. */
struct FTestFigure
{
	FEconomyEvent Visitor;  // what Get Visitors At Door said when this figure was made: who, which order, their hello
	bool bWalkedIn = false; // false: they were already standing there
	int32 Knocks = 0;       // how often their knock was played since
	int32 Hellos = 0;       // how often they said hello since
};

UCLASS(NotBlueprintable)
class UTestHallway : public UActorComponent
{
	GENERATED_BODY()

public:
	/** The money side of the same room. Set it before the hallway starts. */
	UPROPERTY()
	TObjectPtr<UEconomyComponent> Economy;

	/** The door is standing open: whoever steps up to it sees you at once. */
	bool bDoorIsOpen = false;

	/** Set when a change of the view led to another one, and that to another, without end. */
	bool bWentInCircles = false;

	/** Everybody standing there now. */
	TArray<FTestFigure> Figures;

	/** Every figure made since the start, so one that was made twice shows. */
	int32 FiguresMade = 0;

	/** Every knock heard since the start, also one that you slept through. */
	TArray<FEconomyEvent> KnocksHeard;

	/** The figure of this order, or null. The next change of the view can move it, so don't keep it. */
	FTestFigure* FindFigure(int32 OrderId);

	/** Opens the door on somebody. They say hello the first time they see it open. */
	void OpenDoorTo(int32 OrderId);

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleViewChanged(const FEconomyView& View);

	UFUNCTION()
	void HandleEconomyEvent(const FEconomyEvent& Event);

	void LookAtDoor();

	bool bLookedBefore = false;
	int32 LooksUnderway = 0;
};
