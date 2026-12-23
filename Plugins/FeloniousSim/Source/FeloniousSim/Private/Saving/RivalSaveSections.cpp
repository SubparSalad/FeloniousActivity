// The first rival crew in the save. See RivalSaveSections.h.
//
// The field numbers are listed once, here. They are written into save files:
// never change or reuse a number. A field that is no longer needed keeps its
// number, commented as retired.
//
// If a line with brackets fails to compile, a value was added to that struct: name it
// there, then save it with a new number.

#include "Saving/RivalSaveSections.h"

#include "FieldList.h"

#include <set>

namespace SaveSim
{
	namespace
	{
		using namespace RivalSim;

		template <typename TFields, typename TBlock>
		void BlockFields(TFields& Fields, TBlock& Block, const FRivalNames& Names)
		{
			auto& [Row, Yours, Theirs, SoldToday, Sold, Level] = Block;
			Fields.Row(1, Row, Names.Blocks);
			Fields.Share(2, Yours);
			Fields.Share(3, Theirs);
			Fields.Cents(4, SoldToday);
			Fields.List(5, Sold, [](auto& Inner, auto& Day) { Inner.Cents(1, Day); });
			Fields.Named(6, Level, LevelNames);
			Fields.CheckNames(Row >= 0); // a block with no name is nobody's
		}

		template <typename TFields, typename TTie>
		void TieFields(TFields& Fields, TTie& Tie, const FRivalNames& Names)
		{
			auto& [Customer, Strikes, LastStrike, bWarned, bAsked, bAway, DaysAway] = Tie;
			Fields.Row(1, Customer, Names.Customers);
			Fields.Count(2, Strikes);
			Fields.Minute(3, LastStrike);
			Fields.Bool(4, bAsked);
			Fields.Bool(5, bAway);
			Fields.Count(6, DaysAway);
			Fields.Bool(7, bWarned);
			Fields.CheckNames(Customer >= 0);
		}

		template <typename TFields, typename TPending>
		void PendingFields(TFields& Fields, TPending& Pending, const FRivalNames& Names)
		{
			auto& [Move, Block, Customer, At, bPutOff] = Pending;
			Fields.Named(1, Move, MoveNames); // missing for none
			Fields.Row(2, Block, Names.Blocks);
			Fields.Row(3, Customer, Names.Customers);
			Fields.Minute(4, At);
			Fields.Bool(5, bPutOff);
		}

		template <typename TFields, typename TDeal>
		void DealFields(TFields& Fields, TDeal& Deal)
		{
			auto& [bOn, DaysKept, DaysLeft, DaysOver, bRenew] = Deal;
			Fields.Bool(1, bOn);
			Fields.Count(2, DaysKept);
			Fields.Count(3, DaysLeft);
			Fields.Count(4, DaysOver);
			Fields.Bool(5, bRenew);
		}

		template <typename TFields, typename TRivals>
		void RivalFields(TFields& Fields, TRivals& Rivals, const FRivalNames& Names)
		{
			auto& [Minute, RandomState, PlayerRandomState, DecidedDay, Blocks, Ties, bTakingNew, DaysSelling, DaysIdle, Reliability, Price, PriceOver, StoryDays, Cash, BrokeDays, bFolded,
				TheirStoryDays, bKnowYou, Step, DaysOnStep, Grudge, Respect, Tolerated, LastDone, Pending, Deal, YouLastDid, LastSitDown, bOffered] = Rivals;
			constexpr int LastDay = static_cast<int>(Limits::HighestDay);
			Fields.Must(1);
			Fields.Minute(1, Minute);
			Fields.Bits(2, RandomState);
			if constexpr (TFields::bReading)
			{
				PlayerRandomState = FirstPlayerDice(RandomState); // a save from before there were two rows
			}
			Fields.Bits(29, PlayerRandomState);
			Fields.Whole(3, DecidedDay, 0, LastDay);
			Fields.List(4, Blocks, [&Names](auto& Inner, auto& Block) { BlockFields(Inner, Block, Names); });
			Fields.List(5, Ties, [&Names](auto& Inner, auto& Tie) { TieFields(Inner, Tie, Names); });
			Fields.Bool(6, bTakingNew);
			Fields.Count(7, DaysSelling);
			Fields.Count(8, DaysIdle);
			Fields.Share(9, Reliability);
			Fields.Share(10, Price);
			Fields.Count(11, StoryDays);
			Fields.Cents(12, Cash);
			Fields.Count(13, BrokeDays);
			Fields.Bool(14, bFolded);
			Fields.Count(15, TheirStoryDays);
			Fields.Bool(16, bKnowYou);
			Fields.Named(17, Step, StepNames);
			Fields.Count(18, DaysOnStep);
			Fields.Amount(19, Grudge);
			Fields.Amount(20, Respect);
			Fields.Amount(21, Tolerated);
			Fields.NamedAmounts(22, LastDone, MoveNames);
			Fields.ObjectOrNone(23, Pending, [&Names](auto& Inner, auto& One) { PendingFields(Inner, One, Names); }); // whom it was for is gone: so is the move
			Fields.Object(24, [&Deal](auto& Inner) { DealFields(Inner, Deal); });
			Fields.NamedAmounts(25, YouLastDid, MoveNames);
			Fields.Whole(26, LastSitDown, 0, LastDay);
			Fields.Bool(27, bOffered);
			Fields.Cents(28, PriceOver);
			if constexpr (TFields::bReading)
			{
				std::set<int> Seen;
				for (const FBlock& Block : Blocks)
				{
					Fields.Check(Seen.insert(Block.Row).second); // no block twice...
				}
				Seen.clear();
				for (const FTie& Tie : Ties)
				{
					Fields.Check(Seen.insert(Tie.Customer).second); // ...and no regular
				}
			}
		}
	}

	FSection WriteRivals(const RivalSim::FRivals& Rivals, const FRivalNames& Names)
	{
		return WriteSectionWith(RivalsVersion, Rivals, [&Names](auto& Fields, auto& Model) { RivalFields(Fields, Model, Names); });
	}

	bool ReadRivals(const FSection& Section, const FRivalNames& Names, RivalSim::FRivals& Out, std::string& OutProblem)
	{
		return ReadSectionWith(Section, RivalsVersion, "rival crew", Out, OutProblem,
			[&Names](auto& Fields, auto& Model) { RivalFields(Fields, Model, Names); });
	}
}
