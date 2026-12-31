#include "Audio/SoundTakes.h"

#include <cstdlib>
#include <algorithm>
#include <cstdio>

namespace AudioSim
{
	namespace
	{
		bool IsDigit(char Letter)
		{
			return Letter >= '0' && Letter <= '9';
		}
	}

	std::string_view WithoutTake(std::string_view File)
	{
		const size_t Length = File.size();
		const bool bHasTake = Length > 3 && File[Length - 3] == '_' && IsDigit(File[Length - 2]) && IsDigit(File[Length - 1]);
		return bHasTake ? File.substr(0, Length - 3) : File;
	}

	std::string FileOfTake(std::string_view Sound, int Takes, int Take)
	{
		if (Takes <= 1 || Sound.substr(0, 3) != "MS_")
		{
			return std::string(Sound);
		}
		char Number[16];
		std::snprintf(Number, sizeof(Number), "_%02d", std::clamp(Take, 1, Takes));
		return "SW_" + std::string(Sound.substr(3)) + Number;
	}

	std::vector<std::string> RecordingsFor(std::string_view File, const std::vector<std::string>& Files)
	{
		std::vector<std::string> Found;
		const std::string_view Wanted = WithoutTake(File);
		std::copy_if(Files.begin(), Files.end(), std::back_inserter(Found),
			[Wanted](const std::string& Each) { return WithoutTake(Each) == Wanted; });
		std::sort(Found.begin(), Found.end()); // a folder is read in any order
		return Found;
	}

	int PickTake(int Count, int Last, CraftSim::FRandom& Random)
	{
		if (Count <= 1)
		{
			return 0;
		}
		const bool bSkip = Last >= 0 && Last < Count;
		const int Choices = bSkip ? Count - 1 : Count;
		const int Pick = std::min(static_cast<int>(CraftSim::NextUnit(Random) * static_cast<float>(Choices)), Choices - 1);
		return bSkip && Pick >= Last ? Pick + 1 : Pick;
	}

	std::size_t WhereSoundBegins(const std::int16_t* Samples, std::size_t Frames, int Channels, int Rate)
	{
		// Quiet is a fiftieth of the loudest moment: 34 dB under it, which nobody hears right before a snip.
		constexpr int Quiet = 50;
		const std::size_t Count = Frames * static_cast<std::size_t>(Channels);
		int Loudest = 0;
		for (std::size_t Index = 0; Index < Count; ++Index)
		{
			Loudest = std::max(Loudest, std::abs(static_cast<int>(Samples[Index])));
		}
		if (Loudest == 0)
		{
			return 0;
		}
		std::size_t First = 0;
		while (std::abs(static_cast<int>(Samples[First])) * Quiet < Loudest)
		{
			++First;
		}
		const std::size_t Frame = First / static_cast<std::size_t>(Channels);
		const std::size_t Kept = static_cast<std::size_t>(Rate / 100);
		return Frame > Kept ? Frame - Kept : 0;
	}
}
