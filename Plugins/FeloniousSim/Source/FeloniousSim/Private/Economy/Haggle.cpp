// Pushes for a discount, and thin and fat bags, in plain C++. See Haggle.h for the overview.
// No Unreal headers here: this file also builds in the automated tests.

#include "Economy/Haggle.h"

#include "Economy/EconomyModel.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace HaggleSim
{
	namespace
	{
		using EconomySim::CentsPerDollar;

		// The same slack as the selling model's: a float's rounding is never a light bag.
		constexpr float SlackGrams = 0.001f;
		constexpr float SlackShare = 0.0001f;
		constexpr FCents RoundTen = 10 * CentsPerDollar;

		// SplitMix64, the same small generator as the selling model's. Here it only ever runs on
		// a copy of an order's own number, to split it.
		std::uint64_t NextRandom(std::uint64_t& State)
		{
			State += 0x9E3779B97F4A7C15ull;
			std::uint64_t Mixed = State;
			Mixed = (Mixed ^ (Mixed >> 30)) * 0xBF58476D1CE4E5B9ull;
			Mixed = (Mixed ^ (Mixed >> 27)) * 0x94D049BB133111EBull;
			return Mixed ^ (Mixed >> 31);
		}

		double RandomUnit(std::uint64_t& State)
		{
			return static_cast<double>(NextRandom(State) >> 11) * (1.0 / 9007199254740992.0);
		}

		// A share from a table, 0 to 1. A broken one counts as 0.
		double Share(float Value)
		{
			return std::isfinite(Value) ? std::clamp(static_cast<double>(Value), 0.0, 1.0) : 0.0;
		}

		// Whole dollars, half a dollar rounding up. Fallback when the amount isn't one money can be.
		FCents ToWholeDollars(double Cents, FCents Fallback)
		{
			FCents Rounded = 0;
			const double Dollars = std::floor(Cents / static_cast<double>(CentsPerDollar) + 0.5);
			return EconomySim::DollarsToCents(Dollars, Rounded) ? Rounded : Fallback;
		}

		bool FitsPlace(const FReason& Reason, bool bByText)
		{
			return Reason.Where == EWhere::Either || (Reason.Where == EWhere::Text) == bByText;
		}

		// Whether somebody could say it with a straight face although it isn't true.
		bool CouldBluff(const FReason& Reason, const FMoment& Now)
		{
			if (!Reason.bCanBluff || IsTrue(Reason, Now))
			{
				return false;
			}
			switch (Reason.TrueWhen)
			{
				case ETrueWhen::BagLooksThin:
					return Now.bFairBag; // nobody calls a fat bag small
				case ETrueWhen::WorseBud:
					return Now.LastGrade >= 0 || Now.LastScore >= 0.f; // there has to be a last time
				case ETrueWhen::PaydayNear:
				case ETrueWhen::VisitsAtLeast:
				case ETrueWhen::LastBagThin:
				case ETrueWhen::OverRoundTen:
					return true;
			}
			return false;
		}

		bool IsBroken(float Grams)
		{
			return !(Grams > 0.f) || !std::isfinite(Grams);
		}
	}

	FDice DiceFor(std::uint64_t HaggleDice)
	{
		std::uint64_t Mine = HaggleDice;
		FDice Dice; // the order of these lines is the order of the rolls: add new ones at the end
		Dice.Push = RandomUnit(Mine);
		Dice.Where = RandomUnit(Mine);
		Dice.Bluff = RandomUnit(Mine);
		Dice.Reason = RandomUnit(Mine);
		Dice.Hold = RandomUnit(Mine);
		Dice.Extra = RandomUnit(Mine);
		Dice.Notice = RandomUnit(Mine);
		return Dice;
	}

	double IntoLimit(FCents Ask, FCents Usual, FCents Limit)
	{
		if (Ask <= Usual)
		{
			return 0.0;
		}
		return Ask >= Limit ? 1.0 : static_cast<double>(Ask - Usual) / static_cast<double>(Limit - Usual);
	}

	double PushChance(const FData& Data, const FPerson& Person, const FMoment& Now)
	{
		const bool bDear = Now.Ask > Now.Usual;
		if (Person.bNeverHaggles || Now.bOnCredit || Now.bAlreadyPushed || (Now.bByWeight && !bDear))
		{
			return 0.0;
		}
		double Chance = Now.bFirstOrder ? 0.0 : Share(Person.DiscountTryChance);
		Chance += Now.bRemembersThinBag ? Share(Data.Rules.AfterThinBag) : 0.0;
		return std::min(1.0, Chance + IntoLimit(Now.Ask, Now.Usual, Now.Limit));
	}

	bool IsTrue(const FReason& Reason, const FMoment& Now)
	{
		switch (Reason.TrueWhen)
		{
			case ETrueWhen::PaydayNear:
				return Now.bBoughtSincePayday
					|| (Now.DaysToPayday >= 1 && static_cast<float>(Now.DaysToPayday) <= Reason.Amount);
			case ETrueWhen::VisitsAtLeast:
				return static_cast<float>(Now.Visits) >= Reason.Amount;
			case ETrueWhen::BagLooksThin:
				return false; // that bag got its own word before anybody pushed
			case ETrueWhen::LastBagThin:
				return Now.bRemembersThinBag;
			case ETrueWhen::WorseBud:
				if (Now.Score >= 0.f && Now.LastScore >= 0.f)
				{
					return Now.LastScore - Now.Score >= Reason.Amount;
				}
				return Now.Grade >= 0 && Now.Grade < Now.LastGrade;
			case ETrueWhen::OverRoundTen:
				return Now.Ask > RoundTen
					&& static_cast<double>(Now.Ask % RoundTen) >= static_cast<double>(Reason.Amount) * static_cast<double>(CentsPerDollar);
		}
		return false;
	}

	FCents OfferFor(const FReason& Reason, FCents Ask)
	{
		if (Ask <= 0)
		{
			return Ask;
		}
		if (Reason.Offer == EOffer::RoundTen)
		{
			return Ask > RoundTen ? Ask - Ask % RoundTen : Ask;
		}
		// In whole hundredths of a percent, so 15% off $70 is $59.50 on every computer.
		const double Keeps = 10000.0 - std::round(Share(Reason.OfferOff) * 10000.0);
		return std::clamp(ToWholeDollars(static_cast<double>(Ask) * Keeps / 10000.0, Ask), FCents{ 0 }, Ask);
	}

	FPush PushWith(const FData& Data, int Reason, bool bTrue, FCents Ask)
	{
		FPush Push;
		if (Reason < 0 || static_cast<std::size_t>(Reason) >= Data.Reasons.size())
		{
			return Push;
		}
		const FReason& Row = Data.Reasons[static_cast<std::size_t>(Reason)];
		const FCents Offer = OfferFor(Row, Ask);
		if (Offer >= Ask)
		{
			return Push;
		}
		Push.bPushes = true;
		Push.Reason = Reason;
		Push.bTrue = bTrue;
		Push.Offer = Offer;
		Push.WalkPush = static_cast<double>(Row.WalkPush) * (bTrue ? 1.0 : Share(Data.Rules.BluffWalkShare));
		return Push;
	}

	FPush PushNow(const FData& Data, const FPerson& Person, const FMoment& Now, const FDice& Dice)
	{
		FPush Push;
		if (Now.Forced >= 0 && static_cast<std::size_t>(Now.Forced) < Data.Reasons.size())
		{
			// Asked for in the debug room: no dice, only the place it can be said.
			const FReason& Forced = Data.Reasons[static_cast<std::size_t>(Now.Forced)];
			return FitsPlace(Forced, Now.bByText) ? PushWith(Data, Now.Forced, IsTrue(Forced, Now), Now.Ask) : Push;
		}
		if (!(Dice.Push < PushChance(Data, Person, Now)))
		{
			return Push;
		}
		if (Now.Ask > Now.Usual)
		{
			// More than they usually pay. By text they've only agreed to a number: whether this
			// bud is worth it is settled at the door, with the bag in their hand.
			if (!Now.bByText && Now.Usual > 0)
			{
				Push.bPushes = true;
				Push.Offer = Now.Usual;
				Push.WalkPush = IntoLimit(Now.Ask, Now.Usual, Now.Limit);
			}
			return Push;
		}
		if ((Now.bCouldPushByText && Dice.Where < Share(Data.Rules.TextShare)) != Now.bByText)
		{
			return Push; // this one comes at the other moment
		}

		// First whether it's a bluff, so BluffShare is the share of bluffs whatever else is going
		// on. Then which reason, from those that fit. If none does, they let it go.
		const bool bBluffs = Dice.Bluff < Share(Person.BluffShare);
		const auto Fits = [&](const FReason& Reason)
		{
			return Reason.Weight > 0.f && std::isfinite(Reason.Weight) && std::isfinite(Reason.Amount) && std::isfinite(Reason.WalkPush)
				&& FitsPlace(Reason, Now.bByText)
				&& (bBluffs ? CouldBluff(Reason, Now) : IsTrue(Reason, Now)) && OfferFor(Reason, Now.Ask) < Now.Ask;
		};
		double Total = 0.0;
		for (const FReason& Reason : Data.Reasons)
		{
			Total += Fits(Reason) ? static_cast<double>(Reason.Weight) : 0.0;
		}
		double Left = Dice.Reason * Total;
		for (std::size_t Index = 0; Index < Data.Reasons.size(); ++Index)
		{
			const FReason& Reason = Data.Reasons[Index];
			if (!Fits(Reason))
			{
				continue;
			}
			Push = PushWith(Data, static_cast<int>(Index), !bBluffs, Now.Ask); // the last one that fits, if rounding runs past the end
			Left -= static_cast<double>(Reason.Weight);
			if (Left < 0.0)
			{
				break;
			}
		}
		return Push;
	}

	double WalkChance(const FRules& Rules, double WalkAwayChanceAtLimit, double WalkPush)
	{
		const double Chance = WalkAwayChanceAtLimit * WalkPush;
		return std::isfinite(Chance) ? std::clamp(Chance, 0.0, Share(Rules.MostWalkChance)) : 0.0;
	}

	EBag BagLooks(const FRules& Rules, float OrderedGrams, float ShownGrams)
	{
		const float Over = ShownGrams - OrderedGrams;
		if (!(std::fabs(Over) > Rules.FairBagGrams + SlackGrams))
		{
			return EBag::Fair;
		}
		return Over > 0.f ? EBag::Fat : EBag::Thin;
	}

	FCents PriceByWeight(FCents Ask, float OrderedGrams, float ShownGrams)
	{
		if (IsBroken(OrderedGrams) || IsBroken(ShownGrams) || Ask <= 0)
		{
			return Ask;
		}
		// In whole milligrams: 3.1 g in a float is a hair off, and a hair can tip half a dollar.
		const double Shown = std::round(static_cast<double>(ShownGrams) * 1000.0);
		const double Ordered = std::max(1.0, std::round(static_cast<double>(OrderedGrams) * 1000.0));
		return ToWholeDollars(static_cast<double>(Ask) * Shown / Ordered, Ask);
	}

	bool ShowsThin(const FRules& Rules, const FPerson& Person, float OrderedGrams, float TrueGrams)
	{
		return !Person.bNeverHaggles && !IsBroken(OrderedGrams)
			&& OrderedGrams - TrueGrams >= Rules.EyeNoticeShare * OrderedGrams - SlackGrams;
	}

	FPush ThinBagWord(const FRules& Rules, FCents Ask, float OrderedGrams, float ShownGrams)
	{
		FPush Word;
		Word.Offer = std::min(Ask, PriceByWeight(Ask, OrderedGrams, ShownGrams));
		Word.bPushes = Word.Offer < Ask; // a scale that's far out can say there's nothing to take off
		Word.WalkPush = static_cast<double>(Rules.CaughtWalkPush);
		return Word;
	}

	bool TakesExtra(const FRules& Rules, const FPerson& Person, float OrderedGrams, float ShownGrams, FCents Price,
		FCents BudgetLeft, bool bOnCredit, const FDice& Dice)
	{
		if (bOnCredit || IsBroken(OrderedGrams) || BagLooks(Rules, OrderedGrams, ShownGrams) != EBag::Fat || Price > BudgetLeft)
		{
			return false;
		}
		return (ShownGrams - OrderedGrams) / OrderedGrams <= Rules.MostExtraShare + SlackShare
			&& Dice.Extra < Share(Person.TakesExtraChance);
	}

	FAftermath AfterSale(const FRules& Rules, const FPerson& Person, const FHandover& Sale, const FDice& Dice)
	{
		FAftermath After;
		if (IsBroken(Sale.OrderedGrams) || IsBroken(Sale.ChargedGrams))
		{
			return After;
		}
		// Counted in their usual order, so a gram of extra does the same whatever size the bag was.
		const float Usual = IsBroken(Sale.UsualGrams) ? Sale.OrderedGrams : Sale.UsualGrams;
		After.ExtraWantUsed = std::max(0.f, Sale.ChargedGrams - Sale.OrderedGrams) / Usual;
		if (Person.bNeverHaggles)
		{
			return After;
		}
		if (Sale.bSawItWasThin)
		{
			After.Urge = Sale.bPaidWhatItWeighs ? 0.f : Rules.ThinBagUrge;
			After.ThinBag = EThinBag::Remembered; // squared up or not, they had to say it
			return After;
		}
		// Against what they paid for. So a scale that reads too much makes a cheat of you, by weight too.
		const float Over = Sale.TrueGrams - Sale.ChargedGrams;
		const float Tolerance = std::max(0.f, Sale.ToleranceGrams) + SlackGrams;
		const bool bShort = -Over > Tolerance;
		if (bShort && Dice.Notice < Share(Person.NoticesAtHomeChance))
		{
			After.bFoundOutAtHome = true;
			After.Urge = Rules.ThinBagUrge;
			After.ThinBag = EThinBag::Remembered;
			return After;
		}
		if (Over > Tolerance && !Sale.bTurnedDownExtra) // you asked money for it first, so it's no surprise
		{
			const float Full = Rules.FullGiftShare * Usual;
			After.Urge += Rules.FatBagUrge * (Over < Full ? Over / Full : 1.f);
		}
		const bool bKind = Sale.bLetThemHaveIt && Sale.bReasonWasTrue;
		After.Urge += bKind ? Rules.KindUrge : 0.f;
		After.Urge = std::min(After.Urge, Sale.OrderedGrams / Usual); // buying never leaves them wanting more than before
		After.ThinBag = bShort && !bKind ? EThinBag::Unchanged : EThinBag::Forgiven;
		return After;
	}
}
