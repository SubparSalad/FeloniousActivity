// The first rival crew, in plain C++: who else sells in your neighborhood, how
// customers choose between you and them, what the crew does about it, and the deal
// that ends the trouble.
//
// The first release with a rival is stage 3 of the roadmap (the Pressers, #203). Before
// then it stays switched off: DT_GameRules names no DT_TurfRules row, so
// FRules::bEnabled is false, and every call below returns EResult::Off (or nothing)
// and changes nothing.
//
// The design is docs/rivals.md. In short:
// - Turf is customers, not a flag. Every day a few percent of a block's customers shop
//   around and pick by who they know, price and reliability. Your turf is your share of
//   what the block spent in the last 14 days, so a block you stop working fades by itself.
// - Named regulars don't roll dice. One who trusts you is on your side: they shrug off a
//   late bag, vouch for your weight and show you the crew's offer. One who doesn't
//   leaves after you let them down twice, never without a warning, and tries you again later.
// - The crew keeps real books and two numbers about you: grudge, for every point of
//   share above what they put up with, and respect, for keeping your word.
// - Trouble climbs one step at a time: they know your name, a notice, a warning. From the
//   warning on they can make a small move, at most one a week, each with a sign the day
//   before (WarningSignDays).
// - There is always a way out: the deal to keep to your side.
//
// This is the first crew only. Terms and tax, price wars, robberies, tips, police raids on
// crews and more than one crew come with later releases, so rows of those releases aren't
// read here and the model plays the one crew of its release.
//
// The model doesn't move the player's money or product. The game tells it what was sold
// (RecordSale) and how each visit went (RecordVisit), and it says what the crew did.
// RivalStreet.h joins it to the selling model and to the landlord's inspection.
//
// Every balance number arrives through FData, from the tables in Data/Rivals and, for what
// a block's customers spend, Data/World/DT_Blocks. Time is in-game minutes since midnight
// at the start of day 1, the clock the other models and the save system use. Server only:
// players see the notebook's words for a block, the messages and the offers. Grudge,
// respect and the crew's cash never leave the server.
//
// Like the other models, this file and RivalModel.cpp include no Unreal headers, so the
// tests (Plugins/FeloniousSim/Tests) play a hundred days beside a crew in a moment.

#pragma once

#include "Heat/HeatModel.h" // the clock

#include <cstdint>
#include <vector>

namespace RivalSim
{
	using FCents = std::int64_t;
	using FMinute = std::int64_t;

	inline constexpr int MinutesPerHour = HeatSim::MinutesPerHour;
	inline constexpr int MinutesPerDay = HeatSim::MinutesPerDay;
	inline constexpr int DaysPerWeek = 7;

	// The rows of DT_RivalSteps this release has: how far trouble has climbed.
	enum class EStep : std::uint8_t
	{
		Watching, // they know your name, or don't yet (FRivals::bKnowYou)
		Notice,   // a card: whose block this is. It costs nothing
		Warning,  // the second message knows something about you. Small moves start
		Count
	};
	inline constexpr int StepCount = static_cast<int>(EStep::Count);
	inline constexpr const char* StepNames[StepCount] = { "Watching", "Notice", "Warning" };

	// The rows of DT_RivalMoves this release has.
	enum class EMove : std::uint8_t
	{
		SpreadWord,    // a story that your bags are light: you look less reliable for a while
		LeanOnRegular, // a free first bag for one of your regulars, or for a few customers on a block
		LandlordWord,  // the landlord hears something, and an inspection is announced
		Count
	};
	inline constexpr int MoveCount = static_cast<int>(EMove::Count);
	inline constexpr const char* MoveNames[MoveCount] = { "SpreadWord", "LeanOnRegular", "LandlordWord" };

	// The rows of DT_TurfLevels this release has: how you stand on a block, in the
	// notebook's words.
	enum class ELevel : std::uint8_t
	{
		Nobody,
		Known,
		Working,
		Count
	};
	inline constexpr int LevelCount = static_cast<int>(ELevel::Count);
	inline constexpr const char* LevelNames[LevelCount] = { "Nobody", "Known", "Working" };

	// The rows of DT_RivalStanding this release has: what the crew remembers.
	enum class EStanding : std::uint8_t
	{
		KeptADeal,
		AskedForASitDown,
		TookARegular,
		HurtTheirName,
		LeftTheBlock,
		Count
	};
	inline constexpr int StandingCount = static_cast<int>(EStanding::Count);
	inline constexpr const char* StandingNames[StandingCount] = {
		"KeptADeal", "AskedForASitDown", "TookARegular", "HurtTheirName", "LeftTheBlock",
	};

	// One row of DT_TurfRules.
	struct FRules
	{
		bool bEnabled = false;            // false with no rules row: no crew, no blocks, no moves
		int SalesWindowDays = 0;          // turf counts sales in this many days
		float ShopAroundPerDay = 0.f;     // share of customers who look around each day
		float PricePower = 0.f;           // how strongly they weigh price...
		float ReliabilityPower = 0.f;     // ...and how often you turn up with the right bag
		float ReachStart = 0.f;           // share of the neighborhood that has heard of you after your first day of selling there...
		int ReachDays = 0;                // ...and the days of selling until everyone has
		float StartingReliability = 0.f;  // how reliable people take you for before you've shown them
		int RememberedVisits = 0;         // about how many of your last visits your reliability is made of
		float LoyalTrust = 0.f;           // a named regular who trusts you more than this (0 to 100) is on your side
		int StrikesToLeave = 0;           // let another one down on this many days...
		int StrikeDays = 0;               // ...with no more than this many days between, and they buy from the crew
		int AwayDays = 0;                 // the least they stay away: then they're back once you're the more reliable one
		int SecondChanceDays = 0;         // after this long they try you again whatever they have heard
		float RespectShare = 0.f;         // the most that respect adds to your turf, as a share of it
		float ToleratedPercent = 0.f;     // the share of their blocks a crew puts up with...
		float ToleranceRisePerWeek = 0.f; // ...and how many points a week it gets used to, once it has sent a notice
		float GrudgePerPointPerDay = 0.f; // for each point above that
		float GrudgeFadePerDay = 0.f;
		float RespectFadePerWeek = 0.f;
		float StepDownGrudge = 0.f;       // a step ends once grudge is this far under what it took to reach it, or gone
		int DecisionHour = 0;             // when the day's customers have chosen and the crew decides
		int HostileMovesPerWeek = 0;
		int PlayersPerExtraMove = 0;      // one more a week for every this many players online (0: never)
		int WarningSignDays = 0;          // between the sign and the move. Never 0: no sign, no move
		FMinute QuietMinutes = 0;         // in-game minutes a move that is due waits after loading, once, from QuietMinutesAfterLoading
		float SignatureTimes = 1.f;       // how much more often a crew reaches for its signature move
		int FoldAfterBrokeDays = 0;       // days with no cash before a crew gives up
	};

	// The row of DT_RivalCrews for the crew of this release.
	struct FCrewRow
	{
		bool bActive = false;
		EMove Signature = EMove::Count;
		EStep MaxStep = EStep::Watching;  // the last step they take, or the last this release has
		float PriceFactor = 1.f;          // their price against the usual one
		float Reliability = 0.f;          // how often they turn up on time with the right bag
		FCents StartingCash = 0;
		float Margin = 0.f;               // what's left of a sale after supplies, as a share
		FCents FixedCostPerWeek = 0;
		float Tribute = 0.f;              // the share of a sale that goes to someone above them
		float GrudgeScale = 1.f;
		float Boldness = 0.f;             // half of this is the chance a day that they act when they could
		float KeepsWord = 1.f;            // one minus this is the chance they break a deal over its whole length
	};

	// One block the crew sells on: a row of DT_RivalBlocks, with its row of DT_Blocks.
	inline constexpr int MaxBlocks = 32;
	struct FBlockRow
	{
		float Buyers = 0.f;               // customers who live there
		FCents DemandPerWeek = 0;         // what they spend between them
		float StartShare = 0.f;           // the crew's share of them before you arrive
		bool bHome = false;               // the crew's own block
		bool bWalkable = true;            // false: you hear about it by phone until a later release
	};

	// One row of DT_RivalSteps.
	struct FStepRow
	{
		bool bActive = false;
		float MinGrudge = 0.f;
		int MinDaysOnStepBefore = 0;
		bool bHostile = false;            // moves can happen here
	};

	// One row of DT_RivalMoves.
	struct FMoveRow
	{
		bool bActive = false;
		bool bCrewCan = false;            // Who is Rival or Both
		bool bYouCan = false;             // Who is Player or Both
		EStep MinStep = EStep::Warning;
		FCents Cost = 0;
		int LastsDays = 0;
		int CooldownDays = 0;
		float ReliabilityChange = 0.f;    // on the victim, as a share: -0.1 looks a tenth less reliable
		float ShareTaken = 0.f;           // share of a block's customers that changes hands at once
		EStanding IfTraced = EStanding::Count; // what the crew remembers if it finds out it was you
		float TraceChance = 0.f;
	};

	// The KeepYourSide row of DT_RivalDeals.
	struct FDealRow
	{
		bool bActive = false;
		EStep FromStep = EStep::Notice;
		float MinRespect = 0.f;
		float MaxGrudge = 100.f;
		float CapPercent = 0.f;           // the most of their blocks you may hold
		float SlackPercent = 0.f;         // points over that they let pass
		int OverDays = 0;                 // days in a row further over than that before the deal is off
		FCents Upfront = 0;
		int LastsDays = 0;
		float GrudgeAtSigning = 0.f;
		float GrudgePerDay = 0.f;
		float RespectPerWeek = 0.f;
		float BreakGrudge = 0.f;
		float BreakRespect = 0.f;
		bool bNeedsSecondKey = false;     // with two or more players online, two have to agree
	};

	// One row of DT_RivalStanding.
	struct FStandingRow
	{
		bool bActive = false;
		float Grudge = 0.f;
		float Respect = 0.f;
		int EveryDays = 0;                // how many days it takes, or how often it counts; 0 for each time it happens
	};

	// One row of DT_TurfLevels.
	struct FLevelRow
	{
		bool bActive = false;
		float MinPercent = 0.f;           // the turf it starts at
		float NewcomersFirst = 0.f;       // share of the block's new customers who come to you before they look around
		float PatrolShare = 0.f;          // how much of the block's patrol attention lands on you, for whoever plays the patrols
	};

	// Everything the model reads from the data tables.
	struct FData
	{
		FRules Rules;
		FCrewRow Crew;
		FBlockRow Blocks[MaxBlocks];
		int BlockCount = 0;
		FStepRow Steps[StepCount];
		FMoveRow Moves[MoveCount];
		FDealRow Deal;
		FStandingRow Standing[StandingCount];
		FLevelRow Levels[LevelCount];
	};

	// ----- what the model remembers -----

	// One block. A block of the tables that isn't here yet starts fresh on the next day.
	struct FBlock
	{
		int Row = -1;                     // its row in FData::Blocks
		float Yours = 0.f;                // share of its customers who text you first...
		float Theirs = 0.f;               // ...and who text the crew. The rest text somebody else
		FCents SoldToday = 0;             // yours, since the last DecisionHour
		std::vector<FCents> Sold;         // yours, one number a day, oldest first, at most SalesWindowDays
		ELevel Level = ELevel::Nobody;    // as of the last DecisionHour
	};

	// What the crew has to do with one named regular.
	struct FTie
	{
		int Customer = -1;                // the selling model's customer
		int Strikes = 0;                  // days you let them down lately
		FMinute LastStrike = 0;
		bool bWarned = false;             // they have said so since. Nobody leaves over bad visits without it
		bool bAsked = false;              // the crew has made them its offer. It asks each of them once
		bool bAway = false;               // they buy from the crew for now...
		int DaysAway = 0;                 // ...and have for this many days
	};

	// The move the crew is about to make. The player has seen its sign.
	struct FPending
	{
		EMove Move = EMove::Count;        // Count: none
		int Block = -1;                   // LeanOnRegular: where, a row of FData::Blocks
		int Customer = -1;                // LeanOnRegular: who, or -1 for a few customers on the block
		FMinute At = 0;
		bool bPutOff = false;             // it has waited once after a load, and won't again (AfterLoading)
	};

	struct FDeal
	{
		bool bOn = false;
		int DaysKept = 0;                 // since it was signed
		int DaysLeft = 0;                 // until it runs out, or runs on
		int DaysOver = 0;                 // days in a row you've been over the line
		bool bRenew = true;               // when it runs out it runs on
	};

	// The crew of one save, and where everyone stands. It belongs to the host's run: one
	// share, one grudge and one respect for all the players in it.
	struct FRivals
	{
		FMinute Minute = 0;
		std::uint64_t RandomState = 0;       // the crew's dice: a deal they break and the moves they plan
		std::uint64_t PlayerRandomState = 0; // yours: whether a move of yours is traced, and whether somebody new picks you
		int DecidedDay = 0;               // the last day whose DecisionHour has passed
		std::vector<FBlock> Blocks;
		std::vector<FTie> Ties;

		// You, as the street sees you.
		bool bTakingNew = false;          // people you don't know may text you (TakeNewCustomers)
		int DaysSelling = 0;              // days you sold something on their blocks, up to ReachDays
		int DaysIdle = 0;                 // days in a row you didn't
		float Reliability = 0.f;          // 0 to 1
		float Price = 1.f;                // what you charge against the usual price, over all you sold lately...
		FCents PriceOver = 0;             // ...which came to this much at the usual price. It fades a little every day
		int StoryDays = 0;                // days a story about you still goes round

		// The crew.
		FCents Cash = 0;
		int BrokeDays = 0;
		bool bFolded = false;             // out of business, for good
		int TheirStoryDays = 0;           // days a story about them still goes round
		bool bKnowYou = false;            // they have noticed you
		EStep Step = EStep::Watching;
		int DaysOnStep = 0;
		float Grudge = 0.f;               // 0 to 100
		float Respect = 0.f;              // 0 to 100
		float Tolerated = 0.f;            // percent of their blocks they put up with by now
		int LastDone[MoveCount] = {};     // the day they last chose each move; 0 for never
		FPending Pending;
		FDeal Deal;

		// What you did to them.
		int YouLastDid[MoveCount] = {};   // the day; 0 for never
		int LastSitDown = 0;              // the day; 0 for never
		bool bOffered = false;            // they have said a deal is there to be had
	};

	enum class EResult : std::uint8_t
	{
		Done,
		Off,            // no rival in this preset: nothing changed
		NoSuchBlock,    // not one of the crew's blocks
		NotNow,         // nobody to talk to, no deal to end, or trouble hasn't come that far
		TooSoon,        // you did it not long ago
		NeedsSecondKey, // with friends online, one more has to agree
		Refused         // they don't trust you enough, or are too angry
	};

	enum class EEvent : std::uint8_t
	{
		StepChanged,   // Step, Before. Up or down one. Watching from Watching, the first time, is a new face at the bus stop, twice
		LevelChanged,  // Block, Level: the notebook's page has a new word for you
		SignShown,     // Move, Block, Customer, At: the crew's move comes then
		MoveMade,      // Move, Block, Customer: it came. The landlord's inspection is announced by RivalStreet.h
		StoryEnded,    // bByThem: about them; otherwise about you, because a regular vouched for you or it wore off
		RegularWarned, // Customer: let them down once more and they're gone
		RegularLeft,   // Customer, Block: they buy from the crew for now. bByThem: the crew's offer did it
		RegularTold,   // Customer, Block: the crew made them an offer, and they showed you the text
		RegularBack,   // Customer: they text you again
		DealOffered,   // the deal to keep to your side is on the table
		DealSigned,
		DealLine,      // you're over the line: this many more days (Days) and the deal is off
		DealBroken,    // bByThem, or by you
		DealEnded,     // it ran out, and you had said it would
		Traced,        // Move: they found out it was you
		CrewFolded,    // they're out of business
		Count
	};
	inline constexpr int EventCount = static_cast<int>(EEvent::Count);
	// The shared game events they become, in the same order.
	inline constexpr const char* EventNames[EventCount] = {
		"Rival.Step.Changed", "Turf.Level.Changed", "Rival.Sign.Shown", "Rival.Move.Made", "Rival.Story.Ended",
		"Rival.Regular.Warned", "Rival.Regular.Left", "Rival.Regular.Told", "Rival.Regular.Back",
		"Rival.Deal.Offered", "Rival.Deal.Signed", "Rival.Deal.Line", "Rival.Deal.Broken", "Rival.Deal.Ended",
		"Rival.Move.Traced", "Rival.Crew.Folded",
	};

	struct FEvent
	{
		EEvent Type = EEvent::StepChanged;
		FMinute Minute = 0;
		EStep Step = EStep::Watching;
		EStep Before = EStep::Watching;   // StepChanged: the step they were on
		ELevel Level = ELevel::Nobody;
		EMove Move = EMove::Count;
		int Block = -1;                   // a row of FData::Blocks
		int Customer = -1;
		FMinute At = 0;
		int Days = 0;
		bool bByThem = false;
	};

	using FEvents = std::vector<FEvent>;

	// ----- what the game tells it -----

	// One named regular who buys from you, as they are right now.
	struct FRegular
	{
		int Customer = -1;
		int Block = -1;                   // where they live, a row of FData::Blocks
		float Trust = 0.f;                // 0 to 100
		float Friends = 0.f;              // how often they send a friend (ReferralChancePerWeek): the crew courts whoever knows the most people
	};

	// What the crew has to know about the world when time moves.
	struct FAround
	{
		int PlayersOnline = 1;
		std::vector<FRegular> Regulars;   // named ones only, in any order
	};

	// How a visit went.
	enum class EVisit : std::uint8_t
	{
		Good,       // on time with a fair bag
		Late,
		Light,      // the bag was short
		Missed,     // you never came, never opened or never answered
		TurnedDown, // you said no to an order: out of stock, as far as they know. No regular holds it against you
		Count
	};
	inline constexpr const char* VisitNames[static_cast<int>(EVisit::Count)] = { "Good", "Late", "Light", "Missed", "TurnedDown" };

	struct FVisit
	{
		EVisit How = EVisit::Good;
		int Block = -1;                   // where they live, a row of FData::Blocks, or -1 for anywhere else
		int Customer = -1;                // a named regular, or -1
		float Trust = 0.f;                // a named regular's trust, after this visit
	};

	// A new game's rivals at Minute, with a random stream of their own worked out from
	// Seed. Pass the run's one seed: every other system makes a different stream from it.
	FRivals NewRivals(const FData& Data, std::uint64_t Seed, FMinute Minute);

	// Where your row of dice starts, worked out from the crew's: for a new run, and for a save
	// from before there were two.
	std::uint64_t FirstPlayerDice(std::uint64_t CrewDice);

	// You sold something to someone who lives on this block. Usual is what the bag costs at
	// the going rate.
	EResult RecordSale(FRivals& Rivals, const FData& Data, int Block, FCents Paid, FCents Usual);
	// Somebody's visit is over.
	EResult RecordVisit(FRivals& Rivals, const FData& Data, const FVisit& Visit, FEvents& OutEvents);

	// The player says whether people they don't know may text them. No is how you stay
	// small: nobody new comes, and those who look around can still leave.
	EResult TakeNewCustomers(FRivals& Rivals, const FData& Data, bool bYes);

	// Moves the clock. Customers choose, the crew's books close and it decides, once a day at
	// DecisionHour. One call for a week gives the same events as a call a minute, for as long
	// as Around stays the same.
	void AdvanceTo(FRivals& Rivals, const FData& Data, const FAround& Around, FMinute Minute, FEvents& OutEvents);

	// The run was just loaded: a move that was due in the next QuietMinutes comes right after
	// them instead. Each move waits like that once, so reloading never makes it go away.
	void AfterLoading(FRivals& Rivals, const FData& Data);

	// ----- what the player can do about it -----

	// Keep to your side. Agreed is how many of the players online said yes. A move they
	// had planned is put aside while the deal holds (it stays in Pending, and doesn't
	// land). It is forgotten when a whole term has been kept (the deal runs out, or runs
	// on into its next term), when it all blows over, or when they break it. If you break it,
	// the move is on again at its hour, or at once if that hour has passed, and until it
	// has landed they won't sign again (NotNow).
	EResult SignDeal(FRivals& Rivals, const FData& Data, int PlayersOnline, int Agreed, FCents& OutCost, FEvents& OutEvents);
	EResult BreakDeal(FRivals& Rivals, const FData& Data, FEvents& OutEvents); // now, and they'll remember it
	EResult RenewDeal(FRivals& Rivals, const FData& Data, bool bRenew);        // false: let it run out, which nobody minds
	EResult AskForSitDown(FRivals& Rivals, const FData& Data);

	// Your own small move against the crew, at the same price and with the same risk. Block is
	// where, for LeanOnRegular. The game takes the money.
	EResult MakeMove(FRivals& Rivals, const FData& Data, EMove Move, int Block, FCents& OutCost, FEvents& OutEvents);

	// ----- what it looks like -----

	const FBlock* FindBlock(const FRivals& Rivals, int Block);
	const FTie* FindTie(const FRivals& Rivals, int Customer);

	// Your share of what this block, or all of the crew's blocks together, spent in the last
	// SalesWindowDays, 0 to 1, as of the last DecisionHour.
	float SalesShare(const FRivals& Rivals, const FData& Data, int Block);
	float SalesShareOfAll(const FRivals& Rivals, const FData& Data);
	// The same with respect on top: your turf.
	float Turf(const FRivals& Rivals, const FData& Data, int Block);

	// How many of a block's customers text you first.
	float CustomersOn(const FRivals& Rivals, const FData& Data, int Block);
	// Somebody new on this block wants a dealer. True if they text you.
	bool NewcomerPicksYou(FRivals& Rivals, const FData& Data, int Block);

	// Whose block it is, for its page in the notebook.
	enum class EHolder : std::uint8_t
	{
		Nobody, // nobody here sells enough to call it theirs
		You,
		Crew,
		Count
	};
	inline constexpr const char* HolderNames[static_cast<int>(EHolder::Count)] = { "Nobody", "You", "Crew" };
	struct FBlockPage
	{
		EHolder Whose = EHolder::Nobody;
		ELevel Yours = ELevel::Nobody;
		ELevel Theirs = ELevel::Nobody;
		bool bTheirHome = false;
		bool bWalkable = true;
	};
	FBlockPage BlockPage(const FRivals& Rivals, const FData& Data, int Block);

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
		const auto Change = [](float Value) { return Value >= -100.f && Value <= 100.f; };
		const auto Days = [](int Value, int Least) { return Value >= Least && Value <= 365; };
		const char* const RulesTable = "DT_TurfRules";
		Require(Rules.SalesWindowDays >= 1 && Rules.SalesWindowDays <= 60, RulesTable, "SalesWindowDays must be 1 to 60");
		Require(Rules.ShopAroundPerDay > 0.f && Rules.ShopAroundPerDay <= 1.f, RulesTable, "ShopAroundPercentPerDay must be above 0 and at most 100");
		Require(Rules.PricePower >= 0.f && Rules.PricePower <= 10.f && Rules.ReliabilityPower >= 0.f && Rules.ReliabilityPower <= 10.f,
			RulesTable, "PricePower and ReliabilityPower must be 0 to 10");
		Require(Share(Rules.ReachStart) && Days(Rules.ReachDays, 1), RulesTable, "ReachStartPercent must be 0 to 100 and ReachDays 1 to 365");
		Require(Share(Rules.StartingReliability), RulesTable, "StartingReliability must be 0 to 1");
		Require(Rules.RememberedVisits >= 1 && Rules.RememberedVisits <= 1000, RulesTable, "RememberedVisits must be 1 to 1000");
		Require(Percent(Rules.LoyalTrust), RulesTable, "LoyalTrust must be 0 to 100");
		Require(Rules.StrikesToLeave >= 2 && Rules.StrikesToLeave <= 10, RulesTable, "StrikesToLeave must be 2 to 10: nobody leaves without a warning");
		Require(Days(Rules.StrikeDays, 1) && Days(Rules.AwayDays, 1), RulesTable, "StrikeDays and AwayDays must be 1 to 365");
		Require(Days(Rules.SecondChanceDays, 1) && Rules.SecondChanceDays >= Rules.AwayDays, RulesTable, "SecondChanceDays must be AwayDays to 365");
		Require(Share(Rules.RespectShare), RulesTable, "RespectSharePercent must be 0 to 100");
		Require(Percent(Rules.ToleratedPercent) && Percent(Rules.ToleranceRisePerWeek), RulesTable, "tolerated shares must be 0 to 100");
		Require(Rules.GrudgePerPointPerDay > 0.f && Percent(Rules.GrudgePerPointPerDay) && Percent(Rules.GrudgeFadePerDay) && Percent(Rules.RespectFadePerWeek)
			&& Percent(Rules.StepDownGrudge), RulesTable, "the grudge and respect columns must be 0 to 100, and GrudgePerPointPerDay above 0");
		Require(Rules.DecisionHour >= 0 && Rules.DecisionHour < HeatSim::HoursPerDay, RulesTable, "DecisionHour must be 0 to 23");
		Require(Rules.HostileMovesPerWeek >= 0 && Rules.HostileMovesPerWeek <= DaysPerWeek && Rules.PlayersPerExtraMove >= 0, RulesTable,
			"HostileMovesPerWeek must be 0 to 7 and PlayersPerExtraMove 0 or more");
		Require(Rules.WarningSignDays >= 1 && Rules.WarningSignDays <= DaysPerWeek, RulesTable, "WarningSignDays must be 1 to 7: no sign, no move");
		Require(Rules.QuietMinutes >= 0 && Rules.QuietMinutes <= MinutesPerDay, RulesTable, "QuietMinutesAfterLoading must be at most an in-game day");
		Require(Rules.SignatureTimes >= 1.f && Rules.SignatureTimes <= 100.f, RulesTable, "SignatureTimes must be 1 to 100");
		Require(Days(Rules.FoldAfterBrokeDays, 1), RulesTable, "FoldAfterBrokeDays must be 1 to 365");

		const FCrewRow& Crew = Data.Crew;
		const char* const CrewTable = "DT_RivalCrews";
		Require(Crew.bActive, CrewTable, "needs exactly one crew in this release: more than one isn't built yet");
		Require(Crew.PriceFactor >= 0.1f && Crew.PriceFactor <= 10.f, CrewTable, "PriceFactor must be 0.1 to 10");
		Require(Share(Crew.Reliability) && Share(Crew.Margin) && Share(Crew.Tribute) && Share(Crew.Boldness) && Share(Crew.KeepsWord), CrewTable,
			"Reliability, MarginPercent, TributePercent, Boldness and KeepsWord must be shares");
		Require(Crew.StartingCash >= 0 && Crew.FixedCostPerWeek >= 0, CrewTable, "money must not be negative");
		Require(Crew.GrudgeScale >= 0.f && Crew.GrudgeScale <= 10.f, CrewTable, "GrudgeScale must be 0 to 10");
		const int Signature = static_cast<int>(Crew.Signature);
		Require(Signature < MoveCount && Data.Moves[Signature].bActive && Data.Moves[Signature].bCrewCan, CrewTable, "SignatureMove must be a move the crew can make in this release");

		Require(Data.BlockCount >= 1 && Data.BlockCount <= MaxBlocks, "DT_RivalBlocks", "the crew needs 1 to 32 blocks");
		int Homes = 0;
		for (int Index = 0; Index < Data.BlockCount && Index < MaxBlocks; ++Index)
		{
			const FBlockRow& Row = Data.Blocks[Index];
			Require(Row.Buyers > 0.f && Row.Buyers <= 1.0e6f && Row.DemandPerWeek >= 100, "DT_Blocks", "a block a crew sells on needs customers who spend something");
			Require(Share(Row.StartShare), "DT_RivalBlocks", "StartSharePercent must be 0 to 100");
			Homes += Row.bHome ? 1 : 0;
		}
		Require(Homes == 1, "DT_RivalBlocks", "a crew has exactly one home block");

		for (int Index = 0; Index < StepCount; ++Index)
		{
			const FStepRow& Row = Data.Steps[Index];
			const char* const Where = StepNames[Index];
			Require(Row.bActive, Where, "the model needs this row of DT_RivalSteps");
			Require(Percent(Row.MinGrudge) && Row.MinDaysOnStepBefore >= 0 && Row.MinDaysOnStepBefore <= 365, Where, "MinGrudge must be 0 to 100 and MinDaysOnStepBefore 0 to 365");
			Require(Index == 0 || Row.MinGrudge > Data.Steps[Index - 1].MinGrudge, Where, "each step needs more grudge than the one before");
			Require(Index >= static_cast<int>(EStep::Warning) || !Row.bHostile, Where, "nothing hostile before the warning");
		}

		for (int Index = 0; Index < MoveCount; ++Index)
		{
			const FMoveRow& Row = Data.Moves[Index];
			const char* const Where = MoveNames[Index];
			Require(Row.bActive, Where, "the model needs this row of DT_RivalMoves");
			Require(Row.Cost >= 0 && Row.LastsDays >= 0 && Row.LastsDays <= 365, Where, "CostUSD and LastsDays must not be negative");
			Require(Days(Row.CooldownDays, DaysPerWeek), Where, "CooldownDays must be at least a week: the weekly limit counts on it");
			Require(Row.ReliabilityChange >= -1.f && Row.ReliabilityChange <= 0.f && Share(Row.ShareTaken) && Share(Row.TraceChance), Where,
				"ReliabilityChangePercent must be -100 to 0, SharePointsTaken 0 to 100 and TraceChance 0 to 1");
			Require(!Row.bCrewCan || Data.Steps[static_cast<int>(Row.MinStep)].bHostile, Where, "a crew's move needs a hostile step");
		}
		Require(Data.Moves[static_cast<int>(EMove::SpreadWord)].ReliabilityChange < 0.f && Data.Moves[static_cast<int>(EMove::SpreadWord)].LastsDays > 0, "SpreadWord",
			"a story has to cost some reliability for some days");
		Require(Data.Moves[static_cast<int>(EMove::LeanOnRegular)].ShareTaken > 0.f, "LeanOnRegular", "SharePointsTaken must be above 0");

		const FDealRow& Deal = Data.Deal;
		const char* const DealTable = "DT_RivalDeals";
		Require(Deal.bActive, DealTable, "needs the KeepYourSide row: there is always a peaceful way out");
		Require(Percent(Deal.MinRespect) && Percent(Deal.MaxGrudge) && Percent(Deal.CapPercent) && Percent(Deal.SlackPercent), DealTable, "respect, grudge and shares must be 0 to 100");
		Require(Deal.CapPercent > Rules.ToleratedPercent, DealTable, "ShareCapPercent must be above ToleratedSharePercent, or there is nothing to sign for");
		Require(Days(Deal.LastsDays, 1) && Days(Deal.OverDays, 2), DealTable, "LastsDays must be 1 to 365, and OverCapDays at least 2 so there is time to pull back");
		Require(Deal.Upfront >= 0 && Change(Deal.GrudgeAtSigning) && Change(Deal.GrudgePerDay) && Change(Deal.RespectPerWeek) && Change(Deal.BreakGrudge)
			&& Change(Deal.BreakRespect), DealTable, "changes must be -100 to 100, and UpfrontUSD not negative");

		for (int Index = 0; Index < StandingCount; ++Index)
		{
			const FStandingRow& Row = Data.Standing[Index];
			Require(Row.bActive, StandingNames[Index], "the model needs this row of DT_RivalStanding");
			Require(Change(Row.Grudge) && Change(Row.Respect) && Row.EveryDays >= 0 && Row.EveryDays <= 365, StandingNames[Index],
				"changes must be -100 to 100 and EveryDays 0 to 365");
		}
		Require(Data.Standing[static_cast<int>(EStanding::KeptADeal)].EveryDays > 0 && Data.Standing[static_cast<int>(EStanding::AskedForASitDown)].EveryDays > 0
			&& Data.Standing[static_cast<int>(EStanding::LeftTheBlock)].EveryDays > 0, "DT_RivalStanding", "KeptADeal, AskedForASitDown and LeftTheBlock need EveryDays");

		for (int Index = 0; Index < LevelCount; ++Index)
		{
			const FLevelRow& Row = Data.Levels[Index];
			const char* const Where = LevelNames[Index];
			Require(Row.bActive, Where, "the model needs this row of DT_TurfLevels");
			Require(Percent(Row.MinPercent) && Share(Row.NewcomersFirst) && Share(Row.PatrolShare), Where, "percents must be 0 to 100");
			Require(Index == 0 ? !(Row.MinPercent > 0.f) : Row.MinPercent > Data.Levels[Index - 1].MinPercent, Where, "levels start at 0 and each needs more than the one before");
		}
		return Problems;
	}
}
