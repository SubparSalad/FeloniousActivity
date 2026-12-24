// The people outside the door, in plain C++: where the neighbor is at any hour,
// when the landlord, the inspector, the plumber and the police come, who knocks
// and who waits when two people want the door at once, and the small signs that
// say what each of them noticed. The design is docs/demo/people-at-the-door.md.
//
// Like the plant and economy models, this file and HallwayModel.cpp include no
// Unreal headers, so the automated tests (Plugins/FeloniousSim/Tests) plan
// hundreds of days in milliseconds. Every number arrives through FSetup, which
// the game fills from the four tables in Data/Hallway.
//
// Three promises:
// - It never moves a customer. The economy decides when a customer knocks and
//   when they give up (EconomySim::FOrder); this model only fills in the walk to
//   the door, the knocks in between and who stands where (HallwayEconomy.h).
// - It never adds heat or changes money. A reaction is a sign of something the
//   heat model already counts. What a visit costs is decided where it always
//   was: HeatSim::ResolveInspection, HeatSim::ResolveKnock and the story.
// - It has nothing of its own to save. Every time comes from the run's seed, the
//   day and the row's own name, so the same day always plans the same way, a
//   reload can't re-roll it, and adding a row to a table never moves another
//   row's time. The seed itself is in the save: SaveSim::FRunInfoSave::Seed.
//
// The model lives on the server only, like the rest of the simulation. Players
// see bodies, hear knocks and read notes, never the plan.
//
// Time is whole in-game minutes since midnight at the start of day 1, the same
// clock as the economy and heat models.

#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace HallwaySim
{
	using FMinute = std::int64_t;

	// Units, not balance numbers.
	inline constexpr FMinute MinutesPerHour = 60;
	inline constexpr FMinute MinutesPerDay = 24 * MinutesPerHour;
	inline constexpr int DaysPerWeek = 7;
	inline constexpr FMinute Never = -1; // a visit that won't happen

	// Where someone comes from when they walk to your door.
	enum class EFrom : std::uint8_t
	{
		Stairs, // the stair door at the west end
		Unit4A, // Doreen's door, across the hallway
		Count
	};
	inline constexpr int FromCount = static_cast<int>(EFrom::Count);
	inline constexpr const char* FromNames[FromCount] = { "Stairs", "Unit4A" };

	// Where someone waits while somebody else is at your door.
	enum class EWait : std::uint8_t
	{
		Behind, // in the hallway, behind whoever is at the door
		Stairs, // out of sight by the stair door, at Spot_VisitorArrive
		Home,   // back in their own flat
		Count
	};
	inline constexpr int WaitCount = static_cast<int>(EWait::Count);
	inline constexpr const char* WaitNames[WaitCount] = { "Behind", "Stairs", "Home" };

	// Which days a routine happens on.
	enum class EDays : std::uint8_t
	{
		Daily,
		Weekdays,
		Weekend,
		Monday,
		Tuesday,
		Wednesday,
		Thursday,
		Friday,
		Saturday,
		Sunday,
		Count
	};
	inline constexpr int DaysCount = static_cast<int>(EDays::Count);
	inline constexpr const char* DaysNames[DaysCount] = {
		"Daily", "Weekdays", "Weekend", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday", "Sunday",
	};

	// Where someone is during a routine.
	enum class EPlace : std::uint8_t
	{
		Home,     // in their own flat, awake: hears the hallway and the wall
		Asleep,   // in their own flat, asleep: notices nothing
		Out,      // out of the building: notices nothing
		Peephole, // at their own peephole: sees and hears the hallway
		Hallway,  // on the floor: sees, hears and smells
		Street,   // outside, where the window can see
		Count
	};
	inline constexpr int PlaceCount = static_cast<int>(EPlace::Count);
	inline constexpr const char* PlaceNames[PlaceCount] = { "Home", "Asleep", "Out", "Peephole", "Hallway", "Street" };

	// What sets a visit off. The game calls PlanVisits with one of these when it happens.
	enum class ECause : std::uint8_t
	{
		StoryDay,         // midnight at the start of each day; only the rows for that day answer
		RentDue,          // the morning of the day a rent is due
		DebtDue,          // the morning of the day the fronted debt is due
		NeighborComment,  // heat responses, by the heat model's own names (HeatSim::EResponse)...
		InspectionNotice,
		PatrolSlowsDown,
		PoliceKnock,
		WarningEnding,
		InspectionDay,    // the morning of the inspection itself
		ExtraVisitor,     // one visitor too many today (the heat event)
		PatrolSlowed,     // the patrol car has just slowed down outside
		KnockPassed,      // the deputy has just left without finding anything
		PipeBurst,        // the leak under the sink
		Delivery,         // the morning an online order is out for delivery
		PowerOutage,      // the power has just gone out in the building
		Count
	};
	inline constexpr int CauseCount = static_cast<int>(ECause::Count);
	inline constexpr const char* CauseNames[CauseCount] = {
		"StoryDay", "RentDue", "DebtDue", "NeighborComment", "InspectionNotice", "PatrolSlowsDown", "PoliceKnock",
		"WarningEnding", "InspectionDay", "ExtraVisitor", "PatrolSlowed", "KnockPassed", "PipeBurst",
		"Delivery", "PowerOutage",
	};

	// How Doreen feels about you: Friendly once Story.Doreen.Friendly is set.
	enum class EMood : std::uint8_t
	{
		Any,
		Friendly,
		NotFriendly,
		Count
	};
	inline constexpr int MoodCount = static_cast<int>(EMood::Count);
	inline constexpr const char* MoodNames[MoodCount] = { "Any", "Friendly", "NotFriendly" };

	// Where a visit happens.
	enum class ESpot : std::uint8_t
	{
		Door,      // knocks and talks through the chain
		UnderDoor, // slides something under the door and goes
		Inside,    // knocks and has to come in
		Street,    // seen from the window
		Count
	};
	inline constexpr int SpotCount = static_cast<int>(ESpot::Count);
	inline constexpr const char* SpotNames[SpotCount] = { "Door", "UnderDoor", "Inside", "Street" };

	// What happens when nobody opens the door.
	enum class ENoAnswer : std::uint8_t
	{
		Leaves,   // goes away, and that's that
		Note,     // slides a note or a card under the door
		Tomorrow, // comes back: plan the visit again from midnight
		OwnKey,   // opens the door from outside
		Count
	};
	inline constexpr int NoAnswerCount = static_cast<int>(ENoAnswer::Count);
	inline constexpr const char* NoAnswerNames[NoAnswerCount] = { "Leaves", "Note", "Tomorrow", "OwnKey" };

	// What someone can react to.
	enum class ETrigger : std::uint8_t
	{
		Waited,      // minutes waiting at your door
		Smell,       // 0 to 10: at the door the smell in the hallway, inside the smell in the room
		Noise,       // dB of your equipment through the wall
		Others,      // other people waiting outside your door
		GrowInSight, // 1 when they can see the plant or the lamp's glow
		Police,      // 1 while a deputy is on the floor
		Knock,       // 1 while someone else stands at your door
		Count
	};
	inline constexpr int TriggerCount = static_cast<int>(ETrigger::Count);
	inline constexpr const char* TriggerNames[TriggerCount] = {
		"Waited", "Smell", "Noise", "Others", "GrowInSight", "Police", "Knock",
	};

	// One row of DT_HallPeople: someone who comes to the door.
	struct FPerson
	{
		std::string Name;           // row name, the same as in DT_Characters
		EFrom ComesFrom = EFrom::Stairs;
		float WalkCmPerSec = 0.f;   // real centimetres per real second
		int KnockAgainMinutes = 0;  // game minutes between knocks; 0: knocks once
		EWait IfBusy = EWait::Behind;
		bool bPolice = false;       // customers keep off the floor while they're on it
		int FirstVisitWith = -1;    // index into FSetup::People of whoever walks in with them the first time, or -1
	};

	// One row of DT_HallRoutines: where someone is for part of the day.
	struct FRoutine
	{
		std::string Name;
		int Person = -1;            // index into FSetup::People
		EDays Days = EDays::Daily;
		int FromMinute = 0;         // minutes after midnight
		int ToMinute = 0;
		int VaryMinutes = 0;        // the whole block moves up to this much earlier or later, by the day's dice
		EPlace Place = EPlace::Home;
		int FromHeat = 0;           // the lowest heat level (index into the heat data's levels) it happens at
	};

	// One row of DT_HallVisits: a visit that isn't a customer's order.
	struct FVisit
	{
		std::string Name;
		int Person = -1;            // index into FSetup::People
		int With = -1;              // who comes along, or -1
		ECause Cause = ECause::StoryDay;
		int Day = 0;                // StoryDay only: which day
		EMood Mood = EMood::Any;
		int AfterMinutes = 0;       // above 0: this long after its cause, on the minute, if the window is open then
		int FromMinute = 0;         // the window, in minutes after midnight
		int ToMinute = 0;
		bool bTodayOnly = false;    // if today's window has gone, it doesn't happen
		ESpot Spot = ESpot::Door;
		int WaitMinutes = 0;        // how long they wait at the door
		ENoAnswer IfNoAnswer = ENoAnswer::Leaves;
	};

	// One row of DT_HallReactions: a sign of something someone noticed.
	struct FReaction
	{
		std::string Name;
		int Person = -1;            // index into FSetup::People
		ETrigger Trigger = ETrigger::Waited;
		float AtLeast = 0.f;        // for Noise: louder than this, as the heat model counts noise
		bool bAnywhere = true;      // false: only while they're at Where
		EPlace Where = EPlace::Hallway;
		int Priority = 0;           // the highest one that applies plays first
		bool bWaitsOnStairs = false; // the row's Action is WaitsOnStairsAction: a place to wait, not a gesture
	};

	// The one Action the model reads, because it says where someone is and not how they
	// move: back to the stairs. Every other Action is a movement for a Blueprint to play.
	inline constexpr const char* WaitsOnStairsAction = "WaitsOnStairs";

	// Everything the model reads from the data tables for one preset.
	struct FSetup
	{
		std::vector<FPerson> People;
		std::vector<FRoutine> Routines;
		std::vector<FVisit> Visits;
		std::vector<FReaction> Reactions;
		int StartDayOfWeek = 0;           // weekday of day 1: 0 is Monday
		float RealMinutesPerGameDay = 0.f; // turns a walk's real seconds into game minutes
	};

	// Mistakes in the data that would break a day, in plain words. Empty when the setup is
	// fine. It also checks that nobody is sent to your door while their routine has them
	// out or asleep.
	std::vector<std::string> ValidateSetup(const FSetup& Setup);

	// The person with this row name, or -1.
	int FindPerson(const FSetup& Setup, const std::string& Name);

	// ---- The day's routines ----

	// One routine on one day, with that day's times.
	struct FStay
	{
		int Routine = -1; // index into FSetup::Routines
		FMinute From = 0;
		FMinute To = 0;   // the first minute it is over
	};

	// Everyone's routines on a day, earliest first. HeatLevel is the heat level now (0 when
	// heat is off), so more patrol cars pass as it climbs.
	std::vector<FStay> PlanDay(const FSetup& Setup, int Day, int HeatLevel, std::uint64_t Seed);

	// Where a person is. Between routines, someone who lives on the floor is Home and
	// everyone else is Out. OutRoutine, if given, gets the routine's index or -1.
	EPlace WhereIs(const FSetup& Setup, int Person, FMinute Minute, int HeatLevel, std::uint64_t Seed, int* OutRoutine = nullptr);

	// ---- Visits that aren't orders ----

	struct FPlannedVisit
	{
		int Visit = -1; // index into FSetup::Visits
		FMinute Minute = Never;
	};

	// Every visit this cause sets off, with the minute each one happens, earliest first.
	// Mood is Friendly or NotFriendly.
	std::vector<FPlannedVisit> PlanVisits(const FSetup& Setup, ECause Cause, FMinute CauseMinute, EMood Mood, std::uint64_t Seed);

	// The minute one visit happens if its cause happens at CauseMinute: always inside its
	// window, and never before the cause. The one exception is InspectionNotice after
	// today's window has closed: it comes today anyway, AfterMinutes after its cause,
	// because the inspection's day is already counted from today. A row that names a delay (AfterMinutes above 0)
	// comes that long after the cause, on the minute, when the window is open then. Every
	// other time the day's dice pick the minute: in what is left of today's window, or in
	// the next day's if today's has closed. Never if it is for today only and today's
	// window has gone. For ENoAnswer::Tomorrow, plan the same visit again with CauseMinute
	// set to the next midnight.
	FMinute PlanVisit(const FSetup& Setup, int Visit, FMinute CauseMinute, std::uint64_t Seed);

	// ---- At the door ----

	// Game minutes a person takes to walk this many centimetres, rounded up.
	FMinute WalkMinutes(const FSetup& Setup, int Person, double Centimetres);

	enum class ECue : std::uint8_t
	{
		WalksIn,    // the body appears where they come from and starts walking
		Knocks,     // the first knock
		KnocksAgain,
		GivesUp     // nobody opened
	};
	struct FCue
	{
		ECue Cue = ECue::Knocks;
		FMinute Minute = 0;
	};

	// What someone does from walking in to giving up, if nobody opens. The game plays each
	// cue as its minute passes, and drops the rest once the door opens or they leave.
	// With LeaveMinute still Never (a planned visit that hasn't stepped up) they only walk
	// in and knock. Plan again once StepUp has set it, with the minute they stepped up as
	// KnockMinute, for the later knocks and the giving up.
	std::vector<FCue> PlanKnocks(const FSetup& Setup, int Person, FMinute KnockMinute, FMinute LeaveMinute, double WalkCentimetres);

	// Someone who wants your door: a customer's order or a planned visit.
	struct FCaller
	{
		int Id = 0;               // the order's id, or a number of the game's own for a visit
		int Person = -1;          // index into FSetup::People
		FMinute VisitMinute = 0;  // when they want to knock
		FMinute LeaveMinute = 0;  // when they give up; Never: they stay until they've had their turn
	};

	// A planned visit as a caller. It doesn't start waiting until it reaches the door, so
	// call StepUp the first time AtTheDoor picks it: its WaitMinutes start then. A customer
	// needs neither, because the economy's own clock runs from their knock.
	FCaller CallerFromVisit(const FSetup& Setup, int Visit, FMinute VisitMinute, int Id);
	void StepUp(const FSetup& Setup, FCaller& Caller, int Visit, FMinute Now);

	// Who is at the door now, as an index into Callers, or -1. First come, first served;
	// two on the same minute go by id. Everyone else waits without knocking.
	int AtTheDoor(const std::vector<FCaller>& Callers, FMinute Now);

	// Where someone who isn't at the door waits. While a deputy is on the floor, everyone
	// else who came up the stairs goes back to them, except someone with a sign of their
	// own for a deputy: a reaction with Trigger Police that isn't bWaitsOnStairs. They stay
	// where they would wait anyway, so the player can see it. Not hiding is Mitch's tell.
	// Someone who has both kinds of sign goes to the stairs.
	EWait WaitsWhere(const FSetup& Setup, const std::vector<FCaller>& Callers, int Caller, FMinute Now);

	// ---- Signs ----

	// What there is to notice right now, from the server's own models.
	struct FScene
	{
		float WaitedMinutes = 0.f;
		float Smell = 0.f;
		float NoiseDb = 0.f;
		int Others = 0;
		bool bGrowInSight = false;
		bool bPolice = false;
		bool bKnock = false;
	};

	// The reaction a person has now, as an index into FSetup::Reactions, or -1. Done holds
	// the ones they've already had this visit, so each plays once. Someone out or asleep
	// has none. A person at your door is in EPlace::Hallway.
	int React(const FSetup& Setup, int Person, EPlace Where, const FScene& Scene, const std::vector<int>& Done);

	// Clock helpers. Day 1 starts at minute 0.
	int DayOf(FMinute Minute);
	FMinute StartOfDay(int Day);

	// Finds a name in one of the lists above, or -1.
	int FindName(const char* const* Names, int Count, const char* Name);
}
