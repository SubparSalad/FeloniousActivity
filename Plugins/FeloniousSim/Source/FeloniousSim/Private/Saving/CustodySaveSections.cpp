// The player's arrest in the save. See CustodySaveSections.h.
//
// The field numbers are listed once, here. They are written into save files:
// never change or reuse a number. A field that is no longer needed keeps its
// number, commented as retired.
//
// If a line with brackets fails to compile, a value was added to that struct: name it
// there, then save it with a new number.

#include "Saving/CustodySaveSections.h"

#include "FieldList.h"

#include <cstddef>
#include <cstdint>

namespace SaveSim
{
	static_assert(CaseSim::EvidenceCount <= 32 && CustodySim::RuleSetCount <= 32 && CustodySim::HelpCount <= 32, "these are kept as one bit each in 32 bits");
	// Raising it is fine; lowering it would make saves with more in them fail to load.
	static_assert(CustodySim::MaxSmallEvents >= 6, "lowering the number of small events breaks saves that hold more");

	namespace
	{
		using namespace CustodySim;

		// The longest anybody lives by a set of rules. Far past any sentence in the game, and short enough to plan visits for.
		inline constexpr int LongestTerms = 100'000;

		template <typename TFields, typename TDay>
		void Day(TFields& Fields, std::uint16_t Tag, TDay& Value)
		{
			Fields.Whole(Tag, Value, 0, static_cast<int>(Limits::HighestDay));
		}

		// Things kept side by side in the model, as one line each in the save.
		struct FWorkLine
		{
			int Work = -1;
			int Times = 0;
		};
		struct FSmallEventLine
		{
			int Event = -1;
			int Day = 0;
		};

		template <typename TFields, typename TPast>
		void PastFields(TFields& Fields, TPast& Past)
		{
			auto& [bHelps, Ties, Speakers] = Past;
			std::uint32_t Helps = 0;
			for (int Help = 0; Help < HelpCount; ++Help)
			{
				Helps |= bHelps[Help] ? 1u << Help : 0u;
			}
			Fields.NamedBits(1, Helps, static_cast<std::size_t>(HelpCount), [](std::size_t Index) { return std::string(HelpNames[Index]); });
			if constexpr (TFields::bReading)
			{
				for (int Help = 0; Help < HelpCount; ++Help)
				{
					bHelps[Help] = ((Helps >> Help) & 1u) != 0;
				}
			}
			Fields.Count(2, Ties);
			Fields.Count(3, Speakers);
		}

		template <typename TFields, typename TDocket>
		void DocketFields(TFields& Fields, TDocket& Docket, const FCustodyNames& Names)
		{
			auto& [CaseNumber, PriorArrests, ArrestedAt, GaveAway, ChargesBail, WorstCharge, Past, bGuessed, bGuessedRight, Answered,
				bAskedForLawyer, bLied, Call, Explained, Route, Bail, Paid, StillToPay, FromBank, FirstDay, CourtDay, bWentInside, bArrestedOnBail,
				bMissedCourt, SpotSessions, WorkDone, bRentPaid, SeenAgain, bLieFound, bRuled, SmallEvent, SmallEventDay] = Docket;
			Fields.Count(1, CaseNumber);
			Fields.Count(2, PriorArrests);
			Fields.Minute(3, ArrestedAt);
			Fields.Named(4, GaveAway, CaseSim::EvidenceNames); // nothing for NoEvidence
			Fields.Cents(5, ChargesBail);
			Fields.Count(6, WorstCharge);
			Fields.Object(7, [&Docket](auto& Inner) { PastFields(Inner, Docket.Past); });
			Fields.Bool(8, bGuessed);
			Fields.Bool(9, bGuessedRight);
			Fields.Count(10, Answered);
			Fields.Bool(11, bAskedForLawyer);
			Fields.Bool(12, bLied);
			Fields.RowOrNone(13, Call, Names.Calls);
			Fields.NamedBits(14, Explained, static_cast<std::size_t>(CaseSim::EvidenceCount), [](std::size_t Index) { return std::string(CaseSim::EvidenceNames[Index]); });
			Fields.RowOrNone(15, Route, Names.Routes);
			Fields.Cents(16, Bail);
			Fields.Cents(17, Paid);
			Fields.Cents(18, StillToPay);
			Day(Fields, 19, FirstDay);
			Day(Fields, 20, CourtDay);
			Fields.Bool(21, bWentInside);
			Fields.Bool(22, bArrestedOnBail);
			Fields.Bool(23, bMissedCourt);
			Fields.NamedAmounts(24, SpotSessions, CaseSim::EvidenceNames);

			FWorkLine Work[MaxWork] = {};
			int WorkCount = 0;
			for (int Row = 0; Row < MaxWork; ++Row)
			{
				if (WorkDone[Row] > 0)
				{
					Work[WorkCount++] = { Row, WorkDone[Row] };
				}
			}
			Fields.List(25, Work, WorkCount, [&Names](auto& Inner, auto& Line)
			{
				Inner.Row(1, Line.Work, Names.Work);
				Inner.Count(2, Line.Times);
			});
			Fields.Bool(26, bRentPaid);
			Fields.Count(27, SeenAgain);
			Fields.Bool(28, bLieFound);
			Fields.Bool(29, bRuled);

			FSmallEventLine Small[MaxSmallEvents] = {};
			for (int Slot = 0; Slot < MaxSmallEvents; ++Slot)
			{
				Small[Slot] = { SmallEvent[Slot], SmallEventDay[Slot] };
			}
			Fields.Cents(31, FromBank);
			Fields.Slots(30, Small, [](const FSmallEventLine& Line) { return Line.Day > 0; }, [&Names](auto& Inner, auto& Line)
			{
				Inner.Row(1, Line.Event, Names.Events);
				Day(Inner, 2, Line.Day);
			});
			if constexpr (TFields::bReading)
			{
				for (int Line = 0; Line < WorkCount; ++Line)
				{
					const int Row = Work[Line].Work;
					Fields.Check(Row < MaxWork);
					if (Row >= 0 && Row < MaxWork)
					{
						WorkDone[Row] = Work[Line].Times;
					}
				}
				for (int Slot = 0; Slot < MaxSmallEvents; ++Slot)
				{
					SmallEvent[Slot] = Small[Slot].Day > 0 && Small[Slot].Event >= 0 ? Small[Slot].Event : 0;
					SmallEventDay[Slot] = Small[Slot].Event >= 0 ? Small[Slot].Day : 0;
				}
			}
		}

		template <typename TFields, typename TTerms>
		void TermsFields(TFields& Fields, TTerms& Terms)
		{
			auto& [Sets, FirstDay, Days, Strikes, LastKept, Breaks, NoticedOnDay, bCallRinging, CallAt, VisitAt, VisitsPlanned] = Terms;
			Fields.NamedBits(1, Sets, static_cast<std::size_t>(RuleSetCount), [](std::size_t Index) { return std::string(RuleSetColumns[Index]); });
			Day(Fields, 2, FirstDay);
			Fields.Whole(3, Days, 0, LongestTerms);
			Fields.Count(4, Strikes);
			Fields.NamedAmounts(5, LastKept, RuleNames);
			Fields.NamedAmounts(6, Breaks, RuleNames);
			Fields.NamedAmounts(7, NoticedOnDay, RuleNames);
			Fields.Bool(8, bCallRinging);
			Fields.Minute(9, CallAt);
			Fields.Minute(10, VisitAt);
			Fields.Count(11, VisitsPlanned);
		}

		template <typename TFields, typename TCustody>
		void CustodyFields(TFields& Fields, TCustody& Custody, const FCustodyNames& Names)
		{
			auto& [Minute, RandomState, Phase, Convictions, bEverMissedCourt, Photo, Lawyer, Docket, Terms, Took, SlotsOnDay, SlotsUsed, DayWorkWeek, DayWorkShifts,
				RentWaitDays, bBeenHome, ToBank, Collected, Sentence, InsideUntil, FineOwed, FineLate, FinePart, FinePaid, FineDueAt] = Custody;
			Fields.Must(1);
			Fields.Minute(1, Minute);
			Fields.Bits(2, RandomState);
			Fields.Named(3, Phase, PhaseNames);
			Fields.Count(4, Convictions);
			Fields.Bool(5, bEverMissedCourt);
			Fields.Named(6, Photo, FaceNames);
			Fields.RowOrNone(7, Lawyer, Names.Lawyers);
			Fields.Object(8, [&Custody, &Names](auto& Inner) { DocketFields(Inner, Custody.Docket, Names); });
			Fields.Object(9, [&Custody](auto& Inner) { TermsFields(Inner, Custody.Terms); });
			Fields.Named(10, Took, CaseSim::CaughtNames);
			Day(Fields, 11, SlotsOnDay);
			Fields.Count(12, SlotsUsed);
			Fields.Count(13, DayWorkWeek);
			Fields.RowOrNone(14, Sentence, Names.Ladder);
			Fields.Minute(15, InsideUntil);
			Fields.Cents(16, FineOwed);
			Fields.Cents(17, FinePart);
			Fields.Cents(18, FinePaid);
			Fields.Minute(19, FineDueAt);
			Fields.Count(20, RentWaitDays);
			Fields.Cents(21, ToBank);
			Fields.Cents(22, FineLate);
			Fields.Bool(23, bBeenHome);
			Fields.Count(24, DayWorkShifts);
			Fields.Cents(25, Collected);
			if constexpr (TFields::bReading)
			{
				Lawyer = Lawyer < 0 ? 0 : Lawyer; // there's always the one everybody gets
			}
		}
	}

	FSection WriteCustody(const CustodySim::FCustody& Custody, const FCustodyNames& Names)
	{
		return WriteSectionWith(CustodyVersion, Custody, [&Names](auto& Fields, auto& Model) { CustodyFields(Fields, Model, Names); });
	}

	bool ReadCustody(const FSection& Section, const FCustodyNames& Names, CustodySim::FCustody& Out, std::string& OutProblem)
	{
		return ReadSectionWith(Section, CustodyVersion, "arrest", Out, OutProblem,
			[&Names](auto& Fields, auto& Model) { CustodyFields(Fields, Model, Names); });
	}
}
