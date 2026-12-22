// Reads DT_GrowRoomRules, DT_GrowProblems and DT_GrowRemedies in Data/Growing for the
// tests, the same files Unreal imports. Every column is checked against
// GrowRoomColumns.h, so a typo in a CSV header fails the tests instead of quietly
// becoming a zero in the game.

#pragma once

#include "GeneticsData.h"
#include "PlantData.h"

#include "Growing/GrowProblems.h"
#include "Growing/GrowRoom.h"
#include "Growing/GrowRoomColumns.h"

#include <map>
#include <string>
#include <vector>

namespace SimTest
{
	struct FGrowRoomData
	{
		std::map<std::string, PlantSim::FRoomRules> Rooms;
		std::vector<std::string> RoomOrder;
		PlantSim::FProblemRules Troubles;
		std::vector<std::string> TroubleOrder;
		std::map<std::string, PlantSim::FRemedy> Remedies;
		std::map<std::string, std::string> RemedyItem; // the DT_Equipment row each remedy uses up, or None
		std::vector<std::string> Problems;

		const PlantSim::FRoomRules& Room(const std::string& Name) const
		{
			static const PlantSim::FRoomRules Missing{};
			auto Found = Rooms.find(Name);
			return Found != Rooms.end() ? Found->second : Missing;
		}

		const PlantSim::FRemedy& Remedy(const std::string& Name) const
		{
			static const PlantSim::FRemedy Missing{};
			auto Found = Remedies.find(Name);
			return Found != Remedies.end() ? Found->second : Missing;
		}
	};

	// One cell of a row by column name, or "" if the column isn't there.
	inline std::string CellOf(const FCsvTable& Table, const std::vector<std::string>& Row, const std::string& Column)
	{
		const int Index = ColumnIndex(Table, Column);
		return Index >= 0 && Index < static_cast<int>(Row.size()) ? Row[static_cast<size_t>(Index)] : std::string();
	}

	inline int WholeNumber(const FCsvTable& Table, const std::vector<std::string>& Row, const std::string& Column,
		const std::string& Where, std::vector<std::string>& Problems)
	{
		float Number = 0.f;
		const std::string Cell = CellOf(Table, Row, Column);
		if (!ParseNumber(Cell, Number) || Number != static_cast<float>(static_cast<int>(Number)))
		{
			Problems.push_back(Where + ": " + Column + " must be a whole number, not '" + Cell + "'");
			return 0;
		}
		return static_cast<int>(Number);
	}

	inline FGrowRoomData LoadGrowRoomData(const std::string& DataFolder)
	{
		FGrowRoomData Data;
		const auto Report = [&Data](const std::string& Where)
		{
			return [&Data, Where](const char* Column, const char* Problem)
			{
				Data.Problems.push_back(Where + ": " + Column + " " + Problem);
			};
		};

		const std::string RoomFile = "DT_GrowRoomRules.csv";
		const FCsvTable Rooms = ReadCsv(DataFolder + "/" + RoomFile);
		Data.Problems.insert(Data.Problems.end(), Rooms.Problems.begin(), Rooms.Problems.end());
		CheckHeader(Rooms, { PlantSim::RoomVersionColumn, PlantSim::RoomSwitchColumn, PlantSim::RoomSoakedVersionColumn },
			PlantSim::RoomNumberColumns, RoomFile, Data.Problems);
		for (const std::vector<std::string>& Row : Rooms.Rows)
		{
			PlantSim::FRoomRules Entry;
			const std::string Where = RoomFile + " row " + Row[0];
			ReadNumbers(Rooms, Row, PlantSim::RoomNumberColumns, Entry, Where, Data.Problems);
			Entry.Version = WholeNumber(Rooms, Row, PlantSim::RoomVersionColumn, Where, Data.Problems);
			Entry.SoakedHarvestVersion = WholeNumber(Rooms, Row, PlantSim::RoomSoakedVersionColumn, Where, Data.Problems);
			if (!ParseBool(CellOf(Rooms, Row, PlantSim::RoomSwitchColumn), Entry.bGrowProblems))
			{
				Data.Problems.push_back(Where + ": " + PlantSim::RoomSwitchColumn + " must be True or False");
			}
			PlantSim::ValidateRoomRules(Entry, Report(Where));
			if (Data.Rooms.count(Row[0]) != 0)
			{
				Data.Problems.push_back(Where + ": the row name is used twice");
			}
			Data.RoomOrder.push_back(Row[0]);
			Data.Rooms[Row[0]] = Entry;
		}

		const std::string TroubleFile = "DT_GrowProblems.csv";
		const FCsvTable Troubles = ReadCsv(DataFolder + "/" + TroubleFile);
		Data.Problems.insert(Data.Problems.end(), Troubles.Problems.begin(), Troubles.Problems.end());
		std::vector<std::string> TroubleText = { PlantSim::ProblemVersionColumn, PlantSim::ProblemShapeColumn, PlantSim::ProblemLivingColumn };
		TroubleText.insert(TroubleText.end(), std::begin(PlantSim::ProblemTextColumns), std::end(PlantSim::ProblemTextColumns));
		CheckHeader(Troubles, TroubleText, PlantSim::ProblemNumberColumns, TroubleFile, Data.Problems);
		for (const std::vector<std::string>& Row : Troubles.Rows)
		{
			PlantSim::FProblemRule Entry;
			const std::string Where = TroubleFile + " row " + Row[0];
			PlantSim::EProblem Problem = PlantSim::EProblem::None;
			if (!PlantSim::FindProblem(Row[0], Problem))
			{
				Data.Problems.push_back(Where + ": the model knows no such problem");
				continue;
			}
			ReadNumbers(Troubles, Row, PlantSim::ProblemNumberColumns, Entry, Where, Data.Problems);
			Entry.Version = WholeNumber(Troubles, Row, PlantSim::ProblemVersionColumn, Where, Data.Problems);
			if (!PlantSim::FindSign(CellOf(Troubles, Row, PlantSim::ProblemShapeColumn), Entry.Shape))
			{
				Data.Problems.push_back(Where + ": ShapeSign isn't a shape the plant can show: '" + CellOf(Troubles, Row, PlantSim::ProblemShapeColumn) + "'");
			}
			if (!ParseBool(CellOf(Troubles, Row, PlantSim::ProblemLivingColumn), Entry.bLiving))
			{
				Data.Problems.push_back(Where + ": bLiving must be True or False");
			}
			PlantSim::ValidateProblem(Entry, Report(Where));
			if (Data.Troubles.Rule(Problem).Version != 0)
			{
				Data.Problems.push_back(Where + ": the row name is used twice");
			}
			Data.TroubleOrder.push_back(Row[0]);
			Data.Troubles.Rows[static_cast<int>(Problem)] = Entry;
		}

		const std::string RemedyFile = "DT_GrowRemedies.csv";
		const FCsvTable Remedies = ReadCsv(DataFolder + "/" + RemedyFile);
		Data.Problems.insert(Data.Problems.end(), Remedies.Problems.begin(), Remedies.Problems.end());
		std::vector<std::string> RemedyText = { PlantSim::RemedyVersionColumn };
		RemedyText.insert(RemedyText.end(), std::begin(PlantSim::RemedyTextColumns), std::end(PlantSim::RemedyTextColumns));
		CheckHeader(Remedies, RemedyText, PlantSim::RemedyNumberColumns, RemedyFile, Data.Problems);
		for (const std::vector<std::string>& Row : Remedies.Rows)
		{
			PlantSim::FRemedy Entry;
			const std::string Where = RemedyFile + " row " + Row[0];
			ReadNumbers(Remedies, Row, PlantSim::RemedyNumberColumns, Entry, Where, Data.Problems);
			Entry.Version = WholeNumber(Remedies, Row, PlantSim::RemedyVersionColumn, Where, Data.Problems);
			PlantSim::ValidateRemedy(Entry, Report(Where));
			if (Data.Remedies.count(Row[0]) != 0)
			{
				Data.Problems.push_back(Where + ": the row name is used twice");
			}
			Data.Remedies[Row[0]] = Entry;
			Data.RemedyItem[Row[0]] = CellOf(Remedies, Row, "Item");
		}
		return Data;
	}
}
