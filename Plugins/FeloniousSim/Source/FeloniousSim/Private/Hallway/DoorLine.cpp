// Who stands where outside your door. See DoorLine.h.

#include "Hallway/DoorLine.h"

#include <algorithm>
#include <cstddef>

namespace HallwaySim
{
	namespace
	{
		FFigure* FindFigure(FDoorLine& Line, int Order)
		{
			for (FFigure& Figure : Line.Figures)
			{
				if (Figure.Order == Order && !Figure.bLeaving)
				{
					return &Figure;
				}
			}
			return nullptr;
		}

		void SendTo(FFigure& Figure, EPost Post, int Behind)
		{
			if (Figure.Post != Post || Figure.Behind != Behind)
			{
				Figure.Post = Post;
				Figure.Behind = Behind;
				Figure.bThere = false;
			}
		}

		// First come, first served, as AtTheDoor has it.
		bool ComesBefore(const FCaller& One, const FCaller& Other)
		{
			return One.VisitMinute != Other.VisitMinute ? One.VisitMinute < Other.VisitMinute : One.Id < Other.Id;
		}
	}

	FMinute LongestWalk(const FSetup& Setup, double Centimetres)
	{
		FMinute Longest = 0;
		for (std::size_t Person = 0; Person < Setup.People.size(); ++Person)
		{
			Longest = std::max(Longest, WalkMinutes(Setup, static_cast<int>(Person), Centimetres));
		}
		return Longest;
	}

	void Follow(FDoorLine& Line, const FSetup& Setup, const std::vector<FCaller>& Callers, FMinute Now, double WalkCentimetres)
	{
		const bool bFirst = !Line.bFollowed;
		Line.bFollowed = true;

		for (FFigure& Figure : Line.Figures)
		{
			const bool bStillComing = std::any_of(Callers.begin(), Callers.end(),
				[&Figure](const FCaller& Caller) { return Caller.Id == Figure.Order; });
			if (!bStillComing && !Figure.bLeaving)
			{
				Figure.bLeaving = true;
				SendTo(Figure, EPost::Stairs, 0);
			}
		}
		// Somebody who waits out of sight is gone at once.
		Line.Figures.erase(std::remove_if(Line.Figures.begin(), Line.Figures.end(),
			[](const FFigure& Figure) { return Figure.bLeaving && Figure.bThere; }), Line.Figures.end());

		std::vector<std::size_t> InTurn;
		for (std::size_t Index = 0; Index < Callers.size(); ++Index)
		{
			InTurn.push_back(Index);
		}
		std::sort(InTurn.begin(), InTurn.end(), [&Callers](std::size_t One, std::size_t Other) { return ComesBefore(Callers[One], Callers[Other]); });

		// The first in turn has the door, also while they are still on their way to it.
		bool bDoorTaken = false;
		int Behind = 0;
		for (const std::size_t Index : InTurn)
		{
			const FCaller& Caller = Callers[Index];
			FFigure* Figure = FindFigure(Line, Caller.Id);
			if (Figure == nullptr)
			{
				if (Now < Caller.VisitMinute - WalkMinutes(Setup, Caller.Person, WalkCentimetres))
				{
					continue; // not on the floor yet
				}
				FFigure New;
				New.Order = Caller.Id;
				New.Person = Caller.Person;
				New.Post = EPost::Stairs;
				New.bThere = true;
				Line.Figures.push_back(New);
				Figure = &Line.Figures.back();
			}
			Figure->VisitMinute = Caller.VisitMinute;
			Figure->LeaveMinute = Caller.LeaveMinute;

			if (!bDoorTaken)
			{
				bDoorTaken = true;
				SendTo(*Figure, EPost::Door, 0);
			}
			else if (WaitsWhere(Setup, Callers, static_cast<int>(Index), Now) == EWait::Behind)
			{
				SendTo(*Figure, EPost::Behind, Behind++);
			}
			else
			{
				SendTo(*Figure, EPost::Stairs, 0);
			}

			if (bFirst && Now >= Caller.VisitMinute)
			{
				Figure->bThere = true;
				if (Figure->Post == EPost::Door)
				{
					Figure->SteppedUp = Caller.VisitMinute;
					Figure->KnocksPlayedTo = Now;
				}
			}
		}
	}

	void Reached(FDoorLine& Line, int Order)
	{
		for (std::size_t Index = 0; Index < Line.Figures.size(); ++Index)
		{
			if (Line.Figures[Index].Order == Order)
			{
				Line.Figures[Index].bThere = true;
				if (Line.Figures[Index].bLeaving)
				{
					Line.Figures.erase(Line.Figures.begin() + static_cast<std::ptrdiff_t>(Index));
				}
				return;
			}
		}
	}

	const FFigure* AtDoor(const FDoorLine& Line)
	{
		for (const FFigure& Figure : Line.Figures)
		{
			if (Figure.Post == EPost::Door && Figure.bThere && !Figure.bLeaving)
			{
				return &Figure;
			}
		}
		return nullptr;
	}

	bool KnocksNow(FDoorLine& Line, const FSetup& Setup, FMinute Now, bool bSeen)
	{
		FFigure* Figure = const_cast<FFigure*>(AtDoor(Line));
		if (Figure == nullptr || Now < Figure->VisitMinute)
		{
			return false; // nobody, or they are early: the economy says when they knock
		}
		if (Figure->SteppedUp == Never)
		{
			Figure->SteppedUp = Now;
			Figure->KnocksPlayedTo = Now - 1;
		}
		const FMinute From = Figure->KnocksPlayedTo;
		Figure->KnocksPlayedTo = std::max(From, Now);
		if (bSeen)
		{
			return false;
		}
		if (Figure->Person < 0)
		{
			return Figure->SteppedUp > From && Figure->SteppedUp <= Now; // no row of their own: one knock
		}
		for (const FCue& Cue : PlanKnocks(Setup, Figure->Person, Figure->SteppedUp, Figure->LeaveMinute, 0.0))
		{
			if ((Cue.Cue == ECue::Knocks || Cue.Cue == ECue::KnocksAgain) && Cue.Minute > From && Cue.Minute <= Now)
			{
				return true;
			}
		}
		return false;
	}
}
