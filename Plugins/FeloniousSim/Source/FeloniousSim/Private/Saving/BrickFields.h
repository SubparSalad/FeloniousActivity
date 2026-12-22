// The fields of one brick of cash, for every section that keeps some: the jar's own (section 35)
// and a stash's (section 25). Written into save files: never change or reuse a number.
//
// If the line with brackets fails to compile, a value was added to a brick: name it there, then
// save it with a new number.

#pragma once

#include "Economy/CashBricks.h"
#include "SaveLimits.h"

namespace SaveSim
{
	template <typename TFields, typename TBrick>
	void BrickFields(TFields& Fields, TBrick& Brick)
	{
		auto& [Cash, Finish] = Brick;
		Fields.Cents(1, Cash);
		Fields.Share(2, Finish);
		Fields.Check(Cash > 0);
	}

	// Whether these can all be banded cash of one pile of this much. The model adds them up.
	inline bool FitInPile(const CashSim::FBricks& Bricks, CashSim::FCents Pile)
	{
		for (const CashSim::FBrick& Brick : Bricks)
		{
			if (Brick.Cash < 0 || Brick.Cash > Pile)
			{
				return false;
			}
			Pile -= Brick.Cash;
		}
		return true;
	}
}
