// Reads the numbers for places around town for the tests: DT_PropertyRules and DT_Properties
// in Data/World and the ways to get one in Data/Progression/DT_Unlocks, the same files Unreal
// will import, for one row of DT_PropertyRules. Places, and ways to have one, from a later
// release than the rules row's are left out, as the game will do.
//
// Every room and contact is matched to a name in PropertyModel.h, so a typo in a table fails
// the tests instead of quietly doing nothing in the game.

#pragma once

#include "CrewData.h" // the cell readers and the releases' names
#include "Property/PropertyModel.h"

#include <string>
#include <vector>

namespace SimTest
{
	struct FPropertyDataLoad
	{
		PropertySim::FData Data;
		std::string RulesRow;                // the DT_PropertyRules row, or None
		std::vector<std::string> PlaceNames; // DT_Properties row names, by index into Data.Places
		std::vector<std::string> Problems;

		int Row(const std::string& Name) const
		{
			for (size_t Index = 0; Index < PlaceNames.size(); ++Index)
			{
				if (PlaceNames[Index] == Name)
				{
					return static_cast<int>(Index);
				}
			}
			return -1;
		}
	};

	// RulesRow: the row of DT_PropertyRules to play, such as Stage3.
	inline FPropertyDataLoad LoadPropertyData(const std::string& DataFolder, const std::string& RulesRow)
	{
		using namespace CrewDataDetail; // Read, FindRow and CentsCell
		using namespace PropertySim;
		FPropertyDataLoad Load;
		Load.RulesRow = RulesRow;
		FData& Data = Load.Data;
		std::vector<std::string>& Problems = Load.Problems;

		const FCsvTable RulesTable = Read(DataFolder, "World/DT_PropertyRules.csv", Problems);
		const std::vector<std::string>* Found = FindRow(RulesTable, RulesRow);
		if (Found == nullptr)
		{
			Problems.push_back("DT_PropertyRules.csv has no row " + RulesRow);
			return Load;
		}
		const std::string RulesWhere = "DT_PropertyRules.csv row " + RulesRow;
		const int Release = CaseReleaseCell(RulesTable, *Found, RulesWhere, Problems);
		FRules& Rules = Data.Rules;
		Rules.bEnabled = true;
		const auto Whole = [&](const char* Column) { return WholeCell(RulesTable, *Found, Column, RulesWhere, Problems); };
		const auto Number = [&](const char* Column, float& Out) { NumberCell(RulesTable, *Found, Column, Out, RulesWhere, Problems); };
		Rules.BillHour = Whole("BillHour");
		Number("DepositPercent", Rules.DepositPercent);
		Rules.LateFeeAfterDays = Whole("LateFeeAfterDays");
		Rules.LateFee = CentsCell(RulesTable, *Found, "LateFeeUSD", RulesWhere, Problems);
		Rules.RentNoticeAfterDays = Whole("RentNoticeAfterDays");
		Rules.RentOutAfterDays = Whole("RentOutAfterDays");
		Rules.LoanNoticeAfterDays = Whole("LoanNoticeAfterDays");
		Rules.LoanOutAfterDays = Whole("LoanOutAfterDays");
		Rules.RefusedWeeks = Whole("RefusedWeeks");
		Rules.SearchesToLose = Whole("SearchesToLose");
		Number("DownPaymentPercent", Rules.DownPaymentPercent);
		Rules.LoanYears = Whole("LoanYears");
		Number("LoanInterestPercent", Rules.LoanInterestPercent);
		Number("LoanPaymentPercent", Rules.LoanPaymentPercent);
		Rules.ProvenWeeks = Whole("ProvenWeeks");
		Rules.SellAfterWeeks = Whole("SellAfterWeeks");
		Number("SellFeePercent", Rules.SellFeePercent);
		Number("ForeclosurePercent", Rules.ForeclosurePercent);

		const auto Contact = [&Problems](const std::string& Name, const std::string& Where)
		{
			const int Index = Name == "None" ? ContactCount : CaseSim::FindName(ContactNames, ContactCount, Name.c_str());
			if (Index < 0)
			{
				Problems.push_back(Where + ": the property model knows no contact called " + Name);
			}
			return Index < 0 ? EContact::Count : static_cast<EContact>(Index);
		};
		Rules.LoanContact = Contact(Cell(RulesTable, *Found, "LoanContact"), RulesWhere);

		const auto InUse = [Release](int RowRelease) { return RowRelease <= Release; };
		// DT_Properties also plans past the last update, in a release the other models never name.
		const auto PlaceRelease = [&Problems](const FCsvTable& Table, const std::vector<std::string>& Row, const char* Column, const std::string& Where)
		{
			const std::string Name = Cell(Table, Row, Column);
			return Name == "Later" || Name == "Never" ? CaseSim::ReleaseCount
				: CaseNameCell(Table, Row, Column, CaseSim::ReleaseNames, CaseSim::ReleaseCount, "a release", Where, Problems, CaseSim::ReleaseCount);
		};
		const FCsvTable Unlocks = Read(DataFolder, "Progression/DT_Unlocks.csv", Problems);
		const auto RouteOf = [&](const std::vector<std::string>& Row)
		{
			const std::string Where = "DT_Unlocks.csv row " + Row[0];
			FRoute Way;
			Way.bActive = InUse(CaseReleaseCell(Unlocks, Row, Where, Problems));
			Way.Cost = CentsCell(Unlocks, Row, "CostUSD", Where, Problems);
			Way.Money = static_cast<EMoney>(CaseNameCell(Unlocks, Row, "MoneyKind", MoneyNames, static_cast<int>(EMoney::Count), "a kind of money", Where, Problems));
			const std::string Route = Cell(Unlocks, Row, "Route");
			const std::string Through = Cell(Unlocks, Row, "Through");
			if (Route == "People")
			{
				Way.Contact = Contact(Through, Where);
			}
			else if (Route == "Practice")
			{
				Way.Engineering = WholeCell(Unlocks, Row, "Level", Where, Problems);
				if (Through != "Engineering")
				{
					Problems.push_back(Where + ": the property model only knows Engineering as a skill to do it yourself with");
				}
			}
			const std::string Kind = Cell(Unlocks, Row, "ReqKind");
			if (Kind == "Customers")
			{
				Way.Customers = WholeCell(Unlocks, Row, "ReqAmount", Where, Problems);
			}
			else if (Kind != "None" && !(Kind == "Owns" && Cell(Unlocks, Row, "ReqTarget") == "House")) // Owns House: having a place it fits in
			{
				Problems.push_back(Where + ": the property model can't ask for " + Kind);
			}
			return Way;
		};
		for (int Room = 0; Room < RoomCount; ++Room)
		{
			for (const std::vector<std::string>& Row : Unlocks.Rows)
			{
				if (Cell(Unlocks, Row, "Grants") == RoomNames[Room])
				{
					(Cell(Unlocks, Row, "Route") == "Practice" ? Data.Rooms[Room].Yourself : Data.Rooms[Room].Hired) = RouteOf(Row);
				}
			}
		}

		const FCsvTable Places = Read(DataFolder, "World/DT_Properties.csv", Problems);
		for (const std::vector<std::string>& Row : Places.Rows)
		{
			const std::string Where = "DT_Properties.csv row " + Row[0];
			const auto Cents = [&](const char* Column) { return CentsCell(Places, Row, Column, Where, Problems); };
			const auto Int = [&](const char* Column) { return WholeCell(Places, Row, Column, Where, Problems); };
			const auto Bool = [&](const char* Column) { return CaseBoolCell(Places, Row, Column, Where, Problems); };
			FPlaceRow Place;
			const std::string From = Cell(Places, Row, "PriceFrom");
			const std::string Tenure = Cell(Places, Row, "Tenure");
			const bool bHere = From == "Here";
			Place.bStarter = From == "Bills";
			// A front is the money-washing code's, and nobody can ask for a place they are sent to.
			Place.bActive = (Place.bStarter || bHere || From == "Unlock") && InUse(PlaceRelease(Places, Row, "Release", Where));
			Place.bHome = Cell(Places, Row, "Kind") == "Home";
			Place.Price = Cents("PriceUSD");
			Place.RentPerWeek = Cents("RentPerWeekUSD");
			Place.UpkeepPerWeek = Cents("UpkeepPerWeekUSD");
			Place.PlantSpots = Int("PlantSpots");
			Place.PlantSpotsWired = Int("PlantSpotsWired");
			Place.CrewSlots = Int("CrewSlots");
			Place.StashLevel = Int("StashLevel");
			Place.PowerLimitWatts = Int("PowerLimitWatts");
			Place.ParkingSpaces = Int("ParkingSpaces");
			Place.bFits[static_cast<int>(ERoom::GrowRoom)] = Bool("bFitsGrowRoom");
			Place.bFits[static_cast<int>(ERoom::Lab)] = Bool("bFitsLab");

			const bool bRents = Tenure == "Rent" || Tenure == "Either";
			const bool bBuys = InUse(PlaceRelease(Places, Row, "BuyRelease", Where));
			if (From == "Unlock")
			{
				for (const std::vector<std::string>& Unlock : Unlocks.Rows)
				{
					if (Cell(Unlocks, Unlock, "Grants") != Cell(Places, Row, "Grant"))
					{
						continue;
					}
					const FRoute Way = RouteOf(Unlock);
					if (bRents)
					{
						Place.Rent = Way;
						continue;
					}
					(Way.Money == EMoney::Dirty ? Place.BuyCash : Place.Buy) = Way;
					Place.Price = Place.Price == 0 ? Way.Cost : std::min(Place.Price, Way.Cost);
				}
			}
			else if (bRents)
			{
				Place.Rent.bActive = bHere;
				Place.Rent.Cost = Cents("UpfrontUSD");
			}
			if (Tenure == "Either" || (bHere && Tenure == "Buy"))
			{
				Place.Buy.bActive = true;
				Place.Buy.Cost = Place.Price;
				Place.Buy.Money = EMoney::Clean;
			}
			Place.Buy.bActive = Place.Buy.bActive && bBuys;
			Place.BuyCash.bActive = Place.BuyCash.bActive && bBuys;
			Place.bMortgage = Bool("bMortgage") && bBuys;
			Data.Places.push_back(Place);
			Load.PlaceNames.push_back(Row[0]);
		}

		ValidateData(Data, [&Problems](const char* Where, const char* Problem)
		{
			Problems.push_back(std::string(Where) + ": " + Problem);
		});
		return Load;
	}

	// The places for one DT_GameRules preset, such as FullDemo, the way the game will switch
	// them: the DT_PropertyRules row the preset's PropertyRules column names, or none for None.
	inline FPropertyDataLoad LoadPropertyDataForPreset(const std::string& DataFolder, const std::string& Preset)
	{
		FPropertyDataLoad Load;
		const FCsvTable Game = CrewDataDetail::Read(DataFolder, "Core/DT_GameRules.csv", Load.Problems);
		const std::vector<std::string>* Row = CrewDataDetail::FindRow(Game, Preset);
		Load.RulesRow = Row != nullptr ? Cell(Game, *Row, "PropertyRules") : std::string();
		if (Load.RulesRow.empty())
		{
			Load.Problems.push_back("DT_GameRules.csv has no PropertyRules for " + Preset);
		}
		else if (Load.RulesRow != "None")
		{
			return LoadPropertyData(DataFolder, Load.RulesRow);
		}
		return Load;
	}
}
