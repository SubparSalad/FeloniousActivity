// A plain loop: take a good save, damage it past the checksum, read it, play on. Goes on
// after a hang (each one is kept once per place it hung) and counts what the readers let in.
//   loop_sections <seeds folder> <seconds> <random seed> [readers]
#include "exercise.h"

#include <chrono>
#include <csetjmp>
#include <csignal>
#include <filesystem>
#include <sanitizer/common_interface_defs.h>
#include <sys/time.h>

using namespace Stress;

namespace
{
	sigjmp_buf Out;
	volatile sig_atomic_t Hangs = 0;
	FBytes Current;

	void OnAlarm(int)
	{
		Hangs = Hangs + 1;
		if (Hangs <= 6)
		{
			std::fprintf(stderr, "HANG number %d\n", static_cast<int>(Hangs));
			__sanitizer_print_stack_trace();
			const char* Folder = std::getenv("STRESS_OUT");
			WriteWhole(std::string(Folder ? Folder : ".") + "/hang" + std::to_string(Hangs) + ".bin", Current);
		}
		siglongjmp(Out, 1);
	}

	void Arm(int Milliseconds)
	{
		itimerval Timer{};
		Timer.it_value.tv_sec = Milliseconds / 1000;
		Timer.it_value.tv_usec = (Milliseconds % 1000) * 1000;
		setitimer(ITIMER_REAL, &Timer, nullptr);
	}
}

int main(int Count, char** Args)
{
	const double Seconds = std::atof(Args[2]);
	FRng Rng(static_cast<std::uint32_t>(std::atoi(Args[3])) * 2654435761u | 1u);
	const bool bReadersOnly = Count > 4;
	std::vector<FSections> Seeds;
	for (const auto& Entry : std::filesystem::directory_iterator(Args[1]))
	{
		FSections Sections;
		std::uint64_t Sequence = 0;
		if (SaveSim::DecodeSnapshot(ReadWhole(Entry.path().string()), Sections, Sequence) == SaveSim::EDecode::Ok)
		{
			Seeds.push_back(Sections);
		}
	}
	// By what they hold, so each kind of section gets its share.
	std::map<std::uint16_t, std::vector<std::size_t>> ByType;
	for (std::size_t Index = 0; Index < Seeds.size(); ++Index)
	{
		if (Seeds[Index].size() <= 4)
		{
			ByType[Seeds[Index].begin()->first.Type].push_back(Index);
		}
	}
	std::vector<std::uint16_t> Types;
	for (const auto& [Type, List] : ByType)
	{
		Types.push_back(Type);
		if (Type >= 30) { Types.push_back(Type); Types.push_back(Type); }
		if (Type == 30) { Types.push_back(Type); Types.push_back(Type); }
	}
	std::signal(SIGALRM, OnAlarm);
	const auto Start = std::chrono::steady_clock::now();
	std::map<std::uint16_t, std::pair<long, long>> Let; // tried, let in
	long Runs = 0;
	while (std::chrono::duration<double>(std::chrono::steady_clock::now() - Start).count() < Seconds)
	{
		const std::uint16_t Type = Types[Pick(Rng, static_cast<std::uint32_t>(Types.size()))];
		const std::vector<std::size_t>& List = ByType[Type];
		FSections Sections = Seeds[List[Pick(Rng, static_cast<std::uint32_t>(List.size()))]];
		const std::uint32_t Times = 1 + Pick(Rng, 3);
		for (std::uint32_t Index = 0; Index < Times; ++Index)
		{
			MutateSections(Sections, Rng);
		}
		Current = SaveSim::EncodeSnapshot(Sections, 1);
		++Runs;
		if (sigsetjmp(Out, 1) == 0)
		{
			Arm(1500);
			ExerciseSave(Sections, HashOf(Current.data(), Current.size()), FContext{ Current.data(), Current.size() }, bReadersOnly);
			Arm(0);
		}
		else
		{
			std::signal(SIGALRM, OnAlarm);
		}
	}
	std::fprintf(stderr, "%ld saves, %d hangs\n", Runs, static_cast<int>(Hangs));
	return 0;
}
