// The story in the save. See StorySaveSections.h.

#include "Saving/StorySaveSections.h"

#include <set>

namespace SaveSim
{
	namespace
	{
		constexpr std::uint16_t PlayedField = 1;
		constexpr std::uint16_t FlagField = 2;
		constexpr std::uint16_t RunningField = 3;
		constexpr std::uint16_t ToldField = 4;
		constexpr std::uint16_t ToldDayField = 5;
		constexpr std::uint16_t StartedField = 6;

		constexpr std::uint16_t IdField = 1;
		constexpr std::uint16_t RowField = 2;
		constexpr std::uint16_t AwaitingField = 3;
		constexpr std::uint16_t ThenField = 4;

		// What a number in the section can be.
		constexpr std::int32_t MostScenes = 2000000000; // room to count on from without overflowing
		constexpr std::int32_t LastDay = 2000000;
	}

	FSection WriteStory(const StorySim::FStoryState& Story)
	{
		FFieldWriter Out;
		for (const std::string& Scene : Story.Played)
		{
			Out.WriteString(PlayedField, Scene);
		}
		for (const std::string& Flag : Story.Flags)
		{
			Out.WriteString(FlagField, Flag);
		}
		for (const StorySim::FRunningScene& Running : Story.Running)
		{
			Out.WriteObjectWith(RunningField, [&Running](FFieldWriter& Entry)
			{
				Entry.WriteInt32(IdField, Running.Id);
				Entry.WriteString(RowField, Running.Row);
				Entry.WriteBool(AwaitingField, Running.bAwaitingAnswer);
				for (const std::string& Scene : Running.Then)
				{
					Entry.WriteString(ThenField, Scene);
				}
			});
		}
		for (const std::string& Row : Story.Told)
		{
			Out.WriteString(ToldField, Row);
		}
		Out.WriteInt32(ToldDayField, Story.ToldDay);
		Out.WriteInt32(StartedField, Story.ScenesStarted);
		return FinishSection(StoryVersion, Out);
	}

	bool ReadStory(const FSection& Section, StorySim::FStoryState& Out, std::string& OutProblem)
	{
		FFieldReader In;
		if (!OpenSection(Section, StoryVersion, "story", In, OutProblem))
		{
			return false;
		}
		StorySim::FStoryState Story;
		bool bWhole = In.ReadInt32(StartedField, Story.ScenesStarted);
		In.ReadInt32(ToldDayField, Story.ToldDay);
		bWhole = bWhole && Story.ScenesStarted >= 0 && Story.ScenesStarted <= MostScenes && Story.ToldDay >= 0 && Story.ToldDay <= LastDay;
		std::set<std::int32_t> Numbers;
		Story.Played = In.ReadStrings(PlayedField);
		Story.Flags = In.ReadStrings(FlagField);
		Story.Told = In.ReadStrings(ToldField);
		for (const FFieldReader& Entry : In.ReadObjects(RunningField))
		{
			StorySim::FRunningScene Running;
			Entry.ReadInt32(IdField, Running.Id);
			Entry.ReadString(RowField, Running.Row);
			Entry.ReadBool(AwaitingField, Running.bAwaitingAnswer);
			Running.Then = Entry.ReadStrings(ThenField);
			// A conversation's number is one that was given out, and no other's.
			bWhole = bWhole && Entry.IsValid() && !Running.Row.empty() && Running.Id >= 1 && Running.Id <= Story.ScenesStarted && Numbers.insert(Running.Id).second;
			Story.Running.push_back(Running);
		}
		if (!bWhole)
		{
			OutProblem = "The story in the save is damaged.";
			return false;
		}
		Out = Story;
		return true;
	}
}
