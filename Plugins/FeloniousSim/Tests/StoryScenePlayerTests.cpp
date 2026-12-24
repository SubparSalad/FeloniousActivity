// The scene player (Story/ScenePlayer.h), what regulars tell about themselves (FLineBook::OpenUp)
// and both in the save (section 80): made-up scenes for each rule, then every shipped scene of
// DT_StoryScenes played down every answer, and every Personal line of DT_Barks told in order.

#include "PlantData.h"
#include "SaveCoverage.h"
#include "SaveFixtureMaker.h"
#include "SaveSystems/Story.h"
#include "SaveTestStorage.h"
#include "TestFramework.h"

#include "Story/LinePicker.h"
#include "Story/ScenePlayer.h"

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <map>
#include <set>
#include <string>
#include <vector>

using StorySim::FLine;
using StorySim::FLineBook;
using StorySim::FOpening;
using StorySim::FSceneBook;
using StorySim::FSceneLine;
using StorySim::FStoryState;

namespace
{
	std::string DataFolder()
	{
		const char* Root = std::getenv("SIM_REPO_ROOT");
		return std::string(Root != nullptr ? Root : ".") + "/Data/";
	}

	// The rows of a table, each as its cells by column name.
	std::vector<std::map<std::string, std::string>> Rows(const std::string& File)
	{
		const SimTest::FCsvTable Table = SimTest::ReadCsv(DataFolder() + File);
		std::vector<std::map<std::string, std::string>> Out;
		for (const std::vector<std::string>& Cells : Table.Rows)
		{
			std::map<std::string, std::string>& Row = Out.emplace_back();
			for (std::size_t Column = 0; Column < Table.Header.size(); ++Column)
			{
				Row[Table.Header[Column]] = Column < Cells.size() ? Cells[Column] : std::string();
			}
		}
		return Out;
	}

	std::vector<FSceneLine> ShippedScenes()
	{
		std::vector<FSceneLine> Lines;
		for (auto& Row : Rows("Story/DT_StoryScenes.csv"))
		{
			FSceneLine Line;
			Line.Row = Row["Name"];
			Line.Scene = Row["Scene"];
			Line.Channel = Row["Channel"];
			Line.Speaker = Row["Speaker"];
			Line.Text = Row["Line"];
			Line.Next = Row["Next"];
			Line.Choices = { StorySim::FSceneChoice{ Row["Choice1"], Row["Choice1Next"] }, StorySim::FSceneChoice{ Row["Choice2"], Row["Choice2Next"] },
				StorySim::FSceneChoice{ Row["Choice3"], Row["Choice3Next"] } };
			Line.Event = Row["Event"];
			Line.Day = std::atoi(Row["Day"].c_str());
			Line.StartsOn = Row["StartsOn"];
			Line.OnlyIf = Row["OnlyIf"];
			Line.Version = std::atoi(Row["Version"].c_str());
			Lines.push_back(Line);
		}
		return Lines;
	}

	std::vector<std::string> VisitScenes()
	{
		std::vector<std::string> Out;
		for (auto& Row : Rows("Hallway/DT_HallVisits.csv"))
		{
			if (!Row["Plays"].empty())
			{
				Out.push_back(Row["Plays"]);
			}
		}
		return Out;
	}

	std::vector<FLine> ShippedBarks()
	{
		std::vector<FLine> Lines;
		for (auto& Row : Rows("Story/DT_Barks.csv"))
		{
			Lines.push_back({ Row["Name"], Row["Speaker"], Row["Situation"], Row["Channel"], Row["Line"], std::atoi(Row["Version"].c_str()), Row["Slice"] });
		}
		return Lines;
	}

	FSceneLine Made(const char* Scene, int Number, const char* Next = "", const char* StartsOn = "", const char* OnlyIf = "", const char* Event = "", int Day = 0)
	{
		FSceneLine Line;
		Line.Row = std::string(Scene) + "_" + std::to_string(Number);
		Line.Scene = Scene;
		Line.Next = Next;
		Line.StartsOn = StartsOn;
		Line.OnlyIf = OnlyIf;
		Line.Event = Event;
		Line.Day = Day;
		return Line;
	}

	// Plays a conversation until it ends or asks something: the rows it showed.
	std::string PlayOn(const FSceneBook& Book, FStoryState& Story, int Id)
	{
		std::string Shown;
		for (int Step = 0; Step < 100; ++Step)
		{
			const FSceneLine* Line = Book.Step(Story, Id);
			if (Line == nullptr)
			{
				break;
			}
			Shown += Line->Row + " ";
		}
		return Shown;
	}
}

SIM_TEST("Story scenes: a scene plays from its first row, stops at a question and goes where the answer says")
{
	std::vector<FSceneLine> Lines = { Made("Ask", 1, "Ask_2"), Made("Ask", 2), Made("Ask", 3), Made("Ask", 4) };
	Lines[1].Choices = { StorySim::FSceneChoice{ "Yes", "Ask_3" }, StorySim::FSceneChoice{ "No", "" }, StorySim::FSceneChoice{ "Why?", "Ask_4" } };
	const FSceneBook Book(Lines, 1);

	FStoryState Story;
	const int Id = Book.Start(Story, "Ask");
	EXPECT_TRUE(Id != 0 && Book.Peek(Story, Id)->Row == "Ask_1" && !Book.Choose(Story, Id, "Ask_1", 0), "it starts at the top, with nothing to answer yet");
	EXPECT_TRUE(PlayOn(Book, Story, Id) == "Ask_1 Ask_2 " && Story.Running.size() == 1, "it stops at the question");
	EXPECT_TRUE(!Book.Choose(Story, Id, "Ask_2", -1) && !Book.Choose(Story, Id, "Ask_2", 3) && !Book.Choose(Story, Id + 1, "Ask_2", 0), "only an answer that is there counts");
	EXPECT_TRUE(!Book.Choose(Story, Id, "Ask_1", 0) && Story.Running.front().Row == "Ask_2", "a tap on a question that has gone counts for nothing");
	FStoryState Said = Story;
	EXPECT_TRUE(Book.Choose(Story, Id, "Ask_2", 2) && PlayOn(Book, Story, Id) == "Ask_4 " && Story.Running.empty(), "the third answer goes to its row, and the scene ends there");
	EXPECT_TRUE(Book.Choose(Said, Id, "Ask_2", 1) && Said.Running.empty(), "an answer that names no row ends it");
	EXPECT_TRUE(Book.Start(Story, "Ask") == 0 && Book.Peek(Story, Id) == nullptr && Book.Step(Story, Id) == nullptr, "a scene plays once");
}

SIM_TEST("Story scenes: an event starts what waits for it, in order, with every OnlyIf read first")
{
	const std::vector<FSceneLine> Lines = {
		Made("Tools", 1, "", "Knock", "", "Story.Sold"),
		Made("Photo", 1, "", "Knock", "Story.Sold"), // must not come on the same knock as the line that sets its flag
		Made("Rent", 1, "", "Knock", "Cash.Enough.Rent"),
		Made("Late", 1, "", "Knock", "", "", 3),
		Made("Visit", 1, "", "Knock"),
	};
	const FSceneBook Book(Lines, 1, { "Visit" });
	const auto Rich = [](const std::string& Flag) { return Flag == "Cash.Enough.Rent"; };

	FStoryState Story;
	EXPECT_TRUE(Book.OnEvent(Story, "Nothing", 1, Rich) == 0 && Story.Running.empty() && Story.ScenesStarted == 0, "an event nobody waits for");
	const int First = Book.OnEvent(Story, "Knock", 2, Rich);
	EXPECT_TRUE(PlayOn(Book, Story, First) == "Tools_1 Rent_1 " && Story.Running.empty(), "one after another, and no flag from this knock lets another in");
	EXPECT_TRUE(Story.Flags == std::vector<std::string>{ "Story.Sold" }, "what a line sends is kept as a flag");
	EXPECT_TRUE(PlayOn(Book, Story, Book.OnEvent(Story, "Knock", 3)) == "Photo_1 Late_1 ", "the next knock, from day 3, finds both waiting");
	EXPECT_TRUE(Book.OnEvent(Story, "Knock", 9, Rich) == 0, "and none plays twice");
	EXPECT_TRUE(PlayOn(Book, Story, Book.Start(Story, "Visit")) == "Visit_1 ", "a visit's scene waits for its visit");
}

SIM_TEST("Story scenes: two conversations wait side by side, and a row the tables lost is passed over")
{
	std::vector<FSceneLine> Lines = { Made("Text", 1), Made("Door", 1, "Door_2"), Made("Door", 2), Made("A", 1, "", "Morning"), Made("B", 1, "", "Morning"), Made("C", 1, "C_2"), Made("C", 2) };
	Lines[0].Choices[0] = { "Deal", "" };
	Lines[6].Version = 2;
	const FSceneBook Book(Lines, 1);

	FStoryState Story;
	const int Text = Book.Start(Story, "Text");
	PlayOn(Book, Story, Text);
	const int Door = Book.Start(Story, "Door");
	EXPECT_TRUE(Door != Text && PlayOn(Book, Story, Door) == "Door_1 Door_2 " && Story.Running.size() == 1, "a text waiting for an answer doesn't hold up the door");
	EXPECT_TRUE(PlayOn(Book, Story, Book.Start(Story, "C")) == "C_1 ", "a row of a later version ends the scene");

	const int Morning = Book.OnEvent(Story, "Morning", 1);
	Story.Running.back().Row = "Gone";
	EXPECT_TRUE(Book.Peek(Story, Morning) != nullptr && Book.Peek(Story, Morning)->Row == "B_1" && PlayOn(Book, Story, Morning) == "B_1 ",
		"a row a newer table no longer has goes on to the scene behind it");
}

SIM_TEST("Story scenes: a text waiting for an answer lets the scenes behind it play, somebody at the door doesn't")
{
	for (const char* Channel : { "Text", "Door", "Call" })
	{
		std::vector<FSceneLine> Lines = { Made("Ask", 1, "", "Knock"), Made("Ask", 2), Made("Next", 1, "", "Knock"), Made("Last", 1, "", "Knock") };
		Lines[0].Channel = Channel;
		Lines[0].Choices[0] = { "Deal", "Ask_2" };
		const FSceneBook Book(Lines, 1);
		FStoryState Story;
		const int Id = Book.OnEvent(Story, "Knock", 1);
		const std::string Shown = PlayOn(Book, Story, Id);
		if (std::string(Channel) != "Text")
		{
			EXPECT_TRUE(Shown == "Ask_1 " && Story.Running.size() == 1 && Story.Running.front().Then.size() == 2, std::string(Channel) + " holds them back");
			EXPECT_TRUE(Book.Choose(Story, Id, "Ask_1", 0) && PlayOn(Book, Story, Id) == "Ask_2 Next_1 Last_1 ", "and they play after the answer");
			continue;
		}
		EXPECT_TRUE(Shown == "Ask_1 " && Story.Running.size() == 2 && Story.Running.back().Id != Id, "they go on as a conversation of their own");
		const int Behind = Story.Running.back().Id;
		EXPECT_TRUE(PlayOn(Book, Story, Behind) == "Next_1 Last_1 " && Story.Running.size() == 1, "which plays without the answer");
		EXPECT_TRUE(Book.Choose(Story, Id, "Ask_1", 0) && PlayOn(Book, Story, Id) == "Ask_2 " && Story.Running.empty(), "and the question still takes one");
	}
}

SIM_TEST("Story scenes: a visit nobody opened to is gone, and a run can leave a scene out of its events")
{
	const std::vector<FSceneLine> Lines = { Made("Visit", 1), Made("Hint", 1, "", "Rent.Paid") };
	const FSceneBook Book(Lines, 1, { "Hint" });
	FStoryState Story;
	Book.Miss(Story, "Visit");
	Book.Miss(Story, "Visit");
	EXPECT_TRUE(Story.Played.size() == 1 && !Book.CanStart(Story, "Visit") && Book.Start(Story, "Visit") == 0, "a missed visit's scene never plays");
	EXPECT_TRUE(Book.OnEvent(Story, "Rent.Paid", 7) == 0, "a scene the run leaves out doesn't start");
}

SIM_TEST("Story scenes: the moving-up ending's card comes even if its texts are never answered")
{
	const FSceneBook Book(ShippedScenes(), 6, VisitScenes());
	FStoryState Story;
	Story.Flags = { "Story.Lenny.PhotoKept" };
	std::set<std::string> Shown;
	Book.OnEvent(Story, "Story.MoveUp.Accepted", 14);
	for (int Pass = 0; Pass < 100; ++Pass)
	{
		for (std::size_t Index = 0; Index < Story.Running.size(); ++Index)
		{
			const FSceneLine* Line = Book.Step(Story, Story.Running[Index].Id);
			if (Line != nullptr)
			{
				Shown.insert(Line->Scene);
			}
		}
	}
	EXPECT_TRUE(Shown.count("End_MoveUp_Card") == 1 && Shown.count("End_MoveUp_LennyPhoto") == 1, "the card shows with the photo question still open");
}

SIM_TEST("Story scenes: version one's shipped scenes are the welcome note and three first knocks")
{
	const FSceneBook Book(ShippedScenes(), 1, VisitScenes());
	FStoryState Story;
	std::size_t Shown = 0;
	const auto Play = [&Book, &Story, &Shown](int Id)
	{
		const std::string Rows = PlayOn(Book, Story, Id);
		Shown += static_cast<std::size_t>(std::count(Rows.begin(), Rows.end(), ' '));
		return Rows;
	};
	EXPECT_TRUE(Play(Book.Start(Story, "Pruitt_Welcome")) == "Pruitt_Welcome_01 ", "the note on the fridge");
	EXPECT_TRUE(Play(Book.OnEvent(Story, "Visitor.Arrived.Lenny", 1)) == "Lenny_FirstDoor_01 Lenny_FirstDoor_02 Lenny_FirstDoor_03 ", "Lenny's first knock");
	EXPECT_TRUE(!Play(Book.OnEvent(Story, "Visitor.Arrived.Kai", 1)).empty() && !Play(Book.OnEvent(Story, "Visitor.Arrived.Nadia", 2)).empty(), "and Kai's and Nadia's");
	EXPECT_TRUE(Shown == 9 && Story.Running.empty(), "nine lines, got " + std::to_string(Shown));
	EXPECT_TRUE(Book.OnEvent(Story, "Time.Morning", 1) == 0, "version one has no tutorial texts");
}

SIM_TEST("Story scenes: every shipped scene plays through, down every answer, and shows every row")
{
	const std::vector<FSceneLine> All = ShippedScenes();
	const FSceneBook Book(All, 6, VisitScenes());
	std::set<std::string> Scenes;
	std::set<std::string> Shown;
	for (const FSceneLine& Line : All)
	{
		Scenes.insert(Line.Scene);
	}
	const auto Anything = [](const std::string&) { return true; };
	for (const std::string& Scene : Scenes)
	{
		std::vector<FStoryState> Open(1);
		const int Id = Book.Start(Open.front(), Scene, Anything);
		EXPECT_TRUE(Id != 0, Scene + " starts");
		std::set<std::string> Asked;
		for (int Paths = 0; !Open.empty() && Paths < 1000; ++Paths)
		{
			FStoryState Story = Open.back();
			Open.pop_back();
			for (int Step = 0; Step < 100; ++Step)
			{
				const FSceneLine* Line = Book.Step(Story, Id);
				if (Line == nullptr)
				{
					break;
				}
				EXPECT_TRUE(Line->Scene == Scene, Line->Row + " is played inside " + Scene);
				Shown.insert(Line->Row);
			}
			if (!Story.Running.empty())
			{
				const FSceneLine* Question = Book.Peek(Story, Id);
				EXPECT_TRUE(Question != nullptr && Story.Running.front().bAwaitingAnswer, Scene + " only stops to ask something");
				if (Question != nullptr && Asked.insert(Question->Row).second)
				{
					for (int Choice = 0; Choice < StorySim::ChoiceCount; ++Choice)
					{
						FStoryState Answered = Story;
						if (Question != nullptr && Book.Choose(Answered, Id, Question->Row, Choice))
						{
							Open.push_back(Answered);
						}
					}
				}
			}
		}
		EXPECT_TRUE(Open.empty(), Scene + " ends");
	}
	for (const FSceneLine& Line : All)
	{
		EXPECT_TRUE(Shown.count(Line.Row) == 1, Line.Row + " can be reached from the top of its scene");
	}
}

SIM_TEST("Story lines: a regular opens up in the table's order, once each, one a day over everybody")
{
	const std::vector<FLine> Lines = {
		{ "One", "Kai", "Personal", "Door", "a", 1, "" },
		{ "Record", "Kai", "PersonalRare_RecordPlaying", "Door", "b", 1, "" },
		{ "Two", "Kai", "Personal", "Door", "c", 1, "" },
		{ "Rent", "Kai", "PersonalRare_RentDay", "Door", "d", 1, "" },
		{ "Other", "Lenny", "Personal", "Door", "e", 1, "" },
		{ "Later", "Kai", "Personal", "Door", "f", 6, "" },
	};
	const FLineBook Book(Lines, 1, "");
	FStoryState Story;
	const auto Say = [&Book, &Story](const FOpening& Opening)
	{
		const FLine* Line = Book.OpenUp(Story, Opening);
		return Line != nullptr ? Line->Row : std::string();
	};
	FOpening Kai{ "Kai", 2 };
	Kai.bRecordPlaying = true;
	Kai.bRentDay = true;
	FOpening First = Kai;
	First.bFirstVisit = true;
	FOpening Light = Kai;
	Light.bLightBag = true;
	EXPECT_TRUE(Say(First).empty() && Say(Light).empty() && Story.Told.empty(), "never on a first visit or with a light bag");
	EXPECT_TRUE(Say(Kai) == "One", "the first step, even while the record plays: nobody mentions it before they've started");
	FOpening Lenny{ "Lenny", 2 };
	EXPECT_TRUE(Say(Kai).empty() && Say(Lenny).empty(), "one a day over everybody");
	Kai.Day = 3;
	EXPECT_TRUE(Say(Kai) == "Record", "its moment, with the step above it told");
	Kai.Day = 4;
	Kai.bRentDay = false;
	EXPECT_TRUE(Say(Kai) == "Two", "then the next step");
	Kai.Day = 5;
	EXPECT_TRUE(Say(Kai).empty(), "a rare line waits for its moment, and version 6 isn't in");
	Kai.Day = 6;
	Kai.bRentDay = true;
	Lenny.Day = 7;
	EXPECT_TRUE(Say(Kai) == "Rent" && Say(Lenny) == "Other", "nothing twice");
}

SIM_TEST("Story lines: version one's 28 personal lines can all be told, in order, without a brace")
{
	const std::vector<FLine> All = ShippedBarks();
	const FLineBook Book(All, 1, "");
	FStoryState Story;
	std::map<std::string, std::vector<std::string>> Told;
	int Day = 1;
	for (const char* Who : { "Lenny", "Kai", "Nadia" })
	{
		for (int Sale = 0; Sale < 40; ++Sale)
		{
			FOpening Opening{ Who, ++Day };
			Opening.bRentDay = Opening.bLateNight = Opening.bRecordPlaying = Opening.bOwnHarvest = Sale % 3 == 2;
			const FLine* Line = Book.OpenUp(Story, Opening);
			if (Line != nullptr && Line->Situation == "Personal")
			{
				Told[Who].push_back(Line->Row);
			}
		}
		for (std::size_t Step = 0; Step < Told[Who].size(); ++Step)
		{
			EXPECT_TRUE(Told[Who][Step] == std::string(Who) + "_Personal_0" + std::to_string(Step + 1), Told[Who][Step] + " comes in its turn");
		}
		EXPECT_TRUE(Told[Who].size() == 7, std::string(Who) + " has seven steps");
	}
	EXPECT_TRUE(Story.Told.size() == 28 && std::set<std::string>(Story.Told.begin(), Story.Told.end()).size() == 28,
		"28 lines, each once, got " + std::to_string(Story.Told.size()));
	for (const FLine& Line : All)
	{
		// OpenUp fills nothing in.
		EXPECT_TRUE(!Line.Situation.starts_with("Personal") || StorySim::SlotsOf(Line.Text).empty(), Line.Row + " has no {Token}");
	}
}

SIM_TEST("story save: a run comes back as it was, and a damaged one is refused")
{
	using System = SimTest::SaveSystem::Story;
	std::string Problem;
	FStoryState Out;
	const bool bRead = SaveSim::ReadStory(SaveSim::WriteStory(System::Example()), Out, Problem);
	EXPECT_TRUE(bRead && SimTest::InWords(Out) == SimTest::InWords(System::Example()), "read back the same: " + Problem);
	EXPECT_TRUE(SaveSim::ReadStory(SaveSim::WriteStory(FStoryState()), Out, Problem) && Out.Played.empty() && Out.Running.empty(), "a run where nothing has happened");

	FStoryState Damaged = System::Example();
	Damaged.Running[0].Row.clear();
	std::string Why;
	EXPECT_TRUE(!SaveSim::ReadStory(SaveSim::WriteStory(Damaged), Out, Why) && !Why.empty() && Out.Running.empty(), "a conversation nowhere is refused");
	const auto Refused = [](const std::string& What, const FStoryState& Story)
	{
		FStoryState Kept;
		std::string Reason;
		EXPECT_TRUE(!SaveSim::ReadStory(SaveSim::WriteStory(Story), Kept, Reason) && !Reason.empty(), What + " is refused");
	};
	Damaged = System::Example();
	Damaged.Running[0].Id = 0;
	Refused("a conversation numbered 0", Damaged);
	Damaged.Running[0].Id = Damaged.Running[1].Id;
	Refused("two with one number", Damaged);
	Damaged.Running[0].Id = Damaged.ScenesStarted + 1;
	Refused("a number never given out", Damaged);
	Damaged = System::Example();
	Damaged.ScenesStarted = 2000000001;
	Refused("more scenes than can be counted on from", Damaged);
	Damaged = System::Example();
	Damaged.ToldDay = -1;
	Refused("a day before the run", Damaged);
	SaveSim::FSection Newer = SaveSim::WriteStory(System::Example());
	++Newer.Version;
	EXPECT_TRUE(!SaveSim::ReadStory(Newer, Out, Problem) && SaveSim::CurrentVersionOf(SaveSim::Section::Story) == SaveSim::StoryVersion, "a newer game's story is refused");
}

SIM_TEST("story save: the save in StoryVersion1 loads with the values it was made with")
{
	const char* Root = std::getenv("SIM_REPO_ROOT");
	const std::string Folder = std::string(Root != nullptr ? Root : ".") + "/Plugins/FeloniousSim/Tests/Fixtures/StoryVersion1/";
	SimTest::MakeFrozenSave(Folder, []
	{
		SaveSim::FSections Sections;
		Sections[{ SaveSim::Section::Story, "" }] = SaveSim::WriteStory(SimTest::SaveSystem::Story::Example());
		return Sections;
	}); // only with SAVE_FIXTURE=add and no file there yet

	SimTest::FMemoryStorage Disk;
	bool bFound = false;
	Disk.Files["Run.fasave"] = SimTest::ReadHexFile(Folder + "Run.fasave.hex", bFound);
	SaveSim::FLoadReport Report;
	const SaveSim::FSections Loaded = SimTest::Reopen(Disk, &Report);
	EXPECT_TRUE(bFound && Report.bLoaded && Report.Problem.empty() && Report.Notes.empty() && Loaded.size() == 1, "it loads cleanly: " + Report.Problem);
	if (Loaded.size() != 1)
	{
		return;
	}
	FStoryState Story;
	std::string Problem;
	EXPECT_TRUE(SaveSim::ReadStory(Loaded.at({ SaveSim::Section::Story, "" }), Story, Problem), "its section loads: " + Problem);

	const std::map<std::string, std::vector<std::string>> Got = { { "Story", SimTest::InWords(Story) } };
	SimTest::MakeFrozenValues(Folder, Got);
	std::ifstream Frozen(Folder + "Values.txt");
	int Checked = 0;
	for (std::string Line; std::getline(Frozen, Line); ++Checked)
	{
		const std::size_t Colon = Line.find(": ");
		const std::vector<std::string>& Now = Got.at("Story");
		EXPECT_TRUE(Colon != std::string::npos && std::find(Now.begin(), Now.end(), Line.substr(Colon + 2)) != Now.end(), "it was saved with " + Line + ", and loads differently now");
	}
	EXPECT_TRUE(Checked > 10, "the frozen values were read");
}

SIM_TEST("story save: a game closed and opened all along plays the same")
{
	using System = SimTest::SaveSystem::Story;
	const auto Reload = [](const FStoryState& In, FStoryState& Out)
	{
		std::string Problem;
		return SaveSim::ReadStory(SaveSim::WriteStory(In), Out, Problem);
	};
	for (const int Every : { 1, 3, 20 })
	{
		const std::string Different = SimTest::DiffersAfterReloads(System::Start(), 200, Every, &System::Step, Reload);
		EXPECT_TRUE(Different.empty(), "closed after every " + std::to_string(Every) + " steps: " + Different);
	}
}
