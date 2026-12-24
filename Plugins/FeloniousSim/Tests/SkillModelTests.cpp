// The skills that improve by doing: practice, repeats, the self-taught cap, lessons,
// rust, prison routines, what each level gives, how the growing, crafting and selling
// models feed them, and what getting caught keeps. Demo version 4 and stage 3
// (docs/design/progression.md). Run with: bash Tools/test-sim.sh
//
// Most checks read their numbers from Data/Progression, so retuning a number only
// fails a test when it breaks a rule of the design.

#include "CraftData.h"
#include "EconomyData.h"
#include "PlantData.h"
#include "SkillData.h"
#include "TestFramework.h"

#include "Case/CaseModel.h"
#include "Progression/Carryover.h"
#include "Progression/SkillHooks.h"
#include "Progression/SkillModel.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <string>
#include <type_traits>
#include <vector>

namespace
{
	using namespace SkillSim;

	std::string Root()
	{
		const char* FromEnvironment = std::getenv("SIM_REPO_ROOT");
		return FromEnvironment ? FromEnvironment : ".";
	}

	std::string DataFolder()
	{
		return Root() + "/Data";
	}

	SimTest::FSkillDataLoad LoadFull(const char* RulesRow)
	{
		FContent Content;
		Content.Release = ERelease::Later; // the finished game: every row
		return SimTest::LoadSkillData(DataFolder(), RulesRow, Content);
	}

	const FData& Standard()
	{
		static const SimTest::FSkillDataLoad Loaded = LoadFull("Standard");
		return Loaded.Data;
	}

	const FData& Hardcore()
	{
		static const SimTest::FSkillDataLoad Loaded = LoadFull("Hardcore");
		return Loaded.Data;
	}

	// Demo version 4, "a better grower": the first version skills grow in.
	const FData& DemoFour()
	{
		static const SimTest::FSkillDataLoad Loaded = []
		{
			FContent Content;
			Content.DemoVersion = 4;
			return SimTest::LoadSkillData(DataFolder(), "Demo", Content);
		}();
		return Loaded.Data;
	}

	const FData& VersionOne()
	{
		static const SimTest::FSkillDataLoad Loaded = SimTest::LoadSkillDataForPreset(DataFolder(), "VersionOne");
		return Loaded.Data;
	}

	const SimTest::FPlantData& Plants()
	{
		static const SimTest::FPlantData Loaded = SimTest::LoadPlantData(DataFolder() + "/Growing");
		return Loaded;
	}

	const SimTest::FCraftData& Crafts()
	{
		static const SimTest::FCraftData Loaded = SimTest::LoadCraftData(DataFolder());
		return Loaded;
	}

	const EconomySim::FSetup& Selling()
	{
		static const SimTest::FEconomyData Loaded = SimTest::LoadEconomyData(DataFolder(), "VersionOne");
		return Loaded.Setup;
	}

	FMinute At(int Day, int Hour = 9)
	{
		return static_cast<FMinute>(Day - 1) * MinutesPerDay + Hour * 60;
	}

	const FSource& Source(const FData& Data, const char* Name)
	{
		static const FSource Missing;
		for (const FSource& Row : Data.Sources)
		{
			if (Row.Name == Name)
			{
				return Row;
			}
		}
		EXPECT_TRUE(false, std::string("DT_SkillXp has no row ") + Name);
		return Missing;
	}

	const FMilestone& Milestone(const FData& Data, const char* Name)
	{
		static const FMilestone Missing;
		for (const FMilestone& Row : Data.Milestones)
		{
			if (Row.Name == Name)
			{
				return Row;
			}
		}
		EXPECT_TRUE(false, std::string("DT_SkillMilestones has no row ") + Name);
		return Missing;
	}

	FSkillState& State(FSkills& Skills, ESkill Skill)
	{
		return Skills.Skills[static_cast<int>(Skill)];
	}

	float Xp(const FSkills& Skills, ESkill Skill)
	{
		return Skills.Skills[static_cast<int>(Skill)].Xp;
	}

	// A player already at a level, as if they had practiced on day 1.
	FSkills AtLevel(const FData& Data, ESkill Skill, int Level)
	{
		FSkills Skills;
		AdvanceTo(Skills, Data, At(1));
		State(Skills, Skill).Xp = XpForLevel(Data.Rules, Level);
		State(Skills, Skill).LastPracticeDay = 1;
		return Skills;
	}

	bool Same(const FSkills& A, const FSkills& B)
	{
		return std::memcmp(&A, &B, sizeof(FSkills)) == 0;
	}

	bool IsUnskilled(const FPerks& Perks)
	{
		const FPerks Plain;
		return Perks.ThirstWarningHours == Plain.ThirstWarningHours && Perks.TroubleWarningHours == Plain.TroubleWarningHours
			&& Perks.HarvestGuessError == Plain.HarvestGuessError && Perks.BetterPriceShare == Plain.BetterPriceShare
			&& Perks.ReferralBonus == Plain.ReferralBonus;
	}

	// Everything a player can do for a skill, all in one busy hour.
	void DoEverything(FSkills& Skills, const FData& Data, FMinute Minute, FPractices& Out)
	{
		for (const FSource& Row : Data.Sources)
		{
			switch (Row.Kind)
			{
			case EXpKind::Event: PracticeEvent(Skills, Data, Row.Source.c_str(), Minute, Out); break;
			case EXpKind::Recipe: PracticeRecipe(Skills, Data, Row.Source.c_str(), 12.f, Minute, Out); break;
			case EXpKind::Study: Study(Skills, Data, Row.Source.c_str(), 3.f, Row.bInside, Minute, Out); break;
			case EXpKind::Lesson: TakeLesson(Skills, Data, Row.Source.c_str(), Minute, Out); break;
			case EXpKind::Teach: Teach(Skills, Data, Row.Source.c_str(), ESkill::PostHarvest, Minute, Out); break;
			case EXpKind::Count: break;
			}
		}
		ServeSentence(Skills, Data, "PrisonLibrary", 1.f, false, Minute, Out);
	}
}

// ---------------------------------------------------------------------------
// The tables

SIM_TEST("skills: every row of the skill tables loads for every preset, with no spelling mistakes or broken links")
{
	for (const char* Row : { "VersionOne", "Demo", "Standard", "Arcade", "Hardcore" })
	{
		const SimTest::FSkillDataLoad Loaded = LoadFull(Row);
		for (const std::string& Problem : Loaded.Problems)
		{
			EXPECT_TRUE(false, std::string(Row) + ": " + Problem);
		}
	}
	for (const char* Preset : { "VersionOne", "FullDemo" })
	{
		for (const std::string& Problem : SimTest::LoadSkillDataForPreset(DataFolder(), Preset).Problems)
		{
			EXPECT_TRUE(false, std::string(Preset) + ": " + Problem);
		}
	}
	std::vector<std::string> Problems;
	SimTest::LoadCarryover(DataFolder(), Problems);
	for (const std::string& Problem : Problems)
	{
		EXPECT_TRUE(false, Problem);
	}
}

SIM_TEST("skills: a demo loads rows by its version and the full game by its release")
{
	FContent Demo;
	Demo.DemoVersion = 4;
	EXPECT_TRUE(IsInBuild(Demo, 1, ERelease::Stage1), "version 4 keeps version 1's rows");
	EXPECT_TRUE(IsInBuild(Demo, 4, ERelease::Stage3), "version 4 loads its own rows, whatever stage they fold into");
	EXPECT_TRUE(!IsInBuild(Demo, 5, ERelease::Stage1), "a later version's row waits");
	EXPECT_TRUE(!IsInBuild(Demo, 0, ERelease::Stage1), "version 0 is never in the demo");

	FContent Game;
	Game.Release = ERelease::Stage3;
	EXPECT_TRUE(IsInBuild(Game, 0, ERelease::Stage3) && IsInBuild(Game, 0, ERelease::Stage1), "stage 3 loads its rows and earlier ones");
	EXPECT_TRUE(!IsInBuild(Game, 1, ERelease::Update1), "a later release's row waits");

	int DemoSkills = 0;
	for (const bool bActive : DemoFour().bSkillActive)
	{
		DemoSkills += bActive ? 1 : 0;
	}
	EXPECT_TRUE(DemoSkills == 3, "demo version 4 has Post-harvest, Engineering and Horticulture, not " + std::to_string(DemoSkills) + " skills");
}

SIM_TEST("skills: the data check catches a repeated row, too many sources and a missing milestone the code reads")
{
	EXPECT_TRUE(ValidateData(Standard()).empty(), "the real tables are fine");
	FData Twice = Standard();
	Twice.Sources.push_back(Twice.Sources.front());
	EXPECT_TRUE(!ValidateData(Twice).empty(), "the same DT_SkillXp row twice is caught: a save couldn't tell them apart");
	FData Long = Standard();
	while (static_cast<int>(Long.Sources.size()) <= MaxSources)
	{
		FSource Extra = Long.Sources.front();
		Extra.Name = "Extra_" + std::to_string(Long.Sources.size());
		Long.Sources.push_back(Extra);
	}
	EXPECT_TRUE(!ValidateData(Long).empty(), "more sources than the counts have room for is caught");
	FData Renamed = Standard();
	for (FMilestone& Row : Renamed.Milestones)
	{
		Row.Name = Row.Name == MilestoneRow::ThirstWarning ? "Hort_Renamed" : Row.Name;
	}
	EXPECT_TRUE(!ValidateData(Renamed).empty(), "a renamed milestone the code reads is caught");
	FData High = Standard();
	High.Milestones.front().Level = 11;
	EXPECT_TRUE(!ValidateData(High).empty(), "a milestone above the top level is caught");
	FData Broken = Standard();
	Broken.Sources.front().Xp = std::numeric_limits<float>::quiet_NaN();
	EXPECT_TRUE(!ValidateData(Broken).empty(), "practice that isn't a number is caught");
}

// ---------------------------------------------------------------------------
// Switched off

SIM_TEST("skills: before demo version 4 every demo preset has skills switched off")
{
	std::vector<std::string> Problems;
	const SimTest::FTableReader Game = SimTest::OpenTable(DataFolder(), "Core/DT_GameRules.csv", Problems);
	int Presets = 0;
	for (const std::vector<std::string>& Row : Game.Table.Rows)
	{
		const SimTest::FSkillDataLoad Loaded = SimTest::LoadSkillDataForPreset(DataFolder(), Row[0]);
		const bool bShouldBeOn = Loaded.DemoVersion == 0 || Loaded.DemoVersion >= 4;
		EXPECT_TRUE(IsOn(Loaded.Data) == bShouldBeOn, Row[0] + " plays demo version " + std::to_string(Loaded.DemoVersion)
			+ ", so skills should be " + (bShouldBeOn ? "on" : "off"));
		++Presets;
	}
	EXPECT_TRUE(Presets >= 2, "DT_GameRules has the VersionOne and FullDemo presets");
}

SIM_TEST("skills: switched off, a year of doing everything in demo versions 1, 2 and 3 changes nothing and gives nothing")
{
	for (int Version = 1; Version <= 3; ++Version)
	{
		FContent Content;
		Content.DemoVersion = Version;
		const FData Off = SimTest::LoadSkillData(DataFolder(), "VersionOne", Content).Data;
		FSkills Skills;
		FPractices Out;
		for (int Day = 1; Day <= 365; ++Day)
		{
			DoEverything(Skills, Off, At(Day), Out);
			AdvanceTo(Skills, Off, At(Day, 23));
		}
		EXPECT_TRUE(Out.empty(), "nothing gives practice");
		EXPECT_TRUE(Same(Skills, FSkills()), "the skills are untouched, down to the last bit");
		EXPECT_TRUE(IsUnskilled(PerksOf(Skills, Off)), "the player's numbers are an unskilled player's");
	}
}

SIM_TEST("skills: switched off, even a master's skills from another build count for nothing")
{
	FSkills Master;
	for (FSkillState& Skill : Master.Skills)
	{
		Skill.Xp = 1e6f;
	}
	const FSkills Before = Master;
	EXPECT_TRUE(LevelOf(Master, VersionOne(), ESkill::PostHarvest) == 0, "every level reads 0");
	EXPECT_TRUE(IsUnskilled(PerksOf(Master, VersionOne())), "no perk applies");
	EXPECT_TRUE(!HasReached(Master, VersionOne(), "PH_Edges"), "no milestone counts");
	EXPECT_TRUE(!RouteOpen(Master, VersionOne(), "Mylar_SelfTaught"), "no route opens");
	EXPECT_TRUE(!CanTeach(Master, VersionOne(), ESkill::PostHarvest), "there's nothing to teach");
	const CraftSim::FCrafter Crafter = CrafterFor(Master, VersionOne());
	for (const float Practice : Crafter.SkillXp)
	{
		EXPECT_TRUE(Practice == 0.f, "the crafting model gets an unskilled crafter");
	}
	EXPECT_TRUE(Same(Master, Before), "and the skills themselves are kept as they were");
}

// ---------------------------------------------------------------------------
// Practice

SIM_TEST("skills: the curve is the one the crafting model uses, level for level")
{
	const CraftSim::FRules Craft = Crafts().RulesFor("Standard", "Standard");
	for (int Level = 0; Level <= 10; ++Level)
	{
		EXPECT_TRUE(XpForLevel(Standard().Rules, Level) == CraftSim::XpForLevel(Craft, Level), "practice for level " + std::to_string(Level));
		EXPECT_TRUE(LevelOf(AtLevel(Standard(), ESkill::Legal, Level), Standard(), ESkill::Legal) == Level, "having it is being level " + std::to_string(Level));
	}
	FSkills Almost = AtLevel(Standard(), ESkill::Legal, 5);
	State(Almost, ESkill::Legal).Xp -= 0.01f;
	EXPECT_TRUE(LevelOf(Almost, Standard(), ESkill::Legal) == 4, "a hair short is still the level below");
}

SIM_TEST("skills: an event gives its row's practice to its skill, and nothing else moves")
{
	FSkills Skills;
	FPractices Out;
	PracticeEvent(Skills, Standard(), GameEvent::PlantWatered, At(1), Out);
	const float Expected = Source(Standard(), "Hort_Water").Xp * Standard().Rules.SkillXpScale;
	EXPECT_TRUE(Out.size() == 1 && Out[0].Skill == ESkill::Horticulture && Out[0].Xp == Expected, "watering is Horticulture practice");
	for (int Skill = 0; Skill < SkillCount; ++Skill)
	{
		const float Want = Skill == static_cast<int>(ESkill::Horticulture) ? Expected : 0.f;
		EXPECT_TRUE(Skills.Skills[Skill].Xp == Want, std::string(SkillNames[Skill]) + "'s practice");
	}
	PracticeEvent(Skills, Standard(), "Grow.Plant.Admired", At(1), Out);
	EXPECT_TRUE(Out.size() == 1, "an event no row names gives nothing");
}

SIM_TEST("skills: a source in no build row, or of another kind, gives nothing")
{
	FSkills Skills;
	FPractices Out;
	PracticeEvent(Skills, DemoFour(), GameEvent::SaleCompleted, At(1), Out);
	EXPECT_TRUE(Out.empty(), "Charm isn't in demo version 4, so a sale teaches nothing there");
	PracticeEvent(Skills, Standard(), "GardenClerk", At(1), Out);
	PracticeEvent(Skills, Standard(), "Trim_Hand", At(1), Out);
	Study(Skills, Standard(), "Grow.Plant.Watered", 5.f, false, At(1), Out);
	EXPECT_TRUE(Out.empty(), "a teacher, a recipe or an event only counts through its own call");
	EXPECT_TRUE(!TakeLesson(Skills, DemoFour(), "Electrician", At(1), Out), "a teacher who isn't in the build has no lesson to sell");
	EXPECT_TRUE(!TakeLesson(Skills, Standard(), "Nobody", At(1), Out), "neither has nobody");
}

SIM_TEST("skills: repeats in one day count less, and the next morning they count in full again")
{
	const FRules& Rules = Standard().Rules;
	const float Full = Source(Standard(), "Charm_Sale").Xp;
	const int FullTimes = static_cast<int>(Rules.RepeatsBeforeFalloff);
	FSkills Skills;
	std::vector<float> Gains;
	for (int Time = 0; Time < FullTimes + 3; ++Time)
	{
		FPractices Out;
		PracticeEvent(Skills, Standard(), GameEvent::SaleCompleted, At(2, 8 + Time), Out);
		Gains.push_back(Out.empty() ? 0.f : Out[0].Xp);
	}
	for (int Time = 0; Time < FullTimes; ++Time)
	{
		EXPECT_NEAR(Gains[static_cast<size_t>(Time)], Full, 1e-4, "sale " + std::to_string(Time + 1) + " gives full practice");
	}
	EXPECT_NEAR(Gains[static_cast<size_t>(FullTimes)], Full * Rules.RepeatFalloff, 1e-4, "the next is worth one falloff");
	EXPECT_NEAR(Gains[static_cast<size_t>(FullTimes + 2)], Full * std::pow(Rules.RepeatFalloff, 3.f), 1e-4, "the third repeat three");

	FPractices Other;
	PracticeEvent(Skills, Standard(), "Neighbor.Talked", At(2, 20), Other);
	EXPECT_TRUE(Other.size() == 1 && std::fabs(Other[0].Xp - Source(Standard(), "Charm_Neighbor").Xp) < 1e-4f, "other work the same day still counts in full");

	FPractices Next;
	PracticeEvent(Skills, Standard(), GameEvent::SaleCompleted, At(3, 0), Next);
	EXPECT_TRUE(Next.size() == 1 && std::fabs(Next[0].Xp - Full) < 1e-4f, "a new day starts the count again");
}

SIM_TEST("skills: practice above the self-taught cap counts at a share, and a lesson lifts the cap one level")
{
	const FData& Data = Standard();
	const int Cap = static_cast<int>(Data.Rules.SelfTaughtCap);
	const float Full = Source(Data, "Hort_Harvest").Xp;

	FSkills Alone = AtLevel(Data, ESkill::Horticulture, Cap);
	EXPECT_TRUE(FullPaceCap(Alone, Data, ESkill::Horticulture) == Cap, "self-taught, the cap is the rules'");
	FPractices Out;
	PracticeEvent(Alone, Data, GameEvent::PlantHarvested, At(1), Out);
	EXPECT_TRUE(Out.size() == 1, "work above the cap is still practice");
	EXPECT_NEAR(Out.empty() ? 0.f : Out[0].Xp, Full * Data.Rules.AboveCapShare, 1e-2, "at the cap a harvest gives a share");

	// Half of this harvest lands below the cap and half above.
	FSkills Straddle = AtLevel(Data, ESkill::Horticulture, Cap);
	State(Straddle, ESkill::Horticulture).Xp -= 0.5f * Full;
	Out.clear();
	PracticeEvent(Straddle, Data, GameEvent::PlantHarvested, At(1), Out);
	EXPECT_NEAR(Out.empty() ? 0.f : Out[0].Xp, 0.5f * Full + 0.5f * Full * Data.Rules.AboveCapShare, 1e-2, "crossing the cap splits the practice");

	FSkills Taught = AtLevel(Data, ESkill::Horticulture, Cap);
	Out.clear();
	EXPECT_TRUE(TakeLesson(Taught, Data, "GardenClerk", At(1), Out), "the garden clerk teaches Horticulture");
	EXPECT_TRUE(FullPaceCap(Taught, Data, ESkill::Horticulture) == Cap + static_cast<int>(Data.Rules.LessonCapRaise), "one lesson, one level");
	EXPECT_NEAR(Out.empty() ? 0.f : Out[0].Xp, Source(Data, "Hort_Lesson").Xp, 1e-2, "the lesson itself counts in full, because the cap lifts first");
	EXPECT_TRUE(FullPaceCap(Taught, Data, ESkill::Charm) == Cap, "a lesson lifts only the skill it teaches");
	for (int Lesson = 0; Lesson < 20; ++Lesson)
	{
		TakeLesson(Taught, Data, "GardenClerk", At(1), Out);
	}
	EXPECT_TRUE(FullPaceCap(Taught, Data, ESkill::Horticulture) == static_cast<int>(Data.Rules.MaxSkillLevel), "no lesson lifts it past the top level");
}

SIM_TEST("skills: every skill has a teacher, so no player is stuck at the self-taught cap for good")
{
	for (int Index = 0; Index < SkillCount; ++Index)
	{
		const ESkill Skill = static_cast<ESkill>(Index);
		FSkills Skills;
		FPractices Out;
		for (const FSource& Row : Standard().Sources)
		{
			if (Row.Kind == EXpKind::Lesson && Row.Skill == Skill)
			{
				EXPECT_TRUE(TakeLesson(Skills, Standard(), Row.Source.c_str(), At(1), Out), Row.Source + " gives a lesson");
			}
		}
		EXPECT_TRUE(FullPaceCap(Skills, Standard(), Skill) > static_cast<int>(Standard().Rules.SelfTaughtCap),
			std::string(SkillNames[Index]) + " has a teacher in DT_SkillXp");
	}
}

SIM_TEST("skills: practice stops at the top level")
{
	const int Top = static_cast<int>(Standard().Rules.MaxSkillLevel);
	FSkills Skills = AtLevel(Standard(), ESkill::Charm, Top);
	const float Before = Xp(Skills, ESkill::Charm);
	FPractices Out;
	PracticeEvent(Skills, Standard(), GameEvent::SaleCompleted, At(1), Out);
	EXPECT_TRUE(Xp(Skills, ESkill::Charm) == Before && LevelOf(Skills, Standard(), ESkill::Charm) == Top, "a master stays a master, and no practice piles up past it");
	EXPECT_TRUE(Out.empty(), "nothing gained, nothing reported");
	const FProgress Progress = ProgressOf(Skills, Standard(), ESkill::Charm);
	EXPECT_TRUE(Progress.Level == Top && Progress.Needs == 0.f, "the ledger shows no next level");
}

SIM_TEST("skills: progress tells the ledger how far the next level is")
{
	FSkills Skills = AtLevel(Standard(), ESkill::Driving, 2);
	State(Skills, ESkill::Driving).Xp += 30.f;
	const FProgress Progress = ProgressOf(Skills, Standard(), ESkill::Driving);
	EXPECT_TRUE(Progress.Level == 2, "still level 2");
	EXPECT_NEAR(Progress.Into, 30.f, 1e-3, "practice into the level");
	EXPECT_NEAR(Progress.Needs, XpForLevel(Standard().Rules, 3) - XpForLevel(Standard().Rules, 2), 1e-3, "what the level takes");
}

SIM_TEST("skills: study counts by the hour, never fades with repeats, and prison places only count inside")
{
	FSkills Skills;
	FPractices Out;
	const float PerHour = Source(Standard(), "Hort_Book").Xp;
	for (int Hour = 0; Hour < 10; ++Hour)
	{
		Study(Skills, Standard(), "Book_GrowGuide", 1.f, false, At(1, 8 + Hour), Out);
	}
	EXPECT_NEAR(Xp(Skills, ESkill::Horticulture), 10.f * PerHour, 1e-3, "ten hours with the grow guide");
	Study(Skills, Standard(), "Book_GrowGuide", 0.5f, false, At(1, 20), Out);
	EXPECT_NEAR(Xp(Skills, ESkill::Horticulture), 10.5f * PerHour, 1e-3, "half an hour is half as much");
	Out.clear();
	Study(Skills, Standard(), "PrisonLibrary", 3.f, false, At(1, 21), Out);
	EXPECT_TRUE(Out.empty(), "nobody studies in the prison library from outside");
	Study(Skills, Standard(), "PrisonYard", 2.f, true, At(1, 22), Out);
	EXPECT_TRUE(Out.size() == 2, "the yard is practice in Street smarts and Intimidation");
	const FSkills Before = Skills;
	Study(Skills, Standard(), "PrisonYard", -2.f, true, At(1, 22), Out);
	Study(Skills, Standard(), "PrisonYard", std::numeric_limits<float>::quiet_NaN(), true, At(1, 22), Out);
	EXPECT_TRUE(Same(Skills, Before), "hours below zero, or that aren't a number, change nothing");
}

SIM_TEST("skills: teaching needs level 8, and gives practice in what you teach")
{
	const int Needs = Milestone(Standard(), "PH_Teach").Level;
	FSkills Low = AtLevel(Standard(), ESkill::PostHarvest, Needs - 1);
	FPractices Out;
	EXPECT_TRUE(!CanTeach(Low, Standard(), ESkill::PostHarvest), "a level short can't teach");
	EXPECT_TRUE(!Teach(Low, Standard(), "Crew.Lesson.Given", ESkill::PostHarvest, At(1), Out) && Out.empty(), "and trying gives nothing");
	FSkills High = AtLevel(Standard(), ESkill::PostHarvest, Needs);
	EXPECT_TRUE(Teach(High, Standard(), "Crew.Lesson.Given", ESkill::PostHarvest, At(1), Out), "level 8 can");
	EXPECT_TRUE(Out.size() == 1 && Out[0].Skill == ESkill::PostHarvest && Out[0].Xp > 0.f, "and learns by it");
	EXPECT_TRUE(!Teach(High, Standard(), "Crew.Lesson.Given", ESkill::Charm, At(1), Out), "but only in that skill");
}

SIM_TEST("skills: rust (Hardcore) takes progress into the level after 14 idle days, never the level, however the days pass")
{
	const FData& Data = Hardcore();
	const int Grace = static_cast<int>(Data.Rules.RustAfterDays);
	EXPECT_TRUE(Grace > 0, "Hardcore skills rust");
	FSkills Start = AtLevel(Data, ESkill::Charm, 3);
	State(Start, ESkill::Charm).Xp += 50.f;
	const float Fresh = Xp(Start, ESkill::Charm);

	FSkills Idle = Start;
	AdvanceTo(Idle, Data, At(1 + Grace));
	EXPECT_TRUE(Xp(Idle, ESkill::Charm) == Fresh, "14 days off cost nothing");
	AdvanceTo(Idle, Data, At(2 + Grace));
	EXPECT_NEAR(ProgressOf(Idle, Data, ESkill::Charm).Into, 50.f * (1.f - Data.Rules.RustPercentPerDay / 100.f), 1e-2, "then a little goes each day");

	FSkills ByDay = Start;
	for (int Day = 1; Day <= 200; ++Day)
	{
		for (int Hour = 0; Hour < 24; ++Hour)
		{
			AdvanceTo(ByDay, Data, At(Day, Hour));
		}
	}
	FSkills InOneJump = Start;
	AdvanceTo(InOneJump, Data, At(200, 23));
	EXPECT_TRUE(Same(ByDay, InOneJump), "ticking every hour and jumping 200 days end the same, down to the last bit");
	EXPECT_LT(Xp(ByDay, ESkill::Charm), Fresh, "it did rust");
	EXPECT_TRUE(LevelOf(ByDay, Data, ESkill::Charm) == 3, "and it is still level 3");
	AdvanceTo(InOneJump, Data, At(2000000000));
	EXPECT_TRUE(LevelOf(InOneJump, Data, ESkill::Charm) == 3, "a million-year nap still leaves level 3");

	FSkills Gentle = AtLevel(Standard(), ESkill::Charm, 3);
	State(Gentle, ESkill::Charm).Xp += 50.f;
	const float Kept = Xp(Gentle, ESkill::Charm);
	AdvanceTo(Gentle, Standard(), At(1000));
	EXPECT_TRUE(Xp(Gentle, ESkill::Charm) == Kept, "outside Hardcore nothing rusts");
}

SIM_TEST("skills: a clock that runs backwards or off the end can't break the counts")
{
	FSkills Skills;
	FPractices Out;
	for (int Time = 0; Time < 8; ++Time)
	{
		PracticeEvent(Skills, Standard(), GameEvent::SaleCompleted, At(5), Out);
	}
	const FSkills Before = Skills;
	AdvanceTo(Skills, Standard(), At(3));
	AdvanceTo(Skills, Standard(), -100000);
	EXPECT_TRUE(Same(Skills, Before), "an earlier time changes nothing, so it can't reset today's repeats");
	AdvanceTo(Skills, Standard(), std::numeric_limits<FMinute>::max());
	EXPECT_TRUE(Skills.Day > 5, "the end of time is only a very late day");
}

SIM_TEST("skills: a year inside gives what the progression design says, and skipping the sentence keeps half")
{
	const FData& Data = Standard();
	const float Year = Data.Rules.InsideDaysPerYear * Source(Data, "Legal_Library").TypicalPerDay * Source(Data, "Legal_Library").Xp;
	FSkills Served;
	FPractices Out;
	ServeSentence(Served, Data, "PrisonLibrary", 1.f, false, At(400), Out);
	EXPECT_NEAR(Xp(Served, ESkill::Legal), Year, 1e-1, "a year in the library");
	EXPECT_TRUE(LevelOf(Served, Data, ESkill::Legal) == 5, "takes Legal knowledge from 0 to 5");
	EXPECT_TRUE(Out.size() == 1 && Out[0].LevelBefore == 0 && Out[0].LevelAfter == 5, "and says so");

	FSkills Skipped;
	ServeSentence(Skipped, Data, "PrisonLibrary", 1.f, true, At(400), Out);
	EXPECT_NEAR(Xp(Skipped, ESkill::Legal), Year * Data.Rules.SkippedSentenceShare, 1e-1, "skipped, it keeps the rules' share");

	FSkills Yard;
	ServeSentence(Yard, Data, "PrisonYard", 2.f, false, At(400), Out);
	EXPECT_TRUE(Xp(Yard, ESkill::StreetSmarts) > 0.f && Xp(Yard, ESkill::Intimidation) > 0.f, "the yard trains both its skills");

	const FSkills Before = Yard;
	ServeSentence(Yard, Data, "Book_GrowGuide", 2.f, false, At(400), Out);
	ServeSentence(Yard, Data, "PrisonYard", std::numeric_limits<float>::quiet_NaN(), false, At(400), Out);
	EXPECT_TRUE(Same(Yard, Before), "a book at home isn't a prison routine, and a sentence that isn't a number is no sentence");
}

SIM_TEST("skills: on Hardcore, the skill you practice inside doesn't rust while you serve, and the others do")
{
	const FData& Data = Hardcore();
	FSkills Skills = AtLevel(Data, ESkill::Horticulture, 3);
	State(Skills, ESkill::Horticulture).Xp += 40.f;
	State(Skills, ESkill::Charm).Xp = XpForLevel(Data.Rules, 3) + 40.f;
	State(Skills, ESkill::Charm).LastPracticeDay = 1;
	const float Before = Xp(Skills, ESkill::Horticulture);
	const float Year = Data.Rules.SkillXpScale * Data.Rules.InsideDaysPerYear * Source(Data, "Hort_Garden").TypicalPerDay * Source(Data, "Hort_Garden").Xp;
	FPractices Out;
	ServeSentence(Skills, Data, "PrisonGarden", 1.f, false, At(366), Out);
	EXPECT_NEAR(Xp(Skills, ESkill::Horticulture), Before + Year, 1e-1, "a year in the garden only adds");
	EXPECT_LT(ProgressOf(Skills, Data, ESkill::Charm).Into, 1.f, "nobody haggled inside, so Charm rusted");
}

SIM_TEST("skills: on Hardcore, using a skill keeps it from rusting: the idle days count from the last time you did it")
{
	const FData& Data = Hardcore();
	const int Grace = static_cast<int>(Data.Rules.RustAfterDays);
	FSkills Skills = AtLevel(Data, ESkill::Charm, 3);
	State(Skills, ESkill::Charm).Xp += 50.f;
	FPractices Out;
	PracticeEvent(Skills, Data, GameEvent::SaleCompleted, At(Grace), Out);
	const float Used = Xp(Skills, ESkill::Charm);
	AdvanceTo(Skills, Data, At(2 * Grace));
	EXPECT_TRUE(Xp(Skills, ESkill::Charm) == Used, "a sale on day " + std::to_string(Grace) + " starts the idle days again");
	AdvanceTo(Skills, Data, At(2 * Grace + 1));
	EXPECT_LT(Xp(Skills, ESkill::Charm), Used, "and they run out from there");
}

SIM_TEST("skills: faster or slower practice changes study, lessons and teaching too, and teaching all day fades like other work")
{
	FContent Content;
	Content.Release = ERelease::Later;
	const FData Arcade = SimTest::LoadSkillData(DataFolder(), "Arcade", Content).Data;
	for (const FData* Data : { &Arcade, &Hardcore() })
	{
		const float Scale = Data->Rules.SkillXpScale;
		EXPECT_TRUE(Scale != 1.f, "this preset's pace isn't the usual one");
		FSkills Skills;
		FPractices Out;
		Study(Skills, *Data, "Book_GrowGuide", 2.f, false, At(1), Out);
		EXPECT_NEAR(Out.back().Xp, 2.f * Source(*Data, "Hort_Book").Xp * Scale, 1e-3, "two hours of study");
		TakeLesson(Skills, *Data, "GardenClerk", At(1), Out);
		EXPECT_NEAR(Out.back().Xp, Source(*Data, "Hort_Lesson").Xp * Scale, 1e-3, "a lesson");

		// Taught twice, so level 8 is still below the cap and counts in full.
		const int Needs = Milestone(*Data, "PH_Teach").Level;
		FSkills Teacher = AtLevel(*Data, ESkill::PostHarvest, Needs);
		State(Teacher, ESkill::PostHarvest).Lessons = 2;
		const int FullTimes = static_cast<int>(Data->Rules.RepeatsBeforeFalloff);
		Out.clear();
		for (int Time = 0; Time <= FullTimes; ++Time)
		{
			Teach(Teacher, *Data, "Crew.Lesson.Given", ESkill::PostHarvest, At(1), Out);
		}
		const float Full = Source(*Data, "Teach_Crew").Xp * Scale;
		EXPECT_NEAR(Out.front().Xp, Full, 1e-2, "teaching the crew");
		EXPECT_NEAR(Out.back().Xp, Full * Data->Rules.RepeatFalloff, 1e-2, "once more than the day's full count is worth less");
		EXPECT_TRUE(Out.front().LevelBefore == Needs && Out.front().LevelAfter == Needs, "and it says which level the teacher is");
	}
}

// ---------------------------------------------------------------------------
// The pace

namespace
{
	// Practice a day of this skill's work is worth, worked out as Tools/pacing.py does it.
	double PracticePerDay(const FData& Data, ESkill Skill)
	{
		double Total = 0.0;
		const int Full = static_cast<int>(Data.Rules.RepeatsBeforeFalloff);
		for (const FSource& Row : Data.Sources)
		{
			if (Row.bAnySkill || Row.Skill != Skill || Row.bInside || Row.Kind == EXpKind::Lesson)
			{
				continue;
			}
			double Xp = static_cast<double>(Row.Xp);
			double Times = static_cast<double>(Row.TypicalPerDay);
			if (Row.Kind == EXpKind::Recipe)
			{
				Xp = static_cast<double>(Crafts().Recipe(Row.Source).Xp);
			}
			if (Row.Kind != EXpKind::Study && Times > Full)
			{
				double Counted = Full;
				double Worth = 1.0;
				for (double Extra = Times - Full; Extra > 0.0; Extra -= 1.0)
				{
					Worth *= static_cast<double>(Data.Rules.RepeatFalloff);
					Counted += Worth * std::min(1.0, Extra);
				}
				Times = Counted;
			}
			Total += Xp * Times;
		}
		return Total * static_cast<double>(Data.Rules.SkillXpScale);
	}

	// Days of that work to reach a level alone, or with a lesson whenever the cap is reached.
	double ExpectedDays(const FData& Data, ESkill Skill, int Level, bool bTaught)
	{
		const double PerDay = PracticePerDay(Data, Skill);
		const int Cap = static_cast<int>(Data.Rules.SelfTaughtCap);
		const double Needs = static_cast<double>(XpForLevel(Data.Rules, Level));
		if (bTaught || Level <= Cap)
		{
			return Needs / PerDay;
		}
		const double Below = static_cast<double>(XpForLevel(Data.Rules, Cap));
		return Below / PerDay + (Needs - Below) / (PerDay * static_cast<double>(Data.Rules.AboveCapShare));
	}

	// Plays that work day by day through the model until the level is reached.
	int DaysPlayed(const FData& Data, ESkill Skill, int Level, bool bTaught)
	{
		FSkills Skills;
		FPractices Out;
		std::vector<double> Owed(Data.Sources.size(), 0.5); // half way to due, so weekly work comes on time and not always late
		const char* Teacher = nullptr;
		for (const FSource& Row : Data.Sources)
		{
			if (Row.Kind == EXpKind::Lesson && Row.Skill == Skill)
			{
				Teacher = Row.Source.c_str();
			}
		}
		for (int Day = 1; Day <= 20000; ++Day)
		{
			for (size_t Index = 0; Index < Data.Sources.size(); ++Index)
			{
				const FSource& Row = Data.Sources[Index];
				if (Row.bAnySkill || Row.Skill != Skill || Row.bInside || Row.Kind == EXpKind::Lesson)
				{
					continue;
				}
				Owed[Index] += static_cast<double>(Row.TypicalPerDay);
				while (Owed[Index] >= 1.0)
				{
					Owed[Index] -= 1.0;
					if (Row.Kind == EXpKind::Event)
					{
						PracticeEvent(Skills, Data, Row.Source.c_str(), At(Day), Out);
					}
					else if (Row.Kind == EXpKind::Study)
					{
						Study(Skills, Data, Row.Source.c_str(), 1.f, false, At(Day), Out);
					}
					else
					{
						const CraftSim::FRecipe& Recipe = Crafts().Recipe(Row.Source);
						PracticeRecipe(Skills, Data, Row.Source.c_str(), Recipe.Xp * Data.Rules.SkillXpScale, At(Day), Out);
					}
				}
			}
			while (bTaught && Teacher != nullptr && LevelOf(Skills, Data, Skill) >= FullPaceCap(Skills, Data, Skill)
				&& FullPaceCap(Skills, Data, Skill) < static_cast<int>(Data.Rules.MaxSkillLevel)
				&& TakeLesson(Skills, Data, Teacher, At(Day), Out))
			{
			}
			if (LevelOf(Skills, Data, Skill) >= Level)
			{
				return Day;
			}
		}
		return -1;
	}
}

SIM_TEST("skills: played day by day, every skill reaches levels 2, 5, 7 and 10 within a quarter of the pacing tool's time, alone and taught")
{
	const FData& Data = Standard();
	for (int Index = 0; Index < SkillCount; ++Index)
	{
		const ESkill Skill = static_cast<ESkill>(Index);
		if (PracticePerDay(Data, Skill) <= 0.0)
		{
			EXPECT_TRUE(Skill == ESkill::Chemistry, std::string(SkillNames[Index]) + " has no practice outside lessons");
			continue;
		}
		for (const int Level : { 2, 5, 7, 10 })
		{
			for (const bool bTaught : { false, true })
			{
				const double Expected = ExpectedDays(Data, Skill, Level, bTaught);
				const int Played = DaysPlayed(Data, Skill, Level, bTaught);
				EXPECT_NEAR(Played, Expected, 0.25 * Expected + 1.0, std::string(SkillNames[Index]) + " level " + std::to_string(Level)
					+ (bTaught ? " taught" : " alone") + ", in-game days");
			}
		}
	}
}

// ---------------------------------------------------------------------------
// What levels give

SIM_TEST("skills: a level's milestones are told once, in order, with the line the player reads")
{
	FPractice Jump;
	Jump.Skill = ESkill::Horticulture;
	Jump.LevelBefore = 1;
	Jump.LevelAfter = 6;
	const std::vector<const FMilestone*> Reached = MilestonesReached(Standard(), Jump);
	EXPECT_TRUE(Reached.size() == 3, "levels 2, 4 and 6 of Horticulture each say something");
	for (size_t Index = 1; Index < Reached.size(); ++Index)
	{
		EXPECT_TRUE(Reached[Index - 1]->Level <= Reached[Index]->Level, "lowest level first");
	}
	EXPECT_TRUE(!Reached.empty() && Reached[0]->Name == MilestoneRow::ThirstWarning && !Reached[0]->PlayerText.empty(), "the thirst warning comes first");
	Jump.LevelBefore = 6;
	EXPECT_TRUE(MilestonesReached(Standard(), Jump).empty(), "no new level, nothing to say");
	Jump.LevelBefore = 0;
	Jump.LevelAfter = 10;
	EXPECT_TRUE(MilestonesReached(DemoFour(), Jump).size() == 2, "a demo only promises what it has");
}

SIM_TEST("skills: the order of the rows in the milestone table changes nothing the player gets or reads")
{
	FData Shuffled = Standard();
	std::reverse(Shuffled.Milestones.begin(), Shuffled.Milestones.end());
	const auto At = [&Shuffled](ESkill Skill, int Level) { return PerksOf(AtLevel(Shuffled, Skill, Level), Shuffled); };
	EXPECT_TRUE(At(ESkill::Horticulture, 10).HarvestGuessError == Milestone(Standard(), "Hort_Master").Amount, "a master's guess stays the close one");
	EXPECT_TRUE(At(ESkill::Charm, 10).BetterPriceShare == Milestone(Standard(), "Charm_Master").Amount, "and so does a master's price");
	FPractice Jump;
	Jump.Skill = ESkill::Horticulture;
	Jump.LevelAfter = 10;
	const std::vector<const FMilestone*> Reached = MilestonesReached(Shuffled, Jump);
	EXPECT_TRUE(Reached.size() >= 4, "Horticulture has a milestone at several levels");
	for (size_t Index = 1; Index < Reached.size(); ++Index)
	{
		EXPECT_TRUE(Reached[Index - 1]->Level <= Reached[Index]->Level, "lowest level first, whatever the table's order");
	}
}

SIM_TEST("skills: milestones, routes and teaching open at their level and not before")
{
	const FMilestone& Edges = Milestone(Standard(), "PH_Edges");
	EXPECT_TRUE(!HasReached(AtLevel(Standard(), ESkill::PostHarvest, Edges.Level - 1), Standard(), "PH_Edges"), "a level short");
	EXPECT_TRUE(HasReached(AtLevel(Standard(), ESkill::PostHarvest, Edges.Level), Standard(), "PH_Edges"), "at the level");
	EXPECT_TRUE(!HasReached(AtLevel(Standard(), ESkill::Charm, 10), Standard(), "PH_Edges"), "another skill doesn't count");
	EXPECT_TRUE(!HasReached(AtLevel(Standard(), ESkill::Charm, 10), Standard(), "Nothing"), "a row that isn't there is never reached");

	const FMilestone& Mylar = Milestone(Standard(), "PH_Mylar");
	EXPECT_TRUE(!RouteOpen(AtLevel(Standard(), ESkill::PostHarvest, Mylar.Level - 1), Standard(), "Mylar_SelfTaught"), "smell-proof bags take practice");
	EXPECT_TRUE(RouteOpen(AtLevel(Standard(), ESkill::PostHarvest, Mylar.Level), Standard(), "Mylar_SelfTaught"), "and then open");
	EXPECT_TRUE(!RouteOpen(AtLevel(Standard(), ESkill::PostHarvest, 10), Standard(), "RevealEdgesLevel"), "a readout's target isn't a route");
	EXPECT_TRUE(!RouteOpen(AtLevel(DemoFour(), ESkill::PostHarvest, 10), DemoFour(), "Mylar_SelfTaught"), "in the demo the Plumber is the only way");
}

SIM_TEST("skills: perks follow the milestone table, and a higher level's row replaces the lower one's")
{
	const FData& Data = Standard();
	EXPECT_TRUE(IsUnskilled(PerksOf(FSkills(), Data)), "a new player has none");
	const auto At = [&Data](ESkill Skill, int Level) { return PerksOf(AtLevel(Data, Skill, Level), Data); };

	EXPECT_TRUE(At(ESkill::Horticulture, 2).ThirstWarningHours == Milestone(Data, "Hort_Thirst").Amount, "level 2 sees thirst coming");
	EXPECT_TRUE(At(ESkill::Horticulture, 6).ThirstWarningHours == Milestone(Data, "Hort_Thirst").Amount, "level 6's burn warning doesn't stretch the thirst warning");
	EXPECT_TRUE(At(ESkill::Horticulture, 6).TroubleWarningHours == Milestone(Data, "Hort_Trouble").Amount, "level 6 sees burn and rot coming");
	EXPECT_TRUE(At(ESkill::Horticulture, 4).HarvestGuessError == Milestone(Data, "Hort_Yield").Amount, "level 4 guesses the harvest");
	EXPECT_TRUE(At(ESkill::Horticulture, 10).HarvestGuessError == Milestone(Data, "Hort_Master").Amount, "level 10 guesses it closely");
	EXPECT_TRUE(At(ESkill::Charm, 2).BetterPriceShare == Milestone(Data, "Charm_Haggle").Amount, "level 2 haggles a little higher");
	EXPECT_TRUE(At(ESkill::Charm, 10).BetterPriceShare == Milestone(Data, "Charm_Master").Amount, "level 10 higher still");
	EXPECT_TRUE(At(ESkill::Charm, 6).ReferralBonus == Milestone(Data, "Charm_Referral").Amount, "level 6 brings more friends");
}

// ---------------------------------------------------------------------------
// Growing

namespace
{
	const PlantSim::FRules& GrowRules()
	{
		return Plants().RulesRow("Demo");
	}

	const PlantSim::FStrain& Strain()
	{
		return Plants().Strain("ShortNotice");
	}

	FLampSetup LampAt(float HeightCm)
	{
		FLampSetup Lamp;
		Lamp.Lamp = { SimTest::FCraftData::Number(Crafts().Equipment, "Lamp_GC75", "LightOutput"),
			SimTest::FCraftData::Number(Crafts().Equipment, "Lamp_GC75", "BestDistanceCm"),
			SimTest::FCraftData::Number(Crafts().Equipment, "Lamp_GC75", "BurnDistanceCm") };
		Lamp.HeightAboveSoilCm = HeightCm;
		Lamp.bOn = true;
		return Lamp;
	}

	std::uint32_t GrowHour(PlantSim::FPlant& Plant, const FLampSetup& Lamp, const PlantSim::FRules& Rules = GrowRules())
	{
		const float Distance = Lamp.HeightAboveSoilCm - PlantSim::HeightCm(Plant, Strain(), Rules);
		return PlantSim::AdvanceGameHour(Plant, Strain(), Rules, PlantSim::LightAtCanopy(Lamp.Lamp, Lamp.bOn, Distance));
	}

	// A plant grown with good care for this many hours.
	PlantSim::FPlant GrownPlant(int Hours)
	{
		PlantSim::FPlant Plant = PlantSim::NewPlant(GrowRules());
		for (int Hour = 0; Hour < Hours; ++Hour)
		{
			if (Plant.Water < GrowRules().WaterComfortMin + 0.1f)
			{
				PlantSim::Water(Plant, GrowRules(), 0.4f);
			}
			if (Plant.Feed < GrowRules().FeedComfortMin + 0.05f)
			{
				PlantSim::Feed(Plant, 0.3f);
			}
			GrowHour(Plant, LampAt(PlantSim::HeightCm(Plant, Strain(), GrowRules()) + 40.f));
		}
		return Plant;
	}

	FPerks Perks(float ThirstHours, float TroubleHours)
	{
		FPerks Out;
		Out.ThirstWarningHours = ThirstHours;
		Out.TroubleWarningHours = TroubleHours;
		return Out;
	}
}

SIM_TEST("skills and growing: a new stage and a plant brought back from thirst are practice; a death isn't")
{
	FSkills Skills;
	FPractices Out;
	PlantSim::FPlant Plant = PlantSim::NewPlant(GrowRules());
	int Stages = 0;
	for (int Hour = 0; Hour < 24 * 30 && Plant.Stage != PlantSim::EStage::Dead; ++Hour)
	{
		const PlantSim::FPlant Before = Plant;
		const std::uint32_t Happened = GrowHour(Plant, LampAt(200.f)); // never watered: it sprouts, wilts and dies
		const size_t Told = Out.size();
		PracticePlantHour(Skills, Standard(), Before, Plant, Happened, GrowRules(), Hour * 60, Out);
		const bool bNewStage = (Happened & PlantSim::Event::StageChanged) != 0 && Plant.Stage != PlantSim::EStage::Dead;
		Stages += bNewStage ? 1 : 0;
		EXPECT_TRUE((Out.size() > Told) == bNewStage, "hour " + std::to_string(Hour) + ": only a new stage teaches");
	}
	EXPECT_TRUE(Plant.Stage == PlantSim::EStage::Dead && Stages >= 1, "the neglected plant got somewhere, then died");

	// Thirsty, then watered in time.
	Plant = GrownPlant(48);
	Plant.Water = 0.5f * GrowRules().WaterWiltPoint + 0.5f * GrowRules().WaterComfortMin;
	const FLampSetup Lamp = LampAt(PlantSim::HeightCm(Plant, Strain(), GrowRules()) + 40.f);
	PlantSim::FPlant Before = Plant;
	std::uint32_t Happened = GrowHour(Plant, Lamp);
	EXPECT_TRUE(IsInTrouble(Plant, GrowRules()), "half way to wilting is trouble");
	Out.clear();
	PracticePlantHour(Skills, Standard(), Before, Plant, Happened & ~PlantSim::Event::StageChanged, GrowRules(), At(40), Out);
	EXPECT_TRUE(Out.empty(), "getting into trouble teaches nothing");
	PlantSim::Water(Plant, GrowRules(), 0.4f);
	Before = Plant;
	Happened = GrowHour(Plant, Lamp);
	EXPECT_TRUE(!IsInTrouble(Plant, GrowRules()), "water puts it right");
	PracticePlantHour(Skills, Standard(), Before, Plant, Happened & ~PlantSim::Event::StageChanged, GrowRules(), At(40), Out);
	EXPECT_TRUE(Out.size() == 1 && std::fabs(Out[0].Xp - Source(Standard(), "Hort_Recovered").Xp) < 1e-3f, "bringing it back is practice");
}

SIM_TEST("skills and growing: looking ahead says exactly when the plant will thirst, and only within the warning the level gives")
{
	const PlantSim::FPlant Start = GrownPlant(60);
	const FLampSetup Lamp = LampAt(PlantSim::HeightCm(Start, Strain(), GrowRules()) + 40.f);
	int Truth = 0;
	PlantSim::FPlant Real = Start;
	while (Truth < 200 && Real.Water >= GrowRules().WaterComfortMin)
	{
		GrowHour(Real, Lamp);
		++Truth;
	}
	EXPECT_TRUE(Truth > 1 && Truth < 200, "left alone, this plant goes thirsty");
	EXPECT_TRUE(LookAhead(Perks(static_cast<float>(Truth), 0.f), Start, Strain(), GrowRules(), Lamp).HoursToThirst == Truth, "a long enough warning names the hour");
	EXPECT_TRUE(LookAhead(Perks(static_cast<float>(Truth - 1), 0.f), Start, Strain(), GrowRules(), Lamp).HoursToThirst == -1, "a shorter one doesn't see it yet");
	EXPECT_TRUE(LookAhead(FPerks(), Start, Strain(), GrowRules(), Lamp).HoursToThirst == -1, "an unskilled grower sees nothing coming");
	EXPECT_TRUE(LookAhead(Perks(12.f, 24.f), Real, Strain(), GrowRules(), Lamp).HoursToThirst == 0, "already thirsty is 0 hours away");
}

SIM_TEST("skills and growing: looking ahead catches the plant growing into the lamp, soaked roots and damp buds before they do harm")
{
	// A lamp hung just above the burn distance: the plant will grow into it.
	const PlantSim::FPlant Start = GrownPlant(60);
	const FLampSetup Low = LampAt(PlantSim::HeightCm(Start, Strain(), GrowRules()) + LampAt(0.f).Lamp.BurnDistanceCm + 0.5f);
	PlantSim::FPlant Real = Start;
	int Truth = 0;
	while (Truth < 100 && Real.TipBurn <= 0.f)
	{
		GrowHour(Real, Low);
		++Truth;
	}
	EXPECT_TRUE(Truth >= 1 && Truth <= 24, "it burns within a day, in " + std::to_string(Truth) + " hours");
	EXPECT_TRUE(LookAhead(Perks(0.f, 24.f), Start, Strain(), GrowRules(), Low).HoursToBurn == Truth, "and a day's warning names the hour");
	EXPECT_TRUE(LookAhead(Perks(24.f, 0.f), Start, Strain(), GrowRules(), Low).HoursToBurn == -1, "the thirst warning alone says nothing about burn");

	PlantSim::FPlant Soaked = Start;
	Soaked.Water = 1.f;
	const FLampSetup Good = LampAt(PlantSim::HeightCm(Start, Strain(), GrowRules()) + 40.f);
	Real = Soaked;
	Truth = 0;
	while (Truth < 100 && Real.RootWetness <= GrowRules().WaterComfortMax)
	{
		GrowHour(Real, Good);
		++Truth;
	}
	EXPECT_TRUE(Truth >= 1 && Truth <= 24, "a soaked pot reaches the roots within a day");
	EXPECT_TRUE(LookAhead(Perks(0.f, 24.f), Soaked, Strain(), GrowRules(), Good).HoursToRot == Truth, "a day's warning names the hour");

	// Buds jarred too wet: mold starts at once.
	PlantSim::FBatch Wet;
	Wet.DryGrams = 10.f;
	Wet.Moisture = GrowRules().WetMoisture;
	PlantSim::MoveToJar(Wet, GrowRules());
	EXPECT_TRUE(HoursToMold(Perks(0.f, 24.f), Wet, GrowRules(), 1.f) == 1, "fresh buds in a sealed jar mold within the hour");
	EXPECT_TRUE(HoursToMold(FPerks(), Wet, GrowRules(), 1.f) == -1, "an unskilled grower isn't told");
	PlantSim::FBatch Dry = Wet;
	Dry.Moisture = GrowRules().DryMoisture;
	EXPECT_TRUE(HoursToMold(Perks(0.f, 24.f), Dry, GrowRules(), 1.f) == -1, "dry buds are safe");
}

SIM_TEST("skills and growing: the harvest guess lands inside the milestone's error, and looking twice doesn't sharpen it")
{
	const PlantSim::FPlant Plant = GrownPlant(24 * 6);
	PlantSim::FBatch Cut;
	EXPECT_TRUE(PlantSim::Harvest(Plant, Strain(), GrowRules(), 1.f, Cut), "there is something to cut");
	Cut.Moisture = GrowRules().DryMoisture;
	const float Real = PlantSim::WeightGrams(Cut);
	EXPECT_TRUE(!GuessHarvest(FPerks(), Plant, Strain(), GrowRules(), 1).bKnows, "an unskilled grower has no guess");

	for (const char* Row : { "Hort_Yield", "Hort_Master" })
	{
		FPerks Good;
		Good.HarvestGuessError = Milestone(Standard(), Row).Amount;
		float Low = 1e9f;
		float High = 0.f;
		for (std::uint32_t Id = 0; Id < 500; ++Id)
		{
			const FHarvestGuess Guess = GuessHarvest(Good, Plant, Strain(), GrowRules(), Id);
			EXPECT_TRUE(Guess.bKnows, "a grower with the milestone always has a guess");
			EXPECT_TRUE(std::fabs(Guess.Grams - Real) <= Real * Good.HarvestGuessError + 1e-3f, "within the error");
			EXPECT_TRUE(Guess.Grams == GuessHarvest(Good, Plant, Strain(), GrowRules(), Id).Grams, "the same plant, the same guess");
			Low = std::min(Low, Guess.Grams);
			High = std::max(High, Guess.Grams);
		}
		EXPECT_TRUE(Low < Real * (1.f - 0.8f * Good.HarvestGuessError) && High > Real * (1.f + 0.8f * Good.HarvestGuessError),
			std::string(Row) + ": different plants use the whole range, both ways");
	}
	FPerks Any;
	Any.HarvestGuessError = 0.25f;
	EXPECT_TRUE(!GuessHarvest(Any, PlantSim::NewPlant(GrowRules()), Strain(), GrowRules(), 1).bKnows, "a seed has nothing to weigh");
}

// ---------------------------------------------------------------------------
// Crafting

SIM_TEST("skills and crafting: the crafting model works at the player's level, and practice comes back through the skills")
{
	const CraftSim::FRules Rules = Crafts().RulesFor("Demo", "Demo");
	const CraftSim::FRecipe& Bag = Crafts().Recipe("Bag_Zip");
	for (const int Level : { 0, 3, 7, 10 })
	{
		const CraftSim::FCrafter Crafter = CrafterFor(AtLevel(DemoFour(), ESkill::PostHarvest, Level), DemoFour(), 0.8f);
		EXPECT_TRUE(CraftSim::SkillLevelOf(Crafter, Rules, CraftSim::ESkill::PostHarvest) == Level, "the crafter is level " + std::to_string(Level));
		EXPECT_TRUE(Crafter.Steadiness == 0.8f, "with the steadiness they have today");
	}

	FSkills Skills;
	const float Exact = 3.5f;
	FPractices Out;
	const CraftSim::FCraftResult Good = CraftSim::Craft(Bag, Rules, CrafterFor(Skills, DemoFour()), &Exact, 1, 3.5f);
	PracticeCraft(Skills, DemoFour(), "Bag_Zip", Good, At(1), Out);
	EXPECT_NEAR(Xp(Skills, ESkill::PostHarvest), Bag.Xp, 1e-4, "a perfect bag gives the recipe's practice");
	const float Awful = 0.5f;
	const CraftSim::FCraftResult Bad = CraftSim::Craft(Bag, Rules, CrafterFor(Skills, DemoFour()), &Awful, 1, 3.5f);
	PracticeCraft(Skills, DemoFour(), "Bag_Zip", Bad, At(1), Out);
	EXPECT_NEAR(Xp(Skills, ESkill::PostHarvest), 1.5f * Bag.Xp, 1e-4, "a botched one still gives half");
}

SIM_TEST("skills and crafting: forty eighths in one evening teach less than forty over eight")
{
	const CraftSim::FRules Rules = Crafts().RulesFor("Demo", "Demo");
	const CraftSim::FRecipe& Bag = Crafts().Recipe("Bag_Zip");
	const float Exact = 3.5f;
	const auto BagFor = [&](FSkills& Skills, int Times, int Day)
	{
		FPractices Out;
		for (int Time = 0; Time < Times; ++Time)
		{
			PracticeCraft(Skills, DemoFour(), "Bag_Zip", CraftSim::Craft(Bag, Rules, CrafterFor(Skills, DemoFour()), &Exact, 1, 3.5f), At(Day, 20), Out);
		}
	};
	FSkills Crammed;
	BagFor(Crammed, 40, 1);
	FSkills Spread;
	for (int Day = 1; Day <= 8; ++Day)
	{
		BagFor(Spread, 5, Day);
	}
	EXPECT_NEAR(Xp(Spread, ESkill::PostHarvest), 40.f * Bag.Xp, 1e-2, "five a day all count");
	EXPECT_LT(Xp(Crammed, ESkill::PostHarvest), 0.3f * Xp(Spread, ESkill::PostHarvest), "forty at once mostly don't");
}

SIM_TEST("skills and crafting: every recipe that trains a skill has its source row, so its practice is never lost")
{
	for (const std::string& Name : Crafts().RecipeOrder)
	{
		const CraftSim::FRecipe& Recipe = Crafts().Recipe(Name);
		if (Recipe.Skill == CraftSim::ESkill::None)
		{
			continue;
		}
		FSkills Skills;
		FPractices Out;
		if (Recipe.Xp == 0.f)
		{
			// A repair's practice comes from the event instead, so it never counts twice.
			EXPECT_TRUE(Crafts().Recipes.at(Name).Family == "Repair", Name + " gives no practice, and only a repair may leave that to its event");
			PracticeEvent(Skills, Standard(), GameEvent::GearRepaired, At(1), Out);
			EXPECT_TRUE(Out.size() == 1 && Out[0].Skill == ESkill::Engineering && Recipe.Skill == CraftSim::ESkill::Engineering,
				Name + "'s practice comes from Gear.Repaired, in the skill it names");
			continue;
		}
		CraftSim::FCraftResult Result;
		Result.XpGained = 5.f;
		PracticeCraft(Skills, Standard(), Name.c_str(), Result, At(1), Out);
		EXPECT_TRUE(Out.size() == 1, Name + " gives practice (its row is in DT_SkillXp)");
		if (Out.size() == 1)
		{
			const CraftSim::FCrafter Crafter = CrafterFor(Skills, Standard());
			EXPECT_TRUE(Crafter.SkillXp[static_cast<int>(Recipe.Skill)] == 5.f, Name + "'s practice reaches the skill the recipe names");
		}
	}
}

// ---------------------------------------------------------------------------
// Selling

namespace
{
	// A customer at the door, with your price set part of the way from their usual to their limit.
	EconomySim::FEconomy AtTheDoor(int Customer, double Into, int& OutOrderId)
	{
		const EconomySim::FCustomer& Row = Selling().Customers[static_cast<size_t>(Customer)];
		EconomySim::FEvents Events;
		EconomySim::FEconomy Economy = EconomySim::NewEconomy(Selling(), At(1, 7), 1, Events);
		const EconomySim::FCents Room = Row.HaggleLimitPerGram - Row.PaysPerGram;
		EconomySim::SetPricePerGram(Economy, Selling(), Row.PaysPerGram + static_cast<EconomySim::FCents>(std::llround(static_cast<double>(Room) * Into)));
		EconomySim::FOrder Order;
		Order.Id = OutOrderId = 900;
		Order.Customer = Customer;
		Order.Package = Row.UsualOrder;
		Order.Status = EconomySim::EOrderStatus::AtDoor;
		Order.VisitMinute = Economy.Minute;
		Order.LeaveMinute = Economy.Minute + 60;
		Economy.Orders = { Order };
		return Economy;
	}

	EconomySim::FBag OrderedBag(int Customer)
	{
		EconomySim::FBag Bag;
		const EconomySim::FCustomer& Row = Selling().Customers[static_cast<size_t>(Customer)];
		Bag.Grams = Selling().PackageSizes[static_cast<size_t>(Row.UsualOrder)].Grams;
		return Bag;
	}

	// What meeting in the middle pays, and the asking price.
	void Haggle(int Customer, float BetterPriceShare, EconomySim::FCents& OutPaid, EconomySim::FCents& OutAsked)
	{
		int Order = 0;
		EconomySim::FEconomy Economy = AtTheDoor(Customer, 0.6, Order);
		EconomySim::FEvents Events;
		const EconomySim::EOfferResult Result = EconomySim::OfferBag(Economy, Selling(), Order, OrderedBag(Customer), Events, { BetterPriceShare, 0.f });
		EXPECT_TRUE(Result == EconomySim::EOfferResult::Haggling, "they haggle");
		const EconomySim::FOrder* Open = EconomySim::FindOrder(Economy, Order);
		OutAsked = Open != nullptr ? Open->AskPrice : 0;
		const EconomySim::FCents Before = Economy.Cash;
		EconomySim::AnswerHaggle(Economy, Selling(), Order, EconomySim::EHaggleAnswer::MeetInMiddle, Events);
		OutPaid = Economy.Cash - Before;
	}
}

SIM_TEST("skills and selling: Charm ends a haggle higher, never above your price, and none changes nothing")
{
	bool bAnyBetter = false;
	for (int Customer = 0; Customer < static_cast<int>(Selling().Customers.size()); ++Customer)
	{
		EconomySim::FCents Plain = 0;
		EconomySim::FCents Better = 0;
		EconomySim::FCents Best = 0;
		EconomySim::FCents Silly = 0;
		EconomySim::FCents Broken = 0;
		EconomySim::FCents Asked = 0;
		Haggle(Customer, 0.f, Plain, Asked);
		Haggle(Customer, Milestone(Standard(), "Charm_Haggle").Amount, Better, Asked);
		Haggle(Customer, Milestone(Standard(), "Charm_Master").Amount, Best, Asked);
		Haggle(Customer, 5.f, Silly, Asked);
		Haggle(Customer, std::numeric_limits<float>::quiet_NaN(), Broken, Asked);
		EXPECT_TRUE(Plain <= Better && Better <= Best, "more Charm is never worse");
		EXPECT_TRUE(Best <= Asked, "nobody pays more than you asked");
		EXPECT_TRUE(Silly == Asked, "however charming, your price is the most they pay");
		EXPECT_TRUE(Broken == Plain, "a share that isn't a number is no share");
		EXPECT_TRUE(Better % EconomySim::CentsPerDollar == 0 && Best % EconomySim::CentsPerDollar == 0, "cash still changes hands in whole dollars");
		bAnyBetter = bAnyBetter || Better > Plain;
	}
	EXPECT_TRUE(bAnyBetter, "level 2 earns at least one regular's extra dollar");
}

SIM_TEST("skills and selling: a sale is Charm practice, a haggle that ends in one is more, and a walk-out is none")
{
	const float Sale = Source(Standard(), "Charm_Sale").Xp;
	const float Haggled = Source(Standard(), "Charm_Haggle").Xp;
	const auto PracticeOf = [](double Into, bool bAnswer)
	{
		int Order = 0;
		EconomySim::FEconomy Economy = AtTheDoor(0, Into, Order);
		EconomySim::FEvents Events;
		EconomySim::OfferBag(Economy, Selling(), Order, OrderedBag(0), Events);
		if (bAnswer)
		{
			EconomySim::AnswerHaggle(Economy, Selling(), Order, EconomySim::EHaggleAnswer::MeetInMiddle, Events);
		}
		FSkills Skills;
		FPractices Out;
		PracticeSelling(Skills, Standard(), Events, Out);
		return Xp(Skills, ESkill::Charm);
	};
	EXPECT_NEAR(PracticeOf(0.0, false), Sale, 1e-4, "a plain sale");
	EXPECT_NEAR(PracticeOf(0.6, true), Sale + Haggled, 1e-4, "a haggle that ends in a sale");
	EXPECT_NEAR(PracticeOf(0.6, false), 0.f, 1e-6, "an unanswered counter-offer isn't a sale yet");
	EXPECT_NEAR(PracticeOf(1.6, false), 0.f, 1e-6, "asking too much and losing them teaches nothing");
}

SIM_TEST("skills and selling: holding your price and getting it is haggling practice too, and holding out until they walk isn't")
{
	int Paid = 0;
	int Walked = 0;
	for (std::uint64_t Roll = 1; Roll <= 60; ++Roll)
	{
		int Order = 0;
		EconomySim::FEconomy Economy = AtTheDoor(0, 0.9, Order);
		Economy.RandomState = Roll;
		EconomySim::FEvents Events;
		EconomySim::OfferBag(Economy, Selling(), Order, OrderedBag(0), Events);
		const bool bPaid = EconomySim::AnswerHaggle(Economy, Selling(), Order, EconomySim::EHaggleAnswer::Hold, Events) == EconomySim::EOfferResult::Sold;
		FSkills Skills;
		FPractices Out;
		PracticeSelling(Skills, Standard(), Events, Out);
		const float Expected = bPaid ? Source(Standard(), "Charm_Sale").Xp + Source(Standard(), "Charm_Haggle").Xp : 0.f;
		EXPECT_NEAR(Xp(Skills, ESkill::Charm), Expected, 1e-4, bPaid ? "they paid your price" : "they walked");
		(bPaid ? Paid : Walked) += 1;
	}
	EXPECT_TRUE(Paid > 0 && Walked > 0, "the rolls show both endings");
}

namespace
{
	// The selling tables with version 3's regulars, who remember and send friends.
	const EconomySim::FSetup& Remembering()
	{
		static const SimTest::FEconomyData Loaded = SimTest::LoadEconomyData(DataFolder(), "VersionOne", 3);
		return Loaded.Setup;
	}

	// Sells one bag to a regular who trusts you completely and has a friend to send. Returns whether they did.
	bool SendsAFriend(std::uint64_t Roll, bool bHaggles, float ReferralBonus, EconomySim::FEvents& Events)
	{
		const EconomySim::FSetup& Setup = Remembering();
		int Customer = 0;
		while (Customer < static_cast<int>(Setup.Customers.size()) && Setup.Customers[static_cast<size_t>(Customer)].Name != "Nadia")
		{
			++Customer;
		}
		const EconomySim::FCustomer& Row = Setup.Customers[static_cast<size_t>(Customer)];
		EconomySim::FEconomy Economy = EconomySim::NewEconomy(Setup, At(20, 7), 1, Events);
		EconomySim::SetPricePerGram(Economy, Setup, bHaggles ? (Row.PaysPerGram + Row.HaggleLimitPerGram) / 2 : Row.PaysPerGram);
		Economy.Regulars[static_cast<size_t>(Customer)].Trust = 100.0;
		Economy.RegularsRandomState = Roll;
		EconomySim::FOrder Order;
		Order.Id = 900;
		Order.Customer = Customer;
		Order.Package = Row.UsualOrder;
		Order.Status = EconomySim::EOrderStatus::AtDoor;
		Order.VisitMinute = Economy.Minute;
		Order.LeaveMinute = Economy.Minute + 60;
		Economy.Orders = { Order };
		Events.clear();
		const EconomySim::FCharm Charm{ 0.f, ReferralBonus };
		EconomySim::EOfferResult Result = EconomySim::OfferBag(Economy, Setup, 900, OrderedBag(Customer), Events, Charm);
		EXPECT_TRUE(Result == (bHaggles ? EconomySim::EOfferResult::Haggling : EconomySim::EOfferResult::Sold), "the price does what this test means it to");
		if (bHaggles)
		{
			Result = EconomySim::AnswerHaggle(Economy, Setup, 900, EconomySim::EHaggleAnswer::MeetInMiddle, Events, Charm);
		}
		EXPECT_TRUE(Result == EconomySim::EOfferResult::Sold, "they buy");
		return std::any_of(Events.begin(), Events.end(), [](const EconomySim::FEvent& Event) { return Event.Type == EconomySim::EEventType::Referred; });
	}
}

SIM_TEST("skills and selling: with Charm, regulars send friends more often, haggled or not, and none changes nothing")
{
	const float Bonus = Milestone(Standard(), "Charm_Referral").Amount;
	for (const bool bHaggles : { false, true })
	{
		int Plain = 0;
		int Charming = 0;
		int Always = 0;
		constexpr int Rolls = 4000;
		for (int Roll = 1; Roll <= Rolls; ++Roll)
		{
			const std::uint64_t Seed = static_cast<std::uint64_t>(Roll) * 7919u;
			EconomySim::FEvents A, B, C, D;
			const bool bPlain = SendsAFriend(Seed, bHaggles, 0.f, A);
			const bool bCharming = SendsAFriend(Seed, bHaggles, Bonus, B);
			EXPECT_TRUE(bCharming || !bPlain, "more Charm never costs a friend");
			EXPECT_TRUE(SendsAFriend(Seed, bHaggles, std::numeric_limits<float>::quiet_NaN(), C) == bPlain, "a bonus that isn't a number is no bonus");
			Plain += bPlain ? 1 : 0;
			Charming += bCharming ? 1 : 0;
			Always += SendsAFriend(Seed, bHaggles, 1e9f, D) ? 1 : 0;
		}
		EXPECT_GT(Plain, 0, "Nadia sends a friend now and then");
		const float Ratio = static_cast<float>(Charming) / static_cast<float>(std::max(1, Plain));
		EXPECT_NEAR(Ratio, 1.f + Bonus, 0.5f * Bonus, "a fifth more often");
		EXPECT_TRUE(Always == Rolls, "and never more than once a sale");
	}
}

SIM_TEST("skills and selling: a friend sent is Charm practice")
{
	EconomySim::FEvents Events;
	EXPECT_TRUE(SendsAFriend(1, false, 1e9f, Events), "a friend comes");
	FSkills Skills;
	FPractices Out;
	PracticeSelling(Skills, Standard(), Events, Out);
	EXPECT_NEAR(Xp(Skills, ESkill::Charm), Source(Standard(), "Charm_Sale").Xp + Source(Standard(), "Charm_Referral").Xp, 1e-4, "the sale and the friend");
}

SIM_TEST("skills and selling: the seller at the door has the player's Charm, and none when skills are off")
{
	const EconomySim::FCharm Best = CharmFor(AtLevel(Standard(), ESkill::Charm, 10), Standard());
	EXPECT_TRUE(Best.BetterPriceShare == Milestone(Standard(), "Charm_Master").Amount
		&& Best.ReferralBonus == Milestone(Standard(), "Charm_Referral").Amount, "level 10 has both");
	const EconomySim::FCharm Off = CharmFor(AtLevel(Standard(), ESkill::Charm, 10), VersionOne());
	EXPECT_TRUE(Off.BetterPriceShare == 0.f && Off.ReferralBonus == 0.f, "version one's seller has neither");
}

// ---------------------------------------------------------------------------
// Getting caught

namespace
{
	const FCarryover& Caught()
	{
		static const FCarryover Loaded = []
		{
			std::vector<std::string> Problems;
			return SimTest::LoadCarryover(DataFolder(), Problems);
		}();
		return Loaded;
	}

	FSkills Veteran()
	{
		FSkills Skills;
		FPractices Out;
		for (int Day = 1; Day <= 60; ++Day)
		{
			DoEverything(Skills, Standard(), At(Day), Out);
		}
		return Skills;
	}
}

SIM_TEST("getting caught: no warning, raid, bail, jail, prison or new name takes a single point of skill")
{
	const FSkills Before = Veteran();
	FSkills Skills = Before;
	for (const EOutcome Outcome : { EOutcome::Warning, EOutcome::Raid, EOutcome::Bail, EOutcome::Jail, EOutcome::Prison, EOutcome::NewName })
	{
		ApplyOutcome(Skills, Caught(), Outcome);
		EXPECT_TRUE(Same(Skills, Before), std::string(OutcomeNames[static_cast<int>(Outcome)]) + " leaves every skill, lesson and count as it was");
	}
}

SIM_TEST("getting caught: the case file's word for what happened picks the column, and a bust and an arrest take no skill")
{
	for (int Index = 0; Index < CaseSim::CaughtCount; ++Index)
	{
		const char* Name = CaseSim::CaughtNames[Index];
		EOutcome Outcome = EOutcome::Count;
		const bool bFound = FindOutcome(Name, Outcome);
		EXPECT_TRUE(bFound == (Index != static_cast<int>(CaseSim::ECaught::None)), std::string(Name) + " is a column, unless nothing happened");
		if (!bFound)
		{
			EXPECT_TRUE(Outcome == EOutcome::Count, "nothing happened, nothing is touched");
			continue;
		}
		EXPECT_TRUE(std::string(OutcomeNames[static_cast<int>(Outcome)]) == Name, std::string(Name) + " finds its own column");
		const FSkills Before = Veteran();
		FSkills Skills = Before;
		ApplyOutcome(Skills, Caught(), Outcome);
		EXPECT_TRUE(Same(Skills, Before), std::string(Name) + " takes no skill");
	}
	EOutcome Untouched = EOutcome::Raid;
	EXPECT_TRUE(!FindOutcome(nullptr, Untouched) && !FindOutcome("Escaped", Untouched) && Untouched == EOutcome::Raid, "an unknown word is no outcome");
}

SIM_TEST("getting caught: a new season or a new run starts every skill again")
{
	for (const EOutcome Outcome : { EOutcome::Season, EOutcome::NextRun })
	{
		FSkills Skills = Veteran();
		ApplyOutcome(Skills, Caught(), Outcome);
		EXPECT_TRUE(Same(Skills, FSkills()), std::string(OutcomeNames[static_cast<int>(Outcome)]) + " begins at 0");
	}
	FCarryover Legacy = Caught();
	Legacy.KeepPercent[static_cast<int>(EHolding::Skills)][static_cast<int>(EOutcome::Season)] = 50.f;
	FSkills Half = Veteran();
	const float Before = Xp(Half, ESkill::Horticulture);
	ApplyOutcome(Half, Legacy, EOutcome::Season);
	EXPECT_NEAR(Xp(Half, ESkill::Horticulture), 0.5f * Before, 1e-2, "a season that kept half would keep half the practice");
}

SIM_TEST("getting caught: a season that keeps skills still starts its own clock, so repeats and rust count from its day 1")
{
	for (const float Percent : { 50.f, 100.f })
	{
		FCarryover Legacy = Caught();
		Legacy.KeepPercent[static_cast<int>(EHolding::Skills)][static_cast<int>(EOutcome::Season)] = Percent;
		FSkills Skills;
		FPractices Out;
		for (int Time = 0; Time < 20; ++Time)
		{
			PracticeEvent(Skills, Hardcore(), GameEvent::SaleCompleted, At(300), Out);
		}
		ApplyOutcome(Skills, Legacy, EOutcome::Season);
		const float Kept = Xp(Skills, ESkill::Charm);
		EXPECT_TRUE(Kept > 0.f, "some practice came along");
		Out.clear();
		PracticeEvent(Skills, Hardcore(), GameEvent::SaleCompleted, At(1), Out);
		EXPECT_NEAR(Out.empty() ? 0.f : Out[0].Xp, Source(Hardcore(), "Charm_Sale").Xp * Hardcore().Rules.SkillXpScale, 1e-4,
			"the first sale of the new season counts in full");
		EXPECT_TRUE(Skills.Day == 1, "on the new season's day 1");
		State(Skills, ESkill::Charm).Xp = XpForLevel(Hardcore().Rules, 3) + 50.f;
		const int Grace = static_cast<int>(Hardcore().Rules.RustAfterDays);
		AdvanceTo(Skills, Hardcore(), At(2 + Grace));
		EXPECT_LT(ProgressOf(Skills, Hardcore(), ESkill::Charm).Into, 50.f, "and idle days count from then, not from last season's day 300");
	}
}

SIM_TEST("getting caught: a raid takes the cash and the product it finds and leaves the secure stash and clean money")
{
	EXPECT_TRUE(Keep(Caught(), EHolding::DirtyCash, EOutcome::Raid, 38750) == 0, "dirty cash at home is gone");
	EXPECT_TRUE(Keep(Caught(), EHolding::Product, EOutcome::Raid, 28) == 0, "so is the product");
	EXPECT_TRUE(Keep(Caught(), EHolding::SecureStash, EOutcome::Raid, 38750) == 38750, "the secure stash is not");
	EXPECT_TRUE(Keep(Caught(), EHolding::CleanMoney, EOutcome::Raid, 38750) == 38750, "nor is money in the bank");
	EXPECT_TRUE(Keep(Caught(), EHolding::DirtyCash, EOutcome::Warning, 38750) == 38750, "a warning takes nothing");
}

SIM_TEST("getting caught: what's kept is the table's percent to the cent, however much there was")
{
	const std::int64_t Million = 100000000; // a million dollars in cents: the easiest sum to check by eye
	for (int Holding = 0; Holding < HoldingCount; ++Holding)
	{
		for (int Outcome = 0; Outcome < OutcomeCount; ++Outcome)
		{
			const std::int64_t Percent = std::lround(Caught().KeepPercent[Holding][Outcome]);
			const std::int64_t Left = Keep(Caught(), static_cast<EHolding>(Holding), static_cast<EOutcome>(Outcome), Million);
			EXPECT_TRUE(Left == Million / 100 * Percent, std::string(HoldingNames[Holding]) + ", " + OutcomeNames[Outcome] + ": "
				+ std::to_string(Percent) + "% of 100000000 cents came to " + std::to_string(Left));
		}
	}
}

SIM_TEST("getting caught: outcomes stack, amounts stay whole, and nothing ever grows")
{
	const std::int64_t Regulars = 20;
	const std::int64_t AfterRaid = Keep(Caught(), EHolding::Regulars, EOutcome::Raid, Regulars);
	const std::int64_t AfterBail = Keep(Caught(), EHolding::Regulars, EOutcome::Bail, AfterRaid);
	EXPECT_TRUE(AfterRaid == 16 && AfterBail == 11, "20 regulars: 16 after the raid, 11 after the arrest that follows");
	for (int Holding = 0; Holding < HoldingCount; ++Holding)
	{
		for (int Outcome = 0; Outcome < OutcomeCount; ++Outcome)
		{
			const EHolding What = static_cast<EHolding>(Holding);
			const EOutcome How = static_cast<EOutcome>(Outcome);
			const float Share = KeptShare(Caught(), What, How);
			EXPECT_TRUE(Share >= 0.f && Share <= 1.f, "a share is 0 to 1");
			for (const std::int64_t Amount : { std::int64_t(0), std::int64_t(1), std::int64_t(7), std::int64_t(99999999999999) })
			{
				const std::int64_t Left = Keep(Caught(), What, How, Amount);
				EXPECT_TRUE(Left >= 0 && Left <= Amount, "never more than there was");
				EXPECT_TRUE(Share < 1.f || Left == Amount, "100 percent is all of it, to the cent");
			}
		}
	}
	EXPECT_TRUE(Keep(Caught(), EHolding::DirtyCash, EOutcome::Warning, -500) == 0, "less than nothing is nothing");
	FCarryover Broken = Caught();
	Broken.KeepPercent[static_cast<int>(EHolding::Skills)][static_cast<int>(EOutcome::Raid)] = 90.f;
	EXPECT_TRUE(!ValidateCarryover(Broken).empty(), "a table where a raid takes skill is refused");
	Broken = Caught();
	Broken.KeepPercent[static_cast<int>(EHolding::SecureStash)][static_cast<int>(EOutcome::Jail)] = 0.f;
	EXPECT_TRUE(!ValidateCarryover(Broken).empty(), "so is one where jail takes the secure stash");
	Broken = Caught();
	Broken.KeepPercent[static_cast<int>(EHolding::Skills)][static_cast<int>(EOutcome::NewName)] = 90.f;
	EXPECT_TRUE(!ValidateCarryover(Broken).empty(), "and one where a new name costs a skill");
	Broken = Caught();
	Broken.KeepPercent[static_cast<int>(EHolding::Crew)][static_cast<int>(EOutcome::Jail)] = std::numeric_limits<float>::quiet_NaN();
	EXPECT_TRUE(!ValidateCarryover(Broken).empty(), "so is a percent that isn't a number");
}

// ---------------------------------------------------------------------------

SIM_TEST("skills: a player's skills are plain data, so a copy taken mid-run plays on exactly the same")
{
	EXPECT_TRUE(std::is_trivially_copyable_v<FSkills>, "nothing hidden inside");
	FSkills Whole;
	FPractices Out;
	FSkills Copy;
	for (int Day = 1; Day <= 100; ++Day)
	{
		if (Day == 50)
		{
			Copy = Whole;
		}
		DoEverything(Whole, Hardcore(), At(Day), Out);
		if (Day >= 50)
		{
			DoEverything(Copy, Hardcore(), At(Day), Out);
		}
	}
	EXPECT_TRUE(Same(Whole, Copy), "100 days in one go, or put down on day 50 and picked up again");
}
