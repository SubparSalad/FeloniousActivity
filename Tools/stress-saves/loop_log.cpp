// A plain loop for session logs: take a good log, damage it the way an edit, a bad disk or
// a half-written file would, read it and play it again. A log has no checksum, so every
// damaged number reaches the replay.
//   loop_log <folder of .log files> <seconds> <random seed>
#include "common.h"
#include "guard.h"

#include "SessionReplay.h"

#include <chrono>
#include <filesystem>
#include <sstream>

using namespace Stress;

namespace
{
	std::vector<std::string> LinesOf(const std::string& Text)
	{
		std::vector<std::string> Out;
		std::istringstream In(Text);
		for (std::string Line; std::getline(In, Line);)
		{
			Out.push_back(Line);
		}
		return Out;
	}

	std::string AwkwardNumber(FRng& Rng)
	{
		if (Pick(Rng, 4) == 0)
		{
			static const char* Odd[] = { "", "-", "1e999", "nan", "99999999999999999999999", "1e-400", "0.0000000000000000000000000001", "3.5e38", "-0", "00000000000000000007", "1.", ".5" };
			return Odd[Pick(Rng, sizeof(Odd) / sizeof(Odd[0]))];
		}
		return Pick(Rng, 2) == 0 ? std::to_string(AwkwardWhole(Rng, 64)) : SessionSim::RealToText(static_cast<float>(AwkwardReal(Rng, true)));
	}

	void MutateLine(std::string& Line, FRng& Rng)
	{
		std::vector<std::string> Words;
		std::istringstream In(Line);
		for (std::string Word; In >> Word;)
		{
			Words.push_back(Word);
		}
		if (Words.size() < 4)
		{
			return;
		}
		const std::uint32_t At = Pick(Rng, 3) == 0 ? Pick(Rng, 3) : Pick(Rng, static_cast<std::uint32_t>(Words.size()));
		std::string& Word = Words[At];
		const std::size_t Equals = Word.find('=');
		switch (Pick(Rng, 6))
		{
		case 0: case 1: case 2:
			if (At < 3) { Word = AwkwardNumber(Rng); }
			else if (Equals != std::string::npos && Word.compare(0, 5, "data=") != 0) { Word = Word.substr(0, Equals + 1) + AwkwardNumber(Rng); }
			break;
		case 3: Words.erase(Words.begin() + At); break;
		case 4: Words.insert(Words.begin() + At, Word); break;
		default:
			if (!Word.empty()) { Word[Pick(Rng, static_cast<std::uint32_t>(Word.size()))] = static_cast<char>(Pick(Rng, 256)); }
			break;
		}
		Line.clear();
		for (const std::string& Each : Words)
		{
			Line += (Line.empty() ? "" : " ") + Each;
		}
	}

	// A copy of the save, damaged in ways its own readers have to notice.
	void MutateState(std::string& Line, FRng& Rng)
	{
		SessionSim::FLine Read;
		std::string Problem;
		FSectionId Id;
		FSection Section;
		if (!SessionSim::Parse(Line, Read, Problem) || !SessionSim::ReadState(Read, Id, Section))
		{
			return;
		}
		FSections One{ { Id, Section } };
		MutateSections(One, Rng);
		if (!One.empty())
		{
			SessionSim::FLine Out = SessionSim::State(Id, One.begin()->second);
			Out.RealMs = Read.RealMs;
			Out.GameMinute = Read.GameMinute;
			Line = SessionSim::Format(Out);
			Line.pop_back();
		}
	}

	std::string Mutated(const std::string& Text, FRng& Rng)
	{
		std::vector<std::string> Lines = LinesOf(Text);
		const std::uint32_t Times = 1 + Pick(Rng, 4);
		for (std::uint32_t Time = 0; Time < Times && !Lines.empty(); ++Time)
		{
			const std::uint32_t At = Pick(Rng, 3) == 0 ? Pick(Rng, std::min<std::uint32_t>(16, static_cast<std::uint32_t>(Lines.size()))) : Pick(Rng, static_cast<std::uint32_t>(Lines.size()));
			switch (Pick(Rng, 12))
			{
			case 0: Lines.erase(Lines.begin() + At); break;
			case 1: Lines.insert(Lines.begin() + Pick(Rng, static_cast<std::uint32_t>(Lines.size())), std::string(Lines[At])); break;
			case 2: std::swap(Lines[At], Lines[Pick(Rng, static_cast<std::uint32_t>(Lines.size()))]); break;
			case 3: Lines.resize(At + 1); break;
			case 4: case 5: MutateState(Lines[At], Rng); break;
			default: MutateLine(Lines[At], Rng); break;
			}
		}
		std::string Out;
		for (const std::string& Line : Lines)
		{
			Out += Line + "\n";
		}
		if (Pick(Rng, 10) == 0) { Out.resize(Pick(Rng, static_cast<std::uint32_t>(Out.size() + 1))); }
		return Out;
	}

	void Exercise(const std::string& Text, const SessionReplay::FTables& T)
	{
		const std::uint8_t* Data = reinterpret_cast<const std::uint8_t*>(Text.data());
		const SessionSim::FLog Log = SessionSim::ParseLog(Text);
		for (const SessionSim::FLine& Line : Log.Lines)
		{
			SessionSim::FLine Again;
			std::string Problem;
			if (!SessionSim::Parse(SessionSim::Format(Line), Again, Problem) || SessionSim::Format(Again) != SessionSim::Format(Line))
			{
				Finding("log-line-changes", Problem + " " + SessionSim::Format(Line).substr(0, 300), Data, Text.size());
			}
		}
		const SessionReplay::FReplay Replay = SessionReplay::Play(Log, T);
		if (!Replay.bPlayed && Replay.Problems.empty())
		{
			Finding("log-refused-without-a-reason", "", Data, Text.size());
		}
		for (const auto& [Day, Facts] : Replay.Facts.Days)
		{
			if (Facts.AwakeMs < 0 || Facts.QuietMs < 0 || Facts.NeededMs < 0 || Facts.HandsOnMs < 0 || Day < 0)
			{
				Finding("log-time-below-zero", "day " + std::to_string(Day), Data, Text.size());
			}
		}
		SessionReplay::ClosestPlayer(Replay.Facts, T);
	}
}

int main(int, char** Args)
{
	const double Seconds = std::atof(Args[2]);
	FRng Rng(static_cast<std::uint32_t>(std::atoi(Args[3])) * 2654435761u | 1u);
	const SessionReplay::FTables T = SessionReplay::LoadTables(Root(), "VersionOne");
	std::vector<std::string> Logs;
	for (const auto& Entry : std::filesystem::directory_iterator(Args[1]))
	{
		const FBytes Bytes = ReadWhole(Entry.path().string());
		Logs.emplace_back(Bytes.begin(), Bytes.end());
		const std::vector<std::string> Lines = LinesOf(Logs.back());
		// Short ones too, so most of the time goes on damage and not on playing the week.
		for (const std::size_t Length : { std::size_t(20), std::size_t(60), std::size_t(150) })
		{
			std::string Short;
			for (std::size_t Index = 0; Index < std::min(Length, Lines.size()); ++Index) { Short += Lines[Index] + "\n"; }
			Logs.push_back(Short);
			Logs.push_back(Short);
		}
		const SessionReplay::FReplay Good = SessionReplay::Play(SessionSim::ParseLog(Logs[Logs.size() - 7]), T);
		if (!Good.bPlayed || Good.DifferenceCount > 0)
		{
			std::fprintf(stderr, "FINDING: the undamaged log %s doesn't play cleanly\n", Entry.path().c_str());
		}
	}
	const auto Start = std::chrono::steady_clock::now();
	long Runs = 0;
	while (std::chrono::duration<double>(std::chrono::steady_clock::now() - Start).count() < Seconds)
	{
		const std::string Text = Mutated(Logs[Pick(Rng, static_cast<std::uint32_t>(Logs.size()))], Rng);
		Guard::Current.assign(Text.begin(), Text.end());
		++Runs;
		GUARDED(4000, Exercise(Text, T));
	}
	std::fprintf(stderr, "%ld logs, %d hangs\n", Runs, static_cast<int>(Guard::Hangs));
	return 0;
}
