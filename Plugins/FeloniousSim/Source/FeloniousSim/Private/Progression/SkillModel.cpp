// Skills that improve by doing. See SkillModel.h for how they work.

#include "Progression/SkillModel.h"

#include "Core/PresetRows.h"

#include "Crafting/CraftModel.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <limits>

namespace SkillSim
{
	namespace
	{
		constexpr int MaxInt = std::numeric_limits<int>::max();

		bool IsPositive(float Value)
		{
			return std::isfinite(Value) && Value > 0.f;
		}

		float OrZero(float Value)
		{
			return IsPositive(Value) ? Value : 0.f;
		}

		int WholeOrZero(float Value)
		{
			return IsPositive(Value) ? static_cast<int>(std::min(static_cast<double>(Value), 1e9)) : 0;
		}

		int IndexOf(ESkill Skill)
		{
			return static_cast<int>(Skill);
		}

		bool IsActive(const FData& Data, ESkill Skill)
		{
			return IndexOf(Skill) >= 0 && IndexOf(Skill) < SkillCount && Data.bSkillActive[IndexOf(Skill)];
		}

		// The curve belongs to the crafting model, which had it first. One curve, one place.
		CraftSim::FRules CurveOf(const FRules& Rules)
		{
			CraftSim::FRules Curve;
			Curve.XpFirstLevel = Rules.XpFirstLevel;
			Curve.XpGrowth = Rules.XpGrowth;
			Curve.MaxSkillLevel = Rules.MaxSkillLevel;
			return Curve;
		}

		int LevelFor(const FRules& Rules, float Xp)
		{
			return CraftSim::SkillLevel(CurveOf(Rules), OrZero(Xp));
		}

		// Day 1 is the first day. Times before it are day 0, which never comes after anything.
		int DayOf(FMinute Minute)
		{
			if (Minute < 0)
			{
				return 0;
			}
			const FMinute Day = Minute / MinutesPerDay + 1;
			return Day < MaxInt ? static_cast<int>(Day) : MaxInt;
		}

		int AddOne(int Count)
		{
			return Count < MaxInt ? Count + 1 : MaxInt;
		}

		// What the Nth time today is worth, 1 for full practice.
		float WorthOfRepeat(const FRules& Rules, int Times)
		{
			const int Extra = Times - WholeOrZero(Rules.RepeatsBeforeFalloff);
			return Extra <= 0 ? 1.f : std::pow(std::clamp(Rules.RepeatFalloff, 0.f, 1.f), static_cast<float>(Extra));
		}

		// Every point of practice goes through here: the self-taught cap, the top level and the report.
		void AddXp(FSkills& Skills, const FData& Data, ESkill Skill, float Amount, FPractices& Out)
		{
			if (!IsPositive(Amount))
			{
				return;
			}
			FSkillState& State = Skills.Skills[IndexOf(Skill)];
			State.LastPracticeDay = std::max(State.LastPracticeDay, Skills.Day);

			const float Now = OrZero(State.Xp);
			const float Top = XpForLevel(Data.Rules, WholeOrZero(Data.Rules.MaxSkillLevel));
			const float Cap = XpForLevel(Data.Rules, FullPaceCap(Skills, Data, Skill));
			const float InFull = std::clamp(Cap - Now, 0.f, Amount);
			const float Gain = std::min(InFull + (Amount - InFull) * std::clamp(Data.Rules.AboveCapShare, 0.f, 1.f), Top - Now);
			if (!(Gain > 0.f))
			{
				return;
			}
			FPractice Practice;
			Practice.Skill = Skill;
			Practice.Xp = Gain;
			Practice.LevelBefore = LevelFor(Data.Rules, Now);
			State.Xp = Now + Gain;
			Practice.LevelAfter = LevelFor(Data.Rules, State.Xp);
			Out.push_back(Practice);
		}

		// Rust: each day past the grace takes a share of the progress into the level. One day at a
		// time, so passing the days one by one and jumping them all give the same bits.
		void RustThrough(FSkillState& State, const FRules& Rules, int FirstDay, int LastDay)
		{
			const int Grace = WholeOrZero(Rules.RustAfterDays);
			if (Grace <= 0 || State.LastPracticeDay <= 0)
			{
				return;
			}
			const float Keep = 1.f - std::clamp(OrZero(Rules.RustPercentPerDay), 0.f, 100.f) / 100.f;
			const float Floor = XpForLevel(Rules, LevelFor(Rules, State.Xp));
			const std::int64_t FirstRust = static_cast<std::int64_t>(State.LastPracticeDay) + Grace + 1;
			for (std::int64_t Day = std::max<std::int64_t>(FirstDay, FirstRust); Day <= LastDay; ++Day)
			{
				const float Before = State.Xp;
				State.Xp = std::max(Floor, Floor + (Before - Floor) * Keep);
				if (!(State.Xp < Before))
				{
					State.Xp = Before;
					break; // nothing left to lose, however many days are still to come
				}
			}
		}

		// Whether a row counts for this call: in this build, of this kind, from this source.
		bool Matches(const FData& Data, const FSource& Row, EXpKind Kind, const char* Source)
		{
			return Row.bActive && Row.Kind == Kind && Source != nullptr && Row.Source == Source
				&& (Row.bAnySkill || IsActive(Data, Row.Skill));
		}

		// Counts one more time today for this row and says what it is worth.
		float CountRepeat(FSkills& Skills, const FData& Data, std::size_t Row)
		{
			if (Row >= static_cast<std::size_t>(MaxSources))
			{
				return 0.f;
			}
			Skills.DoneToday[Row] = AddOne(Skills.DoneToday[Row]);
			return WorthOfRepeat(Data.Rules, Skills.DoneToday[Row]);
		}

		bool IsReached(const FSkills& Skills, const FData& Data, const FMilestone& Row)
		{
			return Row.bActive && LevelOf(Skills, Data, Row.Skill) >= Row.Level;
		}

		// Which number each numbered milestone changes.
		struct FPerkRow
		{
			const char* Milestone;
			float FPerks::* Member;
		};
		constexpr FPerkRow PerkRows[] = {
			{ MilestoneRow::ThirstWarning, &FPerks::ThirstWarningHours },
			{ MilestoneRow::TroubleWarning, &FPerks::TroubleWarningHours },
			{ MilestoneRow::HarvestGuess, &FPerks::HarvestGuessError },
			{ MilestoneRow::HarvestGuessMaster, &FPerks::HarvestGuessError },
			{ MilestoneRow::BetterHaggle, &FPerks::BetterPriceShare },
			{ MilestoneRow::BetterHaggleMaster, &FPerks::BetterPriceShare },
			{ MilestoneRow::MoreReferrals, &FPerks::ReferralBonus },
		};
	}

	bool IsInBuild(const FContent& Content, int RowVersion, ERelease RowRelease)
	{
		if (Content.DemoVersion > 0)
		{
			return RowVersion >= 1 && PresetRows::InPlay(RowVersion, Content.DemoVersion);
		}
		return RowRelease <= Content.Release;
	}

	bool IsOn(const FData& Data)
	{
		return IsPositive(Data.Rules.SkillXpScale);
	}

	// ---- Levels

	float XpForLevel(const FRules& Rules, int Level)
	{
		return CraftSim::XpForLevel(CurveOf(Rules), Level);
	}

	int LevelOf(const FSkills& Skills, const FData& Data, ESkill Skill)
	{
		return IsOn(Data) && IsActive(Data, Skill) ? LevelFor(Data.Rules, Skills.Skills[IndexOf(Skill)].Xp) : 0;
	}

	FProgress ProgressOf(const FSkills& Skills, const FData& Data, ESkill Skill)
	{
		FProgress Progress;
		if (!IsOn(Data) || !IsActive(Data, Skill))
		{
			return Progress;
		}
		Progress.Level = LevelOf(Skills, Data, Skill);
		if (Progress.Level < WholeOrZero(Data.Rules.MaxSkillLevel))
		{
			const float Began = XpForLevel(Data.Rules, Progress.Level);
			Progress.Into = OrZero(Skills.Skills[IndexOf(Skill)].Xp - Began);
			Progress.Needs = XpForLevel(Data.Rules, Progress.Level + 1) - Began;
		}
		return Progress;
	}

	int FullPaceCap(const FSkills& Skills, const FData& Data, ESkill Skill)
	{
		if (!IsOn(Data) || !IsActive(Data, Skill))
		{
			return 0;
		}
		const double Lessons = std::max(0, Skills.Skills[IndexOf(Skill)].Lessons);
		const double Cap = WholeOrZero(Data.Rules.SelfTaughtCap) + Lessons * WholeOrZero(Data.Rules.LessonCapRaise);
		return static_cast<int>(std::min(Cap, static_cast<double>(WholeOrZero(Data.Rules.MaxSkillLevel))));
	}

	// ---- Doing things

	void AdvanceTo(FSkills& Skills, const FData& Data, FMinute Minute)
	{
		const int Today = DayOf(Minute);
		if (!IsOn(Data) || Today <= Skills.Day)
		{
			return;
		}
		for (FSkillState& State : Skills.Skills)
		{
			RustThrough(State, Data.Rules, AddOne(Skills.Day), Today);
		}
		std::fill(std::begin(Skills.DoneToday), std::end(Skills.DoneToday), 0);
		Skills.Day = Today;
	}

	void PracticeEvent(FSkills& Skills, const FData& Data, const char* Event, FMinute Minute, FPractices& Out)
	{
		if (!IsOn(Data))
		{
			return;
		}
		AdvanceTo(Skills, Data, Minute);
		for (std::size_t Index = 0; Index < Data.Sources.size(); ++Index)
		{
			const FSource& Row = Data.Sources[Index];
			if (Matches(Data, Row, EXpKind::Event, Event) && !Row.bAnySkill)
			{
				AddXp(Skills, Data, Row.Skill, Row.Xp * Data.Rules.SkillXpScale * CountRepeat(Skills, Data, Index), Out);
			}
		}
	}

	void PracticeRecipe(FSkills& Skills, const FData& Data, const char* Recipe, float Xp, FMinute Minute, FPractices& Out)
	{
		if (!IsOn(Data) || !IsPositive(Xp))
		{
			return;
		}
		AdvanceTo(Skills, Data, Minute);
		for (std::size_t Index = 0; Index < Data.Sources.size(); ++Index)
		{
			const FSource& Row = Data.Sources[Index];
			if (Matches(Data, Row, EXpKind::Recipe, Recipe) && !Row.bAnySkill)
			{
				AddXp(Skills, Data, Row.Skill, Xp * CountRepeat(Skills, Data, Index), Out);
			}
		}
	}

	void Study(FSkills& Skills, const FData& Data, const char* Place, float Hours, bool bInside, FMinute Minute, FPractices& Out)
	{
		if (!IsOn(Data) || !IsPositive(Hours))
		{
			return;
		}
		AdvanceTo(Skills, Data, Minute);
		for (const FSource& Row : Data.Sources)
		{
			if (Matches(Data, Row, EXpKind::Study, Place) && !Row.bAnySkill && Row.bInside == bInside)
			{
				AddXp(Skills, Data, Row.Skill, Row.Xp * Data.Rules.SkillXpScale * Hours, Out);
			}
		}
	}

	bool TakeLesson(FSkills& Skills, const FData& Data, const char* Teacher, FMinute Minute, FPractices& Out)
	{
		if (!IsOn(Data))
		{
			return false;
		}
		bool bTaught = false;
		for (const FSource& Row : Data.Sources)
		{
			if (Matches(Data, Row, EXpKind::Lesson, Teacher) && !Row.bAnySkill)
			{
				AdvanceTo(Skills, Data, Minute);
				FSkillState& State = Skills.Skills[IndexOf(Row.Skill)];
				State.Lessons = AddOne(State.Lessons);
				AddXp(Skills, Data, Row.Skill, Row.Xp * Data.Rules.SkillXpScale, Out);
				bTaught = true;
			}
		}
		return bTaught;
	}

	bool Teach(FSkills& Skills, const FData& Data, const char* Source, ESkill Taught, FMinute Minute, FPractices& Out)
	{
		if (!CanTeach(Skills, Data, Taught))
		{
			return false;
		}
		bool bTaught = false;
		for (std::size_t Index = 0; Index < Data.Sources.size(); ++Index)
		{
			const FSource& Row = Data.Sources[Index];
			if (Matches(Data, Row, EXpKind::Teach, Source) && (Row.bAnySkill || Row.Skill == Taught))
			{
				AdvanceTo(Skills, Data, Minute);
				AddXp(Skills, Data, Taught, Row.Xp * Data.Rules.SkillXpScale * CountRepeat(Skills, Data, Index), Out);
				bTaught = true;
			}
		}
		return bTaught;
	}

	void ServeSentence(FSkills& Skills, const FData& Data, const char* Routine, float Years, bool bSkipped, FMinute Minute, FPractices& Out)
	{
		if (!IsOn(Data) || !IsPositive(Years))
		{
			return;
		}
		const float Days = Years * OrZero(Data.Rules.InsideDaysPerYear)
			* (bSkipped ? std::clamp(Data.Rules.SkippedSentenceShare, 0.f, 1.f) : 1.f);
		const auto IsRoutine = [&Data, Routine](const FSource& Row)
		{
			return Matches(Data, Row, EXpKind::Study, Routine) && !Row.bAnySkill && Row.bInside;
		};
		// What you practiced inside was in use all along, so only the rest rusts.
		for (const FSource& Row : Data.Sources)
		{
			if (IsRoutine(Row))
			{
				FSkillState& State = Skills.Skills[IndexOf(Row.Skill)];
				State.LastPracticeDay = std::max(State.LastPracticeDay, DayOf(Minute));
			}
		}
		for (const FSource& Row : Data.Sources)
		{
			if (IsRoutine(Row))
			{
				AdvanceTo(Skills, Data, Minute);
				AddXp(Skills, Data, Row.Skill, Row.Xp * Data.Rules.SkillXpScale * OrZero(Row.TypicalPerDay) * Days, Out);
			}
		}
	}

	// ---- What levels give

	FPerks PerksOf(const FSkills& Skills, const FData& Data)
	{
		FPerks Perks;
		if (!IsOn(Data))
		{
			return Perks;
		}
		int HighestLevel[std::size(PerkRows)] = {};
		for (const FMilestone& Row : Data.Milestones)
		{
			for (const FPerkRow& Perk : PerkRows)
			{
				if (Row.Name != Perk.Milestone || !IsReached(Skills, Data, Row))
				{
					continue;
				}
				// Two rows can set the same number (a level 2 and a level 10 one): the higher level's stands.
				int& Highest = HighestLevel[std::distance(std::begin(PerkRows),
					std::find_if(std::begin(PerkRows), std::end(PerkRows), [&Perk](const FPerkRow& Other) { return Other.Member == Perk.Member; }))];
				if (Row.Level > Highest)
				{
					Highest = Row.Level;
					Perks.*Perk.Member = Row.Amount;
				}
			}
		}
		return Perks;
	}

	bool HasReached(const FSkills& Skills, const FData& Data, const char* Milestone)
	{
		return Milestone != nullptr && IsOn(Data)
			&& std::any_of(Data.Milestones.begin(), Data.Milestones.end(), [&](const FMilestone& Row)
			{
				return Row.Name == Milestone && IsReached(Skills, Data, Row);
			});
	}

	bool RouteOpen(const FSkills& Skills, const FData& Data, const char* Route)
	{
		return Route != nullptr && IsOn(Data)
			&& std::any_of(Data.Milestones.begin(), Data.Milestones.end(), [&](const FMilestone& Row)
			{
				return Row.Effect == EEffect::UnlockRoute && Row.Target == Route && IsReached(Skills, Data, Row);
			});
	}

	bool CanTeach(const FSkills& Skills, const FData& Data, ESkill Skill)
	{
		return IsOn(Data)
			&& std::any_of(Data.Milestones.begin(), Data.Milestones.end(), [&](const FMilestone& Row)
			{
				return Row.Effect == EEffect::CanTeach && Row.Skill == Skill && IsReached(Skills, Data, Row);
			});
	}

	std::vector<const FMilestone*> MilestonesReached(const FData& Data, const FPractice& Practice)
	{
		std::vector<const FMilestone*> Reached;
		if (!IsOn(Data) || !IsActive(Data, Practice.Skill))
		{
			return Reached;
		}
		for (const FMilestone& Row : Data.Milestones)
		{
			if (Row.bActive && Row.Skill == Practice.Skill && Row.Level > Practice.LevelBefore && Row.Level <= Practice.LevelAfter)
			{
				Reached.push_back(&Row);
			}
		}
		std::stable_sort(Reached.begin(), Reached.end(), [](const FMilestone* A, const FMilestone* B) { return A->Level < B->Level; });
		return Reached;
	}

	std::vector<std::string> ValidateData(const FData& Data)
	{
		std::vector<std::string> Problems;
		if (Data.Sources.size() > static_cast<std::size_t>(MaxSources))
		{
			Problems.push_back("DT_SkillXp has " + std::to_string(Data.Sources.size()) + " rows; the model counts repeats for at most "
				+ std::to_string(MaxSources) + " (MaxSources in SkillModel.h)");
		}
		for (std::size_t Index = 0; Index < Data.Sources.size(); ++Index)
		{
			const FSource& Row = Data.Sources[Index];
			if (!std::isfinite(Row.Xp) || Row.Xp < 0.f || !std::isfinite(Row.TypicalPerDay) || Row.TypicalPerDay < 0.f)
			{
				Problems.push_back("DT_SkillXp " + Row.Name + ": Xp and TypicalPerDay must be numbers from 0 up");
			}
			for (std::size_t Other = 0; Other < Index; ++Other)
			{
				if (Data.Sources[Other].Name == Row.Name)
				{
					Problems.push_back("DT_SkillXp has the row " + Row.Name + " twice, and a save tells the rows apart by name");
				}
			}
		}
		const int Top = WholeOrZero(Data.Rules.MaxSkillLevel);
		for (const FMilestone& Row : Data.Milestones)
		{
			if (Row.Level < 1 || Row.Level > Top)
			{
				Problems.push_back("DT_SkillMilestones " + Row.Name + ": Level must be 1 to " + std::to_string(Top));
			}
			if (!std::isfinite(Row.Amount))
			{
				Problems.push_back("DT_SkillMilestones " + Row.Name + ": Amount must be a number");
			}
		}
		const char* Read[] = {
			MilestoneRow::ThirstWarning, MilestoneRow::HarvestGuess, MilestoneRow::TroubleWarning,
			MilestoneRow::RipeByEye, MilestoneRow::HarvestGuessMaster, MilestoneRow::CircuitLoad,
			MilestoneRow::BetterHaggle, MilestoneRow::MoreReferrals, MilestoneRow::BetterHaggleMaster,
		};
		for (const char* Name : Read)
		{
			if (std::none_of(Data.Milestones.begin(), Data.Milestones.end(), [Name](const FMilestone& Row) { return Row.Name == Name; }))
			{
				Problems.push_back(std::string("DT_SkillMilestones has no row ") + Name + ", which the game reads by name");
			}
		}
		return Problems;
	}
}
