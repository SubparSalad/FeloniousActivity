// Strains and genetics, in plain C++. See StrainGenetics.h for the overview.
// No Unreal headers here: this file also builds in the automated tests.
//
// Randomness comes from a small generator seeded by each seed's id, using only
// adding and multiplying, so the same seed id gives the same plant every time.

#include "Growing/StrainGenetics.h"

#include "Core/PresetRows.h"
#include "Growing/StrainGeneticsColumns.h"

#include <algorithm>
#include <cmath>

namespace PlantSim
{
	namespace
	{
		float Clamp01(float Value)
		{
			return Value < 0.f ? 0.f : (Value > 1.f ? 1.f : Value);
		}

		float ClampTo(float Value, float Min, float Max)
		{
			return Value < Min ? Min : (Value > Max ? Max : Value);
		}

		// SplitMix64: a tiny, well-tested random number generator.
		std::uint64_t Scramble(std::uint64_t Value)
		{
			Value += 0x9E3779B97F4A7C15ull;
			Value = (Value ^ (Value >> 30)) * 0xBF58476D1CE4E5B9ull;
			Value = (Value ^ (Value >> 27)) * 0x94D049BB133111EBull;
			return Value ^ (Value >> 31);
		}

		std::uint64_t Combine(std::uint64_t A, std::uint64_t B)
		{
			return Scramble(A ^ Scramble(B));
		}

		struct FRandom
		{
			std::uint64_t State = 0;

			explicit FRandom(std::uint64_t Seed) : State(Scramble(Seed)) {}

			std::uint64_t Next()
			{
				State += 0x9E3779B97F4A7C15ull;
				std::uint64_t Value = State;
				Value = (Value ^ (Value >> 30)) * 0xBF58476D1CE4E5B9ull;
				Value = (Value ^ (Value >> 27)) * 0x94D049BB133111EBull;
				return Value ^ (Value >> 31);
			}

			// 0 up to (not including) 1, in steps of 1/16777216, exact in a float.
			float Unit()
			{
				return static_cast<float>(Next() >> 40) * (1.f / 16777216.f);
			}

			// About -3 to 3, bell-shaped, average 0 and standard deviation 1: the sum of
			// three even draws from -1 to 1. No outliers beyond 3.
			float Bell()
			{
				return (Unit() * 2.f - 1.f) + (Unit() * 2.f - 1.f) + (Unit() * 2.f - 1.f);
			}

			bool Chance(float Probability)
			{
				return Unit() < Probability;
			}

			int Below(int Count)
			{
				return Count > 0 ? static_cast<int>(Next() % static_cast<std::uint64_t>(Count)) : 0;
			}
		};

		// The allowed range of a strain number, from PlantModelColumns.h, so an
		// expressed strain always passes the same checks as a data table row.
		void RangeOf(float FStrain::*Member, float& OutMin, float& OutMax)
		{
			for (const TNumberColumn<FStrain>& Column : StrainNumberColumns)
			{
				if (Column.Member == Member)
				{
					OutMin = Column.Min;
					OutMax = Column.Max;
					return;
				}
			}
			OutMin = 0.f;
			OutMax = 1e9f;
		}

		float Spread(const FGeneticsRules& Rules, int Trait)
		{
			const float Value = Rules.*(TraitColumns[Trait].Spread);
			return Value > 0.f ? Value : 0.f;
		}

		// How far one gene copy strays from its slot's value, for a trait that spreads
		// by Share at Stability 0. A trait averages 2 x GeneSlots copies, which
		// narrows the spread by the square root of that count, so each copy strays
		// that much further.
		float CopySpread(float StrainValue, float Share)
		{
			return std::fabs(StrainValue) * Share * std::sqrt(static_cast<float>(2 * GeneSlots));
		}

		// A strain's own pattern: what each slot of a trait holds in every settled seed of it.
		// The slots stray from the strain's number and average to it.
		void StrainPattern(std::uint64_t LineId, int Trait, float StrainValue, float Stray, float (&OutSlots)[GeneSlots])
		{
			FRandom Pattern(Combine(LineId, static_cast<std::uint64_t>(Trait)));
			float Sum = 0.f;
			for (float& Slot : OutSlots)
			{
				Slot = Pattern.Bell();
				Sum += Slot;
			}
			const float Mean = Sum / static_cast<float>(GeneSlots);
			for (float& Slot : OutSlots)
			{
				Slot = StrainValue + Stray * (Slot - Mean);
			}
		}

		float MeanCopy(const FGenome& Genome, int Trait)
		{
			float Sum = 0.f;
			for (int Slot = 0; Slot < GeneSlots; ++Slot)
			{
				Sum += Genome.Copies[Trait][Slot][0] + Genome.Copies[Trait][Slot][1];
			}
			return Sum / static_cast<float>(2 * GeneSlots);
		}

		// How far a parent's two copies of a trait lie apart: the squared gaps, summed over its slots.
		float CopyGaps(const FGenome& Genome, int Trait)
		{
			float Sum = 0.f;
			for (int Slot = 0; Slot < GeneSlots; ++Slot)
			{
				const float Gap = Genome.Copies[Trait][Slot][0] - Genome.Copies[Trait][Slot][1];
				Sum += Gap * Gap;
			}
			return Sum;
		}

		// How alike the seeds of a cross come out, on the same scale as a packet's Stability
		// (1 is all the same, 0 is as mixed as a strain with Stability 0). A parent hands over
		// one of its two copies in every slot, so only slots where its copies differ make its
		// seeds differ, and a small difference matters less than a big one.
		float EvennessOfCross(const FGenome& Mother, const FGenome& Father, const FGeneticsRules& Rules)
		{
			float Mixed = 0.f;
			int Traits = 0;
			for (int Trait = 0; Trait < TraitCount; ++Trait)
			{
				const float Value = 0.5f * (MeanCopy(Mother, Trait) + MeanCopy(Father, Trait));
				const float Stray = CopySpread(Value, Spread(Rules, Trait));
				if (Stray <= 0.f)
				{
					continue; // the same in every plant of a strain
				}
				// One of two copies, picked at random, varies by a quarter of the squared gap. A strain
				// with Stability 0 varies by Stray squared in each of its 2 x GeneSlots copies.
				const float Gaps = 0.25f * (CopyGaps(Mother, Trait) + CopyGaps(Father, Trait));
				Mixed += Gaps / (static_cast<float>(2 * GeneSlots) * Stray * Stray);
				++Traits;
			}
			return Traits > 0 ? Clamp01(1.f - Mixed / static_cast<float>(Traits)) : Clamp01(0.5f * (Mother.FounderStability + Father.FounderStability));
		}

		float DominanceOf(EScent Scent, const FGeneticsRules& Rules)
		{
			switch (Scent)
			{
			case EScent::PepperyCitrus:
				return Rules.DominancePepperyCitrus;
			case EScent::EarthyPine:
				return Rules.DominanceEarthyPine;
			case EScent::FruityHerbal:
				return Rules.DominanceFruityHerbal;
			}
			return 0.f;
		}

		EScent ShownScent(const FGenome& Genome, const FGeneticsRules& Rules, FRandom& Random)
		{
			const EScent First = Genome.ScentCopies[0];
			const EScent Second = Genome.ScentCopies[1];
			if (First == Second)
			{
				return First;
			}
			const float FirstDominance = DominanceOf(First, Rules);
			const float SecondDominance = DominanceOf(Second, Rules);
			if (FirstDominance != SecondDominance)
			{
				return FirstDominance > SecondDominance ? First : Second;
			}
			return Random.Chance(0.5f) ? First : Second;
		}

		// One scent copy of an unsettled seed: the strain's own scent or the one on its
		// other side, as likely as each other. Anything at all when nobody knows the other side.
		EScent UnsettledScent(const FStrainLine& Line, FRandom& Random)
		{
			if (Line.bHidesAnyScent)
			{
				return static_cast<EScent>(Random.Below(ScentCount));
			}
			return Random.Below(2) == 0 ? Line.Scent : Line.HiddenScent;
		}

		void RollLuck(FPlantGenes& Genes, FRandom& Random)
		{
			for (int Trait = 0; Trait < TraitCount; ++Trait)
			{
				Genes.Luck[Trait] = Random.Bell();
			}
		}

		bool IsFloweringStage(EStage Stage)
		{
			return Stage == EStage::Flowering || Stage == EStage::Ripe || Stage == EStage::Overripe;
		}

		bool Autoflowers(const FGenome& Genome)
		{
			return Genome.AutoflowerCopies[0] && Genome.AutoflowerCopies[1];
		}

		// What flowering by age leaves of a trait: AutoflowerYieldShare of the harvest, and all of the rest.
		float AgeShare(const FGeneticsRules& Rules, int Trait)
		{
			const bool bShrinks = Trait == static_cast<int>(ETrait::MaxDryYieldGrams) && Rules.AutoflowerYieldShare > 0.f;
			return bShrinks ? Rules.AutoflowerYieldShare : 1.f;
		}
	}

	bool StrainGeneticsOn(const FGeneticsRules& Rules, int DemoVersion)
	{
		return Rules.bStrainGenetics && Rules.Version >= 1 && PresetRows::InPlay(Rules.Version, DemoVersion);
	}

	std::uint64_t LineIdFor(const char* RowName)
	{
		// FNV-1a over the row name's bytes.
		std::uint64_t Hash = 0xCBF29CE484222325ull;
		for (const char* Char = RowName; Char != nullptr && *Char != '\0'; ++Char)
		{
			Hash ^= static_cast<std::uint64_t>(static_cast<unsigned char>(*Char));
			Hash *= 0x100000001B3ull;
		}
		return Hash;
	}

	std::uint64_t SeedIdFor(std::uint64_t LotId, int Index)
	{
		return Combine(LotId, static_cast<std::uint64_t>(static_cast<std::int64_t>(Index)));
	}

	FPlantGenes NightGenes(const FStrainLine& Line, const FGeneticsRules& Rules, std::uint64_t SeedId)
	{
		return Line.Strain.FloweringType == EFloweringType::Photoperiod ? SeedFromStrain(Line, Rules, SeedId) : FPlantGenes();
	}

	FPlantGenes SeedFromStrain(const FStrainLine& Line, const FGeneticsRules& Rules, std::uint64_t SeedId)
	{
		FPlantGenes Genes;
		Genes.Line = Line.Strain;
		Genes.Scent = Line.Scent;
		if (!Rules.bStrainGenetics)
		{
			return Genes; // exactly the strain row, and female
		}

		Genes.bHasGenome = true;
		FGenome& Genome = Genes.Genome;
		const float Stable = Clamp01(Line.Strain.Stability / 100.f);
		// Where packets come true to type, every plant of a packet carries its strain's own
		// numbers and nothing else, so it counts as fully settled. Loose and regular seed takes
		// its chances there like any seed does elsewhere.
		const bool bSteady = Rules.bTrueToType && !Line.bMixed;
		const bool bAuto = Line.Strain.FloweringType == EFloweringType::Autoflower;
		Genome.FounderStability = bSteady ? 1.f : Stable;
		Genes.Evenness = Stable;
		FRandom Random(SeedId);

		for (int Trait = 0; Trait < TraitCount; ++Trait)
		{
			// An autoflower's row says what the small plant gives. Its genes hold what they would
			// give on a full-size one, so that a cross without the gene gets the benefit of them.
			const float Value = Line.Strain.*(TraitColumns[Trait].Strain) / (bAuto ? AgeShare(Rules, Trait) : 1.f);
			const float Share = Spread(Rules, Trait);
			if (Share <= 0.f || bSteady)
			{
				for (int Slot = 0; Slot < GeneSlots; ++Slot)
				{
					Genome.Copies[Trait][Slot][0] = Value;
					Genome.Copies[Trait][Slot][1] = Value;
				}
				continue;
			}

			// The strain's own pattern of slot values: the same for every seed of the
			// strain, different for every strain, and averaging to the strain's number.
			const float Stray = CopySpread(Value, Share);
			float SlotValues[GeneSlots] = {};
			StrainPattern(Line.LineId, Trait, Value, Stray, SlotValues);

			for (int Slot = 0; Slot < GeneSlots; ++Slot)
			{
				const float SlotValue = SlotValues[Slot];
				if (Random.Chance(Stable))
				{
					// A settled slot: both copies match, in every plant of the strain.
					Genome.Copies[Trait][Slot][0] = SlotValue;
					Genome.Copies[Trait][Slot][1] = SlotValue;
				}
				else
				{
					// An unsettled slot: two different copies, different in every seed.
					Genome.Copies[Trait][Slot][0] = SlotValue + Stray * Random.Bell();
					Genome.Copies[Trait][Slot][1] = SlotValue + Stray * Random.Bell();
				}
			}
		}

		Genome.AutoflowerCopies[0] = bAuto;
		Genome.AutoflowerCopies[1] = bAuto;

		if (bSteady || Random.Chance(Stable))
		{
			Genome.ScentCopies[0] = Line.Scent;
			Genome.ScentCopies[1] = Line.Scent;
		}
		else
		{
			Genome.ScentCopies[0] = UnsettledScent(Line, Random);
			Genome.ScentCopies[1] = UnsettledScent(Line, Random);
		}
		Genes.Scent = ShownScent(Genome, Rules, Random);

		Genome.bMale = !Random.Chance(Line.FemaleChancePercent / 100.f) && !bSteady;
		RollLuck(Genes, Random);
		return Genes;
	}

	FPlantGenes SeedFromCross(const FPlantGenes& Mother, const FGenome& Father, bool bFatherSexReversed,
		const FGeneticsRules& Rules, std::uint64_t SeedId)
	{
		FPlantGenes Child;
		Child.Line = Mother.Line;
		Child.Scent = Mother.Scent;
		if (!Mother.bHasGenome)
		{
			return Child; // genetics off: a seed of the mother's strain
		}

		Child.bHasGenome = true;
		FGenome& Genome = Child.Genome;
		const FGenome& Mom = Mother.Genome;
		FRandom Random(SeedId);

		// One copy of every slot from each parent, each picked at random.
		for (int Trait = 0; Trait < TraitCount; ++Trait)
		{
			for (int Slot = 0; Slot < GeneSlots; ++Slot)
			{
				Genome.Copies[Trait][Slot][0] = Mom.Copies[Trait][Slot][Random.Below(2)];
				Genome.Copies[Trait][Slot][1] = Father.Copies[Trait][Slot][Random.Below(2)];
			}
		}
		Genome.AutoflowerCopies[0] = Mom.AutoflowerCopies[Random.Below(2)];
		Genome.AutoflowerCopies[1] = Father.AutoflowerCopies[Random.Below(2)];
		Genome.ScentCopies[0] = Mom.ScentCopies[Random.Below(2)];
		Genome.ScentCopies[1] = Father.ScentCopies[Random.Below(2)];
		Genome.FounderStability = 0.5f * (Mom.FounderStability + Father.FounderStability);
		Child.Evenness = EvennessOfCross(Mom, Father, Rules);
		Child.Scent = ShownScent(Genome, Rules, Random);

		const float FemaleChance = bFatherSexReversed ? Rules.FeminizedFemaleChancePercent : Rules.RegularFemaleChancePercent;
		Genome.bMale = !Random.Chance(FemaleChance / 100.f);
		RollLuck(Child, Random);
		return Child;
	}

	FPlantGenes SeedFromSeededPlant(const FPlantGenes& Mother, const FGeneticsRules& Rules, std::uint64_t SeedId)
	{
		return SeedFromCross(Mother, Mother.bSeeded ? Mother.Father : Mother.Genome, Mother.bFatherSexReversed, Rules, SeedId);
	}

	void TakeStrainPattern(FGenome& Genome, std::uint64_t LineId, const FGeneticsRules& Rules)
	{
		for (int Trait = 0; Trait < TraitCount; ++Trait)
		{
			const float Share = Spread(Rules, Trait);
			const float Value = Genome.Copies[Trait][0][0];
			bool bFlat = Share > 0.f;
			for (const auto& Slot : Genome.Copies[Trait])
			{
				bFlat = bFlat && Slot[0] == Value && Slot[1] == Value;
			}
			if (!bFlat)
			{
				continue; // grown from seed that takes its chances: it has the pattern already
			}
			float SlotValues[GeneSlots] = {};
			StrainPattern(LineId, Trait, Value, CopySpread(Value, Share), SlotValues);
			for (int Slot = 0; Slot < GeneSlots; ++Slot)
			{
				Genome.Copies[Trait][Slot][0] = SlotValues[Slot];
				Genome.Copies[Trait][Slot][1] = SlotValues[Slot];
			}
		}
	}

	float MatchingShare(const FGenome& Genome, const FGeneticsRules& Rules)
	{
		int Slots = 0;
		int Matching = 0;
		for (int Trait = 0; Trait < TraitCount; ++Trait)
		{
			if (Spread(Rules, Trait) <= 0.f)
			{
				continue; // the same in every plant of a strain, so it says nothing about stability
			}
			for (int Slot = 0; Slot < GeneSlots; ++Slot)
			{
				++Slots;
				if (Genome.Copies[Trait][Slot][0] == Genome.Copies[Trait][Slot][1])
				{
					++Matching;
				}
			}
		}
		return Slots > 0 ? static_cast<float>(Matching) / static_cast<float>(Slots) : Clamp01(Genome.FounderStability);
	}

	void RestoreLine(FPlantGenes& Genes, const FStrainLine& Line)
	{
		Genes.Line = Line.Strain;
		if (!Genes.bHasGenome)
		{
			Genes.Scent = Line.Scent;
		}
	}

	FStrain Express(const FPlantGenes& Genes, const FGeneticsRules& Rules)
	{
		if (!Genes.bHasGenome)
		{
			return Genes.Line;
		}

		FStrain Out = Genes.Line;
		const FGenome& Genome = Genes.Genome;
		for (int Trait = 0; Trait < TraitCount; ++Trait)
		{
			float Value = MeanCopy(Genome, Trait) * (Autoflowers(Genome) ? AgeShare(Rules, Trait) : 1.f);
			if (Spread(Rules, Trait) > 0.f)
			{
				Value *= 1.f + Rules.PhenotypeNoise * Genes.Luck[Trait];
			}
			float Min = 0.f;
			float Max = 0.f;
			RangeOf(TraitColumns[Trait].Strain, Min, Max);
			Out.*(TraitColumns[Trait].Strain) = ClampTo(Value, Min, Max);
		}

		Out.FloweringType = Autoflowers(Genome) ? EFloweringType::Autoflower : EFloweringType::Photoperiod;

		// How alike its lot is, which a first cross of two stable strains has plenty of
		// though none of its own copies match.
		Out.Stability = 100.f * Clamp01(Genes.Evenness);

		// Inbreeding costs vigor; a cross of different strains gains some.
		float Vigor = 1.f - Rules.InbreedingVigorLoss * (MatchingShare(Genome, Rules) - Genome.FounderStability);
		if (Genes.bClone)
		{
			Vigor *= Clamp01(Genes.CloneVigor);
		}
		float MinGrowth = 0.f;
		float MaxGrowth = 0.f;
		RangeOf(&FStrain::FrameGrowthPerDay, MinGrowth, MaxGrowth);
		Out.FrameGrowthPerDay = ClampTo(Out.FrameGrowthPerDay * Vigor, MinGrowth, MaxGrowth);

		if (Genes.bClone)
		{
			// A cutting roots instead of sprouting, and it is past the seedling stage sooner.
			float MinDays = 0.f;
			float MaxDays = 0.f;
			RangeOf(&FStrain::GerminationDays, MinDays, MaxDays);
			Out.GerminationDays = ClampTo(Rules.CloneRootDays, MinDays, MaxDays);
			RangeOf(&FStrain::SeedlingDays, MinDays, MaxDays);
			Out.SeedlingDays = ClampTo(Out.SeedlingDays * Clamp01(Rules.CloneSeedlingShare), MinDays, MaxDays);
		}

		if (Genome.bMale)
		{
			Out.MaxDryYieldGrams = 0.f; // males grow pollen sacs, not buds
		}
		else if (Genes.bSeeded)
		{
			// After pollination part of the growth goes into seeds, and the earlier the
			// pollen came, the more potency is lost. The plant's best yield stays what it was,
			// because how full its buds look is measured against it.
			Out.BudGrowthShare = 1.f - Clamp01(Rules.SeededYieldLoss);
			Out.PotencyPercent *= 1.f - Clamp01(Rules.SeededPotencyLoss) * (1.f - Clamp01(Genes.PollinatedAtProgress));
		}
		return Out;
	}

	bool IsMale(const FPlantGenes& Genes)
	{
		return Genes.bHasGenome && Genes.Genome.bMale;
	}

	bool ShowsPollenSacs(const FPlantGenes& Genes, const FPlant& Plant)
	{
		return Genes.bHasGenome && (Genes.Genome.bMale || Genes.bSexReversed) && IsFloweringStage(Plant.Stage);
	}

	bool ShedsPollen(const FPlantGenes& Genes, const FPlant& Plant, const FGeneticsRules& Rules)
	{
		if (ShowsPollenSacs(Genes, Plant) && Plant.FlowerProgress >= Rules.PollenFromFlowerProgress)
		{
			return true;
		}
		// A female that grew male flowers after broken nights sheds once they have opened,
		// sprayed or not.
		return Genes.bHasGenome && !Genes.Genome.bMale && IsFloweringStage(Plant.Stage) && HasOpenMaleFlowers(Plant);
	}

	bool Pollinate(FPlantGenes& Mother, const FPlant& MotherPlant, const FPlantGenes& Father,
		const FPlant& FatherPlant, const FGeneticsRules& Rules)
	{
		if (!Mother.bHasGenome || Mother.Genome.bMale || Mother.bSeeded)
		{
			return false;
		}
		if (MotherPlant.Stage != EStage::Flowering || !ShedsPollen(Father, FatherPlant, Rules))
		{
			return false;
		}
		// Read the father first: a sex-reversed plant can pollinate itself.
		const FGenome Pollen = Father.Genome;
		// Pollen that a female made, sprayed or after broken nights, gives feminized seeds.
		const bool bReversed = !Father.Genome.bMale;
		Mother.bSeeded = true;
		Mother.PollinatedAtProgress = Clamp01(MotherPlant.FlowerProgress);
		Mother.Father = Pollen;
		Mother.bFatherSexReversed = bReversed;
		return true;
	}

	bool SelfSeed(FPlantGenes& Genes, const FPlant& Plant, const FGeneticsRules& Rules)
	{
		return HasOpenMaleFlowers(Plant) && Pollinate(Genes, Plant, Genes, Plant, Rules);
	}

	std::uint32_t AdvancePlantHour(FPlant& Plant, FPlantGenes& Genes, const FGeneticsRules& GeneticsRules, const FRules& Rules,
		const FLight& Light, const FSurroundings& Surroundings)
	{
		const std::uint32_t Events = AdvanceGameHour(Plant, Express(Genes, GeneticsRules), Rules, Light, Surroundings);
		if (IsMale(Genes))
		{
			Plant.BudGrams = 0.f; // a male makes no buds (docs/proposals/your-own-cross.md)
		}
		return SelfSeed(Genes, Plant, GeneticsRules) ? Events | Event::SeededItself : Events;
	}

	int SeedCount(const FPlantGenes& Genes, const FPlant& Plant, const FGeneticsRules& Rules)
	{
		if (!Genes.bSeeded || !(Plant.BudGrams > 0.f) || !(Plant.FlowerProgress > 0.f))
		{
			return 0;
		}
		// Counted as if buds grew evenly over flowering: the share grown since the pollen
		// arrived is the share of flowering since then. Broken nights slow the buds, and a
		// seed that ripens late grows on past the end, so there it is only near.
		const float Progress = Plant.FlowerProgress < 1.f ? Plant.FlowerProgress : 1.f;
		const float SinceShare = Clamp01((Progress - Genes.PollinatedAtProgress) / Progress);
		const float Seeds = Rules.SeedsPerSeededGram * Plant.BudGrams * SinceShare;
		// The harvest is called seeded as soon as seeds slowed its buds (Harvest), and then there is one to find.
		const float Fewest = Rules.SeedsPerSeededGram > 0.f && Plant.TroubleStress[static_cast<int>(ETrouble::Seeded)] > 0.f ? 1.f : 0.f;
		return static_cast<int>(std::max(Fewest, std::floor(Seeds + 0.5f)));
	}

	float SeedRipeness(const FPlantGenes& Genes, const FPlant& Plant, const FGeneticsRules& Rules)
	{
		if (!Genes.bSeeded)
		{
			return 0.f;
		}
		if (!(Rules.SeedRipeDays > 0.f))
		{
			return 1.f;
		}
		// Her progress is the share of her own flowering that is done, and it counts on past
		// ripe. So what it gained since the pollen came, times her flowering days, is how long
		// the seeds have had. Nothing new has to be remembered, or saved.
		const float Days = (Plant.FlowerProgress - Genes.PollinatedAtProgress) * Express(Genes, Rules).FloweringDays;
		return Days > 0.f ? Days / Rules.SeedRipeDays : 0.f;
	}

	int RipeSeedCount(const FPlantGenes& Genes, const FPlant& Plant, const FGeneticsRules& Rules)
	{
		if (!CanHarvest(Plant) || (Genes.bFatherSexReversed && !Rules.bPlayerBreeding))
		{
			return 0;
		}
		return SeedRipeness(Genes, Plant, Rules) >= 1.f ? SeedCount(Genes, Plant, Rules) : 0;
	}

	bool ReverseSex(FPlantGenes& Female, const FPlant& Plant, const FGeneticsRules& Rules)
	{
		if (!Rules.bPlayerBreeding || !Female.bHasGenome || Female.Genome.bMale || Female.bSexReversed)
		{
			return false;
		}
		if (Plant.Stage != EStage::Seedling && Plant.Stage != EStage::Vegetative)
		{
			return false;
		}
		Female.bSexReversed = true;
		return true;
	}

	bool CanTakeClone(const FPlantGenes& Mother, const FPlant& MotherPlant, const FGeneticsRules& Rules)
	{
		return Rules.bStrainGenetics && Mother.bHasGenome && MotherPlant.Stage == EStage::Vegetative
			&& !Autoflowers(Mother.Genome);
	}

	FPlantGenes TakeClone(FPlantGenes& Mother, const FGeneticsRules& Rules)
	{
		FPlantGenes Clone = Mother;
		Clone.bClone = true;
		Clone.CloneVigor = Clamp01(1.f - Clamp01(Rules.TiredMotherVigorLoss) * Clamp01(Mother.MotherFatigue));
		Clone.MotherFatigue = 0.f;
		Clone.bSexReversed = false;
		Clone.bSeeded = false;
		Clone.PollinatedAtProgress = 0.f;
		Clone.Father = FGenome{};
		Clone.bFatherSexReversed = false;

		Mother.MotherFatigue = Clamp01(Mother.MotherFatigue + Rules.CloneFatiguePerCut);
		return Clone;
	}

	void RestMother(FPlantGenes& Mother, const FGeneticsRules& Rules, float BioHours)
	{
		if (BioHours > 0.f)
		{
			Mother.MotherFatigue = Clamp01(Mother.MotherFatigue - Rules.MotherRecoveryPerDay * BioHours / static_cast<float>(HoursPerDay));
		}
	}
}
