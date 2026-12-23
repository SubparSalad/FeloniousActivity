// Checks the browser prototype's session logs against the game that wrote them.
//
// Each argument is a sitting the robot played, without its ending: <sitting>.log is the
// session log, and <sitting>.state the save sections the game held when the log ended, a
// name and hexadecimal on each line. The log is played again from its text alone by
// Tests/SessionReplay.h, as Tools/replay-session.sh does for a real playtest. There must
// be no differences, and the replay has to end up holding the same bytes.
//
// Tools/test-prototype.sh runs it. Reads the data tables under $SIM_REPO_ROOT.

#include "SessionReplay.h"

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <map>
#include <string>

namespace
{
	bool ReadFile(const std::string& Path, std::string& Out)
	{
		std::ifstream File(Path, std::ios::binary);
		Out.assign(std::istreambuf_iterator<char>(File), std::istreambuf_iterator<char>());
		return File.good() || File.eof();
	}

	std::string Hex(const SaveSim::FSection& Section)
	{
		std::string Out;
		for (const auto Byte : Section.Payload)
		{
			const auto Value = static_cast<unsigned>(Byte);
			Out += "0123456789abcdef"[Value >> 4 & 15u];
			Out += "0123456789abcdef"[Value & 15u];
		}
		return Out;
	}

	// The sections the replay can rebuild, named as the core's 'state' answer names them.
	std::map<std::string, std::string> EndOf(const SessionReplay::FReplay& Replay, const SessionReplay::FTables& Tables)
	{
		std::map<std::string, std::string> Out;
		for (const auto& [Key, Pot] : Replay.Pots)
		{
			Out["Plant:" + Key] = Hex(SaveSim::WritePlant(Pot));
		}
		for (const auto& [Key, Tray] : Replay.Trays)
		{
			Out["Batch:" + Key] = Hex(SaveSim::WriteBatch(Tray));
		}
		SaveSim::FBagsSave Shelf;
		for (const SessionReplay::FSealedBag& Bag : Replay.Bags)
		{
			if (!Bag.bSold)
			{
				Shelf.Bags.push_back({ SaveSim::FirstProductSaveKey, "Baggies_100", Bag.Bag });
			}
		}
		Out["Bags:Shelf"] = Hex(SaveSim::WriteBags(Shelf));
		const SaveSim::FEconomySave Selling = SaveSim::WriteEconomy(Replay.Economy, Tables.Selling.Setup);
		Out["Money"] = Hex(Selling.Money);
		Out["Bills"] = Hex(Selling.Bills);
		return Out;
	}

	// The rules a log says its run was played by. A log that doesn't say comes from before runs could choose.
	std::string PresetOf(const std::string& Sitting)
	{
		std::string Rules = "VersionOne";
		std::string Text;
		if (ReadFile(Sitting + ".log", Text))
		{
			const SessionSim::FLog Log = SessionSim::ParseLog(Text);
			if (!Log.Lines.empty())
			{
				Log.Lines[0].GetText("rules", Rules);
			}
		}
		return Rules;
	}

	// What a replay doesn't rebuild: the clock, the seeds and baggies left, the scale between
	// bags, and Orders, whose running sum it adds up in bigger steps, so the last digit may differ.
	bool IsLeftOut(const std::string& Name)
	{
		return Name == "Clock" || Name == "Supplies" || Name == "Orders" || Name.rfind("Scale:", 0) == 0;
	}

	bool Check(const std::string& Sitting, const SessionReplay::FTables& Tables)
	{
		std::string Text;
		std::ifstream State(Sitting + ".state");
		if (!ReadFile(Sitting + ".log", Text) || !State)
		{
			std::printf("  %s: can't read its log and state\n", Sitting.c_str());
			return false;
		}
		const SessionReplay::FReplay Replay = SessionReplay::Play(SessionSim::ParseLog(Text), Tables);
		std::vector<std::string> Wrong = Replay.Problems;
		Wrong.insert(Wrong.end(), Replay.Differences.begin(), Replay.Differences.end());
		if (!Replay.bPlayed)
		{
			Wrong.push_back("the log can't be played again");
		}
		std::map<std::string, std::string> End = EndOf(Replay, Tables);
		std::string Name;
		std::string Payload;
		int Same = 0;
		for (std::string Line; std::getline(State, Line);)
		{
			const std::size_t Space = Line.find(' ');
			Name = Line.substr(0, Space);
			Payload = Space == std::string::npos ? "" : Line.substr(Space + 1);
			if (IsLeftOut(Name))
			{
				continue;
			}
			const auto Found = End.find(Name);
			if (Found == End.end())
			{
				Wrong.push_back("the game ended with " + Name + ", the replay without it");
				continue;
			}
			if (Found->second == Payload)
			{
				++Same;
			}
			else
			{
				Wrong.push_back(Name + " ended different:\n        game   " + Payload + "\n        replay " + Found->second);
			}
			End.erase(Found);
		}
		for (const auto& [Extra, Ignored] : End)
		{
			Wrong.push_back("the replay ended with " + Extra + ", the game without it");
		}
		const std::string Short = Sitting.substr(Sitting.find_last_of('/') + 1);
		if (Wrong.empty())
		{
			std::printf("  ✓ %s: %d lines played again, %d parts of the save the same\n", Short.c_str(), Replay.LinesPlayed, Same);
			return true;
		}
		std::printf("  ✗ %s: %zu things differ\n", Short.c_str(), Wrong.size());
		for (std::size_t Index = 0; Index < Wrong.size() && Index < 5; ++Index)
		{
			std::printf("      %s\n", Wrong[Index].c_str());
		}
		return false;
	}
}

int main(int ArgCount, char** Args)
{
	const char* Root = std::getenv("SIM_REPO_ROOT");
	// Each sitting is replayed by the preset its log names, as a real playtest's is.
	std::map<std::string, SessionReplay::FTables> Loaded;
	int Failed = ArgCount > 1 ? 0 : 1;
	for (int Index = 1; Index < ArgCount; ++Index)
	{
		const std::string Preset = PresetOf(Args[Index]);
		const auto [Tables, bNew] = Loaded.try_emplace(Preset);
		if (bNew)
		{
			Tables->second = SessionReplay::LoadTables(Root != nullptr ? Root : ".", Preset);
			for (const std::string& Problem : Tables->second.Problems)
			{
				std::printf("The data tables don't load for %s: %s\n", Preset.c_str(), Problem.c_str());
			}
		}
		Failed += Tables->second.Problems.empty() && Check(Args[Index], Tables->second) ? 0 : 1;
	}
	return Failed == 0 ? 0 : 1;
}
