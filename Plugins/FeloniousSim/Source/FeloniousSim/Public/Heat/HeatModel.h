// The heat model, in plain C++: how suspicion builds up around the player's
// home, and what it sets off. Demo version 2, "Someone is watching".
//
// Like the plant model, this file and HeatModel.cpp include no Unreal headers,
// so the same code builds in the game and in the automated tests
// (Plugins/FeloniousSim/Tests), which play whole demo runs in a fraction of a second.
//
// Every balance number arrives through FData: the rows of DT_HeatEvents and
// DT_HeatLevels, the Demo row of DT_HeatRules and a few columns of DT_GameRules.
// Nothing here is a tuning value.
//
// How heat works:
// - Each time somebody notices something (a sale at the door, smell in the
//   hallway, a light in the window), a heat mark goes on a list: which event it
//   was, how much heat it added and when.
// - Every mark fades at an even rate and is gone after its event's FadeDays.
// - Heat is the sum of what is left of every mark, so the list itself says
//   what gave the player away. That is version 2's goal: a player who gets
//   caught can say why.
// - Every morning at the wake-up hour, the heat level (a row of DT_HeatLevels)
//   can set off one response for the day: a neighbor's comment, an inspection
//   notice, a patrol car slowing down, a knock, the warning ending.
// - Two responses play out over time, and the model decides how they end:
//   the inspection comes a set number of days after its notice and passes,
//   fails for odor or finds the grow; a knock is ignored, passes or ends the run.
//
// Time is in-game minutes since midnight at the start of day 1, the same clock
// the save system uses. A new run starts at the wake-up hour of day 1; heat that starts
// later in a run is told the run's time.

#pragma once

#include <cstdint>

namespace HeatSim
{
	// Units, not balance numbers.
	inline constexpr int HoursPerDay = 24;
	inline constexpr int MinutesPerHour = 60;
	inline constexpr int MinutesPerDay = HoursPerDay * MinutesPerHour;

	// The rows of DT_HeatEvents. Each one needs code that adds it, so a new row
	// needs a new name here (and in Tools/check-data.py) before it does anything.
	enum class EHeatEvent : std::uint8_t
	{
		SaleAtDoor,         // every handover at the door
		VisitorAtNight,     // on top of SaleAtDoor, for a visit between NightStartHour and NightEndHour
		ExtraVisitor,       // each visitor past MaxVisitorsPerDay in one day
		NewFaceAtDoor,      // a customer's first ever visit
		SmellLeak,          // per point of smell in the hallway, per game hour
		LightLeakHour,      // per game hour at night that a lit grow shows through the window
		NoiseHour,          // per game hour at night that equipment is louder than NightNoiseLimitDb
		PowerBillSpike,     // an electric bill more than PowerSpikePercent above normal living
		GrowWasteInTrash,   // trimmings or soil bags in the building's bin
		DeliverySeesGrow,   // a delivery while the grow can be seen or smelled
		LandlordSmellsGrow, // the landlord at the door or inspecting while there is smell
		RepairmanSeesGrow,  // the repairman sees the closet
		CustomerInTrouble,  // a regular whose life is falling apart in public
		UndercoverSale,     // a sale to an undercover buyer
		LoudWork,           // a crafting step pushed too hard, such as the floorboard cracking (crafting reports it)
		SmokeAlarm,         // a meal burnt on the hot plate (crafting reports it; demo version 5)
		FoilWindowHour,     // per game hour of daylight with foil over the window (demo version 5)
		CustomerSick,       // a bad batch made a customer sick (the economy's GotSick; demo version 3)
		Count
	};
	inline constexpr int EventCount = static_cast<int>(EHeatEvent::Count);
	static_assert(EventCount <= 32, "NoticedMask keeps one bit per event in 32 bits");

	// Row names in DT_HeatEvents, in the order of EHeatEvent.
	inline constexpr const char* EventNames[EventCount] = {
		"SaleAtDoor", "VisitorAtNight", "ExtraVisitor", "NewFaceAtDoor", "SmellLeak", "LightLeakHour",
		"NoiseHour", "PowerBillSpike", "GrowWasteInTrash", "DeliverySeesGrow", "LandlordSmellsGrow",
		"RepairmanSeesGrow", "CustomerInTrouble", "UndercoverSale", "LoudWork", "SmokeAlarm",
		"FoilWindowHour", "CustomerSick",
	};

	// Who notices: the NoticedBy column of DT_HeatEvents.
	enum class EWitness : std::uint8_t
	{
		Neighbor,
		Landlord,
		Police,
		Utility,
		DeliveryDriver,
		Repairman,
		Count
	};
	inline constexpr int WitnessCount = static_cast<int>(EWitness::Count);
	inline constexpr const char* WitnessNames[WitnessCount] = {
		"Neighbor", "Landlord", "Police", "Utility", "DeliveryDriver", "Repairman",
	};

	// What a heat level can set off: the ResponseEvent column of DT_HeatLevels.
	// The game turns each one into a scene; the model only decides that it happens today.
	enum class EResponse : std::uint8_t
	{
		None,
		NeighborComment,  // the neighbor mentions the smell or the visitors (#165)
		InspectionNotice, // the landlord posts an inspection notice, a police flyer goes up (#300, #302)
		PatrolSlowsDown,  // a patrol car slows outside: a close call (#217)
		PoliceKnock,      // a knock with thirty seconds to hide (#273)
		WarningEnding,    // the warning ending (#274)
		Count
	};
	inline constexpr int ResponseCount = static_cast<int>(EResponse::Count);
	inline constexpr const char* ResponseNames[ResponseCount] = {
		"None", "NeighborComment", "InspectionNotice", "PatrolSlowsDown", "PoliceKnock", "WarningEnding",
	};

	// How the building inspection ends (#300). The names are the game events the
	// dialogue listens for after Building.Inspection.Done: Building.Inspection.Passed,
	// Building.Inspection.Failed and Building.Inspection.GrowSeen.
	enum class EInspectionResult : std::uint8_t
	{
		Passed,   // nothing in sight and little or no smell
		Failed,   // the room smells at or above InspectionOdorLimit: the inspector writes "odor"
		GrowSeen, // the inspector saw the grow
		Count
	};
	inline constexpr const char* InspectionResultNames[static_cast<int>(EInspectionResult::Count)] = {
		"Passed", "Failed", "GrowSeen",
	};

	// How a police knock ends (#273). Ignored and Passed are the game events
	// Heat.Knock.Ignored and Heat.Knock.Passed; Caught sets off Demo.Ending.Caught.
	enum class EKnockResult : std::uint8_t
	{
		Ignored, // nobody opened the door: the deputy leaves a card, and heat stays as it is
		Passed,  // the door opened on a room with nothing in sight: heat drops by KnockPassedHeatCutPercent
		Caught,  // the door opened with something in sight: the run ends
		Count
	};
	inline constexpr const char* KnockResultNames[static_cast<int>(EKnockResult::Count)] = {
		"Ignored", "Passed", "Caught",
	};

	// One row of DT_HeatEvents.
	struct FEventRow
	{
		bool bActive = false;  // false when the row is missing or arrives in a later demo version: it adds nothing
		float HeatAdded = 0.f; // heat added each time (per hour, or per point of smell, where the event says so)
		float FadeDays = 1.f;  // in-game days until that heat has faded completely, at an even rate
		EWitness NoticedBy = EWitness::Neighbor;
	};

	// One row of DT_HeatLevels. Levels go from the lowest MinHeat (0) to the highest.
	struct FLevelRow
	{
		float MinHeat = 0.f;      // heat at which this level starts
		EResponse Response = EResponse::None;
		float ChancePerDay = 0.f; // 0 to 1: chance each morning at this level that Response happens today. A once-only row below 1 holds back every response above it until it has happened
		bool bOnlyOnce = false;   // the response can happen only once per run
	};
	inline constexpr int MaxLevels = 8;

	// The columns of DT_GameRules that heat reads. 0 in a limit means "not used".
	struct FRules
	{
		int WakeUpHour = 7;            // the day's response is decided at this hour
		int NightStartHour = 22;       // night runs from this hour...
		int NightEndHour = 6;          // ...to this one
		int MaxVisitorsPerDay = 0;     // visitors past this in one day add ExtraVisitor
		float NightNoiseLimitDb = 0.f; // louder than this at night adds NoiseHour
		float PowerSpikePercent = 0.f; // a bill more than this percent above normal living adds PowerBillSpike
	};

	// How the inspection and the knock play out: the Demo row of DT_HeatRules.
	struct FResponseRules
	{
		int InspectionDelayDays = 0;        // the inspection comes this many days after its notice...
		int InspectionHour = 0;             // ...at this hour
		float InspectionOdorLimit = 0.f;    // smell in the room (0 to 10) at or above which the inspection fails
		float InspectionGrowSeenTimes = 0.f; // LandlordSmellsGrow heat, times this, when the inspector sees the grow
		float KnockHideSeconds = 0.f;       // real seconds to hide between the knock and the door opening (the game times it)
		float KnockPassedHeatCutPercent = 0.f; // a knock that finds nothing takes this share off every heat mark
	};

	// Everything the model reads from the data tables.
	struct FData
	{
		FRules Rules;
		FResponseRules Responses;
		FEventRow Events[EventCount];
		FLevelRow Levels[MaxLevels];
		int LevelCount = 0;
	};

	// One thing somebody noticed. Its heat fades evenly to nothing over the event's FadeDays.
	struct FMark
	{
		EHeatEvent Event = EHeatEvent::SaleAtDoor;
		float Heat = 0.f;              // heat it added
		std::int64_t AddedAtMinute = 0;
	};

	// Room for every mark of a demo run: smell adds one an hour and keeps it for
	// five days, about 120 marks. If the list ever fills (an event tuned to fade
	// over months), the two marks of the same event closest in time merge into one, in
	// a way that keeps heat right.
	inline constexpr int MaxMarks = 512;
	inline constexpr int MaxResponsesPerDay = 4;

	// The day's log, for the day's summary (#230). Its two halves start over at different
	// hours. What the summary says about heat itself, StartHeat and Added, runs from
	// midnight to midnight, like the day the game sums up (the selling model's DayEnded).
	// So heat added in the hours slept, after one summary was made, counts in the next
	// day's summary and no heat is left out. The morning's half, Day, Visitors and
	// Responses, starts over at the wake-up hour, when heat decides the day's response.
	// Read a finished day from FHourReport::Yesterday, not from FHeat::Today.
	struct FDayLog
	{
		int Day = 0;                       // the morning's day number, 1 for the first day
		float StartHeat = 0.f;             // heat when the day before ended at midnight, or when the run started
		float Added[EventCount] = {};      // heat each event added since then
		int Visitors = 0;                  // visitors at the door since the wake-up hour
		EResponse Responses[MaxResponsesPerDay] = {}; // what heat set off this morning: close calls
		int ResponseCount = 0;
	};

	// The heat around one home. Lives on the server only.
	struct FHeat
	{
		std::int64_t Minute = 0;      // the in-game time the model has reached
		FMark Marks[MaxMarks] = {};   // about oldest first
		int MarkCount = 0;
		std::uint64_t RandomState = 0;
		std::uint32_t OnceFired = 0;  // one bit per level whose once-only response has happened
		int HighestLevel = -1;        // highest level the game showed this run, -1 for none
		int LastLevel = -1;           // the level the last hour's report gave (a new run's: its first), -1 when not known
		FDayLog Today;
		float LifetimeAdded[EventCount] = {}; // all the heat each event ever added: the case file
		std::int64_t InspectionAtMinute = 0; // when the announced inspection comes; 0 when none is announced
	};

	// What the conditions in the home were during one in-game hour.
	struct FHourConditions
	{
		float SmellInHallway = 0.f; // 0 to 10: the grow's smell after every barrier (SmellReachingHallway)
		float LightLeak = 0.f;      // 0 to 1: share of a lit grow the street can see (LightLeak)
		float NoiseDb = 0.f;        // equipment noise in the home (CombinedNoiseDb)
		bool bFoilInWindow = false; // foil covers the window: it cuts LightLeak, and by day it is a sight of its own
	};

	// What happened during an hour, so the game can react.
	struct FHourReport
	{
		float Heat = 0.f;
		int Level = -1;         // index into FData::Levels, -1 when there are no levels
		int PreviousLevel = -1; // the Level of the report before this one: a sale or a knock since then shows as a change here
		bool bNewDay = false;   // a new day started (at the wake-up hour, unless that was retuned), and Response is today's
		EResponse Response = EResponse::None;
		int ResponseLevel = -1; // the level whose response it is
		bool bInspectionNow = false; // the inspector knocks this hour: play the visit, then ResolveInspection
		bool bDayEnded = false; // midnight passed in this hour, when the game makes the day's summary
		FDayLog Yesterday;      // only when bDayEnded: the log of the day that ended, this hour included. Nothing here keeps it: the caller saves it
	};

	// Heat split by cause, for the "what gave you away" screen.
	struct FBreakdown
	{
		float Total = 0.f;
		float ByEvent[EventCount] = {};
		float ByWitness[WitnessCount] = {};
	};

	// The clock. Day 1 is the first day; hours run 0 to 23.
	int DayOf(std::int64_t Minute);
	int HourOfDay(std::int64_t Minute);
	bool IsNight(int HourOfDay, const FRules& Rules);

	// A new run's heat at the wake-up hour of day 1, with a random stream of its
	// own worked out from Seed. Pass the run's one seed: selling, the regulars and
	// the case file each make a different stream from it. The same seed and the
	// same play give the same run.
	// This one is for a run that is just starting: a run already under way gets the
	// other one, or its days and hours would be wrong.
	FHeat NewHeat(const FData& Data, std::uint64_t Seed);

	// Heat for a run already at Now on the run's clock, such as one whose save has
	// no heat yet: no marks, as if nobody had noticed anything until then. It starts
	// at the beginning of Now's hour, so its hours line up with the clock's, and
	// before the wake-up hour its day is still the day before. A Now before the
	// first morning starts heat on the first morning.
	FHeat NewHeat(const FData& Data, std::uint64_t Seed, std::int64_t Now);

	// Runs one in-game hour. Call once per hour from the game clock, and once for
	// each hour skipped by sleeping, in order. On the hour, call it before anything
	// that happens at that minute is recorded, such as a knock at exactly 10 p.m.:
	// what is recorded counts in the hour this clock is in (Saving.md, "On the hour,
	// heat goes first"). When midnight passes, the report hands over the log of the
	// day that ended (bDayEnded, Yesterday) and FHeat::Today starts counting the new
	// day's heat: make the day's summary from the report.
	FHourReport AdvanceGameHour(FHeat& Heat, const FData& Data, const FHourConditions& Conditions);

	// Somebody knocked at the door (the economy's VisitorArrived). Counts the day's
	// visitors and adds the night, new-face and too-many-visitors heat that applies.
	// bFirstVisit: this customer has never been here before. Returns the heat added.
	float RecordVisitor(FHeat& Heat, const FData& Data, bool bFirstVisit);

	// A handover at the door (the economy's SaleCompleted). bUndercoverBuyer: the
	// customer's row in DT_Customers has bIsUndercover. Returns the heat added.
	float RecordSale(FHeat& Heat, const FData& Data, bool bUndercoverBuyer);

	// An electric bill arrived. Returns true, and adds PowerBillSpike, if it is more
	// than PowerSpikePercent above what normal living would have used. False with heat
	// switched off: nobody noticed, so say nothing of it.
	bool RecordPowerBill(FHeat& Heat, const FData& Data, float BilledKWh, float NormalLivingKWh);

	// Somebody noticed something another system decides on, such as the landlord
	// smelling the grow or grow waste found in the bin. Times scales HeatAdded.
	// Returns the heat added.
	float RecordEvent(FHeat& Heat, const FData& Data, EHeatEvent Event, float Times = 1.f);

	// The day of the announced inspection (the {InspectionDay} in the notice), or 0
	// when none is announced. The InspectionNotice response announces it.
	int InspectionDay(const FHeat& Heat);

	// Somebody sends the inspector, whatever the heat: a rival has a word with the
	// landlord (Rivals/RivalStreet.h). The notice goes up now, and the visit comes
	// InspectionDelayDays later like any other. False, changing nothing, when there are
	// no inspections yet, heat is switched off or one is announced already.
	bool OrderInspection(FHeat& Heat, const FData& Data);

	// True from the inspection's hour until ResolveInspection: also after a reload
	// that skipped past the hour, so the visit can't be lost.
	bool InspectionDue(const FHeat& Heat);

	// The inspection visit is over. bGrowInSight: the inspector could see the grow,
	// such as the closet open or the lamp glowing through the gap. SmellInRoom: the
	// grow's smell (0 to 10) after the barriers inside the home, worked out like
	// SmellInHallway. Adds LandlordSmellsGrow heat: InspectionGrowSeenTimes rows of
	// it when the grow is seen, one row at or above InspectionOdorLimit, and below
	// that a share in proportion to the smell, so a faint smell adds a little.
	// Clears the announced inspection.
	EInspectionResult ResolveInspection(FHeat& Heat, const FData& Data, bool bGrowInSight, float SmellInRoom);

	// A police knock is over. bOpenedDoor: the player opened the door when the
	// hide time ran out. bAnythingInSight: the deputy could see the grow, product
	// or gear through the door. Anything in sight ends the run (Caught). A clean
	// door takes KnockPassedHeatCutPercent off every mark, so the breakdown keeps
	// its shape; an ignored knock changes nothing, and the knocks keep coming.
	EKnockResult ResolveKnock(FHeat& Heat, const FData& Data, bool bOpenedDoor, bool bAnythingInSight);

	// One bit per event (1 << EHeatEvent) that has ever added heat this run. Keep the
	// last value; a bit that is new since then is the first time somebody noticed
	// that cause, which the game sends as Heat.Noticed plus the event's name.
	std::uint32_t NoticedMask(const FHeat& Heat);

	// Heat right now, and what is left of one mark.
	float HeatNow(const FHeat& Heat, const FData& Data);
	float MarkHeatNow(const FMark& Mark, const FData& Data, std::int64_t Minute);

	// The level for an amount of heat: an index into FData::Levels, or -1 if there are no levels.
	int LevelFor(float HeatAmount, const FData& Data);

	// Heat right now split by event and by who noticed.
	FBreakdown Breakdown(const FHeat& Heat, const FData& Data);

	// The events behind the most heat, biggest first. Writes up to MaxCount events
	// into Out and returns how many it wrote; events with no heat left are skipped.
	int TopCauses(const FBreakdown& Split, EHeatEvent* Out, int MaxCount);

	// The same, counting only events one witness notices, such as the neighbor's
	// biggest cause for her comment.
	int TopCausesNoticedBy(const FBreakdown& Split, const FData& Data, EWitness Witness, EHeatEvent* Out, int MaxCount);

	// Smell that reaches the hallway: the grow's smell (0 to 10) cut by each
	// barrier in turn, such as the closet door, a carbon filter or a jar, each
	// given as its SmellReductionPercent from DT_Equipment.
	float SmellReachingHallway(float RawSmell, const float* ReductionPercents, int Count);

	// Several machines running together, in decibels. Sound adds up on a log scale:
	// two 35 dB fans make about 38 dB, not 70. Entries of 0 or less are silent.
	float CombinedNoiseDb(const float* LevelsDb, int Count);

	// Share of a lit grow the street can see: 0 with the lamp off or the grow out of
	// sight of the window, less with curtains (BlockedPercent, the BlocksLightLeak amount).
	float LightLeak(bool bLampOn, bool bGrowInView, float BlockedPercent);

	// Finds a row name in a name list. Returns -1 when it isn't there.
	int FindName(const char* const* Names, int Count, const char* Name);

	// Checks the data for mistakes the CSV check can't see, such as levels out of
	// order. Report(Where, Problem) is called once per problem. Returns how many there were.
	template <typename TReport>
	int ValidateData(const FData& Data, TReport&& Report)
	{
		int Problems = 0;
		const auto Require = [&Problems, &Report](bool bOk, const char* Where, const char* Problem)
		{
			if (!bOk)
			{
				Report(Where, Problem);
				++Problems;
			}
		};
		for (int Index = 0; Index < EventCount; ++Index)
		{
			const FEventRow& Row = Data.Events[Index];
			if (!Row.bActive)
			{
				continue;
			}
			// Written so that a NaN fails too.
			Require(Row.HeatAdded >= 0.f && Row.HeatAdded <= 100.f, EventNames[Index], "HeatAdded must be 0 to 100");
			Require(Row.FadeDays >= 0.1f && Row.FadeDays <= 365.f, EventNames[Index], "FadeDays must be 0.1 to 365");
		}
		Require(Data.LevelCount >= 0 && Data.LevelCount <= MaxLevels, "DT_HeatLevels", "has more rows than the model allows");
		const int Levels = Data.LevelCount < 0 ? 0 : (Data.LevelCount > MaxLevels ? MaxLevels : Data.LevelCount);
		for (int Index = 0; Index < Levels; ++Index)
		{
			const FLevelRow& Level = Data.Levels[Index];
			Require(Level.ChancePerDay >= 0.f && Level.ChancePerDay <= 1.f, "DT_HeatLevels", "ChancePerDay must be 0 to 1");
			Require(Level.MinHeat >= 0.f && Level.MinHeat <= 1000.f, "DT_HeatLevels", "MinHeat must be 0 to 1000");
			if (Index == 0)
			{
				Require(Level.MinHeat == 0.f, "DT_HeatLevels", "the first level must start at MinHeat 0");
			}
			else
			{
				Require(Level.MinHeat > Data.Levels[Index - 1].MinHeat, "DT_HeatLevels", "levels must go from the lowest MinHeat to the highest");
			}
		}
		const FRules& Rules = Data.Rules;
		Require(Rules.WakeUpHour >= 0 && Rules.WakeUpHour < HoursPerDay, "DT_GameRules", "WakeUpHour must be 0 to 23");
		Require(Rules.NightStartHour >= 0 && Rules.NightStartHour < HoursPerDay, "DT_GameRules", "NightStartHour must be 0 to 23");
		Require(Rules.NightEndHour >= 0 && Rules.NightEndHour < HoursPerDay, "DT_GameRules", "NightEndHour must be 0 to 23");
		Require(Rules.MaxVisitorsPerDay >= 0, "DT_GameRules", "MaxVisitorsPerDay must not be negative");
		Require(Rules.NightNoiseLimitDb >= 0.f && Rules.NightNoiseLimitDb <= 200.f, "DT_GameRules", "NightNoiseLimitDb must be 0 to 200");
		Require(Rules.PowerSpikePercent >= 0.f && Rules.PowerSpikePercent <= 10000.f, "DT_GameRules", "PowerSpikePercent must be 0 to 10000");
		const FResponseRules& Responses = Data.Responses;
		Require(Responses.InspectionDelayDays >= 0 && Responses.InspectionDelayDays <= 30, "DT_HeatRules", "InspectionDelayDays must be 0 to 30");
		Require(Responses.InspectionHour >= 0 && Responses.InspectionHour < HoursPerDay, "DT_HeatRules", "InspectionHour must be 0 to 23");
		Require(Responses.InspectionOdorLimit >= 0.1f && Responses.InspectionOdorLimit <= 10.f, "DT_HeatRules", "InspectionOdorLimit must be 0.1 to 10");
		Require(Responses.InspectionGrowSeenTimes >= 0.f && Responses.InspectionGrowSeenTimes <= 10.f, "DT_HeatRules", "InspectionGrowSeenTimes must be 0 to 10");
		Require(Responses.KnockHideSeconds >= 5.f && Responses.KnockHideSeconds <= 300.f, "DT_HeatRules", "KnockHideSeconds must be 5 to 300");
		Require(Responses.KnockPassedHeatCutPercent >= 0.f && Responses.KnockPassedHeatCutPercent <= 100.f, "DT_HeatRules", "KnockPassedHeatCutPercent must be 0 to 100");
		return Problems;
	}
}
