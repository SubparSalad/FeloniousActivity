// Which file a sound comes from: its takes, and the recordings that stand in for them.

#include "TestFramework.h"

#include "Audio/SoundTakes.h"

#include <set>

using namespace AudioSim;

SIM_TEST("A take is the two digits at the end")
{
	EXPECT_TRUE((WithoutTake("SW_Snip_03") == "SW_Snip"), "WithoutTake(\"SW_Snip_03\") == \"SW_Snip\"");
	EXPECT_TRUE((WithoutTake("SW_FrontDoor_Open") == "SW_FrontDoor_Open"), "WithoutTake(\"SW_FrontDoor_Open\") == \"SW_FrontDoor_Open\"");
	EXPECT_TRUE((WithoutTake("SW_Amb_RoomTone_Loop") == "SW_Amb_RoomTone_Loop"), "WithoutTake(\"SW_Amb_RoomTone_Loop\") == \"SW_Amb_RoomTone_Loop\"");
	EXPECT_TRUE((WithoutTake("SW_Hall_4B") == "SW_Hall_4B"), "WithoutTake(\"SW_Hall_4B\") == \"SW_Hall_4B\"");
	EXPECT_TRUE((WithoutTake("_01") == "_01"), "WithoutTake(\"_01\") == \"_01\"");
	EXPECT_TRUE((WithoutTake("").empty()), "WithoutTake(\"\").empty()");
}

SIM_TEST("A row with takes names a set and the files are numbered")
{
	EXPECT_TRUE((FileOfTake("MS_Snip", 4, 1) == "SW_Snip_01"), "FileOfTake(\"MS_Snip\", 4, 1) == \"SW_Snip_01\"");
	EXPECT_TRUE((FileOfTake("MS_Snip", 4, 4) == "SW_Snip_04"), "FileOfTake(\"MS_Snip\", 4, 4) == \"SW_Snip_04\"");
	EXPECT_TRUE((FileOfTake("SW_Scale_Beep", 1, 1) == "SW_Scale_Beep"), "FileOfTake(\"SW_Scale_Beep\", 1, 1) == \"SW_Scale_Beep\"");
	// A take the row doesn't have is the nearest one it does have, never a file that isn't there.
	EXPECT_TRUE((FileOfTake("MS_Snip", 4, 9) == "SW_Snip_04"), "FileOfTake(\"MS_Snip\", 4, 9) == \"SW_Snip_04\"");
	EXPECT_TRUE((FileOfTake("MS_Snip", 4, 0) == "SW_Snip_01"), "FileOfTake(\"MS_Snip\", 4, 0) == \"SW_Snip_01\"");
}

SIM_TEST("A recording stands in for the sound of the same name")
{
	const std::vector<std::string> Files = { "SW_FrontDoor_Open_02", "SW_FrontDoor_Open_01", "SW_FrontDoor_Close_01", "SW_Snip_01" };
	// The sound made from code has one take and the recording two: both can stand in.
	const std::vector<std::string> Open = RecordingsFor("SW_FrontDoor_Open", Files);
	EXPECT_TRUE((Open.size() == 2 && Open[0] == "SW_FrontDoor_Open_01" && Open[1] == "SW_FrontDoor_Open_02"), "Open.size() == 2 && Open[0] == \"SW_FrontDoor_Open_01\" && Open[1] == \"SW_FrontDoor_Open_02\"");
	// Any take asks for all of them.
	EXPECT_TRUE((RecordingsFor("SW_Snip_04", Files).size() == 1), "RecordingsFor(\"SW_Snip_04\", Files).size() == 1");
	EXPECT_TRUE((RecordingsFor("SW_Scale_Beep", Files).empty()), "RecordingsFor(\"SW_Scale_Beep\", Files).empty()");
	EXPECT_TRUE((RecordingsFor("SW_FrontDoor", Files).empty()), "RecordingsFor(\"SW_FrontDoor\", Files).empty()");
}

SIM_TEST("The same take never plays twice in a row")
{
	CraftSim::FRandom Random = CraftSim::SeededRandom(7);
	std::set<int> Seen;
	int Last = -1;
	for (int Play = 0; Play < 200; ++Play)
	{
		const int Take = PickTake(4, Last, Random);
		EXPECT_TRUE((Take >= 0 && Take < 4), "Take >= 0 && Take < 4");
		EXPECT_TRUE((Take != Last), "Take != Last");
		Seen.insert(Take);
		Last = Take;
	}
	EXPECT_TRUE((Seen.size() == 4), "Seen.size() == 4");
	EXPECT_TRUE((PickTake(1, 0, Random) == 0), "PickTake(1, 0, Random) == 0"); // with one take there's nothing else to play
	EXPECT_TRUE((PickTake(0, -1, Random) == 0), "PickTake(0, -1, Random) == 0");
	EXPECT_TRUE((PickTake(2, 5, Random) < 2), "PickTake(2, 5, Random) < 2"); // a last take from a longer list
}

SIM_TEST("A recording starts at its sound, not at the quiet before it")
{
	// Half a second of hiss and then a snip, in stereo at 1000 frames a second.
	std::vector<std::int16_t> Late(2000, 10);
	Late[1000] = 20000;
	EXPECT_TRUE((AudioSim::WhereSoundBegins(Late.data(), 1000, 2, 1000) == 490), "a hundredth of a second before frame 500");
	std::vector<std::int16_t> Prompt(1000, -20000);
	EXPECT_TRUE((AudioSim::WhereSoundBegins(Prompt.data(), 1000, 1, 1000) == 0), "nothing to skip");
	const std::vector<std::int16_t> Silent(1000, 0);
	EXPECT_TRUE((AudioSim::WhereSoundBegins(Silent.data(), 1000, 1, 1000) == 0), "silence has no beginning");
}
