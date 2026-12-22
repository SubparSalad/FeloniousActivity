// Automated tests for the crew. They read the real data tables in Data/Crew, so
// they also check that the tuned numbers play the way docs/crew.md wants: every
// hire pays for itself and adds a person who knows, people who are paid and
// looked after stay and keep quiet, people who aren't don't, and one crew member
// talking is never enough for police on its own.
// Run them with: bash Tools/test-sim.sh

#include "CaseData.h"
#include "CrewData.h"
#include "EconomyData.h"
#include "HeatData.h"
#include "TestFramework.h"

#include "Case/CaseModel.h"
#include "Crew/CrewModel.h"
#include "Economy/EconomyModel.h"
#include "Heat/HeatModel.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <limits>
#include <regex>
#include <sstream>
#include <string>
#include <type_traits>
#include <vector>

using namespace CrewSim;

// Saves copy the crew as it is, so it must stay plain data.
static_assert(std::is_trivially_copyable_v<FCrew>, "FCrew must stay plain data so saves can copy it");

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

	const SimTest::FCrewDataLoad& Update2Load()
	{
		static const SimTest::FCrewDataLoad Loaded = SimTest::LoadCrewData(Root() + "/Data", "Update2");
		return Loaded;
	}

	const FData& Update2()
	{
		return Update2Load().Data;
	}

	const SimTest::FCaseDataLoad& CaseLoad(const char* Release)
	{
		static const SimTest::FCaseDataLoad Second = SimTest::LoadCaseData(Root() + "/Data", "Stage2");
		static const SimTest::FCaseDataLoad Third = SimTest::LoadCaseData(Root() + "/Data", "Stage3");
		static const SimTest::FCaseDataLoad Crewed = SimTest::LoadCaseData(Root() + "/Data", "Update2");
		return std::string(Release) == "Stage2" ? Second : (std::string(Release) == "Stage3" ? Third : Crewed);
	}

	constexpr std::uint32_t GrowHouse = 7;
	constexpr std::uint32_t CornerBlock = 40;
	constexpr std::uint8_t InPerson = 1; // the solo player did the hiring

	// Midnight at the start of a day, or an hour of it.
	FMinute At(int Day, int Hour = 0)
	{
		return static_cast<FMinute>(Day - 1) * MinutesPerDay + static_cast<FMinute>(Hour) * MinutesPerHour;
	}

	// The real numbers with the dice taken out: everyone turns up, nothing goes
	// wrong, nobody takes anything and nobody talks. Tests turn one thing back on.
	FData Calm()
	{
		FData Data = Update2();
		FRules& Rules = Data.Rules;
		Rules.NoShowMaxChance = 0.f;
		Rules.SkimChancePerShift = 0.f;
		Rules.QuitChancePerDay = 0.f;
		Rules.ScaredQuitChancePerDay = 0.f;
		Rules.TalkChancePerDay = 0.f;
		Rules.FlipChancePerDay = 0.f;
		Rules.DroppedChancePerDay = 0.f;
		for (FRoleRow& Role : Data.Roles)
		{
			Role.MistakeChance = 0.f;
			Role.StopChance = 0.f;
		}
		return Data;
	}

	struct FRun
	{
		FEvents Events;
		FSignals Signals;

		int Count(EEvent Type, int Worker = 0) const
		{
			return static_cast<int>(std::count_if(Events.begin(), Events.end(), [Type, Worker](const FEvent& Event)
			{
				return Event.Type == Type && (Worker == 0 || Event.Worker == Worker);
			}));
		}

		int Sent(ESignal Type) const
		{
			return static_cast<int>(std::count_if(Signals.begin(), Signals.end(), [Type](const FSignal& Signal) { return Signal.Signal == Type; }));
		}
	};

	// Hires one person by row name on a clean crew. Fails the test if it can't.
	int HireOne(FCrew& Crew, const FData& Data, const char* Row, std::uint8_t Players = InPerson, std::uint32_t Post = GrowHouse)
	{
		int Worker = 0;
		const EResult Result = Hire(Crew, Data, Update2Load().HireRow(Row), Players, Post, Worker);
		EXPECT_TRUE(Result == EResult::Done, std::string("hiring ") + Row + " works");
		return Worker;
	}

	FWorker& Edit(FCrew& Crew, int Id)
	{
		for (FWorker& Worker : Crew.Workers)
		{
			if (Worker.Id == Id)
			{
				return Worker;
			}
		}
		static FWorker Nobody;
		EXPECT_TRUE(false, "worker " + std::to_string(Id) + " is on the crew");
		return Nobody;
	}

	// Runs to a minute, paying everyone in full every hour a payday is due.
	void RunPaying(FCrew& Crew, const FData& Data, FMinute Until, FRun& Run, EPay How = EPay::Cash, FCents* OutPaid = nullptr)
	{
		while (Crew.Minute < Until)
		{
			AdvanceTo(Crew, Data, Crew.Minute + MinutesPerHour, Run.Events, Run.Signals);
			for (const FWorker& Worker : Crew.Workers)
			{
				if (Worker.Status != EStatus::None && Worker.Due > 0)
				{
					FCents Paid = 0;
					FCents Tax = 0;
					Pay(Crew, Data, Worker.Id, Worker.Due, How, Paid, Tax);
					if (OutPaid != nullptr)
					{
						*OutPaid += Paid + Tax;
					}
				}
			}
		}
	}

	std::string Describe(const FRun& Run)
	{
		std::string Text;
		for (const FEvent& Event : Run.Events)
		{
			char Line[200];
			std::snprintf(Line, sizeof Line, "%d@%lld w%d r%d p%u %.6g %.6g %lld m%d h%d %.3g l%d e%d;", static_cast<int>(Event.Type),
				static_cast<long long>(Event.Minute), Event.Worker, static_cast<int>(Event.Role), Event.Post, static_cast<double>(Event.Amount),
				static_cast<double>(Event.Lost), static_cast<long long>(Event.Cents), Event.Mistake, Event.HeatEvent,
				static_cast<double>(Event.HeatTimes), static_cast<int>(Event.Reason), Event.bEarly ? 1 : 0);
			Text += Line;
		}
		for (const FSignal& Signal : Run.Signals)
		{
			char Line[160];
			std::snprintf(Line, sizeof Line, "S%d@%lld w%d p%u %.6g %.6g met%d;", static_cast<int>(Signal.Signal), static_cast<long long>(Signal.Minute),
				Signal.Worker, Signal.Post, static_cast<double>(Signal.Size), static_cast<double>(Signal.Grams), static_cast<int>(Signal.Met));
			Text += Line;
		}
		return Text;
	}

	std::string Describe(const FCrew& Crew)
	{
		std::string Text = std::to_string(Crew.Minute) + ":" + std::to_string(Crew.NextId) + ":" + std::to_string(Crew.HiredOnce) + "|";
		for (const FWorker& Worker : Crew.Workers)
		{
			if (Worker.Status == EStatus::None)
			{
				continue;
			}
			char Line[400];
			std::snprintf(Line, sizeof Line, "#%d s%d r%d %llu loy%.6g xp%.6g knows%.6g due%lld earned%lld late%d hand%.6g short%.6g skim%.6g wage%lld ask%lld inf%d;",
				Worker.Id, static_cast<int>(Worker.Status), static_cast<int>(Worker.Role), static_cast<unsigned long long>(Worker.RandomState),
				static_cast<double>(Worker.Loyalty), static_cast<double>(Worker.Xp), static_cast<double>(Worker.Knows),
				static_cast<long long>(Worker.Due), static_cast<long long>(Worker.Earned), Worker.DaysLate, static_cast<double>(Worker.Handled),
				static_cast<double>(Worker.Short), static_cast<double>(Worker.Skimmed), static_cast<long long>(Worker.Wage),
				static_cast<long long>(Worker.Asking), Worker.bInformant ? 1 : 0);
			Text += Line;
		}
		return Text;
	}
}

// ---------------------------------------------------------------------------
// The data tables

SIM_TEST("the crew data tables load: every role, loyalty event, hire, mistake and heat event in them is one the crew model knows")
{
	for (const std::string& Problem : Update2Load().Problems)
	{
		EXPECT_TRUE(false, "Update2: " + Problem);
	}
	EXPECT_TRUE(Update2().Rules.bEnabled, "the Update2 row switches the crew on");
	for (int Role = 0; Role < RoleCount; ++Role)
	{
		EXPECT_TRUE(Update2().Roles[Role].bActive, std::string("Update 2 uses the role ") + RoleNames[Role]);
	}
	for (const char* Name : { "Kai", "Lenny", "Doreen", "Wren", "Tobes", "Sal", "Mitch", "StreetHand", "TrimHand", "GardenHand", "CounterClerk" })
	{
		EXPECT_TRUE(Update2Load().HireRow(Name) >= 0, std::string("DT_CrewHires has ") + Name);
	}
}

SIM_TEST("the data check (Tools/check-data.py) knows the same crew roles, loyalty events and signals as the crew model")
{
	const std::string Checker = ReadText(Root() + "/Tools/check-data.py");
	const auto Same = [&Checker](const std::string& List, const char* const* Names, int Count)
	{
		const size_t Start = Checker.find("\n" + List + " = [");
		EXPECT_TRUE(Start != std::string::npos, "check-data.py has the list " + List);
		if (Start == std::string::npos)
		{
			return;
		}
		const std::string Body = Checker.substr(Start, Checker.find(']', Start) - Start);
		const std::regex Quoted("\"([A-Za-z0-9]+)\"");
		int At = 0;
		for (auto Match = std::sregex_iterator(Body.begin(), Body.end(), Quoted); Match != std::sregex_iterator(); ++Match, ++At)
		{
			EXPECT_TRUE(At < Count && (*Match)[1] == Names[At], List + ": " + (*Match)[1].str() + " is where the crew model has it");
		}
		EXPECT_TRUE(At == Count, List + " has " + std::to_string(At) + " names, the crew model " + std::to_string(Count));
	};
	Same("CREW_ROLES", RoleNames, RoleCount);
	Same("CREW_LOYALTY", LoyaltyNames, LoyaltyCount);
	Same("CASE_CREW_SIGNALS", SignalNames, SignalCount);
	EXPECT_TRUE(Checker.find("\nMAX_HIRES = " + std::to_string(MaxHires) + "\n") != std::string::npos, "MAX_HIRES matches the crew model");
	EXPECT_TRUE(Checker.find("\nMAX_MISTAKES = " + std::to_string(MaxMistakes) + "\n") != std::string::npos, "MAX_MISTAKES matches the crew model");
	for (int Signal = 0; Signal < SignalCount; ++Signal)
	{
		EXPECT_TRUE(CaseSim::FindCrewSignal(SignalNames[Signal]) == Signal, std::string("the case file knows the crew signal ") + SignalNames[Signal]);
	}
	EXPECT_TRUE(CaseSim::FindCrewSignal("NotASignal") == -1 && CaseSim::FindCrewSignal(nullptr) == -1, "an unknown name finds nothing");
}

SIM_TEST("broken crew data is refused in plain words: a minor, a promotion hired off the street, wages of nothing and a rate that isn't a number")
{
	const auto Problems = [](const FData& Data) { return ValidateData(Data, [](const char*, const char*) {}); };
	EXPECT_TRUE(Problems(Update2()) == 0, "the real tables pass");
	FData Minor = Update2();
	Minor.Hires[0].Age = 17;
	EXPECT_TRUE(Problems(Minor) == 1, "nobody under 18 works for the player (content rule 5)");
	FCrew Crew = NewCrew(Minor, 1, 0);
	int Worker = 0;
	EXPECT_TRUE(Hire(Crew, Minor, 0, InPerson, GrowHouse, Worker) == EResult::NoSuchHire && Worker == 0, "and the model won't hire them either");
	FData Boss = Update2();
	Boss.Hires[0].Role = ERole::Manager;
	EXPECT_TRUE(Problems(Boss) == 1, "a manager is a promotion");
	FData Free = Update2();
	Free.Roles[0].WagePerShift = 0;
	EXPECT_TRUE(Problems(Free) == 1, "nobody works for nothing");
	FData Broken = Update2();
	Broken.Rules.FlipChancePerDay = std::numeric_limits<float>::quiet_NaN();
	EXPECT_TRUE(Problems(Broken) == 1, "not a number");
}

// ---------------------------------------------------------------------------
// Switched off before Update 2

SIM_TEST("there is no crew in either one-room demo preset: their CrewRules is None, so the crew loads switched off")
{
	for (const char* Preset : { "VersionOne", "FullDemo" })
	{
		const SimTest::FCrewDataLoad Demo = SimTest::LoadCrewDataForPreset(Root() + "/Data", Preset);
		EXPECT_TRUE(Demo.RulesRow == "None", std::string(Preset) + "'s CrewRules is None, not " + Demo.RulesRow);
		EXPECT_TRUE(Demo.Problems.empty() && !Demo.Data.Rules.bEnabled, std::string(Preset) + " loads with the crew off");
	}
	const std::string Rules = ReadText(Root() + "/Plugins/FeloniousSim/Source/FeloniousSim/Public/Core/GameRulesRow.h");
	EXPECT_TRUE(Rules.find("FName CrewRules;") != std::string::npos, "the Unreal game rules row has the CrewRules switch");
}

SIM_TEST("switched off, every crew call says so and changes nothing, even with the tables loaded")
{
	FData Tables = Update2();
	Tables.Rules.bEnabled = false;
	for (const FData& Data : { FData{}, Tables })
	{
		FCrew Crew = NewCrew(Data, 99, At(3));
		FRun Run;
		int Worker = 5;
		bool bFlag = true;
		FCents Paid = 1;
		FCents Tax = 1;
		EXPECT_TRUE(Hire(Crew, Data, 0, InPerson, GrowHouse, Worker) == EResult::Off && Worker == 0, "no hiring");
		EXPECT_TRUE(Fire(Crew, Data, 1, 0, Run.Events) == EResult::Off && Promote(Crew, Data, 1) == EResult::Off, "no firing, no promotions");
		EXPECT_TRUE(SetWage(Crew, Data, 1, 100) == EResult::Off && SetSchedule(Crew, Data, 1, 9, 1) == EResult::Off
			&& SetPost(Crew, Data, 1, 2) == EResult::Off && SetWork(Crew, Data, 1, 5.f) == EResult::Off
			&& SetQuietWorkers(Crew, Data, 2, 5) == EResult::Off, "no orders");
		EXPECT_TRUE(Meet(Crew, Data, 1, 0) == EResult::Off && Teach(Crew, Data, 1, 10.f) == EResult::Off && HelpOut(Crew, Data, 1) == EResult::Off,
			"no meeting, teaching or helping");
		EXPECT_TRUE(Pay(Crew, Data, 1, 100, EPay::Cash, Paid, Tax) == EResult::Off && Paid == 0 && Tax == 0, "no pay");
		EXPECT_TRUE(CountStock(Crew, Data, 1).Result == EResult::Off && Confront(Crew, Data, 1, bFlag) == EResult::Off && !bFlag, "no counting or accusing");
		EXPECT_TRUE(ArrestWorker(Crew, Data, 1, 3, 1.f, Run.Events, Run.Signals) == EResult::Off
			&& RaidPost(Crew, Data, GrowHouse, Run.Events, Run.Signals) == 0 && PostBail(Crew, Data, 1, Run.Events) == EResult::Off
			&& PayLawyer(Crew, Data, 1) == EResult::Off, "nobody to arrest or bail");
		EXPECT_TRUE(OfferFromRival(Crew, Data, 1, 100, bFlag, Run.Events) == EResult::Off && !bFlag, "nobody to poach");
		EXPECT_TRUE(BossCaught(Crew, Data, 0.f, Run.Events) == 0, "nobody to lose");
		AdvanceTo(Crew, Data, At(60), Run.Events, Run.Signals);
		EXPECT_TRUE(Run.Events.empty() && Run.Signals.empty(), "sixty days pass and nothing happens");
		EXPECT_TRUE(Describe(Crew) == Describe(FCrew{}), "the crew is still empty: " + Describe(Crew));
		EXPECT_TRUE(!StateBureauInterested(Crew, Data) && WeeklyWages(Crew) == 0 && TurfPresence(Crew, Data, GrowHouse) == 0.f, "no crew, no footprint");
	}
}

namespace
{
	// Two weeks of the one-room demo, as text: every order, sale and rent day, and
	// all its heat, hour by hour. With a crew's data, everything a crew could do is
	// tried every day too, wired up the way Update 2 will wire it: its heat goes to
	// the same heat model, and its signals to the same case file.
	struct FDemoRun
	{
		std::string Text;
		int CrewEvents = 0;
		int CrewSignals = 0;
		int CaseItems = 0;
		int Hired = 0;
	};

	FDemoRun PlayDemo(const EconomySim::FSetup& Selling, const HeatSim::FData& Heat, const CaseSim::FData& CaseData, const FData* CrewData)
	{
		namespace Econ = EconomySim;
		FDemoRun Run;
		Econ::FEvents Texts;
		Econ::FEconomy Economy = Econ::NewEconomy(Selling, Selling.Rules.WakeUpHour * Econ::MinutesPerHour, 7, Texts);
		HeatSim::FHeat Room = HeatSim::NewHeat(Heat, 21);
		const CaseSim::FLink Player{ CaseSim::ELinkKind::Person, 1 };
		const CaseSim::FLink Home{ CaseSim::ELinkKind::Place, GrowHouse };
		CaseSim::FCase Case = CaseSim::NewCase(CaseData, 5, Player, Home, Economy.Minute);
		FCrew Crew = CrewData != nullptr ? NewCrew(*CrewData, 3, Economy.Minute) : FCrew{};
		const auto Note = [&Run](const std::string& Text) { Run.Text += Text + ";"; };

		const Econ::FMinute End = Econ::StartOfDay(15) + Selling.Rules.WakeUpHour * Econ::MinutesPerHour;
		while (Economy.Minute < End)
		{
			Econ::FEvents Events;
			Econ::AdvanceTo(Economy, Selling, Economy.Minute + Econ::MinutesPerHour, Events);
			// A player who takes every order and hands over the right bag.
			for (size_t Index = 0; Index < Events.size(); ++Index)
			{
				const Econ::FEvent Event = Events[Index];
				Note(std::to_string(static_cast<int>(Event.Type)) + "@" + std::to_string(Event.Minute) + "=" + std::to_string(Event.Amount));
				Econ::FEvents More;
				if (Event.Type == Econ::EEventType::OrderTexted)
				{
					Econ::AnswerOrder(Economy, Selling, Event.OrderId, true, More);
				}
				else if (Event.Type == Econ::EEventType::VisitorArrived)
				{
					HeatSim::RecordVisitor(Room, Heat, false);
					const Econ::FOrder* Order = Econ::FindOrder(Economy, Event.OrderId);
					if (Order != nullptr)
					{
						Econ::FBag Bag;
						Bag.Grams = Selling.PackageSizes[static_cast<size_t>(Order->Package)].Grams;
						if (Econ::OfferBag(Economy, Selling, Event.OrderId, Bag, More) == Econ::EOfferResult::Haggling)
						{
							Econ::AnswerHaggle(Economy, Selling, Event.OrderId, Econ::EHaggleAnswer::MeetInMiddle, More);
						}
						HeatSim::RecordSale(Room, Heat, false);
					}
				}
				Events.insert(Events.end(), More.begin(), More.end());
			}
			if (CrewData != nullptr)
			{
				FEvents Did;
				FSignals Said;
				if (HeatSim::HourOfDay(Economy.Minute) == 9)
				{
					for (int Row = 0; Row < std::max(CrewData->HireCount, 1); ++Row)
					{
						int Worker = 0;
						Run.Hired += Hire(Crew, *CrewData, Row, InPerson, GrowHouse, Worker) == EResult::Done ? 1 : 0;
					}
				}
				Crew.PolicePressure = 1.f;
				AdvanceTo(Crew, *CrewData, Economy.Minute, Did, Said);
				if (HeatSim::HourOfDay(Economy.Minute) == 14)
				{
					RaidPost(Crew, *CrewData, GrowHouse, Did, Said);
				}
				ApplyHeat(Room, Heat, Did, GrowHouse);
				Run.CaseItems += CaseSim::RecordCrewSignals(Case, CaseData, Said.data(), static_cast<int>(Said.size()), 0);
				Run.CrewEvents += static_cast<int>(Did.size());
				Run.CrewSignals += static_cast<int>(Said.size());
			}
			HeatSim::FHourConditions Smelly; // a grow that leaks a little, so there is heat to compare
			Smelly.SmellInHallway = 2.5f;
			const HeatSim::FHourReport Hour = HeatSim::AdvanceGameHour(Room, Heat, Smelly);
			CaseSim::SyncHeat(Case, CaseData, Room.LifetimeAdded, Home);
			const CaseSim::FHourReport Police = CaseSim::AdvanceGameHour(Case, CaseData);
			char Line[160];
			std::snprintf(Line, sizeof Line, "heat %.9g level %d case %.9g items %d", static_cast<double>(Hour.Heat), Hour.Level,
				static_cast<double>(Police.Strength), Case.ItemCount);
			Note(Line);
		}
		Note("cash " + std::to_string(Economy.Cash));
		return Run;
	}
}

SIM_TEST("the one-room demo plays exactly the same with the crew wired in: every order, sale, rent day and point of heat, for both presets")
{
	const SimTest::FEconomyData Selling = SimTest::LoadEconomyData(Root() + "/Data", "VersionOne");
	for (const char* Preset : { "VersionOne", "FullDemo" })
	{
		const std::string Name = Preset;
		const SimTest::FHeatDataLoad Heat = SimTest::LoadHeatData(Root() + "/Data", Preset);
		const SimTest::FCaseDataLoad CaseData = SimTest::LoadCaseDataForPreset(Root() + "/Data", Preset);
		const SimTest::FCrewDataLoad Demo = SimTest::LoadCrewDataForPreset(Root() + "/Data", Preset);
		EXPECT_TRUE(Selling.Problems.empty() && Demo.Problems.empty() && CaseData.Problems.empty(), Name + ": the demo's tables load cleanly");
		const FDemoRun Plain = PlayDemo(Selling.Setup, Heat.Data, CaseData.Data, nullptr);
		const FDemoRun Wired = PlayDemo(Selling.Setup, Heat.Data, CaseData.Data, &Demo.Data);
		EXPECT_TRUE(Plain.Text.size() > 10000, Name + ": the scripted fortnight sells something and makes heat");
		EXPECT_TRUE(Wired.Text == Plain.Text, Name + ": every order, sale, rent day and point of heat is the same");
		EXPECT_TRUE(Wired.Hired == 0 && Wired.CrewEvents == 0 && Wired.CrewSignals == 0 && Wired.CaseItems == 0, Name + ": no crew did anything");
	}
	// The comparison can fail: with Update 2's crew the same wiring changes the heat and the case.
	const SimTest::FHeatDataLoad Heat = SimTest::LoadHeatData(Root() + "/Data", "FullDemo");
	const CaseSim::FData& Police = CaseLoad("Update2").Data;
	const FDemoRun Without = PlayDemo(Selling.Setup, Heat.Data, Police, nullptr);
	const FDemoRun With = PlayDemo(Selling.Setup, Heat.Data, Police, &Update2());
	EXPECT_TRUE(With.Hired > 0 && With.CrewEvents > 0 && With.CrewSignals > 0 && With.CaseItems > 0, "in Update 2 the same wiring does something");
	EXPECT_TRUE(With.Text != Without.Text, "and it shows in the heat and the case");
}

SIM_TEST("the stage 2 and stage 3 case files play the same with a busy crew's signals handed to them: crew evidence waits for Update 2")
{
	const SimTest::FEconomyData Selling = SimTest::LoadEconomyData(Root() + "/Data", "VersionOne");
	const SimTest::FHeatDataLoad Heat = SimTest::LoadHeatData(Root() + "/Data", "FullDemo");
	FSignals Busy;
	for (int Index = 0; Index < SignalCount * 5; ++Index)
	{
		FSignal Signal;
		Signal.Signal = static_cast<ESignal>(Index % SignalCount);
		Signal.Worker = 1 + Index;
		Signal.Post = GrowHouse;
		Signal.Met = InPerson;
		Signal.bInside = true;
		Busy.push_back(Signal);
	}
	for (const char* Release : { "Stage2", "Stage3" })
	{
		const CaseSim::FData& Police = CaseLoad(Release).Data;
		EXPECT_TRUE(CaseLoad(Release).Problems.empty() && Police.Rules.bEnabled, std::string(Release) + " loads with the case file on");
		const CaseSim::FLink Player{ CaseSim::ELinkKind::Person, 1 };
		CaseSim::FCase Case = CaseSim::NewCase(Police, 5, Player, CaseSim::FLink{ CaseSim::ELinkKind::Place, GrowHouse }, 0);
		CaseSim::FCase Same = Case;
		EXPECT_TRUE(CaseSim::RecordCrewSignals(Case, Police, Busy.data(), static_cast<int>(Busy.size()), 0) == 0, std::string(Release) + ": no crew evidence");
		for (int Hour = 0; Hour < 20 * 24; ++Hour)
		{
			const CaseSim::FHourReport One = CaseSim::AdvanceGameHour(Case, Police);
			const CaseSim::FHourReport Two = CaseSim::AdvanceGameHour(Same, Police);
			EXPECT_TRUE(One.Strength == Two.Strength && Case.ItemCount == Same.ItemCount && Case.TiedCount == Same.TiedCount
				&& Case.RandomState == Same.RandomState, std::string(Release) + ": hour " + std::to_string(Hour) + " is the same");
		}
		// The stage's whole police case, heat and all, with the demo's own crew setting.
		const FDemoRun Plain = PlayDemo(Selling.Setup, Heat.Data, Police, nullptr);
		const FData Off = SimTest::LoadCrewDataForPreset(Root() + "/Data", "FullDemo").Data;
		EXPECT_TRUE(PlayDemo(Selling.Setup, Heat.Data, Police, &Off).Text == Plain.Text, std::string(Release) + ": the case plays the same with no crew");
	}
}

// ---------------------------------------------------------------------------
// Hiring, schedules and wages

SIM_TEST("hiring: people from the cast come once, strangers differ, the crew has a limit, and someone has to do the hiring in person")
{
	const FData& Data = Update2();
	FCrew Crew = NewCrew(Data, 11, At(1, 9));
	const int Kai = HireOne(Crew, Data, "Kai");
	int Worker = 0;
	EXPECT_TRUE(Hire(Crew, Data, Update2Load().HireRow("Kai"), InPerson, GrowHouse, Worker) == EResult::AlreadyHired, "there is only one Kai");
	EXPECT_TRUE(Hire(Crew, Data, -1, InPerson, GrowHouse, Worker) == EResult::NoSuchHire && Hire(Crew, Data, MaxHires + 5, InPerson, GrowHouse, Worker)
		== EResult::NoSuchHire, "a row that isn't there hires nobody");
	EXPECT_TRUE(Hire(Crew, Data, Update2Load().HireRow("TrimHand"), 0, GrowHouse, Worker) == EResult::NobodyToHire,
		"without a manager, somebody has to meet them");
	const int First = HireOne(Crew, Data, "TrimHand");
	const int Second = HireOne(Crew, Data, "TrimHand");
	const FWorker One = *FindWorker(Crew, First);
	const FWorker Two = *FindWorker(Crew, Second);
	EXPECT_TRUE(One.Loyalty != Two.Loyalty && One.Honesty != Two.Honesty, "two strangers from the same row aren't the same person");
	const FHireRow& Row = Data.Hires[Update2Load().HireRow("TrimHand")];
	EXPECT_NEAR(One.Honesty, Row.Honesty, static_cast<double>(Row.Spread) + 0.01, "but they stay within the row's spread");
	EXPECT_NEAR(FindWorker(Crew, Kai)->Loyalty, Data.Hires[Update2Load().HireRow("Kai")].Loyalty, 0.001, "Kai is always Kai");
	EXPECT_TRUE(SkillLevel(Data, One) == Row.SkillLevel, "they start at the row's skill level");
	EXPECT_TRUE(!StateBureauInterested(Crew, Data) == (CrewSize(Crew) < Data.Rules.StateBureauCrew), "the State Bureau counts heads");
	while (CrewSize(Crew) < Data.Rules.MaxCrew)
	{
		HireOne(Crew, Data, "StreetHand", InPerson, CornerBlock);
	}
	EXPECT_TRUE(StateBureauInterested(Crew, Data), "a full crew interests the State Bureau");
	EXPECT_TRUE(Hire(Crew, Data, Update2Load().HireRow("StreetHand"), InPerson, CornerBlock, Worker) == EResult::CrewFull, "and there is a limit");
	EXPECT_NEAR(TurfPresence(Crew, Data, CornerBlock), Data.Rules.MaxCrew - 3, 0.001, "every runner on a block is a point of presence there");
	EXPECT_TRUE(TurfPresence(Crew, Data, GrowHouse) == Data.Roles[static_cast<int>(ERole::Runner)].TurfPresence, "trimmers hold no block");
}

SIM_TEST("a week's work: five shifts, wages due on payday, and the pay in dollars is the role's wage for that skill and person")
{
	const FData Data = Calm();
	FCrew Crew = NewCrew(Data, 1, At(1, 7)); // Monday
	const int Trim = HireOne(Crew, Data, "TrimHand");
	const FRoleRow& Role = Data.Roles[static_cast<int>(ERole::Trimmer)];
	const FCents Wage = FindWorker(Crew, Trim)->Wage;
	EXPECT_NEAR(Wage, static_cast<double>(Role.WagePerShift) * 1.06, 100, "one level above the base wage, in whole dollars");
	EXPECT_TRUE(WeeklyWages(Crew) == 5 * Wage, "Monday to Friday");
	FRun Run;
	AdvanceTo(Crew, Data, At(5, 23), Run.Events, Run.Signals);
	EXPECT_TRUE(Run.Count(EEvent::ShiftDone, Trim) == 5, "five shifts by Friday night");
	EXPECT_TRUE(Run.Count(EEvent::Payday, Trim) == 1 && FindWorker(Crew, Trim)->Due == 5 * Wage, "a week's wages are due on Friday");
	float Grams = 0.f;
	for (const FEvent& Event : Run.Events)
	{
		if (Event.Type == EEvent::ShiftDone)
		{
			Grams += Event.Amount;
			EXPECT_TRUE(Event.Lost >= 0.f && Event.Lost <= Event.Amount * 2.001f * Role.NormalLossPercent / 100.f, "an honest shift loses a little at most");
		}
	}
	EXPECT_NEAR(Grams, 5.0 * static_cast<double>(Role.WorkPerShift) * 1.08, 170, "about 1.6 kilograms trimmed in a week");
	FCents Paid = 0;
	FCents Tax = 0;
	EXPECT_TRUE(Pay(Crew, Data, Trim, 1000000, EPay::Payroll, Paid, Tax) == EResult::Done && Paid == 5 * Wage, "they take what they're owed and no more");
	EXPECT_NEAR(Tax, static_cast<double>(Paid) * static_cast<double>(Data.Rules.PayrollTaxPercent) / 100.0, 1, "payroll tax comes on top");
	EXPECT_TRUE(Pay(Crew, Data, Trim, 100, EPay::Cash, Paid, Tax) == EResult::BadAmount && Paid == 0, "nothing owed, nothing paid");
	EXPECT_TRUE(Pay(Crew, Data, Trim + 50, 100, EPay::Cash, Paid, Tax) == EResult::NoSuchWorker, "nobody by that number");
	AdvanceTo(Crew, Data, At(7, 23), Run.Events, Run.Signals);
	EXPECT_TRUE(Run.Count(EEvent::ShiftDone, Trim) == 5, "nobody works the weekend unasked");
}

SIM_TEST("work is limited by what there is to do, a changed schedule starts with the next shift, and a night shift runs past midnight")
{
	const FData Data = Calm();
	FCrew Crew = NewCrew(Data, 1, At(1, 7));
	const int Trim = HireOne(Crew, Data, "TrimHand");
	EXPECT_TRUE(SetWork(Crew, Data, Trim, 100.f) == EResult::Done, "a hundred grams waiting");
	FRun Run;
	AdvanceTo(Crew, Data, At(2, 23), Run.Events, Run.Signals);
	float Grams = 0.f;
	for (const FEvent& Event : Run.Events)
	{
		Grams += Event.Type == EEvent::ShiftDone ? Event.Amount : 0.f;
	}
	EXPECT_NEAR(Grams, 100, 0.01, "two shifts trim what there was and stop");
	EXPECT_TRUE(FindWorker(Crew, Trim)->Earned == 2 * FindWorker(Crew, Trim)->Wage, "they're paid for turning up all the same");
	EXPECT_TRUE(SetSchedule(Crew, Data, Trim, 22, 0x7F) == EResult::Done, "nights, every day");
	EXPECT_TRUE(SetSchedule(Crew, Data, Trim, 24, 1) == EResult::BadAmount && SetSchedule(Crew, Data, Trim, 9, 0x80) == EResult::BadAmount, "no hour 24, no eighth day");
	AdvanceTo(Crew, Data, At(4, 2), Run.Events, Run.Signals);
	EXPECT_TRUE(OnShift(Crew, Data, *FindWorker(Crew, Trim)), "at 2 in the morning the night shift is on");
	Run = FRun{};
	AdvanceTo(Crew, Data, At(4, 7), Run.Events, Run.Signals);
	EXPECT_TRUE(Run.Count(EEvent::ShiftDone, Trim) == 1 && Run.Events.front().Minute == At(4, 6), "and ends at 6");
	EXPECT_TRUE(!OnShift(Crew, Data, *FindWorker(Crew, Trim)), "then they go home");
	EXPECT_TRUE(std::any_of(Run.Events.begin(), Run.Events.end(), [](const FEvent& Event)
		{ return Event.HeatEvent == static_cast<int>(HeatSim::EHeatEvent::VisitorAtNight); }), "someone coming and going at night is noticed");
}

SIM_TEST("skill: practice raises a level about when the skill curve says, a better worker does more, slips less and asks for more, and teaching is quicker")
{
	FData Data = Calm();
	Data.Roles[static_cast<int>(ERole::Trimmer)].MistakeChance = 0.f;
	FCrew Crew = NewCrew(Data, 1, At(1, 7));
	const int Trim = HireOne(Crew, Data, "TrimHand");
	const FCents StartWage = AskedWage(Data, *FindWorker(Crew, Trim));
	FRun Run;
	RunPaying(Crew, Data, At(7 * 26), Run);
	const FWorker After = *FindWorker(Crew, Trim);
	EXPECT_TRUE(SkillLevel(Data, After) >= 4 && SkillLevel(Data, After) <= 7, "half a year makes a good trimmer: level " + std::to_string(SkillLevel(Data, After)));
	EXPECT_GT(AskedWage(Data, After), StartWage, "who is worth more");
	EXPECT_GT(Run.Count(EEvent::AsksForRaise, Trim), 0, "and says so");
	RunPaying(Crew, Data, At(7 * 300), Run);
	EXPECT_TRUE(SkillLevel(Data, *FindWorker(Crew, Trim)) == After.MaxSkill, "nobody gets past their own top level");

	FCrew Taught = NewCrew(Data, 1, At(1, 7));
	const int Student = HireOne(Taught, Data, "TrimHand");
	EXPECT_TRUE(Teach(Taught, Data, Student, 64.f) == EResult::Done && SkillLevel(Data, *FindWorker(Taught, Student)) == 2, "lessons count as practice");
	EXPECT_TRUE(Teach(Taught, Data, Student, -5.f) == EResult::BadAmount && Teach(Taught, Data, Student, std::numeric_limits<float>::quiet_NaN())
		== EResult::BadAmount, "a lesson can't take any away");

	// Mistakes, over many shifts: the same person at level 0 and at the top.
	FData Clumsy = Calm();
	Clumsy.Roles[static_cast<int>(ERole::Trimmer)].MistakeChance = 0.2f;
	Clumsy.Rules.XpPerShift = 0.f;
	const auto Slips = [&Clumsy](float Xp)
	{
		FCrew Many = NewCrew(Clumsy, 8, At(1, 7));
		const int Id = HireOne(Many, Clumsy, "TrimHand");
		Edit(Many, Id).Xp = Xp;
		FRun Long;
		RunPaying(Many, Clumsy, At(7 * 200), Long);
		return static_cast<double>(Long.Count(EEvent::Mistake, Id)) / Long.Count(EEvent::ShiftDone, Id);
	};
	const double Green = Slips(0.f);
	const double Skilled = Slips(100000.f);
	EXPECT_NEAR(Green, 0.2, 0.04, "a beginner slips as often as the table says");
	EXPECT_LT(Skilled, Green * 0.7, "a skilled one slips less");
}

SIM_TEST("raises: someone worth more than they earn asks once, minds being ignored, and is glad to be paid it")
{
	FData Data = Calm();
	Data.Rules.LoyaltyDriftPerWeek = 0.f;
	FCrew Crew = NewCrew(Data, 1, At(1, 7));
	const int Kai = HireOne(Crew, Data, "Kai", InPerson, CornerBlock);
	Edit(Crew, Kai).Xp = 200.f; // three levels better than when he started
	const float Before = FindWorker(Crew, Kai)->Loyalty;
	FRun Run;
	RunPaying(Crew, Data, At(6), Run);
	EXPECT_TRUE(Run.Count(EEvent::AsksForRaise, Kai) == 1, "he asks on payday");
	EXPECT_NEAR(FindWorker(Crew, Kai)->Loyalty, Before + Data.Loyalty[static_cast<int>(ELoyalty::PaidOnTime)].Change, 0.01, "asking costs nothing");
	RunPaying(Crew, Data, At(13), Run);
	EXPECT_NEAR(FindWorker(Crew, Kai)->Loyalty, Before + 2 * Data.Loyalty[static_cast<int>(ELoyalty::PaidOnTime)].Change
		+ Data.Loyalty[static_cast<int>(ELoyalty::Underpaid)].Change, 0.01, "a week of silence does");
	const float Ignored = FindWorker(Crew, Kai)->Loyalty;
	EXPECT_TRUE(SetWage(Crew, Data, Kai, FindWorker(Crew, Kai)->Asking) == EResult::Done, "you pay what he asked");
	EXPECT_NEAR(FindWorker(Crew, Kai)->Loyalty, Ignored + Data.Loyalty[static_cast<int>(ELoyalty::RaiseGiven)].Change, 0.01, "and he's glad");
	EXPECT_TRUE(SetWage(Crew, Data, Kai, 0) == EResult::BadAmount && SetWage(Crew, Data, Kai, -100) == EResult::BadAmount, "nobody works for nothing");
}

// ---------------------------------------------------------------------------
// Loyalty

SIM_TEST("paid on time and treated well, a crew stays for a year; never paid, it is gone within a couple of months, angry and talking")
{
	const FData& Data = Update2();
	int StayedPaid = 0;
	int StayedUnpaid = 0;
	int Hired = 0;
	int PaidTips = 0;
	int UnpaidTips = 0;
	for (std::uint64_t Seed = 1; Seed <= 40; ++Seed)
	{
		FCrew Good = NewCrew(Data, Seed, At(1, 7));
		for (const char* Row : { "Kai", "TrimHand", "GardenHand", "NightOwl" })
		{
			HireOne(Good, Data, Row);
			++Hired;
		}
		FCrew Bad = Good;
		FRun GoodRun;
		FRun BadRun;
		for (int Week = 1; Week <= 52; ++Week)
		{
			RunPaying(Good, Data, At(7 * Week + 1), GoodRun);
			for (const FWorker& Now : Good.Workers)
			{
				const FWorker Worker = Now; // a copy: the calls below change the crew
				if (Worker.Status == EStatus::Working && Worker.Asking > 0)
				{
					SetWage(Good, Data, Worker.Id, Worker.Asking);
				}
				if (Worker.Status == EStatus::Held)
				{
					PostBail(Good, Data, Worker.Id, GoodRun.Events);
				}
			}
		}
		AdvanceTo(Bad, Data, At(8 * 7), BadRun.Events, BadRun.Signals);
		StayedPaid += CrewSize(Good);
		StayedUnpaid += CrewSize(Bad);
		PaidTips += GoodRun.Sent(ESignal::CrewTipped);
		UnpaidTips += BadRun.Sent(ESignal::CrewTipped);
	}
	EXPECT_GT(StayedPaid, Hired * 0.9, "of a crew that is paid, asked-for raises and bail included, nine in ten are there a year later");
	EXPECT_LT(StayedUnpaid, Hired * 0.1, "of a crew that is never paid, almost nobody is there after eight weeks");
	EXPECT_GT(static_cast<double>(UnpaidTips) / 8, 3.0 * PaidTips / 52, "and the unpaid ones talk several times as often each week");
}

SIM_TEST("payday: a day's grace, then loyalty falls every day the wages wait, and settling up mends a little")
{
	FData Data = Calm();
	Data.Rules.LoyaltyDriftPerWeek = 0.f;
	FCrew Crew = NewCrew(Data, 1, At(1, 7));
	const int Grow = HireOne(Crew, Data, "GardenHand");
	const float Start = FindWorker(Crew, Grow)->Loyalty;
	const auto Row = [&Data](ELoyalty What) { return Data.Loyalty[static_cast<int>(What)].Change; };
	FRun Run;
	AdvanceTo(Crew, Data, At(6, 23), Run.Events, Run.Signals); // Saturday night: the grace isn't up
	EXPECT_NEAR(FindWorker(Crew, Grow)->Loyalty, Start, 0.001, "a day's wait is fine");
	EXPECT_TRUE(Run.Count(EEvent::MissedPayday) == 0, "nobody complains yet");
	AdvanceTo(Crew, Data, At(7, 12), Run.Events, Run.Signals);
	EXPECT_TRUE(Run.Count(EEvent::MissedPayday, Grow) == 1, "on Sunday they do");
	EXPECT_NEAR(FindWorker(Crew, Grow)->Loyalty, Start + Row(ELoyalty::MissedPayday), 0.001, "a missed payday");
	AdvanceTo(Crew, Data, At(9, 12), Run.Events, Run.Signals);
	EXPECT_NEAR(FindWorker(Crew, Grow)->Loyalty, Start + Row(ELoyalty::MissedPayday) + 2 * Row(ELoyalty::StillOwed), 0.001, "and two more days");
	FCents Paid = 0;
	FCents Tax = 0;
	Pay(Crew, Data, Grow, FindWorker(Crew, Grow)->Due / 2, EPay::Cash, Paid, Tax);
	EXPECT_NEAR(FindWorker(Crew, Grow)->Loyalty, Start + Row(ELoyalty::MissedPayday) + 2 * Row(ELoyalty::StillOwed), 0.001, "half isn't settling up");
	Pay(Crew, Data, Grow, FindWorker(Crew, Grow)->Due, EPay::Cash, Paid, Tax);
	EXPECT_NEAR(FindWorker(Crew, Grow)->Loyalty, Start + Row(ELoyalty::MissedPayday) + 2 * Row(ELoyalty::StillOwed) + Row(ELoyalty::PaidUp), 0.001, "all of it is");
	EXPECT_TRUE(FindWorker(Crew, Grow)->DaysLate == 0, "and the count starts over");
}

SIM_TEST("everyone sees how you treat people: bail lifts the rest of the crew, and leaving someone inside costs you with all of them")
{
	const FData Data = Calm();
	const auto Others = [&Data](bool bBail)
	{
		FCrew Crew = NewCrew(Data, 1, At(1, 7));
		const int Kai = HireOne(Crew, Data, "Kai", InPerson, CornerBlock);
		const int Doreen = HireOne(Crew, Data, "Doreen", InPerson, CornerBlock);
		FRun Run;
		ArrestWorker(Crew, Data, Kai, 0, 10.f, Run.Events, Run.Signals);
		EXPECT_TRUE(FindWorker(Crew, Kai)->Status == EStatus::Held && CrewSize(Crew) == 2, "held, and still one of yours");
		if (bBail)
		{
			EXPECT_TRUE(PostBail(Crew, Data, Kai, Run.Events) == EResult::Done && FindWorker(Crew, Kai)->Status == EStatus::Working, "bail has him out at once");
			EXPECT_TRUE(PostBail(Crew, Data, Kai, Run.Events) == EResult::NotNow, "and only once");
		}
		else
		{
			AdvanceTo(Crew, Data, At(5), Run.Events, Run.Signals);
			EXPECT_TRUE(FindWorker(Crew, Kai)->Status == EStatus::Working && Run.Count(EEvent::Released, Kai) == 1, "he gets out by himself in the end");
		}
		return FindWorker(Crew, Doreen)->Loyalty;
	};
	EXPECT_GT(Others(true), Others(false), "Doreen's opinion of you");
}

// ---------------------------------------------------------------------------
// Theft

SIM_TEST("theft adds up: what comes back plus what's missing is what they handled, and what they took is always inside what's missing")
{
	const FData& Data = Update2();
	for (std::uint64_t Seed = 1; Seed <= 20; ++Seed)
	{
		FCrew Crew = NewCrew(Data, Seed, At(1, 7));
		const int Trim = HireOne(Crew, Data, "TrimHand");
		FRun Run;
		double Done = 0.0;
		double Lost = 0.0;
		RunPaying(Crew, Data, At(60), Run);
		for (const FEvent& Event : Run.Events)
		{
			if (Event.Type == EEvent::ShiftDone)
			{
				Done += static_cast<double>(Event.Amount);
				Lost += static_cast<double>(Event.Lost);
				EXPECT_TRUE(Event.Lost >= 0.f && Event.Lost <= Event.Amount, "a shift can't lose more than it handled");
			}
		}
		const FWorker* Found = FindWorker(Crew, Trim);
		if (Found == nullptr || Found->Status != EStatus::Working)
		{
			continue; // left
		}
		EXPECT_NEAR(Found->Handled, Done, Done * 1e-4 + 0.01, "the count sees everything they handled");
		EXPECT_NEAR(Found->Short, Lost, Done * 1e-4 + 0.01, "and everything missing");
		EXPECT_LE(Found->Skimmed, Found->Short + 0.01f, "what they took is part of what's missing");
	}
}

SIM_TEST("catching a thief: one short count proves nothing, a month of counts tells a thief from an honest worker, and a wrong accusation costs you")
{
	FData Data = Update2();
	Data.Rules.QuitChancePerDay = 0.f;
	Data.Rules.ScaredQuitChancePerDay = 0.f;
	// One person at each end of honesty, the same in every other way.
	const auto Count = [&Data](float Honesty, std::uint64_t Seed, int Days)
	{
		FCrew Crew = NewCrew(Data, Seed, At(1, 7));
		const int Trim = HireOne(Crew, Data, "TrimHand");
		Edit(Crew, Trim).Honesty = Honesty;
		FRun Run;
		RunPaying(Crew, Data, At(1 + Days), Run);
		return CountStock(Crew, Data, Trim).ShortPercent;
	};
	int DayFooled = 0;
	int MonthRight = 0;
	constexpr int People = 60;
	double HonestTotal = 0.0;
	double ThiefTotal = 0.0;
	for (std::uint64_t Seed = 1; Seed <= People; ++Seed)
	{
		DayFooled += Count(100.f, Seed, 1) >= Count(0.f, Seed + 1000, 1) ? 1 : 0;
		const float Honest = Count(100.f, Seed, 28);
		const float Thief = Count(0.f, Seed + 1000, 28);
		HonestTotal += static_cast<double>(Honest);
		ThiefTotal += static_cast<double>(Thief);
		MonthRight += Thief > Honest ? 1 : 0;
	}
	EXPECT_GT(DayFooled, People / 6, "after one shift, the honest one often looks worse");
	EXPECT_GT(MonthRight, People * 0.8, "after four weeks, the thief nearly always does");
	EXPECT_GT(ThiefTotal, HonestTotal * 1.3, "because the average gives them away");

	FCrew Crew = NewCrew(Data, 3, At(1, 7));
	const int Honest = HireOne(Crew, Data, "TrimHand");
	const int Thief = HireOne(Crew, Data, "TrimHand");
	Edit(Crew, Honest).Honesty = 100.f;
	Edit(Crew, Thief).Honesty = 0.f;
	Edit(Crew, Thief).Loyalty = 50.f;
	Edit(Crew, Honest).Loyalty = 50.f;
	FRun Run;
	RunPaying(Crew, Data, At(28), Run);
	bool bGuilty = true;
	const float Before = FindWorker(Crew, Honest)->Loyalty;
	EXPECT_TRUE(Confront(Crew, Data, Honest, bGuilty) == EResult::Done && !bGuilty, "an honest worker took nothing");
	EXPECT_LT(FindWorker(Crew, Honest)->Loyalty, Before - 10.f, "and won't forget you asked");
	const float Liar = FindWorker(Crew, Thief)->Honesty;
	EXPECT_TRUE(Confront(Crew, Data, Thief, bGuilty) == EResult::Done && bGuilty, "a thief did");
	EXPECT_GT(FindWorker(Crew, Thief)->Honesty, Liar, "and is more careful afterwards");
	EXPECT_TRUE(FindWorker(Crew, Thief)->Skimmed == 0.f, "the slate is clean");
}

SIM_TEST("who steals: an unpaid crew takes more, an away boss is robbed more, and a manager keeps it down")
{
	FData Data = Update2();
	Data.Rules.QuitChancePerDay = 0.f;
	Data.Rules.TalkChancePerDay = 0.f;
	Data.Rules.LoyaltyDriftPerWeek = 0.f;
	for (FLoyaltyRow& Row : Data.Loyalty)
	{
		Row = FLoyaltyRow{}; // the same loyalty throughout, so only one thing differs at a time
	}
	const auto Taken = [&Data](bool bPay, bool bAway, bool bManager)
	{
		double Total = 0.0;
		double Handled = 0.0;
		for (std::uint64_t Seed = 1; Seed <= 40; ++Seed)
		{
			FCrew Crew = NewCrew(Data, Seed, At(1, 7));
			const int Trim = HireOne(Crew, Data, "TrimHand");
			if (bManager)
			{
				const int Boss = HireOne(Crew, Data, "Wren");
				EXPECT_TRUE(Promote(Crew, Data, Boss) == EResult::Done, "Wren can manage");
			}
			Crew.bBossAway = bAway;
			FRun Run;
			if (bPay)
			{
				RunPaying(Crew, Data, At(90), Run);
			}
			else
			{
				AdvanceTo(Crew, Data, At(90), Run.Events, Run.Signals);
			}
			Total += static_cast<double>(FindWorker(Crew, Trim)->Skimmed);
			Handled += static_cast<double>(FindWorker(Crew, Trim)->Handled);
		}
		return 100.0 * Total / Handled;
	};
	const double Usual = Taken(true, false, false);
	const double Unpaid = Taken(false, false, false);
	const double Away = Taken(true, true, false);
	const double Managed = Taken(true, true, true);
	EXPECT_GT(Usual, 0.2, "some of it always walks");
	EXPECT_LT(Usual, 2.0, "but not much, with you there and wages paid");
	EXPECT_GT(Unpaid, Usual * 1.5, "unpaid, they help themselves");
	EXPECT_GT(Away, Usual * 1.5, "with the boss away, too");
	EXPECT_LT(Managed, Away * 0.6, "a manager stops most of that");
}

// ---------------------------------------------------------------------------
// Police: arrests, talking and what it does to the case

SIM_TEST("held by police: the loyal and steady keep quiet, the bitter and nervous talk, and a lawyer or bail makes it far less likely")
{
	FData Data = Update2();
	Data.Rules.DroppedChancePerDay = 0.f;
	Data.Roles[static_cast<int>(ERole::Runner)].StopChance = 0.f; // one arrest each: a second one that week would blur it
	const auto TalkShare = [&Data](float Loyalty, float Nerve, bool bLawyer, bool bBail)
	{
		int Talked = 0;
		constexpr int People = 400;
		for (std::uint64_t Seed = 1; Seed <= People; ++Seed)
		{
			FCrew Crew = NewCrew(Data, Seed, At(2, 12));
			const int Id = HireOne(Crew, Data, "StreetHand", InPerson, CornerBlock);
			FWorker& Worker = Edit(Crew, Id);
			Worker.Loyalty = Loyalty;
			Worker.Nerve = Nerve;
			Worker.Knows = 0.6f;
			FRun Run;
			ArrestWorker(Crew, Data, Id, 0, 14.f, Run.Events, Run.Signals);
			if (bLawyer)
			{
				PayLawyer(Crew, Data, Id);
				Edit(Crew, Id).Loyalty = Loyalty; // the lawyer's own effect only
			}
			if (bBail)
			{
				PostBail(Crew, Data, Id, Run.Events);
			}
			AdvanceTo(Crew, Data, At(7), Run.Events, Run.Signals);
			Talked += FindWorker(Crew, Id) != nullptr && FindWorker(Crew, Id)->bInformant ? 1 : 0;
		}
		return static_cast<double>(Talked) / People;
	};
	const double Loyal = TalkShare(85.f, 80.f, false, false);
	const double Middling = TalkShare(50.f, 50.f, false, false);
	const double Bitter = TalkShare(10.f, 10.f, false, false);
	EXPECT_LT(Loyal, 0.2, "loyal and steady");
	EXPECT_TRUE(Middling > Loyal && Middling < Bitter, "middling is in between: " + SimTest::Num(Middling));
	EXPECT_GT(Bitter, 0.65, "bitter and nervous");
	EXPECT_LT(TalkShare(50.f, 50.f, true, false), Middling * 0.6, "a lawyer");
	EXPECT_TRUE(TalkShare(10.f, 10.f, false, true) == 0.0, "bailed out the same day, nobody has the chance");
}

SIM_TEST("back too soon: everyone who talks comes back early, and so do some who didn't, so it's a reason to wonder and never proof")
{
	const FData& Data = Update2();
	int EarlyGuilty = 0;
	int EarlyInnocent = 0;
	for (std::uint64_t Seed = 1; Seed <= 400; ++Seed)
	{
		FCrew Crew = NewCrew(Data, Seed, At(2, 12));
		const int Id = HireOne(Crew, Data, "StreetHand", InPerson, CornerBlock);
		Edit(Crew, Id).Knows = 0.6f;
		FRun Run;
		ArrestWorker(Crew, Data, Id, 0, 14.f, Run.Events, Run.Signals);
		while (FindWorker(Crew, Id)->Status == EStatus::Held)
		{
			AdvanceTo(Crew, Data, Crew.Minute + MinutesPerHour, Run.Events, Run.Signals);
		}
		const bool bEarly = std::any_of(Run.Events.begin(), Run.Events.end(), [](const FEvent& Event) { return Event.Type == EEvent::Released && Event.bEarly; });
		const bool bTalked = FindWorker(Crew, Id)->bInformant;
		EXPECT_TRUE(!bTalked || bEarly, "someone who talks is out by the next morning");
		EXPECT_TRUE(!bTalked || Run.Sent(ESignal::CrewTalked) == 1, "and police have what they know");
		EarlyGuilty += bEarly && bTalked ? 1 : 0;
		EarlyInnocent += bEarly && !bTalked ? 1 : 0;
	}
	EXPECT_GT(EarlyGuilty, 80, "talkers back early");
	EXPECT_GT(EarlyInnocent, 25, "lucky people back early");
}

SIM_TEST("an informant goes back to work and keeps reporting, an officer in the crew reports from the start, and the officer's tell is that nothing ever goes wrong")
{
	FData Data = Update2();
	FCrew Crew = NewCrew(Data, 4, At(1, 7));
	const int Mitch = HireOne(Crew, Data, "Mitch", InPerson, CornerBlock);
	FRun Run;
	RunPaying(Crew, Data, At(7 * 12), Run);
	const FWorker* Found = FindWorker(Crew, Mitch);
	EXPECT_TRUE(Found != nullptr && Found->Status == EStatus::Working, "Mitch never leaves");
	EXPECT_TRUE(Run.Count(EEvent::NoShow) == 0 && Run.Count(EEvent::Mistake) == 0 && Run.Count(EEvent::Arrested) == 0, "never late, never wrong, never stopped");
	EXPECT_TRUE(Found->Skimmed == 0.f && FindWorker(Crew, Mitch)->Honesty == 100.f, "never short");
	EXPECT_GE(Run.Sent(ESignal::CrewTalked), 12, "and reports in every few days");
	EXPECT_TRUE(Run.Sent(ESignal::CrewTipped) == 0, "but never gossips");
	EXPECT_LT(Found->Wage, Data.Roles[static_cast<int>(ERole::Runner)].WagePerShift, "and works cheap");
	bool bLeaves = true;
	EXPECT_TRUE(OfferFromRival(Crew, Data, Mitch, 100000000, bLeaves, Run.Events) == EResult::Done && !bLeaves, "no money moves him");
}

namespace
{
	constexpr CaseSim::FLink PlayerLink{ CaseSim::ELinkKind::Person, 1 };
	constexpr CaseSim::FLink HomeLink{ CaseSim::ELinkKind::Place, 1 };

	FSignal Told(ESignal Type, float Knows, std::uint8_t Met, bool bInside, int Worker = 1, FMinute Minute = 0)
	{
		FSignal Signal;
		Signal.Signal = Type;
		Signal.Size = Knows;
		Signal.Met = Met;
		Signal.bInside = bInside;
		Signal.Worker = Worker;
		Signal.Post = GrowHouse;
		Signal.Minute = Minute;
		return Signal;
	}

	int Hand(CaseSim::FCase& Case, const FSignal& Signal, int Player = 0)
	{
		return CaseSim::RecordCrewSignals(Case, CaseLoad("Update2").Data, &Signal, 1, Player);
	}
}

SIM_TEST("one person talking is never probable cause, however much they know and however often they repeat it; with one more solid lead it is")
{
	const CaseSim::FData& Police = CaseLoad("Update2").Data;
	for (const std::string& Problem : CaseLoad("Update2").Problems)
	{
		EXPECT_TRUE(false, "the Update2 case rules: " + Problem);
	}
	CaseSim::FCase Case = CaseSim::NewCase(Police, 5, PlayerLink, HomeLink, 0);
	float Highest = 0.f;
	bool bAsked = false;
	for (int Hour = 0; Hour < 30 * 24; ++Hour)
	{
		if (Hour % 48 == 0)
		{
			Hand(Case, Told(ESignal::CrewTalked, 1.f, InPerson, true, 1, Case.Minute));
		}
		const CaseSim::FHourReport Report = CaseSim::AdvanceGameHour(Case, Police);
		Highest = std::max(Highest, Report.Strength);
		bAsked = bAsked || Report.bServeWarrant;
	}
	EXPECT_GE(Highest, Police.Rules.ReasonableSuspicionAt, "a month of a grower talking is suspicion");
	EXPECT_LT(Highest, Police.Rules.ProbableCauseAt, "and never probable cause");
	EXPECT_TRUE(!bAsked, "no judge signs on it");
	CaseSim::RecordEvidence(Case, Police, CaseSim::EEvidence::PatrolSighting, 1.f, HomeLink, CaseSim::EBasis::PlainView, 0);
	CaseSim::RecordUndercoverBuy(Case, Police, 3.5f, 4000, HomeLink);
	EXPECT_GE(CaseSim::Strength(Case, Police), Police.Rules.ProbableCauseAt, "with one sale to an officer beside it, it is");
}

SIM_TEST("keeping your distance: someone who never met you can't name you, only the place they work, and it waits until police tie that place to you")
{
	const CaseSim::FData& Police = CaseLoad("Update2").Data;
	const CaseSim::FLink House{ CaseSim::ELinkKind::Place, GrowHouse };
	CaseSim::FCase Met = CaseSim::NewCase(Police, 5, PlayerLink, HomeLink, 0);
	CaseSim::FCase Apart = Met;
	EXPECT_TRUE(Hand(Met, Told(ESignal::CrewTalked, 1.f, InPerson, true)) == 1 && Hand(Apart, Told(ESignal::CrewTalked, 1.f, 0, true)) == 1, "both are on file");
	EXPECT_GT(CaseSim::Strength(Met, Police), 0.f, "someone who knows you counts at once");
	EXPECT_TRUE(CaseSim::IsTied(Met, House), "and leads police to the house");
	EXPECT_TRUE(CaseSim::Strength(Apart, Police) == 0.f && !CaseSim::IsTied(Apart, House), "someone who doesn't, counts for nothing yet");
	CaseSim::TieLink(Apart, House);
	EXPECT_NEAR(CaseSim::Strength(Apart, Police), CaseSim::Strength(Met, Police), 0.001, "until the house comes back to you some other way");
	// A runner works a block, not a building: there's no address to give.
	CaseSim::FCase Street = CaseSim::NewCase(Police, 5, PlayerLink, HomeLink, 0);
	Hand(Street, Told(ESignal::CrewTalked, 0.6f, InPerson, false));
	EXPECT_TRUE(CaseSim::Strength(Street, Police) > 0.f && !CaseSim::IsTied(Street, House), "a runner names you but no house");
}

SIM_TEST("a crew member's own arrest counts against you once police know they work for you: seen together while a case is open, or on your payroll")
{
	const CaseSim::FData& Police = CaseLoad("Update2").Data;
	FSignal Arrest = Told(ESignal::CrewArrested, 1.f, InPerson, false, 3);
	Arrest.Grams = 28.f;
	CaseSim::FCase Case = CaseSim::NewCase(Police, 5, PlayerLink, HomeLink, 0);
	EXPECT_TRUE(Hand(Case, Arrest) == 1 && CaseSim::Strength(Case, Police) == 0.f, "a stranger's arrest is a stranger's");
	EXPECT_TRUE(Hand(Case, Told(ESignal::SeenWithYou, 1.f, InPerson, false, 3)) == 1 && CaseSim::Strength(Case, Police) == 0.f,
		"nobody is watching who you talk to before there is a case");
	CaseSim::RecordUndercoverBuy(Case, Police, 3.5f, 4000, HomeLink);
	for (int Hour = 0; Hour < 24; ++Hour)
	{
		CaseSim::AdvanceGameHour(Case, Police);
	}
	EXPECT_TRUE(Case.State == CaseSim::ECaseState::Open, "a sale to an officer opens one");
	const float Before = CaseSim::Strength(Case, Police);
	Hand(Case, Told(ESignal::SeenWithYou, 1.f, InPerson, false, 3, Case.Minute));
	EXPECT_GT(CaseSim::Strength(Case, Police), Before + 7.f, "now the detective knows the name, and the old arrest counts too");

	CaseSim::FCase Payroll = CaseSim::NewCase(Police, 5, PlayerLink, HomeLink, 0);
	Arrest.bOnPayroll = true;
	Hand(Payroll, Arrest);
	EXPECT_GT(CaseSim::Strength(Payroll, Police), 0.f, "clean wages leave a record of who works for you");
	EXPECT_TRUE(Payroll.Items[0].Grams == 28.f && Payroll.Items[0].From == CaseSim::EFeed::Crew, "the file says what they carried and where it came from");
}

SIM_TEST("co-op: a crew member can name only the players they have met, so the same signals build a different case against each player")
{
	const CaseSim::FData& Police = CaseLoad("Update2").Data;
	const FData Data = Calm();
	FCrew Crew = NewCrew(Data, 1, At(1, 7));
	const int Trim = HireOne(Crew, Data, "TrimHand", 0b0001); // player 0 hired them
	Meet(Crew, Data, Trim, 2);                                // player 2 dropped off the harvest
	EXPECT_TRUE(Meet(Crew, Data, Trim, MaxPlayers) == EResult::BadAmount && Meet(Crew, Data, Trim, -1) == EResult::BadAmount, "co-op has four players at most");
	EXPECT_TRUE(FindWorker(Crew, Trim)->Met == 0b0101, "they've met two of the four");
	const FSignal Signal = Told(ESignal::CrewTalked, 1.f, FindWorker(Crew, Trim)->Met, true, Trim);
	for (int Player = 0; Player < MaxPlayers; ++Player)
	{
		const CaseSim::FLink Suspect{ CaseSim::ELinkKind::Person, static_cast<std::uint32_t>(Player + 1) };
		const CaseSim::FLink Home{ CaseSim::ELinkKind::Place, static_cast<std::uint32_t>(100 + Player) };
		CaseSim::FCase Case = CaseSim::NewCase(Police, 5, Suspect, Home, 0);
		Hand(Case, Signal, Player);
		const bool bNamed = CaseSim::Strength(Case, Police) > 0.f;
		EXPECT_TRUE(bNamed == (Player == 0 || Player == 2), "player " + std::to_string(Player) + (bNamed ? " is named" : " isn't named"));
	}
	CaseSim::FCase Nobody = CaseSim::NewCase(Police, 5, PlayerLink, HomeLink, 0);
	Hand(Nobody, Signal, 99);
	EXPECT_TRUE(CaseSim::Strength(Nobody, Police) == 0.f, "a player number out of range is nobody they've met");
}

SIM_TEST("a raid picks up whoever is inside on shift, and nobody who is off, elsewhere or out on the street")
{
	const FData Data = Calm();
	FCrew Crew = NewCrew(Data, 1, At(1, 7));
	const int Trim = HireOne(Crew, Data, "TrimHand");
	const int Grow = HireOne(Crew, Data, "GardenHand");
	const int Kai = HireOne(Crew, Data, "Kai");                                // on the street, though his post is the house
	const int Elsewhere = HireOne(Crew, Data, "CounterClerk", InPerson, 99);
	FRun Run;
	AdvanceTo(Crew, Data, At(1, 17) + 30, Run.Events, Run.Signals); // the grower went home at 17:00, the trimmer stays until 18:00
	Run = FRun{};
	EXPECT_TRUE(RaidPost(Crew, Data, GrowHouse, Run.Events, Run.Signals) == 1, "one person inside");
	EXPECT_TRUE(FindWorker(Crew, Trim)->Status == EStatus::Held && Run.Sent(ESignal::CrewArrested) == 1, "the trimmer");
	for (const int Free : { Grow, Kai, Elsewhere })
	{
		EXPECT_TRUE(FindWorker(Crew, Free)->Status == EStatus::Working, "worker " + std::to_string(Free) + " isn't there");
	}
	AdvanceTo(Crew, Data, At(1, 23), Run.Events, Run.Signals);
	EXPECT_TRUE(FindWorker(Crew, Trim)->Earned == 0, "a shift cut short by a raid isn't finished");
}

SIM_TEST("coming and going: a place has room for so many workers before the street notices, and a night shift is noticed anywhere")
{
	const FData Data = Calm();
	// A week of three people working days in one house, and one in another.
	const auto Noticed = [&Data](int QuietHere, HeatSim::EHeatEvent What, int StartHour)
	{
		FCrew Crew = NewCrew(Data, 1, At(1, 7));
		if (QuietHere >= 0)
		{
			EXPECT_TRUE(SetQuietWorkers(Crew, Data, GrowHouse, QuietHere) == EResult::Done, "the house has a number of its own");
		}
		for (const char* Row : { "TrimHand", "TrimHand", "GardenHand" })
		{
			SetSchedule(Crew, Data, HireOne(Crew, Data, Row), StartHour, 0b0011111);
		}
		HireOne(Crew, Data, "CounterClerk", InPerson, 99);
		FRun Run;
		AdvanceTo(Crew, Data, At(8), Run.Events, Run.Signals);
		int Total = 0;
		for (const FEvent& Event : Run.Events)
		{
			if (Event.Type == EEvent::Noticed && Event.HeatEvent == static_cast<int>(What))
			{
				EXPECT_TRUE(Event.Post == GrowHouse, "nobody minds one clerk in a shop");
				++Total;
			}
		}
		return Total;
	};
	const int Two = Data.Rules.QuietWorkersPerPost;
	EXPECT_TRUE(Noticed(-1, HeatSim::EHeatEvent::ExtraVisitor, 9) == 5 * (3 - Two), "past the usual number, every working day");
	EXPECT_TRUE(Noticed(3, HeatSim::EHeatEvent::ExtraVisitor, 9) == 0, "a bigger place hides three");
	EXPECT_TRUE(Noticed(0, HeatSim::EHeatEvent::ExtraVisitor, 9) == 15, "a studio apartment hides nobody");
	EXPECT_TRUE(Noticed(3, HeatSim::EHeatEvent::VisitorAtNight, 9) == 0, "nine to five is quiet");
	EXPECT_TRUE(Noticed(3, HeatSim::EHeatEvent::VisitorAtNight, 23) == 15, "eleven at night isn't, however big the place");

	FCrew Crew = NewCrew(Data, 1, At(1, 7));
	EXPECT_TRUE(SetQuietWorkers(Crew, Data, GrowHouse, -1) == EResult::BadAmount, "no negative room");
	for (std::uint32_t Post = 0; Post < static_cast<std::uint32_t>(MaxPlaces); ++Post)
	{
		EXPECT_TRUE(SetQuietWorkers(Crew, Data, Post, 1) == EResult::Done && SetQuietWorkers(Crew, Data, Post, 2) == EResult::Done, "set and changed");
	}
	EXPECT_TRUE(SetQuietWorkers(Crew, Data, 1000, 1) == EResult::NotNow, "and a full list says so");
}

SIM_TEST("letting people go: a week's severance keeps the peace, and someone sent away angry and unpaid often calls the tip line")
{
	const FData& Data = Update2();
	const auto Tips = [&Data](bool bKind)
	{
		int Total = 0;
		for (std::uint64_t Seed = 1; Seed <= 200; ++Seed)
		{
			FCrew Crew = NewCrew(Data, Seed, At(1, 7));
			const int Grow = HireOne(Crew, Data, "GardenHand");
			Edit(Crew, Grow).Knows = 0.8f;
			FRun Run;
			const FCents Severance = bKind ? FindWorker(Crew, Grow)->Wage * 5 : 0;
			EXPECT_TRUE(Fire(Crew, Data, Grow, Severance, Run.Events) == EResult::Done && Run.Events.back().Reason == ELeft::Fired, "let go");
			EXPECT_TRUE(CrewSize(Crew) == 0, "no longer on the crew");
			AdvanceTo(Crew, Data, At(30), Run.Events, Run.Signals);
			EXPECT_TRUE(Run.Sent(ESignal::CrewTipped) <= 1, "one call at most");
			EXPECT_TRUE(FindWorker(Crew, Grow) == nullptr, "a month later they've moved on");
			Total += Run.Sent(ESignal::CrewTipped);
		}
		return Total / 200.0;
	};
	EXPECT_TRUE(Tips(true) == 0.0, "nobody who left with a week's pay calls");
	const double Angry = Tips(false);
	EXPECT_TRUE(Angry > 0.25 && Angry < 0.9, "about half of the angry ones do: " + SimTest::Num(Angry));
}

SIM_TEST("too many police about: nervous people leave, steady people stay")
{
	FData Data = Update2();
	const auto Left = [&Data](float Nerve, float Pressure)
	{
		int Gone = 0;
		for (std::uint64_t Seed = 1; Seed <= 200; ++Seed)
		{
			FCrew Crew = NewCrew(Data, Seed, At(1, 7));
			const int Id = HireOne(Crew, Data, "TrimHand");
			Edit(Crew, Id).Nerve = Nerve;
			Crew.PolicePressure = Pressure;
			FRun Run;
			RunPaying(Crew, Data, At(15), Run);
			Gone += Run.Count(EEvent::Left) > 0 && std::any_of(Run.Events.begin(), Run.Events.end(), [](const FEvent& Event) { return Event.Reason == ELeft::Scared; }) ? 1 : 0;
		}
		return Gone / 200.0;
	};
	EXPECT_TRUE(Left(10.f, 0.f) == 0.0, "with no police about, nobody is scared off");
	EXPECT_GT(Left(10.f, 1.f), 0.5, "two weeks of patrols and most nervous people are gone");
	EXPECT_LT(Left(90.f, 1.f), 0.2, "most steady ones are still there");
}

// ---------------------------------------------------------------------------
// Rivals, managers and a boss who gets caught

SIM_TEST("poaching: a rival gets the disloyal for the same money, the middling for double, and the loyal hardly at all")
{
	const FData& Data = Update2();
	const auto Goes = [&Data](float Loyalty, double Times)
	{
		int Gone = 0;
		for (std::uint64_t Seed = 1; Seed <= 200; ++Seed)
		{
			FCrew Crew = NewCrew(Data, Seed, At(1, 7));
			const int Id = HireOne(Crew, Data, "StreetHand", InPerson, CornerBlock);
			Edit(Crew, Id).Loyalty = Loyalty;
			FRun Run;
			bool bLeaves = false;
			const FCents Offer = static_cast<FCents>(static_cast<double>(WeeklyWages(Crew)) * Times);
			EXPECT_TRUE(OfferFromRival(Crew, Data, Id, Offer, bLeaves, Run.Events) == EResult::Done, "an offer");
			EXPECT_TRUE(bLeaves == (Run.Count(EEvent::Left) == 1 && Run.Events.back().Reason == ELeft::Poached), "leaving says why");
			Gone += bLeaves ? 1 : 0;
		}
		return Gone / 200.0;
	};
	EXPECT_TRUE(Goes(15.f, 1.0) == 1.0, "someone who hates it here goes for the same pay");
	EXPECT_TRUE(Goes(50.f, 1.0) == 0.0, "someone middling doesn't");
	EXPECT_TRUE(Goes(50.f, 2.0) == 1.0, "until it's double");
	EXPECT_LT(Goes(95.f, 2.0), 0.35, "a loyal one mostly laughs at double");
}

SIM_TEST("a manager: a promotion that needs skill, one at a time, who can hire people who never meet you")
{
	const FData Data = Calm();
	FCrew Crew = NewCrew(Data, 1, At(1, 7));
	const int Kai = HireOne(Crew, Data, "Kai", InPerson, CornerBlock);
	EXPECT_TRUE(Promote(Crew, Data, Kai) == EResult::NotReady, "not on his first day");
	Teach(Crew, Data, Kai, 1000.f);
	const float Practice = FindWorker(Crew, Kai)->Xp;
	const FCents Before = FindWorker(Crew, Kai)->Wage;
	EXPECT_TRUE(Promote(Crew, Data, Kai) == EResult::Done && FindWorker(Crew, Kai)->Role == ERole::Manager, "Kai rises");
	EXPECT_TRUE(FindWorker(Crew, Kai)->Xp == Practice && FindWorker(Crew, Kai)->Wage > Before, "his way with people carries over, and so does his price");
	const int Wren = HireOne(Crew, Data, "Wren", InPerson, CornerBlock);
	EXPECT_TRUE(Promote(Crew, Data, Wren) == EResult::NotNow, "one manager at a time");
	const int Trim = HireOne(Crew, Data, "TrimHand", 0);
	EXPECT_TRUE(FindWorker(Crew, Trim)->Met == 0, "hired by Kai, the trimmer has never met you");
	FRun Run;
	RunPaying(Crew, Data, At(15), Run);
	EXPECT_TRUE(std::none_of(Run.Signals.begin(), Run.Signals.end(), [Trim](const FSignal& Signal) { return Signal.Worker == Trim; }),
		"so nobody ever sees you together");
	EXPECT_TRUE(std::any_of(Run.Signals.begin(), Run.Signals.end(), [Kai](const FSignal& Signal) { return Signal.Worker == Kai && Signal.Met == InPerson; }),
		"but they see you with Kai");
	EXPECT_GT(FindWorker(Crew, Kai)->Knows, FindWorker(Crew, Trim)->Knows, "and Kai learns everything");
}

SIM_TEST("the boss is away: work drops to the away speed, a good manager wins much of it back, and an unpaid crew comes apart")
{
	const FData Data = Calm();
	const auto Grams = [&Data](bool bAway, int ManagerXp)
	{
		FCrew Crew = NewCrew(Data, 1, At(1, 7));
		const int Trim = HireOne(Crew, Data, "TrimHand");
		if (ManagerXp > 0)
		{
			const int Kai = HireOne(Crew, Data, "Kai");
			Teach(Crew, Data, Kai, static_cast<float>(ManagerXp));
			Promote(Crew, Data, Kai);
		}
		Crew.bBossAway = bAway;
		FRun Run;
		RunPaying(Crew, Data, At(29), Run);
		return static_cast<double>(FindWorker(Crew, Trim)->Handled);
	};
	const double Home = Grams(false, 0);
	EXPECT_NEAR(Grams(true, 0) / Home, static_cast<double>(Data.Rules.AwaySpeedPercent) / 100.0, 0.005, "a crew with nobody in charge");
	const double Managed = Grams(true, 5000) / Home;
	EXPECT_TRUE(Managed > 0.85 && Managed <= 1.001, "with a seasoned manager: " + SimTest::Num(Managed));
	EXPECT_NEAR(Grams(false, 5000), Home, 0.01, "a manager doesn't speed up work you're there for");
}

SIM_TEST("the player is caught: the share of the crew that stays is the carryover table's, and the loyal stay more than the rest")
{
	const FData Data = Calm();
	const SimTest::FCsvTable Table = SimTest::ReadCsv(Root() + "/Data/Progression/DT_CaughtCarryover.csv");
	const std::vector<std::string>* Row = SimTest::CrewDataDetail::FindRow(Table, "Crew");
	EXPECT_TRUE(Row != nullptr, "DT_CaughtCarryover has a Crew row");
	const auto Stay = [&Data](float Keep, float Loyalty)
	{
		int Stayed = 0;
		int Total = 0;
		for (std::uint64_t Seed = 1; Seed <= 200; ++Seed)
		{
			FCrew Crew = NewCrew(Data, Seed, At(1, 7));
			for (int Person = 0; Person < 5; ++Person)
			{
				Edit(Crew, HireOne(Crew, Data, "TrimHand")).Loyalty = Loyalty;
			}
			FRun Run;
			const int Left = BossCaught(Crew, Data, Keep, Run.Events);
			EXPECT_TRUE(Left == Run.Count(EEvent::Left) && CrewSize(Crew) == 5 - Left, "everyone either stays or leaves");
			Stayed += CrewSize(Crew);
			Total += 5;
		}
		return 100.0 * Stayed / Total;
	};
	for (int Outcome = 1; Row != nullptr && Outcome < CaseSim::CaughtCount; ++Outcome)
	{
		float Keep = -1.f;
		std::vector<std::string> Problems;
		SimTest::NumberCell(Table, *Row, CaseSim::CaughtNames[Outcome], Keep, "Crew", Problems);
		EXPECT_TRUE(Problems.empty(), "the column can be read");
		EXPECT_NEAR(Stay(Keep, 50.f), Keep, 4.5, std::string("a middling crew after ") + CaseSim::CaughtNames[Outcome]);
	}
	EXPECT_TRUE(Stay(100.f, 0.f) == 100.0 && Stay(0.f, 100.f) == 0.0, "a warning loses nobody and a new name loses everyone");
	EXPECT_GT(Stay(50.f, 95.f), 90.0, "loyal people wait out a sentence");
	EXPECT_LT(Stay(50.f, 5.f), 10.0, "the rest don't");
}

// ---------------------------------------------------------------------------
// Plain data, same results, any input

SIM_TEST("one call for a month gives the same crew as a call an hour, the same seed gives the same story, and a copy plays on exactly like the original")
{
	const FData& Data = Update2();
	const auto Start = [&Data](std::uint64_t Seed)
	{
		FCrew Crew = NewCrew(Data, Seed, At(1, 7) + 13);
		for (const char* Row : { "Kai", "Wren", "TrimHand", "GardenHand", "NightOwl", "CounterClerk" })
		{
			HireOne(Crew, Data, Row);
		}
		Crew.PolicePressure = 0.5f;
		return Crew;
	};
	FCrew Jump = Start(77);
	FCrew Steps = Start(77);
	FRun JumpRun;
	FRun StepRun;
	AdvanceTo(Jump, Data, At(31), JumpRun.Events, JumpRun.Signals);
	while (Steps.Minute < At(31))
	{
		AdvanceTo(Steps, Data, std::min<FMinute>(Steps.Minute + 17, At(31)), StepRun.Events, StepRun.Signals);
	}
	EXPECT_TRUE(Describe(JumpRun) == Describe(StepRun) && Describe(Jump) == Describe(Steps), "one jump and 17 minutes at a time agree");
	FRun OtherRun;
	FCrew Other = Start(78);
	AdvanceTo(Other, Data, At(31), OtherRun.Events, OtherRun.Signals);
	EXPECT_TRUE(Describe(OtherRun) != Describe(JumpRun), "another seed tells another story");

	FCrew Copy;
	std::memcpy(static_cast<void*>(&Copy), static_cast<const void*>(&Jump), sizeof Jump); // the way a save will
	FRun One;
	FRun Two;
	AdvanceTo(Jump, Data, At(90), One.Events, One.Signals);
	AdvanceTo(Copy, Data, At(90), Two.Events, Two.Signals);
	EXPECT_TRUE(Describe(One) == Describe(Two) && Describe(Jump) == Describe(Copy), "a reload can't re-roll anyone");

	// Each person has their own dice: hiring someone doesn't change the others' luck.
	const FData Quiet = Calm();
	FCrew Alone = NewCrew(Quiet, 5, At(1, 7));
	const int Trim = HireOne(Alone, Quiet, "TrimHand");
	FCrew Joined = Alone;
	HireOne(Joined, Quiet, "GardenHand");
	FRun AloneRun;
	FRun JoinedRun;
	AdvanceTo(Alone, Quiet, At(5), AloneRun.Events, AloneRun.Signals);
	AdvanceTo(Joined, Quiet, At(5), JoinedRun.Events, JoinedRun.Signals);
	EXPECT_TRUE(FindWorker(Alone, Trim)->Handled == FindWorker(Joined, Trim)->Handled, "a new hire doesn't re-roll the trimmer's week");
}

SIM_TEST("nonsense in, nothing broken: time backwards, wild pressure, odd ids, broken numbers and a crew that is full of ghosts")
{
	const FData& Data = Update2();
	FCrew Crew = NewCrew(Data, 9, At(10));
	const int Trim = HireOne(Crew, Data, "TrimHand");
	FRun Run;
	AdvanceTo(Crew, Data, At(2), Run.Events, Run.Signals);
	EXPECT_TRUE(Crew.Minute == At(10) && Run.Events.empty(), "time doesn't run backwards");
	EXPECT_TRUE(SetWork(Crew, Data, Trim, std::numeric_limits<float>::quiet_NaN()) == EResult::BadAmount, "no work that isn't a number");
	EXPECT_TRUE(ArrestWorker(Crew, Data, Trim, -3, 1.f, Run.Events, Run.Signals) == EResult::BadAmount, "no negative custody");
	EXPECT_TRUE(Fire(Crew, Data, Trim, -1, Run.Events) == EResult::BadAmount && Fire(Crew, Data, 0, 0, Run.Events) == EResult::NoSuchWorker
		&& Fire(Crew, Data, -4, 0, Run.Events) == EResult::NoSuchWorker, "no negative severance, no worker 0");
	Crew.PolicePressure = std::numeric_limits<float>::infinity();
	Edit(Crew, Trim).Loyalty = std::numeric_limits<float>::quiet_NaN();
	Edit(Crew, Trim).Xp = -50.f;
	AdvanceTo(Crew, Data, At(40), Run.Events, Run.Signals);
	for (const FWorker& Worker : Crew.Workers)
	{
		EXPECT_TRUE(Worker.Status == EStatus::None || (Worker.Loyalty >= 0.f && Worker.Loyalty <= 100.f && std::isfinite(Worker.Xp)), "numbers heal");
	}
	for (const FEvent& Event : Run.Events)
	{
		EXPECT_TRUE(std::isfinite(Event.Amount) && std::isfinite(Event.Lost) && Event.Lost >= 0.f, "events carry real numbers");
	}
	// Hire and fire far past the slots there are.
	FCrew Door = NewCrew(Data, 9, At(1));
	for (int Person = 0; Person < 200; ++Person)
	{
		int Id = 0;
		EXPECT_TRUE(Hire(Door, Data, Update2Load().HireRow("StreetHand"), InPerson, CornerBlock, Id) == EResult::Done && Id == Person + 1, "always room for one more");
		Fire(Door, Data, Id, 0, Run.Events);
	}
	EXPECT_TRUE(CrewSize(Door) == 0, "a revolving door");
}

SIM_TEST("five years of a full crew take well under a second, and nobody's numbers run off")
{
	const FData& Data = Update2();
	FCrew Crew = NewCrew(Data, 2, At(1, 7));
	FRun Run;
	const auto Began = std::chrono::steady_clock::now();
	int Id = 0;
	for (int Week = 1; Week <= 260; ++Week)
	{
		while (CrewSize(Crew) < Data.Rules.MaxCrew)
		{
			Hire(Crew, Data, Update2Load().HireRow(Week % 2 == 0 ? "TrimHand" : "StreetHand"), InPerson, GrowHouse, Id);
		}
		RunPaying(Crew, Data, At(7 * Week + 1), Run);
		for (const FWorker& Worker : Crew.Workers)
		{
			EXPECT_TRUE(Worker.Knows >= 0.f && Worker.Knows <= 1.f && Worker.Due >= 0 && Worker.Earned >= 0, "knowledge and wages stay in range");
		}
		Run.Events.clear();
		Run.Signals.clear();
	}
	const double Seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - Began).count();
	EXPECT_LT(Seconds, 1.0, "five years, in seconds");
}
