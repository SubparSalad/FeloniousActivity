// Cash bricks, in plain C++. See CashBricks.h for the overview.
// No Unreal headers here: this file also builds in the automated tests.

#include "Economy/CashBricks.h"

#include <algorithm>
#include <cmath>

namespace CashSim
{
	namespace
	{
		// The value if it's a real number above 0, otherwise 0, so a broken table never
		// makes a brick smaller than nothing or gives time back.
		double Sane(float Value)
		{
			return std::isfinite(Value) && Value > 0.f ? static_cast<double>(Value) : 0.0;
		}

		// From Loose for the messiest brick to Neat for a perfect one.
		double ByFinish(double Loose, double Neat, float Finish)
		{
			return Loose + (Neat - Loose) * std::min(Sane(Finish), 1.0);
		}
	}

	FCents BandedCash(const FBricks& Bricks)
	{
		FCents Banded = 0;
		for (const FBrick& Brick : Bricks)
		{
			Banded += Brick.Cash;
		}
		return Banded;
	}

	FCents LooseCash(FCents Pile, const FBricks& Bricks)
	{
		return std::max<FCents>(Pile - BandedCash(Bricks), 0);
	}

	EResult Band(FBricks& Bricks, const FData& Data, FCents Pile, const CraftSim::FCraftResult& Work)
	{
		if (!Data.bEnabled || Data.BrickCash <= 0)
		{
			return EResult::Off;
		}
		if (!(Work.OutputAmount > 0.f))
		{
			return EResult::NothingMade;
		}
		if (LooseCash(Pile, Bricks) < Data.BrickCash)
		{
			return EResult::NotEnough;
		}
		Bricks.push_back({ Data.BrickCash, Work.Finish });
		return EResult::Done;
	}

	int OpenToPay(FBricks& Bricks, FCents Pile)
	{
		int Opened = 0;
		for (FCents Banded = BandedCash(Bricks); !Bricks.empty() && Banded > Pile; ++Opened)
		{
			Banded -= Bricks.back().Cash;
			Bricks.pop_back();
		}
		return Opened;
	}

	float CountMinutes(FCents Pile, const FBricks& Bricks, const FData& Data)
	{
		if (!Data.bEnabled)
		{
			return 0.f;
		}
		const double PerCent = Sane(Data.Rules.CountMinutesPer1000USD) / CentsPer1000USD;
		double Minutes = static_cast<double>(LooseCash(Pile, Bricks)) * PerCent;
		for (const FBrick& Brick : Bricks)
		{
			Minutes += ByFinish(static_cast<double>(Brick.Cash) * PerCent, Sane(Data.Rules.CountMinutesPerBrick), Brick.Finish);
		}
		return static_cast<float>(Minutes);
	}

	double BrickLiters(const FBrick& Brick, const FData& Data, float LooseLitersPer1000USD)
	{
		return static_cast<double>(Brick.Cash) / CentsPer1000USD
			* ByFinish(Sane(LooseLitersPer1000USD), Sane(Data.Rules.BrickLitersPer1000USD), Brick.Finish);
	}
}
