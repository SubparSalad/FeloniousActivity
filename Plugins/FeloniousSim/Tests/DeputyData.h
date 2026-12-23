// Reads the numbers of the one-hour deputy test for the tests: the tables in Data/Deputy,
// the same files Unreal will import, for one row of DT_DeputyRules, with the police's and the
// court's own tables that the row names.
//
// Every door, lead and spot is matched to a row or a name in DeputyModel.h, so a typo in a
// table fails the tests instead of quietly doing nothing in the game. What people say is the
// game's own to show, so it isn't read here (Tools/check-data.py checks it).

#pragma once

#include "CaseData.h" // the cell readers
#include "CustodyData.h"
#include "Deputy/DeputyModel.h"

#include <cmath>
#include <string>
#include <vector>

namespace SimTest
{
	struct FDeputyDataLoad
	{
		DeputySim::FData Data;
		// Row names, by the index the model uses.
		std::vector<std::string> LeadNames;
		std::vector<std::string> ClaimNames;
		std::vector<std::string> SpotNames;
		std::vector<std::string> HideNames;
		std::vector<std::string> ChargeNames; // DT_CaseCharges
		std::vector<std::string> LadderNames; // DT_SentenceLadder
		std::vector<std::string> Problems;

		int Lead(const std::string& Name) const { return FCustodyDataLoad::Find(LeadNames, Name); }
		int Claim(const std::string& Name) const { return FCustodyDataLoad::Find(ClaimNames, Name); }
		int Spot(const std::string& Name) const { return FCustodyDataLoad::Find(SpotNames, Name); }
		int Hide(const std::string& Name) const { return FCustodyDataLoad::Find(HideNames, Name); }
	};

	// RulesRow: the row of DT_DeputyRules to play. None is the switch: everything off.
	inline FDeputyDataLoad LoadDeputyData(const std::string& DataFolder, const std::string& RulesRow = "TestHour")
	{
		using namespace DeputySim;
		FDeputyDataLoad Load;
		if (RulesRow == "None")
		{
			return Load;
		}
		FData& Data = Load.Data;
		std::vector<std::string>& Problems = Load.Problems;
		using FRowCells = std::vector<std::string>;

		const auto Read = [&](const std::string& Name)
		{
			FCsvTable Table = ReadCsv(DataFolder + "/Deputy/" + Name + ".csv");
			Problems.insert(Problems.end(), Table.Problems.begin(), Table.Problems.end());
			if (Table.Rows.empty())
			{
				Problems.push_back(Name + ".csv is missing or has no rows");
			}
			return Table;
		};
		// Reads a table into one of the model's lists, a row at a time.
		const auto Fill = [&](const std::string& File, auto& Rows, int& Count, std::vector<std::string>& Names, auto&& FillRow)
		{
			const FCsvTable Table = Read(File);
			for (const FRowCells& Row : Table.Rows)
			{
				if (static_cast<std::size_t>(Count) >= std::size(Rows))
				{
					Problems.push_back(File + ".csv has more rows than DeputyModel.h has room for");
					return;
				}
				Names.push_back(Row[0]);
				FillRow(Table, Row, Rows[Count++], File + ".csv row " + Row[0]);
			}
		};
		// The row another table's cell names: -1 for None.
		const auto Named = [&](const FCsvTable& Table, const FRowCells& Row, const char* Column, const std::vector<std::string>& Names, const std::string& Where)
		{
			const std::string Name = Cell(Table, Row, Column);
			const int Index = FCustodyDataLoad::Find(Names, Name);
			if (Index < 0 && Name != "None")
			{
				Problems.push_back(Where + ": " + Column + " '" + Name + "' isn't a row of its table");
			}
			return Index;
		};

		bool bFound = false;
		const FCsvTable Rules = Read("DT_DeputyRules");
		for (const FRowCells& Row : Rules.Rows)
		{
			if (Row[0] != RulesRow)
			{
				continue;
			}
			bFound = true;
			const std::string Where = "DT_DeputyRules.csv row " + RulesRow;
			const auto Whole = [&](const char* Column) { return WholeCell(Rules, Row, Column, Where, Problems); };
			FRules& Out = Data.Rules;
			Out.bEnabled = true;
			Out.Shifts = Whole("Shifts");
			Out.BlocksPerShift = Whole("BlocksPerShift");
			Out.ShiftStartHour = Whole("ShiftStartHour");
			Out.BlockHours = Whole("BlockHours");
			Out.NightNoteHour = Whole("NightNoteHour");
			Out.JudgeAsksPerShift = Whole("JudgeAsksPerShift");
			Out.SearchSecondsPerBlock = Whole("SearchSecondsPerBlock");
			Out.TalkPatience = Whole("TalkPatience");
			Out.ShowCardNotice = Whole("ShowCardNotice");
			Out.WarrantNightNotice = Whole("WarrantNightNotice");
			Out.NoticeWaryAt = Whole("NoticeWaryAt");
			Out.NoticeMovesAt = Whole("NoticeMovesAt");
			NumberCell(Rules, Row, "ProductGrams", Out.ProductGrams, Where, Problems);
			Out.Cash = static_cast<FCents>(Whole("CashUSD")) * 100;

			FCaseDataLoad Case = LoadCaseData(DataFolder, Cell(Rules, Row, "CaseRules"));
			Data.Case = Case.Data;
			Load.ChargeNames = Case.ChargeNames;
			Problems.insert(Problems.end(), Case.Problems.begin(), Case.Problems.end());
			FCustodyDataLoad Custody = LoadCustodyData(DataFolder, Cell(Rules, Row, "CustodyRules"));
			Data.Custody = Custody.Data;
			Load.LadderNames = Custody.LadderNames;
			Problems.insert(Problems.end(), Custody.Problems.begin(), Custody.Problems.end());
		}
		if (!bFound)
		{
			Problems.push_back("DT_DeputyRules.csv has no row " + RulesRow);
			return Load;
		}

		Fill("DT_DeputyLeads", Data.Leads, Data.LeadCount, Load.LeadNames, [&](const FCsvTable& Table, const FRowCells& Row, FLeadRow& Out, const std::string& Where)
		{
			const auto Name = [&](const char* Column, const char* const* Names, int Count, const char* What)
			{
				return CaseNameCell(Table, Row, Column, Names, Count, What, Where, Problems, 0);
			};
			Out.How = static_cast<EHow>(Name("How", HowNames, HowCount, "a way to get a card"));
			Out.Door = static_cast<EDoor>(Name("Door", DoorNames, DoorCount, "a door"));
			Out.Evidence = CaseEvidenceCell(Table, Row, "Evidence", Where, Problems);
			NumberCell(Table, Row, "Times", Out.Times, Where, Problems);
			Out.Shows = static_cast<EShows>(Name("Shows", ShowsNames, ShowsCount, "something a check can show"));
			Out.bFirstBlockOnly = CaseBoolCell(Table, Row, "bFirstBlockOnly", Where, Problems);
			Out.bAfterClearing = CaseBoolCell(Table, Row, "bAfterClearing", Where, Problems);
			Out.Notice = WholeCell(Table, Row, "Notice", Where, Problems);
		});
		Fill("DT_DeputyClaims", Data.Claims, Data.ClaimCount, Load.ClaimNames, [&](const FCsvTable& Table, const FRowCells& Row, FClaimRow& Out, const std::string& Where)
		{
			Out.BrokenBy = Named(Table, Row, "BrokenBy", Load.LeadNames, Where);
		});
		Fill("DT_DeputySpots", Data.Spots, Data.SpotCount, Load.SpotNames, [&](const FCsvTable& Table, const FRowCells& Row, FSpotRow& Out, const std::string& Where)
		{
			Out.Seconds = WholeCell(Table, Row, "Seconds", Where, Problems);
			NumberCell(Table, Row, "Concealment", Out.Concealment, Where, Problems);
			Out.bPlants = CaseBoolCell(Table, Row, "bPlants", Where, Problems);
		});
		Fill("DT_DeputyHides", Data.Hides, Data.HideCount, Load.HideNames, [&](const FCsvTable& Table, const FRowCells& Row, FHideRow& Out, const std::string& Where)
		{
			Out.ProductSpot = Named(Table, Row, "ProductSpot", Load.SpotNames, Where);
			Out.PackagingSpot = Named(Table, Row, "PackagingSpot", Load.SpotNames, Where);
			Out.CashSpot = Named(Table, Row, "CashSpot", Load.SpotNames, Where);
			Out.MovesTo = Named(Table, Row, "MovesTo", Load.SpotNames, Where);
			Out.ToldBy = Named(Table, Row, "ToldBy", Load.LeadNames, Where);
		});

		// The judge needs a line for everything she can say.
		std::vector<std::string> Lines;
		for (const FRowCells& Row : Read("DT_DeputyJudge").Rows)
		{
			Lines.push_back(Row[0]);
		}
		std::vector<std::string> Said = { "Approved", "ApprovedThin", "ComeBackWithMore" };
		Said.insert(Said.end(), std::begin(CaseSim::ReasonNames) + 1, std::end(CaseSim::ReasonNames)); // all but None
		Said.insert(Said.end(), std::begin(CardNoteNames), std::end(CardNoteNames));
		for (const std::string& Name : Said)
		{
			if (FCustodyDataLoad::Find(Lines, Name) < 0)
			{
				Problems.push_back("DT_DeputyJudge.csv has no row " + Name);
			}
		}

		ValidateData(Data, [&Problems](const char* Where, const char* Problem)
		{
			Problems.push_back(std::string(Where) + ": " + Problem);
		});
		return Load;
	}
}
