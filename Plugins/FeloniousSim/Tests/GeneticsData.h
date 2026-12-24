// Reads Data/Growing/DT_GeneticsRules.csv for the tests, plus the three columns of
// Data/Economy/DT_Seeds.csv that genetics use (ScentFamily, HiddenScent and
// FemaleChancePercent).
// Every column is checked against StrainGeneticsColumns.h, so a typo in a CSV
// header fails the tests instead of quietly becoming a zero in the game.

#pragma once

#include "PlantData.h"

#include "Growing/StrainGenetics.h"
#include "Growing/StrainGeneticsColumns.h"

#include <iterator>
#include <map>
#include <string>
#include <vector>

namespace SimTest
{
	inline bool ParseBool(const std::string& Text, bool& Out)
	{
		if (Text == "True")
		{
			Out = true;
			return true;
		}
		if (Text == "False")
		{
			Out = false;
			return true;
		}
		return false;
	}

	inline bool ParseScent(const std::string& Text, PlantSim::EScent& Out)
	{
		if (Text == "PepperyCitrus")
		{
			Out = PlantSim::EScent::PepperyCitrus;
		}
		else if (Text == "EarthyPine")
		{
			Out = PlantSim::EScent::EarthyPine;
		}
		else if (Text == "FruityHerbal")
		{
			Out = PlantSim::EScent::FruityHerbal;
		}
		else
		{
			return false;
		}
		return true;
	}

	struct FGeneticsData
	{
		std::map<std::string, PlantSim::FGeneticsRules> Rules;
		std::vector<std::string> RulesOrder;
		std::map<std::string, PlantSim::FStrainLine> Lines; // every strain that has a DT_Seeds row
		std::map<std::string, int> SeedVersion;             // DT_Seeds Version, by strain
		std::vector<std::string> Problems;

		const PlantSim::FGeneticsRules& RulesRow(const std::string& Name) const
		{
			static const PlantSim::FGeneticsRules Missing{};
			auto Found = Rules.find(Name);
			return Found != Rules.end() ? Found->second : Missing;
		}

		const PlantSim::FStrainLine& Line(const std::string& Name) const
		{
			static const PlantSim::FStrainLine Missing{};
			auto Found = Lines.find(Name);
			return Found != Lines.end() ? Found->second : Missing;
		}
	};

	inline FGeneticsData LoadGeneticsData(const std::string& DataFolder, const FPlantData& Plants)
	{
		FGeneticsData Data;

		const std::string RulesFile = "DT_GeneticsRules.csv";
		const FCsvTable Rules = ReadCsv(DataFolder + "/Growing/" + RulesFile);
		Data.Problems.insert(Data.Problems.end(), Rules.Problems.begin(), Rules.Problems.end());
		std::vector<std::string> NonNumber = { PlantSim::GeneticsVersionColumn };
		NonNumber.insert(NonNumber.end(), std::begin(PlantSim::GeneticsSwitchColumns), std::end(PlantSim::GeneticsSwitchColumns));
		CheckHeader(Rules, NonNumber, PlantSim::GeneticsNumberColumns, RulesFile, Data.Problems);
		const int VersionIndex = ColumnIndex(Rules, PlantSim::GeneticsVersionColumn);
		const int GeneticsIndex = ColumnIndex(Rules, "bStrainGenetics");
		const int BreedingIndex = ColumnIndex(Rules, "bPlayerBreeding");
		const int TrueToTypeIndex = ColumnIndex(Rules, "bTrueToType");
		for (const std::vector<std::string>& Row : Rules.Rows)
		{
			PlantSim::FGeneticsRules Entry;
			const std::string Where = RulesFile + " row " + Row[0];
			ReadNumbers(Rules, Row, PlantSim::GeneticsNumberColumns, Entry, Where, Data.Problems);
			const auto Cell = [&Row](int Index) { return Index > 0 && Index < static_cast<int>(Row.size()) ? Row[static_cast<size_t>(Index)] : std::string(); };
			float Version = 0.f;
			if (!ParseNumber(Cell(VersionIndex), Version) || Version != static_cast<float>(static_cast<int>(Version)))
			{
				Data.Problems.push_back(Where + ": Version must be a whole number, not '" + Cell(VersionIndex) + "'");
			}
			Entry.Version = static_cast<int>(Version);
			if (!ParseBool(Cell(GeneticsIndex), Entry.bStrainGenetics))
			{
				Data.Problems.push_back(Where + ": bStrainGenetics must be True or False, not '" + Cell(GeneticsIndex) + "'");
			}
			if (!ParseBool(Cell(BreedingIndex), Entry.bPlayerBreeding))
			{
				Data.Problems.push_back(Where + ": bPlayerBreeding must be True or False, not '" + Cell(BreedingIndex) + "'");
			}
			if (!ParseBool(Cell(TrueToTypeIndex), Entry.bTrueToType))
			{
				Data.Problems.push_back(Where + ": bTrueToType must be True or False, not '" + Cell(TrueToTypeIndex) + "'");
			}
			PlantSim::ValidateGeneticsRules(Entry, [&Data, &Where](const char* Column, const char* Problem)
			{
				Data.Problems.push_back(Where + ": " + Column + " " + Problem);
			});
			if (Data.Rules.count(Row[0]) != 0)
			{
				Data.Problems.push_back(Where + ": the row name is used twice");
			}
			Data.RulesOrder.push_back(Row[0]);
			Data.Rules[Row[0]] = Entry;
		}

		const std::string SeedsFile = "DT_Seeds.csv";
		const FCsvTable Seeds = ReadCsv(DataFolder + "/Economy/" + SeedsFile);
		Data.Problems.insert(Data.Problems.end(), Seeds.Problems.begin(), Seeds.Problems.end());
		const int ScentIndex = ColumnIndex(Seeds, "ScentFamily");
		const int HiddenIndex = ColumnIndex(Seeds, "HiddenScent");
		const int FemaleIndex = ColumnIndex(Seeds, "FemaleChancePercent");
		const int SeedVersionIndex = ColumnIndex(Seeds, "Version");
		const int StrainIndex = ColumnIndex(Seeds, "Strain");
		const int MixedIndex = ColumnIndex(Seeds, "bMixed");
		if (ScentIndex < 0 || HiddenIndex < 0 || FemaleIndex < 0 || SeedVersionIndex < 0 || StrainIndex < 0 || MixedIndex < 0)
		{
			Data.Problems.push_back(SeedsFile + ": needs the columns Version, Strain, bMixed, ScentFamily, HiddenScent and FemaleChancePercent");
			return Data;
		}
		for (const std::vector<std::string>& Row : Seeds.Rows)
		{
			const std::string Where = SeedsFile + " row " + Row[0];
			// The strain it grows is a row of its own, because one strain can be sold as two packets.
			const std::string StrainRow = static_cast<int>(Row.size()) > StrainIndex ? Row[static_cast<size_t>(StrainIndex)] : std::string();
			if (Plants.Strains.count(StrainRow) == 0 || static_cast<int>(Row.size()) != static_cast<int>(Seeds.Header.size()))
			{
				Data.Problems.push_back(Where + ": no matching strain in DT_PlantStrains");
				continue;
			}
			PlantSim::FStrainLine Line;
			Line.Strain = Plants.Strain(StrainRow);
			Line.LineId = PlantSim::LineIdFor(StrainRow.c_str());
			if (!ParseBool(Row[static_cast<size_t>(MixedIndex)], Line.bMixed))
			{
				Data.Problems.push_back(Where + ": bMixed must be True or False, not '" + Row[static_cast<size_t>(MixedIndex)] + "'");
			}
			if (!ParseScent(Row[static_cast<size_t>(ScentIndex)], Line.Scent))
			{
				Data.Problems.push_back(Where + ": ScentFamily isn't a scent family: '" + Row[static_cast<size_t>(ScentIndex)] + "'");
			}
			const std::string& Hidden = Row[static_cast<size_t>(HiddenIndex)];
			Line.bHidesAnyScent = Hidden == "Any";
			if (!Line.bHidesAnyScent && !ParseScent(Hidden, Line.HiddenScent))
			{
				Data.Problems.push_back(Where + ": HiddenScent isn't a scent family or Any: '" + Hidden + "'");
			}
			if (!ParseNumber(Row[static_cast<size_t>(FemaleIndex)], Line.FemaleChancePercent))
			{
				Data.Problems.push_back(Where + ": FemaleChancePercent isn't a number");
			}
			float Version = 0.f;
			ParseNumber(Row[static_cast<size_t>(SeedVersionIndex)], Version);
			Data.SeedVersion[Row[0]] = static_cast<int>(Version);
			Data.Lines[Row[0]] = Line;
		}
		return Data;
	}
}
