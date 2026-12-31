// Which file a sound comes from. A sound can have takes, SW_Snip_01 to SW_Snip_04, so that a repeat doesn't grate, and a
// recording kept only on this computer can stand in for the sound made from code that has the same name.
//
// Plain C++ without any Unreal types. Tested in Tests/SoundTakesTests.cpp.

#pragma once

#include "Crafting/CraftModel.h" // CraftSim::FRandom

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace AudioSim
{
	// The name without its take: SW_Snip for SW_Snip_03. A name without a take stays as it is.
	std::string_view WithoutTake(std::string_view File);

	// The file a table's sound means. A row with takes names a set, MS_Snip, and its files are SW_Snip_01 and up.
	std::string FileOfTake(std::string_view Sound, int Takes, int Take);

	// Every recording that can stand in for File: those with its name, whatever their take. Files are names without .wav.
	std::vector<std::string> RecordingsFor(std::string_view File, const std::vector<std::string>& Files);

	// A take from 0 to Count - 1, never Last again when there is another one. Below 0 for Last means none was played yet.
	int PickTake(int Count, int Last, CraftSim::FRandom& Random);

	// The frame a recording's sound begins at. The quiet before it would make your hands feel late, so it is skipped,
	// all but the last hundredth of a second. 0 for a recording that is silent all through.
	std::size_t WhereSoundBegins(const std::int16_t* Samples, std::size_t Frames, int Channels, int Rate);
}
