// Automated tests for what goes wrong with a grow: the closet's air, mold, pests and
// feeding problems, what the player can do about each, and drying in that air.
// Run them with: bash Tools/test-sim.sh
//
// Like the plant tests, most of them compare two runs (a fan against still air)
// rather than checking an exact number, so retuning the tables doesn't break them
// unless the rules themselves stop making sense.

#include "EconomyData.h"
#include "GearData.h"
#include "GrowRoomData.h"
#include "PlantFingerprint.h"
#include "SkillData.h"
#include "TestFramework.h"

#include "Gear/GearModel.h"
#include "Growing/GrowRoom.h"
#include "Growing/PlantModel.h"
#include "Progression/SkillHooks.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <limits>
#include <regex>
#include <sstream>
#include <string>
#include <vector>

using namespace PlantSim;

namespace
{
	std::string RepoRoot()
	{
		const char* FromEnvironment = std::getenv("SIM_REPO_ROOT");
		return FromEnvironment ? FromEnvironment : ".";
	}

	const SimTest::FPlantData& Plants()
	{
		static const SimTest::FPlantData Loaded = SimTest::LoadPlantData(RepoRoot() + "/Data/Growing");
		return Loaded;
	}

	const SimTest::FGrowRoomData& Rooms()
	{
		static const SimTest::FGrowRoomData Loaded = SimTest::LoadGrowRoomData(RepoRoot() + "/Data/Growing");
		return Loaded;
	}

	// The rows the four-to-six-version demo plays by.
	const FRules& DemoRules()
	{
		return Plants().RulesRow("Demo");
	}

	const FRoomRules& DemoRoom()
	{
		static const FRoomRules Played = PlayedRoomRules(Rooms().Room("Demo"), 4);
		return Played;
	}

	// Gear as DT_Equipment has it: the starter lamp, the two upgrades, the clip fan and the exhaust.
	FRoomGear Gear(float LampWatts, bool bLampOn, bool bFan = false, bool bExhaust = false, bool bDoorOpen = false)
	{
		FRoomGear Running;
		Running.LampWatts = LampWatts;
		Running.bLampOn = bLampOn;
		Running.GearWatts = (bFan ? 15.f : 0.f) + (bExhaust ? 28.f : 0.f);
		Running.CoolingWatts = bExhaust ? 150.f : 0.f;
		Running.Airflow = bFan ? 1.f : 0.f;
		Running.bDoorOpen = bDoorOpen;
		return Running;
	}

	// The water a full-size plant and its soil give off in an hour, as a share of a pot.
	float BigPlantWater()
	{
		return (DemoRules().SoilDryingPerGameDay + Plants().Strain("ShortNotice").WaterUsePerGameDay) / HoursPerDay;
	}

	// The air after the same gear has run for a day.
	FRoomAir Settled(const FRoomGear& Running, float PotWaterLost)
	{
		FRoomAir Air = NewRoomAir(DemoRoom());
		for (int Hour = 0; Hour < HoursPerDay; ++Hour)
		{
			AdvanceRoomAir(Air, DemoRoom(), Running, PotWaterLost);
		}
		return Air;
	}

	std::string Say(const FRoomAir& Air)
	{
		char Text[96];
		std::snprintf(Text, sizeof(Text), "%.1f C, %.0f%% humidity, dryness %.2f kPa",
			static_cast<double>(Air.TemperatureC), static_cast<double>(Humidity(Air) * 100.f), static_cast<double>(DrynessKpa(Air)));
		return Text;
	}
}

// ---- Earlier versions ----

SIM_TEST("the plant and its harvest play exactly as they did before a room could have air, mold or pests")
{
	// The plant model at commit a49702f, before any of this existed, gave 0x60F581787DF8FC16. One thing
	// was changed on purpose since: a new plant is allowed one night on its first day, so the day's light
	// it has on record in that night reads higher. These grows run their lamp on a timer, so every plant
	// had such a night, and what follows from it moved with it: how far the plant stretches, and so the
	// numbers after. The same 203 harvests, 37 deaths and 92 burns come out.
	// Jars stay shut in these runs, because opening one was changed on purpose later: see the second number.
	const std::uint64_t Before = 0xFC1FAB472A78C99Cull;
	SimTest::FPlantRunCounts Counts;
	EXPECT_TRUE(SimTest::PlantFingerprint(false, &Counts) == Before, "every number of 240 grows is the same, to the last digit");
	// The same grows with the jars opened now and then, since opening one stopped drying buds faster
	// than the line does. Before that it was 0x9395F87460CD3B2F, and before the first night 0xDCDCD171497EEA0D.
	const std::uint64_t WithJarsOpened = 0xCADA77DE735614DEull;
	EXPECT_TRUE(SimTest::PlantFingerprint(true) == WithJarsOpened, "and with the jars opened, the same as the day that was fixed");
	EXPECT_GT(Counts.Harvests, 150, "most runs reach a harvest, so the fingerprint covers drying and curing");
	EXPECT_GT(Counts.Deaths, 20, "some plants die");
	EXPECT_GT(Counts.Burned, 50, "some burn");
	EXPECT_GT(Counts.Soggy, 50, "some drown");
	EXPECT_GT(Counts.Moldy, 50, "some batches mold");
}

// ---- The tables ----

SIM_TEST("grow room tables: every column is known, filled in and in a sane range")
{
	for (const std::string& Problem : Rooms().Problems)
	{
		EXPECT_TRUE(false, Problem);
	}
	EXPECT_TRUE(Rooms().RoomOrder == Plants().RulesOrder, "DT_GrowRoomRules has the same rows as DT_PlantRules, in the same order");
}

SIM_TEST("the Unreal rows have every column the model reads, the game copies each one, and the signs match one for one")
{
	const auto ReadFile = [](const std::string& Path)
	{
		std::ifstream File(RepoRoot() + "/Plugins/FeloniousSim/Source/FeloniousSim/" + Path);
		std::stringstream Text;
		Text << File.rdbuf();
		return Text.str();
	};
	const std::string Header = ReadFile("Public/Growing/GrowRoomRows.h");
	const std::string Source = ReadFile("Private/Growing/GrowRoomRows.cpp");
	EXPECT_TRUE(!Header.empty() && !Source.empty(), "GrowRoomRows.h and .cpp can be read");

	const auto BodyOf = [](const std::string& Text, const std::string& Start, const std::string& End)
	{
		const size_t At = Text.find(Start);
		return At == std::string::npos ? std::string() : Text.substr(At, Text.find(End, At) - At);
	};
	const auto Floats = [](const std::string& Body)
	{
		const std::regex Any(R"(UPROPERTY\((?:[^()]|\([^()]*\))*\)\s*float\s+\w+)");
		return static_cast<int>(std::distance(std::sregex_iterator(Body.begin(), Body.end(), Any), std::sregex_iterator()));
	};
	const auto CheckRow = [&](const std::string& Struct, const auto& NumberColumns, const std::vector<std::pair<std::string, std::string>>& Others)
	{
		const std::string Body = BodyOf(Header, "struct FELONIOUSSIM_API " + Struct, "};");
		const std::string Copies = BodyOf(Source, Struct + "::ToModel() const", "\n}");
		EXPECT_TRUE(!Body.empty() && !Copies.empty(), Struct + " and its ToModel are there");
		const auto Check = [&](const std::string& Type, const std::string& Column)
		{
			EXPECT_TRUE(std::regex_search(Body, std::regex(Type + R"(\s+)" + Column + R"(\s*=)")), Struct + " has no " + Type + " " + Column);
			EXPECT_TRUE(Copies.find("Out." + Column + " = " + Column + ";") != std::string::npos, Struct + "::ToModel never copies " + Column);
		};
		int Count = 0;
		for (const auto& Column : NumberColumns)
		{
			Check("float", Column.Name);
			++Count;
		}
		for (const auto& [Type, Column] : Others)
		{
			Check(Type, Column);
		}
		EXPECT_TRUE(Floats(Body) == Count, Struct + " has no number the model doesn't read");
	};
	CheckRow("FGrowRoomRulesRow", RoomNumberColumns, { { "int32", RoomVersionColumn }, { "bool", RoomSwitchColumn }, { "int32", RoomSoakedVersionColumn } });
	CheckRow("FGrowProblemRow", ProblemNumberColumns, { { "int32", ProblemVersionColumn }, { "bool", ProblemLivingColumn } });
	CheckRow("FGrowRemedyRow", RemedyNumberColumns, { { "int32", RemedyVersionColumn } });

	// What the plant's Blueprint gets: one number for each sign, by the sign's own name.
	const std::string Signs = BodyOf(Header, "struct FELONIOUSSIM_API FPlantSigns", "};");
	EXPECT_TRUE(Floats(Signs) == SignCount, "FPlantSigns has one number for each sign");
	size_t Last = 0;
	const std::string Words = BodyOf(Header, "enum class EPlantSign : uint8", "};");
	for (int Index = 0; Index < SignCount; ++Index)
	{
		const std::string Name = SignName(static_cast<ESign>(Index));
		EXPECT_TRUE(Signs.find("float " + Name + " = 0.f;") != std::string::npos, "FPlantSigns has " + Name);
		EXPECT_TRUE(Source.find("Out." + Name + " = Signs.Of(PlantSim::ESign::" + Name + ");") != std::string::npos, Name + " reaches it");
		const size_t At = Words.find("\t" + Name + ",");
		EXPECT_TRUE(At != std::string::npos && At > Last, "EPlantSign has " + Name + " in the model's order");
		Last = At;
	}
}

SIM_TEST("grow problems are off before version 4, and moldy harvests before version 3")
{
	for (int Version = 1; Version <= 6; ++Version)
	{
		const std::string When = " in version " + std::to_string(Version);
		const FRoomRules Demo = PlayedRoomRules(Rooms().Room("Demo"), Version);
		EXPECT_TRUE(Demo.bGrowProblems == (Version >= 4), "the Demo row's switch" + When);
		for (const char* Row : { "VersionOne", "Demo", "Standard" })
		{
			const FRoomRules Played = PlayedRoomRules(Rooms().Room(Row), Version);
			EXPECT_TRUE((Played.SoakedHarvestMoldDays > 0.f) == (Version >= 3), std::string(Row) + ": mold from a soaked harvest" + When);
			EXPECT_TRUE((Played.BadBatchSafety > 0.f) == (Version >= 3), std::string(Row) + ": bad batches" + When);
		}
		EXPECT_TRUE(!PlayedRoomRules(Rooms().Room("VersionOne"), Version).bGrowProblems, "version one's row never switches problems on");
		for (const FProblemRule& Problem : PlayedProblems(Rooms().Troubles, Version).Rows)
		{
			EXPECT_TRUE((Problem.Version > 0) == (Version >= 4), "the rows of DT_GrowProblems" + When);
		}
	}
	const FRoomRules Nothing = PlayedRoomRules(FRoomRules{}, 6);
	EXPECT_TRUE(!Nothing.bGrowProblems && Nothing.SoakedHarvestMoldDays == 0.f && Nothing.BadBatchSafety == 0.f, "a row that didn't load switches nothing on");
}

// ---- The air ----

SIM_TEST("an empty closet with nothing running keeps the studio's air")
{
	const FRoomAir Air = Settled(FRoomGear{}, 0.f);
	EXPECT_NEAR(Air.TemperatureC, DemoRoom().OutsideTempC, 0.01, "temperature");
	EXPECT_NEAR(Humidity(Air), DemoRoom().OutsideHumidity, 0.005, "humidity");
	EXPECT_NEAR(Air.Stir, 0.0, 0.0001, "nothing stirs it");
}

SIM_TEST("a lamp heats a shut closet, and a stronger lamp heats it more")
{
	const FRoomAir Off = Settled(Gear(75.f, false), BigPlantWater());
	const FRoomAir Starter = Settled(Gear(75.f, true), BigPlantWater());
	const FRoomAir Strong = Settled(Gear(200.f, true), BigPlantWater());
	std::printf("    lamp off: %s\n    75 W:     %s\n    200 W:    %s\n", Say(Off).c_str(), Say(Starter).c_str(), Say(Strong).c_str());
	EXPECT_GT(Starter.TemperatureC, Off.TemperatureC + 3.f, "the starter lamp warms it");
	EXPECT_LT(Starter.TemperatureC, 30.f, "but doesn't cook it");
	EXPECT_GT(Strong.TemperatureC, 34.f, "the 200 W lamp in a shut closet does");
}

SIM_TEST("an open door or an exhaust fan lets the heat and the damp out")
{
	const FRoomAir Shut = Settled(Gear(200.f, true), BigPlantWater());
	const FRoomAir Door = Settled(Gear(200.f, true, false, false, true), BigPlantWater());
	const FRoomAir Exhaust = Settled(Gear(200.f, true, false, true), BigPlantWater());
	EXPECT_LT(Door.TemperatureC, Shut.TemperatureC - 5.f, "the open door cools it");
	EXPECT_LT(Exhaust.TemperatureC, Shut.TemperatureC - 5.f, "the exhaust cools it");
	EXPECT_LT(Door.VaporKpa, Shut.VaporKpa, "the open door lets damp air out");
	EXPECT_LT(Exhaust.VaporKpa, Shut.VaporKpa, "the exhaust carries damp air out");
	// An exhaust can't cool the closet below the air it pulls in.
	EXPECT_GE(Settled(Gear(0.f, false, false, true), 0.f).TemperatureC, DemoRoom().OutsideTempC - 0.01f, "never colder than the studio");
}

SIM_TEST("when the lamp goes off, the same closet is suddenly much damper")
{
	FRoomAir Air = Settled(Gear(75.f, true), BigPlantWater());
	const float Lit = Humidity(Air);
	for (int Hour = 0; Hour < 3; ++Hour)
	{
		AdvanceRoomAir(Air, DemoRoom(), Gear(75.f, false), BigPlantWater());
	}
	std::printf("    lit %.0f%%, three hours after lights off %.0f%%\n", static_cast<double>(Lit * 100.f), static_cast<double>(Humidity(Air) * 100.f));
	EXPECT_GT(Humidity(Air), Lit + 0.15f, "humidity jumps");
	EXPECT_GT(Humidity(Air), 0.8f, "a full plant in a shut, dark closet makes it really damp");
	EXPECT_LT(Humidity(Settled(Gear(75.f, false, false, true), BigPlantWater())), 0.6f, "an exhaust keeps the night dry");
	EXPECT_LT(Humidity(Settled(Gear(75.f, false, false, false, true), BigPlantWater())), 0.6f, "so does an open door");
}

SIM_TEST("a big plant makes the closet damper than a seedling does")
{
	const float SeedlingWater = DemoRules().SoilDryingPerGameDay / HoursPerDay;
	EXPECT_GT(Humidity(Settled(Gear(75.f, true), BigPlantWater())), Humidity(Settled(Gear(75.f, true), SeedlingWater)) + 0.05f, "humidity");
}

SIM_TEST("only a fan stirs the air, and half a fan stirs it half as well")
{
	EXPECT_NEAR(Settled(Gear(75.f, true), 0.f).Stir, 0.0, 0.0001, "no fan");
	EXPECT_NEAR(Settled(Gear(75.f, true, true), 0.f).Stir, 1.0, 0.0001, "the clip fan stirs a closet");
	FRoomGear Worn = Gear(75.f, true, true);
	Worn.Airflow = 0.5f;
	EXPECT_NEAR(Settled(Worn, 0.f).Stir, 0.5, 0.0001, "a worn fan gives half");
	Worn.Airflow = 3.f;
	EXPECT_NEAR(Settled(Worn, 0.f).Stir, 1.0, 0.0001, "three fans can't stir it more than completely");
}

SIM_TEST("hot, dry air dries soil and buds faster than cool, damp air")
{
	const FRoomAir Dry = Settled(Gear(200.f, true, true, true), BigPlantWater());
	const FRoomAir Damp = Settled(Gear(75.f, false), BigPlantWater());
	EXPECT_GT(SoilDrying(Dry, DemoRoom()), 1.2f, "the pot dries faster than usual");
	EXPECT_LT(SoilDrying(Damp, DemoRoom()), 0.9f, "the pot dries slower than usual");
	EXPECT_LE(SoilDrying(Dry, DemoRoom()), DemoRoom().SoilDryingMost + 0.0001f, "but never faster than the table allows");
	EXPECT_GE(SoilDrying(Damp, DemoRoom()), DemoRoom().SoilDryingLeast - 0.0001f, "or slower");
	EXPECT_GT(BudDryingSpeed(Dry, DemoRoom()), 2.f * BudDryingSpeed(Damp, DemoRoom()), "buds too");

	FRoomAir Stirred = Damp;
	Stirred.Stir = 1.f;
	EXPECT_GT(BudDryingSpeed(Stirred, DemoRoom()), 1.2f * BudDryingSpeed(Damp, DemoRoom()), "moving air dries buds faster than still air");
}

SIM_TEST("the air never swings past where it is heading, whatever is switched on and off")
{
	SimTest::FPlayerDice Dice{ 77 };
	FRoomAir Air = NewRoomAir(DemoRoom());
	float Hottest = Air.TemperatureC;
	for (int Hour = 0; Hour < 24 * 365; ++Hour)
	{
		FRoomGear Running = Gear(static_cast<float>(Dice.Roll(4)) * 100.f, Dice.Roll(2) == 0, Dice.Roll(2) == 0, Dice.Roll(3) == 0, Dice.Roll(5) == 0);
		const float Lost = static_cast<float>(Dice.Roll(20)) * 0.02f;
		const FRoomAir Before = Air;
		AdvanceRoomAir(Air, DemoRoom(), Running, Lost);
		FRoomAir Heading = Air;
		for (int More = 0; More < 48; ++More)
		{
			AdvanceRoomAir(Heading, DemoRoom(), Running, Lost);
		}
		const bool bBetween = Air.TemperatureC >= std::fmin(Before.TemperatureC, Heading.TemperatureC) - 0.01f
			&& Air.TemperatureC <= std::fmax(Before.TemperatureC, Heading.TemperatureC) + 0.01f;
		if (!bBetween || !(Humidity(Air) >= 0.f && Humidity(Air) <= 1.f) || !(DrynessKpa(Air) >= 0.f) || !(Air.VaporKpa >= 0.f))
		{
			EXPECT_TRUE(false, "hour " + std::to_string(Hour) + ": " + Say(Air));
			return;
		}
		Hottest = std::fmax(Hottest, Air.TemperatureC);
	}
	EXPECT_LT(Hottest, 60.f, "even three times the strongest lamp doesn't set the closet on fire");
}

SIM_TEST("gear or water that isn't a real number counts as none")
{
	const float Broken = std::numeric_limits<float>::quiet_NaN();
	const float Endless = std::numeric_limits<float>::infinity();
	for (const float Bad : { Broken, Endless, -Endless, -50.f })
	{
		FRoomGear Running = Gear(Bad, true);
		Running.GearWatts = Bad;
		Running.CoolingWatts = Bad;
		Running.Airflow = Bad;
		FRoomAir Air = NewRoomAir(DemoRoom());
		for (int Hour = 0; Hour < 48; ++Hour)
		{
			AdvanceRoomAir(Air, DemoRoom(), Running, Bad);
		}
		EXPECT_NEAR(Air.TemperatureC, DemoRoom().OutsideTempC, 0.01, "temperature with " + SimTest::Num(Bad));
		EXPECT_NEAR(Humidity(Air), DemoRoom().OutsideHumidity, 0.005, "humidity with " + SimTest::Num(Bad));
		EXPECT_NEAR(Air.Stir, 0.0, 0.0001, "stir with " + SimTest::Num(Bad));
	}
}

// ---- What the room does to a plant ----

namespace
{
	const FStrain& ShortNotice()
	{
		return Plants().Strain("ShortNotice");
	}

	// A plant under full light, watered and fed as it needs, as old as one that grew this many days ten times
	// faster than real. That way it is the same plant however fast the demo's plants are set to grow.
	FPlant GrownPlant(int DaysAtTen, const FSurroundings& Around = FSurroundings{})
	{
		FPlant Plant = NewPlant(DemoRules());
		for (int Hour = 0; Hour < static_cast<int>(DaysAtTen * HoursPerDay * 10.f / DemoRules().BiologySpeed); ++Hour)
		{
			if (Plant.Water < 0.4f)
			{
				Water(Plant, DemoRules(), 0.5f);
			}
			if (Plant.Feed < 0.35f)
			{
				Feed(Plant, 0.3f);
			}
			AdvanceGameHour(Plant, ShortNotice(), DemoRules(), FLight{ Hour % HoursPerDay < 18 ? 1.f : 0.f, 0.f }, Around);
		}
		return Plant;
	}
}

SIM_TEST("surroundings that suit a plant change nothing, and bad ones slow, stress and hurt it")
{
	const FPlant Fine = GrownPlant(4);
	const FPlant Same = GrownPlant(4, FSurroundings{ 1.f, 1.f });
	const FPlant Bothered = GrownPlant(4, FSurroundings{ 0.8f, 1.f });
	const FPlant Suffering = GrownPlant(4, FSurroundings{ 0.2f, 1.f });
	EXPECT_TRUE(Same.Frame == Fine.Frame && Same.BudGrams == Fine.BudGrams && Same.Water == Fine.Water, "the same numbers, to the last digit");
	EXPECT_LT(Bothered.Frame, Fine.Frame, "a bothered plant grows slower");
	EXPECT_NEAR(Bothered.Stress, Fine.Stress, 0.0001, "but isn't stressed yet");
	EXPECT_GT(Suffering.Stress, 0.3f, "a suffering one is");
	EXPECT_LT(Suffering.Health, 0.9f, "and loses health");
	EXPECT_LT(Suffering.Frame, Bothered.Frame, "and grows slower still");
}

SIM_TEST("a seed in the soil isn't bothered by what lives on leaves")
{
	const FRules& Rules = DemoRules();
	FPlant Seed = NewPlant(Rules);
	Seed.Water = 0.6f;
	Seed.RootWetness = 0.6f;
	AdvanceGameHour(Seed, ShortNotice(), Rules, FLight{ 1.f, 0.f }, FSurroundings{ 0.f, 1.f });
	EXPECT_TRUE(Seed.Stage == EStage::Seed, "still a seed");
	EXPECT_NEAR(Seed.Stress, 0.0, 0.0001, "no stress");
	EXPECT_NEAR(Seed.Health, 1.0, 0.0001, "no harm");
}

SIM_TEST("thirsty air empties the pot faster, around a dead plant too")
{
	const FRules& Rules = DemoRules();
	const auto WaterAfterADay = [&Rules](float WaterUse, bool bDead)
	{
		FPlant Plant = GrownPlant(3);
		Plant.Water = 0.9f;
		if (bDead)
		{
			Plant.Stage = EStage::Dead;
		}
		for (int Hour = 0; Hour < HoursPerDay; ++Hour)
		{
			AdvanceGameHour(Plant, ShortNotice(), Rules, FLight{ 1.f, 0.f }, FSurroundings{ 1.f, WaterUse });
		}
		return Plant.Water;
	};
	EXPECT_LT(WaterAfterADay(1.5f, false), WaterAfterADay(1.f, false) - 0.05f, "a living plant");
	EXPECT_LT(WaterAfterADay(1.5f, true), WaterAfterADay(1.f, true) - 0.05f, "a dead one");
	EXPECT_GT(WaterAfterADay(0.6f, false), WaterAfterADay(1.f, false) + 0.05f, "damp air saves water");
}

SIM_TEST("surroundings that aren't real numbers change nothing")
{
	const FPlant Fine = GrownPlant(3);
	for (const float Bad : { std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::infinity(), -std::numeric_limits<float>::infinity() })
	{
		const FPlant Odd = GrownPlant(3, FSurroundings{ Bad, Bad });
		EXPECT_TRUE(Odd.Frame == Fine.Frame && Odd.Water == Fine.Water && Odd.Health == Fine.Health, "with " + SimTest::Num(Bad));
	}
}

// ---- What goes wrong ----

namespace
{
	const FProblemRules& Problems()
	{
		return Rooms().Troubles;
	}

	const FProblemRule& Rule(EProblem Problem)
	{
		return Problems().Rule(Problem);
	}

	const FRemedy& Remedy(const char* Name)
	{
		return Rooms().Remedy(Name);
	}

	constexpr int At(EProblem Problem)
	{
		return static_cast<int>(Problem);
	}

	std::string NamesOf(std::uint32_t Bits)
	{
		std::string Names;
		for (int Index = 0; Index < ProblemCount; ++Index)
		{
			if ((Bits & ProblemBit(static_cast<EProblem>(Index))) != 0)
			{
				Names += (Names.empty() ? "" : ", ") + std::string(ProblemName(static_cast<EProblem>(Index)));
			}
		}
		return Names.empty() ? "none" : Names;
	}

	// How somebody runs their closet. As it is, a careful grower with version 4's cheap gear.
	struct FCloset
	{
		float LampWatts = 75.f;
		float LampLight = 0.35f;
		bool bFan = true;
		bool bExhaust = false;
		bool bDoorOpen = false;      // all day
		bool bDoorOpenAtNight = true; // while the lamp is off
		int ExhaustDiesAtHour = -1;  // the exhaust stops for good at this hour
		const std::vector<float>* FanShare = nullptr; // how much of its job the clip fan does, hour by hour (GearModel.h)
		bool bAirsOnceSeen = false;  // buys a fan and opens the door at night as soon as something shows
		const FCloset* Then = nullptr; // runs the closet like this instead...
		int ActsAfterHours = 0;        // ...from this many hours after the first sign
		int PlantedAtHour = 0;         // hours after the lamp comes on that the seed goes in

		float WaterBelow = 0.35f;
		float WaterShare = 0.4f;
		int WaterEveryHours = 0;     // above 0: waters on a fixed clock instead, wet or not
		float WaterQuality = 0.f;
		bool bFeeds = true;
		float FeedBelow = 0.35f;
		float FeedAmount = 0.25f;

		// Anything else they do, once an hour before the hour runs.
		void (*Does)(int Hour, FGrowRoom& Room, FPlant& Plant, FPlantTroubles& Troubles) = nullptr;
	};

	struct FGrow
	{
		FGrowRoom Room;
		FPlant Plant;
		FPlantTroubles Troubles;
		std::uint32_t Appeared = 0;          // every problem that ever showed
		std::uint32_t Cured = 0;
		int ShownAtHour[ProblemCount];       // -1: never
		float Worst[ProblemCount] = {};
		int Hours = 0;
		int FloweredAtHour = -1;
		bool bDied = false;
		bool bRipe = false;

		bool Showed(EProblem Problem) const
		{
			return (Appeared & ProblemBit(Problem)) != 0;
		}
	};

	FRoomGear GearOf(const FCloset& Closet, bool bLampOn, int Hour, bool bSomethingShowed)
	{
		FCloset Now = Closet;
		if (Closet.ExhaustDiesAtHour >= 0 && Hour >= Closet.ExhaustDiesAtHour)
		{
			Now.bExhaust = false;
		}
		if (Closet.bAirsOnceSeen && bSomethingShowed)
		{
			Now.bFan = true;
			Now.bDoorOpenAtNight = true;
		}
		FRoomGear Running = Gear(Now.LampWatts, bLampOn, Now.bFan, Now.bExhaust, Now.bDoorOpen || (Now.bDoorOpenAtNight && !bLampOn));
		if (Closet.FanShare != nullptr && Hour < static_cast<int>(Closet.FanShare->size()))
		{
			Running.Airflow *= (*Closet.FanShare)[static_cast<size_t>(Hour)];
		}
		return Running;
	}

	// Grows one plant from seed until it is ripe, dead or out of time, in a closet run like this.
	FGrow GrowIn(const FCloset& AtFirst, int MaxDays = 14, const FStrain* Strain = nullptr, const FGrowRoom* Room = nullptr,
		const FRoomRules* RoomRules = nullptr, const FRules* Rules = nullptr)
	{
		const FStrain& Kind = Strain != nullptr ? *Strain : ShortNotice();
		const FRoomRules& Air = RoomRules != nullptr ? *RoomRules : DemoRoom();
		const FRules& Biology = Rules != nullptr ? *Rules : DemoRules();
		FGrow Grow;
		for (int& Hour : Grow.ShownAtHour)
		{
			Hour = -1;
		}
		Grow.Room = Room != nullptr ? *Room : NewGrowRoom(Air, Problems());
		Grow.Plant = NewPlant(Biology);
		Grow.Troubles = NewTroubles(Air);
		int LitHours = 18;
		int FirstSign = -1;
		for (int Hour = 0; Hour < MaxDays * HoursPerDay; ++Hour)
		{
			const bool bActs = AtFirst.Then != nullptr && FirstSign >= 0 && Hour >= FirstSign + AtFirst.ActsAfterHours;
			const FCloset& Closet = bActs ? *AtFirst.Then : AtFirst;
			const int Clock = Hour + AtFirst.PlantedAtHour;
			const bool bWater = Closet.WaterEveryHours > 0 ? Clock % Closet.WaterEveryHours == 0 : Grow.Plant.Water < Closet.WaterBelow;
			if (bWater)
			{
				WaterPot(Grow.Plant, Grow.Troubles, Biology, Air, Closet.WaterShare, Closet.WaterQuality);
			}
			if (Closet.bFeeds && Grow.Plant.Stage != EStage::Seed && Grow.Plant.Feed < Closet.FeedBelow)
			{
				FeedPot(Grow.Plant, Grow.Troubles, Air, Closet.FeedAmount);
			}
			if (Closet.Does != nullptr)
			{
				Closet.Does(Hour, Grow.Room, Grow.Plant, Grow.Troubles);
			}
			if (Kind.FloweringType == EFloweringType::Photoperiod && Grow.Plant.Stage == EStage::Vegetative
				&& Grow.Plant.StageHours >= Kind.VegDays * HoursPerDay)
			{
				LitHours = 12;
			}
			const bool bLampOn = Clock % HoursPerDay < LitHours;
			FRoomPot Pot;
			Pot.Plant = &Grow.Plant;
			Pot.Troubles = &Grow.Troubles;
			Pot.Strain = &Kind;
			Pot.Light = FLight{ bLampOn ? Closet.LampLight : 0.f, 0.f };
			AdvanceGrowRoom(Grow.Room, &Pot, 1, GearOf(Closet, bLampOn, Hour, Grow.Appeared != 0), Biology, Air, Problems());
			Grow.Appeared |= Pot.Appeared;
			if (FirstSign < 0 && Grow.Appeared != 0)
			{
				FirstSign = Hour;
			}
			Grow.Cured |= Pot.Cured;
			++Grow.Hours;
			if (Grow.FloweredAtHour < 0 && Grow.Plant.Stage == EStage::Flowering)
			{
				Grow.FloweredAtHour = Hour;
			}
			for (int Index = 0; Index < ProblemCount; ++Index)
			{
				Grow.Worst[Index] = std::fmax(Grow.Worst[Index], Grow.Troubles.Level[Index]);
				if (Grow.ShownAtHour[Index] < 0 && (Pot.Appeared & ProblemBit(static_cast<EProblem>(Index))) != 0)
				{
					Grow.ShownAtHour[Index] = Hour;
				}
			}
			if (Grow.Plant.Stage == EStage::Dead || Grow.Plant.Stage == EStage::Ripe)
			{
				Grow.bDied = Grow.Plant.Stage == EStage::Dead;
				Grow.bRipe = Grow.Plant.Stage == EStage::Ripe;
				break;
			}
		}
		return Grow;
	}

	std::string Say(const FGrow& Grow)
	{
		char Text[200];
		std::snprintf(Text, sizeof(Text), "%s after %.1f days, %.1f g, health %.2f, stress %.2f, pH %.2f, showed: ",
			Grow.bDied ? "dead" : (Grow.bRipe ? "ripe" : "still growing"), Grow.Hours / 24.0, static_cast<double>(Grow.Plant.BudGrams),
			static_cast<double>(Grow.Plant.Health), static_cast<double>(Grow.Plant.Stress), static_cast<double>(Grow.Troubles.SoilPh));
		return Text + NamesOf(Grow.Appeared);
	}

	// A closet nobody looks after: shut, no fan, watered every morning whether it needs it or not.
	FCloset Careless()
	{
		FCloset Closet;
		Closet.bFan = false;
		Closet.bDoorOpenAtNight = false;
		Closet.WaterEveryHours = 24;
		Closet.WaterShare = 0.6f;
		return Closet;
	}
}

SIM_TEST("every problem and shape sign has a name, and names find them again")
{
	for (int Index = 0; Index < ProblemCount; ++Index)
	{
		EProblem Found = EProblem::None;
		EXPECT_TRUE(FindProblem(ProblemName(static_cast<EProblem>(Index)), Found) && Found == static_cast<EProblem>(Index),
			std::string("problem ") + ProblemName(static_cast<EProblem>(Index)));
	}
	for (int Index = 0; Index < SignCount; ++Index)
	{
		ESign Found = ESign::None;
		EXPECT_TRUE(FindSign(SignName(static_cast<ESign>(Index)), Found) && Found == static_cast<ESign>(Index),
			std::string("sign ") + SignName(static_cast<ESign>(Index)));
	}
	EProblem Problem = EProblem::BudRot;
	ESign Sign = ESign::Flies;
	EXPECT_TRUE(!FindProblem("None", Problem) && !FindProblem("", Problem) && Problem == EProblem::BudRot, "None isn't a problem");
	EXPECT_TRUE(!FindSign("None", Sign) && !FindSign("YellowLeaves", Sign) && Sign == ESign::Flies, "a color isn't a shape");
}

SIM_TEST("every problem is in the table, and each has a shape of its own that nobody needs color to see")
{
	std::string Seen;
	for (int Index = 0; Index < ProblemCount; ++Index)
	{
		const EProblem Problem = static_cast<EProblem>(Index);
		const std::string Name = ProblemName(Problem);
		EXPECT_TRUE(Rule(Problem).Version > 0, Name + " has a row in DT_GrowProblems");
		const std::string Shape = std::string("[") + SignName(Rule(Problem).Shape) + "]";
		EXPECT_TRUE(Rule(Problem).Shape != ESign::None, Name + " changes the plant's shape");
		EXPECT_TRUE(Seen.find(Shape) == std::string::npos, Name + " doesn't look like another problem: " + Shape);
		Seen += Shape;
	}
	EXPECT_TRUE(static_cast<int>(Rooms().TroubleOrder.size()) == ProblemCount, "and there are no other rows");
}

SIM_TEST("before version 4 a room does nothing: the plant plays exactly as it does alone")
{
	const FCloset Closet = Careless();
	const FRoomRules VersionThree = PlayedRoomRules(Rooms().Room("Demo"), 3);
	const FGrow Room = GrowIn(Closet, 14, nullptr, nullptr, &VersionThree);
	EXPECT_TRUE(Room.Appeared == 0, "nothing ever shows");
	FPlant Alone = NewPlant(DemoRules());
	for (int Hour = 0; Hour < Room.Hours; ++Hour)
	{
		if (Hour % Closet.WaterEveryHours == 0)
		{
			Water(Alone, DemoRules(), Closet.WaterShare);
		}
		if (Alone.Stage != EStage::Seed && Alone.Feed < Closet.FeedBelow)
		{
			Feed(Alone, Closet.FeedAmount);
		}
		AdvanceGameHour(Alone, ShortNotice(), DemoRules(), FLight{ Hour % HoursPerDay < 18 ? Closet.LampLight : 0.f, 0.f });
	}
	SimTest::FFingerprint RoomPrint;
	SimTest::FFingerprint AlonePrint;
	SimTest::AddPlant(RoomPrint, Room.Plant);
	SimTest::AddPlant(AlonePrint, Alone);
	EXPECT_TRUE(RoomPrint.Value == AlonePrint.Value, "every number of the plant is the same");
	for (int Index = 0; Index < ProblemCount; ++Index)
	{
		EXPECT_TRUE(Room.Troubles.Level[Index] == 0.f, std::string("no ") + ProblemName(static_cast<EProblem>(Index)));
	}
	EXPECT_TRUE(Room.Troubles.SoilPh == 0.f, "and the soil has no pH");
}

SIM_TEST("a careful grower with a cheap fan sees nothing go wrong, with every strain and at every speed")
{
	for (const char* Preset : { "Demo", "Standard" })
	{
		const FRoomRules Air = PlayedRoomRules(Rooms().Room(Preset), 4);
		for (const std::string& Name : Plants().StrainOrder)
		{
			const FStrain& Strain = Plants().Strain(Name);
			FCloset Closet;
			// A bigger, thirstier plant pulls more tap water through its soil, so it needs the filter pitcher.
			Closet.WaterQuality = Name == "ShortNotice" ? 0.f : 30.f;
			const FGrow Grow = GrowIn(Closet, 45, &Strain, nullptr, &Air, &Plants().RulesRow(Preset));
			const std::string Who = Name + " at the " + Preset + " speed";
			std::printf("    %s: %s\n", Who.c_str(), Say(Grow).c_str());
			EXPECT_TRUE(Grow.bRipe, Who + " gets ripe");
			EXPECT_TRUE(Grow.Appeared == 0, Who + ": nothing shows, not " + NamesOf(Grow.Appeared));
			EXPECT_GT(Grow.Plant.Health, 0.95f, Who + " is healthy to the end");
		}
	}
}

SIM_TEST("a hungry plant drops its lowest leaves, and feeding it cures it")
{
	const FStrain& Big = Plants().Strain("RentParty"); // a big plant under bright light eats the most
	FCloset Closet;
	Closet.LampWatts = 200.f;
	Closet.LampLight = 0.8f;
	Closet.bExhaust = true;
	Closet.bDoorOpen = true;
	Closet.bFeeds = false;
	const FGrow Hungry = GrowIn(Closet, 14, &Big);
	std::printf("    never fed: %s\n", Say(Hungry).c_str());
	EXPECT_TRUE(Hungry.Showed(EProblem::Hungry), "it shows");
	EXPECT_GT(SignsOf(Hungry.Troubles, Problems()).Of(ESign::LowerLeafDrop), 0.2f, "in the lowest leaves");

	FGrow Fed = Hungry;
	Fed.Plant.Stage = EStage::Flowering;
	FeedPot(Fed.Plant, Fed.Troubles, DemoRoom(), 0.3f);
	std::uint32_t Cured = 0;
	for (int Hour = 0; Hour < 4 * HoursPerDay; ++Hour)
	{
		if (Fed.Plant.Feed < 0.35f)
		{
			FeedPot(Fed.Plant, Fed.Troubles, DemoRoom(), 0.25f);
		}
		Fed.Plant.Water = 0.5f;
		FRoomPot Pot{ &Fed.Plant, &Fed.Troubles, &Big, FLight{ 0.35f, 0.f } };
		AdvanceGrowRoom(Fed.Room, &Pot, 1, Gear(75.f, true, true, false, true), DemoRules(), DemoRoom(), Problems());
		Cured |= Pot.Cured;
	}
	EXPECT_TRUE((Cured & ProblemBit(EProblem::Hungry)) != 0, "a few days of food later it's cured");
	EXPECT_NEAR(SignsOf(Fed.Troubles, Problems()).Of(ESign::LowerLeafDrop), 0.0, 0.0001, "and no longer shows");
}

SIM_TEST("too much plant food curls the leaf tips, and flushing the pot with water cures it")
{
	const auto Run = [](bool bFlush)
	{
		FCloset Closet;
		Closet.FeedBelow = 0.9f;
		Closet.FeedAmount = 0.2f;
		FGrow Grow = GrowIn(Closet, 4);
		EXPECT_TRUE(Grow.Showed(EProblem::FeedBurn), "it shows");
		if (bFlush)
		{
			WaterPot(Grow.Plant, Grow.Troubles, DemoRules(), DemoRoom(), 3.f, 0.f);
		}
		std::uint32_t Cured = 0;
		for (int Hour = 0; Hour < 4 * HoursPerDay; ++Hour)
		{
			FRoomPot Pot{ &Grow.Plant, &Grow.Troubles, &ShortNotice(), FLight{ 0.35f, 0.f } };
			AdvanceGrowRoom(Grow.Room, &Pot, 1, Gear(75.f, true, true, false, true), DemoRules(), DemoRoom(), Problems());
			Cured |= Pot.Cured;
		}
		return (Cured & ProblemBit(EProblem::FeedBurn)) != 0;
	};
	EXPECT_TRUE(Run(true), "a flush cures it within days");
	EXPECT_TRUE(!Run(false), "leaving it doesn't");
}

SIM_TEST("tap water slowly turns the soil until the roots can't feed, and good water or a fixer stops it")
{
	FCloset Closet;
	Closet.WaterEveryHours = 18; // a thirsty week of tap water, with no plant food to balance it
	Closet.WaterShare = 0.45f;
	Closet.bFeeds = false;
	const FGrow Tap = GrowIn(Closet);
	Closet.WaterQuality = 100.f;
	const FGrow Good = GrowIn(Closet);
	std::printf("    tap:  %s\n    good: %s\n", Say(Tap).c_str(), Say(Good).c_str());
	EXPECT_GT(Tap.Troubles.SoilPh, DemoRoom().PhHigh, "tap water pushes the soil out of the band");
	EXPECT_TRUE(Tap.Showed(EProblem::PhLockout), "and new leaves twist");
	EXPECT_TRUE(!Good.Showed(EProblem::PhLockout), "the best water never does that");

	FGrow Fixed = Tap;
	UseRemedy(Rooms().Remedy("FixPh"), Fixed.Room, &Fixed.Plant, &Fixed.Troubles, DemoRoom(), Problems());
	EXPECT_LT(Fixed.Troubles.SoilPh, DemoRoom().PhHigh, "the fixer brings the soil back into the band");
	EXPECT_NEAR(PhLockout(Fixed.Troubles.SoilPh, DemoRoom()), 0.0, 0.0001, "so the roots can feed again");
}

SIM_TEST("plant food turns the soil sour, so feeding a plant that can't feed only makes it worse")
{
	FPlant Plant = GrownPlant(3);
	FPlantTroubles Troubles = NewTroubles(DemoRoom());
	const float Before = Troubles.SoilPh;
	for (int Time = 0; Time < 6; ++Time)
	{
		FeedPot(Plant, Troubles, DemoRoom(), 0.3f);
	}
	EXPECT_LT(Troubles.SoilPh, DemoRoom().PhLow, "six feeds in a row turn it sour");
	EXPECT_LT(Troubles.SoilPh, Before, "lower than it started");
	EXPECT_GT(PhLockout(Troubles.SoilPh, DemoRoom()), 0.f, "the roots start to lose the food");
	const float Locked = PhLockout(Troubles.SoilPh, DemoRoom());
	FeedPot(Plant, Troubles, DemoRoom(), 0.3f);
	EXPECT_GT(PhLockout(Troubles.SoilPh, DemoRoom()), Locked, "one more makes it worse");
}

SIM_TEST("a strong lamp in a shut closet folds the leaves, and an exhaust or an open door prevents it")
{
	FCloset Shut;
	Shut.LampWatts = 200.f;
	Shut.LampLight = 0.8f;
	Shut.bDoorOpenAtNight = false;
	const FGrow Hot = GrowIn(Shut);
	FCloset Aired = Shut;
	Aired.bExhaust = true;
	const FGrow Cool = GrowIn(Aired);
	FCloset Open = Shut;
	Open.bDoorOpen = true;
	const FGrow Door = GrowIn(Open);
	std::printf("    shut:    %s\n    exhaust: %s\n    door:    %s\n", Say(Hot).c_str(), Say(Cool).c_str(), Say(Door).c_str());
	EXPECT_TRUE(Hot.Showed(EProblem::HeatStress), "it shows");
	EXPECT_GT(SignsOf(Hot.Troubles, Problems()).Of(ESign::EdgeCurl), 0.3f, "in the leaf edges");
	EXPECT_TRUE(!Cool.Showed(EProblem::HeatStress), "not with an exhaust");
	EXPECT_TRUE(!Door.Showed(EProblem::HeatStress), "not with the door open");
	EXPECT_LT(Hot.Plant.BudGrams, 0.6f * Cool.Plant.BudGrams, "the heat costs most of the harvest");
}

SIM_TEST("spider mites like it hot and dry, and leave webs")
{
	FCloset Hot;
	Hot.LampWatts = 200.f;
	Hot.LampLight = 0.8f;
	Hot.bExhaust = true;
	Hot.bDoorOpenAtNight = false;
	const FGrow Mites = GrowIn(Hot);
	FCloset Cooler = Hot;
	Cooler.bDoorOpen = true;
	const FGrow Fine = GrowIn(Cooler);
	std::printf("    hot and dry: %s\n    door open:   %s\n", Say(Mites).c_str(), Say(Fine).c_str());
	EXPECT_TRUE(Mites.Showed(EProblem::SpiderMites), "they show");
	EXPECT_GT(SignsOf(Mites.Troubles, Problems()).Of(ESign::Webbing), 0.2f, "as webbing");
	EXPECT_TRUE(!Fine.Showed(EProblem::SpiderMites), "not when more air comes through");
	EXPECT_LT(Mites.Plant.BudGrams, Fine.Plant.BudGrams, "they cost some of the harvest");
}

SIM_TEST("soil that never dries brings gnats, then root rot, and watering less keeps both away")
{
	FCloset Soaked;
	Soaked.WaterEveryHours = 12;
	Soaked.WaterShare = 0.6f;
	const FGrow Wet = GrowIn(Soaked);
	std::printf("    soaked: %s\n", Say(Wet).c_str());
	EXPECT_TRUE(Wet.Showed(EProblem::FungusGnats), "gnats show");
	EXPECT_TRUE(Wet.Showed(EProblem::RootRot), "root rot shows");
	EXPECT_LT(Wet.ShownAtHour[At(EProblem::FungusGnats)], Wet.ShownAtHour[At(EProblem::RootRot)], "gnats come first, as a warning");
	EXPECT_GT(SignsOf(Wet.Troubles, Problems()).Of(ESign::WetCollapse), 0.2f, "it hangs limp in wet soil");
	const FGrow Dry = GrowIn(FCloset{});
	EXPECT_TRUE(!Dry.Showed(EProblem::FungusGnats) && !Dry.Showed(EProblem::RootRot), "neither shows when the pot is let dry");
	EXPECT_TRUE(Wet.bDied || Wet.Plant.BudGrams < 0.6f * Dry.Plant.BudGrams, "drowning it costs most of the harvest");
}

SIM_TEST("damp, still air grows powdery mildew, and a fan or an open door at night prevents it")
{
	FCloset Shut;
	Shut.bFan = false;
	Shut.bDoorOpenAtNight = false;
	const FGrow Still = GrowIn(Shut);
	FCloset Fan = Shut;
	Fan.bFan = true;
	const FGrow Moving = GrowIn(Fan);
	FCloset Door = Shut;
	Door.bDoorOpenAtNight = true;
	const FGrow Aired = GrowIn(Door);
	std::printf("    shut and still: %s\n    with a fan:     %s\n    door at night:  %s\n", Say(Still).c_str(), Say(Moving).c_str(), Say(Aired).c_str());
	EXPECT_TRUE(Still.Showed(EProblem::PowderyMildew), "it shows in still air");
	EXPECT_GT(SignsOf(Still.Troubles, Problems()).Of(ESign::PowderPatches), 0.1f, "as raised patches");
	EXPECT_TRUE(!Moving.Showed(EProblem::PowderyMildew), "not with a fan");
	EXPECT_TRUE(!Aired.Showed(EProblem::PowderyMildew), "not with the door open at night");
}

SIM_TEST("bud rot only grows inside buds, in damp, still air, and eats them")
{
	FCloset Shut;
	Shut.bFan = false;
	Shut.bDoorOpenAtNight = false;
	const FGrow Still = GrowIn(Shut);
	EXPECT_TRUE(Still.Showed(EProblem::BudRot), "it shows: " + Say(Still));
	EXPECT_GT(Still.ShownAtHour[At(EProblem::BudRot)], 3 * HoursPerDay, "but not before there are buds to rot");
	EXPECT_GT(SignsOf(Still.Troubles, Problems()).Of(ESign::FuzzyBud), 0.1f, "as fuzz on a sunken bud");

	const FGrow Dry = GrowIn(FCloset{});
	EXPECT_LT(Still.Plant.BudGrams, Dry.Plant.BudGrams, "it costs buds");

	// Buds that are still tiny can't rot, however damp it is.
	FGrowRoom Room = NewGrowRoom(DemoRoom(), Problems());
	FPlant Leafy = GrownPlant(3);
	Leafy.BudGrams = 0.f;
	for (int Hour = 0; Hour < HoursPerDay; ++Hour)
	{
		AdvanceRoomAir(Room.Air, DemoRoom(), Gear(75.f, false), BigPlantWater());
	}
	EXPECT_GT(Humidity(Room.Air), 0.8f, "really damp");
	EXPECT_NEAR(SuitsProblem(EProblem::BudRot, Room, Leafy, ShortNotice(), Problems()), 0.0, 0.0001, "nothing to rot");
	EXPECT_GT(SuitsProblem(EProblem::PowderyMildew, Room, Leafy, ShortNotice(), Problems()), 0.8f, "but mildew loves it");
}

namespace
{
	// In-game hours that are this long for a pest or a mold, however fast the demo sets them to live.
	int PestHours(float Hours, const FRoomRules& Rules = DemoRoom())
	{
		return static_cast<int>(std::lround(Hours / Rules.ProblemSpeed));
	}
}

SIM_TEST("a stressed plant catches problems sooner, and a hardy strain later")
{
	const auto Mildew = [](float Stress, float Hardiness)
	{
		FGrowRoom Room = NewGrowRoom(DemoRoom(), Problems());
		FPlant Plant = GrownPlant(3);
		FPlantTroubles Troubles = NewTroubles(DemoRoom());
		FStrain Strain = ShortNotice();
		Strain.Hardiness = Hardiness;
		for (int Hour = 0; Hour < PestHours(48.f); ++Hour)
		{
			Plant.Stress = Stress;
			Plant.Water = 0.5f;
			FRoomPot Pot{ &Plant, &Troubles, &Strain, FLight{ 0.35f, 0.f } };
			AdvanceGrowRoom(Room, &Pot, 1, Gear(75.f, false), DemoRules(), DemoRoom(), Problems());
		}
		return Troubles.Level[At(EProblem::PowderyMildew)];
	};
	EXPECT_GT(Mildew(0.8f, 70.f), 1.3f * Mildew(0.f, 70.f), "stress helps it along");
	EXPECT_LT(Mildew(0.f, 90.f), 0.8f * Mildew(0.f, 45.f), "a hardy strain holds it off");
}

namespace
{
	// How much of a problem a plant has after this many days in one kind of air that never changes.
	float LevelAfter(EProblem Problem, const FRoomRules& Rules, const FRoomGear& Running, int Hours, FGrowRoom* OutRoom = nullptr)
	{
		FGrowRoom Room = NewGrowRoom(Rules, Problems());
		FPlant Plant = GrownPlant(4);
		FPlantTroubles Troubles = NewTroubles(Rules);
		const FPlant Kept = Plant;
		for (int Hour = 0; Hour < Hours; ++Hour)
		{
			Plant = Kept; // the plant itself stands still, so only the problem moves
			FRoomPot Pot{ &Plant, &Troubles, &ShortNotice(), FLight{ 0.35f, 0.f } };
			AdvanceGrowRoom(Room, &Pot, 1, Running, DemoRules(), Rules, Problems());
		}
		if (OutRoom != nullptr)
		{
			*OutRoom = Room;
		}
		return Troubles.Level[At(Problem)];
	}
}

SIM_TEST("a realism preset can make pests and mold gentler or harsher")
{
	FRoomRules Gentle = DemoRoom();
	Gentle.ProblemPressure = 0.5f * DemoRoom().ProblemPressure;
	FRoomRules Harsh = DemoRoom();
	Harsh.ProblemPressure = 2.f * DemoRoom().ProblemPressure;
	const FRoomGear Damp = Gear(75.f, false);
	for (const EProblem Problem : { EProblem::PowderyMildew, EProblem::BudRot })
	{
		const float Low = LevelAfter(Problem, Gentle, Damp, 24);
		const float Normal = LevelAfter(Problem, DemoRoom(), Damp, 24);
		const float High = LevelAfter(Problem, Harsh, Damp, 24);
		EXPECT_LT(Low, 0.8f * Normal, std::string(ProblemName(Problem)) + " grows slower with less pressure");
		EXPECT_GT(High, 1.2f * Normal, std::string(ProblemName(Problem)) + " grows faster with more");
	}
}

SIM_TEST("slower plants can have slower pests and mold: half the speed takes twice the days")
{
	FRoomRules Slow = DemoRoom();
	Slow.ProblemSpeed = 0.5f * DemoRoom().ProblemSpeed;
	const FRoomGear Damp = Gear(75.f, false);
	FGrowRoom FastRoom;
	FGrowRoom SlowRoom;
	const float Fast = LevelAfter(EProblem::PowderyMildew, DemoRoom(), Damp, 36, &FastRoom);
	const float Late = LevelAfter(EProblem::PowderyMildew, Slow, Damp, 72, &SlowRoom);
	EXPECT_GT(Fast, Rule(EProblem::PowderyMildew).SeenFrom, "a day and a half in damp air is enough to see it");
	EXPECT_NEAR(Late, Fast, 0.1, "three days at half the speed come to the same");
	EXPECT_LT(LevelAfter(EProblem::PowderyMildew, Slow, Damp, 36), 0.5f * Fast, "and in the same time it gets far less far");
	EXPECT_NEAR(SlowRoom.Around[At(EProblem::PowderyMildew)], FastRoom.Around[At(EProblem::PowderyMildew)], 0.02, "around the room as well");

	// Traps last as long as the flies they are for: twice the days at half the speed.
	FGrowRoom Room = NewGrowRoom(Slow, Problems());
	UseRemedy(Remedy("StickyTraps"), Room, nullptr, nullptr, Slow, Problems());
	int Hours = 0;
	while (Room.WorksDays[At(EProblem::FungusGnats)] > 0.f && Hours < 2000)
	{
		AdvanceGrowRoom(Room, nullptr, 0, Gear(75.f, true, true), DemoRules(), Slow, Problems());
		++Hours;
	}
	EXPECT_NEAR(Hours, 2.f * PestHours(Remedy("StickyTraps").WorksDays * HoursPerDay), 2.0, "traps last twice as long");
}

SIM_TEST("a problem is announced once when it shows and once when it's cured, and again if it comes back")
{
	FGrowRoom Room = NewGrowRoom(DemoRoom(), Problems());
	FPlant Plant = GrownPlant(3);
	FPlantTroubles Troubles = NewTroubles(DemoRoom());
	int Shown = 0;
	int Cured = 0;
	const std::uint32_t Heat = ProblemBit(EProblem::HeatStress);
	for (int Day = 0; Day < 8; ++Day)
	{
		const bool bHot = Day % 4 < 2;
		for (int Hour = 0; Hour < HoursPerDay; ++Hour)
		{
			Plant.Water = 0.5f;
			FRoomPot Pot{ &Plant, &Troubles, &ShortNotice(), FLight{ 0.35f, 0.f } };
			AdvanceGrowRoom(Room, &Pot, 1, Gear(200.f, bHot, true, false, !bHot), DemoRules(), DemoRoom(), Problems());
			Shown += (Pot.Appeared & Heat) != 0 ? 1 : 0;
			Cured += (Pot.Cured & Heat) != 0 ? 1 : 0;
			const float Sign = SignsOf(Troubles, Problems()).Of(ESign::EdgeCurl);
			EXPECT_TRUE((Sign > 0.f) == Troubles.bShows[At(EProblem::HeatStress)], "the sign is there exactly as long as the problem shows");
		}
	}
	EXPECT_TRUE(Shown == 2, "two hot spells, shown twice, not " + std::to_string(Shown));
	EXPECT_TRUE(Cured == 2, "and cured twice, not " + std::to_string(Cured));
}

SIM_TEST("nothing about a hidden problem reaches the player, and a loupe finds it early")
{
	FPlantTroubles Troubles = NewTroubles(DemoRoom());
	const EProblem Mites = EProblem::SpiderMites;
	Troubles.Level[At(Mites)] = 0.5f * (Rule(Mites).LoupeFrom + Rule(Mites).SeenFrom);
	EXPECT_NEAR(SignsOf(Troubles, Problems()).Of(ESign::Webbing), 0.0, 0.0001, "nothing to see yet");
	EXPECT_TRUE(!CanFind(Mites, Troubles, Problems(), false), "the bare eye misses it");
	EXPECT_TRUE(CanFind(Mites, Troubles, Problems(), true), "a loupe doesn't");
	Troubles.Level[At(Mites)] = 0.5f * Rule(Mites).LoupeFrom;
	EXPECT_TRUE(!CanFind(Mites, Troubles, Problems(), true), "too few even for a loupe");
	Troubles.Level[At(Mites)] = Rule(Mites).SeenFrom;
	Troubles.bShows[At(Mites)] = true;
	EXPECT_TRUE(CanFind(Mites, Troubles, Problems(), false), "now anyone sees it");
}

SIM_TEST("whatever the room and the player do, every number stays real and between its limits")
{
	SimTest::FPlayerDice Dice{ 4242 };
	const float Odd[] = { 0.f, 0.3f, 5.f, -1.f, std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::infinity() };
	const auto Pick = [&Dice, &Odd]() { return Odd[Dice.Roll(6)]; };
	FGrowRoom Room = NewGrowRoom(DemoRoom(), Problems());
	FPlant Plant = NewPlant(DemoRules());
	FPlantTroubles Troubles = NewTroubles(DemoRoom());
	for (int Hour = 0; Hour < 24 * 400; ++Hour)
	{
		if (Hour % (24 * 12) == 0)
		{
			Plant = NewPlant(DemoRules());
			Troubles = NewTroubles(DemoRoom());
		}
		if (Dice.Roll(12) == 0)
		{
			WaterPot(Plant, Troubles, DemoRules(), DemoRoom(), Pick(), Pick() * 100.f);
		}
		if (Dice.Roll(30) == 0)
		{
			FeedPot(Plant, Troubles, DemoRoom(), Pick());
		}
		if (Dice.Roll(40) == 0)
		{
			auto Remedy = Rooms().Remedies.begin();
			std::advance(Remedy, Dice.Roll(static_cast<int>(Rooms().Remedies.size())));
			UseRemedy(Remedy->second, Room, &Plant, &Troubles, DemoRoom(), Problems());
		}
		if (Dice.Roll(50) == 0)
		{
			BringIn(Room, static_cast<EProblem>(Dice.Roll(ProblemCount + 1)), Pick());
		}
		FRoomGear Running = Gear(static_cast<float>(Dice.Roll(4)) * 100.f, Dice.Roll(2) == 0, Dice.Roll(2) == 0, Dice.Roll(3) == 0, Dice.Roll(5) == 0);
		if (Dice.Roll(20) == 0)
		{
			Running.GearWatts = Pick();
			Running.Airflow = Pick();
		}
		FRoomPot Pot{ &Plant, &Troubles, &ShortNotice(), FLight{ static_cast<float>(Dice.Roll(3)) * 0.4f, 0.f } };
		AdvanceGrowRoom(Room, &Pot, 1, Running, DemoRules(), DemoRoom(), Problems());
		bool bFine = Troubles.SoilPh >= 0.f && Troubles.SoilPh <= 14.f && Troubles.Residue >= 0.f && Troubles.Residue <= 1.f
			&& Plant.BudGrams >= 0.f && std::isfinite(Plant.BudGrams) && Plant.Health >= 0.f && Plant.Health <= 1.f;
		for (int Index = 0; Index < ProblemCount; ++Index)
		{
			bFine = bFine && Troubles.Level[Index] >= 0.f && Troubles.Level[Index] <= 1.f
				&& Room.Around[Index] >= 0.f && Room.Around[Index] <= 1.f && Room.WorksDays[Index] >= 0.f && std::isfinite(Room.WorksDays[Index]);
		}
		if (!bFine)
		{
			EXPECT_TRUE(false, "broken in hour " + std::to_string(Hour));
			return;
		}
	}
}

// ---- What the player can do about it ----

namespace
{
	void Use(const char* Name, FGrowRoom& Room, FPlant& Plant, FPlantTroubles& Troubles)
	{
		UseRemedy(Remedy(Name), Room, &Plant, &Troubles, DemoRoom(), Problems());
	}

	// The best lamp with its fans on and the door shut: hot, dry air that mites like.
	FCloset HotAndDry()
	{
		FCloset Closet;
		Closet.LampWatts = 200.f;
		Closet.LampLight = 0.8f;
		Closet.bExhaust = true;
		Closet.bDoorOpenAtNight = false;
		return Closet;
	}

	// The starter lamp in a shut closet without a fan: damp, still nights that mold likes.
	FCloset ShutAndStill()
	{
		FCloset Closet;
		Closet.bFan = false;
		Closet.bDoorOpenAtNight = false;
		return Closet;
	}

	// They look in every morning and every evening.
	bool LooksIn(int Hour)
	{
		return Hour % 12 == 6;
	}
}

SIM_TEST("each remedy takes away what its row says, and nothing else")
{
	for (const auto& Row : Rooms().Remedies)
	{
		FGrowRoom Room = NewGrowRoom(DemoRoom(), Problems());
		FPlant Plant = GrownPlant(5);
		FPlantTroubles Troubles = NewTroubles(DemoRoom());
		for (float& Level : Troubles.Level)
		{
			Level = 0.5f;
		}
		const float BudsBefore = Plant.BudGrams;
		UseRemedy(Row.second, Room, &Plant, &Troubles, DemoRoom(), Problems());
		const float Shares[ProblemCount] = { 0.f, 0.f, 0.f, 0.f, Row.second.SpiderMites, Row.second.FungusGnats, Row.second.PowderyMildew,
			Row.second.BudRot, Row.second.RootRot };
		for (int Index = 0; Index < ProblemCount; ++Index)
		{
			const std::string What = Row.first + " on " + ProblemName(static_cast<EProblem>(Index));
			const bool bWorksForDays = Row.second.WorksDays > 0.f;
			EXPECT_NEAR(Troubles.Level[Index], bWorksForDays ? 0.5f : 0.5f * (1.f - Shares[Index]), 0.0001, What + ", at once");
			EXPECT_NEAR(Room.TakenPerDay[Index], bWorksForDays ? Shares[Index] : 0.f, 0.0001, What + ", per day");
			EXPECT_TRUE((Room.WorksDays[Index] > 0.f) == (bWorksForDays && Shares[Index] > 0.f), What + ", for days");
		}
		EXPECT_NEAR(Troubles.Residue, Row.second.Residue, 0.0001, Row.first + " leaves this much on the plant");
		EXPECT_TRUE((Plant.BudGrams < BudsBefore) == (Row.second.BudsLost > 0.f), Row.first + " costs buds only if its row says so");
	}
}

SIM_TEST("wiping the leaves from the first webs on saves much of the harvest, and leaves nothing behind")
{
	const FGrow Ignored = GrowIn(HotAndDry());
	FCloset Cooler = HotAndDry();
	Cooler.bDoorOpen = true;
	const FGrow Without = GrowIn(Cooler);
	FCloset Wiped = HotAndDry();
	Wiped.Does = [](int Hour, FGrowRoom& Room, FPlant& Plant, FPlantTroubles& Troubles)
	{
		if (LooksIn(Hour) && Troubles.bShows[At(EProblem::SpiderMites)])
		{
			Use("WipeLeaves", Room, Plant, Troubles);
		}
	};
	const FGrow Cared = GrowIn(Wiped);
	std::printf("    without mites: %s\n    ignored:       %s\n    wiped:         %s\n", Say(Without).c_str(), Say(Ignored).c_str(), Say(Cared).c_str());
	const float MitesTake = Without.Plant.BudGrams - Ignored.Plant.BudGrams;
	EXPECT_GT(MitesTake, 0.2f * Without.Plant.BudGrams, "left alone, they take a good part of the harvest");
	EXPECT_GT(Cared.Plant.BudGrams - Ignored.Plant.BudGrams, 0.4f * MitesTake, "a cloth twice a day wins a lot of it back");
	EXPECT_LT(Cared.Troubles.Level[At(EProblem::SpiderMites)], 0.5f * Ignored.Troubles.Level[At(EProblem::SpiderMites)], "far fewer mites");
	EXPECT_GT(Cared.Troubles.Level[At(EProblem::SpiderMites)], 0.f, "never none: the air still suits them");
	EXPECT_NEAR(Cared.Troubles.Residue, 0.0, 0.0001, "nothing left on the leaves");
}

SIM_TEST("leaf spray beats a cloth, but it has to wear off before the harvest")
{
	const auto MitesAfter = [](const char* Name)
	{
		FGrowRoom Room = NewGrowRoom(DemoRoom(), Problems());
		FPlant Plant = GrownPlant(4);
		FPlantTroubles Troubles = NewTroubles(DemoRoom());
		Troubles.Level[At(EProblem::SpiderMites)] = 0.5f;
		Use(Name, Room, Plant, Troubles);
		return Troubles.Level[At(EProblem::SpiderMites)];
	};
	EXPECT_LT(MitesAfter("LeafSpray"), 0.6f * MitesAfter("WipeLeaves"), "it takes away far more at once");

	// The same plant sprayed this many days before it is cut, and dried and cured the same way.
	const auto SprayedBefore = [](int Days)
	{
		FGrowRoom Room = NewGrowRoom(DemoRoom(), Problems());
		FPlant Plant = GrownPlant(8);
		FPlantTroubles Troubles = NewTroubles(DemoRoom());
		if (Days >= 0)
		{
			Use("LeafSpray", Room, Plant, Troubles);
		}
		for (int Hour = 0; Hour < Days * HoursPerDay; ++Hour)
		{
			Plant.Water = 0.5f;
			Plant.Stage = EStage::Ripe;
			FRoomPot Pot{ &Plant, &Troubles, &ShortNotice(), FLight{ 0.35f, 0.f } };
			AdvanceGrowRoom(Room, &Pot, 1, Gear(75.f, true, true, false, true), DemoRules(), DemoRoom(), Problems());
		}
		FBatch Batch;
		EXPECT_TRUE(HarvestFromRoom(Plant, Troubles, ShortNotice(), DemoRules(), DemoRoom(), Problems(), 0.7f, Batch), "it can be cut");
		Batch.Moisture = DemoRules().DryMoisture;
		Batch.DrySmoothnessScore = DemoRules().DrySmoothness;
		return GradeBatch(Batch, DemoRules());
	};
	const FQuality Never = SprayedBefore(-1);
	const FQuality JustNow = SprayedBefore(0);
	const FQuality LongAgo = SprayedBefore(7);
	EXPECT_LT(JustNow.Safety, Never.Safety - 15.f, "sprayed today, it isn't safe");
	EXPECT_LT(JustNow.Smoothness, Never.Smoothness - 15.f, "and tastes of it");
	EXPECT_GT(LongAgo.Safety, Never.Safety - 3.f, "a week later it's as good as gone");
	EXPECT_GT(LongAgo.Smoothness, Never.Smoothness - 3.f, "and so is the taste");
	EXPECT_NEAR(Never.Safety, 100.0, 0.01, "with no spray there's nothing to wear off");
}

SIM_TEST("sticky traps hold the gnats down for days, and only drier soil gets rid of them")
{
	FCloset Soaked;
	Soaked.WaterEveryHours = 12;
	Soaked.WaterShare = 0.6f;
	const FGrow Ignored = GrowIn(Soaked, 5);
	FCloset Trapped = Soaked;
	Trapped.Does = [](int, FGrowRoom& Room, FPlant& Plant, FPlantTroubles& Troubles)
	{
		if (Troubles.bShows[At(EProblem::FungusGnats)] && Room.WorksDays[At(EProblem::FungusGnats)] <= 0.f)
		{
			Use("StickyTraps", Room, Plant, Troubles);
		}
	};
	const FGrow Caught = GrowIn(Trapped, 5);
	EXPECT_LT(Caught.Troubles.Level[At(EProblem::FungusGnats)], 0.6f * Ignored.Troubles.Level[At(EProblem::FungusGnats)], "fewer flies with traps up");
	EXPECT_GT(Caught.Troubles.Level[At(EProblem::FungusGnats)], Rule(EProblem::FungusGnats).GoneBelow, "but they keep hatching in wet soil");

	// From here on the pot is left to dry, without traps.
	FGrow Dried = Ignored;
	std::uint32_t Cured = 0;
	for (int Hour = 0; Hour < 4 * HoursPerDay; ++Hour)
	{
		if (Dried.Plant.Water < 0.35f)
		{
			WaterPot(Dried.Plant, Dried.Troubles, DemoRules(), DemoRoom(), 0.3f, 0.f);
		}
		FRoomPot Pot{ &Dried.Plant, &Dried.Troubles, &ShortNotice(), FLight{ 0.35f, 0.f } };
		AdvanceGrowRoom(Dried.Room, &Pot, 1, Gear(75.f, true, true, false, true), DemoRules(), DemoRoom(), Problems());
		Cured |= Pot.Cured;
	}
	EXPECT_TRUE((Cured & ProblemBit(EProblem::FungusGnats)) != 0, "dry soil cures it");
}

SIM_TEST("traps run out, and a second one doesn't catch twice as much")
{
	FGrowRoom Room = NewGrowRoom(DemoRoom(), Problems());
	const int Gnats = At(EProblem::FungusGnats);
	UseRemedy(Remedy("StickyTraps"), Room, nullptr, nullptr, DemoRoom(), Problems());
	const float PerDay = Room.TakenPerDay[Gnats];
	const float Days = Room.WorksDays[Gnats];
	EXPECT_GT(PerDay, 0.f, "they need no plant to hang up");
	UseRemedy(Remedy("StickyTraps"), Room, nullptr, nullptr, DemoRoom(), Problems());
	EXPECT_NEAR(Room.TakenPerDay[Gnats], PerDay, 0.0001, "two traps catch as much as one");
	EXPECT_NEAR(Room.WorksDays[Gnats], Days, 0.0001, "and last as long");
	int Hours = 0;
	while (Room.WorksDays[Gnats] > 0.f && Hours < 1000)
	{
		AdvanceGrowRoom(Room, nullptr, 0, Gear(75.f, true, true), DemoRules(), DemoRoom(), Problems());
		++Hours;
	}
	EXPECT_NEAR(Hours, PestHours(Days * HoursPerDay), 1.0, "then they are full");
}

SIM_TEST("helpful bugs clear the mites over days and leave nothing on the buds")
{
	FCloset Helped = HotAndDry();
	Helped.Does = [](int, FGrowRoom& Room, FPlant& Plant, FPlantTroubles& Troubles)
	{
		if (Troubles.bShows[At(EProblem::SpiderMites)] && Room.WorksDays[At(EProblem::SpiderMites)] <= 0.f)
		{
			Use("HelpfulBugs", Room, Plant, Troubles);
		}
	};
	const FGrow Ignored = GrowIn(HotAndDry());
	const FGrow Cared = GrowIn(Helped);
	std::printf("    helpful bugs: %s\n", Say(Cared).c_str());
	EXPECT_TRUE((Cared.Cured & ProblemBit(EProblem::SpiderMites)) != 0, "the mites are gone for a while");
	EXPECT_GT(Cared.Plant.BudGrams, 1.3f * Ignored.Plant.BudGrams, "most of the harvest is saved");
	EXPECT_NEAR(Cared.Troubles.Residue, 0.0, 0.0001, "and nothing is on the buds");
}

SIM_TEST("cutting out bud rot costs buds, and only airing the closet as well saves the batch")
{
	const FStrain& Big = Plants().Strain("RentParty");
	const FGrow Left = GrowIn(ShutAndStill(), 14, &Big);
	FCloset Cutting = ShutAndStill();
	Cutting.Does = [](int Hour, FGrowRoom& Room, FPlant& Plant, FPlantTroubles& Troubles)
	{
		if (LooksIn(Hour) && Troubles.bShows[At(EProblem::BudRot)])
		{
			const float Before = Plant.BudGrams;
			Use("CutOutRot", Room, Plant, Troubles);
			EXPECT_LT(Plant.BudGrams, Before, "some buds go with it");
			EXPECT_GT(Plant.BudGrams, 0.1f * Before, "but not all of them");
		}
	};
	const FGrow Cut = GrowIn(Cutting, 14, &Big);
	FCloset Airing = Cutting;
	Airing.bAirsOnceSeen = true;
	const FGrow Aired = GrowIn(Airing, 14, &Big);
	std::printf("    left alone:    %s\n    cut as seen:   %s\n    aired as well: %s\n", Say(Left).c_str(), Say(Cut).c_str(), Say(Aired).c_str());

	const auto Mold = [&Big](const FGrow& Grow)
	{
		FBatch Batch;
		EXPECT_TRUE(HarvestFromRoom(Grow.Plant, Grow.Troubles, Big, DemoRules(), DemoRoom(), Problems(), 0.7f, Batch), "it can be cut");
		return Batch.MoldDays;
	};
	EXPECT_LT(Mold(Cut), 0.8f * Mold(Left), "cutting it out leaves less mold in the harvest");
	EXPECT_LT(Mold(Aired), 0.2f * Mold(Left), "with the air fixed too there is hardly any");
	EXPECT_GT(Aired.Plant.BudGrams, 2.f * Left.Plant.BudGrams, "and far more to sell");
}

SIM_TEST("a dirty closet hands its problems to the next plant sooner, and cleaning it gives a fresh start")
{
	const FGrow First = GrowIn(ShutAndStill());
	const FGrow Second = GrowIn(ShutAndStill(), 14, nullptr, &First.Room);
	FGrowRoom Cleaned = First.Room;
	UseRemedy(Remedy("CleanCloset"), Cleaned, nullptr, nullptr, DemoRoom(), Problems());
	const FGrow Fresh = GrowIn(ShutAndStill(), 14, nullptr, &Cleaned);
	const int Mildew = At(EProblem::PowderyMildew);
	std::printf("    mildew shows after %d hours, in the dirty closet after %d, in the cleaned one after %d\n",
		First.ShownAtHour[Mildew], Second.ShownAtHour[Mildew], Fresh.ShownAtHour[Mildew]);
	EXPECT_GT(First.Room.Around[Mildew], 3.f * Rule(EProblem::PowderyMildew).AlwaysAround, "the first grow leaves it in the room");
	EXPECT_LT(Second.ShownAtHour[Mildew], First.ShownAtHour[Mildew] - 12, "the next plant gets it at least half a day sooner");
	EXPECT_GT(Fresh.ShownAtHour[Mildew], Second.ShownAtHour[Mildew] + 6, "less so after cleaning");
	EXPECT_LT(Second.Plant.BudGrams, First.Plant.BudGrams, "and it costs more of the harvest");

	// Left alone, it goes away by itself in the end.
	FGrowRoom Aired = First.Room;
	for (int Hour = 0; Hour < 60 * HoursPerDay; ++Hour)
	{
		AdvanceGrowRoom(Aired, nullptr, 0, FRoomGear{}, DemoRules(), DemoRoom(), Problems());
	}
	EXPECT_NEAR(Aired.Around[Mildew], Rule(EProblem::PowderyMildew).AlwaysAround, 0.001, "two empty months later only the usual trace is left");
}

SIM_TEST("a second pot catches what the first one has")
{
	FGrowRoom Room = NewGrowRoom(DemoRoom(), Problems());
	FPlant Sick = GrownPlant(3);
	FPlant Healthy = GrownPlant(3);
	FPlant Alone = GrownPlant(3);
	FPlantTroubles SickTroubles = NewTroubles(DemoRoom());
	FPlantTroubles HealthyTroubles = NewTroubles(DemoRoom());
	FPlantTroubles AloneTroubles = NewTroubles(DemoRoom());
	const int Mites = At(EProblem::SpiderMites);
	SickTroubles.Level[Mites] = 0.6f;
	FGrowRoom Elsewhere = Room;
	for (int Hour = 0; Hour < PestHours(48.f); ++Hour)
	{
		const FRoomGear Running = Gear(200.f, true, true, true);
		FRoomPot Pots[2] = {
			FRoomPot{ &Sick, &SickTroubles, &ShortNotice(), FLight{ 0.8f, 0.f } },
			FRoomPot{ &Healthy, &HealthyTroubles, &ShortNotice(), FLight{ 0.8f, 0.f } } };
		AdvanceGrowRoom(Room, Pots, 2, Running, DemoRules(), DemoRoom(), Problems());
		FRoomPot Pot{ &Alone, &AloneTroubles, &ShortNotice(), FLight{ 0.8f, 0.f } };
		AdvanceGrowRoom(Elsewhere, &Pot, 1, Running, DemoRules(), DemoRoom(), Problems());
	}
	EXPECT_GT(HealthyTroubles.Level[Mites], 2.f * AloneTroubles.Level[Mites], "far more mites than on a plant with no sick neighbor");
}

SIM_TEST("mites carried in on somebody's clothes show up sooner")
{
	const FGrow Clean = GrowIn(HotAndDry());
	FGrowRoom Room = NewGrowRoom(DemoRoom(), Problems());
	BringIn(Room, EProblem::SpiderMites, 0.3f);
	const FGrow Visited = GrowIn(HotAndDry(), 14, nullptr, &Room);
	const int Mites = At(EProblem::SpiderMites);
	EXPECT_LT(Visited.ShownAtHour[Mites], Clean.ShownAtHour[Mites] - 12, "at least half a day sooner");
	FGrowRoom Untouched = NewGrowRoom(DemoRoom(), Problems());
	BringIn(Untouched, EProblem::None, 1.f);
	BringIn(Untouched, EProblem::SpiderMites, std::numeric_limits<float>::quiet_NaN());
	BringIn(Untouched, EProblem::SpiderMites, -1.f);
	EXPECT_NEAR(Untouched.Around[Mites], Rule(EProblem::SpiderMites).AlwaysAround, 0.0001, "nothing, or a number that isn't real, brings nothing in");
}

SIM_TEST("before version 4 remedies, water and food change nothing but the pot")
{
	const FRoomRules VersionThree = PlayedRoomRules(Rooms().Room("Demo"), 3);
	const FProblemRules None = PlayedProblems(Problems(), 3);
	FGrowRoom Room = NewGrowRoom(VersionThree, None);
	const FPlant Before = GrownPlant(5);
	FPlant Plant = Before;
	FPlantTroubles Troubles = NewTroubles(VersionThree);
	for (const auto& Row : Rooms().Remedies)
	{
		UseRemedy(Row.second, Room, &Plant, &Troubles, VersionThree, None);
	}
	EXPECT_TRUE(Plant.BudGrams == Before.BudGrams && Troubles.Residue == 0.f, "remedies do nothing");
	WaterPot(Plant, Troubles, DemoRules(), VersionThree, 0.4f, 0.f);
	FeedPot(Plant, Troubles, VersionThree, 0.2f);
	FPlant Alone = Before;
	Water(Alone, DemoRules(), 0.4f);
	Feed(Alone, 0.2f);
	EXPECT_TRUE(Plant.Water == Alone.Water && Plant.Feed == Alone.Feed, "water and food do what they always did");
	EXPECT_TRUE(Troubles.SoilPh == 0.f, "and the soil has no pH");
	for (int Index = 0; Index < ProblemCount; ++Index)
	{
		EXPECT_TRUE(Room.WorksDays[Index] == 0.f && Room.Around[Index] == 0.f, std::string("nothing in the room: ") + ProblemName(static_cast<EProblem>(Index)));
	}
}

// ---- From the plant to the jar ----

namespace
{
	// A ripe plant whose pot has been this wet for days.
	FPlant RipePlant(float Wetness)
	{
		FPlant Plant = GrownPlant(7);
		Plant.Stage = EStage::Ripe;
		Plant.Water = Wetness;
		Plant.RootWetness = Wetness;
		return Plant;
	}

	FBatch CutFrom(const FPlant& Plant, const FPlantTroubles& Troubles, int DemoVersion = 4)
	{
		FBatch Batch;
		EXPECT_TRUE(HarvestFromRoom(Plant, Troubles, ShortNotice(), DemoRules(), PlayedRoomRules(Rooms().Room("Demo"), DemoVersion),
			PlayedProblems(Problems(), DemoVersion), 0.7f, Batch), "the plant can be cut");
		return Batch;
	}

	std::uint64_t PrintOf(const FBatch& Batch)
	{
		SimTest::FFingerprint Print;
		SimTest::AddBatch(Print, Batch, DemoRules());
		return Print.Value;
	}

	// Hangs a batch in this air until it is dry, or for this many in-game days.
	void Dry(FBatch& Batch, const FRoomAir& Air, int MaxDays = 6)
	{
		for (int Hour = 0; Hour < MaxDays * HoursPerDay && Batch.DryProgress < 1.f; ++Hour)
		{
			AdvanceBatchInRoom(Batch, Air, DemoRules(), DemoRoom(), 1.f);
		}
	}

	// The closet at rest: an empty one, one with a growing plant in it, or one with the exhaust on.
	FRoomAir EmptyCloset()
	{
		return Settled(FRoomGear{}, 0.f);
	}

	FRoomAir ClosetWithAPlant()
	{
		return Settled(Gear(75.f, false), BigPlantWater());
	}
}

SIM_TEST("in versions one and two a harvest is exactly what it was, soaked pot or not, and dries the same")
{
	for (int Version = 1; Version <= 2; ++Version)
	{
		const FRoomRules Air = PlayedRoomRules(Rooms().Room("Demo"), Version);
		for (const float Wetness : { 0.3f, 0.6f, 1.f })
		{
			const FPlant Plant = RipePlant(Wetness);
			FPlantTroubles Troubles = NewTroubles(Air);
			Troubles.Level[At(EProblem::BudRot)] = 1.f; // can't happen yet, and wouldn't matter if it did
			FBatch Room = CutFrom(Plant, Troubles, Version);
			FBatch Alone;
			EXPECT_TRUE(Harvest(Plant, ShortNotice(), DemoRules(), 0.7f, Alone), "the plant alone can be cut");
			EXPECT_TRUE(PrintOf(Room) == PrintOf(Alone), "the same batch in version " + std::to_string(Version));
			for (int Hour = 0; Hour < 5 * HoursPerDay; ++Hour)
			{
				AdvanceBatchInRoom(Room, ClosetWithAPlant(), DemoRules(), Air, 0.8f);
				AdvanceBatchGameHour(Alone, DemoRules(), 0.8f);
			}
			EXPECT_TRUE(PrintOf(Room) == PrintOf(Alone), "and it dries and molds the same");
			EXPECT_TRUE(!IsBadBatch(Room, DemoRules(), Air), "nothing counts as a bad batch yet");
		}
	}
}

SIM_TEST("from version three on, buds cut from a soaked pot carry mold, and from a pot that has dried they don't")
{
	const FPlantTroubles Fine = NewTroubles(DemoRoom());
	for (int Version = 3; Version <= 4; ++Version)
	{
		const std::string When = " in version " + std::to_string(Version);
		EXPECT_NEAR(CutFrom(RipePlant(0.4f), Fine, Version).MoldDays, 0.0, 0.0001, "a dry pot" + When);
		EXPECT_NEAR(CutFrom(RipePlant(DemoRules().WaterComfortMax), Fine, Version).MoldDays, 0.0, 0.0001, "a pot that is just right" + When);
		const FBatch Soaked = CutFrom(RipePlant(1.f), Fine, Version);
		EXPECT_GT(Soaked.MoldDays, CutFrom(RipePlant(0.9f), Fine, Version).MoldDays, "the wetter, the worse" + When);
		EXPECT_TRUE(IsBadBatch(Soaked, DemoRules(), PlayedRoomRules(Rooms().Room("Demo"), Version)), "a soaked pot gives a batch anyone can see is bad" + When);
	}
	// Version one's rules too: the demo's first two versions grow with them, and version three may.
	const FRoomRules VersionOneRow = PlayedRoomRules(Rooms().Room("VersionOne"), 3);
	const FRules& VersionOne = Plants().RulesRow("VersionOne");
	FBatch Batch;
	EXPECT_TRUE(HarvestFromRoom(RipePlant(1.f), FPlantTroubles{}, ShortNotice(), VersionOne, VersionOneRow, PlayedProblems(Problems(), 3), 0.7f, Batch), "it can be cut");
	EXPECT_TRUE(IsBadBatch(Batch, VersionOne, VersionOneRow), "with version one's row as well");
}

SIM_TEST("mold on the plant comes along into the batch, and mites leave it looking and smelling worse")
{
	const FPlant Plant = RipePlant(0.5f);
	const FBatch Clean = CutFrom(Plant, NewTroubles(DemoRoom()));
	for (const EProblem Problem : { EProblem::BudRot, EProblem::PowderyMildew, EProblem::SpiderMites })
	{
		FPlantTroubles Troubles = NewTroubles(DemoRoom());
		float LastMold = Clean.MoldDays;
		float LastCare = Clean.Care;
		for (const float Level : { 0.3f, 0.6f, 0.9f })
		{
			Troubles.Level[At(Problem)] = Level;
			const FBatch Batch = CutFrom(Plant, Troubles);
			const std::string What = std::string(ProblemName(Problem)) + " at " + SimTest::Num(Level);
			if (Rule(Problem).HarvestMoldDays > 0.f)
			{
				EXPECT_GT(Batch.MoldDays, LastMold, What + " puts more mold in the batch");
			}
			EXPECT_LT(Batch.Care, LastCare, What + " makes it look and smell worse");
			LastMold = Batch.MoldDays;
			LastCare = Batch.Care;
		}
	}
	FPlantTroubles Faint = NewTroubles(DemoRoom());
	Faint.Level[At(EProblem::BudRot)] = 0.9f * Rule(EProblem::BudRot).GoneBelow;
	EXPECT_NEAR(CutFrom(Plant, Faint).MoldDays, 0.0, 0.0001, "a trace too faint to matter is trimmed away");
}

SIM_TEST("buds hung next to a growing plant dry too slowly and mold, and an empty closet dries them well")
{
	const FBatch Fresh = CutFrom(RipePlant(0.5f), NewTroubles(DemoRoom()));
	FBatch Empty = Fresh;
	FBatch Shared = Fresh;
	FBatch Windy = Fresh;
	Dry(Empty, EmptyCloset());
	Dry(Shared, ClosetWithAPlant());
	Dry(Windy, Settled(Gear(200.f, true, true), 0.f));
	std::printf("    dry after: empty closet %.1f days, beside a plant %.1f, in a hot dry wind %.1f\n",
		static_cast<double>(Empty.DaysToDry), static_cast<double>(Shared.DaysToDry), static_cast<double>(Windy.DaysToDry));
	EXPECT_GT(Empty.DaysToDry, DemoRules().HarshDryDays, "not too fast");
	EXPECT_LT(Empty.DaysToDry, DemoRules().MoldDryDays, "not too slow");
	EXPECT_NEAR(Empty.MoldDays, 0.0, 0.0001, "no mold");
	EXPECT_GT(Shared.MoldDays, 1.f, "in damp air it molds before it is dry");
	EXPECT_TRUE(Windy.DaysToDry > 0.f && Windy.DaysToDry < DemoRules().HarshDryDays, "heat and wind dry it too fast");
	EXPECT_LT(GradeBatch(Windy, DemoRules()).Smoothness, GradeBatch(Empty, DemoRules()).Smoothness, "which makes it harsh");
}

SIM_TEST("mold that is already in a batch spreads while it is damp, and stops once it is dry")
{
	const FBatch Clean = CutFrom(RipePlant(0.5f), NewTroubles(DemoRoom()));
	FBatch Moldy = Clean;
	Moldy.MoldDays = 1.f;
	FBatch Quick = Moldy;
	FBatch Slow = Moldy;
	Dry(Quick, EmptyCloset());
	FRoomAir Damper = EmptyCloset();
	Damper.VaporKpa *= 1.4f;
	Dry(Slow, Damper);
	EXPECT_TRUE(Quick.DaysToDry > 0.f && Slow.DaysToDry > Quick.DaysToDry && Slow.DaysToDry < DemoRules().MoldDryDays, "both dry in time");
	EXPECT_GT(Quick.MoldDays, 1.f, "the mold spreads while they hang");
	EXPECT_GT(Slow.MoldDays, Quick.MoldDays, "and more the longer they stay damp");
	const float WhenDry = Quick.MoldDays;
	for (int Hour = 0; Hour < HoursPerDay; ++Hour)
	{
		AdvanceBatchInRoom(Quick, EmptyCloset(), DemoRules(), DemoRoom(), 1.f);
	}
	EXPECT_NEAR(Quick.MoldDays, WhenDry, 0.0001, "dry buds don't get moldier");
	FBatch Spotless = Clean;
	Dry(Spotless, EmptyCloset());
	EXPECT_NEAR(Spotless.MoldDays, 0.0, 0.0001, "and a clean batch stays clean");
}

SIM_TEST("picking a moldy batch over throws some away and makes the rest fit to sell")
{
	FBatch Batch = CutFrom(RipePlant(1.f), NewTroubles(DemoRoom()));
	Dry(Batch, EmptyCloset());
	EXPECT_TRUE(IsBadBatch(Batch, DemoRules(), DemoRoom()), "it starts out bad");
	const float Before = WeightGrams(Batch);
	const float Thrown = PickOver(Batch, DemoRoom());
	std::printf("    %.1f g with safety below %.0f: %.1f g thrown away, the rest has safety %.0f\n", static_cast<double>(Before),
		static_cast<double>(DemoRoom().BadBatchSafety), static_cast<double>(Thrown), static_cast<double>(GradeBatch(Batch, DemoRules()).Safety));
	EXPECT_GT(Thrown, 0.2f * Before, "a good part goes in the trash");
	EXPECT_LT(Thrown, 0.95f * Before, "but not all of it");
	EXPECT_NEAR(WeightGrams(Batch), Before - Thrown, 0.01, "the rest is still there");
	EXPECT_TRUE(!IsBadBatch(Batch, DemoRules(), DemoRoom()), "and nobody would call it bad now");
	EXPECT_GT(Batch.MoldDays, 0.f, "though nobody finds every spot");

	FBatch Clean = CutFrom(RipePlant(0.5f), NewTroubles(DemoRoom()));
	EXPECT_NEAR(PickOver(Clean, DemoRoom()), 0.0, 0.0001, "a clean batch loses nothing");
}

SIM_TEST("a jar closed a little too damp smells of it before it molds, and opening it in time saves the batch")
{
	// Taken off the line a little too soon, so the jar's air is just damp enough for mold.
	const auto AlmostDry = [](FBatch& Batch)
	{
		Batch.Moisture = DemoRules().DryMoisture + (DemoRules().JarMoldActivity + 0.02f - DemoRules().JarActivityAtDry) / DemoRules().JarActivityPerMoisture;
		Batch.DryProgress = (DemoRules().WetMoisture - Batch.Moisture) / (DemoRules().WetMoisture - DemoRules().DryMoisture);
	};
	const auto JarFor = [&AlmostDry](bool bOpened)
	{
		FBatch Batch = CutFrom(RipePlant(0.5f), NewTroubles(DemoRoom()));
		AlmostDry(Batch);
		Batch.DrySmoothnessScore = DemoRules().DrySmoothness;
		MoveToJar(Batch, DemoRules());
		EXPECT_TRUE(JarSmellsDamp(Batch, DemoRules(), DemoRoom()), "it smells damp from the start");
		EXPECT_TRUE(!IsBadBatch(Batch, DemoRules(), DemoRoom()), "but there's no mold to see");
		for (int Hour = 0; Hour < 2 * HoursPerDay; ++Hour)
		{
			if (bOpened && Hour % 4 == 0)
			{
				Burp(Batch, DemoRules());
			}
			AdvanceBatchInRoom(Batch, EmptyCloset(), DemoRules(), DemoRoom(), 1.f);
		}
		return Batch;
	};
	{
		// Smelling damp is the warning, and there has to be time to come and open the jar.
		FBatch Batch = CutFrom(RipePlant(0.5f), NewTroubles(DemoRoom()));
		AlmostDry(Batch);
		MoveToJar(Batch, DemoRules());
		int Hours = 0;
		while (!IsBadBatch(Batch, DemoRules(), DemoRoom()) && Hours < 10 * HoursPerDay)
		{
			AdvanceBatchInRoom(Batch, EmptyCloset(), DemoRules(), DemoRoom(), 1.f);
			++Hours;
		}
		std::printf("    a jar closed too damp goes bad after %d hours\n", Hours);
		EXPECT_GE(Hours, 10, "a whole night's sleep, and a little more, before it goes bad");
		EXPECT_LT(Hours, 3 * HoursPerDay, "but it does go bad");
	}
	const FBatch Opened = JarFor(true);
	EXPECT_TRUE(!JarSmellsDamp(Opened, DemoRules(), DemoRoom()), "opened a few times, the smell is gone");
	EXPECT_TRUE(!IsBadBatch(Opened, DemoRules(), DemoRoom()), "and the batch is fine");
	const FBatch Forgotten = JarFor(false);
	EXPECT_TRUE(IsBadBatch(Forgotten, DemoRules(), DemoRoom()), "forgotten, it goes bad");
	EXPECT_TRUE(!JarSmellsDamp(Forgotten, DemoRules(), DemoRoom()), "and it's past smelling damp");

	FBatch JustRight = Opened;
	JustRight.Moisture = DemoRules().DryMoisture;
	EXPECT_TRUE(!JarSmellsDamp(JustRight, DemoRules(), DemoRoom()), "a jar closed at the right time never smells damp");
	FBatch Hanging = CutFrom(RipePlant(0.5f), NewTroubles(DemoRoom()));
	EXPECT_TRUE(!JarSmellsDamp(Hanging, DemoRules(), DemoRoom()), "buds on the line are damp, but aren't in a jar");
}

SIM_TEST("a plant that can't be cut gives no batch, whatever is wrong with it")
{
	FBatch Batch;
	Batch.DryGrams = 5.f;
	FPlant Young = GrownPlant(2);
	EXPECT_TRUE(!HarvestFromRoom(Young, NewTroubles(DemoRoom()), ShortNotice(), DemoRules(), DemoRoom(), Problems(), 0.7f, Batch), "too young");
	Young = RipePlant(0.5f);
	EXPECT_TRUE(!HarvestFromRoom(Young, NewTroubles(DemoRoom()), ShortNotice(), DemoRules(), DemoRoom(), Problems(), std::numeric_limits<float>::quiet_NaN(), Batch), "a trim score that isn't a number");
	EXPECT_NEAR(Batch.DryGrams, 5.0, 0.0001, "and the old batch isn't touched");
	EXPECT_TRUE(!IsBadBatch(FBatch{}, DemoRules(), DemoRoom()), "no batch at all isn't a bad one");
}

// ---- The whole grow ----

namespace
{
	// Cuts a finished grow and dries it in the same closet, run the same way but with the lamp off.
	FBatch CutAndDry(const FGrow& Grow, const FCloset& Closet, const FStrain& Strain)
	{
		FBatch Batch;
		EXPECT_TRUE(HarvestFromRoom(Grow.Plant, Grow.Troubles, Strain, DemoRules(), DemoRoom(), Problems(), 0.7f, Batch), "the plant can be cut");
		FGrowRoom Room = Grow.Room;
		for (int Hour = 0; Hour < 6 * HoursPerDay && Batch.DryProgress < 1.f; ++Hour)
		{
			AdvanceGrowRoom(Room, nullptr, 0, GearOf(Closet, false, Grow.Hours + Hour, false), DemoRules(), DemoRoom(), Problems());
			AdvanceBatchInRoom(Batch, Room.Air, DemoRules(), DemoRoom(), 1.f);
		}
		EXPECT_GE(Batch.DryProgress, 1.f, "it gets dry");
		return Batch;
	}
}

SIM_TEST("a careless grow ends in a batch nobody should sell, and a careful one in a good one")
{
	for (const char* Name : { "ShortNotice", "RentParty" })
	{
		const FStrain& Strain = Plants().Strain(Name);
		const FBatch Bad = CutAndDry(GrowIn(Careless(), 14, &Strain), Careless(), Strain);
		const FBatch Good = CutAndDry(GrowIn(FCloset{}, 14, &Strain), FCloset{}, Strain);
		const FQuality BadCard = GradeBatch(Bad, DemoRules());
		const FQuality GoodCard = GradeBatch(Good, DemoRules());
		std::printf("    %s: careless %.1f g, safety %.0f, overall %.0f; careful %.1f g, safety %.0f, overall %.0f\n", Name,
			static_cast<double>(BadCard.WeightGrams), static_cast<double>(BadCard.Safety), static_cast<double>(BadCard.Overall),
			static_cast<double>(GoodCard.WeightGrams), static_cast<double>(GoodCard.Safety), static_cast<double>(GoodCard.Overall));
		EXPECT_TRUE(IsBadBatch(Bad, DemoRules(), DemoRoom()), std::string(Name) + ": anyone can see the careless batch is bad");
		EXPECT_TRUE(!IsBadBatch(Good, DemoRules(), DemoRoom()), std::string(Name) + ": the careful one is fine");
		EXPECT_GT(GoodCard.Safety, 95.f, std::string(Name) + ": and safe");
		EXPECT_GT(GoodCard.Overall, BadCard.Overall + 8.f, std::string(Name) + ": and better in every way");
		EXPECT_LT(BadCard.WeightGrams, 0.85f * GoodCard.WeightGrams, std::string(Name) + ": and there's more of it");
	}
}

SIM_TEST("a careful second grow in the same closet sells for clearly more than the careless first")
{
	static const SimTest::FEconomyData Shop = SimTest::LoadEconomyData(RepoRoot() + "/Data", "VersionOne", 4);
	for (const std::string& Problem : Shop.Problems)
	{
		EXPECT_TRUE(false, Problem);
	}
	const int Eighth = Shop.PackageIndex("Eighth");
	EXPECT_GE(Eighth, 0, "DT_PackageSizes has an eighth");
	if (Eighth < 0)
	{
		return;
	}
	const EconomySim::FPackageSize& Size = Shop.Setup.PackageSizes[static_cast<size_t>(Eighth)];

	// What a batch brings in, sold in eighths at the going rate for its grade.
	const auto Dollars = [&Size](const FQuality& Card)
	{
		const float PerGram = static_cast<float>(Size.StreetPrice) / 100.f / Size.Grams;
		return Card.WeightGrams * PerGram * Shop.Setup.GradeMultiplier[static_cast<int>(Card.Grade)];
	};
	for (const char* Name : { "ShortNotice", "RentParty" })
	{
		const FStrain& Strain = Plants().Strain(Name);
		const FGrow First = GrowIn(Careless(), 14, &Strain);
		FBatch FirstBatch = CutAndDry(First, Careless(), Strain);
		const float AsItIs = Dollars(GradeBatch(FirstBatch, DemoRules()));
		PickOver(FirstBatch, DemoRoom());
		const float PickedOver = Dollars(GradeBatch(FirstBatch, DemoRules()));

		// The second grow starts in the closet the first one left behind.
		const FGrow Second = GrowIn(FCloset{}, 14, &Strain, &First.Room);
		const float Careful = Dollars(GradeBatch(CutAndDry(Second, FCloset{}, Strain), DemoRules()));
		std::printf("    %s: careless first $%.0f as it is (and it makes people sick), $%.0f picked over; careful second $%.0f\n", Name,
			static_cast<double>(AsItIs), static_cast<double>(PickedOver), static_cast<double>(Careful));
		EXPECT_GT(Careful, 1.5f * AsItIs, std::string(Name) + ": care is worth more than selling a bad batch and hoping");
		EXPECT_GT(Careful, 1.5f * PickedOver, std::string(Name) + ": and more than saving what's left of it");
		// The starter strain forgives. Rent Party's fat buds rot right through in a closet like that.
		EXPECT_TRUE(PickedOver > 0.f || &Strain != &ShortNotice(), "a bad first grow of the starter strain still leaves something to sell");
	}
}

SIM_TEST("the data check (Tools/check-data.py) knows the same problems and signs as the grow room")
{
	std::ifstream File(RepoRoot() + "/Tools/check-data.py");
	std::stringstream Text;
	Text << File.rdbuf();
	const std::string Script = Text.str();
	const auto ListIn = [&Script](const std::string& Name)
	{
		const size_t Start = Script.find("\n" + Name + " = [");
		const size_t End = Script.find(']', Start);
		std::vector<std::string> Words;
		if (Start == std::string::npos || End == std::string::npos)
		{
			return Words;
		}
		const std::string List = Script.substr(Start, End - Start);
		const std::regex Quoted("\"(\\w+)\"");
		for (auto It = std::sregex_iterator(List.begin(), List.end(), Quoted); It != std::sregex_iterator(); ++It)
		{
			Words.push_back((*It)[1]);
		}
		return Words;
	};
	std::vector<std::string> InModel;
	for (int Index = 0; Index < ProblemCount; ++Index)
	{
		InModel.push_back(ProblemName(static_cast<EProblem>(Index)));
	}
	EXPECT_TRUE(ListIn("GROW_PROBLEMS") == InModel, "GROW_PROBLEMS in check-data.py matches EProblem in GrowProblems.h");
	InModel.clear();
	for (int Index = 0; Index < SignCount; ++Index)
	{
		InModel.push_back(SignName(static_cast<ESign>(Index)));
	}
	EXPECT_TRUE(ListIn("GROW_SIGNS") == InModel, "GROW_SIGNS in check-data.py matches ESign in GrowProblems.h");
}

SIM_TEST("a player who looks in twice a day has time, whatever hour they plant: acting half a day after the first sign saves most of the harvest")
{
	struct FCase
	{
		const char* What;
		const char* Strain;
		FCloset Wrong;
		FCloset Right;
	};
	FCloset Air = ShutAndStill();
	Air.bFan = true;
	Air.bDoorOpenAtNight = true;
	FCloset Cooler = HotAndDry();
	Cooler.bDoorOpen = true;
	FCloset Bugs = HotAndDry();
	Bugs.Does = [](int, FGrowRoom& Room, FPlant& Plant, FPlantTroubles& Troubles)
	{
		if (Room.WorksDays[At(EProblem::SpiderMites)] <= 0.f)
		{
			Use("HelpfulBugs", Room, Plant, Troubles);
		}
	};
	FCloset NoExhaust = HotAndDry();
	NoExhaust.bExhaust = false;
	FCloset Soaked;
	Soaked.WaterEveryHours = 12;
	Soaked.WaterShare = 0.6f;
	const FCase Cases[] = {
		{ "careless, then looked after", "ShortNotice", Careless(), FCloset{} },
		{ "careless, then looked after", "RentParty", Careless(), FCloset{} },
		{ "shut and still, then aired", "ShortNotice", ShutAndStill(), Air },
		{ "shut and still, then aired", "RentParty", ShutAndStill(), Air },
		{ "hot and dry, then the door open", "ShortNotice", HotAndDry(), Cooler },
		{ "hot and dry, then helpful bugs", "ShortNotice", HotAndDry(), Bugs },
		{ "hot and dry, then helpful bugs", "RentParty", HotAndDry(), Bugs },
		{ "no exhaust, then the door open", "ShortNotice", NoExhaust, Cooler },
		{ "no exhaust, then the door open", "RentParty", NoExhaust, Cooler },
		{ "soaked, then left to dry", "ShortNotice", Soaked, FCloset{} },
		{ "soaked, then left to dry", "RentParty", Soaked, FCloset{} },
	};
	for (const FCase& Case : Cases)
	{
		const FStrain& Strain = Plants().Strain(Case.Strain);
		const std::string Who = std::string(Case.Strain) + ", " + Case.What;
		int LeastWarning = 14 * HoursPerDay;
		float LeastSaved = 1.f;
		float WorstMold = 0.f;
		bool bAllFit = true;
		for (int PlantedAt = 0; PlantedAt < HoursPerDay; ++PlantedAt)
		{
			FCloset Right = Case.Right;
			FCloset Wrong = Case.Wrong;
			Right.PlantedAtHour = PlantedAt;
			Wrong.PlantedAtHour = PlantedAt;
			const FGrow Clean = GrowIn(Right, 14, &Strain);
			const FGrow Ignored = GrowIn(Wrong, 14, &Strain);
			Wrong.Then = &Right;
			Wrong.ActsAfterHours = 12;
			const FGrow Acted = GrowIn(Wrong, 14, &Strain);
			int First = Ignored.Hours;
			for (int Shown : Ignored.ShownAtHour)
			{
				First = Shown >= 0 ? std::min(First, Shown) : First;
			}
			FBatch Saved;
			HarvestFromRoom(Acted.Plant, Acted.Troubles, Strain, DemoRules(), DemoRoom(), Problems(), 0.7f, Saved);
			LeastWarning = std::min(LeastWarning, Ignored.Hours - First);
			LeastSaved = std::fmin(LeastSaved, Acted.Plant.BudGrams / Clean.Plant.BudGrams);
			WorstMold = std::fmax(WorstMold, Saved.MoldDays);
			bAllFit = bAllFit && !IsBadBatch(Saved, DemoRules(), DemoRoom());
		}
		std::printf("    %s: first sign at least %d hours before harvest, acting saves at least %.0f%% (mold %.1f at worst)\n", Who.c_str(), LeastWarning,
			static_cast<double>(100.f * LeastSaved), static_cast<double>(WorstMold));
		EXPECT_GE(LeastWarning, 16, Who + ": the first sign comes long enough before the harvest to look in and act");
		EXPECT_GT(LeastSaved, 0.65f, Who + ": most of the harvest is saved");
		EXPECT_TRUE(bAllFit, Who + ": and it's fit to sell");
	}
}

namespace
{
	// Careful grows of one kind, side by side under one lamp, watered with filtered water. Dry grams of all of them.
	float GramsUnder(float LampWatts, float LampLight, int PlantCount, const FStrain& Strain, bool bDoorOpenByDay, bool bUsesBugs, std::uint32_t& OutAppeared)
	{
		FGrowRoom Room = NewGrowRoom(DemoRoom(), Problems());
		FPlant Plants2[2] = { NewPlant(DemoRules()), NewPlant(DemoRules()) };
		FPlantTroubles Troubles2[2] = { NewTroubles(DemoRoom()), NewTroubles(DemoRoom()) };
		OutAppeared = 0;
		int LitHours = 18;
		int FirstSign = -1;
		for (int Hour = 0; Hour < 14 * HoursPerDay && Plants2[0].Stage != EStage::Ripe && Plants2[0].Stage != EStage::Dead; ++Hour)
		{
			if (Strain.FloweringType == EFloweringType::Photoperiod && Plants2[0].Stage == EStage::Vegetative && Plants2[0].StageHours >= Strain.VegDays * HoursPerDay)
			{
				LitHours = 12;
			}
			const bool bLampOn = Hour % HoursPerDay < LitHours;
			FRoomPot Pots[2];
			for (int Index = 0; Index < PlantCount; ++Index)
			{
				FPlant& Plant = Plants2[Index];
				if (Plant.Water < 0.35f)
				{
					WaterPot(Plant, Troubles2[Index], DemoRules(), DemoRoom(), 0.4f, 30.f);
				}
				if (Plant.Stage != EStage::Seed && Plant.Feed < 0.35f)
				{
					FeedPot(Plant, Troubles2[Index], DemoRoom(), 0.25f);
				}
				if (bUsesBugs && FirstSign >= 0 && Hour >= FirstSign + 12 && Room.WorksDays[At(EProblem::SpiderMites)] <= 0.f)
				{
					Use("HelpfulBugs", Room, Plant, Troubles2[Index]);
				}
				Pots[Index].Plant = &Plant;
				Pots[Index].Troubles = &Troubles2[Index];
				Pots[Index].Strain = &Strain;
				Pots[Index].Light = FLight{ bLampOn ? LampLight : 0.f, 0.f };
			}
			AdvanceGrowRoom(Room, Pots, PlantCount, Gear(LampWatts, bLampOn, true, true, bDoorOpenByDay || !bLampOn), DemoRules(), DemoRoom(), Problems());
			for (int Index = 0; Index < PlantCount; ++Index)
			{
				OutAppeared |= Pots[Index].Appeared;
			}
			FirstSign = FirstSign < 0 && OutAppeared != 0 ? Hour : FirstSign;
		}
		float Grams = 0.f;
		for (int Index = 0; Index < PlantCount; ++Index)
		{
			Grams += Plants2[Index].BudGrams;
		}
		return Grams;
	}
}

SIM_TEST("the biggest lamp pays over the two plants it's sold for, and pays best for a player who deals with the mites it brings")
{
	for (const char* Name : { "ShortNotice", "QuietNeighbor", "RentParty", "Bagseed" })
	{
		const FStrain& Strain = Plants().Strain(Name);
		std::uint32_t Middle = 0;
		std::uint32_t Big = 0;
		std::uint32_t Aired = 0;
		std::uint32_t Bugged = 0;
		const float OneUnderMiddle = GramsUnder(100.f, 0.65f, 1, Strain, false, false, Middle);
		const float Ignored = GramsUnder(200.f, 0.8f, 2, Strain, false, false, Big);
		const float Bugs = GramsUnder(200.f, 0.8f, 2, Strain, false, true, Bugged);
		const float Open = GramsUnder(200.f, 0.8f, 2, Strain, true, false, Aired);
		std::printf("    %s: SP-100 over one %.1f g; SP-200 over two %.1f g with mites ignored, %.1f g with helpful bugs, %.1f g with the door open by day\n", Name,
			static_cast<double>(OneUnderMiddle), static_cast<double>(Ignored), static_cast<double>(Bugs), static_cast<double>(Open));
		EXPECT_TRUE(Middle == 0, std::string(Name) + ": the middle lamp brings a careful player nothing");
		EXPECT_TRUE(Big == ProblemBit(EProblem::SpiderMites), std::string(Name) + ": the big one runs hot and dry enough for mites, and only mites");
		EXPECT_TRUE(Aired == 0, std::string(Name) + ": an open door keeps them away");
		EXPECT_GT(Ignored, 1.3f * OneUnderMiddle, std::string(Name) + ": it still pays if nobody deals with them");
		if (Strain.Hardiness < 70.f)
		{
			EXPECT_GT(Bugs, 1.1f * Ignored, std::string(Name) + ": and more if somebody does");
		}
		else
		{
			// Mites are slow to get anywhere on a hardy strain: the first sign comes too near the
			// harvest for bugs to win anything back. Only keeping them away is worth more.
			EXPECT_TRUE(Bugs >= Ignored && Open > 1.05f * Ignored, std::string(Name) + ": keeping them away pays, and bugs cost it nothing");
		}
		EXPECT_GT(Open, 1.9f * OneUnderMiddle, std::string(Name) + ": and twice as much if they never come");
	}
}

SIM_TEST("plant food pays under a bigger lamp, and nobody needs it under the starter lamp")
{
	const FStrain& Strain = Plants().Strain("RentParty");
	FCloset Fed;
	Fed.WaterQuality = 30.f;
	FCloset Unfed = Fed;
	Unfed.bFeeds = false;
	EXPECT_TRUE(!GrowIn(Unfed, 14, &Strain).Showed(EProblem::Hungry), "the soil's own food lasts under the starter lamp");
	for (FCloset* Closet : { &Fed, &Unfed })
	{
		Closet->LampWatts = 100.f;
		Closet->LampLight = 0.65f;
	}
	const FGrow With = GrowIn(Fed, 14, &Strain);
	const FGrow Without = GrowIn(Unfed, 14, &Strain);
	std::printf("    Rent Party under the SP-100: %.1f g fed, %.1f g unfed\n", static_cast<double>(With.Plant.BudGrams), static_cast<double>(Without.Plant.BudGrams));
	EXPECT_TRUE(Without.Showed(EProblem::Hungry) && !With.Showed(EProblem::Hungry), "only the unfed one goes hungry");
	EXPECT_GT(With.Plant.BudGrams, 1.1f * Without.Plant.BudGrams, "and it costs a good bit of the harvest");
}

SIM_TEST("a skilled grower's warning reads the closet's air: in a hot, dry one the pot is dry sooner")
{
	const FStrain& Strain = Plants().Strain("RentParty");
	SkillSim::FPerks Perks;
	Perks.ThirstWarningHours = 48.f;
	for (const FCloset& Closet : { FCloset{}, HotAndDry() })
	{
		// Three days in, just after a good watering, with the lamp on.
		FGrow Grow = GrowIn(Closet, 3, &Strain);
		FRoomPot Pot;
		Pot.Plant = &Grow.Plant;
		Pot.Troubles = &Grow.Troubles;
		Pot.Strain = &Strain;
		const FRoomGear Running = GearOf(Closet, true, 0, false);
		SkillSim::FLampSetup Lamp;
		Lamp.Lamp.LightOutput = Closet.LampLight;
		Lamp.Lamp.BestDistanceCm = 45.f;
		Lamp.Lamp.BurnDistanceCm = 30.f;
		Lamp.HeightAboveSoilCm = HeightCm(Grow.Plant, Strain, DemoRules()) + 45.f;
		Lamp.bOn = true;
		Pot.Light = FLight{ Closet.LampLight, 0.f };
		for (int Hour = 0; Hour < 4; ++Hour)
		{
			AdvanceGrowRoom(Grow.Room, &Pot, 1, Running, DemoRules(), DemoRoom(), Problems());
		}
		Grow.Plant.Water = 0.8f;
		const float WaterNow = Grow.Plant.Water;
		const int Told = SkillSim::LookAheadInRoom(Perks, Grow.Room, &Pot, 1, 0, Running, Lamp, DemoRules(), DemoRoom(), Problems()).HoursToThirst;
		EXPECT_TRUE(Grow.Plant.Water == WaterNow && Pot.Plant == &Grow.Plant, "looking changes nothing");
		const int Blind = SkillSim::LookAhead(Perks, Grow.Plant, Strain, DemoRules(), Lamp).HoursToThirst;
		int Truth = 0;
		while (Truth < 48 && Grow.Plant.Water >= DemoRules().WaterComfortMin)
		{
			AdvanceGrowRoom(Grow.Room, &Pot, 1, Running, DemoRules(), DemoRoom(), Problems());
			++Truth;
		}
		std::printf("    %s: told %d hours, really %d, without the air %d\n", Closet.bExhaust ? "hot and dry" : "careful", Told, Truth, Blind);
		EXPECT_TRUE(Told == Truth, "the warning is right to the hour");
		EXPECT_TRUE(!Closet.bExhaust || Blind > Truth + 2, "and it wouldn't be in a hot closet without the air");
	}
}

SIM_TEST("curing a plant of a pest is practice, once, and catching one isn't")
{
	const auto SkillContent = []()
	{
		SkillSim::FContent Content;
		Content.Release = SkillSim::ERelease::Later;
		return Content;
	};
	static const SimTest::FSkillDataLoad Data = SimTest::LoadSkillData(RepoRoot() + "/Data", "Standard", SkillContent());
	SkillSim::FSkills Skills;
	SkillSim::FPractices Out;
	const FPlant Plant = GrownPlant(3);
	FPlantTroubles Clean = NewTroubles(DemoRoom());
	FPlantTroubles Mites = Clean;
	Mites.Level[At(EProblem::SpiderMites)] = 0.4f;
	EXPECT_TRUE(!SkillSim::IsInTrouble(Plant, DemoRules(), Mites), "mites nobody can see yet aren't trouble the player knows of");
	Mites.bShows[At(EProblem::SpiderMites)] = true;
	EXPECT_TRUE(SkillSim::IsInTrouble(Plant, DemoRules(), Mites) && !SkillSim::IsInTrouble(Plant, DemoRules(), Clean), "mites that show are");
	SkillSim::PracticePlantHour(Skills, Data.Data, Plant, Plant, 0, DemoRules(), 600, Out, Clean, Mites);
	EXPECT_TRUE(Out.empty(), "catching them teaches nothing");
	SkillSim::PracticePlantHour(Skills, Data.Data, Plant, Plant, 0, DemoRules(), 660, Out, Mites, Clean);
	EXPECT_TRUE(Out.size() == 1, "getting rid of them does");
	SkillSim::PracticePlantHour(Skills, Data.Data, Plant, Plant, 0, DemoRules(), 720, Out, Clean, Clean);
	EXPECT_TRUE(Out.size() == 1, "once");
}

SIM_TEST("an exhaust that dies in flower costs part of the harvest, not all of it")
{
	for (const char* Name : { "ShortNotice", "RentParty" })
	{
		const FStrain& Strain = Plants().Strain(Name);
		FCloset Running = HotAndDry();
		const FGrow Before = GrowIn(Running, 14, &Strain);
		Running.ExhaustDiesAtHour = Before.FloweredAtHour + 12;
		const FGrow After = GrowIn(Running, 14, &Strain);
		Running.ExhaustDiesAtHour = Before.Hours - 12;
		const FGrow Late = GrowIn(Running, 14, &Strain);
		std::printf("    %s: exhaust runs: %.1f g, dies in early flower: %.1f g, dies half a day before harvest: %.1f g\n", Name,
			static_cast<double>(Before.Plant.BudGrams), static_cast<double>(After.Plant.BudGrams), static_cast<double>(Late.Plant.BudGrams));
		EXPECT_TRUE(After.Showed(EProblem::HeatStress), "the leaves fold, so the player can see it");
		EXPECT_LT(After.Plant.BudGrams, 0.8f * Before.Plant.BudGrams, "it costs a good part if nobody notices");
		EXPECT_GT(After.Plant.BudGrams, 0.1f * Before.Plant.BudGrams, "but something is left to cut");
		EXPECT_GT(Late.Plant.BudGrams, After.Plant.BudGrams, "the later it dies, the less it costs");
	}
}

SIM_TEST("in version five a dead clip fan brings mold into a shut closet, and repairing it in time keeps most of it out")
{
	static const SimTest::FGearData Gears = SimTest::LoadGearData(RepoRoot() + "/Data");
	for (const std::string& Problem : Gears.Problems)
	{
		EXPECT_TRUE(false, Problem);
	}

	// A fan that has already run eight days, so it quits early in this grow. Repaired on RepairDay, or never.
	const auto GrowWithFan = [](int DemoVersion, int RepairDay)
	{
		const GearSim::FWear Wear = Gears.In("Fan_Clip", DemoVersion);
		GearSim::FGear Fan;
		GearSim::Run(Fan, Wear, 8.f * HoursPerDay);
		std::vector<float> Share;
		for (int Hour = 0; Hour < 14 * HoursPerDay; ++Hour)
		{
			if (Hour == RepairDay * HoursPerDay)
			{
				CraftSim::FCraftResult Work;
				Work.Finish = 1.f;
				EXPECT_TRUE(GearSim::HasFailed(Fan, Wear), "it had quit by the day it's repaired");
				EXPECT_TRUE(GearSim::Repair(Fan, Wear, Work), "and it can be repaired");
			}
			Share.push_back(GearSim::EffectShare(Fan, Wear));
			GearSim::Run(Fan, Wear, 1.f);
		}
		FCloset Shut;
		Shut.bDoorOpenAtNight = false;
		Shut.FanShare = &Share;
		return GrowIn(Shut);
	};
	const auto Mold = [](const FGrow& Grow) { return Grow.Worst[At(EProblem::PowderyMildew)] + Grow.Worst[At(EProblem::BudRot)]; };

	const FGrow Before = GrowWithFan(4, -1);
	const FGrow Dead = GrowWithFan(5, -1);
	const FGrow Fixed = GrowWithFan(5, 2);
	std::printf("    version 4: %s, mold %.2f\n    dead:      %s, mold %.2f\n    repaired:  %s, mold %.2f\n", Say(Before).c_str(), static_cast<double>(Mold(Before)),
		Say(Dead).c_str(), static_cast<double>(Mold(Dead)), Say(Fixed).c_str(), static_cast<double>(Mold(Fixed)));
	EXPECT_TRUE(!Before.Showed(EProblem::PowderyMildew) && !Before.Showed(EProblem::BudRot), "in version 4 no fan ever quits, so no mold");
	EXPECT_TRUE(Dead.Showed(EProblem::PowderyMildew) || Dead.Showed(EProblem::BudRot), "a dead one lets it in");
	EXPECT_LT(Mold(Fixed), 0.5f * Mold(Dead), "a repair stops more than half of it");
	EXPECT_LT(Dead.Plant.BudGrams, Fixed.Plant.BudGrams, "and saves buds");
}

SIM_TEST("a hundred in-game days of a full tent and a closet run in a blink")
{
	const auto Start = std::chrono::steady_clock::now();
	float Sum = 0.f;
	for (int Spaces = 0; Spaces < 3; ++Spaces)
	{
		FGrowRoom Room = NewGrowRoom(DemoRoom(), Problems());
		FPlant Plants4[4];
		FPlantTroubles Troubles4[4];
		for (int Hour = 0; Hour < 100 * HoursPerDay; ++Hour)
		{
			FRoomPot Pots[4];
			for (int Index = 0; Index < 4; ++Index)
			{
				if (Hour % (10 * HoursPerDay) == 0)
				{
					Plants4[Index] = NewPlant(DemoRules());
					Troubles4[Index] = NewTroubles(DemoRoom());
				}
				if (Plants4[Index].Water < 0.35f)
				{
					WaterPot(Plants4[Index], Troubles4[Index], DemoRules(), DemoRoom(), 0.4f, 0.f);
				}
				Pots[Index] = FRoomPot{ &Plants4[Index], &Troubles4[Index], &ShortNotice(), FLight{ Hour % HoursPerDay < 18 ? 0.8f : 0.f, 0.f } };
			}
			AdvanceGrowRoom(Room, Pots, 4, Gear(200.f, Hour % HoursPerDay < 18, true, true), DemoRules(), DemoRoom(), Problems());
			Sum += Room.Air.TemperatureC;
		}
	}
	const double Seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - Start).count();
	std::printf("    three rooms with four pots each: %.3f s for 100 days\n", Seconds);
	EXPECT_GT(Sum, 0.f, "the rooms really ran");
	EXPECT_SECONDS(Seconds, 1.0, "three rooms, four pots each, 100 days");
}
