// Offering less by text, in plain C++. See OfferLess.h for the overview.
// No Unreal headers here: this file also builds in the automated tests.

#include "Economy/OfferLess.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace OfferLessSim
{
	namespace
	{
		// The same slack as the selling model's: a float's rounding is never a light bag.
		constexpr float SlackGrams = 0.001f;

		// A share from a table, 0 to 1. A broken one counts as 0.
		double Share(float Value)
		{
			return std::isfinite(Value) ? std::clamp(static_cast<double>(Value), 0.0, 1.0) : 0.0;
		}

		bool IsBroken(float Grams)
		{
			return !(Grams > 0.f) || !std::isfinite(Grams);
		}

		// The share of what they asked for that was offered, or 0 when either number is broken.
		double Offered(float AskedGrams, float OfferedGrams)
		{
			if (IsBroken(AskedGrams) || IsBroken(OfferedGrams) || OfferedGrams > AskedGrams)
			{
				return 0.0;
			}
			return static_cast<double>(OfferedGrams) / static_cast<double>(AskedGrams);
		}
	}

	double TakeChance(const FPerson& Person, float AskedGrams, float OfferedGrams)
	{
		return std::min(1.0, Share(Person.TakesHalfChance) * Offered(AskedGrams, OfferedGrams) / 0.5);
	}

	EAnswer Answer(const FPerson& Person, float AskedGrams, float OfferedGrams, double Roll)
	{
		if (!(Roll >= 0.0 && Roll < 1.0) || !(Offered(AskedGrams, OfferedGrams) > 0.0))
		{
			return EAnswer::Waits;
		}
		const double Takes = TakeChance(Person, AskedGrams, OfferedGrams);
		if (Roll < Takes)
		{
			return EAnswer::Takes;
		}
		// A broken WaitsIfNotChance counts as 1: waiting loses nothing. Measured from the top of
		// the roll, so somebody who always waits can never be rounded into going elsewhere.
		const double Waits = std::isfinite(Person.WaitsIfNotChance) ? Share(Person.WaitsIfNotChance) : 1.0;
		return Roll < 1.0 - (1.0 - Takes) * (1.0 - Waits) ? EAnswer::Waits : EAnswer::Elsewhere;
	}

	std::vector<int> SizesToOffer(const std::vector<EconomySim::FPackageSize>& Sizes, int AskedPackage, float SpareGrams)
	{
		std::vector<int> Offers;
		if (AskedPackage < 0 || static_cast<std::size_t>(AskedPackage) >= Sizes.size() || IsBroken(SpareGrams))
		{
			return Offers;
		}
		const float Asked = Sizes[static_cast<std::size_t>(AskedPackage)].Grams;
		if (IsBroken(Asked) || Asked <= SpareGrams + SlackGrams)
		{
			return Offers;
		}
		for (std::size_t Index = 0; Index < Sizes.size(); ++Index)
		{
			const float Grams = Sizes[Index].Grams;
			if (!IsBroken(Grams) && Grams < Asked && Grams <= SpareGrams + SlackGrams)
			{
				Offers.push_back(static_cast<int>(Index));
			}
		}
		std::stable_sort(Offers.begin(), Offers.end(), [&Sizes](int Left, int Right)
		{
			return Sizes[static_cast<std::size_t>(Left)].Grams > Sizes[static_cast<std::size_t>(Right)].Grams;
		});
		return Offers;
	}

	FMinute AnswerMinute(FMinute Now, int ReplyMinutes, FMinute VisitMinute)
	{
		// By what's left until the knock, so a huge number can't run off the end of the clock.
		const bool bInTime = ReplyMinutes > 0 && VisitMinute >= Now && VisitMinute - Now >= ReplyMinutes;
		return bInTime ? Now + ReplyMinutes : Now;
	}

	double UrgeUsed(EAnswer Answer, float AskedGrams, float OfferedGrams)
	{
		switch (Answer)
		{
			case EAnswer::Takes:
				return Offered(AskedGrams, OfferedGrams);
			case EAnswer::Waits:
				return 0.0;
			case EAnswer::Elsewhere:
				return 1.0;
		}
		return 0.0;
	}
}
