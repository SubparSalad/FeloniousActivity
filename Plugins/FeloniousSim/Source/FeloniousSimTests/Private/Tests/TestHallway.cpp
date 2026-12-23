// The hallway outside the front door, for the tests. See TestHallway.h.

#include "Tests/TestHallway.h"

#include "Economy/EconomyComponent.h"

void UTestHallway::BeginPlay()
{
	Super::BeginPlay();
	Economy->OnViewChanged.AddDynamic(this, &UTestHallway::HandleViewChanged);
	Economy->OnEconomyEvent.AddDynamic(this, &UTestHallway::HandleEconomyEvent);
	LookAtDoor();
}

void UTestHallway::HandleViewChanged(const FEconomyView& View)
{
	// Opening the door to somebody changes the view, so this can be called from inside itself.
	if (LooksUnderway >= 20)
	{
		bWentInCircles = true;
		return;
	}
	++LooksUnderway;
	LookAtDoor();
	--LooksUnderway;
}

void UTestHallway::HandleEconomyEvent(const FEconomyEvent& Event)
{
	if (Event.Type != EEconomyEventType::VisitorArrived)
	{
		return;
	}
	KnocksHeard.Add(Event);
	if (FTestFigure* Figure = FindFigure(Event.OrderId))
	{
		++Figure->Knocks;
	}
}

void UTestHallway::LookAtDoor()
{
	if (!Economy->GetView().bReady)
	{
		return; // the money side hasn't started: it will say so with On View Changed
	}
	const TArray<FEconomyEvent> Visitors = Economy->GetVisitorsAtDoor();
	const bool bFirstLook = !bLookedBefore;
	bLookedBefore = true;

	// Whoever isn't on the list any more has gone.
	for (int32 At = Figures.Num() - 1; At >= 0; --At)
	{
		const int32 OrderId = Figures[At].Visitor.OrderId;
		if (!Visitors.ContainsByPredicate([OrderId](const FEconomyEvent& Each) { return Each.OrderId == OrderId; }))
		{
			Figures.RemoveAt(At);
		}
	}

	// Everybody on it has one figure.
	for (const FEconomyEvent& Visitor : Visitors)
	{
		if (FindFigure(Visitor.OrderId) == nullptr)
		{
			FTestFigure Figure;
			Figure.Visitor = Visitor;
			Figure.bWalkedIn = !bFirstLook;
			Figures.Add(Figure);
			++FiguresMade;
		}
	}

	// The door comes last, when every figure is where it belongs: answering it changes the view.
	if (bDoorIsOpen)
	{
		for (const FEconomyEvent& Visitor : Visitors)
		{
			OpenDoorTo(Visitor.OrderId);
		}
	}
}

FTestFigure* UTestHallway::FindFigure(int32 OrderId)
{
	const int32 At = Figures.IndexOfByPredicate([OrderId](const FTestFigure& Each) { return Each.Visitor.OrderId == OrderId; });
	return Figures.IsValidIndex(At) ? &Figures[At] : nullptr;
}

void UTestHallway::OpenDoorTo(int32 OrderId)
{
	const bool bHello = Economy->AnswerDoor(OrderId);
	FTestFigure* Figure = FindFigure(OrderId);
	if (bHello && Figure != nullptr)
	{
		++Figure->Hellos;
	}
}
