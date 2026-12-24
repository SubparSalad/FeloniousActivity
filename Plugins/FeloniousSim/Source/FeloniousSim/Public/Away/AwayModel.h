// While you're away, in plain C++: what happens to a crew's things when nobody in it is
// on an always-on server (Update 4), and what they find when they come back. The design is
// docs/mechanics/13-while-youre-away.md.
//
// Switched off until then. FRules::bEnabled is false until the game is at the release of
// DT_AwayRules and the server stays on while its players are away. Solo and co-op leave it
// false, because there the world stops when nobody plays.
//
// A crew is the players who share a run. Its offline rules are about real time, so every
// time here is real seconds on the server's own clock, never a player's.
//
//   1. The server calls Joined and Left as members come and go, Beat on every tick whether
//      or not anybody is on, and AfterLoad once it has read its save.
//   2. While nobody is on, the server doesn't run the crew's world itself. On its tick it
//      calls TakeBusinessHours and TakePoliceHours and runs what they return: staff, shops
//      and bills for the first (with SetupForAwayHours, so nobody is evicted, unless
//      OwedOnLeaving says so at that hour), the case files for the second. One real hour with nobody on is one
//      in-game hour, up to the window, so a second call never runs an hour twice. Part of
//      an hour is kept for the next time. Catch up like this before calling Joined.
//   3. On every tick, for every member's case file, and after every case hour it runs, it
//      calls Step, which says when police come: now, later, or on paper. Every tick, not
//      only after a case hour: police stop working after the window, and a warrant signed
//      late in it is still served.
//   4. When somebody joins a crew that had nobody on, the crew's own clocks are behind the
//      server's. The server never sets them forward itself. Right after Joined it calls
//      BringEconomyBack, and BringCaseBack for every case file, and runs the case hours
//      that one hands back. Whole days the crew's world stood still are skipped, with every
//      date in it moved by the same days. What is left of a day is run, not skipped: rent
//      is taken at midnight and the detective reads the file at nine, and a clock that
//      jumps over those would let a well-timed absence skip them for good.
//
// Time the server itself was down is not time: AfterLoad moves every clock here past it, so
// nobody loses a day they couldn't have logged in on. When the server itself stops, it doesn't
// call Left for the players it drops: they didn't leave, and AfterLoad works out the rest.
//
// Still the server's to do when these rules are switched on: the crew's other clocks (staff,
// fronts, property) come back the same way, whole days skipped and the rest run; and Joined
// and Left are called once for each member, since Online is a bare count.
//
// Where it takes from the player it goes through CustodySim::SearchHome, the same search a
// live raid uses, so there's one set of rules about what a raid takes.

#pragma once

#include "Case/CaseModel.h"
#include "Custody/CaughtKeeps.h"

#include <cstdint>
#include <string>
#include <vector>

namespace AwaySim
{
	using FSec = std::int64_t;   // real seconds, the server's clock
	using FCents = std::int64_t; // whole cents

	inline constexpr int MaxHeld = 64;   // warrants waiting at once, one for each suspect: as many as can be on
	inline constexpr int MaxOnline = 64; // members on at once, generously
	inline constexpr int MaxDays = 3650; // the longest absence counted, so no sum can overflow
	inline constexpr int MaxDay = 2'000'000; // the latest in-game day kept here: what a save holds
	// The latest the server's clock may say, in real seconds: over 30,000 years. A clock that says
	// more (one in milliseconds, or a broken one) is read as this, so nothing kept here can go past
	// what a save holds, and no wait or grace added to it overflows.
	inline constexpr FSec MaxSecond = 1'000'000'000'000;
	// The most a report adds up to before it is read: the most a save holds of each.
	inline constexpr FCents MaxCashTaken = 100'000'000'000'000'000;
	inline constexpr int MaxBagsTaken = 2'000'000'000;
	inline constexpr float MaxGramsTaken = 1e12f;

	// A row of DT_AwayRules. All numbers are floats so one list of columns reads them.
	struct FRules
	{
		bool bEnabled = false;
		float PaperRaids = 0.f;               // 1: a waiting search warrant is served on paper (L15)
		float FullSearchIfSignedOnline = 0.f; // 1: ...but in full if it was signed while somebody was on
		float OfflineAfterMinutes = 0.f;      // a crew counts as away this long after its last member left
		float RunWindowDays = 0.f;            // your side of the world runs this long, then shuts
		float RegularsWaitDays = 0.f;         // unserved regulars wait this long...
		float RegularsDriftPercentPerDay = 0.f; // ...then this share goes to rivals each day...
		float RegularsDriftMostPercent = 0.f;   // ...and never more than this
		float WinBackTimes = 1.f;             // how much faster they come back after a vacation
		float TurfHalfLifeDays = 0.f;         // your share of a block halves this often
		float VacationMostDays = 0.f;
		float VacationCooldownDays = 0.f;     // counted from coming back
		float DormantAfterDays = 0.f;         // property with nobody home this long shuts
		float WarrantWaitHours = 0.f;         // a search warrant waits this long for somebody to log in
		float LoginGraceMinutes = 0.f;        // and never comes in the first minutes after
		float LogOffArrestSeconds = 0.f;      // leaving in cuffs, in a chase or in police sight (L26); 0: off
		float SecureCashUSD = 0.f;            // a raid on an empty home always leaves this much hidden cash...
		float SecureBags = 0.f;               // ...and this many hidden bags (O22)
	};

	// A warrant of one suspect's case file, as the away rules know it.
	struct FHeld
	{
		std::string Suspect;               // the save id of whose case file it is
		CaseSim::EWarrant Type = CaseSim::EWarrant::Search;
		std::int64_t ApprovedMinute = 0;   // which warrant of the case this is
		FSec SignedAt = 0;                 // when the server first saw it
		bool bSignedOnline = false;        // the crew counted as on then
		bool bWaiting = false;             // it comes when its target is back, not at police o'clock
		// Its target is the suspect for an arrest and anybody in the crew for a search. Police
		// come once the target has been on for LoginGraceMinutes since it began waiting, counted
		// in total over their visits, so logging out and in again doesn't start it over.
		FSec SeenAt = 0;                   // when the server last saw the target on; 0 while they're gone
		FSec TimeOn = 0;                   // how long they've been on since it began waiting, added up
		FSec GoneAt = 0;                   // an arrest: when the server first saw its suspect gone; 0 while they're on
	};

	// What you find when you come back. It stays until it's read.
	struct FReport
	{
		bool bUnread = false;
		int AwayHours = 0;
		bool bVacation = false;
		int BusinessHours = 0;             // your staff, shops and bills ran this long
		int PoliceHours = 0;
		bool bClosed = false;              // the businesses shut before you got back
		bool bDormant = false;             // the property shut too (DormantAfterDays)
		float RegularsDriftPercent = 0.f;  // of your regulars, gone to rivals
		float TurfLeftPercent = 100.f;     // of your share of the blocks
		bool bRaided = false;
		bool bFullSearch = false;          // not on paper: every spot was searched
		FCents CashTaken = 0;
		int BagsTaken = 0;
		float GramsTaken = 0.f;
		bool bGrowTaken = false;
		bool bStashFound = false;
	};

	// One crew's time away. Saved (Saving/AwaySaveSections.h), and only ever on the server.
	struct FAway
	{
		int Online = 0;                // members on now
		FSec LeftAt = 0;               // when the last one left; 0 while somebody is on
		int LeftDay = 0;               // the in-game day then, for bills
		FSec SeenAt = 0;               // when the server was last up, for after a crash
		int SeenDay = 0;
		int BusinessHoursRun = 0;      // of this absence, already handed out
		int PoliceHoursRun = 0;
		FSec BusinessCarry = 0;        // what earlier absences left unrun: the part of an hour that didn't fill, and any
		FSec PoliceCarry = 0;          // hours not run yet, so that many short absences add up to their real time
		FSec Unserved = 0;             // how long the regulars have gone unserved, over every absence since ServedRegulars
		int VacationDays = 0;          // declared; 0: none
		FSec VacationFrom = 0;         // when the crew left on it; 0: not yet
		FSec VacationAgainAt = 0;      // the next one can't be declared before this
		bool bRaidedThisAbsence = false; // at most one raid on an empty home each time you're away
		std::vector<FHeld> Held;
		FReport Report;
	};

	enum class EResult : std::uint8_t
	{
		Done,
		Off,         // the rules are switched off
		NobodyHere,  // only somebody on the server can ask
		BadDays,
		AlreadyOne,
		TooSoon,
		NoVacation,
	};

	// What police do about a warrant now.
	enum class EServe : std::uint8_t
	{
		Wait,       // not now
		Live,       // play the raid or the arrest, as ever
		FullSearch, // nobody is home: search every spot (ServeWhileAway)
		Paper,      // nobody is home: take what's in plain view and what the warrant names
	};

	// This one absence, to apply once, when somebody is back.
	struct FCameBack
	{
		bool bWasAway = false;
		bool bVacation = false;
		int LeftDay = 0;                // the in-game day the crew left on: BringEconomyBack
		float RegularsDriftPercent = 0.f; // of the regulars you still have, gone to rivals now; it can be more than 0 after a short drop too
		float WinBackTimes = 1.f;
		float TurfLeftPercent = 100.f;
	};

	// What's in the home that a search could see, from the game.
	struct FFinds
	{
		bool bGrowInSight = false;
		bool bPackagingInSight = false;
		bool bNotebookInSight = false;
		bool bCaseNamesStash = false; // the case file points at the hiding spot
	};

	struct FRaid
	{
		bool bServed = false;
		CustodySim::FLost Lost;
		CaseSim::FSearchResult Result;
		bool bGrowTaken = false;  // the game empties the pots
		bool bStashSealed = false;
	};

	// What's at risk and what's safe, for a look round before leaving. It holds only what the
	// player knows, never anything from a case file.
	struct FBeforeYouGo
	{
		FCents CashInSight = 0;
		int BagsInSight = 0;
		bool bGrowInSight = false;
		FCents CashHidden = 0;
		int BagsHidden = 0;
		FCents Banked = 0;
	};

	// Somewhere of yours that another player could rob.
	enum class EPlace : std::uint8_t
	{
		Stash,
		Safehouse,
		StaffedCorner,
	};

	struct FTrouble
	{
		bool bCuffed = false;
		bool bChased = false;
		bool bPoliceInSight = false;
	};

	// ---- Who is there ----

	// The crew counts as on: somebody is, or the last one left less than OfflineAfterMinutes
	// ago. With the rules off, always.
	bool CountsOnline(const FAway& Away, const FRules& Rules, FSec Now);

	// On every tick, whether or not anybody is on: the server is up. Day is the in-game day.
	void Beat(FAway& Away, FSec Now, int Day);

	// A member left or lost their connection. Day is the in-game day.
	void Left(FAway& Away, const FRules& Rules, FSec Now, int Day);

	// A member came. Day is the server's in-game day. bDealers: somebody was left to serve the
	// regulars.
	FCameBack Joined(FAway& Away, const FRules& Rules, FSec Now, int Day, bool bDealers);

	// The server has read its save and nobody is on yet: whoever the save had as on left when
	// the server was last up. The time it was down since then didn't happen: every clock here
	// moves past it, so no warrant's wait, vacation or absence ran while nobody could log in.
	void AfterLoad(FAway& Away, const FRules& Rules, FSec Now);

	// A regular bought from the crew while somebody was on: their wait starts over. Looking in
	// without selling doesn't call this, so it doesn't keep them.
	void ServedRegulars(FAway& Away);

	void ReadReport(FAway& Away);

	// ---- Vacation ----

	// Declared by somebody on the server. It starts once the crew has left and counts as away: a
	// crew back sooner than that has spent nothing, and its time out was ordinary time.
	EResult DeclareVacation(FAway& Away, const FRules& Rules, int Days, FSec Now);
	EResult CancelVacation(FAway& Away, const FRules& Rules); // before leaving, at no cost
	bool OnVacation(const FAway& Away, const FRules& Rules, FSec Now);

	// ---- What runs ----

	// The hours to run now and count as run, while nobody is on. Nothing during a vacation
	// for the businesses; police keep working.
	int TakeBusinessHours(FAway& Away, const FRules& Rules, FSec Now);
	int TakePoliceHours(FAway& Away, const FRules& Rules, FSec Now);

	// What the server runs those business hours with: the same setup, except that nobody is
	// evicted while they're away.
	EconomySim::FSetup SetupForAwayHours(const EconomySim::FSetup& Setup);

	// A member left the crew for good, or their case file is gone: police hold nothing here for
	// them any more. Otherwise their place among the MaxHeld is never given back.
	void Forget(FAway& Away, const std::string& Suspect);

	// A bill that was already overdue on the day the crew left (Away.LeftDay) is still unpaid.
	// They were on while it was, and left it unpaid, so the absence doesn't shelter them from it:
	// its nights count, and the away hours run with the ordinary setup, eviction and all. Ask
	// before every batch of hours: once the jar has paid it, the rest of the absence is sheltered
	// again. Otherwise rent that comes due while a crew is away waits for them. Without this,
	// somebody who is never on at midnight, with an empty jar, would never pay rent and never
	// lose the room.
	bool OwedOnLeaving(const EconomySim::FEconomy& Economy, int LeftDay);

	// ---- Police ----

	// What police do now about this player's case file, asked on every tick. It also keeps a
	// warrant that's waiting from expiring, and counts its target's time on. It says the same
	// until the warrant is gone from the file, so act on it once and save the raid, the file
	// and this in one action.
	EServe Step(FAway& Away, const FRules& Rules, const std::string& Suspect, bool bSuspectOnline, CaseSim::FCase& Case, FSec Now);

	// The search of an empty home that Step asked for (Paper or FullSearch). Nobody is arrested.
	// Nothing happens, and bServed is false, if it isn't due.
	FRaid ServeWhileAway(FAway& Away, const FRules& Rules, const std::string& Suspect, EServe How, FSec Now, const FFinds& Finds,
		const CustodySim::FHoldings& Has, const CustodySim::FData& Custody, const SkillSim::FCarryover& Carryover,
		CaseSim::FCase& Case, const CaseSim::FData& CaseData, CraftSim::FRandom& Random, CustodySim::FHeard& OutHeard);

	// ---- Other players, and leaving on purpose ----

	// Stashes and safehouses are safe once the crew counts as away. A corner with staff can
	// still be robbed, for what is on it, while the businesses run.
	bool PlayersMayRob(const FAway& Away, const FRules& Rules, EPlace Place, FSec Now);

	// A rival crew makes no move on somebody who isn't there.
	bool RivalsMayMove(const FAway& Away, const FRules& Rules, FSec Now);

	// Leaving in cuffs, in a chase or with police in sight counts as being arrested.
	bool LeavingCountsAsArrest(const FRules& Rules, const FTrouble& Trouble, FSec GoneFor);

	// ---- Getting ready and coming back ----

	FBeforeYouGo BeforeYouGo(const CustodySim::FHoldings& Has, bool bGrowInRoom);

	// The crew's selling side catches up with the server's clock, right after Joined on a crew
	// that had nobody on. Whole days it stood still are skipped, and every date it keeps moves by
	// the same days: a bill has exactly as much of the crew's own time left as before, an order
	// agreed for six still knocks at six, and no regular has forgotten more than they had. The
	// rest of a day is run here, bills and all: with nobody evicted if Back says the crew was away
	// and owed nothing on leaving, as ordinary play otherwise. Then a bill that wasn't overdue on
	// leaving isn't late: it is due the night you're back, with no nights counted against it. One
	// that was is as late as it has become.
	void BringEconomyBack(EconomySim::FEconomy& Economy, const EconomySim::FSetup& Setup, const FCameBack& Back, std::int64_t ServerMinute,
		EconomySim::FEvents& OutEvents);

	// The same for one member's case file. Whole days are skipped with every time in the file, and
	// in the warrant held here for it, moved by the same days: evidence is no staler and a warrant
	// no nearer running out than before. It returns the whole hours still to go, under a day: the
	// server runs each with CaseSim::AdvanceGameHour and calls Step after it.
	int BringCaseBack(FAway& Away, const std::string& Suspect, CaseSim::FCase& Case, std::int64_t ServerMinute);
}
