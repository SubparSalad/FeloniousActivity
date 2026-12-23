// Automated tests for the people outside the door: routines, visits, who is at
// the door, and signs. They read the real tables in Data/Hallway and play the
// real selling code's knocks, so they also check that the two fit together.
// Run them with: bash Tools/test-sim.sh

#include "EconomyData.h"
#include "HallwayData.h"
#include "HeatData.h"
#include "PlantData.h"
#include "TestFramework.h"

#include "Economy/EconomyModel.h"
#include "Hallway/HallwayEconomy.h"
#include "Hallway/HallwayModel.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <map>
#include <regex>
#include <set>
#include <sstream>
#include <string>
#include <vector>

using namespace HallwaySim;

namespace
{
	std::string RepoRoot()
	{
		const char* FromEnvironment = std::getenv("SIM_REPO_ROOT");
		return FromEnvironment ? FromEnvironment : ".";
	}

	std::string ReadText(const std::string& Path)
	{
		std::ifstream File(Path);
		std::stringstream Text;
		Text << File.rdbuf();
		return Text.str();
	}

	const SimTest::FHallwayData& FullLoad()
	{
		static const SimTest::FHallwayData Loaded = SimTest::LoadHallwayData(RepoRoot() + "/Data", "FullDemo");
		return Loaded;
	}

	const SimTest::FHallwayData& VersionOneLoad()
	{
		static const SimTest::FHallwayData Loaded = SimTest::LoadHallwayData(RepoRoot() + "/Data", "VersionOne");
		return Loaded;
	}

	const FSetup& Full()
	{
		return FullLoad().Setup;
	}

	int Who(const FSetup& Setup, const char* Name)
	{
		const int Index = FindPerson(Setup, Name);
		EXPECT_TRUE(Index >= 0, std::string("person row missing: ") + Name);
		return Index;
	}

	int VisitNamed(const FSetup& Setup, const std::string& Name)
	{
		for (size_t Index = 0; Index < Setup.Visits.size(); ++Index)
		{
			if (Setup.Visits[Index].Name == Name)
			{
				return static_cast<int>(Index);
			}
		}
		EXPECT_TRUE(false, "visit row missing: " + Name);
		return -1;
	}

	int RoutineNamed(const FSetup& Setup, const std::string& Name)
	{
		for (size_t Index = 0; Index < Setup.Routines.size(); ++Index)
		{
			if (Setup.Routines[Index].Name == Name)
			{
				return static_cast<int>(Index);
			}
		}
		EXPECT_TRUE(false, "routine row missing: " + Name);
		return -1;
	}

	std::string ReactionName(const FSetup& Setup, int Index)
	{
		return Index < 0 || Index >= static_cast<int>(Setup.Reactions.size()) ? "none" : Setup.Reactions[static_cast<size_t>(Index)].Name;
	}

	FMinute At(int Day, double Hour)
	{
		return static_cast<FMinute>(Day - 1) * MinutesPerDay + static_cast<FMinute>(std::lround(Hour * 60.0));
	}

	int ClockOf(FMinute Minute)
	{
		return static_cast<int>(Minute % MinutesPerDay);
	}

	bool Mentions(const std::vector<std::string>& Problems, const std::string& Word)
	{
		return std::any_of(Problems.begin(), Problems.end(), [&Word](const std::string& Problem) { return Problem.find(Word) != std::string::npos; });
	}

	// A small made-up floor, so the rules can be tested apart from the tuned tables.
	FSetup SmallFloor()
	{
		FSetup Setup;
		Setup.RealMinutesPerGameDay = 24.f; // one game minute is one real second
		Setup.StartDayOfWeek = 0;
		FPerson Buyer;
		Buyer.Name = "Buyer";
		Buyer.WalkCmPerSec = 100.f;
		Buyer.KnockAgainMinutes = 20;
		FPerson Neighbor = Buyer;
		Neighbor.Name = "Neighbor";
		Neighbor.ComesFrom = EFrom::Unit4A;
		Neighbor.IfBusy = EWait::Home;
		FPerson Officer = Buyer;
		Officer.Name = "Officer";
		Officer.IfBusy = EWait::Stairs;
		Officer.bPolice = true;
		Setup.People = { Buyer, Neighbor, Officer };
		return Setup;
	}

	FVisit NeighborVisit(int FromMinute, int ToMinute)
	{
		FVisit Visit;
		Visit.Name = "Visit";
		Visit.Person = 1;
		Visit.Cause = ECause::NeighborComment;
		Visit.FromMinute = FromMinute;
		Visit.ToMinute = ToMinute;
		Visit.Spot = ESpot::Door;
		Visit.WaitMinutes = 10;
		return Visit;
	}
}

// ---------------------------------------------------------------------------
// The data tables

SIM_TEST("the hallway tables load for both presets, and every name in them is one the hallway model knows")
{
	for (const SimTest::FHallwayData* Load : { &FullLoad(), &VersionOneLoad() })
	{
		for (const std::string& Problem : Load->Problems)
		{
			EXPECT_TRUE(false, Problem);
		}
		for (const std::string& Problem : ValidateSetup(Load->Setup))
		{
			EXPECT_TRUE(false, Problem);
		}
	}
	EXPECT_TRUE(Full().People.size() >= 13 && !Full().Routines.empty() && !Full().Visits.empty() && !Full().Reactions.empty(),
		"the full demo has people, routines, visits and reactions");
}

SIM_TEST("version one only needs its three regulars: no routines, no other visits and no signs")
{
	const FSetup& Setup = VersionOneLoad().Setup;
	EXPECT_TRUE(Setup.People.size() == 3, "Lenny, Kai and Nadia");
	EXPECT_TRUE(Setup.Routines.empty() && Setup.Visits.empty() && Setup.Reactions.empty(), "everything else waits for version two");
}

SIM_TEST("everyone who buys has a row in DT_HallPeople, in both presets")
{
	for (const char* Preset : { "VersionOne", "FullDemo" })
	{
		const SimTest::FEconomyData Selling = SimTest::LoadEconomyData(RepoRoot() + "/Data", Preset);
		const SimTest::FHallwayData Hall = SimTest::LoadHallwayData(RepoRoot() + "/Data", Preset);
		for (const EconomySim::FCustomer& Customer : Selling.Setup.Customers)
		{
			EXPECT_TRUE(FindPerson(Hall.Setup, Customer.Name) >= 0, std::string(Preset) + ": " + Customer.Name + " knocks, so DT_HallPeople needs them");
		}
	}
}

SIM_TEST("every heat response has someone to act it out, whatever Doreen thinks of you")
{
	for (int Response = 0; Response < HeatSim::ResponseCount; ++Response)
	{
		const std::string Name = HeatSim::ResponseNames[Response];
		if (Name == "None")
		{
			continue;
		}
		const int Cause = FindName(CauseNames, CauseCount, Name.c_str());
		EXPECT_TRUE(Cause >= 0, Name + " is a cause the hallway model knows");
		for (EMood Mood : { EMood::Friendly, EMood::NotFriendly })
		{
			EXPECT_TRUE(!PlanVisits(Full(), static_cast<ECause>(Cause < 0 ? 0 : Cause), At(5, 7), Mood, 1).empty(),
				Name + " brings someone when Doreen is " + MoodNames[static_cast<int>(Mood)]);
		}
	}
}

// ---------------------------------------------------------------------------
// Catching mistakes in the data

SIM_TEST("the setup check finds a neighbor sent to your door while her routine has her out")
{
	FSetup Setup = SmallFloor();
	Setup.Visits.push_back(NeighborVisit(11 * 60, 12 * 60));
	EXPECT_TRUE(ValidateSetup(Setup).empty(), "fine while she has no routine");

	FRoutine Walk;
	Walk.Name = "Walk";
	Walk.Person = 1;
	Walk.Days = EDays::Sunday;
	Walk.FromMinute = 12 * 60 + 10;
	Walk.ToMinute = 13 * 60;
	Walk.Place = EPlace::Out;
	Setup.Routines = { Walk };
	EXPECT_TRUE(ValidateSetup(Setup).empty(), "fine when she leaves after the visit");
	Setup.Routines[0].VaryMinutes = 15;
	EXPECT_TRUE(Mentions(ValidateSetup(Setup), "Walk"), "caught when an early start could overlap it");
	Setup.Routines[0].Place = EPlace::Peephole;
	EXPECT_TRUE(ValidateSetup(Setup).empty(), "fine when she is only at her peephole");
}

SIM_TEST("the setup check follows a wait past midnight into the next day's routines")
{
	FSetup Setup = SmallFloor();
	Setup.Visits.push_back(NeighborVisit(23 * 60, 23 * 60 + 50));
	Setup.Visits[0].WaitMinutes = 30;

	FRoutine Bed;
	Bed.Name = "Bed";
	Bed.Person = 1;
	Bed.Days = EDays::Sunday;
	Bed.FromMinute = 20;
	Bed.ToMinute = 6 * 60;
	Bed.Place = EPlace::Asleep;
	Setup.Routines = { Bed };
	EXPECT_TRUE(ValidateSetup(Setup).empty(), "fine when the wait ends at 0:20, as she goes to bed");
	Setup.Routines[0].VaryMinutes = 1;
	EXPECT_TRUE(Mentions(ValidateSetup(Setup), "Bed"), "caught when bedtime can come before the wait ends");

	Setup.Routines[0].VaryMinutes = 0;
	Setup.Routines[0].FromMinute = 0;
	Setup.Visits[0].ToMinute = 23 * 60 + 30;
	EXPECT_TRUE(ValidateSetup(Setup).empty(), "fine when the wait ends on midnight itself");

	// The one she walks in with is looked at the same way.
	Setup.Visits[0].ToMinute = 23 * 60 + 50;
	Setup.Visits[0].With = 1;
	Setup.Visits[0].Person = 0;
	EXPECT_TRUE(Mentions(ValidateSetup(Setup), "Bed"), "and for whoever comes along");
}

SIM_TEST("the setup check counts the minute a note is slid under the door")
{
	FSetup Setup = SmallFloor();
	Setup.Visits.push_back(NeighborVisit(11 * 60, 12 * 60));
	Setup.Visits[0].Spot = ESpot::UnderDoor;
	Setup.Visits[0].WaitMinutes = 0;

	FRoutine Walk;
	Walk.Name = "Walk";
	Walk.Person = 1;
	Walk.Days = EDays::Sunday;
	Walk.FromMinute = 12 * 60;
	Walk.ToMinute = 13 * 60;
	Walk.Place = EPlace::Out;
	Setup.Routines = { Walk };
	EXPECT_TRUE(Mentions(ValidateSetup(Setup), "Walk"), "she can't leave on the minute she may still be at the door");
	Setup.Routines[0].FromMinute = 12 * 60 + 1;
	EXPECT_TRUE(ValidateSetup(Setup).empty(), "a minute later is fine");

	// Somebody who knocks and isn't answered slides their note, or lets themselves in, when the wait ends.
	Setup.Visits[0].Spot = ESpot::Door;
	Setup.Visits[0].WaitMinutes = 30;
	Setup.Routines[0].FromMinute = 12 * 60 + 30;
	EXPECT_TRUE(ValidateSetup(Setup).empty(), "fine for someone who just leaves as she goes out");
	for (const ENoAnswer Last : { ENoAnswer::Note, ENoAnswer::OwnKey })
	{
		Setup.Visits[0].IfNoAnswer = Last;
		EXPECT_TRUE(Mentions(ValidateSetup(Setup), "Walk"), "one more minute for the note or the key");
	}
}

SIM_TEST("the setup check finds two routines that put one person in two places")
{
	FSetup Setup = SmallFloor();
	FRoutine First;
	First.Name = "First";
	First.Person = 1;
	First.Days = EDays::Weekdays;
	First.FromMinute = 600;
	First.ToMinute = 660;
	First.Place = EPlace::Hallway;
	FRoutine Second = First;
	Second.Name = "Second";
	Second.Days = EDays::Friday;
	Second.FromMinute = 670;
	Second.ToMinute = 700;
	Setup.Routines = { First, Second };
	EXPECT_TRUE(ValidateSetup(Setup).empty(), "ten minutes apart is fine");
	Setup.Routines[0].VaryMinutes = 6;
	Setup.Routines[1].VaryMinutes = 6;
	EXPECT_TRUE(Mentions(ValidateSetup(Setup), "Second"), "but not if each can move six minutes");
	Setup.Routines[1].Days = EDays::Weekend;
	EXPECT_TRUE(ValidateSetup(Setup).empty(), "and it's fine on different days");
}

SIM_TEST("the setup check finds bad hours, missing people and a story visit without a day")
{
	FSetup Setup = SmallFloor();
	Setup.Visits.push_back(NeighborVisit(700, 650));
	EXPECT_TRUE(!ValidateSetup(Setup).empty(), "a window that ends before it starts");
	Setup.Visits[0] = NeighborVisit(600, 25 * 60);
	EXPECT_TRUE(!ValidateSetup(Setup).empty(), "a window past midnight");
	Setup.Visits[0] = NeighborVisit(600, 650);
	Setup.Visits[0].Person = 9;
	EXPECT_TRUE(!ValidateSetup(Setup).empty(), "a visit by nobody");
	Setup.Visits[0] = NeighborVisit(600, 650);
	Setup.Visits[0].Cause = ECause::StoryDay;
	EXPECT_TRUE(!ValidateSetup(Setup).empty(), "a story visit needs its day");
	Setup.Visits[0].Day = 3;
	EXPECT_TRUE(ValidateSetup(Setup).empty(), "and is fine with one");
	Setup.Visits[0].Cause = ECause::RentDue;
	EXPECT_TRUE(!ValidateSetup(Setup).empty(), "a day means nothing on any other visit");
	Setup = SmallFloor();
	Setup.People[0].WalkCmPerSec = 0.f;
	EXPECT_TRUE(!ValidateSetup(Setup).empty(), "someone who can't walk");
	Setup = SmallFloor();
	Setup.RealMinutesPerGameDay = 0.f;
	EXPECT_TRUE(!ValidateSetup(Setup).empty(), "a day with no length");
}

// ---------------------------------------------------------------------------
// Routines

SIM_TEST("Doreen's day: the paper, her route on weekdays, her sister on Sunday, the peephole every evening, then bed")
{
	const FSetup& Setup = Full();
	const int Doreen = Who(Setup, "Doreen");
	for (std::uint64_t Seed : { 1ull, 2ull, 99ull })
	{
		for (int Day = 1; Day <= 28; ++Day)
		{
			const int Weekday = (Setup.StartDayOfWeek + Day - 1) % DaysPerWeek;
			const auto Is = [&](double Hour) { return WhereIs(Setup, Doreen, At(Day, Hour), 0, Seed); };
			const std::string Label = "day " + std::to_string(Day);
			EXPECT_TRUE(Is(3) == EPlace::Asleep, Label + ": asleep at 3 a.m.");
			EXPECT_TRUE(Is(7.4) == EPlace::Hallway, Label + ": out for the paper before half past seven");
			EXPECT_TRUE(Is(12) == (Weekday < 5 || Weekday == 6 ? EPlace::Out : EPlace::Home), Label + ": at noon");
			EXPECT_TRUE(Is(15) == EPlace::Home, Label + ": home in the afternoon");
			EXPECT_TRUE(Is(20) == EPlace::Peephole, Label + ": at her peephole in the evening");
			EXPECT_TRUE(Is(23.5) == EPlace::Asleep, Label + ": in bed by half past eleven");
		}
	}
}

SIM_TEST("someone who doesn't live on the floor is out when nothing has them there")
{
	const FSetup& Setup = Full();
	EXPECT_TRUE(WhereIs(Setup, Who(Setup, "Pruitt"), At(2, 14), 0, 1) == EPlace::Out, "Mr. Pruitt isn't on the floor at 2 p.m.");
	int Routine = 7;
	EXPECT_TRUE(WhereIs(Setup, Who(Setup, "Lenny"), At(2, 14), 0, 1, &Routine) == EPlace::Out && Routine == -1, "and Lenny has no routine at all");
	EXPECT_TRUE(WhereIs(Setup, 99, At(2, 14), 0, 1) == EPlace::Out, "nobody is out");
}

SIM_TEST("a day's times move a little from day to day, stay inside VaryMinutes, and are the same every time you ask")
{
	const FSetup& Setup = Full();
	const int Watch = RoutineNamed(Setup, "Doreen_Watch");
	const FRoutine& Row = Setup.Routines[static_cast<size_t>(Watch)];
	std::set<FMinute> Starts;
	for (int Day = 1; Day <= 40; ++Day)
	{
		const std::vector<FStay> First = PlanDay(Setup, Day, 0, 5);
		const std::vector<FStay> Again = PlanDay(Setup, Day, 0, 5);
		EXPECT_TRUE(First.size() == Again.size() && !First.empty(), "the same day twice");
		for (size_t Index = 0; Index < First.size() && Index < Again.size(); ++Index)
		{
			EXPECT_TRUE(First[Index].Routine == Again[Index].Routine && First[Index].From == Again[Index].From && First[Index].To == Again[Index].To, "with the same times");
			EXPECT_TRUE(Index == 0 || First[Index - 1].From <= First[Index].From, "earliest first");
			if (First[Index].Routine == Watch)
			{
				const int From = ClockOf(First[Index].From);
				EXPECT_LE(std::abs(From - Row.FromMinute), Row.VaryMinutes, "her watch starts within VaryMinutes");
				EXPECT_TRUE(First[Index].To - First[Index].From == Row.ToMinute - Row.FromMinute, "and lasts as long as the row says");
				Starts.insert(From);
			}
		}
	}
	EXPECT_GT(Starts.size(), size_t{ 4 }, "different starts in forty days");
}

SIM_TEST("adding a row to a table never moves anybody else's time")
{
	const FSetup& Setup = Full();
	FSetup More = Setup;
	FRoutine Extra = Setup.Routines[0];
	Extra.Name = "Someone_New";
	Extra.Person = Who(Setup, "Lenny");
	More.Routines.insert(More.Routines.begin(), Extra);
	FVisit NewVisit = Setup.Visits[0];
	NewVisit.Name = "Something_New";
	More.Visits.insert(More.Visits.begin(), NewVisit);
	for (int Day = 1; Day <= 14; ++Day)
	{
		std::map<std::string, FMinute> Before;
		for (const FStay& Stay : PlanDay(Setup, Day, 3, 11))
		{
			Before[Setup.Routines[static_cast<size_t>(Stay.Routine)].Name] = Stay.From;
		}
		for (const FStay& Stay : PlanDay(More, Day, 3, 11))
		{
			const std::string& Name = More.Routines[static_cast<size_t>(Stay.Routine)].Name;
			EXPECT_TRUE(Name == "Someone_New" || Before[Name] == Stay.From, Name + " kept its time on day " + std::to_string(Day));
		}
	}
	for (size_t Index = 0; Index < Setup.Visits.size(); ++Index)
	{
		EXPECT_TRUE(PlanVisit(Setup, static_cast<int>(Index), At(4, 7), 11) == PlanVisit(More, static_cast<int>(Index) + 1, At(4, 7), 11),
			Setup.Visits[Index].Name + " kept its time");
	}
}

SIM_TEST("more patrol cars pass the window as heat climbs, and never fewer")
{
	const FSetup& Setup = Full();
	const int Deputy = Who(Setup, "Deputy");
	const auto Cars = [&](int Level)
	{
		int Count = 0;
		for (const FStay& Stay : PlanDay(Setup, 6, Level, 1))
		{
			const FRoutine& Row = Setup.Routines[static_cast<size_t>(Stay.Routine)];
			Count += Row.Person == Deputy && Row.Place == EPlace::Street ? 1 : 0;
		}
		return Count;
	};
	EXPECT_TRUE(Cars(0) == 1, "one car on a calm evening");
	for (size_t Level = 1; Level < FullLoad().HeatLevels.size(); ++Level)
	{
		EXPECT_GE(Cars(static_cast<int>(Level)), Cars(static_cast<int>(Level) - 1), "cars at " + FullLoad().HeatLevels[Level]);
	}
	EXPECT_GE(Cars(3), 4, "four on the street once you're watched");
}

// ---------------------------------------------------------------------------
// Visits

SIM_TEST("a visit happens inside its window, after its cause, today if there is time and tomorrow if not")
{
	FSetup Setup = SmallFloor();
	Setup.Visits.push_back(NeighborVisit(14 * 60, 15 * 60));
	Setup.Visits[0].AfterMinutes = 30;
	std::set<FMinute> Times;
	for (std::uint64_t Seed = 1; Seed <= 200; ++Seed)
	{
		const FMinute Early = PlanVisit(Setup, 0, At(2, 7), Seed);
		EXPECT_TRUE(Early >= At(2, 14) && Early <= At(2, 15), "decided at 7 a.m., it happens the same afternoon");
		Times.insert(Early);
		const FMinute Late = PlanVisit(Setup, 0, At(2, 14.25), Seed);
		EXPECT_TRUE(Late >= At(2, 14.75) && Late <= At(2, 15), "decided at 14:15, it waits its thirty minutes");
		const FMinute Missed = PlanVisit(Setup, 0, At(2, 14.75), Seed);
		EXPECT_TRUE(Missed >= At(3, 14) && Missed <= At(3, 15), "decided at 14:45, it is too late today");
	}
	EXPECT_GT(Times.size(), size_t{ 30 }, "it uses the whole window");
	Setup.Visits[0].bTodayOnly = true;
	EXPECT_TRUE(PlanVisit(Setup, 0, At(2, 14.75), 1) == Never, "a visit for today only never happens tomorrow");
	EXPECT_TRUE(PlanVisit(Setup, 5, At(2, 7), 1) == Never, "a visit that isn't in the table never happens");
}

SIM_TEST("a story visit answers only on its own day, and a neighbor's visits follow her mood")
{
	const FSetup& Setup = Full();
	const auto Names = [&Setup](ECause Cause, FMinute Minute, EMood Mood)
	{
		std::set<std::string> Found;
		for (const FPlannedVisit& Planned : PlanVisits(Setup, Cause, Minute, Mood, 3))
		{
			Found.insert(Setup.Visits[static_cast<size_t>(Planned.Visit)].Name);
		}
		return Found;
	};
	EXPECT_TRUE(Names(ECause::StoryDay, At(3, 0), EMood::NotFriendly) == std::set<std::string>{ "Doreen_Welcome" }, "banana bread on day 3");
	EXPECT_TRUE(Names(ECause::StoryDay, At(4, 0), EMood::NotFriendly).empty(), "nothing on day 4");
	EXPECT_TRUE(Names(ECause::StoryDay, At(12, 0), EMood::Friendly) == std::set<std::string>{ "Rival_Card" }, "the card on day 12");
	EXPECT_TRUE(Names(ECause::StoryDay, At(7, 0), EMood::Friendly) == std::set<std::string>{ "Kai_Breakfast" }, "Kai drops by on the first Sunday");
	EXPECT_TRUE(Names(ECause::StoryDay, At(14, 0), EMood::Friendly) == std::set<std::string>{ "Kai_Again" }, "and on the next one, as he said");
	EXPECT_TRUE(Names(ECause::Delivery, At(5, 7), EMood::Any) == std::set<std::string>{ "Driver_Box" }, "a delivery brings the driver");
	EXPECT_TRUE(Names(ECause::PowerOutage, At(10, 20), EMood::Friendly) == std::set<std::string>{ "Doreen_Outage" }, "in an outage a friendly Doreen comes over with a flashlight");
	EXPECT_TRUE(Names(ECause::PowerOutage, At(10, 20), EMood::NotFriendly) == std::set<std::string>{ "Doreen_OutageNote" }, "and otherwise she writes");
	EXPECT_TRUE(Names(ECause::NeighborComment, At(5, 7), EMood::Friendly) == std::set<std::string>{ "Doreen_Comment" }, "a friendly Doreen knocks");
	EXPECT_TRUE(Names(ECause::NeighborComment, At(5, 7), EMood::NotFriendly) == std::set<std::string>{ "Doreen_CommentNote" }, "and otherwise she writes");
}

SIM_TEST("the story's times hold: the inspection on its hour, the car in the afternoon, Doreen's note after it, the card before anyone is up")
{
	const FSetup& Setup = Full();
	const SimTest::FHeatDataLoad Heat = SimTest::LoadHeatData(RepoRoot() + "/Data", "FullDemo");
	const int WakeUp = 7 * 60;
	for (std::uint64_t Seed = 1; Seed <= 100; ++Seed)
	{
		EXPECT_TRUE(PlanVisit(Setup, VisitNamed(Setup, "Inspection_Visit"), At(8, 7), Seed) == At(8, Heat.Data.Responses.InspectionHour),
			"the inspector knocks at InspectionHour, on the day the heat model says");
		const FMinute Car = PlanVisit(Setup, VisitNamed(Setup, "Patrol_Slows"), At(5, 7), Seed);
		EXPECT_TRUE(ClockOf(Car) >= 12 * 60 && ClockOf(Car) < 18 * 60 && DayOf(Car) == 5, "a patrol car slows down this afternoon");
		const FMinute Note = PlanVisit(Setup, VisitNamed(Setup, "Doreen_PatrolNote"), Car, Seed);
		EXPECT_TRUE(Note > Car && DayOf(Note) == 5 && ClockOf(Note) < 18 * 60, "and Doreen's note about this afternoon comes after it, before evening");
		EXPECT_LT(ClockOf(PlanVisit(Setup, VisitNamed(Setup, "Rival_Card"), At(12, 0), Seed)), WakeUp, "the rival's card is there when you wake");
		const FMinute Knock = PlanVisit(Setup, VisitNamed(Setup, "Deputy_Visit"), At(9, 7), Seed);
		const FMinute After = PlanVisit(Setup, VisitNamed(Setup, "Doreen_AfterWarm"), Knock + 30, Seed);
		EXPECT_TRUE(DayOf(Knock) == 9 && ClockOf(Knock) >= 18 * 60, "the deputy says good evening");
		EXPECT_TRUE(DayOf(After) == 9 && After > Knock + 30, "and Doreen's note comes the same night, after he has gone");
	}
}

SIM_TEST("a visit that names a delay comes that long after its cause, on the minute, when its window is open")
{
	// The rule, on a made-up row whose window is 14:00 to 15:00.
	FSetup Setup = SmallFloor();
	Setup.Visits.push_back(NeighborVisit(14 * 60, 15 * 60));
	Setup.Visits[0].AfterMinutes = 10;
	Setup.Visits[0].bTodayOnly = true;
	FSetup NoDelay = Setup;
	NoDelay.Visits[0].AfterMinutes = 0;
	std::set<FMinute> FromTheMorning;
	std::set<FMinute> WithNoDelay;
	for (std::uint64_t Seed = 1; Seed <= 200; ++Seed)
	{
		EXPECT_TRUE(PlanVisit(Setup, 0, At(2, 14.25), Seed) == At(2, 14.25) + 10, "caused at 14:15, it comes at 14:25, whatever the dice");
		EXPECT_TRUE(PlanVisit(Setup, 0, At(2, 14) - 10, Seed) == At(2, 14), "caused ten minutes before the window opens, it comes as it opens");
		const FMinute Morning = PlanVisit(Setup, 0, At(2, 9), Seed);
		EXPECT_TRUE(Morning >= At(2, 14) && Morning <= At(2, 15), "caused in the morning, it waits for its window");
		FromTheMorning.insert(Morning);
		const FMinute Whenever = PlanVisit(NoDelay, 0, At(2, 14.25), Seed);
		EXPECT_TRUE(Whenever >= At(2, 14.25) && Whenever <= At(2, 15), "a row that names no delay comes at some minute from its cause on");
		WithNoDelay.insert(Whenever);
	}
	EXPECT_GT(FromTheMorning.size(), size_t{ 30 }, "a cause from before the window leaves the minute to the day's dice");
	EXPECT_GT(WithNoDelay.size(), size_t{ 20 }, "and so does a row that names no delay");
	EXPECT_TRUE(PlanVisit(Setup, 0, At(2, 15) - 10, 1) == At(2, 15), "the last cause that still fits comes on the window's last minute");
	EXPECT_TRUE(PlanVisit(Setup, 0, At(2, 15) - 9, 1) == Never, "a minute later it is too late for a visit that is for today only");
	Setup.Visits[0].bTodayOnly = false;
	const FMinute Tomorrow = PlanVisit(Setup, 0, At(2, 15) - 9, 1);
	EXPECT_TRUE(Tomorrow >= At(3, 14) && Tomorrow <= At(3, 15), "any other visit comes in tomorrow's window instead");

	// The tuned tables: every visit that names a delay keeps to it, whatever the seed. These are
	// Doreen's knock about one visitor too many, her note after the deputy and the like.
	const FSetup& Tuned = Full();
	int Tried = 0;
	for (size_t Index = 0; Index < Tuned.Visits.size(); ++Index)
	{
		const FVisit& Row = Tuned.Visits[Index];
		if (Row.AfterMinutes <= 0 || Row.ToMinute - Row.FromMinute < Row.AfterMinutes)
		{
			continue;
		}
		++Tried;
		const FMinute Cause = At(6, 0) + Row.FromMinute;
		for (std::uint64_t Seed = 1; Seed <= 200; ++Seed)
		{
			const FMinute Comes = PlanVisit(Tuned, static_cast<int>(Index), Cause, Seed);
			if (Comes != Cause + Row.AfterMinutes)
			{
				EXPECT_TRUE(false, Row.Name + " comes " + std::to_string(Comes - Cause) + " minutes after its cause with seed " + std::to_string(Seed)
					+ ", and the table says " + std::to_string(Row.AfterMinutes));
				break;
			}
		}
	}
	EXPECT_GT(Tried, 0, "the tables have visits that answer something a few minutes later");
}

SIM_TEST("whatever hour the inspection is ordered, the notice comes that day with all its warning, and the flyer never before it")
{
	const FSetup& Setup = Full();
	const SimTest::FHeatDataLoad Heat = SimTest::LoadHeatData(RepoRoot() + "/Data", "FullDemo");
	const int Notice = VisitNamed(Setup, "Inspection_Notice");
	const int Flyer = VisitNamed(Setup, "Lobby_Flyer");
	// Heat sends its notice at the wake-up hour, 7. The rival crew's word with the landlord comes at 10.
	for (int Hour = 0; Hour < 24; ++Hour)
	{
		HeatSim::FHeat Home = HeatSim::NewHeat(Heat.Data, 5);
		while (Home.Minute < At(2, Hour))
		{
			HeatSim::AdvanceGameHour(Home, Heat.Data, {});
		}
		const FMinute Ordered = Home.Minute;
		EXPECT_TRUE(HeatSim::OrderInspection(Home, Heat.Data), "the inspection can be ordered at " + std::to_string(Hour));
		for (std::uint64_t Seed = 1; Seed <= 200; ++Seed)
		{
			FMinute NoticeAt = Never;
			FMinute FlyerAt = Never;
			for (const FPlannedVisit& Planned : PlanVisits(Setup, ECause::InspectionNotice, Ordered, EMood::Friendly, Seed))
			{
				NoticeAt = Planned.Visit == Notice ? Planned.Minute : NoticeAt;
				FlyerAt = Planned.Visit == Flyer ? Planned.Minute : FlyerAt;
			}
			bool bRight = NoticeAt >= Ordered && DayOf(NoticeAt) == DayOf(Ordered) && FlyerAt >= NoticeAt && DayOf(FlyerAt) == DayOf(NoticeAt)
				&& HeatSim::InspectionDay(Home) - DayOf(NoticeAt) == Heat.Data.Responses.InspectionDelayDays;
			if (Hour <= 7)
			{
				// Early enough for the usual morning: the notice, then the flyer an hour or so later.
				bRight = bRight && ClockOf(NoticeAt) >= Setup.Visits[static_cast<size_t>(Notice)].FromMinute
					&& ClockOf(NoticeAt) <= Setup.Visits[static_cast<size_t>(Notice)].ToMinute
					&& ClockOf(FlyerAt) >= Setup.Visits[static_cast<size_t>(Flyer)].FromMinute
					&& ClockOf(FlyerAt) <= Setup.Visits[static_cast<size_t>(Flyer)].ToMinute;
			}
			if (!bRight)
			{
				EXPECT_TRUE(false, "ordered at minute " + std::to_string(Ordered) + " with seed " + std::to_string(Seed) + ": notice at "
					+ std::to_string(NoticeAt) + ", flyer at " + std::to_string(FlyerAt) + ", inspection on day " + std::to_string(HeatSim::InspectionDay(Home)));
				break;
			}
		}
	}
}

SIM_TEST("the delivery driver waits nine real seconds at the full demo's day length")
{
	const FSetup& Setup = Full();
	const FVisit& Box = Setup.Visits[static_cast<size_t>(VisitNamed(Setup, "Driver_Box"))];
	const double Seconds = Box.WaitMinutes * static_cast<double>(Setup.RealMinutesPerGameDay) * 60.0 / MinutesPerDay;
	EXPECT_NEAR(Seconds, 9.0, 0.5, "his lines and DT_WeakSpots both say nine seconds");
}

SIM_TEST("before the evening, no two people can want your door at the same time")
{
	const FSetup& Setup = Full();
	constexpr int Evening = 18 * 60; // VisitFirstHour: from here on, the line at the door sorts it out
	for (size_t A = 0; A < Setup.Visits.size(); ++A)
	{
		for (size_t B = A + 1; B < Setup.Visits.size(); ++B)
		{
			const FVisit& One = Setup.Visits[A];
			const FVisit& Two = Setup.Visits[B];
			const auto WantsDoor = [](const FVisit& Visit) { return (Visit.Spot == ESpot::Door || Visit.Spot == ESpot::Inside) && Visit.FromMinute < Evening; };
			// Two story visits can share an hour when their days differ: Kai's two Sundays.
			const bool bDifferentDays = One.Cause == ECause::StoryDay && Two.Cause == ECause::StoryDay && One.Day != Two.Day;
			if (WantsDoor(One) && WantsDoor(Two) && !bDifferentDays)
			{
				EXPECT_TRUE(One.ToMinute + One.WaitMinutes <= Two.FromMinute || Two.ToMinute + Two.WaitMinutes <= One.FromMinute,
					One.Name + " and " + Two.Name + " could meet at your door");
			}
		}
	}
}

// ---------------------------------------------------------------------------
// Knocks

SIM_TEST("walking to the door takes real seconds, so it covers more game minutes on a shorter day")
{
	FSetup Setup = SmallFloor();
	EXPECT_TRUE(WalkMinutes(Setup, 0, 450.0) == 5, "4.5 seconds at a real second a game minute, rounded up");
	Setup.RealMinutesPerGameDay = 12.f;
	EXPECT_TRUE(WalkMinutes(Setup, 0, 450.0) == 9, "twice as many on a day half as long");
	EXPECT_TRUE(WalkMinutes(Setup, 0, 0.0) == 0, "and none for no walk");
}

SIM_TEST("a caller walks in so the first knock is on time, knocks again until they give up, then goes")
{
	const FSetup Setup = SmallFloor();
	const std::vector<FCue> Cues = PlanKnocks(Setup, 0, 1000, 1060, 300.0);
	const std::vector<std::pair<ECue, FMinute>> Expected = {
		{ ECue::WalksIn, 997 }, { ECue::Knocks, 1000 }, { ECue::KnocksAgain, 1020 }, { ECue::KnocksAgain, 1040 }, { ECue::GivesUp, 1060 } };
	EXPECT_TRUE(Cues.size() == Expected.size(), "five cues, and no knock on the minute they give up: got " + std::to_string(Cues.size()));
	for (size_t Index = 0; Index < Expected.size() && Index < Cues.size(); ++Index)
	{
		EXPECT_TRUE(Cues[Index].Cue == Expected[Index].first && Cues[Index].Minute == Expected[Index].second, "cue " + std::to_string(Index));
	}
	FSetup Once = Setup;
	Once.People[0].KnockAgainMinutes = 0;
	EXPECT_TRUE(PlanKnocks(Once, 0, 1000, 1060, 300.0).size() == 3, "someone who knocks once walks in, knocks and gives up");
	EXPECT_TRUE(PlanKnocks(Setup, 9, 1000, 1060, 300.0).empty(), "nobody does nothing");
}

SIM_TEST("a visitor on the way doesn't give up on the minute of the first knock: the wait starts when they step up")
{
	FSetup Setup = SmallFloor();
	Setup.Visits.push_back(NeighborVisit(14 * 60, 15 * 60));
	Setup.Visits[0].WaitMinutes = 30;
	FCaller Caller = CallerFromVisit(Setup, 0, 1000, 1);
	EXPECT_TRUE(Caller.LeaveMinute == Never, "a planned visit has no time to give up until it steps up");
	const std::vector<FCue> OnTheWay = PlanKnocks(Setup, Caller.Person, Caller.VisitMinute, Caller.LeaveMinute, 300.0);
	EXPECT_TRUE(OnTheWay.size() == 2 && OnTheWay[0].Cue == ECue::WalksIn && OnTheWay[0].Minute == 997 && OnTheWay[1].Cue == ECue::Knocks && OnTheWay[1].Minute == 1000,
		"on the way they walk in and knock, and that is all there is to plan: got " + std::to_string(OnTheWay.size()) + " cues");
	for (const FCue& Cue : OnTheWay)
	{
		EXPECT_TRUE(Cue.Cue != ECue::GivesUp, "nobody gives up before their wait has started");
	}
	StepUp(Setup, Caller, 0, 1000);
	const std::vector<FCue> AtDoor = PlanKnocks(Setup, Caller.Person, Caller.VisitMinute, Caller.LeaveMinute, 300.0);
	const std::vector<std::pair<ECue, FMinute>> Expected = { { ECue::WalksIn, 997 }, { ECue::Knocks, 1000 }, { ECue::KnocksAgain, 1020 }, { ECue::GivesUp, 1030 } };
	EXPECT_TRUE(AtDoor.size() == Expected.size(), "once they have stepped up: the knock, a second knock and giving up after the wait: got " + std::to_string(AtDoor.size()) + " cues");
	for (size_t Index = 0; Index < Expected.size() && Index < AtDoor.size(); ++Index)
	{
		EXPECT_TRUE(AtDoor[Index].Cue == Expected[Index].first && AtDoor[Index].Minute == Expected[Index].second, "cue " + std::to_string(Index) + " after stepping up");
	}
}

// ---------------------------------------------------------------------------
// The line at the door

SIM_TEST("first come, first served: the second caller waits, and steps up when the first has gone")
{
	const FSetup Setup = SmallFloor();
	std::vector<FCaller> Callers = { { 2, 0, 1100, 1160 }, { 1, 0, 1060, 1120 } };
	EXPECT_TRUE(AtTheDoor(Callers, 1059) == -1, "nobody before the first knock");
	EXPECT_TRUE(AtTheDoor(Callers, 1060) == 1, "the first");
	EXPECT_TRUE(AtTheDoor(Callers, 1110) == 1, "still the first while they wait");
	EXPECT_TRUE(WaitsWhere(Setup, Callers, 0, 1110) == EWait::Behind, "the second stands behind them");
	EXPECT_TRUE(AtTheDoor(Callers, 1120) == 0, "then the second");
	EXPECT_TRUE(AtTheDoor(Callers, 1160) == -1, "then nobody");
	Callers = { { 7, 0, 1060, 1120 }, { 3, 0, 1060, 1120 } };
	EXPECT_TRUE(AtTheDoor(Callers, 1060) == 1, "on the same minute, the lower id goes first");
}

SIM_TEST("in line at the door: whoever wanted to knock first goes first, whatever number their order has")
{
	const std::vector<FCaller> Callers = { { 5, 0, 1060, 1120 }, { 3, 0, 1100, 1160 } };
	EXPECT_TRUE(AtTheDoor(Callers, 1110) == 0, "order 5 knocked at 1060, so order 3 waits");
}

SIM_TEST("who is in the hallway for an order: anyone due soon, knocking or haggling, each until the selling code says they give up")
{
	const SimTest::FEconomyData Selling = SimTest::LoadEconomyData(RepoRoot() + "/Data", "VersionOne");
	const FSetup& Hall = VersionOneLoad().Setup;
	EconomySim::FEconomy Economy;
	Economy.Minute = 1080;
	const auto Add = [&Economy](int Id, EconomySim::EOrderStatus Status, FMinute Visit, FMinute Leave)
	{
		EconomySim::FOrder Order;
		Order.Id = Id;
		Order.Customer = 0;
		Order.Status = Status;
		Order.VisitMinute = Visit;
		Order.LeaveMinute = Leave;
		Economy.Orders.push_back(Order);
	};
	Add(1, EconomySim::EOrderStatus::Haggling, 1020, 1234); // haggling started late, so they stay past their first wait
	Add(2, EconomySim::EOrderStatus::AtDoor, 1080, 1199);
	Add(3, EconomySim::EOrderStatus::Accepted, 1110, 0);    // half an hour away: walking up
	Add(4, EconomySim::EOrderStatus::Accepted, 1111, 0);    // not yet
	Add(5, EconomySim::EOrderStatus::Texted, 1090, 0);      // nobody said yes
	Add(6, EconomySim::EOrderStatus::Planned, 1090, 0);     // hasn't even texted
	const std::vector<FCaller> Callers = CallersFromOrders(Hall, Economy, Selling.Setup, 30);
	const std::vector<std::pair<int, FMinute>> Expected = { { 1, 1234 }, { 2, 1199 }, { 3, 1110 + Selling.Setup.Rules.DoorWaitMinutes } };
	EXPECT_TRUE(Callers.size() == Expected.size(), "three of the six: got " + std::to_string(Callers.size()));
	for (size_t Index = 0; Index < Callers.size() && Index < Expected.size(); ++Index)
	{
		EXPECT_TRUE(Callers[Index].Id == Expected[Index].first && Callers[Index].LeaveMinute == Expected[Index].second,
			"order " + std::to_string(Expected[Index].first) + " waits until " + std::to_string(Expected[Index].second)
				+ ", got " + std::to_string(Callers[Index].LeaveMinute));
	}
}

SIM_TEST("police and customers never meet at your door")
{
	const FSetup Setup = SmallFloor();
	const std::vector<FCaller> BuyerFirst = { { 1, 0, 1080, 1140 }, { 2, 2, 1100, 1130 } };
	EXPECT_TRUE(AtTheDoor(BuyerFirst, 1105) == 0, "a deputy lets the customer finish");
	EXPECT_TRUE(WaitsWhere(Setup, BuyerFirst, 1, 1105) == EWait::Stairs, "by the stairs");
	const std::vector<FCaller> OfficerFirst = { { 1, 0, 1110, 1170 }, { 2, 2, 1100, 1130 }, { 3, 1, 1105, 1125 } };
	EXPECT_TRUE(AtTheDoor(OfficerFirst, 1115) == 1, "the deputy is at the door");
	EXPECT_TRUE(WaitsWhere(Setup, OfficerFirst, 0, 1115) == EWait::Stairs, "a customer who would stand behind goes back to the stairs");
	EXPECT_TRUE(WaitsWhere(Setup, OfficerFirst, 2, 1115) == EWait::Home, "and the neighbor goes home");
	EXPECT_TRUE(WaitsWhere(Setup, OfficerFirst, 0, 1135) == EWait::Behind, "once he has gone, the hallway is anyone's");
}

SIM_TEST("while a deputy is on the floor, someone with a sign of their own for him stays to show it, and everyone else goes back to the stairs")
{
	// A made-up floor. The buyer has no sign for a deputy, Shy's sign is to wait on the
	// stairs, Nodder's is a nod, and Both has one of each.
	FSetup Setup = SmallFloor();
	for (const char* Name : { "Shy", "Nodder", "Both" })
	{
		FPerson Person = Setup.People[0];
		Person.Name = Name;
		Setup.People.push_back(Person); // 3, 4 and 5
	}
	const auto Sign = [](const char* Name, int Person, ETrigger Trigger, bool bWaitsOnStairs)
	{
		FReaction Reaction;
		Reaction.Name = Name;
		Reaction.Person = Person;
		Reaction.Trigger = Trigger;
		Reaction.AtLeast = 1.f;
		Reaction.bWaitsOnStairs = bWaitsOnStairs;
		return Reaction;
	};
	Setup.Reactions = { Sign("Buyer_Smell", 0, ETrigger::Smell, false), Sign("Shy_Police", 3, ETrigger::Police, true),
		Sign("Nodder_Police", 4, ETrigger::Police, false), Sign("Both_Nods", 5, ETrigger::Police, false), Sign("Both_Hides", 5, ETrigger::Police, true) };
	EXPECT_TRUE(ValidateSetup(Setup).empty(), "the made-up floor is a floor the model takes");
	// The deputy (person 2) is at the door from 1100 to 1130, and the other four came up after him.
	const std::vector<FCaller> Callers = { { 1, 2, 1100, 1130 }, { 2, 0, 1105, 1170 }, { 3, 3, 1106, 1170 }, { 4, 4, 1107, 1170 }, { 5, 5, 1108, 1170 } };
	EXPECT_TRUE(AtTheDoor(Callers, 1115) == 0, "the deputy is at the door");
	EXPECT_TRUE(WaitsWhere(Setup, Callers, 1, 1115) == EWait::Stairs, "a buyer with no sign for a deputy goes back to the stairs, whatever else they have a sign for");
	EXPECT_TRUE(WaitsWhere(Setup, Callers, 2, 1115) == EWait::Stairs, "so does one whose sign is to wait on the stairs");
	EXPECT_TRUE(WaitsWhere(Setup, Callers, 3, 1115) == EWait::Behind, "the one whose sign is a nod stays where the player can see it");
	EXPECT_TRUE(WaitsWhere(Setup, Callers, 4, 1115) == EWait::Stairs, "with a sign of each kind, the stairs win");
	for (int Caller = 1; Caller <= 4; ++Caller)
	{
		EXPECT_TRUE(WaitsWhere(Setup, Callers, Caller, 1135) == EWait::Behind, "once he has gone, everyone stands where they always do");
	}
}

SIM_TEST("with a deputy at the door, the tuned tables put everyone where their own sign says: on the stairs, or in view for Mitch's nod")
{
	const FSetup& Setup = Full();
	const SimTest::FCsvTable Signs = SimTest::ReadCsv(RepoRoot() + "/Data/Hallway/DT_HallReactions.csv");
	const size_t TriggerAt = static_cast<size_t>(SimTest::ColumnIndex(Signs, "Trigger"));
	const size_t ActionAt = static_cast<size_t>(SimTest::ColumnIndex(Signs, "Action"));
	int Deputy = -1;
	for (size_t Index = 0; Index < Setup.People.size(); ++Index)
	{
		Deputy = Setup.People[Index].bPolice ? static_cast<int>(Index) : Deputy;
	}
	EXPECT_TRUE(Deputy >= 0, "the full demo has a deputy");
	// He is at the door from 1100 to 1160, and the other one came up ten minutes after him.
	const auto WaitsWithDeputy = [&Setup, Deputy](int Person)
	{
		const std::vector<FCaller> Callers = { { 1, Deputy, 1100, 1160 }, { 2, Person, 1110, 1170 } };
		return WaitsWhere(Setup, Callers, 1, 1115);
	};
	int OnTheStairs = 0;
	int InView = 0;
	for (const std::vector<std::string>& Row : Signs.Rows)
	{
		const auto Loaded = std::find_if(Setup.Reactions.begin(), Setup.Reactions.end(), [&Row](const FReaction& Reaction) { return Reaction.Name == Row[0]; });
		if (Row[TriggerAt] != "Police" || Loaded == Setup.Reactions.end() || Deputy < 0)
		{
			continue;
		}
		const FPerson& Person = Setup.People[static_cast<size_t>(Loaded->Person)];
		const EWait Waits = WaitsWithDeputy(Loaded->Person);
		const bool bSignIsTheStairs = Row[ActionAt] == WaitsOnStairsAction;
		EXPECT_TRUE(Waits == (bSignIsTheStairs ? EWait::Stairs : Person.IfBusy),
			Row[0] + ": the sign is " + Row[ActionAt] + ", but " + Person.Name + " waits at " + WaitNames[static_cast<int>(Waits)]);
		EXPECT_TRUE(bSignIsTheStairs || Person.IfBusy != EWait::Stairs, Row[0] + ": " + Person.Name + " always waits on the stairs, where nobody can see a " + Row[ActionAt]);
		OnTheStairs += bSignIsTheStairs ? 1 : 0;
		InView += bSignIsTheStairs ? 0 : 1;
	}
	EXPECT_TRUE(OnTheStairs > 0 && InView > 0, "the tables have people of both kinds");
	EXPECT_TRUE(Deputy >= 0 && WaitsWithDeputy(Who(Setup, "Undercover")) == EWait::Behind, "Mitch stays behind the deputy, where his nod can be seen: his tell");
	EXPECT_TRUE(Deputy >= 0 && WaitsWithDeputy(Who(Setup, "Pruitt")) == EWait::Stairs, "someone with no sign for a deputy still makes room, as before");
}

SIM_TEST("a planned visit's wait starts when it reaches the door, so a deputy who let a customer finish still gives you the whole thirty seconds")
{
	const FSetup& Setup = Full();
	const int Visit = VisitNamed(Setup, "Deputy_Visit");
	const int Wait = Setup.Visits[static_cast<size_t>(Visit)].WaitMinutes;
	std::vector<FCaller> Callers = { { 1, Who(Setup, "Lenny"), 1080, 1140 }, CallerFromVisit(Setup, Visit, 1090, 1000) };
	EXPECT_TRUE(Callers[1].Person == Who(Setup, "Deputy") && Callers[1].VisitMinute == 1090 && Callers[1].Id == 1000, "the deputy, on time");
	EXPECT_TRUE(AtTheDoor(Callers, 1130) == 0, "Lenny is at the door");
	EXPECT_TRUE(AtTheDoor(Callers, 1140) == 1, "the deputy is still there when Lenny gives up, long after thirty minutes");
	StepUp(Setup, Callers[1], Visit, 1140);
	EXPECT_TRUE(Callers[1].LeaveMinute == 1140 + Wait, "and his wait starts now");
	StepUp(Setup, Callers[1], Visit, 1150);
	EXPECT_TRUE(Callers[1].LeaveMinute == 1140 + Wait, "only once");
	EXPECT_TRUE(AtTheDoor(Callers, 1140 + Wait) == -1, "then he goes too");
}

SIM_TEST("the selling code's own knocks: one person at the door at a time, everyone with an hour of their own gets a turn, and nobody's order moves")
{
	for (const char* Preset : { "VersionOne", "FullDemo" })
	{
		const SimTest::FEconomyData Selling = SimTest::LoadEconomyData(RepoRoot() + "/Data", Preset);
		const FSetup& Hall = std::string(Preset) == "FullDemo" ? Full() : VersionOneLoad().Setup;
		const EconomySim::FMinute Start = Selling.Setup.Rules.WakeUpHour * EconomySim::MinutesPerHour;
		int Knocks = 0;
		int Minutes = 0;
		int WithSomeoneWaiting = 0;
		for (std::uint64_t Seed = 1; Seed <= 10; ++Seed)
		{
			EconomySim::FEvents Events;
			EconomySim::FEconomy Economy = EconomySim::NewEconomy(Selling.Setup, Start, Seed, Events);
			std::map<int, EconomySim::FMinute> Knocked; // order id to the minute they knocked
			std::map<EconomySim::FMinute, int> KnocksAt;
			std::set<int> HadATurn;
			for (EconomySim::FMinute Minute = Start; Minute < Start + 6 * MinutesPerDay; ++Minute)
			{
				Events.clear();
				EconomySim::AdvanceTo(Economy, Selling.Setup, Minute, Events);
				for (const EconomySim::FEvent& Event : Events)
				{
					if (Event.Type == EconomySim::EEventType::VisitorArrived)
					{
						Knocked[Event.OrderId] = Minute;
						++KnocksAt[Minute];
					}
				}
				const std::vector<EconomySim::FOrder> Orders = Economy.Orders;
				for (const EconomySim::FOrder& Order : Orders)
				{
					if (Order.Status == EconomySim::EOrderStatus::Texted)
					{
						EconomySim::AnswerOrder(Economy, Selling.Setup, Order.Id, true, Events);
					}
				}
				const std::vector<FCaller> Callers = CallersFromOrders(Hall, Economy, Selling.Setup, 30);
				const int Front = AtTheDoor(Callers, Minute);
				if (Front >= 0)
				{
					HadATurn.insert(Callers[static_cast<size_t>(Front)].Id);
				}
				int KnockingOrders = 0;
				for (const EconomySim::FOrder& Order : Economy.Orders)
				{
					const bool bKnocking = Order.Status == EconomySim::EOrderStatus::AtDoor;
					KnockingOrders += bKnocking ? 1 : 0;
					const auto Caller = std::find_if(Callers.begin(), Callers.end(), [&Order](const FCaller& One) { return One.Id == Order.Id; });
					const bool bNear = Order.Status == EconomySim::EOrderStatus::Accepted && Order.VisitMinute <= Minute + 30;
					EXPECT_TRUE((Caller != Callers.end()) == (bKnocking || bNear), "a caller for every order due in the next half hour, and no others");
					if (Caller != Callers.end())
					{
						EXPECT_TRUE(Caller->VisitMinute == Order.VisitMinute, "the knock is the economy's");
						EXPECT_TRUE(!bKnocking || Caller->LeaveMinute == Order.LeaveMinute, "and so is giving up");
						EXPECT_TRUE(Caller->Person >= 0 && Hall.People[static_cast<size_t>(Caller->Person)].Name
							== Selling.Setup.Customers[static_cast<size_t>(Order.Customer)].Name, "the right person walks in");
					}
				}
				EXPECT_TRUE((Front >= 0) == (KnockingOrders > 0), "someone is at the door exactly when the economy has someone knocking");
				Minutes += KnockingOrders > 0 ? 1 : 0;
				WithSomeoneWaiting += KnockingOrders > 1 ? 1 : 0;
			}
			// The evening has four hours to knock in, so a fifth customer shares one. Here nobody ever
			// opens the door, and those two give up on the same minute, one of them still in line.
			for (const auto& [Order, Minute] : Knocked)
			{
				EXPECT_TRUE(HadATurn.count(Order) > 0 || KnocksAt[Minute] > 1, "everyone reached the door before giving up, unless they came on the same minute as someone else");
			}
			Knocks += static_cast<int>(Knocked.size());
		}
		EXPECT_GT(Knocks, 20, std::string(Preset) + ": knocks in sixty days");
		EXPECT_GT(Minutes, 0, std::string(Preset) + ": minutes with someone at the door");
		if (std::string(Preset) == "VersionOne")
		{
			EXPECT_GT(WithSomeoneWaiting, 0, "version one really does put two people in the hallway when the first isn't answered");
		}
	}
}

SIM_TEST("in every preset, each regular walks in, knocks on time and knocks again before giving up")
{
	// Spot_VisitorArrive to Spot_Visitor on the studio plan.
	const SimTest::FCsvTable Plan = SimTest::ReadCsv(RepoRoot() + "/docs/level/studio-layout.csv");
	const auto Spot = [&Plan](const std::string& Name)
	{
		const size_t NameAt = static_cast<size_t>(SimTest::ColumnIndex(Plan, "Name"));
		for (const std::vector<std::string>& Row : Plan.Rows)
		{
			if (Row[NameAt] == Name)
			{
				return std::make_pair(std::atof(Row[static_cast<size_t>(SimTest::ColumnIndex(Plan, "X"))].c_str()),
					std::atof(Row[static_cast<size_t>(SimTest::ColumnIndex(Plan, "Y"))].c_str()));
			}
		}
		EXPECT_TRUE(false, "the studio plan has no " + Name);
		return std::make_pair(0.0, 0.0);
	};
	const auto [FromX, FromY] = Spot("Spot_VisitorArrive");
	const auto [ToX, ToY] = Spot("Spot_Visitor");
	const double Walk = std::hypot(ToX - FromX, ToY - FromY);
	EXPECT_GT(Walk, 100.0, "the stairs are a walk away");
	for (const char* Preset : { "VersionOne", "FullDemo" })
	{
		const SimTest::FEconomyData Selling = SimTest::LoadEconomyData(RepoRoot() + "/Data", Preset);
		const FSetup& Hall = std::string(Preset) == "FullDemo" ? Full() : VersionOneLoad().Setup;
		for (const EconomySim::FCustomer& Customer : Selling.Setup.Customers)
		{
			const int Person = Who(Hall, Customer.Name.c_str());
			const std::vector<FCue> Cues = PlanKnocks(Hall, Person, 5000, 5000 + Selling.Setup.Rules.DoorWaitMinutes, Walk);
			EXPECT_TRUE(Cues.size() >= 4, std::string(Preset) + ": " + Customer.Name + " knocks at least twice before giving up");
			const double WalkSeconds = static_cast<double>(5000 - Cues.front().Minute) * Hall.RealMinutesPerGameDay * 60.0 / MinutesPerDay;
			EXPECT_TRUE(WalkSeconds > 1.0 && WalkSeconds < 8.0, Customer.Name + " takes " + SimTest::Num(WalkSeconds) + " real seconds down the hallway");
		}
	}
}

// ---------------------------------------------------------------------------
// Signs

SIM_TEST("the highest sign that applies plays first, then the next, and each only once a visit")
{
	const FSetup& Setup = Full();
	const int Nadia = Who(Setup, "Nadia");
	FScene Scene;
	EXPECT_TRUE(React(Setup, Nadia, EPlace::Hallway, Scene, {}) == -1, "nothing to notice, no sign");
	Scene.WaitedMinutes = 25.f;
	Scene.Smell = 6.f;
	const int First = React(Setup, Nadia, EPlace::Hallway, Scene, {});
	EXPECT_TRUE(ReactionName(Setup, First) == "Nadia_Smell", "the smell first, got " + ReactionName(Setup, First));
	const int Second = React(Setup, Nadia, EPlace::Hallway, Scene, { First });
	EXPECT_TRUE(ReactionName(Setup, Second) == "Nadia_Late", "then the time, got " + ReactionName(Setup, Second));
	EXPECT_TRUE(React(Setup, Nadia, EPlace::Hallway, Scene, { First, Second }) == -1, "then nothing more");
	Scene.Smell = 1.f;
	Scene.WaitedMinutes = 0.f;
	EXPECT_TRUE(React(Setup, Nadia, EPlace::Hallway, Scene, {}) == -1, "a faint smell is below her line");
}

SIM_TEST("Doreen only notices what she could from where she is")
{
	const FSetup& Setup = Full();
	const int Doreen = Who(Setup, "Doreen");
	FScene Scene;
	Scene.bKnock = true;
	Scene.Smell = 9.f;
	Scene.NoiseDb = 90.f;
	const auto Sign = [&](EPlace Where) { return ReactionName(Setup, React(Setup, Doreen, Where, Scene, {})); };
	EXPECT_TRUE(Sign(EPlace::Peephole) == "Doreen_Knock", "at her peephole she sees who knocks");
	EXPECT_TRUE(Sign(EPlace::Home) == "Doreen_Noise", "at home she hears the fan through the wall");
	EXPECT_TRUE(Sign(EPlace::Hallway) == "Doreen_Smell", "in the hallway she smells it");
	EXPECT_TRUE(Sign(EPlace::Out) == "none" && Sign(EPlace::Asleep) == "none", "and out or asleep she notices nothing");
}

SIM_TEST("Doreen's knock on the wall and the noise heat come together: not at the night limit, only above it")
{
	const FSetup& Setup = Full();
	const int Doreen = Who(Setup, "Doreen");
	const SimTest::FHeatDataLoad Heat = SimTest::LoadHeatData(RepoRoot() + "/Data", "FullDemo");
	const float Limit = Heat.Data.Rules.NightNoiseLimitDb;
	for (const float Db : { std::nextafter(Limit, 0.f), Limit, std::nextafter(Limit, 200.f) })
	{
		const bool bLouder = Db > Limit;
		FScene Scene;
		Scene.NoiseDb = Db;
		const std::string Sign = ReactionName(Setup, React(Setup, Doreen, EPlace::Home, Scene, {}));
		EXPECT_TRUE(Sign == (bLouder ? "Doreen_Noise" : "none"), "at " + SimTest::Num(Db) + " dB (limit " + SimTest::Num(Limit) + ") her sign is " + Sign);

		// The same noise for one night hour in the heat model.
		HeatSim::FHeat Home = HeatSim::NewHeat(Heat.Data, 5);
		while (!HeatSim::IsNight(HeatSim::HourOfDay(Home.Minute), Heat.Data.Rules))
		{
			HeatSim::AdvanceGameHour(Home, Heat.Data, {});
		}
		HeatSim::FHourConditions Loud;
		Loud.NoiseDb = Db;
		HeatSim::AdvanceGameHour(Home, Heat.Data, Loud);
		const bool bHeat = Home.LifetimeAdded[static_cast<int>(HeatSim::EHeatEvent::NoiseHour)] > 0.f;
		EXPECT_TRUE(bHeat == bLouder, "at " + SimTest::Num(Db) + " dB the night hour adds noise heat only above the limit");
	}
}

SIM_TEST("everyone who buys keeps off the floor while a deputy is on it, except the one who doesn't have to")
{
	const FSetup& Setup = Full();
	FScene Scene;
	Scene.bPolice = true;
	for (const char* Name : { "Lenny", "Kai", "Nadia", "Referral" })
	{
		EXPECT_TRUE(ReactionName(Setup, React(Setup, Who(Setup, Name), EPlace::Hallway, Scene, {})) == std::string(Name) + "_Police", std::string(Name) + " notices the deputy");
	}
	EXPECT_TRUE(ReactionName(Setup, React(Setup, Who(Setup, "Undercover"), EPlace::Hallway, Scene, {})) == "Undercover_Police", "so does Mitch, his own way");
}

SIM_TEST("a sign means what it looks like: Ms. Varga writes at the smell that fails you, and the dog sniffs at any smell at all")
{
	const FSetup& Setup = Full();
	const SimTest::FHeatDataLoad Heat = SimTest::LoadHeatData(RepoRoot() + "/Data", "FullDemo");
	const float Limit = Heat.Data.Responses.InspectionOdorLimit;
	const auto Sign = [&Setup](const char* Name, float Smell)
	{
		FScene Scene;
		Scene.Smell = Smell;
		return ReactionName(Setup, React(Setup, Who(Setup, Name), EPlace::Hallway, Scene, {}));
	};
	EXPECT_TRUE(Sign("Inspector", Limit) == "Inspector_Smell", "at the limit her pen moves");
	EXPECT_TRUE(Sign("Inspector", Limit - 0.1f) == "none", "just under it, it doesn't");
	EXPECT_TRUE(Sign("Pruitt", 0.1f) == "Pruitt_Smell" && Sign("Pruitt", 0.f) == "none", "the dog is the better nose");
}

// ---------------------------------------------------------------------------
// The Unreal side and the data check

SIM_TEST("the Unreal hallway row structs have every column of the hallway tables, and the loader copies every one the model uses")
{
	const std::string Folder = RepoRoot() + "/Plugins/FeloniousSim/Source/FeloniousSim";
	const std::string Header = ReadText(Folder + "/Public/Hallway/HallwayDataRows.h");
	const std::string Source = ReadText(Folder + "/Private/Hallway/HallwayDataRows.cpp");
	EXPECT_TRUE(!Header.empty() && !Source.empty(), "HallwayDataRows.h and HallwayDataRows.cpp can be read");
	// Words only a person or a Blueprint reads. The model never sees them.
	// Action is not among them: one Action, WaitsOnStairs, says where someone is, so the model is told.
	const std::set<std::string> ForPeople = { "Knock", "Waits", "Leaves", "Peephole", "Doing", "Plays", "Says", "Caption", "Notes" };
	const auto CheckTable = [&](const std::string& File, const std::string& StructName)
	{
		const size_t Start = Header.find("struct FELONIOUSSIM_API " + StructName);
		const std::string Body = Start == std::string::npos ? "" : Header.substr(Start, Header.find("};", Start) - Start);
		EXPECT_TRUE(!Body.empty(), StructName + " is in HallwayDataRows.h");
		const SimTest::FCsvTable Table = SimTest::ReadCsv(RepoRoot() + "/Data/Hallway/" + File);
		EXPECT_TRUE(Table.Header.size() > 1, File + " has columns");
		for (size_t Index = 1; Index < Table.Header.size(); ++Index)
		{
			const std::string& Column = Table.Header[Index];
			EXPECT_TRUE(Body.find(" " + Column + ";") != std::string::npos || Body.find(" " + Column + " =") != std::string::npos,
				StructName + " has no property for the column " + Column + " of " + File);
			EXPECT_TRUE(ForPeople.count(Column) > 0 || Source.find("Row." + Column) != std::string::npos,
				"HallwayDataRows.cpp never reads " + Column + " of " + File);
		}
	};
	CheckTable("DT_HallPeople.csv", "FHallPersonRow");
	CheckTable("DT_HallRoutines.csv", "FHallRoutineRow");
	CheckTable("DT_HallVisits.csv", "FHallVisitRow");
	CheckTable("DT_HallReactions.csv", "FHallReactionRow");
}

SIM_TEST("the data check (Tools/check-data.py) knows the same places, causes and triggers as the hallway model")
{
	const std::string Checker = ReadText(RepoRoot() + "/Tools/check-data.py");
	const auto Same = [&Checker](const std::string& List, const char* const* Names, int Count)
	{
		const size_t Start = Checker.find("\n" + List + " = [");
		EXPECT_TRUE(Start != std::string::npos, "check-data.py has no list " + List);
		const std::string Body = Start == std::string::npos ? "" : Checker.substr(Start, Checker.find(']', Start) - Start);
		std::vector<std::string> Listed;
		const std::regex Quoted("\"([A-Za-z0-9]+)\"");
		for (auto Match = std::sregex_iterator(Body.begin(), Body.end(), Quoted); Match != std::sregex_iterator(); ++Match)
		{
			Listed.push_back((*Match)[1]);
		}
		EXPECT_TRUE(Listed == std::vector<std::string>(Names, Names + Count), List + " in check-data.py isn't the same list, in the same order, as in HallwayModel.h");
	};
	Same("HALL_FROM", FromNames, FromCount);
	Same("HALL_WAITS", WaitNames, WaitCount);
	Same("HALL_DAYS", DaysNames, DaysCount);
	Same("HALL_PLACES", PlaceNames, PlaceCount);
	Same("HALL_CAUSES", CauseNames, CauseCount);
	Same("HALL_MOODS", MoodNames, MoodCount);
	Same("HALL_SPOTS", SpotNames, SpotCount);
	Same("HALL_NO_ANSWER", NoAnswerNames, NoAnswerCount);
	Same("HALL_TRIGGERS", TriggerNames, TriggerCount);
	const size_t Gestures = Checker.find("\nHALL_GESTURES = [");
	const std::string GestureList = Gestures == std::string::npos ? "" : Checker.substr(Gestures, Checker.find(']', Gestures) - Gestures);
	EXPECT_TRUE(GestureList.find(std::string("\"") + WaitsOnStairsAction + "\"") != std::string::npos,
		"HALL_GESTURES in check-data.py has no " + std::string(WaitsOnStairsAction) + ", the one Action the hallway model reads");
}
