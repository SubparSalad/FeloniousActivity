// The crafting model, in plain C++: recipes, hands-on steps scored against a
// target window, skill and practice, and version one's scale and bags.
//
// Like PlantModel.h, this file and CraftModel.cpp include no Unreal headers, so the
// automated tests in Plugins/FeloniousSim/Tests run them without the engine.
// Every tuning number arrives from the data tables in Data/Crafting: FRecipe and
// FStep from DT_Recipes and DT_RecipeSteps, FRules from DT_CraftRules plus the skill
// curve from Data/Progression/DT_SkillRules.
//
// How a craft runs, on the server:
//   1. CheckCanCraft: the player knows the recipe (RecipeLearning.h) and is at the station,
//      holding the tool, with the inputs.
//   2. Each step's hands-on action ends in one number: grams on the pan, the share of
//      clean cuts, how hard the pry bar was pushed, seconds on the heat. ScoreStep
//      scores it against the step's window.
//   3. Craft adds the steps up into a finish from 0 to 1, reports any hazard, and
//      says how much practice the work was worth. AddPractice gives it to the crafter.
//
// The weighing helpers at the bottom are version one's scale and bags (build weeks
// 11 and 12): handfuls, pinches and crumbs onto the pan, a scale that rounds, and a sealed bag that
// remembers its true weight.

#pragma once

#include "Growing/PlantModel.h"

#include <cstdint>

namespace CraftSim
{
	// Limits of the table layout, not balance numbers.
	inline constexpr int MaxSteps = 4;  // steps per recipe: StepOrder in DT_RecipeSteps runs 1 to this
	inline constexpr int MaxInputs = 2; // Input1 and Input2 in DT_Recipes

	// What a step's number measures.
	enum class EControl : std::uint8_t
	{
		Weight, // grams on the scale pan. A measurement: skill and realism never stretch it.
		Trim,   // share of clean cuts, 0 to 1
		Force,  // how hard you push or lever; 1 is just right
		Finish, // how neatly it ends up, 0 to 1
		Time    // how long something stays on, in real seconds of the mini-game
	};

	// Where a step's target comes from.
	enum class ETargetSource : std::uint8_t
	{
		Fixed, // the step's own Target
		Order  // the grams the order asks for
	};

	// Who gets the practice (G30). Growing skills live with the plant sim.
	enum class ESkill : std::uint8_t
	{
		None,
		PostHarvest,
		Engineering,
		Chemistry
	};
	inline constexpr int SkillCount = 4;

	// One hands-on step: a row of DT_RecipeSteps.
	struct FStep
	{
		EControl Control = EControl::Finish;
		ETargetSource TargetSource = ETargetSource::Fixed;
		float Target = 0.f;           // the value aimed for; ignored when TargetSource is Order
		float PerfectBand = 0.f;      // this close to the target scores 1
		float Window = 0.f;           // this far from the target scores 0
		float HazardBeyond = 0.f;     // this far ABOVE the target sets off the hazard; 0 means none
		int Hazard = -1;              // what it raises: a HeatSim::EHeatEvent, or -1 for none (CraftTrail.h)
		bool bHazardRuinsOutput = false;
		float QualityWeight = 0.f;    // weight in the recipe's process score; 0 counts only as practice
		float Repeats = 0.f;          // how many times the step asks for its move (the trim game's cuts); 0 means one go
	};

	// One recipe: a row of DT_Recipes and its steps in order.
	struct FRecipe
	{
		ESkill Skill = ESkill::None;
		float Input1Amount = 0.f;           // 0 for an unused input, or for grams weighed out to the order
		float Input2Amount = 0.f;
		int WeighedInput = -1;              // 0 or 1: the input the Weight step measures out to the order; -1 for none
		float OutputAmount = 0.f;           // 0 when the amount comes from elsewhere (the plant's harvest)
		float ByproductAmount = 0.f;
		float WorkMinutes = 0.f;            // in-game minutes the work takes at skill 0
		float QualityFloor = 0.f;           // finish of a complete job done as badly as possible
		float Xp = 0.f;                     // practice for one craft done perfectly
		int StepCount = 0;
		FStep Steps[MaxSteps];
	};

	// The crafting rules for one preset: a row of DT_CraftRules, with the four skill
	// curve numbers filled from the preset's row of DT_SkillRules (ApplySkillCurve in
	// CraftModelColumns.h). DT_GameRules names both rows.
	struct FRules
	{
		float WindowScale = 0.f;          // stretches every performed step's widths (realism preset)
		float HandfulGrams = 0.f;         // average handful of buds onto the scale, for filling big bags fast
		float PinchGrams = 0.f;           // average pinch
		float CrumbGrams = 0.f;           // average crumb, for the last tenth of a gram
		float GrabVariation = 0.f;        // how much a handful, pinch or crumb varies, as a share of its size
		// From DT_SkillRules: the curve every skill shares.
		float SkillXpScale = 0.f;         // multiplies all practice; 0 switches skill growth off
		float XpFirstLevel = 0.f;         // practice to reach level 1
		float XpGrowth = 0.f;             // each level costs this many times the last
		float MaxSkillLevel = 0.f;
		// From DT_CraftRules: what a level does for crafting.
		float WindowBonusPerLevel = 0.f;  // share each level widens performed windows
		float SpeedBonusPerLevel = 0.f;   // share each level takes off WorkMinutes
		float RevealEdgesLevel = 0.f;     // from this level, readouts mark the window's edges
		float RevealPerfectLevel = 0.f;   // from this level, readouts mark the perfect band too
		// From DT_CraftRules: the player's notebook (RecipeNotebook.h).
		float NotebookVersion = 0.f;      // the demo version it arrives in
		float NotebookUsualOver = 0.f;    // your usual is the average of about this many of your latest
		float NotebookGoodFinish = 0.f;   // a craft by hand that comes out this well or better is a good one
		float NotebookMasterMinutes = 0.f; // after a first good one, this many minutes of good ones master a recipe, at its own WorkMinutes
		float NotebookLoss = 0.f;         // how far below your usual a repeat from your notes comes out
		bool bNotebook = false;           // whether this build has it: NotebookInVersion switches it on
	};

	// Who is doing the work. Lives on the server.
	struct FCrafter
	{
		float SkillXp[SkillCount] = {};
		float Steadiness = 1.f; // 1 is steady. Lower after a close call or when exhausted (C13): narrows performed windows.
	};

	// How one step went.
	struct FStepResult
	{
		float Value = 0.f;
		float Target = 0.f;
		float Miss = 0.f;      // Value minus Target: negative is short, positive is over
		float Score = 0.f;     // 0 to 1
		bool bPerfect = false; // inside the perfect band
		bool bHazard = false;  // went far enough over to set off the hazard
	};

	// How a whole craft went.
	struct FCraftResult
	{
		int StepCount = 0;
		FStepResult Steps[MaxSteps];
		float ProcessScore = 0.f;   // the steps' scores, averaged by QualityWeight
		float Finish = 0.f;         // QualityFloor + (1 - QualityFloor) * ProcessScore; 0 if ruined
		bool bHazard = false;       // any step set off its hazard
		bool bRuined = false;       // a hazard that ruins the output went off: inputs are used, nothing is made
		float OutputAmount = 0.f;
		float ByproductAmount = 0.f;
		float WorkMinutes = 0.f;    // after the crafter's skill
		float XpGained = 0.f;
		float Grip = 1.f;           // how much of each performed step's width the hands and the tool left: steadiness times ToolShare
		bool bFromNotes = false;    // repeated from the notebook, without the hands-on steps (RecipeNotebook.h)
	};

	// Whether a craft can start.
	enum class ECraftCheck : std::uint8_t
	{
		Ok,
		NoSteps,      // a broken recipe row
		NotLearned,   // this player doesn't know the recipe yet
		NotAtStation,
		NoTool,
		MissingInput, // not enough of an input to hand
		NoOrder,      // a recipe that weighs to an order, with no order size
		NotMastered   // from the notebook only: not made well by hand often enough yet (RecipeNotebook.h)
	};

	// What the game found around the player when they started.
	struct FCraftContext
	{
		bool bKnowsRecipe = false;         // Knows in RecipeLearning.h, for this player
		bool bAtStation = false;           // true also for recipes with no station
		bool bHasTool = false;             // true also for recipes with no tool
		float InputsOnHand[MaxInputs] = {};
		float OrderGrams = 0.f;            // for recipes that weigh to an order
	};

	// What a scale or gauge may show of a step's window at a skill level (G30).
	struct FReveal
	{
		bool bShowsEdges = false;   // where the step starts to score at all
		bool bShowsPerfect = false; // where it scores full marks
	};

	ECraftCheck CheckCanCraft(const FRecipe& Recipe, const FCraftContext& Context);

	// How much of input 0 or 1 one craft uses: its amount, or the order's grams for the weighed input.
	float InputNeeded(const FRecipe& Recipe, int Input, float OrderGrams);

	// Whether any step takes its target from the order.
	bool WeighsToOrder(const FRecipe& Recipe);

	// In-game minutes the work takes at a skill level.
	float WorkMinutesAt(const FRecipe& Recipe, const FRules& Rules, int Level);

	// Skill and practice.
	bool IsMeasured(EControl Control);
	float XpForLevel(const FRules& Rules, int Level); // total practice to reach Level
	int SkillLevel(const FRules& Rules, float Xp);
	int SkillLevelOf(const FCrafter& Crafter, const FRules& Rules, ESkill Skill);
	FReveal RevealFor(const FRules& Rules, int Level);

	// How much a step's widths stretch: 1 for a measurement, otherwise realism, skill, steady hands and
	// the tool. ToolShare is how much of its job the recipe's Tool still does (GearSim::EffectShare):
	// 1 as new, less when it is worn or sticky (C9). A readout that marks the window uses the same number.
	float WindowMultiplier(const FRules& Rules, EControl Control, int Level, float Steadiness, float ToolShare = 1.f);

	// The step's target for this craft.
	float TargetFor(const FStep& Step, float OrderGrams);

	// Scores one hands-on result against a step's window, stretched by Multiplier.
	FStepResult ScoreStep(const FStep& Step, float Value, float Target, float Multiplier);

	// Runs a whole craft. Values holds one hands-on result per step, in step order;
	// missing values count as 0. ToolShare is as in WindowMultiplier. Doesn't change the crafter
	// or the tool: see AddPractice and GearSim::Use.
	FCraftResult Craft(const FRecipe& Recipe, const FRules& Rules, const FCrafter& Crafter,
		const float* Values, int ValueCount, float OrderGrams, float ToolShare = 1.f);

	// Gives the crafter the practice from a craft. Returns their new level in the recipe's skill.
	int AddPractice(FCrafter& Crafter, const FRecipe& Recipe, const FRules& Rules, const FCraftResult& Result);

	// ---------------------------------------------------------------------------
	// Version one: the scale and the bags (features 9 and 10)

	// A small, fast random number generator. The server seeds it, so the same seed
	// always gives the same grabs.
	struct FRandom
	{
		std::uint32_t State = 0x9E3779B9u;
	};
	FRandom SeededRandom(std::uint32_t Seed);
	float NextUnit(FRandom& Random); // 0 to just under 1

	// What a scale shows for a true weight: the nearest whole step, never below 0. One that has
	// drifted (GearSim::ScaleDrift) adds its drift first, but sets itself to zero on an empty pan,
	// so only something of a known weight gives it away.
	float ScaleReading(float TrueGrams, float StepGrams, float DriftGrams = 0.f);

	// How much the player grabs at once: a handful to fill a big bag, a pinch to get
	// close, a crumb for the last tenth of a gram.
	enum class EGrab : std::uint8_t
	{
		Handful,
		Pinch,
		Crumb
	};

	// The size of one grab.
	float GrabSize(const FRules& Rules, EGrab Grab, FRandom& Random);

	// Buds on the scale pan. They stay part of their batch until the bag is sealed, so the pan
	// should never hold more than its batch has. The pan's own grabs keep to that: they settle
	// the pan first. Anything else
	// that shrinks the batch doesn't know about the pan: the other player's hands in the jar, a
	// burp, hours of drying. See SettlePan.
	struct FPan
	{
		float TrueGrams = 0.f;
	};

	// Lowers the pan to what its batch still has, when the batch has shrunk under it. Returns the
	// grams that came off the pan: 0 when the batch covers it. AddToPan, TakeFromPan, ReadPan and
	// SealBag call it themselves. Call it after anything else changed the batch (emptying it and
	// filling it again too), or read the scale with ReadPan, so the scale never shows buds that are gone. Whoever else takes
	// from the batch may take GramsLeftOffPan at most: the buds on the pan are spoken for. A pan
	// that isn't a real number settles to empty.
	float SettlePan(FPan& Pan, const PlantSim::FBatch& Batch);

	// Grams of the batch not already on the pan.
	float GramsLeftOffPan(const PlantSim::FBatch& Batch, const FPan& Pan);

	// What the scale shows: settles the pan, then ScaleReading.
	float ReadPan(FPan& Pan, const PlantSim::FBatch& Batch, float StepGrams, float DriftGrams = 0.f);

	// Drops a grab from the batch onto the pan. Returns the grams added, which is less
	// than the grab when the batch runs out.
	float AddToPan(FPan& Pan, const PlantSim::FBatch& Batch, const FRules& Rules, EGrab Grab, FRandom& Random);

	// Takes a grab off the pan, back to the batch. Returns the grams taken.
	float TakeFromPan(FPan& Pan, const PlantSim::FBatch& Batch, const FRules& Rules, EGrab Grab, FRandom& Random);

	enum class EBagVerdict : std::uint8_t
	{
		Exact,
		Light,
		Heavy
	};

	// A sealed bag. Lives on the server; clients see the label and ShownGrams.
	struct FBag
	{
		float TrueGrams = 0.f;              // what is really in it
		float ShownGrams = 0.f;             // what the scale read when it was sealed
		float TargetGrams = 0.f;            // the order it was made for
		EBagVerdict Verdict = EBagVerdict::Exact;
		float SmellReductionPercent = 0.f;  // from the packaging that sealed it
		PlantSim::FQuality Quality;         // the batch's report card when sealed; WeightGrams is this bag's
	};

	// Exact within ExactBand of the target, otherwise light or heavy.
	EBagVerdict VerdictFor(float TrueGrams, float TargetGrams, float ExactBand);

	// Seals what is on the pan into a bag: takes exactly those grams out of the batch,
	// and empties the pan. Uses the weigh step's PerfectBand as the exact band. The verdict
	// goes by what is really in the bag, so a scale that has drifted can't make a light bag exact.
	// Returns false, sealing nothing and leaving the batch alone, if the pan is empty or the buds
	// are still too wet to sell (PlantSim::FQuality::bReadyToSell): fresh-cut buds weigh four
	// times what they do dry, and nobody pays for the water. Ask before the player starts weighing.
	// It settles the pan first (SettlePan), so after a false the pan can hold less than before.
	// If settling makes the scale show less than it did when SealBag was called, nothing is sealed
	// either: show the new reading and let the player decide. SealBag only sees what changed since
	// the pan last settled. Over a network the request to seal has to carry the reading the player
	// was looking at, and the server refuses it when its scale shows another (docs/multiplayer.md).
	bool SealBag(FPan& Pan, PlantSim::FBatch& Batch, const PlantSim::FRules& PlantRules, const FStep& WeighStep,
		float TargetGrams, float ScaleStepGrams, float SmellReductionPercent, FBag& OutBag, float ScaleDriftGrams = 0.f);
}
