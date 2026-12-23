// The financial investigator, in plain C++: the detective who works the money
// when the drug evidence is thin, and can win a tax case from the money alone
// (the law side design's L31, "The Capone route", and "Following the money").
// Police, not Mr. Ledbetter: the friendly visit to the laundromat is the front's
// business (Fronts/FrontModel.h).
// Stage 3 of the roadmap. Before then it stays switched off: with no
// DT_InvestigatorRules row in use, nothing here does anything.
//
// It sits on top of the case file (CaseModel.h) and reads the player's money
// (LaunderingModel.h) without changing either model's rules:
// - The paper trail: every day it notes what showed (cash deposits and visible
//   cash spending, the same numbers as the Cover meter) and what front pay
//   explains. Takings a front could not have earned explain nothing. Cash spent
//   where nobody sees it leaves no record.
// - An investigator takes the case once it is open, the money evidence has
//   built up and the drug evidence is still thin. The first thing they do is
//   ask the bank for records, which the player hears about.
// - When the records are back they compare what showed over the last weeks with
//   what the player's life explains. A small gap is dropped. A big one becomes a
//   letter that names the amount and a date to answer by.
// - The player can hire an accountant (clean money, explains a share of it),
//   settle (clean money: back tax and a penalty, which ends the tax matter), or
//   say nothing. Nothing reaches the case file before the date on the letter.
// - Unanswered, the gap goes into the case file as a net worth analysis, which
//   backs up the other money evidence from a second source.
// - A case that goes cold takes the inquiry with it. Going quiet doesn't stop a
//   letter already sent: the case takes months to go cold.
//
// Every consequence is announced first (FReport::Sign). Police never see the
// Cover meter's number or any hidden score: the investigator works from records.
//
// Time is in-game minutes since midnight at the start of day 1, the case file's
// clock. Call Advance at least once an in-game day, after the money and the case
// have been advanced: the money model forgets records after 30 days.
//
// Every balance number arrives through FData, from Data/Law/DT_InvestigatorRules.

#pragma once

#include "Case/CaseModel.h"
#include "Laundering/LaunderingModel.h"

#include <cstdint>

namespace InvestigatorSim
{
	using FCents = std::int64_t;

	// The furthest back the analysis can look, and so the room the trail needs.
	inline constexpr int MaxLookbackWeeks = 26;
	inline constexpr int MaxTrailDays = MaxLookbackWeeks * 7;

	// One row of DT_InvestigatorRules.
	struct FRules
	{
		float AssignAtMoney = 0.f;           // money evidence in the case that brings an investigator in
		float DrugThinBelow = 0.f;           // ...only while the street evidence adds up to less than this
		int RecordsDays = 0;                 // from asking for the records until they are back
		int AnswerDays = 0;                  // from the letter until the file is decided
		int LookbackWeeks = 0;               // how much of the trail the analysis covers
		FCents MinUnexplained = 0;           // a gap under this isn't worth anybody's time
		FCents AccountantFee = 0;            // clean money
		float AccountantExplainsPercent = 0.f; // of the letter's amount the accountant finds honest sources for
		float SettleTaxPercent = 0.f;        // back tax on what is still unexplained...
		float SettlePenaltyPercent = 0.f;    // ...and the penalty on top
		FCents FindingUnit = 0;              // each this much unexplained adds one Strength of NetWorthAnalysis
		int CooldownDays = 0;                // after an inquiry ends, before another can start
	};

	// Everything the model reads from the data tables.
	struct FData
	{
		bool bEnabled = false; // false when DT_GameRules names no DT_InvestigatorRules row: the whole model is off
		FRules Rules;
	};

	enum class EStage : std::uint8_t
	{
		Watching, // nobody is on it
		Records,  // records asked for, not back yet
		Asking,   // the letter is out, waiting for the answer
		Count
	};
	inline constexpr const char* StageNames[static_cast<int>(EStage::Count)] = { "Watching", "Records", "Asking" };

	// What reaches the player. Each is true: the case file's own whispers are
	// where the false alarms come from.
	enum class ESign : std::uint8_t
	{
		None,
		RecordsRequested, // somebody asked the bank about you
		QuestionsAsked,   // a letter: explain Amount by DueMinute
		Dropped,          // the inquiry ended with nothing
		FindingFiled,     // the unexplained money is in the case file now
		Count
	};
	inline constexpr const char* SignNames[static_cast<int>(ESign::Count)] = {
		"None", "RecordsRequested", "QuestionsAsked", "Dropped", "FindingFiled",
	};

	enum class EAnswer : std::uint8_t
	{
		Done,
		Off,
		NothingAsked,  // no letter is waiting
		AlreadyHired,  // one accountant per letter
		NotEnoughMoney // the bank, clean money, doesn't hold it
	};

	// One day of the paper trail. Days with nothing on them aren't kept.
	struct FDay
	{
		int Day = 0;      // day 1 is the first
		FCents Shown = 0; // cash deposits and visible cash spending
		FCents Pay = 0;   // clean pay from fronts
	};

	// How far a money list has been read: everything before Minute, and Count entries at it.
	struct FRead
	{
		std::int64_t Minute = 0;
		int Count = 0;
	};

	// The investigator's file on one suspect. Lives on the server only, beside the case file.
	struct FFile
	{
		std::int64_t Minute = 0;    // the time Advance has reached
		int FirstDay = 1;           // the trail starts here
		int UsedThroughDay = 0;     // days up to this one have been answered for and aren't counted again
		FDay Trail[MaxTrailDays] = {}; // oldest first
		int TrailCount = 0;
		FRead ShownRead;            // of FMoney::Visible
		FRead PayRead;              // of FMoney::Salary
		EStage Stage = EStage::Watching;
		int CaseNumber = 1;         // the case the inquiry belongs to
		std::int64_t DueMinute = 0; // Records: when they are back. Asking: the date on the letter
		std::int64_t NotBeforeMinute = 0; // no new inquiry before this
		int LetterDay = 0;          // the last day the letter's analysis covers: the day before it was sent
		FCents Amount = 0;          // the letter's unexplained money
		FCents Explained = 0;       // of it, what the accountant has explained
		bool bAccountant = false;
		std::int64_t SettledMinute = 0; // the last settlement or arrest, while the Cover meter still shows that money
		std::int64_t BooksReadMinute = 0; // fronts' weeks closed up to here have been checked
	};

	struct FReport
	{
		ESign Sign = ESign::None;
		FCents Amount = 0;          // the unexplained money the sign is about
		std::int64_t DueMinute = 0; // QuestionsAsked: answer by then
		int ItemId = 0;             // FindingFiled: the case file's item
	};

	// Mistakes in the data that would break the model, in plain words.
	const char* CheckRules(const FData& Data);

	// A new file whose trail starts at StartMinute. Also the file for a save that has none.
	FFile NewFile(std::int64_t StartMinute);

	// Notes the day's records and moves the inquiry on to Case.Minute.
	FReport Advance(FFile& File, const FData& Data, CaseSim::FCase& Case, const CaseSim::FData& CaseData,
		const LaunderingSim::FMoney& Money, const LaunderingSim::FSetup& MoneySetup);

	// Unexplained money over the lookback, as the investigator would count it now: whole days,
	// up to yesterday.
	FCents Unexplained(const FFile& File, const FData& Data, const LaunderingSim::FSetup& MoneySetup);

	// What the letter still asks about: its amount less what the accountant explained. 0 with no letter.
	FCents StillAsked(const FFile& File);

	// What settling would cost now. 0 with no letter.
	FCents SettlePrice(const FFile& File, const FData& Data);

	// Pays the accountant from the bank. They explain their share of the letter's amount.
	EAnswer HireAccountant(FFile& File, const FData& Data, const CaseSim::FCase& Case, LaunderingSim::FMoney& Money,
		const LaunderingSim::FSetup& MoneySetup);

	// Pays the back tax and penalty from the bank and ends the inquiry: the case
	// file's lifestyle gap items are withdrawn. A net worth analysis already filed stays.
	EAnswer Settle(FFile& File, const FData& Data, CaseSim::FCase& Case, LaunderingSim::FMoney& Money,
		const LaunderingSim::FSetup& MoneySetup);

	// The player was held until HomeDay: nothing runs out while they are away, and a letter
	// gets its full answer time after they get home. Stage 3 calls it where the other
	// places hear it (CaughtKeeps.cpp).
	void LockedUp(FFile& File, const FData& Data, int HomeDay);
}
