// Reads Data/Growing/DT_PlantStrains.csv and DT_PlantRules.csv for the tests, the
// same files Unreal imports into its data tables. Every column is checked against
// PlantModelColumns.h, so a typo in a CSV header fails the tests instead of quietly
// becoming a zero in the game.

#pragma once

#include "Growing/PlantModel.h"
#include "Growing/PlantModelColumns.h"

#include <cstdio>
#include <cstdlib>
#include <iterator>
#include <map>
#include <string>
#include <vector>

namespace SimTest
{
	struct FCsvTable
	{
		std::vector<std::string> Header;
		std::vector<std::vector<std::string>> Rows;
		std::vector<std::string> Problems;
	};

	// Splits one CSV line, allowing "quoted, text".
	inline std::vector<std::string> SplitCsvLine(const std::string& Line)
	{
		std::vector<std::string> Cells;
		std::string Cell;
		bool bQuoted = false;
		for (size_t Index = 0; Index < Line.size(); ++Index)
		{
			const char Char = Line[Index];
			if (bQuoted)
			{
				if (Char == '"' && Index + 1 < Line.size() && Line[Index + 1] == '"')
				{
					Cell += '"';
					++Index;
				}
				else if (Char == '"')
				{
					bQuoted = false;
				}
				else
				{
					Cell += Char;
				}
			}
			else if (Char == '"')
			{
				bQuoted = true;
			}
			else if (Char == ',')
			{
				Cells.push_back(Cell);
				Cell.clear();
			}
			else if (Char != '\r')
			{
				Cell += Char;
			}
		}
		Cells.push_back(Cell);
		return Cells;
	}

	// The browser game reads its tables with this too. A C++ file stream would bring dates, money and
	// wide letters of every language along, about 23 KB zipped that a phone downloads before the game opens.
	inline bool ReadLine(std::FILE* File, std::string& Line)
	{
		Line.clear();
		int Char = std::fgetc(File);
		if (Char == EOF)
		{
			return false;
		}
		for (; Char != EOF && Char != '\n'; Char = std::fgetc(File))
		{
			Line += static_cast<char>(Char);
		}
		return true;
	}

	inline bool FileExists(const std::string& Path)
	{
		std::FILE* File = std::fopen(Path.c_str(), "rb");
		if (File != nullptr)
		{
			std::fclose(File);
		}
		return File != nullptr;
	}

	inline FCsvTable ReadCsv(const std::string& Path)
	{
		FCsvTable Table;
		std::FILE* File = std::fopen(Path.c_str(), "rb");
		if (File == nullptr)
		{
			Table.Problems.push_back("can't open " + Path);
			return Table;
		}
		std::string Line;
		bool bHeader = true;
		while (ReadLine(File, Line))
		{
			if (Line.empty() || Line == "\r")
			{
				continue;
			}
			std::vector<std::string> Cells = SplitCsvLine(Line);
			if (bHeader)
			{
				Table.Header = Cells;
				bHeader = false;
			}
			else
			{
				if (Cells.size() != Table.Header.size())
				{
					Table.Problems.push_back(Path + ": row " + Cells[0] + " has " + std::to_string(Cells.size())
						+ " cells but the header has " + std::to_string(Table.Header.size()));
				}
				Table.Rows.push_back(Cells);
			}
		}
		std::fclose(File);
		return Table;
	}

	inline bool ParseNumber(const std::string& Text, float& Out)
	{
		if (Text.empty())
		{
			return false;
		}
		char* End = nullptr;
		Out = std::strtof(Text.c_str(), &End);
		return End != nullptr && *End == '\0';
	}

	// Checks that the header has exactly the expected columns: the row name first,
	// then the text columns and the number columns, each once.
	template <typename TStruct, int N>
	void CheckHeader(const FCsvTable& Table, const std::vector<std::string>& TextColumns,
		const PlantSim::TNumberColumn<TStruct> (&NumberColumns)[N], const std::string& FileName,
		std::vector<std::string>& Problems)
	{
		std::map<std::string, int> Expected;
		for (const std::string& Name : TextColumns)
		{
			Expected[Name] = 0;
		}
		for (const PlantSim::TNumberColumn<TStruct>& Column : NumberColumns)
		{
			Expected[Column.Name] = 0;
		}
		for (size_t Index = 1; Index < Table.Header.size(); ++Index)
		{
			const std::string& Name = Table.Header[Index];
			auto Found = Expected.find(Name);
			if (Found == Expected.end())
			{
				Problems.push_back(FileName + ": column " + Name + " isn't one the game reads (spelling?)");
			}
			else
			{
				++Found->second;
			}
		}
		for (const auto& [Name, Count] : Expected)
		{
			if (Count == 0)
			{
				Problems.push_back(FileName + ": column " + Name + " is missing");
			}
			else if (Count > 1)
			{
				Problems.push_back(FileName + ": column " + Name + " appears more than once");
			}
		}
	}

	inline int ColumnIndex(const FCsvTable& Table, const std::string& Name)
	{
		for (size_t Index = 0; Index < Table.Header.size(); ++Index)
		{
			if (Table.Header[Index] == Name)
			{
				return static_cast<int>(Index);
			}
		}
		return -1;
	}

	template <typename TStruct, int N>
	void ReadNumbers(const FCsvTable& Table, const std::vector<std::string>& Row,
		const PlantSim::TNumberColumn<TStruct> (&Columns)[N], TStruct& Out, const std::string& Where,
		std::vector<std::string>& Problems)
	{
		for (const PlantSim::TNumberColumn<TStruct>& Column : Columns)
		{
			const int Index = ColumnIndex(Table, Column.Name);
			float Value = 0.f;
			if (Index < 0 || Index >= static_cast<int>(Row.size()))
			{
				continue; // already reported by CheckHeader
			}
			if (!ParseNumber(Row[static_cast<size_t>(Index)], Value))
			{
				Problems.push_back(Where + ": " + Column.Name + " isn't a number: '" + Row[static_cast<size_t>(Index)] + "'");
				continue;
			}
			Out.*(Column.Member) = Value;
		}
	}

	struct FStrainRow
	{
		std::string Name;
		std::string DisplayName;
		PlantSim::FStrain Strain;
	};

	struct FPlantData
	{
		std::map<std::string, FStrainRow> Strains;
		std::map<std::string, PlantSim::FRules> Rules;
		std::vector<std::string> StrainOrder;
		std::vector<std::string> RulesOrder;
		std::vector<std::string> Problems;

		const PlantSim::FStrain& Strain(const std::string& Name) const
		{
			static const PlantSim::FStrain Missing{};
			auto Found = Strains.find(Name);
			return Found != Strains.end() ? Found->second.Strain : Missing;
		}

		const PlantSim::FRules& RulesRow(const std::string& Name) const
		{
			static const PlantSim::FRules Missing{};
			auto Found = Rules.find(Name);
			return Found != Rules.end() ? Found->second : Missing;
		}
	};

	inline FPlantData LoadPlantData(const std::string& DataFolder)
	{
		FPlantData Data;
		const auto Report = [&Data](const std::string& Where)
		{
			return [&Data, Where](const char* Column, const char* Problem)
			{
				Data.Problems.push_back(Where + ": " + Column + " " + Problem);
			};
		};

		const std::string StrainFile = "DT_PlantStrains.csv";
		const FCsvTable Strains = ReadCsv(DataFolder + "/" + StrainFile);
		Data.Problems.insert(Data.Problems.end(), Strains.Problems.begin(), Strains.Problems.end());
		const std::vector<std::string> StrainText(std::begin(PlantSim::StrainTextColumns), std::end(PlantSim::StrainTextColumns));
		CheckHeader(Strains, StrainText, PlantSim::StrainNumberColumns, StrainFile, Data.Problems);
		const int FloweringIndex = ColumnIndex(Strains, "FloweringType");
		const int DisplayIndex = ColumnIndex(Strains, "DisplayName");
		for (const std::vector<std::string>& Row : Strains.Rows)
		{
			FStrainRow Entry;
			Entry.Name = Row[0];
			const std::string Where = StrainFile + " row " + Entry.Name;
			ReadNumbers(Strains, Row, PlantSim::StrainNumberColumns, Entry.Strain, Where, Data.Problems);
			if (DisplayIndex > 0 && DisplayIndex < static_cast<int>(Row.size()))
			{
				Entry.DisplayName = Row[static_cast<size_t>(DisplayIndex)];
			}
			if (Entry.DisplayName.empty())
			{
				Data.Problems.push_back(Where + ": DisplayName is empty");
			}
			std::string Flowering = FloweringIndex > 0 && FloweringIndex < static_cast<int>(Row.size())
				? Row[static_cast<size_t>(FloweringIndex)] : "";
			const size_t Colons = Flowering.rfind("::");
			if (Colons != std::string::npos)
			{
				Flowering = Flowering.substr(Colons + 2);
			}
			if (Flowering == "Autoflower")
			{
				Entry.Strain.FloweringType = PlantSim::EFloweringType::Autoflower;
			}
			else if (Flowering == "Photoperiod")
			{
				Entry.Strain.FloweringType = PlantSim::EFloweringType::Photoperiod;
			}
			else
			{
				Data.Problems.push_back(Where + ": FloweringType must be Autoflower or Photoperiod, not '" + Flowering + "'");
			}
			PlantSim::ValidateStrain(Entry.Strain, Report(Where));
			if (Data.Strains.count(Entry.Name) != 0)
			{
				Data.Problems.push_back(Where + ": the row name is used twice");
			}
			Data.StrainOrder.push_back(Entry.Name);
			Data.Strains[Entry.Name] = Entry;
		}

		const std::string RulesFile = "DT_PlantRules.csv";
		const FCsvTable Rules = ReadCsv(DataFolder + "/" + RulesFile);
		Data.Problems.insert(Data.Problems.end(), Rules.Problems.begin(), Rules.Problems.end());
		CheckHeader(Rules, {}, PlantSim::RulesNumberColumns, RulesFile, Data.Problems);
		for (const std::vector<std::string>& Row : Rules.Rows)
		{
			PlantSim::FRules Entry;
			const std::string Where = RulesFile + " row " + Row[0];
			ReadNumbers(Rules, Row, PlantSim::RulesNumberColumns, Entry, Where, Data.Problems);
			PlantSim::ValidateRules(Entry, Report(Where));
			if (Data.Rules.count(Row[0]) != 0)
			{
				Data.Problems.push_back(Where + ": the row name is used twice");
			}
			Data.RulesOrder.push_back(Row[0]);
			Data.Rules[Row[0]] = Entry;
		}
		return Data;
	}
	// The hunger and ripeness values tuned for the grower's cut (slices 4 and 5 of
	// docs/proposals/perfect-weed-simulator.md), laid over its row. New browser runs play that row, so
	// it keeps them off until the page has the feed bottle and the loupe. Then they go into
	// DT_PlantRules and this goes.
	inline PlantSim::FRules WithFeedingAndLoupe(PlantSim::FRules Rules)
	{
		Rules.AmberPotencyLoss = 0.35f;
		Rules.RipeBudGrowthLoss = 0.6f;
		Rules.RipeningSpreadGameHours = 15.f;
		Rules.HairsTurnRipeness = 0.3f;
		Rules.HairsBrownRipeness = 0.7f;
		Rules.HairsSpreadGameHours = 9.f;
		return Rules;
	}

}
