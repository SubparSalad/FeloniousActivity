// Automated tests for the crew. They read the real data tables in Data/Crew, so
// they also check that the tuned numbers play the way docs/design/crew.md wants: every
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
	constexpr FCents AnyPay = 1000000;   // up front: more than anybody asks to start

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
		const EResult Result = Hire(Crew, Data, Update2Load().HireRow(Row), Players, Post, AnyPay, Worker);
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
	EXPECT_TRUE(Hire(Crew, Minor, 0, InPerson, GrowHouse, AnyPay, Worker) == EResult::NoSuchHire && Worker == 0, "and the model won't hire them either");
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
		EXPECT_TRUE(Hire(Crew, Data, 0, InPerson, GrowHouse, AnyPay, Worker) == EResult::Off && Worker == 0, "no hiring");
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
						Run.Hired += Hire(Crew, *CrewData, Row, InPerson, GrowHouse, AnyPay, Worker) == EResult::Done ? 1 : 0;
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
	EXPECT_TRUE(Hire(Crew, Data, Update2Load().HireRow("Kai"), InPerson, GrowHouse, AnyPay, Worker) == EResult::AlreadyHired, "there is only one Kai");
	EXPECT_TRUE(Hire(Crew, Data, -1, InPerson, GrowHouse, AnyPay, Worker) == EResult::NoSuchHire && Hire(Crew, Data, MaxHires + 5, InPerson, GrowHouse, AnyPay, Worker)
		== EResult::NoSuchHire, "a row that isn't there hires nobody");
	EXPECT_TRUE(Hire(Crew, Data, Update2Load().HireRow("TrimHand"), 0, GrowHouse, AnyPay, Worker) == EResult::NobodyToHire,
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
	EXPECT_TRUE(Hire(Crew, Data, Update2Load().HireRow("StreetHand"), InPerson, CornerBlock, AnyPay, Worker) == EResult::CrewFull, "and there is a limit");
	EXPECT_NEAR(TurfPresence(Crew, Data, CornerBlock), Data.Rules.MaxCrew - 3, 0.001, "every runner on a block is a point of presence there");
	EXPECT_TRUE(TurfPresence(Crew, Data, GrowHouse) == Data.Roles[static_cast<int>(ERole::Runner)].TurfPresence, "trimmers hold no block");
}

SIM_TEST("nobody starts work without a week's wage up front, so replacing a crew every week is never cheap (#95)")
{
	const FData& Data = Update2();
	for (int Row = 0; Row < Data.HireCount; ++Row)
	{
		FCrew Crew = NewCrew(Data, 7, At(1, 7));
		int Worker = 0;
		const FCents Start = PayToStart(Data, Row);
		if (Hire(Crew, Data, Row, InPerson, GrowHouse, AnyPay, Worker) == EResult::NoSuchHire)
		{
			continue; // from a later release
		}
		EXPECT_TRUE(Start == FindWorker(Crew, Worker)->Wage * Data.Rules.TiredAfterShifts, "it's a week at the wage they ask");
		Crew = NewCrew(Data, 7, At(1, 7));
		EXPECT_TRUE(Hire(Crew, Data, Row, InPerson, GrowHouse, Start - 1, Worker) == EResult::BadAmount && Worker == 0 && CrewSize(Crew) == 0,
			"a cent less hires nobody");
		EXPECT_TRUE(Hire(Crew, Data, Row, InPerson, GrowHouse, Start, Worker) == EResult::Done, "and then they can still be asked again");
	}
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

SIM_TEST("someone held over payday starts the next week fresh: shifts from before the arrest don't make a normal week a hard one")
{
	const FData Data = Calm();
	FCrew Crew = NewCrew(Data, 1, At(1, 7)); // Monday
	const int Trim = HireOne(Crew, Data, "TrimHand");
	FRun Run;
	AdvanceTo(Crew, Data, At(4, 20), Run.Events, Run.Signals);
	EXPECT_TRUE(FindWorker(Crew, Trim)->ShiftsThisWeek == 4, "four shifts by Thursday evening");
	ArrestWorker(Crew, Data, Trim, 0, 0.f, Run.Events, Run.Signals); // held through Friday's payday
	AdvanceTo(Crew, Data, At(8, 7), Run.Events, Run.Signals);
	EXPECT_TRUE(FindWorker(Crew, Trim)->Status == EStatus::Working, "back by Monday");
	const FCents Owed = FindWorker(Crew, Trim)->Earned;
	EXPECT_TRUE(Owed == 4 * FindWorker(Crew, Trim)->Wage, "still owed for the four shifts");
	const float Before = FindWorker(Crew, Trim)->Loyalty;
	AdvanceTo(Crew, Data, At(11, 23), Run.Events, Run.Signals);
	EXPECT_TRUE(FindWorker(Crew, Trim)->ShiftsThisWeek == 4, "four shifts into the new week, not eight");
	EXPECT_TRUE(FindWorker(Crew, Trim)->Loyalty == Before, "nobody minds a normal week");
	AdvanceTo(Crew, Data, At(12, 19), Run.Events, Run.Signals);
	EXPECT_TRUE(FindWorker(Crew, Trim)->Due == Owed + 5 * FindWorker(Crew, Trim)->Wage, "and Friday pays for all nine");
}

SIM_TEST("giving someone other days off doesn't send them home: today's shift is worked and paid, and never twice")
{
	const FData Data = Calm();
	FCrew Crew = NewCrew(Data, 1, At(1, 7));
	const int Trim = HireOne(Crew, Data, "TrimHand");
	const int Hour = FindWorker(Crew, Trim)->ShiftStartHour;
	const FCents Wage = FindWorker(Crew, Trim)->Wage;
	FRun Run;
	AdvanceTo(Crew, Data, At(1, Hour + 3), Run.Events, Run.Signals);
	EXPECT_TRUE(OnShift(Crew, Data, *FindWorker(Crew, Trim)), "at work");
	EXPECT_TRUE(SetSchedule(Crew, Data, Trim, Hour, 0b0111111) == EResult::Done, "Saturdays too, from now on");
	EXPECT_TRUE(OnShift(Crew, Data, *FindWorker(Crew, Trim)), "still at work, so a raid still finds them there");
	AdvanceTo(Crew, Data, At(1, 23), Run.Events, Run.Signals);
	EXPECT_TRUE(FindWorker(Crew, Trim)->Earned == Wage, "and paid for today");
	SetSchedule(Crew, Data, Trim, Hour, 0b0011111);
	AdvanceTo(Crew, Data, At(2, 7), Run.Events, Run.Signals);
	EXPECT_TRUE(FindWorker(Crew, Trim)->Earned == Wage, "once");
	// Another hour is another shift, and it begins with the next one.
	AdvanceTo(Crew, Data, At(2, Hour + 1), Run.Events, Run.Signals);
	SetSchedule(Crew, Data, Trim, Hour - 1, 0b0011111);
	EXPECT_TRUE(!OnShift(Crew, Data, *FindWorker(Crew, Trim)), "a shift that would have begun before the change doesn't count");
	AdvanceTo(Crew, Data, At(3, 7), Run.Events, Run.Signals);
	EXPECT_TRUE(FindWorker(Crew, Trim)->Earned == Wage, "so nobody gets a day they didn't work");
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
	EXPECT_TRUE(SetWage(Crew, Data, Kai, FindWorker(Crew, Kai)->Wage) == EResult::Done, "the same wage again");
	EXPECT_NEAR(FindWorker(Crew, Kai)->Loyalty, Ignored + Data.Loyalty[static_cast<int>(ELoyalty::RaiseGiven)].Change, 0.01, "isn't another raise");
	EXPECT_TRUE(SetWage(Crew, Data, Kai, 0) == EResult::BadAmount && SetWage(Crew, Data, Kai, -100) == EResult::BadAmount, "nobody works for nothing");
}

// ---------------------------------------------------------------------------
// Loyalty

SIM_TEST("pay cuts: they hurt at once, a deeper cut hurts more, and cutting a wage and putting it back never makes anyone like you (#95)")
{
	FData Data = Calm();
	Data.Rules.LoyaltyDriftPerWeek = 0.f;
	const float Whole = Data.Loyalty[static_cast<int>(ELoyalty::PayCut)].Change;
	const float Raise = Data.Loyalty[static_cast<int>(ELoyalty::RaiseGiven)].Change;
	const auto After = [&Data](double Share)
	{
		FCrew Crew = NewCrew(Data, 1, At(1, 7));
		const int Kai = HireOne(Crew, Data, "Kai", InPerson, CornerBlock);
		Edit(Crew, Kai).Loyalty = 90.f;
		// From eight times what he asks, so no cut here leaves him underpaid: that costs more (below).
		const FCents Wage = FindWorker(Crew, Kai)->Wage * 8;
		SetWage(Crew, Data, Kai, Wage);
		SetWage(Crew, Data, Kai, static_cast<FCents>(std::llround(static_cast<double>(Wage) * Share)));
		return FindWorker(Crew, Kai)->Loyalty - 90.f;
	};
	EXPECT_NEAR(After(0.25), 0.75f * Whole, 0.05, "three quarters off costs three quarters of the row");
	EXPECT_NEAR(After(0.5), 0.5f * Whole, 0.05, "half costs half");
	EXPECT_NEAR(After(0.99), -Raise, 0.05, "even a small cut costs what a raise earns");
	EXPECT_NEAR(After(1.0), 0.0, 0.001, "the same wage costs nothing");
	EXPECT_NEAR(After(1.5), 0.0, 0.001, "and more is never a cut");

	// The trick from #95: cut the wage before payday, let them ask, and give it straight back.
	FCrew Crew = NewCrew(Data, 1, At(1, 7));
	const int Kai = HireOne(Crew, Data, "Kai", InPerson, CornerBlock);
	Edit(Crew, Kai).Loyalty = 90.f;
	const FCents Fair = FindWorker(Crew, Kai)->Wage;
	SetWage(Crew, Data, Kai, Fair * 8 / 10);
	Edit(Crew, Kai).Asking = Fair;
	SetWage(Crew, Data, Kai, Fair);
	EXPECT_TRUE(FindWorker(Crew, Kai)->Loyalty <= 90.f, "a raise back to the old wage earns nothing in the end");
}

SIM_TEST("a crew on a dollar a shift comes apart within two months, and one paid what it asks doesn't (#95)")
{
	const FData& Data = Update2();
	const auto StillThere = [&Data](bool bFair)
	{
		int Left = 0;
		for (int Game = 0; Game < 50; ++Game)
		{
			FCrew Crew = NewCrew(Data, 9000 + static_cast<std::uint64_t>(Game), At(1, 7));
			const int People[] = { HireOne(Crew, Data, "StreetHand", InPerson, CornerBlock), HireOne(Crew, Data, "TrimHand"), HireOne(Crew, Data, "GardenHand") };
			for (const int Person : People)
			{
				if (!bFair)
				{
					SetWage(Crew, Data, Person, 100); // a dollar
				}
			}
			FRun Run;
			RunPaying(Crew, Data, At(57), Run);
			for (const int Person : People)
			{
				const FWorker* Found = FindWorker(Crew, Person);
				Left += Found != nullptr && (Found->Status == EStatus::Working || Found->Status == EStatus::Held) ? 1 : 0;
			}
		}
		return Left / 150.0;
	};
	EXPECT_LT(StillThere(false), 0.1, "on a dollar a shift hardly anybody is left");
	EXPECT_GT(StillThere(true), 0.9, "on their own wage nearly everybody is");
}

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

SIM_TEST("loyalty: every kindness and every let-down moves it by its own row of DT_CrewLoyalty, for them and for whoever saw it")
{
	FData Data = Calm();
	Data.Rules.LoyaltyDriftPerWeek = 0.f;
	Data.Rules.PromoteAtLevel = 0;
	// What one thing does to the person it happened to, and to someone else on the crew.
	const auto Moves = [&Data](const char* Why, ELoyalty What, const auto& Do)
	{
		FCrew Crew = NewCrew(Data, 1, At(1, 7));
		const int Trim = HireOne(Crew, Data, "TrimHand");
		const int Doreen = HireOne(Crew, Data, "Doreen", InPerson, CornerBlock);
		Edit(Crew, Trim).Loyalty = 50.f;
		Edit(Crew, Doreen).Loyalty = 50.f;
		FRun Run;
		Do(Crew, Trim, Run);
		const FLoyaltyRow& Row = Data.Loyalty[static_cast<int>(What)];
		EXPECT_NEAR(Edit(Crew, Trim).Loyalty, 50.f + Row.Change, 0.001, std::string(Why) + ", for them");
		EXPECT_NEAR(Edit(Crew, Doreen).Loyalty, 50.f + Row.SeenByCrew, 0.001, std::string(Why) + ", for who saw it");
	};
	const auto Hold = [&Data](FCrew& Crew, int Id, FRun& Run) { ArrestWorker(Crew, Data, Id, 0, 0.f, Run.Events, Run.Signals); };
	Moves("a favor", ELoyalty::HelpedOut, [&Data](FCrew& Crew, int Id, FRun&) { HelpOut(Crew, Data, Id); });
	Moves("a promotion", ELoyalty::Promoted, [&Data](FCrew& Crew, int Id, FRun&) { EXPECT_TRUE(Promote(Crew, Data, Id) == EResult::Done, "promoted"); });
	Moves("bail", ELoyalty::BailedOut, [&](FCrew& Crew, int Id, FRun& Run) { Hold(Crew, Id, Run); PostBail(Crew, Data, Id, Run.Events); });
	Moves("a lawyer", ELoyalty::LawyerPaid, [&](FCrew& Crew, int Id, FRun& Run)
	{
		Hold(Crew, Id, Run);
		EXPECT_TRUE(PayLawyer(Crew, Data, Id) == EResult::Done && PayLawyer(Crew, Data, Id) == EResult::NotNow, "one lawyer is enough");
	});
	Moves("three days inside with nobody coming", ELoyalty::LeftInside, [&](FCrew& Crew, int Id, FRun& Run)
	{
		Hold(Crew, Id, Run);
		AdvanceTo(Crew, Data, At(5), Run.Events, Run.Signals);
		EXPECT_TRUE(Run.Count(EEvent::Released, Id) == 1 && !Run.Events.back().bEarly, "let go when their time is up, not early");
	});
	Moves("a raid at work", ELoyalty::RaidAtWork, [&Data](FCrew& Crew, int, FRun& Run)
	{
		AdvanceTo(Crew, Data, At(1, 12), Run.Events, Run.Signals);
		EXPECT_TRUE(RaidPost(Crew, Data, GrowHouse, Run.Events, Run.Signals) == 1, "found inside");
	});
	Moves("a sixth shift in a week", ELoyalty::Overworked, [&Data](FCrew& Crew, int Id, FRun& Run)
	{
		SetSchedule(Crew, Data, Id, 10, 0x7F);
		Edit(Crew, Id).ShiftsThisWeek = Data.Rules.TiredAfterShifts - 1;
		AdvanceTo(Crew, Data, At(2, 19), Run.Events, Run.Signals);
	});
	// The boss is caught: whoever stays minds it.
	FCrew Crew = NewCrew(Data, 1, At(1, 7));
	const int Trim = HireOne(Crew, Data, "TrimHand");
	Edit(Crew, Trim).Loyalty = 100.f;
	FRun Run;
	EXPECT_TRUE(BossCaught(Crew, Data, 50.f, Run.Events) == 0, "the most loyal always stay");
	EXPECT_NEAR(FindWorker(Crew, Trim)->Loyalty, 100.f + Data.Loyalty[static_cast<int>(ELoyalty::BossCaught)].Change, 0.001, "but they mind");
}

SIM_TEST("nobody stays grateful or bitter for ever: each payday loyalty moves a little back toward the person's own level")
{
	const FData Data = Calm();
	const float Drift = Data.Rules.LoyaltyDriftPerWeek;
	for (const float Offset : { 20.f, -20.f, 0.4f })
	{
		FCrew Crew = NewCrew(Data, 1, At(1, 7));
		const int Trim = HireOne(Crew, Data, "TrimHand");
		SetSchedule(Crew, Data, Trim, 10, 0); // no shifts, so nothing else moves it
		const float Own = FindWorker(Crew, Trim)->Loyalty;
		Edit(Crew, Trim).Loyalty = Own + Offset;
		FRun Run;
		AdvanceTo(Crew, Data, At(6), Run.Events, Run.Signals);
		const float Step = std::min(std::fabs(Offset), Drift);
		EXPECT_NEAR(FindWorker(Crew, Trim)->Loyalty, Own + Offset - (Offset > 0.f ? Step : -Step), 0.001, "a week's drift, and never past it");
	}
}

SIM_TEST("raises: they ask once their pay is the table's share under what they're worth and not before, and a new wage is what the next shift pays")
{
	const FData Data = Calm();
	const auto Asks = [&Data](double ShareUnder)
	{
		FCrew Crew = NewCrew(Data, 1, At(1, 7));
		const int Trim = HireOne(Crew, Data, "TrimHand");
		const FCents Worth = AskedWage(Data, *FindWorker(Crew, Trim));
		SetWage(Crew, Data, Trim, static_cast<FCents>(static_cast<double>(Worth) / (1.0 + ShareUnder)));
		FRun Run;
		AdvanceTo(Crew, Data, At(5, 19), Run.Events, Run.Signals);
		const FWorker& Worker = *FindWorker(Crew, Trim);
		EXPECT_TRUE(Worker.Due == 5 * Worker.Wage, "five shifts at the wage that was set");
		for (const FEvent& Event : Run.Events)
		{
			EXPECT_TRUE(Event.Type != EEvent::AsksForRaise || Event.Cents == Worth, "they ask for what they're worth");
			EXPECT_TRUE(Event.Type != EEvent::Payday || Event.Cents == Worker.Due, "and payday says what's due");
		}
		return Run.Count(EEvent::AsksForRaise, Trim) == 1;
	};
	const double Line = static_cast<double>(Data.Rules.RaiseAskPercent) / 100.0;
	EXPECT_TRUE(!Asks(Line - 0.02), "a little under is close enough");
	EXPECT_TRUE(Asks(Line + 0.02), "more than that isn't");
}

SIM_TEST("paying ahead of payday, and paying someone who already left: wages come off once, and settling up calms an unpaid leaver")
{
	const FData Data = Calm();
	FCrew Crew = NewCrew(Data, 1, At(1, 7));
	const int Trim = HireOne(Crew, Data, "TrimHand");
	Edit(Crew, Trim).Loyalty = 80.f;
	FRun Run;
	AdvanceTo(Crew, Data, At(2, 20), Run.Events, Run.Signals);
	const FCents Wage = FindWorker(Crew, Trim)->Wage;
	FCents Paid = 0;
	FCents Tax = 0;
	Pay(Crew, Data, Trim, Wage, EPay::Payroll, Paid, Tax);
	EXPECT_TRUE(Paid == Wage && FindWorker(Crew, Trim)->Earned == Wage, "one of two shifts paid ahead");
	EXPECT_TRUE(!FindWorker(Crew, Trim)->bOnPayroll, "not a job on paper before a payday");
	const auto Leave = [&](FCents Then)
	{
		FCrew Left = Crew;
		Edit(Left, Trim).Loyalty = 80.f - Data.Loyalty[static_cast<int>(ELoyalty::Fired)].Change; // still fond of you after being let go
		FRun Gone;
		Fire(Left, Data, Trim, 5 * Wage, Gone.Events);
		EXPECT_TRUE(FindWorker(Left, Trim)->bAngry, "severance or not, wages still owed make anyone angry");
		Pay(Left, Data, Trim, Then, EPay::Cash, Paid, Tax);
		return FindWorker(Left, Trim)->bAngry;
	};
	EXPECT_TRUE(Leave(Wage / 2), "half of it doesn't settle anything");
	EXPECT_TRUE(!Leave(Wage), "all of it does");
}

SIM_TEST("a promotion starts a new job: the manager's hours, a clean count, nothing left over from the old one, and practice only if it's the same skill")
{
	FData Data = Calm();
	Data.Rules.PromoteAtLevel = 0;
	FCrew Crew = NewCrew(Data, 1, At(1, 7));
	const int Trim = HireOne(Crew, Data, "TrimHand"); // trimming isn't managing
	SetSchedule(Crew, Data, Trim, 6, 0b0011111);
	SetWork(Crew, Data, Trim, 1000.f);
	Teach(Crew, Data, Trim, 200.f);
	FRun Run;
	AdvanceTo(Crew, Data, At(5, 19), Run.Events, Run.Signals);
	EXPECT_TRUE(FindWorker(Crew, Trim)->Asking > 0 && FindWorker(Crew, Trim)->Handled > 0.f, "a week in, asking for a raise");
	EXPECT_TRUE(Promote(Crew, Data, Trim) == EResult::Done, "promoted");
	const FWorker& Manager = *FindWorker(Crew, Trim);
	EXPECT_TRUE(Manager.ShiftStartHour == Data.Roles[static_cast<int>(ERole::Manager)].ShiftStartHour, "a manager's hours");
	EXPECT_TRUE(Manager.Handled == 0.f && Manager.Short == 0.f && Manager.WorkWaiting < 0.f, "the old job's count and pile stay with the old job");
	EXPECT_TRUE(Manager.Asking == 0 && Manager.Wage >= AskedWage(Data, Manager), "the new wage answers the raise");
	EXPECT_TRUE(Manager.Xp == 0.f, "trimming taught nothing about managing");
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

SIM_TEST("honest work: over many shifts what goes missing averages the table's normal loss, the count says so, and counting starts a new count")
{
	const FData Data = Calm();
	const FRoleRow& Role = Data.Roles[static_cast<int>(ERole::Trimmer)];
	FCrew Crew = NewCrew(Data, 1, At(1, 7));
	const int Trim = HireOne(Crew, Data, "TrimHand");
	FRun Run;
	RunPaying(Crew, Data, At(7 * 52 + 1), Run);
	const FCount Year = CountStock(Crew, Data, Trim);
	EXPECT_GT(Year.Handled, 200.f * Role.WorkPerShift, "a year of trimming");
	EXPECT_NEAR(Year.ShortPercent, Role.NormalLossPercent, 0.25, "an honest year is short by the normal loss");
	EXPECT_NEAR(Year.ShortPercent, 100.f * Year.Short / Year.Handled, 1e-3, "the percent is of what they handled");
	EXPECT_TRUE(Year.NormalPercent == Role.NormalLossPercent, "and the count says what normal is");
	const auto Handled = [&Data](float Xp)
	{
		FCrew One = NewCrew(Data, 1, At(1, 7));
		const int Id = HireOne(One, Data, "TrimHand");
		Edit(One, Id).Xp = Xp;
		FRun Shift;
		AdvanceTo(One, Data, At(1, 23), Shift.Events, Shift.Signals);
		return std::make_pair(static_cast<double>(FindWorker(One, Id)->Handled), SkillLevel(Data, *FindWorker(One, Id)));
	};
	const auto [Green, None] = Handled(0.f);
	const auto [Skilled, Top] = Handled(1.0e6f);
	EXPECT_TRUE(None == 0 && Top > 3, "a beginner and someone at their best");
	EXPECT_NEAR(Skilled / Green, 1.0 + Top * static_cast<double>(Role.SpeedPerLevelPercent) / 100.0, 0.001, "each level is that much faster, on the same day's luck");
	const FCount Again = CountStock(Crew, Data, Trim);
	EXPECT_TRUE(Again.Handled == 0.f && Again.Short == 0.f && Again.ShortPercent == 0.f, "counting again straight away finds nothing new");
}

SIM_TEST("mistakes: each says which it was, what it spoiled and who noticed, they come by their weights, only from their own job, and a tired worker makes more")
{
	FData Data = Calm();
	Data.Rules.XpPerShift = 0.f;
	Data.Rules.LoyaltyDriftPerWeek = 0.f;
	FRoleRow& Trimmer = Data.Roles[static_cast<int>(ERole::Trimmer)];
	Trimmer.MistakeChance = 0.5f;
	Trimmer.NormalLossPercent = 0.f; // so what's missing is the mistake's doing
	const auto Play = [&Data](std::uint8_t Days, FRun& Run)
	{
		FCrew Crew = NewCrew(Data, 3, At(1, 7));
		const int Trim = HireOne(Crew, Data, "TrimHand");
		Edit(Crew, Trim).Xp = 0.f;
		SetSchedule(Crew, Data, Trim, 10, Days);
		RunPaying(Crew, Data, At(7 * 300 + 1), Run);
		return static_cast<double>(Run.Count(EEvent::Mistake)) / Run.Count(EEvent::ShiftDone);
	};
	FRun Run;
	const double Usual = Play(0b0011111, Run);
	EXPECT_NEAR(Usual, 0.5, 0.05, "as often as the table says");
	std::vector<double> Seen(MaxMistakes, 0.0);
	double Total = 0.0;
	for (size_t Index = 0; Index < Run.Events.size(); ++Index)
	{
		const FEvent& Event = Run.Events[Index];
		if (Event.Type != EEvent::Mistake)
		{
			continue;
		}
		const FMistakeRow& Row = Data.Mistakes[Event.Mistake];
		EXPECT_TRUE(Row.bActive && (Row.Role == static_cast<int>(ERole::Trimmer) || Row.Role == AnyRole), "a trimmer makes a trimmer's mistakes, or anyone's");
		EXPECT_TRUE(Event.HeatEvent == Row.HeatEvent && Event.HeatTimes == (Row.HeatEvent >= 0 ? Row.HeatTimes : 0.f), "with the row's heat");
		const FEvent& Shift = Run.Events[Index + 1]; // the shift it spoiled is told next
		EXPECT_TRUE(Shift.Type == EEvent::ShiftDone, "then the shift");
		EXPECT_NEAR(Event.Lost, Shift.Amount * Row.LostPercent / 100.f, 0.01, "it spoils the row's share of the work");
		EXPECT_NEAR(Shift.Lost, Event.Lost, 0.01, "and that's missing from the shift");
		Seen[static_cast<size_t>(Event.Mistake)] += 1.0;
		Total += 1.0;
	}
	double Weights = 0.0;
	for (int Index = 0; Index < Data.MistakeCount; ++Index)
	{
		const FMistakeRow& Row = Data.Mistakes[Index];
		Weights += Row.bActive && (Row.Role == static_cast<int>(ERole::Trimmer) || Row.Role == AnyRole) ? static_cast<double>(Row.Weight) : 0.0;
	}
	for (int Index = 0; Index < Data.MistakeCount; ++Index)
	{
		const FMistakeRow& Row = Data.Mistakes[Index];
		if (Row.bActive && (Row.Role == static_cast<int>(ERole::Trimmer) || Row.Role == AnyRole))
		{
			EXPECT_NEAR(Seen[static_cast<size_t>(Index)] / Total, static_cast<double>(Row.Weight) / Weights, 0.06, "mistake " + std::to_string(Index) + " by its weight");
		}
	}
	FRun Tired;
	EXPECT_GT(Play(0x7F, Tired), Usual * 1.05, "seven days a week makes more of them");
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

SIM_TEST("an arrest tells the player and the case file who, where, when, what they carried and what police can see, and a missed shift is told too")
{
	FData Data = Calm();
	FCrew Crew = NewCrew(Data, 1, At(1, 7));
	const int Trim = HireOne(Crew, Data, "TrimHand", 0b0010);
	EXPECT_TRUE(SetPost(Crew, Data, Trim, 12) == EResult::Done, "sent to another house");
	FRun Run;
	AdvanceTo(Crew, Data, At(1, 20), Run.Events, Run.Signals);
	Edit(Crew, Trim).bOnPayroll = true;
	Run = FRun{};
	ArrestWorker(Crew, Data, Trim, 2, 9.f, Run.Events, Run.Signals);
	EXPECT_TRUE(Run.Events.size() == 1 && Run.Signals.size() == 1, "one event, one fact");
	const FEvent Event = Run.Events.front();
	EXPECT_TRUE(Event.Type == EEvent::Arrested && Event.Worker == Trim && Event.Role == ERole::Trimmer && Event.Post == 12 && Event.Minute == At(1, 20)
		&& Event.Amount == 9.f, "the player hears all of it");
	const FSignal Fact = Run.Signals.front();
	EXPECT_TRUE(Fact.Signal == ESignal::CrewArrested && Fact.Worker == Trim && Fact.Post == 12 && Fact.Minute == At(1, 20) && Fact.Grams == 9.f
		&& Fact.Met == 0b0010 && Fact.bInside && Fact.bOnPayroll, "and so does the case file, payroll included");
	AdvanceTo(Crew, Data, At(4) - 1, Run.Events, Run.Signals);
	EXPECT_TRUE(FindWorker(Crew, Trim)->Status == EStatus::Held, "held for the two days asked for");
	AdvanceTo(Crew, Data, At(4), Run.Events, Run.Signals);
	EXPECT_TRUE(FindWorker(Crew, Trim)->Status == EStatus::Working, "and out the midnight after");

	Data.Rules.NoShowMaxChance = 1.f;
	FCrew Late = NewCrew(Data, 1, At(1, 7));
	const int Absent = HireOne(Late, Data, "TrimHand");
	Edit(Late, Absent).Reliability = 0.f;
	Run = FRun{};
	AdvanceTo(Late, Data, At(2), Run.Events, Run.Signals);
	EXPECT_TRUE(Run.Count(EEvent::NoShow, Absent) == 1 && Run.Count(EEvent::ShiftDone, Absent) == 0 && FindWorker(Late, Absent)->Earned == 0,
		"someone who never turns up isn't paid for it, and you hear about it");
}

SIM_TEST("out on bail in the middle of a shift, they start again the next day, and last time's lawyer isn't there the next time")
{
	const FData Data = Calm();
	FCrew Crew = NewCrew(Data, 1, At(1, 7));
	const int Trim = HireOne(Crew, Data, "TrimHand");
	FRun Run;
	AdvanceTo(Crew, Data, At(1, 12), Run.Events, Run.Signals);
	ArrestWorker(Crew, Data, Trim, 0, 0.f, Run.Events, Run.Signals);
	EXPECT_TRUE(!OnShift(Crew, Data, *FindWorker(Crew, Trim)), "nobody is at work from a cell");
	EXPECT_TRUE(RaidPost(Crew, Data, GrowHouse, Run.Events, Run.Signals) == 0, "or can be arrested twice");
	PayLawyer(Crew, Data, Trim);
	AdvanceTo(Crew, Data, At(1, 13), Run.Events, Run.Signals);
	PostBail(Crew, Data, Trim, Run.Events);
	EXPECT_TRUE(Run.Events.back().Type == EEvent::Released && !Run.Events.back().bEarly, "bail is no mystery, so it isn't an early return");
	AdvanceTo(Crew, Data, At(2, 7), Run.Events, Run.Signals);
	EXPECT_TRUE(FindWorker(Crew, Trim)->Earned == 0, "a day cut in half by an arrest isn't a day's work");
	AdvanceTo(Crew, Data, At(2, 23), Run.Events, Run.Signals);
	EXPECT_TRUE(FindWorker(Crew, Trim)->Earned == FindWorker(Crew, Trim)->Wage, "the next one is");
	ArrestWorker(Crew, Data, Trim, 0, 0.f, Run.Events, Run.Signals);
	EXPECT_TRUE(PayLawyer(Crew, Data, Trim) == EResult::Done, "a new arrest needs a lawyer of its own");
}

SIM_TEST("on the street: police stop a runner on the way home with the job's load on them, more often when there are patrols and less with skill")
{
	FData Data = Calm();
	FRoleRow& Runner = Data.Roles[static_cast<int>(ERole::Runner)];
	Runner.StopChance = 0.1f;
	const auto Stopped = [&Data, &Runner](float Pressure, float Xp)
	{
		int Taken = 0;
		constexpr int People = 600;
		for (std::uint64_t Seed = 1; Seed <= People; ++Seed)
		{
			FCrew Crew = NewCrew(Data, Seed, At(1, 7));
			const int Id = HireOne(Crew, Data, "StreetHand", InPerson, CornerBlock);
			Edit(Crew, Id).Xp = Xp;
			Edit(Crew, Id).MaxSkill = 10;
			Crew.PolicePressure = Pressure;
			FRun Run;
			AdvanceTo(Crew, Data, At(1, 23), Run.Events, Run.Signals);
			if (Run.Count(EEvent::Arrested, Id) == 1)
			{
				++Taken;
				EXPECT_TRUE(Run.Events.back().Amount == Runner.CarryGrams && Run.Sent(ESignal::CrewArrested) == 1, "with what a runner carries");
				EXPECT_TRUE(FindWorker(Crew, Id)->Status == EStatus::Held, "and held");
			}
		}
		return static_cast<double>(Taken) / People;
	};
	const double Quiet = Stopped(0.f, 0.f);
	EXPECT_NEAR(Quiet, 0.1, 0.04, "as often as the table says");
	EXPECT_NEAR(Stopped(1.f, 0.f), Quiet * (1.0 + static_cast<double>(Data.Rules.StopPressureTimes)), 0.09, "patrols everywhere");
	EXPECT_LT(Stopped(0.f, 1.0e6f), Quiet * 0.7, "a seasoned runner knows the street");
}

SIM_TEST("loose talk: someone who doesn't like you lets things slip, more when they're paid in cash, and never before they know anything")
{
	FData Data = Calm();
	Data.Rules.TalkChancePerDay = Update2().Rules.TalkChancePerDay;
	Data.Rules.LoyaltyDriftPerWeek = 0.f;
	const auto Tips = [&Data](float Loyalty, float Knows, bool bPayroll)
	{
		int Total = 0;
		for (std::uint64_t Seed = 1; Seed <= 200; ++Seed)
		{
			FCrew Crew = NewCrew(Data, Seed, At(1, 7));
			const int Id = HireOne(Crew, Data, "TrimHand");
			SetSchedule(Crew, Data, Id, 10, 0); // off work, so nothing else changes
			Edit(Crew, Id).Loyalty = Loyalty;
			Edit(Crew, Id).Knows = Knows;
			Edit(Crew, Id).bOnPayroll = bPayroll;
			FRun Run;
			AdvanceTo(Crew, Data, At(31), Run.Events, Run.Signals);
			for (const FSignal& Signal : Run.Signals)
			{
				EXPECT_TRUE(Signal.Signal == ESignal::CrewTipped && Signal.Size == Knows, "a tip, worth what they know");
			}
			Total += Run.Sent(ESignal::CrewTipped);
		}
		return Total / (200.0 * 30.0); // a day
	};
	const double Rate = static_cast<double>(Data.Rules.TalkChancePerDay);
	EXPECT_NEAR(Tips(0.f, 0.5f, true), Rate * 0.5, Rate * 0.12, "half of what there is to know, half the slips");
	EXPECT_NEAR(Tips(0.f, 0.5f, false), Rate * 0.5 * static_cast<double>(Data.Rules.CashTalkTimes), Rate * 0.15, "cash in hand and no job on paper gets noticed");
	EXPECT_TRUE(Tips(100.f, 0.5f, false) == 0.0, "the loyal say nothing");
	EXPECT_TRUE(Tips(0.f, 0.f, false) == 0.0, "nobody can tell what they don't know");
}

SIM_TEST("the crew's heat goes to the place it happened, and only there")
{
	const HeatSim::FData Heat = SimTest::LoadHeatData(Root() + "/Data", "FullDemo").Data;
	FEvents Events(4);
	Events[0].Post = GrowHouse;
	Events[0].HeatEvent = static_cast<int>(HeatSim::EHeatEvent::ExtraVisitor);
	Events[0].HeatTimes = 2.f;
	Events[1] = Events[0];
	Events[1].Post = CornerBlock;
	Events[2].Post = GrowHouse; // an ordinary shift: nobody noticed
	Events[3] = Events[0];
	Events[3].HeatEvent = HeatSim::EventCount; // no such event
	HeatSim::FHeat Room = HeatSim::NewHeat(Heat, 21);
	HeatSim::FHeat Same = Room;
	const float Added = ApplyHeat(Room, Heat, Events, GrowHouse);
	EXPECT_GT(Added, 0.f, "people coming and going is noticed");
	EXPECT_TRUE(Added == HeatSim::RecordEvent(Same, Heat, HeatSim::EHeatEvent::ExtraVisitor, 2.f),
		"exactly what the heat model gives that one event");
	EXPECT_TRUE(ApplyHeat(Room, Heat, Events, 99) == 0.f, "nothing happened anywhere else");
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

SIM_TEST("someone who talked goes back to work like nothing happened, and tells police more every few days")
{
	FData Data = Calm();
	Data.Rules.FlipChancePerDay = 100.f; // certain, whoever they are
	FCrew Crew = NewCrew(Data, 4, At(1, 7));
	const int Trim = HireOne(Crew, Data, "TrimHand");
	FRun Run;
	AdvanceTo(Crew, Data, At(2, 20), Run.Events, Run.Signals);
	ArrestWorker(Crew, Data, Trim, 0, 0.f, Run.Events, Run.Signals);
	Run = FRun{};
	AdvanceTo(Crew, Data, At(3), Run.Events, Run.Signals);
	EXPECT_TRUE(FindWorker(Crew, Trim)->bInformant && Run.Sent(ESignal::CrewTalked) == 1, "they talk the first night");
	const int Every = Data.Rules.InformantReportDays;
	const float Knew = Run.Signals.front().Size;
	AdvanceTo(Crew, Data, At(3 + Every) - 1, Run.Events, Run.Signals);
	EXPECT_TRUE(Run.Sent(ESignal::CrewTalked) == 1 && Run.Count(EEvent::ShiftDone, Trim) > 0, "back at work, and quiet for a few days");
	AdvanceTo(Crew, Data, At(3 + 5 * Every), Run.Events, Run.Signals);
	EXPECT_TRUE(Run.Sent(ESignal::CrewTalked) == 6, "then a report every " + std::to_string(Every) + " days: " + std::to_string(Run.Sent(ESignal::CrewTalked)));
	EXPECT_GT(Run.Signals.back().Size, Knew, "each with what they've learned since");
}

SIM_TEST("an officer in the crew reports from the start, and the officer's tell is that nothing ever goes wrong")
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
	FRun Run;
	AdvanceTo(Crew, Data, At(1, FindWorker(Crew, Kai)->ShiftStartHour), Run.Events, Run.Signals); // he hires once he's at work
	const int Trim = HireOne(Crew, Data, "TrimHand", 0);
	EXPECT_TRUE(FindWorker(Crew, Trim)->Met == 0, "hired by Kai, the trimmer has never met you");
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
		EXPECT_TRUE(Hire(Door, Data, Update2Load().HireRow("StreetHand"), InPerson, CornerBlock, AnyPay, Id) == EResult::Done && Id == Person + 1, "always room for one more");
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
			Hire(Crew, Data, Update2Load().HireRow(Week % 2 == 0 ? "TrimHand" : "StreetHand"), InPerson, GrowHouse, AnyPay, Id);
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
	EXPECT_SECONDS(Seconds, 1.0, "five years, in seconds");
}

// ---------------------------------------------------------------------------
// The cheating boss: four ways of not paying for what a crew gives (bug hunt, 23 December 2026)

SIM_TEST("letting people go: cutting the wage to a cent first doesn't make five cents a week's severance")
{
	const FData Data = Calm();
	const auto LeavesAngry = [&Data](bool bCutFirst, bool bFullWeek)
	{
		FCrew Crew = NewCrew(Data, 1, At(1, 7));
		const int Grow = HireOne(Crew, Data, "GardenHand");
		const FCents Week = FullSeverance(Data, *FindWorker(Crew, Grow));
		EXPECT_TRUE(Week == FindWorker(Crew, Grow)->Wage * Data.Rules.TiredAfterShifts, "a full week is five shifts at their wage");
		if (bCutFirst)
		{
			EXPECT_TRUE(SetWage(Crew, Data, Grow, 1) == EResult::Done, "the wage can be cut to a cent");
			EXPECT_TRUE(FullSeverance(Data, *FindWorker(Crew, Grow)) == Week, "but a week's severance is still what they're worth");
		}
		Edit(Crew, Grow).Loyalty = Data.Rules.AngryBelowLoyalty - 1.f; // they'd leave angry without it
		FRun Run;
		const FCents Severance = bFullWeek ? Week : FindWorker(Crew, Grow)->Wage * Data.Rules.TiredAfterShifts;
		EXPECT_TRUE(Fire(Crew, Data, Grow, Severance, Run.Events) == EResult::Done, "let go");
		return FindWorker(Crew, Grow)->bAngry;
	};
	EXPECT_TRUE(!LeavesAngry(false, true), "a full week's pay keeps the peace");
	EXPECT_TRUE(LeavesAngry(true, false), "five shifts at a wage cut to one cent is five cents, and softens nothing");
	EXPECT_TRUE(!LeavesAngry(true, true), "a real week's pay still does, whatever the wage was cut to");

	// Somebody paid more than they'd ask is owed a week at that wage.
	FCrew Crew = NewCrew(Data, 1, At(1, 7));
	const int Grow = HireOne(Crew, Data, "GardenHand");
	const FCents Generous = FindWorker(Crew, Grow)->Wage * 2;
	SetWage(Crew, Data, Grow, Generous);
	EXPECT_TRUE(FullSeverance(Data, *FindWorker(Crew, Grow)) == Generous * Data.Rules.TiredAfterShifts, "a week at the wage they really earn");
}

SIM_TEST("raises: giving a raise and taking it straight back costs what ignoring it would have")
{
	FData Data = Calm();
	Data.Rules.LoyaltyDriftPerWeek = 0.f;
	const float OnTime = Data.Loyalty[static_cast<int>(ELoyalty::PaidOnTime)].Change;
	const float Ignoring = Data.Loyalty[static_cast<int>(ELoyalty::Underpaid)].Change;
	enum class EBoss { Silent, SameMinute, AroundPayday };
	const FMinute Payday = At(5, Data.Rules.PayHour); // the first Friday's
	const auto After = [&Data, Payday](EBoss Boss, int Weeks, FCents* OutWages)
	{
		FCrew Crew = NewCrew(Data, 1, At(1, 7));
		const int Kai = HireOne(Crew, Data, "Kai", InPerson, CornerBlock);
		Edit(Crew, Kai).Xp = 200.f; // three levels better than when he started
		Edit(Crew, Kai).Loyalty = 60.f;
		const FCents Old = FindWorker(Crew, Kai)->Wage;
		FRun Run;
		*OutWages = 0;
		for (int Week = 0; Week < Weeks; ++Week)
		{
			const FMinute Friday = Payday + static_cast<FMinute>(Week) * DaysPerWeek * MinutesPerDay;
			// The raise he asked for goes in an hour before wages fall due, or a day after...
			RunPaying(Crew, Data, Boss == EBoss::AroundPayday ? Friday - MinutesPerHour : Friday + MinutesPerDay, Run, EPay::Cash, OutWages);
			const FCents Asking = FindWorker(Crew, Kai)->Asking;
			if (Boss != EBoss::Silent && Asking > 0)
			{
				EXPECT_TRUE(SetWage(Crew, Data, Kai, Asking) == EResult::Done, "the raise he asked for");
			}
			// ...and comes out again the same minute, or an hour after payday.
			RunPaying(Crew, Data, Boss == EBoss::AroundPayday ? Friday + MinutesPerHour : Crew.Minute, Run, EPay::Cash, OutWages);
			EXPECT_TRUE(SetWage(Crew, Data, Kai, Old) == EResult::Done, "the old wage again");
		}
		RunPaying(Crew, Data, Payday + static_cast<FMinute>(Weeks) * DaysPerWeek * MinutesPerDay - MinutesPerDay, Run, EPay::Cash, OutWages);
		return FindWorker(Crew, Kai)->Loyalty;
	};
	FCents PaidSilent = 0;
	FCents PaidSameMinute = 0;
	FCents PaidAroundPayday = 0;
	const float Ignored = After(EBoss::Silent, 8, &PaidSilent);
	const float Tricked = After(EBoss::SameMinute, 8, &PaidSameMinute);
	const float Timed = After(EBoss::AroundPayday, 8, &PaidAroundPayday);
	EXPECT_NEAR(Ignored, 60.f + 8.f * OnTime + 7.f * Ignoring, 0.01, "ignored for eight weeks: the first payday he asks, and minds the seven after");
	EXPECT_TRUE(PaidSameMinute == PaidSilent && PaidAroundPayday == PaidSilent, "a raise that lasts a minute, or two hours with no shift ending in them, costs no wages");
	EXPECT_LE(Tricked, Ignored + 0.01f, "so it leaves him no fonder of you than silence: " + SimTest::Num(Tricked) + " against " + SimTest::Num(Ignored));
	EXPECT_LE(Timed, Ignored + 0.01f, "and nor does one that is only there while payday passes: " + SimTest::Num(Timed) + " against " + SimTest::Num(Ignored));

	// A cut that still leaves them paid what they're worth costs only the cut.
	FCrew Crew = NewCrew(Data, 1, At(1, 7));
	const int Kai = HireOne(Crew, Data, "Kai", InPerson, CornerBlock);
	Edit(Crew, Kai).Loyalty = 60.f;
	const FCents Fair = FindWorker(Crew, Kai)->Wage;
	SetWage(Crew, Data, Kai, Fair * 2);
	SetWage(Crew, Data, Kai, Fair);
	const float Cut = Data.Loyalty[static_cast<int>(ELoyalty::PayCut)].Change;
	EXPECT_NEAR(FindWorker(Crew, Kai)->Loyalty, 60.f + 0.5f * Cut, 0.05, "halving a generous wage back to a fair one is a pay cut and nothing more");
	Edit(Crew, Kai).Loyalty = 60.f;
	SetWage(Crew, Data, Kai, Fair / 2);
	EXPECT_NEAR(FindWorker(Crew, Kai)->Loyalty, 60.f + 0.5f * Cut + 2.f * Ignoring, 0.05, "halving a fair one is that, and two weeks of being underpaid at once");
	Edit(Crew, Kai).Loyalty = 60.f;
	Edit(Crew, Kai).Asking = Fair; // he has asked already, and payday will go on charging for it
	SetWage(Crew, Data, Kai, Fair / 4);
	EXPECT_NEAR(FindWorker(Crew, Kai)->Loyalty, 60.f + 0.5f * Cut, 0.05, "somebody already asking is cut no free week, so a deeper cut is only a cut");

	// Lowered in four steps (a button pressed four times), it is the same two weeks once, when the wage first
	// falls under what they're worth, and not again at every step after that.
	const auto InSteps = [&Data, Fair](bool bAsking)
	{
		FCrew Stepped = NewCrew(Data, 1, At(1, 7));
		const int Who = HireOne(Stepped, Data, "Kai", InPerson, CornerBlock);
		Edit(Stepped, Who).Loyalty = 60.f;
		Edit(Stepped, Who).Asking = bAsking ? Fair : 0;
		for (int Step = 1; Step <= 4; ++Step)
		{
			SetWage(Stepped, Data, Who, Fair - Step * (Fair / 10));
		}
		return FindWorker(Stepped, Who)->Loyalty;
	};
	EXPECT_NEAR(InSteps(false), InSteps(true) + 2.f * Ignoring, 0.05, "four small cuts cost the four cuts and the two weeks once: "
		+ SimTest::Num(InSteps(false)) + " against " + SimTest::Num(InSteps(true)) + " for somebody already asking");
}

SIM_TEST("on paper: any envelope money makes it a cash week, however the week's wages are split up")
{
	FData Data = Calm();
	const FCrew Start = [&Data]
	{
		FCrew Crew = NewCrew(Data, 1, At(1, 7));
		HireOne(Crew, Data, "TrimHand");
		return Crew;
	}();
	const int Trim = Start.Workers[0].Id;
	const auto Until = [&Data](FCrew& Crew, FMinute Minute)
	{
		FRun Run;
		AdvanceTo(Crew, Data, Minute, Run.Events, Run.Signals);
	};
	const auto Give = [&Data, Trim](FCrew& Crew, FCents Cents, EPay How)
	{
		FCents Paid = 0;
		FCents Tax = 0;
		EXPECT_TRUE(Pay(Crew, Data, Trim, Cents, How, Paid, Tax) == EResult::Done, "the payment goes through");
	};
	const auto OnPaper = [Trim](FCrew& Crew) { return FindWorker(Crew, Trim)->bOnPayroll; };
	const auto Due = [Trim](FCrew& Crew) { return FindWorker(Crew, Trim)->Due; };
	const auto Earned = [Trim](FCrew& Crew) { return FindWorker(Crew, Trim)->Earned; };

	FCrew Week = Start;
	Until(Week, At(5, 19));
	EXPECT_GT(Due(Week), 1, "a week's wages have fallen due");

	FCrew CashFirst = Week;
	Give(CashFirst, Due(CashFirst) - 1, EPay::Cash);
	Give(CashFirst, 1, EPay::Payroll);
	EXPECT_TRUE(!OnPaper(CashFirst), "one cent through payroll after the envelope is no job");

	FCrew CentFirst = Week;
	Give(CentFirst, 1, EPay::Payroll);
	EXPECT_TRUE(!OnPaper(CentFirst), "nor is one cent with the rest still owed");
	Give(CentFirst, Due(CentFirst), EPay::Cash);
	EXPECT_TRUE(!OnPaper(CentFirst), "nor before the envelope");

	FCrew Books = Week;
	Give(Books, Due(Books) / 2, EPay::Payroll);
	Give(Books, Due(Books), EPay::Payroll);
	EXPECT_TRUE(OnPaper(Books), "a whole week through payroll, in two pieces, is a job");

	// The week after a cash week.
	FCrew Next = CashFirst;
	Until(Next, At(8, 20));
	EXPECT_GT(Earned(Next), 1, "a shift into the next week");
	FCrew Ahead = Next;
	Give(Ahead, 1, EPay::Payroll);
	EXPECT_TRUE(!OnPaper(Ahead), "a cent paid ahead doesn't undo last week's envelope");
	FCrew AllAhead = Next;
	Until(AllAhead, At(12, 17));
	SetSchedule(AllAhead, Data, Trim, 10, 0); // Friday's shift would end as the week does, so it's called off
	Give(AllAhead, Earned(AllAhead), EPay::Payroll);
	Until(AllAhead, At(12, 19));
	EXPECT_TRUE(Due(AllAhead) == 0 && OnPaper(AllAhead), "a week paid ahead through payroll is a job once it closes");
	Until(Next, At(12, 19));
	FCrew Cent = Next;
	Give(Cent, 1, EPay::Payroll);
	EXPECT_TRUE(!OnPaper(Cent), "a cent of the new week, with the rest held back, is no job");
	Give(Next, Due(Next), EPay::Payroll);
	EXPECT_TRUE(OnPaper(Next), "the next week all through payroll is");

	// An envelope toward the week in hand counts against the books for last week.
	FCrew Mixed = Week;
	Until(Mixed, At(8, 20));
	Give(Mixed, Due(Mixed), EPay::Payroll);
	EXPECT_TRUE(OnPaper(Mixed), "last week was all on the books");
	Give(Mixed, 1, EPay::Cash);
	EXPECT_TRUE(!OnPaper(Mixed), "until an envelope comes out");
	Give(Mixed, 1, EPay::Payroll);
	EXPECT_TRUE(!OnPaper(Mixed), "and a cent after it doesn't put it back");
	Until(Mixed, At(12, 19));
	Give(Mixed, Due(Mixed), EPay::Payroll);
	EXPECT_TRUE(!OnPaper(Mixed), "that week had cash in it");
	Until(Mixed, At(19, 19));
	Give(Mixed, Due(Mixed), EPay::Payroll);
	EXPECT_TRUE(OnPaper(Mixed), "the one after didn't");
}

SIM_TEST("payroll: a wage paid in tiny pieces never costs less tax than the same wage paid at once")
{
	const FData Data = Calm();
	const auto TaxOn = [&Data](FCents Piece, FCents* OutPaid)
	{
		FCrew Crew = NewCrew(Data, 1, At(1, 7));
		const int Kai = HireOne(Crew, Data, "Kai", InPerson, CornerBlock);
		Edit(Crew, Kai).Due = 124000;
		FCents Paid = 0;
		FCents Tax = 0;
		for (int Guard = 0; Guard < 200000 && FindWorker(Crew, Kai)->Due > 0; ++Guard)
		{
			FCents PaidNow = 0;
			FCents TaxNow = 0;
			EXPECT_TRUE(Pay(Crew, Data, Kai, Piece, EPay::Payroll, PaidNow, TaxNow) == EResult::Done, "a payroll payment goes through");
			Paid += PaidNow;
			Tax += TaxNow;
		}
		*OutPaid = Paid;
		return Tax;
	};
	FCents PaidAtOnce = 0;
	FCents PaidInPieces = 0;
	const FCents AtOnce = TaxOn(124000, &PaidAtOnce);
	EXPECT_TRUE(PaidAtOnce == 124000 && AtOnce == 9920, "8% of $1,240.00 is $99.20: " + std::to_string(AtOnce));
	for (const FCents Piece : { 1, 6, 7, 18, 31, 99, 1000, 12345 })
	{
		const FCents InPieces = TaxOn(Piece, &PaidInPieces);
		EXPECT_TRUE(PaidInPieces == 124000, "the whole wage is paid");
		EXPECT_GE(InPieces, AtOnce, "in pieces of " + std::to_string(Piece) + " cents the tax is no less");
	}
	// Whole dollars, as the game pays them, cost exactly the table's percentage.
	FCents Paid = 0;
	EXPECT_TRUE(TaxOn(100, &Paid) == 9920 && TaxOn(2500, &Paid) == 9920, "dollar by dollar it's still $99.20");
}

SIM_TEST("a manager does the job only on the days they work: no shifts, no watching, no hiring for you, and no pay dodged by a changed schedule")
{
	const FData Data = Calm();
	FCrew Crew = NewCrew(Data, 1, At(1, 7));
	const int Kai = HireOne(Crew, Data, "Kai", InPerson, CornerBlock);
	Teach(Crew, Data, Kai, 1000.f);
	EXPECT_TRUE(Promote(Crew, Data, Kai) == EResult::Done, "Kai manages");
	const int StartHour = FindWorker(Crew, Kai)->ShiftStartHour;
	EXPECT_TRUE(HasManager(Crew) && !ManagerAtWork(Crew, Data), "promoted at seven, he isn't at work before his first shift");
	int Unseen = 0;
	EXPECT_TRUE(Hire(Crew, Data, Update2Load().HireRow("TrimHand"), 0, GrowHouse, AnyPay, Unseen) == EResult::NobodyToHire, "so nobody can hire for you yet");
	FRun Run;
	AdvanceTo(Crew, Data, At(1, StartHour), Run.Events, Run.Signals);
	EXPECT_TRUE(ManagerAtWork(Crew, Data), "from the hour his shift begins he is");
	EXPECT_TRUE(Hire(Crew, Data, Update2Load().HireRow("TrimHand"), 0, GrowHouse, AnyPay, Unseen) == EResult::Done, "and can hire somebody who never meets you");
	AdvanceTo(Crew, Data, At(2, StartHour) - 1, Run.Events, Run.Signals);
	EXPECT_TRUE(ManagerAtWork(Crew, Data), "for a day from the start of a shift");
	AdvanceTo(Crew, Data, At(6, StartHour) - 1, Run.Events, Run.Signals);
	EXPECT_TRUE(ManagerAtWork(Crew, Data), "all through a Monday-to-Friday week");
	AdvanceTo(Crew, Data, At(6, StartHour), Run.Events, Run.Signals);
	EXPECT_TRUE(!ManagerAtWork(Crew, Data), "and not on Saturday, a day off");

	// No work days: on the crew, never paid, and of no use as a manager.
	FCrew Ghost = NewCrew(Data, 1, At(1, 7));
	const int Boss = HireOne(Ghost, Data, "Kai", InPerson, CornerBlock);
	Teach(Ghost, Data, Boss, 1000.f);
	Promote(Ghost, Data, Boss);
	EXPECT_TRUE(SetSchedule(Ghost, Data, Boss, StartHour, 0) == EResult::Done, "a schedule with no work days");
	FRun GhostRun;
	for (int Day = 1; Day <= 14; ++Day)
	{
		AdvanceTo(Ghost, Data, At(Day, 12), GhostRun.Events, GhostRun.Signals);
		EXPECT_TRUE(HasManager(Ghost) && !ManagerAtWork(Ghost, Data), "holds the job, does none of it");
		EXPECT_TRUE(Hire(Ghost, Data, Update2Load().HireRow("TrimHand"), 0, GrowHouse, AnyPay, Unseen) == EResult::NobodyToHire, "and hires nobody for you");
	}
	EXPECT_TRUE(FindWorker(Ghost, Boss)->Earned + FindWorker(Ghost, Boss)->Due == 0, "he's owed nothing, having worked nothing");

	// His hours can't be changed under him: the others have had his day since it began, so it's worked and paid.
	FCrew Dodge = NewCrew(Data, 1, At(1, 7));
	const int Him = HireOne(Dodge, Data, "Kai", InPerson, CornerBlock);
	Teach(Dodge, Data, Him, 1000.f);
	Promote(Dodge, Data, Him);
	FRun DodgeRun;
	AdvanceTo(Dodge, Data, At(1, StartHour + 2), DodgeRun.Events, DodgeRun.Signals);
	EXPECT_TRUE(ManagerAtWork(Dodge, Data) && OnShift(Dodge, Data, *FindWorker(Dodge, Him)), "two hours into his shift");
	const FCents Wage = FindWorker(Dodge, Him)->Wage;
	EXPECT_TRUE(SetSchedule(Dodge, Data, Him, StartHour + 1, 0b0011111) == EResult::NotNow, "another hour would call today's shift off: not while he's at it");
	EXPECT_TRUE(SetSchedule(Dodge, Data, Him, StartHour, 0) == EResult::NotNow, "and nor would taking today away");
	EXPECT_TRUE(SetSchedule(Dodge, Data, Him, StartHour, 0b0000001) == EResult::Done, "other days off are fine: today's shift goes on");
	EXPECT_TRUE(ManagerAtWork(Dodge, Data) && OnShift(Dodge, Data, *FindWorker(Dodge, Him)), "so he's still at work");
	AdvanceTo(Dodge, Data, At(1, 23), DodgeRun.Events, DodgeRun.Signals);
	EXPECT_TRUE(FindWorker(Dodge, Him)->Earned == Wage, "and paid for the day the others had him");
	EXPECT_TRUE(SetSchedule(Dodge, Data, Him, StartHour + 1, 0) == EResult::Done, "after the shift, his hours are yours to change");
	EXPECT_TRUE(!ManagerAtWork(Dodge, Data), "and with no shifts ahead or behind that count, he's off the job");
	// Anyone else's shift is the work they hand in at its end, so theirs can still be called off, unpaid.
	const int Trim = HireOne(Dodge, Data, "TrimHand");
	AdvanceTo(Dodge, Data, At(2, FindWorker(Dodge, Trim)->ShiftStartHour + 2), DodgeRun.Events, DodgeRun.Signals);
	EXPECT_TRUE(SetSchedule(Dodge, Data, Trim, FindWorker(Dodge, Trim)->ShiftStartHour, 0) == EResult::Done, "a trimmer sent home");
	AdvanceTo(Dodge, Data, At(3, 7), DodgeRun.Events, DodgeRun.Signals);
	EXPECT_TRUE(FindWorker(Dodge, Trim)->Earned == 0, "hands nothing in and earns nothing");
}

SIM_TEST("who steals: a manager with no shifts keeps nobody honest")
{
	FData Data = Update2();
	Data.Rules.QuitChancePerDay = 0.f;
	Data.Rules.TalkChancePerDay = 0.f;
	Data.Rules.LoyaltyDriftPerWeek = 0.f;
	for (FLoyaltyRow& Row : Data.Loyalty)
	{
		Row = FLoyaltyRow{}; // the same loyalty throughout, so only the manager differs
	}
	const auto Taken = [&Data](int Manager) // 0: none, 1: Monday to Friday, 2: no work days
	{
		double Total = 0.0;
		for (std::uint64_t Seed = 1; Seed <= 40; ++Seed)
		{
			FCrew Crew = NewCrew(Data, Seed, At(1, 7));
			const int Trim = HireOne(Crew, Data, "TrimHand");
			if (Manager != 0)
			{
				const int Boss = HireOne(Crew, Data, "Wren");
				EXPECT_TRUE(Promote(Crew, Data, Boss) == EResult::Done, "Wren can manage");
				if (Manager == 2)
				{
					SetSchedule(Crew, Data, Boss, FindWorker(Crew, Boss)->ShiftStartHour, 0);
				}
			}
			FRun Run;
			RunPaying(Crew, Data, At(90), Run);
			Total += FindWorker(Crew, Trim) != nullptr ? FindWorker(Crew, Trim)->Skimmed : 0.f;
		}
		return Total;
	};
	const double Alone = Taken(0);
	const double Watched = Taken(1);
	const double Ghost = Taken(2);
	EXPECT_LT(Watched, 0.7 * Alone, "a manager who works keeps stealing down: " + SimTest::Num(Watched) + " against " + SimTest::Num(Alone));
	EXPECT_NEAR(Ghost, Alone, 0.001, "one who never works changes nothing: " + SimTest::Num(Ghost) + " against " + SimTest::Num(Alone));
}

SIM_TEST("on paper: a cent ahead of a first payday is no job, a job that stops paying is none, and a held worker's prepaid week counts")
{
	FData Data = Calm();
	FCrew Crew = NewCrew(Data, 1, At(1, 7));
	HireOne(Crew, Data, "TrimHand");
	const int Trim = Crew.Workers[0].Id;
	const auto Until = [&Data, &Crew](FMinute Minute)
	{
		FRun Run;
		AdvanceTo(Crew, Data, Minute, Run.Events, Run.Signals);
	};
	const auto Give = [&Data, &Crew, Trim](FCents Cents, EPay How)
	{
		FCents Paid = 0;
		FCents Tax = 0;
		EXPECT_TRUE(Pay(Crew, Data, Trim, Cents, How, Paid, Tax) == EResult::Done, "the payment goes through");
	};
	Until(At(1, 19));
	Give(1, EPay::Payroll);
	EXPECT_TRUE(!FindWorker(Crew, Trim)->bOnPayroll, "one cent ahead of the first payday is no job on paper");
	Until(At(5, 19));
	Give(FindWorker(Crew, Trim)->Due, EPay::Payroll);
	EXPECT_TRUE(FindWorker(Crew, Trim)->bOnPayroll, "a week's wages all through payroll are");
	Until(At(15, 19));
	EXPECT_TRUE(!FindWorker(Crew, Trim)->bOnPayroll, "a job that stops paying is none");

	FCrew Held = NewCrew(Data, 1, At(1, 7));
	HireOne(Held, Data, "TrimHand");
	const int Inside = Held.Workers[0].Id;
	FRun Run;
	AdvanceTo(Held, Data, At(8, 19), Run.Events, Run.Signals);
	FCents Paid = 0;
	FCents Tax = 0;
	EXPECT_TRUE(Pay(Held, Data, Inside, FindWorker(Held, Inside)->Due, EPay::Cash, Paid, Tax) == EResult::Done, "the first week is cash");
	EXPECT_TRUE(Pay(Held, Data, Inside, FindWorker(Held, Inside)->Earned, EPay::Payroll, Paid, Tax) == EResult::Done, "the next is paid ahead on the books");
	ArrestWorker(Held, Data, Inside, 10, 0.f, Run.Events, Run.Signals);
	AdvanceTo(Held, Data, At(13, 19), Run.Events, Run.Signals);
	EXPECT_TRUE(FindWorker(Held, Inside)->bOnPayroll, "held over payday, the week paid on the books still counts");
}
