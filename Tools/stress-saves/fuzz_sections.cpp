// Damaged and absurd save sections, past the checksum, read by every reader and then played.
#include "exercise.h"

using namespace Stress;

extern "C" std::size_t LLVMFuzzerMutate(std::uint8_t* Data, std::size_t Size, std::size_t MaxSize);

extern "C" std::size_t LLVMFuzzerCustomMutator(std::uint8_t* Data, std::size_t Size, std::size_t MaxSize, unsigned int Seed)
{
	FRng Rng(Seed | 1u);
	FSections Sections;
	std::uint64_t Sequence = 0;
	if (SaveSim::DecodeSnapshot(FBytes(Data, Data + Size), Sections, Sequence) != SaveSim::EDecode::Ok || Pick(Rng, 50) == 0)
	{
		return LLVMFuzzerMutate(Data, Size, MaxSize);
	}
	const std::uint32_t Times = 1 + Pick(Rng, 3);
	for (std::uint32_t Index = 0; Index < Times; ++Index)
	{
		MutateSections(Sections, Rng);
	}
	const FBytes Out = SaveSim::EncodeSnapshot(Sections, Sequence);
	if (Out.size() > MaxSize)
	{
		return Size;
	}
	std::memcpy(Data, Out.data(), Out.size());
	return Out.size();
}

// Takes sections from two saves.
extern "C" std::size_t LLVMFuzzerCustomCrossOver(const std::uint8_t* Data1, std::size_t Size1, const std::uint8_t* Data2, std::size_t Size2,
	std::uint8_t* Out, std::size_t MaxOutSize, unsigned int Seed)
{
	FRng Rng(Seed | 1u);
	FSections One, Two;
	std::uint64_t Sequence = 0;
	if (SaveSim::DecodeSnapshot(FBytes(Data1, Data1 + Size1), One, Sequence) != SaveSim::EDecode::Ok
		|| SaveSim::DecodeSnapshot(FBytes(Data2, Data2 + Size2), Two, Sequence) != SaveSim::EDecode::Ok)
	{
		return 0;
	}
	for (const auto& [Id, Section] : Two)
	{
		if (Pick(Rng, 2) == 0)
		{
			One[Id] = Section;
		}
	}
	const FBytes Bytes = SaveSim::EncodeSnapshot(One, Sequence);
	if (Bytes.size() > MaxOutSize)
	{
		return 0;
	}
	std::memcpy(Out, Bytes.data(), Bytes.size());
	return Bytes.size();
}

extern "C" int LLVMFuzzerInitialize(int*, char***)
{
	Tables();
	return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* Data, std::size_t Size)
{
	FSections Sections;
	std::uint64_t Sequence = 0;
	if (SaveSim::DecodeSnapshot(FBytes(Data, Data + Size), Sections, Sequence) != SaveSim::EDecode::Ok)
	{
		return 0;
	}
	ExerciseSave(Sections, HashOf(Data, Size), FContext{ Data, Size });
	return 0;
}
