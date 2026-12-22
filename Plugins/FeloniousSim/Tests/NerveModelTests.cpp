// Automated tests for the player's Nerve and shaky hands. They read the real data tables in
// Data/Nerve, so they also check that the tuned numbers play the way the design wants: a
// close call makes trimming harder for a while, an hour or a night's sleep steadies you,
// weighing never shakes, and nobody can get stuck rattled.
// Run them with: bash Tools/test-sim.sh

#include "CraftData.h"
#include "HallwayData.h"
#include "HeatData.h"
#include "NerveData.h"
#include "SkillData.h"
#include "TestFramework.h"

#include "Crafting/CraftModel.h"
#include "Hallway/HallwayModel.h"
#include "Heat/HeatModel.h"
#include "Nerve/NerveModel.h"
#include "Nerve/NerveModelColumns.h"
#include "Progression/SkillHooks.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <string>
#include <type_traits>
#include <vector>

using namespace NerveSim;

namespace
{
	constexpr const char* Patrol = "Heat.Patrol.Slowed";
	constexpr const char* Knock = "Heat.Knock.Police";

	std::string Root()
	{
		const char* FromEnvironment = std::getenv("SIM_REPO_ROOT");
		return FromEnvironment ? FromEnvironment : ".";
	}

	constexpr FMinute At(int Day, double Hour)
	{
		return (Day - 1) * FMinute{ 1440 } + static_cast<FMinute>(Hour * 60.0);
	}

	// Nerve as demo version 2 has it.
	const FData& Version2()
	{
		static const SimTest::FNerveDataLoad Loaded = SimTest::LoadNerveData(Root() + "/Data", "FullDemo", 2);
		return Loaded.Data;
	}

	// Made-up tables with round numbers, for rules that hold whatever the real ones say.
	FData RoundNumbers()
	{
		FData Data;
		Data.bEnabled = true;
		Data.Rules = { 60.f, 8.f };
		Data.Events = { { "Scare", 10.f, 60.f }, { "Worry", 20.f, 0.f }, { "Calm", -5.f, 0.f } };
		Data.Bands = { { 0.f, 1.f, 40.f }, { 50.f, 0.5f, 20.f } };
		return Data;
	}

	FNerve After(const FData& Data, const char* Event, FMinute Minute)
	{
		FNerve Nerve;
		EXPECT_TRUE(Feel(Nerve, Data, Event, Minute), std::string(Event) + " is felt");
		return Nerve;
	}

	bool Same(const FNerve& A, const FNerve& B)
	{
		return A.Lasting == B.Lasting && A.Jolt == B.Jolt && A.JoltMinute == B.JoltMinute;
	}

	const SimTest::FCraftData& Crafting()
	{
		static const SimTest::FCraftData Loaded = SimTest::LoadCraftData(Root() + "/Data");
		return Loaded;
	}

	// One craft by these hands, by the full demo's rules.
	CraftSim::FCraftResult Work(const char* Recipe, float Value, float Steadiness, float OrderGrams = 0.f)
	{
		CraftSim::FCrafter Crafter;
		Crafter.Steadiness = Steadiness;
		return CraftSim::Craft(Crafting().Recipe(Recipe), Crafting().RulesFor("Demo", "Demo"), Crafter, &Value, 1, OrderGrams);
	}
}

// ---------------------------------------------------------------------------
// The tables

SIM_TEST("the Nerve tables load cleanly, and Nerve arrives with demo version 2: version one has none")
{
	for (const char* Preset : { "VersionOne", "FullDemo" })
	{
		const SimTest::FNerveDataLoad Load = SimTest::LoadNerveData(Root() + "/Data", Preset);
		EXPECT_TRUE(Load.Problems.empty(), Load.Problems.empty() ? "" : Load.Problems.front());
	}
	EXPECT_TRUE(!SimTest::LoadNerveData(Root() + "/Data", "VersionOne").Data.bEnabled, "the VersionOne preset has no Nerve");
	for (int Version = 1; Version <= 6; ++Version)
	{
		const SimTest::FNerveDataLoad Load = SimTest::LoadNerveData(Root() + "/Data", "FullDemo", Version);
		EXPECT_TRUE(Load.Problems.empty(), Load.Problems.empty() ? "" : Load.Problems.front());
		EXPECT_TRUE(Load.Data.bEnabled == (Version >= 2), "demo version " + std::to_string(Version));
	}
}

SIM_TEST("the check on the Nerve tables catches bands with a gap, hands that a scare steadies, and rows that do nothing")
{
	const auto Problems = [](const FData& Data)
	{
		return ValidateData(Data, [](const char*, const char*) {});
	};
	EXPECT_TRUE(Problems(RoundNumbers()) == 0, "good tables pass");
	const auto Refused = [&Problems](const char* Why, auto Break)
	{
		FData Data = RoundNumbers();
		Break(Data);
		EXPECT_GT(Problems(Data), 0, Why);
	};
	Refused("no bands", [](FData& Data) { Data.Bands.clear(); });
	Refused("nothing below 5", [](FData& Data) { Data.Bands[0].MinNerve = 5.f; });
	Refused("bands out of order", [](FData& Data) { Data.Bands[1].MinNerve = 0.f; });
	Refused("calm hands that shake", [](FData& Data) { Data.Bands[0].Steadiness = 0.9f; });
	Refused("steadier when rattled", [](FData& Data) { Data.Bands.push_back({ 80.f, 0.9f, 20.f }); });
	Refused("sleep that never helps", [](FData& Data) { Data.Bands[1].SleepRestore = 0.f; });
	Refused("no events", [](FData& Data) { Data.Events.clear(); });
	Refused("an event that does nothing", [](FData& Data) { Data.Events[1].NerveChange = 0.f; });
	Refused("a calming event that gives a jolt", [](FData& Data) { Data.Events[2].Jolt = 5.f; });
	Refused("a fright that never settles", [](FData& Data) { Data.Rules.SettleMinutes = 0.f; });
}

// ---------------------------------------------------------------------------
// The rules

SIM_TEST("a fright rises at once and fades in a straight line over the settle time, down to the part that lasts")
{
	const FData Data = RoundNumbers();
	const FNerve Nerve = After(Data, "Scare", 1000);
	EXPECT_NEAR(NerveAt(Nerve, Data, 1000), 70.0, 1e-4, "10 that lasts and 60 of jolt");
	EXPECT_NEAR(NerveAt(Nerve, Data, 1030), 40.0, 1e-4, "half the jolt after half the time");
	EXPECT_NEAR(NerveAt(Nerve, Data, 1060), 10.0, 1e-4, "the jolt is gone");
	EXPECT_NEAR(NerveAt(Nerve, Data, 90000), 10.0, 1e-4, "and the rest stays until you sleep, however long");
	EXPECT_NEAR(NerveAt(Nerve, Data, 900), 70.0, 1e-4, "a minute before it happened counts as no time passed");
}

SIM_TEST("a second fright adds to what is left of the first and starts the hour again, and never passes 100")
{
	const FData Data = RoundNumbers();
	FNerve Nerve = After(Data, "Scare", 1000);
	Feel(Nerve, Data, "Scare", 1045);
	EXPECT_NEAR(NerveAt(Nerve, Data, 1045), 95.0, 1e-3, "20 that lasts, 15 left and 60 new");
	EXPECT_NEAR(NerveAt(Nerve, Data, 1075), 57.5, 1e-3, "the hour runs from the second one");
	for (int Scare = 0; Scare < 50; ++Scare)
	{
		Feel(Nerve, Data, "Scare", 1046);
	}
	EXPECT_TRUE(NerveAt(Nerve, Data, 1046) == 100.f && Nerve.Lasting <= 100.f && Nerve.Jolt <= 100.f, "the top is 100");
}

SIM_TEST("something calming takes away from the part that lasts, never below 0, and leaves a fresh fright alone")
{
	const FData Data = RoundNumbers();
	FNerve Nerve = After(Data, "Scare", 1000);
	EXPECT_TRUE(Feel(Nerve, Data, "Calm", 1000), "it helps");
	EXPECT_NEAR(NerveAt(Nerve, Data, 1000), 65.0, 1e-4, "5 less");
	EXPECT_TRUE(Feel(Nerve, Data, "Calm", 1000), "and again");
	EXPECT_TRUE(!Feel(Nerve, Data, "Calm", 1000), "with nothing left to take away, nothing changed, so there's nothing to save");
	EXPECT_NEAR(NerveAt(Nerve, Data, 1000), 60.0, 1e-4, "the jolt has to fade by itself");
}

SIM_TEST("events that aren't in the table change nothing, and a name's capitals don't matter, as in Unreal")
{
	const FData Data = RoundNumbers();
	FNerve Nerve;
	for (const char* Event : { "Heat.Smell.Hallway", "", static_cast<const char*>(nullptr) })
	{
		EXPECT_TRUE(!Feel(Nerve, Data, Event, 10) && Same(Nerve, FNerve{}), "not something that rattles anyone");
	}
	EXPECT_TRUE(Feel(Nerve, Data, "scare", 10), "an FName may come back in other capitals");
}

SIM_TEST("a night's sleep restores by the band you went to bed in, and a short night by its share")
{
	const FData Data = RoundNumbers();
	const auto LeftAfter = [&Data](float Lasting, float Jolt, FMinute Hours)
	{
		FNerve Nerve{ Lasting, Jolt, 0 };
		Sleep(Nerve, Data, 0, Hours * 60);
		return Nerve.Lasting;
	};
	EXPECT_NEAR(LeftAfter(45.f, 0.f, 8), 5.0, 1e-4, "a full night from the calmer band takes 40");
	EXPECT_NEAR(LeftAfter(60.f, 0.f, 8), 40.0, 1e-4, "from the rattled band only 20");
	EXPECT_NEAR(LeftAfter(45.f, 30.f, 8), 25.0, 1e-4, "a fright just before bed makes for a worse night");
	EXPECT_NEAR(LeftAfter(45.f, 0.f, 4), 25.0, 1e-4, "half a night helps half as much");
	EXPECT_NEAR(LeftAfter(45.f, 0.f, 20), 5.0, 1e-4, "sleeping in helps no more than a full night");
	EXPECT_NEAR(LeftAfter(10.f, 0.f, 8), 0.0, 1e-4, "calm is the bottom");
	EXPECT_NEAR(LeftAfter(45.f, 0.f, 0), 45.0, 1e-4, "no sleep, no help");
	EXPECT_NEAR(LeftAfter(45.f, 0.f, -5), 45.0, 1e-4, "a clock that runs backwards does nothing");
}

// ---------------------------------------------------------------------------
// What the real numbers feel like

SIM_TEST("after a patrol car slows, trimming goes worse, and it's back to normal within the hour or after a night's sleep")
{
	const FData& Data = Version2();
	const FMinute Seen = At(5, 16);
	const FNerve Nerve = After(Data, Patrol, Seen);
	const float Value = 0.6f; // six clean cuts in ten
	const float Calm = Work("Trim_Hand", Value, SteadinessAt(FNerve{}, Data, Seen)).Finish;
	const float Rattled = Work("Trim_Hand", Value, SteadinessAt(Nerve, Data, Seen + 5)).Finish;
	EXPECT_LT(Rattled, Calm, "the same cuts make a worse trim");
	EXPECT_GT(Rattled, 0.6f * Calm, "it's a setback, not a ruined harvest");
	EXPECT_TRUE(Work("Trim_Hand", Value, SteadinessAt(Nerve, Data, Seen + 60)).Finish == Calm, "an hour later it's as if nothing happened");
	EXPECT_TRUE(Work("Trim_Hand", 0.95f, SteadinessAt(Nerve, Data, Seen + 5)).Finish == 1.f, "a perfect trim is still perfect");
	FNerve Rested = After(Data, Patrol, At(5, 21.9));
	Sleep(Rested, Data, At(5, 22), At(6, 7));
	EXPECT_TRUE(SteadinessAt(Rested, Data, At(6, 7)) == 1.f && Rested.Lasting == 0.f, "a night's sleep takes all of it");
	std::printf("    six clean cuts in ten: a finish of %.2f calm, %.2f just after a patrol car slows\n", static_cast<double>(Calm),
		static_cast<double>(Rattled));
}

SIM_TEST("one close call is always over within an in-game hour, and a knock shakes you more and longer than a patrol car")
{
	const FData& Data = Version2();
	int ShakyMinutes[2] = {};
	float Worst[2] = { 1.f, 1.f };
	const char* const Events[] = { Patrol, Knock };
	for (int Index = 0; Index < 2; ++Index)
	{
		const FNerve Nerve = After(Data, Events[Index], 500);
		float Before = 0.f;
		for (FMinute Minute = 500; Minute < 620; ++Minute)
		{
			const float Steady = SteadinessAt(Nerve, Data, Minute);
			EXPECT_TRUE(Steady >= Before, "hands only get steadier as it settles");
			EXPECT_TRUE(Minute < 560 || Steady == 1.f, std::string(Events[Index]) + " is over after an hour");
			Before = Steady;
			Worst[Index] = std::min(Worst[Index], Steady);
			ShakyMinutes[Index] += Steady < 1.f ? 1 : 0;
		}
		std::printf("    %s: shaky for %d in-game minutes, %.2f at worst\n", Events[Index], ShakyMinutes[Index], static_cast<double>(Worst[Index]));
	}
	EXPECT_GE(ShakyMinutes[0], 20, "long enough to notice");
	EXPECT_GT(ShakyMinutes[1], ShakyMinutes[0], "a knock lasts longer");
	EXPECT_LT(Worst[1], Worst[0], "and shakes more");
}

SIM_TEST("weighing never shakes: a bag comes out the same however rattled the hands are")
{
	const FData& Data = Version2();
	const FNerve Terrified{ 100.f, 100.f, 0 };
	const float Shaky = SteadinessAt(Terrified, Data, 0);
	EXPECT_LT(Shaky, 1.f, "these hands do shake");
	for (float OnPan = 3.f; OnPan < 4.f; OnPan += 0.01f)
	{
		const CraftSim::FCraftResult Calm = Work("Bag_Zip", OnPan, 1.f, 3.5f);
		const CraftSim::FCraftResult Rattled = Work("Bag_Zip", OnPan, Shaky, 3.5f);
		EXPECT_TRUE(Calm.Finish == Rattled.Finish && Calm.ProcessScore == Rattled.ProcessScore && Calm.XpGained == Rattled.XpGained,
			SimTest::Num(OnPan) + " g on the pan weighs the same");
	}
}

SIM_TEST("a shaky build under the floor can still be done, and hides worse than a calm one")
{
	const FData& Data = Version2();
	const float Shaky = SteadinessAt(After(Data, Knock, 0), Data, 0);
	const auto Build = [](float Steadiness)
	{
		const float Hands[] = { 1.25f, 0.8f };
		CraftSim::FCrafter Crafter;
		Crafter.Steadiness = Steadiness;
		return CraftSim::Craft(Crafting().Recipe("Build_FloorStash"), Crafting().RulesFor("Demo", "Demo"), Crafter, Hands, 2, 0.f);
	};
	EXPECT_GT(Build(Shaky).OutputAmount, 0.f, "it still gets built");
	EXPECT_LT(Build(Shaky).Finish, Build(1.f).Finish, "less neatly");
}

SIM_TEST("the skills hook takes the steadiness, and both shape the same pair of hands")
{
	const SimTest::FSkillDataLoad Skills = SimTest::LoadSkillDataForPreset(Root() + "/Data", "FullDemo");
	const float Shaky = SteadinessAt(After(Version2(), Knock, 0), Version2(), 0);
	EXPECT_TRUE(SkillSim::CrafterFor(SkillSim::FSkills{}, Skills.Data, Shaky).Steadiness == Shaky, "the crafter's hands are the player's");
}

SIM_TEST("the traits in DT_Traits scale what rattles you: Cool head by less, Jumpy by more, and neither touches calming")
{
	std::vector<std::string> Problems;
	const SimTest::FTextRows Traits = SimTest::ReadTextRows(Root() + "/Data/Progression/DT_Traits.csv", Problems);
	const auto GainOf = [&Traits](const char* Trait)
	{
		EXPECT_TRUE(SimTest::FCraftData::Text(Traits, Trait, "Effect") == "NerveGain", std::string(Trait) + " multiplies Nerve gains");
		return SimTest::FCraftData::Number(Traits, Trait, "EffectAmount");
	};
	const FData& Data = Version2();
	const auto Peak = [&Data](float Gain)
	{
		FNerve Nerve;
		Feel(Nerve, Data, Patrol, 0, Gain);
		return NerveAt(Nerve, Data, 0);
	};
	EXPECT_NEAR(Peak(GainOf("CoolHead")), 0.8 * Peak(1.f), 1e-3, "Cool head");
	EXPECT_NEAR(Peak(GainOf("Jumpy")), 1.25 * Peak(1.f), 1e-3, "Jumpy");
	const FData Round = RoundNumbers();
	FNerve Plain{ 20.f, 0.f, 0 };
	FNerve Jumpy = Plain;
	Feel(Plain, Round, "Calm", 0);
	Feel(Jumpy, Round, "Calm", 0, 1.25f);
	EXPECT_TRUE(Same(Plain, Jumpy), "calming works the same for everybody");
}

SIM_TEST("nobody gets stuck: from as rattled as can be, a quiet week always ends calm")
{
	const FData& Data = Version2();
	FNerve Nerve{ 100.f, 100.f, At(1, 21) };
	int Nights = 0;
	while (NerveAt(Nerve, Data, At(Nights + 1, 12)) >= 30.f && Nights < 20)
	{
		++Nights;
		Sleep(Nerve, Data, At(Nights, 22), At(Nights + 1, 7));
	}
	EXPECT_LE(Nights, 7, "nights until hands are steady again");
	std::printf("    from 100, %d quiet nights bring Nerve under 30\n", Nights);
	for (int Night = Nights + 1; Night <= Nights + 7; ++Night)
	{
		Sleep(Nerve, Data, At(Night, 22), At(Night + 1, 7));
	}
	EXPECT_TRUE(Nerve.Lasting == 0.f, "and one more quiet week brings it all the way down");
}

SIM_TEST("a thousand rough weeks keep Nerve from 0 to 100 and hands from steady to the shakiest band")
{
	const FData& Data = Version2();
	const float Shakiest = Data.Bands.empty() ? 0.f : Data.Bands.back().Steadiness;
	CraftSim::FRandom Random = CraftSim::SeededRandom(13);
	float Most = 0.f;
	for (int Week = 0; Week < 1000; ++Week)
	{
		FNerve Nerve;
		for (FMinute Hour = 0; Hour < 7 * 24; ++Hour)
		{
			const FMinute Minute = Hour * 60;
			const float Roll = CraftSim::NextUnit(Random);
			if (Roll < 0.2f)
			{
				Feel(Nerve, Data, Roll < 0.1f ? Patrol : Knock, Minute, 2.f * CraftSim::NextUnit(Random));
			}
			if (Hour % 24 == 23)
			{
				Sleep(Nerve, Data, Minute, Minute + 480);
			}
			const float Now = NerveAt(Nerve, Data, Minute);
			const float Steady = SteadinessAt(Nerve, Data, Minute);
			EXPECT_TRUE(Now >= 0.f && Now <= 100.f && Steady >= Shakiest && Steady <= 1.f, "in range at hour " + std::to_string(Hour));
			Most = std::max(Most, Now);
		}
	}
	EXPECT_GT(Most, 85.f, "these weeks were rough");
}

SIM_TEST("asking every minute or not at all gives the same Nerve, bit for bit")
{
	const FData& Data = Version2();
	const auto Play = [&Data](bool bWatch)
	{
		FNerve Nerve;
		for (FMinute Minute = 0; Minute < At(4, 0); ++Minute)
		{
			if (Minute == At(1, 16) || Minute == At(1, 16.4) || Minute == At(3, 19))
			{
				Feel(Nerve, Data, Minute == At(3, 19) ? Knock : Patrol, Minute, 1.25f);
			}
			if (Minute % 1440 == 22 * 60)
			{
				Sleep(Nerve, Data, Minute, Minute + 9 * 60);
			}
			if (bWatch)
			{
				NerveAt(Nerve, Data, Minute);
				SteadinessAt(Nerve, Data, Minute);
			}
		}
		return Nerve;
	};
	EXPECT_TRUE(Same(Play(true), Play(false)), "looking changes nothing");
}

// ---------------------------------------------------------------------------
// From heat to hands

SIM_TEST("a patrol car sent by heat comes down the street, plays its tag and shakes the hands of whoever is home")
{
	const FData& Data = Version2();
	const SimTest::FHallwayData Hallway = SimTest::LoadHallwayData(Root() + "/Data", "FullDemo");
	std::vector<std::string> Problems;
	const SimTest::FTextRows Visits = SimTest::ReadTextRows(Root() + "/Data/Hallway/DT_HallVisits.csv", Problems);
	for (HeatSim::EResponse Response : { HeatSim::EResponse::PatrolSlowsDown, HeatSim::EResponse::PoliceKnock })
	{
		const std::string Name = HeatSim::ResponseNames[static_cast<int>(Response)];
		const int Cause = HallwaySim::FindName(HallwaySim::CauseNames, HallwaySim::CauseCount, Name.c_str());
		int Felt = 0;
		for (const HallwaySim::FPlannedVisit& Planned : HallwaySim::PlanVisits(Hallway.Setup,
			static_cast<HallwaySim::ECause>(Cause), At(5, 7), HallwaySim::EMood::Friendly, 1))
		{
			const std::string Plays = SimTest::FCraftData::Text(Visits, Hallway.Setup.Visits[static_cast<size_t>(Planned.Visit)].Name, "Plays");
			FNerve Nerve;
			if (Feel(Nerve, Data, Plays.c_str(), Planned.Minute))
			{
				++Felt;
				EXPECT_TRUE(SteadinessAt(FNerve{}, Data, At(5, 7)) == 1.f, "the morning heat decides, nobody knows yet");
				EXPECT_LT(SteadinessAt(Nerve, Data, Planned.Minute), 1.f, Name + " is felt when it happens");
			}
		}
		EXPECT_TRUE(Felt == 1, Name + " rattles the player exactly once");
	}
}

// ---------------------------------------------------------------------------
// Switched off before demo version 2, and broken numbers

SIM_TEST("switched off, nothing is felt and hands are exactly steady, even for a player whose save says otherwise")
{
	FData Tables = Version2();
	Tables.bEnabled = false;
	for (const FData& Data : { FData{}, Tables })
	{
		for (const FNerve& Start : { FNerve{}, FNerve{ 80.f, 90.f, 100 } })
		{
			FNerve Nerve = Start;
			EXPECT_TRUE(NerveAt(Nerve, Data, 100) == 0.f && SteadinessAt(Nerve, Data, 100) == 1.f, "calm");
			EXPECT_TRUE(!Feel(Nerve, Data, Knock, 120), "nothing is felt");
			Sleep(Nerve, Data, 200, 700);
			EXPECT_TRUE(Same(Nerve, Start), "and what's in the save stays as it was");
		}
	}
}

SIM_TEST("broken numbers never give Nerve outside 0 to 100, or hands that don't work")
{
	static_assert(std::is_trivially_copyable_v<FNerve>, "a player's Nerve is plain data, for the save");
	const float Bad[] = { std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::infinity(),
		-std::numeric_limits<float>::infinity(), -5.f, 1e30f };
	const auto Check = [](const FNerve& Nerve, const FData& Data)
	{
		for (FMinute Minute : { std::numeric_limits<FMinute>::min(), FMinute{ 0 }, FMinute{ 90 }, std::numeric_limits<FMinute>::max() })
		{
			const float Now = NerveAt(Nerve, Data, Minute);
			const float Steady = SteadinessAt(Nerve, Data, Minute);
			EXPECT_TRUE(Now >= 0.f && Now <= 100.f, "Nerve is " + SimTest::Num(Now));
			EXPECT_TRUE(Steady > 0.f && Steady <= 1.f, "steadiness is " + SimTest::Num(Steady));
		}
	};
	for (float Value : Bad)
	{
		FData Data = RoundNumbers();
		FNerve Nerve{ Value, Value, std::numeric_limits<FMinute>::min() };
		Check(Nerve, Data);
		Feel(Nerve, Data, "Scare", 60, Value);
		Check(Nerve, Data);
		Sleep(Nerve, Data, std::numeric_limits<FMinute>::min(), std::numeric_limits<FMinute>::max());
		Check(Nerve, Data);

		Data.Rules = { Value, Value };
		Data.Events[0] = { "Scare", Value, Value };
		Data.Bands[1] = { 50.f, Value, Value };
		FNerve Fresh;
		Feel(Fresh, Data, "Scare", 60);
		Check(Fresh, Data);
		Sleep(Fresh, Data, 60, 600);
		Check(Fresh, Data);
		Check(FNerve{ 60.f, 0.f, 0 }, Data);
	}
	FData NoBands = RoundNumbers();
	NoBands.Bands.clear();
	Check(FNerve{ 60.f, 0.f, 0 }, NoBands);
	EXPECT_TRUE(SteadinessAt(FNerve{ 60.f, 0.f, 0 }, NoBands, 0) == 1.f, "without bands, hands are steady");
	FNerve Unsure;
	EXPECT_TRUE(!Feel(Unsure, RoundNumbers(), "Scare", 60, -1.f) && Same(Unsure, FNerve{}), "a broken trait can't make a scare calming");
}
