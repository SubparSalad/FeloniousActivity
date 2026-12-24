// What goes wrong with a grow, in plain C++: hunger, too much food, food the roots
// can't reach, heat, spider mites, fungus gnats, powdery mildew, bud rot and root rot.
// What causes each, what it looks like, what it costs, and what the player can do.
//
// Like PlantModel.h, this file and GrowProblems.cpp include no Unreal headers, so the
// automated tests (Plugins/FeloniousSim/Tests) can run hundreds of grows in seconds.
//
// All of it arrives in demo version 4, switched by a row of DT_GrowRoomRules. Before
// that nothing here does anything, except one small thing from version 3: a plant cut
// while its pot is still soaked gives a batch with some mold (HarvestFromRoom).
//
// How it works, in short:
// - Nothing is a dice roll. Every problem has a cause the player can find: hot, dry air
//   for spider mites; damp, still air for mold; soil that never dries for gnats and root
//   rot; tap water or too much food for soil the roots can't feed from.
// - Living problems (pests and mold) are always around in tiny amounts. They grow where
//   the air and soil suit them, faster on a stressed plant and slower on a hardy one, and
//   fade where it doesn't suit them. They spread to the room, and the room gives them
//   back to the next plant until somebody cleans it.
// - A problem holds the plant back as much as it is bad (its CareLoss), and the plant
//   model does the rest: whatever is most wrong sets the pace, below a line it stresses
//   the plant, and below another it injures it.
// - Every problem changes the plant's shape, never only its color, so a player who can't
//   tell the colors apart still sees it (docs/demo/settings-and-accessibility.md).
// - The server keeps the real numbers. A client is told what can be seen, and only once it
//   can be seen.
//
// Every number comes from DT_GrowRoomRules, DT_GrowProblems or DT_GrowRemedies. Every
// function takes the rules of the version being played (PlayedRoomRules and
// PlayedProblems), so nothing else here has to ask which version it is.

#pragma once

#include "Growing/GrowRoom.h"
#include "Growing/PlantModel.h"

#include <cstdint>
#include <string>

namespace PlantSim
{
	// Everything that can be wrong with a plant, one per row of DT_GrowProblems, by row name.
	// Saves store the row name, never this number.
	enum class EProblem : std::uint8_t
	{
		Hungry,        // the soil's food has run out
		FeedBurn,      // too much plant food
		PhLockout,     // the soil is too sour or too sweet, so the roots can't use the food in it
		HeatStress,    // too hot
		SpiderMites,   // hot, dry air
		FungusGnats,   // soil that never dries on top
		PowderyMildew, // damp, still air
		BudRot,        // the same, inside full buds
		RootRot,       // roots kept soaked
		None           // no problem: also the number of problems
	};

	inline constexpr int ProblemCount = static_cast<int>(EProblem::None);

	// The row name in DT_GrowProblems, such as "SpiderMites". The game's event for a problem
	// that starts to show is "Grow.Trouble." and this name. "None" for EProblem::None.
	const char* ProblemName(EProblem Problem);

	// The problem with this row name. False if the model knows no such problem.
	bool FindProblem(const std::string& Name, EProblem& OutProblem);

	// How a problem changes the plant's shape. Each has its own, so no two are told apart by color alone.
	enum class ESign : std::uint8_t
	{
		LowerLeafDrop, // the lowest leaves hang, then fall
		TipCurl,       // leaf tips curl up, dry and crisp
		NewLeafTwist,  // new leaves come out twisted and small
		EdgeCurl,      // leaf edges fold up like a taco
		Webbing,       // fine webs between the leaves, and raised pale specks
		Flies,         // tiny flies over the soil
		PowderPatches, // raised white patches, like flour
		FuzzyBud,      // a bud goes soft, sinks in and grows gray fuzz
		WetCollapse,   // hangs limp although the soil is wet
		None           // no sign: also the number of signs
	};

	inline constexpr int SignCount = static_cast<int>(ESign::None);

	// The word in DT_GrowProblems' ShapeSign column. "None" for ESign::None.
	const char* SignName(ESign Sign);

	// The sign with this word. False if the model knows no such sign.
	bool FindSign(const std::string& Name, ESign& OutSign);

	// One problem: a row of DT_GrowProblems. For pests and mold, a day is an in-game day divided by
	// the room's ProblemSpeed, here and in the remedies, so they can keep pace with faster plants.
	struct FProblemRule
	{
		int Version = 0;             // the demo version that adds it. 0: its row didn't load, so it never happens
		ESign Shape = ESign::None;   // how it shows
		bool bLiving = false;        // a pest or a mold: it grows by itself, spreads and stays in the room

		// Speed. A living problem grows like a crowd: slowly, then fast, then it runs out of plant.
		// The others follow their cause: up while it lasts, down when it is fixed.
		float GrowthPerDay = 0.f;    // how fast it gets worse in perfect conditions for it
		float FadePerDay = 0.f;      // how fast it clears when conditions don't suit it

		// What suits it: nothing at "From", perfect at "Full", in a straight line between. "From" can
		// be the higher number, for something that likes it dry. Both 0 means it doesn't care.
		float TempFromC = 0.f;
		float TempFullC = 0.f;
		float HumidityFrom = 0.f;    // 0 to 1
		float HumidityFull = 0.f;
		float WetSoilFrom = 0.f;     // the wetness the roots have felt lately, 0 to 1
		float WetSoilFull = 0.f;
		float StillAirShare = 0.f;   // share of its growth that a good fan takes away
		float NeedsBuds = 0.f;       // it needs buds this full (0 to 1) to do its worst. 0: any leaf will do

		// Where it comes from and where it goes
		float AlwaysAround = 0.f;    // the faint trace of it in every room
		float Sheds = 0.f;           // share of the worst plant's trouble that ends up around the room
		float LingersDays = 0.f;     // days for half of that to go away again

		// What shows
		float SeenFrom = 0.f;        // this bad, anyone who looks can see it
		float LoupeFrom = 0.f;       // this bad, a loupe shows it
		float GoneBelow = 0.f;       // back below this, it counts as cured

		// What it costs
		float CareLoss = 0.f;        // share of the plant's care lost at its worst
		float BudLossPerDay = 0.f;   // share of the buds it destroys a day at its worst
		float HarvestMoldDays = 0.f; // mold a batch starts with if it's cut at its worst, in days of mold
		float HarvestCareLoss = 0.f; // share of the batch's care score (looks and smell) lost if it's cut at its worst
	};

	struct FProblemRules
	{
		FProblemRule Rows[ProblemCount];

		const FProblemRule& Rule(EProblem Problem) const;
	};

	// The problems of the version being played: a row from a later version is left out, so it never happens.
	FProblemRules PlayedProblems(const FProblemRules& Rows, int DemoVersion);

	// One thing the player can do about a problem: a row of DT_GrowRemedies. The code only reads
	// the numbers, so a new remedy is a new row.
	struct FRemedy
	{
		int Version = 0;             // the demo version that adds it. 0: its row didn't load, so it does nothing

		// Share of each living problem it takes away: at once if WorksDays is 0, or else per
		// day for that many days, on every plant in the room (traps and helpful bugs).
		float SpiderMites = 0.f;
		float FungusGnats = 0.f;
		float PowderyMildew = 0.f;
		float BudRot = 0.f;
		float RootRot = 0.f;
		float WorksDays = 0.f;

		float BudsLost = 0.f;        // buds that go with it, as a share of the bud rot cut out
		float Residue = 0.f;         // what it leaves on the plant, 0 to 1
		float FixesPh = 0.f;         // share of the way the soil goes back to its best pH
		float CleansRoom = 0.f;      // share of what is around the room that it removes
	};

	// What is wrong with one plant. Lives on the server, beside its FPlant, and is saved with it.
	struct FPlantTroubles
	{
		float Level[ProblemCount] = {}; // 0 is none, 1 is as bad as it gets
		bool bShows[ProblemCount] = {}; // it can be seen, and the game has been told
		float SoilPh = 0.f;             // 0: not planted in a room with problems
		float Residue = 0.f;            // 0 to 1: leaf spray still on it
	};

	// One closet or tent and what lives in it. Lives on the server and is saved with the game.
	struct FGrowRoom
	{
		FRoomAir Air;
		float PotWaterLost = 0.f;           // what the pots gave off last hour, for the next hour's air
		float Around[ProblemCount] = {};    // how much of each living problem is in the room, off the plants
		float TakenPerDay[ProblemCount] = {}; // traps and helpful bugs at work: share they take a day...
		float WorksDays[ProblemCount] = {};   // ...and how many days they have left
	};

	// A clean closet, with only the traces that are always around.
	FGrowRoom NewGrowRoom(const FRoomRules& RoomRules, const FProblemRules& Problems);

	// A plant just put in fresh soil, with nothing wrong.
	FPlantTroubles NewTroubles(const FRoomRules& RoomRules);

	// One pot in a room, for AdvanceGrowRoom: what goes in, and what came out of the hour.
	struct FRoomPot
	{
		FPlant* Plant = nullptr;
		FPlantTroubles* Troubles = nullptr;
		const FStrain* Strain = nullptr;
		FLight Light;                 // from its lamp this hour

		std::uint32_t Events = 0;     // out: the plant model's Event flags
		std::uint32_t Appeared = 0;   // out: problems that can be seen from this hour on, one bit each (ProblemBit)
		std::uint32_t Cured = 0;      // out: problems that could be seen and are gone
	};

	inline constexpr std::uint32_t ProblemBit(EProblem Problem)
	{
		return Problem == EProblem::None ? 0u : 1u << static_cast<std::uint32_t>(Problem);
	}

	// Runs one in-game hour for a room and every pot in it, in the right order: the air, then
	// each plant, then what is wrong with it, then what it leaves around the room. With grow
	// problems off (before version 4) it only runs each plant, exactly as AdvanceGameHour does.
	void AdvanceGrowRoom(FGrowRoom& Room, FRoomPot* Pots, int PotCount, const FRoomGear& Gear, const FRules& Rules,
		const FRoomRules& RoomRules, const FProblemRules& Problems);

	// How well this plant can live with what is wrong with it right now, and how fast its pot dries.
	FSurroundings SurroundingsOf(const FGrowRoom& Room, const FPlantTroubles& Troubles, const FRoomRules& RoomRules, const FProblemRules& Problems);

	// How well a living problem does on this plant in this room, 0 to 1.
	float SuitsProblem(EProblem Problem, const FGrowRoom& Room, const FPlant& Plant, const FStrain& Strain, const FProblemRules& Problems);

	// Whether the soil is outside the band roots can feed in, 0 (fine) to 1 (no food gets through).
	float PhLockout(float SoilPh, const FRoomRules& RoomRules);

	// ---- What the player does ----

	// Pours water like Water(), and lets the water change the soil. WaterQuality is 0 for tap
	// water and up to 100 for the best (WaterQuality in DT_Equipment).
	void WaterPot(FPlant& Plant, FPlantTroubles& Troubles, const FRules& Rules, const FRoomRules& RoomRules, float PotShare, float WaterQuality);

	// Adds plant food like Feed(). Plant food also turns the soil sour.
	void FeedPot(FPlant& Plant, FPlantTroubles& Troubles, const FRoomRules& RoomRules, float Amount);

	// Uses a remedy on one plant. Traps, helpful bugs and cleaning work on the whole room, so
	// they need no plant: pass null for both.
	void UseRemedy(const FRemedy& Remedy, FGrowRoom& Room, FPlant* Plant, FPlantTroubles* Troubles,
		const FRoomRules& RoomRules, const FProblemRules& Problems);

	// Somebody or something carries a living problem in: clothes from an infested room, or a
	// cutting from a stranger. Amount is 0 to 1.
	void BringIn(FGrowRoom& Room, EProblem Problem, float Amount);

	// ---- What the player sees ----

	// The plant's shape signs, 0 to 1 each, for the ones that can be seen. The server sends
	// these to clients and never FPlantTroubles itself.
	struct FSigns
	{
		float Shape[SignCount] = {};

		float Of(ESign Sign) const;
	};

	FSigns SignsOf(const FPlantTroubles& Troubles, const FProblemRules& Problems);

	// Whether a player who looks closely finds this problem: by eye once it shows, or earlier with a loupe.
	bool CanFind(EProblem Problem, const FPlantTroubles& Troubles, const FProblemRules& Problems, bool bLoupe);

	// ---- From the plant to the customer ----

	// Cuts the plant like Harvest(), and lets what is wrong with it come along: mold, a rough
	// look, and leaf spray that hadn't worn off. From demo version 3 a plant cut while its pot
	// is soaked also gives some mold. In versions 1 and 2 it is exactly Harvest().
	bool HarvestFromRoom(const FPlant& Plant, const FPlantTroubles& Troubles, const FStrain& Strain, const FRules& Rules,
		const FRoomRules& RoomRules, const FProblemRules& Problems, float TrimQuality, FBatch& OutBatch);

	// Runs one in-game hour for a batch like AdvanceBatchGameHour, drying in this room's air. Mold
	// that is already in it spreads while it is damp. Before version 4 it dries at DryingSpeed.
	void AdvanceBatchInRoom(FBatch& Batch, const FRoomAir& Air, const FRules& Rules, const FRoomRules& RoomRules, float DryingSpeed);

	// Goes through a batch bud by bud and throws the moldy ones away. Returns the grams thrown away.
	float PickOver(FBatch& Batch, const FRoomRules& RoomRules);

	// Whether anyone can see that this batch is moldy or unsafe: the moment for Product.Batch.Bad.
	bool IsBadBatch(const FBatch& Batch, const FRules& Rules, const FRoomRules& RoomRules);

	// Whether a jar smells of damp: mold hasn't shown yet, and opening the jar can still save it.
	bool JarSmellsDamp(const FBatch& Batch, const FRules& Rules, const FRoomRules& RoomRules);
}
