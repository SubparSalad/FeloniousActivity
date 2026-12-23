// The gear model, in plain C++. See GearModel.h for the overview.
// No Unreal headers here: this file also builds in the automated tests.

#include "Gear/GearModel.h"

#include "Core/PresetRows.h"

#include <cmath>

namespace GearSim
{
	namespace
	{
		constexpr float HoursPerDay = 24.f;

		// Written so that a NaN becomes 0.
		float Clamp01(float Value)
		{
			return Value > 0.f ? (Value < 1.f ? Value : 1.f) : 0.f;
		}

		// A damaged save can hold any number: luck that makes no sense is average luck.
		float LuckOf(const FGear& Gear)
		{
			return std::isfinite(Gear.LifeScale) && Gear.LifeScale > 0.f ? Gear.LifeScale : 1.f;
		}

		// Takes Amount, in days, uses or days of use, off the piece's life.
		std::uint32_t WearDown(FGear& Gear, const FWear& Wear, float Amount, bool bScheduledOn)
		{
			Gear.Condition = Clamp01(Gear.Condition);
			if (!(Amount > 0.f) || HasFailed(Gear, Wear))
			{
				return 0;
			}
			const bool bShowedSigns = ShowsSigns(Gear, Wear);
			Gear.Condition = Clamp01(Gear.Condition - Amount / (Wear.Life * LuckOf(Gear)));
			if (HasFailed(Gear, Wear))
			{
				Gear.bStuckOn = Wear.Fails == EFails::Sticks && bScheduledOn;
				return Event::Failed;
			}
			return !bShowedSigns && ShowsSigns(Gear, Wear) ? Event::ShowsSigns : 0u;
		}
	}

	FWear WearInVersion(const FWear& Row, int DemoVersion)
	{
		return PresetRows::InPlay(Row.Version, DemoVersion) ? Row : FWear{};
	}

	bool WearsOut(const FWear& Wear)
	{
		return Wear.Life > 0.f;
	}

	FGear NewGear(const FWear& Wear, CraftSim::FRandom& Random)
	{
		FGear Gear;
		if (WearsOut(Wear))
		{
			Gear.LifeScale = 1.f + Clamp01(Wear.LifeVariation) * (2.f * CraftSim::NextUnit(Random) - 1.f);
		}
		return Gear;
	}

	bool Build(FGear& OutGear, const FWear& Wear, const CraftSim::FCraftResult& Work, CraftSim::FRandom& Random)
	{
		if (Work.bRuined || !(Work.OutputAmount > 0.f))
		{
			return false;
		}
		OutGear = NewGear(Wear, Random);
		OutGear.Finish = Clamp01(Work.Finish);
		return true;
	}

	std::uint32_t Run(FGear& Gear, const FWear& Wear, float Hours, bool bScheduledOn)
	{
		return WearsOut(Wear) && Wear.WearsBy == EWearsBy::Days ? WearDown(Gear, Wear, Hours / HoursPerDay, bScheduledOn) : 0u;
	}

	std::uint32_t Use(FGear& Gear, const FWear& Wear, int Times)
	{
		return WearsOut(Wear) && Wear.WearsBy == EWearsBy::Uses ? WearDown(Gear, Wear, static_cast<float>(Times), false) : 0u;
	}

	std::uint32_t UseOn(FGear& Gear, const FWear& Wear, int Day)
	{
		if (!WearsOut(Wear) || Wear.WearsBy != EWearsBy::DaysUsed || Day < 1 || Day == Gear.LastUsedDay)
		{
			return 0u;
		}
		const bool bFirstDay = Gear.LastUsedDay < 1;
		Gear.LastUsedDay = Day;
		return bFirstDay ? 0u : WearDown(Gear, Wear, 1.f, false);
	}

	float ScaleDrift(const FGear& Gear, const FWear& Wear)
	{
		return WearsOut(Wear) && std::isfinite(Wear.DriftGrams) ? Wear.DriftGrams * (1.f - Clamp01(Gear.Condition)) : 0.f;
	}

	bool HasFailed(const FGear& Gear, const FWear& Wear)
	{
		return WearsOut(Wear) && Wear.Fails != EFails::None && !(Gear.Condition > 0.f);
	}

	bool ShowsSigns(const FGear& Gear, const FWear& Wear)
	{
		return WearsOut(Wear) && !(Gear.Condition > Wear.SignsFrom);
	}

	bool CanRepair(const FGear& Gear, const FWear& Wear)
	{
		// Gear that never quits, such as scissors, can be cleaned at any time.
		return ShowsSigns(Gear, Wear) || (WearsOut(Wear) && Wear.Fails == EFails::None && Gear.Condition < 1.f);
	}

	float EffectShare(const FGear& Gear, const FWear& Wear)
	{
		// 1 for gear from a shop, so multiplying by it changes nothing there.
		const float AsBuilt = Clamp01(Gear.Finish);
		if (!WearsOut(Wear))
		{
			return AsBuilt;
		}
		if (HasFailed(Gear, Wear))
		{
			return 0.f;
		}
		const float Worn = Clamp01(Wear.WornShare);
		return AsBuilt * (Worn + (1.f - Worn) * Clamp01(Gear.Condition));
	}

	bool OutletOn(const FGear& Timer, const FWear& Wear, bool bScheduledOn)
	{
		return Wear.Fails == EFails::Sticks && HasFailed(Timer, Wear) ? Timer.bStuckOn : bScheduledOn;
	}

	bool Repair(FGear& Gear, const FWear& Wear, const CraftSim::FCraftResult& Work)
	{
		const float Fixed = Clamp01(Wear.RepairsTo) * Clamp01(Work.Finish);
		if (Work.bRuined || !CanRepair(Gear, Wear) || !(Fixed > Clamp01(Gear.Condition)))
		{
			return false;
		}
		Gear.Condition = Fixed;
		Gear.bStuckOn = false;
		Gear.LastUsedDay = 0;
		return true;
	}
}
