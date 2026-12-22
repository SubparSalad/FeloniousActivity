// Automated tests for the road: vehicles, deliveries and traffic stops. They read
// the real data tables in Data/Road, so they also check that the tuned numbers play
// the way docs/vehicles.md wants: nobody is stopped without a reason they could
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
		EXPECT_TRUE(AddVehicle(Road, Data, RoadLoad("Update1").VehicleRow(Row), Vehicle) == EResult::Done && Vehicle > 0, std::string("buying ") + Row + " works");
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
			EXPECT_TRUE(Answer(Road, Data, Driver, Row(Say), Words.Named, Words.Level, Load, End) == EResult::Done, std::string("saying ") + Say);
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
				static_cast<long long>(Vehicle.TagUntil), Vehicle.bInYourName ? 1 : 0);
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
		EXPECT_TRUE(AddVehicle(Road, Data, 1, Vehicle) == EResult::Off && Vehicle == 0 && RemoveVehicle(Road, Data, 1) == EResult::Off, "no cars");
		EXPECT_TRUE(Drive(Road, Data, Driver, 1, 5000.f, Events) == EResult::Off && Fix(Road, Data, 1, EReason::BrokenTailLight, Cost, Minutes) == EResult::Off
			&& Cost == 0 && Minutes == 0, "no driving, nothing to fix");
		EXPECT_TRUE(AddDelivery(Road, Data, 1, 0, 3, At(3, 5), 2.f) == EResult::Off && HandOver(Road, Data, Driver, 1) == EArrival::NotExpected
			&& CallOff(Road, Data, 1, Arrival) == EResult::Off && Arrival == EArrival::NotExpected && WaitingCount(Road) == 0, "no deliveries");
		EXPECT_TRUE(LeaveHome(Road, Data, Driver) == EResult::Off && ComeHome(Road, Data, Driver, false).Result == EResult::Off, "no runs");
		EXPECT_TRUE(ReasonsNow(Road, Data, Driver, Seen) == 0 && WrongWith(Road, Data, 1) == 0 && !MeetPatrol(Road, Data, Driver, Seen), "no stops");
		EXPECT_TRUE(OfficerArrives(Road, Data, Driver, Carry(EPlace::OnYou, 50.f), true, End) == EResult::Off && !End.bOver, "no officer");
		End.bOver = true;
		EXPECT_TRUE(Answer(Road, Data, Driver, 0, EReason::Count, 0, FLoad{}, End) == EResult::Off && !End.bOver, "no questions");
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
	const FData Data = Strict();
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
		EXPECT_TRUE(Answer(Road, Data, Driver, Row(Words.Why), Words.Named, 0, FLoad{}, End) == EResult::Done, "answered");
		OutSuspicion = Road.Travelers[Driver].Stop.Suspicion;
		EXPECT_TRUE(Answer(Road, Data, Driver, Row(Words.Where), EReason::Count, 0, FLoad{}, End) == EResult::Done, "answered again");
		if (!End.bOver)
		{
			EXPECT_TRUE(Answer(Road, Data, Driver, Row(Words.Look), EReason::Count, 0, FLoad{}, End) == EResult::Done, "and again");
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
	EXPECT_TRUE(Answer(Road, Data, Driver, Row("Why_NoIdea"), EReason::Count, 0, FLoad{}, End) == EResult::NotNow, "nobody asked");
	EXPECT_TRUE(OfficerArrives(Road, Data, Driver, FLoad{}, false, End) == EResult::NotNow, "nobody pulled them over");
	EXPECT_TRUE(MeetPatrol(Road, Data, Driver, OnThePhone(Car)), "stopped");
	EXPECT_TRUE(Answer(Road, Data, Driver, Row("Why_NoIdea"), EReason::Count, 0, FLoad{}, End) == EResult::NotNow, "the officer is still walking up");
	EXPECT_TRUE(OfficerArrives(Road, Data, Driver, FLoad{}, false, End) == EResult::Done && !End.bOver, "now they're here");
	EXPECT_TRUE(OfficerArrives(Road, Data, Driver, FLoad{}, false, End) == EResult::NotNow, "once");
	const std::string Before = Describe(Road);
	EXPECT_TRUE(Answer(Road, Data, Driver, Row("Where_Home"), EReason::Count, 9, FLoad{}, End) == EResult::NoSuchAnswer, "that wasn't the question");
	EXPECT_TRUE(Answer(Road, Data, Driver, Row("Why_NameIt"), EReason::Count, 9, FLoad{}, End) == EResult::NoSuchAnswer, "naming nothing isn't naming it");
	EXPECT_TRUE(Answer(Road, Data, Driver, -1, EReason::Count, 9, FLoad{}, End) == EResult::NoSuchAnswer
		&& Answer(Road, Data, Driver, MaxAnswers, EReason::Count, 9, FLoad{}, End) == EResult::NoSuchAnswer, "no such row");
	EXPECT_TRUE(Describe(Road) == Before && !End.bOver, "and none of it counted");
	EXPECT_TRUE(Answer(Road, Data, Driver, Row("Why_NoIdea"), EReason::Count, 0, FLoad{}, End) == EResult::Done, "a real answer does");
	EXPECT_TRUE(Answer(Road, Data, Driver, Row("Where_Calm"), EReason::Count, 3, FLoad{}, End) == EResult::NoSuchAnswer, "Driving 3 isn't calm enough");
	const float Tense = Road.Travelers[Driver].Stop.Suspicion;
	FRoad Practiced = Road;
	Practiced.Travelers[Driver].Stop.Suspicion = 50.f;
	EXPECT_TRUE(Tense < 50.f && Answer(Practiced, Data, Driver, Row("Where_Calm"), EReason::Count, 4, FLoad{}, End) == EResult::Done, "Driving 4 is");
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
				&& Answer(Road, Data, Driver, Row(Case.Why), EReason::Count, 0, FLoad{}, End) == EResult::Done
				&& Answer(Road, Data, Driver, Row("Where_Home"), EReason::Count, 0, FLoad{}, End) == EResult::Done, "the first two questions");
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
	LookUp(Case, Police(), Road, Seen);
	EXPECT_TRUE(Seen.bSuspect && !Seen.bCarKnown, "they know the name and not the car");
	const FStopEnd End = StopFor(Road, Data, Seen, FLoad{}, { "Why_NoIdea", "Where_Home", "Look_Yes" });
	const FStopCase Told = TellCase(Case, Police(), End);
	EXPECT_TRUE(End.bPassed && !Told.bArrest && !Told.bThrownOut && Told.Record == 0, "nothing found, nobody arrested");
	EXPECT_NEAR(CaseSim::Strength(Case, Police()), Before, 1e-4, "the case is what it was");
	EXPECT_TRUE(CaseSim::IsTied(Case, CarLink(Car)), "except that they've written down whose car it is");
	LookUp(Case, Police(), Road, Seen);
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
		LookUp(Case, Police(), Road, Seen);
		return Seen.bCarKnown;
	};
	EXPECT_TRUE(Known(Dealer) && !Known(Private) && !Known(Bike) && !Known(0), "one of the three");
	FCents Cost = 0;
	int Minutes = 0;
	EXPECT_TRUE(Fix(Road, Data, Private, EReason::ExpiredTag, Cost, Minutes) == EResult::Done && Known(Private), "a new tag puts it in your name");
	CaseSim::FCase Biked = Suspected();
	const FStopEnd End = StopFor(Road, Data, [&] { FSeen Seen = Passing(Bike); Seen.bSuspect = true; return Seen; }(), FLoad{});
	TellCase(Biked, Police(), End);
	EXPECT_TRUE(!End.bPlateRun && !CaseSim::IsTied(Biked, CarLink(Bike)), "a stop on a bike writes down no plate");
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
				EXPECT_TRUE(Fix(Road, Data, Car, EReason::BrokenTailLight, Cost, Minutes) == EResult::Done && Cost == 12 * Dollar && Minutes == 15, "twelve dollars");
			}
			EXPECT_TRUE(WrongWith(Road, Data, Car) == 0 && Fix(Road, Data, Car, EReason::BrokenTailLight, Cost, Minutes) == EResult::NothingToFix && Cost == 0,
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
	EXPECT_TRUE(Fix(Road, Data, Car, EReason::ExpiredTag, Cost, Minutes) == EResult::Done && Cost == 85 * Dollar && Minutes == 60, "the county office");
	EXPECT_TRUE(Edit(Road, Car).bInYourName && Edit(Road, Car).TagUntil == Road.Minute + static_cast<FMinute>(RenewedTagDays) * MinutesPerDay,
		"a year, in your name");
	EXPECT_TRUE(Fix(Road, Data, Car, EReason::ExpiredTag, Cost, Minutes) == EResult::NothingToFix && Cost == 0, "nobody pays twice");
	Events.clear();
	AdvanceTo(Road, Data, Road.Minute + 400 * static_cast<FMinute>(MinutesPerDay), Events);
	EXPECT_TRUE(Events.size() == 2 && Events[0].Type == EEvent::TagWarning && Events[1].Type == EEvent::TagExpired, "next year it all happens again");

	FRoad Early = RoadWith(Data, "Sedan_Private", Car, At(1, Noon));
	const FMinute Bought = Edit(Early, Car).TagUntil;
	EXPECT_TRUE(Fix(Early, Data, Car, EReason::ExpiredTag, Cost, Minutes) == EResult::Done, "you can do it the day you buy the car");
	EXPECT_TRUE(Edit(Early, Car).TagUntil == Bought + static_cast<FMinute>(RenewedTagDays) * MinutesPerDay, "and lose none of the days it had left");
	int Dealer = 0;
	FRoad Paid = RoadWith(Data, "Sedan_Dealer", Dealer);
	EXPECT_TRUE(Fix(Paid, Data, Dealer, EReason::ExpiredTag, Cost, Minutes) == EResult::NothingToFix, "a dealer's car needs no paperwork");
	const int Bike = Buy(Paid, Data, "Bike");
	EXPECT_TRUE(Fix(Paid, Data, Bike, EReason::ExpiredTag, Cost, Minutes) == EResult::NothingToFix
		&& Fix(Paid, Data, Bike, EReason::Speeding, Cost, Minutes) == EResult::NothingToFix, "a bike has none, and nobody can fix speeding");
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
	EXPECT_TRUE(AddVehicle(Road, Data, RoadLoad().VehicleRow("Bike"), None) == EResult::Full && None == 0, "no room for a ninth");
	FData Later = Data;
	Later.Vehicles[0].bActive = false;
	EXPECT_TRUE(AddVehicle(Road, Later, 0, None) == EResult::NoSuchVehicle && AddVehicle(Road, Data, -1, None) == EResult::NoSuchVehicle
		&& AddVehicle(Road, Data, MaxVehicleRows, None) == EResult::NoSuchVehicle, "nor for one that doesn't exist yet");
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

	constexpr double StreetMeters = 100.0; // one block and the street beside it
	constexpr double DoorMeters = 40.0;    // from the street to somebody's door
	constexpr double TalkSeconds = 20.0;   // real seconds of talk and money at each door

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
		double SaysYes;   // to a search
		FWords Words;
	};
	const FHabits Careful{ "careful", 0.0, 0.0, 0.0, 0.0, 1.0, EPlace::Trunk, true, 0.0, { "Why_NameIt", "Where_Home" } };
	const FHabits Ordinary{ "ordinary", 0.3, 0.1, 0.25, 0.1, 0.33, EPlace::Bag, false, 0.3, { "Why_NoIdea", "Where_Home" } };
	const FHabits Careless{ "careless", 0.6, 0.3, 0.6, 0.25, 0.0, EPlace::Loose, false, 0.5, { "Why_Argue", "Where_Story" } };

	struct FWeeks
	{
		double Days = 0.0;
		double Runs = 0.0;
		double Orders = 0.0;
		double OnTime = 0.0;
		double Late = 0.0;
		double Looks = 0.0; // officers who had a clear look
		double Stops = 0.0;
		double Lost = 0.0;  // stops police left with something
		double Grams = 0.0; // what they left with
		double Tickets = 0.0;
		double Arrests = 0.0;
		double ByReason[ReasonCount] = {};
		double Peak = 0.0;    // the case at its strongest, on average
		double Seconds = 0.0; // real seconds on the way, at doors and at the curb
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
		const double Parking = Ride == nullptr ? 0.0 : (bCar ? 12.0 : 4.0);
		const EPlace Place = bCar ? Habits.Place : EPlace::Bag;
		const double AtDoor = static_cast<double>(Data.Places[static_cast<int>(Place)].HandOverSeconds) + TalkSeconds;
		FEvents Events;
		double Peak = 0.0;
		int NextOrder = 1;
		const auto Pass = [&](double RealSeconds)
		{
			Sum.Seconds += RealSeconds;
			AdvanceTo(Road, Data, Road.Minute + std::llround(RealSeconds * static_cast<double>(Data.Rules.MinutesPerRealSecond)), Events);
		};
		for (int Day = 1; Day <= Weeks * 7; ++Day)
		{
			if (Dice.Roll(Habits.Fixes))
			{
				FCents Cost = 0;
				int Minutes = 0;
				for (const EReason What : { EReason::ExpiredTag, EReason::BrokenTailLight, EReason::BrokenHeadlight })
				{
					Fix(Road, Data, Vehicle, What, Cost, Minutes);
				}
			}
			for (int Run = 0; Run < 2; ++Run)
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
				while (true)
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
					Pass(Meters / static_cast<double>(Speed) + Parking);
					const float Looks = PatrolsMet(Data, (From.Patrols + To.Patrols) / 2.f, static_cast<float>(Meters), Speed);
					FSeen Seen = Passing(Vehicle);
					Seen.bLightsOn = !Dice.Roll(Habits.LightsOff);
					Seen.bPhoneInHand = Dice.Roll(Habits.Phone);
					Seen.bSpeeding = Dice.Roll(Habits.Speeding);
					LookUp(Case, Town.Police, Road, Seen);
					const bool bLook = Dice.Roll(static_cast<double>(Looks));
					Sum.Looks += bLook ? 1 : 0;
					if (bLook && MeetPatrol(Road, Data, Driver, Seen))
					{
						const float Left = bCarrying ? OrderGrams * static_cast<float>(Calls.size()) : 0.f;
						FLoad Load = Carry(Place, Habits.bProof ? 0.f : Left, Habits.bProof ? Left : 0.f);
						In(Load, EPlace::OnYou).Cash = Cash;
						FWords Words = Habits.Words;
						Words.Look = Dice.Roll(Habits.SaysYes) ? "Look_Yes" : "Look_No";
						Words.Named = Road.Travelers[Driver].Stop.Reason;
						const FStopEnd End = Finish(Road, Data, Load, Words);
						++Sum.Stops;
						++Sum.ByReason[static_cast<int>(End.Reason)];
						Sum.Tickets += static_cast<double>(End.Ticket) / static_cast<double>(Dollar);
						Sum.Lost += End.bPassed ? 0 : 1;
						Sum.Grams += static_cast<double>(End.Grams);
						bCarrying = bCarrying && End.bPassed;
						Pass(static_cast<double>(End.Minutes) / static_cast<double>(Data.Rules.MinutesPerRealSecond));
						if (TellCase(Case, Town.Police, End).bArrest)
						{
							CaseSim::Arrest(Case, Town.Police);
							++Sum.Arrests;
						}
					}
					if (bHomeward)
					{
						break;
					}
					if (bCarrying)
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
				Peak = std::max(Peak, static_cast<double>(CaseSim::Strength(Case, Town.Police)));
			}
		}
		Sum.Days += Weeks * 7;
		Sum.Peak += Peak;
	}

	FWeeks PlayWeeks(const FData& Data, const FTown& Town, const FHabits& Habits, const char* Ride, int Weeks, int Games, int Doors = 4)
	{
		FWeeks Sum;
		for (int Game = 0; Game < Games; ++Game)
		{
			PlayGame(Data, Town, Habits, Ride, Weeks, Doors, Game, Sum);
		}
		Sum.Peak /= Games;
		return Sum;
	}
}

SIM_TEST("eight weeks on the real streets: careful drivers are never stopped, ordinary ones about once in ten days, careless ones far more")
{
	const FTown Town("Stage3");
	for (const FHabits& Habits : { Careful, Ordinary, Careless })
	{
		const FWeeks Out = PlayWeeks(Stage3(), Town, Habits, "Sedan_Private", 8, 200);
		std::printf("    %-8s: %.2f looks a day, %.2f stops per 10 days, %.0f%% lose the load, %.1f g per loss, %.2f arrests in 8 weeks, $%.0f a week in tickets, case peak %.0f, %.0f%% on time, %.0f%% late\n",
			Habits.Name, Out.Looks / Out.Days, 10.0 * Out.Stops / Out.Days, Out.Stops > 0 ? 100.0 * Out.Lost / Out.Stops : 0.0, Out.Lost > 0 ? Out.Grams / Out.Lost : 0.0,
			Out.Arrests / (Out.Days / 56.0), Out.Tickets / (Out.Days / 7.0), Out.Peak, 100.0 * Out.OnTime / Out.Orders, 100.0 * Out.Late / Out.Orders);
		std::string Why = "      why:";
		for (int Reason = 0; Reason < ReasonCount; ++Reason)
		{
			char Part[80];
			std::snprintf(Part, sizeof Part, " %s %.0f%%", ReasonNames[Reason], Out.Stops > 0 ? 100.0 * Out.ByReason[Reason] / Out.Stops : 0.0);
			Why += Part;
		}
		std::printf("%s\n", Why.c_str());
	}
	for (const char* Release : { "Stage3", "Stage4", "Update1" })
	{
		const FTown Later(Release);
		for (const int Doors : { 4, 6 })
		{
			for (const char* Ride : { static_cast<const char*>(nullptr), "Bike", "Sedan_Dealer" })
			{
				const FWeeks Out = PlayWeeks(Stage3(), Later, Careful, Ride, 4, 50, Doors);
				std::printf("    %-7s %d doors %-12s: %.1f real minutes a run, %.0f%% on time, %.0f%% late\n", Release, Doors, Ride != nullptr ? Ride : "on foot",
					Out.Seconds / Out.Runs / 60.0, 100.0 * Out.OnTime / Out.Orders, 100.0 * Out.Late / Out.Orders);
			}
		}
	}
}
