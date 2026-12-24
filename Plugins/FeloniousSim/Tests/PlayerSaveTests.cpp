// Automated tests for saving and loading a player's own state: their skills, the
// recipes they learned and their Nerve and recipe notebook (section 50, docs/design/progression.md). Run them with: bash Tools/test-sim.sh
//
// What they check:
//   - every skill and every one of today's repeat counts comes back exactly as it
//     was saved, bit for bit, and each player of a run comes back as themselves;
//   - a hundred days of practice saved and reloaded every few hours grows every
//     skill bit for bit like practice that never was, rust and lessons included;
//   - skills and counts are saved by row name, so changed tables keep them right;
//   - learned recipes stay learned, through every reload and past a table that lost their row;
//   - so does the recipe notebook, and bags made from it come out the same after a reload;
//   - a rattled player is just as rattled after a reload, and settles just the same;
//   - damaged sections never load broken numbers, and newer ones are refused;
//   - the save in Tests/Fixtures/PlayerVersion1 still loads (saves must never break).

#include "CraftData.h"
#include "NerveData.h"
#include "RecipeLearningData.h"
#include "SaveCoverageLists.h"
#include "SaveTestStorage.h"
#include "SkillData.h"
#include "TestFramework.h"

#include "Crafting/RecipeLearning.h"
#include "Crafting/RecipeNotebook.h"
#include "Nerve/NerveModel.h"
#include "Progression/SkillModel.h"
#include "Saving/PlayerSaveSections.h"
#include "Saving/SaveFields.h"
#include "Saving/SaveSections.h"
#include "Saving/SaveStore.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <string>
#include <vector>

using namespace SaveSim;
using SimTest::FMemoryStorage;
using SimTest::SameBits;

namespace
{
	std::string RepoRoot()
	{
		const char* FromEnvironment = std::getenv("SIM_REPO_ROOT");
		return FromEnvironment ? FromEnvironment : ".";
	}

	// The finished game's rows, so every kind of practice is in play.
	SimTest::FSkillDataLoad LoadFull(const char* RulesRow)
	{
		SkillSim::FContent Content;
		Content.Release = SkillSim::ERelease::Later;
		return SimTest::LoadSkillData(RepoRoot() + "/Data", RulesRow, Content);
	}

	const SkillSim::FData& Standard()
	{
		static const SimTest::FSkillDataLoad Loaded = LoadFull("Standard");
		return Loaded.Data;
	}

	const SkillSim::FData& Hardcore()
	{
		static const SimTest::FSkillDataLoad Loaded = LoadFull("Hardcore");
		return Loaded.Data;
	}

	// Version one's own row: skills switched off.
	const SkillSim::FData& VersionOne()
	{
		static const SimTest::FSkillDataLoad Loaded = SimTest::LoadSkillDataForPreset(RepoRoot() + "/Data", "VersionOne");
		return Loaded.Data;
	}

	bool SameSkills(const SkillSim::FSkills& A, const SkillSim::FSkills& B)
	{
		return std::memcmp(&A, &B, sizeof(A)) == 0;
	}

	bool SamePractice(const SkillSim::FPractices& A, const SkillSim::FPractices& B)
	{
		if (A.size() != B.size())
		{
			return false;
		}
		for (std::size_t Index = 0; Index < A.size(); ++Index)
		{
			if (A[Index].Skill != B[Index].Skill || !SameBits(A[Index].Xp, B[Index].Xp) || A[Index].LevelBefore != B[Index].LevelBefore
				|| A[Index].LevelAfter != B[Index].LevelAfter)
			{
				return false;
			}
		}
		return true;
	}

	std::size_t CountedSources(const SkillSim::FData& Data)
	{
		return std::min(Data.Sources.size(), static_cast<std::size_t>(SkillSim::MaxSources));
	}

	int SourceIndex(const SkillSim::FData& Data, const std::string& Name)
	{
		for (std::size_t Index = 0; Index < Data.Sources.size(); ++Index)
		{
			if (Data.Sources[Index].Name == Name)
			{
				return static_cast<int>(Index);
			}
		}
		return -1;
	}

	// Skills with awkward bits everywhere: odd fractions, every lesson count, and a
	// count on most sources, the last one included.
	SkillSim::FSkills OddSkills(const SkillSim::FData& Data)
	{
		SkillSim::FSkills Skills;
		for (int Index = 0; Index < SkillSim::SkillCount; ++Index)
		{
			SkillSim::FSkillState& State = Skills.Skills[Index];
			State.Xp = std::nextafter(37.3f * static_cast<float>(Index * Index) + 0.1f, 1e9f);
			State.Lessons = Index % 4;
			State.LastPracticeDay = Index == 3 ? 0 : 3 * Index + 1;
		}
		Skills.Skills[5].Xp = std::numeric_limits<float>::denorm_min();
		Skills.Day = 42;
		for (std::size_t Index = 0; Index < CountedSources(Data); ++Index)
		{
			Skills.DoneToday[Index] = static_cast<int>((Index * 7) % 5);
		}
		Skills.DoneToday[CountedSources(Data) - 1] = 9;
		return Skills;
	}

	bool RoundTrip(const SkillSim::FSkills& Skills, const SkillSim::FData& Data, SkillSim::FSkills& Out, std::string& Problem)
	{
		FPlayerSave Player;
		Player.Skills = Skills;
		FPlayerSave Back;
		const bool bRead = ReadPlayer(WritePlayer(Player, Data), Data, Back, Problem);
		Out = Back.Skills;
		return bRead;
	}

	std::uint64_t Next(std::uint64_t& State)
	{
		State = State * 6364136223846793005ull + 1442695040888963407ull;
		return State >> 33;
	}

	// One in-game hour of scripted play: up to five pieces of work drawn from every kind of
	// practice in the tables. Half of them are watering and checking the plant, so those
	// pass RepeatsBeforeFalloff most days and today's repeat counts matter.
	// Days 40 to 61 are three weeks away from the work, long enough for Hardcore's rust,
	// and day 70 ends a short sentence served in the prison kitchen.
	void PlayHour(SkillSim::FSkills& Skills, const SkillSim::FData& Data, std::uint64_t& Random, SkillSim::FMinute Minute,
		SkillSim::FPractices& Out)
	{
		using namespace SkillSim;
		AdvanceTo(Skills, Data, Minute);
		const SkillSim::FMinute Day = Minute / SkillSim::MinutesPerDay + 1;
		if (Day >= 40 && Day < 62)
		{
			return;
		}
		if (Minute == (70 - 1) * SkillSim::MinutesPerDay + 9 * 60 + 30)
		{
			ServeSentence(Skills, Data, "PrisonKitchen", 0.25f, false, Minute, Out);
		}
		const std::size_t Count = Data.Sources.size();
		const int Chores[2] = { SourceIndex(Data, "Hort_Water"), SourceIndex(Data, "Hort_Check") };
		const bool bChores = Chores[0] >= 0 && Chores[1] >= 0;
		const int Pieces = static_cast<int>(Next(Random) % 6);
		for (int Piece = 0; Piece < Pieces; ++Piece)
		{
			const FSource& Row = bChores && Next(Random) % 2 == 0 ? Data.Sources[static_cast<std::size_t>(Chores[Next(Random) % 2])]
				: Data.Sources[Next(Random) % Count];
			switch (Row.Kind)
			{
			case EXpKind::Event:
				PracticeEvent(Skills, Data, Row.Source.c_str(), Minute, Out);
				break;
			case EXpKind::Recipe:
				PracticeRecipe(Skills, Data, Row.Source.c_str(), 2.f + static_cast<float>(Next(Random) % 100) / 10.f, Minute, Out);
				break;
			case EXpKind::Study:
				Study(Skills, Data, Row.Source.c_str(), 1.f, Row.bInside, Minute, Out);
				break;
			case EXpKind::Lesson:
				if (Next(Random) % 20 == 0)
				{
					TakeLesson(Skills, Data, Row.Source.c_str(), Minute, Out);
				}
				break;
			case EXpKind::Teach:
				Teach(Skills, Data, Row.Source.c_str(), static_cast<ESkill>(Next(Random) % SkillCount), Minute, Out);
				break;
			default:
				break;
			}
		}
	}

	enum class EReload
	{
		Never,
		Exact,          // through the save, as the game will
		ForgetsCounts,  // a broken reload that loses today's repeat counts, to show the test can tell
	};

	struct FHundredDays
	{
		SkillSim::FSkills Skills;
		SkillSim::FPractices Practice;
		int Reloads = 0;
		bool bRusted = false; // some skill lost practice between two hours
		std::vector<std::string> Problems;
	};

	FHundredDays PlayHundredDays(const SkillSim::FData& Data, std::uint64_t Seed, int SaveEveryHours, EReload Reload)
	{
		FHundredDays Run;
		std::uint64_t Random = Seed;
		for (SkillSim::FMinute Hour = 0; Hour < 100 * 24; ++Hour)
		{
			const SkillSim::FMinute Minute = Hour * 60 + 30;
			const SkillSim::FSkills Before = Run.Skills;
			PlayHour(Run.Skills, Data, Random, Minute, Run.Practice);
			for (int Index = 0; Index < SkillSim::SkillCount; ++Index)
			{
				Run.bRusted = Run.bRusted || Run.Skills.Skills[Index].Xp < Before.Skills[Index].Xp;
			}
			if (Reload != EReload::Never && (Hour + 1) % SaveEveryHours == 0)
			{
				SkillSim::FSkills Back;
				std::string Problem;
				if (!RoundTrip(Run.Skills, Data, Back, Problem))
				{
					Run.Problems.push_back("hour " + std::to_string(Hour) + ": " + Problem);
					continue;
				}
				if (Reload == EReload::ForgetsCounts)
				{
					std::fill(std::begin(Back.DoneToday), std::end(Back.DoneToday), 0);
				}
				Run.Skills = Back;
				Run.Reloads += 1;
			}
		}
		return Run;
	}

	float TotalXp(const SkillSim::FSkills& Skills)
	{
		float Total = 0.f;
		for (const SkillSim::FSkillState& State : Skills.Skills)
		{
			Total += State.Xp;
		}
		return Total;
	}

	// One skill entry written by hand, for names and numbers the writer never makes.
	// The tags are the section's own (PlayerSaveSections.cpp): Skills = 1 in the player;
	// Skill = 1, Day = 2 and Done = 3 in the skills; Name = 1, Xp = 2, Lessons = 3 and
	// LastPracticeDay = 4 in a skill; Source = 1 and Count = 2 in a count.
	FSection HandWritten(const std::vector<FFieldWriter>& SkillEntries, std::int32_t Day, const std::vector<FFieldWriter>& Counts)
	{
		FFieldWriter Model;
		for (const FFieldWriter& Entry : SkillEntries)
		{
			Model.WriteObject(1, Entry);
		}
		Model.WriteInt32(2, Day);
		for (const FFieldWriter& Entry : Counts)
		{
			Model.WriteObject(3, Entry);
		}
		FFieldWriter Player;
		Player.WriteObject(1, Model);
		FSection Out;
		Out.Version = PlayerVersion;
		Out.Payload = Player.TakeBytes();
		return Out;
	}

	FFieldWriter SkillEntry(const std::string& Name, float Xp, std::int32_t Lessons, std::int32_t LastPracticeDay)
	{
		FFieldWriter Entry;
		Entry.WriteString(1, Name);
		Entry.WriteFloat(2, Xp);
		Entry.WriteInt32(3, Lessons);
		Entry.WriteInt32(4, LastPracticeDay);
		return Entry;
	}

	FFieldWriter CountEntry(const std::string& Source, std::int32_t Count)
	{
		FFieldWriter Entry;
		Entry.WriteString(1, Source);
		Entry.WriteInt32(2, Count);
		return Entry;
	}

}

// ---------------------------------------------------------------------------
// Round trips
// ---------------------------------------------------------------------------

SIM_TEST("a player's skills and today's repeat counts come back exactly as they were saved, and untouched skills come back untouched")
{
	const SkillSim::FData& Data = Standard();
	EXPECT_TRUE(SkillSim::IsOn(Data) && Data.Sources.size() > 40, "the Standard row switches skills on, with every practice source");
	std::string Problem;
	const SkillSim::FSkills Odd = OddSkills(Data);
	SkillSim::FSkills Back;
	EXPECT_TRUE(RoundTrip(Odd, Data, Back, Problem), "the odd skills load: " + Problem);
	EXPECT_TRUE(SameSkills(Odd, Back), "every skill, the day and every count, bit for bit");

	const SkillSim::FSkills Untouched;
	Back = Odd;
	EXPECT_TRUE(RoundTrip(Untouched, Data, Back, Problem) && SameSkills(Back, SkillSim::FSkills()), "a new player comes back a new player");

	FSection Empty;
	Empty.Version = PlayerVersion;
	FPlayerSave FromEmpty;
	FromEmpty.Skills = Odd;
	EXPECT_TRUE(ReadPlayer(Empty, Data, FromEmpty, Problem) && SameSkills(FromEmpty.Skills, SkillSim::FSkills()),
		"a player section holding no skills is a player with untouched skills");

	// Two players in one run, each under their own save id, through the real save files.
	FMemoryStorage Disk;
	{
		FSaveStore Store(Disk, "Run");
		Store.Load(&CheckVersions);
		FPlayerSave Host;
		Host.Skills = Odd;
		FPlayerSave Guest;
		Guest.Skills.Skills[2].Xp = 12.5f;
		Guest.Skills.Day = 3;
		Store.Apply({ { { Section::Player, SoloPlayerSaveKey }, false, WritePlayer(Host, Data) },
			{ { Section::Player, "Guest2" }, false, WritePlayer(Guest, Data) } });
	}
	FLoadReport Report;
	const FSections Loaded = SimTest::Reopen(Disk, &Report);
	EXPECT_TRUE(Report.bLoaded && Report.Problem.empty(), "the save loads: " + Report.Problem);
	const auto HostIt = Loaded.find(FSectionId{ Section::Player, SoloPlayerSaveKey });
	const auto GuestIt = Loaded.find(FSectionId{ Section::Player, "Guest2" });
	FPlayerSave Host;
	FPlayerSave Guest;
	EXPECT_TRUE(HostIt != Loaded.end() && ReadPlayer(HostIt->second, Data, Host, Problem) && SameSkills(Host.Skills, Odd), "the host is the host");
	EXPECT_TRUE(GuestIt != Loaded.end() && ReadPlayer(GuestIt->second, Data, Guest, Problem) && Guest.Skills.Skills[2].Xp == 12.5f
		&& Guest.Skills.Day == 3 && TotalXp(Guest.Skills) == 12.5f, "and the guest is the guest");
}

SIM_TEST("a hundred days of practice saved and reloaded every 1, 5, 11 or 24 hours grows every skill bit for bit like practice that never was")
{
	for (const SkillSim::FData* Data : { &Standard(), &Hardcore() })
	{
		const char* Preset = Data == &Standard() ? "Standard" : "Hardcore";
		for (std::uint64_t Seed = 1; Seed <= 3; ++Seed)
		{
			const FHundredDays Straight = PlayHundredDays(*Data, Seed, 1, EReload::Never);
			EXPECT_GT(TotalXp(Straight.Skills), 100.f, std::string(Preset) + ": the hundred days grew skills");
			if (Data == &Hardcore())
			{
				EXPECT_TRUE(Straight.bRusted, "Hardcore's rust set in during the weeks away");
			}
			for (const int Every : { 1, 5, 11, 24 })
			{
				const FHundredDays Reloaded = PlayHundredDays(*Data, Seed, Every, EReload::Exact);
				for (const std::string& Problem : Reloaded.Problems)
				{
					EXPECT_TRUE(false, Problem);
				}
				const std::string Name = std::string(Preset) + " seed " + std::to_string(Seed) + ", every " + std::to_string(Every) + " h";
				EXPECT_GE(Reloaded.Reloads, 2400 / Every, Name + ": reloaded all along");
				EXPECT_TRUE(SameSkills(Straight.Skills, Reloaded.Skills), Name + ": every skill ends the same, bit for bit");
				EXPECT_TRUE(SamePractice(Straight.Practice, Reloaded.Practice), Name + ": every piece of practice was worth the same");
			}
		}
	}
	// The check above isn't blind: a reload that forgot today's repeat counts would hand
	// out full practice again for chores already done today.
	const FHundredDays Straight = PlayHundredDays(Standard(), 1, 1, EReload::Never);
	const FHundredDays Forgetful = PlayHundredDays(Standard(), 1, 1, EReload::ForgetsCounts);
	EXPECT_TRUE(!SameSkills(Straight.Skills, Forgetful.Skills) && TotalXp(Forgetful.Skills) > TotalXp(Straight.Skills),
		"a reload that loses today's counts gives more practice, so the counts must be saved");
	std::printf("    100 days: %.0f practice in all, the same after every save and reload\n", static_cast<double>(TotalXp(Straight.Skills)));
}

SIM_TEST("skills switched off still load exactly as they were saved: a later build's skills are kept, not lost")
{
	const SkillSim::FData& Off = VersionOne();
	EXPECT_TRUE(!SkillSim::IsOn(Off), "version one's row switches skills off");
	SkillSim::FSkills Master;
	for (SkillSim::FSkillState& State : Master.Skills)
	{
		State.Xp = 1e6f;
		State.Lessons = 3;
		State.LastPracticeDay = 1;
	}
	Master.Day = 9;
	std::string Problem;
	SkillSim::FSkills Back;
	EXPECT_TRUE(RoundTrip(Master, Off, Back, Problem) && SameSkills(Master, Back), "a master's skills come back as they were: " + Problem);
}

// ---------------------------------------------------------------------------
// Names, not positions
// ---------------------------------------------------------------------------

SIM_TEST("skills and today's counts follow their row names when the tables are reordered or lose a row")
{
	const SkillSim::FData& Data = Standard();
	const SkillSim::FSkills Odd = OddSkills(Data);
	FPlayerSave Player;
	Player.Skills = Odd;
	const FSection Saved = WritePlayer(Player, Data);
	std::string Problem;

	// DT_SkillXp in the opposite order: every count still belongs to its row.
	SkillSim::FData Reversed = Data;
	std::reverse(Reversed.Sources.begin(), Reversed.Sources.end());
	FPlayerSave Back;
	EXPECT_TRUE(ReadPlayer(Saved, Reversed, Back, Problem), "the save loads with the rows reordered: " + Problem);
	bool bCountsFollow = true;
	for (std::size_t Index = 0; Index < CountedSources(Data); ++Index)
	{
		const int Now = SourceIndex(Reversed, Data.Sources[Index].Name);
		bCountsFollow = bCountsFollow && Now >= 0 && Back.Skills.DoneToday[Now] == Odd.DoneToday[Index];
	}
	EXPECT_TRUE(bCountsFollow, "each of today's counts is found by its row name");
	EXPECT_TRUE(std::memcmp(Back.Skills.Skills, Odd.Skills, sizeof(Odd.Skills)) == 0 && Back.Skills.Day == Odd.Day, "and the skills are untouched");

	// Unreal's names ignore capitals, and a packaged game may give them back in others.
	SkillSim::FData Shouted = Data;
	for (auto& Source : Shouted.Sources)
	{
		for (char& Letter : Source.Name)
		{
			Letter = Letter >= 'a' && Letter <= 'z' ? static_cast<char>(Letter - 'a' + 'A') : Letter;
		}
	}
	EXPECT_TRUE(ReadPlayer(Saved, Shouted, Back, Problem), "the save loads with other capitals in the names: " + Problem);
	EXPECT_TRUE(SameSkills(Odd, Back.Skills), "and every count is still found");

	// A row taken out of DT_SkillXp: its count is dropped, every other one kept.
	SkillSim::FData Shorter = Data;
	const std::string Gone = Shorter.Sources[1].Name;
	Shorter.Sources.erase(Shorter.Sources.begin() + 1);
	EXPECT_TRUE(Odd.DoneToday[1] > 0, "the row taken out had a count today");
	EXPECT_TRUE(ReadPlayer(Saved, Shorter, Back, Problem), "the save loads with a row gone: " + Problem);
	bool bOthersKept = true;
	for (std::size_t Index = 0; Index < CountedSources(Data); ++Index)
	{
		const int Now = SourceIndex(Shorter, Data.Sources[Index].Name);
		bOthersKept = bOthersKept && (Index == 1 ? Now < 0 : Now >= 0 && Back.Skills.DoneToday[Now] == Odd.DoneToday[Index]);
	}
	EXPECT_TRUE(bOthersKept, "the gone row's count (" + Gone + ") is dropped and every other count kept");

	// A skill or a source this build has never heard of is skipped, and the rest loads.
	const FSection Unknown = HandWritten({ SkillEntry("Juggling", 50.f, 1, 2), SkillEntry("Charm", 7.25f, 1, 4) }, 5,
		{ CountEntry("Juggle_Practice", 3), CountEntry(Data.Sources[0].Name, 2) });
	EXPECT_TRUE(ReadPlayer(Unknown, Data, Back, Problem), "a save with an unknown skill and source loads: " + Problem);
	const SkillSim::FSkillState& Charm = Back.Skills.Skills[static_cast<int>(SkillSim::ESkill::Charm)];
	EXPECT_TRUE(Charm.Xp == 7.25f && Charm.Lessons == 1 && Charm.LastPracticeDay == 4 && TotalXp(Back.Skills) == 7.25f,
		"Charm loads and Juggling is skipped");
	int Counted = 0;
	for (int Count : Back.Skills.DoneToday)
	{
		Counted += Count;
	}
	EXPECT_TRUE(Back.Skills.Day == 5 && Back.Skills.DoneToday[0] == 2 && Counted == 2, "the known count loads and the unknown one is skipped");
}

// ---------------------------------------------------------------------------
// Damage and versions
// ---------------------------------------------------------------------------

SIM_TEST("skills with broken numbers are refused, and what was loaded stays as it was")
{
	const SkillSim::FData& Data = Standard();
	const auto Refused = [&Data](const FSection& Broken, const std::string& What)
	{
		FPlayerSave Out;
		Out.Skills.Day = 77;
		std::string Problem;
		EXPECT_TRUE(!ReadPlayer(Broken, Data, Out, Problem) && !Problem.empty(), What + " is refused");
		EXPECT_TRUE(Out.Skills.Day == 77 && TotalXp(Out.Skills) == 0.f, What + ": nothing was changed");
	};
	const std::string Name = SkillSim::SkillNames[0];
	Refused(HandWritten({ SkillEntry(Name, std::numeric_limits<float>::quiet_NaN(), 0, 0) }, 1, {}), "practice that isn't a number");
	Refused(HandWritten({ SkillEntry(Name, std::numeric_limits<float>::infinity(), 0, 0) }, 1, {}), "endless practice");
	Refused(HandWritten({ SkillEntry(Name, -1.f, 0, 0) }, 1, {}), "negative practice");
	Refused(HandWritten({ SkillEntry(Name, 5.f, -1, 0) }, 1, {}), "a negative lesson count");
	Refused(HandWritten({ SkillEntry(Name, 5.f, 0, -3) }, 1, {}), "a last practice before the game began");
	Refused(HandWritten({ SkillEntry("", 5.f, 0, 0) }, 1, {}), "a skill with no name");
	Refused(HandWritten({}, -1, {}), "a day before the game began");
	Refused(HandWritten({}, 1, { CountEntry(Data.Sources[0].Name, -2) }), "a negative repeat count");
	Refused(HandWritten({}, 1, { CountEntry("", 2) }), "a repeat count with no row name");
	constexpr std::int32_t Highest = std::numeric_limits<std::int32_t>::max();
	Refused(HandWritten({ SkillEntry(Name, 3.4e38f, 0, 0) }, 1, {}), "practice that would add up to endless");
	Refused(HandWritten({ SkillEntry(Name, 5.f, Highest, 0) }, 1, {}), "a lesson count at the top of its range");
	Refused(HandWritten({ SkillEntry(Name, 5.f, 0, Highest) }, 1, {}), "a last practice at the end of time");
	Refused(HandWritten({}, Highest, {}), "a day at the end of time");
	Refused(HandWritten({}, 1, { CountEntry(Data.Sources[0].Name, Highest) }), "a repeat count at the top of its range");
}

SIM_TEST("learned recipes: closing the game after every event, or never, leaves the player knowing the same things")
{
	const SkillSim::FData& Data = Standard();
	const char* FromEnvironment = std::getenv("SIM_REPO_ROOT");
	const SimTest::FLearningData Table = SimTest::LoadLearningData(std::string(FromEnvironment ? FromEnvironment : ".") + "/Data");
	for (const std::string& Problem : Table.Problems)
	{
		EXPECT_TRUE(false, Problem);
	}
	std::vector<std::string> Happenings = { "Room.Window.Opened" }; // one that teaches nothing
	for (const CraftSim::FLesson& Lesson : Table.Rows)
	{
		if (!Lesson.Event.empty())
		{
			Happenings.push_back(Lesson.Event);
		}
	}
	EXPECT_TRUE(Happenings.size() >= 3, "the room and at least one person teach something");
	const auto Step = [&](FPlayerSave& Player, int Number, std::string& Log)
	{
		const std::string& Event = Happenings[static_cast<std::size_t>(Number * 7) % Happenings.size()];
		for (const CraftSim::FLesson* Lesson : CraftSim::LearnFromEvent(Player.Recipes, Table.Rows, Event.c_str(), Number * 95))
		{
			Log += "learned " + Lesson->Recipe + "; ";
		}
		for (const CraftSim::FLesson& Lesson : Table.Rows)
		{
			Log += CraftSim::Knows(Player.Recipes, Table.Rows, Lesson.Recipe.c_str()) ? "1" : "0";
		}
		for (const std::string& Recipe : CraftSim::TaughtBy(Player.Recipes, Table.Rows, "Plumber"))
		{
			Log += " the Plumber knows about " + Recipe;
		}
	};
	const auto Reload = [&Data](const FPlayerSave& In, FPlayerSave& Out)
	{
		std::string Problem;
		return ReadPlayer(WritePlayer(In, Data), Data, Out, Problem);
	};
	const std::string Different = SimTest::DiffersAfterReloads(FPlayerSave{}, 40, 1, Step, Reload);
	EXPECT_TRUE(Different.empty(), Different);

	// The rows can go or change their names: what was learned is still in the save, whole.
	FPlayerSave Player;
	Player.Recipes = { { "A_Recipe_From_The_Future", "Its_Lesson", 4321 } };
	FPlayerSave Back;
	EXPECT_TRUE(Reload(Player, Back) && SimTest::Difference(Player, Back).empty(), "a recipe this version doesn't have is kept for the one that does");
}

SIM_TEST("learned recipes: a player who learned none is saved in the same bytes as before there were any, and a broken recipe is refused")
{
	const SkillSim::FData& Data = Standard();
	FFieldWriter OnlySkills;
	FFieldWriter Model;
	WriteSkillsModel(Model, SkillSim::FSkills{}, Data);
	OnlySkills.WriteObject(1, Model);
	EXPECT_TRUE(WritePlayer(FPlayerSave{}, Data).Payload == OnlySkills.TakeBytes(), "nothing is added for no recipes");

	const auto Refused = [&Data](const CraftSim::FKnownRecipe& Broken, const std::string& What)
	{
		FPlayerSave Player;
		Player.Recipes = { { "Build_FloorStash", "FloorStash_Board", 100 }, Broken };
		FPlayerSave Out;
		Out.Skills.Day = 77;
		std::string Problem;
		EXPECT_TRUE(!ReadPlayer(WritePlayer(Player, Data), Data, Out, Problem) && !Problem.empty(), What + " is refused");
		EXPECT_TRUE(Out.Skills.Day == 77 && Out.Recipes.empty(), What + ": nothing was changed");
	};
	Refused({ "", "FloorStash_Board", 100 }, "a recipe with no name");
	Refused({ "Bag_Mylar", "Mylar_Plumber", -1 }, "a recipe learned before the game began");
	Refused({ "Bag_Mylar", "Mylar_Plumber", std::numeric_limits<std::int64_t>::max() }, "a recipe learned at the end of time");
}

SIM_TEST("Nerve: closing the game after every close call, or never, leaves the player's hands just as shaky")
{
	const SkillSim::FData& Data = Standard();
	const SimTest::FNerveDataLoad Nerve = SimTest::LoadNerveData(RepoRoot() + "/Data", "FullDemo", 2);
	EXPECT_TRUE(Nerve.Problems.empty() && Nerve.Data.bEnabled, "demo version 2 has Nerve");
	const auto Step = [&Nerve](FPlayerSave& Player, int Number, std::string& Log)
	{
		const NerveSim::FMinute Minute = Number * 25;
		if (Number % 9 == 0)
		{
			NerveSim::Feel(Player.Nerve, Nerve.Data, Number % 2 == 0 ? "Heat.Patrol.Slowed" : "Heat.Knock.Police", Minute, 1.25f);
		}
		if (Number % 13 == 12)
		{
			NerveSim::Sleep(Player.Nerve, Nerve.Data, Minute, Minute + 95);
		}
		Log += SimTest::Num(NerveSim::NerveAt(Player.Nerve, Nerve.Data, Minute)) + " " + SimTest::Num(NerveSim::SteadinessAt(Player.Nerve, Nerve.Data, Minute));
	};
	const auto Reload = [&Data](const FPlayerSave& In, FPlayerSave& Out)
	{
		std::string Problem;
		return ReadPlayer(WritePlayer(In, Data), Data, Out, Problem);
	};
	const std::string Different = SimTest::DiffersAfterReloads(FPlayerSave{}, 60, 1, Step, Reload);
	EXPECT_TRUE(Different.empty(), Different);
}

SIM_TEST("Nerve: a calm player is saved in the same bytes as before there was any, and broken numbers are refused")
{
	const SkillSim::FData& Data = Standard();
	FPlayerSave Calm;
	Calm.Recipes = { { "Build_FloorStash", "FloorStash_Board", 100 } };
	FPlayerSave Rattled = Calm;
	Rattled.Nerve = { 15.f, 40.f, 960 };
	const FSection Before = WritePlayer(Calm, Data);
	const FSection After = WritePlayer(Rattled, Data);
	EXPECT_GT(After.Payload.size(), Before.Payload.size(), "only a rattled player adds to the save");
	FFieldWriter OnlySkills;
	FFieldWriter Model;
	WriteSkillsModel(Model, SkillSim::FSkills{}, Data);
	OnlySkills.WriteObject(1, Model);
	EXPECT_TRUE(WritePlayer(FPlayerSave{}, Data).Payload == OnlySkills.TakeBytes(), "nothing is added for a calm one");
	FPlayerSave Back = Rattled;
	std::string Problem;
	EXPECT_TRUE(ReadPlayer(Before, Data, Back, Problem) && Back.Nerve == NerveSim::FNerve{}, "a save without it is a calm player");

	const auto Refused = [&Data](const NerveSim::FNerve& Broken, const std::string& What)
	{
		FPlayerSave Player;
		Player.Nerve = Broken;
		FPlayerSave Out;
		Out.Nerve = { 1.f, 2.f, 3 };
		std::string Why;
		EXPECT_TRUE(!ReadPlayer(WritePlayer(Player, Data), Data, Out, Why) && !Why.empty(), What + " is refused");
		EXPECT_TRUE(Out.Nerve == (NerveSim::FNerve{ 1.f, 2.f, 3 }), What + ": nothing was changed");
	};
	Refused({ std::numeric_limits<float>::quiet_NaN(), 0.f, 0 }, "Nerve that isn't a number");
	Refused({ 0.f, -5.f, 0 }, "a jolt below nothing");
	Refused({ 100.5f, 0.f, 0 }, "Nerve past the most there is");
	Refused({ 0.f, 100.5f, 0 }, "a jolt past the most there is");
	Refused({ 0.f, 5.f, -1 }, "a jolt from before the game began");
	Refused({ 0.f, 5.f, std::numeric_limits<std::int64_t>::max() }, "a jolt at the end of time");
}

SIM_TEST("notebook: closing the game after every craft, or never, leaves the same notes and the same bags made from them")
{
	const SkillSim::FData& Data = Standard();
	const SimTest::FCraftData Crafts = SimTest::LoadCraftData(RepoRoot() + "/Data");
	const CraftSim::FRules Rules = CraftSim::NotebookInVersion(Crafts.RulesFor("Demo", "Demo"), 4);
	const auto Step = [&](FPlayerSave& Player, int Number, std::string& Log)
	{
		const char* Recipe = Number % 3 == 0 ? "Trim_Hand" : "Bag_Zip";
		const CraftSim::FRecipe& Row = Crafts.Recipe(Recipe);
		CraftSim::FCraftResult Result;
		if (CraftSim::GoodOnesToGo(Player.Notebook, Rules, Recipe, Row) == 0 && Number % 4 != 0)
		{
			Result = CraftSim::CraftFromNotes(Player.Notebook, Rules, Recipe, Row, CraftSim::FCrafter{}, CraftSim::FCraftContext{});
			Log += "from the notes, finish " + std::to_string(Result.Finish) + "; ";
		}
		else
		{
			Result.Finish = 0.80f + 0.01f * static_cast<float>(Number * 7 % 20);
			Result.Grip = 0.90f + 0.01f * static_cast<float>(Number * 3 % 10);
		}
		CraftSim::WriteDown(Player.Notebook, Rules, Recipe, Result);
		Log += std::to_string(CraftSim::GoodOnesToGo(Player.Notebook, Rules, Recipe, Row)) + " to go";
	};
	const auto Reload = [&Data](const FPlayerSave& In, FPlayerSave& Out)
	{
		std::string Problem;
		return ReadPlayer(WritePlayer(In, Data), Data, Out, Problem);
	};
	const std::string Different = SimTest::DiffersAfterReloads(FPlayerSave{}, 60, 1, Step, Reload);
	EXPECT_TRUE(Different.empty(), Different);

	FPlayerSave Player;
	std::string Log;
	for (int Number = 0; Number < 60; ++Number)
	{
		Step(Player, Number, Log);
	}
	EXPECT_TRUE(Player.Notebook.size() == 2 && Player.Notebook[1].FromNotes > 5, "the run above did repeat from the notes");
}

SIM_TEST("notebook: an empty one is saved in the same bytes as before there was one, and a broken note is refused")
{
	const SkillSim::FData& Data = Standard();
	FFieldWriter OnlySkills;
	FFieldWriter Model;
	WriteSkillsModel(Model, SkillSim::FSkills{}, Data);
	OnlySkills.WriteObject(1, Model);
	EXPECT_TRUE(WritePlayer(FPlayerSave{}, Data).Payload == OnlySkills.TakeBytes(), "nothing is added for an empty notebook");

	const auto Loads = [&Data](const CraftSim::FNote& Note)
	{
		FPlayerSave Player;
		Player.Notebook = { { "Trim_Hand", 3, 0, 2, 0.95f, 0.9f, 1.f }, Note };
		FPlayerSave Out;
		Out.Skills.Day = 77;
		std::string Problem;
		const bool bLoaded = ReadPlayer(WritePlayer(Player, Data), Data, Out, Problem);
		EXPECT_TRUE(bLoaded == Problem.empty(), "a refused save says why");
		EXPECT_TRUE(bLoaded ? Out.Notebook == Player.Notebook : Out.Skills.Day == 77 && Out.Notebook.empty(), "all of it loads, or nothing changes");
		return bLoaded;
	};
	const float NotANumber = std::numeric_limits<float>::quiet_NaN();
	EXPECT_TRUE(Loads({ "A_Recipe_From_The_Future", 4, 1, 3, 0.9f, 0.8f, 1.f }), "a recipe this version doesn't have is kept for the one that does");
	EXPECT_TRUE(!Loads({ "", 4, 1, 3, 0.9f, 0.8f, 1.f }), "a page with no name");
	EXPECT_TRUE(!Loads({ "Bag_Zip", -1, 1, 3, 0.9f, 0.8f, 1.f }), "made less than never");
	EXPECT_TRUE(!Loads({ "Bag_Zip", 4, std::numeric_limits<int>::max(), 3, 0.9f, 0.8f, 1.f }), "a count at the top of its range");
	EXPECT_TRUE(!Loads({ "Bag_Zip", 4, 1, -3, 0.9f, 0.8f, 1.f }), "fewer good ones than none");
	EXPECT_TRUE(!Loads({ "Bag_Zip", 4, 1, 3, NotANumber, 0.8f, 1.f }), "a best that is no number");
	EXPECT_TRUE(!Loads({ "Bag_Zip", 4, 1, 3, 0.9f, -0.8f, 1.f }), "a usual below zero");
	EXPECT_TRUE(!Loads({ "Bag_Zip", 4, 1, 3, 0.9f, 0.8f, 3.4e38f }), "an endless grip");
}

SIM_TEST("damaged player bytes never crash the game or load broken numbers")
{
	const SkillSim::FData& Data = Standard();
	FPlayerSave Player;
	Player.Skills = PlayHundredDays(Data, 4, 1, EReload::Never).Skills;
	const FSection Saved = WritePlayer(Player, Data);
	int Tries = 0;
	int Loaded = 0;
	bool bAllSane = true;
	const auto Check = [&](const FSection& Damaged)
	{
		++Tries;
		FPlayerSave Out;
		std::string Problem;
		if (ReadPlayer(Damaged, Data, Out, Problem))
		{
			++Loaded;
			bAllSane = bAllSane && Out.Skills.Day >= 0;
			for (const SkillSim::FSkillState& State : Out.Skills.Skills)
			{
				bAllSane = bAllSane && std::isfinite(State.Xp) && State.Xp >= 0.f && State.Lessons >= 0 && State.LastPracticeDay >= 0;
			}
			for (int Count : Out.Skills.DoneToday)
			{
				bAllSane = bAllSane && Count >= 0;
			}
		}
	};
	for (std::size_t Length = 0; Length < Saved.Payload.size(); ++Length)
	{
		FSection Cut = Saved;
		Cut.Payload.resize(Length);
		Check(Cut);
	}
	std::uint64_t State = 0x5C11ull;
	for (int Round = 0; Round < 3000; ++Round)
	{
		FSection Flipped = Saved;
		for (int Change = 0; Change < 2; ++Change)
		{
			const std::uint64_t Roll = Next(State);
			Flipped.Payload[static_cast<std::size_t>(Roll % Flipped.Payload.size())] = static_cast<std::uint8_t>(Roll >> 8);
		}
		Check(Flipped);
	}
	EXPECT_TRUE(bAllSane, "every damaged copy that loaded holds real practice, lessons, days and counts (" + std::to_string(Loaded) + " of "
		+ std::to_string(Tries) + " loaded)");
}

SIM_TEST("a player saved by a newer version of the game is refused, and so is the whole save")
{
	EXPECT_TRUE(CurrentVersionOf(Section::Player) == PlayerVersion, "the version check knows section 50");
	FSection Newer;
	Newer.Version = PlayerVersion + 1;
	FSections Save;
	Save[FSectionId{ Section::Player, SoloPlayerSaveKey }] = Newer;
	std::string Problem;
	EXPECT_TRUE(!CheckVersions(Save, Problem), "a newer player section stops the whole save loading");
	FPlayerSave Out;
	Out.Skills.Day = 12;
	Problem.clear();
	EXPECT_TRUE(!ReadPlayer(Newer, Standard(), Out, Problem) && Problem.find("newer") != std::string::npos && Out.Skills.Day == 12,
		"and the player says why: " + Problem);
}

// ---------------------------------------------------------------------------
// Saves must never break
// ---------------------------------------------------------------------------

SIM_TEST("the player save in Tests/Fixtures/PlayerVersion1 still loads (saves must never break)")
{
	// Made by the first version of the player save code. It must keep loading, with
	// these exact values, in every later version of the game. Never change or
	// regenerate it: when the player section's version goes up, add a new fixture
	// beside it and keep this test.
	const std::string Folder = RepoRoot() + "/Plugins/FeloniousSim/Tests/Fixtures/PlayerVersion1/";
	FMemoryStorage Disk;
	bool bRead = false;
	Disk.Files["Run.fasave"] = SimTest::ReadHexFile(Folder + "Run.fasave.hex", bRead);
	EXPECT_TRUE(bRead, "the fixture file was found in " + Folder);

	FLoadReport Report;
	const FSections Loaded = SimTest::Reopen(Disk, &Report);
	EXPECT_TRUE(Report.bLoaded && Report.Problem.empty() && Report.Notes.empty(), "the save loads cleanly: " + Report.Problem);
	std::string Problem;

	FClockSave Clock;
	const auto ClockIt = Loaded.find(FSectionId{ Section::Clock, "" });
	EXPECT_TRUE(ClockIt != Loaded.end() && ReadClock(ClockIt->second, Clock, Problem) && Clock.GameMinutes == 14 * 24 * 60 + 20 * 60,
		"the clock, at 20:00 on day 15");

	const SkillSim::FData& Data = Standard();
	FPlayerSave Player;
	const auto PlayerIt = Loaded.find(FSectionId{ Section::Player, "Player1" });
	EXPECT_TRUE(PlayerIt != Loaded.end() && ReadPlayer(PlayerIt->second, Data, Player, Problem), "the player: " + Problem);
	const auto Skill = [&Player](SkillSim::ESkill Which) { return Player.Skills.Skills[static_cast<int>(Which)]; };
	EXPECT_TRUE(Skill(SkillSim::ESkill::Horticulture).Xp == 312.75f && Skill(SkillSim::ESkill::Horticulture).Lessons == 1
		&& Skill(SkillSim::ESkill::Horticulture).LastPracticeDay == 15, "Horticulture: 312.75 practice, one lesson, practiced today");
	EXPECT_TRUE(Skill(SkillSim::ESkill::PostHarvest).Xp == 140.5f && Skill(SkillSim::ESkill::PostHarvest).Lessons == 0
		&& Skill(SkillSim::ESkill::PostHarvest).LastPracticeDay == 14, "Post-harvest: 140.5 practice, practiced yesterday");
	EXPECT_TRUE(Skill(SkillSim::ESkill::Charm).Xp == 61.125f && Skill(SkillSim::ESkill::Charm).LastPracticeDay == 15, "Charm: 61.125 practice");
	EXPECT_TRUE(TotalXp(Player.Skills) == 312.75f + 140.5f + 61.125f, "and nothing in any other skill");
	EXPECT_TRUE(Player.Skills.Day == 15, "today's counts are for day 15");
	const int Water = SourceIndex(Data, "Hort_Water");
	const int Bag = SourceIndex(Data, "PH_Bag");
	int Counted = 0;
	for (int Count : Player.Skills.DoneToday)
	{
		Counted += Count;
	}
	EXPECT_TRUE(Water >= 0 && Bag >= 0 && Player.Skills.DoneToday[Water] == 6 && Player.Skills.DoneToday[Bag] == 3 && Counted == 9,
		"watered six times and bagged three times today, by row name");
}
