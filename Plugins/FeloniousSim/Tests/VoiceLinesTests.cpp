// Which file a spoken line's voice is in (Audio/VoiceLines.h). The recordings aren't in the
// repository, so these check the naming rule, and that it covers every line in the story tables.

#include "PlantData.h"
#include "TestFramework.h"

#include "Audio/VoiceLines.h"

#include <cstdlib>
#include <string>
#include <vector>

SIM_TEST("Voice lines: a line's file is its speaker's folder and its row name")
{
	EXPECT_TRUE(VoiceSim::FileOf("Dusty", "Dusty_BudGood_01") == "Dusty/Dusty_BudGood_01.wav", "the file of a door line");
	EXPECT_TRUE(VoiceSim::SpeakerOf("Val_BulkDoor_01") == "Val", "the speaker in a row's name");
	for (const char* Bad : { "", "..", "a/b", "a\\b", "{Time}", "a.wav", "a b" })
	{
		EXPECT_TRUE(VoiceSim::FileOf(Bad, "Dusty_BudGood_01").empty(), Bad);
		EXPECT_TRUE(VoiceSim::FileOf("Dusty", Bad).empty(), Bad);
	}
}

SIM_TEST("Voice lines: every bark and scene row can name a voice file")
{
	const char* Root = std::getenv("SIM_REPO_ROOT");
	for (const char* File : { "DT_Barks", "DT_StoryScenes" })
	{
		const SimTest::FCsvTable Table = SimTest::ReadCsv(std::string(Root ? Root : ".") + "/Data/Story/" + File + ".csv");
		const int Name = SimTest::ColumnIndex(Table, "Name");
		const int Speaker = SimTest::ColumnIndex(Table, "Speaker");
		EXPECT_TRUE(!Table.Rows.empty() && Name >= 0 && Speaker >= 0, File);
		if (Name < 0 || Speaker < 0)
		{
			continue;
		}
		for (const std::vector<std::string>& Cells : Table.Rows)
		{
			const std::string Row = Cells.at(static_cast<std::size_t>(Name));
			EXPECT_TRUE(!VoiceSim::FileOf(Cells.at(static_cast<std::size_t>(Speaker)), Row).empty(), Row.c_str());
		}
	}
}
