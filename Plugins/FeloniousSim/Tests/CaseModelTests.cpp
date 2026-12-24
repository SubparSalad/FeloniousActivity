// Automated tests for the case file. They read the real data tables in Data/Law,
// so they also check that the tuned numbers still play the way the law side
// design wants: talk alone never gets a warrant, police need fresh evidence from
// more than one source to search a home, a player who goes quiet sees the case go
// cold, and a player who gets caught can see what gave them away.
// Run them with: bash Tools/test-sim.sh
//
// The heat runs at the end play the heat model hour by hour and feed its heat
// into the case file, so the two models are tested together.

#include "CaseData.h"
#include "EconomyData.h"
#include "HeatData.h"
#include "LaunderingData.h"
#include "TestFramework.h"

#include "Case/CaseModel.h"
#include "Economy/EconomyModel.h"
#include "Heat/HeatModel.h"
#include "Laundering/LaunderingModel.h"
#include "Rivals/RivalModel.h"
#include "Road/RoadModel.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <limits>
#include <regex>
#include <sstream>
#include <string>
#include <type_traits>
#include <vector>

using namespace CaseSim;
using HeatSim::EHeatEvent;

// Saves copy the case as it is, and the arrest report goes to the court phase
// as it is, so both must stay plain data.
static_assert(std::is_trivially_copyable_v<FCase>, "FCase must stay plain data so saves can copy it");
static_assert(std::is_trivially_copyable_v<FArrestReport>, "FArrestReport must stay plain data");

namespace
{
	std::string Root()
	{
		const char* FromEnvironment = std::getenv("SIM_REPO_ROOT");
		return FromEnvironment ? FromEnvironment : ".";
	}

	std::string ReadText(const std::string& Path)
	{
		std::ifstream File(Path);
		std::stringstream Text;
		Text << File.rdbuf();
		return Text.str();
	}

	const SimTest::FCaseDataLoad& Stage2Load()
	{
		static const SimTest::FCaseDataLoad Loaded = SimTest::LoadCaseData(Root() + "/Data", "Stage2");
		return Loaded;
	}

	const SimTest::FCaseDataLoad& Stage3Load()
	{
		static const SimTest::FCaseDataLoad Loaded = SimTest::LoadCaseData(Root() + "/Data", "Stage3");
		return Loaded;
	}

	const FData& Stage2()
	{
		return Stage2Load().Data;
	}

	const FData& Stage3()
	{
		return Stage3Load().Data;
	}

	// The same numbers with no chain of custody rolls, so every strength is exact.
	FData Exact(const FData& Data)
	{
		FData Out = Data;
		Out.Rules.SkippedStepChance = 0.f;
		Out.Rules.CustodyGapChance = 0.f;
		return Out;
	}

	const SimTest::FHeatDataLoad& HeatLoad()
	{
		static const SimTest::FHeatDataLoad Loaded = SimTest::LoadHeatData(Root() + "/Data", "FullDemo");
		return Loaded;
	}

	constexpr FLink Me{ ELinkKind::Person, 1 };
	constexpr FLink Home{ ELinkKind::Place, 10 };
	constexpr FLink Stash{ ELinkKind::Place, 20 };
	constexpr FLink Front{ ELinkKind::Business, 40 };

	// In-game minutes at an hour of a day. Day 1 starts at 0.
	std::int64_t At(int Day, int Hour)
	{
		return static_cast<std::int64_t>(Day - 1) * MinutesPerDay + static_cast<std::int64_t>(Hour) * MinutesPerHour;
	}

	// A new case on the player, at 07:00 on day 1, two hours before the detective's review.
	FCase Start(const FData& Data, std::uint64_t Seed = 1)
	{
		return NewCase(Data, Seed, Me, Home, At(1, 7));
	}

	const FEvidenceRow& Row(const FData& Data, EEvidence Kind)
	{
		return Data.Evidence[static_cast<int>(Kind)];
	}

	float PerUnit(const FData& Data, EHeatEvent Event)
	{
		return Data.HeatFeeds[static_cast<int>(Event)].StrengthPerUnit;
	}

	float PerUnit(const FData& Data, EMoneySignal Signal)
	{
		return Data.MoneyFeeds[static_cast<int>(Signal)].StrengthPerUnit;
	}

	// The heat model's running totals, as SyncHeat reads them.
	struct FHeatTotals
	{
		float Lifetime[HeatSim::EventCount] = {};
	};

	float AddHeat(FCase& Case, const FData& Data, FHeatTotals& Heat, EHeatEvent Event, float Amount, FLink Place = Home)
	{
		Heat.Lifetime[static_cast<int>(Event)] += Amount;
		return SyncHeat(Case, Data, Heat.Lifetime, Place);
	}

	std::vector<FHourReport> RunHours(FCase& Case, const FData& Data, int Hours)
	{
		std::vector<FHourReport> Reports;
		for (int Hour = 0; Hour < Hours; ++Hour)
		{
			Reports.push_back(AdvanceGameHour(Case, Data));
		}
		return Reports;
	}

	// Runs the clock up to a time, one hour at a time.
	std::vector<FHourReport> RunUntil(FCase& Case, const FData& Data, std::int64_t Minute)
	{
		std::vector<FHourReport> Reports;
		while (Case.Minute < Minute)
		{
			Reports.push_back(AdvanceGameHour(Case, Data));
		}
		return Reports;
	}

	int CountKind(const FCase& Case, EEvidence Kind)
	{
		int Count = 0;
		for (int Index = 0; Index < Case.ItemCount; ++Index)
		{
			Count += Case.Items[Index].Kind == Kind ? 1 : 0;
		}
		return Count;
	}

	const FItem* LastOfKind(const FCase& Case, EEvidence Kind)
	{
		for (int Index = Case.ItemCount - 1; Index >= 0; --Index)
		{
			if (Case.Items[Index].Kind == Kind)
			{
				return &Case.Items[Index];
			}
		}
		return nullptr;
	}

	float NowOf(const FCase& Case, const FData& Data, int ItemId)
	{
		const FItem* Item = FindItem(Case, ItemId);
		return Item != nullptr ? ItemStrengthNow(Case, Data, *Item) : -1.f;
	}

	int ChargeIndex(const SimTest::FCaseDataLoad& Load, const std::string& Name)
	{
		for (size_t Index = 0; Index < Load.ChargeNames.size(); ++Index)
		{
			if (Load.ChargeNames[Index] == Name)
			{
				return static_cast<int>(Index);
			}
		}
		EXPECT_TRUE(false, "DT_CaseCharges has no charge " + Name);
		return 0;
	}

	std::int64_t BailOf(const SimTest::FCaseDataLoad& Load, const std::string& Name)
	{
		return Load.Data.Charges[ChargeIndex(Load, Name)].BailCents;
	}

	std::vector<std::string> ChargesOf(const SimTest::FCaseDataLoad& Load, const FArrestReport& Report)
	{
		std::vector<std::string> Names;
		for (int Index = 0; Index < Report.ChargeCount; ++Index)
		{
			const int Charge = Report.Charges[Index].Charge;
			Names.push_back(Charge >= 0 && Charge < static_cast<int>(Load.ChargeNames.size()) ? Load.ChargeNames[static_cast<size_t>(Charge)] : "?");
		}
		return Names;
	}

	bool Has(const std::vector<std::string>& Names, const std::string& Name)
	{
		return std::find(Names.begin(), Names.end(), Name) != Names.end();
	}

	std::string Joined(const std::vector<std::string>& Names)
	{
		std::string Out;
		for (const std::string& Name : Names)
		{
			Out += (Out.empty() ? "" : ", ") + Name;
		}
		return Out.empty() ? "none" : Out;
	}

	const FFiledCharge* FiledCharge(const SimTest::FCaseDataLoad& Load, const FArrestReport& Report, const std::string& Name)
	{
		const int Wanted = ChargeIndex(Load, Name);
		for (int Index = 0; Index < Report.ChargeCount; ++Index)
		{
			if (Report.Charges[Index].Charge == Wanted)
			{
				return &Report.Charges[Index];
			}
		}
		return nullptr;
	}

	// The usual case at home, with no time passing: three sales to the undercover
	// officer and an officer who saw the grow through the door.
	void BuildHomeCase(FCase& Case, const FData& Data, int Buys = 3, bool bPlainView = true)
	{
		for (int Buy = 0; Buy < Buys; ++Buy)
		{
			RecordUndercoverBuy(Case, Data, 3.5f, 4200, Home);
		}
		if (bPlainView)
		{
			RecordEvidence(Case, Data, EEvidence::PlainView, 1.f, Home, EBasis::PlainView, 0);
		}
	}

	// Runs to the first review, which signs a search warrant for the home case,
	// then to the hour it is served.
	FHourReport RunToServedSearch(FCase& Case, const FData& Data)
	{
		for (int Hour = 0; Hour < 30 * HoursPerDay; ++Hour)
		{
			const FHourReport Report = AdvanceGameHour(Case, Data);
			if (Report.bServeWarrant)
			{
				return Report;
			}
		}
		EXPECT_TRUE(false, "a search warrant was signed and served within 30 days");
		return FHourReport{};
	}

	bool IsSeizedKind(EEvidence Kind)
	{
		return Kind == EEvidence::SearchRecord || Kind == EEvidence::ProductSeized || Kind == EEvidence::GrowSeized
			|| Kind == EEvidence::PackagingSeized || Kind == EEvidence::CashSeized || Kind == EEvidence::PhoneSeized
			|| Kind == EEvidence::NotebookSeized;
	}
}

// ---------------------------------------------------------------------------
// The data tables

SIM_TEST("the case data tables load, and every evidence kind, feed, warrant and charge in them is one the case file knows")
{
	for (const std::string& Problem : Stage2Load().Problems)
	{
		EXPECT_TRUE(false, "Stage2: " + Problem);
	}
	for (const std::string& Problem : Stage3Load().Problems)
	{
		EXPECT_TRUE(false, "Stage3: " + Problem);
	}
	static const SimTest::FCaseDataLoad Crewed = SimTest::LoadCaseData(Root() + "/Data", "Update2");
	for (const std::string& Problem : Crewed.Problems)
	{
		EXPECT_TRUE(false, "Update2: " + Problem);
	}
	EXPECT_TRUE(Stage2().Rules.bEnabled && Stage3().Rules.bEnabled && Crewed.Data.Rules.bEnabled, "the Stage2, Stage3 and Update2 rows switch the case file on");
	EXPECT_TRUE(Stage2().Rules.Release == ERelease::Stage2 && Stage3().Rules.Release == ERelease::Stage3 && Crewed.Data.Rules.Release == ERelease::Update2,
		"each row plays its own release");
	for (int Kind = 0; Kind < EvidenceCount; ++Kind)
	{
		// What crew members say and do is evidence only once there is a crew, in Update 2.
		const EEvidence What = static_cast<EEvidence>(Kind);
		const bool bCrew = What == EEvidence::KnownAssociates || What == EEvidence::CrewArrest || What == EEvidence::CrewStatement || What == EEvidence::CrewTip;
		const bool bMoney = Stage3().Evidence[Kind].Track == ETrack::Money;
		// The notebook comes with demo version 4, which belongs to stage 3.
		const bool bNotebook = What == EEvidence::NotebookSeized;
		EXPECT_TRUE(Crewed.Data.Evidence[Kind].bActive, std::string("Update 2 uses evidence ") + EvidenceNames[Kind]);
		EXPECT_TRUE(Stage3().Evidence[Kind].bActive == !bCrew, std::string("stage 3 uses everything but the crew's: ") + EvidenceNames[Kind]);
		EXPECT_TRUE(Stage2().Evidence[Kind].bActive == (!bMoney && !bCrew && !bNotebook), std::string("stage 2 uses the street evidence only: ") + EvidenceNames[Kind]);
	}
	for (int Signal = 0; Signal < CrewSignalCount; ++Signal)
	{
		EXPECT_TRUE(!Stage2().CrewFeeds[Signal].bActive && !Stage3().CrewFeeds[Signal].bActive && Crewed.Data.CrewFeeds[Signal].bActive,
			std::string("crew signals feed the case from Update 2: ") + CrewSignalNames[Signal]);
	}
	for (int Signal = 0; Signal < MoneySignalCount; ++Signal)
	{
		EXPECT_TRUE(!Stage2().MoneyFeeds[Signal].bActive && Stage3().MoneyFeeds[Signal].bActive,
			std::string("money signals feed the case from stage 3: ") + MoneySignalNames[Signal]);
	}
	for (int Type = 0; Type < WarrantCount; ++Type)
	{
		EXPECT_TRUE(Stage2().Warrants[Type].bActive, std::string("stage 2 has the warrant ") + WarrantNames[Type]);
	}
	for (int Index = 0; Index < Stage2().ChargeCount; ++Index)
	{
		const FChargeRow& Charge = Stage3().Charges[Index];
		const std::string& Name = Stage3Load().ChargeNames[static_cast<size_t>(Index)];
		const bool bCrew = Name == "Conspiracy"; // needs a crew to conspire with
		EXPECT_TRUE(Crewed.Data.Charges[Index].bActive, "Update 2 uses every charge: " + Name);
		EXPECT_TRUE(Charge.bActive == !bCrew, "stage 3 uses every charge but the crew's: " + Name);
		EXPECT_TRUE(Stage2().Charges[Index].bActive == (Charge.Track == ETrack::Street && !bCrew), "stage 2 files street charges only: " + Name);
	}
}

SIM_TEST("the Unreal case row structs have every column of the case tables, and the loader reads every one")
{
	const std::string Folder = Root() + "/Plugins/FeloniousSim/Source/FeloniousSim";
	const std::string Header = ReadText(Folder + "/Public/Case/CaseDataRows.h");
	const std::string Source = ReadText(Folder + "/Private/Case/CaseDataRows.cpp");
	EXPECT_TRUE(!Header.empty() && !Source.empty(), "CaseDataRows.h and CaseDataRows.cpp can be read");

	const auto StructBody = [&Header](const std::string& Name)
	{
		const size_t Start = Header.find("struct FELONIOUSSIM_API " + Name);
		const size_t End = Header.find("};", Start);
		return Start == std::string::npos ? std::string() : Header.substr(Start, End - Start);
	};
	const auto CheckTable = [&](const std::string& File, const std::string& StructName)
	{
		const std::string Body = StructBody(StructName);
		EXPECT_TRUE(!Body.empty(), StructName + " is in CaseDataRows.h");
		const SimTest::FCsvTable Table = SimTest::ReadCsv(Root() + "/Data/Law/" + File);
		EXPECT_TRUE(Table.Header.size() > 2, File + " can be read");
		for (size_t Index = 1; Index < Table.Header.size(); ++Index)
		{
			const std::string& Column = Table.Header[Index];
			const bool bFound = Body.find(" " + Column + ";") != std::string::npos || Body.find(" " + Column + " =") != std::string::npos;
			EXPECT_TRUE(bFound, StructName + " has no property for the column " + Column + " of " + File);
			if (Column != "DisplayName" && Column != "Notes")
			{
				const std::regex Read("Row\\." + Column + "\\b");
				EXPECT_TRUE(std::regex_search(Source, Read), "CaseDataRows.cpp never reads the column " + Column + " of " + File);
			}
		}
	};
	CheckTable("DT_CaseRules.csv", "FCaseRulesRow");
	CheckTable("DT_CaseEvidence.csv", "FCaseEvidenceRow");
	CheckTable("DT_CaseFeeds.csv", "FCaseFeedRow");
	CheckTable("DT_CaseWarrants.csv", "FCaseWarrantRow");
	CheckTable("DT_CaseCharges.csv", "FCaseChargeRow");
	EXPECT_TRUE(Source.find("ValidateData(") != std::string::npos, "the Unreal loader runs the same checks as the tests");
}

SIM_TEST("the data check (Tools/check-data.py) knows the same evidence, sources, lines, warrants, money signals and outcomes as the case file")
{
	const std::string Checker = ReadText(Root() + "/Tools/check-data.py");
	const auto ListIn = [&Checker](const std::string& Name)
	{
		std::vector<std::string> Names;
		const size_t Start = Checker.find("\n" + Name + " = [");
		if (Start == std::string::npos)
		{
			return Names;
		}
		const size_t End = Checker.find(']', Start);
		const std::string Body = Checker.substr(Start, End - Start);
		const std::regex Quoted("\"([A-Za-z0-9]+)\"");
		for (auto Match = std::sregex_iterator(Body.begin(), Body.end(), Quoted); Match != std::sregex_iterator(); ++Match)
		{
			Names.push_back((*Match)[1]);
		}
		return Names;
	};
	const auto Same = [](const std::vector<std::string>& Listed, const char* const* Names, int Count, const std::string& What)
	{
		EXPECT_TRUE(static_cast<int>(Listed.size()) == Count, What + " in check-data.py: " + std::to_string(Listed.size())
			+ " names, the case file has " + std::to_string(Count));
		for (int Index = 0; Index < Count && Index < static_cast<int>(Listed.size()); ++Index)
		{
			EXPECT_TRUE(Listed[static_cast<size_t>(Index)] == Names[Index], What + ": check-data.py has " + Listed[static_cast<size_t>(Index)]
				+ " where the case file has " + Names[Index]);
		}
	};
	Same(ListIn("CASE_RELEASES"), ReleaseNames, ReleaseCount, "CASE_RELEASES");
	Same(ListIn("CASE_SOURCES"), SourceNames, SourceCount, "CASE_SOURCES");
	Same(ListIn("CASE_TRACKS"), TrackNames, TrackCount, "CASE_TRACKS");
	Same(ListIn("CASE_EVIDENCE"), EvidenceNames, EvidenceCount, "CASE_EVIDENCE");
	Same(ListIn("CASE_LINES"), LineNames, LineCount, "CASE_LINES");
	Same(ListIn("CASE_WARRANTS"), WarrantNames, WarrantCount, "CASE_WARRANTS");
	Same(ListIn("CASE_MONEY_SIGNALS"), MoneySignalNames, MoneySignalCount, "CASE_MONEY_SIGNALS");
	Same(ListIn("CASE_CAUGHT"), CaughtNames + 1, CaughtCount - 1, "CASE_CAUGHT");
}

SIM_TEST("every getting-caught outcome is a column of the progression's carryover table, so its code can pick the column by name")
{
	const std::string Table = ReadText(Root() + "/Data/Progression/DT_CaughtCarryover.csv");
	const std::string Header = Table.substr(0, Table.find('\n'));
	std::vector<std::string> Columns;
	std::stringstream Cells(Header);
	for (std::string Cell; std::getline(Cells, Cell, ',');)
	{
		Columns.push_back(Cell.size() && Cell.back() == '\r' ? Cell.substr(0, Cell.size() - 1) : Cell);
	}
	EXPECT_TRUE(!Columns.empty(), "DT_CaughtCarryover.csv has a header");
	EXPECT_TRUE(std::string(CaughtNames[0]) == "None", "None comes first and is no column: nothing happened");
	for (int Outcome = 1; Outcome < CaughtCount; ++Outcome)
	{
		EXPECT_TRUE(std::find(Columns.begin(), Columns.end(), CaughtNames[Outcome]) != Columns.end(),
			std::string("DT_CaughtCarryover has a column ") + CaughtNames[Outcome]);
	}
}

SIM_TEST("every money signal the money model sends has a feed row name the case file knows, so the glue can match them")
{
	for (int Signal = 0; Signal < LaunderingSim::SignalCount; ++Signal)
	{
		EXPECT_TRUE(FindMoneySignal(LaunderingSim::SignalNames[Signal]) >= 0,
			std::string("the case file knows the money model's signal ") + LaunderingSim::SignalNames[Signal]);
		EXPECT_TRUE(FindMoneySignal(MoneySignalNames[Signal]) == Signal, std::string("FindMoneySignal finds ") + MoneySignalNames[Signal]);
	}
	EXPECT_TRUE(FindMoneySignal("NotASignal") == -1 && FindMoneySignal(nullptr) == -1, "an unknown name finds nothing");
}

SIM_TEST("the tuned lines: smell complaints and neighbors' tips alone, however many, can't reach probable cause")
{
	const FData Data = Exact(Stage2());
	const FRules& Rules = Data.Rules;
	EXPECT_TRUE(Rules.OpenCaseAt <= Rules.ReasonableSuspicionAt && Rules.ReasonableSuspicionAt < Rules.ProbableCauseAt
		&& Rules.ProbableCauseAt < Rules.BeyondDoubtAt, "the lines go open case, reasonable suspicion, probable cause, beyond doubt");
	// At best, both kinds at their caps with one corroborating source.
	const float Best = (Row(Data, EEvidence::NeighborTip).MaxStrength + Row(Data, EEvidence::SmellComplaint).MaxStrength)
		* (1.f + Rules.CorroborationPercent / 100.f);
	EXPECT_LT(Best, Rules.ProbableCauseAt, "tips and smell at their caps, corroborating each other");

	// And played: ten days of a stinking hallway and a stream of visitors, every tip confirmed.
	FCase Case = Start(Data);
	FHeatTotals Heat;
	float Highest = 0.f;
	for (int Hour = 0; Hour < 10 * HoursPerDay; ++Hour)
	{
		AddHeat(Case, Data, Heat, EHeatEvent::SmellLeak, 5.f);
		AddHeat(Case, Data, Heat, EHeatEvent::SaleAtDoor, 2.f);
		AddHeat(Case, Data, Heat, EHeatEvent::VisitorAtNight, 2.f);
		const FHourReport Report = AdvanceGameHour(Case, Data);
		Highest = std::max(Highest, Report.Strength);
		EXPECT_TRUE(Report.RulingCount == 0, "the detective never asks a judge on smell and tips");
	}
	EXPECT_GE(Highest, Rules.ReasonableSuspicionAt, "a stinking, busy hallway does reach reasonable suspicion");
	EXPECT_LT(Highest, Rules.ProbableCauseAt, "a stinking, busy hallway's case at its strongest");
}

// ---------------------------------------------------------------------------
// Switched off before stage 2

SIM_TEST("the case file is switched off in both one-room demo presets: their CaseRules is None")
{
	for (const char* Preset : { "VersionOne", "FullDemo" })
	{
		std::string RulesRow;
		const SimTest::FCaseDataLoad Load = SimTest::LoadCaseDataForPreset(Root() + "/Data", Preset, &RulesRow);
		EXPECT_TRUE(RulesRow == "None", std::string(Preset) + "'s CaseRules is None, not " + RulesRow);
		EXPECT_TRUE(Load.Problems.empty() && !Load.Data.Rules.bEnabled, std::string(Preset) + " loads with the case file off");
	}
	const std::string Rules = ReadText(Root() + "/Plugins/FeloniousSim/Source/FeloniousSim/Public/Core/GameRulesRow.h");
	EXPECT_TRUE(Rules.find("FName CaseRules;") != std::string::npos, "the Unreal game rules row has the CaseRules switch");
}

SIM_TEST("before stage 2 the case file is off: heat, buys, searches and money add nothing, and nothing ever happens")
{
	FData Tables = Stage3();
	Tables.Rules.bEnabled = false; // the tables are there, but no rules row is in use
	for (const FData& Data : { FData{}, Tables, SimTest::LoadCaseDataForPreset(Root() + "/Data", "FullDemo").Data })
	{
		FCase Case = Start(Data);
		FHeatTotals Heat;
		for (int Hour = 0; Hour < 5 * HoursPerDay; ++Hour)
		{
			EXPECT_TRUE(AddHeat(Case, Data, Heat, EHeatEvent::SmellLeak, 5.f) == 0.f, "smell adds nothing");
			AddHeat(Case, Data, Heat, EHeatEvent::CustomerInTrouble, 1.f);
			const FHourReport Report = AdvanceGameHour(Case, Data);
			EXPECT_TRUE(!Report.bReview && Report.RulingCount == 0 && Report.Whisper == EWhisper::None && Report.Line == ELine::None,
				"no detective, no judge, no whispers");
		}
		EXPECT_TRUE(RecordUndercoverBuy(Case, Data, 3.5f, 4200, Home) == 0, "a sale to the undercover buyer adds nothing");
		EXPECT_TRUE(RecordMoneySignal(Case, Data, EMoneySignal::StructuringFlag, 1.f, 900000, Me, Case.Minute) == 0, "money adds nothing");
		EXPECT_TRUE(RecordEvidence(Case, Data, EEvidence::PlainView, 1.f, Home, EBasis::PlainView, 0) == 0, "police work adds nothing");
		FSearch Search;
		Search.Basis = EBasis::Consent;
		Search.Place = Home;
		Search.ProductGrams = 50.f;
		Search.bGrowFound = true;
		const FSearchResult Result = ResolveSearch(Case, Data, Search);
		EXPECT_TRUE(Result.SearchItem == 0 && Result.FoundCount == 0 && !Result.bCanArrest, "a search records nothing");
		const FArrestReport Arrested = Arrest(Case, Data);
		EXPECT_TRUE(!Arrested.bHeld && Arrested.ChargeCount == 0 && Case.CaseNumber == 1, "an arrest holds nothing");
		EXPECT_TRUE(Case.ItemCount == 0 && Strength(Case, Data) == 0.f && Case.State == ECaseState::Leads, "the case file stays empty");
	}

	// Switching it on later doesn't bring the old heat in: only what is new counts.
	FCase Case = Start(Tables);
	FHeatTotals Heat;
	AddHeat(Case, Tables, Heat, EHeatEvent::SmellLeak, 50.f);
	const FData On = Exact(Stage2());
	EXPECT_TRUE(SyncHeat(Case, On, Heat.Lifetime, Home) == 0.f, "the heat from before stage 2 isn't evidence");
	EXPECT_NEAR(AddHeat(Case, On, Heat, EHeatEvent::SmellLeak, 2.f), 2.f * PerUnit(On, EHeatEvent::SmellLeak), 1e-4, "new smell is");
}

SIM_TEST("stage 2 leaves the money case for stage 3: money signals add nothing, and no money charge exists yet")
{
	const FData Data = Exact(Stage2());
	FCase Case = Start(Data);
	for (int Signal = 0; Signal < MoneySignalCount; ++Signal)
	{
		EXPECT_TRUE(RecordMoneySignal(Case, Data, static_cast<EMoneySignal>(Signal), 2.f, 1000000, Me, Case.Minute) == 0,
			std::string("stage 2 ignores the money signal ") + MoneySignalNames[Signal]);
	}
	EXPECT_TRUE(Case.ItemCount == 0, "nothing was recorded");
	for (int Index = 0; Index < Data.ChargeCount; ++Index)
	{
		EXPECT_TRUE(!Data.Charges[Index].bActive || Data.Charges[Index].Track == ETrack::Street, "only street charges in stage 2");
	}
}

// ---------------------------------------------------------------------------
// Evidence

SIM_TEST("heat becomes evidence by its feed row: strength per point of heat, linked to the place, with the heat event kept")
{
	const FData Data = Exact(Stage2());
	FCase Case = Start(Data);
	FHeatTotals Heat;
	const float Smell = AddHeat(Case, Data, Heat, EHeatEvent::SmellLeak, 4.f);
	EXPECT_NEAR(Smell, 4.f * PerUnit(Data, EHeatEvent::SmellLeak), 1e-4, "smell complaint strength");
	const FItem* Complaint = LastOfKind(Case, EEvidence::SmellComplaint);
	EXPECT_TRUE(Complaint != nullptr, "four points of smell became a smell complaint");
	if (Complaint != nullptr)
	{
		EXPECT_TRUE(Complaint->From == EFeed::Heat && Complaint->FeedIndex == static_cast<int>(EHeatEvent::SmellLeak), "it remembers the heat event");
		EXPECT_TRUE(Complaint->LinkCount == 1 && SameLink(Complaint->Links[0], Home) && Complaint->Basis == EBasis::Report,
			"it's about the home, reported by a neighbor");
		EXPECT_NEAR(ItemStrengthNow(Case, Data, *Complaint), Smell * Data.Rules.UnconfirmedShare, 1e-4, "unconfirmed, it counts for less");
	}
	AddHeat(Case, Data, Heat, EHeatEvent::LightLeakHour, 1.f);
	const FItem* Patrol = LastOfKind(Case, EEvidence::PatrolSighting);
	EXPECT_TRUE(Patrol != nullptr && Patrol->Basis == EBasis::PlainView, "a light seen from the street is a patrol's plain view");
	const int Before = Case.ItemCount;
	EXPECT_TRUE(AddHeat(Case, Data, Heat, EHeatEvent::UndercoverSale, 1.f) == 0.f, "the undercover sale's heat isn't counted twice");
	EXPECT_TRUE(AddHeat(Case, Data, Heat, EHeatEvent::SmokeAlarm, 1.f) == 0.f, "a smoke alarm isn't evidence");
	EXPECT_TRUE(Case.ItemCount == Before, "neither added an item");
	// One source each, both below the corroboration bar: the case is just their sum.
	float Sum = 0.f;
	for (int Index = 0; Index < Case.ItemCount; ++Index)
	{
		Sum += ItemStrengthNow(Case, Data, Case.Items[Index]);
	}
	EXPECT_NEAR(Strength(Case, Data), Sum, 1e-4, "case strength");
}

SIM_TEST("syncing heat adds only what is new: a repeat adds nothing, small steps add up to one big step, and a new heat run counts again")
{
	const FData Data = Exact(Stage2());
	FCase Hourly = Start(Data);
	FCase Daily = Start(Data);
	FHeatTotals HourlyHeat;
	FHeatTotals DailyHeat;
	for (int Hour = 0; Hour < 12; ++Hour)
	{
		AddHeat(Hourly, Data, HourlyHeat, EHeatEvent::SmellLeak, 1.f);
		EXPECT_TRUE(SyncHeat(Hourly, Data, HourlyHeat.Lifetime, Home) == 0.f, "a second sync with no new heat adds nothing");
	}
	AddHeat(Daily, Data, DailyHeat, EHeatEvent::SmellLeak, 12.f);
	EXPECT_TRUE(Hourly.ItemCount == 1 && Daily.ItemCount == 1, "a day of smell complaints is one item");
	EXPECT_NEAR(Hourly.Items[0].Strength, Daily.Items[0].Strength, 1e-4, "twelve small syncs against one big one");
	EXPECT_TRUE(Hourly.Items[0].Reports == 12, "the item keeps every report");

	// A new heat run starts from zero: all of its heat is new.
	FHeatTotals NewRun;
	NewRun.Lifetime[static_cast<int>(EHeatEvent::SmellLeak)] = 3.f;
	EXPECT_NEAR(SyncHeat(Hourly, Data, NewRun.Lifetime, Home), 3.f * PerUnit(Data, EHeatEvent::SmellLeak), 1e-4, "a new run's smell");

	// Broken numbers from the heat side are skipped.
	FHeatTotals Broken;
	Broken.Lifetime[static_cast<int>(EHeatEvent::SmellLeak)] = std::numeric_limits<float>::quiet_NaN();
	Broken.Lifetime[static_cast<int>(EHeatEvent::SaleAtDoor)] = std::numeric_limits<float>::infinity();
	EXPECT_TRUE(SyncHeat(Hourly, Data, Broken.Lifetime, Home) == 0.f, "NaN and infinite heat add nothing");
	EXPECT_TRUE(std::isfinite(Strength(Hourly, Data)), "the case stays a number");
}

SIM_TEST("a lead fades at an even rate from its last report and is gone after FadeDays; what police saw or bought doesn't fade")
{
	const FData Data = Exact(Stage2());
	const float FadeDays = Row(Data, EEvidence::NeighborTip).FadeDays;
	EXPECT_GT(FadeDays, 1.f, "a tip fades over days");
	FCase Case = Start(Data);
	FHeatTotals Heat;
	AddHeat(Case, Data, Heat, EHeatEvent::SaleAtDoor, 5.f);
	const int Tip = Case.Items[0].Id;
	const float Fresh = NowOf(Case, Data, Tip);
	EXPECT_GT(Fresh, 0.f, "a new tip counts");
	const int HalfHours = static_cast<int>(std::lround(FadeDays * HoursPerDay / 2.f));
	RunHours(Case, Data, HalfHours);
	EXPECT_NEAR(NowOf(Case, Data, Tip), Fresh * (1.f - static_cast<float>(HalfHours) / (FadeDays * HoursPerDay)), 1e-3, "halfway through");
	RunHours(Case, Data, static_cast<int>(FadeDays * HoursPerDay) + HoursPerDay - HalfHours);
	EXPECT_TRUE(FindItem(Case, Tip) == nullptr, "a faded tip is dropped at the next review");
	EXPECT_TRUE(Case.FadedAway[static_cast<int>(EEvidence::NeighborTip)] == 1, "and counted, for discovery");

	FCase Seen = Start(Data);
	const int View = RecordEvidence(Seen, Data, EEvidence::PlainView, 1.f, Home, EBasis::PlainView, 0);
	const int Buy = RecordUndercoverBuy(Seen, Data, 3.5f, 4200, Home);
	RunHours(Seen, Data, 3 * HoursPerDay); // past the lab
	const float Bought = NowOf(Seen, Data, Buy);
	RunHours(Seen, Data, 60 * HoursPerDay);
	EXPECT_NEAR(NowOf(Seen, Data, View), Row(Data, EEvidence::PlainView).Strength, 1e-4, "plain view after two months");
	EXPECT_NEAR(NowOf(Seen, Data, Buy), Bought, 1e-4, "an undercover buy after two months");
}

SIM_TEST("reports of one kind within MergeDays of the first become one item, and later ones start a new item")
{
	const FData Data = Exact(Stage2());
	const int MergeDays = Row(Data, EEvidence::SmellComplaint).MergeDays;
	EXPECT_TRUE(MergeDays >= 1, "smell complaints merge");
	FCase Case = Start(Data);
	FHeatTotals Heat;
	AddHeat(Case, Data, Heat, EHeatEvent::SmellLeak, 2.f);
	RunHours(Case, Data, 12);
	AddHeat(Case, Data, Heat, EHeatEvent::SmellLeak, 2.f);
	EXPECT_TRUE(Case.ItemCount == 1 && Case.Items[0].Reports == 2, "two complaints half a day apart are one item");
	EXPECT_NEAR(Case.Items[0].Strength, 4.f * PerUnit(Data, EHeatEvent::SmellLeak), 1e-4, "with both strengths");
	EXPECT_TRUE(Case.Items[0].LastAtMinute == Case.Items[0].AddedAtMinute + 6 * MinutesPerHour,
		"fading starts from their strength-weighted time");
	RunHours(Case, Data, MergeDays * HoursPerDay);
	AddHeat(Case, Data, Heat, EHeatEvent::SmellLeak, 2.f);
	EXPECT_TRUE(Case.ItemCount == 2, "a complaint after MergeDays is a new item");
	AddHeat(Case, Data, Heat, EHeatEvent::SmellLeak, 2.f, Stash);
	EXPECT_TRUE(Case.ItemCount == 3, "a complaint about another place is its own item");

	FCase Buys = Start(Data);
	BuildHomeCase(Buys, Data, 3, false);
	EXPECT_TRUE(Buys.ItemCount == 3, "every undercover buy is its own item, for the charges");
}

SIM_TEST("each kind of evidence adds only up to its cap, however much of it there is")
{
	const FData Data = Exact(Stage2());
	FCase Case = Start(Data);
	FHeatTotals Heat;
	AddHeat(Case, Data, Heat, EHeatEvent::SaleAtDoor, 1000.f);
	BuildHomeCase(Case, Data, 10, false);
	const FBreakdown Split = Breakdown(Case, Data);
	EXPECT_NEAR(Split.ByKind[static_cast<int>(EEvidence::NeighborTip)], Row(Data, EEvidence::NeighborTip).MaxStrength, 1e-4, "tips");
	EXPECT_NEAR(Split.ByKind[static_cast<int>(EEvidence::UndercoverBuy)], Row(Data, EEvidence::UndercoverBuy).MaxStrength, 1e-4, "ten buys");
}

SIM_TEST("every extra independent source makes the whole case count for more, up to MaxCorroboratingSources; more of one source doesn't")
{
	const FData Data = Exact(Stage2());
	const FRules& Rules = Data.Rules;
	const float Step = Rules.CorroborationPercent / 100.f;

	// Two kinds from one source (police): just their sum.
	FCase Police = Start(Data);
	FHeatTotals Heat;
	AddHeat(Police, Data, Heat, EHeatEvent::LightLeakHour, 10.f);
	RecordEvidence(Police, Data, EEvidence::PlainView, 1.f, Home, EBasis::PlainView, 0);
	const FBreakdown One = Breakdown(Police, Data);
	EXPECT_TRUE(One.Sources == 1 && One.CorroborationTimes == 1.f, "one source");
	EXPECT_NEAR(One.Total, One.ByKind[static_cast<int>(EEvidence::PatrolSighting)] + One.ByKind[static_cast<int>(EEvidence::PlainView)], 1e-4,
		"a patrol and an officer at the door");

	// Two sources: the bonus.
	FCase Two = Start(Data);
	RecordEvidence(Two, Data, EEvidence::PlainView, 1.f, Home, EBasis::PlainView, 0);
	RecordUndercoverBuy(Two, Data, 3.5f, 4200, Home);
	const FBreakdown Split = Breakdown(Two, Data);
	EXPECT_TRUE(Split.Sources == 2, "police and the undercover officer");
	float Sum = 0.f;
	for (const float Part : Split.BySource)
	{
		Sum += Part;
	}
	EXPECT_NEAR(Split.Total, Sum * (1.f + Step), 1e-3, "two sources");

	// A source below SourceCountsFrom adds its strength but doesn't corroborate.
	FHeatTotals TwoHeat;
	AddHeat(Two, Data, TwoHeat, EHeatEvent::SmellLeak, 1.f);
	EXPECT_LT(Breakdown(Two, Data).BySource[static_cast<int>(ESource::Complaint)], Rules.SourceCountsFrom, "one faint smell");
	EXPECT_TRUE(Breakdown(Two, Data).Sources == 2, "a faint smell doesn't count as a source");

	// Six sources: the bonus stops at MaxCorroboratingSources.
	FCase Six = Two;
	AddHeat(Six, Data, TwoHeat, EHeatEvent::SmellLeak, 20.f);
	AddHeat(Six, Data, TwoHeat, EHeatEvent::SaleAtDoor, 30.f);
	AddHeat(Six, Data, TwoHeat, EHeatEvent::DeliverySeesGrow, 20.f);
	AddHeat(Six, Data, TwoHeat, EHeatEvent::CustomerInTrouble, 20.f);
	const FBreakdown Many = Breakdown(Six, Data);
	EXPECT_TRUE(Many.Sources == 6, "six independent sources");
	EXPECT_NEAR(Many.CorroborationTimes, 1.f + Step * static_cast<float>(Rules.MaxCorroboratingSources), 1e-5, "the bonus at its most");
}

SIM_TEST("once a case is open the detective confirms ConfirmsPerDay tips and statements a day, strongest first, and they count in full")
{
	const FData Data = Exact(Stage2());
	FCase Case = Start(Data);
	FHeatTotals Heat;
	RecordEvidence(Case, Data, EEvidence::PlainView, 1.f, Home, EBasis::PlainView, 0); // opens the case
	// Six tips from six heat events, so they don't merge: strengths 4, 5, 1, 1, 3, 2.
	AddHeat(Case, Data, Heat, EHeatEvent::SaleAtDoor, 4.f / PerUnit(Data, EHeatEvent::SaleAtDoor));
	AddHeat(Case, Data, Heat, EHeatEvent::VisitorAtNight, 5.f / PerUnit(Data, EHeatEvent::VisitorAtNight));
	AddHeat(Case, Data, Heat, EHeatEvent::ExtraVisitor, 1.f / PerUnit(Data, EHeatEvent::ExtraVisitor));
	AddHeat(Case, Data, Heat, EHeatEvent::NewFaceAtDoor, 1.f / PerUnit(Data, EHeatEvent::NewFaceAtDoor));
	AddHeat(Case, Data, Heat, EHeatEvent::NoiseHour, 3.f / PerUnit(Data, EHeatEvent::NoiseHour));
	AddHeat(Case, Data, Heat, EHeatEvent::LoudWork, 2.f / PerUnit(Data, EHeatEvent::LoudWork));
	EXPECT_TRUE(CountKind(Case, EEvidence::NeighborTip) == 6, "six tips");
	const FHourReport Early = AdvanceGameHour(Case, Data);
	EXPECT_TRUE(!Early.bReview && Early.Confirmed == 0, "nothing is confirmed before the review");
	const FHourReport Review = AdvanceGameHour(Case, Data);
	EXPECT_TRUE(Review.bReview && Review.bCaseOpened, "the review at ReviewHour opens the case");
	EXPECT_TRUE(Review.Confirmed == Data.Rules.ConfirmsPerDay, "the detective confirms ConfirmsPerDay items");
	for (int Index = 0; Index < Case.ItemCount; ++Index)
	{
		const FItem& Item = Case.Items[Index];
		if (Item.Kind == EEvidence::NeighborTip)
		{
			EXPECT_TRUE(Item.bConfirmed == (Item.Strength >= 2.9f), "the three strongest tips are confirmed first");
			const float Fade = 1.f - static_cast<float>(Case.Minute - Item.LastAtMinute) / (Row(Data, Item.Kind).FadeDays * MinutesPerDay);
			EXPECT_NEAR(ItemStrengthNow(Case, Data, Item), Item.Strength * Fade * (Item.bConfirmed ? 1.f : Data.Rules.UnconfirmedShare), 1e-4,
				"a tip counts in full once confirmed");
		}
	}
	const std::vector<FHourReport> NextDay = RunHours(Case, Data, HoursPerDay);
	int Confirmed = 0;
	for (const FHourReport& Report : NextDay)
	{
		Confirmed += Report.Confirmed;
	}
	EXPECT_TRUE(Confirmed == 3, "the next review confirms the other three");
}

SIM_TEST("power records and trash pulls sit on file adding nothing until a case is open, then count")
{
	const FData Data = Exact(Stage2());
	FCase Case = Start(Data);
	FHeatTotals Heat;
	AddHeat(Case, Data, Heat, EHeatEvent::PowerBillSpike, 5.f);
	AddHeat(Case, Data, Heat, EHeatEvent::GrowWasteInTrash, 5.f);
	EXPECT_TRUE(Case.ItemCount == 2, "both are on file");
	RunHours(Case, Data, 3 * HoursPerDay);
	EXPECT_TRUE(Strength(Case, Data) == 0.f && Case.State == ECaseState::Leads, "on file only, they never open a case");
	RecordEvidence(Case, Data, EEvidence::PlainView, 1.f, Home, EBasis::PlainView, 0);
	const float WithoutRecords = Row(Data, EEvidence::PlainView).Strength;
	RunUntil(Case, Data, At(4, 10));
	EXPECT_TRUE(Case.State == ECaseState::Open, "an officer at the door opens the case");
	EXPECT_GT(NowOf(Case, Data, Case.Items[0].Id), 0.f, "the power records count now");
	EXPECT_GT(NowOf(Case, Data, Case.Items[1].Id), 0.f, "the trash pull counts now");
	EXPECT_GT(Strength(Case, Data), WithoutRecords, "they add to the case");
}

SIM_TEST("the lab: seized product counts at LabPendingShare until LabDays pass, then in full, and the hour report says the result came back")
{
	const FData Data = Exact(Stage2());
	FCase Case = Start(Data);
	FSearch Search;
	Search.Basis = EBasis::Consent;
	Search.Place = Home;
	Search.ProductGrams = 10.f;
	const FSearchResult Result = ResolveSearch(Case, Data, Search);
	EXPECT_TRUE(Result.FoundCount == 1 && !Result.bThrownOut && !Result.bEmpty, "a consent search finds the product");
	const int Product = Result.Found[0];
	const float Full = Row(Data, EEvidence::ProductSeized).Strength;
	EXPECT_TRUE(AwaitingLab(Case, Data, *FindItem(Case, Product)), "it waits for the lab");
	EXPECT_NEAR(NowOf(Case, Data, Product), Full * Data.Rules.LabPendingShare, 1e-4, "a field test");
	int Results = 0;
	std::int64_t BackAt = 0;
	for (int Hour = 0; Hour < (Row(Data, EEvidence::ProductSeized).LabDays + 1) * HoursPerDay; ++Hour)
	{
		const FHourReport Report = AdvanceGameHour(Case, Data);
		Results += Report.LabResults;
		BackAt = Report.LabResults > 0 ? Case.Minute : BackAt;
	}
	EXPECT_TRUE(Results == 1, "one lab result came back");
	EXPECT_TRUE(BackAt == At(1, 7) + static_cast<std::int64_t>(Row(Data, EEvidence::ProductSeized).LabDays) * MinutesPerDay, "after LabDays");
	EXPECT_NEAR(NowOf(Case, Data, Product), Full, 1e-4, "it counts in full");
	EXPECT_TRUE(!AwaitingLab(Case, Data, *FindItem(Case, Product)), "and waits no more");
}

// ---------------------------------------------------------------------------
// The detective

SIM_TEST("the detective opens a case at the daily review once the leads reach OpenCaseAt, and not before the review hour")
{
	const FData Data = Exact(Stage2());
	FCase Weak = Start(Data);
	FCase Strong = Start(Data);
	FHeatTotals WeakHeat;
	FHeatTotals StrongHeat;
	AddHeat(Weak, Data, WeakHeat, EHeatEvent::SaleAtDoor, 10.f);
	AddHeat(Strong, Data, StrongHeat, EHeatEvent::SaleAtDoor, 50.f);
	EXPECT_LT(Strength(Weak, Data), Data.Rules.OpenCaseAt, "a few tips");
	EXPECT_GE(Strength(Strong, Data), Data.Rules.OpenCaseAt, "a flood of tips");
	const FHourReport Eight = AdvanceGameHour(Strong, Data);
	EXPECT_TRUE(!Eight.bReview && Strong.State == ECaseState::Leads, "at 08:00 nobody has looked yet");
	const FHourReport Nine = AdvanceGameHour(Strong, Data);
	EXPECT_TRUE(Nine.bReview && Nine.bCaseOpened && Strong.State == ECaseState::Open && Nine.State == ECaseState::Open,
		"the review opens the case");
	EXPECT_TRUE(Strong.OpenedAtMinute == At(1, Data.Rules.ReviewHour), "at ReviewHour");
	RunHours(Weak, Data, HoursPerDay);
	EXPECT_TRUE(Weak.State == ECaseState::Leads, "a few tips stay leads");
}

SIM_TEST("an open case whose leads fade below ColdBelow goes cold after ColdAfterDays reviews, and new leads open it again")
{
	const FData Data = Exact(Stage2());
	FCase Case = Start(Data);
	FHeatTotals Heat;
	AddHeat(Case, Data, Heat, EHeatEvent::SaleAtDoor, 50.f);
	int OpenedDay = 0;
	int FirstWeakDay = 0;
	int ColdDay = 0;
	for (int Hour = 0; Hour < 20 * HoursPerDay && ColdDay == 0; ++Hour)
	{
		const FHourReport Report = AdvanceGameHour(Case, Data);
		OpenedDay = Report.bCaseOpened ? DayOf(Case.Minute) : OpenedDay;
		if (Report.bReview && Case.State == ECaseState::Open && Report.Strength < Data.Rules.ColdBelow && FirstWeakDay == 0)
		{
			FirstWeakDay = DayOf(Case.Minute);
		}
		ColdDay = Report.bCaseWentCold ? DayOf(Case.Minute) : 0;
	}
	EXPECT_TRUE(OpenedDay == 1, "the case opened on day 1");
	EXPECT_TRUE(ColdDay > 0 && Case.State == ECaseState::Cold, "with nothing new, it went cold");
	EXPECT_TRUE(FirstWeakDay > 0 && ColdDay == FirstWeakDay + Data.Rules.ColdAfterDays - 1,
		"after ColdAfterDays weak reviews in a row (first weak day " + std::to_string(FirstWeakDay) + ", cold on day " + std::to_string(ColdDay) + ")");
	EXPECT_TRUE(Case.OpenedAtMinute == 0, "a cold case isn't open");
	AddHeat(Case, Data, Heat, EHeatEvent::SaleAtDoor, 100.f);
	bool bReopened = false;
	for (const FHourReport& Report : RunHours(Case, Data, HoursPerDay))
	{
		bReopened = bReopened || Report.bCaseOpened;
	}
	EXPECT_TRUE(bReopened && Case.State == ECaseState::Open, "new leads open it again");
}

SIM_TEST("structured deposits open a case by themselves; a large cash report alone only sits on file (stage 3)")
{
	const FData Data = Exact(Stage3());
	FCase Flagged = Start(Data);
	RecordMoneySignal(Flagged, Data, EMoneySignal::StructuringFlag, 0.5f, 900000, Me, Flagged.Minute);
	EXPECT_LT(Strength(Flagged, Data), Data.Rules.OpenCaseAt, "half a structuring flag");
	RunHours(Flagged, Data, 3);
	EXPECT_TRUE(Flagged.State == ECaseState::Open, "structuring opens a case anyway");

	FCase Reported = Start(Data);
	RecordMoneySignal(Reported, Data, EMoneySignal::LargeCashReport, 5.f, 2000000, Me, Reported.Minute);
	RunHours(Reported, Data, 5 * HoursPerDay);
	EXPECT_TRUE(Reported.State == ECaseState::Leads && Strength(Reported, Data) == 0.f, "a cash report waits for a case");
}

SIM_TEST("evidence about a place police haven't tied to the player waits until something ties it")
{
	const FData Data = Exact(Stage2());
	FCase Case = Start(Data);
	FHeatTotals Heat;
	AddHeat(Case, Data, Heat, EHeatEvent::SmellLeak, 20.f, Stash);
	EXPECT_TRUE(Case.ItemCount == 1 && !IsTied(Case, Stash), "complaints about the stash house are on file");
	EXPECT_TRUE(Strength(Case, Data) == 0.f, "but nothing ties it to the player");
	EXPECT_TRUE(SameLink(BestPlace(Case, Data), Home), "a search warrant would name the home");
	TieLink(Case, Stash);
	TieLink(Case, Stash);
	EXPECT_TRUE(Case.TiedCount == 3, "tied once, however often it's learned");
	EXPECT_GT(Strength(Case, Data), 0.f, "once police know it's the player's, it counts");
	EXPECT_TRUE(SameLink(BestPlace(Case, Data), Stash), "and a search warrant would name the stash house");
	EXPECT_TRUE(IsTied(Case, Me) && IsTied(Case, Home), "the player and their home are tied from the start");
}

// ---------------------------------------------------------------------------
// Warrants

SIM_TEST("the judge: a search warrant needs a place tied to the player and fresh evidence about it from enough sources, and says why not")
{
	const FData Data = Exact(Stage2());
	const FWarrantRow& SearchRow = Data.Warrants[static_cast<int>(EWarrant::Search)];
	const float Needed = LineStrength(SearchRow.NeedsLine, Data);
	int Items[MaxAffidavitItems] = {};

	// Approved: three buys and an officer at the door.
	FCase Strong = Start(Data);
	BuildHomeCase(Strong, Data);
	int Count = BuildAffidavit(Strong, Data, EWarrant::Search, Home, Items, MaxAffidavitItems);
	EXPECT_TRUE(Count == 4, "the affidavit lists all four");
	FRuling Ruling = JudgeWarrant(Strong, Data, EWarrant::Search, Items, Count, Home);
	EXPECT_TRUE(Ruling.Result == ERuling::Approved && Ruling.Reason == EReason::None, "approved");
	EXPECT_TRUE(Ruling.Sources == 2 && Ruling.Needed == Needed && Ruling.Strength >= Needed && Ruling.ItemCount == 4, "with its numbers");
	EXPECT_TRUE(Ruling.Items[0] != 0 && Ruling.Weights[0] > 0.f, "and what each item counted for");

	// No place named: a place nobody tied to the player, or a person.
	EXPECT_TRUE(JudgeWarrant(Strong, Data, EWarrant::Search, Items, Count, Stash).Reason == EReason::NoPlaceNamed, "an untied place");
	EXPECT_TRUE(JudgeWarrant(Strong, Data, EWarrant::Search, Items, Count, Me).Reason == EReason::NoPlaceNamed, "a person isn't a place");
	EXPECT_TRUE(JudgeWarrant(Strong, Data, EWarrant::Arrest, Items, Count, Me).Result == ERuling::Approved, "an arrest warrant names no place");

	// Not corroborated: four buys are strong, but one source.
	FCase Buys = Start(Data);
	BuildHomeCase(Buys, Data, 4, false);
	Count = BuildAffidavit(Buys, Data, EWarrant::Search, Home, Items, MaxAffidavitItems);
	Ruling = JudgeWarrant(Buys, Data, EWarrant::Search, Items, Count, Home);
	EXPECT_TRUE(Ruling.Reason == EReason::NotCorroborated && Ruling.Result == ERuling::ComeBackWithMore, "one source");
	EXPECT_TRUE(SearchRow.MinSources >= 2, "a home search needs two sources");

	// Too weak, but close enough to come back with more.
	FCase Close = Start(Data);
	FHeatTotals Heat;
	BuildHomeCase(Close, Data, 2, false);
	AddHeat(Close, Data, Heat, EHeatEvent::LightLeakHour, 6.f);
	Count = BuildAffidavit(Close, Data, EWarrant::Search, Home, Items, MaxAffidavitItems);
	Ruling = JudgeWarrant(Close, Data, EWarrant::Search, Items, Count, Home);
	EXPECT_TRUE(Ruling.Reason == EReason::TooWeak && Ruling.Result == ERuling::ComeBackWithMore,
		"close: " + SimTest::Num(Ruling.Strength) + " of " + SimTest::Num(Needed));

	// Too weak, and nowhere near.
	FCase Thin = Start(Data);
	BuildHomeCase(Thin, Data, 1, false);
	Count = BuildAffidavit(Thin, Data, EWarrant::Search, Home, Items, MaxAffidavitItems);
	Ruling = JudgeWarrant(Thin, Data, EWarrant::Search, Items, Count, Home);
	EXPECT_TRUE(Ruling.Reason == EReason::TooWeak && Ruling.Result == ERuling::Denied, "one buy");

	// A search warrant reads only evidence about its place.
	FCase Elsewhere = Start(Data);
	TieLink(Elsewhere, Stash);
	BuildHomeCase(Elsewhere, Data);
	Count = BuildAffidavit(Elsewhere, Data, EWarrant::Search, Stash, Items, MaxAffidavitItems);
	EXPECT_TRUE(Count == 0, "nothing in the case is about the stash house");
	EXPECT_TRUE(JudgeWarrant(Elsewhere, Data, EWarrant::Search, Items, Count, Stash).Reason == EReason::TooWeak, "so no search of it");
}

SIM_TEST("a warrant built on an item of a kind that doesn't exist, as a damaged save could hold, gives that item no weight")
{
	const FData Data = Exact(Stage2());
	FCase Case = Start(Data);
	BuildHomeCase(Case, Data);
	int Items[MaxAffidavitItems] = {};
	const int Count = BuildAffidavit(Case, Data, EWarrant::Search, Home, Items, MaxAffidavitItems);
	EXPECT_TRUE(Count > 0 && JudgeWarrant(Case, Data, EWarrant::Search, Items, Count, Home).Strength > 0.f, "a real item has weight");
	for (int Index = 0; Index < Case.ItemCount; ++Index)
	{
		Case.Items[Index].Kind = static_cast<EEvidence>(255);
	}
	const FRuling Ruling = JudgeWarrant(Case, Data, EWarrant::Search, Items, Count, Home);
	EXPECT_TRUE(Ruling.Result == ERuling::Denied && Ruling.Strength == 0.f && Ruling.Weights[0] == 0.f, "an item of no known kind has none");
}

namespace
{
	// One confirmed item about the home, put straight into the file at a strength of its own.
	int Plant(FCase& Case, EEvidence Kind, float Strength)
	{
		FItem Item;
		Item.Id = Case.NextItemId++;
		Item.CaseNumber = Case.CaseNumber;
		Item.Kind = Kind;
		Item.Strength = Strength;
		Item.AddedAtMinute = Case.Minute;
		Item.LastAtMinute = Case.Minute;
		Item.Links[0] = Home;
		Item.LinkCount = 1;
		Item.bConfirmed = true;
		Case.Items[Case.ItemCount++] = Item;
		return Item.Id;
	}

	// The best any affidavit of up to Room items could do, found by trying every one of them:
	// the strongest one the judge signs, or if he signs none, the strongest.
	FRuling BestAffidavitByTryingAll(const FCase& Case, const FData& Data, EWarrant Type, FLink Place, int Room)
	{
		FRuling Best;
		Best.Strength = -1.f;
		const int Count = Case.ItemCount;
		for (unsigned Mask = 0; Mask < (1u << Count); ++Mask)
		{
			int Items[MaxAffidavitItems] = {};
			int Listed = 0;
			for (int Index = 0; Index < Count && Listed <= Room; ++Index)
			{
				if ((Mask >> Index & 1u) != 0)
				{
					if (Listed < Room)
					{
						Items[Listed] = Case.Items[Index].Id;
					}
					++Listed;
				}
			}
			if (Listed > Room)
			{
				continue;
			}
			const FRuling Ruling = JudgeWarrant(Case, Data, Type, Items, Listed, Place);
			const bool bSigned = Ruling.Result == ERuling::Approved;
			const bool bBestSigned = Best.Result == ERuling::Approved;
			if (Best.Strength < 0.f || (bSigned && !bBestSigned) || (bSigned == bBestSigned && Ruling.Strength > Best.Strength))
			{
				Best = Ruling;
			}
		}
		return Best;
	}
}

SIM_TEST("the affidavit: a detective with more kinds of evidence than places lists the strongest, so tips never push the undercover buys out")
{
	const FData Data = Exact(Stage2());
	const FWarrantRow& SearchRow = Data.Warrants[static_cast<int>(EWarrant::Search)];
	FCase Case = Start(Data);
	// A noisy seller: a weak item from each of six sources that come before the undercover
	// officer in the list of sources, which is every place a search warrant's affidavit has...
	const EEvidence Weak[] = { EEvidence::NeighborTip, EEvidence::SmellComplaint, EEvidence::WitnessStatement,
		EEvidence::UtilityRecords, EEvidence::PatrolSighting, EEvidence::CustomerTalks };
	const float WeakStrength[] = { 0.3f, 0.5f, 0.7f, 0.9f, 1.1f, 5.5f };
	EXPECT_TRUE(SearchRow.MaxItems == 6, "a search warrant's affidavit has six places");
	for (int Index = 0; Index < 6; ++Index)
	{
		Plant(Case, Weak[Index], WeakStrength[Index]);
	}
	// ...and three sales to the undercover officer, the strongest evidence there is.
	BuildHomeCase(Case, Data, 3, false);
	const float Needed = LineStrength(SearchRow.NeedsLine, Data);
	EXPECT_TRUE(Strength(Case, Data) >= Needed, "the whole case is past the line: " + SimTest::Num(Strength(Case, Data)) + " of " + SimTest::Num(Needed));

	int Items[MaxAffidavitItems] = {};
	const int Count = BuildAffidavit(Case, Data, EWarrant::Search, Home, Items, MaxAffidavitItems);
	EXPECT_TRUE(Count == 6, "the affidavit is full");
	int BuysListed = 0;
	for (int Index = 0; Index < Count; ++Index)
	{
		const FItem* Item = FindItem(Case, Items[Index]);
		BuysListed += Item != nullptr && Item->Kind == EEvidence::UndercoverBuy ? 1 : 0;
	}
	EXPECT_TRUE(BuysListed == 3, "all three buys are in it: " + std::to_string(BuysListed));
	const FRuling Ruling = JudgeWarrant(Case, Data, EWarrant::Search, Items, Count, Home);
	EXPECT_TRUE(Ruling.Result == ERuling::Approved && Ruling.Sources >= SearchRow.MinSources,
		"and the judge signs it: " + SimTest::Num(Ruling.Strength) + " of " + SimTest::Num(Needed) + ", " + ReasonNames[static_cast<int>(Ruling.Reason)]);
	for (int Index = 1; Index < Count; ++Index)
	{
		EXPECT_TRUE(Ruling.Weights[Index] <= Ruling.Weights[Index - 1], "strongest first, as the ruling screen lists them");
	}
}

SIM_TEST("the affidavit: no other choice of items would have done better with the judge, in 300 made-up cases")
{
	const FData Table = Exact(Stage2());
	const EEvidence Kinds[] = { EEvidence::NeighborTip, EEvidence::SmellComplaint, EEvidence::WitnessStatement, EEvidence::UtilityRecords,
		EEvidence::TrashPull, EEvidence::PatrolSighting, EEvidence::CustomerTalks, EEvidence::UndercoverBuy, EEvidence::PlainView,
		EEvidence::KnownAssociates, EEvidence::CrewStatement, EEvidence::CrewTip };
	const int KindCount = static_cast<int>(sizeof(Kinds) / sizeof(Kinds[0]));
	std::uint32_t Seed = 20261223u;
	const auto Next = [&Seed](std::uint32_t Below) { Seed = Seed * 1664525u + 1013904223u; return (Seed >> 8) % Below; };
	int Signed = 0;
	for (int Run = 0; Run < 300; ++Run)
	{
		// Every other case is judged by other rules than the table's: how many sources a warrant
		// needs, what a source needs to count, where the line is, and whether extra sources add anything.
		FData Data = Table;
		if (Run % 2 == 1)
		{
			for (FWarrantRow& Row : Data.Warrants)
			{
				Row.MinSources = 1 + static_cast<int>(Next(3));
			}
			Data.Rules.SourceCountsFrom = 4.f * static_cast<float>(Next(4));
			Data.Rules.ProbableCauseAt = 5.f + static_cast<float>(Next(30));
			Data.Rules.CorroborationPercent = Run % 4 == 1 ? 0.f : Data.Rules.CorroborationPercent;
		}
		FCase Case = Start(Data);
		const int Count = 2 + static_cast<int>(Next(11)); // 2 to 12 items
		for (int Index = 0; Index < Count; ++Index)
		{
			// Under the other rules half the items are undercover buys, so one strong source
			// often competes with a second, weaker one for the last place.
			const EEvidence Kind = Run % 2 == 1 && Next(2) == 0 ? EEvidence::UndercoverBuy : Kinds[Next(static_cast<std::uint32_t>(KindCount))];
			// Mostly weak, sometimes strong, and often just either side of the 5 points a source needs to count.
			const std::uint32_t Shape = Next(4);
			const float Strength = Shape == 0 ? 0.25f * static_cast<float>(1 + Next(8)) : Shape == 1 ? 4.f + 0.25f * static_cast<float>(Next(9))
				: Shape == 2 ? 20.f : 1.f + static_cast<float>(Next(15));
			Plant(Case, Kind, Strength);
		}
		const EWarrant Type = Run % 3 == 2 ? EWarrant::Arrest : EWarrant::Search;
		const FLink Place = Type == EWarrant::Search ? Home : Me;
		const int Room = Run % 2 == 1 ? 1 + static_cast<int>(Next(4)) : Run % 5 == 4 ? 3 : Data.Warrants[static_cast<int>(Type)].MaxItems;
		int Items[MaxAffidavitItems] = {};
		const int Listed = BuildAffidavit(Case, Data, Type, Place, Items, Room);
		const FRuling Ruling = JudgeWarrant(Case, Data, Type, Items, Listed, Place);
		const FRuling Best = BestAffidavitByTryingAll(Case, Data, Type, Place, Room);
		const std::string Where = " (case " + std::to_string(Run) + ": " + SimTest::Num(Ruling.Strength) + " against " + SimTest::Num(Best.Strength) + ")";
		EXPECT_TRUE(Listed >= 0 && Listed <= Room, "it keeps to the places it has" + Where);
		EXPECT_TRUE((Ruling.Result == ERuling::Approved) == (Best.Result == ERuling::Approved), "signed whenever any affidavit would be" + Where);
		EXPECT_TRUE(Ruling.Strength >= Best.Strength - 1e-3f, "and as strong as the strongest" + Where);
		Signed += Ruling.Result == ERuling::Approved ? 1 : 0;
	}
	EXPECT_TRUE(Signed > 30 && Signed < 270, "the made-up cases include signed and refused ones: " + std::to_string(Signed));
}

SIM_TEST("the judge: evidence older than FreshDays counts for StaleShare, and evidence that was thrown out taints an affidavit")
{
	const FData Data = Exact(Stage2());
	int Items[MaxAffidavitItems] = {};
	FCase Old = Start(Data);
	BuildHomeCase(Old, Data, 2, true);
	RunHours(Old, Data, static_cast<int>(Old.Warrant.bActive) + (static_cast<int>(Data.Warrants[0].FreshDays) + 1) * HoursPerDay);
	int Count = BuildAffidavit(Old, Data, EWarrant::Search, Home, Items, MaxAffidavitItems);
	FRuling Ruling = JudgeWarrant(Old, Data, EWarrant::Search, Items, Count, Home);
	EXPECT_TRUE(Ruling.Reason == EReason::Stale, std::string("eight days old: ") + ReasonNames[static_cast<int>(Ruling.Reason)]);
	EXPECT_NEAR(Ruling.Weights[0], ItemStrengthNow(Old, Data, *FindItem(Old, Ruling.Items[0])) * Data.Warrants[0].StaleShare, 1e-4,
		"a stale item counts for StaleShare");

	// A search with no legal basis found the grow; it's out, and so is anything leaning on it.
	FCase Tainted = Start(Data);
	FSearch Search;
	Search.Basis = EBasis::Warrant; // there is no warrant
	Search.Place = Home;
	Search.ProductGrams = 20.f;
	Search.bGrowFound = true;
	const FSearchResult Result = ResolveSearch(Tainted, Data, Search);
	EXPECT_TRUE(Result.bThrownOut, "the search had no basis");
	const int View = RecordEvidence(Tainted, Data, EEvidence::PlainView, 1.f, Home, EBasis::PlainView, 0);
	const int Leaning[] = { View, Result.Found[0], Result.Found[1] };
	Ruling = JudgeWarrant(Tainted, Data, EWarrant::Search, Leaning, 3, Home);
	EXPECT_TRUE(Ruling.Reason == EReason::Tainted && Ruling.Result == ERuling::Denied, "tainted, and no coming back with it");
	EXPECT_TRUE(Ruling.Weights[1] == 0.f && Ruling.Weights[2] == 0.f, "thrown-out items count for nothing");
	const int Twice[] = { View, View, View };
	EXPECT_NEAR(JudgeWarrant(Tainted, Data, EWarrant::Arrest, Twice, 3, Me).Strength, ItemStrengthNow(Tainted, Data, *FindItem(Tainted, View)),
		1e-4, "an item listed three times counts once");
}

SIM_TEST("the judge reads MaxItems items and no more: a longer list is cut before anything is weighed, whoever sent it")
{
	const FData Data = Exact(Stage2());
	const int Most = Data.Warrants[static_cast<int>(EWarrant::Arrest)].MaxItems;
	FCase Case = Start(Data);
	int Items[40] = {};
	for (int& Item : Items)
	{
		Item = RecordEvidence(Case, Data, EEvidence::UndercoverBuy, 0.1f, Home, EBasis::Undercover, 0); // many tiny buys
	}
	const FRuling Everything = JudgeWarrant(Case, Data, EWarrant::Arrest, Items, 40, Me);
	const FRuling Allowed = JudgeWarrant(Case, Data, EWarrant::Arrest, Items, Most, Me);
	EXPECT_TRUE(Allowed.Strength > 0.f && Everything.ItemCount == Most, "it reads the first MaxItems");
	EXPECT_NEAR(Everything.Strength, Allowed.Strength, 1e-4, "and the rest of the pile adds nothing");
	EXPECT_TRUE(Strength(Case, Data) > Allowed.Strength * 2.f, "though the file itself is much thicker");
}

SIM_TEST("a file a player works opens when it's handed over, and from then on nobody else confirms, asks a judge, serves a warrant or drops it")
{
	const FData Data = Exact(Stage2());
	FCase Theirs = Start(Data);
	BuildHomeCase(Theirs, Data);
	RecordEvidence(Theirs, Data, EEvidence::NeighborTip, 1.f, Home, EBasis::Report, 0);
	FCase Yours = Theirs;
	HandToPlayer(Yours, Data);
	EXPECT_TRUE(Yours.bWorkedByPlayer && Yours.State == ECaseState::Open && Yours.OpenedAtMinute == Yours.Minute, "it's open from the first minute");
	EXPECT_TRUE(!Theirs.bWorkedByPlayer, "any other file is the detective's");

	const std::vector<FHourReport> Detective = RunHours(Theirs, Data, 2 * HoursPerDay);
	EXPECT_TRUE(std::any_of(Detective.begin(), Detective.end(), [](const FHourReport& Hour) { return Hour.bServeWarrant; }), "the detective gets this one to the door by the next morning");
	for (const FHourReport& Hour : RunHours(Yours, Data, 2 * HoursPerDay))
	{
		EXPECT_TRUE(!Hour.bReview && Hour.Confirmed == 0 && Hour.RulingCount == 0 && !Hour.bServeWarrant && Hour.Whisper == EWhisper::None && !Hour.bCaseWentCold,
			"nothing happens to yours by itself");
	}
	EXPECT_TRUE(!Yours.Warrant.bActive && !LastOfKind(Yours, EEvidence::NeighborTip)->bConfirmed, "no warrant, and the tip still waits for you");

	// A warrant you were given waits for you, and runs out like any other.
	int Items[MaxAffidavitItems] = {};
	const int Count = BuildAffidavit(Yours, Data, EWarrant::Search, Home, Items, MaxAffidavitItems);
	EXPECT_TRUE(RequestWarrant(Yours, Data, EWarrant::Search, Items, Count, Home).Result == ERuling::Approved, "the judge signs yours when you ask");
	const std::vector<FHourReport> Waiting = RunHours(Yours, Data, (Data.Warrants[0].ValidDays + 2) * HoursPerDay);
	EXPECT_TRUE(std::none_of(Waiting.begin(), Waiting.end(), [](const FHourReport& Hour) { return Hour.bServeWarrant; }), "nobody goes in without you");
	EXPECT_TRUE(std::count_if(Waiting.begin(), Waiting.end(), [](const FHourReport& Hour) { return Hour.bWarrantExpired; }) == 1 && !Yours.Warrant.bActive, "and it runs out");

	// Leads that dried up long ago don't close it either: that's for the player to say.
	FCase Thin = Start(Data);
	HandToPlayer(Thin, Data);
	RunHours(Thin, Data, 30 * HoursPerDay);
	EXPECT_TRUE(Thin.State == ECaseState::Open, "an empty file stays on your desk");

	FCase Off = Start(FData{});
	HandToPlayer(Off, FData{});
	EXPECT_TRUE(!Off.bWorkedByPlayer && Off.State == ECaseState::Leads, "with the case file switched off there is no file to hand over");
}

SIM_TEST("an officer's own legwork counts by its row's Strength, each witness is a card of their own, and following one up or taking it back moves only that card")
{
	const FData Data = Exact(Stage2());
	for (const EEvidence Kind : { EEvidence::NeighborTip, EEvidence::WitnessStatement, EEvidence::TrashPull, EEvidence::PatrolSighting })
	{
		EXPECT_TRUE(Row(Data, Kind).Strength > 0.f, std::string("police can record this by hand: ") + EvidenceNames[static_cast<int>(Kind)]);
	}
	constexpr FLink NextDoor{ ELinkKind::Person, 71 };
	constexpr FLink Upstairs{ ELinkKind::Person, 72 };
	FCase Case = Start(Data);
	HandToPlayer(Case, Data);
	const int First = RecordLegwork(Case, Data, EEvidence::WitnessStatement, 1.f, Home, NextDoor, EBasis::Report, 0);
	const int Second = RecordLegwork(Case, Data, EEvidence::WitnessStatement, 0.5f, Home, Upstairs, EBasis::Report, 0);
	EXPECT_TRUE(First > 0 && Second > 0 && First != Second, "two people on the same day are two statements");
	const float Full = Row(Data, EEvidence::WitnessStatement).Strength;
	EXPECT_NEAR(NowOf(Case, Data, First), Full * Data.Rules.UnconfirmedShare, 1e-4, "somebody's word, until it's followed up");
	EXPECT_NEAR(NowOf(Case, Data, Second), 0.5f * Full * Data.Rules.UnconfirmedShare, 1e-4, "half as good a look, half as much");

	EXPECT_TRUE(ConfirmItem(Case, Data, First) && !ConfirmItem(Case, Data, First), "followed up, once");
	EXPECT_NEAR(NowOf(Case, Data, First), Full, 1e-4, "it counts in full");
	EXPECT_NEAR(NowOf(Case, Data, Second), 0.5f * Full * Data.Rules.UnconfirmedShare, 1e-4, "and the other one is as it was");

	const float Before = Strength(Case, Data);
	EXPECT_TRUE(WithdrawItem(Case, First) && !WithdrawItem(Case, First), "they were wrong after all: taken back, once");
	EXPECT_TRUE(NowOf(Case, Data, First) == 0.f && Strength(Case, Data) < Before && FindItem(Case, First) != nullptr, "it stays on file and counts for nothing");
	EXPECT_TRUE(!ConfirmItem(Case, Data, First), "and can't be followed up into something again");

	const int Seen = RecordLegwork(Case, Data, EEvidence::PatrolSighting, 1.f, Home, Home, EBasis::PlainView, 0);
	EXPECT_TRUE(FindItem(Case, Seen)->LinkCount == 1 && !ConfirmItem(Case, Data, Seen), "what the officer saw themselves has no witness, and nothing to follow up");
	const int Peeked = RecordLegwork(Case, Data, EEvidence::PatrolSighting, 1.f, Home, Home, EBasis::NoBasis, 0);
	EXPECT_TRUE(NowOf(Case, Data, Peeked) == 0.f && !WithdrawItem(Case, 999) && !ConfirmItem(Case, Data, 999), "a look with no reason counts for nothing, and there is no item 999");
}

SIM_TEST("a signed warrant is served at the next ServeHour, once, and expires ValidDays later if police never use it")
{
	FData Data = Exact(Stage2());
	Data.Rules.WhisperChancePerDay = 1.f;
	FCase Case = Start(Data);
	BuildHomeCase(Case, Data);
	const std::vector<FHourReport> First = RunUntil(Case, Data, At(1, Data.Rules.ReviewHour));
	const FHourReport& Review = First.back();
	EXPECT_TRUE(Review.bReview && Review.RulingCount == 1 && Review.Rulings[0].Type == EWarrant::Search
		&& Review.Rulings[0].Result == ERuling::Approved, "the first review gets a search warrant signed");
	EXPECT_TRUE(Review.Whisper == EWhisper::FriendOnTheForce && Review.bWhisperTrue, "and a friend hears police are about to move");
	const FWarrant Warrant = Case.Warrant;
	EXPECT_TRUE(Warrant.bActive && Warrant.Type == EWarrant::Search && SameLink(Warrant.Place, Home), "for the home");
	EXPECT_TRUE(Warrant.ServeAtMinute == At(2, Data.Rules.ServeHour), "served at ServeHour the next morning");
	EXPECT_TRUE(Warrant.ExpiresAtMinute == Warrant.ServeAtMinute + Data.Warrants[0].ValidDays * MinutesPerDay, "valid for ValidDays");
	EXPECT_TRUE(Case.bHasApproved && Case.LastApproved.Result == ERuling::Approved, "the case keeps the ruling");
	int Served = 0;
	int Expired = 0;
	std::int64_t ServedAt = 0;
	std::int64_t ExpiredAt = 0;
	while (Case.Minute < Warrant.ExpiresAtMinute)
	{
		const FHourReport Report = AdvanceGameHour(Case, Data);
		Served += Report.bServeWarrant ? 1 : 0;
		ServedAt = Report.bServeWarrant ? Case.Minute : ServedAt;
		Expired += Report.bWarrantExpired ? 1 : 0;
		ExpiredAt = Report.bWarrantExpired ? Case.Minute : ExpiredAt;
		if (Report.bServeWarrant)
		{
			EXPECT_TRUE(Report.ServeType == EWarrant::Search && SameLink(Report.ServePlace, Home), "the raid on the home");
		}
		EXPECT_TRUE(Report.RulingCount == 0, "no new warrant while one is out");
	}
	EXPECT_TRUE(Served == 1 && ServedAt == Warrant.ServeAtMinute, "served once, on time");
	EXPECT_TRUE(Expired == 1 && ExpiredAt == Warrant.ExpiresAtMinute && !Case.Warrant.bActive, "never used, it expired");
}

SIM_TEST("a refused warrant makes the detective wait RetryWarrantDays before asking again")
{
	FData Data = Exact(Stage2());
	Data.Warrants[static_cast<int>(EWarrant::Arrest)].bActive = false; // only the search, which one source can't get
	Data.Warrants[static_cast<int>(EWarrant::Search)].FreshDays = 60; // the buys stay fresh, so only the wait is tested
	FCase Case = Start(Data);
	BuildHomeCase(Case, Data, 4, false);
	std::vector<int> Days;
	for (int Hour = 0; Hour < (2 * Data.Rules.RetryWarrantDays + 2) * HoursPerDay; ++Hour) // long enough for three asks
	{
		const FHourReport Report = AdvanceGameHour(Case, Data);
		if (Report.RulingCount > 0)
		{
			Days.push_back(DayOf(Case.Minute));
			EXPECT_TRUE(Report.Rulings[0].Reason == EReason::NotCorroborated, "the judge wants another source");
		}
	}
	EXPECT_TRUE(Days.size() >= 3, "the detective keeps asking");
	for (size_t Index = 1; Index < Days.size(); ++Index)
	{
		EXPECT_TRUE(Days[Index] - Days[Index - 1] == Data.Rules.RetryWarrantDays, "RetryWarrantDays between asks");
	}
}

SIM_TEST("the detective asks for a search of the place first, then, once it has been searched, for an arrest warrant")
{
	const FData Data = Exact(Stage2());
	FCase Case = Start(Data);
	BuildHomeCase(Case, Data);
	const FHourReport Served = RunToServedSearch(Case, Data);
	EXPECT_TRUE(Served.ServeType == EWarrant::Search, "the search warrant first");
	FSearch Search;
	Search.Place = Home; // the stash is elsewhere: nothing found
	const FSearchResult Result = ResolveSearch(Case, Data, Search);
	EXPECT_TRUE(Result.bUsedWarrant && Result.bEmpty, "an empty search");
	std::vector<EWarrant> Asked;
	for (const FHourReport& Report : RunHours(Case, Data, 10 * HoursPerDay))
	{
		for (int Index = 0; Index < Report.RulingCount; ++Index)
		{
			Asked.push_back(Report.Rulings[Index].Type);
		}
	}
	EXPECT_TRUE(!Asked.empty() && std::all_of(Asked.begin(), Asked.end(), [](EWarrant Type) { return Type == EWarrant::Arrest; }),
		"after the search, only arrest warrants");
	EXPECT_TRUE(Case.Warrant.Type == EWarrant::Arrest || !Case.Warrant.bActive, "the arrest warrant");
}

namespace
{
	// Four kinds of witness, each saying something about the home.
	void TalkAbout(FCase& Case)
	{
		Plant(Case, EEvidence::NeighborTip, 12.f);
		Plant(Case, EEvidence::SmellComplaint, 15.f);
		Plant(Case, EEvidence::WitnessStatement, 20.f);
		Plant(Case, EEvidence::CustomerTalks, 16.f);
	}

	// Enough to hold anyone, from those witnesses, and no crime any of it proves.
	FCase Witnesses(const FData& Data)
	{
		FCase Case = Start(Data);
		TalkAbout(Case);
		EXPECT_TRUE(Strength(Case, Data) >= Data.Rules.ProbableCauseAt, "probable cause");
		return Case;
	}
}

SIM_TEST("no charge, no arrest: police hold off until there is something to charge")
{
	FData Data = Exact(Stage2());
	Data.Warrants[static_cast<int>(EWarrant::Search)].bActive = false; // so only arrests are asked for

	FCase Case = Witnesses(Data);
	const int Items = Case.ItemCount;
	const FArrestReport Walked = Arrest(Case, Data);
	EXPECT_TRUE(!Walked.bHeld && Walked.ChargeCount == 0 && Walked.Caught == ECaught::Warning, "nobody is held");
	EXPECT_TRUE(Case.ItemCount == Items && Case.CaseNumber == 1 && Case.Arrests == 0, "and the file stays as it was");

	FCase Waiting = Witnesses(Data);
	for (const FHourReport& Report : RunHours(Waiting, Data, 2 * HoursPerDay))
	{
		EXPECT_TRUE(Report.RulingCount == 0, "the judge is never asked to sign an arrest that couldn't hold");
	}

	FCase Stopped = Witnesses(Data);
	FSearch Scale;
	Scale.Basis = EBasis::Consent;
	Scale.Place = Home;
	Scale.bPackagingFound = true;
	EXPECT_TRUE(!ResolveSearch(Stopped, Data, Scale).bCanArrest, "a scale is no crime, however much else they have");

	// A sale to the officer is one, and now there is somebody to take in.
	RecordUndercoverBuy(Waiting, Data, 3.5f, 4000, Home);
	bool bAsked = false;
	for (const FHourReport& Report : RunHours(Waiting, Data, 2 * HoursPerDay))
	{
		bAsked = bAsked || (Report.RulingCount > 0 && Report.Rulings[0].Type == EWarrant::Arrest);
	}
	EXPECT_TRUE(bAsked, "the detective asks for the arrest");
	const FArrestReport Held = Arrest(Waiting, Data);
	EXPECT_TRUE(Held.bHeld && Held.ChargeCount > 0 && Waiting.CaseNumber == 2, "and this one holds");
}

namespace
{
	// A raid on what the witnesses said (and what an officer saw at the door) that turns up
	// a scale and nothing else: no crime, so the police have nothing to charge.
	FCase RaidedForNothing(const FData& Data)
	{
		FCase Case = Witnesses(Data);
		RecordEvidence(Case, Data, EEvidence::PlainView, 1.f, Home, EBasis::PlainView, 0);
		RunToServedSearch(Case, Data);
		FSearch Search;
		Search.Place = Home;
		Search.bPackagingFound = true;
		const FSearchResult Result = ResolveSearch(Case, Data, Search);
		EXPECT_TRUE(Result.bUsedWarrant && !Result.bEmpty && !Result.bCanArrest, "the warrant found a scale, which is no crime");
		return Case;
	}

	bool AsksFor(FCase& Case, const FData& Data, EWarrant Type, int Hours)
	{
		bool bAsked = false;
		for (const FHourReport& Report : RunHours(Case, Data, Hours))
		{
			bAsked = bAsked || (Report.RulingCount > 0 && Report.Rulings[0].Type == Type);
		}
		return bAsked;
	}
}

SIM_TEST("a search that turns up nothing to charge doesn't close the door: new talk gets another one after a wait")
{
	const FData Data = Exact(Stage2());
	FCase Case = RaidedForNothing(Data);
	const int Wait = Data.Rules.RetryWarrantDays * HoursPerDay;
	RunHours(Case, Data, 1);
	TalkAbout(Case); // the talk goes on the next hour
	EXPECT_TRUE(!AsksFor(Case, Data, EWarrant::Search, Wait - HoursPerDay), "the detective waits RetryWarrantDays first");
	TalkAbout(Case);
	EXPECT_TRUE(AsksFor(Case, Data, EWarrant::Search, 3 * HoursPerDay), "then asks to search again");
}

SIM_TEST("with nothing new to go on, police don't come back after a search that found nothing to charge")
{
	const FData Data = Exact(Stage2());
	FCase Case = RaidedForNothing(Data);
	EXPECT_TRUE(!AsksFor(Case, Data, EWarrant::Search, 90 * HoursPerDay), "what they saw before the raid isn't asked about again");
}

SIM_TEST("the wait after a search that found nothing to charge doesn't hold back an arrest once there is a sale")
{
	const FData Data = Exact(Stage2());
	FCase Case = RaidedForNothing(Data);
	RunHours(Case, Data, 1);
	RecordUndercoverBuy(Case, Data, 3.5f, 4200, Home);
	EXPECT_TRUE(AsksFor(Case, Data, EWarrant::Arrest, 2 * HoursPerDay), "a sale to the officer is enough to ask for the arrest");
}

SIM_TEST("a second search can name another place, when that is what the new talk is about")
{
	const FData Data = Exact(Stage2());
	FCase Case = RaidedForNothing(Data);
	TieLink(Case, Stash);
	RunHours(Case, Data, (Data.Rules.RetryWarrantDays - 1) * HoursPerDay);
	const int Before = Case.ItemCount;
	TalkAbout(Case);
	for (int Index = Before; Index < Case.ItemCount; ++Index)
	{
		Case.Items[Index].Links[0] = Stash; // this time they talk about the stash house
	}
	bool bAsked = false;
	for (const FHourReport& Report : RunHours(Case, Data, 3 * HoursPerDay))
	{
		bAsked = bAsked || (Report.RulingCount > 0 && Report.Rulings[0].Type == EWarrant::Search && SameLink(Report.Rulings[0].Place, Stash));
	}
	EXPECT_TRUE(bAsked, "the detective asks to search the stash house");
}

SIM_TEST("a full file keeps the record of a raid, so police can still come back")
{
	const FData Data = Exact(Stage2());
	FCase Case = Witnesses(Data);
	RunToServedSearch(Case, Data);
	while (Case.ItemCount < MaxItems)
	{
		Plant(Case, EEvidence::NeighborTip, 1.f);
	}
	FSearch Search;
	Search.Place = Home;
	Search.bPackagingFound = true; // the record and the scale both need a place on the full file
	ResolveSearch(Case, Data, Search);
	bool bRecorded = false;
	for (int Index = 0; Index < Case.ItemCount; ++Index)
	{
		bRecorded = bRecorded || (Case.Items[Index].Kind == EEvidence::SearchRecord && Case.Items[Index].Basis == EBasis::Warrant);
	}
	EXPECT_TRUE(bRecorded, "the record of the raid is still on file");
}

SIM_TEST("an arrest warrant is dropped, not served, once there is nothing left to charge")
{
	FData Data = Exact(Stage2());
	Data.Warrants[static_cast<int>(EWarrant::Search)].bActive = false; // so only arrests are asked for
	FCase Case = Start(Data);
	BuildHomeCase(Case, Data, 4, false);
	bool bSigned = false;
	for (int Hour = 0; Hour < 2 * HoursPerDay && !bSigned; ++Hour)
	{
		const FHourReport Report = AdvanceGameHour(Case, Data);
		bSigned = Report.RulingCount > 0 && Report.Rulings[0].Result == ERuling::Approved;
	}
	EXPECT_TRUE(bSigned && Case.Warrant.bActive && !Case.Warrant.bServed, "signed, not served yet");

	for (int Index = 0; Index < Case.ItemCount; ++Index)
	{
		Case.Items[Index].Excluded = EExclusion::NoBasis; // the sales are thrown out before anybody knocks
	}
	for (const FHourReport& Report : RunHours(Case, Data, 2 * HoursPerDay))
	{
		EXPECT_TRUE(!Report.bServeWarrant, "nobody comes to the door");
	}
	EXPECT_TRUE(!Case.Warrant.bActive, "and the warrant is gone");
}

// ---------------------------------------------------------------------------
// Searches

SIM_TEST("a search with the warrant uses it up, and everything it finds leads back to the search")
{
	const FData Data = Exact(Stage2());
	FCase Case = Start(Data);
	BuildHomeCase(Case, Data);
	RunToServedSearch(Case, Data);
	const float Before = Strength(Case, Data);
	FSearch Search;
	Search.Place = Home;
	Search.ProductGrams = 12.f;
	Search.CashCents = 80000;
	Search.bGrowFound = true;
	Search.bPackagingFound = true;
	Search.bPhoneFound = true;
	const FSearchResult Result = ResolveSearch(Case, Data, Search);
	EXPECT_TRUE(Result.bUsedWarrant && !Case.Warrant.bActive && Case.bSearchedSinceOpen, "the warrant is used up");
	EXPECT_TRUE(Result.FoundCount == 5 && !Result.bThrownOut && !Result.bEmpty && Result.bCanArrest, "five findings, enough to arrest");
	const FItem* Record = FindItem(Case, Result.SearchItem);
	EXPECT_TRUE(Record != nullptr && Record->Kind == EEvidence::SearchRecord && Record->Basis == EBasis::Warrant, "the search is on file");
	for (int Index = 0; Index < Result.FoundCount; ++Index)
	{
		const FItem* Found = FindItem(Case, Result.Found[Index]);
		EXPECT_TRUE(Found != nullptr && Found->LedBy == Result.SearchItem && Found->Basis == EBasis::Warrant, "led by the search");
	}
	EXPECT_NEAR(LastOfKind(Case, EEvidence::ProductSeized)->Grams, 12.f, 1e-4, "the grams");
	EXPECT_TRUE(LastOfKind(Case, EEvidence::CashSeized)->Cents == 80000, "the cash");
	EXPECT_GT(Strength(Case, Data), Before, "the case got stronger");
	EXPECT_TRUE(ResolveSearch(Case, Data, Search).bThrownOut, "the same warrant can't be used twice");
}

SIM_TEST("the server checks a search's legal reason: a warrant must be the active one for that place, and a search with none is thrown out with all it found")
{
	const FData Data = Exact(Stage2());
	FSearch Search;
	Search.Place = Home;
	Search.ProductGrams = 30.f;
	Search.bGrowFound = true;
	for (const EBasis Basis : { EBasis::Warrant, EBasis::Report, EBasis::Undercover, EBasis::NoBasis })
	{
		FCase Case = Start(Data);
		Search.Basis = Basis;
		const FSearchResult Result = ResolveSearch(Case, Data, Search);
		EXPECT_TRUE(Result.bThrownOut && !Result.bCanArrest && Strength(Case, Data) == 0.f,
			std::string("a search on the basis ") + BasisNames[static_cast<int>(Basis)] + " with no warrant is thrown out");
		EXPECT_TRUE(FindItem(Case, Result.SearchItem)->Excluded == EExclusion::NoBasis, "the search itself");
		for (int Index = 0; Index < Result.FoundCount; ++Index)
		{
			EXPECT_TRUE(FindItem(Case, Result.Found[Index])->Excluded == EExclusion::NoBasis, "and everything it found");
		}
		FDiscoveryLine Lines[8];
		EXPECT_TRUE(Discovery(Case, Data, 1, Lines, 8) == 3, "the player's lawyer sees all three in discovery");
	}
	for (const EBasis Basis : { EBasis::Consent, EBasis::PlainView })
	{
		FCase Case = Start(Data);
		Search.Basis = Basis;
		EXPECT_TRUE(!ResolveSearch(Case, Data, Search).bThrownOut, std::string("consent or plain view is a basis: ") + BasisNames[static_cast<int>(Basis)]);
	}
	// A warrant for the home doesn't open the stash house.
	FCase Case = Start(Data);
	TieLink(Case, Stash);
	BuildHomeCase(Case, Data);
	RunToServedSearch(Case, Data);
	Search.Basis = EBasis::Warrant;
	Search.Place = Stash;
	EXPECT_TRUE(ResolveSearch(Case, Data, Search).bThrownOut && Case.Warrant.bActive, "the wrong place: thrown out, the warrant still unused");
}

SIM_TEST("a search that finds nothing cuts every item by EmptySearchCutPercent and makes the detective wait")
{
	const FData Data = Exact(Stage2());
	FCase Case = Start(Data);
	BuildHomeCase(Case, Data);
	RunToServedSearch(Case, Data);
	const float Before = Strength(Case, Data);
	FSearch Search;
	Search.Place = Home;
	const FSearchResult Result = ResolveSearch(Case, Data, Search);
	EXPECT_TRUE(Result.bEmpty && Result.FoundCount == 0 && !Result.bThrownOut, "an empty search");
	EXPECT_NEAR(Strength(Case, Data), Before * (1.f - Data.Rules.EmptySearchCutPercent / 100.f), 1e-3, "the case after it");
	EXPECT_TRUE(Case.NextWarrantAtMinute == Case.Minute + Data.Rules.RetryWarrantDays * MinutesPerDay, "the detective waits");
}

SIM_TEST("from stage 3 a notebook found in a search is evidence, but a notebook alone gets nobody arrested")
{
	const FData Data = Exact(Stage3());
	FSearch Search;
	Search.Basis = EBasis::Consent;
	Search.Place = Home;
	Search.bNotebookFound = true;
	FCase Case = Start(Data);
	const FSearchResult Result = ResolveSearch(Case, Data, Search);
	const FItem* Book = FindItem(Case, Result.Found[0]);
	EXPECT_TRUE(Result.FoundCount == 1 && !Result.bEmpty, "a find, so the detective doesn't start again");
	EXPECT_TRUE(Book != nullptr && Book->Kind == EEvidence::NotebookSeized && Book->LedBy == Result.SearchItem, "on file, led by the search");
	EXPECT_GT(Strength(Case, Data), 0.f, "it counts against you");
	EXPECT_LT(Strength(Case, Data), Data.Rules.ReasonableSuspicionAt, "but not even enough to be a suspect");
	EXPECT_TRUE(!Result.bCanArrest, "so nobody is arrested over a notebook");

	Search.ProductGrams = 12.f;
	Search.CashCents = 80000;
	Search.bGrowFound = Search.bPackagingFound = Search.bPhoneFound = true;
	FCase Full = Start(Data);
	EXPECT_TRUE(ResolveSearch(Full, Data, Search).FoundCount == 6, "beside everything else a search can find, it's the sixth");
}

SIM_TEST("before stage 3 a notebook in a search is no find: the search comes out the same as without it")
{
	const FData Data = Exact(Stage2());
	for (const bool bGrowFound : { false, true })
	{
		FSearch Search;
		Search.Basis = EBasis::Consent;
		Search.Place = Home;
		Search.bGrowFound = bGrowFound;
		FCase Without = Start(Data);
		BuildHomeCase(Without, Data);
		FCase With = Without;
		const FSearchResult Before = ResolveSearch(Without, Data, Search);
		Search.bNotebookFound = true;
		const FSearchResult After = ResolveSearch(With, Data, Search);
		EXPECT_TRUE(After.FoundCount == Before.FoundCount && After.bEmpty == Before.bEmpty && After.bCanArrest == Before.bCanArrest, "the same finds");
		EXPECT_TRUE(With.ItemCount == Without.ItemCount && Strength(With, Data) == Strength(Without, Data)
			&& With.NextWarrantAtMinute == Without.NextWarrantAtMinute, "and the same case");
	}
}

SIM_TEST("seized items roll their chain of custody: about SkippedStepChance skip a step and CustodyGapChance have a gap, the same seed the same way")
{
	const FData& Data = Stage2();
	const int Runs = 4000;
	int Skipped = 0;
	int Gaps = 0;
	FSearch Search;
	Search.Basis = EBasis::Consent;
	Search.Place = Home;
	Search.ProductGrams = 10.f;
	for (int Seed = 1; Seed <= Runs; ++Seed)
	{
		FCase Case = Start(Data, static_cast<std::uint64_t>(Seed));
		const FSearchResult Result = ResolveSearch(Case, Data, Search);
		const FItem& Product = *FindItem(Case, Result.Found[0]);
		Skipped += Product.Custody == ECustody::SkippedStep ? 1 : 0;
		Gaps += Product.Custody == ECustody::Gap ? 1 : 0;
		if (Product.Custody == ECustody::SkippedStep && Skipped == 1)
		{
			EXPECT_NEAR(ItemStrengthNow(Case, Data, Product),
				Row(Data, EEvidence::ProductSeized).Strength * Data.Rules.SkippedStepShare * Data.Rules.LabPendingShare, 1e-4,
				"a skipped step keeps SkippedStepShare");
		}
		FCase Again = Start(Data, static_cast<std::uint64_t>(Seed));
		EXPECT_TRUE(FindItem(Again, ResolveSearch(Again, Data, Search).Found[0])->Custody == Product.Custody, "the same seed rolls the same");
	}
	EXPECT_NEAR(static_cast<double>(Skipped) / Runs, Data.Rules.SkippedStepChance, 0.02, "share with a skipped step");
	EXPECT_NEAR(static_cast<double>(Gaps) / Runs, Data.Rules.CustodyGapChance, 0.015, "share with a gap");
	FCase Case = Start(Data);
	RecordEvidence(Case, Data, EEvidence::PlainView, 1.f, Home, EBasis::PlainView, 0);
	EXPECT_TRUE(Case.Items[0].Custody == ECustody::Intact, "what an officer saw has no paperwork to get wrong");
}

// ---------------------------------------------------------------------------
// The lawyer, the arrest and court

SIM_TEST("a lawyer's challenge throws out an item with a custody gap and everything that came from it; an intact item stands")
{
	FData Gappy = Exact(Stage2());
	Gappy.Rules.CustodyGapChance = 1.f;
	FCase Case = Start(Gappy);
	TieLink(Case, Stash);
	FSearch Search;
	Search.Basis = EBasis::Consent;
	Search.Place = Home;
	Search.bPhoneFound = true;
	const FSearchResult Result = ResolveSearch(Case, Gappy, Search);
	const int Phone = Result.Found[0];
	// The phone led police to the stash house.
	const int Stashed = RecordEvidence(Case, Gappy, EEvidence::ProductSeized, 1.f, Stash, EBasis::Warrant, Phone);
	const int View = RecordEvidence(Case, Gappy, EEvidence::PlainView, 1.f, Home, EBasis::PlainView, 0);
	EXPECT_TRUE(FindItem(Case, Phone)->Custody == ECustody::Gap, "the phone's paperwork has a gap");
	EXPECT_TRUE(FindItem(Case, Stashed)->LedBy == Phone, "the stash came from the phone");
	const float Before = Strength(Case, Gappy);
	EXPECT_TRUE(ChallengeItem(Case, Gappy, View) == EChallenge::Stands, "plain view stands");
	EXPECT_TRUE(ChallengeItem(Case, Gappy, Phone) == EChallenge::ThrownOut, "the phone is thrown out");
	EXPECT_TRUE(FindItem(Case, Phone)->Excluded == EExclusion::CustodyGap, "for its custody gap");
	EXPECT_TRUE(FindItem(Case, Stashed)->Excluded == EExclusion::FruitOfExcluded, "and the stash with it");
	EXPECT_TRUE(FindItem(Case, Result.SearchItem)->Excluded == EExclusion::None, "the search itself stands");
	EXPECT_TRUE(ChallengeItem(Case, Gappy, Phone) == EChallenge::AlreadyOut && ChallengeItem(Case, Gappy, Stashed) == EChallenge::AlreadyOut,
		"already out");
	EXPECT_TRUE(ChallengeItem(Case, Gappy, 9999) == EChallenge::NoSuchItem && ChallengeItem(Case, Gappy, 0) == EChallenge::NoSuchItem, "no such item");
	EXPECT_LT(Strength(Case, Gappy), Before, "the case is weaker");
	EXPECT_NEAR(Strength(Case, Gappy), Row(Gappy, EEvidence::PlainView).Strength, 1e-4, "only plain view is left");
}

SIM_TEST("an arrest with probable cause files one charge per offense, the most severe tier the evidence carries, with the bail added up")
{
	const SimTest::FCaseDataLoad& Load = Stage2Load();
	const FData Data = Exact(Load.Data);
	FCase Case = Start(Data);
	BuildHomeCase(Case, Data, 3, false);
	FSearch Search;
	Search.Basis = EBasis::Consent;
	Search.Place = Home;
	Search.ProductGrams = 12.f;
	Search.bGrowFound = true;
	Search.bPackagingFound = true;
	EXPECT_TRUE(ResolveSearch(Case, Data, Search).bCanArrest, "enough to arrest");
	const FArrestReport Report = Arrest(Case, Data);
	const std::vector<std::string> Charges = ChargesOf(Load, Report);
	EXPECT_TRUE(Report.bHeld, "held");
	EXPECT_TRUE(Charges.size() == 3 && Has(Charges, "PossessionWithIntent") && Has(Charges, "Cultivation") && Has(Charges, "SaleToUndercover"),
		"charged with possession with intent, cultivation and the sale: " + Joined(Charges));
	EXPECT_TRUE(!Has(Charges, "Possession") && !Has(Charges, "Trafficking"), "one tier of possession, not three");
	EXPECT_TRUE(Report.BailCents == BailOf(Load, "PossessionWithIntent") + BailOf(Load, "Cultivation") + BailOf(Load, "SaleToUndercover"),
		"bail adds up");
	const FFiledCharge* Intent = FiledCharge(Load, Report, "PossessionWithIntent");
	EXPECT_TRUE(Intent != nullptr && FindItem(Case, Intent->Evidence[0])->Kind == EEvidence::ProductSeized
		&& FindItem(Case, Intent->Evidence[1])->Kind == EEvidence::PackagingSeized, "each charge names its evidence");
	EXPECT_TRUE(Intent != nullptr && Intent->bAwaitingLab, "filed on the field test: the lab result is still to come");
	EXPECT_NEAR(Report.GramsSeized, 12.f, 1e-4, "grams seized");
	EXPECT_NEAR(Report.GramsBought, 3.f * 3.5f, 1e-4, "grams the undercover officer bought");
}

SIM_TEST("weight tiers: product seized and bought together at a charge's MinGrams or more brings the more serious charge")
{
	const SimTest::FCaseDataLoad& Load = Stage2Load();
	const FData Data = Exact(Load.Data);
	const float Line = Data.Charges[ChargeIndex(Load, "Trafficking")].MinGrams;
	for (const float Seized : { Line - 50.f, Line - 5.f })
	{
		FCase Case = Start(Data);
		BuildHomeCase(Case, Data, 3, false); // 10.5 g bought
		FSearch Search;
		Search.Basis = EBasis::Consent;
		Search.Place = Home;
		Search.ProductGrams = Seized;
		Search.bPackagingFound = true;
		ResolveSearch(Case, Data, Search);
		const std::vector<std::string> Charges = ChargesOf(Load, Arrest(Case, Data));
		const bool bOver = Seized + 10.5f >= Line;
		EXPECT_TRUE(Has(Charges, "Trafficking") == bOver && Has(Charges, "PossessionWithIntent") == !bOver,
			SimTest::Num(Seized + 10.5f) + " g: " + Joined(Charges));
	}
}

SIM_TEST("the arrest report: what gave the player away (the leads, not what the raid found), seizures, the judge's warrant and discovery")
{
	const SimTest::FCaseDataLoad& Load = Stage2Load();
	const FData Data = Exact(Load.Data);
	FCase Case = Start(Data);
	FHeatTotals Heat;
	BuildHomeCase(Case, Data, 3, false);
	AddHeat(Case, Data, Heat, EHeatEvent::LightLeakHour, 20.f);
	AddHeat(Case, Data, Heat, EHeatEvent::CustomerInTrouble, 10.f, Home);
	AddHeat(Case, Data, Heat, EHeatEvent::CustomerInTrouble, 10.f, Me); // a second customer, about the player
	RunToServedSearch(Case, Data);
	FSearch Search;
	Search.Place = Home;
	Search.ProductGrams = 40.f;
	Search.CashCents = 120000;
	Search.bGrowFound = true;
	Search.bPackagingFound = true;
	Search.bPhoneFound = true;
	const FSearchResult Found = ResolveSearch(Case, Data, Search);
	EXPECT_TRUE(Found.bCanArrest, "the raid gives probable cause");
	const int Items = Case.ItemCount;
	const FArrestReport Report = Arrest(Case, Data);
	EXPECT_TRUE(Report.bHeld && Report.Line == ELine::BeyondReasonableDoubt, "a raid that finds all that is beyond doubt");
	EXPECT_TRUE(Report.TopCount >= 2 && Report.TopKinds[0] == EEvidence::UndercoverBuy, "the undercover buys gave the player away");
	for (int Index = 0; Index < Report.TopCount; ++Index)
	{
		EXPECT_TRUE(!IsSeizedKind(Report.TopKinds[Index]), std::string("not what the raid found: ") + EvidenceNames[static_cast<int>(Report.TopKinds[Index])]);
	}
	EXPECT_TRUE(Report.bByWarrant && Report.Warrant.Type == EWarrant::Search && Report.Warrant.Result == ERuling::Approved
		&& Report.Warrant.ItemCount > 0 && Report.Warrant.Sources >= 2, "the warrant that brought police, with its affidavit");
	EXPECT_TRUE(Report.CashSeizedCents == 120000 && Report.GramsSeized == 40.f, "what was seized");
	EXPECT_TRUE(Report.ItemsToCourt == Items && Report.CaseNumber == 1 && Report.PriorArrests == 0, "the whole case goes to court");
	EXPECT_TRUE(Report.ChallengeableCount == 0, "with no custody rolls, nothing to challenge");

	FDiscoveryLine Lines[MaxItems];
	const int Count = Discovery(Case, Data, 1, Lines, MaxItems);
	EXPECT_TRUE(Count == Items, "discovery lists every item");
	int Informants = 0;
	for (int Index = 0; Index < Count; ++Index)
	{
		EXPECT_TRUE(Index == 0 || Lines[Index].Item > Lines[Index - 1].Item, "oldest first");
		if (Lines[Index].Source == ESource::Informant)
		{
			EXPECT_TRUE(Lines[Index].Informant == ++Informants, "informants show as CI-1, CI-2");
			EXPECT_TRUE(Lines[Index].FeedIndex == static_cast<int>(EHeatEvent::CustomerInTrouble), "from a customer in trouble");
		}
		else
		{
			EXPECT_TRUE(Lines[Index].Informant == 0, "others have no CI number");
		}
		EXPECT_TRUE(Lines[Index].Day >= 1 && std::isfinite(Lines[Index].StrengthNow), "a day and a strength");
	}
	EXPECT_TRUE(Informants == 2, "two informants");
}

SIM_TEST("custody rolls show up for the lawyer: every item with a weak chain of custody is listed as challengeable")
{
	FData Data = Exact(Stage2());
	Data.Rules.SkippedStepChance = 0.5f;
	Data.Rules.CustodyGapChance = 0.5f;
	FCase Case = Start(Data, 3);
	BuildHomeCase(Case, Data, 3, true);
	FSearch Search;
	Search.Basis = EBasis::Consent;
	Search.Place = Home;
	Search.ProductGrams = 12.f;
	Search.bGrowFound = true;
	ResolveSearch(Case, Data, Search);
	int Weak = 0;
	for (int Index = 0; Index < Case.ItemCount; ++Index)
	{
		Weak += Case.Items[Index].Custody != ECustody::Intact ? 1 : 0;
	}
	const FArrestReport Report = Arrest(Case, Data);
	EXPECT_TRUE(Report.bHeld && Weak == 5 && Report.ChallengeableCount == Weak, "every bought or seized item is challengeable");
}

SIM_TEST("in court, a challenge that throws out the product drops the charges that needed it, and the court review says what still carries")
{
	const SimTest::FCaseDataLoad& Load = Stage2Load();
	const FData Data = Exact(Load.Data);
	FData Gappy = Data;
	Gappy.Rules.CustodyGapChance = 1.f;
	FCase Case = Start(Data);
	BuildHomeCase(Case, Data, 3, false);
	FSearch Search;
	Search.Basis = EBasis::Consent;
	Search.Place = Home;
	Search.ProductGrams = 12.f;
	Search.bGrowFound = true;
	Search.bPackagingFound = true;
	ResolveSearch(Case, Gappy, Search); // the officer's paperwork has gaps
	const FArrestReport Booked = Arrest(Case, Data);
	EXPECT_TRUE(Booked.bHeld && Booked.ChargeCount == 3 && Booked.ChallengeableCount == 3, "booked on three charges, three items to challenge");
	const FArrestReport Same = CourtReview(Case, Data, 1);
	EXPECT_TRUE(Same.bHeld && Same.ChargeCount == Booked.ChargeCount && Same.BailCents == Booked.BailCents && Same.PriorArrests == 0,
		"before any challenge, court sees the same case");
	EXPECT_NEAR(Same.Strength, Booked.Strength, Booked.Strength * 0.2f, "as strong (the lab result is in)");
	EXPECT_TRUE(ChallengeItem(Case, Data, FiledCharge(Load, Booked, "PossessionWithIntent")->Evidence[0]) == EChallenge::ThrownOut, "the product is out");
	const FArrestReport After = CourtReview(Case, Data, 1);
	const std::vector<std::string> Charges = ChargesOf(Load, After);
	EXPECT_TRUE(After.bHeld && Has(Charges, "Cultivation") && Has(Charges, "SaleToUndercover") && !Has(Charges, "PossessionWithIntent")
		&& !Has(Charges, "Possession"), "the possession charge is gone: " + Joined(Charges));
	for (int Index = 0; Index < Booked.ChallengeableCount; ++Index)
	{
		ChallengeItem(Case, Data, Booked.Challengeable[Index]);
	}
	const FArrestReport Gutted = CourtReview(Case, Data, 1);
	EXPECT_TRUE(Gutted.bHeld && ChargesOf(Load, Gutted) == std::vector<std::string>{ "SaleToUndercover" },
		"with every seized item out, only the sale is left: " + Joined(ChargesOf(Load, Gutted)));
}

SIM_TEST("after an arrest the case starts over: the evidence stays with the court, and new evidence starts a new case number")
{
	const SimTest::FCaseDataLoad& Load = Stage2Load();
	const FData Data = Exact(Load.Data);
	FCase Case = Start(Data);
	FHeatTotals Heat;
	AddHeat(Case, Data, Heat, EHeatEvent::SaleAtDoor, 5.f);
	BuildHomeCase(Case, Data);
	RunHours(Case, Data, 8 * HoursPerDay); // the tip fades away
	const FArrestReport First = Arrest(Case, Data);
	EXPECT_TRUE(First.bHeld && First.FadedAway[static_cast<int>(EEvidence::NeighborTip)] == 1, "the faded tip is counted for discovery");
	EXPECT_TRUE(Case.CaseNumber == 2 && Case.Arrests == 1 && Case.State == ECaseState::Leads && !Case.Warrant.bActive && !Case.bHasApproved,
		"a new case number, no case open, no warrant");
	EXPECT_TRUE(Strength(Case, Data) == 0.f, "the old evidence doesn't count against the player again");
	for (int Index = 0; Index < Case.ItemCount; ++Index)
	{
		EXPECT_TRUE(Case.Items[Index].bWithCourt, "every old item went to court");
	}
	EXPECT_TRUE(CourtReview(Case, Data, 1).bHeld && CourtReview(Case, Data, 1).ChargeCount == First.ChargeCount, "court still has the case");

	FDiscoveryLine Lines[MaxItems];
	const int OldLines = Discovery(Case, Data, 1, Lines, MaxItems);
	AddHeat(Case, Data, Heat, EHeatEvent::SaleAtDoor, 5.f);
	BuildHomeCase(Case, Data);
	EXPECT_TRUE(Case.Items[Case.ItemCount - 1].CaseNumber == 2, "new evidence is case 2");
	EXPECT_TRUE(Discovery(Case, Data, 1, Lines, MaxItems) == OldLines && Discovery(Case, Data, 2, Lines, MaxItems) == 5, "discovery keeps them apart");
	EXPECT_GT(Strength(Case, Data), 0.f, "the new case counts");
	const FArrestReport Second = Arrest(Case, Data);
	EXPECT_TRUE(Second.bHeld && Second.CaseNumber == 2 && Second.PriorArrests == 1, "the second arrest knows about the first");
	EXPECT_TRUE(CourtReview(Case, Data, 1).bHeld && CourtReview(Case, Data, 2).bHeld, "both cases are in court");
}

namespace
{
	// Two buys, a tip and some smell sign a search of Home, and it finds the lot. In court as case 1.
	FCase RaidInCourt(const FData& Data, int Buys = 2, float Smell = 9.f)
	{
		FCase Case = Start(Data);
		FHeatTotals Heat;
		for (int Buy = 0; Buy < Buys; ++Buy)
		{
			RecordUndercoverBuy(Case, Data, 3.5f, 4200, Home);
		}
		AddHeat(Case, Data, Heat, EHeatEvent::SmellLeak, Smell / PerUnit(Data, EHeatEvent::SmellLeak));
		AddHeat(Case, Data, Heat, EHeatEvent::SaleAtDoor, 4.f);
		RunHours(Case, Data, 3); // the review opens the case and confirms what there is
		int Items[MaxAffidavitItems] = {};
		const int Count = BuildAffidavit(Case, Data, EWarrant::Search, Home, Items, MaxAffidavitItems);
		if (!Case.Warrant.bActive)
		{
			RequestWarrant(Case, Data, EWarrant::Search, Items, Count, Home);
		}
		FSearch Search;
		Search.Place = Home;
		Search.ProductGrams = 20.f;
		Search.bGrowFound = true;
		Search.bPackagingFound = true;
		const FSearchResult Found = ResolveSearch(Case, Data, Search);
		EXPECT_TRUE(Found.bUsedWarrant && Found.FoundCount == 3 && Found.bCanArrest, "the raid had a warrant and found three things");
		EXPECT_TRUE(Arrest(Case, Data).bHeld, "and ended in an arrest");
		return Case;
	}

	struct FShares
	{
		float Of[EvidenceCount];
		FShares()
		{
			std::fill(std::begin(Of), std::end(Of), 1.f);
		}
		FShares& Keep(EEvidence Kind, float Share)
		{
			Of[static_cast<int>(Kind)] = Share;
			return *this;
		}
	};

	float KindNow(const FCase& Case, const FData& Data, int CaseNumber, EEvidence Kind)
	{
		return CourtFile(Case, Data, CaseNumber).Split.ByKind[static_cast<int>(Kind)];
	}
}

SIM_TEST("in court, an argued kind of evidence keeps its share of what it counted for, even past its cap, and no other kind moves")
{
	const FData Data = Exact(Stage2());
	FCase Case = RaidInCourt(Data, 5); // five buys are 100 points, and only 60 of them count
	EXPECT_NEAR(KindNow(Case, Data, 1, EEvidence::UndercoverBuy), 60.f, 0.01f, "five buys count up to the cap");
	const float Product = KindNow(Case, Data, 1, EEvidence::ProductSeized);
	const FShares Half = FShares().Keep(EEvidence::UndercoverBuy, 0.5f);
	const FCourtRuling Ruling = RuleOnArguments(Case, Data, 1, Half.Of);
	EXPECT_TRUE(Ruling.FellCount == 0, "the warrant stands");
	EXPECT_NEAR(KindNow(Case, Data, 1, EEvidence::UndercoverBuy), 30.f, 0.01f, "half of what counted, not half of what there was");
	EXPECT_NEAR(KindNow(Case, Data, 1, EEvidence::ProductSeized), Product, 0.001f, "the product didn't move");
	EXPECT_LT(Ruling.After.Total, Ruling.Before.Total, "the case got weaker");
	EXPECT_NEAR(CourtReview(Case, Data, 1).Strength, Ruling.After.Total, 0.01f, "and the review agrees with the ruling");
}

SIM_TEST("in court, a search falls when what's left of its warrant would only get a flat no, and everything it found falls with it")
{
	const SimTest::FCaseDataLoad& Load = Stage2Load();
	const FData Data = Exact(Load.Data);
	EXPECT_NEAR(FlatNoLine(Data), Data.Rules.ProbableCauseAt * Data.Warrants[0].ComeBackShare, 0.001f, "the flat no is ComeBackShare of probable cause");
	const FCase Raided = RaidInCourt(Data);
	EXPECT_TRUE(Raided.SearchCount == 1 && Raided.Searches[0].Ruling.Type == EWarrant::Search && Raided.Searches[0].Ruling.Strength >= Data.Rules.ProbableCauseAt,
		"the case remembers the search and the ruling it was signed on");

	// The kinds in the affidavit, taken off one share at a time, against the same sum by hand.
	const FRuling& Signed = Raided.Searches[0].Ruling;
	int Stood = 0;
	int Fell = 0;
	for (int Step = 0; Step <= 20; ++Step)
	{
		const float Share = static_cast<float>(Step) / 20.f;
		const FShares Keeps = FShares().Keep(EEvidence::SmellComplaint, Share).Keep(EEvidence::NeighborTip, Share).Keep(EEvidence::UndercoverBuy, 0.5f + Share / 2.f);
		float ByKind[EvidenceCount] = {};
		for (int Entry = 0; Entry < Signed.ItemCount; ++Entry)
		{
			ByKind[static_cast<int>(Signed.Kinds[Entry])] += Signed.Weights[Entry];
		}
		float Sum = 0.f;
		int Sources = 0;
		for (int Kind = 0; Kind < EvidenceCount; ++Kind)
		{
			const float Left = std::min(ByKind[Kind], Data.Evidence[Kind].MaxStrength) * Keeps.Of[Kind]; // every kind here has a source of its own
			Sum += Left;
			Sources += Left > 0.f && Left >= Data.Rules.SourceCountsFrom ? 1 : 0;
		}
		const float Worth = Sum * (1.f + Data.Rules.CorroborationPercent / 100.f * static_cast<float>(std::clamp(Sources - 1, 0, Data.Rules.MaxCorroboratingSources)));
		FCase Case = Raided;
		const FCourtRuling Weighed = WeighArguments(Case, Data, 1, Keeps.Of);
		const FCourtRuling Ruled = RuleOnArguments(Case, Data, 1, Keeps.Of);
		const bool bFalls = Worth < FlatNoLine(Data);
		(bFalls ? Fell : Stood) += 1;
		EXPECT_TRUE(Ruled.FellCount == (bFalls ? 1 : 0), "at " + SimTest::Num(Share) + " the warrant is worth " + SimTest::Num(Worth));
		EXPECT_TRUE(Weighed.FellCount == Ruled.FellCount && Weighed.After.Total == Ruled.After.Total, "asking first says exactly what the ruling does");
		EXPECT_NEAR(CourtReview(Case, Data, 1).Strength, Ruled.After.Total, 0.01f, "the review agrees with the ruling");
		const std::vector<std::string> Charges = ChargesOf(Load, CourtReview(Case, Data, 1, FlatNoLine(Data)));
		EXPECT_TRUE(Has(Charges, "PossessionWithIntent") == !bFalls && Has(Charges, "Cultivation") == !bFalls, "what it found goes with it: " + Joined(Charges));
		const FItem* Search = FindItem(Case, Raided.Searches[0].Item);
		EXPECT_TRUE(Search != nullptr && Search->Excluded == (bFalls ? EExclusion::WarrantFell : EExclusion::None), "the search says why it's out");
		const FItem* Product = LastOfKind(Case, EEvidence::ProductSeized);
		EXPECT_TRUE(Product != nullptr && Product->Excluded == (bFalls ? EExclusion::FruitOfExcluded : EExclusion::None), "and so does what it found");
	}
	EXPECT_TRUE(Stood > 0 && Fell > 0, "the shares tried cross the line");

	// A thing thrown out for its paperwork counts for nothing in the warrant either.
	FCase NoBuys = Raided;
	const FShares Nothing;
	for (int Index = 0; Index < NoBuys.ItemCount; ++Index)
	{
		NoBuys.Items[Index].Custody = NoBuys.Items[Index].Kind == EEvidence::UndercoverBuy ? ECustody::Gap : ECustody::Intact;
		ChallengeItem(NoBuys, Data, NoBuys.Items[Index].Id);
	}
	EXPECT_TRUE(RuleOnArguments(NoBuys, Data, 1, Nothing.Of).FellCount == 1, "with both tapes out, the warrant falls by itself");

	// A search by consent or in plain view had no warrant, so there is none to weigh again.
	FCase Asked = Start(Data);
	BuildHomeCase(Asked, Data, 3, false);
	FSearch Search;
	Search.Basis = EBasis::Consent;
	Search.Place = Home;
	Search.ProductGrams = 12.f;
	ResolveSearch(Asked, Data, Search);
	Arrest(Asked, Data);
	FShares Zero;
	std::fill(std::begin(Zero.Of), std::end(Zero.Of), 0.f);
	EXPECT_TRUE(Asked.SearchCount == 0 && WeighArguments(Asked, Data, 1, Zero.Of).FellCount == 0, "you let them in");
}

SIM_TEST("in court, a lead that faded from the file after the warrant was signed can still be argued, because the search rests on it")
{
	const FData Data = Exact(Stage2());
	FCase Case = RaidInCourt(Data);
	for (int Index = Case.ItemCount - 1; Index >= 0; --Index)
	{
		if (Case.Items[Index].Kind == EEvidence::SmellComplaint)
		{
			Case.Items[Index] = Case.Items[Case.ItemCount - 1];
			--Case.ItemCount;
		}
	}
	const FCourtFile File = CourtFile(Case, Data, 1);
	EXPECT_TRUE(File.Split.ByKind[static_cast<int>(EEvidence::SmellComplaint)] == 0.f && File.bInFile[static_cast<int>(EEvidence::SmellComplaint)],
		"the smell is still a line in the file");
	EXPECT_TRUE(!File.bInFile[static_cast<int>(EEvidence::PatrolSighting)], "a sighting nobody made isn't");
	const FShares Keeps = FShares().Keep(EEvidence::SmellComplaint, 0.f).Keep(EEvidence::NeighborTip, 0.f).Keep(EEvidence::UndercoverBuy, 0.9f);
	EXPECT_TRUE(WeighArguments(Case, Data, 1, Keeps.Of).FellCount == 1, "and arguing it still brings the search down");
}

SIM_TEST("in court, charges stay filed down to the line they're given, two cases can be joined into one, and a closed case leaves the file")
{
	const SimTest::FCaseDataLoad& Load = Stage2Load();
	const FData Data = Exact(Load.Data);
	FCase Case = Start(Data);
	BuildHomeCase(Case, Data, 3, false);
	RunHours(Case, Data, 3 * HoursPerDay); // the lab is done
	Arrest(Case, Data);
	const FShares Keeps = FShares().Keep(EEvidence::UndercoverBuy, 0.7f); // 42 of 60 left
	RuleOnArguments(Case, Data, 1, Keeps.Of);
	EXPECT_TRUE(!CourtReview(Case, Data, 1).bHeld && CourtReview(Case, Data, 1).ChargeCount == 0, "under probable cause, a new arrest would file nothing");
	EXPECT_TRUE(ChargesOf(Load, CourtReview(Case, Data, 1, FlatNoLine(Data))) == std::vector<std::string>{ "SaleToUndercover" }, "but court has it, and it's over the flat no");

	// Arrested again: the new evidence joins the old case.
	BuildHomeCase(Case, Data, 3, false);
	RunHours(Case, Data, 3 * HoursPerDay);
	const FArrestReport Again = Arrest(Case, Data);
	EXPECT_TRUE(Again.bHeld && Again.CaseNumber == 2, "a second case");
	const float First = CourtReview(Case, Data, 1).Strength;
	EXPECT_TRUE(JoinCourtCases(Case, 2, 1) == 3 && JoinCourtCases(Case, 2, 1) == 0 && JoinCourtCases(Case, 1, 1) == 0, "three buys move, once");
	EXPECT_GT(CourtReview(Case, Data, 1).Strength, First, "the joined case is stronger");
	EXPECT_TRUE(CourtReview(Case, Data, 2).Strength == 0.f, "and nothing is left of the second");
	RecordUndercoverBuy(Case, Data, 3.5f, 4200, Home);
	EXPECT_TRUE(CloseCourtCase(Case, 1) == 6 && Case.ItemCount == 1 && Case.Items[0].CaseNumber == 3, "closing it takes its items and leaves the new lead");

	FCase Raided = RaidInCourt(Data);
	CloseCourtCase(Raided, 1);
	EXPECT_TRUE(Raided.ItemCount == 0 && Raided.SearchCount == 0 && Raided.Searches[0].Item == 0, "a closed case takes its searches with it");
}

SIM_TEST("an arrest without probable cause files nothing: the player walks and the case carries on")
{
	const FData Data = Exact(Stage2());
	FCase Case = Start(Data);
	BuildHomeCase(Case, Data, 1, false);
	const float Before = Strength(Case, Data);
	const FArrestReport Report = Arrest(Case, Data);
	EXPECT_TRUE(!Report.bHeld && Report.ChargeCount == 0 && Report.BailCents == 0 && Report.ItemsToCourt == 0, "nothing filed");
	EXPECT_TRUE(Case.CaseNumber == 1 && Case.Arrests == 0 && !Case.Items[0].bWithCourt, "the case carries on");
	EXPECT_NEAR(Strength(Case, Data), Before, 1e-5, "as strong as before");
	EXPECT_TRUE(Report.TopCount == 1 && Report.TopKinds[0] == EEvidence::UndercoverBuy, "the report still says what police had");
}

SIM_TEST("getting caught has a name: a search is a Raid, a walk is a Warning, a booking is Bail, and Jail if bail isn't posted")
{
	const FData Data = Exact(Stage2());
	FSearch Search;
	Search.Basis = EBasis::Consent;
	Search.Place = Home;
	Search.ProductGrams = 12.f;
	Search.bGrowFound = true;
	Search.bPackagingFound = true;

	// A raid that finds plenty, then the arrest it allows.
	FCase Case = Start(Data);
	BuildHomeCase(Case, Data, 3, false);
	const FSearchResult Raid = ResolveSearch(Case, Data, Search);
	EXPECT_TRUE(Raid.Caught == ECaught::Raid && Raid.bCanArrest, "a search that finds plenty is a Raid");
	const FArrestReport Booked = Arrest(Case, Data);
	EXPECT_TRUE(Booked.bHeld && Booked.Caught == ECaught::Bail, "booked with bail set: Bail");
	EXPECT_TRUE(AfterBailHearing(Booked, true) == ECaught::Bail, "bail posted: still Bail");
	EXPECT_TRUE(AfterBailHearing(Booked, false) == ECaught::Jail, "bail not posted: Jail");
	EXPECT_TRUE(CourtReview(Case, Data, Booked.CaseNumber).Caught == ECaught::None, "a court review is no new outcome");

	// A raid is a raid even when it finds nothing or is thrown out.
	FCase Empty = Start(Data);
	FSearch Nothing;
	Nothing.Basis = EBasis::Consent;
	Nothing.Place = Home;
	const FSearchResult EmptyRaid = ResolveSearch(Empty, Data, Nothing);
	EXPECT_TRUE(EmptyRaid.bEmpty && EmptyRaid.Caught == ECaught::Raid, "an empty search is still a Raid");
	FCase Unlawful = Start(Data);
	FSearch NoBasis = Search;
	NoBasis.Basis = EBasis::NoBasis;
	const FSearchResult Thrown = ResolveSearch(Unlawful, Data, NoBasis);
	EXPECT_TRUE(Thrown.bThrownOut && Thrown.Caught == ECaught::Raid, "a search thrown out in court still took what it found: Raid");

	// Picked up with too little: a Warning, and a hearing doesn't change it.
	FCase Thin = Start(Data);
	BuildHomeCase(Thin, Data, 1, false);
	const FArrestReport Walked = Arrest(Thin, Data);
	EXPECT_TRUE(!Walked.bHeld && Walked.Caught == ECaught::Warning, "no probable cause: Warning");
	EXPECT_TRUE(AfterBailHearing(Walked, false) == ECaught::Warning, "nothing to post bail for");

	// Before stage 2 nothing happens, so nothing is named.
	const FData Off;
	FCase Quiet = Start(Off);
	EXPECT_TRUE(ResolveSearch(Quiet, Off, Search).Caught == ECaught::None, "case file off: no Raid");
	const FArrestReport Unnamed = Arrest(Quiet, Off);
	EXPECT_TRUE(Unnamed.Caught == ECaught::None && AfterBailHearing(Unnamed, false) == ECaught::None, "case file off: no outcome at all");
}

// ---------------------------------------------------------------------------
// The money case (stage 3)

SIM_TEST("money signals: a big cash purchase is marked for seizure, and a front's books only count once police tie the front to the player")
{
	const SimTest::FCaseDataLoad& Load = Stage3Load();
	const FData Data = Exact(Load.Data);
	FCase Case = Start(Data);
	RecordMoneySignal(Case, Data, EMoneySignal::BigCashPurchase, 1.f, 2500000, Me, Case.Minute);
	RecordMoneySignal(Case, Data, EMoneySignal::FrontDoesntAddUp, 1.5f, 0, Front, Case.Minute);
	EXPECT_NEAR(Strength(Case, Data), PerUnit(Data, EMoneySignal::BigCashPurchase), 1e-4, "only the purchase counts: the front isn't tied yet");
	TieLink(Case, Front); // the business is in the player's name
	RecordMoneySignal(Case, Data, EMoneySignal::StructuringFlag, 1.f, 900000, Me, Case.Minute);
	RunHours(Case, Data, 3);
	const FArrestReport Report = Arrest(Case, Data);
	const std::vector<std::string> Charges = ChargesOf(Load, Report);
	EXPECT_TRUE(Report.bHeld, "held on the money alone: " + SimTest::Num(Report.Strength));
	EXPECT_TRUE(Report.AssetsMarkedCents == 2500000, "the purchase is marked for seizure");
	EXPECT_TRUE(Has(Charges, "Structuring") && Has(Charges, "MoneyLaundering") && !Has(Charges, "TaxEvasion"),
		"structuring and laundering, but no tax evasion without a net-worth gap: " + Joined(Charges));
}

SIM_TEST("the lifestyle gap comes once a week: signals within MergeDays merge, later ones are new, and a bigger gap adds more")
{
	const FData Data = Exact(Stage3());
	const int MergeDays = Row(Data, EEvidence::NetWorthGap).MergeDays;
	FCase Case = Start(Data);
	const int First = RecordMoneySignal(Case, Data, EMoneySignal::LifestyleGap, 0.5f, 300000, Me, Case.Minute);
	EXPECT_NEAR(FindItem(Case, First)->Strength, 0.5f * PerUnit(Data, EMoneySignal::LifestyleGap), 1e-4, "a 50% gap");
	RunHours(Case, Data, (MergeDays / 2) * HoursPerDay);
	EXPECT_TRUE(RecordMoneySignal(Case, Data, EMoneySignal::LifestyleGap, 0.5f, 300000, Me, Case.Minute) == First, "within MergeDays: merged");
	EXPECT_TRUE(FindItem(Case, First)->Reports == 2 && FindItem(Case, First)->Cents == 600000, "with both reports and both sums");
	RunHours(Case, Data, MergeDays * HoursPerDay);
	const int Later = RecordMoneySignal(Case, Data, EMoneySignal::LifestyleGap, 2.f, 300000, Me, Case.Minute);
	EXPECT_TRUE(Later != First && Later != 0, "a week later, a new item");
	EXPECT_NEAR(FindItem(Case, Later)->Strength, 2.f * PerUnit(Data, EMoneySignal::LifestyleGap), 1e-4, "a 200% gap adds four times as much");
	EXPECT_TRUE(RecordMoneySignal(Case, Data, EMoneySignal::LifestyleGap, std::numeric_limits<float>::quiet_NaN(), 0, Me, Case.Minute) == 0,
		"a broken size adds nothing");
	const std::int64_t Now = Case.Minute;
	const int Future = RecordMoneySignal(Case, Data, EMoneySignal::LargeCashReport, 1.f, 1000000, Me, Now + 10 * MinutesPerDay);
	EXPECT_TRUE(FindItem(Case, Future)->AddedAtMinute == Now, "a signal from the future is recorded now");
}

SIM_TEST("the money case can win alone: structuring, a front audit and a net-worth gap bring an arrest warrant and money charges, with no street evidence")
{
	const SimTest::FCaseDataLoad& Load = Stage3Load();
	const FData Data = Exact(Load.Data);
	FCase Case = Start(Data);
	TieLink(Case, Front);
	RecordMoneySignal(Case, Data, EMoneySignal::StructuringFlag, 1.f, 900000, Me, Case.Minute);
	RecordMoneySignal(Case, Data, EMoneySignal::FrontDoesntAddUp, 1.5f, 0, Front, Case.Minute);
	RecordMoneySignal(Case, Data, EMoneySignal::LifestyleGap, 2.5f, 400000, Me, Case.Minute);
	bool bArrestSigned = false;
	bool bSearchSigned = false;
	FArrestReport Report;
	for (int Hour = 0; Hour < 5 * HoursPerDay && !Report.bHeld; ++Hour)
	{
		const FHourReport Hourly = AdvanceGameHour(Case, Data);
		for (int Index = 0; Index < Hourly.RulingCount; ++Index)
		{
			bArrestSigned = bArrestSigned || (Hourly.Rulings[Index].Type == EWarrant::Arrest && Hourly.Rulings[Index].Result == ERuling::Approved);
			bSearchSigned = bSearchSigned || (Hourly.Rulings[Index].Type == EWarrant::Search && Hourly.Rulings[Index].Result == ERuling::Approved);
		}
		if (Hourly.bServeWarrant && Hourly.ServeType == EWarrant::Arrest)
		{
			Report = Arrest(Case, Data);
		}
	}
	EXPECT_TRUE(bArrestSigned && !bSearchSigned, "an arrest warrant, but no search: nothing ties the money to a place");
	const std::vector<std::string> Charges = ChargesOf(Load, Report);
	EXPECT_TRUE(Report.bHeld && Charges.size() == 3 && Has(Charges, "Structuring") && Has(Charges, "MoneyLaundering") && Has(Charges, "TaxEvasion"),
		"the three money charges: " + Joined(Charges));
	EXPECT_TRUE(Report.TrackStrength[static_cast<int>(ETrack::Street)] == 0.f, "no street case at all");
	EXPECT_NEAR(Report.TrackStrength[static_cast<int>(ETrack::Money)], Report.Strength, 1e-3, "it is all the money case");
	EXPECT_TRUE(Report.bByWarrant && Report.Warrant.Type == EWarrant::Arrest, "brought in on the arrest warrant");
}

SIM_TEST("the glue: the money model's signals become evidence by name, a front's signal ties the front, and nothing passes before stage 3")
{
	const FData Data = Exact(Stage3());
	FCase Case = Start(Data);
	LaunderingSim::FSignal Signals[3];
	Signals[0].Signal = LaunderingSim::ESignal::StructuringFlag;
	Signals[0].Minute = Case.Minute;
	Signals[0].AmountCents = 1200000;
	Signals[1].Signal = LaunderingSim::ESignal::FrontDoesntAddUp;
	Signals[1].Minute = Case.Minute;
	Signals[1].Size = 0.5f;
	Signals[1].Link = LaunderingSim::ELink::Front;
	Signals[1].LinkId = 2;
	Signals[2].Signal = static_cast<LaunderingSim::ESignal>(99);
	EXPECT_TRUE(RecordMoneySignals(Case, Data, Signals, 3) == 2, "two signals became evidence, the broken one didn't");
	const FItem* Flag = LastOfKind(Case, EEvidence::StructuringFlag);
	const FItem* Audit = LastOfKind(Case, EEvidence::FrontAudit);
	EXPECT_TRUE(Flag != nullptr && Flag->From == EFeed::Money && Flag->Cents == 1200000 && SameLink(Flag->Links[0], Me), "the flag is about the player");
	EXPECT_TRUE(Audit != nullptr && SameLink(Audit->Links[0], FrontLink(2)) && IsTied(Case, FrontLink(2)), "the audit is about the front, now tied");
	EXPECT_NEAR(ItemStrengthNow(Case, Data, *Audit), 0.5f * PerUnit(Data, EMoneySignal::FrontDoesntAddUp), 1e-4, "and counts");

	const FData Street = Exact(Stage2());
	FCase Early = Start(Street);
	EXPECT_TRUE(RecordMoneySignals(Early, Street, Signals, 3) == 0 && Early.ItemCount == 0 && !IsTied(Early, FrontLink(2)),
		"stage 2: nothing recorded, nothing tied");
	EXPECT_TRUE(RecordMoneySignals(Case, Data, nullptr, 3) == 0 && RecordMoneySignals(Case, Data, Signals, -1) == 0, "no signals");
}

SIM_TEST("money run: the money model played for three weeks feeds the case: split deposits open it, and the lifestyle gap builds it")
{
	const SimTest::FLaunderingData Money = SimTest::LoadMoneyRules(Root() + "/Data", "Standard");
	for (const std::string& Problem : Money.Problems)
	{
		EXPECT_TRUE(false, "Standard money rules: " + Problem);
	}
	const LaunderingSim::FSetup& Setup = Money.Setup;
	const FData Data = Exact(Stage3());
	LaunderingSim::FMoney Account = LaunderingSim::NewMoney(Setup, At(1, 7));
	FCase Case = Start(Data);
	const LaunderingSim::FCents Part = Setup.Laws.CashDepositReportLimit * 3 / 10;
	LaunderingSim::FSignals Signals;
	LaunderingSim::FEvents Events;
	int OpenedDay = 0;
	int Sent = 0;
	for (int Hour = 0; Hour < 21 * HoursPerDay; ++Hour)
	{
		LaunderingSim::AdvanceTo(Account, Setup, Case.Minute, Signals, Events);
		const int Day = DayOf(Case.Minute);
		if (HourOfDay(Case.Minute) == 10 && Day <= 4)
		{
			LaunderingSim::DepositCash(Account, Setup, Part, Signals); // split to stay under the report limit
		}
		Sent += static_cast<int>(Signals.size());
		RecordMoneySignals(Case, Data, Signals.data(), static_cast<int>(Signals.size()));
		Signals.clear();
		const FHourReport Report = AdvanceGameHour(Case, Data);
		OpenedDay = OpenedDay == 0 && Report.bCaseOpened ? DayOf(Case.Minute) : OpenedDay;
	}
	EXPECT_TRUE(Sent >= 3, "the money model sent the flag and weekly gaps: " + std::to_string(Sent) + " signals");
	EXPECT_TRUE(CountKind(Case, EEvidence::StructuringFlag) == 1 && CountKind(Case, EEvidence::LargeCashReport) == 0, "one flag, no report");
	EXPECT_TRUE(OpenedDay == 4 || OpenedDay == 5, "the flag opened the case at the next review, day " + std::to_string(OpenedDay));
	EXPECT_TRUE(CountKind(Case, EEvidence::NetWorthGap) >= 2, "a lifestyle gap each week");
	const FBreakdown Split = Breakdown(Case, Data);
	EXPECT_GT(Split.ByKind[static_cast<int>(EEvidence::NetWorthGap)], 0.f, "the gap counts against the player");
	EXPECT_TRUE(TrackStrength(Case, Data, ETrack::Street) == 0.f && Strength(Case, Data) > 0.f, "a money case only");
}

SIM_TEST("once a case is open, the bank's reports weigh more the more cash went in, up to what splitting it under the line weighs (stage 3)")
{
	const SimTest::FLaunderingData Money = SimTest::LoadMoneyRules(Root() + "/Data", "Standard");
	const LaunderingSim::FSetup& Setup = Money.Setup;
	const FData Data = Exact(Stage3());
	const LaunderingSim::FCents Limit = Setup.Laws.CashDepositReportLimit;
	const float Ceiling = Row(Data, EEvidence::StructuringFlag).MaxStrength;
	const float OneReport = PerUnit(Data, EMoneySignal::LargeCashReport);

	// Part paid in at 10:00 on each of the first Days days, then the file as it stands on
	// day Until, once something (anything) has opened a case.
	const auto Paid = [&](LaunderingSim::FCents Part, int Days, int Until)
	{
		LaunderingSim::FMoney Account = LaunderingSim::NewMoney(Setup, At(1, 7));
		FCase Case = Start(Data);
		LaunderingSim::FSignals Signals;
		LaunderingSim::FEvents Events;
		while (Case.Minute < At(Until, 12))
		{
			LaunderingSim::AdvanceTo(Account, Setup, Case.Minute, Signals, Events);
			if (HourOfDay(Case.Minute) == 10 && DayOf(Case.Minute) <= Days)
			{
				LaunderingSim::DepositCash(Account, Setup, Part, Signals);
			}
			RecordMoneySignals(Case, Data, Signals.data(), static_cast<int>(Signals.size()));
			Signals.clear();
			AdvanceGameHour(Case, Data);
		}
		Case.State = ECaseState::Open;
		return Breakdown(Case, Data);
	};
	const auto Bank = [](const FBreakdown& Split)
	{
		return Split.ByKind[static_cast<int>(EEvidence::LargeCashReport)] + Split.ByKind[static_cast<int>(EEvidence::StructuringFlag)];
	};

	const float JustOver = Bank(Paid(Limit + 100, 1, 1));
	EXPECT_TRUE(std::fabs(JustOver - OneReport) < 0.01f, "a dollar over the line is worth about one report: " + std::to_string(JustOver));
	const float Twice = Bank(Paid(Limit * 2, 1, 1));
	const float Five = Bank(Paid(Limit * 5, 1, 1));
	EXPECT_TRUE(Twice > JustOver && Five > Twice, "more money, more evidence: " + std::to_string(Twice) + " then " + std::to_string(Five));

	const FBreakdown Once = Paid(Limit * 27, 1, 30);        // $270,000 in one go
	const FBreakdown Daily = Paid(Limit * 9 / 10, 30, 30); // the same, $9,000 a day
	EXPECT_TRUE(Row(Data, EEvidence::LargeCashReport).MaxStrength == Ceiling, "reports and structuring share one ceiling");
	EXPECT_TRUE(Bank(Once) == Ceiling, "one giant deposit reaches it: " + std::to_string(Bank(Once)));
	EXPECT_TRUE(Bank(Daily) == Ceiling, "and so does splitting: " + std::to_string(Bank(Daily)));
	EXPECT_TRUE(Once.Total >= Daily.Total, "so the whole case is no lighter for one giant deposit: " + std::to_string(Once.Total) + " against " + std::to_string(Daily.Total));
}

// ---------------------------------------------------------------------------
// Street whispers

SIM_TEST("street whispers: with a case open, a true sign reaches the player about WhisperChancePerDay of the reviews; with none, a false one more rarely")
{
	const FData& Data = Stage2();
	FCase Open = Start(Data, 11);
	RecordEvidence(Open, Data, EEvidence::PlainView, 1.f, Home, EBasis::PlainView, 0); // never fades, never reaches a warrant
	int Reviews = 0;
	int Whispers = 0;
	for (const FHourReport& Report : RunHours(Open, Data, 500 * HoursPerDay))
	{
		Reviews += Report.bReview ? 1 : 0;
		if (Report.Whisper != EWhisper::None)
		{
			++Whispers;
			EXPECT_TRUE(Report.bWhisperTrue && Report.Whisper == EWhisper::SameCarTwice, "police watching: the same car outside twice");
		}
	}
	EXPECT_NEAR(static_cast<double>(Whispers) / Reviews, Data.Rules.WhisperChancePerDay, 0.07, "share of reviews with a true whisper");

	FCase Quiet = Start(Data, 12);
	int QuietReviews = 0;
	int Rumors = 0;
	for (const FHourReport& Report : RunHours(Quiet, Data, 3000 * HoursPerDay))
	{
		QuietReviews += Report.bReview ? 1 : 0;
		if (Report.Whisper != EWhisper::None)
		{
			++Rumors;
			EXPECT_TRUE(!Report.bWhisperTrue && (Report.Whisper == EWhisper::AskingAround || Report.Whisper == EWhisper::SameCarTwice),
				"a false rumor looks like a true one");
		}
	}
	EXPECT_NEAR(static_cast<double>(Rumors) / QuietReviews, Data.Rules.FalseWhisperChancePerDay, 0.012, "share of quiet days with a false rumor");

	FData Always = Exact(Stage2());
	Always.Rules.WhisperChancePerDay = 1.f;
	FCase Buyer = Start(Always);
	BuildHomeCase(Buyer, Always, 1, false);
	RecordEvidence(Buyer, Always, EEvidence::PlainView, 0.5f, Home, EBasis::PlainView, 0);
	EXPECT_TRUE(RunUntil(Buyer, Always, At(1, 10))[1].Whisper == EWhisper::NewCustomerTooKeen, "after an undercover buy: a customer asks too much");
}

// ---------------------------------------------------------------------------
// Saves, determinism and robustness

SIM_TEST("the same seed gives the same case, and a copy of the case carries on exactly like the original")
{
	const FData& Data = Stage2();
	const auto Play = [&Data](FCase& Case, FHeatTotals& Heat, int FromHour, int Hours, std::vector<float>& Trace)
	{
		for (int Hour = FromHour; Hour < FromHour + Hours; ++Hour)
		{
			AddHeat(Case, Data, Heat, EHeatEvent::SmellLeak, 1.f);
			if (Hour % 48 == 10)
			{
				RecordUndercoverBuy(Case, Data, 3.5f, 4200, Home);
			}
			const FHourReport Report = AdvanceGameHour(Case, Data);
			if (Report.bServeWarrant && Report.ServeType == EWarrant::Search)
			{
				FSearch Search;
				Search.Place = Home;
				Search.ProductGrams = 5.f;
				ResolveSearch(Case, Data, Search);
			}
			Trace.push_back(Report.Strength);
			Trace.push_back(static_cast<float>(Report.Whisper));
			Trace.push_back(static_cast<float>(Report.RulingCount));
		}
		for (int Index = 0; Index < Case.ItemCount; ++Index)
		{
			Trace.push_back(static_cast<float>(Case.Items[Index].Custody));
		}
	};
	FCase A = Start(Data, 42);
	FCase B = Start(Data, 42);
	FHeatTotals HeatA;
	FHeatTotals HeatB;
	std::vector<float> TraceA;
	std::vector<float> TraceB;
	Play(A, HeatA, 0, 10 * HoursPerDay, TraceA);
	Play(B, HeatB, 0, 10 * HoursPerDay, TraceB);
	EXPECT_TRUE(TraceA == TraceB, "two runs with one seed");
	FCase Copy = A;
	FHeatTotals CopyHeat = HeatA;
	std::vector<float> After;
	std::vector<float> CopyAfter;
	Play(A, HeatA, 10 * HoursPerDay, 10 * HoursPerDay, After);
	Play(Copy, CopyHeat, 10 * HoursPerDay, 10 * HoursPerDay, CopyAfter);
	EXPECT_TRUE(After == CopyAfter, "a copy carries on like the original");
}

SIM_TEST("one run seed gives selling, the regulars, heat, the case file, the road and the rivals each their own dice")
{
	// The game has one seed per run and hands it to every system. All six roll from the same
	// kind of stream, whose state moves on by one fixed step per roll. Two streams that start
	// from the same number, or a few thousand steps apart, roll the same numbers in the same
	// order: the run where the first regular texts early would always be the run where the
	// patrol comes early and the detective's paperwork is sloppy.
	constexpr std::uint64_t Step = 0x9E3779B97F4A7C15ull;
	constexpr std::int64_t Reach = 5000; // more rolls than a month of play makes
	static const SimTest::FEconomyData SellingLoad = SimTest::LoadEconomyData(Root() + "/Data", "FullDemo");
	const EconomySim::FSetup& Selling = SellingLoad.Setup;
	EXPECT_TRUE(!Selling.Customers.empty(), "the selling tables loaded");
	const HeatSim::FData& HeatData = HeatLoad().Data;
	const FData& Data = Stage2();
	RoadSim::FData Roads;
	Roads.Rules.bEnabled = true;
	RivalSim::FData Turf;
	Turf.Rules.bEnabled = true;

	int Shared = 0;
	std::string First;
	const std::uint64_t Seeds[] = { 0, 1, 2, 7, 42, 99, 1000003, 0x8000000000000000ull, 0xFFFFFFFFFFFFFFFFull, 0x9E3779B97F4A7C15ull, 0xA0761D6478BD642Full };
	for (const std::uint64_t Seed : Seeds)
	{
		EconomySim::FEvents Ignored;
		const EconomySim::FEconomy Economy = EconomySim::NewEconomy(Selling, 7 * MinutesPerHour, Seed, Ignored);
		const HeatSim::FHeat Heat = HeatSim::NewHeat(HeatData, Seed);
		const FCase Case = NewCase(Data, Seed, Me, Home, Heat.Minute);
		const std::pair<const char*, std::uint64_t> Streams[] = {
			{ "selling", Economy.RandomState }, { "the regulars", Economy.RegularsRandomState },
			{ "heat", Heat.RandomState }, { "the case file", Case.RandomState },
			{ "the road", RoadSim::NewRoad(Roads, Seed, Heat.Minute).RandomState },
			{ "the rivals", RivalSim::NewRivals(Turf, Seed, Heat.Minute).RandomState } };
		for (std::size_t A = 0; A < std::size(Streams); ++A)
		{
			for (std::size_t B = A + 1; B < std::size(Streams); ++B)
			{
				// How many rolls apart the two are, if they are on the same track at all.
				bool bSameTrack = false;
				for (std::int64_t Rolls = -Reach; Rolls <= Reach && !bSameTrack; ++Rolls)
				{
					bSameTrack = Streams[A].second + static_cast<std::uint64_t>(Rolls) * Step == Streams[B].second;
				}
				if (bSameTrack)
				{
					++Shared;
					if (First.empty())
					{
						First = std::string(Streams[A].first) + " and " + Streams[B].first + " with seed " + std::to_string(Seed);
					}
				}
			}
		}
	}
	EXPECT_TRUE(Shared == 0, std::to_string(Shared) + " pairs of systems roll the same numbers from one seed, first " + First);
}

SIM_TEST("broken data and nonsense inputs can't crash the case file or make broken numbers")
{
	// Switched on, but every table empty.
	FData Empty;
	Empty.Rules.bEnabled = true;
	FCase Case = Start(Empty);
	FHeatTotals Heat;
	AddHeat(Case, Empty, Heat, EHeatEvent::SmellLeak, 5.f);
	RecordUndercoverBuy(Case, Empty, 3.5f, 4200, Home);
	RunHours(Case, Empty, 3 * HoursPerDay);
	EXPECT_TRUE(Case.ItemCount == 0 && Strength(Case, Empty) == 0.f && !Arrest(Case, Empty).bHeld, "empty tables add nothing");

	const FData Data = Exact(Stage2());
	FCase Real = Start(Data);
	const float NaN = std::numeric_limits<float>::quiet_NaN();
	const float Infinite = std::numeric_limits<float>::infinity();
	RecordUndercoverBuy(Real, Data, NaN, -500, Home);
	RecordUndercoverBuy(Real, Data, -3.f, 4200, Home);
	RecordEvidence(Real, Data, EEvidence::PlainView, Infinite, Home, EBasis::PlainView, 0);
	RecordEvidence(Real, Data, EEvidence::PlainView, -1.f, Home, static_cast<EBasis>(200), 9999);
	EXPECT_TRUE(RecordEvidence(Real, Data, static_cast<EEvidence>(200), 1.f, Home, EBasis::Report, 0) == 0, "an evidence kind that doesn't exist");
	EXPECT_TRUE(RecordMoneySignal(Real, Data, static_cast<EMoneySignal>(200), 1.f, 0, Me, 0) == 0, "a money signal that doesn't exist");
	FSearch Search;
	Search.Basis = static_cast<EBasis>(77);
	Search.ProductGrams = NaN;
	Search.CashCents = -100;
	ResolveSearch(Real, Data, Search);
	for (int Index = 0; Index < Real.ItemCount; ++Index)
	{
		const FItem& Item = Real.Items[Index];
		EXPECT_TRUE(std::isfinite(Item.Strength) && Item.Strength >= 0.f && Item.Grams >= 0.f && Item.Cents >= 0, "items stay sane");
	}
	EXPECT_TRUE(FindItem(Real, 0) == nullptr && FindItem(Real, -7) == nullptr, "no item 0");
	int Items[4] = {};
	EXPECT_TRUE(BuildAffidavit(Real, Data, EWarrant::Search, Home, nullptr, 4) == 0, "no room for an affidavit");
	EXPECT_TRUE(BuildAffidavit(Real, Data, static_cast<EWarrant>(9), Home, Items, 4) == 0, "a warrant that doesn't exist");
	EXPECT_TRUE(JudgeWarrant(Real, Data, static_cast<EWarrant>(9), Items, 4, Home).Result == ERuling::Denied, "is never signed");
	EXPECT_TRUE(JudgeWarrant(Real, Data, EWarrant::Arrest, nullptr, 4, Me).Strength == 0.f, "an affidavit with no items");
	EXPECT_TRUE(JudgeWarrant(Real, Data, EWarrant::Arrest, Items, -5, Me).ItemCount == 0, "a negative count");
	EXPECT_TRUE(Discovery(Real, Data, 1, nullptr, 10) == 0, "discovery with nowhere to write");
	EXPECT_TRUE(TopKinds(Breakdown(Real, Data), nullptr, 3) == 0, "top kinds with nowhere to write");
	EXPECT_TRUE(LineFor(NaN, Data) == ELine::None && LineFor(Infinite, Data) == ELine::None, "no line for a broken strength");

	// A case whose counts were broken, as by a bad save.
	FCase Broken = Real;
	Broken.ItemCount = 100000;
	Broken.TiedCount = -3;
	EXPECT_TRUE(std::isfinite(Strength(Broken, Data)), "a broken item count");
	RunHours(Broken, Data, 2 * HoursPerDay);
	Broken.ItemCount = -9;
	RunHours(Broken, Data, 2 * HoursPerDay);
	EXPECT_TRUE(std::isfinite(Strength(Broken, Data)) && !Arrest(Broken, Data).bHeld, "a negative item count");

	// The checks catch broken numbers before the case file sees them.
	FData Bad = Stage3();
	Bad.Rules.ProbableCauseAt = NaN;
	Bad.Rules.ReviewHour = 30;
	Bad.Evidence[0].MaxStrength = -1.f;
	Bad.Warrants[0].MaxItems = 0;
	Bad.Charges[0].Severity = 9;
	Bad.HeatFeeds[0].Evidence = EEvidence::NetWorthGap;
	Bad.Evidence[static_cast<int>(EEvidence::NetWorthGap)].bActive = false;
	std::vector<std::string> Problems;
	ValidateData(Bad, [&Problems](const char* Where, const char* Problem) { Problems.push_back(std::string(Where) + ": " + Problem); });
	EXPECT_TRUE(Problems.size() >= 6, "six broken numbers, " + std::to_string(Problems.size()) + " problems found");
	int None = 0;
	ValidateData(Stage3(), [&None](const char*, const char*) { ++None; });
	EXPECT_TRUE(None == 0, "the real data has none");
}

SIM_TEST("a full item list makes room: the weakest lead goes, a search and what it found stay, and nothing breaks")
{
	const FData Data = Exact(Stage2());
	FCase Case = Start(Data);
	FSearch Search;
	Search.Basis = EBasis::Consent;
	Search.Place = Home;
	Search.ProductGrams = 5.f;
	const FSearchResult Result = ResolveSearch(Case, Data, Search);
	FHeatTotals Heat;
	for (std::uint32_t Place = 1; Place <= 400; ++Place)
	{
		const FLink Somewhere{ ELinkKind::Place, 1000 + Place };
		TieLink(Case, Somewhere);
		AddHeat(Case, Data, Heat, EHeatEvent::SmellLeak, static_cast<float>(Place % 7 + 1), Somewhere);
		EXPECT_TRUE(Case.ItemCount <= MaxItems, "the list never overflows");
	}
	EXPECT_TRUE(Case.ItemCount == MaxItems && Case.NextItemId == 403, "full, with every id used once");
	EXPECT_TRUE(FindItem(Case, Result.SearchItem) != nullptr && FindItem(Case, Result.Found[0]) != nullptr, "the search and its product stay");
	int Dropped = 0;
	for (const int Faded : Case.FadedAway)
	{
		Dropped += Faded;
	}
	EXPECT_TRUE(Dropped == 402 - MaxItems, "every dropped item is counted for discovery");
	EXPECT_TRUE(std::isfinite(Strength(Case, Data)), "the case is still a number");
}

SIM_TEST("100 in-game days of a busy case, with heat every hour, buys, raids and arrests, run in well under a second")
{
	const FData& Data = Stage3();
	const auto Begin = std::chrono::steady_clock::now();
	FCase Case = Start(Data, 5);
	TieLink(Case, Front);
	FHeatTotals Heat;
	int Arrests = 0;
	for (int Hour = 0; Hour < 100 * HoursPerDay; ++Hour)
	{
		AddHeat(Case, Data, Heat, EHeatEvent::SmellLeak, 2.f);
		if (Hour % 6 == 0)
		{
			AddHeat(Case, Data, Heat, EHeatEvent::SaleAtDoor, 1.f);
		}
		if (Hour % 72 == 30)
		{
			RecordUndercoverBuy(Case, Data, 3.5f, 4200, Home);
		}
		if (Hour % (7 * HoursPerDay) == 0)
		{
			RecordMoneySignal(Case, Data, EMoneySignal::LifestyleGap, 0.3f, 100000, Me, Case.Minute);
		}
		const FHourReport Report = AdvanceGameHour(Case, Data);
		if (Report.bServeWarrant)
		{
			FSearch Search;
			Search.Place = Report.ServePlace;
			Search.ProductGrams = 8.f;
			Search.bGrowFound = true;
			const bool bCanArrest = Report.ServeType == EWarrant::Arrest || ResolveSearch(Case, Data, Search).bCanArrest;
			Arrests += bCanArrest && Arrest(Case, Data).bHeld ? 1 : 0;
		}
	}
	const double Seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - Begin).count();
	std::printf("    100 days of a busy case in %.1f ms, %d arrests\n", Seconds * 1000.0, Arrests);
	EXPECT_SECONDS(Seconds, 0.5, "seconds for 100 in-game days");
	EXPECT_GT(Arrests, 1, "a careless player is arrested more than once in 100 days");
	EXPECT_TRUE(std::isfinite(Strength(Case, Data)) && Case.ItemCount <= MaxItems, "the case after 100 days");
}

// ---------------------------------------------------------------------------
// Heat runs: the heat model played hour by hour, feeding the case file

namespace
{
	struct FStory
	{
		float Smell = 0.3f;        // smell reaching the hallway
		float LightLeak = 0.f;
		int Sales = 2;             // regulars a day, at 14:00 and 18:00, and a third at 20:00 or 23:00
		bool bLateSale = false;    // the third sale is at night
		int UndercoverFrom = 0;    // the undercover buyer's first day, or 0
		int UndercoverEvery = 2;
		int QuietFromDay = 0;      // from this day the player stops everything, or 0
		int Days = 30;
		bool bStashAtHome = true;  // what a raid on the home finds
		std::uint64_t Seed = 7;
	};

	struct FStoryResult
	{
		int OpenedDay = 0;
		int ColdDay = 0;
		float Peak = 0.f;
		std::vector<std::pair<int, FRuling>> Rulings;
		int SearchDay = 0;
		int SearchHour = -1;
		FSearchResult Search;
		int ArrestDay = 0;
		FArrestReport Arrest;
		int Whispers = 0;
	};

	FStoryResult PlayStory(const FStory& Story)
	{
		const HeatSim::FData& HeatData = HeatLoad().Data;
		const FData& Data = Stage2();
		FStoryResult Result;
		HeatSim::FHeat Heat = HeatSim::NewHeat(HeatData, Story.Seed);
		FCase Case = NewCase(Data, Story.Seed, Me, Home, Heat.Minute);
		while (DayOf(Heat.Minute) <= Story.Days && Result.ArrestDay == 0)
		{
			const int Day = DayOf(Heat.Minute);
			const int Hour = HourOfDay(Heat.Minute);
			const bool bQuiet = Story.QuietFromDay > 0 && Day >= Story.QuietFromDay;
			if (!bQuiet)
			{
				const int SaleHours[3] = { 14, 18, Story.bLateSale ? 23 : 20 };
				for (int Sale = 0; Sale < Story.Sales && Sale < 3; ++Sale)
				{
					if (Hour == SaleHours[Sale])
					{
						HeatSim::RecordVisitor(Heat, HeatData, false);
						HeatSim::RecordSale(Heat, HeatData, false);
					}
				}
				if (Story.UndercoverFrom > 0 && Day >= Story.UndercoverFrom && (Day - Story.UndercoverFrom) % Story.UndercoverEvery == 0 && Hour == 16)
				{
					HeatSim::RecordVisitor(Heat, HeatData, Day == Story.UndercoverFrom);
					HeatSim::RecordSale(Heat, HeatData, true);
					RecordUndercoverBuy(Case, Data, 3.5f, 4200, Home);
				}
			}
			HeatSim::FHourConditions Conditions;
			Conditions.SmellInHallway = bQuiet ? 0.f : Story.Smell;
			Conditions.LightLeak = bQuiet ? 0.f : Story.LightLeak;
			HeatSim::AdvanceGameHour(Heat, HeatData, Conditions);
			const FHourReport Report = AdvanceGameHour(Case, Data);
			SyncHeat(Case, Data, Heat.LifetimeAdded, Home);
			const int Now = DayOf(Case.Minute);
			Result.Peak = std::max(Result.Peak, Report.Strength);
			Result.OpenedDay = Result.OpenedDay == 0 && Report.bCaseOpened ? Now : Result.OpenedDay;
			Result.ColdDay = Report.bCaseWentCold ? Now : Result.ColdDay;
			Result.Whispers += Report.Whisper != EWhisper::None ? 1 : 0;
			for (int Index = 0; Index < Report.RulingCount; ++Index)
			{
				Result.Rulings.push_back({ Now, Report.Rulings[Index] });
			}
			if (Report.bServeWarrant)
			{
				bool bArrest = Report.ServeType == EWarrant::Arrest;
				if (Report.ServeType == EWarrant::Search)
				{
					FSearch Search;
					Search.Place = Report.ServePlace;
					if (Story.bStashAtHome)
					{
						Search.ProductGrams = 12.f;
						Search.bGrowFound = true;
						Search.bPackagingFound = true;
					}
					Result.SearchDay = Now;
					Result.SearchHour = HourOfDay(Case.Minute);
					Result.Search = ResolveSearch(Case, Data, Search);
					bArrest = Result.Search.bCanArrest;
				}
				if (bArrest)
				{
					Result.Arrest = Arrest(Case, Data);
					Result.ArrestDay = Result.Arrest.bHeld ? Now : 0;
				}
			}
		}
		return Result;
	}

	int FirstSigned(const FStoryResult& Result, EWarrant Type)
	{
		for (const auto& [Day, Ruling] : Result.Rulings)
		{
			if (Ruling.Type == Type && Ruling.Result == ERuling::Approved)
			{
				return Day;
			}
		}
		return 0;
	}
}

SIM_TEST("heat run: the heat model's data loads for the heat runs")
{
	for (const std::string& Problem : HeatLoad().Problems)
	{
		EXPECT_TRUE(false, "FullDemo heat: " + Problem);
	}
}

SIM_TEST("heat run: a careful player, filtered and selling by day, never has a case opened in 30 days")
{
	for (std::uint64_t Seed = 1; Seed <= 5; ++Seed)
	{
		FStory Story;
		Story.Seed = Seed;
		const FStoryResult Result = PlayStory(Story);
		EXPECT_TRUE(Result.OpenedDay == 0 && Result.Rulings.empty(), "no case, seed " + std::to_string(Seed));
		EXPECT_LT(Result.Peak, Stage2().Rules.OpenCaseAt, "the leads at their strongest");
	}
}

SIM_TEST("heat run: a smelly grow with a light leak gets a case opened, and a player who goes quiet sees it go cold")
{
	FStory Story;
	Story.Smell = 4.f;
	Story.LightLeak = 1.f;
	Story.Sales = 3;
	Story.bLateSale = true;
	Story.QuietFromDay = 10;
	const FStoryResult Result = PlayStory(Story);
	EXPECT_TRUE(Result.OpenedDay > 0 && Result.OpenedDay < Story.QuietFromDay, "a case opened while the grow stank");
	EXPECT_TRUE(Result.Rulings.empty() && Result.ArrestDay == 0, "but smell and a light never brought a warrant");
	EXPECT_TRUE(Result.ColdDay > Story.QuietFromDay && Result.ColdDay <= Story.QuietFromDay + 15,
		"going quiet let it go cold, on day " + std::to_string(Result.ColdDay));
}

SIM_TEST("heat run: a careless grow that sells to the undercover buyer gets raided, and the arrest report explains why")
{
	const SimTest::FCaseDataLoad& Load = Stage2Load();
	for (std::uint64_t Seed = 1; Seed <= 5; ++Seed)
	{
		FStory Story;
		Story.Smell = 4.f;
		Story.Sales = 3;
		Story.bLateSale = true;
		Story.UndercoverFrom = 9;
		Story.Seed = Seed;
		const FStoryResult Result = PlayStory(Story);
		const std::string Run = " (seed " + std::to_string(Seed) + ")";
		const int Signed = FirstSigned(Result, EWarrant::Search);
		EXPECT_TRUE(Result.OpenedDay > 0 && Signed > Result.OpenedDay && Signed <= 20, "a search warrant within 20 days" + Run);
		EXPECT_TRUE(Signed > Story.UndercoverFrom, "only after the undercover buys" + Run);
		EXPECT_TRUE(Result.SearchDay == Signed + 1 && Result.SearchHour == Stage2().Rules.ServeHour, "served the next morning" + Run);
		EXPECT_TRUE(Result.Search.FoundCount == 3 && Result.Search.bCanArrest && Result.ArrestDay == Result.SearchDay, "an arrest at the raid" + Run);
		const FArrestReport& Report = Result.Arrest;
		const std::vector<std::string> Charges = ChargesOf(Load, Report);
		EXPECT_TRUE(Has(Charges, "SaleToUndercover") && Has(Charges, "Cultivation") && Has(Charges, "PossessionWithIntent"),
			"the charges: " + Joined(Charges) + Run);
		EXPECT_TRUE(Report.TopCount > 0 && !IsSeizedKind(Report.TopKinds[0]), "what gave them away is a lead" + Run);
		EXPECT_TRUE(Report.bByWarrant && Report.Warrant.Type == EWarrant::Search, "the search warrant is in the report" + Run);
	}
}

SIM_TEST("heat run: keeping the stash away from home leaves the raid nothing: the sales to the undercover buyer are the only charge")
{
	const SimTest::FCaseDataLoad& Load = Stage2Load();
	for (std::uint64_t Seed = 1; Seed <= 5; ++Seed)
	{
		FStory Story;
		Story.Smell = 4.f;
		Story.Sales = 3;
		Story.bLateSale = true;
		Story.UndercoverFrom = 9;
		Story.bStashAtHome = false;
		Story.Days = 40;
		Story.Seed = Seed;
		const FStoryResult Result = PlayStory(Story);
		const std::string Run = " (seed " + std::to_string(Seed) + ")";
		EXPECT_TRUE(Result.SearchDay > 0 && Result.Search.bEmpty && Result.Search.FoundCount == 0, "the raid found nothing" + Run);
		EXPECT_TRUE(Result.ArrestDay >= Result.SearchDay && Result.Arrest.bHeld, "the buys alone were enough to arrest" + Run);
		const std::vector<std::string> Charges = ChargesOf(Load, Result.Arrest);
		EXPECT_TRUE(Charges == std::vector<std::string>{ "SaleToUndercover" }, "only the sales: " + Joined(Charges) + Run);
		EXPECT_TRUE(Result.Arrest.BailCents == BailOf(Load, "SaleToUndercover"), "so bail is for the sales alone" + Run);
		EXPECT_TRUE(Result.Arrest.GramsSeized == 0.f && Result.Arrest.GramsBought > 0.f, "nothing seized, only what was bought" + Run);
	}
}
