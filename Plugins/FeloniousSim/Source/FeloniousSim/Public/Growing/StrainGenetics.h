// Strains and genetics, in plain C++: seeds versus clones, plants of one strain
// that differ from each other, male plants, and crossing two plants.
//
// Like PlantModel.h, this file and StrainGenetics.cpp include no Unreal headers,
// so the automated tests (Plugins/FeloniousSim/Tests) can breed thousands of
// plants in well under a second without the engine.
//
// How it fits the plant model: the plant model grows a plant from an FStrain, the
// numbers of one strain row. With genetics on, every plant gets its own FStrain,
// made from its genes by Express(). Seeds of one strain come out a little
// different from each other, a clone is an exact copy of its mother, and a cross
// mixes the genes of two plants. The plant model itself doesn't change at all.
//
// Genetics arrive in demo version 4 (#288 three strains, #292 male plants, #13
// clones). Breeding on purpose (sex reversal and feminized seeds) is Update 1.
// Each is switched by a row of DT_GeneticsRules. With genetics off, as in
// version one, a plant is exactly its strain row, number for number.
//
// How genes work here, in short:
// - Each strain number (yield, potency, aroma, flowering time...) is a trait
//   made of GeneSlots gene slots. Each slot holds two copies of a gene, one from
//   each parent. The trait is the average of all the copies.
// - A strain row's Stability is the share of slots where its plants' two copies
//   match. Matching slots are the same in every plant of the strain; the others
//   differ from seed to seed. So a stable strain grows plants that are alike, and
//   Bagseed, at 30, grows plants that are all different.
// - Crossing gives each seed one copy per slot from each parent, picked at
//   random. Two stable strains give alike seeds; crossing those seeds again
//   scatters the traits widely, and a few beat both grandparents.
// - How alike a lot of seeds comes out depends on the parents, not on the seeds: a
//   parent whose copies match hands the same gene to every seed. So a plant's
//   Stability, and with it its Consistency score, comes from how far its parents'
//   copies lie apart (Evenness), on the same scale as a strain row's Stability. The
//   share of its own slots that match says how true it will breed.
// - Autoflowering is one recessive gene: a plant autoflowers only with two copies. Such a
//   plant stays small (AutoflowerYieldShare), whatever its other genes promise.
// - Scent family is one gene. The more dominant family shows (DT_GeneticsRules). An
//   unsettled seed of a strain can carry the scent of the strain's other side
//   (HiddenScent in DT_Seeds), and nothing else.
// - Inbreeding costs vigor and crossing distant plants adds some (hybrid vigor).
//
// Every number comes from a strain row, a DT_Seeds row or a DT_GeneticsRules row.

#pragma once

#include "Growing/PlantModel.h"

#include <cstdint>

namespace PlantSim
{
	// Gene slots per trait. The design doc asks for 6 to 10; this is the size of an
	// array, not a balance number. How much each slot matters is set by the spreads
	// in DT_GeneticsRules.
	inline constexpr int GeneSlots = 8;

	// The strain numbers a plant inherits: every number column of DT_PlantStrains
	// except Stability, which follows from the genes themselves.
	enum class ETrait : std::uint8_t
	{
		GerminationDays,
		SeedlingDays,
		VegDays,
		FloweringDays,
		RipeWindowDays,
		FrameGrowthPerDay,
		HeightAtFullFrameCm,
		MaxDryYieldGrams,
		PotencyPercent,
		AromaPotential,
		Hardiness,
		WaterUsePerGameDay,
		FeedUsePerGameDay,
		Count
	};

	inline constexpr int TraitCount = static_cast<int>(ETrait::Count);
	inline constexpr const char* TraitNames[TraitCount] = {
		"GerminationDays", "SeedlingDays", "VegDays", "FloweringDays", "RipeWindowDays", "FrameGrowthPerDay",
		"HeightAtFullFrameCm", "MaxDryYieldGrams", "PotencyPercent", "AromaPotential", "Hardiness", "WaterUsePerGameDay",
		"FeedUsePerGameDay",
	};

	// A strain's smell family. The same three as ScentFamily in DT_Seeds and
	// PreferredScent in DT_Customers (where Any means no preference).
	enum class EScent : std::uint8_t
	{
		PepperyCitrus,
		EarthyPine,
		FruityHerbal
	};

	inline constexpr int ScentCount = 3;
	inline constexpr const char* ScentNames[ScentCount] = { "PepperyCitrus", "EarthyPine", "FruityHerbal" };

	// The genetics rules for one preset: a row of DT_GeneticsRules, with the same
	// row name as the preset's row in DT_PlantRules (VersionOne, Demo, Standard).
	struct FGeneticsRules
	{
		// Switches
		int Version = 0;              // the first demo version that may load this row
		bool bStrainGenetics = false; // plants get their own genes; off means every plant is exactly its strain row
		bool bPlayerBreeding = false; // sex reversal and feminized seeds on purpose (Update 1)
		bool bTrueToType = false;     // a packet's seeds are all female and grow and smell as the packet says, except loose and regular seed (FStrainLine::bMixed); off means each seed takes its chances

		// How far each trait spreads across plants of a strain with Stability 0,
		// as a share of the strain's number (one standard deviation). A strain
		// with Stability S spreads by this times the square root of (1 - S/100).
		// 0 means the trait is the same in every plant of a strain.
		float GerminationDaysSpread = 0.f;
		float SeedlingDaysSpread = 0.f;
		float VegDaysSpread = 0.f;
		float FloweringDaysSpread = 0.f;
		float RipeWindowDaysSpread = 0.f;
		float FrameGrowthPerDaySpread = 0.f;
		float HeightAtFullFrameCmSpread = 0.f;
		float MaxDryYieldGramsSpread = 0.f;
		float PotencyPercentSpread = 0.f;
		float AromaPotentialSpread = 0.f;
		float HardinessSpread = 0.f;
		float WaterUsePerGameDaySpread = 0.f;
		float FeedUsePerGameDaySpread = 0.f;

		// Every seed's own luck: a share of each spreading trait (one standard
		// deviation) that isn't in the genes. Clones keep their mother's luck.
		float PhenotypeNoise = 0.f;

		// Vigor (FrameGrowthPerDay) lost per unit of inbreeding: a plant whose
		// slots match more often than its founding strains' did grows slower, and
		// one that matches less often (a cross of two strains) grows faster.
		float InbreedingVigorLoss = 0.f;

		// The best harvest of a plant that flowers by age, as a share of what the same genes
		// would give on a plant that waits for long nights: it starts to flower on a fixed
		// clock, so it stays small. It comes with the gene, so it can't be bred away. A packet's
		// numbers have it in them already. 1, or 0 where genetics are off: no difference.
		float AutoflowerYieldShare = 0.f;

		// Seeds from a cross
		float RegularFemaleChancePercent = 0.f;   // chance a seed is female when the pollen came from a male
		float FeminizedFemaleChancePercent = 0.f; // chance a seed is female when the pollen came from a sex-reversed female

		// Scent: when a plant carries two different families, the more dominant one
		// shows. Equal numbers: either can show, decided when the seed is made.
		float DominancePepperyCitrus = 0.f;
		float DominanceEarthyPine = 0.f;
		float DominanceFruityHerbal = 0.f;

		// Males and seeded buds (#292). A plant shows its sex as soon as it starts
		// flowering; a male only sheds pollen once it is this far through flowering,
		// which is the player's window to spot and remove it.
		float PollenFromFlowerProgress = 0.f; // 0 to 1: share of flowering before a male sheds pollen
		float SeededYieldLoss = 0.f;          // share of bud growth that goes into seeds once a plant is pollinated
		float SeededPotencyLoss = 0.f;        // potency share lost if pollinated on the first day of flowering, less if later
		float SeedsPerSeededGram = 0.f;       // seeds per gram of buds grown after pollination
		float SeedRipeDays = 0.f;             // biological days from the pollen until her seeds can sprout; 0 means they always can

		// Clones (#13). Days are biological days.
		float CloneRootDays = 0.f;         // a cutting roots in this many days (it replaces sprouting)
		float CloneSeedlingShare = 0.f;    // share of the strain's SeedlingDays a rooted cutting still spends as a seedling
		float CloneFatiguePerCut = 0.f;    // how much each cutting tires the mother, 0 to 1
		float MotherRecoveryPerDay = 0.f;  // tiredness a mother loses per biological day
		float TiredMotherVigorLoss = 0.f;  // vigor share a cutting from a fully tired mother lacks
	};

	// One plant's genes. Plain numbers only, so the save system can store it as is.
	struct FGenome
	{
		// Two copies of every gene slot of every trait, in the trait's own units
		// (grams, days, % THC...). A trait is the average of its 2 x GeneSlots copies.
		// A single copy means nothing by itself and can even be below 0.
		float Copies[TraitCount][GeneSlots][2] = {};

		bool AutoflowerCopies[2] = { false, false }; // autoflowering only shows with both copies
		EScent ScentCopies[2] = { EScent::EarthyPine, EScent::EarthyPine };
		bool bMale = false;

		// The Stability of the strains this plant comes from, 0 to 1: the average of
		// its parents'. Inbreeding and hybrid vigor are measured against it.
		float FounderStability = 0.f;
	};

	// Everything genetic about one growing plant. Lives on the server only, next to
	// the FPlant, and never changes the FPlant itself.
	struct FPlantGenes
	{
		// False when genetics are off: the plant is exactly Line, its strain row.
		bool bHasGenome = false;
		FStrain Line;

		FGenome Genome;
		// 0 to 1: how alike the seeds of this plant's lot are, itself included. The
		// strain's Stability for a bought seed; for a cross, worked out from how far its two
		// parents' copies lie apart. Clones copy it.
		float Evenness = 0.f;
		float Luck[TraitCount] = {}; // this plant's own luck per trait, about -3 to 3; clones copy it
		EScent Scent = EScent::EarthyPine; // the scent family that shows

		// Clones
		bool bClone = false;
		float CloneVigor = 1.f;     // 0 to 1: how strong this cutting started
		float MotherFatigue = 0.f;  // 0 to 1: how tired this plant is from giving cuttings

		// Breeding on purpose (Update 1): a female sprayed with an invented reversal
		// spray grows pollen sacs, and her pollen gives feminized seeds.
		bool bSexReversed = false;

		// Seeded buds: set when pollen reached this plant while it was flowering.
		bool bSeeded = false;
		float PollinatedAtProgress = 0.f; // FPlant::FlowerProgress when the pollen arrived
		FGenome Father;                   // the genes in that pollen
		bool bFatherSexReversed = false;  // the pollen came from a sex-reversed female
	};

	// A strain as a source of seeds: a DT_Seeds row plus the DT_PlantStrains row it grows
	// (its Strain). One strain can be sold as two kinds of seed, feminized and regular.
	struct FStrainLine
	{
		FStrain Strain;                    // the DT_PlantStrains row
		EScent Scent = EScent::EarthyPine; // ScentFamily in DT_Seeds
		// HiddenScent in DT_Seeds: the scent an unsettled seed can carry from the strain's
		// other side. The same as Scent when the strain breeds true for it.
		EScent HiddenScent = EScent::EarthyPine;
		bool bHidesAnyScent = false;       // HiddenScent is Any: nobody knows what is in there
		float FemaleChancePercent = 0.f;   // FemaleChancePercent in DT_Seeds
		// bMixed in DT_Seeds: loose or regular seed, where every seed takes its chances even
		// when packets come true to type (bTrueToType). No other rule reads it.
		bool bMixed = false;
		// LineIdFor(Strain in DT_Seeds), the DT_PlantStrains row, never the packet's own row: a
		// regular and a feminized packet of one strain are the same family.
		std::uint64_t LineId = 0;
	};

	// Whether genetics are on for a build of the given demo version: the row says so
	// and the build is at least the row's Version. A build that finds no row for its
	// preset uses a default FGeneticsRules, which is off.
	bool StrainGeneticsOn(const FGeneticsRules& Rules, int DemoVersion);

	// The genetic fingerprint of a strain, from its row name in DT_PlantStrains. The
	// same name always gives the same fingerprint, on every computer.
	std::uint64_t LineIdFor(const char* RowName);

	// A seed id for seed number Index of a lot (a seed pack, or a seeded harvest).
	// The same lot and index always give the same plant.
	std::uint64_t SeedIdFor(std::uint64_t LotId, int Index);

	// A seed of a strain, as bought or found. With genetics off it is exactly the
	// strain row, female and unscented by genes (Scent is the line's).
	FPlantGenes SeedFromStrain(const FStrainLine& Line, const FGeneticsRules& Rules, std::uint64_t SeedId);

	// The genes the browser game and its session log give a bought seed: only a strain that flowers by
	// its nights gets any, since only there can a grow go wrong in a way that needs them (SelfSeed).
	// One that flowers by age comes back without a genome and grows exactly as its row.
	FPlantGenes NightGenes(const FStrainLine& Line, const FGeneticsRules& Rules, std::uint64_t SeedId);

	// A seed from crossing a mother with pollen carrying Father's genes. Pollen from a
	// sex-reversed female gives feminized seeds. Needs a mother with genes.
	FPlantGenes SeedFromCross(const FPlantGenes& Mother, const FGenome& Father, bool bFatherSexReversed,
		const FGeneticsRules& Rules, std::uint64_t SeedId);

	// A seed from a seeded plant's harvest: a cross with the pollen that reached it.
	FPlantGenes SeedFromSeededPlant(const FPlantGenes& Mother, const FGeneticsRules& Rules, std::uint64_t SeedId);

	// Where packets come true to type (bTrueToType), a packet plant holds its strain's plain
	// numbers and a regular seed of the same strain holds the strain's pattern around them, so
	// a cross of the two looks like one between strangers. This gives a packet plant's genes
	// the pattern, which averages to the same numbers. For crossing two of one bought strain;
	// genes that have a pattern already stay as they are.
	void TakeStrainPattern(FGenome& Genome, std::uint64_t LineId, const FGeneticsRules& Rules);

	// Gives a loaded plant its strain back. A save holds what is this plant's own and never
	// the numbers of its strain row, so call it once after loading, with the row the plant
	// was saved under (its mother's, for a seed from a cross).
	void RestoreLine(FPlantGenes& Genes, const FStrainLine& Line);

	// The plant's own strain numbers, for the plant model: pass the result to
	// AdvanceGameHour, Harvest, LookOf and SmellOf in place of the strain row.
	// Call it again after anything below changes the genes (a cutting, pollen).
	FStrain Express(const FPlantGenes& Genes, const FGeneticsRules& Rules);

	// The share of gene slots whose two copies match, 0 to 1: how true this plant breeds,
	// so how alike its children come out. Not how alike its own lot is: that is Evenness.
	float MatchingShare(const FGenome& Genome, const FGeneticsRules& Rules);

	bool IsMale(const FPlantGenes& Genes);

	// Whether the plant has pollen sacs a player can spot: a male, or a sex-reversed
	// female, from its first day of flowering.
	bool ShowsPollenSacs(const FPlantGenes& Genes, const FPlant& Plant);

	// Whether the plant is shedding pollen right now, so it can seed flowering
	// females in the same room. A female whose male flowers have opened after broken
	// nights sheds too, though she has no sacs to spot (FLook::bMaleFlowers shows hers).
	bool ShedsPollen(const FPlantGenes& Genes, const FPlant& Plant, const FGeneticsRules& Rules);

	// Pollen from Father reaches Mother. Works when Father sheds pollen and Mother is
	// a flowering female that isn't seeded yet. The first pollen wins. Returns true
	// if Mother is now seeded. A plant can pollinate itself if it is sex-reversed.
	// Pollen from any female gives feminized seeds.
	bool Pollinate(FPlantGenes& Mother, const FPlant& MotherPlant, const FPlantGenes& Father,
		const FPlant& FatherPlant, const FGeneticsRules& Rules);

	// Broken nights (docs/proposals/broken-nights.md): a female whose male flowers have
	// opened seeds herself with her own pollen. AdvancePlantHour calls it. Returns true the
	// hour she becomes seeded; false if she already was, or genetics are off for her.
	bool SelfSeed(FPlantGenes& Genes, const FPlant& Plant, const FGeneticsRules& Rules);

	// Runs one in-game hour of a plant that has genes: AdvanceGameHour with her own strain
	// numbers, then her own pollen if her male flowers are open. Returns the Event flags of
	// the hour, with Event::SeededItself the hour her buds start to fill with seeds. With
	// genetics off it is AdvanceGameHour on the strain row and nothing else.
	std::uint32_t AdvancePlantHour(FPlant& Plant, FPlantGenes& Genes, const FGeneticsRules& GeneticsRules, const FRules& Rules,
		const FLight& Light, const FSurroundings& Surroundings = FSurroundings());

	// How many seeds a seeded plant gives at harvest: at least 1 once seeds have slowed its
	// buds, so a harvest called seeded always has one. 0 for a plant that isn't seeded.
	int SeedCount(const FPlantGenes& Genes, const FPlant& Plant, const FGeneticsRules& Rules);

	// How ripe the seeds in her buds are: 0 the hour the pollen came, 1 or more once they
	// can sprout (SeedRipeDays), counted in her own biological days. 0 without seeds. It is
	// what a close look goes by: pale seeds below 1, dark ones from there.
	float SeedRipeness(const FPlantGenes& Genes, const FPlant& Plant, const FGeneticsRules& Rules);

	// How many seeds can be planted if she is cut now: all she has (SeedCount) once they are
	// ripe, and none before, or from a plant that can't be cut (CanHarvest). Seeds a female made with her own or another female's pollen can't be
	// planted until breeding on purpose is on (bPlayerBreeding): the game's choice, not life's.
	int RipeSeedCount(const FPlantGenes& Genes, const FPlant& Plant, const FGeneticsRules& Rules);

	// Sprays a female so she grows pollen sacs (Update 1). Only with breeding on, on
	// a living female with genes that hasn't started flowering. Returns true if done.
	bool ReverseSex(FPlantGenes& Female, const FPlant& Plant, const FGeneticsRules& Rules);

	// Whether a cutting can be taken: a living photoperiod plant with genes, kept in
	// veg. Autoflowers flower by age, so they can't be kept as mothers.
	bool CanTakeClone(const FPlantGenes& Mother, const FPlant& MotherPlant, const FGeneticsRules& Rules);

	// Takes a cutting. The clone has the mother's genes and luck exactly. Each cutting
	// tires the mother, and a cutting from a tired mother starts weaker. Check
	// CanTakeClone first; plant the clone with NewPlant like a seed.
	FPlantGenes TakeClone(FPlantGenes& Mother, const FGeneticsRules& Rules);

	// A mother recovers from giving cuttings. Call with the biological hours that
	// passed (in-game hours times the plant rules' BiologySpeed).
	void RestMother(FPlantGenes& Mother, const FGeneticsRules& Rules, float BioHours);
}
