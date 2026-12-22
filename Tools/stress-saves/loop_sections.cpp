// A plain loop: take a good save, damage it past the checksum, read it, play on. Goes on
// after a hang.
//   loop_sections <seeds folder> <seconds> <random seed> [readers]
#include "exercise.h"
#include "guard.h"

#include <chrono>
#include <filesystem>

using namespace Stress;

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
	const auto Start = std::chrono::steady_clock::now();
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
		FBytes& Current = Guard::Current;
		Current = SaveSim::EncodeSnapshot(Sections, 1);
		++Runs;
		GUARDED(1500, ExerciseSave(Sections, HashOf(Current.data(), Current.size()), FContext{ Current.data(), Current.size() }, bReadersOnly));
	}
	std::fprintf(stderr, "%ld saves, %d hangs\n", Runs, static_cast<int>(Guard::Hangs));
	return 0;
}
