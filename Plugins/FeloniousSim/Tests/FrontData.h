// Reads the numbers for running a front for the tests: the tables in Data/Fronts and the shop's
// door in Data/World/DT_Places, the same files Unreal will import, for one row of
// DT_FrontVisitRules. Rows from a later release than that row's are left out, as the game will do.
//
// Every place, topic and condition is matched to a name in FrontModel.h, so a typo in a table
// fails the tests instead of quietly doing nothing in the game.

#pragma once

#include "CrewData.h" // the cell readers and the releases' names
#include "LaunderingData.h"
#include "Fronts/FrontModel.h"

#include <algorithm>
#include <string>
#include <vector>

namespace SimTest
{
	struct FFrontDataLoad
	{
		FrontSim::FData Data;
		std::string RulesRow; // the DT_FrontVisitRules row, or None
		// Row names, by index into the list of the same name in Data.
		std::vector<std::string> KindNames, FaultNames, FindNames, RegularNames, NewsNames, QuestionNames, UpgradeNames;
		std::vector<std::string> Problems;

		static int Row(const std::vector<std::string>& Names, const std::string& Name)
		{
			const auto Found = std::find(Names.begin(), Names.end(), Name);
			return Found == Names.end() ? -1 : static_cast<int>(Found - Names.begin());
		}
	};

	namespace FrontDataDetail
	{
		// One row of a table, with a reader for its cells, and whether its release has come.
		struct FFrontRow
		{
			const FCsvTable& Table;
			const std::vector<std::string>& Cells;
			std::string Where;
			std::vector<std::string>& Problems;
			bool bActive = false;

			std::string Text(const char* Column) const { return Cell(Table, Cells, Column); }
			int Whole(const std::string& Column) const { return WholeCell(Table, Cells, Column, Where, Problems); }
			bool Bool(const char* Column) const { return CaseBoolCell(Table, Cells, Column, Where, Problems); }
			FrontSim::FCents Cents(const char* Column) const { return CrewDataDetail::CentsCell(Table, Cells, Column, Where, Problems); }
			float Number(const std::string& Column) const
			{
				float Value = 0.f;
				NumberCell(Table, Cells, Column, Value, Where, Problems);
				return Value;
			}
			template <typename TEnum>
			TEnum Name(const char* Column, const char* const* Names, int Count, const char* What) const
			{
				return static_cast<TEnum>(CaseNameCell(Table, Cells, Column, Names, Count, What, Where, Problems));
			}
		};
	}

	// RulesRow: the row of DT_FrontVisitRules to play, such as Stage3. Money has the front types, which the kinds follow.
	inline FFrontDataLoad LoadFrontData(const std::string& DataFolder, const std::string& RulesRow, const FLaunderingData& Money)
	{
		using namespace CrewDataDetail; // Read, FindRow and CentsCell
		using namespace FrontSim;
		using FRow = FrontDataDetail::FFrontRow;
		FFrontDataLoad Load;
		Load.RulesRow = RulesRow;
		FData& Data = Load.Data;
		std::vector<std::string>& Problems = Load.Problems;

		const FCsvTable VisitTable = Read(DataFolder, "Fronts/DT_FrontVisitRules.csv", Problems);
		const std::vector<std::string>* Found = FindRow(VisitTable, RulesRow);
		if (Found == nullptr)
		{
			Problems.push_back("DT_FrontVisitRules.csv has no row " + RulesRow);
			return Load;
		}
		Data.bEnabled = true;

		const int Release = CaseReleaseCell(VisitTable, *Found, "DT_FrontVisitRules.csv row " + RulesRow, Problems);
		const auto Each = [&](const std::string& File, std::vector<std::string>* OutNames, const auto& Visit)
		{
			const FCsvTable Table = Read(DataFolder, "Fronts/" + File + ".csv", Problems);
			for (const std::vector<std::string>& Cells : Table.Rows)
			{
				FRow Row{ Table, Cells, File + ".csv row " + Cells[0], Problems };
				Row.bActive = CaseReleaseCell(Table, Cells, Row.Where, Problems) <= Release;
				if (OutNames)
				{
					OutNames->push_back(Cells[0]);
				}
				Visit(Row);
			}
		};
		// A row's number in another table, or -1 for None.
		const auto Link = [&Problems](const FRow& Row, const char* Column, const std::vector<std::string>& Names)
		{
			const std::string Name = Row.Text(Column);
			const int Index = FFrontDataLoad::Row(Names, Name);
			if (Index < 0 && Name != "None")
			{
				Problems.push_back(Row.Where + ": " + Column + " names no row called " + Name);
			}
			return Index;
		};

		const FRow Rules{ VisitTable, *Found, "DT_FrontVisitRules.csv row " + RulesRow, Problems };
		FVisitRules& Visit = Data.Visit;
		Visit.FirstVisitWeek = Rules.Whole("FirstVisitWeek");
		Visit.RoutineEveryWeeks = Rules.Whole("RoutineEveryWeeks");
		Visit.LetterAfterDays = Rules.Whole("LetterAfterDays");
		Visit.VisitAfterLetterDays = Rules.Whole("VisitAfterLetterDays");
		Visit.LeastWeeksBetween = Rules.Whole("LeastWeeksBetween");
		Visit.VisitHour = Rules.Whole("VisitHour");
		Visit.QuestionsToYou = Rules.Whole("QuestionsToYou");
		Visit.QuestionsToAttendant = Rules.Whole("QuestionsToAttendant");
		Visit.GoodAnswerShare = Rules.Number("GoodAnswerShare");
		Visit.CaughtLieShare = Rules.Number("CaughtLieShare");
		Visit.SparePileBoxes = Rules.Whole("SparePileBoxes");
		Visit.ChairsBusyFrom = Rules.Whole("ChairsBusyFrom");
		Visit.BusyWeekPercent = Rules.Number("BusyWeekPercent");

		// Kinds of front, in the money model's order. The door is in DT_Places, in the row of the same name.
		for (const LaunderingSim::FFrontType& Type : Money.Setup.FrontTypes)
		{
			Load.KindNames.push_back(Type.Name);
		}
		Data.Kinds.resize(Load.KindNames.size());
		const FCsvTable Places = Read(DataFolder, "World/DT_Places.csv", Problems);
		Each("DT_FrontRules", nullptr, [&](const FRow& Row)
		{
			const int Index = FFrontDataLoad::Row(Load.KindNames, Row.Cells[0]);
			const std::vector<std::string>* Place = FindRow(Places, Row.Cells[0]);
			if (Index < 0 || !Row.bActive)
			{
				return; // a front from a later release
			}
			FKind& Kind = Data.Kinds[static_cast<size_t>(Index)];
			Kind.bActive = true;
			if (Place == nullptr)
			{
				Problems.push_back(Row.Where + ": there is no such place in DT_Places.csv, so nobody knows when it opens");
			}
			else
			{
				Kind.OpenHour = WholeCell(Places, *Place, "OpenHour", "DT_Places.csv row " + Row.Cells[0], Problems);
			}
			Kind.SpendPerVisit = Row.Cents("SpendPerVisitUSD");
			Kind.MachinesPerVisit = Row.Whole("MachinesPerVisit");
			Kind.HoursPerVisit = Row.Whole("HoursPerVisit");
			Kind.StartWordPercent = Row.Number("StartWordPercent");
			Kind.WordMoveShare = Row.Number("WordMoveShare");
			Kind.WordUntendedPercent = Row.Number("WordUntendedPercent");
			Kind.WordPerCare = Row.Number("WordPerCare");
			Kind.WordLostPerWalkout = Row.Number("WordLostPerWalkout");
			Kind.WordPerTableBox = Row.Number("WordPerTableBox");
			Kind.AttendantCare = Row.Number("AttendantCare");
			Kind.CareFadePerDay = Row.Number("CareFadePerDay");
			Kind.BrokenAtStart = Row.Whole("BrokenAtStart");
			Kind.NewFaultsPerWeek = Row.Number("NewFaultsPerWeek");
			Kind.AttendantFixDays = Row.Whole("AttendantFixDays");
			Kind.BoxPrice = Row.Cents("BoxPriceUSD");
			Kind.MostBoxesAnOrder = Row.Whole("MostBoxesAnOrder");
			Kind.TableBoxes = Row.Whole("TableBoxes");
			Kind.TableTakenPerDay = Row.Whole("TableTakenPerDay");
			Kind.EdgeFromShare = Row.Number("EdgeFromShare");
			Kind.FarOverFromShare = Row.Number("FarOverFromShare");
			Kind.OffPerOldMachine = Row.Cents("OffPerOldMachineUSD");
		});
		Each("DT_FrontHours", nullptr, [&](const FRow& Row)
		{
			const int Index = FFrontDataLoad::Row(Load.KindNames, Row.Text("FrontType"));
			const int Hour = Row.Whole("Hour");
			static const char* const Days[] = { "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday", "Sunday" };
			for (int Day = 0; Index >= 0 && Row.bActive && Hour >= 0 && Hour < HoursPerDay && Day < DaysPerWeek; ++Day)
			{
				Data.Kinds[static_cast<size_t>(Index)].HourShare[Day][Hour] = Row.Number(std::string(Days[Day]) + "Percent") / 100.f;
			}
		});

		int Chores = 0;
		Each("DT_FrontChores", nullptr, [&](const FRow& Row)
		{
			const int Index = CaseSim::FindName(ChoreNames, ChoreCount, Row.Cells[0].c_str());
			if (Index >= 0 && Row.bActive)
			{
				++Chores;
				Data.Chores[Index].CarePoints = Row.Number("CarePoints");
				Data.Chores[Index].FindsIn = Row.Name<EPlace>("FindsIn", PlaceNames, PlaceCount, "a place");
				Data.Chores[Index].FindPercent = Row.Number("FindPercent");
			}
		});
		if (Chores != ChoreCount)
		{
			Problems.push_back("DT_FrontChores.csv needs a row for each chore in FrontModel.h: Mop, Lint and Fold");
		}
		Each("DT_FrontFaults", &Load.FaultNames, [&](const FRow& Row)
		{
			FFaultRow Fault;
			Fault.Weight = Row.bActive ? Row.Number("Weight") : 0.f;
			Fault.Part = Row.Cents("PartUSD");
			Fault.Repairman = Row.Cents("RepairmanUSD");
			Fault.RepairmanDays = Row.Whole("RepairmanDays");
			if (Row.Bool("bHoldsFind"))
			{
				// What's inside is what gets lost there, so the fault is named after the place.
				const int Place = CaseSim::FindName(PlaceNames, PlaceCount, Row.Cells[0].c_str());
				Fault.HoldsFind = static_cast<EPlace>(std::max(0, Place));
				if (Place < 0)
				{
					Problems.push_back(Row.Where + ": bHoldsFind needs a fault named after a place things are found in");
				}
			}
			Data.Faults.push_back(Fault);
		});
		Each("DT_FrontRegulars", &Load.RegularNames, [&](const FRow& Row)
		{
			FRegularRow Regular;
			Regular.bActive = Row.bActive;
			LaunderingDataDetail::Weekday(Row.Text("DayOfWeek"), Regular.Day);
			Regular.Hour = Row.Whole("Hour");
			Data.Regulars.push_back(Regular);
		});
		Each("DT_FrontFinds", &Load.FindNames, [&](const FRow& Row)
		{
			FFindRow Find;
			Find.bActive = Row.bActive;
			Find.FoundIn = Row.Name<EPlace>("FoundIn", PlaceNames, PlaceCount, "a place");
			Find.Regular = Link(Row, "Regular", Load.RegularNames);
			Find.WordIfReturned = Row.Number("WordIfReturned");
			Find.CashIfKept = Row.Cents("CashIfKeptUSD");
			Find.bCanReturn = !Row.Text("ReturnText").empty();
			Find.bRepeats = Row.Bool("bRepeats");
			Find.bNeedsRivals = Row.Text("Needs") != "None";
			Data.Finds.push_back(Find);
		});
		Each("DT_FrontWeeks", &Load.NewsNames, [&](const FRow& Row)
		{
			FNewsRow News;
			News.bActive = Row.bActive;
			News.Weight = Row.Number("Weight");
			News.VisitsPercent = Row.Number("VisitsPercent");
			News.HeardFrom = Link(Row, "HeardFrom", Load.RegularNames);
			Data.News.push_back(News);
		});
		Data.OrdinaryWeek = FFrontDataLoad::Row(Load.NewsNames, "Ordinary");
		Each("DT_FrontQuestions", &Load.QuestionNames, [&](const FRow& Row)
		{
			FQuestionRow Question;
			Question.bActive = Row.bActive;
			Question.About = Row.Name<ETopic>("AsksAbout", TopicNames, TopicCount, "something he asks about");
			Question.bToAttendant = Row.Text("AskedOf") == "Attendant";
			Question.TrueHelpsWhen = Row.Name<ECondition>("TrueHelpsWhen", ConditionNames, ConditionCount, "a condition");
			Question.StoryHoldsWhen = Row.Name<ECondition>("StoryHoldsWhen", ConditionNames, ConditionCount, "a condition");
			Data.Questions.push_back(Question);
		});
		Each("DT_FrontUpgrades", &Load.UpgradeNames, [&](const FRow& Row)
		{
			FUpgradeRow Upgrade;
			Upgrade.bActive = Row.bActive;
			Upgrade.Price = Row.Cents("PriceUSD");
			Upgrade.VisitsPercentAdded = Row.Number("VisitsPercentAdded");
			Upgrade.UncountedPointsAdded = Row.Number("UncountedPointsAdded");
			Upgrade.WeeklyCost = Row.Cents("WeeklyCostUSD");
			Data.Upgrades.push_back(Upgrade);
		});

		ValidateData(Data, [&Problems](const char* Where, const char* Problem)
		{
			Problems.push_back(std::string(Where) + ": " + Problem);
		});
		return Load;
	}

	// The fronts for one DT_GameRules preset, such as FullDemo, the way the game will switch them:
	// the DT_FrontVisitRules row the preset's FrontVisitRules column names, or none for None.
	inline FFrontDataLoad LoadFrontDataForPreset(const std::string& DataFolder, const std::string& Preset, const FLaunderingData& Money)
	{
		FFrontDataLoad Load;
		const FCsvTable Game = CrewDataDetail::Read(DataFolder, "Core/DT_GameRules.csv", Load.Problems);
		const std::vector<std::string>* Row = CrewDataDetail::FindRow(Game, Preset);
		Load.RulesRow = Row != nullptr ? Cell(Game, *Row, "FrontVisitRules") : std::string();
		if (Load.RulesRow.empty())
		{
			Load.Problems.push_back("DT_GameRules.csv has no FrontVisitRules for " + Preset);
		}
		else if (Load.RulesRow != "None")
		{
			return LoadFrontData(DataFolder, Load.RulesRow, Money);
		}
		return Load;
	}
}
