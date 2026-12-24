// Automated tests for the heat model. They read the real data tables in Data/,
// so they also check that the tuned heat numbers still play the way the demo
// plan wants: a careless grow gets noticed, care keeps it quiet, the police
// only come after warnings, and a player who gets caught can see why.
// Run them with: bash Tools/test-sim.sh
//
// The demo runs at the end grow real plants with the plant model and feed their
// smell to the heat model, so the two models are tested together.

#include "HeatData.h"
#include "PlantData.h"
#include "TestFramework.h"

#include "Growing/PlantModel.h"
#include "Heat/HeatModel.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <limits>
#include <map>
#include <regex>
#include <sstream>
#include <string>
#include <type_traits>
#include <vector>

using namespace HeatSim;

// Saves copy the heat state as it is, so it must stay plain data.
static_assert(std::is_trivially_copyable_v<FHeat>, "FHeat must stay plain data so saves can copy it");

namespace
{
	std::string Root()
	{
		const char* FromEnvironment = std::getenv("SIM_REPO_ROOT");
		return FromEnvironment ? FromEnvironment : ".";
	}

	const SimTest::FHeatDataLoad& DemoLoad()
	{
		static const SimTest::FHeatDataLoad Loaded = SimTest::LoadHeatData(Root() + "/Data", "FullDemo");
		return Loaded;
	}

	const SimTest::FHeatDataLoad& VersionOneLoad()
	{
		static const SimTest::FHeatDataLoad Loaded = SimTest::LoadHeatData(Root() + "/Data", "VersionOne");
		return Loaded;
	}

	const FData& Demo()
	{
		return DemoLoad().Data;
	}

	const SimTest::FPlantData& Plants()
	{
		static const SimTest::FPlantData Loaded = SimTest::LoadPlantData(Root() + "/Data/Growing");
		return Loaded;
	}

	std::string ReadText(const std::string& Path)
	{
		std::ifstream File(Path);
		std::stringstream Text;
		Text << File.rdbuf();
		return Text.str();
	}

	// One number from a row of a CSV under Data/, such as the PowerWatts of a lamp.
	float DataNumber(const std::string& File, const std::string& RowName, const std::string& Column)
	{
		const SimTest::FCsvTable Table = SimTest::ReadCsv(Root() + "/Data/" + File);
		for (const std::vector<std::string>& Row : Table.Rows)
		{
			float Value = 0.f;
			if (!Row.empty() && Row[0] == RowName && SimTest::ParseNumber(SimTest::Cell(Table, Row, Column), Value))
			{
				return Value;
			}
		}
		EXPECT_TRUE(false, File + " has no number " + Column + " in row " + RowName);
		return 0.f;
	}

	float Gear(const std::string& Item, const std::string& Column)
	{
		return DataNumber("Growing/DT_Equipment.csv", Item, Column);
	}

	const FEventRow& EventRow(EHeatEvent Event)
	{
		return Demo().Events[static_cast<int>(Event)];
	}

	float Added(EHeatEvent Event)
	{
		return EventRow(Event).HeatAdded;
	}

	// The index of a level by its row name in DT_HeatLevels.
	int LevelNamed(const std::string& Name)
	{
		const std::vector<std::string>& Names = DemoLoad().LevelNames;
		for (size_t Index = 0; Index < Names.size(); ++Index)
		{
			if (Names[Index] == Name)
			{
				return static_cast<int>(Index);
			}
		}
		EXPECT_TRUE(false, "DT_HeatLevels has no level " + Name);
		return 0;
	}

	float MinHeatOf(const std::string& Level)
	{
		return Demo().Levels[LevelNamed(Level)].MinHeat;
	}

	// Runs hours with the same conditions, and collects the day's responses.
	std::vector<EResponse> RunHours(FHeat& Heat, const FData& Data, int Hours, const FHourConditions& Conditions = {})
	{
		std::vector<EResponse> Responses;
		for (int Hour = 0; Hour < Hours; ++Hour)
		{
			const FHourReport Report = AdvanceGameHour(Heat, Data, Conditions);
			if (Report.Response != EResponse::None)
			{
				Responses.push_back(Report.Response);
			}
		}
		return Responses;
	}

	// Moves the clock to an hour of the day, today or tomorrow.
	void RunUntilHour(FHeat& Heat, const FData& Data, int Hour, const FHourConditions& Conditions = {})
	{
		do
		{
			AdvanceGameHour(Heat, Data, Conditions);
		} while (HourOfDay(Heat.Minute) != Hour);
	}

	// Data whose UndercoverSale never fades, to hold heat at one level for a long test.
	FData SteadyHeatData()
	{
		FData Data = Demo();
		Data.Events[static_cast<int>(EHeatEvent::UndercoverSale)].FadeDays = 1.0e6f;
		return Data;
	}

	FHeat HeatHeldAt(const FData& SteadyData, float Amount, std::uint64_t Seed)
	{
		FHeat Heat = NewHeat(SteadyData, Seed);
		RecordEvent(Heat, SteadyData, EHeatEvent::UndercoverSale, Amount / SteadyData.Events[static_cast<int>(EHeatEvent::UndercoverSale)].HeatAdded);
		return Heat;
	}

	// A time on the run's clock: day 1 is the first day.
	std::int64_t ClockAt(int Day, int Hour, int Minute = 0)
	{
		return static_cast<std::int64_t>(Day - 1) * MinutesPerDay + Hour * MinutesPerHour + Minute;
	}

	// -----------------------------------------------------------------------
	// A demo run: real plants grow in the closet one after another, their smell
	// leaks into the hallway, and the regulars come to the door.

	struct FDemoSetup
	{
		const char* Strain = "ShortNotice"; // every grow after the starter seed, which is always Short Notice
		bool bCarbonFilter = false;
		int UndercoverSales = 0; // sales to the undercover buyer: on his first day, then three days later
		int Days = 14;           // the full demo is 14 days
	};

	struct FDemoHour
	{
		float Smell = 0.f;
		struct FKnock
		{
			bool bFirstVisit = false;
			bool bUndercover = false;
		};
		std::vector<FKnock> Visitors;
	};

	// Plays the growing once and lists what each hour of the run brings. Heat
	// itself is played separately, so many random seeds can share one plan.
	std::vector<FDemoHour> PlanDemo(const FDemoSetup& Setup)
	{
		const PlantSim::FRules& Rules = Plants().RulesRow("Demo");
		for (const char* Row : { "ShortNotice", Setup.Strain })
		{
			EXPECT_TRUE(Plants().Strains.count(Row) == 1, std::string("strain row missing: ") + Row);
		}
		const PlantSim::FLamp Lamp{ Gear("Lamp_SP100", "LightOutput"), Gear("Lamp_SP100", "BestDistanceCm"), Gear("Lamp_SP100", "BurnDistanceCm") };
		const float Closet = Gear("ClosetSpot", "SmellReductionPercent");
		const float Filter = Gear("Exhaust_FilterKit", "SmellReductionPercent");
		const float Jar = Gear("Jars_Cure", "SmellReductionPercent");

		// Each regular comes OrdersPerWeek times a week from their FirstDay, at their usual hour.
		struct FRegular
		{
			const char* Name;
			int Hour;
		};
		const FRegular Regulars[] = { { "Lenny", 19 }, { "Kai", 18 }, { "Nadia", 20 }, { "Stranger", 17 }, { "Referral", 23 } };
		std::map<std::pair<int, int>, std::vector<FDemoHour::FKnock>> Visits;
		for (const FRegular& Regular : Regulars)
		{
			const float PerWeek = DataNumber("Economy/DT_Customers.csv", Regular.Name, "OrdersPerWeek");
			const float FirstDay = DataNumber("Economy/DT_Customers.csv", Regular.Name, "FirstDay");
			bool bFirst = true;
			for (float Day = FirstDay; PerWeek > 0.f && Day <= static_cast<float>(Setup.Days); Day += 7.f / PerWeek)
			{
				Visits[{ static_cast<int>(Day), Regular.Hour }].push_back({ bFirst, false });
				bFirst = false;
			}
		}
		const int UndercoverFirstDay = static_cast<int>(DataNumber("Economy/DT_Customers.csv", "Undercover", "FirstDay"));
		for (int Sale = 0; Sale < Setup.UndercoverSales; ++Sale)
		{
			Visits[{ UndercoverFirstDay + 3 * Sale, 21 }].push_back({ Sale == 0, true });
		}

		std::vector<FDemoHour> Plan;
		const PlantSim::FStrain* Strain = &Plants().Strain("ShortNotice");
		PlantSim::FPlant Plant = PlantSim::NewPlant(Rules);
		PlantSim::FBatch Batch; // the last harvest; the one before it is sold by the time the next is cut
		int ReplantDay = 0;     // the pot is empty until this morning, or 0 while a plant is in it
		bool bHarvested = false;
		bool bJarred = false;
		bool bShortDays = false;
		for (std::int64_t Minute = 7 * MinutesPerHour; DayOf(Minute) <= Setup.Days; Minute += MinutesPerHour)
		{
			const int Hour = HourOfDay(Minute);
			FDemoHour This;
			if (ReplantDay != 0 && DayOf(Minute) >= ReplantDay && Hour >= 7)
			{
				Strain = &Plants().Strain(Setup.Strain);
				Plant = PlantSim::NewPlant(Rules);
				ReplantDay = 0;
				bShortDays = false;
			}
			if (bHarvested)
			{
				// The buds dry in the closet, then go into jars.
				PlantSim::AdvanceBatchGameHour(Batch, Rules, 1.f);
				if (!bJarred && Batch.DryProgress >= 1.f)
				{
					PlantSim::MoveToJar(Batch, Rules);
					bJarred = true;
				}
				float Barriers[3] = { Closet, 0.f, 0.f };
				int Count = 1;
				if (Setup.bCarbonFilter)
				{
					Barriers[Count++] = Filter;
				}
				if (bJarred)
				{
					Barriers[Count++] = Jar;
				}
				This.Smell += SmellReachingHallway(PlantSim::SmellOf(Batch, Rules), Barriers, Count);
			}
			if (ReplantDay == 0)
			{
				if (Plant.Water < 0.35f)
				{
					PlantSim::Water(Plant, Rules, 0.8f);
				}
				if (Plant.Stage != PlantSim::EStage::Seed && Plant.Feed < 0.35f)
				{
					PlantSim::Feed(Plant, 0.3f);
				}
				if (Strain->FloweringType == PlantSim::EFloweringType::Photoperiod && Plant.Stage == PlantSim::EStage::Vegetative
					&& Plant.StageHours >= Strain->VegDays * PlantSim::HoursPerDay)
				{
					bShortDays = true;
				}
				// The lamp comes on at 6 and runs 18 hours, or 12 once flowering is triggered.
				const bool bLampOn = (Hour + HoursPerDay - 6) % HoursPerDay < (bShortDays ? 12 : 18);
				PlantSim::AdvanceGameHour(Plant, *Strain, Rules, PlantSim::LightAtCanopy(Lamp, bLampOn, Lamp.BestDistanceCm));
				const float Barriers[] = { Closet, Filter };
				This.Smell += SmellReachingHallway(PlantSim::SmellOf(Plant, *Strain, Rules), Barriers, Setup.bCarbonFilter ? 2 : 1);
				if (Plant.Stage == PlantSim::EStage::Ripe && PlantSim::Harvest(Plant, *Strain, Rules, Rules.DefaultTrimQuality, Batch))
				{
					// Plumber offers the next seed the morning after, so the pot is replanted then.
					bHarvested = true;
					bJarred = false;
					ReplantDay = DayOf(Minute) + 1;
				}
			}
			const auto Found = Visits.find({ DayOf(Minute), Hour });
			if (Found != Visits.end())
			{
				This.Visitors = Found->second;
			}
			Plan.push_back(This);
		}
		return Plan;
	}

	// What the player does when heat comes to the door. By default: the closet
	// is shut for the inspector, and the door opens on a clean room after a knock.
	struct FDemoPlay
	{
		bool bGrowInSightAtInspection = false;
		bool bOpenDoorToKnock = true;
		bool bAnythingInSightAtKnock = false;
	};

	struct FDemoResult
	{
		float Peak = 0.f;
		FBreakdown AtPeak;
		std::vector<std::pair<int, EResponse>> Responses; // day, response
		int FirstKnockDay = 0;
		int HighestLevel = -1;
		int Knocks = 0;
		int CaughtDay = 0; // the day a knock found something in sight and the run ended, or 0
		bool bInspected = false;
		int InspectionDay = 0;
		EInspectionResult Inspection = EInspectionResult::Passed;
		float InspectionSmell = 0.f;
		float HeatAfterInspection = 0.f;
		int HighestLevelAfterInspection = -1;
		int HoursAtKnockLevelAfterKnock = 0; // hours still at Police at the door or above after the first knock
	};

	FDemoResult PlayDemo(const std::vector<FDemoHour>& Plan, std::uint64_t Seed, const FDemoPlay& Play = {})
	{
		const FData& Data = Demo();
		FDemoResult Result;
		FHeat Heat = NewHeat(Data, Seed);
		for (const FDemoHour& Hour : Plan)
		{
			for (const FDemoHour::FKnock& Knock : Hour.Visitors)
			{
				RecordVisitor(Heat, Data, Knock.bFirstVisit);
				RecordSale(Heat, Data, Knock.bUndercover);
			}
			FHourConditions Conditions;
			Conditions.SmellInHallway = Hour.Smell;
			const FHourReport Report = AdvanceGameHour(Heat, Data, Conditions);
			if (Report.Response != EResponse::None)
			{
				Result.Responses.push_back({ Heat.Today.Day, Report.Response });
				if (Report.Response == EResponse::PoliceKnock && Result.FirstKnockDay == 0)
				{
					Result.FirstKnockDay = Heat.Today.Day;
				}
			}
			if (Report.Heat > Result.Peak)
			{
				Result.Peak = Report.Heat;
				Result.AtPeak = Breakdown(Heat, Data);
			}
			if (Report.bInspectionNow)
			{
				Result.bInspected = true;
				Result.InspectionDay = DayOf(Heat.Minute);
				Result.InspectionSmell = Hour.Smell;
				Result.Inspection = ResolveInspection(Heat, Data, Play.bGrowInSightAtInspection, Hour.Smell);
				Result.HeatAfterInspection = HeatNow(Heat, Data);
			}
			if (Report.Response == EResponse::PoliceKnock)
			{
				++Result.Knocks;
				if (ResolveKnock(Heat, Data, Play.bOpenDoorToKnock, Play.bAnythingInSightAtKnock) == EKnockResult::Caught)
				{
					Result.CaughtDay = Heat.Today.Day;
					break;
				}
			}
			const int LevelNow = LevelFor(HeatNow(Heat, Data), Data);
			if (Result.bInspected)
			{
				Result.HighestLevelAfterInspection = std::max(Result.HighestLevelAfterInspection, LevelNow);
			}
			if (Result.Knocks > 0 && LevelNow >= LevelNamed("Knock"))
			{
				++Result.HoursAtKnockLevelAfterKnock;
			}
		}
		Result.HighestLevel = Heat.HighestLevel;
		return Result;
	}

	FDemoResult PlayDemo(const FDemoSetup& Setup, std::uint64_t Seed = 1, const FDemoPlay& Play = {})
	{
		return PlayDemo(PlanDemo(Setup), Seed, Play);
	}

	int CountOf(const FDemoResult& Result, EResponse Response)
	{
		int Count = 0;
		for (const auto& [Day, What] : Result.Responses)
		{
			Count += What == Response ? 1 : 0;
		}
		return Count;
	}
}

// ---------------------------------------------------------------------------
// The data tables

SIM_TEST("the heat data tables load, and every event, witness and response in them is one the heat model knows")
{
	for (const std::string& Problem : DemoLoad().Problems)
	{
		EXPECT_TRUE(false, "FullDemo: " + Problem);
	}
	for (const std::string& Problem : VersionOneLoad().Problems)
	{
		EXPECT_TRUE(false, "VersionOne: " + Problem);
	}
	EXPECT_TRUE(Demo().LevelCount >= 2, "the full demo has heat levels");
	for (int Index = 0; Index < EventCount; ++Index)
	{
		EXPECT_TRUE(Demo().Events[Index].bActive, std::string("the full demo uses heat event ") + EventNames[Index]);
	}
}

SIM_TEST("the Unreal heat row structs have every column of the heat tables, and the loader copies every number")
{
	const std::string Folder = Root() + "/Plugins/FeloniousSim/Source/FeloniousSim";
	const std::string Header = ReadText(Folder + "/Public/Heat/HeatDataRows.h");
	const std::string Source = ReadText(Folder + "/Private/Heat/HeatDataRows.cpp");
	EXPECT_TRUE(!Header.empty() && !Source.empty(), "HeatDataRows.h and HeatDataRows.cpp can be read");

	const auto StructBody = [&Header](const std::string& Name)
	{
		const size_t Start = Header.find("struct FELONIOUSSIM_API " + Name);
		const size_t End = Header.find("};", Start);
		return Start == std::string::npos ? std::string() : Header.substr(Start, End - Start);
	};
	const auto CheckTable = [&](const std::string& File, const std::string& StructName)
	{
		const std::string Body = StructBody(StructName);
		EXPECT_TRUE(!Body.empty(), StructName + " is in HeatDataRows.h");
		const SimTest::FCsvTable Table = SimTest::ReadCsv(Root() + "/Data/Heat/" + File);
		for (size_t Index = 1; Index < Table.Header.size(); ++Index)
		{
			const std::string& Column = Table.Header[Index];
			const bool bFound = Body.find(" " + Column + ";") != std::string::npos || Body.find(" " + Column + " =") != std::string::npos;
			EXPECT_TRUE(bFound, StructName + " has no property for the column " + Column + " of " + File);
		}
	};
	CheckTable("DT_HeatEvents.csv", "FHeatEventRow");
	CheckTable("DT_HeatLevels.csv", "FHeatLevelRow");
	CheckTable("DT_HeatRules.csv", "FHeatRulesRow");
	for (const char* Copy : { "Out.HeatAdded = Row.HeatAdded;", "Out.FadeDays = Row.FadeDays;", "Out.MinHeat = Row.MinHeat;",
		"Out.ChancePerDay = Row.ChancePerDay;", "Out.bOnlyOnce = Row.bOnlyOnce;",
		"Out.InspectionDelayDays = Row.InspectionDelayDays;", "Out.InspectionHour = Row.InspectionHour;",
		"Out.InspectionOdorLimit = Row.InspectionOdorLimit;", "Out.InspectionGrowSeenTimes = Row.InspectionGrowSeenTimes;",
		"Out.KnockHideSeconds = Row.KnockHideSeconds;", "Out.KnockPassedHeatCutPercent = Row.KnockPassedHeatCutPercent;" })
	{
		EXPECT_TRUE(Source.find(Copy) != std::string::npos, std::string("HeatDataRows.cpp doesn't copy a column (expected: ") + Copy + ")");
	}
}

SIM_TEST("the data check (Tools/check-data.py) knows the same heat events, witnesses and responses as the heat model")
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
		const std::regex Quoted("\"([A-Za-z]+)\"");
		for (auto Match = std::sregex_iterator(Body.begin(), Body.end(), Quoted); Match != std::sregex_iterator(); ++Match)
		{
			Names.push_back((*Match)[1]);
		}
		return Names;
	};
	const auto Same = [](const std::vector<std::string>& Listed, const char* const* Names, int Count, const std::string& What)
	{
		EXPECT_TRUE(static_cast<int>(Listed.size()) == Count, What + " in check-data.py: " + std::to_string(Listed.size())
			+ " names, the heat model has " + std::to_string(Count));
		for (int Index = 0; Index < Count && Index < static_cast<int>(Listed.size()); ++Index)
		{
			EXPECT_TRUE(Listed[static_cast<size_t>(Index)] == Names[Index], What + ": check-data.py has " + Listed[static_cast<size_t>(Index)]
				+ " where the heat model has " + Names[Index]);
		}
	};
	Same(ListIn("HEAT_EVENTS"), EventNames, EventCount, "HEAT_EVENTS");
	Same(ListIn("WITNESSES"), WitnessNames, WitnessCount, "WITNESSES");
	Same(ListIn("RESPONSES"), ResponseNames, ResponseCount, "RESPONSES");
}

// ---------------------------------------------------------------------------
// Version one has no heat

SIM_TEST("version one has no heat: sales, smell, noise, light and bills add nothing, and nothing ever happens")
{
	const FData& Data = VersionOneLoad().Data;
	EXPECT_TRUE(Data.LevelCount == 0, "version one loads no heat levels");
	FHeat Heat = NewHeat(Data, 7);
	FHourConditions Loud;
	Loud.SmellInHallway = 10.f;
	Loud.LightLeak = 1.f;
	Loud.NoiseDb = 90.f;
	int Responses = 0;
	for (int Day = 0; Day < 30; ++Day)
	{
		for (int Visitor = 0; Visitor < 8; ++Visitor)
		{
			RecordVisitor(Heat, Data, true);
			RecordSale(Heat, Data, true);
		}
		EXPECT_TRUE(!RecordPowerBill(Heat, Data, 1000.f, 10.f), "a bill can't say it added heat when it added none");
		EXPECT_TRUE(!OrderInspection(Heat, Data), "nobody can send an inspector where nobody notices anything");
		for (int Event = 0; Event < EventCount; ++Event)
		{
			RecordEvent(Heat, Data, static_cast<EHeatEvent>(Event));
		}
		Responses += static_cast<int>(RunHours(Heat, Data, HoursPerDay, Loud).size());
		ResolveInspection(Heat, Data, true, 10.f);
		ResolveKnock(Heat, Data, true, false);
	}
	EXPECT_NEAR(HeatNow(Heat, Data), 0.f, 0.f, "heat after 30 wild days in version one");
	EXPECT_TRUE(Heat.MarkCount == 0, "version one keeps no heat marks");
	EXPECT_TRUE(Responses == 0, "nothing happens in version one");
	EXPECT_TRUE(InspectionDay(Heat) == 0 && NoticedMask(Heat) == 0, "no inspection is announced and nothing is ever noticed");
}

// ---------------------------------------------------------------------------
// Heat marks and fading

SIM_TEST("heat from one event fades at an even rate and is gone after its FadeDays")
{
	const FData& Data = Demo();
	FHeat Heat = NewHeat(Data, 1);
	RunUntilHour(Heat, Data, 14);
	const float Sale = RecordSale(Heat, Data, false);
	EXPECT_NEAR(Sale, Added(EHeatEvent::SaleAtDoor), 1e-5, "a daytime sale adds SaleAtDoor");
	const int FadeHours = static_cast<int>(std::lround(EventRow(EHeatEvent::SaleAtDoor).FadeDays * HoursPerDay));
	RunHours(Heat, Data, FadeHours / 4);
	EXPECT_NEAR(HeatNow(Heat, Data), Sale * 0.75f, 0.01, "a quarter of the way through, three quarters is left");
	RunHours(Heat, Data, FadeHours / 4);
	EXPECT_NEAR(HeatNow(Heat, Data), Sale * 0.5f, 0.01, "halfway, half is left");
	RunHours(Heat, Data, FadeHours - 2 * (FadeHours / 4));
	EXPECT_NEAR(HeatNow(Heat, Data), 0.f, 1e-5, "after FadeDays it is gone");
	EXPECT_TRUE(Heat.MarkCount == 0, "the faded mark is dropped from the list");

	// A sale to an undercover buyer is in a case file now: it is still there weeks later.
	FHeat Case = NewHeat(Data, 1);
	RecordSale(Case, Data, true);
	RunHours(Case, Data, 7 * HoursPerDay);
	EXPECT_GT(Breakdown(Case, Data).ByEvent[static_cast<int>(EHeatEvent::UndercoverSale)], Added(EHeatEvent::UndercoverSale) * 0.7f,
		"undercover heat a week later");
}

SIM_TEST("smell adds heat every hour in proportion to its strength, building to a steady level")
{
	const FData& Data = Demo();
	const float FadeDays = EventRow(EHeatEvent::SmellLeak).FadeDays;
	const auto SteadyHeat = [&Data, FadeDays](float Smell)
	{
		FHeat Heat = NewHeat(Data, 1);
		FHourConditions Conditions;
		Conditions.SmellInHallway = Smell;
		RunHours(Heat, Data, static_cast<int>(FadeDays * HoursPerDay) * 3, Conditions);
		return HeatNow(Heat, Data);
	};
	// Each hour's mark has faded by k/(FadeDays*24) after k hours; the sum is exact.
	const float PerHour = Added(EHeatEvent::SmellLeak) * 4.f;
	const int FadeHours = static_cast<int>(FadeDays * HoursPerDay);
	float Expected = 0.f;
	for (int Age = 1; Age < FadeHours; ++Age)
	{
		Expected += PerHour * (1.f - static_cast<float>(Age) / static_cast<float>(FadeHours));
	}
	EXPECT_NEAR(SteadyHeat(4.f), Expected, Expected * 0.001f, "steady heat from smell 4");
	EXPECT_NEAR(SteadyHeat(8.f), 2.f * SteadyHeat(4.f), 0.01f, "twice the smell, twice the heat");
	EXPECT_NEAR(SteadyHeat(0.f), 0.f, 0.f, "no smell, no heat");
}

SIM_TEST("barriers cut smell one after the other: the closet door a little, a carbon filter most of it")
{
	const float Closet = Gear("ClosetSpot", "SmellReductionPercent");
	const float Filter = Gear("Exhaust_FilterKit", "SmellReductionPercent");
	const float Both[] = { Closet, Filter };
	const float Raw = 8.5f; // a ripe Rent Party
	EXPECT_NEAR(SmellReachingHallway(Raw, nullptr, 0), Raw, 1e-5, "no barrier");
	EXPECT_NEAR(SmellReachingHallway(Raw, Both, 1), Raw * (1.f - Closet / 100.f), 1e-4, "the closet door alone");
	EXPECT_NEAR(SmellReachingHallway(Raw, Both, 2), Raw * (1.f - Closet / 100.f) * (1.f - Filter / 100.f), 1e-4, "closet and filter");
	EXPECT_LT(SmellReachingHallway(Raw, Both, 2), Raw * 0.25f, "a filtered ripe Rent Party in the closet");
	const float Sealed[] = { 100.f };
	EXPECT_NEAR(SmellReachingHallway(Raw, Sealed, 1), 0.f, 0.f, "a perfect seal");
}

SIM_TEST("visitors: a sale adds heat, a late visit more, a new face more again, and too many visitors in a day the most")
{
	const FData& Data = Demo();
	FHeat Heat = NewHeat(Data, 1);
	RunUntilHour(Heat, Data, 18);
	EXPECT_NEAR(RecordVisitor(Heat, Data, false) + RecordSale(Heat, Data, false), Added(EHeatEvent::SaleAtDoor), 1e-5,
		"an evening sale to a regular");
	EXPECT_NEAR(RecordVisitor(Heat, Data, true) + RecordSale(Heat, Data, false),
		Added(EHeatEvent::SaleAtDoor) + Added(EHeatEvent::NewFaceAtDoor), 1e-5, "a sale to a new face");
	RunUntilHour(Heat, Data, 23);
	EXPECT_NEAR(RecordVisitor(Heat, Data, false), Added(EHeatEvent::VisitorAtNight), 1e-5, "a knock at 11 p.m.");
	EXPECT_NEAR(RecordSale(Heat, Data, true), Added(EHeatEvent::SaleAtDoor) + Added(EHeatEvent::UndercoverSale), 1e-5,
		"a sale to the undercover buyer");

	// Visitors are counted from one wake-up to the next.
	FHeat Busy = NewHeat(Data, 1);
	RunUntilHour(Busy, Data, 15);
	const int Limit = Data.Rules.MaxVisitorsPerDay;
	EXPECT_GT(static_cast<float>(Limit), 0.f, "the full demo has a visitor limit");
	for (int Visitor = 1; Visitor <= Limit; ++Visitor)
	{
		EXPECT_NEAR(RecordVisitor(Busy, Data, false), 0.f, 1e-6, "a daytime visitor within the limit adds no visitor heat");
	}
	EXPECT_NEAR(RecordVisitor(Busy, Data, false), Added(EHeatEvent::ExtraVisitor), 1e-5, "one visitor too many");
	EXPECT_TRUE(Busy.Today.Visitors == Limit + 1, "the day's visitors are counted");
	RunUntilHour(Busy, Data, 15);
	EXPECT_TRUE(Busy.Today.Visitors == 0, "the count starts again the next morning");
	EXPECT_NEAR(RecordVisitor(Busy, Data, false), 0.f, 1e-6, "the next day's first visitor adds no visitor heat");
}

SIM_TEST("on the hour heat goes before the customers, so a knock at exactly 10 p.m. is a night visit, however far time jumps")
{
	FData Data = Demo();
	Data.Rules.MaxVisitorsPerDay = 0; // only the hour of the knock counts here
	const float Night = Added(EHeatEvent::VisitorAtNight);
	const int Bedtime = Data.Rules.NightStartHour * MinutesPerHour;
	const int Morning = (HoursPerDay + Data.Rules.NightEndHour) * MinutesPerHour;
	struct FKnock
	{
		std::int64_t Minute;
		float Expected;
	};
	const FKnock Knocks[] = { { Bedtime - 1, 0.f }, { Bedtime, Night }, { Bedtime + 30, Night }, { Morning - 1, Night }, { Morning, 0.f }, { Morning + 30, 0.f } };

	// The clock's promise in Saving.md, with time going by in jumps of this many minutes.
	for (const int Jump : { 1, 7, MinutesPerHour, 8 * MinutesPerHour })
	{
		FHeat Heat = NewHeat(Data, 1);
		std::int64_t Now = Heat.Minute;
		const auto Customers = [&](std::int64_t Until)
		{
			for (const FKnock& Knock : Knocks)
			{
				if (Knock.Minute > Now && Knock.Minute <= Until)
				{
					EXPECT_NEAR(RecordVisitor(Heat, Data, false), Knock.Expected, 1e-5, "a knock at minute " + std::to_string(Knock.Minute) + ", in jumps of " + std::to_string(Jump));
				}
			}
			Now = Until;
		};
		while (Now < Morning + MinutesPerHour)
		{
			const std::int64_t Until = Now + Jump;
			for (std::int64_t Hour = (Now / MinutesPerHour + 1) * MinutesPerHour; Hour <= Until; Hour += MinutesPerHour)
			{
				Customers(Hour - 1);
				AdvanceGameHour(Heat, Data, {});
				EXPECT_TRUE(Heat.Minute == Hour, "heat's clock is at the hour");
				Customers(Hour);
			}
			Customers(Until);
		}
	}
}

SIM_TEST("night runs past midnight: 23:00 and 01:00 are night, 06:00 and 21:00 are not")
{
	const FRules& Rules = Demo().Rules;
	EXPECT_TRUE(IsNight(23, Rules) && IsNight(1, Rules) && IsNight(Rules.NightStartHour, Rules), "late hours are night");
	EXPECT_TRUE(!IsNight(Rules.NightEndHour, Rules) && !IsNight(21, Rules) && !IsNight(12, Rules), "day hours are not night");
	FRules Short = Rules;
	Short.NightStartHour = 1;
	Short.NightEndHour = 5;
	EXPECT_TRUE(IsNight(3, Short) && !IsNight(0, Short) && !IsNight(5, Short), "a night that doesn't cross midnight");
	EXPECT_TRUE(DayOf(0) == 1 && HourOfDay(0) == 0 && DayOf(MinutesPerDay) == 2 && HourOfDay(7 * MinutesPerHour + 59) == 7,
		"the clock: minute 0 is midnight at the start of day 1");
	const FHeat Fresh = NewHeat(Demo(), 1);
	EXPECT_TRUE(DayOf(Fresh.Minute) == 1 && HourOfDay(Fresh.Minute) == Rules.WakeUpHour, "a run starts on day 1 at the wake-up hour");
}

SIM_TEST("noise: the demo's fans together stay under the night limit, a loud machine doesn't, and daytime noise adds nothing")
{
	const FData& Data = Demo();
	const float Fans[] = { Gear("Fan_Clip", "NoiseDb"), Gear("Exhaust_FilterKit", "NoiseDb") };
	EXPECT_NEAR(CombinedNoiseDb(Fans, 1), Fans[0], 1e-4, "one fan");
	const float Twins[] = { 35.f, 35.f };
	EXPECT_NEAR(CombinedNoiseDb(Twins, 2), 38.01f, 0.01f, "two 35 dB fans together (decibels add on a log scale)");
	EXPECT_LT(CombinedNoiseDb(Fans, 2), Data.Rules.NightNoiseLimitDb, "the clip fan and the filter fan together");
	EXPECT_NEAR(CombinedNoiseDb(nullptr, 0), 0.f, 0.f, "nothing running");

	FHourConditions Loud;
	Loud.NoiseDb = Data.Rules.NightNoiseLimitDb + 5.f;
	FHeat Day = NewHeat(Data, 1);
	RunUntilHour(Day, Data, 14);
	RunHours(Day, Data, 4, Loud);
	EXPECT_NEAR(HeatNow(Day, Data), 0.f, 0.f, "noise in the afternoon");
	FHeat Night = NewHeat(Data, 1);
	RunUntilHour(Night, Data, 23);
	RunHours(Night, Data, 1, Loud);
	EXPECT_NEAR(Breakdown(Night, Data).ByEvent[static_cast<int>(EHeatEvent::NoiseHour)], Added(EHeatEvent::NoiseHour), 0.01f,
		"an hour of loud noise at night");
	FHourConditions Quiet;
	Quiet.NoiseDb = CombinedNoiseDb(Fans, 2);
	RunHours(Night, Data, 4, Quiet);
	// Midnight passed in the loud hour, so today's log has started over: the case file holds the night's total.
	EXPECT_NEAR(Night.LifetimeAdded[static_cast<int>(EHeatEvent::NoiseHour)], Added(EHeatEvent::NoiseHour), 1e-5,
		"the demo's fans at night add nothing more");
}

SIM_TEST("a grow seen from the street adds heat only at night, and blackout curtains stop it")
{
	const FData& Data = Demo();
	const float Curtains = Gear("Curtains_Blackout", "EffectAmount");
	EXPECT_NEAR(LightLeak(true, true, 0.f), 1.f, 0.f, "lamp on, in view, nothing in the way");
	EXPECT_NEAR(LightLeak(false, true, 0.f), 0.f, 0.f, "lamp off");
	EXPECT_NEAR(LightLeak(true, false, 0.f), 0.f, 0.f, "grow out of sight, such as in the closet");
	EXPECT_NEAR(LightLeak(true, true, Curtains), 0.f, 1e-6, "blackout curtains drawn");

	FHourConditions Seen;
	Seen.LightLeak = 1.f;
	FHeat Heat = NewHeat(Data, 1);
	RunUntilHour(Heat, Data, 12);
	RunHours(Heat, Data, 6, Seen);
	EXPECT_NEAR(HeatNow(Heat, Data), 0.f, 0.f, "a lit grow in daylight");
	RunUntilHour(Heat, Data, 22);
	RunHours(Heat, Data, 2, Seen);
	// The second hour ends at midnight, where today's log starts over: the case file holds both hours.
	EXPECT_NEAR(Heat.LifetimeAdded[static_cast<int>(EHeatEvent::LightLeakHour)], 2.f * Added(EHeatEvent::LightLeakHour), 1e-5,
		"two hours of a lit grow in the window at night");
}

SIM_TEST("the electric bill: the starter lamp with both fans stays under the spike, the two-plant tent lamp sets it off")
{
	const FData& Data = Demo();
	const float Days = DataNumber("Economy/DT_Bills.csv", "Electricity", "IntervalDays");
	const float Normal = DataNumber("Economy/DT_Bills.csv", "Electricity", "BaselineUnitsPerDay") * Days;
	const auto KWh = [Days](float Watts, float HoursPerDayOn)
	{
		return Watts * HoursPerDayOn * Days / 1000.f;
	};
	const float Fans = KWh(Gear("Fan_Clip", "PowerWatts"), 24.f) + KWh(Gear("Exhaust_FilterKit", "PowerWatts"), 24.f);
	const float Starter = Normal + KWh(Gear("Lamp_GC75", "PowerWatts"), 18.f) + Fans;
	const float Tent = Normal + KWh(Gear("Lamp_SP200", "PowerWatts"), 18.f) + Fans;
	FHeat Heat = NewHeat(Data, 1);
	EXPECT_TRUE(!RecordPowerBill(Heat, Data, Normal, Normal), "a normal bill is no spike");
	EXPECT_TRUE(!RecordPowerBill(Heat, Data, Starter, Normal), "the starter lamp with both fans is no spike");
	EXPECT_NEAR(HeatNow(Heat, Data), 0.f, 0.f, "no heat from bills so far");
	EXPECT_TRUE(RecordPowerBill(Heat, Data, Tent, Normal), "the SP-200 tent lamp makes a spike");
	EXPECT_NEAR(HeatNow(Heat, Data), Added(EHeatEvent::PowerBillSpike), 1e-4, "a spike adds PowerBillSpike");
	EXPECT_TRUE(EventRow(EHeatEvent::PowerBillSpike).NoticedBy == EWitness::Utility, "the utility notices");
}

// ---------------------------------------------------------------------------
// Levels and what they set off

SIM_TEST("heat levels follow the MinHeat thresholds, from Calm up to Raided")
{
	const FData& Data = Demo();
	EXPECT_TRUE(LevelFor(0.f, Data) == 0, "no heat is the first level");
	for (int Index = 1; Index < Data.LevelCount; ++Index)
	{
		const float Threshold = Data.Levels[Index].MinHeat;
		EXPECT_TRUE(LevelFor(Threshold, Data) == Index, "heat at a level's MinHeat is that level");
		EXPECT_TRUE(LevelFor(Threshold - 0.01f, Data) == Index - 1, "heat just under it is the level below");
	}
	EXPECT_TRUE(LevelFor(1000.f, Data) == Data.LevelCount - 1, "very high heat is the top level");
	EXPECT_TRUE(LevelFor(5.f, FData{}) == -1, "with no levels there is no level");
}

SIM_TEST("every morning, the level decides the day's response, about as often as its ChancePerDay says")
{
	const FData Steady = SteadyHeatData();
	const int Days = 3000;
	for (const char* Name : { "Noticed", "Watched", "Knock" })
	{
		const int Level = LevelNamed(Name);
		const FLevelRow& Row = Steady.Levels[Level];
		FHeat Heat = HeatHeldAt(Steady, Row.MinHeat + 1.f, 42);
		RunUntilHour(Heat, Steady, Steady.Rules.WakeUpHour); // the first morning brings any warning heat skipped past
		const std::vector<EResponse> Responses = RunHours(Heat, Steady, Days * HoursPerDay);
		int Own = 0;
		for (EResponse Response : Responses)
		{
			Own += Response == Row.Response ? 1 : 0;
			EXPECT_TRUE(Response == Row.Response, std::string("only the level's own response happens at ") + Name);
		}
		const float Share = static_cast<float>(Own) / static_cast<float>(Days);
		EXPECT_NEAR(Share, Row.ChancePerDay, 0.04f, std::string("share of days with a response at ") + Name);
		EXPECT_TRUE(LevelFor(HeatNow(Heat, Steady), Steady) == Level, std::string("heat stayed at ") + Name);
	}
}

SIM_TEST("a once-only response happens once: the inspection notice comes the first morning people are talking, never again")
{
	const FData Steady = SteadyHeatData();
	const int Talked = LevelNamed("Talked");
	EXPECT_TRUE(Steady.Levels[Talked].bOnlyOnce && Steady.Levels[Talked].Response == EResponse::InspectionNotice,
		"Talked sets off the inspection notice once");
	FHeat Heat = HeatHeldAt(Steady, Steady.Levels[Talked].MinHeat + 1.f, 3);
	const std::vector<EResponse> FirstDay = RunHours(Heat, Steady, HoursPerDay);
	EXPECT_TRUE(FirstDay.size() == 1 && FirstDay[0] == EResponse::InspectionNotice, "the first morning brings the inspection notice");
	EXPECT_TRUE(Heat.Today.ResponseCount == 1 && Heat.Today.Responses[0] == EResponse::InspectionNotice, "it is in the day's log");
	EXPECT_TRUE(RunHours(Heat, Steady, 60 * HoursPerDay).empty(), "60 more days at the same level bring nothing more");
}

SIM_TEST("a jump in heat can't skip the warnings: the inspection notice always comes before a patrol or a knock")
{
	const FData Steady = SteadyHeatData();
	const float High = MinHeatOf("Knock") + 5.f;
	int KnocksSeen = 0;
	for (std::uint64_t Seed = 1; Seed <= 300; ++Seed)
	{
		FHeat Heat = HeatHeldAt(Steady, High, Seed);
		std::vector<std::pair<int, EResponse>> Days;
		for (int Hour = 0; Hour < 10 * HoursPerDay; ++Hour)
		{
			const FHourReport Report = AdvanceGameHour(Heat, Steady, {});
			if (Report.Response != EResponse::None)
			{
				Days.push_back({ Heat.Today.Day, Report.Response });
			}
		}
		EXPECT_TRUE(!Days.empty() && Days[0].second == EResponse::InspectionNotice, "the first thing that happens is the inspection notice");
		for (size_t Index = 1; Index < Days.size(); ++Index)
		{
			EXPECT_GT(Days[Index].first, Days[0].first, "nothing else happens on the day of the notice");
			KnocksSeen += Days[Index].second == EResponse::PoliceKnock ? 1 : 0;
		}
	}
	EXPECT_GT(KnocksSeen, 0, "knocks still come after the warning");
}

SIM_TEST("heat at Raided brings the warning ending, after the inspection notice")
{
	const FData Steady = SteadyHeatData();
	FHeat Heat = HeatHeldAt(Steady, MinHeatOf("Raided") + 10.f, 5);
	const std::vector<EResponse> Responses = RunHours(Heat, Steady, 3 * HoursPerDay);
	EXPECT_TRUE(Responses.size() >= 2 && Responses[0] == EResponse::InspectionNotice && Responses[1] == EResponse::WarningEnding,
		"notice first, then the warning ending");
	EXPECT_TRUE(Heat.HighestLevel == Steady.LevelCount - 1, "the highest level reached is recorded");
}

SIM_TEST("the same seed gives the same patrols and knocks, and a copy of the heat state carries on exactly like the original")
{
	const FData Steady = SteadyHeatData();
	const float Watched = MinHeatOf("Watched") + 3.f;
	FHeat First = HeatHeldAt(Steady, Watched, 11);
	FHeat Second = HeatHeldAt(Steady, Watched, 11);
	EXPECT_TRUE(RunHours(First, Steady, 40 * HoursPerDay) == RunHours(Second, Steady, 40 * HoursPerDay), "same seed, same days");

	// A save in the middle of a run: the copy must roll the same patrols as the original.
	FHeat Original = HeatHeldAt(Steady, Watched, 12);
	RunHours(Original, Steady, 5 * HoursPerDay + 3);
	FHeat Saved = Original;
	EXPECT_TRUE(RunHours(Original, Steady, 30 * HoursPerDay) == RunHours(Saved, Steady, 30 * HoursPerDay), "the copy carries on the same");

	FHeat Other = HeatHeldAt(Steady, Watched, 13);
	FHeat Again = HeatHeldAt(Steady, Watched, 12);
	EXPECT_TRUE(RunHours(Other, Steady, 40 * HoursPerDay) != RunHours(Again, Steady, 40 * HoursPerDay), "another seed, other days");
}

// ---------------------------------------------------------------------------
// What gave you away

SIM_TEST("the breakdown adds up to the heat, split by event and by who noticed, biggest cause first")
{
	const FData& Data = Demo();
	FHeat Heat = NewHeat(Data, 1);
	RunUntilHour(Heat, Data, 19);
	RecordVisitor(Heat, Data, true);
	RecordSale(Heat, Data, true);
	FHourConditions Smelly;
	Smelly.SmellInHallway = 6.f;
	RunHours(Heat, Data, 30, Smelly);
	RecordEvent(Heat, Data, EHeatEvent::GrowWasteInTrash);

	const FBreakdown Split = Breakdown(Heat, Data);
	EXPECT_NEAR(Split.Total, HeatNow(Heat, Data), 1e-3, "the breakdown's total");
	float ByEvent = 0.f;
	float ByWitness = 0.f;
	for (float Value : Split.ByEvent)
	{
		ByEvent += Value;
	}
	for (float Value : Split.ByWitness)
	{
		ByWitness += Value;
	}
	EXPECT_NEAR(ByEvent, Split.Total, 1e-3, "heat by event adds up");
	EXPECT_NEAR(ByWitness, Split.Total, 1e-3, "heat by witness adds up");
	EXPECT_GT(Split.ByWitness[static_cast<int>(EWitness::Police)], 0.f, "the police noticed the undercover sale");

	EHeatEvent Top[EventCount];
	const int Count = TopCauses(Split, Top, EventCount);
	EXPECT_TRUE(Count == 5, "five causes have heat left: the sale, the new face, the undercover buyer, the smell and the bin (got "
		+ std::to_string(Count) + ")");
	EXPECT_TRUE(Top[0] == EHeatEvent::UndercoverSale, "the undercover sale is the biggest cause");
	for (int Index = 1; Index < Count; ++Index)
	{
		EXPECT_LE(Split.ByEvent[static_cast<int>(Top[Index])], Split.ByEvent[static_cast<int>(Top[Index - 1])], "causes come biggest first");
	}
	EXPECT_TRUE(TopCauses(Split, Top, 2) == 2, "asking for two causes gives two");
	EXPECT_TRUE(TopCauses(FBreakdown{}, Top, 3) == 0, "no heat, no causes");
	EXPECT_NEAR(Heat.LifetimeAdded[static_cast<int>(EHeatEvent::UndercoverSale)], Added(EHeatEvent::UndercoverSale), 1e-5,
		"the case file keeps everything ever added");
}

SIM_TEST("a warning that only comes most mornings still comes before the knock, and nothing overtakes it")
{
	// The inspection notice is tuned down from every morning to every other one. Heat sits
	// at the knock's level from day 1, so only the notice still to come holds the knock back.
	FData Steady = SteadyHeatData();
	Steady.Levels[LevelNamed("Talked")].ChancePerDay = 0.5f;
	Steady.Levels[LevelNamed("Knock")].ChancePerDay = 0.5f;
	int Overtaken = 0;
	int WaitedADay = 0;
	int KnockOnNoticeDay = 0;
	for (std::uint64_t Seed = 1; Seed <= 400; ++Seed)
	{
		FHeat Heat = HeatHeldAt(Steady, MinHeatOf("Knock") + 1.f, Seed);
		int NoticeDay = 0;
		for (int Hour = 0; Hour < 10 * HoursPerDay; ++Hour)
		{
			const FHourReport Report = AdvanceGameHour(Heat, Steady, {});
			if (Report.Response == EResponse::InspectionNotice)
			{
				NoticeDay = Heat.Today.Day;
				WaitedADay += NoticeDay > 2 ? 1 : 0;
			}
			else if (Report.Response != EResponse::None)
			{
				Overtaken += NoticeDay == 0 ? 1 : 0;
				KnockOnNoticeDay += Heat.Today.Day == NoticeDay ? 1 : 0;
			}
		}
	}
	EXPECT_TRUE(Overtaken == 0, "no knock and no patrol car before the inspection notice: " + std::to_string(Overtaken) + " came first in 400 runs");
	EXPECT_TRUE(KnockOnNoticeDay == 0, "and nothing else on the notice's own day");
	EXPECT_GT(WaitedADay, 100, "in about half the runs the notice took more than one morning, so the knock really had to wait");

	// A warning with no chance at all is switched off, and holds nothing up.
	Steady.Levels[LevelNamed("Talked")].ChancePerDay = 0.f;
	FHeat Heat = HeatHeldAt(Steady, MinHeatOf("Knock") + 1.f, 3);
	const std::vector<EResponse> Responses = RunHours(Heat, Steady, 30 * HoursPerDay);
	EXPECT_TRUE(std::count(Responses.begin(), Responses.end(), EResponse::InspectionNotice) == 0, "a notice with no chance never comes");
	EXPECT_GT(std::count(Responses.begin(), Responses.end(), EResponse::PoliceKnock), 0, "and the knock doesn't wait for it forever");
}

SIM_TEST("one morning a day, even when the wake-up hour is retuned between a save and its load")
{
	// Made-up numbers, so a retuned table can't upset the test: waking at 7, a notice that
	// comes on the first morning it can and a knock that comes on every other one.
	FData Seven = SteadyHeatData();
	Seven.Rules.WakeUpHour = 7;
	Seven.Levels[LevelNamed("Talked")].ChancePerDay = 1.f;
	Seven.Levels[LevelNamed("Knock")].ChancePerDay = 0.5f;

	// Moved later. The save was made on waking on day 2, at 7, after the notice went up.
	FData Nine = Seven;
	Nine.Rules.WakeUpHour = 9;
	int SecondMornings = 0;
	int KnockOnNoticeDay = 0;
	for (std::uint64_t Seed = 1; Seed <= 200; ++Seed)
	{
		FHeat Heat = HeatHeldAt(Seven, MinHeatOf("Knock") + 1.f, Seed);
		RunUntilHour(Heat, Seven, 7);
		EXPECT_TRUE(Heat.Today.Day == 2 && Heat.Today.ResponseCount == 1 && Heat.Today.Responses[0] == EResponse::InspectionNotice, "day 2 starts with the notice");
		RecordVisitor(Heat, Seven, false);
		for (int Hour = 0; Hour < 12; ++Hour)
		{
			const FHourReport Report = AdvanceGameHour(Heat, Nine, {});
			SecondMornings += Report.bNewDay ? 1 : 0;
			KnockOnNoticeDay += Report.Response != EResponse::None ? 1 : 0;
		}
		EXPECT_TRUE(Heat.Today.Day == 2 && Heat.Today.Visitors == 1 && Heat.Today.ResponseCount == 1, "day 2's log is still day 2's: its visitor and its notice");
		RunUntilHour(Heat, Nine, 9);
		EXPECT_TRUE(Heat.Today.Day == 3 && Heat.Today.Visitors == 0, "day 3 starts at the new hour, with a fresh log");
	}
	EXPECT_TRUE(SecondMornings == 0, "day 2 doesn't start a second time at 9: it did in " + std::to_string(SecondMornings) + " of 200 runs");
	EXPECT_TRUE(KnockOnNoticeDay == 0, "so the knock can't come on the notice's own day: it did in " + std::to_string(KnockOnNoticeDay) + " of 200 runs");

	// Moved earlier. The save was made at 6 on day 2, an hour before the old wake-up.
	FData Five = Seven;
	Five.Rules.WakeUpHour = 5;
	FHeat Heat = HeatHeldAt(Seven, MinHeatOf("Talked") + 1.f, 8);
	RunUntilHour(Heat, Seven, 6);
	EXPECT_TRUE(Heat.Today.Day == 1 && DayOf(Heat.Minute) == 2, "at 6 on day 2 the log is still day 1's");
	int Mornings = 0;
	for (int Hour = 0; Hour < 22; ++Hour)
	{
		Mornings += AdvanceGameHour(Heat, Five, {}).bNewDay ? 1 : 0;
	}
	EXPECT_TRUE(Mornings == 1 && Heat.Today.Day == 2 && Heat.Today.ResponseCount == 1, "day 2 still gets its morning, once, and its notice: " + std::to_string(Mornings) + " mornings");
	RunUntilHour(Heat, Five, 5);
	EXPECT_TRUE(Heat.Today.Day == 3, "and day 3 starts at 5");

	// A log from the future, as only a broken save could hold, is put right at the next wake-up.
	FHeat Broken = HeatHeldAt(Seven, MinHeatOf("Talked") + 1.f, 8);
	Broken.Today.Day = 400;
	RunUntilHour(Broken, Seven, 7);
	EXPECT_TRUE(Broken.Today.Day == 2 && Broken.Today.ResponseCount == 1, "the next morning is day 2 again, and heat answers as on any morning");
}

SIM_TEST("the day's log: which day it is, visitors and close calls start over every morning, and by then what each event added has too")
{
	const FData Steady = SteadyHeatData();
	FHeat Heat = HeatHeldAt(Steady, MinHeatOf("Talked") + 1.f, 8);
	RunUntilHour(Heat, Steady, Steady.Rules.WakeUpHour);
	EXPECT_TRUE(Heat.Today.Day == 2, "the second morning starts day 2");
	EXPECT_NEAR(Heat.Today.StartHeat, HeatNow(Heat, Steady), 1e-4, "the log starts with the heat at midnight, which this held heat still has at wake-up");
	EXPECT_TRUE(Heat.Today.ResponseCount == 1 && Heat.Today.Responses[0] == EResponse::InspectionNotice, "today's close call");
	RunUntilHour(Heat, Steady, 20);
	RecordVisitor(Heat, Steady, false);
	RecordSale(Heat, Steady, false);
	EXPECT_TRUE(Heat.Today.Visitors == 1, "one visitor today");
	EXPECT_NEAR(Heat.Today.Added[static_cast<int>(EHeatEvent::SaleAtDoor)], Steady.Events[0].HeatAdded, 1e-5, "today's sale heat");
	RunUntilHour(Heat, Steady, Steady.Rules.WakeUpHour);
	EXPECT_TRUE(Heat.Today.Day == 3 && Heat.Today.Visitors == 0 && Heat.Today.ResponseCount == 0
		&& Heat.Today.Added[static_cast<int>(EHeatEvent::SaleAtDoor)] == 0.f, "the next morning's log is fresh: the sale's heat went with the day that ended at midnight");
}

SIM_TEST("the day's summary gets every bit of heat once, and the hours slept count in the next day's summary")
{
	// The game makes the day's summary when midnight passes (the selling model's DayEnded),
	// so that is when the hour report hands over the day's log. Smell leaks every hour of
	// six days, and on one night a grow light shows through the window from midnight to
	// the wake-up hour: hours the player sleeps, after the summary of the day before was made.
	const FData& Data = Demo();
	const int Light = static_cast<int>(EHeatEvent::LightLeakHour);
	const int LampDay = 3;
	FHeat Heat = NewHeat(Data, 11);
	FHourConditions Home;
	Home.SmellInHallway = 5.f;
	float Shown[EventCount] = {};
	float LightShownOn[8] = {};
	float LampAdded = 0.f;
	float HeatAtLastSummary = HeatNow(Heat, Data);
	int Summaries = 0;
	bool bDaysInOrder = true;
	bool bStartsWhereLastEnded = true;
	bool bFreshAfter = true;
	for (int Hour = 0; Hour < 6 * 24; ++Hour)
	{
		const bool bLamp = DayOf(Heat.Minute) == LampDay && HourOfDay(Heat.Minute) < Data.Rules.WakeUpHour;
		Home.LightLeak = bLamp ? 1.f : 0.f;
		const float LightBefore = Heat.LifetimeAdded[Light];
		const FHourReport Report = AdvanceGameHour(Heat, Data, Home);
		LampAdded += Heat.LifetimeAdded[Light] - LightBefore;
		if (!Report.bDayEnded)
		{
			continue;
		}
		++Summaries;
		bDaysInOrder = bDaysInOrder && Report.Yesterday.Day == Summaries;
		bStartsWhereLastEnded = bStartsWhereLastEnded && std::fabs(Report.Yesterday.StartHeat - HeatAtLastSummary) < 1e-3f;
		HeatAtLastSummary = Report.Heat;
		bFreshAfter = bFreshAfter && std::fabs(Heat.Today.StartHeat - Report.Heat) < 1e-3f;
		for (int Index = 0; Index < EventCount; ++Index)
		{
			Shown[Index] += Report.Yesterday.Added[Index];
			bFreshAfter = bFreshAfter && Heat.Today.Added[Index] == 0.f;
		}
		if (Summaries < 8)
		{
			LightShownOn[Summaries] = Report.Yesterday.Added[Light];
		}
	}
	EXPECT_TRUE(Summaries == 6 && bDaysInOrder, "six days ended, each with a summary of its own, in order");
	EXPECT_GT(LampAdded, 0.f, "the lamp was seen in the hours slept");
	EXPECT_NEAR(LightShownOn[LampDay], LampAdded, 1e-3, "that night's heat is on the summary of the day that follows it");
	EXPECT_TRUE(LightShownOn[LampDay - 1] == 0.f, "and not on the summary made before the lamp was lit");
	bool bAllShown = true;
	for (int Index = 0; Index < EventCount; ++Index)
	{
		const float Missing = Heat.LifetimeAdded[Index] - Shown[Index] - Heat.Today.Added[Index];
		bAllShown = bAllShown && std::fabs(Missing) < 1e-3f * std::max(1.f, Heat.LifetimeAdded[Index]);
	}
	EXPECT_TRUE(bAllShown, "the summaries and today's log together hold all the heat the case file holds, no more and no less");
	EXPECT_TRUE(bStartsWhereLastEnded, "each summary starts with the heat the summary before it ended with");
	EXPECT_TRUE(bFreshAfter, "and the new day's log starts from that heat with nothing added yet");
}

SIM_TEST("when the wake-up hour is midnight, the day that ended is handed over before the new morning starts")
{
	FData Midnight = SteadyHeatData();
	Midnight.Rules.WakeUpHour = 0;
	FHeat Heat = HeatHeldAt(Midnight, MinHeatOf("Talked") + 1.f, 8);
	int Summaries = 0;
	int CloseCalls = 0;
	int CloseCallsShown = 0;
	bool bInOrder = true;
	for (int Hour = 0; Hour < 4 * 24; ++Hour)
	{
		const FHourReport Report = AdvanceGameHour(Heat, Midnight, {});
		const int NewCloseCalls = Report.Response != EResponse::None ? 1 : 0;
		CloseCalls += NewCloseCalls;
		if (Report.bDayEnded)
		{
			++Summaries;
			CloseCallsShown += Report.Yesterday.ResponseCount;
			bInOrder = bInOrder && Report.bNewDay && Report.Yesterday.Day == Summaries && Heat.Today.Day == Summaries + 1
				&& Heat.Today.ResponseCount == NewCloseCalls;
		}
	}
	EXPECT_TRUE(Summaries == 4 && bInOrder, "each midnight hands over the day that ended, and the new morning's close call goes in the new day's log");
	EXPECT_TRUE(CloseCalls > 0 && CloseCallsShown + Heat.Today.ResponseCount == CloseCalls, "every close call is on one summary, none on two");
}

// ---------------------------------------------------------------------------
// Demo runs: real plants, real customers, 14 days. The starter seed grows first, then
// whatever strain the run picks, as in the game: Plumber only sells the other strains
// the morning after the first harvest.

SIM_TEST("demo run: an unfiltered Rent Party second grow gets people talking, but no patrol")
{
	FDemoSetup Setup;
	Setup.Strain = "RentParty";
	const FDemoResult Result = PlayDemo(Setup);
	std::printf("    Rent Party, no filter: peak heat %.1f\n", Result.Peak);
	EXPECT_GE(Result.Peak, MinHeatOf("Talked"), "peak heat");
	EXPECT_LT(Result.Peak, MinHeatOf("Watched"), "peak heat");
	EXPECT_TRUE(CountOf(Result, EResponse::PatrolSlowsDown) == 0 && CountOf(Result, EResponse::PoliceKnock) == 0, "no patrol, no knock");
	EHeatEvent Top[1];
	EXPECT_TRUE(TopCauses(Result.AtPeak, Top, 1) == 1 && Top[0] == EHeatEvent::SmellLeak, "the smell is what gave it away");
}

SIM_TEST("demo run: the fan and carbon filter keep the same grow below People are talking, at less than half the peak")
{
	FDemoSetup Setup;
	Setup.Strain = "RentParty";
	const float Unfiltered = PlayDemo(Setup).Peak;
	Setup.bCarbonFilter = true;
	const FDemoResult Filtered = PlayDemo(Setup);
	std::printf("    Rent Party with the carbon filter: peak heat %.1f\n", Filtered.Peak);
	EXPECT_LT(Filtered.Peak, MinHeatOf("Talked"), "peak heat with the filter");
	EXPECT_LT(Filtered.Peak, Unfiltered * 0.5f, "the filter's peak against the unfiltered peak");
	EXPECT_TRUE(CountOf(Filtered, EResponse::InspectionNotice) == 0, "no inspection notice");
}

SIM_TEST("demo run: the milder strains stay below People are talking even without a filter")
{
	for (const char* Strain : { "ShortNotice", "QuietNeighbor" })
	{
		FDemoSetup Setup;
		Setup.Strain = Strain;
		const FDemoResult Result = PlayDemo(Setup);
		std::printf("    %s, no filter: peak heat %.1f\n", Strain, Result.Peak);
		EXPECT_LT(Result.Peak, MinHeatOf("Talked"), std::string("peak heat of ") + Strain);
		EXPECT_GE(Result.Peak, MinHeatOf("Noticed"), std::string("peak heat of ") + Strain + " (still noticed)");
	}
}

SIM_TEST("demo run: two sales to the undercover buyer bring patrols but not a knock, and the case file says why")
{
	FDemoSetup Setup;
	Setup.UndercoverSales = 2;
	const FDemoResult Result = PlayDemo(Setup);
	std::printf("    Short Notice and two undercover sales: peak heat %.1f\n", Result.Peak);
	EXPECT_GE(Result.Peak, MinHeatOf("Watched"), "peak heat");
	EXPECT_LT(Result.Peak, MinHeatOf("Knock"), "peak heat");
	EHeatEvent Top[1];
	EXPECT_TRUE(TopCauses(Result.AtPeak, Top, 1) == 1 && Top[0] == EHeatEvent::UndercoverSale, "the undercover buyer is the top cause");
	EXPECT_GT(Result.AtPeak.ByWitness[static_cast<int>(EWitness::Police)], Result.AtPeak.Total * 0.5f, "most of the heat is with the police");
	Setup.UndercoverSales = 1;
	const float OneSale = PlayDemo(Setup).Peak;
	std::printf("    Short Notice and one undercover sale: peak heat %.1f\n", OneSale);
	EXPECT_LT(OneSale, MinHeatOf("Watched"), "one undercover sale alone");
}

SIM_TEST("demo run: stacked mistakes bring the police to the door, and the top two causes explain most of the heat")
{
	FDemoSetup Setup;
	Setup.Strain = "RentParty";
	Setup.UndercoverSales = 2;
	const std::vector<FDemoHour> Plan = PlanDemo(Setup);
	const FDemoResult Result = PlayDemo(Plan, 1);
	std::printf("    Rent Party, no filter, two undercover sales: peak heat %.1f\n", Result.Peak);
	EXPECT_GE(Result.Peak, MinHeatOf("Knock"), "peak heat");
	EXPECT_LT(Result.Peak, MinHeatOf("Raided"), "peak heat: a raid needs even more mistakes");
	EHeatEvent Top[2];
	EXPECT_TRUE(TopCauses(Result.AtPeak, Top, 2) == 2, "two causes");
	const float TopTwo = Result.AtPeak.ByEvent[static_cast<int>(Top[0])] + Result.AtPeak.ByEvent[static_cast<int>(Top[1])];
	EXPECT_GT(TopTwo, Result.AtPeak.Total * 0.75f, "the top two causes' share of the heat");

	// Over many runs, nobody gets a knock without a warning on an earlier day.
	int Knocks = 0;
	for (std::uint64_t Seed = 1; Seed <= 500; ++Seed)
	{
		const FDemoResult Run = PlayDemo(Plan, Seed);
		if (Run.FirstKnockDay == 0)
		{
			continue;
		}
		++Knocks;
		bool bWarned = false;
		for (const auto& [Day, Response] : Run.Responses)
		{
			bWarned = bWarned || (Day < Run.FirstKnockDay && Response != EResponse::PoliceKnock);
		}
		EXPECT_TRUE(bWarned, "a knock came with no warning on an earlier day (seed " + std::to_string(Seed) + ")");
	}
	std::printf("    a knock came in %d of 500 runs\n", Knocks);
	EXPECT_GT(Knocks, 0, "runs with a knock");
}

SIM_TEST("demo run: a careful player never sees a patrol or a knock")
{
	FDemoSetup Setup;
	Setup.bCarbonFilter = true;
	const std::vector<FDemoHour> Plan = PlanDemo(Setup);
	for (std::uint64_t Seed = 1; Seed <= 200; ++Seed)
	{
		const FDemoResult Run = PlayDemo(Plan, Seed);
		EXPECT_TRUE(CountOf(Run, EResponse::PatrolSlowsDown) == 0 && CountOf(Run, EResponse::PoliceKnock) == 0
			&& CountOf(Run, EResponse::WarningEnding) == 0, "no police for a careful player (seed " + std::to_string(Seed) + ")");
	}
}

// ---------------------------------------------------------------------------
// Robustness and speed

// ---------------------------------------------------------------------------
// What heat sets off, played out: the inspection and the knock

SIM_TEST("the inspection notice announces the inspection InspectionDelayDays later, and the inspector knocks once, at InspectionHour")
{
	const FData Data = SteadyHeatData();
	const FResponseRules& Rules = Data.Responses;
	FHeat Heat = HeatHeldAt(Data, MinHeatOf("Talked") + 5.f, 3);
	EXPECT_TRUE(InspectionDay(Heat) == 0 && !InspectionDue(Heat), "nothing is announced before the notice");

	int NoticeDay = 0;
	int Visits = 0;
	int VisitDay = 0;
	int VisitHour = -1;
	bool bDueUntilResolved = true;
	for (int Hour = 0; Hour < 12 * HoursPerDay; ++Hour)
	{
		const FHourReport Report = AdvanceGameHour(Heat, Data, {});
		if (Report.Response == EResponse::InspectionNotice)
		{
			NoticeDay = Heat.Today.Day;
			EXPECT_TRUE(InspectionDay(Heat) == NoticeDay + Rules.InspectionDelayDays,
				"the notice names the inspection day: day " + std::to_string(InspectionDay(Heat)) + ", notice on day " + std::to_string(NoticeDay));
		}
		if (Report.bInspectionNow)
		{
			++Visits;
			VisitDay = DayOf(Heat.Minute);
			VisitHour = HourOfDay(Heat.Minute);
		}
		if (Visits == 1 && VisitDay != 0 && DayOf(Heat.Minute) < VisitDay + 2)
		{
			// The game hasn't played the visit yet (or a reload skipped it): still due.
			bDueUntilResolved = bDueUntilResolved && InspectionDue(Heat);
		}
		if (Visits == 1 && DayOf(Heat.Minute) == VisitDay + 2 && InspectionDue(Heat))
		{
			ResolveInspection(Heat, Data, false, 0.f);
		}
	}
	EXPECT_TRUE(NoticeDay == 2, "the notice comes on the first morning at People are talking (day " + std::to_string(NoticeDay) + ")");
	EXPECT_TRUE(Visits == 1, "the inspector knocks exactly once (" + std::to_string(Visits) + ")");
	EXPECT_TRUE(VisitDay == NoticeDay + Rules.InspectionDelayDays && VisitHour == Rules.InspectionHour,
		"the inspector knocks on day " + std::to_string(VisitDay) + " at " + std::to_string(VisitHour) + ":00");
	EXPECT_TRUE(bDueUntilResolved, "the inspection stays due from its hour until it is resolved, so a reload can't lose it");
	EXPECT_TRUE(InspectionDay(Heat) == 0 && !InspectionDue(Heat), "a resolved inspection is over");
}

SIM_TEST("the inspection: a faint smell passes with a little heat, a smelly room fails, and a grow in sight is worse")
{
	const FData& Data = Demo();
	const FResponseRules& Rules = Data.Responses;
	const float Row = Added(EHeatEvent::LandlordSmellsGrow);
	const auto Inspect = [&Data](bool bGrowInSight, float Smell, EInspectionResult& Result)
	{
		FHeat Heat = NewHeat(Data, 1);
		Result = ResolveInspection(Heat, Data, bGrowInSight, Smell);
		return HeatNow(Heat, Data);
	};
	EInspectionResult Result{};
	EXPECT_NEAR(Inspect(false, 0.f, Result), 0.f, 0.f, "no smell, no heat");
	EXPECT_TRUE(Result == EInspectionResult::Passed, "a boring apartment passes");
	EXPECT_NEAR(Inspect(false, Rules.InspectionOdorLimit * 0.5f, Result), Row * 0.5f, 1e-4, "half the odor limit adds half of LandlordSmellsGrow");
	EXPECT_TRUE(Result == EInspectionResult::Passed, "a faint smell still passes: an mm, not a bad mm");
	EXPECT_NEAR(Inspect(false, Rules.InspectionOdorLimit, Result), Row, 1e-4, "at the odor limit");
	EXPECT_TRUE(Result == EInspectionResult::Failed, "a room at the odor limit fails");
	EXPECT_NEAR(Inspect(false, 10.f, Result), Row, 1e-4, "a stronger smell fails the same way");
	const float Seen = Inspect(true, 0.f, Result);
	EXPECT_TRUE(Result == EInspectionResult::GrowSeen, "a grow in sight is found, smell or not");
	EXPECT_NEAR(Seen, Row * Rules.InspectionGrowSeenTimes, 1e-4, "the grow seen adds InspectionGrowSeenTimes of LandlordSmellsGrow");
	EXPECT_GT(Seen, Row, "being seen is worse than smelling");

	FHeat Heat = NewHeat(Data, 1);
	ResolveInspection(Heat, Data, true, 10.f);
	const FBreakdown Split = Breakdown(Heat, Data);
	EXPECT_NEAR(Split.ByWitness[static_cast<int>(EWitness::Landlord)], Split.Total, 1e-4, "the landlord noticed it");
}

SIM_TEST("demo run: the inspection measures the grow: an unfiltered Rent Party in late flower fails, filtered it never does")
{
	const float Limit = Demo().Responses.InspectionOdorLimit;
	const auto Strongest = [](const FDemoSetup& Setup)
	{
		float Most = 0.f;
		for (const FDemoHour& Hour : PlanDemo(Setup))
		{
			Most = std::max(Most, Hour.Smell);
		}
		return Most;
	};
	FDemoSetup RentParty;
	RentParty.Strain = "RentParty";
	FDemoSetup Filtered = RentParty;
	Filtered.bCarbonFilter = true;
	const float Unfiltered = Strongest(RentParty);
	const float WithFilter = Strongest(Filtered);
	std::printf("    strongest smell in the room: Rent Party %.2f, with the carbon filter %.2f, odor limit %.2f\n", Unfiltered, WithFilter, Limit);
	EXPECT_GT(Unfiltered, Limit * 1.5f, "an unfiltered Rent Party in late flower fails the inspection with room to spare");
	EXPECT_LT(WithFilter, Limit * 0.67f, "with the fan and carbon filter it passes with room to spare");
}

SIM_TEST("demo run: one undercover sale brings the inspector while the second grow flowers: the filter passes, an unfiltered Rent Party fails, an open closet is worse")
{
	FDemoSetup Setup;
	Setup.Strain = "RentParty";
	Setup.UndercoverSales = 1;
	const std::vector<FDemoHour> Plan = PlanDemo(Setup);
	const FDemoResult Hidden = PlayDemo(Plan, 1);
	FDemoPlay Careless;
	Careless.bGrowInSightAtInspection = true;
	const FDemoResult Seen = PlayDemo(Plan, 1, Careless);
	Setup.bCarbonFilter = true;
	const FDemoResult Filtered = PlayDemo(Setup);
	std::printf("    inspection on day %d: with the filter, smell %.2f and heat %.1f after; without, smell %.2f and heat %.1f; closet open, heat %.1f\n",
		Hidden.InspectionDay, Filtered.InspectionSmell, Filtered.HeatAfterInspection, Hidden.InspectionSmell, Hidden.HeatAfterInspection,
		Seen.HeatAfterInspection);
	EXPECT_TRUE(Hidden.bInspected && Seen.bInspected && Filtered.bInspected, "the inspection comes within the 14-day demo");
	EXPECT_TRUE(Filtered.Inspection == EInspectionResult::Passed, "the filter passes");
	EXPECT_TRUE(Filtered.HighestLevelAfterInspection < LevelNamed("Watched"), "and patrols never start");
	EXPECT_TRUE(Hidden.Inspection == EInspectionResult::Failed, "without it the inspector smells the grow through a shut closet");
	EXPECT_TRUE(Hidden.HighestLevelAfterInspection == LevelNamed("Watched"), "which brings patrols, but not the police at the door");
	EXPECT_TRUE(Seen.Inspection == EInspectionResult::GrowSeen, "an open closet is found");
	EXPECT_TRUE(Seen.HighestLevelAfterInspection >= LevelNamed("Knock"), "a sale to a stranger, a smell and an open closet together bring the police");
	EXPECT_TRUE(Seen.HighestLevelAfterInspection < LevelNamed("Raided"), "but not a raid");
}

SIM_TEST("a police knock: staying quiet changes nothing, a clean door cuts heat evenly, anything in sight ends the run")
{
	const FData& Data = Demo();
	FHeat Heat = NewHeat(Data, 5);
	RecordSale(Heat, Data, true);
	RecordEvent(Heat, Data, EHeatEvent::GrowWasteInTrash);
	FHourConditions Smelly;
	Smelly.SmellInHallway = 6.f;
	RunHours(Heat, Data, 20, Smelly);
	const float Before = HeatNow(Heat, Data);
	const FBreakdown SplitBefore = Breakdown(Heat, Data);

	FHeat Quiet = Heat;
	EXPECT_TRUE(ResolveKnock(Quiet, Data, false, true) == EKnockResult::Ignored, "nobody opened: the deputy leaves a card");
	EXPECT_NEAR(HeatNow(Quiet, Data), Before, 0.f, "an ignored knock changes no heat");

	FHeat Caught = Heat;
	EXPECT_TRUE(ResolveKnock(Caught, Data, true, true) == EKnockResult::Caught, "anything in sight ends the run");

	FHeat Clean = Heat;
	EXPECT_TRUE(ResolveKnock(Clean, Data, true, false) == EKnockResult::Passed, "a clean door passes");
	const float Keep = 1.f - Data.Responses.KnockPassedHeatCutPercent / 100.f;
	EXPECT_NEAR(HeatNow(Clean, Data), Before * Keep, Before * 1e-5f, "a clean door cuts heat by KnockPassedHeatCutPercent");
	const FBreakdown SplitAfter = Breakdown(Clean, Data);
	for (int Index = 0; Index < EventCount; ++Index)
	{
		EXPECT_NEAR(SplitAfter.ByEvent[Index], SplitBefore.ByEvent[Index] * Keep, 1e-4, std::string("the same share of ") + EventNames[Index]);
	}
	for (int Index = 0; Index < EventCount; ++Index)
	{
		EXPECT_NEAR(Clean.LifetimeAdded[Index], Heat.LifetimeAdded[Index], 0.f, "the case file still remembers everything");
	}
	EXPECT_TRUE(LevelFor(MinHeatOf("Knock") + 15.f, Data) == LevelNamed("Knock")
		&& LevelFor((MinHeatOf("Knock") + 15.f) * Keep, Data) < LevelNamed("Knock"),
		"from the middle of Police at the door, a clean door brings heat below the knock level");
}

SIM_TEST("demo run: stacked mistakes: a clean door ends the knocks, staying quiet can bring them back, and an open closet ends the run")
{
	FDemoSetup Setup;
	Setup.Strain = "RentParty";
	Setup.UndercoverSales = 2;
	const std::vector<FDemoHour> Plan = PlanDemo(Setup);
	FDemoPlay Quiet;
	Quiet.bOpenDoorToKnock = false;
	FDemoPlay Sloppy;
	Sloppy.bAnythingInSightAtKnock = true;
	int RunsKnocked = 0;
	int MostKnocksClean = 0;
	int MostKnocksQuiet = 0;
	int QuietRunsKnockedAgain = 0;
	int CaughtAtFirstKnock = 0;
	int CleanHoursAtKnock = 0;
	int QuietHoursAtKnock = 0;
	for (std::uint64_t Seed = 1; Seed <= 500; ++Seed)
	{
		const FDemoResult Clean = PlayDemo(Plan, Seed);
		const FDemoResult Ignored = PlayDemo(Plan, Seed, Quiet);
		const FDemoResult Caught = PlayDemo(Plan, Seed, Sloppy);
		EXPECT_TRUE(Clean.FirstKnockDay == Ignored.FirstKnockDay && Clean.FirstKnockDay == Caught.FirstKnockDay,
			"the first knock comes on the same day whatever is done about it");
		MostKnocksClean = std::max(MostKnocksClean, Clean.Knocks);
		MostKnocksQuiet = std::max(MostKnocksQuiet, Ignored.Knocks);
		QuietRunsKnockedAgain += Ignored.Knocks > 1 ? 1 : 0;
		CleanHoursAtKnock += Clean.HoursAtKnockLevelAfterKnock;
		QuietHoursAtKnock += Ignored.HoursAtKnockLevelAfterKnock;
		if (Clean.Knocks > 0)
		{
			++RunsKnocked;
			CaughtAtFirstKnock += Caught.CaughtDay == Clean.FirstKnockDay ? 1 : 0;
			EXPECT_TRUE(Clean.HoursAtKnockLevelAfterKnock == 0, "after a clean door, heat is below the knock level for the rest of the run");
		}
	}
	std::printf("    %d of 500 runs get a knock; hours still at the knock level afterwards: %d after a clean door, %d after staying quiet, which brings a second knock in %d runs\n",
		RunsKnocked, CleanHoursAtKnock, QuietHoursAtKnock, QuietRunsKnockedAgain);
	EXPECT_TRUE(RunsKnocked > 0, "the police come in some runs");
	EXPECT_TRUE(MostKnocksClean == 1, "a clean door is the end of it");
	EXPECT_TRUE(MostKnocksQuiet <= 2, "14 days are too short for a third knock, even for someone who never opens");
	EXPECT_TRUE(QuietRunsKnockedAgain < RunsKnocked, "staying quiet is a gamble, not a sure second knock");
	EXPECT_TRUE(CaughtAtFirstKnock == RunsKnocked, "an open closet at the knock ends every one of those runs that day");
	EXPECT_GT(static_cast<float>(QuietHoursAtKnock), 0.f, "staying quiet leaves heat at the knock level for a while");
}

SIM_TEST("for the dialogue: the first time each cause is noticed, and the biggest cause the neighbor noticed")
{
	const FData& Data = Demo();
	FHeat Heat = NewHeat(Data, 2);
	EXPECT_TRUE(NoticedMask(Heat) == 0, "nothing is noticed at the start");
	RecordSale(Heat, Data, false);
	const std::uint32_t AfterSale = NoticedMask(Heat);
	EXPECT_TRUE(AfterSale == (1u << static_cast<int>(EHeatEvent::SaleAtDoor)), "the first sale is noticed");
	RecordSale(Heat, Data, false);
	EXPECT_TRUE(NoticedMask(Heat) == AfterSale, "a second sale is nothing new");
	FHourConditions Smelly;
	Smelly.SmellInHallway = 3.f;
	AdvanceGameHour(Heat, Data, Smelly);
	const std::uint32_t New = NoticedMask(Heat) & ~AfterSale;
	EXPECT_TRUE(New == (1u << static_cast<int>(EHeatEvent::SmellLeak)), "the smell's first hour is its first notice");

	RecordEvent(Heat, Data, EHeatEvent::UndercoverSale, 5.f);
	const FBreakdown Split = Breakdown(Heat, Data);
	EHeatEvent Top[3] = {};
	EXPECT_TRUE(TopCauses(Split, Top, 1) == 1 && Top[0] == EHeatEvent::UndercoverSale, "the undercover sales are the biggest cause");
	const int Neighbor = TopCausesNoticedBy(Split, Data, EWitness::Neighbor, Top, 3);
	EXPECT_TRUE(Neighbor >= 1 && Data.Events[static_cast<int>(Top[0])].NoticedBy == EWitness::Neighbor, "the neighbor's list holds only what she noticed");
	for (int Index = 0; Index < Neighbor; ++Index)
	{
		EXPECT_TRUE(Top[Index] != EHeatEvent::UndercoverSale, "the neighbor doesn't know about the undercover buyer");
	}
	EXPECT_TRUE(Neighbor < 2 || Split.ByEvent[static_cast<int>(Top[0])] >= Split.ByEvent[static_cast<int>(Top[1])], "biggest first");
}

SIM_TEST("broken inspection and knock data or nonsense inputs can't crash the model or make broken numbers")
{
	FData Broken = Demo();
	Broken.Responses.InspectionOdorLimit = 0.f;
	Broken.Responses.InspectionGrowSeenTimes = std::numeric_limits<float>::quiet_NaN();
	Broken.Responses.KnockPassedHeatCutPercent = 400.f;
	Broken.Responses.InspectionHour = -3;
	Broken.Responses.InspectionDelayDays = 1000;
	int Problems = 0;
	ValidateData(Broken, [&Problems](const char*, const char*) { ++Problems; });
	EXPECT_TRUE(Problems >= 5, "the data check reports each broken heat rule (" + std::to_string(Problems) + ")");

	const float NaN = std::numeric_limits<float>::quiet_NaN();
	FHeat Heat = HeatHeldAt(SteadyHeatData(), 40.f, 9);
	FData Steady = SteadyHeatData();
	Steady.Responses = Broken.Responses;
	RunHours(Heat, Steady, 3 * HoursPerDay);
	EXPECT_TRUE(InspectionDay(Heat) > 0, "a nonsense delay still announces an inspection, within 30 days");
	ResolveInspection(Heat, Steady, false, NaN);
	ResolveInspection(Heat, Steady, true, -5.f);
	ResolveInspection(Heat, Steady, false, 1.0e30f);
	ResolveKnock(Heat, Steady, true, false);
	const float After = HeatNow(Heat, Steady);
	EXPECT_TRUE(std::isfinite(After) && After >= 0.f, "heat stays a real, non-negative number");
}

SIM_TEST("empty or broken data and nonsense inputs can't crash the model or make broken numbers")
{
	const float NaN = std::numeric_limits<float>::quiet_NaN();
	const float Inf = std::numeric_limits<float>::infinity();
	FData Broken = Demo();
	for (FEventRow& Row : Broken.Events)
	{
		Row.FadeDays = NaN;
	}
	Broken.Levels[1].ChancePerDay = NaN;
	Broken.Levels[2].MinHeat = NaN;
	Broken.LevelCount = 99;
	int Problems = 0;
	ValidateData(Broken, [&Problems](const char*, const char*) { ++Problems; });
	EXPECT_GT(Problems, 0, "broken data is reported");

	for (const FData& Data : { FData{}, Broken, Demo() })
	{
		FHeat Heat = NewHeat(Data, 0);
		FHourConditions Nonsense;
		Nonsense.SmellInHallway = NaN;
		Nonsense.LightLeak = -Inf;
		Nonsense.NoiseDb = Inf;
		for (int Day = 0; Day < 20; ++Day)
		{
			RecordVisitor(Heat, Data, true);
			RecordSale(Heat, Data, true);
			RecordPowerBill(Heat, Data, NaN, 0.f);
			RecordPowerBill(Heat, Data, Inf, 10.f);
			RecordEvent(Heat, Data, EHeatEvent::GrowWasteInTrash, NaN);
			RecordEvent(Heat, Data, EHeatEvent::LandlordSmellsGrow, -5.f);
			RecordEvent(Heat, Data, EHeatEvent::Count, 1.f);
			RunHours(Heat, Data, HoursPerDay, Nonsense);
			const float Now = HeatNow(Heat, Data);
			EXPECT_TRUE(std::isfinite(Now) && Now >= 0.f, "heat is a real, non-negative number");
		}
		const FBreakdown Split = Breakdown(Heat, Data);
		EXPECT_TRUE(std::isfinite(Split.Total), "the breakdown is a real number");
		EXPECT_TRUE(Heat.MarkCount >= 0 && Heat.MarkCount <= MaxMarks, "the mark list stays in bounds");
	}
	const float Barriers[] = { NaN, -50.f, 500.f };
	EXPECT_NEAR(SmellReachingHallway(NaN, Barriers, 3), 0.f, 0.f, "nonsense smell");
	EXPECT_NEAR(SmellReachingHallway(5.f, Barriers, 2), 5.f, 1e-5, "nonsense barriers do nothing");
	const float Noise[] = { NaN, -3.f, Inf };
	EXPECT_NEAR(CombinedNoiseDb(Noise, 3), 0.f, 0.f, "nonsense noise levels");
}

SIM_TEST("a full mark list merges instead of losing heat: a long-lasting smell stays within 1% of the exact sum")
{
	FData Data = Demo();
	Data.Events[static_cast<int>(EHeatEvent::SmellLeak)].FadeDays = 60.f; // 1,440 hourly marks: more than the list holds
	FHeat Heat = NewHeat(Data, 1);
	FHourConditions Smelly;
	Smelly.SmellInHallway = 5.f;
	const int Hours = 40 * HoursPerDay;
	RunHours(Heat, Data, Hours, Smelly);
	const float PerHour = Data.Events[static_cast<int>(EHeatEvent::SmellLeak)].HeatAdded * 5.f;
	const float FadeHours = 60.f * HoursPerDay;
	float Exact = 0.f;
	for (int Age = 1; Age <= Hours; ++Age)
	{
		Exact += PerHour * (1.f - static_cast<float>(Age) / FadeHours);
	}
	EXPECT_TRUE(Heat.MarkCount == MaxMarks, "the list filled up");
	EXPECT_NEAR(HeatNow(Heat, Data), Exact, Exact * 0.01f, "heat with a full list against the exact sum");
}

SIM_TEST("heat with a full mark list never sags: months of the same smell only climb, then hold, close to the exact sum")
{
	FData Data = Demo();
	const float FadeDays = 60.f;
	Data.Events[static_cast<int>(EHeatEvent::SmellLeak)].FadeDays = FadeDays;
	FHeat Heat = NewHeat(Data, 1);
	FHourConditions Smelly;
	Smelly.SmellInHallway = 5.f;
	const double PerHour = static_cast<double>(Data.Events[static_cast<int>(EHeatEvent::SmellLeak)].HeatAdded) * 5.0;
	const int FadeHours = static_cast<int>(FadeDays) * HoursPerDay;
	double Exact = 0.0;
	double Before = 0.0;
	double WorstError = 0.0;
	double WorstDrop = 0.0;
	for (int Hour = 1; Hour <= 200 * HoursPerDay; ++Hour)
	{
		AdvanceGameHour(Heat, Data, Smelly);
		// The mark from Hour hours ago is this much weaker by now, until it's gone.
		Exact += Hour < FadeHours ? PerHour * (1.0 - static_cast<double>(Hour) / FadeHours) : 0.0;
		const double Now = static_cast<double>(HeatNow(Heat, Data));
		WorstError = std::max(WorstError, std::abs(Now - Exact) / Exact);
		WorstDrop = std::max(WorstDrop, (Before - Now) / Exact);
		Before = Now;
	}
	EXPECT_TRUE(Heat.MarkCount <= MaxMarks && Heat.MarkCount > MaxMarks / 4, "the list filled up and stayed in use");
	EXPECT_TRUE(WorstError < 0.01, "never further from the exact sum than 1%: " + std::to_string(100.0 * WorstError) + "%");
	EXPECT_TRUE(WorstDrop < 0.001, "and never drops while the smell stays the same: " + std::to_string(100.0 * WorstDrop) + "% in an hour");
}

SIM_TEST("an hour's report says every change of level once, also one from a sale or a knock between two hours")
{
	const FData& Data = Demo();
	const auto GiveUpTo = [&Data](FHeat& Heat, float Amount)
	{
		RecordEvent(Heat, Data, EHeatEvent::CustomerInTrouble, (Amount - HeatNow(Heat, Data)) / Added(EHeatEvent::CustomerInTrouble));
	};
	const float Line = Data.Levels[1].MinHeat;
	FHeat Heat = NewHeat(Data, 7);
	FHourReport Report = AdvanceGameHour(Heat, Data, {});
	EXPECT_TRUE(Report.PreviousLevel == 0 && Report.Level == 0, "a new run starts with no change");

	GiveUpTo(Heat, Line + 5.f);
	Report = AdvanceGameHour(Heat, Data, {});
	EXPECT_TRUE(Report.PreviousLevel == 0 && Report.Level == 1, "raised between the hours: from " + std::to_string(Report.PreviousLevel) + " to " + std::to_string(Report.Level));
	Report = AdvanceGameHour(Heat, Data, {});
	EXPECT_TRUE(Report.PreviousLevel == 1 && Report.Level == 1, "and said only once");

	while (HeatNow(Heat, Data) >= Line - 1.f)
	{
		ResolveKnock(Heat, Data, true, false);
	}
	Report = AdvanceGameHour(Heat, Data, {});
	EXPECT_TRUE(Report.PreviousLevel == 1 && Report.Level == 0, "lowered by a clean door: from " + std::to_string(Report.PreviousLevel) + " to " + std::to_string(Report.Level));

	GiveUpTo(Heat, Line + 1.f);
	ResolveKnock(Heat, Data, true, false);
	Report = AdvanceGameHour(Heat, Data, {});
	EXPECT_TRUE(Report.PreviousLevel == 0 && Report.Level == 0, "up and down again within the hour is no change");
}

SIM_TEST("the highest level of the run is one the game really showed: an hour's smell that fades within the hour doesn't count, a sale does")
{
	const FData& Data = Demo();
	const float Line = Data.Levels[1].MinHeat;
	const auto JustUnder = [&Data, Line](float Under)
	{
		FHeat Heat = NewHeat(Data, 3);
		RecordEvent(Heat, Data, EHeatEvent::CustomerInTrouble, (Line - Under) / Added(EHeatEvent::CustomerInTrouble));
		return Heat;
	};
	FHeat Heat = JustUnder(0.05f);
	FHourConditions Smelly;
	Smelly.SmellInHallway = 1.f; // 0.08, over the line for a moment, until the hour's fading takes more
	const FHourReport Report = AdvanceGameHour(Heat, Data, Smelly);
	EXPECT_TRUE(Report.Level == 0 && Heat.HighestLevel == 0, "the report never said Noticed, and the record is " + std::to_string(Heat.HighestLevel));

	FHeat Sold = JustUnder(0.05f);
	RecordSale(Sold, Data, false);
	EXPECT_TRUE(LevelFor(HeatNow(Sold, Data), Data) == 1 && Sold.HighestLevel == 1, "a sale over the line shows at once");
	while (HeatNow(Sold, Data) >= Line)
	{
		ResolveKnock(Sold, Data, true, false);
	}
	AdvanceGameHour(Sold, Data, {});
	EXPECT_TRUE(Sold.HighestLevel == 1, "and stays on the record after a clean door");
}

SIM_TEST("100 in-game days of heat, with smell, visitors and rolls every day, run in well under a second")
{
	const FData& Data = Demo();
	const auto Start = std::chrono::steady_clock::now();
	FHeat Heat = NewHeat(Data, 99);
	FHourConditions Smelly;
	Smelly.SmellInHallway = 3.f;
	Smelly.NoiseDb = 45.f;
	for (int Day = 0; Day < 100; ++Day)
	{
		RecordVisitor(Heat, Data, Day % 7 == 0);
		RecordSale(Heat, Data, false);
		RunHours(Heat, Data, HoursPerDay, Smelly);
	}
	const double Seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - Start).count();
	std::printf("    100 days of heat in %.1f ms\n", Seconds * 1000.0);
	EXPECT_SECONDS(Seconds, 0.5, "seconds for 100 in-game days");
	EXPECT_TRUE(std::isfinite(HeatNow(Heat, Data)), "heat after 100 days");
}

SIM_TEST("heat started part way through a run is on the run's own day and hour")
{
	const FData& Data = Demo();
	struct FStart
	{
		const char* When;
		std::int64_t Now;
		std::int64_t Minute; // the whole hour it starts in
		int Day;             // the day of the last wake-up
	};
	const FStart Starts[] = {
		{ "day 5 in the afternoon", ClockAt(5, 14, 37), ClockAt(5, 14), 5 },
		{ "day 5 at 23:00", ClockAt(5, 23), ClockAt(5, 23), 5 },
		{ "day 5 at 03:00, still the day woken on as 4", ClockAt(5, 3), ClockAt(5, 3), 4 },
		{ "day 5 a minute before the wake-up hour", ClockAt(5, 6, 59), ClockAt(5, 6), 4 },
		{ "day 5 at the wake-up hour", ClockAt(5, 7), ClockAt(5, 7), 5 },
		{ "day 5,000 at noon", ClockAt(5'000, 12), ClockAt(5'000, 12), 5'000 },
	};
	for (const FStart& Start : Starts)
	{
		const FHeat Heat = NewHeat(Data, 3, Start.Now);
		const std::string When = Start.When;
		EXPECT_TRUE(Heat.Minute == Start.Minute, When + ": the clock starts at the whole hour, not at " + std::to_string(Heat.Minute));
		EXPECT_TRUE(Heat.Today.Day == Start.Day, When + ": the day is " + std::to_string(Heat.Today.Day));
		EXPECT_TRUE(HeatNow(Heat, Data) == 0.f && Heat.Today.StartHeat == 0.f && Heat.MarkCount == 0, When + ": no heat yet");
		EXPECT_TRUE(Heat.HighestLevel == LevelNamed("Calm"), When + ": the highest level is Calm");
	}
}

SIM_TEST("in heat started part way through a run, a late visit counts as a night visit")
{
	const FData& Data = Demo();
	for (const std::int64_t Now : { ClockAt(5, 23), ClockAt(5, 3) })
	{
		FHeat Heat = NewHeat(Data, 3, Now);
		EXPECT_NEAR(RecordVisitor(Heat, Data, false), Added(EHeatEvent::VisitorAtNight), 0.001f, "heat from a visit at night");
	}
	FHeat Afternoon = NewHeat(Data, 3, ClockAt(5, 14, 30));
	EXPECT_NEAR(RecordVisitor(Afternoon, Data, false), 0.f, 0.001f, "heat from a visit in the afternoon");
}

SIM_TEST("after heat starts part way through a run, each morning comes at the wake-up hour, once")
{
	const FData& Data = Demo();
	struct FStart
	{
		std::int64_t Now;
		int FirstMorning; // the day of the next wake-up
	};
	for (const FStart& Start : { FStart{ ClockAt(5, 14, 37), 6 }, FStart{ ClockAt(5, 23), 6 }, FStart{ ClockAt(5, 3), 5 }, FStart{ ClockAt(5, 7), 6 } })
	{
		FHeat Heat = NewHeat(Data, 3, Start.Now);
		std::vector<std::int64_t> Mornings;
		while (Heat.Minute < ClockAt(Start.FirstMorning + 1, 12))
		{
			if (AdvanceGameHour(Heat, Data, {}).bNewDay)
			{
				Mornings.push_back(Heat.Minute);
				EXPECT_TRUE(Heat.Today.Day == DayOf(Heat.Minute), "the morning's day number is the clock's");
			}
		}
		const std::vector<std::int64_t> Expected = { ClockAt(Start.FirstMorning, 7), ClockAt(Start.FirstMorning + 1, 7) };
		EXPECT_TRUE(Mornings == Expected, "started at minute " + std::to_string(Start.Now) + ": " + std::to_string(Mornings.size())
			+ " mornings, the first at minute " + std::to_string(Mornings.empty() ? 0 : Mornings.front()));
	}
}

SIM_TEST("an inspection announced in heat started part way through a run is dated in the future")
{
	const FData& Data = Demo();
	const int Delay = Data.Responses.InspectionDelayDays;

	FHeat Ordered = NewHeat(Data, 3, ClockAt(5, 14));
	EXPECT_TRUE(OrderInspection(Ordered, Data), "a rival's word sends the inspector");
	EXPECT_TRUE(InspectionDay(Ordered) == 5 + Delay, "ordered on day 5 for day " + std::to_string(InspectionDay(Ordered)));
	EXPECT_TRUE(Ordered.InspectionAtMinute > Ordered.Minute && !InspectionDue(Ordered), "and it isn't due yet");

	// Heat enough for people to talk: the notice goes up the next morning.
	FHeat Noticed = NewHeat(Data, 3, ClockAt(5, 14));
	RecordEvent(Noticed, Data, EHeatEvent::UndercoverSale, (MinHeatOf("Talked") + 10.f) / Added(EHeatEvent::UndercoverSale));
	RunUntilHour(Noticed, Data, Data.Rules.WakeUpHour);
	EXPECT_TRUE(InspectionDay(Noticed) == 6 + Delay, "noticed on day 6 for day " + std::to_string(InspectionDay(Noticed)));
	EXPECT_TRUE(Noticed.InspectionAtMinute > Noticed.Minute && !InspectionDue(Noticed), "and it isn't due yet");
}

SIM_TEST("heat asked to start before the first morning, below zero or absurdly late still starts somewhere sensible")
{
	const FData& Data = Demo();
	const std::int64_t FirstMorning = ClockAt(1, Data.Rules.WakeUpHour);
	for (const std::int64_t Now : { std::numeric_limits<std::int64_t>::min(), std::int64_t{ -1 }, std::int64_t{ 0 }, FirstMorning - 1 })
	{
		const FHeat Heat = NewHeat(Data, 3, Now);
		EXPECT_TRUE(Heat.Minute == FirstMorning && Heat.Today.Day == 1, "asked for minute " + std::to_string(Now) + ", started at minute "
			+ std::to_string(Heat.Minute) + " on day " + std::to_string(Heat.Today.Day));
	}
	FHeat Late = NewHeat(Data, 3, std::numeric_limits<std::int64_t>::max());
	EXPECT_TRUE(Late.Minute > 0 && Late.Minute % MinutesPerHour == 0, "a whole hour: " + std::to_string(Late.Minute));
	EXPECT_TRUE(DayOf(Late.Minute) > 0 && Late.Today.Day > 0, "a day that fits: " + std::to_string(Late.Today.Day));
	RunHours(Late, Data, HoursPerDay);
	EXPECT_TRUE(Late.Today.Day == DayOf(Late.Minute - FirstMorning), "and the days go on from there");
}
