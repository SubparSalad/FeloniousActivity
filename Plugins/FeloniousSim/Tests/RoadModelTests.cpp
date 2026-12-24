// Automated tests for the road: vehicles, deliveries and traffic stops. They read
// the real data tables in Data/Road, so they also check that the tuned numbers play
// the way docs/design/vehicles.md wants: nobody is stopped without a reason they could
// have known, careful driving keeps you off the case file, "no" is never held
// against you, and a bag left on the seat is the costliest mistake on the road.
// Run them with: bash Tools/test-sim.sh

#include "CaseData.h"
#include "CrewData.h"
#include "EconomyData.h"
#include "HeatData.h"
#include "RoadData.h"
#include "TestFramework.h"

#include "Case/CaseModel.h"
#include "Economy/EconomyModel.h"
#include "Heat/HeatModel.h"
#include "Road/RoadCase.h"
#include "Road/RoadModel.h"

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

using namespace RoadSim;

// Saves copy the road as it is, so it must stay plain data.
static_assert(std::is_trivially_copyable_v<FRoad>, "FRoad must stay plain data so saves can copy it");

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

	const SimTest::FRoadDataLoad& RoadLoad(const char* Row = "Stage3")
	{
		static const SimTest::FRoadDataLoad Third = SimTest::LoadRoadData(Root() + "/Data", "Stage3");
		static const SimTest::FRoadDataLoad First = SimTest::LoadRoadData(Root() + "/Data", "Update1");
		return std::string(Row) == "Stage3" ? Third : First;
	}

	const FData& Stage3()
	{
		return RoadLoad().Data;
	}

	constexpr int Driver = 0; // the solo player
	constexpr FCents Dollar = 100;

	// Midnight at the start of a day, or an hour of it.
	FMinute At(int Day, int Hour = 0, int Minute = 0)
	{
		return static_cast<FMinute>(Day - 1) * MinutesPerDay + static_cast<FMinute>(Hour) * MinutesPerHour + Minute;
	}
	constexpr int Noon = 12;
	constexpr int Midnight = 23; // an hour the tables call night

	// The tests' own dice, so a test's choices never touch the model's.
	struct FDice
	{
		std::uint64_t State;

		std::uint64_t Next()
		{
			std::uint64_t Value = (State += 0x9E3779B97F4A7C15ull);
			Value = (Value ^ (Value >> 30)) * 0xBF58476D1CE4E5B9ull;
			Value = (Value ^ (Value >> 27)) * 0x94D049BB133111EBull;
			return Value ^ (Value >> 31);
		}
		double Share() { return static_cast<double>(Next() >> 11) / 9007199254740992.0; }
		bool Roll(double Chance) { return Share() < Chance; }
		int Below(int Count) { return static_cast<int>(Share() * Count); }
	};

	// Seeds for tests that count over thousands of games. The model's stream is fair
	// within a game, but the same roll in neighboring seeds isn't quite independent.
	std::uint64_t SeedFor(int Index)
	{
		return FDice{ static_cast<std::uint64_t>(Index) }.Next();
	}

	// The real numbers with the officers' dice taken out: whoever sees a reason acts
	// on it, nobody hands out warnings, nobody looks after a "no", and nobody asks to
	// look unless a test turns that on.
	FData Strict(const FData& From = Stage3())
	{
		FData Data = From;
		for (FReasonRow& Reason : Data.Reasons)
		{
			Reason.ChanceDay = 1.f;
			Reason.ChanceNight = 1.f;
		}
		Data.Rules.WarningChance = 0.f;
		Data.Rules.OverstepChance = 0.f;
		Data.Rules.SuspicionStart = 0.f;
		Data.Rules.NightSuspicion = 0.f;
		Data.Rules.KnownSuspicion = 0.f;
		Data.Rules.FumbleSuspicion = 0.f;
		return Data;
	}

	// The same, with an officer who always asks to look.
	FData Nosy(const FData& From = Stage3())
	{
		FData Data = Strict(From);
		Data.Rules.SuspicionStart = 100.f;
		return Data;
	}

	int Buy(FRoad& Road, const FData& Data, const char* Row)
	{
		int Vehicle = 0;
		EXPECT_TRUE(AddVehicle(Road, Data, Driver, RoadLoad("Update1").VehicleRow(Row), Vehicle) == EResult::Done && Vehicle > 0, std::string("buying ") + Row + " works");
		return Vehicle;
	}

	// A new road at this minute with one vehicle on it.
	FRoad RoadWith(const FData& Data, const char* Row, int& OutVehicle, FMinute Minute = At(1, Noon), std::uint64_t Seed = 7)
	{
		FRoad Road = NewRoad(Data, Seed, Minute);
		OutVehicle = Buy(Road, Data, Row);
		return Road;
	}

	FVehicle& Edit(FRoad& Road, int Id)
	{
		for (FVehicle& Vehicle : Road.Vehicles)
		{
			if (Vehicle.Id == Id)
			{
				return Vehicle;
			}
		}
		static FVehicle Nothing;
		EXPECT_TRUE(false, "vehicle " + std::to_string(Id) + " exists");
		return Nothing;
	}

	FHeld& In(FLoad& Load, EPlace Place)
	{
		return Load.At[static_cast<int>(Place)];
	}

	FLoad Carry(EPlace Place, float Grams, float ProofGrams = 0.f)
	{
		FLoad Load;
		In(Load, Place).Grams = Grams;
		In(Load, Place).ProofGrams = ProofGrams;
		return Load;
	}

	// What an officer sees of someone in this vehicle who is doing nothing wrong.
	FSeen Passing(int Vehicle)
	{
		FSeen Seen;
		Seen.Vehicle = Vehicle;
		return Seen;
	}

	FSeen OnThePhone(int Vehicle)
	{
		FSeen Seen = Passing(Vehicle);
		Seen.bPhoneInHand = true;
		return Seen;
	}

	int Row(const char* Answer)
	{
		const int Index = RoadLoad("Update1").AnswerRow(Answer);
		EXPECT_TRUE(Index >= 0, std::string("DT_StopAnswers has ") + Answer);
		return Index;
	}

	struct FWords
	{
		const char* Why = "Why_NoIdea";
		const char* Where = "Where_Home";
		const char* Look = "Look_No";
		EReason Named = EReason::Count;
		int Level = 0;
	};

	// Plays a stop that has begun to its end.
	FStopEnd Finish(FRoad& Road, const FData& Data, const FLoad& Load, const FWords& Words = {}, bool bFumbled = false)
	{
		FStopEnd End;
		EXPECT_TRUE(OfficerArrives(Road, Data, Driver, Load, bFumbled, End) == EResult::Done, "the officer comes to the window");
		for (int Question = 0; !End.bOver && Question < QuestionCount; ++Question)
		{
			const EStep Step = Road.Travelers[Driver].Stop.Step;
			const char* Say = Step == EStep::Why ? Words.Why : (Step == EStep::Where ? Words.Where : Words.Look);
			EXPECT_TRUE(Answer(Road, Data, Driver, Row(Say), Words.Named, Words.Level, End) == EResult::Done, std::string("saying ") + Say);
		}
		EXPECT_TRUE(End.bOver, "the stop ends after three questions at most");
		return End;
	}

	// Stops the player for a phone in the hand, unless Seen says otherwise, and plays it to the end.
	FStopEnd StopFor(FRoad& Road, const FData& Data, const FSeen& Seen, const FLoad& Load, const FWords& Words = {}, bool bFumbled = false)
	{
		EXPECT_TRUE(MeetPatrol(Road, Data, Driver, Seen), "the patrol car pulls them over");
		return Finish(Road, Data, Load, Words, bFumbled);
	}

	std::string Describe(const FEvents& Events)
	{
		std::string Text;
		for (const FEvent& Event : Events)
		{
			char Line[160];
			std::snprintf(Line, sizeof Line, "%d@%lld o%d c%d v%d r%d;", static_cast<int>(Event.Type), static_cast<long long>(Event.Minute), Event.Order,
				Event.Customer, Event.Vehicle, static_cast<int>(Event.Reason));
			Text += Line;
		}
		return Text;
	}

	std::string Describe(const FRoad& Road)
	{
		char Line[400];
		std::snprintf(Line, sizeof Line, "%lld:%llu:%d|", static_cast<long long>(Road.Minute), static_cast<unsigned long long>(Road.RandomState), Road.NextVehicle);
		std::string Text = Line;
		for (const FVehicle& Vehicle : Road.Vehicles)
		{
			std::snprintf(Line, sizeof Line, "v%d r%d b%u m%.9g t%lld n%d", Vehicle.Id, Vehicle.Row, Vehicle.Broken, Vehicle.Meters,
				static_cast<long long>(Vehicle.TagUntil), Vehicle.InNameOf);
			Text += Line;
			for (const double Distance : Vehicle.BreaksAt)
			{
				std::snprintf(Line, sizeof Line, " %.9g", Distance);
				Text += Line;
			}
			Text += ";";
		}
		for (const FDelivery& Delivery : Road.Deliveries)
		{
			std::snprintf(Line, sizeof Line, "d%d c%d p%u %lld-%lld s%d;", Delivery.Order, Delivery.Customer, Delivery.Place,
				static_cast<long long>(Delivery.From), static_cast<long long>(Delivery.Until), static_cast<int>(Delivery.State));
			Text += Line;
		}
		for (const FTraveler& Traveler : Road.Travelers)
		{
			const FStop& Stop = Traveler.Stop;
			std::snprintf(Line, sizeof Line, "p%d l%lld h%d l%d s%d d%d n%lld k%lld [%d %d %u %u v%d %lld %.9g %d%d%d];", Traveler.bOut ? 1 : 0,
				static_cast<long long>(Traveler.LeftAt), Traveler.Handed, Traveler.Late, Traveler.Stops, Traveler.bDrove ? 1 : 0,
				static_cast<long long>(Traveler.NoStopBefore), static_cast<long long>(Traveler.NoKnownStopBefore), static_cast<int>(Stop.Step),
				static_cast<int>(Stop.Reason), Stop.Reasons, Stop.OnTicket, Stop.Vehicle, static_cast<long long>(Stop.Minutes),
				static_cast<double>(Stop.Suspicion), Stop.bSuspect ? 1 : 0, Stop.bNamedIt ? 1 : 0, Stop.bPattedDown ? 1 : 0);
			Text += Line;
			std::snprintf(Line, sizeof Line, "t%u", Traveler.Ticketed);
			Text += Line;
			for (const FHeld& Held : Stop.Load.At)
			{
				std::snprintf(Line, sizeof Line, " %.9g %.9g %lld %d", static_cast<double>(Held.Grams), static_cast<double>(Held.ProofGrams),
					static_cast<long long>(Held.Cash), Held.bTools ? 1 : 0);
				Text += Line;
			}
		}
		return Text;
	}

	// The case file at stage 3, with every seized item's paperwork in order, so a
	// test about a stop isn't about the lab's luck.
	const CaseSim::FData& Police()
	{
		static const CaseSim::FData Tidy = []
		{
			CaseSim::FData Data = SimTest::LoadCaseData(Root() + "/Data", "Stage3").Data;
			Data.Rules.SkippedStepChance = 0.f;
			Data.Rules.CustodyGapChance = 0.f;
			return Data;
		}();
		return Tidy;
	}
	const CaseSim::FLink You{ CaseSim::ELinkKind::Person, 1 };
	const CaseSim::FLink Home{ CaseSim::ELinkKind::Place, 7 };

	CaseSim::FCase NewFile(FMinute Minute = At(1, Noon))
	{
		return CaseSim::NewCase(Police(), 5, You, Home, Minute);
	}

	// Two sales to an undercover officer, with the lab still to answer: enough to be
	// suspected, not yet enough to be arrested.
	CaseSim::FCase Suspected(FMinute Minute = At(1, Noon))
	{
		CaseSim::FCase Case = NewFile(Minute);
		CaseSim::RecordUndercoverBuy(Case, Police(), 14.f, 168 * Dollar, Home);
		CaseSim::RecordUndercoverBuy(Case, Police(), 14.f, 168 * Dollar, Home);
		EXPECT_TRUE(CaseSim::LineFor(CaseSim::Strength(Case, Police()), Police()) == CaseSim::ELine::ReasonableSuspicion, "two buys are suspicion");
		return Case;
	}
}

// ---------------------------------------------------------------------------
// The data tables

SIM_TEST("the road tables load for every release: every place, reason, answer and vehicle in them is one the road model knows")
{
	for (const char* Release : { "Stage3", "Update1" })
	{
		for (const std::string& Problem : RoadLoad(Release).Problems)
		{
			EXPECT_TRUE(false, std::string(Release) + ": " + Problem);
		}
		EXPECT_TRUE(RoadLoad(Release).Data.Rules.bEnabled, std::string(Release) + " switches the road on");
	}
	const FData& First = RoadLoad("Update1").Data;
	EXPECT_TRUE(!Stage3().Places[static_cast<int>(EPlace::Compartment)].bActive && First.Places[static_cast<int>(EPlace::Compartment)].bActive,
		"the compartment arrives in update 1");
	EXPECT_TRUE(!Stage3().Reasons[static_cast<int>(EReason::Checkpoint)].bActive && First.Reasons[static_cast<int>(EReason::Checkpoint)].bActive,
		"and so does the checkpoint");
	EXPECT_TRUE(Stage3().Rules.DogLimitGrams == 0.f && First.Rules.DogLimitGrams > 0.f, "and the dog");
	for (const char* Name : { "Bike", "Sedan_Private", "Sedan_Dealer" })
	{
		const int Index = RoadLoad().VehicleRow(Name);
		EXPECT_TRUE(Index >= 0 && Stage3().Vehicles[Index].bActive, std::string("stage 3 has ") + Name);
	}
	EXPECT_NEAR(Stage3().Rules.MinutesPerRealSecond, 0.5, 1e-6, "a 48-minute day gives half an in-game minute a second");
}

SIM_TEST("the data check (Tools/check-data.py) knows the same places, reasons, kinds, questions and effects as the road model, in the same order")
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
		int Index = 0;
		for (auto Match = std::sregex_iterator(Body.begin(), Body.end(), Quoted); Match != std::sregex_iterator(); ++Match, ++Index)
		{
			EXPECT_TRUE(Index < Count && (*Match)[1] == Names[Index], List + ": " + (*Match)[1].str() + " is where the road model has it");
		}
		EXPECT_TRUE(Index == Count, List + " has " + std::to_string(Index) + " names, the road model " + std::to_string(Count));
	};
	Same("ROAD_PLACES", PlaceNames, PlaceCount);
	Same("ROAD_REASONS", ReasonNames, ReasonCount);
	Same("ROAD_KINDS", KindNames, KindCount);
	Same("ROAD_APPLIES", AppliesNames, AppliesCount);
	Same("ROAD_QUESTIONS", QuestionNames, QuestionCount);
	Same("ROAD_EFFECTS", EffectNames, EffectCount);
	EXPECT_TRUE(Checker.find("\nMAX_STOP_ANSWERS = " + std::to_string(MaxAnswers) + "\n") != std::string::npos, "MAX_STOP_ANSWERS matches the road model");
	EXPECT_TRUE(Checker.find("\nMAX_VEHICLE_ROWS = " + std::to_string(MaxVehicleRows) + "\n") != std::string::npos, "MAX_VEHICLE_ROWS matches the road model");
}

SIM_TEST("broken road data is refused in plain words: a chance that isn't a number, a question with no answer, no way to say no, a bike with a tag")
{
	const auto Problems = [](const FData& Data) { return ValidateData(Data, [](const char*, const char*) {}); };
	EXPECT_TRUE(Problems(Stage3()) == 0 && Problems(RoadLoad("Update1").Data) == 0, "the real tables pass");
	FData Broken = Stage3();
	Broken.Rules.OverstepChance = std::numeric_limits<float>::quiet_NaN();
	EXPECT_TRUE(Problems(Broken) == 1, "a chance that isn't a number");
	FData Silent = Stage3();
	FData Trapped = Stage3();
	for (int Index = 0; Index < Silent.AnswerCount; ++Index)
	{
		Silent.Answers[Index].bActive = Silent.Answers[Index].Question != EQuestion::Where;
		Trapped.Answers[Index].bActive = Trapped.Answers[Index].Effect != EEffect::Refuses;
	}
	EXPECT_TRUE(Problems(Silent) == 1, "a question nobody can answer would leave the player stuck");
	EXPECT_TRUE(Problems(Trapped) == 1, "anyone can say no to a search");
	FData Tagged = Stage3();
	Tagged.Vehicles[RoadLoad().VehicleRow("Bike")].TagDays = 30;
	EXPECT_TRUE(Problems(Tagged) == 1, "a bike has no tag to run out");
	FData Forever = Stage3();
	Forever.Reasons[static_cast<int>(EReason::BrokenTailLight)].ChancePerKm = 0.f;
	EXPECT_TRUE(Problems(Forever) == 1, "a fault that never happens");
	FData Safe = RoadLoad("Update1").Data;
	Safe.Places[static_cast<int>(EPlace::Compartment)].FindChance = 0.f;
	EXPECT_TRUE(Problems(Safe) == 1, "nowhere is safe forever");
}

SIM_TEST("what the road teaches and what regulars make of it exist in the tables: practice sources, trust events, and the calm answer's milestone")
{
	const SimTest::FCsvTable Practice = SimTest::ReadCsv(Root() + "/Data/Progression/DT_SkillXp.csv");
	for (const char* Source : { CleanRunPractice, DriveStopPractice, AnyStopPractice })
	{
		const bool bFound = std::any_of(Practice.Rows.begin(), Practice.Rows.end(),
			[&](const std::vector<std::string>& Entry) { return SimTest::Cell(Practice, Entry, "Source") == Source; });
		EXPECT_TRUE(bFound, std::string("DT_SkillXp has practice for ") + Source);
	}
	const SimTest::FCsvTable Trust = SimTest::ReadCsv(Root() + "/Data/Economy/DT_TrustEvents.csv");
	for (const EArrival Arrival : { EArrival::OnTime, EArrival::Late, EArrival::Missed })
	{
		EconomySim::ETrustEvent Event = EconomySim::ETrustEvent::None;
		EXPECT_TRUE(EconomySim::FindTrustEvent(TrustEventName(Arrival), Event) && Event != EconomySim::ETrustEvent::None,
			std::string("the regulars' memory knows ") + TrustEventName(Arrival));
		EXPECT_TRUE(SimTest::CrewDataDetail::FindRow(Trust, TrustEventName(Arrival)) != nullptr, std::string("DT_TrustEvents has ") + TrustEventName(Arrival));
	}
	for (const EArrival Arrival : { EArrival::NotExpected, EArrival::TooEarly, EArrival::Count })
	{
		EXPECT_TRUE(std::string(TrustEventName(Arrival)) == "None", "nobody minds what never happened");
	}
}

// ---------------------------------------------------------------------------
// Switched off before stage 3

SIM_TEST("there is no road in either one-room demo preset: their RoadRules is None, so the road loads switched off")
{
	for (const char* Preset : { "VersionOne", "FullDemo" })
	{
		const SimTest::FRoadDataLoad Demo = SimTest::LoadRoadDataForPreset(Root() + "/Data", Preset);
		EXPECT_TRUE(Demo.RulesRow == "None", std::string(Preset) + "'s RoadRules is None, not " + Demo.RulesRow);
		EXPECT_TRUE(Demo.Problems.empty() && !Demo.Data.Rules.bEnabled, std::string(Preset) + " loads with the road off");
	}
	const std::string Rules = ReadText(Root() + "/Plugins/FeloniousSim/Source/FeloniousSim/Public/Core/GameRulesRow.h");
	EXPECT_TRUE(Rules.find("FName RoadRules;") != std::string::npos, "the Unreal game rules row has the RoadRules switch");
}

SIM_TEST("switched off, every road call says so and changes nothing, even with the tables loaded")
{
	FData Tables = Stage3();
	Tables.Rules.bEnabled = false;
	for (const FData& Data : { FData{}, Tables })
	{
		FRoad Road = NewRoad(Data, 99, At(3));
		FEvents Events;
		int Vehicle = 5;
		FCents Cost = 1;
		int Minutes = 1;
		EArrival Arrival = EArrival::OnTime;
		FStopEnd End;
		End.bOver = true;
		FSeen Seen = OnThePhone(1);
		Seen.bSuspect = true;
		EXPECT_TRUE(AddVehicle(Road, Data, Driver, 1, Vehicle) == EResult::Off && Vehicle == 0 && RemoveVehicle(Road, Data, 1) == EResult::Off, "no cars");
		EXPECT_TRUE(Drive(Road, Data, Driver, 1, 5000.f, Events) == EResult::Off && Fix(Road, Data, Driver, 1, EReason::BrokenTailLight, Cost, Minutes) == EResult::Off
			&& Cost == 0 && Minutes == 0, "no driving, nothing to fix");
		EXPECT_TRUE(AddDelivery(Road, Data, 1, 0, 3, At(3, 5), 2.f) == EResult::Off && HandOver(Road, Data, Driver, 1) == EArrival::NotExpected
			&& CallOff(Road, Data, 1, Arrival) == EResult::Off && Arrival == EArrival::NotExpected && WaitingCount(Road) == 0, "no deliveries");
		EXPECT_TRUE(LeaveHome(Road, Data, Driver) == EResult::Off && ComeHome(Road, Data, Driver, false).Result == EResult::Off, "no runs");
		EXPECT_TRUE(ReasonsNow(Road, Data, Driver, Seen) == 0 && WrongWith(Road, Data, 1) == 0 && !MeetPatrol(Road, Data, Driver, Seen), "no stops");
		EXPECT_TRUE(OfficerArrives(Road, Data, Driver, Carry(EPlace::OnYou, 50.f), true, End) == EResult::Off && !End.bOver, "no officer");
		End.bOver = true;
		EXPECT_TRUE(Answer(Road, Data, Driver, 0, EReason::Count, 0, End) == EResult::Off && !End.bOver, "no questions");
		EXPECT_TRUE(SmellAtWindow(Data, Carry(EPlace::OnYou, 50.f), false) == 0.f && RoomGrams(Data, EPlace::OnYou, -1) == 0.f
			&& PatrolsMet(Data, 4.f, 100.f, 12.f) == 0.f && StopChance(Data, ~0u, 5.f, true) == 0.f, "no numbers");
		AdvanceTo(Road, Data, At(60), Events);
		EXPECT_TRUE(Events.empty(), "sixty days pass and nothing happens");
		EXPECT_TRUE(Describe(Road) == Describe(FRoad{}), "the road is still empty: " + Describe(Road).substr(0, 60));
	}
}

// ---------------------------------------------------------------------------
// Reasons to be stopped

SIM_TEST("a sound car, lights on, phone away and inside the limit gives an officer no reason by day, so there is no stop and no roll of the dice")
{
	const FData Data = Strict();
	for (const char* Name : { "Bike", "Sedan_Dealer" })
	{
		int Car = 0;
		FRoad Road = RoadWith(Data, Name, Car);
		const std::string Before = Describe(Road);
		EXPECT_TRUE(ReasonsNow(Road, Data, Driver, Passing(Car)) == 0, std::string(Name) + ": nothing to see");
		EXPECT_TRUE(!MeetPatrol(Road, Data, Driver, Passing(Car)) && Describe(Road) == Before, std::string(Name) + ": the patrol car rolls on");
	}
	FRoad Road = NewRoad(Data, 1, At(1, Midnight));
	FSeen Walking = Passing(0);
	Walking.bLightsOn = false;
	Walking.bPhoneInHand = true;
	Walking.bSpeeding = true;
	Walking.bCheckpoint = true;
	EXPECT_TRUE(ReasonsNow(Road, Data, Driver, Walking) == 0, "on foot, in the dark, texting: nobody cares");
}

SIM_TEST("every reason on its own: what gives it, what it applies to, and that nothing else comes with it")
{
	const FData Data = Strict(RoadLoad("Update1").Data);
	const auto Only = [&Data](const FRoad& Road, const FSeen& Seen, EReason Reason, const std::string& What)
	{
		const std::uint32_t Got = ReasonsNow(Road, Data, Driver, Seen);
		EXPECT_TRUE(Got == Bit(Reason), What + " gives " + ReasonNames[static_cast<int>(Reason)] + ", not bits " + std::to_string(Got));
	};
	int Car = 0;
	int Bike = 0;
	FRoad Day = RoadWith(Data, "Sedan_Dealer", Car);
	Bike = Buy(Day, Data, "Bike");
	FRoad Night = Day;
	Night.Minute = At(1, Midnight);
	FRoad Old = Day;
	Edit(Old, Car).TagUntil = Old.Minute;

	Only(Day, OnThePhone(Car), EReason::PhoneAtWheel, "a phone in the hand");
	FSeen Fast = Passing(Car);
	Fast.bSpeeding = true;
	Only(Day, Fast, EReason::Speeding, "going too fast");
	FSeen Bridge = Passing(Car);
	Bridge.bCheckpoint = true;
	Only(Day, Bridge, EReason::Checkpoint, "the checkpoint");
	Only(Old, Passing(Car), EReason::ExpiredTag, "an old tag");
	for (const EReason Part : { EReason::BrokenTailLight, EReason::BrokenHeadlight })
	{
		FRoad Broken = Day;
		Edit(Broken, Car).Broken = Bit(Part);
		Only(Broken, Passing(Car), Part, "a broken part");
	}
	Only(Night, Passing(Car), EReason::LateNight, "the only car on the street");
	FSeen Dark = Passing(Bike);
	Dark.bLightsOn = false;
	Only(Night, Dark, EReason::NoLightsAtNight, "a bike with no light");
	EXPECT_TRUE(ReasonsNow(Day, Data, Driver, Dark) == 0, "by day nobody minds");
	Dark.Vehicle = Car;
	EXPECT_TRUE(ReasonsNow(Night, Data, Driver, Dark) == (Bit(EReason::NoLightsAtNight) | Bit(EReason::LateNight)), "a dark car at night is both");
	FSeen Pedal = OnThePhone(Bike);
	Pedal.bSpeeding = true;
	Pedal.bCheckpoint = true;
	EXPECT_TRUE(ReasonsNow(Day, Data, Driver, Pedal) == 0, "a phone, speed and the checkpoint are for cars");

	// Who you are: on foot and on a bike they know your face, in a car they have to know it's yours.
	FSeen Known = Passing(0);
	Known.bSuspect = true;
	Only(Day, Known, EReason::KnownToPolice, "being suspected, on foot");
	Known.Vehicle = Bike;
	Only(Day, Known, EReason::KnownToPolice, "being suspected, on a bike");
	Known.Vehicle = Car;
	EXPECT_TRUE(ReasonsNow(Day, Data, Driver, Known) == 0, "in a car nobody has tied to you, you're another car");
	Known.bCarKnown = true;
	Only(Day, Known, EReason::KnownToPolice, "being suspected, in a car they know");
	Known.bSuspect = false;
	EXPECT_TRUE(ReasonsNow(Day, Data, Driver, Known) == 0, "a car they know is no reason by itself");
}

SIM_TEST("stage 3 has no checkpoint and no dog, however the rows are filled in")
{
	const FData Data = Nosy();
	int Car = 0;
	FRoad Road = RoadWith(Data, "Sedan_Dealer", Car);
	FSeen Bridge = Passing(Car);
	Bridge.bCheckpoint = true;
	EXPECT_TRUE(ReasonsNow(Road, Data, Driver, Bridge) == 0, "no checkpoint before update 1");
	FSeen Seen = OnThePhone(Car);
	Seen.bSuspect = true;
	const FStopEnd End = StopFor(Road, Data, Seen, Carry(EPlace::Trunk, 100.f));
	EXPECT_TRUE(End.Search == ESearch::None && End.bPassed, "after a no, nobody sends for a dog");
}

SIM_TEST("the checkpoint waves through whatever its row says isn't stopped there")
{
	FData Data = Strict(RoadLoad("Update1").Data);
	int Car = 0;
	const FRoad Road = RoadWith(Data, "Sedan_Dealer", Car);
	FSeen Bridge = Passing(Car);
	Bridge.bCheckpoint = true;
	EXPECT_TRUE(ReasonsNow(Road, Data, Driver, Bridge) == Bit(EReason::Checkpoint), "a car is stopped");
	Data.Vehicles[RoadLoad("Update1").VehicleRow("Sedan_Dealer")].bStoppedAtCheckpoints = false;
	EXPECT_TRUE(ReasonsNow(Road, Data, Driver, Bridge) == 0, "unless its row says not");
}

SIM_TEST("the officer names the first reason on the list they act on, and acts on each about as often as the table says")
{
	const FData Sure = Strict();
	int Car = 0;
	FRoad Road = RoadWith(Sure, "Sedan_Dealer", Car);
	Edit(Road, Car).Broken = Bit(EReason::BrokenHeadlight) | Bit(EReason::BrokenTailLight);
	FSeen Busy = OnThePhone(Car);
	Busy.bSpeeding = true;
	EXPECT_TRUE(MeetPatrol(Road, Sure, Driver, Busy), "plenty to choose from");
	const FStop& Stop = Road.Travelers[Driver].Stop;
	EXPECT_TRUE(Stop.Reason == EReason::BrokenTailLight && Stop.OnTicket == Bit(EReason::BrokenTailLight), "the tail light comes first");
	EXPECT_TRUE(Stop.Reasons == (Bit(EReason::BrokenTailLight) | Bit(EReason::BrokenHeadlight) | Bit(EReason::PhoneAtWheel) | Bit(EReason::Speeding)),
		"and the rest is still true");

	const FData& Data = Stage3();
	const int Looks = 20000;
	for (const EReason Reason : { EReason::BrokenTailLight, EReason::PhoneAtWheel })
	{
		for (const bool bNight : { false, true })
		{
			int Stops = 0;
			for (int Look = 0; Look < Looks; ++Look)
			{
				FRoad Fresh = NewRoad(Data, SeedFor(Look), At(1, bNight ? Midnight : Noon));
				const int Own = Buy(Fresh, Data, "Sedan_Dealer");
				Edit(Fresh, Own).Broken = Reason == EReason::BrokenTailLight ? Bit(Reason) : 0u;
				FSeen Seen = Passing(Own);
				Seen.bPhoneInHand = Reason == EReason::PhoneAtWheel;
				Stops += MeetPatrol(Fresh, Data, Driver, Seen) && Fresh.Travelers[Driver].Stop.Reason == Reason ? 1 : 0;
			}
			const FReasonRow& Wanted = Data.Reasons[static_cast<int>(Reason)];
			EXPECT_NEAR(static_cast<double>(Stops) / Looks, bNight ? Wanted.ChanceNight : Wanted.ChanceDay, 0.012,
				std::string(ReasonNames[static_cast<int>(Reason)]) + (bNight ? " at night" : " by day"));
		}
	}
}

SIM_TEST("one stop at a time and none again for StopAgainHours, and in co-op each player has their own")
{
	FData Data = Strict();
	// Twelve hours on from noon it's night, which would be a new reason and could stop them again.
	Data.Reasons[static_cast<int>(EReason::LateNight)].bActive = false;
	int Car = 0;
	FRoad Road = RoadWith(Data, "Sedan_Dealer", Car);
	EXPECT_TRUE(MeetPatrol(Road, Data, Driver, OnThePhone(Car)), "stopped");
	EXPECT_TRUE(!MeetPatrol(Road, Data, Driver, OnThePhone(Car)), "nobody is pulled over while they are pulled over");
	EXPECT_TRUE(MeetPatrol(Road, Data, 1, OnThePhone(Car)), "a friend in the other car has their own luck");
	FStopEnd End;
	EXPECT_TRUE(OfficerArrives(Road, Data, 1, FLoad{}, false, End) == EResult::Done && Road.Travelers[Driver].Stop.Step == EStep::Window,
		"and their officer is theirs");
	Finish(Road, Data, FLoad{});
	FEvents Events;
	const FMinute Again = At(1, Noon) + Data.Rules.StopAgainHours * MinutesPerHour;
	AdvanceTo(Road, Data, Again - 1, Events);
	EXPECT_TRUE(!MeetPatrol(Road, Data, Driver, OnThePhone(Car)), "not again so soon");
	AdvanceTo(Road, Data, Again, Events);
	EXPECT_TRUE(MeetPatrol(Road, Data, Driver, OnThePhone(Car)), "half a day later, yes");
}

SIM_TEST("a stop remembers the load it began with: moving a bag after the officer arrives hides nothing")
{
	const FData Data = Strict();
	int Car = 0;
	FRoad Road = RoadWith(Data, "Sedan_Dealer", Car);
	FSeen Seen = OnThePhone(Car);
	Seen.bSuspect = true;
	FStopEnd End;
	FLoad Load = Carry(EPlace::OnYou, 20.f);
	EXPECT_TRUE(MeetPatrol(Road, Data, Driver, Seen) && OfficerArrives(Road, Data, Driver, Load, false, End) == EResult::Done && !End.bOver, "stopped with it in a jacket");
	Load = Carry(EPlace::Trunk, 20.f); // moved after the officer arrived
	EXPECT_TRUE(Answer(Road, Data, Driver, Row("Why_NoIdea"), EReason::Count, 0, End) == EResult::Done
		&& Answer(Road, Data, Driver, Row("Where_Home"), EReason::Count, 0, End) == EResult::Done, "two answers");
	EXPECT_TRUE(End.bOver && End.Search == ESearch::PatDown && End.Grams == 20.f, "the pat-down finds what was on them when the officer arrived");
}

SIM_TEST("an empty stop doesn't buy a safe night: a new reason can stop you again, one already ticketed can't and rolls nothing")
{
	const FData Data = Strict();
	int Car = 0;
	FRoad Road = RoadWith(Data, "Sedan_Dealer", Car);
	StopFor(Road, Data, OnThePhone(Car), FLoad{});
	const std::uint64_t Dice = Road.RandomState;
	EXPECT_TRUE(!MeetPatrol(Road, Data, Driver, OnThePhone(Car)) && Road.RandomState == Dice, "the phone is ticketed already: nothing happens and no roll");
	FSeen Speeding = OnThePhone(Car);
	Speeding.bSpeeding = true;
	StopFor(Road, Data, Speeding, FLoad{});
	EXPECT_TRUE(Road.Travelers[Driver].Stops == 2, "speeding is a new reason");
	EXPECT_TRUE(!MeetPatrol(Road, Data, Driver, Speeding), "both are ticketed now");
	FEvents Events;
	AdvanceTo(Road, Data, Road.Minute + Data.Rules.StopAgainHours * MinutesPerHour, Events);
	EXPECT_TRUE(MeetPatrol(Road, Data, Driver, OnThePhone(Car)), "and the hours forget it");
}

SIM_TEST("what you own up to stops nobody again only when it cost you a ticket, never twice, and a stop starts its twelve hours alone")
{
	const FData Data = Strict();
	int Car = 0;
	FSeen Both = OnThePhone(Car);
	{
		FRoad Road = RoadWith(Data, "Sedan_Dealer", Car);
		Both = OnThePhone(Car);
		Both.bSpeeding = true;
		const FStopEnd First = StopFor(Road, Data, Both, FLoad{});
		EXPECT_TRUE(First.Reason == EReason::PhoneAtWheel || First.Reason == EReason::Speeding, "stopped for one of the two");
		EXPECT_TRUE(MeetPatrol(Road, Data, Driver, Both), "the one they never mentioned can still stop them");
	}
	{
		FRoad Road = RoadWith(Data, "Sedan_Dealer", Car);
		FWords Words;
		Words.Why = "Why_NameIt";
		EXPECT_TRUE(MeetPatrol(Road, Data, Driver, Both), "stopped");
		Words.Named = Road.Travelers[Driver].Stop.Reason == EReason::PhoneAtWheel ? EReason::Speeding : EReason::PhoneAtWheel;
		const FStopEnd End = Finish(Road, Data, FLoad{}, Words);
		EXPECT_TRUE((End.OnTicket & (1u << static_cast<int>(Words.Named))) != 0, "owning up to the other one puts it on the ticket");
		EXPECT_TRUE(!MeetPatrol(Road, Data, Driver, Both), "and then neither stops them again");
	}
	{
		FRoad Road = RoadWith(Data, "Sedan_Dealer", Car);
		FSeen Fast = Passing(Car);
		Fast.bSpeeding = true;
		StopFor(Road, Data, Fast, FLoad{});
		FWords Words;
		Words.Why = "Why_NameIt";
		Words.Named = EReason::Speeding;
		const FStopEnd Again = StopFor(Road, Data, Both, FLoad{}, Words);
		EXPECT_TRUE((Again.OnTicket & (1u << static_cast<int>(EReason::Speeding))) == 0, "the same fault isn't ticketed twice");
	}
	{
		FRoad Road = RoadWith(Data, "Sedan_Dealer", Car);
		FSeen Fast = Passing(Car);
		Fast.bSpeeding = true;
		StopFor(Road, Data, Fast, FLoad{});
		FEvents Events;
		AdvanceTo(Road, Data, Road.Minute + 3 * MinutesPerDay, Events);
		StopFor(Road, Data, OnThePhone(Car), FLoad{});
		EXPECT_TRUE(MeetPatrol(Road, Data, Driver, Fast), "three days on, the old ticket covers nothing");
	}
	{
		// A reason with no ticket is free to name, so naming it can't buy twelve quiet hours.
		FData Free = Data;
		Free.Reasons[static_cast<int>(EReason::Speeding)].Ticket = 0;
		FRoad Road = RoadWith(Free, "Sedan_Dealer", Car);
		EXPECT_TRUE(MeetPatrol(Road, Free, Driver, Both), "stopped");
		Road.Travelers[Driver].Stop.Reason = EReason::PhoneAtWheel;
		Road.Travelers[Driver].Stop.OnTicket = 1u << static_cast<int>(EReason::PhoneAtWheel);
		Road.Travelers[Driver].Ticketed = 1u << static_cast<int>(EReason::PhoneAtWheel);
		FWords Words;
		Words.Why = "Why_NameIt";
		Words.Named = EReason::Speeding;
		Finish(Road, Free, FLoad{}, Words);
		EXPECT_TRUE(MeetPatrol(Road, Free, Driver, Both), "the free one stops them again");
	}
}

SIM_TEST("a delivery the clock already passed still gives up, the next time the road moves")
{
	const FData Data = Strict();
	int Car = 0;
	FRoad Road = RoadWith(Data, "Sedan_Dealer", Car);
	EXPECT_TRUE(AddDelivery(Road, Data, 1, 0, 9, Road.Minute, 2.f) == EResult::Done, "one order");
	Road.Minute = FindDelivery(Road, 1)->Until + Data.Rules.LateMinutes + 30; // as a damaged save could have it
	FEvents Events;
	AdvanceTo(Road, Data, Road.Minute + 1, Events);
	EXPECT_TRUE(FindDelivery(Road, 1)->State == EDelivery::Missed, "nobody waits forever");
	EXPECT_TRUE(std::count_if(Events.begin(), Events.end(), [](const FEvent& Event) { return Event.Type == EEvent::GaveUp; }) == 1, "and it is reported once");
}

SIM_TEST("real seconds on a run: the way, parking at each end and each door, a tenth less with Drive_Smooth")
{
	const FData Data = Stage3();
	const int Car = RoadLoad().VehicleRow("Sedan_Dealer");
	const int Bike = RoadLoad().VehicleRow("Bike");
	const float Trunk = Data.Places[static_cast<int>(EPlace::Trunk)].HandOverSeconds;
	EXPECT_NEAR(RunSeconds(Data, -1, 280.f, 2, 0, EPlace::Bag), 280.f / Data.WalkSpeedMps, 0.001, "nothing to park on foot");
	EXPECT_NEAR(RunSeconds(Data, Car, 800.f, 2, 1, EPlace::Trunk), 800.f / Data.Vehicles[Car].SpeedMps + 2.f * 12.f + Trunk + 20.f, 0.001, "a car parks twice and talks once");
	EXPECT_NEAR(RunSeconds(Data, Bike, 0.f, 1, 0, EPlace::Bag), 4.f, 0.001, "a bike is quicker to leave");
	EXPECT_NEAR(RunSeconds(Data, Car, 800.f, 2, 1, EPlace::Trunk, 0.1f), 0.9f * RunSeconds(Data, Car, 800.f, 2, 1, EPlace::Trunk), 0.001, "smooth driving");
}

SIM_TEST("while an officer has you, you and the car stay where you are: no driving off, no selling it, no handing over a bag, and no run that starts over")
{
	const FData Data = Strict();
	int Car = 0;
	FRoad Road = RoadWith(Data, "Sedan_Dealer", Car);
	const int Bike = Buy(Road, Data, "Bike");
	FEvents Events;
	EXPECT_TRUE(AddDelivery(Road, Data, 1, 0, 9, Road.Minute, 2.f) == EResult::Done && AddDelivery(Road, Data, 2, 1, 9, Road.Minute, 2.f) == EResult::Done, "two orders");
	EXPECT_TRUE(MeetPatrol(Road, Data, Driver, OnThePhone(Car)), "pulled over before the run was even called one");
	const std::string Held = Describe(Road);
	EXPECT_TRUE(LeaveHome(Road, Data, Driver) == EResult::NotNow, "a run can't start with an officer at the window: it would forget the stop");
	EXPECT_TRUE(Drive(Road, Data, Driver, Car, 500.f, Events) == EResult::NotNow && Drive(Road, Data, Driver, Bike, 500.f, Events) == EResult::NotNow, "nobody drives off");
	EXPECT_TRUE(Drive(Road, Data, 1, Car, 500.f, Events) == EResult::NotNow, "nor does a friend with the same car");
	EXPECT_TRUE(RemoveVehicle(Road, Data, Car) == EResult::NotNow && FindVehicle(Road, Car) != nullptr, "and nobody sells it from under the officer");
	EXPECT_TRUE(HandOver(Road, Data, Driver, 1) == EArrival::NotNow && std::string(TrustEventName(EArrival::NotNow)) == "None", "no bag changes hands");
	EXPECT_TRUE(Describe(Road) == Held && Events.empty(), "none of it left a mark");
	EXPECT_TRUE(HandOver(Road, Data, 1, 2) == EArrival::OnTime && Drive(Road, Data, 1, Bike, 500.f, Events) == EResult::Done, "a friend with a bike carries on");
	Finish(Road, Data, FLoad{});
	EXPECT_TRUE(LeaveHome(Road, Data, Driver) == EResult::Done && Drive(Road, Data, Driver, Car, 500.f, Events) == EResult::Done
		&& HandOver(Road, Data, Driver, 1) == EArrival::OnTime && RemoveVehicle(Road, Data, Car) == EResult::Done, "after it, everything works again");

	int Second = 0;
	FRoad Out = RoadWith(Data, "Sedan_Dealer", Second);
	EXPECT_TRUE(LeaveHome(Out, Data, Driver) == EResult::Done && MeetPatrol(Out, Data, Driver, OnThePhone(Second)), "pulled over on a run");
	EXPECT_TRUE(ComeHome(Out, Data, Driver, false).Result == EResult::NotNow && LeaveHome(Out, Data, Driver) == EResult::NotNow
		&& Out.Travelers[Driver].bOut && Out.Travelers[Driver].Stops == 1, "the run isn't over while the stop goes on");
}

// ---------------------------------------------------------------------------
// At the window

SIM_TEST("know why you were stopped: the right answer calms the officer and may get you a warning, a wrong one doesn't, and admitting something else adds it to the ticket")
{
	FData Data = Strict();
	const FCents Phone = Data.Reasons[static_cast<int>(EReason::PhoneAtWheel)].Ticket;
	const FCents Speed = Data.Reasons[static_cast<int>(EReason::Speeding)].Ticket;
	int Car = 0;
	const FRoad Start = RoadWith(Data, "Sedan_Dealer", Car);
	FSeen Busy = OnThePhone(Car);
	Busy.bSpeeding = true;
	const auto Say = [&](FWords Words, float& OutSuspicion)
	{
		FRoad Road = Start;
		FStopEnd End;
		Data.Rules.SuspicionStart = 50.f;
		EXPECT_TRUE(MeetPatrol(Road, Data, Driver, Busy) && OfficerArrives(Road, Data, Driver, FLoad{}, false, End) == EResult::Done, "stopped");
		EXPECT_TRUE(Answer(Road, Data, Driver, Row(Words.Why), Words.Named, 0, End) == EResult::Done, "answered");
		OutSuspicion = Road.Travelers[Driver].Stop.Suspicion;
		EXPECT_TRUE(Answer(Road, Data, Driver, Row(Words.Where), EReason::Count, 0, End) == EResult::Done, "answered again");
		if (!End.bOver)
		{
			EXPECT_TRUE(Answer(Road, Data, Driver, Row(Words.Look), EReason::Count, 0, End) == EResult::Done, "and again");
		}
		EXPECT_TRUE(End.bOver && End.Reason == EReason::PhoneAtWheel, "it was the phone");
		return End;
	};
	float Right = 0.f;
	float Unsure = 0.f;
	float Admitted = 0.f;
	float Wrong = 0.f;
	float Rude = 0.f;
	Data.Rules.WarningChance = 1.f;
	const FStopEnd Warned = Say({ "Why_NameIt", "Where_Home", "Look_No", EReason::PhoneAtWheel }, Right);
	EXPECT_TRUE(Warned.bWarning && Warned.Ticket == 0, "the right reason ends in a warning when the dice agree");
	Data.Rules.WarningChance = 0.f;
	const FStopEnd Named = Say({ "Why_NameIt", "Where_Home", "Look_No", EReason::PhoneAtWheel }, Right);
	EXPECT_TRUE(!Named.bWarning && Named.Ticket == Phone, "and in a ticket when they don't");
	Data.Rules.WarningChance = 1.f;
	const FStopEnd Quiet = Say({}, Unsure);
	EXPECT_TRUE(!Quiet.bWarning && Quiet.Ticket == Phone, "\"no idea\" is an ordinary ticket");
	const FStopEnd Told = Say({ "Why_NameIt", "Where_Home", "Look_No", EReason::Speeding }, Admitted);
	FRoad Late = RoadWith(Data, "Sedan_Dealer", Car, At(1, Midnight));
	const FStopEnd Hour = StopFor(Late, Data, Passing(Car), FLoad{});
	EXPECT_TRUE(Hour.Reason == EReason::LateNight && Hour.Ticket == 0 && Hour.OnTicket == 0, "being out late isn't on any ticket");
	EXPECT_TRUE(!Told.bWarning && Told.Ticket == Phone + Speed && Told.OnTicket == (Bit(EReason::PhoneAtWheel) | Bit(EReason::Speeding)),
		"\"the speeding?\" is two tickets: they hadn't noticed that");
	const FStopEnd Missed = Say({ "Why_NameIt", "Where_Home", "Look_No", EReason::BrokenTailLight }, Wrong);
	EXPECT_TRUE(!Missed.bWarning && Missed.Ticket == Phone, "naming something that isn't true costs no more money");
	const FStopEnd Argued = Say({ "Why_Argue" }, Rude);
	EXPECT_TRUE(Argued.Ticket == Phone, "arguing doesn't change the price");
	EXPECT_LT(Right, Unsure, "the right reason calms them");
	EXPECT_LT(Unsure, Wrong, "a wrong one makes them wonder");
	EXPECT_LT(Unsure, Admitted, "so does a second confession");
	EXPECT_LT(Wrong, Rude, "and arguing is the worst");
}

SIM_TEST("the calm answer needs Driving, and answers that don't belong are refused without ending the stop")
{
	const FData Data = Strict();
	int Car = 0;
	FRoad Road = RoadWith(Data, "Sedan_Dealer", Car);
	FStopEnd End;
	EXPECT_TRUE(Answer(Road, Data, Driver, Row("Why_NoIdea"), EReason::Count, 0, End) == EResult::NotNow, "nobody asked");
	EXPECT_TRUE(OfficerArrives(Road, Data, Driver, FLoad{}, false, End) == EResult::NotNow, "nobody pulled them over");
	EXPECT_TRUE(MeetPatrol(Road, Data, Driver, OnThePhone(Car)), "stopped");
	EXPECT_TRUE(Answer(Road, Data, Driver, Row("Why_NoIdea"), EReason::Count, 0, End) == EResult::NotNow, "the officer is still walking up");
	EXPECT_TRUE(OfficerArrives(Road, Data, Driver, FLoad{}, false, End) == EResult::Done && !End.bOver, "now they're here");
	EXPECT_TRUE(OfficerArrives(Road, Data, Driver, FLoad{}, false, End) == EResult::NotNow, "once");
	const std::string Before = Describe(Road);
	EXPECT_TRUE(Answer(Road, Data, Driver, Row("Where_Home"), EReason::Count, 9, End) == EResult::NoSuchAnswer, "that wasn't the question");
	EXPECT_TRUE(Answer(Road, Data, Driver, Row("Why_NameIt"), EReason::Count, 9, End) == EResult::NoSuchAnswer, "naming nothing isn't naming it");
	EXPECT_TRUE(Answer(Road, Data, Driver, -1, EReason::Count, 9, End) == EResult::NoSuchAnswer
		&& Answer(Road, Data, Driver, MaxAnswers, EReason::Count, 9, End) == EResult::NoSuchAnswer, "no such row");
	EXPECT_TRUE(Describe(Road) == Before && !End.bOver, "and none of it counted");
	EXPECT_TRUE(Answer(Road, Data, Driver, Row("Why_NoIdea"), EReason::Count, 0, End) == EResult::Done, "a real answer does");
	EXPECT_TRUE(Answer(Road, Data, Driver, Row("Where_Calm"), EReason::Count, 3, End) == EResult::NoSuchAnswer, "Driving 3 isn't calm enough");
	const float Tense = Road.Travelers[Driver].Stop.Suspicion;
	FRoad Practiced = Road;
	Practiced.Travelers[Driver].Stop.Suspicion = 50.f;
	EXPECT_TRUE(Tense < 50.f && Answer(Practiced, Data, Driver, Row("Where_Calm"), EReason::Count, 4, End) == EResult::Done, "Driving 4 is");
}

SIM_TEST("how suspicious the officer is, in percent, is how often they ask to look; night, a known name and fumbling about all add to it")
{
	FData Data = Stage3();
	for (FReasonRow& Reason : Data.Reasons)
	{
		Reason.ChanceDay = 1.f;
		Reason.ChanceNight = 1.f;
	}
	const FRules& Rules = Data.Rules;
	struct FCase
	{
		const char* What;
		bool bNight;
		bool bSuspect;
		bool bFumbled;
		const char* Why;
		float Wanted;
	};
	const FCase Cases[] = {
		{ "a calm day", false, false, false, "Why_NoIdea", Rules.SuspicionStart },
		{ "at night", true, false, false, "Why_NoIdea", Rules.SuspicionStart + Rules.NightSuspicion },
		{ "a name they know", false, true, false, "Why_NoIdea", Rules.SuspicionStart + Rules.KnownSuspicion },
		{ "seen hiding something", false, false, true, "Why_NoIdea", Rules.SuspicionStart + Rules.FumbleSuspicion },
		{ "all of it, and rude", true, true, true, "Why_Argue",
			Rules.SuspicionStart + Rules.NightSuspicion + Rules.KnownSuspicion + Rules.FumbleSuspicion + Data.Answers[Row("Why_Argue")].Suspicion },
	};
	for (const FCase& Case : Cases)
	{
		int Asked = 0;
		const int Stops = 6000;
		for (int Index = 0; Index < Stops; ++Index)
		{
			int Car = 0;
			FRoad Road = RoadWith(Data, "Sedan_Dealer", Car, At(1, Case.bNight ? Midnight : Noon), SeedFor(Index));
			FSeen Seen = OnThePhone(Car);
			Seen.bSuspect = Case.bSuspect;
			FStopEnd End;
			EXPECT_TRUE(MeetPatrol(Road, Data, Driver, Seen) && OfficerArrives(Road, Data, Driver, FLoad{}, Case.bFumbled, End) == EResult::Done
				&& Answer(Road, Data, Driver, Row(Case.Why), EReason::Count, 0, End) == EResult::Done
				&& Answer(Road, Data, Driver, Row("Where_Home"), EReason::Count, 0, End) == EResult::Done, "the first two questions");
			Asked += Road.Travelers[Driver].Stop.Step == EStep::Look ? 1 : 0;
			EXPECT_TRUE(End.bOver == (Road.Travelers[Driver].Stop.Step == EStep::None), "either they ask or it's over");
		}
		EXPECT_NEAR(100.0 * Asked / Stops, Case.Wanted, 2.2, Case.What);
	}
}

// ---------------------------------------------------------------------------
// What they find

SIM_TEST("what lies on the seat ends the stop at the window: no questions, a search, and everything in the car is gone")
{
	const FData Data = Strict();
	int Car = 0;
	FRoad Road = RoadWith(Data, "Sedan_Dealer", Car);
	FLoad Load = Carry(EPlace::Loose, 3.5f);
	In(Load, EPlace::Trunk).ProofGrams = 200.f;
	In(Load, EPlace::OnYou).Cash = 340 * Dollar;
	In(Load, EPlace::Trunk).bTools = true;
	EXPECT_TRUE(MeetPatrol(Road, Data, Driver, OnThePhone(Car)), "stopped");
	FStopEnd End;
	EXPECT_TRUE(OfficerArrives(Road, Data, Driver, Load, false, End) == EResult::Done && End.bOver, "one look is enough");
	EXPECT_TRUE(End.Search == ESearch::InSight && !End.bPassed && !End.bClears, "they saw it");
	EXPECT_NEAR(End.Grams, 203.5, 1e-3, "they take what they saw and what they find behind it");
	EXPECT_TRUE(End.Cash == 340 * Dollar && End.bTools && !End.bLosesCar, "with the money beside it and the scale, but not the car");
	EXPECT_TRUE(End.Ticket == 0 && !End.bWarning, "nobody writes a ticket for the phone after that");
	EXPECT_TRUE(End.Minutes == Data.Rules.StopMinutes + Data.Rules.SearchMinutes, "a stop and a search");
	EXPECT_TRUE(Road.Travelers[Driver].Stop.Step == EStep::None, "and it's over");

	FLoad Scale;
	In(Scale, EPlace::Loose).bTools = true;
	EXPECT_TRUE(StopFor(Road = RoadWith(Data, "Sedan_Dealer", Car), Data, OnThePhone(Car), Scale).Search == ESearch::InSight, "a scale on the seat does it too");
	FLoad Rent;
	In(Rent, EPlace::Loose).Cash = 400 * Dollar;
	const FStopEnd Money = StopFor(Road = RoadWith(Data, "Sedan_Dealer", Car), Data, OnThePhone(Car), Rent);
	EXPECT_TRUE(Money.Search == ESearch::None && Money.bPassed && Money.Cash == 0, "money on the seat is only money");
}

SIM_TEST("smell: an ounce loose on you is noticed, the trunk hides most of it, and smell-proof bags hide nine tenths")
{
	const FData& Data = Stage3();
	const float Limit = Data.Rules.SmellLimitGrams;
	EXPECT_NEAR(Limit, 28, 1e-6, "an ounce");
	EXPECT_NEAR(SmellAtWindow(Data, Carry(EPlace::OnYou, 28.f), true), Limit, 1e-3, "an ounce on you is an ounce to them");
	EXPECT_LT(SmellAtWindow(Data, Carry(EPlace::Bag, 28.f), true), Limit, "in a closed backpack it isn't quite");
	EXPECT_LT(SmellAtWindow(Data, Carry(EPlace::Trunk, 180.f), true), Limit, "six ounces in the trunk pass");
	EXPECT_GT(SmellAtWindow(Data, Carry(EPlace::Trunk, 190.f), true), Limit, "seven don't");
	EXPECT_NEAR(SmellAtWindow(Data, Carry(EPlace::Trunk, 0.f, 1800.f), true), SmellAtWindow(Data, Carry(EPlace::Trunk, 180.f), true), 1e-3,
		"smell-proof bags carry ten times as much for the same smell");
	EXPECT_TRUE(SmellAtWindow(Data, Carry(EPlace::Trunk, 500.f), false) == 0.f, "on foot there is no trunk");
	FLoad Spread = Carry(EPlace::OnYou, 20.f);
	In(Spread, EPlace::Trunk).Grams = 100.f;
	EXPECT_NEAR(SmellAtWindow(Data, Spread, true), 35, 1e-3, "it adds up over the whole car");

	const FData Hard = Strict();
	int Car = 0;
	FRoad Road = RoadWith(Hard, "Sedan_Dealer", Car);
	const FStopEnd Caught = StopFor(Road, Hard, OnThePhone(Car), Carry(EPlace::Trunk, 200.f));
	EXPECT_TRUE(Caught.Search == ESearch::Smell && Caught.Grams > 199.f, "over the limit, the smell is their reason to search");
	const FStopEnd Fine = StopFor(Road = RoadWith(Hard, "Sedan_Dealer", Car), Hard, OnThePhone(Car), Carry(EPlace::Trunk, 0.f, 200.f));
	EXPECT_TRUE(Fine.Search == ESearch::None && Fine.bPassed, "the same load in smell-proof bags goes home");
}

SIM_TEST("a pat-down is only for someone police already suspect, and reaches your pockets in a car and your backpack too on foot")
{
	const FData Data = Strict();
	const auto Stop = [&Data](const char* Row, bool bSuspect, EPlace Place)
	{
		int Ride = 0;
		FRoad Road = NewRoad(Data, 4, At(1, Midnight));
		if (Row != nullptr)
		{
			Ride = Buy(Road, Data, Row);
		}
		FSeen Seen = Passing(Ride);
		Seen.bSuspect = bSuspect;
		Seen.bCarKnown = bSuspect;
		Seen.bLightsOn = false;
		return StopFor(Road, Data, Seen, Carry(Place, 7.f));
	};
	EXPECT_TRUE(Stop("Sedan_Dealer", false, EPlace::OnYou).Search == ESearch::None, "a stranger with a quarter in their pocket drives on");
	const FStopEnd Pocket = Stop("Sedan_Dealer", true, EPlace::OnYou);
	EXPECT_TRUE(Pocket.Search == ESearch::PatDown && Pocket.bPattedDown && Pocket.Grams > 6.9f, "a suspect doesn't");
	const FStopEnd Seat = Stop("Sedan_Dealer", true, EPlace::Bag);
	EXPECT_TRUE(Seat.Search == ESearch::None && Seat.bPattedDown && Seat.bPassed, "the backpack is on the back seat, out of a pat-down's reach");
	EXPECT_TRUE(Stop("Bike", true, EPlace::Bag).Search == ESearch::PatDown, "on a bike you're wearing it");
	EXPECT_TRUE(Stop(nullptr, true, EPlace::Bag).Search == ESearch::PatDown, "and on foot");
	const FStopEnd Clean = Stop(nullptr, true, EPlace::Trunk);
	EXPECT_TRUE(Clean.bPattedDown && Clean.bPassed && !Clean.bPlateRun && Clean.Vehicle == 0, "a trunk means nothing on foot, and there's no plate to write down");
}

SIM_TEST("\"go ahead\" shows them everything; \"I'd rather you didn't\" is always allowed, costs only time, and is never held against you")
{
	const FData Data = Nosy();
	int Car = 0;
	const FRoad Start = RoadWith(Data, "Sedan_Dealer", Car);
	const FLoad Load = Carry(EPlace::Trunk, 0.f, 112.f);
	FRoad Yes = Start;
	const FStopEnd Shown = StopFor(Yes, Data, OnThePhone(Car), Load, { "Why_NoIdea", "Where_Home", "Look_Yes" });
	EXPECT_TRUE(Shown.Search == ESearch::Consent && Shown.Grams > 111.f && Shown.FoundIn == 1u << static_cast<int>(EPlace::Trunk), "they look, and they find it");
	FRoad No = Start;
	const FStopEnd Kept = StopFor(No, Data, OnThePhone(Car), Load);
	EXPECT_TRUE(Kept.Search == ESearch::None && Kept.bPassed && Kept.Grams == 0.f, "they don't look, and you go home with it");
	EXPECT_TRUE(Kept.Ticket == Shown.Ticket + Data.Reasons[static_cast<int>(EReason::PhoneAtWheel)].Ticket, "with the ticket you'd have had anyway");
	EXPECT_TRUE(Kept.Minutes == Data.Rules.StopMinutes + Data.Rules.RefusedMinutes, "and a longer wait for it");
	FRoad Empty = Start;
	const FStopEnd Nothing = StopFor(Empty, Data, OnThePhone(Car), FLoad{}, { "Why_NoIdea", "Where_Home", "Look_Yes" });
	EXPECT_TRUE(Nothing.Search == ESearch::Consent && Nothing.bPassed && Nothing.Minutes == Data.Rules.StopMinutes + Data.Rules.SearchMinutes,
		"with nothing in the car, yes costs time too");

	// "No" leaves no trace: the next officer has exactly the same reasons and the same mind.
	CaseSim::FCase Case = Suspected();
	const float Before = CaseSim::Strength(Case, Police());
	TellCase(Case, Police(), Kept);
	EXPECT_NEAR(CaseSim::Strength(Case, Police()), Before, 1e-4, "the case file doesn't hear about a no");
	EXPECT_TRUE(No.Travelers[Driver].NoKnownStopBefore == 0, "and nobody was cleared by it either");
}

SIM_TEST("one officer in ten looks after a no: what they find is gone, but the case file throws it out")
{
	FData Data = Nosy();
	Data.Rules.OverstepChance = Stage3().Rules.OverstepChance;
	int Overstepped = 0;
	const int Stops = 6000;
	for (int Index = 0; Index < Stops; ++Index)
	{
		int Car = 0;
		FRoad Road = RoadWith(Data, "Sedan_Dealer", Car, At(1, Noon), SeedFor(Index));
		const FStopEnd End = StopFor(Road, Data, OnThePhone(Car), Carry(EPlace::Trunk, 60.f));
		if (End.Search == ESearch::Overstep)
		{
			++Overstepped;
			EXPECT_TRUE(End.Grams > 59.f && !End.bPassed, "they take it");
			CaseSim::FCase Case = Suspected();
			const float Before = CaseSim::Strength(Case, Police());
			const FStopCase Told = TellCase(Case, Police(), End);
			EXPECT_TRUE(Told.bThrownOut && !Told.bArrest && Told.Record != 0, "it's on record, thrown out, and nobody is arrested for it");
			EXPECT_NEAR(CaseSim::Strength(Case, Police()), Before, 1e-4, "and the case is no stronger");
		}
		else
		{
			EXPECT_TRUE(End.Search == ESearch::None && End.bPassed, "the other nine wave you off");
		}
	}
	EXPECT_NEAR(static_cast<double>(Overstepped) / Stops, 0.1, 0.012, "one in ten");
}

SIM_TEST("update 1's compartment: a full search misses it about six times in seven, and finding it costs the car")
{
	const FData Data = Nosy(RoadLoad("Update1").Data);
	const FPlaceRow& Compartment = Data.Places[static_cast<int>(EPlace::Compartment)];
	int Found = 0;
	const int Stops = 6000;
	for (int Index = 0; Index < Stops; ++Index)
	{
		int Car = 0;
		FRoad Road = RoadWith(Data, "Sedan_Dealer", Car, At(1, Noon), SeedFor(Index));
		const FStopEnd End = StopFor(Road, Data, OnThePhone(Car), Carry(EPlace::Compartment, 0.f, 500.f), { "Why_NoIdea", "Where_Home", "Look_Yes" });
		EXPECT_TRUE(End.bLosesCar == (End.Grams > 0.f) && End.bPassed == !End.bLosesCar, "found, or not");
		Found += End.bLosesCar ? 1 : 0;
	}
	EXPECT_NEAR(static_cast<double>(Found) / Stops, Compartment.FindChance, 0.015, "FindChance");
	EXPECT_TRUE(RoomGrams(Stage3(), EPlace::Compartment, RoadLoad().VehicleRow("Sedan_Dealer")) == 0.f, "in stage 3 there isn't one");
}

SIM_TEST("update 1's dog comes only when police already suspect you of something else, and only past DogLimitGrams")
{
	FData Data = Nosy(RoadLoad("Update1").Data);
	Data.Rules.DogChance = 1.f;
	const auto Stop = [&Data](bool bSuspect, float ProofGrams)
	{
		int Car = 0;
		FRoad Road = RoadWith(Data, "Sedan_Dealer", Car);
		FSeen Seen = OnThePhone(Car);
		Seen.bSuspect = bSuspect;
		return StopFor(Road, Data, Seen, Carry(EPlace::Trunk, 0.f, ProofGrams));
	};
	const float Enough = Data.Rules.DogLimitGrams / (Data.Rules.SmellProofShare * Data.Places[static_cast<int>(EPlace::Trunk)].SmellShare);
	const FStopEnd Stranger = Stop(false, Enough * 2.f);
	EXPECT_TRUE(Stranger.Search == ESearch::None && Stranger.Minutes == Data.Rules.StopMinutes + Data.Rules.RefusedMinutes,
		"nobody makes a stranger wait for a dog over a phone");
	const FStopEnd Suspect = Stop(true, Enough * 1.01f);
	EXPECT_TRUE(Suspect.Search == ESearch::Dog && !Suspect.bPassed, "a suspect waits, and the dog sits down by the trunk");
	const FStopEnd Little = Stop(true, Enough * 0.99f);
	EXPECT_TRUE(Little.Search == ESearch::None && Little.bPassed && Little.Minutes == Data.Rules.StopMinutes + Data.Rules.RefusedMinutes + Data.Rules.DogMinutes,
		"below that the dog walks past, and it only cost the wait");
}

SIM_TEST("money on its own is left alone up to CashQuestionUSD, and goes with the product whatever the amount")
{
	const FData Data = Nosy();
	const FWords Yes{ "Why_NoIdea", "Where_Home", "Look_Yes" };
	int Car = 0;
	const FRoad Start = RoadWith(Data, "Sedan_Dealer", Car);
	const auto Stop = [&](FCents Cash, float Grams)
	{
		FRoad Road = Start;
		FLoad Load = Carry(EPlace::Trunk, 0.f, Grams);
		In(Load, EPlace::Bag).Cash = Cash;
		return StopFor(Road, Data, OnThePhone(Car), Load, Yes);
	};
	const FStopEnd Wages = Stop(Data.Rules.CashQuestion, 0.f);
	EXPECT_TRUE(Wages.bPassed && Wages.Cash == 0, "a thousand dollars is somebody's rent");
	const FStopEnd Lot = Stop(Data.Rules.CashQuestion + 1, 0.f);
	EXPECT_TRUE(!Lot.bPassed && Lot.Cash == Data.Rules.CashQuestion + 1 && Lot.FoundIn == 1u << static_cast<int>(EPlace::Bag), "more than that, they keep until you explain it");
	const FStopEnd Both = Stop(60 * Dollar, 1.f);
	EXPECT_TRUE(Both.Cash == 60 * Dollar && Both.Grams > 0.9f, "beside a gram, sixty dollars is evidence");
}

// ---------------------------------------------------------------------------
// The case file

SIM_TEST("a bag in sight is enough to arrest you by itself; the same bag found with your permission goes on file, and arrests you only if police already had something")
{
	const FData Data = Nosy();
	int Car = 0;
	const FRoad Start = RoadWith(Data, "Sedan_Dealer", Car);
	FRoad Road = Start;
	const FStopEnd Seen = StopFor(Road, Data, OnThePhone(Car), Carry(EPlace::Loose, 14.f));
	CaseSim::FCase Fresh = NewFile();
	EXPECT_TRUE(TellCase(Fresh, Police(), Seen).bArrest, "in sight: an officer saw it and holds it");
	EXPECT_TRUE(CaseSim::Arrest(Fresh, Police()).bHeld, "and the charges stick");
	Road = Start;
	const FStopEnd Shown = StopFor(Road, Data, OnThePhone(Car), Carry(EPlace::Trunk, 14.f), { "Why_NoIdea", "Where_Home", "Look_Yes" });
	CaseSim::FCase Clean = NewFile();
	const FStopCase First = TellCase(Clean, Police(), Shown);
	const float Now = CaseSim::Strength(Clean, Police());
	EXPECT_TRUE(!First.bArrest && First.Record != 0, "the first time, half an ounce is a case number");
	EXPECT_GE(Now, Police().Rules.ReasonableSuspicionAt, "but they know your name now");
	CaseSim::FCase Case = Suspected();
	EXPECT_TRUE(TellCase(Case, Police(), Shown).bArrest, "with two undercover buys on file, it's an arrest");

	// Everything at once: enough for an arrest if anyone had been looking for them.
	FLoad Lot = Carry(EPlace::Trunk, 15.f);
	In(Lot, EPlace::Trunk).bTools = true;
	In(Lot, EPlace::Trunk).Cash = 900 * Dollar;
	Road = Start;
	const FStopEnd Everything = StopFor(Road, Data, OnThePhone(Car), Lot, { "Why_NoIdea", "Where_Home", "Look_Yes" });
	CaseSim::FCase Spotless = NewFile();
	const FStopCase Shaken = TellCase(Spotless, Police(), Everything);
	EXPECT_GE(CaseSim::Strength(Spotless, Police()), Police().Rules.ProbableCauseAt, "bags, a scale and the takings make a whole case");
	EXPECT_TRUE(!Shaken.bArrest && Shaken.Record != 0, "but somebody police had never heard of goes home with a court date to dread, not in a cell");
	CaseSim::FCase Whisper = NewFile();
	CaseSim::RecordEvidence(Whisper, Police(), CaseSim::EEvidence::PlainView, 0.25f, You, CaseSim::EBasis::PlainView, 0);
	EXPECT_TRUE(CaseSim::Strength(Whisper, Police()) > 0.f && CaseSim::Strength(Whisper, Police()) < Police().Rules.ReasonableSuspicionAt
		&& !TellCase(Whisper, Police(), Everything).bArrest, "a thin file isn't a suspect either");
}

SIM_TEST("what a stop writes down: each thing found, how much of it, and how police came to look")
{
	const FData Data = Nosy();
	int Car = 0;
	const FRoad Start = RoadWith(Data, "Sedan_Dealer", Car);
	FLoad Lot = Carry(EPlace::Trunk, 15.f);
	In(Lot, EPlace::Trunk).bTools = true;
	In(Lot, EPlace::Trunk).Cash = 90 * Dollar;
	FLoad Open = Lot;
	std::swap(In(Open, EPlace::Trunk), In(Open, EPlace::Loose));
	const auto File = [&](const FLoad& Load, CaseSim::EBasis Basis, bool bSawIt)
	{
		FRoad Road = Start;
		CaseSim::FCase Case = NewFile();
		const FStopEnd End = StopFor(Road, Data, OnThePhone(Car), Load, { "Why_NoIdea", "Where_Home", "Look_Yes" });
		const FStopCase Told = TellCase(Case, Police(), End);
		const auto Find = [&Case](CaseSim::EEvidence Kind)
		{
			const CaseSim::FItem* Found = nullptr;
			for (int Index = 0; Index < Case.ItemCount; ++Index)
			{
				Found = Case.Items[Index].Kind == Kind ? &Case.Items[Index] : Found;
			}
			return Found;
		};
		const CaseSim::FItem* Search = Find(CaseSim::EEvidence::SearchRecord);
		const CaseSim::FItem* Product = Find(CaseSim::EEvidence::ProductSeized);
		const CaseSim::FItem* Cash = Find(CaseSim::EEvidence::CashSeized);
		const CaseSim::FItem* Tools = Find(CaseSim::EEvidence::PackagingSeized);
		EXPECT_TRUE(Search != nullptr && Search->Id == Told.Record && Search->Basis == Basis, "the search, and what gave them the right to it");
		EXPECT_TRUE(Product != nullptr && std::abs(Product->Grams - 15.f) < 0.01f && Product->LedBy == Told.Record, "fifteen grams");
		EXPECT_TRUE(Cash != nullptr && Cash->Cents == 90 * Dollar && Cash->LedBy == Told.Record, "ninety dollars");
		EXPECT_TRUE(Tools != nullptr && Tools->LedBy == Told.Record, "and a scale");
		EXPECT_TRUE((Find(CaseSim::EEvidence::PlainView) != nullptr) == bSawIt, "an officer's own eyes count on their own");
		EXPECT_TRUE(Case.ItemCount == (bSawIt ? 5 : 4), "and nothing else");
	};
	File(Lot, CaseSim::EBasis::Consent, false);
	File(Open, CaseSim::EBasis::PlainView, true);
}

SIM_TEST("a stop that finds nothing never ends in an arrest, however strong the case, and changes nothing in it but whose car that is")
{
	const FData Data = Nosy();
	int Car = 0;
	FRoad Road = RoadWith(Data, "Sedan_Private", Car);
	CaseSim::FCase Case = Suspected();
	CaseSim::RecordEvidence(Case, Police(), CaseSim::EEvidence::PlainView, 1.f, You, CaseSim::EBasis::PlainView, 0);
	const float Before = CaseSim::Strength(Case, Police());
	EXPECT_GE(Before, Police().Rules.ProbableCauseAt, "police have enough to arrest them, once a judge has signed");
	EXPECT_TRUE(!CaseSim::IsTied(Case, CarLink(Car)), "the plate still comes back to the last owner");
	FSeen Seen = OnThePhone(Car);
	LookUp(Case, Police(), Road, Driver, Seen);
	EXPECT_TRUE(Seen.bSuspect && !Seen.bCarKnown, "they know the name and not the car");
	const FStopEnd End = StopFor(Road, Data, Seen, FLoad{}, { "Why_NoIdea", "Where_Home", "Look_Yes" });
	const FStopCase Told = TellCase(Case, Police(), End);
	EXPECT_TRUE(End.bPassed && !Told.bArrest && !Told.bThrownOut && Told.Record == 0, "nothing found, nobody arrested");
	EXPECT_NEAR(CaseSim::Strength(Case, Police()), Before, 1e-4, "the case is what it was");
	EXPECT_TRUE(CaseSim::IsTied(Case, CarLink(Car)), "except that they've written down whose car it is");
	LookUp(Case, Police(), Road, Driver, Seen);
	EXPECT_TRUE(Seen.bCarKnown, "so next time they know it when they see it");
}

SIM_TEST("whose car it is: a dealer's car is yours on paper from the first day, a private sale isn't until a stop or a new tag, and a bike never is")
{
	const FData Data = Strict();
	int Dealer = 0;
	FRoad Road = RoadWith(Data, "Sedan_Dealer", Dealer);
	const int Private = Buy(Road, Data, "Sedan_Private");
	const int Bike = Buy(Road, Data, "Bike");
	const CaseSim::FCase Case = Suspected();
	const auto Known = [&](int Vehicle)
	{
		FSeen Seen = Passing(Vehicle);
		LookUp(Case, Police(), Road, Driver, Seen);
		return Seen.bCarKnown;
	};
	const auto KnownAs = [&](int Player, int Vehicle)
	{
		FSeen Seen = Passing(Vehicle);
		LookUp(Case, Police(), Road, Player, Seen);
		return Seen.bCarKnown;
	};
	EXPECT_TRUE(Known(Dealer) && !Known(Private) && !Known(Bike) && !Known(0), "one of the three");
	FCents Cost = 0;
	int Minutes = 0;
	EXPECT_TRUE(Fix(Road, Data, Driver, Private, EReason::ExpiredTag, Cost, Minutes) == EResult::Done && Known(Private), "a new tag puts it in your name");
	CaseSim::FCase Biked = Suspected();
	const FStopEnd End = StopFor(Road, Data, [&] { FSeen Seen = Passing(Bike); Seen.bSuspect = true; return Seen; }(), FLoad{});
	TellCase(Biked, Police(), End);
	EXPECT_TRUE(!End.bPlateRun && !CaseSim::IsTied(Biked, CarLink(Bike)), "a stop on a bike writes down no plate");

	// In co-op a car is in the name of whoever did the paperwork, and nobody else's.
	int Theirs = 0;
	EXPECT_TRUE(AddVehicle(Road, Data, 1, RoadLoad().VehicleRow("Sedan_Dealer"), Theirs) == EResult::Done, "a friend buys one too");
	EXPECT_TRUE(KnownAs(1, Theirs) && !Known(Theirs) && !KnownAs(1, Dealer), "each plate comes back to one of them");
	EXPECT_TRUE(Fix(Road, Data, Driver, Theirs, EReason::ExpiredTag, Cost, Minutes) == EResult::NothingToFix, "a good tag in a friend's name stays theirs");
	FEvents Events;
	AdvanceTo(Road, Data, Edit(Road, Theirs).TagUntil, Events);
	EXPECT_TRUE(Fix(Road, Data, Driver, Theirs, EReason::ExpiredTag, Cost, Minutes) == EResult::Done && Known(Theirs) && !KnownAs(1, Theirs), "whoever renews it takes it over");
	int Nobody = 0;
	EXPECT_TRUE(AddVehicle(Road, Data, MaxPlayers, 0, Nobody) == EResult::NotNow && AddVehicle(Road, Data, -1, 0, Nobody) == EResult::NotNow && Nobody == 0
		&& Fix(Road, Data, -1, Private, EReason::ExpiredTag, Cost, Minutes) == EResult::NotNow, "and it takes a player to do either");
}

SIM_TEST("police who stop you for your name and find nothing leave you be for KnownStopAgainDays")
{
	const FData Data = Nosy();
	FRoad Road = NewRoad(Data, 3, At(1, Noon));
	FSeen Seen = Passing(0);
	Seen.bSuspect = true;
	const FStopEnd End = StopFor(Road, Data, Seen, FLoad{}, { "Why_NoIdea", "Where_Home", "Look_Yes" });
	EXPECT_TRUE(End.Reason == EReason::KnownToPolice && End.bPassed && End.bClears, "they looked, and there was nothing");
	FEvents Events;
	const FMinute Again = At(1, Noon) + Data.Rules.KnownStopAgainDays * MinutesPerDay;
	AdvanceTo(Road, Data, Again - 1, Events);
	EXPECT_TRUE(ReasonsNow(Road, Data, Driver, Seen) == 0, "for three days they look the other way");
	AdvanceTo(Road, Data, Again, Events);
	EXPECT_TRUE(ReasonsNow(Road, Data, Driver, Seen) == Bit(EReason::KnownToPolice), "then they start again");
	FRoad Stranger = NewRoad(Data, 3, At(1, Midnight));
	const int Car = Buy(Stranger, Data, "Sedan_Dealer");
	const FStopEnd Other = StopFor(Stranger, Data, OnThePhone(Car), FLoad{}, { "Why_NoIdea", "Where_Home", "Look_Yes" });
	EXPECT_TRUE(Other.bPassed && !Other.bClears && Stranger.Travelers[Driver].NoKnownStopBefore == 0, "someone they never suspected isn't cleared of anything");
}

SIM_TEST("what clears you for a few days: on foot or on a bike an empty pat-down is enough, in a car only a look through the car, and a dog that walks past clears nobody")
{
	const auto Stopped = [](const FData& Data, const char* Ride, const char* Look)
	{
		int Vehicle = 0;
		FRoad Road = Ride != nullptr ? RoadWith(Data, Ride, Vehicle) : NewRoad(Data, 3, At(1, Noon));
		FSeen Seen = Vehicle != 0 && std::string(Ride) != "Bike" ? OnThePhone(Vehicle) : Passing(Vehicle);
		Seen.bSuspect = true;
		const FStopEnd End = StopFor(Road, Data, Seen, FLoad{}, { "Why_NoIdea", "Where_Home", Look });
		EXPECT_TRUE(End.bPassed && End.bPattedDown, "patted down, and nothing on them");
		EXPECT_TRUE((Road.Travelers[Driver].NoKnownStopBefore > Road.Minute) == End.bClears, "cleared means they stop looking");
		return End.bClears;
	};
	const FData Quiet = Strict(); // nobody asks to look
	EXPECT_TRUE(Stopped(Quiet, nullptr, "Look_No") && Stopped(Quiet, "Bike", "Look_No"), "they went through your pockets and your backpack: that's everything");
	EXPECT_TRUE(!Stopped(Quiet, "Sedan_Dealer", "Look_No"), "in a car there's still the car");
	EXPECT_TRUE(Stopped(Nosy(), "Sedan_Dealer", "Look_Yes") && !Stopped(Nosy(), "Sedan_Dealer", "Look_No"), "which only a search settles");
	FData Dogs = Nosy(RoadLoad("Update1").Data);
	Dogs.Rules.DogChance = 1.f;
	EXPECT_TRUE(!Stopped(Dogs, "Sedan_Dealer", "Look_No"), "a dog that smells nothing isn't a search");
}

// ---------------------------------------------------------------------------
// The car

SIM_TEST("parts go with distance at the table's rate, a worn car's sooner, one long drive wears a car like a thousand short ones, and a fix starts a new part")
{
	const FData& Data = Stage3();
	const double Rate = Data.Reasons[static_cast<int>(EReason::BrokenTailLight)].ChancePerKm;
	for (const char* Name : { "Sedan_Dealer", "Sedan_Private" })
	{
		const double Times = Data.Vehicles[RoadLoad().VehicleRow(Name)].WearTimes;
		int Broken = 0;
		const int Cars = 4000;
		for (int Index = 0; Index < Cars; ++Index)
		{
			int Car = 0;
			FRoad Road = RoadWith(Data, Name, Car, At(1), SeedFor(Index));
			FEvents Events;
			FCents Cost = 0;
			int Minutes = 0;
			if (std::string(Name) == "Sedan_Private")
			{
				EXPECT_TRUE(WrongWith(Road, Data, Car) == Bit(EReason::BrokenTailLight), "it was sold to you with a light out");
				EXPECT_TRUE(Fix(Road, Data, Driver, Car, EReason::BrokenTailLight, Cost, Minutes) == EResult::Done && Cost == 12 * Dollar && Minutes == 15, "twelve dollars");
			}
			EXPECT_TRUE(WrongWith(Road, Data, Car) == 0 && Fix(Road, Data, Driver, Car, EReason::BrokenTailLight, Cost, Minutes) == EResult::NothingToFix && Cost == 0,
				"nothing wrong with it now");
			Drive(Road, Data, Driver, Car, 60000.f, Events);
			Broken += (WrongWith(Road, Data, Car) & Bit(EReason::BrokenTailLight)) != 0 ? 1 : 0;
		}
		EXPECT_NEAR(static_cast<double>(Broken) / Cars, 1.0 - std::exp(-Rate * Times * 60.0), 0.025, std::string(Name) + " after 60 km");
	}
	int Car = 0;
	FRoad Long = RoadWith(Data, "Sedan_Dealer", Car);
	FRoad Short = Long;
	FEvents LongEvents;
	FEvents ShortEvents;
	EXPECT_TRUE(Drive(Long, Data, Driver, Car, 1000000.f, LongEvents) == EResult::Done, "a very long drive");
	for (int Step = 0; Step < 4000; ++Step)
	{
		Drive(Short, Data, Driver, Car, 250.f, ShortEvents);
	}
	EXPECT_TRUE(Describe(Long) == Describe(Short), "the same car after the same distance");
	const auto Sorted = [](FEvents Events)
	{
		std::sort(Events.begin(), Events.end(), [](const FEvent& A, const FEvent& B) { return A.Reason < B.Reason; });
		return Describe(Events);
	};
	EXPECT_TRUE(Sorted(LongEvents) == Sorted(ShortEvents) && LongEvents.size() == 2, "and the same two lights went");
}

SIM_TEST("a new bulb on an old car lasts as long as one on a new car: it counts from the day it went in")
{
	const FData& Data = Stage3();
	const EReason Light = EReason::BrokenTailLight;
	const double Rate = static_cast<double>(Data.Reasons[static_cast<int>(Light)].ChancePerKm);
	int Broken = 0;
	const int Cars = 4000;
	for (int Index = 0; Index < Cars; ++Index)
	{
		int Car = 0;
		FRoad Road = RoadWith(Data, "Sedan_Dealer", Car, At(1), SeedFor(Index));
		Edit(Road, Car).Meters = 2000000.0;
		Edit(Road, Car).Broken = Bit(Light);
		Edit(Road, Car).BreaksAt[static_cast<int>(Light)] = -1.0;
		FEvents Events;
		FCents Cost = 0;
		int Minutes = 0;
		EXPECT_TRUE(Fix(Road, Data, Driver, Car, Light, Cost, Minutes) == EResult::Done, "a new bulb");
		Drive(Road, Data, Driver, Car, 60000.f, Events);
		Broken += (WrongWith(Road, Data, Car) & Bit(Light)) != 0 ? 1 : 0;
	}
	EXPECT_NEAR(static_cast<double>(Broken) / Cars, 1.0 - std::exp(-Rate * 60.0), 0.025, "after 60 km more");
}

SIM_TEST("the tag: your phone says so a few days before it runs out, then every officer can see it, and renewing it lasts a year and puts the car in your name")
{
	const FData& Data = Stage3();
	int Car = 0;
	FRoad Road = RoadWith(Data, "Sedan_Private", Car, At(1, Noon));
	FEvents Events;
	const int Days = Data.Vehicles[RoadLoad().VehicleRow("Sedan_Private")].TagDays;
	AdvanceTo(Road, Data, At(1 + Days, Noon) - 1, Events);
	EXPECT_TRUE(Events.size() == 1 && Events[0].Type == EEvent::TagWarning && Events[0].Vehicle == Car
		&& Events[0].Minute == At(1 + Days - Data.Rules.TagWarnDays, Noon), "a reminder: " + Describe(Events));
	EXPECT_TRUE((WrongWith(Road, Data, Car) & Bit(EReason::ExpiredTag)) == 0, "still good");
	AdvanceTo(Road, Data, At(1 + Days, Noon), Events);
	EXPECT_TRUE(Events.size() == 2 && Events[1].Type == EEvent::TagExpired && (WrongWith(Road, Data, Car) & Bit(EReason::ExpiredTag)) != 0, "and then it isn't");
	FCents Cost = 0;
	int Minutes = 0;
	EXPECT_TRUE(Fix(Road, Data, Driver, Car, EReason::ExpiredTag, Cost, Minutes) == EResult::Done && Cost == 85 * Dollar && Minutes == 60, "the county office");
	EXPECT_TRUE(Edit(Road, Car).InNameOf == Driver && Edit(Road, Car).TagUntil == Road.Minute + static_cast<FMinute>(Data.Rules.TagRenewDays) * MinutesPerDay,
		"a year, in your name");
	EXPECT_TRUE(Fix(Road, Data, Driver, Car, EReason::ExpiredTag, Cost, Minutes) == EResult::NothingToFix && Cost == 0, "nobody pays twice");
	Events.clear();
	AdvanceTo(Road, Data, Road.Minute + 400 * static_cast<FMinute>(MinutesPerDay), Events);
	EXPECT_TRUE(Events.size() == 2 && Events[0].Type == EEvent::TagWarning && Events[1].Type == EEvent::TagExpired, "next year it all happens again");

	FRoad Early = RoadWith(Data, "Sedan_Private", Car, At(1, Noon));
	const FMinute Bought = Edit(Early, Car).TagUntil;
	EXPECT_TRUE(Fix(Early, Data, Driver, Car, EReason::ExpiredTag, Cost, Minutes) == EResult::Done, "you can do it the day you buy the car");
	EXPECT_TRUE(Edit(Early, Car).TagUntil == Bought + static_cast<FMinute>(Data.Rules.TagRenewDays) * MinutesPerDay, "and lose none of the days it had left");
	int Dealer = 0;
	FRoad Paid = RoadWith(Data, "Sedan_Dealer", Dealer);
	FRoad Soon = Paid;
	const FMinute RunsOut = Edit(Soon, Dealer).TagUntil;
	const FMinute Reminder = RunsOut - static_cast<FMinute>(Data.Rules.TagWarnDays) * MinutesPerDay;
	AdvanceTo(Soon, Data, Reminder - 1, Events);
	EXPECT_TRUE(Fix(Soon, Data, Driver, Dealer, EReason::ExpiredTag, Cost, Minutes) == EResult::NothingToFix, "too soon to renew one in your name");
	AdvanceTo(Soon, Data, Reminder, Events);
	EXPECT_TRUE(Fix(Soon, Data, Driver, Dealer, EReason::ExpiredTag, Cost, Minutes) == EResult::Done
		&& Edit(Soon, Dealer).TagUntil == RunsOut + static_cast<FMinute>(Data.Rules.TagRenewDays) * MinutesPerDay, "from the reminder on you can, and keep the days it had left");
	EXPECT_TRUE(Fix(Paid, Data, Driver, Dealer, EReason::ExpiredTag, Cost, Minutes) == EResult::NothingToFix, "a dealer's car needs no paperwork");
	const int Bike = Buy(Paid, Data, "Bike");
	EXPECT_TRUE(Fix(Paid, Data, Driver, Bike, EReason::ExpiredTag, Cost, Minutes) == EResult::NothingToFix
		&& Fix(Paid, Data, Driver, Bike, EReason::Speeding, Cost, Minutes) == EResult::NothingToFix, "a bike has none, and nobody can fix speeding");
}

SIM_TEST("what fits where: two ounces in your jacket, over two kilos in a backpack, and a trunk for more than anyone has yet")
{
	const FData& Data = Stage3();
	const int Bike = RoadLoad().VehicleRow("Bike");
	const int Car = RoadLoad().VehicleRow("Sedan_Dealer");
	EXPECT_NEAR(RoomGrams(Data, EPlace::OnYou, -1), 50, 0.01, "about two ounces on you");
	EXPECT_NEAR(RoomGrams(Data, EPlace::Bag, -1), 2500, 0.1, "a backpack");
	EXPECT_NEAR(RoomGrams(Data, EPlace::Bag, Bike), 4000, 0.1, "a backpack and a bike's rack");
	EXPECT_NEAR(RoomGrams(Data, EPlace::Bag, Car), 2500, 0.1, "the same backpack on the back seat");
	EXPECT_NEAR(RoomGrams(Data, EPlace::Trunk, Car), 40000, 1, "the trunk");
	EXPECT_TRUE(RoomGrams(Data, EPlace::Trunk, -1) == 0.f && RoomGrams(Data, EPlace::Trunk, Bike) == 0.f && RoomGrams(Data, EPlace::Loose, -1) == 0.f,
		"no trunk and no seat without a car");
	EXPECT_NEAR(RoomGrams(RoadLoad("Update1").Data, EPlace::Compartment, RoadLoad("Update1").VehicleRow("Sedan_Dealer")), 800, 0.1, "a compartment holds under a kilo");
}

SIM_TEST("cars come and go: ids are never reused, a sold car is gone, and there is room for eight")
{
	const FData& Data = Stage3();
	int First = 0;
	FRoad Road = RoadWith(Data, "Bike", First);
	EXPECT_TRUE(RemoveVehicle(Road, Data, First) == EResult::Done && FindVehicle(Road, First) == nullptr, "sold");
	EXPECT_TRUE(RemoveVehicle(Road, Data, First) == EResult::NoSuchVehicle, "once");
	int Last = 0;
	for (int Index = 0; Index < MaxVehicles; ++Index)
	{
		const int Next = Buy(Road, Data, "Bike");
		EXPECT_TRUE(Next > First && Next > Last, "a new number every time");
		Last = Next;
	}
	int None = 0;
	EXPECT_TRUE(AddVehicle(Road, Data, Driver, RoadLoad().VehicleRow("Bike"), None) == EResult::Full && None == 0, "no room for a ninth");
	FData Later = Data;
	Later.Vehicles[0].bActive = false;
	EXPECT_TRUE(AddVehicle(Road, Later, Driver, 0, None) == EResult::NoSuchVehicle && AddVehicle(Road, Data, Driver, -1, None) == EResult::NoSuchVehicle
		&& AddVehicle(Road, Data, Driver, MaxVehicleRows, None) == EResult::NoSuchVehicle, "nor for one that doesn't exist yet");
}

// ---------------------------------------------------------------------------
// Deliveries

SIM_TEST("a delivery: nobody's home too early, then there's a window that is on time, an hour that is late, and after that they've given up")
{
	const FData& Data = Stage3();
	const FMinute From = At(2, 15);
	const float Hours = 2.f;
	const FMinute Until = From + 2 * MinutesPerHour;
	const auto TurnUp = [&](FMinute When)
	{
		FRoad Road = NewRoad(Data, 1, At(2, 9));
		FEvents Events;
		EXPECT_TRUE(AddDelivery(Road, Data, 31, 2, 9, From, Hours) == EResult::Done && WaitingCount(Road) == 1, "ordered");
		AdvanceTo(Road, Data, When, Events);
		const EArrival Arrival = HandOver(Road, Data, Driver, 31);
		EXPECT_TRUE(Arrival == EArrival::TooEarly || HandOver(Road, Data, Driver, 31) == EArrival::NotExpected, "nobody buys it twice");
		return Arrival;
	};
	EXPECT_TRUE(TurnUp(From - Data.Rules.EarlyMinutes - 1) == EArrival::TooEarly, "too early");
	EXPECT_TRUE(TurnUp(From - Data.Rules.EarlyMinutes) == EArrival::OnTime && TurnUp(From) == EArrival::OnTime && TurnUp(Until) == EArrival::OnTime, "on time");
	EXPECT_TRUE(TurnUp(Until + 1) == EArrival::Late && TurnUp(Until + Data.Rules.LateMinutes) == EArrival::Late, "late");
	EXPECT_TRUE(TurnUp(Until + Data.Rules.LateMinutes + 1) == EArrival::NotExpected, "gone");

	FRoad Road = NewRoad(Data, 1, At(2, 9));
	FEvents Events;
	AddDelivery(Road, Data, 31, 2, 9, From, Hours);
	AdvanceTo(Road, Data, At(4), Events);
	EXPECT_TRUE(Events.size() == 3 && Events[0].Type == EEvent::WindowOpens && Events[0].Minute == From && Events[1].Type == EEvent::RunningLate
		&& Events[1].Minute == Until && Events[2].Type == EEvent::GaveUp && Events[2].Minute == Until + Data.Rules.LateMinutes + 1
		&& Events[2].Order == 31 && Events[2].Customer == 2, "they open up, they ask where you are, they give up: " + Describe(Events));
	EXPECT_TRUE(WaitingCount(Road) == 0 && FindDelivery(Road, 31) != nullptr && FindDelivery(Road, 31)->State == EDelivery::Missed, "missed");
}

SIM_TEST("an order for right now: they're already waiting, so the phone only says when you're late, and a window that ends this minute is no window")
{
	const FData& Data = Stage3();
	FRoad Road = NewRoad(Data, 1, At(2, 15));
	FEvents Events;
	EXPECT_TRUE(AddDelivery(Road, Data, 1, 0, 9, Road.Minute - MinutesPerHour, 1.f) == EResult::NotNow && WaitingCount(Road) == 0, "shut this minute");
	EXPECT_TRUE(AddDelivery(Road, Data, 1, 0, 9, Road.Minute, 1.f) == EResult::Done, "wanted now");
	AdvanceTo(Road, Data, At(4), Events);
	EXPECT_TRUE(Events.size() == 2 && Events[0].Type == EEvent::RunningLate && Events[1].Type == EEvent::GaveUp, "late, then gone: " + Describe(Events));
}

SIM_TEST("calling off: before the window it costs only the sale, with someone waiting it's a missed meeting")
{
	const FData& Data = Stage3();
	FRoad Road = NewRoad(Data, 1, At(2, 9));
	FEvents Events;
	AddDelivery(Road, Data, 1, 0, 9, At(2, 15), 2.f);
	AddDelivery(Road, Data, 2, 1, 9, At(2, 15), 2.f);
	EArrival Arrival = EArrival::Count;
	EXPECT_TRUE(CallOff(Road, Data, 1, Arrival) == EResult::Done && Arrival == EArrival::NotExpected, "in good time");
	AdvanceTo(Road, Data, At(2, 15), Events);
	EXPECT_TRUE(CallOff(Road, Data, 2, Arrival) == EResult::Done && Arrival == EArrival::Missed, "with their coat on");
	EXPECT_TRUE(CallOff(Road, Data, 2, Arrival) == EResult::NoSuchOrder && CallOff(Road, Data, 77, Arrival) == EResult::NoSuchOrder && Arrival == EArrival::NotExpected, "once");
	EXPECT_TRUE(WaitingCount(Road) == 0 && HandOver(Road, Data, Driver, 1) == EArrival::NotExpected, "nobody's waiting now");
	Events.clear();
	AdvanceTo(Road, Data, At(5), Events);
	EXPECT_TRUE(Events.empty(), "and nobody texts about it");
}

SIM_TEST("a run is clean when something was delivered, nothing was late, nobody stopped you and nothing got scraped")
{
	const FData Data = Strict();
	int Car = 0;
	const FRoad Start = RoadWith(Data, "Sedan_Dealer", Car);
	FEvents Events;
	const auto Run = [&](bool bDeliver, bool bLate, bool bStopped, bool bScraped, bool bDrives)
	{
		FRoad Road = Start;
		EXPECT_TRUE(AddDelivery(Road, Data, 1, 0, 9, Road.Minute, 1.f) == EResult::Done && LeaveHome(Road, Data, Driver) == EResult::Done, "out of the door");
		EXPECT_TRUE(LeaveHome(Road, Data, Driver) == EResult::NotNow, "already out");
		if (bDrives)
		{
			Drive(Road, Data, Driver, Car, 300.f, Events);
		}
		if (bStopped)
		{
			StopFor(Road, Data, OnThePhone(Car), FLoad{});
		}
		AdvanceTo(Road, Data, Road.Minute + (bLate ? 90 : 20), Events);
		if (bDeliver)
		{
			HandOver(Road, Data, Driver, 1);
		}
		const FRunEnd End = ComeHome(Road, Data, Driver, bScraped);
		EXPECT_TRUE(End.Result == EResult::Done && End.Minutes == (bLate ? 90 : 20) && End.bDrove == bDrives, "home again");
		EXPECT_TRUE(End.Handed == (bDeliver ? 1 : 0) && End.Late == (bDeliver && bLate ? 1 : 0) && End.Stops == (bStopped ? 1 : 0), "the tally");
		EXPECT_TRUE(ComeHome(Road, Data, Driver, false).Result == EResult::NotNow, "home is home");
		return End;
	};
	EXPECT_TRUE(Run(true, false, false, false, true).bClean && Run(true, false, false, false, false).bClean, "clean, by car or on foot");
	EXPECT_TRUE(!Run(false, false, false, false, true).bClean, "a drive with nothing delivered is only a drive");
	EXPECT_TRUE(!Run(true, true, false, false, true).bClean, "late");
	EXPECT_TRUE(!Run(true, false, true, false, true).bClean, "stopped");
	EXPECT_TRUE(!Run(true, false, false, true, true).bClean, "scraped");
}

SIM_TEST("a run starts from nothing, however the last one went")
{
	const FData Data = Strict();
	int Car = 0;
	FRoad Road = RoadWith(Data, "Sedan_Dealer", Car);
	FEvents Events;
	AddDelivery(Road, Data, 1, 0, 9, Road.Minute, 1.f);
	AddDelivery(Road, Data, 2, 0, 9, Road.Minute, 24.f);
	LeaveHome(Road, Data, Driver);
	Drive(Road, Data, Driver, Car, 300.f, Events);
	StopFor(Road, Data, OnThePhone(Car), FLoad{});
	AdvanceTo(Road, Data, Road.Minute + 90, Events);
	EXPECT_TRUE(HandOver(Road, Data, Driver, 1) == EArrival::Late, "late");
	const FRunEnd Bad = ComeHome(Road, Data, Driver, true);
	EXPECT_TRUE(Bad.Handed == 1 && Bad.Late == 1 && Bad.Stops == 1 && Bad.bDrove && !Bad.bClean, "one to forget");
	EXPECT_TRUE(LeaveHome(Road, Data, Driver) == EResult::Done && HandOver(Road, Data, Driver, 2) == EArrival::OnTime, "out again, on foot");
	const FRunEnd Good = ComeHome(Road, Data, Driver, false);
	EXPECT_TRUE(Good.Handed == 1 && Good.Late == 0 && Good.Stops == 0 && !Good.bDrove && Good.Minutes == 0 && Good.bClean, "forgotten");
}

SIM_TEST("in co-op everyone has their own run, and whoever drives a friend to the door gets the practice too")
{
	const FData Data = Strict();
	constexpr int Friend = 1;
	int Car = 0;
	const FRoad Start = RoadWith(Data, "Sedan_Dealer", Car);
	const auto Run = [&](int BroughtBy, bool bLate)
	{
		FRoad Road = Start;
		FEvents Events;
		AddDelivery(Road, Data, 1, 0, 9, Road.Minute, 1.f);
		LeaveHome(Road, Data, Driver);
		LeaveHome(Road, Data, Friend);
		Drive(Road, Data, Driver, Car, 300.f, Events);
		AdvanceTo(Road, Data, Road.Minute + (bLate ? 90 : 20), Events);
		EXPECT_TRUE(HandOver(Road, Data, Friend, 1, BroughtBy) == (bLate ? EArrival::Late : EArrival::OnTime), "the friend knocks");
		return Road;
	};
	FRoad Together = Run(Driver, false);
	const FRunEnd Drove = ComeHome(Together, Data, Driver, false);
	const FRunEnd Knocked = ComeHome(Together, Data, Friend, false);
	EXPECT_TRUE(Drove.bClean && Drove.bDrove && Drove.Handed == 1, "a clean run at the wheel");
	EXPECT_TRUE(Knocked.bClean && !Knocked.bDrove && Knocked.Handed == 1, "and one in the passenger seat");
	FRoad Late = Run(Driver, true);
	EXPECT_TRUE(ComeHome(Late, Data, Driver, false).Late == 1 && ComeHome(Late, Data, Friend, false).Late == 1, "late is late for both");
	for (const int Nobody : { -1, Friend, MaxPlayers, 99 })
	{
		FRoad Apart = Run(Nobody, false);
		EXPECT_TRUE(ComeHome(Apart, Data, Driver, false).Handed == 0 && ComeHome(Apart, Data, Friend, false).Handed == 1, "nobody brought them: it's theirs alone, and counts once");
	}

	FRoad Stopped = Start;
	EXPECT_TRUE(LeaveHome(Stopped, Data, Driver) == EResult::Done && LeaveHome(Stopped, Data, Friend) == EResult::Done
		&& MeetPatrol(Stopped, Data, Friend, OnThePhone(Car)), "the friend is pulled over");
	EXPECT_TRUE(Stopped.Travelers[Friend].Stops == 1 && Stopped.Travelers[Friend].NoStopBefore > Stopped.Minute && Stopped.Travelers[Driver].Stops == 0
		&& Stopped.Travelers[Driver].NoStopBefore == 0, "their stop, and their half day without another");
}

SIM_TEST("orders are kept apart: one number once at a time, nonsense refused, a full book says so, and finished ones make room")
{
	const FData& Data = Stage3();
	FRoad Road = NewRoad(Data, 1, At(1, 9));
	EXPECT_TRUE(AddDelivery(Road, Data, 0, 0, 1, At(1, 12), 2.f) == EResult::NoSuchOrder && AddDelivery(Road, Data, -4, 0, 1, At(1, 12), 2.f) == EResult::NoSuchOrder,
		"orders count from 1");
	EXPECT_TRUE(AddDelivery(Road, Data, 1, 0, 1, At(1, 12), 0.f) == EResult::NotNow
		&& AddDelivery(Road, Data, 1, 0, 1, At(1, 12), std::numeric_limits<float>::quiet_NaN()) == EResult::NotNow, "nobody waits for no time at all");
	EXPECT_TRUE(AddDelivery(Road, Data, 1, 0, 1, At(1, 1), 1.f) == EResult::NotNow, "nor for a window that has already shut");
	for (int Order = 1; Order <= MaxDeliveries; ++Order)
	{
		EXPECT_TRUE(AddDelivery(Road, Data, Order, Order, 1, At(1, 12), 2.f) == EResult::Done, "order " + std::to_string(Order));
	}
	EXPECT_TRUE(AddDelivery(Road, Data, 5, 0, 1, At(1, 12), 2.f) == EResult::NotNow, "they already asked");
	EXPECT_TRUE(AddDelivery(Road, Data, 500, 0, 1, At(1, 12), 2.f) == EResult::Full && WaitingCount(Road) == MaxDeliveries, "that's all anyone can remember");
	FEvents Events;
	AdvanceTo(Road, Data, At(1, 12), Events);
	EXPECT_TRUE(HandOver(Road, Data, Driver, 7) == EArrival::OnTime && AddDelivery(Road, Data, 500, 0, 1, At(1, 18), 2.f) == EResult::Done, "one done, one more");
	EXPECT_TRUE(FindDelivery(Road, 500) != nullptr && FindDelivery(Road, 7) == nullptr, "in the same place in the book");
}

// ---------------------------------------------------------------------------
// Saves, clocks and nonsense

SIM_TEST("one call for a month gives the same road as a call every few minutes, the same seed gives the same story, and a copy plays on exactly like the original")
{
	const FData& Data = Stage3();
	// Two cars whose tags run out, and a book of orders nobody turns up for.
	int Car = 0;
	FRoad Jump = RoadWith(Data, "Sedan_Private", Car, At(1, 7) + 13);
	Buy(Jump, Data, "Sedan_Private");
	for (int Order = 1; Order <= 30; ++Order)
	{
		AddDelivery(Jump, Data, Order, Order % 6, 1, At(1 + Order % 20, 9 + Order % 11, Order), 1.f + static_cast<float>(Order % 4));
	}
	FRoad Steps = Jump;
	FEvents JumpEvents;
	FEvents StepEvents;
	AdvanceTo(Jump, Data, At(31), JumpEvents);
	while (Steps.Minute < At(31))
	{
		AdvanceTo(Steps, Data, std::min<FMinute>(Steps.Minute + 17, At(31)), StepEvents);
	}
	EXPECT_TRUE(JumpEvents.size() > 90 && Describe(JumpEvents) == Describe(StepEvents) && Describe(Jump) == Describe(Steps), "one jump and 17 minutes at a time agree");

	// A month of driving badly, with every choice made by the test's own dice.
	const auto Play = [&Data](FRoad& Road, int Vehicle, FMinute Until, std::uint64_t Choices)
	{
		FDice Dice{ Choices };
		FEvents Events;
		std::string Text;
		while (Road.Minute < Until)
		{
			AdvanceTo(Road, Data, Road.Minute + 60 + Dice.Below(400), Events);
			Drive(Road, Data, Driver, Vehicle, 4000.f, Events);
			FSeen Seen = OnThePhone(Vehicle);
			Seen.bSpeeding = Dice.Roll(0.5);
			Seen.bSuspect = Dice.Roll(0.3);
			if (MeetPatrol(Road, Data, Driver, Seen))
			{
				const FStopEnd End = Finish(Road, Data, Carry(Dice.Roll(0.2) ? EPlace::Loose : EPlace::Trunk, 10.f), { "Why_NameIt", "Where_Home", "Look_No", EReason::PhoneAtWheel });
				Text += std::to_string(static_cast<int>(End.Reason)) + "/" + std::to_string(static_cast<int>(End.Search)) + "/" + std::to_string(End.Ticket) + ";";
			}
		}
		return Text + Describe(Events) + Describe(Road);
	};
	const auto Story = [&](std::uint64_t Seed)
	{
		int Vehicle = 0;
		FRoad Road = RoadWith(Data, "Sedan_Private", Vehicle, At(1, 7), Seed);
		return Play(Road, Vehicle, At(31), 4);
	};
	EXPECT_TRUE(Story(77) == Story(77), "the same seed and the same choices");
	EXPECT_TRUE(Story(77) != Story(78), "another seed tells another story");

	FRoad Road = RoadWith(Data, "Sedan_Private", Car, At(1, 7), 5);
	Play(Road, Car, At(11), 6);
	MeetPatrol(Road, Data, Driver, OnThePhone(Car)); // perhaps saved in the middle of a stop
	FRoad Copy;
	std::memcpy(static_cast<void*>(&Copy), static_cast<const void*>(&Road), sizeof Road); // the way a save will
	EXPECT_TRUE(Play(Road, Car, At(40), 8) == Play(Copy, Car, At(40), 8), "a reload can't re-roll a stop or a tail light");
}

SIM_TEST("nonsense in, nothing broken: time backwards, players and cars that aren't there, distances and loads that aren't numbers")
{
	const FData& Data = RoadLoad("Update1").Data;
	const float Not = std::numeric_limits<float>::quiet_NaN();
	const float Endless = std::numeric_limits<float>::infinity();
	int Car = 0;
	FRoad Road = RoadWith(Data, "Sedan_Dealer", Car, At(10));
	const std::string Before = Describe(Road);
	FEvents Events;
	FStopEnd End;
	FCents Cost = 0;
	int Minutes = 0;
	AdvanceTo(Road, Data, At(2), Events);
	EXPECT_TRUE(Road.Minute == At(10) && Events.empty(), "time doesn't run backwards");
	for (const int Player : { -1, MaxPlayers, 99 })
	{
		EXPECT_TRUE(!MeetPatrol(Road, Data, Player, OnThePhone(Car)) && ReasonsNow(Road, Data, Player, OnThePhone(Car)) == 0, "nobody there to stop");
		EXPECT_TRUE(LeaveHome(Road, Data, Player) == EResult::NotNow && ComeHome(Road, Data, Player, false).Result == EResult::NotNow, "nobody to leave home");
		EXPECT_TRUE(OfficerArrives(Road, Data, Player, FLoad{}, false, End) == EResult::NotNow
			&& Answer(Road, Data, Player, 0, EReason::Count, 0, End) == EResult::NotNow, "nobody to ask");
	}
	for (const int Vehicle : { 0, -3, 99 })
	{
		EXPECT_TRUE(Drive(Road, Data, Driver, Vehicle, 100.f, Events) == EResult::NoSuchVehicle && Fix(Road, Data, Driver, Vehicle, EReason::ExpiredTag, Cost, Minutes) == EResult::NoSuchVehicle
			&& RemoveVehicle(Road, Data, Vehicle) == EResult::NoSuchVehicle && WrongWith(Road, Data, Vehicle) == 0, "no such car");
	}
	for (const float Meters : { Not, Endless, -Endless, -500.f })
	{
		EXPECT_TRUE(Drive(Road, Data, Driver, Car, Meters, Events) == EResult::Done, "a drive of no distance");
	}
	EXPECT_TRUE(Fix(Road, Data, Driver, Car, EReason::Count, Cost, Minutes) == EResult::NothingToFix && Fix(Road, Data, Driver, Car, static_cast<EReason>(200), Cost, Minutes) == EResult::NothingToFix,
		"nothing by that name to fix");
	EXPECT_TRUE(Describe(Road) == Before && Events.empty(), "and none of it left a mark");
	EXPECT_TRUE(RoomGrams(Data, EPlace::Count, 0) == 0.f && RoomGrams(Data, EPlace::Trunk, 99) == 0.f && RoomGrams(Data, EPlace::Trunk, -7) == 0.f, "no room in places that aren't there");
	EXPECT_TRUE(AddDelivery(Road, Data, 3, 0, 1, std::numeric_limits<FMinute>::max(), 2.f) == EResult::NotNow
		&& AddDelivery(Road, Data, 3, 0, 1, std::numeric_limits<FMinute>::min(), 2.f) == EResult::NotNow && AddDelivery(Road, Data, 3, 0, 1, At(11), Endless) == EResult::NotNow,
		"no windows at the end of time");

	// Loads that aren't numbers, or below nothing, at every kind of stop.
	for (const float Grams : { Not, Endless, -Endless, -5.f, 1.0e30f })
	{
		for (int Place = 0; Place < PlaceCount; ++Place)
		{
			FLoad Load = Carry(static_cast<EPlace>(Place), Grams, Grams);
			Load.At[Place].Cash = -500 * Dollar;
			EXPECT_TRUE(std::isfinite(SmellAtWindow(Data, Load, true)) && SmellAtWindow(Data, Load, true) >= 0.f, "smell stays a number");
			for (const char* Look : { "Look_Yes", "Look_No" })
			{
				int Vehicle = 0;
				FRoad Street = RoadWith(Nosy(Data), "Sedan_Dealer", Vehicle);
				const FStopEnd Stop = StopFor(Street, Nosy(Data), OnThePhone(Vehicle), Load, { "Why_NoIdea", "Where_Home", Look });
				EXPECT_TRUE(std::isfinite(Stop.Grams) && Stop.Grams >= 0.f && Stop.Cash >= 0 && Stop.Ticket >= 0, "and so does what police take");
				CaseSim::FCase Case = NewFile();
				TellCase(Case, Police(), Stop);
				EXPECT_TRUE(std::isfinite(CaseSim::Strength(Case, Police())), "and so does the case");
			}
		}
	}
	for (const float Bad : { Not, Endless, -Endless, -4.f, 0.f })
	{
		EXPECT_TRUE(std::isfinite(PatrolsMet(Data, Bad, 100.f, 12.f)) && std::isfinite(PatrolsMet(Data, 4.f, Bad, 12.f)) && std::isfinite(PatrolsMet(Data, 4.f, 100.f, Bad)), "patrols stay a number");
		const float Chance = StopChance(Data, ~0u, Bad, true);
		EXPECT_TRUE(Chance >= 0.f && Chance <= 1.f, "and chances stay chances");
	}

	// Switched on with empty tables: a road with nothing on it.
	FData Empty;
	Empty.Rules.bEnabled = true;
	FRoad Bare = NewRoad(Empty, 3, At(1));
	EXPECT_TRUE(!MeetPatrol(Bare, Empty, Driver, OnThePhone(1)) && AddVehicle(Bare, Empty, Driver, 0, Car) == EResult::NoSuchVehicle && PatrolsMet(Empty, 4.f, 100.f, 12.f) == 0.f, "nothing happens on it");
	AdvanceTo(Bare, Empty, At(30), Events);
	EXPECT_TRUE(Bare.Minute == At(30) && Events.empty(), "however long you wait");
}

// ---------------------------------------------------------------------------
// The rest of the game

namespace
{
	// Two weeks of the one-room demo, as text: every order, sale and rent day, and all
	// its heat, hour by hour. With the road's data, everything a player could do on the
	// road is tried too, wired up the way stage 3 will wire it: what a stop finds goes
	// to the same case file.
	struct FDemoRun
	{
		std::string Text;
		int Stops = 0;
		int Handed = 0;
		int RoadEvents = 0;
		int CaseItems = 0;
	};

	FDemoRun PlayDemo(const EconomySim::FSetup& Selling, const HeatSim::FData& Heat, const CaseSim::FData& CaseData, const FData* RoadData)
	{
		namespace Econ = EconomySim;
		FDemoRun Run;
		Econ::FEvents Texts;
		Econ::FEconomy Economy = Econ::NewEconomy(Selling, Selling.Rules.WakeUpHour * Econ::MinutesPerHour, 7, Texts);
		HeatSim::FHeat Room = HeatSim::NewHeat(Heat, 7);
		CaseSim::FCase Case = CaseSim::NewCase(CaseData, 7, You, Home, Economy.Minute);
		FRoad Road = RoadData != nullptr ? NewRoad(*RoadData, 7, Economy.Minute) : FRoad{};
		int Car = 0;
		if (RoadData != nullptr)
		{
			AddVehicle(Road, *RoadData, Driver, RoadLoad().VehicleRow("Sedan_Private"), Car);
			LeaveHome(Road, *RoadData, Driver);
		}
		const auto Note = [&Run](const std::string& Text) { Run.Text += Text + ";"; };
		const Econ::FMinute End = Econ::StartOfDay(15) + Selling.Rules.WakeUpHour * Econ::MinutesPerHour;
		while (Economy.Minute < End)
		{
			Econ::FEvents Events;
			Econ::AdvanceTo(Economy, Selling, Economy.Minute + Econ::MinutesPerHour, Events);
			FEvents Seen;
			if (RoadData != nullptr)
			{
				AdvanceTo(Road, *RoadData, Economy.Minute, Seen);
			}
			// A player who takes every order and hands over the right bag.
			for (size_t Index = 0; Index < Events.size(); ++Index)
			{
				const Econ::FEvent Event = Events[Index];
				Note(std::to_string(static_cast<int>(Event.Type)) + "@" + std::to_string(Event.Minute) + "=" + std::to_string(Event.Amount));
				Econ::FEvents More;
				if (Event.Type == Econ::EEventType::OrderTexted)
				{
					Econ::AnswerOrder(Economy, Selling, Event.OrderId, true, More);
					if (RoadData != nullptr)
					{
						AddDelivery(Road, *RoadData, Event.OrderId, 0, 1, Economy.Minute, 3.f);
						Run.Handed += HandOver(Road, *RoadData, Driver, Event.OrderId) == EArrival::OnTime ? 1 : 0;
					}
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
			if (RoadData != nullptr)
			{
				Drive(Road, *RoadData, Driver, Car, 2000.f, Seen);
				FSeen Look = OnThePhone(Car);
				LookUp(Case, CaseData, Road, Driver, Look);
				const int Items = Case.ItemCount;
				FStopEnd Stop;
				if (MeetPatrol(Road, *RoadData, Driver, Look))
				{
					Stop = Finish(Road, *RoadData, Carry(EPlace::Loose, 20.f));
				}
				Run.Stops += Stop.bOver ? 1 : 0;
				Run.RoadEvents += static_cast<int>(Seen.size());
				TellCase(Case, CaseData, Stop);
				Run.CaseItems += Case.ItemCount - Items;
			}
			HeatSim::FHourConditions Smelly; // a grow that leaks a little, so there is heat to compare
			Smelly.SmellInHallway = 2.5f;
			const HeatSim::FHourReport Hour = HeatSim::AdvanceGameHour(Room, Heat, Smelly);
			CaseSim::SyncHeat(Case, CaseData, Room.LifetimeAdded, Home);
			const CaseSim::FHourReport Report = CaseSim::AdvanceGameHour(Case, CaseData);
			char Line[160];
			std::snprintf(Line, sizeof Line, "heat %.9g level %d case %.9g items %d", static_cast<double>(Hour.Heat), Hour.Level, static_cast<double>(Report.Strength), Case.ItemCount);
			Note(Line);
		}
		Note("cash " + std::to_string(Economy.Cash));
		return Run;
	}
}

SIM_TEST("the one-room demo plays exactly the same with the road wired in: every order, sale, rent day and point of heat, for both presets")
{
	const SimTest::FEconomyData Selling = SimTest::LoadEconomyData(Root() + "/Data", "VersionOne");
	for (const char* Preset : { "VersionOne", "FullDemo" })
	{
		const std::string Name = Preset;
		const SimTest::FHeatDataLoad Heat = SimTest::LoadHeatData(Root() + "/Data", Preset);
		const SimTest::FCaseDataLoad CaseData = SimTest::LoadCaseDataForPreset(Root() + "/Data", Preset);
		const SimTest::FRoadDataLoad Demo = SimTest::LoadRoadDataForPreset(Root() + "/Data", Preset);
		EXPECT_TRUE(Selling.Problems.empty() && Heat.Problems.empty() && CaseData.Problems.empty() && Demo.Problems.empty(), Name + ": the demo's tables load cleanly");
		const FDemoRun Plain = PlayDemo(Selling.Setup, Heat.Data, CaseData.Data, nullptr);
		const FDemoRun Wired = PlayDemo(Selling.Setup, Heat.Data, CaseData.Data, &Demo.Data);
		EXPECT_TRUE(Plain.Text.size() > 10000, Name + ": the scripted fortnight sells something and makes heat");
		EXPECT_TRUE(Wired.Text == Plain.Text, Name + ": every order, sale, rent day and point of heat is the same");
		EXPECT_TRUE(Wired.Stops == 0 && Wired.Handed == 0 && Wired.RoadEvents == 0 && Wired.CaseItems == 0, Name + ": there is no road");
	}
	// The comparison can fail: with stage 3's road the same wiring changes the case.
	const SimTest::FHeatDataLoad Heat = SimTest::LoadHeatData(Root() + "/Data", "FullDemo");
	const FDemoRun Without = PlayDemo(Selling.Setup, Heat.Data, Police(), nullptr);
	const FDemoRun With = PlayDemo(Selling.Setup, Heat.Data, Police(), &Stage3());
	EXPECT_TRUE(With.Stops > 0 && With.Handed > 0 && With.RoadEvents > 0 && With.CaseItems > 0, "in stage 3 the same wiring does something");
	EXPECT_TRUE(With.Text != Without.Text, "and it shows in the case");
}

SIM_TEST("bringing orders to people instead of having them knock keeps your own hallway quiet")
{
	const SimTest::FHeatDataLoad Heat = SimTest::LoadHeatData(Root() + "/Data", "FullDemo");
	const auto Fortnight = [&Heat](int Knocks, int Brought)
	{
		const FData& Data = Stage3();
		HeatSim::FHeat Room = HeatSim::NewHeat(Heat.Data, 7);
		FRoad Road = NewRoad(Data, 7, Room.Minute);
		FEvents Events;
		int Order = 1;
		float Peak = 0.f;
		while (HeatSim::DayOf(Room.Minute) <= 14)
		{
			const int Hour = HeatSim::HourOfDay(Room.Minute);
			if (Hour == 15)
			{
				LeaveHome(Road, Data, Driver);
				for (int Door = 0; Door < Brought; ++Door, ++Order)
				{
					AddDelivery(Road, Data, Order, Door, 1, Road.Minute, 2.f);
					EXPECT_TRUE(HandOver(Road, Data, Driver, Order) == EArrival::OnTime, "brought to their door");
				}
				EXPECT_TRUE(ComeHome(Road, Data, Driver, false).Handed == Brought, "and home again");
			}
			if (Hour >= 15 && Hour < 15 + Knocks)
			{
				HeatSim::RecordVisitor(Room, Heat.Data, false);
				HeatSim::RecordSale(Room, Heat.Data, false);
			}
			Peak = std::max(Peak, HeatSim::AdvanceGameHour(Room, Heat.Data, HeatSim::FHourConditions{}).Heat);
			AdvanceTo(Road, Data, Room.Minute, Events);
		}
		return Peak;
	};
	const float Door = Fortnight(4, 0);
	const float Both = Fortnight(2, 2);
	const float Brought = Fortnight(0, 4);
	std::printf("    a fortnight of four orders a day peaks at %.1f heat at your own door, %.1f half and half, %.1f all brought to them\n",
		static_cast<double>(Door), static_cast<double>(Both), static_cast<double>(Brought));
	EXPECT_TRUE(Door > 5.f && Both < 0.7f * Door && Brought == 0.f, "the hallway only knows about people who come to it");
}

// ---------------------------------------------------------------------------
// Eight weeks on the real streets

namespace
{
	struct FBlock
	{
		std::string Name;
		double X = 0.0;
		double Y = 0.0;
		float Patrols = 0.f; // cars a day (PatrolsPerDay)
		double Buyers = 0.0; // people there who might buy
	};

	// The blocks the player can walk to by a release, home first (Data/World/DT_Blocks.csv).
	std::vector<FBlock> BlocksBy(const char* Release)
	{
		std::vector<FBlock> Blocks;
		std::vector<std::string> Problems;
		const int Last = CaseSim::FindName(CaseSim::ReleaseNames, CaseSim::ReleaseCount, Release);
		const SimTest::FCsvTable Table = SimTest::ReadCsv(Root() + "/Data/World/DT_Blocks.csv");
		for (const std::vector<std::string>& Entry : Table.Rows)
		{
			const auto Number = [&](const char* Column)
			{
				float Value = 0.f;
				SimTest::NumberCell(Table, Entry, Column, Value, Entry[0], Problems);
				return Value;
			};
			const int Walk = CaseSim::FindName(CaseSim::ReleaseNames, CaseSim::ReleaseCount, SimTest::Cell(Table, Entry, "WalkRelease").c_str());
			if (Walk >= 0 && Walk <= Last) // -1 is a block planned for later than any release here
			{
				Blocks.push_back({ Entry[0], Number("CenterXM"), Number("CenterYM"), Number("PatrolsPerDay"),
					static_cast<double>(Number("Residents")) * Number("CustomerShare") });
			}
		}
		EXPECT_TRUE(Problems.empty() && !Blocks.empty() && Blocks[0].Name == "Kilnside_Halcyon", "the town's blocks load, home first");
		return Blocks;
	}

	constexpr double DoorMeters = 40.0;    // from the street to somebody's door

	double Distance(const FBlock& From, const FBlock& To)
	{
		return std::fabs(From.X - To.X) + std::fabs(From.Y - To.Y) + DoorMeters;
	}

	// How somebody drives, packs and talks. The shares are of the moments an officer
	// could look: guesses until playtests can count them.
	struct FHabits
	{
		const char* Name;
		double Night;     // share of runs made after dark
		double Phone;     // the phone is in their hand
		double Speeding;
		double LightsOff; // after dark
		double Fixes;     // a day, that they notice something broken and fix it
		EPlace Place;     // where the orders ride
		bool bProof;      // in smell-proof bags
		double Hides;     // with the officer walking up, they stuff it in their jacket and are seen doing it
		double SaysYes;   // to a search
		FWords Words;
	};
	const FHabits Careful{ "careful", 0.0, 0.0, 0.0, 0.0, 1.0, EPlace::Trunk, true, 0.0, 0.0, { "Why_NameIt", "Where_Home" } };
	const FHabits NightOwl{ "careful, only at night", 1.0, 0.0, 0.0, 0.0, 1.0, EPlace::Trunk, true, 0.0, 0.0, { "Why_NameIt", "Where_Home" } };
	const FHabits Ordinary{ "ordinary", 0.3, 0.1, 0.25, 0.1, 0.33, EPlace::Bag, false, 0.0, 0.3, { "Why_NoIdea", "Where_Home" } };
	const FHabits Careless{ "careless", 0.6, 0.3, 0.6, 0.25, 0.0, EPlace::Loose, false, 0.5, 0.5, { "Why_Argue", "Where_Story" } };

	struct FWeeks
	{
		double Games = 0.0;
		double Days = 0.0; // an arrest ends a game early
		double Runs = 0.0;
		double Orders = 0.0;
		double OnTime = 0.0;
		double Late = 0.0;
		double Looks = 0.0; // officers who had a clear look
		double Stops = 0.0;
		double ByReason[ReasonCount] = {};
		double Lost = 0.0;    // stops police left with something
		double Grams = 0.0;   // what they left with
		double Tickets = 0.0; // dollars
		double Suspected = 0.0; // games in which police got as far as suspecting you
		double Arrests = 0.0;   // games an arrest ended...
		double ArrestDay = 0.0; // ...and on which day, added up
		double Seconds = 0.0;   // real seconds on the way, at doors and at the curb

		double Per(double Count, double Whole) const { return Whole > 0.0 ? Count / Whole : 0.0; }
		double StopsInTenDays() const { return 10.0 * Per(Stops, Days); }
		double LostShare() const { return Per(Lost, Stops); }
		double TicketsAWeek() const { return 7.0 * Per(Tickets, Days); }
		double MinutesARun() const { return Per(Seconds, Runs) / 60.0; }
		double OnTimeShare() const { return Per(OnTime, Orders); }
	};

	// How long the customers of the first building will wait, in hours (MeetingWindowHours).
	std::vector<float> Windows()
	{
		std::vector<float> Hours;
		std::vector<std::string> Problems;
		const SimTest::FCsvTable Table = SimTest::ReadCsv(Root() + "/Data/Economy/DT_Customers.csv");
		for (const std::vector<std::string>& Entry : Table.Rows)
		{
			Hours.push_back(0.f);
			SimTest::NumberCell(Table, Entry, "MeetingWindowHours", Hours.back(), Entry[0], Problems);
		}
		EXPECT_TRUE(Problems.empty() && Hours.size() >= 5, "the customers load");
		return Hours;
	}

	struct FTown
	{
		std::vector<FBlock> Blocks;
		std::vector<float> Windows;
		double Buyers = 0.0;
		CaseSim::FData Police;

		explicit FTown(const char* Release)
			: Blocks(BlocksBy(Release)), Windows(::Windows()), Police(SimTest::LoadCaseData(Root() + "/Data", "Stage3").Data)
		{
			for (const FBlock& Block : Blocks)
			{
				Buyers += Block.Buyers;
			}
		}

		int Pick(FDice& Dice) const
		{
			double Left = Dice.Share() * Buyers;
			int Index = 0;
			while (Index + 1 < static_cast<int>(Blocks.size()) && Left >= Blocks[static_cast<size_t>(Index)].Buyers)
			{
				Left -= Blocks[static_cast<size_t>(Index++)].Buyers;
			}
			return Index;
		}
	};

	constexpr float OrderGrams = 5.f;        // about $52 at the usual price
	constexpr FCents OrderPrice = 52 * Dollar;

	// One player's weeks: two runs a day to Doors customers each, on the real map, the
	// shortest wait first when they plan and the nearest door first when they don't.
	void PlayGame(const FData& Data, const FTown& Town, const FHabits& Habits, const char* Ride, int Weeks, int Doors, int Seed, FWeeks& Sum)
	{
		struct FCall
		{
			int Order;
			int Block;
			float Hours;
		};
		FDice Dice{ SeedFor(Seed) };
		FRoad Road = NewRoad(Data, Dice.Next(), At(1, 8));
		CaseSim::FCase Case = CaseSim::NewCase(Town.Police, Dice.Next(), You, Home, Road.Minute);
		const int Vehicle = Ride != nullptr ? Buy(Road, Data, Ride) : 0;
		const bool bCar = Ride != nullptr && std::string(Ride) != "Bike";
		const float Speed = Ride != nullptr ? Data.Vehicles[RoadLoad().VehicleRow(Ride)].SpeedMps : Data.WalkSpeedMps;
		const int RideRow = Ride != nullptr ? RoadLoad().VehicleRow(Ride) : -1;
		const EPlace Place = bCar ? Habits.Place : EPlace::Bag;
		const double AtDoor = static_cast<double>(RunSeconds(Data, RideRow, 0.f, 0, 1, Place));
		FEvents Events;
		int NextOrder = 1;
		bool bSuspected = false;
		bool bArrested = false;
		++Sum.Games;
		const auto Pass = [&](double RealSeconds)
		{
			Sum.Seconds += RealSeconds;
			AdvanceTo(Road, Data, Road.Minute + std::llround(RealSeconds * static_cast<double>(Data.Rules.MinutesPerRealSecond)), Events);
		};
		for (int Day = 1; Day <= Weeks * 7 && !bArrested; ++Day)
		{
			++Sum.Days;
			if (Dice.Roll(Habits.Fixes))
			{
				FCents Cost = 0;
				int Minutes = 0;
				for (const EReason What : { EReason::ExpiredTag, EReason::BrokenTailLight, EReason::BrokenHeadlight })
				{
					Fix(Road, Data, Driver, Vehicle, What, Cost, Minutes);
				}
			}
			for (int Run = 0; Run < 2 && !bArrested; ++Run)
			{
				AdvanceTo(Road, Data, Dice.Roll(Habits.Night) ? At(Day, 22 + Run) : At(Day, 11 + 5 * Run), Events);
				std::vector<FCall> Calls;
				for (int Door = 0; Door < Doors; ++Door)
				{
					Calls.push_back({ NextOrder++, Town.Pick(Dice), Town.Windows[static_cast<size_t>(Dice.Below(static_cast<int>(Town.Windows.size())))] });
					AddDelivery(Road, Data, Calls.back().Order, Door, static_cast<std::uint32_t>(Calls.back().Block), Road.Minute, Calls.back().Hours);
				}
				++Sum.Runs;
				Sum.Orders += Doors;
				LeaveHome(Road, Data, Driver);
				int Here = 0;
				bool bCarrying = true;
				FCents Cash = 0;
				while (!bArrested)
				{
					const auto Better = [&](const FCall& A, const FCall& B)
					{
						const double ToA = Distance(Town.Blocks[static_cast<size_t>(Here)], Town.Blocks[static_cast<size_t>(A.Block)]);
						const double ToB = Distance(Town.Blocks[static_cast<size_t>(Here)], Town.Blocks[static_cast<size_t>(B.Block)]);
						return Habits.Fixes >= 1.0 && A.Hours != B.Hours ? A.Hours < B.Hours : ToA < ToB;
					};
					const auto Next = bCarrying ? std::min_element(Calls.begin(), Calls.end(), Better) : Calls.end();
					const bool bHomeward = Next == Calls.end();
					const FBlock& From = Town.Blocks[static_cast<size_t>(Here)];
					Here = bHomeward ? 0 : Next->Block;
					const FBlock& To = Town.Blocks[static_cast<size_t>(Here)];
					const double Meters = Distance(From, To);
					Drive(Road, Data, Driver, Vehicle, static_cast<float>(Meters), Events);
					Pass(static_cast<double>(RunSeconds(Data, RideRow, static_cast<float>(Meters), 1, 0, Place)));
					const float Looks = PatrolsMet(Data, (From.Patrols + To.Patrols) / 2.f, static_cast<float>(Meters), Speed);
					FSeen Seen = Passing(Vehicle);
					Seen.bLightsOn = !Dice.Roll(Habits.LightsOff);
					Seen.bPhoneInHand = Dice.Roll(Habits.Phone);
					Seen.bSpeeding = Dice.Roll(Habits.Speeding);
					LookUp(Case, Town.Police, Road, Driver, Seen);
					const bool bLook = Dice.Roll(static_cast<double>(Looks));
					Sum.Looks += bLook ? 1 : 0;
					if (bLook && MeetPatrol(Road, Data, Driver, Seen))
					{
						const float Left = bCarrying ? OrderGrams * static_cast<float>(Calls.size()) : 0.f;
						const bool bHides = Dice.Roll(Habits.Hides) && Place == EPlace::Loose;
						FLoad Load = Carry(bHides ? EPlace::OnYou : Place, Habits.bProof ? 0.f : Left, Habits.bProof ? Left : 0.f);
						In(Load, EPlace::OnYou).Cash = Cash;
						FWords Words = Habits.Words;
						Words.Look = Dice.Roll(Habits.SaysYes) ? "Look_Yes" : "Look_No";
						Words.Named = Road.Travelers[Driver].Stop.Reason;
						const FStopEnd End = Finish(Road, Data, Load, Words, bHides);
						++Sum.Stops;
						++Sum.ByReason[static_cast<int>(End.Reason)];
						Sum.Tickets += static_cast<double>(End.Ticket) / static_cast<double>(Dollar);
						Sum.Lost += End.bPassed ? 0 : 1;
						Sum.Grams += static_cast<double>(End.Grams);
						bCarrying = bCarrying && End.bPassed;
						Pass(static_cast<double>(End.Minutes) / static_cast<double>(Data.Rules.MinutesPerRealSecond));
						bArrested = TellCase(Case, Town.Police, End).bArrest;
					}
					if (bHomeward)
					{
						break;
					}
					if (bCarrying && !bArrested)
					{
						Pass(AtDoor);
						const EArrival Arrival = HandOver(Road, Data, Driver, Next->Order);
						Sum.OnTime += Arrival == EArrival::OnTime ? 1 : 0;
						Sum.Late += Arrival == EArrival::Late ? 1 : 0;
						Cash += OrderPrice;
						Calls.erase(Next);
					}
				}
				ComeHome(Road, Data, Driver, false);
				for (const FCall& Call : Calls)
				{
					EArrival Missed = EArrival::Count;
					CallOff(Road, Data, Call.Order, Missed);
				}
			}
			while (Case.Minute + MinutesPerHour <= At(Day + 1))
			{
				CaseSim::AdvanceGameHour(Case, Town.Police);
				bSuspected = bSuspected || CaseSim::LineFor(CaseSim::Strength(Case, Town.Police), Town.Police) >= CaseSim::ELine::ReasonableSuspicion;
			}
			Sum.Arrests += bArrested ? 1 : 0;
			Sum.ArrestDay += bArrested ? Day : 0;
		}
		Sum.Suspected += bSuspected ? 1 : 0;
	}

	FWeeks PlayWeeks(const FData& Data, const FTown& Town, const FHabits& Habits, const char* Ride, int Weeks, int Games, int Doors = 4)
	{
		FWeeks Sum;
		for (int Game = 0; Game < Games; ++Game)
		{
			PlayGame(Data, Town, Habits, Ride, Weeks, Doors, Game, Sum);
		}
		return Sum;
	}
}

SIM_TEST("eight weeks on the real streets: careful drivers are left alone, ordinary ones are stopped about once in ten days, careless ones don't last two weeks")
{
	const FTown Town("Stage3");
	const auto Play = [&Town](const FHabits& Habits, const char* Ride)
	{
		const FWeeks Out = PlayWeeks(Stage3(), Town, Habits, Ride, 8, 200);
		std::printf("    %-22s %-13s: %.1f stops in ten days, %.0f%% lose the load, $%.0f a week in tickets, %.0f%% suspected, %.0f%% arrested (day %.0f)\n",
			Habits.Name, Ride != nullptr ? Ride : "on foot", Out.StopsInTenDays(), 100.0 * Out.LostShare(), Out.TicketsAWeek(),
			100.0 * Out.Per(Out.Suspected, Out.Games), 100.0 * Out.Per(Out.Arrests, Out.Games), Out.Per(Out.ArrestDay, Out.Arrests));
		return Out;
	};
	for (const char* Ride : { static_cast<const char*>(nullptr), "Bike", "Sedan_Private", "Sedan_Dealer" })
	{
		const FWeeks Out = Play(Careful, Ride);
		EXPECT_LT(Out.StopsInTenDays(), 0.05, "lights on, phone away, inside the limit and everything working: nobody stops you");
		EXPECT_TRUE(Out.Lost == 0 && Out.Arrests == 0 && Out.Suspected == 0, "and the one tail light that goes on the way home costs you nothing else");
	}
	const FWeeks Night = Play(NightOwl, "Sedan_Dealer");
	EXPECT_TRUE(Night.StopsInTenDays() > 0.15 && Night.StopsInTenDays() < 0.7 && Night.TicketsAWeek() < 2.0 && Night.Suspected == 0,
		"after dark the hour alone gets a careful driver a look now and then, and no more than that");
	EXPECT_TRUE(Play(Ordinary, nullptr).Stops == 0, "on foot, nobody stops you until police have a name for you");

	const FWeeks Usual = Play(Ordinary, "Sedan_Dealer");
	EXPECT_TRUE(Usual.StopsInTenDays() > 0.7 && Usual.StopsInTenDays() < 1.6, "about one stop in ten days");
	EXPECT_TRUE(Usual.LostShare() > 0.04 && Usual.LostShare() < 0.2, "one in ten of them finds something");
	EXPECT_TRUE(Usual.TicketsAWeek() > 25.0 && Usual.TicketsAWeek() < 90.0, "tickets are an order a week");
	EXPECT_TRUE(Usual.Per(Usual.Suspected, Usual.Games) > 0.1 && Usual.Per(Usual.Suspected, Usual.Games) < 0.5 && Usual.Per(Usual.Arrests, Usual.Games) < 0.03,
		"some end up with a file, and next to nobody in a cell");

	const FWeeks Worst = Play(Careless, "Sedan_Private");
	EXPECT_TRUE(Worst.StopsInTenDays() > 1.8 * Usual.StopsInTenDays() && Worst.LostShare() > 0.4, "everything wrong at once, and the bags on the seat");
	EXPECT_TRUE(Worst.Per(Worst.Arrests, Worst.Games) > 0.95 && Worst.Per(Worst.ArrestDay, Worst.Arrests) > 4.0 && Worst.Per(Worst.ArrestDay, Worst.Arrests) < 16.0,
		"arrested in the second week or so, and they could have named every reason");
}

SIM_TEST("what wheels are worth: a fifth of the time in stage 3's five blocks, half of it once Ropewalk is over the bridge")
{
	const auto Run = [](const char* Release, int Doors, const char* Ride)
	{
		const FTown Town(Release);
		const FWeeks Out = PlayWeeks(Stage3(), Town, Careful, Ride, 4, 60, Doors);
		std::printf("    %-7s, %d doors, %-12s: %.1f real minutes, %.0f%% on time, %.0f%% late, %.0f%% missed\n", Release, Doors, Ride != nullptr ? Ride : "on foot",
			Out.MinutesARun(), 100.0 * Out.OnTimeShare(), 100.0 * Out.Per(Out.Late, Out.Orders), 100.0 * Out.Per(Out.Orders - Out.OnTime - Out.Late, Out.Orders));
		return Out;
	};
	const FWeeks Foot = Run("Stage3", 4, nullptr);
	const FWeeks Bike = Run("Stage3", 4, "Bike");
	const FWeeks Car = Run("Stage3", 4, "Sedan_Dealer");
	EXPECT_TRUE(Foot.MinutesARun() > 4.0 && Foot.MinutesARun() < 7.0 && Foot.OnTimeShare() > 0.95, "a run on foot is five or six real minutes, and it works");
	EXPECT_TRUE(Car.MinutesARun() < 0.9 * Foot.MinutesARun() && Car.MinutesARun() > 0.65 * Foot.MinutesARun(), "a car is a help, not a must");
	EXPECT_TRUE(Bike.MinutesARun() < 1.1 * Car.MinutesARun(), "and in these streets a bike does as well");
	Run("Stage3", 6, nullptr);
	Run("Stage3", 6, "Sedan_Dealer");

	const FWeeks FarFoot = Run("Update1", 4, nullptr);
	const FWeeks FarBike = Run("Update1", 4, "Bike");
	const FWeeks FarCar = Run("Update1", 4, "Sedan_Dealer");
	EXPECT_TRUE(FarFoot.OnTimeShare() < 0.88 && FarCar.OnTimeShare() > 0.95, "over the bridge, walking keeps people waiting and a car doesn't");
	EXPECT_TRUE(FarCar.MinutesARun() < 0.65 * FarFoot.MinutesARun() && FarCar.MinutesARun() < FarBike.MinutesARun(), "that is where a car earns its keep");
}

SIM_TEST("trips nobody watches: the quick sum agrees with playing the looks out, and a hired driver's flat chance lies between a careful player's and an ordinary one's")
{
	const FData& Data = RoadLoad("Update1").Data;
	EXPECT_NEAR(PatrolsMet(Data, 8.f, 100.f, 12.f), 2.0 * static_cast<double>(PatrolsMet(Data, 4.f, 100.f, 12.f)), 1e-6, "twice the patrols, twice the looks");
	EXPECT_TRUE(PatrolsMet(Data, 4.f, 100.f, 3.5f) > PatrolsMet(Data, 4.f, 100.f, 12.f) && PatrolsMet(Data, 4.f, 200.f, 12.f) > PatrolsMet(Data, 4.f, 100.f, 12.f),
		"longer on the street is longer in sight");
	EXPECT_TRUE(PatrolsMet(Data, 4.f, 0.f, 12.f) == 0.f && PatrolsMet(Data, 0.f, 100.f, 12.f) == 0.f, "no street or no patrols, no looks");
	EXPECT_TRUE(StopChance(Data, 0u, 5.f, true) == 0.f && StopChance(Data, ~0u, 0.f, true) == 0.f, "no reason or no look, no stop");

	int Car = 0;
	const FRoad Start = RoadWith(Data, "Sedan_Dealer", Car);
	for (const double Looks : { 0.3, 1.5 })
	{
		for (const FMinute When : { At(1, Noon), At(1, Midnight) })
		{
			FSeen Seen = OnThePhone(Car);
			Seen.bCheckpoint = true;
			Seen.bLightsOn = false;
			int Stopped = 0;
			constexpr int Trips = 6000;
			for (int Trip = 0; Trip < Trips; ++Trip)
			{
				FDice Dice{ SeedFor(Trip) };
				FRoad Road = Start;
				Road.RandomState = Dice.Next();
				Road.Minute = When;
				// Looks come one after another, each after a random wait.
				for (double Left = Looks; (Left += std::log(1.0 - Dice.Share())) > 0.0;)
				{
					if (MeetPatrol(Road, Data, Driver, Seen))
					{
						++Stopped;
						break;
					}
				}
			}
			FRoad Road = Start;
			Road.Minute = When;
			const double Sum = static_cast<double>(StopChance(Data, ReasonsNow(Road, Data, Driver, Seen), static_cast<float>(Looks), IsNight(Data.Rules, When)));
			EXPECT_NEAR(static_cast<double>(Stopped) / Trips, Sum, 0.025, "stops with " + std::to_string(Looks) + " looks");
		}
	}

	const SimTest::FCrewDataLoad Crew = SimTest::LoadCrewData(Root() + "/Data", "Update2");
	const double Hired = static_cast<double>(Crew.Data.Roles[static_cast<int>(CrewSim::ERole::Driver)].StopChance);
	const FTown Town("Update1");
	const FWeeks Best = PlayWeeks(Data, Town, Careful, "Sedan_Dealer", 8, 60);
	const FWeeks Usual = PlayWeeks(Data, Town, Ordinary, "Sedan_Dealer", 8, 60);
	std::printf("    a run is stopped %.1f%% of the time with a careful player, %.1f%% with a hired driver, %.1f%% with an ordinary player\n",
		100.0 * Best.Per(Best.Stops, Best.Runs), 100.0 * Hired, 100.0 * Usual.Per(Usual.Stops, Usual.Runs));
	EXPECT_TRUE(Hired > Best.Per(Best.Stops, Best.Runs) && Hired < Usual.Per(Usual.Stops, Usual.Runs), "DT_CrewRoles' Driver is worth hiring and never better than taking care yourself");
}

SIM_TEST("fifty years of deliveries take well under a second")
{
	const FTown Town("Stage3");
	const auto Began = std::chrono::steady_clock::now();
	const FWeeks Out = PlayWeeks(Stage3(), Town, Careful, "Sedan_Dealer", 26, 100);
	const double Seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - Began).count();
	EXPECT_TRUE(Out.Days == 26 * 7 * 100, "every day was played");
	EXPECT_SECONDS(Seconds, 1.0, "fifty years, in seconds");
}

// ---------------------------------------------------------------------------
// Amounts nobody has (bug hunt, 23 December 2026)

SIM_TEST("more cash in the car than there is in the world is still counted as cash, not as a debt")
{
	const FData Data = Nosy();
	const FWords Yes{ "Why_NoIdea", "Where_Home", "Look_Yes" };
	int Car = 0;
	FRoad Road = RoadWith(Data, "Sedan_Dealer", Car);
	FLoad Load = Carry(EPlace::Trunk, 0.f, 0.f);
	const FCents Giant = std::numeric_limits<FCents>::max();
	In(Load, EPlace::Bag).Cash = Giant;
	In(Load, EPlace::Trunk).Cash = Giant; // the two together used to come to two cents under nothing
	const FStopEnd End = StopFor(Road, Data, OnThePhone(Car), Load, Yes);
	EXPECT_TRUE(!End.bPassed && End.Cash > Data.Rules.CashQuestion, "they found it, and kept it until you explain: " + std::to_string(End.Cash));
}
