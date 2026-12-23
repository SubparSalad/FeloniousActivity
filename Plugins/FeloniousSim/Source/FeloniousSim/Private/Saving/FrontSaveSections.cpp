// The front businesses in the save. See FrontSaveSections.h.
//
// The field numbers are listed once, here. They are written into save files:
// never change or reuse a number. A field that is no longer needed keeps its
// number, commented as retired.
//
// If a line with brackets fails to compile, a value was added to that struct: name it
// there, then save it with a new number.

#include "Saving/FrontSaveSections.h"

#include "FieldList.h"

#include <algorithm>
#include <set>

namespace SaveSim
{
	namespace
	{
		using namespace FrontSim;

		constexpr int LastDay = static_cast<int>(Limits::HighestDay);

		bool IsPercent(float Value) { return Value >= 0.f && Value <= 100.f; }

		// A count the model itself never takes past MostCounted.
		template <typename TFields, typename TInt>
		void Counted(TFields& Fields, std::uint16_t Tag, TInt& Value)
		{
			Fields.Whole(Tag, Value, 0, MostCounted);
		}

		template <typename TFields, typename TBroken>
		void BrokenFields(TFields& Fields, TBroken& Broken, const FFrontNames& Names)
		{
			auto& [Machine, Fault, bOld, FixedOn] = Broken;
			Counted(Fields, 1, Machine);
			Fields.Row(2, Fault, Names.Faults);
			Fields.Bool(3, bOld);
			Fields.Whole(4, FixedOn, 0, LastDay);
		}

		template <typename TFields, typename TWeek>
		void LastWeekFields(TFields& Fields, TWeek& Week, const FFrontNames& Names)
		{
			auto& [Words, FullPercent, News, TurnedAway] = Week;
			Fields.Named(1, Words, WordsNames);
			Fields.Amount(2, FullPercent);
			Fields.RowOrNone(3, News, Names.News);
			Counted(Fields, 4, TurnedAway);
		}

		template <typename TFields, typename TVisit>
		void VisitFields(TFields& Fields, TVisit& Visit, const FFrontNames& Names)
		{
			auto& [Step, LetterDay, Day, Asked] = Visit;
			Fields.Named(1, Step, VisitStepNames);
			Fields.Whole(2, LetterDay, 0, LastDay);
			Fields.Whole(3, Day, 0, LastDay);
			Fields.List(4, Asked, [&Names](auto& Inner, auto& Each)
			{
				auto& [Question, Answer] = Each;
				Inner.Row(1, Question, Names.Questions);
				Inner.Named(2, Answer, AnsweredNames);
			});
			Fields.Check(LetterDay <= Day); // a visit is always announced
		}

		template <typename TFields, typename TShop>
		void ShopFields(TFields& Fields, TShop& Shop, const FFrontNames& Names)
		{
			auto& [Front, WordPercent, Care, InUse, Broken, Upgrades, Served, TurnedAway, DaysSeen, CareSum, WorkingSum, GivenAway, bPageWritten, WrittenIn, bPageFits, News,
				NextNews, bHeardNext, Ordered, OnTruck, Pile, OnTable, MoppedOn, LintedOn, FoldedOn, FindsSeen, FindsHeld, WeeksClosed, LastClosedOn, LastWeek, WaitingSize,
				WaitingCents, Visit, LastVisitOn, InOrder] = Shop;
			const auto FindName = [&Names](std::size_t Index) { return Names.Finds[Index]; };
			const std::size_t Finds = std::min<std::size_t>(Names.Finds.size(), MaxFinds);

			Fields.Must(1);
			Counted(Fields, 1, Front);
			Fields.Amount(2, WordPercent);
			Fields.Amount(3, Care);
			Fields.List(4, InUse, [](auto& Inner, auto& Machines) { Counted(Inner, 1, Machines); });
			Fields.List(5, Broken, [&Names](auto& Inner, auto& Each) { BrokenFields(Inner, Each, Names); });
			Fields.NamedBits(6, Upgrades, std::min<std::size_t>(Names.Upgrades.size(), MaxUpgrades), [&Names](std::size_t Index) { return Names.Upgrades[Index]; });

			Counted(Fields, 7, Served);
			Counted(Fields, 8, TurnedAway);
			Counted(Fields, 9, DaysSeen);
			Fields.Amount(10, CareSum);
			Counted(Fields, 11, WorkingSum);
			Counted(Fields, 12, GivenAway);
			Fields.Bool(13, bPageWritten);
			Fields.Cents(14, WrittenIn);
			Fields.Bool(15, bPageFits);
			Fields.RowOrNone(16, News, Names.News);
			Fields.RowOrNone(17, NextNews, Names.News);
			Fields.Bool(18, bHeardNext);

			Counted(Fields, 19, Ordered);
			Counted(Fields, 20, OnTruck);
			Counted(Fields, 21, Pile);
			Counted(Fields, 22, OnTable);

			Fields.Whole(23, MoppedOn, 0, LastDay);
			Fields.Whole(24, LintedOn, 0, LastDay);
			Fields.Whole(25, FoldedOn, 0, LastDay);
			Fields.NamedBits(26, FindsSeen, Finds, FindName);
			Fields.NamedBits(27, FindsHeld, Finds, FindName);

			Counted(Fields, 28, WeeksClosed);
			Fields.Whole(29, LastClosedOn, 0, LastDay);
			Fields.Object(30, [&](auto& Inner) { LastWeekFields(Inner, Shop.LastWeek, Names); });
			Fields.Amount(31, WaitingSize);
			Fields.Cents(32, WaitingCents);
			Fields.Object(33, [&](auto& Inner) { VisitFields(Inner, Shop.Visit, Names); });
			Fields.Whole(34, LastVisitOn, 0, LastDay);
			Counted(Fields, 35, InOrder);
			if constexpr (TFields::bReading)
			{
				Fields.Check(Front >= 0); // a shop is always some front's
				Fields.Check(IsPercent(WordPercent) && IsPercent(Care));
				Fields.Check(CareSum <= 100.0 * DaysSeen);
				Fields.Check(InUse.size() <= static_cast<std::size_t>(HoursPerDay)); // nobody's wash takes longer
				Fields.Check(WrittenIn <= LaunderingSim::MostInAWeek && WaitingCents <= LaunderingSim::MostInAWeek);
				std::set<int> Seen;
				for (const FBroken& Each : Broken)
				{
					Fields.Check(Seen.insert(Each.Machine).second); // a machine is only broken once
				}
			}
		}

		template <typename TFields, typename TFronts>
		void FrontsFields(TFields& Fields, TFronts& Fronts, const FFrontNames& Names)
		{
			auto& [Minute, RandomState, PlayerRandomState, Shops, AwayUntilDay] = Fronts;
			Fields.Must(1);
			Fields.Minute(1, Minute);
			Fields.Bits(2, RandomState);
			if constexpr (TFields::bReading)
			{
				PlayerRandomState = FirstPlayerDice(RandomState); // a save from before there were two rows
			}
			Fields.Bits(5, PlayerRandomState);
			Fields.List(3, Shops, [&Names](auto& Inner, auto& Shop) { ShopFields(Inner, Shop, Names); });
			Fields.Whole(4, AwayUntilDay, 0, LastDay);
			if constexpr (TFields::bReading)
			{
				std::set<int> Seen;
				for (const FShop& Shop : Shops)
				{
					Fields.Check(Seen.insert(Shop.Front).second); // one shop to a front
				}
			}
		}
	}

	FSection WriteFronts(const FrontSim::FFronts& Fronts, const FFrontNames& Names)
	{
		return WriteSectionWith(FrontsVersion, Fronts, [&Names](auto& Fields, auto& Model) { FrontsFields(Fields, Model, Names); });
	}

	bool ReadFronts(const FSection& Section, const FFrontNames& Names, FrontSim::FFronts& Out, std::string& OutProblem)
	{
		return ReadSectionWith(Section, FrontsVersion, "list of your businesses", Out, OutProblem,
			[&Names](auto& Fields, auto& Model) { FrontsFields(Fields, Model, Names); });
	}
}
