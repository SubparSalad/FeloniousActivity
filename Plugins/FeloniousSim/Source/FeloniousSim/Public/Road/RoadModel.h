// The road, in plain C++: taking orders to people's doors instead of waiting for
// them at yours. What the player rides and what is wrong with it, where they carry
// product, who is waiting and until when, and what happens when police pull them
// over.
//
// The first release with a road is stage 3 of the roadmap ("one car", #50). Before
// then it stays switched off: DT_GameRules names no DT_RoadRules row, so
// FRules::bEnabled is false, and every call below returns EResult::Off (or zero)
// and changes nothing.
//
// The design is docs/design/vehicles.md. In short:
// - A delivery is an order with a time window. Inside it is on time, for a while
//   after it is late, and then they give up. What a regular makes of that belongs to
//   the regulars' memory, which finds each by its row name (TrustEventName).
// - An officer needs a reason to stop anyone, and the player could have known every
//   one of them (DT_StopReasons): a dead light, an old tag, a phone in the hand. If
//   no officer had a clear look, nothing happens, so the game calls MeetPatrol only
//   when one did.
// - A stop tests how the player packed (DT_CarryPlaces). What lies in sight or can
//   be smelled needs no asking. A pat-down needs a case that is already strong. The
//   trunk needs a yes, and "no" is always allowed.
// - What a stop finds goes to the case file through the case file's own search rules
//   (RoadCase.h). This model never decides what police make of it.
//
// The model doesn't move money or product, and keeps no copy of what the player
// carries. The game tells it what is where (FLoad) from the items themselves, and
// it says what police found, what the ticket costs and how long it all took.
//
// Every balance number arrives through FData, from the tables in Data/Road, except
// speeds and liters (Data/World/DT_TravelModes) and prices of vehicles
// (Data/Progression/DT_Unlocks). Time is in-game minutes since midnight at the start
// of day 1, the clock the other models and the save system use. Lives on the server
// only: a client asks to answer or to hand over, and never says what was found.
//
// Like the other models, this file and RoadModel.cpp include no Unreal headers, so
// the tests (Plugins/FeloniousSim/Tests) play months of deliveries in a moment.

#pragma once

#include "Heat/HeatModel.h" // the clock

#include <cstdint>
#include <vector>

namespace RoadSim
{
	using FCents = std::int64_t;
	using FMinute = std::int64_t;

	inline constexpr int MinutesPerHour = HeatSim::MinutesPerHour;
	inline constexpr int MinutesPerDay = HeatSim::MinutesPerDay;
	inline constexpr int MaxPlayers = 4; // co-op's most (docs/multiplayer.md)

	// The rows of DT_CarryPlaces: where product and cash can be during a run.
	enum class EPlace : std::uint8_t
	{
		OnYou,
		Bag,         // a backpack: on your back on foot and on a bike, on the back seat in a car
		Loose,       // in the car, in reach and in sight
		Trunk,
		Compartment, // Update 1
		Count
	};
	inline constexpr int PlaceCount = static_cast<int>(EPlace::Count);
	inline constexpr const char* PlaceNames[PlaceCount] = { "OnYou", "Bag", "Loose", "Trunk", "Compartment" };

	// The rows of DT_StopReasons, in the order an officer names them: the first one
	// they act on is the one they say.
	enum class EReason : std::uint8_t
	{
		KnownToPolice,
		ExpiredTag,
		BrokenTailLight,
		BrokenHeadlight,
		NoLightsAtNight,
		PhoneAtWheel,
		Speeding,
		LateNight,
		Checkpoint, // Update 1
		Count
	};
	inline constexpr int ReasonCount = static_cast<int>(EReason::Count);
	inline constexpr const char* ReasonNames[ReasonCount] = {
		"KnownToPolice", "ExpiredTag", "BrokenTailLight", "BrokenHeadlight", "NoLightsAtNight", "PhoneAtWheel", "Speeding",
		"LateNight", "Checkpoint",
	};
	static_assert(ReasonCount <= 32, "reasons are kept as bits in 32");

	// What sort of reason it is: the Kind column of DT_StopReasons.
	enum class EKind : std::uint8_t
	{
		Case,  // who you are
		Paper, // the tag
		Fault, // a part that wears out with distance and can be fixed
		Habit, // something you're doing right now
		Hour,  // when you're out
		Place, // where you're driving through
		Count
	};
	inline constexpr int KindCount = static_cast<int>(EKind::Count);
	inline constexpr const char* KindNames[KindCount] = { "Case", "Paper", "Fault", "Habit", "Hour", "Place" };

	// Who a reason can stop: the AppliesTo column of DT_StopReasons.
	enum class EApplies : std::uint8_t
	{
		Anyone, // on foot too
		Ride,   // a bike or a car
		Car,    // anything with plates
		Count
	};
	inline constexpr int AppliesCount = static_cast<int>(EApplies::Count);
	inline constexpr const char* AppliesNames[AppliesCount] = { "Anyone", "Ride", "Car" };

	// The officer's three questions: the Question column of DT_StopAnswers.
	enum class EQuestion : std::uint8_t
	{
		Why,   // "Do you know why I stopped you?"
		Where, // "Where are you headed?"
		Look,  // "Mind if I take a look?"
		Count
	};
	inline constexpr int QuestionCount = static_cast<int>(EQuestion::Count);
	inline constexpr const char* QuestionNames[QuestionCount] = { "Why", "Where", "Look" };

	// What an answer does besides moving suspicion: the Effect column of DT_StopAnswers.
	enum class EEffect : std::uint8_t
	{
		None,
		NamesReason, // the player names a reason themselves
		Consents,    // a search with their permission
		Refuses,
		Count
	};
	inline constexpr int EffectCount = static_cast<int>(EEffect::Count);
	inline constexpr const char* EffectNames[EffectCount] = { "None", "NamesReason", "Consents", "Refuses" };

	// One row of DT_RoadRules. Suspicion runs 0 to 100 and is the chance, in percent,
	// that the officer asks to look.
	struct FRules
	{
		bool bEnabled = false;           // false with no rules row: no deliveries, no cars, no stops
		float MinutesPerRealSecond = 0.f; // in-game minutes in a real second, from RealMinutesPerGameDay
		int NightStartHour = 22;         // from DT_GameRules
		int NightEndHour = 6;
		float SightMeters = 0.f;         // how near a patrol car has to be, with nothing in the way, for a clear look
		float PatrolSpeedMps = 0.f;      // how fast one rolls through a block (off-screen trips only)
		int StopAgainHours = 0;          // nobody is stopped twice for the same reason within this
		int KnownStopAgainDays = 0;      // and not for who they are, after a search that found nothing
		int WindowSeconds = 0;           // real seconds from the lights to the officer at the window
		int StopMinutes = 0;             // how long a stop takes...
		int SearchMinutes = 0;           // ...with a search on top...
		int RefusedMinutes = 0;          // ...or a ticket written slowly after a "no"...
		int DogMinutes = 0;              // ...or the wait for a dog
		float SuspicionStart = 0.f;
		float NightSuspicion = 0.f;
		float KnownSuspicion = 0.f;      // police already have a case on them
		float FumbleSuspicion = 0.f;     // seen putting something away
		float WrongNameSuspicion = 0.f;  // they named a reason the officer hadn't thought of
		float WarningChance = 0.f;       // naming the right reason ends in a warning instead of a ticket
		float OverstepChance = 0.f;      // an officer who hears "no" searches anyway, with no reason that would hold up
		float SmellLimitGrams = 0.f;     // in plain baggies in the open, enough for an officer at the window to smell
		float SmellProofShare = 1.f;     // of that, what a smell-proof bag lets out
		float DogLimitGrams = 0.f;       // enough for a dog; 0 when there are no dogs yet
		float DogChance = 0.f;           // an officer who suspects something else and hears "no" sends for one
		FCents CashQuestion = 0;         // cash police hold on to with nothing beside it
		float LitersPer100Grams = 1.f;
		int EarlyMinutes = 0;            // how long before their window someone will open the door
		int LateMinutes = 0;             // how long after it they wait before giving up
		int TagWarnDays = 0;             // the phone reminds you this long before the tag runs out
		int TagRenewDays = 0;            // and renewing it lasts this long
		float TalkSeconds = 0.f;         // real seconds of talk and money at each door
	};

	// One row of DT_CarryPlaces.
	struct FPlaceRow
	{
		bool bActive = false;     // false when the row is missing or from a later release
		float Liters = 0.f;       // 0: as much as the way you travel carries
		bool bNeedsCar = false;
		float HandOverSeconds = 0.f; // real seconds to get one order out at a door
		float SmellShare = 0.f;   // how much of its smell an officer at the window gets
		bool bInSight = false;
		bool bPatDown = false;    // a pat-down reaches it, on foot or on a bike...
		bool bPatDownInCar = false; // ...and out of a car
		float FindChance = 1.f;   // a full search finds it
		bool bCostsCar = false;   // finding it takes the car too
	};

	// One row of DT_StopReasons.
	struct FReasonRow
	{
		bool bActive = false;
		EKind Kind = EKind::Habit;
		EApplies Applies = EApplies::Car;
		float ChanceDay = 0.f;    // an officer with a clear look acts on it
		float ChanceNight = 0.f;
		FCents Ticket = 0;
		FCents Fix = 0;           // Fault and Paper: what putting it right costs...
		int FixMinutes = 0;       // ...and how long it takes
		float ChancePerKm = 0.f;  // Fault: how often it goes
	};

	// One row of DT_StopAnswers.
	inline constexpr int MaxAnswers = 32;
	struct FAnswerRow
	{
		bool bActive = false;
		EQuestion Question = EQuestion::Why;
		EEffect Effect = EEffect::None;
		float Suspicion = 0.f;
		int NeedsLevel = 0;       // in the row's NeedsSkill; the game passes the player's level
	};

	// One row of DT_Vehicles, with the columns of its row in DT_TravelModes.
	inline constexpr int MaxVehicleRows = 16;
	struct FVehicleRow
	{
		bool bActive = false;
		bool bHasPlates = false;  // a car: it has a tag, parts that wear, a trunk and a plate someone can read
		bool bStoppedAtCheckpoints = false;
		float SpeedMps = 0.f;
		float Liters = 0.f;
		int StartsWith = -1;      // an EReason it has when you buy it, or -1
		int TagDays = 0;          // how long its tag is good for when you buy it
		bool bInYourName = false; // its plate comes back to you from the first day
		float WearTimes = 1.f;    // how fast its parts go, next to an ordinary car
		float ParkSeconds = 0.f;  // real seconds lost to parking and setting off, each leg of a run
	};

	// Everything the model reads from the data tables.
	struct FData
	{
		FRules Rules;
		FPlaceRow Places[PlaceCount];
		FReasonRow Reasons[ReasonCount];
		FAnswerRow Answers[MaxAnswers];
		int AnswerCount = 0;
		FVehicleRow Vehicles[MaxVehicleRows];
		int VehicleCount = 0;
		float WalkSpeedMps = 0.f; // the Walk row of DT_TravelModes
		float WalkLiters = 0.f;
	};

	// One thing the player owns and rides.
	struct FVehicle
	{
		int Id = 0;                  // 1 and up, never reused. 0 is an empty slot
		int Row = -1;                // its row of DT_Vehicles
		std::uint32_t Broken = 0;    // Fault reasons it has now, one bit each
		double Meters = 0.0;         // driven since you got it
		double BreaksAt[ReasonCount] = {}; // Fault reasons: the distance each part goes at, or below 0 for never
		FMinute TagUntil = 0;
		int InNameOf = -1;           // the player its plate comes back to, or -1 for a last owner
	};
	inline constexpr int MaxVehicles = 8;

	enum class EDelivery : std::uint8_t
	{
		None,    // an empty slot
		Waiting,
		Done,
		Missed,  // they gave up
		CalledOff,
		Count
	};
	inline constexpr const char* DeliveryNames[static_cast<int>(EDelivery::Count)] = { "None", "Waiting", "Done", "Missed", "CalledOff" };

	// An order someone wants brought to them. The order itself (who, how much, at what
	// price) belongs to the selling model; this is when and whether you turned up.
	struct FDelivery
	{
		int Order = 0;            // the selling model's order id
		int Customer = -1;        // its customer
		std::uint32_t Place = 0;  // the door, in the game's own numbering
		FMinute From = 0;         // the window they asked for
		FMinute Until = 0;
		EDelivery State = EDelivery::None;
	};
	inline constexpr int MaxDeliveries = 48;

	// What is in one place during a run.
	struct FHeld
	{
		float Grams = 0.f;      // in plain baggies
		float ProofGrams = 0.f; // in smell-proof bags
		FCents Cash = 0;
		bool bTools = false;    // a scale or a stack of empty bags: the sign of selling
	};
	// Everything the player has with them, by place. The server counts it from the
	// items, never from what a client says.
	struct FLoad
	{
		FHeld At[PlaceCount];
	};

	// Where a stop has got to.
	enum class EStep : std::uint8_t
	{
		None,   // no stop
		Window, // pulled over: the officer is walking up (OfficerArrives)
		Why,    // each of these waits for Answer
		Where,
		Look,
		Count
	};
	inline constexpr const char* StepNames[static_cast<int>(EStep::Count)] = { "None", "Window", "Why", "Where", "Look" };

	struct FStop
	{
		EStep Step = EStep::None;
		EReason Reason = EReason::Count;
		std::uint32_t Reasons = 0;  // everything that was true at the time, one bit each
		std::uint32_t OnTicket = 0; // what the officer has noticed or been told
		int Vehicle = 0;
		FMinute Minutes = 0;        // how long it has taken so far
		float Suspicion = 0.f;
		bool bSuspect = false;      // police already have a case at reasonable suspicion
		bool bNamedIt = false;      // the player named the reason themselves
		bool bPattedDown = false;
		FLoad Load; // what they had when the officer arrived: the stop goes by this to its end
	};

	// One player on the road. In co-op everyone has their own run and their own stop.
	struct FTraveler
	{
		bool bOut = false;        // on a run
		FMinute LeftAt = 0;
		int Handed = 0;           // orders handed over this run...
		int Late = 0;             // ...and how many of those were late
		int Stops = 0;
		bool bDrove = false;      // on a bike or in a car for some of it
		FStop Stop;
		FMinute NoStopBefore = 0;
		FMinute NoKnownStopBefore = 0;
		std::uint32_t Ticketed = 0; // reasons stopped for, or owned up to with a ticket: none of them stops them again before NoStopBefore
	};

	// The road of one save: everyone in the host's run shares the cars and the orders.
	struct FRoad
	{
		FMinute Minute = 0;
		std::uint64_t RandomState = 0;
		FVehicle Vehicles[MaxVehicles] = {};
		int NextVehicle = 1;
		FDelivery Deliveries[MaxDeliveries] = {};
		FTraveler Travelers[MaxPlayers] = {};
	};

	enum class EResult : std::uint8_t
	{
		Done,
		Off,           // nothing on the road in this preset: nothing changed
		NoSuchVehicle,
		NoSuchOrder,
		NoSuchAnswer,  // not an answer to this question, from a later release, or beyond their skill
		NotNow,        // not in the state this needs, such as answering with no officer there, or no such player
		NothingToFix,
		Full           // no room for another car or order
	};

	enum class EEvent : std::uint8_t
	{
		WindowOpens, // Order: they are waiting from now on
		RunningLate, // Order: their window has closed: "u still coming?"
		GaveUp,      // Order: they have stopped waiting
		PartBroke,   // Vehicle, Reason: a light went out. Never tell the player: let them see it.
		TagWarning,  // Vehicle: the tag runs out soon
		TagExpired   // Vehicle
	};

	struct FEvent
	{
		EEvent Type = EEvent::WindowOpens;
		FMinute Minute = 0;
		int Order = 0;
		int Customer = -1;
		int Vehicle = 0;
		EReason Reason = EReason::Count;
	};

	using FEvents = std::vector<FEvent>;

	// How a handover went.
	enum class EArrival : std::uint8_t
	{
		NotExpected, // no such order, or nobody is waiting any more
		TooEarly,    // nobody's home yet: try again
		OnTime,
		Late,
		Missed,      // nobody came
		NotNow,      // an officer has pulled this player over
		Count
	};
	// The row of DT_TrustEvents for it, such as "OnTime", or "None".
	const char* TrustEventName(EArrival Arrival);

	// What practice a good day on the road is worth: Source names in DT_SkillXp.
	inline constexpr const char* CleanRunPractice = "Drive.Run.Clean";
	// A stop that ends without an arrest: for Driving in or on something, and for
	// Street smarts wherever it was.
	inline constexpr const char* DriveStopPractice = "Drive.Stop.Passed";
	inline constexpr const char* AnyStopPractice = "Stop.Passed";

	// What an officer with a clear look can see. LookUp in RoadCase.h fills in the last two.
	struct FSeen
	{
		int Vehicle = 0;          // what they are on, or 0 on foot
		bool bLightsOn = true;
		bool bPhoneInHand = false;
		bool bSpeeding = false;   // well over the limit
		bool bCheckpoint = false; // they are at the checkpoint
		bool bSuspect = false;    // police have a case on them at reasonable suspicion
		bool bCarKnown = false;   // and know this car is theirs
	};

	// Why a search happened, if one did.
	enum class ESearch : std::uint8_t
	{
		None,
		InSight,  // something lay in the open
		Smell,
		PatDown,  // police who already suspected them found it on them
		Consent,  // they said yes
		Dog,      // Update 1
		Overstep, // they said no and the officer looked anyway: it won't hold up
		Count
	};
	inline constexpr const char* SearchNames[static_cast<int>(ESearch::Count)] = {
		"None", "InSight", "Smell", "PatDown", "Consent", "Dog", "Overstep",
	};

	// How a stop ended.
	struct FStopEnd
	{
		bool bOver = false;         // false while it goes on
		EReason Reason = EReason::Count;
		std::uint32_t OnTicket = 0; // what the ticket is for, one bit per reason that costs something
		FCents Ticket = 0;
		bool bWarning = false;      // let off with a warning
		int Vehicle = 0;
		bool bPlateRun = false;     // they wrote down whose car it is
		bool bPattedDown = false;
		ESearch Search = ESearch::None;
		std::uint8_t FoundIn = 0;   // where they found something, one bit per place
		float Grams = 0.f;          // everything police take with them
		FCents Cash = 0;
		bool bTools = false;
		bool bLosesCar = false;     // found in a compartment
		bool bPassed = false;       // police left with nothing
		bool bClears = false;       // police who suspected them looked and found nothing: they stop looking for a few days
		FMinute Minutes = 0;        // how long the player was held up
	};

	struct FRunEnd
	{
		EResult Result = EResult::Done;
		FMinute Minutes = 0;
		int Handed = 0;
		int Late = 0;
		int Stops = 0;
		bool bDrove = false; // on a bike or in a car for some of it: only then is it practice for Driving
		bool bClean = false; // something handed over, nothing late, no stop and no scrape: CleanRunPractice
	};

	// A new game's road at Minute, with a random stream of its own worked out from
	// Seed. Pass the run's one seed: every other system makes a different stream from it.
	FRoad NewRoad(const FData& Data, std::uint64_t Seed, FMinute Minute);

	// A car or bike this player bought. Row is its row of DT_Vehicles. Everyone can use
	// it; if its row says so, its plate comes back to the player who bought it.
	EResult AddVehicle(FRoad& Road, const FData& Data, int Player, int Row, int& OutVehicle);
	EResult RemoveVehicle(FRoad& Road, const FData& Data, int Vehicle); // sold, or taken by police. NotNow while an officer has it pulled over
	const FVehicle* FindVehicle(const FRoad& Road, int Vehicle);

	// This player rode it this far. Parts go at a distance fixed when they were new,
	// so a long drive and many short ones wear it the same. NotNow while an officer has
	// the player or the car: nobody drives away from a stop.
	EResult Drive(FRoad& Road, const FData& Data, int Player, int Vehicle, float Meters, FEvents& OutEvents);

	// Puts one thing right: a Fault, or the Paper reason to renew the tag, which also
	// puts the car in this player's name. The game takes the money and the time.
	EResult Fix(FRoad& Road, const FData& Data, int Player, int Vehicle, EReason What, FCents& OutCost, int& OutMinutes);

	// Everything wrong with it right now that anyone could see, one bit per reason.
	std::uint32_t WrongWith(const FRoad& Road, const FData& Data, int Vehicle);

	// Every reason an officer with this look would have, one bit each.
	std::uint32_t ReasonsNow(const FRoad& Road, const FData& Data, int Player, const FSeen& Seen);

	// Someone wants an order brought to them between From and From plus WindowHours
	// (MeetingWindowHours in DT_Customers). AdvanceTo says when a window opens, unless
	// it opens this minute: then they're waiting already, and the caller says so.
	EResult AddDelivery(FRoad& Road, const FData& Data, int Order, int Customer, std::uint32_t Place, FMinute From, float WindowHours);
	// The player is at their door with it, now. In co-op, BroughtBy is whoever drove
	// them there, if someone did: it counts for that player's run as well.
	EArrival HandOver(FRoad& Road, const FData& Data, int Player, int Order, int BroughtBy = -1);
	// The player says they aren't coming. OutArrival is Missed if the window had
	// opened, so someone was waiting; before that it costs only the sale.
	EResult CallOff(FRoad& Road, const FData& Data, int Order, EArrival& OutArrival);
	const FDelivery* FindDelivery(const FRoad& Road, int Order);
	int WaitingCount(const FRoad& Road);

	// A run starts when the player leaves home with something to deliver, and ends
	// when they are back. bScraped: they hit something on the way.
	EResult LeaveHome(FRoad& Road, const FData& Data, int Player);
	FRunEnd ComeHome(FRoad& Road, const FData& Data, int Player, bool bScraped);

	// Moves the clock: windows open and close, people give up, tags run out. One call
	// for a week gives the same events as a call a minute.
	void AdvanceTo(FRoad& Road, const FData& Data, FMinute Minute, FEvents& OutEvents);

	// An officer in a patrol car or at the checkpoint has a clear look at the player.
	// Call it once as they pass, and in a shared car for the driver only. True if they
	// pull them over: the stop then waits at EStep::Window for OfficerArrives. With no
	// reason, nothing happens and no dice roll. For StopAgainHours after a stop, only a
	// reason that isn't already on a ticket counts.
	bool MeetPatrol(FRoad& Road, const FData& Data, int Player, const FSeen& Seen);

	// The officer is at the window (or walks up, on foot). The player had
	// WindowSeconds to put things away. Load is where everything is now, and bFumbled
	// says the officer saw them do it. The stop keeps this Load and goes by it to its
	// end, so moving things afterwards changes nothing it finds. Until it ends, the server must
	// still not let anyone take, sell or stash what the player or the car carries: police take
	// what they found, and a friend could have sold it by then. Anything in sight, or a smell, ends the stop
	// here with a search. Otherwise the first question waits.
	EResult OfficerArrives(FRoad& Road, const FData& Data, int Player, const FLoad& Load, bool bFumbled, FStopEnd& OutEnd);

	// The player answers the question the stop is at. Row is their answer in
	// DT_StopAnswers. Named is the reason they name, for an answer that names one.
	// Level is their level in the skill the row needs.
	EResult Answer(FRoad& Road, const FData& Data, int Player, int Row, EReason Named, int Level, FStopEnd& OutEnd);

	// How much smell reaches an officer at the window, as grams in plain baggies in the open.
	float SmellAtWindow(const FData& Data, const FLoad& Load, bool bInCar);
	// Real seconds on a run: Meters driven or walked in Legs legs, parking at the end of
	// each on anything you ride, and handing over at Doors doors with the order in Place.
	// Meters is all of it: count the walk from the curb to each door and back too.
	// VehicleRow is the row of DT_Vehicles, or -1 on foot. ShareFaster is the share of
	// the time that practice takes off, such as Driving's Drive_Smooth (0.1).
	float RunSeconds(const FData& Data, int VehicleRow, float Meters, int Legs, int Doors, EPlace Place, float ShareFaster = 0.f);
	// How much product fits. VehicleRow is the row of DT_Vehicles, or -1 on foot.
	float RoomGrams(const FData& Data, EPlace Place, int VehicleRow);

	// For trips nobody watches (a crew member's, or a test's): how many patrol cars
	// have a clear look at a trip through one block, on average, and the chance that a
	// trip with this many looks ends in a stop for one of these reasons.
	float PatrolsMet(const FData& Data, float PatrolsPerDay, float BlockMeters, float SpeedMps);
	float StopChance(const FData& Data, std::uint32_t Reasons, float Looks, bool bNight);

	bool IsNight(const FRules& Rules, FMinute Minute);
	inline constexpr std::uint32_t Bit(EReason Reason) { return 1u << static_cast<unsigned>(Reason); }

	// Checks the data for mistakes the CSV check can't see. Report(Where, Problem)
	// is called once per problem. Returns how many there were.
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
		const FRules& Rules = Data.Rules;
		if (!Rules.bEnabled)
		{
			return 0;
		}
		// Written so that a NaN fails too.
		const auto Share = [](float Value) { return Value >= 0.f && Value <= 1.f; };
		const auto Percent = [](float Value) { return Value >= 0.f && Value <= 100.f; };
		const auto Hour = [](int Value) { return Value >= 0 && Value < HeatSim::HoursPerDay; };
		const auto Minutes = [](int Value) { return Value >= 0 && Value <= MinutesPerDay; };
		const char* const RulesTable = "DT_RoadRules";
		Require(Rules.MinutesPerRealSecond > 0.f && Rules.MinutesPerRealSecond <= 60.f, RulesTable, "a real second must be above 0 in-game minutes");
		Require(Hour(Rules.NightStartHour) && Hour(Rules.NightEndHour), RulesTable, "hours must be 0 to 23");
		Require(Rules.SightMeters >= 0.f && Rules.SightMeters <= 1000.f, RulesTable, "SightMeters must be 0 to 1000");
		Require(Rules.PatrolSpeedMps > 0.f && Rules.PatrolSpeedMps <= 50.f, RulesTable, "PatrolSpeedMps must be above 0 and at most 50");
		Require(Rules.StopAgainHours >= 1 && Rules.StopAgainHours <= 168 && Rules.KnownStopAgainDays >= 0 && Rules.KnownStopAgainDays <= 60,
			RulesTable, "StopAgainHours must be 1 to 168 and KnownStopAgainDays 0 to 60");
		Require(Rules.TalkSeconds >= 0.f && Rules.TalkSeconds <= 600.f, RulesTable, "TalkSeconds must be 0 to 600");
		Require(Rules.WindowSeconds >= 0 && Rules.WindowSeconds <= 120, RulesTable, "WindowSeconds must be 0 to 120");
		Require(Minutes(Rules.StopMinutes) && Minutes(Rules.SearchMinutes) && Minutes(Rules.RefusedMinutes) && Minutes(Rules.DogMinutes)
			&& Minutes(Rules.EarlyMinutes) && Minutes(Rules.LateMinutes), RulesTable, "the Minutes columns must be 0 to 1440");
		Require(Percent(Rules.SuspicionStart) && Percent(Rules.NightSuspicion) && Percent(Rules.KnownSuspicion) && Percent(Rules.FumbleSuspicion)
			&& Percent(Rules.WrongNameSuspicion), RulesTable, "the Suspicion columns must be 0 to 100");
		Require(Share(Rules.WarningChance) && Share(Rules.OverstepChance) && Share(Rules.DogChance) && Share(Rules.SmellProofShare),
			RulesTable, "chances and shares must be 0 to 1");
		Require(Rules.SmellLimitGrams > 0.f && Rules.SmellLimitGrams <= 1.0e6f, RulesTable, "SmellLimitGrams must be above 0");
		Require(Rules.DogLimitGrams >= 0.f && Rules.DogLimitGrams <= Rules.SmellLimitGrams, RulesTable,
			"DogLimitGrams must be 0 (no dogs) up to SmellLimitGrams: a dog's nose is better than an officer's");
		Require(Rules.CashQuestion > 0, RulesTable, "CashQuestionUSD must be above 0");
		Require(Rules.LitersPer100Grams > 0.f && Rules.LitersPer100Grams <= 100.f, RulesTable, "LitersPer100Grams must be above 0");
		Require(Rules.TagWarnDays >= 0 && Rules.TagWarnDays <= 60, RulesTable, "TagWarnDays must be 0 to 60");
		Require(Rules.TagRenewDays > Rules.TagWarnDays && Rules.TagRenewDays <= 3650, RulesTable, "TagRenewDays must be longer than TagWarnDays");
		Require(Data.WalkLiters > 0.f && Data.WalkSpeedMps > 0.f, "DT_TravelModes", "the Walk row needs a speed and room to carry");

		for (int Index = 0; Index < PlaceCount; ++Index)
		{
			const FPlaceRow& Row = Data.Places[Index];
			const char* const Where = PlaceNames[Index];
			Require(Row.Liters >= 0.f && Row.Liters <= 100000.f, Where, "Liters must not be negative");
			Require(Row.HandOverSeconds >= 0.f && Row.HandOverSeconds <= 600.f, Where, "HandOverSeconds must be 0 to 600");
			Require(Share(Row.SmellShare) && Share(Row.FindChance), Where, "SmellShare and FindChance must be 0 to 1");
			Require(!Row.bActive || Row.FindChance > 0.f, Where, "FindChance must be above 0: nowhere is safe forever");
			Require(!(Row.bPatDown && Row.bNeedsCar), Where, "a pat-down can't reach into a car you aren't in");
		}
		Require(Data.Places[static_cast<int>(EPlace::OnYou)].bActive, "DT_CarryPlaces", "needs the OnYou row in use");

		for (int Index = 0; Index < ReasonCount; ++Index)
		{
			const FReasonRow& Row = Data.Reasons[Index];
			const char* const Where = ReasonNames[Index];
			Require(Share(Row.ChanceDay) && Share(Row.ChanceNight), Where, "stop chances must be 0 to 1");
			Require(Row.Ticket >= 0 && Row.Fix >= 0 && Minutes(Row.FixMinutes), Where, "TicketUSD, FixUSD and FixMinutes must not be negative");
			Require(Row.ChancePerKm >= 0.f && Row.ChancePerKm <= 1.f, Where, "ChancePerKm must be 0 to 1");
			Require(!Row.bActive || Row.Kind != EKind::Fault || (Row.ChancePerKm > 0.f && Row.Fix > 0), Where,
				"a Fault needs a ChancePerKm to break and a FixUSD to mend");
			Require(Row.Kind == EKind::Fault || !(Row.ChancePerKm > 0.f), Where, "only a Fault wears out with distance");
		}

		Require(Data.AnswerCount >= 0 && Data.AnswerCount <= MaxAnswers, "DT_StopAnswers", "has more rows than the road model allows");
		bool bHasAnswer[QuestionCount] = {};
		bool bCanRefuse = false;
		for (int Index = 0; Index < Data.AnswerCount && Index < MaxAnswers; ++Index)
		{
			const FAnswerRow& Row = Data.Answers[Index];
			Require(Row.Suspicion >= -100.f && Row.Suspicion <= 100.f, "DT_StopAnswers", "Suspicion must be -100 to 100");
			Require(Row.NeedsLevel >= 0 && Row.NeedsLevel <= 100, "DT_StopAnswers", "NeedsLevel must be 0 to 100");
			const bool bLooks = Row.Effect == EEffect::Consents || Row.Effect == EEffect::Refuses;
			Require(bLooks == (Row.Question == EQuestion::Look), "DT_StopAnswers", "every answer to Look says yes or no, and no other answer does");
			Require(Row.Effect != EEffect::NamesReason || Row.Question == EQuestion::Why, "DT_StopAnswers", "only an answer to Why names a reason");
			if (Row.bActive && Row.NeedsLevel == 0)
			{
				bHasAnswer[static_cast<int>(Row.Question)] = true;
				bCanRefuse = bCanRefuse || Row.Effect == EEffect::Refuses;
			}
		}
		Require(bHasAnswer[0] && bHasAnswer[1] && bHasAnswer[2], "DT_StopAnswers", "every question needs an answer anyone can give");
		Require(bCanRefuse, "DT_StopAnswers", "anyone can say no to a search");

		Require(Data.VehicleCount >= 0 && Data.VehicleCount <= MaxVehicleRows, "DT_Vehicles", "has more rows than the road model allows");
		for (int Index = 0; Index < Data.VehicleCount && Index < MaxVehicleRows; ++Index)
		{
			const FVehicleRow& Row = Data.Vehicles[Index];
			Require(Row.SpeedMps > 0.f && Row.SpeedMps <= 100.f && Row.Liters > 0.f, "DT_Vehicles", "TravelMode needs a speed and room to carry");
			Require(Row.TagDays >= 0 && Row.TagDays <= 3650 && Row.WearTimes >= 0.f && Row.WearTimes <= 100.f, "DT_Vehicles",
				"TagDays must be 0 to 3650 and WearTimes 0 to 100");
			Require(Row.ParkSeconds >= 0.f && Row.ParkSeconds <= 600.f, "DT_Vehicles", "ParkSeconds must be 0 to 600");
			Require(Row.bHasPlates || (Row.TagDays == 0 && Row.StartsWith < 0 && !Row.bInYourName && !(Row.WearTimes > 0.f)), "DT_Vehicles",
				"something with no plates has no tag, no lights to go out and no name on it");
			Require(Row.StartsWith >= -1 && Row.StartsWith < ReasonCount
				&& (Row.StartsWith < 0 || Data.Reasons[Row.StartsWith].Kind == EKind::Fault), "DT_Vehicles", "StartsWith must be a Fault or None");
		}
		return Problems;
	}
}
