// Skills that improve by doing, in plain C++: eleven skills from 0 to 10, each
// grown by the work it covers and each giving information rather than power.
// Demo version 4 and stage 3 of the roadmap (docs/design/progression.md).
//
// Like the other models, this file and SkillModel.cpp include no Unreal headers,
// so the automated tests (Plugins/FeloniousSim/Tests) play years of practice in
// milliseconds. Every number arrives through FData, from the tables in
// Data/Progression: DT_Skills, DT_SkillRules, DT_SkillXp and DT_SkillMilestones.
//
// How it works:
// - Doing the work gives practice. Each row of DT_SkillXp is one source: a game
//   event ("Grow.Plant.Watered"), a recipe, an hour of study, a teacher's lesson,
//   or teaching somebody else.
// - Repeats count less. The same source gives full practice RepeatsBeforeFalloff
//   times in an in-game day, then each repeat is worth RepeatFalloff times the last.
// - The self-taught cap. Above SelfTaughtCap, practice counts at AboveCapShare.
//   Each lesson from a teacher lifts that cap by LessonCapRaise levels.
// - What a level gives is a row of DT_SkillMilestones. PerksOf adds up the ones
//   that change a number; HasReached and RouteOpen answer the yes-or-no ones.
//   Crafting's own bonuses for each level stay in the crafting model.
// - Rust (Hardcore only). A skill unused for RustAfterDays loses a little of its
//   progress into the current level each day, never the level.
// - Getting caught never takes a skill: see Carryover.h.
//
// The switch is DT_SkillRules' SkillXpScale. At 0 (version one) skills are off:
// every call below changes nothing, every level reads 0 and PerksOf gives an
// unskilled player's numbers, so the game plays as if this file weren't there.
//
// Each player has their own FSkills, on the server only. Players never send
// practice; the server gives it when the work is done.
//
// Time is in-game minutes since midnight at the start of day 1, the clock every
// other system uses. SkillHooks.h joins this model to growing, crafting and selling.

#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace SkillSim
{
	using FMinute = std::int64_t;
	inline constexpr FMinute MinutesPerDay = 24 * 60; // a unit, not a balance number

	// The rows of DT_Skills, in order.
	enum class ESkill : std::uint8_t
	{
		PostHarvest,
		Engineering,
		Horticulture,
		Breeding,
		Chemistry,
		StreetSmarts,
		Charm,
		Driving,
		Bookkeeping,
		Intimidation,
		Legal,
		Count
	};
	inline constexpr int SkillCount = static_cast<int>(ESkill::Count);
	inline constexpr const char* SkillNames[SkillCount] = {
		"PostHarvest", "Engineering", "Horticulture", "Breeding", "Chemistry", "StreetSmarts",
		"Charm", "Driving", "Bookkeeping", "Intimidation", "Legal",
	};

	// When the full game first uses a row: the Release column, in roadmap order.
	enum class ERelease : std::uint8_t
	{
		Stage1,
		Stage2,
		Stage3,
		Stage4,
		Update1,
		Update2,
		Update3,
		Update4,
		Update5,
		Later,
		Count
	};
	inline constexpr int ReleaseCount = static_cast<int>(ERelease::Count);
	inline constexpr const char* ReleaseNames[ReleaseCount] = {
		"Stage1", "Stage2", "Stage3", "Stage4", "Update1", "Update2", "Update3", "Update4", "Update5", "Later",
	};

	// Where practice comes from: the Kind column of DT_SkillXp.
	enum class EXpKind : std::uint8_t
	{
		Event,  // a game event
		Recipe, // a row of DT_Recipes, which holds the practice it is worth
		Study,  // per in-game hour at a place or with an item
		Lesson, // from a teacher in DT_Contacts; also lifts the self-taught cap
		Teach,  // teaching somebody else a skill
		Count
	};
	inline constexpr int XpKindCount = static_cast<int>(EXpKind::Count);
	inline constexpr const char* XpKindNames[XpKindCount] = { "Event", "Recipe", "Study", "Lesson", "Teach" };

	// What reaching a level does: the Effect column of DT_SkillMilestones.
	enum class EEffect : std::uint8_t
	{
		RevealInfo,
		EarlierWarning,
		BetterEstimate,
		BetterPrice,
		FasterWork,
		FewerFailures,
		DialogueOption,
		MoreReferrals,
		UnlockRoute,
		CanTeach,
		Count
	};
	inline constexpr int EffectCount = static_cast<int>(EEffect::Count);
	inline constexpr const char* EffectNames[EffectCount] = {
		"RevealInfo", "EarlierWarning", "BetterEstimate", "BetterPrice", "FasterWork", "FewerFailures",
		"DialogueOption", "MoreReferrals", "UnlockRoute", "CanTeach",
	};

	// Which rows a build of the game loads.
	struct FContent
	{
		int DemoVersion = 0;                // 1 to 6 for the one-room demo; 0 for the full game
		ERelease Release = ERelease::Stage1; // the full game's release; ignored in the demo
	};

	// Whether a row with these Version and Release cells is in this build. A demo
	// loads rows by Version (0 means the demo never does), the full game by Release.
	bool IsInBuild(const FContent& Content, int RowVersion, ERelease RowRelease);

	// One row of DT_SkillRules. SkillModelColumns.h lists the columns and their ranges.
	struct FRules
	{
		float SkillXpScale = 0.f;         // multiplies all practice; 0 switches skills off
		float XpFirstLevel = 0.f;         // practice to reach level 1
		float XpGrowth = 0.f;             // each level costs this many times the last
		float MaxSkillLevel = 0.f;
		float RepeatsBeforeFalloff = 0.f; // times a source gives full practice in one in-game day
		float RepeatFalloff = 0.f;        // each repeat after that is worth this share of the one before
		float SelfTaughtCap = 0.f;        // highest level practice alone reaches at full pace
		float AboveCapShare = 0.f;        // share of practice that counts above the cap
		float LessonCapRaise = 0.f;       // levels each lesson lifts the cap
		float RustAfterDays = 0.f;        // days unused before a skill rusts; 0 means never
		float RustPercentPerDay = 0.f;    // percent of the progress into the level lost each rusting day
		float InsideDaysPerYear = 0.f;    // days of a prison routine each sentenced year counts as
		float SkippedSentenceShare = 0.f; // share of that kept when the sentence is skipped
	};

	// One row of DT_SkillXp.
	struct FSource
	{
		std::string Name;           // the row name, such as Hort_Water: what a save remembers it by
		bool bActive = false;       // in this build
		bool bAnySkill = false;     // Skill is Any: practice in whatever is being taught
		ESkill Skill = ESkill::PostHarvest;
		EXpKind Kind = EXpKind::Event;
		std::string Source;         // the event, recipe, place or teacher
		float Xp = 0.f;             // 0 for a recipe: its practice is in DT_Recipes
		float TypicalPerDay = 0.f;  // for a prison routine, its hours a day
		bool bInside = false;       // only while serving time
	};

	// One row of DT_SkillMilestones.
	struct FMilestone
	{
		std::string Name;
		bool bActive = false;       // in this build
		ESkill Skill = ESkill::PostHarvest;
		int Level = 1;
		EEffect Effect = EEffect::RevealInfo;
		float Amount = 0.f;
		std::string Target;
		std::string PlayerText;     // the line the player reads when they reach it
	};

	inline constexpr int MaxSources = 128; // rows DT_SkillXp may have: a limit of the layout, not a balance number

	// Everything the model reads from the data tables for one preset.
	struct FData
	{
		FRules Rules;
		bool bSkillActive[SkillCount] = {}; // DT_Skills rows in this build
		std::vector<FSource> Sources;       // every row of DT_SkillXp, in table order
		std::vector<FMilestone> Milestones; // every row of DT_SkillMilestones
	};

	// Whether skills are switched on at all.
	bool IsOn(const FData& Data);

	struct FSkillState
	{
		float Xp = 0.f;
		int Lessons = 0;         // lessons taken, each lifting the self-taught cap
		int LastPracticeDay = 0; // for rust; 0 until the first practice
	};

	// One player's skills. Plain data, so it copies and compares as it is. A save
	// writes each skill and each count by its row name, never by position.
	struct FSkills
	{
		FSkillState Skills[SkillCount];
		int Day = 0;                    // the in-game day DoneToday counts for; 0 before anything happens
		int DoneToday[MaxSources] = {}; // times each DT_SkillXp row gave practice today
	};

	// What one piece of work gave.
	struct FPractice
	{
		ESkill Skill = ESkill::PostHarvest;
		float Xp = 0.f; // after repeats and the self-taught cap
		int LevelBefore = 0;
		int LevelAfter = 0;
	};
	using FPractices = std::vector<FPractice>;

	// ---- Levels

	float XpForLevel(const FRules& Rules, int Level); // total practice to reach Level: the crafting model's curve
	int LevelOf(const FSkills& Skills, const FData& Data, ESkill Skill);

	// Progress into the current level, for the ledger's "next skill level".
	struct FProgress
	{
		int Level = 0;
		float Into = 0.f;  // practice since this level began
		float Needs = 0.f; // practice this level takes in all; 0 at the top level
	};
	FProgress ProgressOf(const FSkills& Skills, const FData& Data, ESkill Skill);

	// The highest level this player's practice reaches at full pace: the self-taught cap plus their lessons.
	int FullPaceCap(const FSkills& Skills, const FData& Data, ESkill Skill);

	// ---- Doing things. Each adds what it gave to Out, one entry per skill.

	// Moves the skills' clock on: a new day clears the repeat counts, and unused skills
	// rust. Every call below does this first, so the game only has to call it at the end
	// of each day. Jumping many days gives the same result as passing them one by one.
	void AdvanceTo(FSkills& Skills, const FData& Data, FMinute Minute);

	// Something happened that a skill grows from, such as "Grow.Plant.Watered".
	void PracticeEvent(FSkills& Skills, const FData& Data, const char* Event, FMinute Minute, FPractices& Out);

	// A recipe was made. Xp is the crafting model's XpGained, which already counts how well
	// it went and SkillXpScale.
	void PracticeRecipe(FSkills& Skills, const FData& Data, const char* Recipe, float Xp, FMinute Minute, FPractices& Out);

	// Hours of study at a place or with an item. bInside: while serving time.
	void Study(FSkills& Skills, const FData& Data, const char* Place, float Hours, bool bInside, FMinute Minute, FPractices& Out);

	// A lesson from a teacher (a DT_Contacts row): lifts the cap, then gives its practice.
	// Returns false if this teacher teaches nothing in this build; then nothing should be charged.
	bool TakeLesson(FSkills& Skills, const FData& Data, const char* Teacher, FMinute Minute, FPractices& Out);

	// Teaching somebody else a skill, which gives practice in it too. Returns false if the
	// player can't teach that skill yet.
	bool Teach(FSkills& Skills, const FData& Data, const char* Source, ESkill Taught, FMinute Minute, FPractices& Out);

	// A sentence served on one prison routine (a Study place marked bInside): each year counts as
	// InsideDaysPerYear days of it. bSkipped keeps SkippedSentenceShare. Minute is the day of release.
	void ServeSentence(FSkills& Skills, const FData& Data, const char* Routine, float Years, bool bSkipped, FMinute Minute, FPractices& Out);

	// ---- What levels give

	// The milestone rows PerksOf and the game read by name. A test checks each is in the table.
	namespace MilestoneRow
	{
		inline constexpr const char* ThirstWarning = "Hort_Thirst";
		inline constexpr const char* HarvestGuess = "Hort_Yield";
		inline constexpr const char* TroubleWarning = "Hort_Trouble";
		inline constexpr const char* RipeByEye = "Hort_RipeByEye"; // the loupe's read, without the loupe
		inline constexpr const char* HarvestGuessMaster = "Hort_Master";
		inline constexpr const char* CircuitLoad = "Eng_Load";     // how close the circuit is to tripping
		inline constexpr const char* BetterHaggle = "Charm_Haggle";
		inline constexpr const char* MoreReferrals = "Charm_Referral";
		inline constexpr const char* BetterHaggleMaster = "Charm_Master";
	}

	// The milestones that change a number somewhere. The defaults are an unskilled player.
	struct FPerks
	{
		float ThirstWarningHours = 0.f;  // in-game hours of warning before a plant goes thirsty
		float TroubleWarningHours = 0.f; // the same before burn and rot
		float HarvestGuessError = 1.f;   // share of the real weight a harvest guess can miss by; 1 is no idea
		float BetterPriceShare = 0.f;    // a met-in-the-middle price ends this much higher
		float ReferralBonus = 0.f;       // regulars send friends this much more often
	};
	FPerks PerksOf(const FSkills& Skills, const FData& Data);

	// Whether the player has reached a milestone, by its DT_SkillMilestones row name.
	bool HasReached(const FSkills& Skills, const FData& Data, const char* Milestone);

	// Whether practice has opened a route: a DT_Unlocks row an UnlockRoute milestone names.
	bool RouteOpen(const FSkills& Skills, const FData& Data, const char* Route);

	bool CanTeach(const FSkills& Skills, const FData& Data, ESkill Skill);

	// The milestones a piece of practice reached, lowest level first, so the game can show their lines.
	std::vector<const FMilestone*> MilestonesReached(const FData& Data, const FPractice& Practice);

	// Mistakes in the data that would break skills, in plain words. Empty when it is fine.
	std::vector<std::string> ValidateData(const FData& Data);
}
