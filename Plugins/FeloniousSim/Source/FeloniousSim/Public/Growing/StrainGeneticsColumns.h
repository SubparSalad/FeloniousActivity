// The columns of DT_GeneticsRules, and which strain number each trait is, in plain C++.
//
// Like PlantModelColumns.h: every number column is listed once with a sanity
// range. The automated tests read Data/Growing/DT_GeneticsRules.csv with this list
// and fail if a column is missing, misspelled or out of range, or if
// StrainGeneticsRows.h (the Unreal side) drifts from it. The ranges only catch
// typing mistakes; balance lives in the data table.
//
// Adding a column: add the field to FGeneticsRules in StrainGenetics.h, add a line
// here, add the same name to StrainGeneticsRows.h and StrainGeneticsRows.cpp, and
// add the column to the CSV. The tests say which of those steps is missing.

#pragma once

#include "Growing/PlantModelColumns.h"
#include "Growing/StrainGenetics.h"

namespace PlantSim
{
	// Which strain number each trait is, and which DT_GeneticsRules column sets its spread.
	struct FTraitColumns
	{
		ETrait Trait;
		float FStrain::*Strain;
		float FGeneticsRules::*Spread;
	};

	inline constexpr FTraitColumns TraitColumns[TraitCount] = {
		{ ETrait::GerminationDays, &FStrain::GerminationDays, &FGeneticsRules::GerminationDaysSpread },
		{ ETrait::SeedlingDays, &FStrain::SeedlingDays, &FGeneticsRules::SeedlingDaysSpread },
		{ ETrait::VegDays, &FStrain::VegDays, &FGeneticsRules::VegDaysSpread },
		{ ETrait::FloweringDays, &FStrain::FloweringDays, &FGeneticsRules::FloweringDaysSpread },
		{ ETrait::RipeWindowDays, &FStrain::RipeWindowDays, &FGeneticsRules::RipeWindowDaysSpread },
		{ ETrait::FrameGrowthPerDay, &FStrain::FrameGrowthPerDay, &FGeneticsRules::FrameGrowthPerDaySpread },
		{ ETrait::HeightAtFullFrameCm, &FStrain::HeightAtFullFrameCm, &FGeneticsRules::HeightAtFullFrameCmSpread },
		{ ETrait::MaxDryYieldGrams, &FStrain::MaxDryYieldGrams, &FGeneticsRules::MaxDryYieldGramsSpread },
		{ ETrait::PotencyPercent, &FStrain::PotencyPercent, &FGeneticsRules::PotencyPercentSpread },
		{ ETrait::AromaPotential, &FStrain::AromaPotential, &FGeneticsRules::AromaPotentialSpread },
		{ ETrait::Hardiness, &FStrain::Hardiness, &FGeneticsRules::HardinessSpread },
		{ ETrait::WaterUsePerGameDay, &FStrain::WaterUsePerGameDay, &FGeneticsRules::WaterUsePerGameDaySpread },
		{ ETrait::FeedUsePerGameDay, &FStrain::FeedUsePerGameDay, &FGeneticsRules::FeedUsePerGameDaySpread },
	};

	constexpr bool TraitColumnsInOrder()
	{
		for (int Index = 0; Index < TraitCount; ++Index)
		{
			if (static_cast<int>(TraitColumns[Index].Trait) != Index)
			{
				return false;
			}
		}
		return true;
	}
	static_assert(TraitColumnsInOrder(), "TraitColumns must list the traits in the order of ETrait");

	// DT_GeneticsRules: the row name is the preset (the same as in DT_PlantRules),
	// then Version, the three switches, and these.
	inline constexpr const char* GeneticsVersionColumn = "Version";
	inline constexpr const char* GeneticsSwitchColumns[] = { "bStrainGenetics", "bPlayerBreeding", "bTrueToType" };

	inline constexpr TNumberColumn<FGeneticsRules> GeneticsNumberColumns[] = {
		{ "GerminationDaysSpread", &FGeneticsRules::GerminationDaysSpread, 0.f, 1.f },
		{ "SeedlingDaysSpread", &FGeneticsRules::SeedlingDaysSpread, 0.f, 1.f },
		{ "VegDaysSpread", &FGeneticsRules::VegDaysSpread, 0.f, 1.f },
		{ "FloweringDaysSpread", &FGeneticsRules::FloweringDaysSpread, 0.f, 1.f },
		{ "RipeWindowDaysSpread", &FGeneticsRules::RipeWindowDaysSpread, 0.f, 1.f },
		{ "FrameGrowthPerDaySpread", &FGeneticsRules::FrameGrowthPerDaySpread, 0.f, 1.f },
		{ "HeightAtFullFrameCmSpread", &FGeneticsRules::HeightAtFullFrameCmSpread, 0.f, 1.f },
		{ "MaxDryYieldGramsSpread", &FGeneticsRules::MaxDryYieldGramsSpread, 0.f, 1.f },
		{ "PotencyPercentSpread", &FGeneticsRules::PotencyPercentSpread, 0.f, 1.f },
		{ "AromaPotentialSpread", &FGeneticsRules::AromaPotentialSpread, 0.f, 1.f },
		{ "HardinessSpread", &FGeneticsRules::HardinessSpread, 0.f, 1.f },
		{ "WaterUsePerGameDaySpread", &FGeneticsRules::WaterUsePerGameDaySpread, 0.f, 1.f },
		{ "FeedUsePerGameDaySpread", &FGeneticsRules::FeedUsePerGameDaySpread, 0.f, 1.f },
		{ "PhenotypeNoise", &FGeneticsRules::PhenotypeNoise, 0.f, 0.5f },
		{ "InbreedingVigorLoss", &FGeneticsRules::InbreedingVigorLoss, 0.f, 1.f },
		{ "AutoflowerYieldShare", &FGeneticsRules::AutoflowerYieldShare, 0.f, 1.f },
		{ "RegularFemaleChancePercent", &FGeneticsRules::RegularFemaleChancePercent, 0.f, 100.f },
		{ "FeminizedFemaleChancePercent", &FGeneticsRules::FeminizedFemaleChancePercent, 0.f, 100.f },
		{ "DominancePepperyCitrus", &FGeneticsRules::DominancePepperyCitrus, 0.f, 10.f },
		{ "DominanceEarthyPine", &FGeneticsRules::DominanceEarthyPine, 0.f, 10.f },
		{ "DominanceFruityHerbal", &FGeneticsRules::DominanceFruityHerbal, 0.f, 10.f },
		{ "PollenFromFlowerProgress", &FGeneticsRules::PollenFromFlowerProgress, 0.f, 1.f },
		{ "SeededYieldLoss", &FGeneticsRules::SeededYieldLoss, 0.f, 1.f },
		{ "SeededPotencyLoss", &FGeneticsRules::SeededPotencyLoss, 0.f, 1.f },
		{ "SeedsPerSeededGram", &FGeneticsRules::SeedsPerSeededGram, 0.f, 50.f },
		{ "SeedRipeDays", &FGeneticsRules::SeedRipeDays, 0.f, 60.f },
		{ "CloneRootDays", &FGeneticsRules::CloneRootDays, 0.f, 60.f },
		{ "CloneSeedlingShare", &FGeneticsRules::CloneSeedlingShare, 0.f, 1.f },
		{ "CloneFatiguePerCut", &FGeneticsRules::CloneFatiguePerCut, 0.f, 1.f },
		{ "MotherRecoveryPerDay", &FGeneticsRules::MotherRecoveryPerDay, 0.f, 10.f },
		{ "TiredMotherVigorLoss", &FGeneticsRules::TiredMotherVigorLoss, 0.f, 1.f },
	};

	// Checks every column against its range, and that a row that switches genetics
	// on has the numbers genetics need. A row that is off may leave numbers at 0
	// ("not used in this preset"). Report(Column, Problem) is called once per
	// problem. Returns how many problems there were.
	template <typename TReport>
	int ValidateGeneticsRules(const FGeneticsRules& Rules, TReport&& Report)
	{
		int Problems = CheckRanges(Rules, GeneticsNumberColumns, Report);
		const auto Require = [&Problems, &Report](bool bOk, const char* Column, const char* Problem)
		{
			if (!bOk)
			{
				Report(Column, Problem);
				++Problems;
			}
		};
		Require(Rules.Version >= 1 && Rules.Version <= 6, "Version", "must be a demo version from 1 to 6");
		Require(Rules.bStrainGenetics || !Rules.bPlayerBreeding, "bPlayerBreeding", "needs bStrainGenetics on");
		Require(Rules.bStrainGenetics || !Rules.bTrueToType, "bTrueToType", "needs bStrainGenetics on");
		if (Rules.bStrainGenetics)
		{
			Require(Rules.PollenFromFlowerProgress < 1.f, "PollenFromFlowerProgress", "must be below 1, or males never shed pollen");
			Require(Rules.AutoflowerYieldShare > 0.f, "AutoflowerYieldShare", "must be above 0 when genetics are on; 1 for no difference");
			Require(Rules.CloneRootDays > 0.f, "CloneRootDays", "must be above 0 when genetics are on");
			Require(Rules.CloneSeedlingShare > 0.f, "CloneSeedlingShare", "must be above 0 when genetics are on");
			Require(Rules.RegularFemaleChancePercent > 0.f && Rules.RegularFemaleChancePercent < 100.f,
				"RegularFemaleChancePercent", "must be between 0 and 100, or crosses give only one sex");
		}
		return Problems;
	}
}
