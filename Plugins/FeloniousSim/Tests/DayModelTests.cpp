// The day's own rules (Day/DayModel.h): the jar on the first morning, when a bag waits
// for a name, the phone buzzing again, bedtime and passing out, and the summary's two
// lines. Every number comes from the VersionOne row of DT_GameRules and the tables it
// names, so a change to a table that breaks one of these rules fails here.
//
// Three kinds of test:
//   - each rule by itself, every branch, in the order it is checked;
//   - real plants grown badly in each way the summary can talk about, to see that the
//     line a player needs turns up with the real tables;
//   - a week of real nights with the selling model, for the money's line.

#include "CraftData.h"
#include "EconomyData.h"
#include "PlantData.h"
#include "TestFramework.h"

#include "Day/DayModel.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <set>
#include <string>
#include <vector>

namespace
{
	using DaySim::EMoneyLine;
	using DaySim::EPlantLine;
	using DaySim::FMinute;

	constexpr FMinute MinutesPerHour = EconomySim::MinutesPerHour;
	constexpr const char* RulesRow = "VersionOne";

	std::string RepoRoot()
	{
		const char* FromEnvironment = std::getenv("SIM_REPO_ROOT");
		return FromEnvironment ? FromEnvironment : ".";
	}

	// Version one as the tables have it.
	struct FWorld
	{
		SimTest::FPlantData Plants;
		SimTest::FEconomyData Selling;
		SimTest::FCraftData Crafts;
		PlantSim::FStrain Strain;
		PlantSim::FRules Rules;
		PlantSim::FLamp Lamp;
		float JarGrams = 0.f;
		int Seeds = 0;
		DaySim::FHours Hours;
		DaySim::FPhoneRules Phone;
	};

	const FWorld& World()
	{
		static const FWorld Loaded = []
		{
			FWorld W;
			const std::string Data = RepoRoot() + "/Data";
			W.Plants = SimTest::LoadPlantData(Data + "/Growing");
			W.Selling = SimTest::LoadEconomyData(Data, RulesRow);
			W.Crafts = SimTest::LoadCraftData(Data);
			const auto Rule = [&W](const char* Name) { return SimTest::FCraftData::Text(W.Crafts.GameRules, RulesRow, Name); };
			const auto Gear = [&W](const char* Name) { return SimTest::FCraftData::Number(W.Crafts.Equipment, "Lamp_GC75", Name); };
			W.Strain = W.Plants.Strain(Rule("StarterStrain"));
			W.Rules = W.Plants.RulesRow(Rule("PlantRules"));
			W.Lamp = { Gear("LightOutput"), Gear("BestDistanceCm"), Gear("BurnDistanceCm") };
			W.JarGrams = static_cast<float>(std::atof(Rule("FrontedProductGrams").c_str()));
			W.Seeds = std::atoi(Rule("StarterSeedCount").c_str());
			W.Hours = DaySim::HoursOf(W.Selling.Setup.Rules, std::atoi(Rule("PassOutHour").c_str()));
			W.Phone = { std::atoi(Rule("PhoneRebuzzTimes").c_str()), static_cast<FMinute>(std::atoi(Rule("PhoneRebuzzGameMinutes").c_str())) };
			return W;
		}();
		return Loaded;
	}

	FMinute At(int Day, int Hour, int Minute = 0)
	{
		return EconomySim::StartOfDay(Day) + Hour * MinutesPerHour + Minute;
	}

	// A healthy plant in the middle of growing, with the lamp where it belongs: the summary has nothing to say about it.
	DaySim::FPot FinePot(const FWorld& W)
	{
		DaySim::FPot Pot;
		Pot.bPlanted = true;
		Pot.Plant = PlantSim::NewPlant(W.Rules);
		Pot.Plant.Stage = PlantSim::EStage::Vegetative;
		Pot.Plant.Water = (W.Rules.WaterComfortMin + W.Rules.WaterComfortMax) / 2.f;
		Pot.Plant.RootWetness = Pot.Plant.Water;
		Pot.LampCm = PlantSim::HeightCm(Pot.Plant, W.Strain, W.Rules) + W.Lamp.BestDistanceCm;
		Pot.SeedsLeft = 2;
		return Pot;
	}

	EPlantLine Line(const DaySim::FDay& Today, const DaySim::FPot& Pot)
	{
		const FWorld& W = World();
		return DaySim::PlantLine(Today, Pot, W.Strain, W.Rules, W.Lamp);
	}

	std::string Name(EPlantLine Value)
	{
		return Value == EPlantLine::None ? "None" : DaySim::Situation(Value);
	}

	std::string Name(EMoneyLine Value)
	{
		return Value == EMoneyLine::None ? "None" : DaySim::Situation(Value);
	}
}

#define EXPECT_LINE(Got, Want, What) EXPECT_TRUE((Got) == (Want), std::string(What) + ": the line is " + Name(Got) + ", not " + Name(Want))

// ---------------------------------------------------------------------------
// The tables these tests read

SIM_TEST("the day's tables load, and the pass-out hour is in the night")
{
	const FWorld& W = World();
	for (const std::vector<std::string>* List : { &W.Plants.Problems, &W.Selling.Problems, &W.Crafts.Problems })
	{
		for (const std::string& Problem : *List)
		{
			EXPECT_TRUE(false, Problem);
		}
	}
	EXPECT_GT(W.JarGrams, 0.f, "FrontedProductGrams: version one starts with a jar");
	EXPECT_GT(W.Lamp.BestDistanceCm, 0.f, "the lamp's BestDistanceCm");
	EXPECT_GT(W.Phone.RebuzzTimes, 0, "PhoneRebuzzTimes");
	EXPECT_GT(W.Phone.RebuzzMinutes, FMinute(0), "PhoneRebuzzGameMinutes");
	EXPECT_GT(W.Hours.NightStartHour, W.Hours.WakeUpHour, "night starts after the wake-up hour");
	EXPECT_LT(W.Hours.PassOutHour, W.Hours.WakeUpHour, "PassOutHour is after midnight and before the wake-up hour");
	EXPECT_GT(W.Hours.PassOutHour, 0, "version one lets a player stay up past midnight");

	EconomySim::FRules Selling;
	Selling.WakeUpHour = 6;
	Selling.NightStartHour = 21;
	const DaySim::FHours Hours = DaySim::HoursOf(Selling, 3);
	EXPECT_TRUE(Hours.WakeUpHour == 6 && Hours.NightStartHour == 21 && Hours.PassOutHour == 3, "the hours are the selling rules' two and the pass-out hour");
}

// ---------------------------------------------------------------------------
// The jar

SIM_TEST("the jar on the first morning weighs what the table says and is the starter strain, grown well")
{
	const FWorld& W = World();
	PlantSim::FBatch Jar;
	EXPECT_TRUE(DaySim::StartingJar(W.Strain, W.Rules, W.Lamp, W.JarGrams, Jar), "the starter strain gives a jar");
	EXPECT_NEAR(PlantSim::WeightGrams(Jar), W.JarGrams, 0.001f, "the jar's weight on the scale");

	// The same plant, grown here by the words of the rule: a pour before it is thirsty, lamp at its best distance.
	PlantSim::FPlant Plant = PlantSim::NewPlant(W.Rules);
	int Hours = 0;
	bool bEverThirsty = false;
	for (; Hours < 24 * 60 && Plant.Stage != PlantSim::EStage::Ripe; ++Hours)
	{
		if (Plant.Water < W.Rules.WaterComfortMin + 0.05f)
		{
			PlantSim::Water(Plant, W.Rules, 0.8f);
		}
		PlantSim::AdvanceGameHour(Plant, W.Strain, W.Rules, PlantSim::LightAtCanopy(W.Lamp, true, W.Lamp.BestDistanceCm));
		bEverThirsty = bEverThirsty || Plant.Water < W.Rules.WaterComfortMin;
	}
	EXPECT_TRUE(Plant.Stage == PlantSim::EStage::Ripe, "the starter strain ripens within the jar's 60 days");
	EXPECT_TRUE(!bEverThirsty, "a plant watered like the jar's is never thirsty");
	EXPECT_NEAR(Plant.TipBurn, 0.f, 0.0001f, "and never burnt");
	PlantSim::FBatch Whole;
	EXPECT_TRUE(PlantSim::Harvest(Plant, W.Strain, W.Rules, W.Rules.DefaultTrimQuality, Whole), "it can be cut");
	EXPECT_GT(PlantSim::WeightGrams(Whole), W.JarGrams, "a whole plant is more than the jar, so the jar is a part of one");

	// The jar is that harvest, scaled: nothing but the weight differs.
	PlantSim::FBatch Scaled = Whole;
	Scaled.DryGrams *= W.JarGrams / PlantSim::WeightGrams(Whole);
	EXPECT_TRUE(Scaled.DryGrams == Jar.DryGrams, "the jar's dry grams");
	Scaled.DryGrams = Jar.DryGrams = 0.f;
	const PlantSim::FQuality JarQuality = PlantSim::GradeBatch(Jar, W.Rules);
	const PlantSim::FQuality WholeQuality = PlantSim::GradeBatch(Scaled, W.Rules);
	EXPECT_TRUE(JarQuality.Potency == WholeQuality.Potency && JarQuality.Overall == WholeQuality.Overall,
		"the jar's buds are as good as the careful plant's");
}

SIM_TEST("a jar of any strain weighs what was asked, an empty one is empty, and a plant grown in the dark gives none")
{
	const FWorld& W = World();
	for (const std::string& Row : W.Plants.StrainOrder)
	{
		PlantSim::FBatch Jar;
		if (DaySim::StartingJar(W.Plants.Strain(Row), W.Rules, W.Lamp, 5.f, Jar))
		{
			EXPECT_NEAR(PlantSim::WeightGrams(Jar), 5.f, 0.001f, Row + ": a jar of 5 g");
		}
	}

	PlantSim::FBatch Empty;
	EXPECT_TRUE(DaySim::StartingJar(W.Strain, W.Rules, W.Lamp, 0.f, Empty), "0 g is a jar, an empty one");
	EXPECT_NEAR(PlantSim::WeightGrams(Empty), 0.f, 0.f, "0 g weighs nothing");
	PlantSim::FBatch Below;
	EXPECT_TRUE(DaySim::StartingJar(W.Strain, W.Rules, W.Lamp, -3.f, Below), "less than 0 g counts as 0");
	EXPECT_NEAR(PlantSim::WeightGrams(Below), 0.f, 0.f, "and never weighs less than nothing");

	// In the dark nothing ripens: no jar, and what was passed in stays as it was.
	PlantSim::FBatch Untouched;
	Untouched.DryGrams = 2.5f;
	PlantSim::FLamp Dark = W.Lamp;
	Dark.LightOutput = 0.f;
	EXPECT_TRUE(!DaySim::StartingJar(W.Strain, W.Rules, Dark, W.JarGrams, Untouched), "no light, no jar");
	EXPECT_NEAR(Untouched.DryGrams, 2.5f, 0.f, "a refused jar changes nothing");
}

// ---------------------------------------------------------------------------
// The name on the label

SIM_TEST("a strain sells under its own name, and only a cross you bred waits for one from you")
{
	const std::string Jar = "Plumber's Choice";
	const std::string Strain = "Northern Lights Auto";
	EXPECT_TRUE(!DaySim::WaitsForName("", false), "the first bag of a bought strain, or of the jar, seals at once");
	EXPECT_TRUE(DaySim::WaitsForName("", true), "the first bag of your own cross waits for a name");
	EXPECT_TRUE(!DaySim::WaitsForName("Closet Gold", true), "the second bag of it doesn't: it's named");

	EXPECT_TRUE(DaySim::NameOnBag("", Strain, Jar, true) == Jar, "a jar bag carries the jar's name");
	EXPECT_TRUE(DaySim::NameOnBag("Closet Gold", Strain, Jar, true) == Jar, "also once you have named something");
	EXPECT_TRUE(DaySim::NameOnBag("", Strain, Jar, false) == Strain, "a harvest carries its strain's");
	EXPECT_TRUE(DaySim::NameOnBag("Closet Gold", Strain, Jar, false) == "Closet Gold", "or the name you gave it, as in a save from before this rule");
	EXPECT_TRUE(DaySim::NameOnSale("", Strain, Jar, false) == Jar, "until your first harvest, you sell the jar's");
	EXPECT_TRUE(DaySim::NameOnSale("", Strain, Jar, true) == Strain, "then the strain you grew");
	EXPECT_TRUE(DaySim::NameOnSale("Closet Gold", Strain, Jar, true) == "Closet Gold", "or what you called it");
}

// ---------------------------------------------------------------------------
// The phone

SIM_TEST("an unread text buzzes again as often and as far apart as the table says, then gives up")
{
	const FWorld& W = World();
	DaySim::FPhone Phone;
	const FMinute Start = At(1, 9, 12);
	EXPECT_TRUE(DaySim::TextArrived(Phone, W.Phone, Start, false), "a text buzzes when you're awake");
	EXPECT_TRUE(Phone.bLit, "and lights the phone");

	std::vector<FMinute> Buzzed;
	for (FMinute Now = Start + 1; Now <= Start + 24 * MinutesPerHour; ++Now)
	{
		if (DaySim::BuzzesAgain(Phone, W.Phone, Now))
		{
			Buzzed.push_back(Now - Start);
		}
	}
	EXPECT_TRUE(static_cast<int>(Buzzed.size()) == W.Phone.RebuzzTimes, "it buzzes again " + std::to_string(W.Phone.RebuzzTimes) + " times, not " + std::to_string(Buzzed.size()));
	for (std::size_t Index = 0; Index < Buzzed.size(); ++Index)
	{
		EXPECT_TRUE(Buzzed[Index] == static_cast<FMinute>(Index + 1) * W.Phone.RebuzzMinutes, "buzz " + std::to_string(Index + 1) + " comes " + std::to_string(Buzzed[Index]) + " minutes after the text");
	}
	EXPECT_TRUE(Phone.bLit, "a phone nobody looked at stays lit after its last buzz");
}

SIM_TEST("the phone starts over on a new text, and stops when picked up or read")
{
	const FWorld& W = World();
	const FMinute Gap = W.Phone.RebuzzMinutes;
	DaySim::FPhone Phone;
	DaySim::TextArrived(Phone, W.Phone, 100, false);
	EXPECT_TRUE(!DaySim::BuzzesAgain(Phone, W.Phone, 100 + Gap - 1), "not a minute early");
	EXPECT_TRUE(DaySim::BuzzesAgain(Phone, W.Phone, 100 + Gap), "on the minute");
	EXPECT_TRUE(!DaySim::BuzzesAgain(Phone, W.Phone, 100 + Gap), "once, not twice in the same minute");

	// A second text starts the count again from its own minute.
	DaySim::TextArrived(Phone, W.Phone, 100 + Gap + 10, false);
	EXPECT_TRUE(Phone.BuzzesLeft == W.Phone.RebuzzTimes, "a new text gets all its buzzes");
	EXPECT_TRUE(!DaySim::BuzzesAgain(Phone, W.Phone, 100 + 2 * Gap), "the old text's hour doesn't count any more");
	EXPECT_TRUE(DaySim::BuzzesAgain(Phone, W.Phone, 100 + 2 * Gap + 10), "the new one's does");

	DaySim::PickedUp(Phone);
	EXPECT_TRUE(!Phone.bLit, "picked up: dark");
	for (FMinute Now = 0; Now < 10 * Gap; ++Now)
	{
		EXPECT_TRUE(!DaySim::BuzzesAgain(Phone, W.Phone, 100 + 3 * Gap + Now), "and quiet from then on");
	}

	// Reading one thread while another still has an unread text leaves it lit, and buzzing.
	DaySim::TextArrived(Phone, W.Phone, 5000, false);
	DaySim::ThreadRead(Phone, 1);
	EXPECT_TRUE(Phone.bLit, "one thread read, one unread: still lit");
	EXPECT_TRUE(DaySim::BuzzesAgain(Phone, W.Phone, 5000 + Gap), "and it still buzzes again");
	DaySim::ThreadRead(Phone, 0);
	EXPECT_TRUE(!Phone.bLit, "everything read: dark");
	EXPECT_TRUE(!DaySim::BuzzesAgain(Phone, W.Phone, 5000 + 2 * Gap), "and quiet");
	DaySim::ThreadRead(Phone, 3);
	EXPECT_TRUE(!Phone.bLit, "reading never lights a dark phone");
}

SIM_TEST("the phone is quiet while the player sleeps, and buzzes in the morning and when a save is opened")
{
	const FWorld& W = World();
	DaySim::FPhone Phone;
	EXPECT_TRUE(!DaySim::WokeUp(Phone, W.Phone, At(2, 7)), "nothing came in the night: a quiet morning");

	EXPECT_TRUE(!DaySim::TextArrived(Phone, W.Phone, At(2, 3), true), "a text in the night doesn't buzz");
	EXPECT_TRUE(Phone.bLit, "but the phone is lit");
	EXPECT_TRUE(Phone.BuzzesLeft == 0, "and has no buzzes waiting, so nothing sounds while the player sleeps");
	EXPECT_TRUE(DaySim::WokeUp(Phone, W.Phone, At(2, 7)), "it buzzes when the player wakes");
	EXPECT_TRUE(DaySim::BuzzesAgain(Phone, W.Phone, At(2, 7) + W.Phone.RebuzzMinutes), "and again an hour after waking, not an hour after the text");

	// A save keeps only bLit. Opened again, the phone starts over like a morning.
	DaySim::FPhone Loaded;
	Loaded.bLit = Phone.bLit;
	EXPECT_TRUE(DaySim::WokeUp(Loaded, W.Phone, At(2, 9, 30)), "a save with a lit phone buzzes when opened");
	EXPECT_TRUE(Loaded.BuzzesLeft == W.Phone.RebuzzTimes, "with all its buzzes to come");

	DaySim::FPhoneRules Never = W.Phone;
	Never.RebuzzTimes = 0;
	DaySim::FPhone Once;
	EXPECT_TRUE(DaySim::TextArrived(Once, Never, 0, false), "with PhoneRebuzzTimes 0 a text still buzzes once");
	for (FMinute Now = 1; Now < 5 * Never.RebuzzMinutes; ++Now)
	{
		EXPECT_TRUE(!DaySim::BuzzesAgain(Once, Never, Now), "and never again");
	}
}

// ---------------------------------------------------------------------------
// Bedtime, the night and passing out

SIM_TEST("night is from the night hour to the wake-up hour")
{
	const FWorld& W = World();
	const DaySim::FHours& H = W.Hours;
	EXPECT_TRUE(!DaySim::IsNight(At(1, H.WakeUpHour), H), "the wake-up hour is day");
	EXPECT_TRUE(DaySim::IsNight(At(1, H.WakeUpHour) - 1, H), "the minute before it is night");
	EXPECT_TRUE(!DaySim::IsNight(At(1, H.NightStartHour) - 1, H), "the minute before the night hour is day");
	EXPECT_TRUE(DaySim::IsNight(At(1, H.NightStartHour), H), "the night hour is night");
	EXPECT_TRUE(DaySim::IsNight(At(2, 0), H), "midnight is night");
	EXPECT_TRUE(DaySim::IsNight(At(5, H.PassOutHour), H), "and so is the hour a player passes out");
}

SIM_TEST("a player passes out in the night after the day they woke on, and not again when they get up")
{
	const FWorld& W = World();
	const DaySim::FHours& H = W.Hours;
	const FMinute Out = DaySim::PassOutMinute(1, H);
	EXPECT_TRUE(Out == At(2, H.PassOutHour), "awake since day 1: out at the pass-out hour of day 2's small hours");
	EXPECT_TRUE(!DaySim::PassesOut(Out - 1, 1, H), "a minute before, still standing");
	EXPECT_TRUE(DaySim::PassesOut(Out, 1, H), "on the minute, out");
	EXPECT_TRUE(!DaySim::PassesOut(At(1, 23, 59), 1, H), "staying up to midnight is allowed");

	// Passing out and waking are on the same calendar day. The next pass-out is a whole day away,
	// or the player would fall over again the moment they got up.
	const FMinute Morning = DaySim::NextMorning(Out, H);
	EXPECT_TRUE(Morning == At(2, H.WakeUpHour), "passed out on day 2's small hours: wakes on day 2");
	const int WokeDay = EconomySim::DayOf(Morning);
	EXPECT_TRUE(!DaySim::PassesOut(Morning, WokeDay, H), "awake again, not out again");
	EXPECT_TRUE(DaySim::PassOutMinute(WokeDay, H) == At(3, H.PassOutHour), "the next one is the next night");
	EXPECT_TRUE(DaySim::PassOutMinute(WokeDay, H) - Morning == (24 - H.WakeUpHour + H.PassOutHour) * MinutesPerHour, "a whole waking day later");
}

SIM_TEST("sleep ends at the next wake-up hour, whenever it began")
{
	const FWorld& W = World();
	const DaySim::FHours& H = W.Hours;
	EXPECT_TRUE(DaySim::NextMorning(At(3, 23), H) == At(4, H.WakeUpHour), "to bed at 11 p.m.: the next day's morning");
	EXPECT_TRUE(DaySim::NextMorning(At(3, 10), H) == At(4, H.WakeUpHour), "to bed at 10 a.m.: sleeps until the next morning, not zero hours");
	EXPECT_TRUE(DaySim::NextMorning(At(3, H.WakeUpHour), H) == At(4, H.WakeUpHour), "to bed the minute you got up: a whole day");
	EXPECT_TRUE(DaySim::NextMorning(At(3, H.WakeUpHour) - 1, H) == At(3, H.WakeUpHour), "a minute before the wake-up hour: one minute of sleep");
	EXPECT_TRUE(DaySim::NextMorning(At(3, 0), H) == At(3, H.WakeUpHour), "to bed at midnight: the same day's morning");
	for (FMinute Now = At(1, 0); Now < At(4, 0); Now += 7)
	{
		const FMinute Morning = DaySim::NextMorning(Now, H);
		EXPECT_TRUE(Morning > Now && Morning - Now <= EconomySim::MinutesPerDay && EconomySim::HourOf(Morning) == H.WakeUpHour && Morning % MinutesPerHour == 0,
			"every sleep ends on a wake-up hour, later than it began and within a day");
	}
}

SIM_TEST("a night is played hour by hour, and stops where the run ends")
{
	// 11:17 p.m. to 7 a.m.: the rest of the hour, then seven whole ones.
	std::vector<FMinute> Stops;
	int Hours = 0;
	EXPECT_TRUE(DaySim::SleepUntil(At(1, 23, 17), At(2, 7),
		[&Stops](FMinute Minute) { Stops.push_back(Minute); return true; }, [&Hours] { ++Hours; }), "a night nobody is evicted in ends in the morning");
	EXPECT_TRUE(Stops.size() == 8 && Stops.front() == At(2, 0) && Stops.back() == At(2, 7), "it stops at midnight and at every hour to 7");
	EXPECT_TRUE(Hours == 8, "the plant lives 8 hours, not " + std::to_string(Hours));
	for (std::size_t Index = 1; Index < Stops.size(); ++Index)
	{
		EXPECT_TRUE(Stops[Index] - Stops[Index - 1] == MinutesPerHour, "a whole hour between two stops");
	}

	// A morning that isn't on the hour: the last stop is the morning itself, and no plant hour is counted for the part.
	Stops.clear();
	Hours = 0;
	DaySim::SleepUntil(At(1, 5, 40), At(1, 7, 30), [&Stops](FMinute Minute) { Stops.push_back(Minute); return true; }, [&Hours] { ++Hours; });
	EXPECT_TRUE(Stops == std::vector<FMinute>({ At(1, 6), At(1, 7), At(1, 7, 30) }), "6:00, 7:00, then 7:30");
	EXPECT_TRUE(Hours == 2, "two whole hours");

	// Already morning: nothing happens.
	Stops.clear();
	Hours = 0;
	EXPECT_TRUE(DaySim::SleepUntil(At(2, 7), At(2, 7), [&Stops](FMinute Minute) { Stops.push_back(Minute); return true; }, [&Hours] { ++Hours; }), "no night at all is a night that went well");
	EXPECT_TRUE(Stops.empty() && Hours == 0, "and nothing is advanced");

	// Evicted at midnight: the night ends there, and the plant doesn't live that hour.
	Stops.clear();
	Hours = 0;
	EXPECT_TRUE(!DaySim::SleepUntil(At(7, 22), At(8, 7),
		[&Stops](FMinute Minute) { Stops.push_back(Minute); return Minute < At(8, 0); }, [&Hours] { ++Hours; }), "a night that ends the run says so");
	EXPECT_TRUE(Stops.size() == 2 && Stops.back() == At(8, 0), "nothing is advanced after the run ended");
	EXPECT_TRUE(Hours == 1, "only the hour before it counted");
}

// ---------------------------------------------------------------------------
// The plant's line

SIM_TEST("the summary's plant line says the most urgent thing")
{
	const FWorld& W = World();
	const DaySim::FDay Morning;
	DaySim::FPot Pot = FinePot(W);
	EXPECT_LINE(Line(Morning, Pot), EPlantLine::None, "a healthy plant under a well-hung lamp");

	// From the least urgent up. Each new trouble is added to the ones before, and has to win.
	Pot.Plant.Legginess = 0.2f;
	EXPECT_LINE(Line(Morning, Pot), EPlantLine::None, "leggy, but the lamp is where it should be");
	Pot.LampCm += 1.f;
	EXPECT_LINE(Line(Morning, Pot), EPlantLine::Stretching, "leggier than this morning and the lamp too far");

	Pot.Plant.Water = W.Rules.WaterComfortMin - 0.01f;
	EXPECT_LINE(Line(Morning, Pot), EPlantLine::Thirsty, "thirsty beats stretching");

	DaySim::FDay Wet = Morning;
	Wet.bWokeSoaked = true;
	Wet.bWatered = true;
	Pot.Plant.Water = W.Rules.WaterComfortMax + 0.01f;
	Pot.Plant.RootWetness = W.Rules.WaterComfortMax + 0.01f;
	EXPECT_LINE(Line(Wet, Pot), EPlantLine::Soggy, "watered on soaked roots");

	Pot.Plant.TipBurn = 0.1f;
	EXPECT_LINE(Line(Wet, Pot), EPlantLine::Burned, "burnt tips beat soggy");

	Pot.Plant.Stage = PlantSim::EStage::Ripe;
	EXPECT_LINE(Line(Wet, Pot), EPlantLine::PlantReady, "ripe beats every complaint");
	Pot.Plant.Stage = PlantSim::EStage::Overripe;
	EXPECT_LINE(Line(Wet, Pot), EPlantLine::PlantPastBest, "and past its best it says to cut it now");

	DaySim::FDay Died = Wet;
	Died.bPlantDied = true;
	Pot.Plant.Stage = PlantSim::EStage::Dead;
	EXPECT_LINE(Line(Died, Pot), EPlantLine::PlantDied, "a death today is the line");
	Pot.Plant.Stage = PlantSim::EStage::Ripe;
	EXPECT_LINE(Line(Died, Pot), EPlantLine::PlantDied, "even with a new plant already ripe in the pot");
}

SIM_TEST("soggy needs all four of its reasons, and burn and stretch are only told when they got worse")
{
	const FWorld& W = World();
	DaySim::FDay Wet;
	Wet.bWokeSoaked = true;
	Wet.bWatered = true;
	DaySim::FPot Pot = FinePot(W);
	Pot.Plant.Water = W.Rules.WaterComfortMax + 0.01f;
	Pot.Plant.RootWetness = W.Rules.WaterComfortMax + 0.01f;
	EXPECT_LINE(Line(Wet, Pot), EPlantLine::Soggy, "all four");

	DaySim::FDay Today = Wet;
	Today.bWokeSoaked = false;
	EXPECT_LINE(Line(Today, Pot), EPlantLine::None, "one big pour on a pot that wasn't soaked in the morning is not a mistake");
	Today = Wet;
	Today.bWatered = false;
	EXPECT_LINE(Line(Today, Pot), EPlantLine::None, "soaked, but left alone today: it's drying, nothing to say");
	DaySim::FPot Other = Pot;
	Other.Plant.RootWetness = W.Rules.WaterComfortMax;
	EXPECT_LINE(Line(Wet, Other), EPlantLine::None, "the roots have dried to the edge of comfort");
	Other = Pot;
	Other.Plant.Water = W.Rules.WaterComfortMax;
	EXPECT_LINE(Line(Wet, Other), EPlantLine::None, "the pot has dried to the edge of comfort");

	// Burn and stretch are told when they got worse, not every night for ever.
	DaySim::FDay Before;
	Before.TipBurnBefore = 0.3f;
	Before.LegginessBefore = 0.4f;
	Other = FinePot(W);
	Other.LampCm += 20.f;
	Other.Plant.TipBurn = 0.3f;
	Other.Plant.Legginess = 0.4f;
	EXPECT_LINE(Line(Before, Other), EPlantLine::None, "as burnt and as leggy as at the last summary");
	Other.Plant.Legginess = 0.41f;
	EXPECT_LINE(Line(Before, Other), EPlantLine::Stretching, "leggier");
	Other.Plant.TipBurn = 0.31f;
	EXPECT_LINE(Line(Before, Other), EPlantLine::Burned, "more burnt");

	// Exactly at the edges: comfortable is comfortable, and the best distance is not too far.
	Other = FinePot(W);
	Other.Plant.Water = W.Rules.WaterComfortMin;
	EXPECT_LINE(Line(DaySim::FDay(), Other), EPlantLine::None, "water exactly at the comfort minimum isn't thirsty");
	Other = FinePot(W);
	Other.Plant.Legginess = 0.5f;
	EXPECT_LINE(Line(DaySim::FDay(), Other), EPlantLine::None, "a lamp exactly at its best distance isn't too far");
}

SIM_TEST("an empty pot asks for a seed while there is one, in day one's words on day one")
{
	const FWorld& W = World();
	DaySim::FPot Pot;
	Pot.SeedsLeft = W.Seeds;
	Pot.LampCm = 60.f;
	EXPECT_TRUE(DaySim::NoPlant(Pot), "an empty pot is no plant");
	EXPECT_LINE(Line(DaySim::FDay(), Pot), EPlantLine::NothingPlanted, "an empty pot and seeds in the bag");
	Pot.SeedsLeft = 0;
	EXPECT_LINE(Line(DaySim::FDay(), Pot), EPlantLine::None, "an empty pot and no seed: nothing the player can do, nothing said");

	// What was last in the pot doesn't speak for an empty one.
	Pot.Plant = FinePot(W).Plant;
	Pot.Plant.Stage = PlantSim::EStage::Ripe;
	Pot.Plant.TipBurn = 0.9f;
	Pot.SeedsLeft = 1;
	EXPECT_LINE(Line(DaySim::FDay(), Pot), EPlantLine::NothingPlanted, "a harvested plant's leftovers say nothing");

	// A dead plant still in the pot counts as no plant once its death was told.
	DaySim::FPot Dead = FinePot(W);
	Dead.Plant.Stage = PlantSim::EStage::Dead;
	EXPECT_TRUE(DaySim::NoPlant(Dead), "a dead plant is no plant");
	EXPECT_LINE(Line(DaySim::FDay(), Dead), EPlantLine::NothingPlanted, "dead and already told, with seeds left");
	Pot.Plant.RootWetness = 1.f;
	EXPECT_TRUE(!DaySim::RootsSoaked(Pot, W.Rules), "an empty pot's roots are never soaked, whatever was last in it");
	DaySim::FPot Drowned = FinePot(W);
	Drowned.Plant.RootWetness = 1.f;
	EXPECT_TRUE(DaySim::RootsSoaked(Drowned, W.Rules), "a planted pot's are, above the comfort maximum");
	EXPECT_TRUE(!DaySim::NoPlant(FinePot(W)), "a growing plant is a plant");

	EXPECT_TRUE(std::string(DaySim::FixedRow(EPlantLine::NothingPlanted, 1)) == "Narrator_Summary_NothingPlanted_01", "day one has its own words for an empty pot");
	EXPECT_TRUE(std::string(DaySim::FixedRow(EPlantLine::NothingPlanted, 2)) == "Narrator_Summary_NothingPlanted_02", "day two has others");
	EXPECT_TRUE(std::string(DaySim::FixedRow(EPlantLine::NothingPlanted, 9)) == "Narrator_Summary_NothingPlanted_02", "and so has every day after");
	for (const EPlantLine Any : { EPlantLine::None, EPlantLine::PlantDied, EPlantLine::PlantReady, EPlantLine::PlantPastBest, EPlantLine::Burned, EPlantLine::Soggy, EPlantLine::Thirsty, EPlantLine::Stretching })
	{
		EXPECT_TRUE(DaySim::FixedRow(Any, 1) == nullptr, Name(Any) + " may be any row of its situation");
	}
}

SIM_TEST("taking the plant line starts the next summary: a death is told once")
{
	const FWorld& W = World();
	DaySim::FDay Today;
	Today.bPlantDied = true;
	Today.bWatered = true;
	Today.bShorted = true;
	DaySim::FPot Pot = FinePot(W);
	Pot.Plant.Stage = PlantSim::EStage::Dead;
	Pot.Plant.TipBurn = 0.25f;
	Pot.Plant.Legginess = 0.5f;

	const DaySim::FDay Before = Today;
	EXPECT_LINE(Line(Today, Pot), EPlantLine::PlantDied, "looking");
	EXPECT_TRUE(Today.bPlantDied == Before.bPlantDied && Today.TipBurnBefore == Before.TipBurnBefore, "looking changes nothing");

	EXPECT_LINE(DaySim::TakePlantLine(Today, Pot, W.Strain, W.Rules, W.Lamp), EPlantLine::PlantDied, "the summary's line");
	EXPECT_TRUE(!Today.bPlantDied, "a death is told once");
	EXPECT_NEAR(Today.TipBurnBefore, 0.25f, 0.f, "burn is measured from now");
	EXPECT_NEAR(Today.LegginessBefore, 0.5f, 0.f, "and so is stretch");
	EXPECT_TRUE(Today.bWatered && Today.bShorted, "the rest of the day's notes are the money line's and the morning's");
	EXPECT_LINE(DaySim::TakePlantLine(Today, Pot, W.Strain, W.Rules, W.Lamp), EPlantLine::NothingPlanted, "asked again, the death is old news");
}

// One real plant, tended one way, with every night's plant line. Bedtime is 11 p.m.;
// a death in the night is told in the morning, as the callers do it.
namespace
{
	struct FGrow
	{
		bool bWaters = true;        // waters before it is thirsty, like the jar's grower
		bool bDrowns = false;       // tops the pot up every hour awake
		float LampGapCm = 0.f;      // how far above the plant the lamp is kept; 0 for its best distance
		int Days = 70;
	};

	std::vector<EPlantLine> NightsOf(const FGrow& Grow, PlantSim::EStage* OutLastStage = nullptr)
	{
		const FWorld& W = World();
		DaySim::FPot Pot;
		Pot.bPlanted = true;
		Pot.Plant = PlantSim::NewPlant(W.Rules);
		Pot.SeedsLeft = W.Seeds - 1;
		DaySim::FDay Today;
		DaySim::SeedPlanted(Today);
		const float Gap = Grow.LampGapCm > 0.f ? Grow.LampGapCm : W.Lamp.BestDistanceCm;
		std::vector<EPlantLine> Lines;
		const auto Hour = [&](bool bAwake)
		{
			if (bAwake && Pot.Plant.Stage != PlantSim::EStage::Dead)
			{
				if (Grow.bDrowns)
				{
					PlantSim::Water(Pot.Plant, W.Rules, 1.f);
					DaySim::Watered(Today);
				}
				else if (Grow.bWaters && Pot.Plant.Water < W.Rules.WaterComfortMin + DaySim::JarWaterMargin)
				{
					PlantSim::Water(Pot.Plant, W.Rules, DaySim::JarPourShare);
					DaySim::Watered(Today);
				}
				Pot.LampCm = PlantSim::HeightCm(Pot.Plant, W.Strain, W.Rules) + Gap;
			}
			const float Distance = Pot.LampCm - PlantSim::HeightCm(Pot.Plant, W.Strain, W.Rules);
			DaySim::PlantHourPassed(Today, PlantSim::AdvanceGameHour(Pot.Plant, W.Strain, W.Rules, PlantSim::LightAtCanopy(W.Lamp, true, Distance)));
		};
		for (int Day = 1; Day <= Grow.Days; ++Day)
		{
			for (int Awake = W.Hours.WakeUpHour; Awake < 23; ++Awake)
			{
				Hour(true);
			}
			EPlantLine Line = DaySim::TakePlantLine(Today, Pot, W.Strain, W.Rules, W.Lamp);
			for (int Asleep = 23; Asleep < 24 + W.Hours.WakeUpHour; ++Asleep)
			{
				Hour(false);
			}
			if (Today.bPlantDied)
			{
				Line = DaySim::TakePlantLine(Today, Pot, W.Strain, W.Rules, W.Lamp);
			}
			Lines.push_back(Line);
			Today = DaySim::NextDay(Today, Day + 1, DaySim::RootsSoaked(Pot, W.Rules));
		}
		if (OutLastStage != nullptr)
		{
			*OutLastStage = Pot.Plant.Stage;
		}
		return Lines;
	}

	int Count(const std::vector<EPlantLine>& Lines, EPlantLine What)
	{
		return static_cast<int>(std::count(Lines.begin(), Lines.end(), What));
	}

	int First(const std::vector<EPlantLine>& Lines, EPlantLine What)
	{
		const auto Found = std::find(Lines.begin(), Lines.end(), What);
		return Found == Lines.end() ? -1 : static_cast<int>(Found - Lines.begin()) + 1;
	}

	std::string Told(const std::vector<EPlantLine>& Lines)
	{
		std::string Text;
		for (std::size_t Index = 0; Index < Lines.size(); ++Index)
		{
			if (Lines[Index] != EPlantLine::None)
			{
				Text += " night " + std::to_string(Index + 1) + " " + Name(Lines[Index]) + ";";
			}
		}
		return Text.empty() ? " nothing" : Text;
	}
}

SIM_TEST("real plant: a careful grow hears nothing until the plant is ready")
{
	const std::vector<EPlantLine> Lines = NightsOf({});
	const int Ready = First(Lines, EPlantLine::PlantReady);
	EXPECT_TRUE(Ready > 0, "a careful grow ends with \"ready\":" + Told(Lines));
	for (int Night = 1; Night < Ready; ++Night)
	{
		EXPECT_LINE(Lines[static_cast<std::size_t>(Night - 1)], EPlantLine::None, "night " + std::to_string(Night) + " of a careful grow");
	}
	for (std::size_t Night = static_cast<std::size_t>(Ready); Night <= Lines.size() && Ready > 0; ++Night)
	{
		const EPlantLine Line = Lines[Night - 1];
		EXPECT_TRUE(Line == EPlantLine::PlantReady || Line == EPlantLine::PlantPastBest || Line == EPlantLine::PlantDied || Line == EPlantLine::NothingPlanted,
			"a plant left standing says \"ready\" every night until it dies, not " + Name(Line));
	}
	std::printf("  careful: ready on night %d\n", Ready);
}

SIM_TEST("real plant: an unwatered one is called thirsty before it dies, and mourned once")
{
	FGrow Dry;
	Dry.bWaters = false;
	PlantSim::EStage Last = PlantSim::EStage::Seed;
	const std::vector<EPlantLine> Lines = NightsOf(Dry, &Last);
	const int Thirsty = First(Lines, EPlantLine::Thirsty);
	const int Died = First(Lines, EPlantLine::PlantDied);
	EXPECT_TRUE(Last == PlantSim::EStage::Dead, "a plant nobody waters dies");
	EXPECT_TRUE(Thirsty > 0 && Died > Thirsty, "the summary says \"thirsty\" on a night before the one it dies:" + Told(Lines));
	EXPECT_TRUE(Count(Lines, EPlantLine::PlantDied) == 1, "the death is told once:" + Told(Lines));
	for (std::size_t Night = static_cast<std::size_t>(std::max(Died, 0)); Night < Lines.size(); ++Night)
	{
		EXPECT_LINE(Lines[Night], EPlantLine::NothingPlanted, "after the death, with seeds left, night " + std::to_string(Night + 1));
	}
	std::printf("  unwatered: thirsty from night %d, dead on night %d\n", Thirsty, Died);
}

SIM_TEST("real plant: a lamp hung too high is called stretching, and too low burned")
{
	const FWorld& W = World();
	FGrow High;
	High.LampGapCm = W.Lamp.BestDistanceCm * 2.5f;
	High.Days = 20;
	const std::vector<EPlantLine> Far = NightsOf(High);
	EXPECT_TRUE(Count(Far, EPlantLine::Stretching) > 0, "a lamp at two and a half times its best distance:" + Told(Far));
	EXPECT_TRUE(Count(Far, EPlantLine::Burned) == 0, "a far lamp never burns:" + Told(Far));

	FGrow Low;
	Low.LampGapCm = W.Lamp.BurnDistanceCm * 0.5f;
	Low.Days = 20;
	const std::vector<EPlantLine> Near = NightsOf(Low);
	EXPECT_TRUE(Count(Near, EPlantLine::Burned) > 0, "a lamp at half its burn distance:" + Told(Near));
	EXPECT_TRUE(Count(Near, EPlantLine::Stretching) == 0, "a near lamp never stretches a plant:" + Told(Near));
	std::printf("  lamp too high: stretching first on night %d; too low: burned first on night %d\n", First(Far, EPlantLine::Stretching), First(Near, EPlantLine::Burned));
}

SIM_TEST("real plant: a pot topped up all day is called soggy from the second night")
{
	FGrow Wet;
	Wet.bDrowns = true;
	Wet.Days = 12;
	const std::vector<EPlantLine> Lines = NightsOf(Wet);
	EXPECT_LINE(Lines[0], EPlantLine::None, "the first night: it wasn't soaked in the morning, so nothing yet");
	const int Soggy = First(Lines, EPlantLine::Soggy);
	EXPECT_TRUE(Soggy == 2, "a pot topped up every hour is soggy on the second night:" + Told(Lines));
	EXPECT_TRUE(Count(Lines, EPlantLine::Thirsty) == 0, "and never thirsty:" + Told(Lines));
}

// ---------------------------------------------------------------------------
// The money's line

namespace
{
	EconomySim::FEconomy EconomyAfter(int Day, int BagsSold, EconomySim::FCents CashAtEnd, int RentDueDay)
	{
		EconomySim::FEconomy Economy;
		Economy.Yesterday.Day = Day;
		Economy.Yesterday.BagsSold = BagsSold;
		Economy.Yesterday.CashAtEnd = CashAtEnd;
		Economy.Bills.push_back({ RentDueDay, 0 });
		return Economy;
	}
}

SIM_TEST("the summary's money line says the most urgent thing")
{
	const EconomySim::FSetup& Setup = World().Selling.Setup;
	EXPECT_TRUE(!Setup.Bills.empty(), "version one has rent");
	const EconomySim::FCents Rent = Setup.Bills.empty() ? 0 : Setup.Bills[0].Amount;
	const DaySim::FDay Quiet;
	const auto Money = [&Setup](const DaySim::FDay& Today, bool bPassedOut, bool bNoPlant, const EconomySim::FEconomy& Economy)
	{
		return DaySim::MoneyLine(Today, bPassedOut, bNoPlant, Economy, Setup);
	};

	// From the least urgent up, with a plant in the pot.
	EXPECT_LINE(Money(Quiet, false, false, EconomyAfter(1, 0, 6000, 7)), EMoneyLine::FirstDay, "day one, nothing sold");
	EXPECT_LINE(Money(Quiet, false, false, EconomyAfter(1, 2, 6000, 7)), EMoneyLine::FirstDay, "day one with sales and a plant is still about the plant");
	EXPECT_LINE(Money(Quiet, false, false, EconomyAfter(3, 0, 6000, 7)), EMoneyLine::NoSales, "a later day, nothing sold");
	EXPECT_LINE(Money(Quiet, false, false, EconomyAfter(3, 2, 6000, 7)), EMoneyLine::GoodDay, "a later day with sales");
	EXPECT_LINE(Money(Quiet, false, false, EconomyAfter(2, 1, 6000, 7)), EMoneyLine::GoodDay, "day two already counts as a later day");
	EXPECT_LINE(Money(Quiet, false, false, EconomyAfter(2, 0, 6000, 7)), EMoneyLine::NoSales, "and has the later days' words for no sales");

	EconomySim::FEconomy Lost = EconomyAfter(3, 2, 6000, 7);
	Lost.Yesterday.CustomersLost = 1;
	EXPECT_LINE(Money(Quiet, false, false, Lost), EMoneyLine::MixedDay, "sales, but somebody left with nothing");
	Lost.Yesterday.BagsSold = 0;
	EXPECT_LINE(Money(Quiet, false, false, Lost), EMoneyLine::NoSales, "nothing sold is still nothing sold");

	DaySim::FDay Today;
	Today.bShorted = true;
	EXPECT_LINE(Money(Today, false, false, EconomyAfter(3, 2, 6000, 7)), EMoneyLine::Shorted, "a light bag beats a good day");
	Today.bRentPaid = true;
	EXPECT_LINE(Money(Today, false, false, EconomyAfter(7, 2, 6000, 14)), EMoneyLine::RentPaid, "rent paid beats a light bag");
	EXPECT_LINE(Money(Today, false, false, EconomyAfter(6, 2, Rent, 7)), EMoneyLine::RentTomorrowCovered, "rent tomorrow, and exactly the rent in the jar");
	EXPECT_LINE(Money(Today, false, false, EconomyAfter(6, 2, Rent - 1, 7)), EMoneyLine::RentTomorrow, "rent tomorrow, a cent short");
	EXPECT_LINE(Money(Today, true, false, EconomyAfter(6, 2, Rent - 1, 7)), EMoneyLine::PassedOut, "passing out beats everything");

	// Rent the day after tomorrow, or today, is not "tomorrow".
	EXPECT_LINE(Money(Quiet, false, false, EconomyAfter(5, 0, 0, 7)), EMoneyLine::NoSales, "rent in two days");
	EXPECT_LINE(Money(Quiet, false, false, EconomyAfter(7, 0, 0, 7)), EMoneyLine::NoSales, "rent due the day that just ended");

	// Without a plant, FirstDay and NoSales have nothing to talk about.
	EXPECT_LINE(Money(Quiet, false, true, EconomyAfter(1, 0, 6000, 7)), EMoneyLine::None, "day one, no plant, no sales");
	EXPECT_LINE(Money(Quiet, false, true, EconomyAfter(4, 0, 6000, 7)), EMoneyLine::None, "a later day, no plant, no sales");
	EXPECT_LINE(Money(Quiet, false, true, EconomyAfter(1, 1, 6000, 7)), EMoneyLine::GoodDay, "day one, no plant, a bag from the jar sold");

	// A setup with no bills at all never talks about rent.
	EconomySim::FEconomy NoBills = EconomyAfter(6, 0, 0, 7);
	NoBills.Bills.clear();
	EXPECT_LINE(Money(Quiet, false, false, NoBills), EMoneyLine::NoSales, "no bills");
	EXPECT_LINE(DaySim::MoneyLine(Quiet, false, false, EconomyAfter(6, 0, 0, 7), EconomySim::FSetup()), EMoneyLine::NoSales, "a setup without bills");
}

SIM_TEST("the day's notes are taken from what happened, and start afresh in the morning")
{
	DaySim::FDay Today;
	Today.TipBurnBefore = 0.2f;
	Today.LegginessBefore = 0.3f;
	Today.bWokeSoaked = true;
	DaySim::SeedPlanted(Today);
	EXPECT_TRUE(Today.TipBurnBefore == 0.f && Today.LegginessBefore == 0.f && !Today.bWokeSoaked, "a new seed has nothing to compare with");

	DaySim::Watered(Today);
	EXPECT_TRUE(Today.bWatered, "watered");
	DaySim::PlantHourPassed(Today, PlantSim::Event::StageChanged | PlantSim::Event::BecameThirsty);
	EXPECT_TRUE(!Today.bPlantDied, "an hour nothing died in");
	DaySim::PlantHourPassed(Today, PlantSim::Event::Died | PlantSim::Event::StageChanged);
	EXPECT_TRUE(Today.bPlantDied, "the hour it died");
	DaySim::PlantHourPassed(Today, PlantSim::Event::None);
	EXPECT_TRUE(Today.bPlantDied, "stays noted through the hours after");

	EconomySim::FEvent Sale;
	Sale.Type = EconomySim::EEventType::SaleCompleted;
	Sale.BagLine = EconomySim::ELine::None;
	DaySim::Heard(Today, Sale);
	EXPECT_TRUE(!Today.bShorted, "a sale nobody complained about");
	EconomySim::FEvent Texted;
	Texted.Type = EconomySim::EEventType::OrderTexted;
	Texted.BagLine = EconomySim::ELine::LightBag;
	DaySim::Heard(Today, Texted);
	EXPECT_TRUE(!Today.bShorted, "only a sale can be a light bag");
	Sale.BagLine = EconomySim::ELine::HeavyBag;
	DaySim::Heard(Today, Sale);
	EXPECT_TRUE(!Today.bShorted, "a heavy bag is a present, not a complaint");
	Sale.BagLine = EconomySim::ELine::LightBag;
	DaySim::Heard(Today, Sale);
	EXPECT_TRUE(Today.bShorted, "a customer said the bag was light");
	Sale.BagLine = EconomySim::ELine::None;
	DaySim::Heard(Today, Sale);
	EXPECT_TRUE(Today.bShorted, "a good sale later doesn't take it back");
	EXPECT_TRUE(!Today.bRentPaid, "no bill yet");
	EconomySim::FEvent Bill;
	Bill.Type = EconomySim::EEventType::BillPaid;
	DaySim::Heard(Today, Bill);
	EXPECT_TRUE(Today.bRentPaid, "the rent went out");

	Today.TipBurnBefore = 0.11f;
	Today.LegginessBefore = 0.22f;
	const DaySim::FDay Next = DaySim::NextDay(Today, 5, true);
	EXPECT_TRUE(Next.WokeDay == 5 && Next.bWokeSoaked, "the new day knows its number and how wet the roots are");
	EXPECT_TRUE(Next.TipBurnBefore == 0.11f && Next.LegginessBefore == 0.22f, "what burn and stretch are measured from carries over");
	EXPECT_TRUE(Next.bPlantDied, "a death no summary has told yet carries over");
	EXPECT_TRUE(!Next.bWatered && !Next.bShorted && !Next.bRentPaid, "the rest starts afresh");
	EXPECT_TRUE(!DaySim::NextDay(Today, 5, false).bWokeSoaked, "dry roots in the morning");
}

// A week of real nights with the selling model and nobody at the door: what the money's
// line says each morning, to the rent and past it.
SIM_TEST("a week of real nights: the money line up to rent day, with the rent and a cent short of it")
{
	const FWorld& W = World();
	const EconomySim::FSetup& Setup = W.Selling.Setup;
	if (Setup.Bills.empty())
	{
		EXPECT_TRUE(false, "version one has rent");
		return;
	}
	const int RentDay = Setup.Bills[0].FirstDueDay;
	for (const bool bCanPay : { true, false })
	{
		EconomySim::FEvents Events;
		EconomySim::FEconomy Economy = EconomySim::NewEconomy(Setup, At(1, W.Hours.WakeUpHour), 7, Events);
		Economy.Cash = bCanPay ? Setup.Bills[0].Amount : Setup.Bills[0].Amount - 1;
		DaySim::FDay Today;
		std::vector<EMoneyLine> Lines;
		bool bEvicted = false;
		for (int Day = 1; Day <= RentDay + 1 && !bEvicted; ++Day)
		{
			// Up until 11 p.m., declining every order, then to bed.
			const auto Advance = [&](FMinute Minute)
			{
				Events.clear();
				EconomySim::AdvanceTo(Economy, Setup, Minute, Events);
				for (const EconomySim::FEvent& Event : Events)
				{
					DaySim::Heard(Today, Event);
				}
				return !Economy.bEvicted;
			};
			Advance(At(Day, 23));
			EXPECT_TRUE(!DaySim::PassesOut(Economy.Minute, Today.WokeDay, W.Hours), "11 p.m. is before passing out");
			const FMinute Morning = DaySim::NextMorning(Economy.Minute, W.Hours);
			int PlantHours = 0;
			bEvicted = !DaySim::SleepUntil(Economy.Minute, Morning, Advance, [&PlantHours] { ++PlantHours; });
			if (bEvicted)
			{
				break;
			}
			EXPECT_TRUE(Economy.Minute == Morning && Morning == At(Day + 1, W.Hours.WakeUpHour), "the night ends at the wake-up hour of the next day");
			EXPECT_TRUE(PlantHours == 24 - 23 + W.Hours.WakeUpHour, "the plant lived every hour of the night");
			EXPECT_TRUE(Economy.Yesterday.Day == Day, "the summary is about the day that ended at midnight");
			Lines.push_back(DaySim::MoneyLine(Today, false, false, Economy, Setup));
			Today = DaySim::NextDay(Today, EconomySim::DayOf(Economy.Minute), false);
			EXPECT_TRUE(Today.WokeDay == Day + 1, "woke on the next day");
		}
		const auto LineOf = [&Lines](int Day) { return Day >= 1 && Day <= static_cast<int>(Lines.size()) ? Lines[static_cast<std::size_t>(Day - 1)] : EMoneyLine::None; };
		const std::string Who = bCanPay ? "with the rent in the jar" : "a cent short of the rent";
		EXPECT_LINE(LineOf(1), EMoneyLine::FirstDay, Who + ", the first night");
		for (int Day = 2; Day < RentDay - 1; ++Day)
		{
			EXPECT_LINE(LineOf(Day), EMoneyLine::NoSales, Who + ", night " + std::to_string(Day));
		}
		EXPECT_LINE(LineOf(RentDay - 1), bCanPay ? EMoneyLine::RentTomorrowCovered : EMoneyLine::RentTomorrow, Who + ", the night before rent day");
		if (bCanPay)
		{
			EXPECT_TRUE(!bEvicted, "paying the rent keeps the flat");
			EXPECT_LINE(LineOf(RentDay), EMoneyLine::RentPaid, Who + ", the night of rent day");
			EXPECT_LINE(LineOf(RentDay + 1), EMoneyLine::NoSales, Who + ", the night after: the rent is old news");
		}
		else
		{
			EXPECT_TRUE(bEvicted && static_cast<int>(Lines.size()) == RentDay - 1, "a cent short: the run ends in the night of rent day, with no summary for it");
		}
	}
}

// ---------------------------------------------------------------------------
// The debug room

SIM_TEST("the debug room's lines say the hour, the pass-out time, the phone and the plant line")
{
	const FWorld& W = World();
	DaySim::FDay Today;
	Today.WokeDay = 3;
	DaySim::FPot Pot = FinePot(W);
	Pot.Plant.Water = 0.f;
	DaySim::FPhone Phone;
	const auto Look = [&] { return DaySim::LookLines(Today, Phone, Pot, At(3, 22, 5), W.Hours, W.Strain, W.Rules, W.Lamp); };
	std::vector<std::string> Lines = Look();
	EXPECT_TRUE(Lines.size() == 3, "three lines");
	if (Lines.size() != 3)
	{
		return;
	}
	char PassOut[48];
	std::snprintf(PassOut, sizeof(PassOut), "Passes out at day 4, %02d:00.", W.Hours.PassOutHour);
	char Morning[48];
	std::snprintf(Morning, sizeof(Morning), "A sleep now ends at day 4, %02d:00.", W.Hours.WakeUpHour);
	EXPECT_TRUE(Lines[0].find("it is day 3, 22:05 (night), awake since day 3") != std::string::npos, "the hour: " + Lines[0]);
	EXPECT_TRUE(Lines[0].find(PassOut) != std::string::npos, "when the player passes out: " + Lines[0]);
	EXPECT_TRUE(Lines[0].find(Morning) != std::string::npos, "when a sleep ends: " + Lines[0]);
	EXPECT_TRUE(Lines[1] == "Phone: dark.", "a dark phone: " + Lines[1]);
	EXPECT_TRUE(Lines[2] == "Summary: the plant line now would be Summary_Thirsty. Not watered today.", "a dry pot: " + Lines[2]);

	DaySim::TextArrived(Phone, W.Phone, At(3, 22), false);
	Today.bWatered = true;
	Today.bShorted = true;
	Pot.Plant.Water = FinePot(W).Plant.Water;
	Lines = Look();
	char Buzz[80];
	std::snprintf(Buzz, sizeof(Buzz), "Phone: lit, buzzes again at day 3, %02d:%02d (%d left).", 22 + static_cast<int>(W.Phone.RebuzzMinutes / 60),
		static_cast<int>(W.Phone.RebuzzMinutes % 60), W.Phone.RebuzzTimes);
	EXPECT_TRUE(W.Phone.RebuzzMinutes >= 120 || Lines[1] == Buzz, "a lit phone: " + Lines[1]);
	EXPECT_TRUE(Lines[2] == "Summary: the plant line now would be nothing. Watered today, a light bag.", "a fine plant: " + Lines[2]);
	Phone.BuzzesLeft = 0;
	EXPECT_TRUE(Look()[1] == "Phone: lit, and done buzzing.", "a phone that gave up");
	EXPECT_TRUE(DaySim::LookLines(Today, Phone, Pot, At(3, 12), W.Hours, W.Strain, W.Rules, W.Lamp)[0].find("(day)") != std::string::npos, "noon is day");
}

// ---------------------------------------------------------------------------
// The words

// Every line the code can pick has words in DT_Barks for version one, and the code has a
// line for every plant and money situation the narrator's version one rows are written for.
SIM_TEST("every summary line the code can pick has words in DT_Barks, and every version one summary row has a line")
{
	const SimTest::FCsvTable Barks = SimTest::ReadCsv(RepoRoot() + "/Data/Story/DT_Barks.csv");
	const int NameAt = SimTest::ColumnIndex(Barks, "Name");
	const int SpeakerAt = SimTest::ColumnIndex(Barks, "Speaker");
	const int SituationAt = SimTest::ColumnIndex(Barks, "Situation");
	const int VersionAt = SimTest::ColumnIndex(Barks, "Version");
	if (NameAt < 0 || SpeakerAt < 0 || SituationAt < 0 || VersionAt < 0)
	{
		EXPECT_TRUE(false, "DT_Barks.csv has Name, Speaker, Situation and Version columns");
		return;
	}
	std::set<std::string> Rows;
	std::set<std::string> Situations;
	for (const std::vector<std::string>& Row : Barks.Rows)
	{
		const std::size_t Widest = static_cast<std::size_t>(std::max(std::max(NameAt, SpeakerAt), std::max(SituationAt, VersionAt)));
		if (Row.size() > Widest && Row[static_cast<std::size_t>(SpeakerAt)] == DaySim::SummarySpeaker && Row[static_cast<std::size_t>(VersionAt)] == "1")
		{
			Rows.insert(Row[static_cast<std::size_t>(NameAt)]);
			Situations.insert(Row[static_cast<std::size_t>(SituationAt)]);
		}
	}
	std::set<std::string> Picked;
	for (const EPlantLine Line : { EPlantLine::PlantDied, EPlantLine::NothingPlanted, EPlantLine::PlantReady, EPlantLine::PlantPastBest, EPlantLine::Burned, EPlantLine::Soggy, EPlantLine::Thirsty, EPlantLine::Stretching })
	{
		Picked.insert(DaySim::Situation(Line));
		EXPECT_TRUE(Situations.count(DaySim::Situation(Line)) == 1, std::string("the narrator has a version one row for ") + DaySim::Situation(Line));
	}
	for (const EMoneyLine Line : { EMoneyLine::PassedOut, EMoneyLine::RentTomorrowCovered, EMoneyLine::RentTomorrow, EMoneyLine::RentPaid, EMoneyLine::Shorted, EMoneyLine::GoodDay, EMoneyLine::MixedDay, EMoneyLine::FirstDay, EMoneyLine::NoSales })
	{
		Picked.insert(DaySim::Situation(Line));
		EXPECT_TRUE(Situations.count(DaySim::Situation(Line)) == 1, std::string("the narrator has a version one row for ") + DaySim::Situation(Line));
	}
	EXPECT_TRUE(Picked.size() == 17, "every line has a situation of its own");
	EXPECT_TRUE(std::string(DaySim::Situation(EPlantLine::None)).empty() && std::string(DaySim::Situation(EMoneyLine::None)).empty(), "no line, no situation");
	for (const int Day : { 1, 2 })
	{
		EXPECT_TRUE(Rows.count(DaySim::FixedRow(EPlantLine::NothingPlanted, Day)) == 1, std::string("DT_Barks has the row ") + DaySim::FixedRow(EPlantLine::NothingPlanted, Day));
	}
	for (const std::string& Situation : Situations)
	{
		if (Situation.rfind("Summary_", 0) == 0)
		{
			EXPECT_TRUE(Picked.count(Situation) == 1, "version one's row for " + Situation + " is never said: no line picks it");
		}
	}
}
