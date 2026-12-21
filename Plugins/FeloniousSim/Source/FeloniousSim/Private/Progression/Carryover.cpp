// What getting caught keeps. See Carryover.h.

#include "Progression/Carryover.h"

#include <algorithm>
#include <cmath>
#include <iterator>

namespace SkillSim
{
	bool FindOutcome(const char* Name, EOutcome& Out)
	{
		if (Name == nullptr)
		{
			return false;
		}
		const auto Found = std::find(std::begin(OutcomeNames), std::end(OutcomeNames), std::string(Name));
		if (Found == std::end(OutcomeNames))
		{
			return false;
		}
		Out = static_cast<EOutcome>(std::distance(std::begin(OutcomeNames), Found));
		return true;
	}

	float KeptShare(const FCarryover& Carryover, EHolding Holding, EOutcome Outcome)
	{
		const int Row = static_cast<int>(Holding);
		const int Column = static_cast<int>(Outcome);
		if (Row < 0 || Row >= HoldingCount || Column < 0 || Column >= OutcomeCount)
		{
			return 1.f;
		}
		const float Percent = Carryover.KeepPercent[Row][Column];
		// A percent that isn't a number takes nothing. ValidateCarryover refuses such a table first.
		return std::isfinite(Percent) ? std::clamp(Percent / 100.f, 0.f, 1.f) : 1.f;
	}

	std::int64_t Keep(const FCarryover& Carryover, EHolding Holding, EOutcome Outcome, std::int64_t Amount)
	{
		if (Amount <= 0)
		{
			return 0;
		}
		const float Share = KeptShare(Carryover, Holding, Outcome);
		if (Share >= 1.f)
		{
			return Amount;
		}
		const std::int64_t Left = static_cast<std::int64_t>(std::llround(static_cast<double>(Amount) * static_cast<double>(Share)));
		return std::clamp<std::int64_t>(Left, 0, Amount);
	}

	void ApplyOutcome(FSkills& Skills, const FCarryover& Carryover, EOutcome Outcome)
	{
		const float Share = KeptShare(Carryover, EHolding::Skills, Outcome);
		if (Share <= 0.f)
		{
			Skills = FSkills();
			return;
		}
		if (Share < 1.f)
		{
			for (FSkillState& Skill : Skills.Skills)
			{
				Skill.Xp *= Share;
			}
		}
		// A new season or run starts its own calendar on day 1. Skills that come along must not
		// wait for the old one's date before a new day counts.
		if (Outcome == EOutcome::Season || Outcome == EOutcome::NextRun)
		{
			for (FSkillState& Skill : Skills.Skills)
			{
				Skill.LastPracticeDay = 0;
			}
			std::fill(std::begin(Skills.DoneToday), std::end(Skills.DoneToday), 0);
			Skills.Day = 0;
		}
	}

	std::vector<std::string> ValidateCarryover(const FCarryover& Carryover)
	{
		std::vector<std::string> Problems;
		for (int Holding = 0; Holding < HoldingCount; ++Holding)
		{
			for (int Outcome = 0; Outcome < OutcomeCount; ++Outcome)
			{
				const float Percent = Carryover.KeepPercent[Holding][Outcome];
				const std::string Where = std::string("DT_CaughtCarryover ") + HoldingNames[Holding] + ", " + OutcomeNames[Outcome] + ": ";
				if (!(Percent >= 0.f && Percent <= 100.f))
				{
					Problems.push_back(Where + "must be a percent from 0 to 100");
					continue;
				}
				const EHolding What = static_cast<EHolding>(Holding);
				const bool bAlwaysKept = What == EHolding::Skills || What == EHolding::SecureStash;
				if (bAlwaysKept && Outcome <= static_cast<int>(EOutcome::NewName) && Percent < 100.f)
				{
					Problems.push_back(Where + "must be 100: getting caught never takes this");
				}
			}
		}
		return Problems;
	}
}
