// The people outside the door. See HallwayModel.h for how it is driven.

#include "Hallway/HallwayModel.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace HallwaySim
{
	namespace
	{
		constexpr int DayMinutes = static_cast<int>(MinutesPerDay);

		// The longest walk that still counts as one: far more game minutes than any run lasts,
		// and far fewer than a whole number can hold. A check, not a balance number.
		constexpr double MaxWalkMinutes = 1e12;

		bool IsPerson(const FSetup& Setup, int Person)
		{
			return Person >= 0 && Person < static_cast<int>(Setup.People.size());
		}

		bool IsVisit(const FSetup& Setup, int Visit)
		{
			return Visit >= 0 && Visit < static_cast<int>(Setup.Visits.size());
		}

		// One roll that belongs to a run, a day and a row's name, and to nothing else.
		// It keeps no state, so there is nothing to save and no order to get wrong.
		std::uint64_t Roll(std::uint64_t Seed, int Day, const std::string& Name)
		{
			std::uint64_t Mixed = 0xCBF29CE484222325ull; // FNV-1a over the name
			for (const char Letter : Name)
			{
				Mixed = (Mixed ^ static_cast<std::uint64_t>(static_cast<unsigned char>(Letter))) * 0x100000001B3ull;
			}
			Mixed ^= Seed + 0x9E3779B97F4A7C15ull * static_cast<std::uint64_t>(Day);
			Mixed = (Mixed ^ (Mixed >> 30)) * 0xBF58476D1CE4E5B9ull; // then SplitMix64's finish
			Mixed = (Mixed ^ (Mixed >> 27)) * 0x94D049BB133111EBull;
			return Mixed ^ (Mixed >> 31);
		}

		// A whole number from Low to High, both included.
		FMinute Between(std::uint64_t Rolled, FMinute Low, FMinute High)
		{
			return High <= Low ? Low : Low + static_cast<FMinute>(Rolled % static_cast<std::uint64_t>(High - Low + 1));
		}

		// Weekday 0 is Monday.
		bool HappensOn(EDays Days, int Weekday)
		{
			switch (Days)
			{
			case EDays::Daily: return true;
			case EDays::Weekdays: return Weekday < 5;
			case EDays::Weekend: return Weekday >= 5;
			default: return Weekday == static_cast<int>(Days) - static_cast<int>(EDays::Monday);
			}
		}

		bool ShareADay(EDays A, EDays B)
		{
			for (int Weekday = 0; Weekday < DaysPerWeek; ++Weekday)
			{
				if (HappensOn(A, Weekday) && HappensOn(B, Weekday))
				{
					return true;
				}
			}
			return false;
		}

		bool IsAway(EPlace Place)
		{
			return Place == EPlace::Out || Place == EPlace::Asleep;
		}

		bool IsHere(const FCaller& Caller, FMinute Now)
		{
			return Caller.VisitMinute <= Now && (Caller.LeaveMinute == Never || Now < Caller.LeaveMinute);
		}

		// The routine as it falls on one day.
		FStay StayOn(const FSetup& Setup, int Routine, int Day, std::uint64_t Seed)
		{
			const FRoutine& Row = Setup.Routines[static_cast<size_t>(Routine)];
			const FMinute Moved = Between(Roll(Seed, Day, Row.Name), -Row.VaryMinutes, Row.VaryMinutes);
			FStay Stay;
			Stay.Routine = Routine;
			Stay.From = StartOfDay(Day) + Row.FromMinute + Moved;
			Stay.To = StartOfDay(Day) + Row.ToMinute + Moved;
			return Stay;
		}

		bool HappensToday(const FSetup& Setup, const FRoutine& Row, int Day, int HeatLevel)
		{
			const int Weekday = (Setup.StartDayOfWeek + Day - 1) % DaysPerWeek;
			return Day >= 1 && IsPerson(Setup, Row.Person) && HappensOn(Row.Days, Weekday) && HeatLevel >= Row.FromHeat;
		}

		float Value(ETrigger Trigger, const FScene& Scene)
		{
			switch (Trigger)
			{
			case ETrigger::Waited: return Scene.WaitedMinutes;
			case ETrigger::Smell: return Scene.Smell;
			case ETrigger::Noise: return Scene.NoiseDb;
			case ETrigger::Others: return static_cast<float>(Scene.Others);
			case ETrigger::GrowInSight: return Scene.bGrowInSight ? 1.f : 0.f;
			case ETrigger::Police: return Scene.bPolice ? 1.f : 0.f;
			case ETrigger::Knock: return Scene.bKnock ? 1.f : 0.f;
			case ETrigger::Count: break;
			}
			return 0.f;
		}

		// A sign shows from its number up. Noise is the one that has to be louder than its
		// number: the number is the night noise limit (DT_GameRules), the heat model only
		// counts noise above it, and a sign must never show without its heat.
		bool IsEnough(ETrigger Trigger, float Noticed, float AtLeast)
		{
			return Trigger == ETrigger::Noise ? Noticed > AtLeast : Noticed >= AtLeast;
		}
	}

	std::vector<std::string> ValidateSetup(const FSetup& Setup)
	{
		std::vector<std::string> Problems;
		const auto Check = [&Problems](bool bFine, const std::string& Where, const char* Problem)
		{
			if (!bFine)
			{
				Problems.push_back(Where + ": " + Problem);
			}
		};
		Check(Setup.RealMinutesPerGameDay > 0.f, "DT_GameRules", "RealMinutesPerGameDay must be above 0");
		Check(Setup.StartDayOfWeek >= 0 && Setup.StartDayOfWeek < DaysPerWeek, "DT_GameRules", "StartDayOfWeek isn't a weekday");
		for (const FPerson& Person : Setup.People)
		{
			const std::string Where = "DT_HallPeople row " + Person.Name;
			Check(Person.WalkCmPerSec > 0.f, Where, "WalkCmPerSec must be above 0");
			Check(Person.KnockAgainMinutes >= 0, Where, "KnockAgainMinutes can't be below 0");
			Check((Person.IfBusy == EWait::Home) == (Person.ComesFrom == EFrom::Unit4A), Where,
				"only someone who lives on the floor can wait at Home, and they never wait anywhere else");
		}
		for (size_t Index = 0; Index < Setup.Routines.size(); ++Index)
		{
			const FRoutine& Row = Setup.Routines[Index];
			const std::string Where = "DT_HallRoutines row " + Row.Name;
			Check(IsPerson(Setup, Row.Person), Where, "Person isn't in DT_HallPeople");
			Check(Row.VaryMinutes >= 0 && Row.FromMinute - Row.VaryMinutes >= 0 && Row.ToMinute + Row.VaryMinutes <= DayMinutes
				&& Row.FromMinute < Row.ToMinute, Where, "the hours must go forward and stay inside one day, VaryMinutes included");
			for (size_t Other = 0; Other < Index; ++Other)
			{
				const FRoutine& Before = Setup.Routines[Other];
				const int Slack = Row.VaryMinutes + Before.VaryMinutes;
				Check(Before.Person != Row.Person || !ShareADay(Before.Days, Row.Days)
					|| Row.FromMinute >= Before.ToMinute + Slack || Before.FromMinute >= Row.ToMinute + Slack, Where,
					("overlaps " + Before.Name + ", which would put one person in two places").c_str());
			}
		}
		for (const FVisit& Visit : Setup.Visits)
		{
			const std::string Where = "DT_HallVisits row " + Visit.Name;
			Check(IsPerson(Setup, Visit.Person), Where, "Person isn't in DT_HallPeople");
			Check(Visit.FromMinute >= 0 && Visit.FromMinute <= Visit.ToMinute && Visit.ToMinute < DayMinutes, Where,
				"the hours must go forward and stay inside one day");
			Check(Visit.AfterMinutes >= 0 && Visit.WaitMinutes >= 0, Where, "AfterMinutes and WaitMinutes can't be below 0");
			Check(Visit.Spot != ESpot::Door || Visit.WaitMinutes > 0, Where, "someone who knocks needs WaitMinutes to be answered in");
			Check((Visit.Cause == ECause::StoryDay) == (Visit.Day >= 1), Where, "Day goes with the cause StoryDay, and only with it");
			for (const FRoutine& Row : Setup.Routines)
			{
				const bool bTheirs = Row.Person == Visit.Person || (Visit.With >= 0 && Row.Person == Visit.With);
				// A visit holds from FromMinute until the latest wait ends, and a note or a key at the end of
				// it takes one more minute. A wait past midnight also meets the next day's routines, on
				// whatever weekday that is. A caller kept waiting behind somebody else can stay longer than this.
				const int AtTheEnd = Visit.IfNoAnswer == ENoAnswer::Note || Visit.IfNoAnswer == ENoAnswer::OwnKey ? 1 : 0;
				const int Until = Visit.ToMinute + std::max(Visit.WaitMinutes + AtTheEnd, 1);
				const int Earliest = Row.FromMinute - Row.VaryMinutes;
				const bool bSameDay = Earliest < Until && Row.ToMinute + Row.VaryMinutes > Visit.FromMinute;
				const bool bNextDay = Earliest + DayMinutes < Until;
				Check(!bTheirs || !IsAway(Row.Place) || (!bSameDay && !bNextDay), Where,
					("they could be away then, in the routine " + Row.Name).c_str());
			}
		}
		for (const FReaction& Reaction : Setup.Reactions)
		{
			const std::string Where = "DT_HallReactions row " + Reaction.Name;
			Check(IsPerson(Setup, Reaction.Person), Where, "Person isn't in DT_HallPeople");
			Check(Reaction.AtLeast > 0.f, Where, "AtLeast must be above 0, or it would play when there is nothing to notice");
			Check(Reaction.bAnywhere || !IsAway(Reaction.Where), Where, "nobody notices anything while out or asleep");
		}
		return Problems;
	}

	int FindPerson(const FSetup& Setup, const std::string& Name)
	{
		for (size_t Index = 0; Index < Setup.People.size(); ++Index)
		{
			if (Setup.People[Index].Name == Name)
			{
				return static_cast<int>(Index);
			}
		}
		return -1;
	}

	std::vector<FStay> PlanDay(const FSetup& Setup, int Day, int HeatLevel, std::uint64_t Seed)
	{
		std::vector<FStay> Stays;
		for (size_t Index = 0; Index < Setup.Routines.size(); ++Index)
		{
			if (HappensToday(Setup, Setup.Routines[Index], Day, HeatLevel))
			{
				Stays.push_back(StayOn(Setup, static_cast<int>(Index), Day, Seed));
			}
		}
		std::stable_sort(Stays.begin(), Stays.end(), [](const FStay& A, const FStay& B) { return A.From < B.From; });
		return Stays;
	}

	EPlace WhereIs(const FSetup& Setup, int Person, FMinute Minute, int HeatLevel, std::uint64_t Seed, int* OutRoutine)
	{
		if (OutRoutine != nullptr)
		{
			*OutRoutine = -1;
		}
		if (!IsPerson(Setup, Person))
		{
			return EPlace::Out;
		}
		const int Day = DayOf(Minute);
		for (size_t Index = 0; Index < Setup.Routines.size(); ++Index)
		{
			const FRoutine& Row = Setup.Routines[Index];
			if (Row.Person != Person || !HappensToday(Setup, Row, Day, HeatLevel))
			{
				continue;
			}
			const FStay Stay = StayOn(Setup, static_cast<int>(Index), Day, Seed);
			if (Stay.From <= Minute && Minute < Stay.To)
			{
				if (OutRoutine != nullptr)
				{
					*OutRoutine = Stay.Routine;
				}
				return Row.Place;
			}
		}
		return Setup.People[static_cast<size_t>(Person)].ComesFrom == EFrom::Unit4A ? EPlace::Home : EPlace::Out;
	}

	std::vector<FPlannedVisit> PlanVisits(const FSetup& Setup, ECause Cause, FMinute CauseMinute, EMood Mood, std::uint64_t Seed)
	{
		std::vector<FPlannedVisit> Planned;
		for (size_t Index = 0; Index < Setup.Visits.size(); ++Index)
		{
			const FVisit& Visit = Setup.Visits[Index];
			const bool bRightDay = Cause != ECause::StoryDay || Visit.Day == DayOf(CauseMinute);
			const bool bRightMood = Visit.Mood == EMood::Any || Visit.Mood == Mood;
			if (Visit.Cause != Cause || !bRightDay || !bRightMood)
			{
				continue;
			}
			const FMinute Minute = PlanVisit(Setup, static_cast<int>(Index), CauseMinute, Seed);
			if (Minute != Never)
			{
				Planned.push_back({ static_cast<int>(Index), Minute });
			}
		}
		std::stable_sort(Planned.begin(), Planned.end(), [](const FPlannedVisit& A, const FPlannedVisit& B) { return A.Minute < B.Minute; });
		return Planned;
	}

	FMinute PlanVisit(const FSetup& Setup, int Visit, FMinute CauseMinute, std::uint64_t Seed)
	{
		if (!IsVisit(Setup, Visit))
		{
			return Never;
		}
		const FVisit& Row = Setup.Visits[static_cast<size_t>(Visit)];
		const FMinute Soonest = CauseMinute + Row.AfterMinutes;
		int Day = DayOf(CauseMinute);
		// Papers about an inspection can't wait for tomorrow's window: the heat model counts
		// the days to the inspection from the day it was ordered. Ordered after a paper's
		// window, it comes that same day, on the minute.
		if (Row.Cause == ECause::InspectionNotice && Soonest > StartOfDay(Day) + Row.ToMinute)
		{
			return Soonest;
		}
		while (Soonest > StartOfDay(Day) + Row.ToMinute)
		{
			if (Row.bTodayOnly)
			{
				return Never;
			}
			++Day;
		}
		// A row that names a delay answers its cause on the minute, when that minute is in
		// the window: Doreen comes over ten minutes after the last straw, not at some point
		// that evening. Otherwise the day's dice pick a minute of the window, from the cause on.
		const FMinute Opens = StartOfDay(Day) + Row.FromMinute;
		if (Row.AfterMinutes > 0 && Soonest >= Opens)
		{
			return Soonest;
		}
		return Between(Roll(Seed, Day, Row.Name), std::max(Opens, Soonest), StartOfDay(Day) + Row.ToMinute);
	}

	FMinute WalkMinutes(const FSetup& Setup, int Person, double Centimetres)
	{
		if (!IsPerson(Setup, Person) || Setup.RealMinutesPerGameDay <= 0.f)
		{
			return 0;
		}
		const double Speed = static_cast<double>(Setup.People[static_cast<size_t>(Person)].WalkCmPerSec);
		if (!(Speed > 0.0) || !(Centimetres > 0.0))
		{
			return 0; // also a pace or a way that is "not a number"
		}
		const double RealSeconds = Centimetres / Speed;
		const double MinutesPerRealSecond = static_cast<double>(MinutesPerDay) / (static_cast<double>(Setup.RealMinutesPerGameDay) * 60.0);
		const double Minutes = std::ceil(RealSeconds * MinutesPerRealSecond);
		// A way that isn't a real distance (the game's "no path" is the biggest number there is)
		// gives more minutes than a whole number holds, and turning that into one is undefined
		// in C++. Nobody walks that: it counts as no walk, like a way of nothing.
		if (!(Minutes < MaxWalkMinutes))
		{
			return 0;
		}
		return static_cast<FMinute>(Minutes);
	}

	std::vector<FCue> PlanKnocks(const FSetup& Setup, int Person, FMinute KnockMinute, FMinute LeaveMinute, double WalkCentimetres)
	{
		if (!IsPerson(Setup, Person))
		{
			return {};
		}
		std::vector<FCue> Cues = {
			{ ECue::WalksIn, KnockMinute - WalkMinutes(Setup, Person, WalkCentimetres) },
			{ ECue::Knocks, KnockMinute },
		};
		if (LeaveMinute == Never)
		{
			// A planned visit on its way: its wait only starts when it steps up, so there is
			// no minute to give up on yet. Plan again after StepUp for the rest.
			return Cues;
		}
		const FMinute Again = Setup.People[static_cast<size_t>(Person)].KnockAgainMinutes;
		for (FMinute Next = KnockMinute + Again; Again > 0 && Next < LeaveMinute; Next += Again)
		{
			Cues.push_back({ ECue::KnocksAgain, Next });
		}
		Cues.push_back({ ECue::GivesUp, std::max(KnockMinute, LeaveMinute) });
		return Cues;
	}

	FCaller CallerFromVisit(const FSetup& Setup, int Visit, FMinute VisitMinute, int Id)
	{
		FCaller Caller;
		Caller.Id = Id;
		Caller.Person = IsVisit(Setup, Visit) ? Setup.Visits[static_cast<size_t>(Visit)].Person : -1;
		Caller.VisitMinute = VisitMinute;
		Caller.LeaveMinute = Never;
		return Caller;
	}

	void StepUp(const FSetup& Setup, FCaller& Caller, int Visit, FMinute Now)
	{
		if (Caller.LeaveMinute == Never && IsVisit(Setup, Visit))
		{
			Caller.LeaveMinute = Now + Setup.Visits[static_cast<size_t>(Visit)].WaitMinutes;
		}
	}

	int AtTheDoor(const std::vector<FCaller>& Callers, FMinute Now)
	{
		int First = -1;
		for (size_t Index = 0; Index < Callers.size(); ++Index)
		{
			if (!IsHere(Callers[Index], Now))
			{
				continue;
			}
			const FCaller& Caller = Callers[Index];
			const FCaller* Best = First < 0 ? nullptr : &Callers[static_cast<size_t>(First)];
			if (Best == nullptr || Caller.VisitMinute < Best->VisitMinute
				|| (Caller.VisitMinute == Best->VisitMinute && Caller.Id < Best->Id))
			{
				First = static_cast<int>(Index);
			}
		}
		return First;
	}

	EWait WaitsWhere(const FSetup& Setup, const std::vector<FCaller>& Callers, int Caller, FMinute Now)
	{
		if (Caller < 0 || Caller >= static_cast<int>(Callers.size()) || !IsPerson(Setup, Callers[static_cast<size_t>(Caller)].Person))
		{
			return EWait::Stairs;
		}
		const int Who = Callers[static_cast<size_t>(Caller)].Person;
		const FPerson& Person = Setup.People[static_cast<size_t>(Who)];
		const bool bPoliceHere = std::any_of(Callers.begin(), Callers.end(), [&Setup, Now](const FCaller& Other)
		{
			return IsHere(Other, Now) && IsPerson(Setup, Other.Person) && Setup.People[static_cast<size_t>(Other.Person)].bPolice;
		});
		if (!bPoliceHere || Person.IfBusy != EWait::Behind)
		{
			return Person.IfBusy;
		}
		// Everyone makes room for a deputy, except someone with a sign of their own for him
		// that isn't waiting on the stairs: Mitch nods, and has to be seen doing it.
		bool bOwnSign = false;
		for (const FReaction& Reaction : Setup.Reactions)
		{
			if (Reaction.Person == Who && Reaction.Trigger == ETrigger::Police)
			{
				if (Reaction.bWaitsOnStairs)
				{
					return EWait::Stairs;
				}
				bOwnSign = true;
			}
		}
		return bOwnSign ? Person.IfBusy : EWait::Stairs;
	}

	int React(const FSetup& Setup, int Person, EPlace Where, const FScene& Scene, const std::vector<int>& Done)
	{
		if (IsAway(Where))
		{
			return -1;
		}
		int Best = -1;
		for (size_t Index = 0; Index < Setup.Reactions.size(); ++Index)
		{
			const FReaction& Reaction = Setup.Reactions[Index];
			const bool bApplies = Reaction.Person == Person && (Reaction.bAnywhere || Reaction.Where == Where)
				&& IsEnough(Reaction.Trigger, Value(Reaction.Trigger, Scene), Reaction.AtLeast)
				&& std::find(Done.begin(), Done.end(), static_cast<int>(Index)) == Done.end();
			if (bApplies && (Best < 0 || Reaction.Priority > Setup.Reactions[static_cast<size_t>(Best)].Priority))
			{
				Best = static_cast<int>(Index);
			}
		}
		return Best;
	}

	int DayOf(FMinute Minute)
	{
		return static_cast<int>(Minute / MinutesPerDay) + 1;
	}

	FMinute StartOfDay(int Day)
	{
		return static_cast<FMinute>(Day - 1) * MinutesPerDay;
	}

	int FindName(const char* const* Names, int Count, const char* Name)
	{
		for (int Index = 0; Index < Count; ++Index)
		{
			if (std::strcmp(Names[Index], Name) == 0)
			{
				return Index;
			}
		}
		return -1;
	}
}
