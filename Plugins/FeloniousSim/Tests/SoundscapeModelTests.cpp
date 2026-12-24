// Automated tests for what plays when. Most of them walk the real tables through a day, so
// they also check that the tuned rows keep the promises of docs/audio/README.md: you can tell
// the time with your eyes shut, quiet means something, and heat is heard only in signs.
// Run them with: bash Tools/test-sim.sh

#include "SoundData.h"
#include "TestFramework.h"

#include "Audio/SoundscapeModel.h"

#include <algorithm>
#include <cstdlib>
#include <string>
#include <vector>

using namespace AudioSim;

namespace
{
	std::string DataFolder()
	{
		const char* FromEnvironment = std::getenv("SIM_REPO_ROOT");
		return std::string(FromEnvironment ? FromEnvironment : ".") + "/Data";
	}

	const SimTest::FSoundDataLoad& Load(int Version)
	{
		static SimTest::FSoundDataLoad Loaded[7];
		if (Loaded[Version].Setup.Sounds.empty())
		{
			Loaded[Version] = SimTest::LoadSoundData(DataFolder(), "FullDemo", Version);
		}
		return Loaded[Version];
	}

	// One PC listening, stepped a second at a time as the game will.
	struct FListener
	{
		FSoundscape Sound;
		FMoment Moment;
		double Now = 0.0;
		std::vector<FLoopState> Loops;
		std::vector<FPlay> Plays;

		explicit FListener(int Version, float Hour = 12.f, std::uint32_t Seed = 1)
			: Sound(Load(Version).Setup, Seed)
		{
			Moment.Hour = Hour;
			Step();
		}

		void Step()
		{
			Plays.clear();
			Sound.Step(Moment, Now, Loops, Plays);
			Now += 1.0;
		}

		void Happened(const char* Event)
		{
			Plays.clear();
			Sound.Happened(Event, Moment, Now, Plays);
		}

		void Began(const char* Event)
		{
			Plays.clear();
			Sound.Began(Event, Moment, Now, Plays);
		}

		const std::string& Name(int Index) const { return Sound.Setup().Sounds[static_cast<size_t>(Index)].Name; }

		// A row's volume as the last Step left it: 0 when silent or not a loop of this version.
		float Volume(const char* Row) const
		{
			for (const FLoopState& Loop : Loops)
			{
				if (Name(Loop.Sound) == Row)
				{
					return Loop.Volume;
				}
			}
			return 0.f;
		}

		float Fade(const char* Row) const
		{
			for (const FLoopState& Loop : Loops)
			{
				if (Name(Loop.Sound) == Row)
				{
					return Loop.FadeSeconds;
				}
			}
			return -1.f;
		}

		bool Played(const char* Row) const
		{
			return std::any_of(Plays.begin(), Plays.end(), [this, Row](const FPlay& Play) { return Name(Play.Sound) == Row; });
		}

		// Steps for some seconds and gives back the names of everything that played once.
		std::vector<std::string> Listen(int Seconds)
		{
			std::vector<std::string> Heard;
			for (int Second = 0; Second < Seconds; ++Second)
			{
				Step();
				for (const FPlay& Play : Plays)
				{
					Heard.push_back(Name(Play.Sound));
				}
			}
			return Heard;
		}

		std::vector<std::string> RunningLoops() const
		{
			std::vector<std::string> Running;
			for (const FLoopState& Loop : Loops)
			{
				if (Loop.Volume > 0.f)
				{
					Running.push_back(Name(Loop.Sound));
				}
			}
			std::sort(Running.begin(), Running.end());
			return Running;
		}
	};

	long CountOf(const std::vector<std::string>& Heard, const char* Row)
	{
		return std::count(Heard.begin(), Heard.end(), std::string(Row));
	}

	std::string Joined(const std::vector<std::string>& Names)
	{
		std::string All;
		for (const std::string& Name : Names)
		{
			All += Name + " ";
		}
		return All;
	}
}

SIM_TEST("The sound tables load in every demo version with nothing to complain about")
{
	for (int Version = 1; Version <= 6; ++Version)
	{
		const SimTest::FSoundDataLoad& Loaded = Load(Version);
		for (const std::string& Problem : Loaded.Problems)
		{
			EXPECT_TRUE((false), Problem);
		}
		EXPECT_TRUE((Loaded.Setup.DemoVersion == Version), "Loaded.Setup.DemoVersion == Version");
		EXPECT_TRUE((Loaded.Setup.Sounds.size() > 20 && Loaded.Setup.Captions.size() > 10), "Loaded.Setup.Sounds.size() > 20 && Loaded.Setup.Captions.size() > 10");
		EXPECT_TRUE((Loaded.Setup.Rules.KnockHideSeconds > 0.f), "Loaded.Setup.Rules.KnockHideSeconds > 0.f");
	}
	// The rows the rules know by name are all in the table.
	for (const char* Row : { "LampHum", "Hallway", "FanHum", "PoliceRadio" })
	{
		const std::vector<FSound>& Sounds = Load(6).Setup.Sounds;
		EXPECT_TRUE((std::any_of(Sounds.begin(), Sounds.end(), [Row](const FSound& Sound) { return Sound.Name == Row; })), Row);
	}
}

SIM_TEST("Hours past midnight and events under a name are matched")
{
	EXPECT_TRUE((InHours(7.f, 7.f, 17.f)), "InHours(7.f, 7.f, 17.f)");
	EXPECT_TRUE((!InHours(17.f, 7.f, 17.f)), "!InHours(17.f, 7.f, 17.f)");
	EXPECT_TRUE((InHours(23.f, 22.f, 7.f) && InHours(3.f, 22.f, 7.f) && InHours(27.f, 22.f, 7.f)), "InHours(23.f, 22.f, 7.f) && InHours(3.f, 22.f, 7.f) && InHours(27.f, 22.f, 7.f)");
	EXPECT_TRUE((!InHours(7.f, 22.f, 7.f) && !InHours(12.f, 22.f, 7.f)), "!InHours(7.f, 22.f, 7.f) && !InHours(12.f, 22.f, 7.f)");
	EXPECT_TRUE((InHours(24.f, 0.f, 24.f) && InHours(0.f, 0.f, 24.f)), "InHours(24.f, 0.f, 24.f) && InHours(0.f, 0.f, 24.f)");
	EXPECT_TRUE((IsUnder("Heat.Noticed.SmellLeak", "Heat.Noticed")), "IsUnder(\"Heat.Noticed.SmellLeak\", \"Heat.Noticed\")");
	EXPECT_TRUE((IsUnder("Heat.Noticed", "Heat.Noticed")), "IsUnder(\"Heat.Noticed\", \"Heat.Noticed\")");
	EXPECT_TRUE((!IsUnder("Heat.NoticedNot", "Heat.Noticed")), "!IsUnder(\"Heat.NoticedNot\", \"Heat.Noticed\")");
	EXPECT_TRUE((!IsUnder("Heat.Noticed", "")), "!IsUnder(\"Heat.Noticed\", \"\")");
}

SIM_TEST("In version one you can tell morning, evening and night apart with your eyes shut")
{
	const auto At = [](float Hour) { return FListener(1, Hour).RunningLoops(); };
	const std::vector<std::string> Morning = At(8.f);
	const std::vector<std::string> Evening = At(19.f);
	const std::vector<std::string> Night = At(2.f);
	EXPECT_TRUE((Morning == (std::vector<std::string>{ "BuildingDay", "Hallway", "LampHum", "RoomTone", "StreetDay" })), Joined(Morning));
	EXPECT_TRUE((Evening == (std::vector<std::string>{ "BuildingEvening", "Hallway", "LampHum", "Neighbor4C", "RoomTone", "StreetDay" })), Joined(Evening));
	EXPECT_TRUE((Night == (std::vector<std::string>{ "BuildingNight", "Hallway", "LampHum", "RoomTone", "StreetNight" })), Joined(Night));
}

SIM_TEST("A whole day of version one: the record plays in the knocking hours and the building makes its noises")
{
	// A game day of 15 real minutes, a second at a time.
	FListener Player(1, 7.f);
	std::vector<std::string> Heard;
	int RecordFirst = -1;
	int RecordLast = -1;
	for (int Second = 0; Second < 900; ++Second)
	{
		Player.Moment.Hour = 7.f + 24.f * static_cast<float>(Second) / 900.f;
		Player.Step();
		for (const FPlay& Play : Player.Plays)
		{
			Heard.push_back(Player.Name(Play.Sound));
		}
		if (Player.Volume("Neighbor4C") > 0.f)
		{
			RecordFirst = RecordFirst < 0 ? Second : RecordFirst;
			RecordLast = Second;
		}
		EXPECT_TRUE((Player.Volume("RoomTone") > 0.f), "Player.Volume(\"RoomTone\") > 0.f");
	}
	// From 18:00 to 22:00 by the game clock.
	EXPECT_TRUE((RecordFirst >= 412 && RecordFirst <= 413), SimTest::Num(RecordFirst));
	EXPECT_TRUE((RecordLast >= 561 && RecordLast <= 563), SimTest::Num(RecordLast));
	const long All = static_cast<long>(Heard.size());
	EXPECT_TRUE((All >= 6 && All <= 30), "one-off noises in a day: " + SimTest::Num(static_cast<double>(All)));
	// Version one has no score, no weather and no police.
	for (const std::string& Row : Heard)
	{
		EXPECT_TRUE((Row != "CalmDay" && Row != "ThunderFar" && Row != "SirenFar"), Row);
	}
}

SIM_TEST("A one-off noise keeps its gaps, its hours and never the same take twice in a row")
{
	FListener Player(1, 12.f, 7);
	double LastAt = -1.0;
	int LastTake = 0;
	int Times = 0;
	for (int Second = 0; Second < 20000; ++Second)
	{
		const double At = Player.Now;
		Player.Step();
		for (const FPlay& Play : Player.Plays)
		{
			if (Player.Name(Play.Sound) != "Pipes")
			{
				continue;
			}
			EXPECT_TRUE((Play.Take >= 1 && Play.Take <= 3 && Play.Take != LastTake), "Play.Take >= 1 && Play.Take <= 3 && Play.Take != LastTake");
			EXPECT_TRUE((LastAt < 0.0 || (At - LastAt >= 90.0 && At - LastAt <= 242.0)), SimTest::Num(At - LastAt));
			LastAt = At;
			LastTake = Play.Take;
			++Times;
		}
		EXPECT_TRUE((!Player.Played("Creak")), "!Player.Played(\"Creak\")"); // nights only
	}
	EXPECT_TRUE((Times > 50), "Times > 50");
}

SIM_TEST("Noises wait while a caller is at the door, and everything that runs stops for a card or a pause")
{
	FListener Player(1, 12.f);
	Player.Moment.bCallerAtDoor = true;
	EXPECT_TRUE((Player.Listen(2000).empty()), "Player.Listen(2000).empty()");
	Player.Moment.bCallerAtDoor = false;
	EXPECT_TRUE((!Player.Listen(600).empty()), "!Player.Listen(600).empty()");

	Player.Moment.bQuiet = true;
	EXPECT_TRUE((Player.Listen(2000).empty()), "Player.Listen(2000).empty()");
	EXPECT_TRUE((Player.RunningLoops().empty()), "Player.RunningLoops().empty()");
	EXPECT_TRUE((Player.Fade("RoomTone") <= 0.5f), "Player.Fade(\"RoomTone\") <= 0.5f");
	Player.Moment.bQuiet = false;
	Player.Step();
	EXPECT_TRUE((Player.Volume("RoomTone") > 0.f), "Player.Volume(\"RoomTone\") > 0.f");
	EXPECT_TRUE((Player.Fade("RoomTone") == 4.f), "Player.Fade(\"RoomTone\") == 4.f");
}

SIM_TEST("The lamp hum doubles with the closet open, the hall with the front door open, and one row can swell")
{
	FListener Player(1);
	const float Hum = Player.Volume("LampHum");
	const float Hall = Player.Volume("Hallway");
	Player.Moment.bClosetOpen = true;
	Player.Step();
	EXPECT_TRUE((Player.Volume("LampHum") == Hum * 2.f), "Player.Volume(\"LampHum\") == Hum * 2.f");
	EXPECT_TRUE((Player.Volume("Hallway") == Hall), "Player.Volume(\"Hallway\") == Hall");
	Player.Moment.bFrontDoorOpen = true;
	Player.Moment.bClosetOpen = false;
	Player.Step();
	EXPECT_TRUE((Player.Volume("LampHum") == Hum), "Player.Volume(\"LampHum\") == Hum");
	EXPECT_TRUE((Player.Volume("Hallway") == Hall * 2.f), "Player.Volume(\"Hallway\") == Hall * 2.f");

	Player.Sound.Scale("LampHum", 1.5f);
	Player.Step();
	EXPECT_TRUE((Player.Volume("LampHum") == Hum * 1.5f), "Player.Volume(\"LampHum\") == Hum * 1.5f");
	Player.Sound.Scale("LampHum", 100.f);
	Player.Step();
	EXPECT_TRUE((Player.Volume("LampHum") == 1.f), "Player.Volume(\"LampHum\") == 1.f");
	Player.Sound.Scale("LampHum", 1.f);
	Player.Step();
	EXPECT_TRUE((Player.Volume("LampHum") == Hum), "Player.Volume(\"LampHum\") == Hum");
}

SIM_TEST("The closet fan is heard only while it's switched on")
{
	FListener Player(2);
	EXPECT_TRUE((Player.Volume("FanHum") == 0.f), "Player.Volume(\"FanHum\") == 0.f");
	Player.Moment.bFanOn = true;
	Player.Step();
	EXPECT_TRUE((Player.Volume("FanHum") > 0.f), "Player.Volume(\"FanHum\") > 0.f");
}

SIM_TEST("Weather and tension pick their own rows")
{
	FListener Player(5, 19.f);
	EXPECT_TRUE((Player.Volume("RainLight") == 0.f && Player.Volume("RainHeavy") == 0.f), "Player.Volume(\"RainLight\") == 0.f && Player.Volume(\"RainHeavy\") == 0.f");
	EXPECT_TRUE((Player.Volume("BuildingEvening") > 0.f && Player.Volume("BuildingEveningHushed") == 0.f), "Player.Volume(\"BuildingEvening\") > 0.f && Player.Volume(\"BuildingEveningHushed\") == 0.f");
	Player.Moment.Weather = EWeather::Rain;
	Player.Moment.Tension = 2;
	Player.Step();
	EXPECT_TRUE((Player.Volume("RainLight") > 0.f && Player.Volume("RainHeavy") == 0.f), "Player.Volume(\"RainLight\") > 0.f && Player.Volume(\"RainHeavy\") == 0.f");
	// The building is listening: the same evening, at half the volume.
	EXPECT_TRUE((Player.Volume("BuildingEvening") == 0.f && Player.Volume("BuildingEveningHushed") > 0.f), "Player.Volume(\"BuildingEvening\") == 0.f && Player.Volume(\"BuildingEveningHushed\") > 0.f");
	Player.Moment.Weather = EWeather::Storm;
	Player.Step();
	EXPECT_TRUE((Player.Volume("RainLight") == 0.f && Player.Volume("RainHeavy") > 0.f && Player.Volume("Wind") > 0.f), "Player.Volume(\"RainLight\") == 0.f && Player.Volume(\"RainHeavy\") > 0.f && Player.Volume(\"Wind\") > 0.f");
}

SIM_TEST("Each step of tension adds a layer to the night score, and only the night")
{
	FListener Player(2, 23.f);
	const char* Layers[] = { "TenseLow", "TensePulse", "TenseHigh" };
	for (int Tension = 0; Tension <= 3; ++Tension)
	{
		Player.Moment.Tension = Tension;
		Player.Step();
		for (int Layer = 0; Layer < 3; ++Layer)
		{
			EXPECT_TRUE(((Player.Volume(Layers[Layer]) > 0.f) == (Tension > Layer)), "(Player.Volume(Layers[Layer]) > 0.f) == (Tension > Layer)");
		}
		EXPECT_TRUE(((Player.Volume("PatrolIdle") > 0.f) == (Tension == 3)), "(Player.Volume(\"PatrolIdle\") > 0.f) == (Tension == 3)");
	}
	Player.Moment.Hour = 12.f;
	Player.Step();
	EXPECT_TRUE((Player.Volume("TenseLow") == 0.f && Player.Volume("TenseHigh") == 0.f), "Player.Volume(\"TenseLow\") == 0.f && Player.Volume(\"TenseHigh\") == 0.f");
}

SIM_TEST("Doreen's podcast stops at once when she notices something, and comes back")
{
	FListener Player(2, 15.f);
	EXPECT_TRUE((Player.Volume("DoreenPodcast") > 0.f), "Player.Volume(\"DoreenPodcast\") > 0.f");
	Player.Happened("Heat.Noticed.SmellLeak");
	Player.Step();
	EXPECT_TRUE((Player.Volume("DoreenPodcast") == 0.f), "Player.Volume(\"DoreenPodcast\") == 0.f");
	EXPECT_TRUE((Player.Fade("DoreenPodcast") <= 0.5f), "Player.Fade(\"DoreenPodcast\") <= 0.5f");
	EXPECT_TRUE((Player.Volume("RoomTone") > 0.f), "Player.Volume(\"RoomTone\") > 0.f");
	Player.Listen(18);
	EXPECT_TRUE((Player.Volume("DoreenPodcast") == 0.f), "Player.Volume(\"DoreenPodcast\") == 0.f");
	Player.Listen(2);
	EXPECT_TRUE((Player.Volume("DoreenPodcast") > 0.f), "Player.Volume(\"DoreenPodcast\") > 0.f");
}

SIM_TEST("An outage cuts everything with a plug in the same instant, and it all comes back with the power")
{
	FListener Player(5, 19.f);
	Player.Moment.bFanOn = true;
	Player.Step();
	const std::vector<std::string> Before = Player.RunningLoops();
	Player.Began(PowerOutageEvent);
	Player.Step();
	for (const char* Row : { "RoomTone", "LampHum", "FanHum", "Hallway", "Neighbor4C", "Fridge" })
	{
		EXPECT_TRUE((Player.Volume(Row) == 0.f && Player.Fade(Row) == 0.f), Row);
	}
	EXPECT_TRUE((Player.Volume("Outage") > 0.f && Player.Volume("StreetDay") > 0.f), "Player.Volume(\"Outage\") > 0.f && Player.Volume(\"StreetDay\") > 0.f");
	Player.Sound.Ended(PowerOutageEvent);
	Player.Step();
	EXPECT_TRUE((Player.RunningLoops() == Before), Joined(Player.RunningLoops()));
}

SIM_TEST("The radio plays one station, by the hour, and no score plays over it")
{
	FListener Player(5, 12.f);
	EXPECT_TRUE((Player.Volume("RadioNews") == 0.f), "Player.Volume(\"RadioNews\") == 0.f");
	Player.Began("Room.Radio.News");
	Player.Step();
	EXPECT_TRUE((Player.Volume("RadioNews") > 0.f && Player.Volume("RadioNewsAngrier") == 0.f), "Player.Volume(\"RadioNews\") > 0.f && Player.Volume(\"RadioNewsAngrier\") == 0.f");
	EXPECT_TRUE((CountOf(Player.Listen(2000), "CalmDay") == 0), "CountOf(Player.Listen(2000), \"CalmDay\") == 0");

	Player.Began("Room.Radio.NewsAngrier");
	Player.Step();
	EXPECT_TRUE((Player.Volume("RadioNews") == 0.f && Player.Volume("RadioNewsAngrier") > 0.f), "Player.Volume(\"RadioNews\") == 0.f && Player.Volume(\"RadioNewsAngrier\") > 0.f");
	Player.Moment.Hour = 23.f;
	Player.Step();
	EXPECT_TRUE((Player.Volume("RadioNewsAngrier") == 0.f && Player.Volume("RadioLateBeat") > 0.f), "Player.Volume(\"RadioNewsAngrier\") == 0.f && Player.Volume(\"RadioLateBeat\") > 0.f");
	Player.Began("Room.Radio.News");
	Player.Step();
	EXPECT_TRUE((Player.Volume("RadioSlowSoul") > 0.f && Player.Volume("RadioLateBeat") == 0.f), "Player.Volume(\"RadioSlowSoul\") > 0.f && Player.Volume(\"RadioLateBeat\") == 0.f");

	// Below the top step the radio wins over the night score; at the top the score wins.
	Player.Moment.Tension = 2;
	Player.Step();
	EXPECT_TRUE(Player.Fade("TenseLow") <= 0.5f, "the score doesn't linger under the radio");
	EXPECT_TRUE((Player.Volume("RadioSlowSoul") > 0.f && Player.Volume("TenseLow") == 0.f && Player.Volume("TensePulse") == 0.f), "Player.Volume(\"RadioSlowSoul\") > 0.f && Player.Volume(\"TenseLow\") == 0.f && Player.Volume(\"TensePulse\") == 0.f");
	Player.Moment.Tension = 3;
	Player.Step();
	EXPECT_TRUE((Player.Volume("RadioSlowSoul") == 0.f && Player.Volume("TenseHigh") > 0.f), "Player.Volume(\"RadioSlowSoul\") == 0.f && Player.Volume(\"TenseHigh\") > 0.f");
	// By day there is no score to win, so the radio stays.
	Player.Moment.Hour = 12.f;
	Player.Step();
	EXPECT_TRUE((Player.Volume("RadioNews") > 0.f), "Player.Volume(\"RadioNews\") > 0.f");

	Player.Sound.Ended("Room.Radio.News");
	Player.Moment.Tension = 0;
	Player.Step();
	EXPECT_TRUE((Player.Volume("RadioNews") == 0.f), "Player.Volume(\"RadioNews\") == 0.f");
	EXPECT_TRUE((CountOf(Player.Listen(2000), "CalmDay") >= 3), "CountOf(Player.Listen(2000), \"CalmDay\") >= 3");
}

SIM_TEST("The police knock hits once, their radio crackles a moment later, and no music plays while you hide")
{
	FListener Player(2, 20.f);
	Player.Moment.Tension = 3;
	Player.Step();
	EXPECT_TRUE((Player.Volume("Neighbor4C") > 0.f), "Player.Volume(\"Neighbor4C\") > 0.f");
	Player.Happened(PoliceKnockEvent);
	EXPECT_TRUE((Player.Played("KnockSting") && Player.Played("PoliceRadio")), "Player.Played(\"KnockSting\") && Player.Played(\"PoliceRadio\")");
	for (const FPlay& Play : Player.Plays)
	{
		EXPECT_TRUE((Play.DelaySeconds == (Player.Name(Play.Sound) == "PoliceRadio" ? 1.f : 0.f)), "Play.DelaySeconds == (Player.Name(Play.Sound) == \"PoliceRadio\" ? 1.f : 0.f)");
	}
	for (int Second = 0; Second < 29; ++Second)
	{
		Player.Step();
		EXPECT_TRUE((Player.Volume("Neighbor4C") == 0.f), "Player.Volume(\"Neighbor4C\") == 0.f");
		EXPECT_TRUE((Player.Volume("Hallway") > 0.f), "Player.Volume(\"Hallway\") > 0.f"); // you need to hear it
	}
	Player.Listen(3);
	EXPECT_TRUE((Player.Volume("Neighbor4C") > 0.f), "Player.Volume(\"Neighbor4C\") > 0.f");

	// Even the slow night score is gone at once, not twelve seconds later.
	FListener Night(2, 23.f);
	Night.Moment.Tension = 3;
	Night.Step();
	EXPECT_TRUE(Night.Volume("TenseHigh") > 0.f, "the night score plays");
	Night.Happened(PoliceKnockEvent);
	Night.Step();
	EXPECT_TRUE(Night.Volume("TenseHigh") == 0.f && Night.Fade("TenseHigh") <= 0.5f, "the score stops at once for the knock");

	// Opening the door ends the hiding at once.
	Player.Happened(PoliceKnockEvent);
	Player.Sound.Ended(PoliceKnockEvent);
	Player.Step();
	EXPECT_TRUE((Player.Volume("Neighbor4C") > 0.f), "Player.Volume(\"Neighbor4C\") > 0.f");
}

SIM_TEST("A cue plays for its own event, and not before its demo version")
{
	FListener One(1, 20.f);
	One.Happened(PoliceKnockEvent);
	EXPECT_TRUE((One.Plays.empty()), "One.Plays.empty()");

	FListener Player(6, 20.f);
	Player.Happened("Heat.Patrol.Slowed");
	EXPECT_TRUE((Player.Plays.size() == 1 && Player.Played("PatrolPass")), "Player.Plays.size() == 1 && Player.Played(\"PatrolPass\")");
	Player.Happened("Room.Summary.Opened");
	EXPECT_TRUE((Player.Plays.size() == 1 && Player.Played("DaySummary")), "Player.Plays.size() == 1 && Player.Played(\"DaySummary\")");
	Player.Moment.bQuiet = true; // the summary's card is up, and its tune still plays
	Player.Happened("Story.Evicted.KeysReturned");
	EXPECT_TRUE((Player.Played("EndingEvicted")), "Player.Played(\"EndingEvicted\")");
	Player.Happened("Heat.Patrol");
	EXPECT_TRUE((Player.Plays.empty()), "Player.Plays.empty()");
}

SIM_TEST("Each regular knocks their own way, strangers knock plainly, and the police knock grows harder")
{
	const FSetup& Setup = Load(2).Setup;
	EXPECT_TRUE((KnockFor(Setup, "Lenny") != nullptr && KnockFor(Setup, "Lenny")->Name == "Knock_Lenny"), "KnockFor(Setup, \"Lenny\") != nullptr && KnockFor(Setup, \"Lenny\")->Name == \"Knock_Lenny\"");
	EXPECT_TRUE((KnockFor(Setup, "Stranger") != nullptr && KnockFor(Setup, "Stranger")->Name == "Knock_Generic"), "KnockFor(Setup, \"Stranger\") != nullptr && KnockFor(Setup, \"Stranger\")->Name == \"Knock_Generic\"");
	const auto Stage = [&Setup](float Seconds)
	{
		const FCaption* Caption = PoliceKnockAt(Setup, Seconds);
		return Caption != nullptr ? Caption->Name : std::string();
	};
	EXPECT_TRUE((Stage(0.f) == "Knock_Police" && Stage(9.9f) == "Knock_Police"), "Stage(0.f) == \"Knock_Police\" && Stage(9.9f) == \"Knock_Police\"");
	EXPECT_TRUE((Stage(10.f) == "Knock_PoliceLouder" && Stage(19.9f) == "Knock_PoliceLouder"), "Stage(10.f) == \"Knock_PoliceLouder\" && Stage(19.9f) == \"Knock_PoliceLouder\"");
	EXPECT_TRUE((Stage(20.f) == "Knock_PoliceLast" && Stage(29.9f) == "Knock_PoliceLast"), "Stage(20.f) == \"Knock_PoliceLast\" && Stage(29.9f) == \"Knock_PoliceLast\"");
	EXPECT_TRUE((Stage(30.f).empty() && Stage(-1.f).empty()), "Stage(30.f).empty() && Stage(-1.f).empty()");
	EXPECT_TRUE((PoliceKnockAt(Load(1).Setup, 0.f) == nullptr), "PoliceKnockAt(Load(1).Setup, 0.f) == nullptr");
}

SIM_TEST("A sound's caption shows only when asked for, once at a time, two at most, and leaves in its time")
{
	const FSetup& Setup = Load(1).Setup;
	const FCaption* Buzz = FindCaption(Setup, "PhoneBuzz");
	const FCaption* Beep = FindCaption(Setup, "ScaleBeep");
	const FCaption* Drips = FindCaption(Setup, "PotDrips");
	EXPECT_TRUE((Buzz != nullptr && Beep != nullptr && Drips != nullptr), "Buzz != nullptr && Beep != nullptr && Drips != nullptr");
	if (Buzz == nullptr || Beep == nullptr || Drips == nullptr)
	{
		return;
	}
	FCaptionStack Stack;
	EXPECT_TRUE((!Stack.Show(Setup, *Buzz, false, 1.f, 0.0)), "!Stack.Show(Setup, *Buzz, false, 1.f, 0.0)");
	EXPECT_TRUE((Stack.Lines(0.0).empty()), "Stack.Lines(0.0).empty()");
	EXPECT_TRUE((Stack.Show(Setup, *Buzz, true, 1.f, 0.0)), "Stack.Show(Setup, *Buzz, true, 1.f, 0.0)");
	EXPECT_TRUE((!Stack.Show(Setup, *Buzz, true, 1.f, 1.0)), "!Stack.Show(Setup, *Buzz, true, 1.f, 1.0)");
	EXPECT_TRUE((Stack.Show(Setup, *Beep, true, 1.f, 1.0)), "Stack.Show(Setup, *Beep, true, 1.f, 1.0)");
	EXPECT_TRUE((Stack.Show(Setup, *Drips, true, 1.f, 2.0)), "Stack.Show(Setup, *Drips, true, 1.f, 2.0)");
	EXPECT_TRUE(((Stack.Lines(2.0) == std::vector<std::string>{ Beep->Caption, Drips->Caption })), "(Stack.Lines(2.0) == std::vector<std::string>{ Beep->Caption, Drips->Caption })");
	EXPECT_TRUE((Stack.Lines(3.7).size() == 1), "Stack.Lines(3.7).size() == 1"); // the beep's 2.6 seconds are over
	EXPECT_TRUE((Stack.Lines(4.7).empty()), "Stack.Lines(4.7).empty()");
	// Longer caption time keeps it up longer.
	EXPECT_TRUE((Stack.Show(Setup, *Buzz, true, 2.f, 10.0)), "Stack.Show(Setup, *Buzz, true, 2.f, 10.0)");
	EXPECT_TRUE((Stack.Lines(15.0).size() == 1 && Stack.Lines(15.3).empty()), "Stack.Lines(15.0).size() == 1 && Stack.Lines(15.3).empty()");
}

SIM_TEST("A daytime pass of music that has started is told to stop when something must not play under it")
{
	FListener Player(5, 9.f);
	int Seconds = 0;
	while (!Player.Played("CalmDay") && Seconds < 2000)
	{
		Player.Step();
		++Seconds;
	}
	EXPECT_TRUE(Player.Played("CalmDay"), "the pass starts");
	Player.Step();
	EXPECT_TRUE(Player.Volume("CalmDay") > 0.f && !Player.Played("CalmDay"), "it may go on, and isn't started twice");
	// The pass that began before closing time runs out its length.
	Player.Moment.Hour = 17.5f;
	Player.Step();
	EXPECT_TRUE(Player.Volume("CalmDay") > 0.f, "the hours only say when one may start");
	Player.Moment.Hour = 12.f;

	Player.Began("Room.Radio.News");
	Player.Step();
	EXPECT_TRUE(Player.Volume("CalmDay") == 0.f && Player.Fade("CalmDay") <= 0.5f, "the radio takes over");
	Player.Sound.Ended("Room.Radio.News");
	Player.Moment.Tension = 1;
	Player.Step();
	EXPECT_TRUE(Player.Volume("CalmDay") == 0.f, "heat ends it");
	Player.Moment.Tension = 0;
	Player.Moment.bQuiet = true;
	Player.Step();
	EXPECT_TRUE(Player.Volume("CalmDay") == 0.f, "a card stops it");
	Player.Moment.bQuiet = false;
	Player.Happened(PoliceKnockEvent);
	Player.Step();
	EXPECT_TRUE(Player.Volume("CalmDay") == 0.f, "so does the police knock");
}

SIM_TEST("The game's own power events cut the sound and bring it back")
{
	FListener Player(5, 19.f);
	const std::vector<std::string> Before = Player.RunningLoops();
	Player.Happened("Power.Outage");
	Player.Step();
	EXPECT_TRUE(Player.Volume("RoomTone") == 0.f && Player.Volume("Outage") > 0.f, "the outage starts");
	Player.Happened("Power.Restored");
	Player.Step();
	EXPECT_TRUE(Player.RunningLoops() == Before, Joined(Player.RunningLoops()));
}
