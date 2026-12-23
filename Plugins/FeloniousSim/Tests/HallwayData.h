// Reads the hallway tables for the tests: the four CSV files in Data/Hallway,
// the same files Unreal imports, for one row of DT_GameRules. Rows from a later
// demo version are left out, as the game does.
//
// Every place, cause, trigger and heat level is matched to a name the hallway
// or heat model knows, so a typo in a table fails the tests instead of quietly
// doing nothing in the game.

#pragma once

#include "EconomyData.h" // the table reader
#include "Hallway/HallwayModel.h"

#include <cmath>
#include <string>
#include <vector>

namespace SimTest
{
	struct FHallwayData
	{
		HallwaySim::FSetup Setup;
		std::vector<std::string> HeatLevels; // DT_HeatLevels row names in this version, lowest first
		int DemoVersion = 0;
		std::vector<std::string> Problems;
	};

	inline FHallwayData LoadHallwayData(const std::string& DataFolder, const std::string& Preset)
	{
		using namespace HallwaySim;
		FHallwayData Data;
		std::vector<std::string>& Problems = Data.Problems;

		const FTableReader Rules = OpenTable(DataFolder, "Core/DT_GameRules.csv", Problems);
		bool bFoundPreset = false;
		for (const std::vector<std::string>& Row : Rules.Table.Rows)
		{
			if (Row[0] == Preset)
			{
				bFoundPreset = true;
				Data.DemoVersion = Rules.Whole(Row, "DemoVersion");
				Data.Setup.StartDayOfWeek = static_cast<int>(Rules.Weekday(Row, "StartDayOfWeek"));
				Data.Setup.RealMinutesPerGameDay = static_cast<float>(Rules.Number(Row, "RealMinutesPerGameDay"));
			}
		}
		if (!bFoundPreset)
		{
			Problems.push_back("Core/DT_GameRules.csv has no row " + Preset);
			return Data;
		}

		const auto InVersion = [&Data](const FTableReader& Reader, const std::vector<std::string>& Row)
		{
			return Reader.Whole(Row, "Version") <= Data.DemoVersion;
		};
		const auto Name = [&Problems](const FTableReader& Reader, const std::vector<std::string>& Row, const char* Column,
			const char* const* Names, int Count)
		{
			const std::string Text = Reader.Text(Row, Column);
			const int Index = FindName(Names, Count, Text.c_str());
			if (Index < 0)
			{
				Problems.push_back(Reader.FileName + " row " + Row[0] + ": " + Column + " '" + Text + "' isn't one the hallway model knows");
				return 0;
			}
			return Index;
		};
		const auto Bool = [&Problems](const FTableReader& Reader, const std::vector<std::string>& Row, const char* Column)
		{
			const std::string Text = Reader.Text(Row, Column);
			if (Text != "True" && Text != "False")
			{
				Problems.push_back(Reader.FileName + " row " + Row[0] + ": " + Column + " must be True or False, not '" + Text + "'");
			}
			return Text == "True";
		};
		const auto Person = [&Data, &Problems](const FTableReader& Reader, const std::vector<std::string>& Row, const char* Column, bool bNoneIsFine)
		{
			const std::string Text = Reader.Text(Row, Column);
			const int Index = FindPerson(Data.Setup, Text);
			if (Index < 0 && !(bNoneIsFine && Text == "None"))
			{
				Problems.push_back(Reader.FileName + " row " + Row[0] + ": " + Column + " '" + Text + "' isn't in DT_HallPeople in this version");
			}
			return Index;
		};
		const auto Clock = [](const FTableReader& Reader, const std::vector<std::string>& Row, const char* Column)
		{
			return static_cast<int>(std::lround(Reader.Number(Row, Column) * 60.0));
		};

		const FTableReader Levels = OpenTable(DataFolder, "Heat/DT_HeatLevels.csv", Problems);
		for (const std::vector<std::string>& Row : Levels.Table.Rows)
		{
			if (InVersion(Levels, Row))
			{
				Data.HeatLevels.push_back(Row[0]);
			}
		}

		const FTableReader People = OpenTable(DataFolder, "Hallway/DT_HallPeople.csv", Problems);
		for (const std::vector<std::string>& Row : People.Table.Rows)
		{
			if (InVersion(People, Row))
			{
				FPerson Out;
				Out.Name = Row[0];
				Out.ComesFrom = static_cast<EFrom>(Name(People, Row, "ComesFrom", FromNames, FromCount));
				Out.WalkCmPerSec = static_cast<float>(People.Number(Row, "WalkCmPerSec"));
				Out.KnockAgainMinutes = People.Whole(Row, "KnockAgainMinutes");
				Out.IfBusy = static_cast<EWait>(Name(People, Row, "IfBusy", WaitNames, WaitCount));
				Out.bPolice = Bool(People, Row, "bPolice");
				Data.Setup.People.push_back(Out);
			}
		}
		// Someone may walk in with a person further down the table, so this is a second pass.
		size_t Next = 0;
		for (const std::vector<std::string>& Row : People.Table.Rows)
		{
			if (InVersion(People, Row))
			{
				Data.Setup.People[Next++].FirstVisitWith = Person(People, Row, "FirstVisitWith", true);
			}
		}

		const FTableReader Routines = OpenTable(DataFolder, "Hallway/DT_HallRoutines.csv", Problems);
		for (const std::vector<std::string>& Row : Routines.Table.Rows)
		{
			if (!InVersion(Routines, Row))
			{
				continue;
			}
			FRoutine Out;
			Out.Name = Row[0];
			Out.Person = Person(Routines, Row, "Person", false);
			Out.Days = static_cast<EDays>(Name(Routines, Row, "Days", DaysNames, DaysCount));
			Out.FromMinute = Clock(Routines, Row, "FromHour");
			Out.ToMinute = Clock(Routines, Row, "ToHour");
			Out.VaryMinutes = Routines.Whole(Row, "VaryMinutes");
			Out.Place = static_cast<EPlace>(Name(Routines, Row, "Place", PlaceNames, PlaceCount));
			const std::string Heat = Routines.Text(Row, "FromHeat");
			for (size_t Level = 0; Level < Data.HeatLevels.size(); ++Level)
			{
				Out.FromHeat = Data.HeatLevels[Level] == Heat ? static_cast<int>(Level) : Out.FromHeat;
			}
			if (Heat != "None" && (Data.HeatLevels.empty() || Data.HeatLevels[static_cast<size_t>(Out.FromHeat)] != Heat))
			{
				Problems.push_back("Hallway/DT_HallRoutines.csv row " + Row[0] + ": FromHeat '" + Heat + "' isn't a heat level in this version");
			}
			Data.Setup.Routines.push_back(Out);
		}

		const FTableReader Visits = OpenTable(DataFolder, "Hallway/DT_HallVisits.csv", Problems);
		for (const std::vector<std::string>& Row : Visits.Table.Rows)
		{
			if (!InVersion(Visits, Row))
			{
				continue;
			}
			FVisit Out;
			Out.Name = Row[0];
			Out.Person = Person(Visits, Row, "Person", false);
			Out.With = Person(Visits, Row, "With", true);
			Out.Cause = static_cast<ECause>(Name(Visits, Row, "Cause", CauseNames, CauseCount));
			Out.Day = Visits.Whole(Row, "Day");
			Out.Mood = static_cast<EMood>(Name(Visits, Row, "Mood", MoodNames, MoodCount));
			Out.AfterMinutes = Visits.Whole(Row, "AfterMinutes");
			Out.FromMinute = Clock(Visits, Row, "FromHour");
			Out.ToMinute = Clock(Visits, Row, "ToHour");
			Out.bTodayOnly = Bool(Visits, Row, "bTodayOnly");
			Out.Spot = static_cast<ESpot>(Name(Visits, Row, "Place", SpotNames, SpotCount));
			Out.WaitMinutes = Visits.Whole(Row, "WaitMinutes");
			Out.IfNoAnswer = static_cast<ENoAnswer>(Name(Visits, Row, "IfNoAnswer", NoAnswerNames, NoAnswerCount));
			Data.Setup.Visits.push_back(Out);
		}

		const FTableReader Reactions = OpenTable(DataFolder, "Hallway/DT_HallReactions.csv", Problems);
		for (const std::vector<std::string>& Row : Reactions.Table.Rows)
		{
			if (!InVersion(Reactions, Row))
			{
				continue;
			}
			FReaction Out;
			Out.Name = Row[0];
			Out.Person = Person(Reactions, Row, "Person", false);
			Out.Trigger = static_cast<ETrigger>(Name(Reactions, Row, "Trigger", TriggerNames, TriggerCount));
			Out.AtLeast = static_cast<float>(Reactions.Number(Row, "AtLeast"));
			Out.bAnywhere = Reactions.Text(Row, "Where") == "Any";
			if (!Out.bAnywhere)
			{
				Out.Where = static_cast<EPlace>(Name(Reactions, Row, "Where", PlaceNames, PlaceCount));
			}
			Out.Priority = Reactions.Whole(Row, "Priority");
			Out.bWaitsOnStairs = Reactions.Text(Row, "Action") == WaitsOnStairsAction;
			Data.Setup.Reactions.push_back(Out);
		}
		return Data;
	}
}
