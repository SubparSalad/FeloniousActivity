// The crew, in plain C++: the people who work for the player. Who can be hired,
// what they do in a shift, what they cost, how good and how loyal they are, what
// they get wrong, what they take, and what they tell police.
//
// The first release with a crew is Update 2 of the roadmap ("AI crew"). Before
// then it stays switched off: DT_GameRules names no DT_CrewRules row, so
// FRules::bEnabled is false, and every call below returns EResult::Off (or zero)
// and changes nothing.
//
// The design is docs/design/crew.md. In short:
// - Every hire takes a chore off the player and adds a person who knows.
// - A shift does some work, loses a little (honest loss), and sometimes goes
//   wrong (DT_CrewMistakes). Skill makes them faster and more careful.
// - Some people take a little for themselves. It hides inside the honest loss:
//   the game tells the player what was handed over and what came back, never why.
// - Loyalty moves with how the player treats people (DT_CrewLoyalty): paying on
//   time, raises, bail, being left inside. Nerve, reliability and honesty are who
//   they are. All four are hidden; the player reads them from what people do.
// - Everyone learns what they work next to. Someone who is held, scared or let go
//   angry can tell police that much and no more, and can name only the players
//   they have met. A manager can stand in between.
// - Crew signals (CrewSignals.h) go to the case file, and heat events go to the
//   heat model. This model never decides what police do with them.
//
// The model doesn't move money or product. It says what is owed, what work was
// done and what went missing; the game takes the cash from the jar and the grams
// from the shelf.
//
// Every balance number arrives through FData, from the tables in Data/Crew.
// Time is in-game minutes since midnight at the start of day 1, the clock the
// other models and the save system use. Lives on the server only.
//
// Like the other models, this file and CrewModel.cpp include no Unreal headers,
// so the tests (Plugins/FeloniousSim/Tests) run years of payroll in a moment.

#pragma once

#include "Crew/CrewSignals.h"
#include "Heat/HeatModel.h"

#include <cstdint>
#include <vector>

namespace CrewSim
{
	using FCents = std::int64_t;
	using FMinute = std::int64_t;

	inline constexpr int MinutesPerHour = HeatSim::MinutesPerHour;
	inline constexpr int MinutesPerDay = HeatSim::MinutesPerDay;
	inline constexpr int DaysPerWeek = 7;

	// The rows of DT_CrewRoles, in order.
	enum class ERole : std::uint8_t
	{
		Runner,     // takes orders to customers: the street seller
		Lookout,
		Trimmer,
		Grower,
		Attendant,  // a front's counter
		Accountant, // a front's books
		Handyman,
		Driver,
		Cook,       // invented chemistry only (content rule 2)
		Breeder,
		Enforcer,
		Manager,    // a promotion: runs the crew when the player can't
		Count
	};
	inline constexpr int RoleCount = static_cast<int>(ERole::Count);
	inline constexpr const char* RoleNames[RoleCount] = {
		"Runner", "Lookout", "Trimmer", "Grower", "Attendant", "Accountant", "Handyman", "Driver", "Cook", "Breeder",
		"Enforcer", "Manager",
	};

	// The rows of DT_CrewLoyalty: what moves someone's loyalty.
	enum class ELoyalty : std::uint8_t
	{
		PaidOnTime,
		MissedPayday,
		StillOwed,
		PaidUp,
		Underpaid,
		RaiseGiven,
		PayCut,
		Promoted,
		Overworked,
		HelpedOut,
		CaughtStealing,
		WronglyAccused,
		RaidAtWork,
		BailedOut,
		LawyerPaid,
		LeftInside,
		BossCaught,
		Fired,
		Count
	};
	inline constexpr int LoyaltyCount = static_cast<int>(ELoyalty::Count);
	inline constexpr const char* LoyaltyNames[LoyaltyCount] = {
		"PaidOnTime", "MissedPayday", "StillOwed", "PaidUp", "Underpaid", "RaiseGiven", "PayCut", "Promoted", "Overworked",
		"HelpedOut", "CaughtStealing", "WronglyAccused", "RaidAtWork", "BailedOut", "LawyerPaid", "LeftInside",
		"BossCaught", "Fired",
	};

	enum class EStatus : std::uint8_t
	{
		None,    // an empty slot
		Working,
		Held,    // in police custody
		Gone,    // left, and may still talk while angry
		Count
	};
	inline constexpr const char* StatusNames[static_cast<int>(EStatus::Count)] = { "None", "Working", "Held", "Gone" };

	// Why someone left.
	enum class ELeft : std::uint8_t
	{
		None,
		Quit,       // had enough
		Scared,     // too many police about
		Fired,
		Poached,    // a rival paid more
		BossCaught, // drifted away after the player was caught
		Count
	};
	inline constexpr const char* LeftNames[static_cast<int>(ELeft::Count)] = {
		"None", "Quit", "Scared", "Fired", "Poached", "BossCaught",
	};

	enum class EPay : std::uint8_t
	{
		Cash,   // dirty money: no tax, no records, and people notice them spending it
		Payroll // clean wages through a front: payroll tax on top, and a record that ties them to the player
	};

	// One row of DT_CrewRules. Loyalty, nerve, reliability and honesty run 0 to 100.
	struct FRules
	{
		bool bEnabled = false;            // false with no rules row: no crew
		int StartDayOfWeek = 0;           // weekday of day 1 (0 is Monday), from DT_GameRules
		int NightStartHour = 22;          // coming or going between these hours is noticed, from DT_GameRules
		int NightEndHour = 6;
		int PayDay = 0;                   // weekday wages fall due (0 is Monday)...
		int PayHour = 0;                  // ...at this hour
		int PayGraceDays = 0;             // midnights that may pass before a payday counts as missed
		int MaxCrew = 0;                  // people working or held at once
		int StateBureauCrew = 0;          // crew this size or bigger interests the State Bureau
		int QuietWorkersPerPost = 0;      // workers who can come and go at one place in a day without it looking odd, where
		                                  // the place has no number of its own (SetQuietWorkers)
		float LoyaltyDriftPerWeek = 0.f;  // loyalty moves back toward the person's own level by this much
		float WagePerLevelPercent = 0.f;  // each skill level adds this to what they ask
		float RaiseAskPercent = 0.f;      // they ask for a raise once their wage is this far below what they're worth
		float PayrollTaxPercent = 0.f;
		int TiredAfterShifts = 0;         // shifts in a week past this many tire them
		float TiredMistakeTimes = 1.f;
		float NoShowMaxChance = 0.f;      // chance a completely unreliable person misses a shift
		float XpPerShift = 0.f;           // practice from one shift, on DT_SkillRules' curve
		float CarePerLevelPercent = 0.f;  // each skill level takes this off mistakes and being stopped
		int PromoteAtLevel = 0;           // skill level a manager needs
		float SkimChancePerShift = 0.f;   // for someone with no honesty and no loyalty
		float OwedSkimTimes = 1.f;        // while a payday is overdue
		float AwaySkimTimes = 1.f;        // while the boss is away
		float ManagerSkimShare = 1.f;     // while a manager watches
		float AwaySpeedPercent = 100.f;   // how fast work goes while the boss is away...
		float ManagerSpeedPerLevelPercent = 0.f; // ...and what each level of a manager adds back
		float QuitBelowLoyalty = 0.f;
		float QuitChancePerDay = 0.f;
		float ScaredQuitChancePerDay = 0.f; // at full police pressure, with no nerve
		float AngryBelowLoyalty = 0.f;    // someone who leaves below this is angry
		int AngryDays = 0;
		float TalkChancePerDay = 0.f;     // chance someone who knows everything and cares for nobody lets it slip
		float AngryTalkTimes = 1.f;
		float CashTalkTimes = 1.f;        // paid in cash, people ask where it comes from
		float StopPressureTimes = 0.f;    // full police pressure adds this many times the chance of being stopped
		int HeldDays = 0;                 // days police hold someone nobody bails out
		float FlipChancePerDay = 0.f;     // held, with no loyalty and no nerve
		float LawyerFlipShare = 1.f;
		float DroppedChancePerDay = 0.f;  // released early because nothing stuck
		int InformantReportDays = 0;
		float CaughtHonestyGain = 0.f;    // someone caught stealing is this much more careful to be honest
		float PoachBaseLoyalty = 0.f;     // loyalty that turns down an offer of the same pay
		float PoachLoyaltyPerDouble = 0.f; // and what it takes to turn down each doubling
	};

	// One row of DT_CrewRoles.
	struct FRoleRow
	{
		bool bActive = false;         // false when the row is missing or from a later release
		int Skill = -1;               // which skill it uses: roles with the same number share one
		float WorkPerShift = 0.f;     // in the row's WorkUnit (grams, plants, orders) at skill level 0
		int ShiftHours = 8;
		int ShiftStartHour = 9;       // until the player sets another
		FCents WagePerShift = 0;      // at skill level 0
		float SpeedPerLevelPercent = 0.f;
		float NormalLossPercent = 0.f; // honest loss: between nothing and twice this, each shift
		float SkimMaxPercent = 0.f;   // the most someone dares take from a shift's work
		float MistakeChance = 0.f;    // per shift, at skill level 0
		float StopChance = 0.f;       // chance per shift police stop them on the street
		float CarryGrams = 0.f;       // what they have on them if that happens
		float KnowsPerShift = 0.f;    // what they learn about the operation, up to KnowsMax
		float KnowsMax = 0.f;
		FCents Bail = 0;              // a plain bail price until courts exist (Update 3)
		float TurfPresence = 0.f;     // presence on the block they work, for the territory rules
		bool bInside = false;         // works inside a place: seen coming and going, and there when it's raided
		bool bPromotionOnly = false;
	};

	// One row of DT_CrewHires: a person from the cast, or the middle of a range.
	inline constexpr int MaxHires = 48;
	struct FHireRow
	{
		bool bActive = false;
		ERole Role = ERole::Runner;
		int Age = 0;                  // 18 or older (content rule 5)
		int SkillLevel = 0;
		int MaxSkill = 0;
		float Loyalty = 0.f;
		float Nerve = 0.f;
		float Reliability = 0.f;
		float Honesty = 0.f;
		float Spread = 0.f;           // each of the four varies by up to this
		float WagePercent = 100.f;    // of the role's wage
		bool bUndercover = false;     // an officer from the first day
		bool bRepeats = false;        // a kind of person rather than one person: can be hired again
	};

	struct FLoyaltyRow
	{
		bool bActive = false;
		float Change = 0.f;     // to the person it happened to
		float SeenByCrew = 0.f; // to everyone else who works for you
	};

	inline constexpr int MaxMistakes = 64;
	inline constexpr int AnyRole = -1;
	struct FMistakeRow
	{
		bool bActive = false;
		int Role = AnyRole;     // an ERole, or AnyRole
		float Weight = 0.f;     // how likely next to the role's other mistakes
		float LostPercent = 0.f; // of the shift's work
		int HeatEvent = -1;     // a HeatSim::EHeatEvent, or -1 for none
		float HeatTimes = 0.f;
	};

	// The skill curve every skill uses: DT_SkillRules (Data/Progression).
	struct FSkillCurve
	{
		float XpFirstLevel = 0.f;
		float XpGrowth = 1.f;
		int MaxLevel = 0;
	};

	// Everything the model reads from the data tables.
	struct FData
	{
		FRules Rules;
		FSkillCurve Skill;
		FRoleRow Roles[RoleCount];
		FLoyaltyRow Loyalty[LoyaltyCount];
		FHireRow Hires[MaxHires];
		int HireCount = 0;
		FMistakeRow Mistakes[MaxMistakes];
		int MistakeCount = 0;
	};

	// One person. Loyalty, Nerve, Reliability, Honesty, Knows, Skimmed,
	// bUndercover and bInformant are the server's secrets: never show them.
	struct FWorker
	{
		int Id = 0;                 // 1 and up, never reused
		int Hire = -1;              // their row of DT_CrewHires
		ERole Role = ERole::Runner;
		EStatus Status = EStatus::None;
		ELeft Left = ELeft::None;
		std::uint64_t RandomState = 0; // their own stream, so hiring someone never re-rolls the others
		std::uint32_t Post = 0;     // the place or block they work: the game's own number for it
		FMinute AvailableFrom = 0;  // shifts that began before this don't count

		int ShiftStartHour = 9;
		std::uint8_t WorkDays = 0;  // one bit per weekday, bit 0 is Monday
		float WorkWaiting = -1.f;   // work there is for them, or below 0 for as much as they can do
		int ShiftsThisWeek = 0;     // since the last payday

		FCents Wage = 0;            // per shift
		FCents Asking = 0;          // the raise they've asked for, 0 if none
		FCents Earned = 0;          // wages since the last payday
		FCents Due = 0;             // wages whose payday has come
		int DaysLate = 0;           // midnights since that payday
		bool bOnPayroll = false;    // a job on paper: no cash in their latest pay week
		bool bCashForDue = false;   // some of the latest week to fall due, or of wages still owed, was paid in cash
		bool bCashForWeek = false;  // some cash has been paid ahead this week, before payday

		float Xp = 0.f;
		int MaxSkill = 0;
		float Loyalty = 0.f;
		float BaseLoyalty = 0.f;
		float Nerve = 0.f;
		float Reliability = 0.f;
		float Honesty = 0.f;

		float Knows = 0.f;          // 0 to 1: how much of the operation they could describe
		std::uint8_t Met = 0;       // the players they've met, one bit each
		bool bUndercover = false;
		bool bInformant = false;
		FMinute NextReportAt = 0;
		FMinute HeldUntil = 0;
		bool bLawyer = false;
		FMinute LeftAt = 0;
		bool bAngry = false;

		float Handled = 0.f;        // work since the last count...
		float Short = 0.f;          // ...and how much of it didn't come back
		float Skimmed = 0.f;        // of all that, taken since they were last confronted
	};

	inline constexpr int MaxWorkers = 32; // working, held and recently gone
	inline constexpr int MaxPlaces = 64;  // places with a number of their own

	// How many people can come and go at one place in a day before it looks odd.
	struct FPlace
	{
		std::uint32_t Post = 0;
		int QuietWorkers = -1; // below 0 is an empty slot
	};

	// The crew of one save. In co-op it is the crew of the host's run, shared by
	// every player in it.
	struct FCrew
	{
		FMinute Minute = 0;
		std::uint64_t Seed = 0;
		FWorker Workers[MaxWorkers] = {};
		int NextId = 1;
		std::uint64_t HiredOnce = 0; // one bit per DT_CrewHires row: each person of the cast is hired once at most
		FPlace Places[MaxPlaces] = {};
		// Set by the game before advancing the clock.
		bool bBossAway = false;      // every player is inside or offline
		float PolicePressure = 0.f;  // 0 to 1: how much police the crew sees
	};

	enum class EResult : std::uint8_t
	{
		Done,
		Off,            // no crew in this preset: nothing changed
		NoSuchWorker,
		NotNow,         // not in the state this needs, such as bail for someone who isn't held
		NoSuchHire,     // not in the table, or from a later release
		AlreadyHired,   // that person already worked for you
		CrewFull,
		NobodyToHire,   // nobody they've met is hiring: needs a player or a manager
		NotReady,       // a promotion needs more skill
		BadAmount
	};

	enum class EEvent : std::uint8_t
	{
		ShiftDone,    // Amount of work done, Lost of it missing
		NoShow,
		Mistake,      // Mistake is its row; HeatEvent and HeatTimes if it was noticed
		Noticed,      // someone saw them come or go: HeatEvent and HeatTimes
		Payday,       // Cents due to this person
		MissedPayday, // and the grace has run out
		AsksForRaise, // Cents per shift
		Arrested,     // Amount in grams
		Released,     // bEarly if sooner than expected. An informant comes back early too, and so do lucky people.
		Left          // Reason says why
	};

	struct FEvent
	{
		EEvent Type = EEvent::ShiftDone;
		FMinute Minute = 0;
		int Worker = 0;
		ERole Role = ERole::Runner;
		std::uint32_t Post = 0;
		float Amount = 0.f;
		float Lost = 0.f;
		FCents Cents = 0;
		int Mistake = -1;
		int HeatEvent = -1;
		float HeatTimes = 0.f;
		ELeft Reason = ELeft::None;
		bool bEarly = false;
	};

	using FEvents = std::vector<FEvent>;
	using FSignals = std::vector<FSignal>;

	FCrew NewCrew(const FData& Data, std::uint64_t Seed, FMinute Minute);

	// Hires from a row of DT_CrewHires. Players is a bit per player who did the
	// hiring in person; 0 means a manager did it, so the new hire has met no player:
	// that takes a manager who is at work (ManagerAtWork).
	// They start on the role's usual shift, Monday to Friday, at the wage they ask.
	// Nobody starts without a week's wage in hand, on top of their pay: UpFront must
	// be at least PayToStart, and the game pays it, as it does severance.
	EResult Hire(FCrew& Crew, const FData& Data, int HireRow, std::uint8_t Players, std::uint32_t Post, FCents UpFront, int& OutWorker);
	FCents PayToStart(const FData& Data, int HireRow); // TiredAfterShifts shifts at the wage they ask

	// Lets someone go. A severance of a full week's pay (FullSeverance), with nothing
	// still owed, keeps anyone from leaving angry.
	EResult Fire(FCrew& Crew, const FData& Data, int Worker, FCents Severance, FEvents& OutEvents);
	// A full week's pay: TiredAfterShifts shifts, whatever their schedule, at their wage
	// or at the wage they'd ask (AskedWage) if that is more. So a wage cut to a cent on
	// the way out doesn't make a week's pay five cents.
	FCents FullSeverance(const FData& Data, const FWorker& Worker);

	// Makes someone the manager, from PromoteAtLevel up. They keep their practice if
	// managing uses the same skill as their old role, else they start over.
	EResult Promote(FCrew& Crew, const FData& Data, int Worker);

	// A lower wage than now costs loyalty at once (PayCut in DT_CrewLoyalty). If it
	// takes someone who wasn't asking for a raise from what they're worth to under it,
	// they also mind that at once, as two weeks of it (Underpaid): this week, and the
	// one in which they ask again, which is free. So a raise given and taken back is
	// never better than no raise, and a wage lowered in steps pays the two weeks once.
	// One small gap is left: someone taught two levels between asking and the raise is
	// still under their new worth when they get it, so taking it back skips the two weeks.
	EResult SetWage(FCrew& Crew, const FData& Data, int Worker, FCents PerShift);
	// New hours start with the next shift. A shift under way goes on if the new hours
	// have it too; if they don't, it is called off, unworked and unpaid. A manager's
	// shift can't be called off like that (NotNow): change their hours after it.
	EResult SetSchedule(FCrew& Crew, const FData& Data, int Worker, int ShiftStartHour, std::uint8_t WorkDays);
	EResult SetPost(FCrew& Crew, const FData& Data, int Worker, std::uint32_t Post);
	EResult SetWork(FCrew& Crew, const FData& Data, int Worker, float Waiting); // below 0: as much as they can do
	// The place's own number of people who can work there unnoticed: CrewSlots in
	// DT_Properties (Data/World). A place never set uses QuietWorkersPerPost.
	EResult SetQuietWorkers(FCrew& Crew, const FData& Data, std::uint32_t Post, int Workers);
	EResult Meet(FCrew& Crew, const FData& Data, int Worker, int Player);       // that player dealt with them in person
	EResult Teach(FCrew& Crew, const FData& Data, int Worker, float Xp);        // a lesson from the player (#159)
	EResult HelpOut(FCrew& Crew, const FData& Data, int Worker);                // a favor outside work (#153)

	// Pays wages, overdue ones first. OutPaid is what they were owed and took;
	// OutTax is the payroll tax on top, in clean money.
	EResult Pay(FCrew& Crew, const FData& Data, int Worker, FCents Cents, EPay How, FCents& OutPaid, FCents& OutTax);

	// The player counts the stock or the till this person handles: what went
	// through their hands since the last count, and how much is missing. Honest
	// loss is in there too, so one short count proves nothing.
	struct FCount
	{
		EResult Result = EResult::Done;
		float Handled = 0.f;
		float Short = 0.f;
		float ShortPercent = 0.f;
		float NormalPercent = 0.f; // what an honest person in this role loses on average
	};
	FCount CountStock(FCrew& Crew, const FData& Data, int Worker);

	// Accuses them of taking some. OutGuilty says if they had.
	EResult Confront(FCrew& Crew, const FData& Data, int Worker, bool& OutGuilty);

	// Police pick someone up, for HeldDays days (0 uses the rules' number).
	EResult ArrestWorker(FCrew& Crew, const FData& Data, int Worker, int HeldDays, float Grams, FEvents& OutEvents, FSignals& OutSignals);
	// Police raid a place: everyone inside on shift is picked up. Returns how many.
	int RaidPost(FCrew& Crew, const FData& Data, std::uint32_t Post, FEvents& OutEvents, FSignals& OutSignals);
	EResult PostBail(FCrew& Crew, const FData& Data, int Worker, FEvents& OutEvents); // out now; the game pays the bail
	EResult PayLawyer(FCrew& Crew, const FData& Data, int Worker);

	// A rival crew offers this person a weekly wage. OutLeaves says if they go.
	EResult OfferFromRival(FCrew& Crew, const FData& Data, int Worker, FCents PerWeek, bool& OutLeaves, FEvents& OutEvents);

	// A player was caught. KeepPercent is the Crew row of DT_CaughtCarryover for
	// the outcome: the share of a crew of middling loyalty that stays. Loyal people
	// stay more often and the rest less. Returns how many left.
	int BossCaught(FCrew& Crew, const FData& Data, float KeepPercent, FEvents& OutEvents);

	// Runs the crew forward: shifts, paydays, and what each night brings. One call
	// for a week gives the same result as a call an hour.
	void AdvanceTo(FCrew& Crew, const FData& Data, FMinute Minute, FEvents& OutEvents, FSignals& OutSignals);

	// Hands the heat events of one place to that place's heat model. Returns the heat added.
	float ApplyHeat(HeatSim::FHeat& Heat, const HeatSim::FData& HeatData, const FEvents& Events, std::uint32_t Post);

	const FWorker* FindWorker(const FCrew& Crew, int Worker);
	int SkillLevel(const FData& Data, const FWorker& Worker);
	FCents AskedWage(const FData& Data, const FWorker& Worker); // per shift, at today's skill
	int CrewSize(const FCrew& Crew);                            // working or held
	bool HasManager(const FCrew& Crew);                         // somebody holds the job
	// The manager does the job on the days they work: for a day from the hour each of
	// their shifts begins. Only then are the others watched, is work kept moving while
	// the boss is away, and can somebody be hired who never meets a player. A manager
	// with no shifts is paid nothing and manages nothing.
	bool ManagerAtWork(const FCrew& Crew, const FData& Data);
	bool StateBureauInterested(const FCrew& Crew, const FData& Data);
	FCents WeeklyWages(const FCrew& Crew);                      // at today's wages and schedules
	float TurfPresence(const FCrew& Crew, const FData& Data, std::uint32_t Post);
	bool OnShift(const FCrew& Crew, const FData& Data, const FWorker& Worker);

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
		const auto Times = [](float Value) { return Value >= 0.f && Value <= 100.f; };
		const auto Hour = [](int Value) { return Value >= 0 && Value < HeatSim::HoursPerDay; };
		const char* const RulesTable = "DT_CrewRules";
		Require(Rules.StartDayOfWeek >= 0 && Rules.StartDayOfWeek < DaysPerWeek && Rules.PayDay >= 0 && Rules.PayDay < DaysPerWeek,
			RulesTable, "weekdays must be Monday to Sunday");
		Require(Hour(Rules.PayHour) && Hour(Rules.NightStartHour) && Hour(Rules.NightEndHour), RulesTable, "hours must be 0 to 23");
		Require(Rules.PayGraceDays >= 0 && Rules.PayGraceDays < DaysPerWeek, RulesTable, "PayGraceDays must be 0 to 6");
		Require(Rules.MaxCrew >= 1 && Rules.MaxCrew <= MaxWorkers / 2, RulesTable, "MaxCrew must be 1 to 16");
		Require(Rules.StateBureauCrew >= 1 && Rules.QuietWorkersPerPost >= 0 && Rules.TiredAfterShifts >= 1 && Rules.TiredAfterShifts <= DaysPerWeek,
			RulesTable, "StateBureauCrew, QuietWorkersPerPost and TiredAfterShifts must be sensible counts");
		Require(Percent(Rules.LoyaltyDriftPerWeek) && Percent(Rules.WagePerLevelPercent) && Percent(Rules.RaiseAskPercent)
			&& Percent(Rules.PayrollTaxPercent) && Percent(Rules.AwaySpeedPercent) && Percent(Rules.ManagerSpeedPerLevelPercent)
			&& Percent(Rules.QuitBelowLoyalty) && Percent(Rules.AngryBelowLoyalty) && Percent(Rules.CaughtHonestyGain)
			&& Percent(Rules.PoachBaseLoyalty) && Percent(Rules.PoachLoyaltyPerDouble), RulesTable, "percents and loyalty lines must be 0 to 100");
		Require(Percent(Rules.CarePerLevelPercent * static_cast<float>(Data.Skill.MaxLevel)), RulesTable,
			"CarePerLevelPercent times the top skill level must be at most 100");
		Require(Share(Rules.NoShowMaxChance) && Share(Rules.SkimChancePerShift) && Share(Rules.ManagerSkimShare)
			&& Share(Rules.QuitChancePerDay) && Share(Rules.ScaredQuitChancePerDay) && Share(Rules.TalkChancePerDay)
			&& Share(Rules.FlipChancePerDay) && Share(Rules.LawyerFlipShare) && Share(Rules.DroppedChancePerDay),
			RulesTable, "chances and shares must be 0 to 1");
		Require(Times(Rules.TiredMistakeTimes) && Times(Rules.OwedSkimTimes) && Times(Rules.AwaySkimTimes) && Times(Rules.AngryTalkTimes)
			&& Times(Rules.CashTalkTimes) && Times(Rules.StopPressureTimes), RulesTable, "the Times columns must be 0 to 100");
		Require(Rules.XpPerShift >= 0.f && Rules.XpPerShift <= 1000.f, RulesTable, "XpPerShift must be 0 to 1000");
		Require(Rules.PromoteAtLevel >= 0 && Rules.PromoteAtLevel <= Data.Skill.MaxLevel, RulesTable, "PromoteAtLevel must be a level the curve reaches");
		Require(Rules.AngryDays >= 0 && Rules.AngryDays <= 365 && Rules.HeldDays >= 1 && Rules.HeldDays <= 60 && Rules.InformantReportDays >= 1
			&& Rules.InformantReportDays <= 60, RulesTable, "HeldDays and InformantReportDays must be 1 to 60, AngryDays 0 to 365");
		Require(Data.Skill.XpFirstLevel > 0.f && Data.Skill.XpGrowth >= 1.f && Data.Skill.XpGrowth <= 10.f && Data.Skill.MaxLevel >= 1
			&& Data.Skill.MaxLevel <= 100, "DT_SkillRules", "the skill curve must rise");
		for (int Index = 0; Index < RoleCount; ++Index)
		{
			const FRoleRow& Row = Data.Roles[Index];
			const char* const Where = RoleNames[Index];
			if (!Row.bActive)
			{
				continue;
			}
			Require(Row.WorkPerShift > 0.f && Row.WorkPerShift <= 100000.f, Where, "WorkPerShift must be above 0");
			Require(Row.ShiftHours >= 1 && Row.ShiftHours <= 16 && Hour(Row.ShiftStartHour), Where, "a shift is 1 to 16 hours and starts at 0 to 23");
			Require(Row.WagePerShift > 0, Where, "WagePerShiftUSD must be above 0: nobody works for nothing");
			Require(Percent(Row.SpeedPerLevelPercent) && Percent(Row.SkimMaxPercent), Where, "percents must be 0 to 100");
			// What a shift can lose at worst has to leave something.
			Require(Row.NormalLossPercent >= 0.f && 2.f * Row.NormalLossPercent + Row.SkimMaxPercent <= 50.f, Where,
				"twice NormalLossPercent plus SkimMaxPercent must be at most 50");
			Require(Share(Row.MistakeChance) && Share(Row.StopChance), Where, "chances must be 0 to 1");
			Require(Share(Row.KnowsPerShift) && Share(Row.KnowsMax), Where, "KnowsPerShift and KnowsMax must be 0 to 1");
			Require(Row.CarryGrams >= 0.f && Row.Bail >= 0 && Row.TurfPresence >= 0.f && Row.TurfPresence <= 10.f, Where,
				"CarryGrams, BailUSD and TurfPresence must not be negative");
		}
		for (int Index = 0; Index < LoyaltyCount; ++Index)
		{
			const FLoyaltyRow& Row = Data.Loyalty[Index];
			Require(Row.Change >= -100.f && Row.Change <= 100.f && Row.SeenByCrew >= -100.f && Row.SeenByCrew <= 100.f,
				LoyaltyNames[Index], "loyalty changes must be -100 to 100");
		}
		Require(Data.HireCount >= 0 && Data.HireCount <= MaxHires, "DT_CrewHires", "has more rows than the crew model allows");
		for (int Index = 0; Index < Data.HireCount && Index < MaxHires; ++Index)
		{
			const FHireRow& Row = Data.Hires[Index];
			if (!Row.bActive)
			{
				continue;
			}
			const int Role = static_cast<int>(Row.Role);
			Require(Row.Age >= 18, "DT_CrewHires", "everyone who works for the player is 18 or older");
			Require(Role >= 0 && Role < RoleCount && Data.Roles[Role].bActive && !Data.Roles[Role].bPromotionOnly, "DT_CrewHires",
				"a hire needs a role that is in use and isn't a promotion");
			Require(Row.SkillLevel >= 0 && Row.SkillLevel <= Row.MaxSkill && Row.MaxSkill <= Data.Skill.MaxLevel, "DT_CrewHires",
				"SkillLevel must be 0 to MaxSkill, and MaxSkill a level the curve reaches");
			Require(Percent(Row.Loyalty) && Percent(Row.Nerve) && Percent(Row.Reliability) && Percent(Row.Honesty) && Percent(Row.Spread),
				"DT_CrewHires", "Loyalty, Nerve, Reliability, Honesty and Spread must be 0 to 100");
			Require(Row.WagePercent > 0.f && Row.WagePercent <= 1000.f, "DT_CrewHires", "WagePercent must be above 0");
		}
		Require(Data.MistakeCount >= 0 && Data.MistakeCount <= MaxMistakes, "DT_CrewMistakes", "has more rows than the crew model allows");
		for (int Index = 0; Index < Data.MistakeCount && Index < MaxMistakes; ++Index)
		{
			const FMistakeRow& Row = Data.Mistakes[Index];
			if (!Row.bActive)
			{
				continue;
			}
			Require(Row.Role >= AnyRole && Row.Role < RoleCount, "DT_CrewMistakes", "Role must be a crew role or Any");
			Require(Row.Weight > 0.f && Row.Weight <= 1000.f, "DT_CrewMistakes", "Weight must be above 0");
			Require(Percent(Row.LostPercent), "DT_CrewMistakes", "LostPercent must be 0 to 100");
			Require(Row.HeatEvent >= -1 && Row.HeatEvent < HeatSim::EventCount && Times(Row.HeatTimes), "DT_CrewMistakes",
				"HeatEvent must be a heat event or None, and HeatTimes 0 to 100");
		}
		return Problems;
	}
}
