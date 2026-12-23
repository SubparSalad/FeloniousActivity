// One hour as the deputy, in plain C++: the test that comes after stage 2 of the roadmap
// (docs/proposals/solo-cop-career.md, "The first test: the other side of the door").
// Until then it stays switched off: with no DT_DeputyRules row in use, nothing here does
// anything. It is only that hour, not the wider cop career.
//
// Like the other models, this file and DeputyModel.cpp include no Unreal headers, so the
// same code builds in the game and in the automated tests, which play the hour every way it
// can be played in a few seconds. Every number arrives through FData, from the tables in
// Data/Deputy. Every line anybody says is in those tables too, and only the game reads them.
//
// How the hour works:
// - Three short shifts at the Halcyon, and two doors with a file each: 2C, where somebody
//   grows, and 1B, where somebody brews beer and has done nothing wrong. The two files look
//   alike on the first morning.
// - A shift is a few blocks of time, and a block buys one thing: a piece of legwork, a knock,
//   or going back to check something somebody said. Checking makes a card count in full, or
//   shows it was wrong and clears the door it was about.
// - A knock needs a reason, picked from the cards in the file. The server checks that it's
//   true: a card about this door that still counts. Knock with any other, and nothing that
//   door gives you can be used, nor anything that came from it.
// - At 2C the knock opens a talk. They say a few things, and one card breaks each lie. The
//   right card is worth something and ends the talk; wrong ones use up their patience. Once
//   they ask for a lawyer it's over, always.
// - Whatever 2C sees or hears of the deputy adds up. Too much of it, and by the next morning
//   the plants and the cash are gone and the stash is somewhere else.
// - Once a shift the deputy can ask the judge for a search warrant, with at most as many cards
//   as DT_CaseWarrants allows. She signs, asks for more or says no, and says something about
//   every card. When she signs a thin one, she says that too.
// - With the warrant, the deputy searches at once with what's left of the shift, or waits for
//   the morning and has a whole one. Deputy Coombs takes one spot for free.
// - The last page is what held up. The defense goes after the weakest thing in the file, and a
//   warrant that leaned on it falls, with everything the search found.
//
// What isn't here, because it exists already: the files, what a card counts for, the judge,
// the search's paperwork and the arrest are the police's own case file (Case/CaseModel.h),
// the odds of missing a hiding spot are the stash's (Storage/StashModel.h), and the sentence
// is the court's (Custody/CustodyModel.h).

#pragma once

#include "Case/CaseModel.h"
#include "Crafting/CraftModel.h"
#include "Custody/CustodyModel.h"

#include <cstdint>

namespace DeputySim
{
	using FMinute = std::int64_t;
	using FCents = std::int64_t;

	// The two doors of the hour.
	enum class EDoor : std::uint8_t
	{
		Apt2C, // the grower
		Apt1B, // the home brewer, who has done nothing wrong
		Count
	};
	inline constexpr int DoorCount = static_cast<int>(EDoor::Count);
	inline constexpr const char* DoorNames[DoorCount] = { "2C", "1B" };

	// How a card comes into the file: the How column of DT_DeputyLeads.
	enum class EHow : std::uint8_t
	{
		InFile,  // there on the first morning
		Legwork, // a block of the shift
		Knock,   // a block, with a reason
		Lie,     // a lie caught in the talk at 2C
		Count
	};
	inline constexpr int HowCount = static_cast<int>(EHow::Count);
	inline constexpr const char* HowNames[HowCount] = { "InFile", "Legwork", "Knock", "Lie" };

	// What going back to check it shows: the Shows column of DT_DeputyLeads. A knock that
	// clears a door does so at once.
	enum class EShows : std::uint8_t
	{
		None,   // nothing to check
		Holds,  // it was right, and counts in full from now on
		Clears, // it was wrong, and so is everything else about that door
		Count
	};
	inline constexpr int ShowsCount = static_cast<int>(EShows::Count);
	inline constexpr const char* ShowsNames[ShowsCount] = { "None", "Holds", "Clears" };

	inline constexpr int MaxLeads = 16;
	inline constexpr int MaxClaims = 8;
	inline constexpr int MaxSpots = 12;
	inline constexpr int MaxHides = 8;

	// One row of DT_DeputyRules.
	struct FRules
	{
		bool bEnabled = false;         // false with no rules row: there is no deputy
		int Shifts = 0;
		int BlocksPerShift = 0;
		int ShiftStartHour = 8;
		int BlockHours = 1;
		int NightNoteHour = 23;        // when the first cards were written, the night before
		int JudgeAsksPerShift = 1;
		int SearchSecondsPerBlock = 0; // a search gets this for every block left in the shift
		int TalkPatience = 1;          // cards that don't fit before 2C asks for a lawyer
		int ShowCardNotice = 0;        // a card on the table is a card they know about
		int WarrantNightNotice = 0;    // a night with a signed warrant: word gets round
		int NoticeWaryAt = 0;          // from here you can tell that 2C has noticed
		int NoticeMovesAt = 0;         // from here everything moves that night
		float ProductGrams = 0.f;      // what is hidden in 2C
		FCents Cash = 0;
	};

	// One row of DT_DeputyLeads.
	struct FLeadRow
	{
		EHow How = EHow::Legwork;
		EDoor Door = EDoor::Apt2C;       // the door it's about
		CaseSim::EEvidence Evidence = CaseSim::NoEvidence; // what it is in the case file, or nothing
		float Times = 0.f;               // times that kind's Strength in DT_CaseEvidence
		EShows Shows = EShows::None;
		bool bFirstBlockOnly = false;    // only at the start of a shift
		bool bAfterClearing = false;     // only once 1B is cleared
		int Notice = 0;                  // what 2C notices of it
	};

	// One row of DT_DeputyClaims: something 2C says at the door.
	struct FClaimRow
	{
		int BrokenBy = -1; // the lead whose card shows it's a lie; -1 when it's true
	};

	// One row of DT_DeputySpots: a place to look in 2C.
	struct FSpotRow
	{
		int Seconds = 0;
		float Concealment = 0.f; // the chance to miss what's there, in percent
		bool bPlants = false;    // where the plants stand
	};

	// One row of DT_DeputyHides: where things are, this time.
	struct FHideRow
	{
		int ProductSpot = -1;
		int PackagingSpot = -1;
		int CashSpot = -1;
		int MovesTo = -1; // where the product goes when 2C has noticed too much
		int ToldBy = -1;  // the lead that gives the product's spot away
	};

	struct FData
	{
		FRules Rules;
		FLeadRow Leads[MaxLeads];
		int LeadCount = 0;
		FClaimRow Claims[MaxClaims];
		int ClaimCount = 0;
		FSpotRow Spots[MaxSpots];
		int SpotCount = 0;
		FHideRow Hides[MaxHides];
		int HideCount = 0;
		CaseSim::FData Case;       // the police's own rules (Data/Law)
		CustodySim::FData Custody; // and the court's (Data/Custody)
	};

	enum class EPhase : std::uint8_t
	{
		NotStarted,
		OnShift,
		Talking,   // at 2C's door
		Searching, // in 2C, with a warrant
		Over,
		Count
	};
	inline constexpr int PhaseCount = static_cast<int>(EPhase::Count);
	inline constexpr const char* PhaseNames[PhaseCount] = { "NotStarted", "OnShift", "Talking", "Searching", "Over" };

	// How the hour ended.
	enum class EEnding : std::uint8_t
	{
		None,
		OutOfTime,    // the last shift ended without a search
		NothingThere, // searched, and found nothing
		LetGo,        // found something, and not enough to hold anybody
		Arrested,
		Count
	};
	inline constexpr int EndingCount = static_cast<int>(EEnding::Count);
	inline constexpr const char* EndingNames[EndingCount] = { "None", "OutOfTime", "NothingThere", "LetGo", "Arrested" };

	// What a search can find. The names are for the last page.
	enum class EFind : std::uint8_t
	{
		Plants,
		Product,
		Packaging,
		Cash,
		Count
	};
	inline constexpr int FindCount = static_cast<int>(EFind::Count);
	inline constexpr const char* FindNames[FindCount] = { "Plants", "Product", "Packaging", "Cash" };

	// The hour so far. Lives on the server, like every case file. About 60 KB, nearly all of it the two files.
	struct FHour
	{
		EPhase Phase = EPhase::NotStarted;
		int Shift = 0;                   // 1 is the first
		int BlocksLeft = 0;
		int AsksLeft = 0;                // times the judge will still see you this shift
		int Hide = -1;                   // where things are: a row of DT_DeputyHides
		int Notice = 0;                  // what 2C has noticed so far
		bool bMoved = false;             // the plants and the cash are gone, and the stash moved
		bool bKnowsSpot = false;         // something gave away where the stash is
		bool bWorked[MaxLeads] = {};     // this lead's block is spent
		bool bChecked[MaxLeads] = {};    // and it was followed up
		int Items[MaxLeads] = {};        // its card: an item in the file of the door it's about, 0 for none
		bool bCleared = false;           // 1B did nothing, and the file says so
		int Patience = 0;                // while talking: cards 2C will still look at
		bool bLieCaught = false;
		int SecondsLeft = 0;             // while searching
		bool bPartnerSent = false;       // Coombs has had his spot
		bool bFound[FindCount] = {};
		EEnding Ending = EEnding::None;
		CraftSim::FRandom Random;
		CaseSim::FCase Files[DoorCount]; // one for each door
	};

	enum class EResult : std::uint8_t
	{
		Done,
		Off,          // switched off
		NotNow,       // not in this phase
		NoSuchThing,
		NoBlocksLeft,
		OnlyFirst,    // the truck has been
		NotYet,       // they won't talk to you before 1B is cleared
		DoneBefore,
		NothingToCheck,
		NobodyHome,   // 2C is dark
		NoCards,
		TooManyCards, // the judge reads six
		AskedToday,
		NoWarrant,
		NoTime,       // the spot takes longer than there is
		PartnerBusy,
		Count
	};

	// How 2C looks from the street.
	enum class EMood : std::uint8_t
	{
		Easy,
		Wary,
		Dark, // gone quiet: everything has moved
		Count
	};

	// What came of it, for the game to play. Fresh with every call.
	struct FNews
	{
		int Card = -1;              // the lead whose card went into the file
		bool bCantUse = false;      // and it's worth nothing: there was no true reason to knock
		bool bHolds = false;        // checked, and it holds
		bool bCleared = false;      // 1B is cleared
		bool bTell = false;         // it gave away where the stash is (Tell in DT_DeputyHides)
		bool bTalk = false;         // the door opened and 2C is talking
		bool bLie = false;          // that card broke the lie
		bool bLawyer = false;       // they asked for a lawyer, so the talk is over
		bool bFound[FindCount] = {}; // what was in the spot
		bool bWentDark = false;     // the light in 2C is out this morning
		bool bOver = false;         // the hour is over: turn to the last page
	};

	// What the judge says about one card.
	enum class ECardNote : std::uint8_t
	{
		Counts,
		NotConfirmed, // somebody said so, and nobody checked
		OtherDoor,
		OldNews,      // faded, or too old for the judge
		CantUse,      // thrown out or taken back
		Count
	};
	inline constexpr int CardNoteCount = static_cast<int>(ECardNote::Count);
	inline constexpr const char* CardNoteNames[CardNoteCount] = { "Counts", "NotConfirmed", "OtherDoor", "OldNews", "CantUse" };

	struct FAnswer
	{
		CaseSim::FRuling Ruling;
		bool bThin = false; // she signed, but one argument in court would undo it, and she says so
		ECardNote Notes[CaseSim::MaxAffidavitItems] = {}; // one for each card that was sent, in order
		int NoteCount = 0;
	};

	// What the court made of it.
	enum class EVerdict : std::uint8_t
	{
		None,    // nobody was arrested
		Dropped, // the defense took away something everything else stood on
		Convicted,
		Count
	};

	// The last page: what was found, and what held up. The defense goes after the one kind of
	// card that hurts the file most, by the same rules as the player's own lawyer.
	struct FPage
	{
		EEnding Ending = EEnding::None;
		bool bCleared = false;            // somebody who did nothing had their file closed
		bool bMissed[FindCount] = {};     // it was in the room, and nobody found it
		EVerdict Verdict = EVerdict::None;
		CaseSim::EEvidence Argued = CaseSim::NoEvidence; // what the defense went after
		bool bSearchFell = false;         // and with that gone, the warrant should never have been signed
		CaseSim::FArrestReport Court;     // the charges that are left, and what the file is worth
		CustodySim::FSentence Sentence;   // for somebody with a clean record
	};

	// ----- Playing it

	// The first morning. Seed is the hour's own. LastHide is the Hide of the hour before this
	// one, or -1: a second try never has the stash in the same place.
	FHour NewHour(const FData& Data, std::uint64_t Seed, int LastHide = -1);

	// A block of legwork: the bin, a neighbor.
	EResult Work(FHour& Hour, const FData& Data, int Lead, FNews& OutNews);
	// A block spent going back to check a card.
	EResult FollowUp(FHour& Hour, const FData& Data, int Lead, FNews& OutNews);
	// A block at a door. Lead is the knock, and Reason the lead whose card says why: -1 for no reason.
	// With no true reason 2C's words can't be used, and 1B isn't cleared.
	EResult Knock(FHour& Hour, const FData& Data, int Lead, int Reason, FNews& OutNews);
	// While talking: put a card on the table against something 2C said.
	EResult ShowCard(FHour& Hour, const FData& Data, int Claim, int Lead, FNews& OutNews);
	EResult EndTalk(FHour& Hour, const FData& Data);

	// Would the server call this a true reason to knock on this door: a card about it that still counts?
	bool IsReason(const FHour& Hour, const FData& Data, EDoor Door, int Reason);

	// Asks the judge for a warrant for one door, with the cards of these leads. It costs no
	// block. Too many cards, or none, and she doesn't read it: ask again. With a thin warrant in
	// hand, a deputy can come back another shift with more: a better one takes its place, and
	// a no leaves the first one as it was. With one in hand that would stand up in court, a thin
	// yes leaves it as it was too.
	EResult AskJudge(FHour& Hour, const FData& Data, EDoor Door, const int* Leads, int Count, FAnswer& OutAnswer);

	// Goes home. The next shift starts in the morning; after the last one the hour is over.
	EResult EndShift(FHour& Hour, const FData& Data, FNews& OutNews);

	// Serves the warrant on 2C with what's left of the shift.
	EResult StartSearch(FHour& Hour, const FData& Data);
	int SearchSeconds(const FHour& Hour, const FData& Data); // how long that would be right now
	// Goes through one spot. It can be gone through again, for the same time.
	EResult CheckSpot(FHour& Hour, const FData& Data, int Spot, FNews& OutNews);
	// Coombs goes through one, and it costs nothing. Once.
	EResult SendPartner(FHour& Hour, const FData& Data, int Spot, FNews& OutNews);
	// Out of the room: the paperwork, and the arrest if there's enough for one. The hour is over.
	EResult FinishSearch(FHour& Hour, const FData& Data, FNews& OutNews);

	EMood MoodOf(const FHour& Hour, const FData& Data);
	bool HasWarrant(const FHour& Hour);
	// What the file looks like, for the last page. Nothing much before the hour is over.
	FPage PageOf(const FHour& Hour, const FData& Data);

	// Checks the data for mistakes the CSV check can't see. Report(Where, Problem) is called
	// once per problem. Returns how many there were.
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
			return Problems;
		}
		const auto Range = [](int Value, int Low, int High) { return Value >= Low && Value <= High; };
		const char* Table = "DT_DeputyRules";
		Require(Data.Case.Rules.bEnabled && Data.Custody.Rules.bEnabled, Table, "CaseRules and CustodyRules must name rows in use");
		Require(Range(Rules.Shifts, 1, 10) && Range(Rules.BlocksPerShift, 1, 8) && Range(Rules.BlockHours, 1, 6), Table,
			"there must be 1 to 10 shifts of 1 to 8 blocks of 1 to 6 hours");
		Require(Range(Rules.ShiftStartHour, 0, 23) && Rules.ShiftStartHour + Rules.BlocksPerShift * Rules.BlockHours <= 24, Table, "a shift must end on the day it starts");
		Require(Range(Rules.NightNoteHour, 0, 23), Table, "NightNoteHour must be 0 to 23");
		Require(Range(Rules.JudgeAsksPerShift, 1, 10), Table, "JudgeAsksPerShift must be 1 to 10");
		Require(Range(Rules.SearchSecondsPerBlock, 1, 600), Table, "SearchSecondsPerBlock must be 1 to 600");
		Require(Range(Rules.TalkPatience, 1, 10), Table, "TalkPatience must be 1 to 10");
		Require(Range(Rules.ShowCardNotice, 0, 100) && Range(Rules.WarrantNightNotice, 0, 100), Table, "what 2C notices must be 0 to 100");
		Require(Rules.NoticeWaryAt >= 1 && Rules.NoticeWaryAt < Rules.NoticeMovesAt && Rules.NoticeMovesAt <= 1000, Table,
			"NoticeWaryAt must be at least 1 and below NoticeMovesAt, so there's a warning first");
		Require(Rules.ProductGrams > 0.f && Rules.ProductGrams <= 100000.f && Rules.Cash > 0, Table, "there must be product and cash to find");

		Table = "DT_DeputyLeads";
		Require(Range(Data.LeadCount, 1, MaxLeads), Table, "must have 1 to 16 rows");
		const int Leads = Range(Data.LeadCount, 0, MaxLeads) ? Data.LeadCount : 0;
		int GrowerKnocks = 0;
		int Lies = 0;
		int Clears = 0;
		for (int Index = 0; Index < Leads; ++Index)
		{
			const FLeadRow& Row = Data.Leads[Index];
			const bool bCard = Row.Evidence != CaseSim::NoEvidence;
			const int Kind = static_cast<int>(Row.Evidence);
			Require(!bCard || (Range(Kind, 0, CaseSim::EvidenceCount - 1) && Data.Case.Evidence[Kind].bActive), Table, "a card is a kind of evidence that isn't in use");
			Require(bCard ? Row.Times > 0.f && Row.Times <= 10.f && Data.Case.Evidence[Range(Kind, 0, CaseSim::EvidenceCount - 1) ? Kind : 0].Strength > 0.f : Row.Shows == EShows::Clears,
				Table, "a lead must give a card that is worth something, or clear a door");
			Require(Row.Shows != EShows::Holds || (bCard && Data.Case.Evidence[Range(Kind, 0, CaseSim::EvidenceCount - 1) ? Kind : 0].bNeedsConfirming), Table,
				"only what somebody said can be checked and hold");
			Require(Row.Shows != EShows::Clears || Row.Door == EDoor::Apt1B, Table, "only 1B can be cleared");
			Require(Range(Row.Notice, 0, 100), Table, "Notice must be 0 to 100");
			GrowerKnocks += Row.How == EHow::Knock && Row.Door == EDoor::Apt2C ? 1 : 0;
			Lies += Row.How == EHow::Lie && Row.Door == EDoor::Apt2C ? 1 : 0;
			Clears += Row.Shows == EShows::Clears ? 1 : 0;
		}
		Require(GrowerKnocks == 1 && Lies == 1, Table, "must have one knock at 2C and one lie to catch there");
		Require(Clears >= 1, Table, "must have a way to clear 1B");

		Table = "DT_DeputyClaims";
		Require(Range(Data.ClaimCount, 1, MaxClaims), Table, "must have 1 to 8 rows");
		int Lying = 0;
		for (int Index = 0; Index < (Range(Data.ClaimCount, 0, MaxClaims) ? Data.ClaimCount : 0); ++Index)
		{
			const int By = Data.Claims[Index].BrokenBy;
			Require(By == -1 || (Range(By, 0, Leads - 1) && Data.Leads[By].Door == EDoor::Apt2C && Data.Leads[By].Evidence != CaseSim::NoEvidence
				&& (Data.Leads[By].How == EHow::InFile || Data.Leads[By].How == EHow::Legwork)), Table, "a lie must be broken by a card about 2C that you can have before you knock");
			Lying += By >= 0 ? 1 : 0;
		}
		Require(Lying >= 1, Table, "must have a lie in it");

		Table = "DT_DeputySpots";
		Require(Range(Data.SpotCount, 1, MaxSpots), Table, "must have 1 to 12 rows");
		const int Spots = Range(Data.SpotCount, 0, MaxSpots) ? Data.SpotCount : 0;
		int Plants = 0;
		for (int Index = 0; Index < Spots; ++Index)
		{
			const FSpotRow& Row = Data.Spots[Index];
			Require(Range(Row.Seconds, 1, 600), Table, "Seconds must be 1 to 600");
			Require(Row.Concealment >= 0.f && Row.Concealment < 100.f, Table, "Concealment must be 0 or more and below 100");
			Plants += Row.bPlants ? 1 : 0;
		}
		Require(Plants == 1, Table, "must have one spot with the plants");

		Table = "DT_DeputyHides";
		Require(Range(Data.HideCount, 2, MaxHides), Table, "must have 2 to 8 rows, so a second try can differ from the first");
		for (int Index = 0; Index < (Range(Data.HideCount, 0, MaxHides) ? Data.HideCount : 0); ++Index)
		{
			const FHideRow& Row = Data.Hides[Index];
			const auto Hides = [&Data, &Range, Spots](int Spot) { return Range(Spot, 0, Spots - 1) && !Data.Spots[Spot].bPlants; };
			Require(Hides(Row.ProductSpot) && Hides(Row.PackagingSpot) && Hides(Row.CashSpot) && Hides(Row.MovesTo), Table, "everything must be in a spot, and not in with the plants");
			Require(Row.MovesTo != Row.ProductSpot, Table, "MovesTo must be somewhere else");
			Require(Range(Row.ToldBy, 0, Leads - 1) && Data.Leads[Range(Row.ToldBy, 0, MaxLeads - 1) ? Row.ToldBy : 0].How != EHow::InFile, Table,
				"ToldBy must be a lead you have to go and get");
			for (int Other = 0; Other < Index; ++Other)
			{
				Require(Data.Hides[Other].ProductSpot != Row.ProductSpot && Data.Hides[Other].ToldBy != Row.ToldBy, Table, "each row needs its own spot for the product, and its own lead that tells");
			}
		}
		return Problems;
	}
}
