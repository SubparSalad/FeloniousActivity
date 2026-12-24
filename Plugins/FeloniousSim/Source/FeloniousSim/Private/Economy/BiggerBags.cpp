// Regulars order bigger bags, in plain C++. See BiggerBags.h for the overview.
// No Unreal headers here: this file also builds in the automated tests.

#include "Economy/BiggerBags.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace BiggerBagSim
{
	namespace
	{
		using FSizes = std::vector<EconomySim::FPackageSize>;

		// DT_GradePrices' multiplier for Good bud is 1: every price in the tables is for Good.
		constexpr float GoodScale = 1.f;

		bool IsSize(const FSizes& Sizes, int Package)
		{
			if (Package < 0 || static_cast<std::size_t>(Package) >= Sizes.size())
			{
				return false;
			}
			const float Grams = Sizes[static_cast<std::size_t>(Package)].Grams;
			return Grams > 0.f && std::isfinite(Grams);
		}

		float GramsOf(const FSizes& Sizes, int Package)
		{
			return Sizes[static_cast<std::size_t>(Package)].Grams;
		}

		// What the bud last fetched, against Good. Worse than Good, or not known, counts as Good.
		float KnownScale(float LastScale)
		{
			return std::isfinite(LastScale) && LastScale > GoodScale ? LastScale : GoodScale;
		}

		// Their top size, or their usual when TopOrder is missing or smaller.
		int Top(const FSizes& Sizes, const FPerson& Person)
		{
			const bool bAbove = IsSize(Sizes, Person.TopOrder) && GramsOf(Sizes, Person.TopOrder) > GramsOf(Sizes, Person.UsualOrder);
			return bAbove ? Person.TopOrder : Person.UsualOrder;
		}

		// The next size from here toward Stop, which is one of the two ends of what they buy.
		int NextSize(const FSizes& Sizes, int From, int Stop, bool bUp)
		{
			const float Here = GramsOf(Sizes, From);
			int Best = From;
			for (int Index = 0; Index < static_cast<int>(Sizes.size()); ++Index)
			{
				if (!IsSize(Sizes, Index))
				{
					continue;
				}
				const float Grams = GramsOf(Sizes, Index);
				const bool bOnTheWay = bUp ? Grams > Here && Grams <= GramsOf(Sizes, Stop) : Grams < Here && Grams >= GramsOf(Sizes, Stop);
				const bool bNearer = Best == From || (bUp ? Grams < GramsOf(Sizes, Best) : Grams > GramsOf(Sizes, Best));
				if (bOnTheWay && bNearer)
				{
					Best = Index;
				}
			}
			return Best;
		}
	}

	FRules RulesOf(const EconomySim::FRules& Rules)
	{
		return { Rules.BiggerBagsFromDay, Rules.BagsToStepUp, Rules.BagsAWeekCovered };
	}

	bool IsOn(const FRules& Rules, int Day)
	{
		return Rules.BagsToStepUp > 0 && Day >= Rules.BiggerBagsFromDay;
	}

	int SizeNow(const std::vector<EconomySim::FPackageSize>& Sizes, const FPerson& Person, const FState& State)
	{
		if (!IsSize(Sizes, Person.UsualOrder) || !IsSize(Sizes, State.Package))
		{
			return Person.UsualOrder;
		}
		const int Highest = Top(Sizes, Person);
		if (GramsOf(Sizes, State.Package) > GramsOf(Sizes, Highest))
		{
			return Highest;
		}
		return GramsOf(Sizes, State.Package) < GramsOf(Sizes, Person.UsualOrder) ? Person.UsualOrder : State.Package;
	}

	FStep AfterBag(const FRules& Rules, const std::vector<EconomySim::FPackageSize>& Sizes, const FPerson& Person,
		const FState& State, EBagResult Bag, int Day)
	{
		FStep Step;
		Step.State = State;
		if (!IsOn(Rules, Day) || !IsSize(Sizes, Person.UsualOrder))
		{
			return Step;
		}
		const int Now = SizeNow(Sizes, Person, State);
		Step.State.Package = Now;
		Step.State.FairBags = 0;
		// Their first text for this size may still be to come. A top size that came down in the tables isn't news.
		Step.State.bToSay = State.bToSay && Now == State.Package && Now != Person.UsualOrder;
		if (Bag == EBagResult::NoticedThin)
		{
			Step.State.Package = NextSize(Sizes, Now, Person.UsualOrder, false);
			Step.State.bToSay = false;
			return Step;
		}
		const int Highest = Top(Sizes, Person);
		if (GramsOf(Sizes, Now) >= GramsOf(Sizes, Highest))
		{
			return Step; // nothing to count toward
		}
		const int Before = std::clamp(State.FairBags, 0, Rules.BagsToStepUp - 1);
		if (Before + 1 < Rules.BagsToStepUp)
		{
			Step.State.FairBags = Before + 1;
			return Step;
		}
		Step.State.Package = NextSize(Sizes, Now, Highest, true);
		Step.bSteppedUp = Step.State.Package != Now;
		Step.State.bToSay = Step.bSteppedUp || Step.State.bToSay;
		return Step;
	}

	float ShareOf(const FRules& Rules, const std::vector<EconomySim::FPackageSize>& Sizes, const FPerson& Person, int Package, int Day)
	{
		const bool bAboveUsual = IsSize(Sizes, Package) && IsSize(Sizes, Person.UsualOrder)
			&& GramsOf(Sizes, Package) > GramsOf(Sizes, Person.UsualOrder);
		if (!IsOn(Rules, Day) || !bAboveUsual)
		{
			return 1.f;
		}
		const float Share = Sizes[static_cast<std::size_t>(Package)].PriceShare;
		return Share > 0.f && Share <= 1.f ? Share : 0.f;
	}

	FCents BagWorth(const FRules& Rules, const std::vector<EconomySim::FPackageSize>& Sizes, const FPerson& Person, FCents PaysPerGram,
		int Package, float Scale, int Day)
	{
		if (!IsSize(Sizes, Package) || PaysPerGram <= 0 || !(Scale >= 0.f) || !std::isfinite(Scale))
		{
			return 0;
		}
		// With a share of 1 this is the selling model's own sum, so a small bag costs to the cent
		// what it did before.
		const double PerGram = static_cast<double>(PaysPerGram) * static_cast<double>(Scale)
			* static_cast<double>(ShareOf(Rules, Sizes, Person, Package, Day));
		if (!(PerGram <= EconomySim::MaxDollars * static_cast<double>(EconomySim::CentsPerDollar)))
		{
			return 0;
		}
		return EconomySim::BagPrice(static_cast<FCents>(std::llround(PerGram)), GramsOf(Sizes, Package));
	}

	int AsksFor(const FRules& Rules, const std::vector<EconomySim::FPackageSize>& Sizes, const FPerson& Person,
		const FState& State, FCents PaysPerGram, FCents MoneyLeft, float LastScale, int Day)
	{
		if (!IsOn(Rules, Day) || !IsSize(Sizes, Person.UsualOrder))
		{
			return Person.UsualOrder;
		}
		int Package = SizeNow(Sizes, Person, State);
		while (Package != Person.UsualOrder && BagWorth(Rules, Sizes, Person, PaysPerGram, Package, KnownScale(LastScale), Day) > MoneyLeft)
		{
			const int Smaller = NextSize(Sizes, Package, Person.UsualOrder, false);
			if (Smaller == Package)
			{
				return Person.UsualOrder; // two sizes of one weight: nothing between here and their usual
			}
			Package = Smaller;
		}
		return Package;
	}

	FCents WeekMoney(const FRules& Rules, const std::vector<EconomySim::FPackageSize>& Sizes, const FPerson& Person,
		const FState& State, FCents PaysPerGram, FCents WeeklyBudget, float LastScale, int Day)
	{
		if (!IsOn(Rules, Day) || Rules.BagsAWeekCovered <= 0)
		{
			return WeeklyBudget;
		}
		const FCents One = BagWorth(Rules, Sizes, Person, PaysPerGram, SizeNow(Sizes, Person, State), KnownScale(LastScale), Day);
		return std::max(WeeklyBudget, One * Rules.BagsAWeekCovered);
	}
}
