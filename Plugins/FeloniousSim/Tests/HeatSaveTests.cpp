// Automated tests for saving and loading the heat around the home (section 40).
// Run them with: bash Tools/test-sim.sh
//
// What they check:
//   - every part of the heat state comes back exactly as it was saved, bit for bit;
//   - heat saved and loaded every few hours plays out exactly like heat that never
//     was: the same marks, levels, patrols, knocks and inspections;
//   - levels and events are saved by name, so a changed data table keeps old saves right;
//   - damaged heat never loads broken numbers, and a newer heat section is refused;
//   - the heat save in Tests/Fixtures/HeatVersion1 still loads (saves must never break).

#include "HeatData.h"
#include "SaveTestStorage.h"
#include "TestFramework.h"

#include "Heat/HeatModel.h"
#include "Saving/HeatSaveSections.h"
#include "Saving/SaveFields.h"
#include "Saving/SaveSections.h"
#include "Saving/SaveStore.h"

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <string>
#include <vector>

using namespace SaveSim;
using HeatSim::EHeatEvent;
using HeatSim::EResponse;
using SimTest::FMemoryStorage;
using SimTest::SameBits;

namespace
{
	std::string RepoRoot()
	{
		const char* FromEnvironment = std::getenv("SIM_REPO_ROOT");
		return FromEnvironment ? FromEnvironment : ".";
	}

	const SimTest::FHeatDataLoad& DemoLoad()
	{
		static const SimTest::FHeatDataLoad Loaded = SimTest::LoadHeatData(RepoRoot() + "/Data", "FullDemo");
		return Loaded;
	}

	const HeatSim::FData& Demo()
	{
		return DemoLoad().Data;
	}

	const std::vector<std::string>& LevelNames()
	{
		return DemoLoad().LevelNames;
	}

	int LevelNamed(const std::string& Name)
	{
		for (std::size_t Index = 0; Index < LevelNames().size(); ++Index)
		{
			if (LevelNames()[Index] == Name)
			{
				return static_cast<int>(Index);
			}
		}
		EXPECT_TRUE(false, "DT_HeatLevels has no level " + Name);
		return -1;
	}

	// Everything in the heat state that means something, compared bit for bit. Places
	// past MarkCount and ResponseCount are leftovers the model never reads.
	bool SameHeat(const HeatSim::FHeat& A, const HeatSim::FHeat& B, std::string* OutWhy = nullptr)
	{
		const auto Differ = [OutWhy](const std::string& What)
		{
			if (OutWhy != nullptr)
			{
				*OutWhy = What;
			}
			return false;
		};
		if (A.Minute != B.Minute)
		{
			return Differ("Minute");
		}
		if (A.MarkCount != B.MarkCount)
		{
			return Differ("MarkCount " + std::to_string(A.MarkCount) + " vs " + std::to_string(B.MarkCount));
		}
		for (int Index = 0; Index < A.MarkCount; ++Index)
		{
			const HeatSim::FMark& MarkA = A.Marks[Index];
			const HeatSim::FMark& MarkB = B.Marks[Index];
			if (MarkA.Event != MarkB.Event || !SameBits(MarkA.Heat, MarkB.Heat) || MarkA.AddedAtMinute != MarkB.AddedAtMinute)
			{
				return Differ("mark " + std::to_string(Index));
			}
		}
		if (A.RandomState != B.RandomState)
		{
			return Differ("RandomState");
		}
		if (A.OnceFired != B.OnceFired)
		{
			return Differ("OnceFired");
		}
		if (A.HighestLevel != B.HighestLevel)
		{
			return Differ("HighestLevel");
		}
		if (A.LastLevel != B.LastLevel)
		{
			return Differ("LastLevel");
		}
		const HeatSim::FDayLog& DayA = A.Today;
		const HeatSim::FDayLog& DayB = B.Today;
		if (DayA.Day != DayB.Day || !SameBits(DayA.StartHeat, DayB.StartHeat) || DayA.Visitors != DayB.Visitors || DayA.ResponseCount != DayB.ResponseCount)
		{
			return Differ("today's day, start heat, visitors or response count");
		}
		for (int Index = 0; Index < DayA.ResponseCount && Index < HeatSim::MaxResponsesPerDay; ++Index)
		{
			if (DayA.Responses[Index] != DayB.Responses[Index])
			{
				return Differ("today's response " + std::to_string(Index));
			}
		}
		for (int Index = 0; Index < HeatSim::EventCount; ++Index)
		{
			if (!SameBits(DayA.Added[Index], DayB.Added[Index]))
			{
				return Differ(std::string("today's heat from ") + HeatSim::EventNames[Index]);
			}
			if (!SameBits(A.LifetimeAdded[Index], B.LifetimeAdded[Index]))
			{
				return Differ(std::string("lifetime heat from ") + HeatSim::EventNames[Index]);
			}
		}
		if (A.InspectionAtMinute != B.InspectionAtMinute)
		{
			return Differ("InspectionAtMinute");
		}
		return true;
	}

	bool RoundTrip(const HeatSim::FHeat& Heat, HeatSim::FHeat& Back, std::string& Problem,
		const std::vector<std::string>& WriteNames, const std::vector<std::string>& ReadNames)
	{
		FHeatSave Home;
		Home.RulesRow = "Demo";
		Home.Heat = Heat;
		FHeatSave Loaded;
		const bool bOk = ReadHeat(WriteHeat(Home, WriteNames), ReadNames, Loaded, Problem);
		Back = Loaded.Heat;
		return bOk && Loaded.RulesRow == "Demo";
	}

	bool RoundTrip(const HeatSim::FHeat& Heat, HeatSim::FHeat& Back, std::string& Problem)
	{
		return RoundTrip(Heat, Back, Problem, LevelNames(), LevelNames());
	}

	// What one hour of a scripted run did, so two runs can be compared.
	struct FHourLog
	{
		HeatSim::FHourReport Report;
		float HeatAfter = 0.f;
		int Inspection = -1; // EInspectionResult, or -1 when there was none
		int Knock = -1;      // EKnockResult, or -1 when there was none
		bool bPowerSpike = false;
	};

	// The day's log that an hour report hands over when midnight passes.
	bool SameDayLog(const HeatSim::FDayLog& A, const HeatSim::FDayLog& B)
	{
		bool bSame = A.Day == B.Day && SameBits(A.StartHeat, B.StartHeat) && A.Visitors == B.Visitors && A.ResponseCount == B.ResponseCount;
		for (int Index = 0; bSame && Index < HeatSim::MaxResponsesPerDay; ++Index)
		{
			bSame = A.Responses[Index] == B.Responses[Index];
		}
		for (int Index = 0; bSame && Index < HeatSim::EventCount; ++Index)
		{
			bSame = SameBits(A.Added[Index], B.Added[Index]);
		}
		return bSame;
	}

	bool SameHour(const FHourLog& A, const FHourLog& B)
	{
		return SameBits(A.Report.Heat, B.Report.Heat) && A.Report.Level == B.Report.Level && A.Report.PreviousLevel == B.Report.PreviousLevel
			&& A.Report.bNewDay == B.Report.bNewDay && A.Report.Response == B.Report.Response && A.Report.ResponseLevel == B.Report.ResponseLevel
			&& A.Report.bDayEnded == B.Report.bDayEnded && SameDayLog(A.Report.Yesterday, B.Report.Yesterday)
			&& A.Report.bInspectionNow == B.Report.bInspectionNow && SameBits(A.HeatAfter, B.HeatAfter)
			&& A.Inspection == B.Inspection && A.Knock == B.Knock && A.bPowerSpike == B.bPowerSpike;
	}

	// A careless player, the same every run: an unfiltered grow, visitors at all hours,
	// a sale to the undercover buyer now and then, a bin full of grow waste and a power
	// bill that spikes. It brings warnings, patrols, inspections and knocks, so every
	// part of the heat state is in use. The player always opens a clean door.
	FHourLog PlayScriptedHour(HeatSim::FHeat& Heat, const HeatSim::FData& Data)
	{
		FHourLog Log;
		const int Hour = HeatSim::HourOfDay(Heat.Minute);
		const int Day = HeatSim::DayOf(Heat.Minute);
		const bool bNight = HeatSim::IsNight(Hour, Data.Rules);

		HeatSim::FHourConditions Conditions;
		Conditions.SmellInHallway = 1.5f + 0.25f * static_cast<float>(Day % 4);
		Conditions.LightLeak = bNight ? 0.35f : 0.f;
		Conditions.NoiseDb = Hour == 2 ? 60.f : 30.f;
		Log.Report = HeatSim::AdvanceGameHour(Heat, Data, Conditions);

		if (Hour == 11 || Hour == 17 || Hour == 23)
		{
			HeatSim::RecordVisitor(Heat, Data, (Day + Hour) % 5 == 0);
			HeatSim::RecordSale(Heat, Data, Day % 3 == 0 && Hour == 17);
		}
		if (Day % 4 == 0 && Hour == 20)
		{
			HeatSim::RecordEvent(Heat, Data, EHeatEvent::GrowWasteInTrash);
		}
		if (Day % 7 == 0 && Hour == 9)
		{
			Log.bPowerSpike = HeatSim::RecordPowerBill(Heat, Data, 600.f, 200.f);
		}
		if (Log.Report.bInspectionNow)
		{
			Log.Inspection = static_cast<int>(HeatSim::ResolveInspection(Heat, Data, false, 2.5f));
		}
		if (Log.Report.Response == EResponse::PoliceKnock)
		{
			Log.Knock = static_cast<int>(HeatSim::ResolveKnock(Heat, Data, true, false));
		}
		Log.HeatAfter = HeatSim::HeatNow(Heat, Data);
		return Log;
	}

	// Saves the heat into a store on memory files, closes it, opens the files again as a
	// restarted game would and loads the heat back.
	HeatSim::FHeat SaveAndLoadHeat(const HeatSim::FHeat& Heat, FMemoryStorage& Disk, std::string& Problem)
	{
		FHeatSave Home;
		Home.RulesRow = "Demo";
		Home.Heat = Heat;
		{
			FSaveStore Store(Disk, "Run");
			Store.Load(&CheckVersions);
			EXPECT_TRUE(Store.Put(Section::Heat, DemoHomeSaveKey, WriteHeat(Home, LevelNames())), "the heat was saved");
		}
		const FSections Loaded = SimTest::Reopen(Disk);
		const auto It = Loaded.find(FSectionId{ Section::Heat, DemoHomeSaveKey });
		FHeatSave Back;
		EXPECT_TRUE(It != Loaded.end() && ReadHeat(It->second, LevelNames(), Back, Problem), "the heat loaded back: " + Problem);
		return Back.Heat;
	}

	// A heat state with something unusual in every field, and a full mark list.
	HeatSim::FHeat EveryFieldHeat()
	{
		HeatSim::FHeat Heat;
		Heat.Minute = 40LL * HeatSim::MinutesPerDay + 13 * 60 + 7;
		Heat.MarkCount = HeatSim::MaxMarks;
		for (int Index = 0; Index < HeatSim::MaxMarks; ++Index)
		{
			HeatSim::FMark& Mark = Heat.Marks[Index];
			Mark.Event = static_cast<EHeatEvent>(Index % HeatSim::EventCount);
			Mark.Heat = Index == 0 ? std::numeric_limits<float>::denorm_min() : 1.f / static_cast<float>(Index + 2);
			Mark.AddedAtMinute = Heat.Minute - (HeatSim::MaxMarks - Index) * 7;
		}
		Heat.RandomState = 0xFEDCBA9876543210ull;
		Heat.OnceFired = (1u << LevelNamed("Talked")) | (1u << LevelNamed("Raided"));
		Heat.HighestLevel = LevelNamed("Knock");
		Heat.LastLevel = LevelNamed("Talked");
		Heat.Today.Day = 41;
		Heat.Today.StartHeat = 63.3333321f;
		Heat.Today.Visitors = 9;
		Heat.Today.ResponseCount = HeatSim::MaxResponsesPerDay;
		const EResponse Responses[] = { EResponse::NeighborComment, EResponse::PoliceKnock, EResponse::InspectionNotice, EResponse::WarningEnding };
		for (int Index = 0; Index < HeatSim::MaxResponsesPerDay; ++Index)
		{
			Heat.Today.Responses[Index] = Responses[Index];
		}
		for (int Index = 0; Index < HeatSim::EventCount; ++Index)
		{
			Heat.Today.Added[Index] = Index % 3 == 0 ? 0.f : 0.1f * static_cast<float>(Index);
			Heat.LifetimeAdded[Index] = 1000.f / static_cast<float>(Index + 3);
		}
		Heat.InspectionAtMinute = 42LL * HeatSim::MinutesPerDay + 14 * 60;
		return Heat;
	}

	// Replaces every copy of Find with Replace (the same length) in a section's bytes.
	int ReplaceText(FBytes& Bytes, const std::string& Find, const std::string& Replace)
	{
		int Count = 0;
		for (std::size_t At = 0; At + Find.size() <= Bytes.size(); ++At)
		{
			if (std::memcmp(Bytes.data() + At, Find.data(), Find.size()) == 0)
			{
				std::memcpy(Bytes.data() + At, Replace.data(), Replace.size());
				++Count;
			}
		}
		return Count;
	}

	// The heat a scripted run has some days in, at 20:00: something in every part of the state.
	HeatSim::FHeat PlayedHeat(int Days, std::uint64_t Seed)
	{
		HeatSim::FHeat Heat = HeatSim::NewHeat(Demo(), Seed);
		for (int Hour = 0; Hour < Days * HeatSim::HoursPerDay + 13; ++Hour)
		{
			PlayScriptedHour(Heat, Demo());
		}
		return Heat;
	}

	bool AllFinite(const HeatSim::FHeat& Heat)
	{
		bool bOk = Heat.MarkCount >= 0 && Heat.MarkCount <= HeatSim::MaxMarks && std::isfinite(Heat.Today.StartHeat)
			&& Heat.Today.ResponseCount >= 0 && Heat.Today.ResponseCount <= HeatSim::MaxResponsesPerDay;
		for (int Index = 0; bOk && Index < Heat.MarkCount; ++Index)
		{
			bOk = std::isfinite(Heat.Marks[Index].Heat) && static_cast<int>(Heat.Marks[Index].Event) < HeatSim::EventCount;
		}
		for (int Index = 0; bOk && Index < HeatSim::EventCount; ++Index)
		{
			bOk = std::isfinite(Heat.Today.Added[Index]) && std::isfinite(Heat.LifetimeAdded[Index]);
		}
		return bOk;
	}
}

// ---------------------------------------------------------------------------
// Round trips
// ---------------------------------------------------------------------------

SIM_TEST("every part of the heat state comes back exactly as it was saved, with a full list of 512 marks")
{
	EXPECT_TRUE(DemoLoad().Problems.empty(), "the heat data loads");
	const HeatSim::FHeat Heat = EveryFieldHeat();
	HeatSim::FHeat Back;
	std::string Problem;
	std::string Why;
	EXPECT_TRUE(RoundTrip(Heat, Back, Problem), "the heat loaded back: " + Problem);
	EXPECT_TRUE(SameHeat(Heat, Back, &Why), "everything came back bit for bit (first difference: " + Why + ")");
	EXPECT_TRUE(HeatSim::NoticedMask(Back) == HeatSim::NoticedMask(Heat), "the causes noticed so far are the same, so the dialogue doesn't repeat a first time");
}

SIM_TEST("a played week of heat comes back exactly, and so does a brand new run's")
{
	const HeatSim::FHeat Played = PlayedHeat(9, 77);
	EXPECT_TRUE(Played.MarkCount > 50, "the week left plenty of marks (" + std::to_string(Played.MarkCount) + ")");
	EXPECT_TRUE(Played.OnceFired != 0 && Played.HighestLevel > 0, "a once-only warning fired and heat rose past Calm");
	EXPECT_TRUE(HeatSim::NoticedMask(Played) != 0 && Played.Today.Visitors > 0, "the case file and today's log have entries");

	HeatSim::FHeat Back;
	std::string Problem;
	std::string Why;
	EXPECT_TRUE(RoundTrip(Played, Back, Problem) && SameHeat(Played, Back, &Why), "a played week came back exactly: " + Problem + Why);

	const HeatSim::FHeat Fresh = HeatSim::NewHeat(Demo(), 5);
	EXPECT_TRUE(RoundTrip(Fresh, Back, Problem) && SameHeat(Fresh, Back, &Why), "a new run came back exactly: " + Problem + Why);

	// How big the save gets: about 50 bytes a mark.
	FHeatSave Home;
	Home.Heat = Played;
	const std::size_t Bytes = WriteHeat(Home, LevelNames()).Payload.size();
	EXPECT_TRUE(Bytes < 80u * static_cast<std::size_t>(Played.MarkCount) + 2048u, "the heat section stays small: " + std::to_string(Bytes) + " bytes for "
		+ std::to_string(Played.MarkCount) + " marks");
}

SIM_TEST("heat saved and loaded every few hours plays out exactly like heat that never was: same patrols, knocks and inspections")
{
	int Responses = 0;
	int Inspections = 0;
	int Knocks = 0;
	for (const std::uint64_t Seed : { 1ull, 2ull, 3ull })
	{
		for (const int SaveEvery : { 1, 5, 11 })
		{
			HeatSim::FHeat Straight = HeatSim::NewHeat(Demo(), Seed);
			HeatSim::FHeat Reloaded = Straight;
			FMemoryStorage Disk;
			bool bSame = true;
			int FirstDifferentHour = -1;
			std::string Problem;
			const int Hours = 24 * HeatSim::HoursPerDay;
			for (int Hour = 0; Hour < Hours; ++Hour)
			{
				const FHourLog A = PlayScriptedHour(Straight, Demo());
				const FHourLog B = PlayScriptedHour(Reloaded, Demo());
				if (bSame && !SameHour(A, B))
				{
					bSame = false;
					FirstDifferentHour = Hour;
				}
				Responses += A.Report.Response != EResponse::None ? 1 : 0;
				Inspections += A.Inspection >= 0 ? 1 : 0;
				Knocks += A.Knock >= 0 ? 1 : 0;
				if (Hour % SaveEvery == 0)
				{
					Reloaded = SaveAndLoadHeat(Reloaded, Disk, Problem);
				}
			}
			std::string Why;
			EXPECT_TRUE(bSame, "seed " + std::to_string(Seed) + ", saved every " + std::to_string(SaveEvery) + " hours: the runs split at hour "
				+ std::to_string(FirstDifferentHour));
			EXPECT_TRUE(SameHeat(Straight, Reloaded, &Why), "and end in the same state (first difference: " + Why + ")");
		}
	}
	// The script must really reach the parts of the model that use the saved state.
	EXPECT_TRUE(Responses > 20 && Inspections > 0 && Knocks > 0, "the runs had responses (" + std::to_string(Responses) + "), inspections ("
		+ std::to_string(Inspections) + ") and knocks (" + std::to_string(Knocks) + ")");
}

SIM_TEST("heat started part way through a run is hour for hour the heat of a run where nothing happened until then")
{
	const std::int64_t Day5 = 4 * HeatSim::MinutesPerDay;
	// The table's own wake-up hour, and two that a retuned table could hold: midnight and late at night.
	for (const int WakeUpHour : { Demo().Rules.WakeUpHour, 0, 22 })
	{
		HeatSim::FData Data = Demo();
		Data.Rules.WakeUpHour = WakeUpHour;
		// Midnight, the small hours, the wake-up hour, an afternoon and the last minute of the day.
		for (const std::int64_t Now : { Day5, Day5 + 3 * 60, Day5 + WakeUpHour * 60, Day5 + 14 * 60 + 37, Day5 + 23 * 60 + 59 })
		{
			HeatSim::FHeat FromDayOne = HeatSim::NewHeat(Data, 11);
			while (FromDayOne.Minute + HeatSim::MinutesPerHour <= Now)
			{
				HeatSim::AdvanceGameHour(FromDayOne, Data, {});
			}
			HeatSim::FHeat Late = HeatWhenMissing(Data, 11, Now);
			std::string Why;
			const std::string When = "waking at " + std::to_string(WakeUpHour) + ", started at minute " + std::to_string(Now);
			EXPECT_TRUE(SameHeat(FromDayOne, Late, &Why), When + " (first difference: " + Why + ")");

			bool bSame = true;
			for (int Hour = 0; bSame && Hour < 10 * HeatSim::HoursPerDay; ++Hour)
			{
				const FHourLog A = PlayScriptedHour(FromDayOne, Data);
				const FHourLog B = PlayScriptedHour(Late, Data);
				bSame = SameHour(A, B);
			}
			EXPECT_TRUE(bSame && SameHeat(FromDayOne, Late, &Why), When + ": and the ten days after play the same");
		}
	}
}

SIM_TEST("a save with no heat gets heat at the save's clock, and that heat saves and loads")
{
	const std::int64_t Now = 4 * HeatSim::MinutesPerDay + 23 * 60 + 15;
	const HeatSim::FHeat Heat = HeatWhenMissing(Demo(), 7, Now);
	std::string Why;
	EXPECT_TRUE(SameHeat(Heat, HeatSim::NewHeat(Demo(), 7, Now), &Why), "it is the model's heat for that time (first difference: " + Why + ")");
	EXPECT_TRUE(Heat.Minute == Now - 15 && Heat.Today.Day == 5, "on day 5 at 23:00, not at minute " + std::to_string(Heat.Minute));

	// Whatever the clock says, the save code must be able to read back what it was given.
	for (const std::int64_t Clock : { Now, std::int64_t{ -5 }, std::numeric_limits<std::int64_t>::max() })
	{
		const HeatSim::FHeat Started = HeatWhenMissing(Demo(), 7, Clock);
		HeatSim::FHeat Back;
		std::string Problem;
		EXPECT_TRUE(RoundTrip(Started, Back, Problem), "asked for minute " + std::to_string(Clock) + ": " + Problem);
		EXPECT_TRUE(SameHeat(Started, Back, &Why), "and comes back the same (first difference: " + Why + ")");
	}
}

SIM_TEST("a reload during an announced inspection keeps its day and hour, and a reload past it still brings the inspector")
{
	HeatSim::FHeat Heat = HeatSim::NewHeat(Demo(), 9);
	// Play until the notice goes up.
	for (int Hour = 0; Hour < 30 * HeatSim::HoursPerDay && Heat.InspectionAtMinute == 0; ++Hour)
	{
		PlayScriptedHour(Heat, Demo());
	}
	EXPECT_TRUE(Heat.InspectionAtMinute != 0, "the scripted grow got an inspection notice");
	HeatSim::FHeat Back;
	std::string Problem;
	EXPECT_TRUE(RoundTrip(Heat, Back, Problem), "loaded: " + Problem);
	EXPECT_TRUE(HeatSim::InspectionDay(Back) == HeatSim::InspectionDay(Heat) && Back.InspectionAtMinute == Heat.InspectionAtMinute,
		"the notice still names day " + std::to_string(HeatSim::InspectionDay(Heat)));

	// A save made after the inspection's hour, before the visit was played.
	Back.Minute = Back.InspectionAtMinute + 3 * 60;
	HeatSim::FHeat Late;
	EXPECT_TRUE(RoundTrip(Back, Late, Problem) && HeatSim::InspectionDue(Late), "after a reload past the hour the inspection is still due");
}

// ---------------------------------------------------------------------------
// Names, not positions
// ---------------------------------------------------------------------------

SIM_TEST("levels are saved by name: new or reordered DT_HeatLevels rows keep the warnings that happened and the highest level")
{
	HeatSim::FHeat Heat = HeatSim::NewHeat(Demo(), 1);
	Heat.OnceFired = 1u << LevelNamed("Talked");
	Heat.HighestLevel = LevelNamed("Watched");
	Heat.LastLevel = LevelNamed("Talked");

	// A designer adds a level between Noticed and Talked.
	std::vector<std::string> Changed = LevelNames();
	Changed.insert(Changed.begin() + LevelNamed("Talked"), "Whispers");
	HeatSim::FHeat Back;
	std::string Problem;
	EXPECT_TRUE(RoundTrip(Heat, Back, Problem, LevelNames(), Changed), "loaded with the new level: " + Problem);
	EXPECT_TRUE(Back.OnceFired == 1u << (LevelNamed("Talked") + 1), "the inspection notice is still marked as having happened, one place further down");
	EXPECT_TRUE(Back.HighestLevel == LevelNamed("Watched") + 1, "the highest level is still Watched");
	EXPECT_TRUE(Back.LastLevel == LevelNamed("Talked") + 1, "and the last report's is still Talked");

	// A designer removes Watched and Talked.
	std::vector<std::string> Fewer;
	for (const std::string& Name : LevelNames())
	{
		if (Name != "Watched" && Name != "Talked")
		{
			Fewer.push_back(Name);
		}
	}
	EXPECT_TRUE(RoundTrip(Heat, Back, Problem, LevelNames(), Fewer), "loaded without those levels: " + Problem);
	EXPECT_TRUE(Back.OnceFired == 0 && Back.HighestLevel == -1, "a removed level is forgotten, and the highest level rises again from the next hour");
	EXPECT_TRUE(Back.LastLevel == -1, "so is the last report's");
	const HeatSim::FHourReport Next = HeatSim::AdvanceGameHour(Back, Demo(), {});
	EXPECT_TRUE(Back.HighestLevel >= 0, "one hour later the highest level is back");
	EXPECT_TRUE(Next.PreviousLevel == Next.Level && Back.LastLevel == Next.Level, "and the hour's report invents no change of level");
}

SIM_TEST("levels are found again even when Unreal spells their names with other capitals")
{
	// Unreal's names ignore capitals, and a packaged game may give them back in others.
	HeatSim::FHeat Heat = HeatSim::NewHeat(Demo(), 1);
	Heat.OnceFired = 1u << LevelNamed("Talked");
	Heat.HighestLevel = LevelNamed("Watched");
	std::vector<std::string> Shouted = LevelNames();
	for (std::string& Name : Shouted)
	{
		for (char& Letter : Name)
		{
			Letter = Letter >= 'a' && Letter <= 'z' ? static_cast<char>(Letter - 'a' + 'A') : Letter;
		}
	}

	HeatSim::FHeat Back;
	std::string Problem;
	EXPECT_TRUE(RoundTrip(Heat, Back, Problem, LevelNames(), Shouted), "loaded with other capitals: " + Problem);
	EXPECT_TRUE(Back.OnceFired == Heat.OnceFired, "a warning that happened once doesn't come a second time");
	EXPECT_TRUE(Back.HighestLevel == Heat.HighestLevel, "the highest level is still Watched");
}

SIM_TEST("an event the game no longer has is left out of the loaded heat, and everything else still loads")
{
	const HeatSim::FHeat Heat = PlayedHeat(5, 3);
	FHeatSave Home;
	Home.RulesRow = "Demo";
	Home.Heat = Heat;
	FSection Saved = WriteHeat(Home, LevelNames());
	// As if a later version of the game had renamed SaleAtDoor: the save holds a name it doesn't know.
	EXPECT_TRUE(ReplaceText(Saved.Payload, "SaleAtDoor", "SaleAtGate") > 0, "the save names SaleAtDoor");

	FHeatSave Back;
	std::string Problem;
	EXPECT_TRUE(ReadHeat(Saved, LevelNames(), Back, Problem), "the heat still loads: " + Problem);
	int SaleMarks = 0;
	for (int Index = 0; Index < Heat.MarkCount; ++Index)
	{
		SaleMarks += Heat.Marks[Index].Event == EHeatEvent::SaleAtDoor ? 1 : 0;
	}
	const int Sale = static_cast<int>(EHeatEvent::SaleAtDoor);
	EXPECT_TRUE(SaleMarks > 0 && Back.Heat.MarkCount == Heat.MarkCount - SaleMarks, "only the sale marks are gone");
	EXPECT_TRUE(Back.Heat.LifetimeAdded[Sale] == 0.f && Back.Heat.Today.Added[Sale] == 0.f, "and the sale's lines in the case file and today's log");
	const int Smell = static_cast<int>(EHeatEvent::SmellLeak);
	EXPECT_TRUE(SameBits(Back.Heat.LifetimeAdded[Smell], Heat.LifetimeAdded[Smell]) && Back.Heat.RandomState == Heat.RandomState, "the rest is untouched");
}

// ---------------------------------------------------------------------------
// Damage and versions
// ---------------------------------------------------------------------------

SIM_TEST("heat with broken numbers is refused, and the heat already loaded stays as it was")
{
	const HeatSim::FHeat Good = PlayedHeat(3, 4);
	std::string Problem;
	const auto Refused = [&](HeatSim::FHeat Broken, const std::string& What)
	{
		FHeatSave Home;
		Home.Heat = Broken;
		FHeatSave Out;
		Out.RulesRow = "untouched";
		Out.Heat = Good;
		Problem.clear();
		const bool bLoaded = ReadHeat(WriteHeat(Home, LevelNames()), LevelNames(), Out, Problem);
		EXPECT_TRUE(!bLoaded && !Problem.empty(), What + " is refused");
		EXPECT_TRUE(Out.RulesRow == "untouched" && SameHeat(Out.Heat, Good), What + ": nothing was changed");
	};
	HeatSim::FHeat Broken = Good;
	Broken.Marks[0].Heat = std::numeric_limits<float>::quiet_NaN();
	Refused(Broken, "a mark that isn't a number");
	Broken = Good;
	Broken.Marks[1].Heat = -2.f;
	Refused(Broken, "a mark with negative heat");
	Broken = Good;
	Broken.Marks[2].AddedAtMinute = Good.Minute + 60;
	Refused(Broken, "a mark from after the time the heat reached");
	Broken = Good;
	Broken.Minute = -60;
	Refused(Broken, "a time before the run started");
	Broken = Good;
	Broken.LifetimeAdded[3] = std::numeric_limits<float>::infinity();
	Refused(Broken, "an endless case-file entry");
	Broken = Good;
	Broken.Today.Added[4] = std::numeric_limits<float>::quiet_NaN();
	Refused(Broken, "a broken heat in today's log");
	Broken = Good;
	Broken.Today.Visitors = -1;
	Refused(Broken, "a negative visitor count");
	Broken = Good;
	Broken.InspectionAtMinute = -5;
	Refused(Broken, "an inspection before the run started");

	Broken = Good;
	Broken.Minute = std::numeric_limits<std::int64_t>::max();
	Refused(Broken, "a time that would overflow on the next hour");
	Broken = Good;
	Broken.InspectionAtMinute = std::numeric_limits<std::int64_t>::max();
	Refused(Broken, "an inspection at the end of time");
	Broken = Good;
	Broken.Today.Visitors = std::numeric_limits<int>::max();
	Refused(Broken, "a visitor count that would overflow on the next knock");
	Broken = Good;
	Broken.Today.Day = std::numeric_limits<int>::max();
	Refused(Broken, "a day at the end of time");
	Broken = Good;
	Broken.Marks[0].Heat = 3.4e38f;
	Refused(Broken, "a mark whose heat would add up to endless");

	FSection Empty;
	Empty.Version = HeatVersion;
	FHeatSave Out;
	EXPECT_TRUE(!ReadHeat(Empty, LevelNames(), Out, Problem), "a heat section with no heat model in it is refused");
}

SIM_TEST("damaged heat bytes never crash the game or load broken numbers")
{
	const HeatSim::FHeat Heat = PlayedHeat(6, 8);
	FHeatSave Home;
	Home.RulesRow = "Demo";
	Home.Heat = Heat;
	const FSection Saved = WriteHeat(Home, LevelNames());

	int Loaded = 0;
	int Tries = 0;
	bool bAllSane = true;
	const auto Check = [&](const FSection& Damaged)
	{
		++Tries;
		FHeatSave Out;
		std::string Problem;
		if (ReadHeat(Damaged, LevelNames(), Out, Problem))
		{
			++Loaded;
			bool bSane = AllFinite(Out.Heat);
			// A loaded heat must also keep playing without breaking.
			for (int Hour = 0; bSane && Hour < 30; ++Hour)
			{
				bSane = std::isfinite(PlayScriptedHour(Out.Heat, Demo()).HeatAfter) && AllFinite(Out.Heat);
			}
			bAllSane = bAllSane && bSane;
		}
	};
	// Cut short at every length.
	for (std::size_t Length = 0; Length < Saved.Payload.size(); Length += 7)
	{
		FSection Cut = Saved;
		Cut.Payload.resize(Length);
		Check(Cut);
	}
	// Random bytes changed. The file's own checksum catches this on disk; this is the second line.
	std::uint64_t State = 0xC0FFEEull;
	for (int Round = 0; Round < 3000; ++Round)
	{
		FSection Flipped = Saved;
		for (int Change = 0; Change < 3; ++Change)
		{
			State = State * 6364136223846793005ull + 1442695040888963407ull;
			const std::size_t At = static_cast<std::size_t>((State >> 33) % Flipped.Payload.size());
			Flipped.Payload[At] = static_cast<std::uint8_t>(State >> 24);
		}
		Check(Flipped);
	}
	EXPECT_TRUE(bAllSane, "every damaged copy that loaded holds real numbers and keeps playing (" + std::to_string(Loaded) + " of "
		+ std::to_string(Tries) + " loaded)");
}

SIM_TEST("heat saved by a newer version of the game is refused, and so is the whole save that holds it")
{
	FHeatSave Home;
	Home.Heat = HeatSim::NewHeat(Demo(), 1);
	FSection Newer = WriteHeat(Home, LevelNames());
	Newer.Version = HeatVersion + 1;
	FHeatSave Out;
	std::string Problem;
	EXPECT_TRUE(!ReadHeat(Newer, LevelNames(), Out, Problem) && Problem.find("newer") != std::string::npos, "the section is refused: " + Problem);

	FSections Save;
	Save[FSectionId{ Section::Heat, DemoHomeSaveKey }] = Newer;
	EXPECT_TRUE(CurrentVersionOf(Section::Heat) == HeatVersion, "the version check knows heat");
	EXPECT_TRUE(!CheckVersions(Save, Problem), "the save as a whole is refused, so nothing writes over it");
}

// ---------------------------------------------------------------------------
// Saves must never break
// ---------------------------------------------------------------------------

SIM_TEST("the heat save in Tests/Fixtures/HeatVersion1 still loads (saves must never break)")
{
	// Made by the first version of the heat save code. It must keep loading, with
	// these exact values, in every later version of the game. Never change or
	// regenerate it: when the heat section's version goes up, add a new fixture
	// beside it and keep this test.
	const std::string Folder = RepoRoot() + "/Plugins/FeloniousSim/Tests/Fixtures/HeatVersion1/";
	FMemoryStorage Disk;
	bool bRead = false;
	Disk.Files["Run.fasave"] = SimTest::ReadHexFile(Folder + "Run.fasave.hex", bRead);
	EXPECT_TRUE(bRead, "the fixture file was found in " + Folder);

	FLoadReport Report;
	const FSections Loaded = SimTest::Reopen(Disk, &Report);
	EXPECT_TRUE(Report.bLoaded && Report.Problem.empty() && Report.Notes.empty(), "the save loads cleanly: " + Report.Problem);
	const auto It = Loaded.find(FSectionId{ Section::Heat, "Home" });
	FHeatSave Home;
	std::string Problem;
	EXPECT_TRUE(It != Loaded.end() && ReadHeat(It->second, LevelNames(), Home, Problem), "the heat loads: " + Problem);

	const HeatSim::FHeat& Heat = Home.Heat;
	EXPECT_TRUE(Home.RulesRow == "Demo" && Heat.Minute == 12960, "Demo rules, at midnight starting day 10");
	EXPECT_TRUE(Heat.RandomState == 0x8F3A2B1C4D5E6F70ull, "the random stream");
	EXPECT_TRUE(Heat.MarkCount == 3, "three marks");
	EXPECT_TRUE(Heat.Marks[0].Event == EHeatEvent::SmellLeak && Heat.Marks[0].Heat == 1.25f && Heat.Marks[0].AddedAtMinute == 12000, "the first mark: smell");
	EXPECT_TRUE(Heat.Marks[1].Event == EHeatEvent::UndercoverSale && Heat.Marks[1].Heat == 18.5f && Heat.Marks[1].AddedAtMinute == 12500, "the second: the undercover sale");
	EXPECT_TRUE(Heat.Marks[2].Event == EHeatEvent::NoiseHour && Heat.Marks[2].Heat == 0.333333343f && Heat.Marks[2].AddedAtMinute == 12900, "the third: noise at night");
	EXPECT_TRUE(Heat.OnceFired == 1u << LevelNamed("Talked") && Heat.HighestLevel == LevelNamed("Watched"), "the inspection notice happened, and heat reached Watched");
	EXPECT_TRUE(Heat.LastLevel == -1, "no level of the last report: that save is from before heat remembered it");
	HeatSim::FHeat Next = Heat;
	const int Now = HeatSim::LevelFor(HeatSim::HeatNow(Heat, Demo()), Demo());
	EXPECT_TRUE(HeatSim::AdvanceGameHour(Next, Demo(), {}).PreviousLevel == Now, "so its first hour goes by the heat it loaded with");
	EXPECT_TRUE(Heat.Today.Day == 9 && Heat.Today.StartHeat == 41.75f && Heat.Today.Visitors == 4, "today's log: day 9, its starting heat and visitors");
	EXPECT_TRUE(Heat.Today.ResponseCount == 1 && Heat.Today.Responses[0] == EResponse::PatrolSlowsDown, "today a patrol slowed down");
	EXPECT_TRUE(Heat.Today.Added[static_cast<int>(EHeatEvent::UndercoverSale)] == 18.5f, "today's heat from the undercover sale");
	EXPECT_TRUE(Heat.LifetimeAdded[static_cast<int>(EHeatEvent::SmellLeak)] == 140.5f
		&& Heat.LifetimeAdded[static_cast<int>(EHeatEvent::SaleAtDoor)] == 36.f, "the case file");
	EXPECT_TRUE(Heat.InspectionAtMinute == 15240, "the inspection announced for 14:00 on day 11");
}
