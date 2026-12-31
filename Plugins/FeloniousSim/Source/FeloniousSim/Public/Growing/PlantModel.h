// The plant growth model, in plain C++.
//
// This file and PlantModel.cpp include no Unreal headers, so the same code
// builds inside the game and in the automated tests (Plugins/FeloniousSim/Tests),
// which run 100 in-game days in well under a second without the engine.
//
// Every balance number arrives through FStrain (one row of DT_PlantStrains) and
// FRules (one row of DT_PlantRules). Nothing in the model itself is a tuning value.
//
// How time works: the game clock calls AdvanceGameHour once per in-game hour.
// Day length (when the lamp is on) follows the in-game clock, while growth,
// drying and curing run on "biological" time, which is the in-game time
// multiplied by FRules::BiologySpeed.

#pragma once

#include <cstdint>

namespace PlantSim
{
	// A unit, not a balance number.
	inline constexpr int HoursPerDay = 24;

	enum class EStage : std::uint8_t
	{
		Seed,       // in the soil, sprouting
		Seedling,   // small and fragile
		Vegetative, // building its frame of stems and leaves
		Flowering,  // growing buds
		Ripe,       // the best time to harvest
		Overripe,   // weight has stopped, potency is fading
		Dead
	};

	enum class EFloweringType : std::uint8_t
	{
		Photoperiod, // starts flowering when the light is cut to short days
		Autoflower   // starts flowering by age, whatever the light
	};

	enum class EBatchStage : std::uint8_t
	{
		Drying, // hanging after harvest
		Curing  // sealed in a jar
	};

	enum class EGrade : std::uint8_t
	{
		Shake,
		Mids,
		Good,
		Loud,
		Exotic
	};

	// One strain's genetics: a row of DT_PlantStrains.
	// "Days" are biological days. "PerGameDay" is per in-game day, whatever the biology speed.
	struct FStrain
	{
		EFloweringType FloweringType = EFloweringType::Autoflower;
		float GerminationDays = 0.f;     // seed to sprout
		float SeedlingDays = 0.f;        // sprout to vegetative
		float VegDays = 0.f;             // autoflower: days of veg before it flowers; photoperiod: the least veg before short days can flip it
		float FloweringDays = 0.f;       // flowering start to ripe, stretch included
		float RipeWindowDays = 0.f;      // how long it stays at its best before it turns overripe
		float FrameGrowthPerDay = 0.f;   // how fast the plant fills out its frame of stems and leaves
		float HeightAtFullFrameCm = 0.f; // height of a full-size plant
		float MaxDryYieldGrams = 0.f;    // dry buds at ripe from a full frame in full light with perfect care
		float PotencyPercent = 0.f;      // the best potency this strain can reach, in % THC
		float AromaPotential = 0.f;      // 0 to 100: the best aroma
		float Stability = 0.f;           // 0 to 100: how alike its plants turn out; becomes Consistency
		float Hardiness = 0.f;           // 0 to 100: share of stress and damage it shrugs off
		float WaterUsePerGameDay = 0.f;  // share of a full pot a full-size plant drinks per in-game day
		float FeedUsePerGameDay = 0.f;   // soil food a full-size, thriving plant eats per in-game day

		// Not a column: Express() (StrainGenetics.h) lowers it once a plant is pollinated.
		float BudGrowthShare = 1.f;      // share of the bud growth that ends up as buds; the rest goes into seeds
	};

	// The rules of biology for one realism preset: a row of DT_PlantRules.
	struct FRules
	{
		// Time
		float BiologySpeed = 0.f; // biological days that pass per in-game day

		// Planting
		float StartWater = 0.f;         // pot water at planting, 0 to 1
		float StartFeed = 0.f;          // soil food at planting
		float SeedlingStartFrame = 0.f; // frame size when the seed sprouts, 0 to 1

		// Water. Pot water runs from 0 (dust dry) to 1 (soaked). Water runs on in-game time.
		float WaterWiltPoint = 0.f;         // at or below this the water score is 0
		float WaterComfortMin = 0.f;        // drier than this starts to hurt
		float WaterComfortMax = 0.f;        // roots kept wetter than this on average start to drown
		float WaterSoggyScore = 0.f;        // water score when the roots stay soaked
		float SoggyAverageGameHours = 0.f;  // how many in-game hours of wetness the roots "remember"
		float SoilDryingPerGameDay = 0.f;   // water the soil loses per in-game day by itself
		float FlushFeedLoss = 0.f;          // share of soil food washed out per full pot of overflow

		// Food
		float FeedStarvedScore = 0.f;   // food score with no food in the soil
		float FeedComfortMin = 0.f;     // less food than this slows the plant
		float FeedComfortMax = 0.f;     // more than this starts to burn
		float FeedBurnMax = 0.f;        // food score is 0 here
		float FeedUseMultiplier = 0.f;  // scales how much plants eat; 0 switches feeding off (demo version one)
		float FeedPerCapful = 0.f;      // soil food one capful of plant food adds

		// Light
		float VegLightHours = 0.f;           // lit hours a day that count as a full day before flowering
		float FlowerLightHours = 0.f;        // lit hours a day that count as a full day in flower
		float FlowerTriggerLightHours = 0.f; // a photoperiod plant flowers after one unbroken night of at least 24 minus this
		float LightStarvationBelow = 0.f;    // daily light below this stresses the plant
		float LowLightStretch = 0.f;         // extra height share a plant grown in total darkness would reach

		// Broken nights (docs/proposals/broken-nights.md), on in-game time. A flowering photoperiod plant
		// must finish a whole night, 24 minus FlowerTriggerLightHours unbroken dark hours, within 24 hours
		// of the end of its last one. Each time it doesn't is a broken night.
		float BrokenNightsToMaleFlowers = 0.f; // broken nights before a fully stable strain grows male flowers; 0 switches the rule off
		float UnstableStrainNightShare = 0.f;  // 0 to 1: share of those nights a strain with Stability 0 needs
		float GoodNightFade = 0.f;             // how much of one broken night a good night undoes
		float MaleFlowersOpenGameDays = 0.f;   // in-game days from male flowers showing to opening, the time to pick them off
		float FullNightTroubleBudGrowth = 1.f; // how fast buds fill while night trouble is full, picked or not; 1 is no slower
		float OpenMaleFlowersBudGrowth = 1.f;  // how fast buds fill once male flowers have opened, for plants without genes; 1 is no slower
		float RoomLightLevel = 0.f;            // what an hour of room light on a plant in the dark is recorded as; 0 means it never reaches the record

		// Stress and health, on in-game time, so the time to react doesn't shrink at high biology speed
		float StressThreshold = 0.f;          // any score below this adds stress
		float DamageThreshold = 0.f;          // any score below this also costs health
		float StressGainPerGameDay = 0.f;     // stress added per in-game day at the worst conditions
		float StressRecoveryPerGameDay = 0.f; // stress that fades per in-game day once things are fixed
		float HealthLossPerGameDay = 0.f;     // health lost per in-game day at the worst conditions (a score of 0)
		float HealthRecoveryPerGameDay = 0.f; // health regained per in-game day in good conditions, slowed by stress

		// Harvest
		float PotencyScorePerPercent = 0.f;    // turns % THC into the 0 to 100 Potency score
		float EarlyHarvestPotency = 0.f;       // share of potency if cut on the first day of flowering
		float OverripePotencyLossPerDay = 0.f; // share of potency lost per day past the ripe window

		// Ripeness worth reading. All 0 leaves strength flat through the ripe window, every
		// seed on the strain's own hour and no hairs to read.
		float AmberPotencyLoss = 0.f;          // share of potency gone if every resin head were amber
		float RipeBudGrowthLoss = 0.f;         // share of the bud growth rate lost once ripe: weight creeps on
		float RipeningSpreadGameHours = 0.f;   // the most in-game hours a seed ripens early or late
		float HairsTurnRipeness = 0.f;         // ripeness (1 is ripe) where the white hairs start to brown
		float HairsBrownRipeness = 0.f;        // ripeness where they have all browned; 0 shows no browning
		float HairsSpreadGameHours = 0.f;      // the most in-game hours a seed's hairs run early or late of its resin
		float PotencyStressPenalty = 0.f;      // potency share lost at full stress through flowering
		float PotencyLowLightPenalty = 0.f;    // potency share lost in total darkness through flowering
		float AromaCareWeight = 0.f;           // how much care in flower decides aroma, 0 to 1
		float LookTrimWeight = 0.f;            // how much trimming decides look, 0 to 1 (the rest is care)
		float DefaultTrimQuality = 0.f;        // trim quality used until the trimming mini-game exists

		// Drying. Moisture is the share of a bud's weight that is water.
		float WetMoisture = 0.f;            // moisture of fresh-cut buds
		float DryMoisture = 0.f;            // moisture when dry enough for the jar
		float MinMoisture = 0.f;            // bone dry
		float IdealDryDays = 0.f;           // days to dry at drying speed 1
		float HarshDryDays = 0.f;           // drying faster than this turns harsh
		float MoldDryDays = 0.f;            // still damp after this many days and mold sets in
		float FastDryAromaKeep = 0.f;       // share of aroma kept by an instant dry
		float OverDryAromaLossPerDay = 0.f; // aroma share lost per day left hanging after it is dry
		float DrySmoothness = 0.f;          // smoothness after a good dry, before curing
		float SellableMaxMoisture = 0.f;    // wetter than this and it can't be sold

		// Curing. Water activity is how damp the air in the jar gets, 0 to 1.
		float JarActivityAtDry = 0.f;       // jar water activity with buds at DryMoisture
		float JarActivityPerMoisture = 0.f; // how much it rises per unit of extra moisture
		float JarMoldActivity = 0.f;        // above this, mold grows
		float JarDryActivity = 0.f;         // below this, the smell fades
		float RoomMoisture = 0.f;           // moisture buds settle at in room air
		float BurpExchange = 0.f;           // share of the gap to RoomMoisture one burp removes
		float CureSmoothnessMax = 0.f;      // smoothness a full cure adds
		float CureHalfDays = 0.f;           // days for half of the curing gain
		float DryJarAromaLossPerDay = 0.f;  // aroma share lost per day in a too-dry jar
		float MoldSafetyLossPerDay = 0.f;   // safety points lost per day of mold

		// How a branch was hung, and the sweat in the jar. The numbers that switch these off are
		// RailDryingSpeed 1, FatBudDrying 0, TouchingMoldPerDay 0, JarDryingPace 1,
		// DampJarMoldPace 1, SweatAtSnap 0 and LidOffAromaLossPerDay 0.
		float RailDryingSpeed = 1.f;        // how fast the rail by the lamp dries, the line being 1
		float UsualHarvestGrams = 0.f;      // bud dry matter a usual harvest has: its buds take IdealDryDays on the line
		float FatBudDrying = 0.f;           // how much longer a fatter harvest takes: 0.5 is half as much longer as it is bigger
		float TouchingMoldPerDay = 0.f;     // days of mold per day that branches touch while still damp
		float SnapDays = 0.f;               // days past dry that a bent stem still snaps, before the buds crumble
		float JarDryingPace = 1.f;          // the fastest a jar with its lid lifted dries, the line being 1
		float DampJarMoldPace = 1.f;        // days of mold per day in a jar that is too damp
		float SweatAtSnap = 0.f;            // damp still inside buds jarred at the snap, in times they can turn soft
		float SweatRisePerDay = 0.f;        // share of the damp inside that reaches the surface per day
		float SweatAirPerDay = 0.f;         // share of the surface damp that leaves per day with the lid off
		float SweatAromaLossPerDay = 0.f;   // aroma share lost per day under a closed lid while soft, for each softening still inside
		float LidOffAromaLossPerDay = 0.f;  // aroma share lost per day with the lid off

		// Smell, on a 0 to 10 scale, before any filter, jar or bag cuts it
		float SmellAtRipe = 0.f;    // smell of a ripe plant, or of drying or jarred buds, with aroma 100
		float SmellVegFactor = 0.f; // share of that smell from a seedling or vegetative plant

		// Quality report: the overall score is the weighted average of the six scores
		float WeightPotency = 0.f;     // weight of Potency in the overall score
		float WeightAroma = 0.f;       // weight of Aroma
		float WeightLook = 0.f;        // weight of Look
		float WeightSmoothness = 0.f;  // weight of Smoothness
		float WeightSafety = 0.f;      // weight of Safety
		float WeightConsistency = 0.f; // weight of Consistency
		float GradeExoticMin = 0.f;    // lowest overall score that grades Exotic
		float GradeLoudMin = 0.f;      // lowest overall score that grades Loud
		float GradeGoodMin = 0.f;      // lowest overall score that grades Good
		float GradeMidsMin = 0.f;      // lowest overall score that grades Mids; below it is Shake
	};

	// A grow lamp's light: from a lamp row.
	struct FLamp
	{
		float LightOutput = 0.f;    // light at the best distance; 1 is full light
		float BestDistanceCm = 0.f; // farther than this, light falls off with the square of the distance
		float BurnDistanceCm = 0.f; // closer than this, the leaves burn
	};

	// The chain a lamp hangs on: from a lamp row. All in centimeters above the soil.
	struct FLampChain
	{
		float StartCm = 0.f;   // where it hangs on day 1
		float LowestCm = 0.f;  // notch 0
		float HighestCm = 0.f; // the top notch
		float NotchCm = 0.f;   // from one notch to the next
	};

	// The light reaching the plant during one in-game hour.
	struct FLight
	{
		float Intensity = 0.f; // 0 is dark, 1 is full light
		float Burn = 0.f;      // 0 is safe, 1 is the lamp touching the leaves
	};

	// What the room around a plant does to it for one hour (GrowRoom.h and GrowProblems.h
	// work it out). Left as it is, it does nothing, which is how a plant lives before demo
	// version 4: without any air, mold or pests.
	struct FSurroundings
	{
		float Condition = 1.f; // 0 to 1: how well it can live with the heat, pests and mold around it
		float WaterUse = 1.f;  // how fast its pot dries, as a multiple of the usual speed
		bool bRoomLight = false; // light from the room reached it at some moment of the hour (DaySim::TakeHour keeps count)
	};

	// What happened during an hour, so the game can react (sounds, messages, events).
	namespace Event
	{
		inline constexpr std::uint32_t None = 0;
		inline constexpr std::uint32_t StageChanged = 1u << 0;
		inline constexpr std::uint32_t Died = 1u << 1;
		inline constexpr std::uint32_t BecameThirsty = 1u << 2; // pot water dropped below the comfort band
		inline constexpr std::uint32_t BecameHungry = 1u << 3;  // soil food dropped below the comfort band
		inline constexpr std::uint32_t NightBroken = 1u << 4;       // a flowering plant's night was too short or interrupted
		inline constexpr std::uint32_t GrewMaleFlowers = 1u << 5;   // broken nights made a female grow male flowers
		inline constexpr std::uint32_t MaleFlowersOpened = 1u << 6; // they opened: the plant now sheds pollen and seeds itself
		inline constexpr std::uint32_t SeededItself = 1u << 7;      // her own pollen reached her buds (AdvancePlantHour, StrainGenetics.h)
	}

	// What went wrong with a grow that a buyer can tell from the bud. The plant counts the stress
	// each one caused, and a harvest remembers the worst. Saved as its number: add new ones at the end.
	enum class ETrouble : std::uint8_t
	{
		None,
		Dry,    // the pot dried out
		Soaked, // the roots sat in water
		Hungry, // short of food
		Burnt,  // too much food, or a lamp too close
		Dim,    // left in the dark
		BrokenNights, // its nights were broken until it grew male flowers: loose buds with leaf in them
		Seeded,       // pollen reached it. A harvest names this before any other
		Count
	};
	inline constexpr int TroubleCount = static_cast<int>(ETrouble::Count);

	// One growing plant. Lives on the server only.
	struct FPlant
	{
		EStage Stage = EStage::Seed;
		float AgeHours = 0.f;        // biological hours since planting
		float StageHours = 0.f;      // biological hours in the current stage
		float Frame = 0.f;           // 0 to 1: how much of a full-size plant it has built (sets its height)
		float BudGrams = 0.f;        // dry weight of its buds
		float FlowerProgress = 0.f;  // 0 when flowering starts, 1 at ripe for a middle seed (see Ripeness)
		float Water = 0.f;           // pot water, 0 to 1
		float RootWetness = 0.f;     // the pot water the roots have felt lately (an average)
		float Feed = 0.f;            // soil food
		float Health = 1.f;          // 0 to 1; the plant dies at 0
		float Stress = 0.f;          // 0 to 1; fades slowly after a problem is fixed
		float TipBurn = 0.f;         // 0 to 1; burnt leaf tips from a close lamp or too much food. The tips curl as well as turn brown
		float Legginess = 0.f;       // 0 to 1: how short of light it has been while growing; makes it stretch
		float GrowthHours = 0.f;     // biological hours spent building its frame, for Legginess

		// Broken nights while flowering. Trouble builds with each one and fades with good nights.
		int NightHours = 0;           // in-game hours since its last whole night; at 24 that was a broken night. NightHoursWaiting until the count starts
		float NightTrouble = 0.f;     // 0 to 1; at 1 the plant grows male flowers
		bool bMaleFlowers = false;    // it has male flowers among its buds
		float MaleFlowersOpen = 0.f;  // 0 to 1: how close they are to opening; at 1 they shed pollen

		// Light the plant got in each of the last 24 in-game hours.
		float LightHistory[HoursPerDay] = {};
		int LightHistoryNext = 0;
		int LightHoursRecorded = 0;

		// Scores from the last hour, for the look and for meters.
		float LastWaterScore = 1.f;
		float LastFeedScore = 1.f;
		float LastDailyLight = 0.f;

		// Running totals over flowering, which decide quality at harvest.
		float FlowerStatHours = 0.f;
		float FlowerCareSum = 0.f;
		float FlowerStressSum = 0.f;
		float FlowerLightSum = 0.f;

		// Stress each trouble has added since it began to flower, by ETrouble (None stays 0). Broken
		// nights and seeds don't stress it: theirs is the days of bud growth they cost.
		float TroubleStress[TroubleCount] = {};

		// -1 to 1: this seed ripens early (below 0) or late. 0 until RollRipening.
		float RipenShift = 0.f;
	};

	// What a client needs to draw the plant. Everything else stays on the server.
	struct FLook
	{
		EStage Stage = EStage::Seed;
		float Size = 0.f;         // 0 to 1
		float HeightCm = 0.f;
		float BudFill = 0.f;      // 0 to about 1: bud mass against the strain's best
		float Droop = 0.f;        // 0 to 1: too dry or too wet
		float Yellowing = 0.f;    // 0 to 1: poor health or hunger
		float TipBurn = 0.f;      // 0 to 1: leaf tips curl up and turn brown. The curl has to show, not only the color
		float Legginess = 0.f;    // 0 to 1: long, thin stems from too little light
		bool bMaleFlowers = false;   // a few male flowers among the buds, from broken nights
		float MaleFlowersOpen = 0.f; // 0 to 1: how swollen they are; open and shedding pollen at 1
		bool bNightLeaves = false;   // new leaf among the buds: its nights were broken, and good ones haven't undone it yet
		bool bWaitingForNight = false; // two white hairs where a leaf meets the stem: old enough to flower, and only a whole night is missing
		float WaterLevel = 0.f;   // 0 to 1: how heavy the pot feels
		float ClearShare = 1.f;   // trichome colors under a loupe; the three add up to 1
		float CloudyShare = 0.f;
		float AmberShare = 0.f;
		float BrownHairShare = 0.f; // 0 to 1: hairs turned from white to orange-brown. They turn before the resin does
	};

	// A harvested batch, drying or curing. Lives on the server only.
	struct FBatch
	{
		EBatchStage Stage = EBatchStage::Drying;
		float DryGrams = 0.f;      // weight of the plant matter with no water at all
		float Moisture = 0.f;      // share of the current weight that is water
		float PotencyPercent = 0.f; // % THC, fixed at harvest
		float Care = 0.f;          // 0 to 1: average care through flowering
		float AromaPotential = 0.f;
		float Consistency = 0.f;
		float TrimQuality = 0.f;   // 0 to 1

		float DryingHours = 0.f;
		float DryProgress = 0.f;   // 0 at harvest, 1 when dry enough for the jar
		float DaysToDry = -1.f;    // set when it first got dry; negative until then
		float DrySmoothnessScore = -1.f; // set when it first got dry; negative until then
		float AromaKeep = 1.f;     // share of aroma not yet lost
		float MoldDays = 0.f;      // days spent in conditions where mold grows, and mold it brought from the plant
		float CureHours = 0.f;     // hours in the jar with the lid on
		float Taint = 0.f;         // 0 to 100: points of safety and smoothness lost to what was sprayed on it (GrowProblems.h)

		// What the grow was like, for what a buyer says about it.
		float CutRipeness = -1.f;                  // 1 anywhere in the ripe window (the seed's own hour included), under 1 cut early, over 1 left too long. Below 0: not known
		ETrouble WorstTrouble = ETrouble::None;    // the trouble that stressed the plant most
		float WorstTroubleStress = 0.f;            // how much stress that trouble added, so a passing one can be left unmentioned
		float Light = -1.f;                        // the average light its buds got, 1 is all they can use. It weakens a bud long before it's a trouble. Below 0: not known
		float AmberLoss = 0.f;                     // share of the strain's full strength the amber resin heads had taken at the cut (AmberPotencyLoss). 0 where amber costs nothing

		// Where and how it hangs.
		bool bOnRail = false;      // on the rail by the lamp (RailDryingSpeed), not on the line
		float Touching = 0.f;      // 0 to 1: the share of its branches that touch
		float Thickness = 1.f;     // how much longer its buds take to dry than a usual harvest's

		// The sweat: damp on the surface of jarred buds, apart from their weight.
		float Sweat = 0.f;         // on the surface; from 1 up the buds feel soft
		float SweatInside = 0.f;   // damp still to come out from inside
		bool bLidOff = false;
		bool bAired = false;       // whether the lid has been lifted since the jar was filled
	};

	// What bending a stem on the line tells you.
	enum class EStemSign : std::uint8_t
	{
		Bends,   // still damp inside
		Snaps,   // dry: take it down
		Crumbles // left too long
	};

	// What lifting a lid tells you.
	enum class EJarSign : std::uint8_t
	{
		Crisp,
		Soft, // the sweat: air it
		Fog   // jarred too damp: it belongs back on the line
	};

	// The batch's report card.
	struct FQuality
	{
		float PotencyPercent = 0.f; // what a lab test would read, in % THC
		float Potency = 0.f;
		float Aroma = 0.f;
		float Look = 0.f;
		float Smoothness = 0.f;
		float Safety = 0.f;
		float Consistency = 0.f;
		float Overall = 0.f;
		EGrade Grade = EGrade::Shake;
		bool bReadyToSell = false;
		float WeightGrams = 0.f;

		// The batch's memory of its grow, so a sealed bag carries it to the door.
		float CutRipeness = -1.f;
		ETrouble WorstTrouble = ETrouble::None;
		float WorstTroubleStress = 0.f;
	};

	// Light from a lamp at a distance from the top of the plant. A lamp or a distance
	// that isn't a real number gives no light.
	FLight LightAtCanopy(const FLamp& Lamp, bool bLampOn, float DistanceCm);

	// Whether every number of a lamp and its height above the soil is a real number.
	// The game refuses any other lamp, so one bad number can't break the pot or its save.
	bool IsUsableLamp(const FLamp& Lamp, float HeightAboveSoilCm);

	// The notch a lamp hangs on when the room starts, 0 being the lowest: the one nearest the
	// height it was left at, or its day-1 notch when no lamp was ever hung there. A pot that was
	// never told about a lamp says 0 cm, which is a lamp lying on the soil, so 0 counts as never.
	// Always a notch the chain has, also when the chain in the data got shorter since.
	int LampStartNotch(const FLampChain& Chain, float LeftAtCm);

	// How high a lamp hangs after moving this many notches up, or down when negative. It stops
	// at the ends of its chain. Gear that doesn't hang stays where it is.
	float LampHeightAfter(const FLampChain& Chain, float HangsAtCm, int Notches);

	// A seed, just planted.
	FPlant NewPlant(const FRules& Rules);

	// Settles whether this seed ripens early or late, from a random number 0 to 1 that the
	// server or game rolls when it goes in. Does nothing under rules with no spread, and a
	// roll that isn't a real number counts as the middle one.
	void RollRipening(FPlant& Plant, const FRules& Rules, float Roll);

	// How ripe the buds are: 1 is at their peak, when the resin heads are all cloudy. It is the
	// flowering progress, less the seed's own head start or delay.
	float Ripeness(const FPlant& Plant, const FStrain& Strain, const FRules& Rules);

	// Runs one in-game hour. Returns the Event flags for what happened. Light that isn't
	// a real number counts as darkness, and surroundings that aren't change nothing.
	std::uint32_t AdvanceGameHour(FPlant& Plant, const FStrain& Strain, const FRules& Rules, const FLight& Light,
		const FSurroundings& Surroundings = FSurroundings());

	// Pours water, as a share of the pot. Water past a full pot drains out and washes out some food.
	// A pour that isn't a real number ("not a number" or infinity) is refused and changes nothing.
	void Water(FPlant& Plant, const FRules& Rules, float PotShare);

	// The most food a pot's soil can hold. It is past any burn level, so nothing is lost
	// in play, and it stops a huge or repeated amount from growing without end.
	inline constexpr float MostSoilFood = 10.f;

	// Adds plant food to the soil, up to MostSoilFood. An amount that isn't a real number is
	// refused and changes nothing.
	void Feed(FPlant& Plant, float Amount);

	// Tips capfuls of the preset's size into the soil; a part of a capful counts for its part.
	void FeedCapfuls(FPlant& Plant, const FRules& Rules, float Capfuls);

	// Broken nights (docs/proposals/broken-nights.md). How much of the way to male flowers one
	// broken night takes this strain, 0 to 1. 0 when the rule doesn't apply: it is switched off,
	// the strain is an autoflower, or the plant is a male (it grows no buds).
	float BrokenNightGain(const FStrain& Strain, const FRules& Rules);

	// One night of a flowering plant has been judged: broken, or good. AdvanceGameHour calls this
	// when the plant completes a whole night, and when 24 in-game hours have passed since the last
	// one without another; the debug room calls it to break a night on purpose. Returns
	// Event::NightBroken, and Event::GrewMaleFlowers if this was the night that filled the trouble.
	// Does nothing to a plant that isn't flowering or that the rule doesn't apply to.
	std::uint32_t NightPassed(FPlant& Plant, const FStrain& Strain, const FRules& Rules, bool bBroken);

	// FPlant::NightHours of a plant whose hours are not counted yet, because there is nothing to
	// count from: it started flowering in the light with no whole night on record, or all it has on
	// record is dark. The count starts with the next lit hour, or with a whole night.
	constexpr int NightHoursWaiting = -1;

	// The unbroken dark hours the plant has had up to now, from its record of the last day: 0 if
	// the newest hour was lit, 24 at most.
	int DarkHoursNow(const FPlant& Plant);

	// True once the plant's male flowers have opened and shed pollen.
	bool HasOpenMaleFlowers(const FPlant& Plant);

	// The player picks the male flowers off before they open. False when there are none or they
	// have opened already. Night trouble stays where it was, so the next broken night brings them back.
	bool PickMaleFlowers(FPlant& Plant);

	// Whether there is anything worth cutting.
	bool CanHarvest(const FPlant& Plant);

	// Cuts the plant. Returns false, and leaves OutBatch alone, if there is nothing to harvest
	// or the trim quality isn't a real number.
	bool Harvest(const FPlant& Plant, const FStrain& Strain, const FRules& Rules, float TrimQuality, FBatch& OutBatch);

	// Runs one in-game hour for a batch. DryingSpeed only matters while drying: 1 is ideal,
	// higher is a hot, dry spot, lower is a cold, damp one. A speed that isn't a real number counts as 0.
	void AdvanceBatchGameHour(FBatch& Batch, const FRules& Rules, float DryingSpeed);

	// Hangs a drying batch: on the line, or on the rail by the lamp, with a share of its branches
	// touching (0 to 1). Can be done again to move it. False, and nothing changes, for a jarred
	// batch or a share that isn't a real number.
	// Leaves a trace in DryingHours, so a saved batch shows it has been hung.
	bool HangBatch(FBatch& Batch, const FRules& Rules, bool bOnRail, float TouchingShare);

	// What a stem of a hanging batch does when bent.
	EStemSign StemSign(const FBatch& Batch, const FRules& Rules);

	// One fresh-cut branch that somebody else grew, to hang and jar. GramsOnceDry is what it weighs
	// at DryMoisture and Quality (0 to 1) is how well it was grown. False, and nothing changes,
	// when either isn't a real number above 0: a preset gives no branch with 0 grams.
	bool GiftBranch(const FStrain& Strain, const FRules& Rules, float GramsOnceDry, float Quality, FBatch& OutBatch);

	// Moves a drying batch into a sealed jar. Jarring it too wet invites mold unless it goes back
	// on the line or its lid is lifted often.
	void MoveToJar(FBatch& Batch, const FRules& Rules);

	// Takes a jar's buds out and hangs them on the line again. Curing starts over.
	bool BackToLine(FBatch& Batch, const FRules& Rules);

	// Takes a jar's lid off, or puts it back. Lifting it counts as one Burp; while it stays off
	// the surface damp leaves, nothing cures and the smell fades. False unless it is in a jar.
	bool SetLid(FBatch& Batch, const FRules& Rules, bool bOff);

	// What the jar shows: fog, soft buds or crisp ones.
	EJarSign JarSign(const FBatch& Batch, const FRules& Rules);

	// Opens a jar for a moment to let damp air out. Opening it over and over never dries the buds
	// faster than JarDryingPace times the line, so a jar can save a damp batch but can't skip the drying.
	void Burp(FBatch& Batch, const FRules& Rules);

	// How damp the air in the jar is, 0 to 1.
	float JarWaterActivity(const FBatch& Batch, const FRules& Rules);

	// Current weight, water included.
	float WeightGrams(const FBatch& Batch);

	// Takes up to Grams of buds (water included) out of the batch, for weighing and
	// bagging. Returns the weight actually taken. What stays keeps its quality.
	float TakeGrams(FBatch& Batch, float Grams);

	// The report card for a batch as it is right now.
	FQuality GradeBatch(const FBatch& Batch, const FRules& Rules);

	// The grade for an overall score.
	EGrade GradeForScore(float Overall, const FRules& Rules);

	// The plant's height, for measuring the lamp distance.
	float HeightCm(const FPlant& Plant, const FStrain& Strain, const FRules& Rules);

	// What clients see.
	FLook LookOf(const FPlant& Plant, const FStrain& Strain, const FRules& Rules);

	// How strongly a growing plant smells right now, 0 to 10, before any filter.
	float SmellOf(const FPlant& Plant, const FStrain& Strain, const FRules& Rules);

	// How strongly a batch smells right now, 0 to 10, before any jar, bag or filter.
	float SmellOf(const FBatch& Batch, const FRules& Rules);
}
