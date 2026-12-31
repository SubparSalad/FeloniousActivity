// The one-room demo is also the debug room: console commands that jump to a situation and
// show what's inside, typed while the game plays. They only run on the server (your own
// window when you play alone), and none of this is in a Shipping build.
// The commands and how to add one: docs/guides/debug-room.md.

#pragma once

#include "CoreMinimal.h"

#define FA_WITH_DEBUG_ROOM (!UE_BUILD_SHIPPING)

#if FA_WITH_DEBUG_ROOM

#include "HAL/IConsoleManager.h"

class UWorld;

namespace FeloniousDebug
{
	/** What a command does. Args is what was typed after its name. */
	using FCommandFunction = void (*)(const TArray<FString>& Args, UWorld& World, FOutputDevice& Out);
	/** Adds a system's own lines to "fa.Look". */
	using FReadoutFunction = void (*)(UWorld& World, TArray<FString>& Lines);
	/** Moves the game's time on by whole in-game hours. False when this world has no clock to move. */
	using FTimeSkipper = bool (*)(UWorld& World, int32 Hours);

	/**
	 * A debug command, in one line in the system's own .cpp file:
	 *     static FeloniousDebug::FCommand GMyCommand(TEXT("fa.Thing"), TEXT("What it does."), &DoThing);
	 * A client that types it is refused, so the function can assume it runs on the server.
	 */
	class FELONIOUSSIM_API FCommand
	{
	public:
		FCommand(const TCHAR* Name, const TCHAR* Help, FCommandFunction Function);

	private:
		FAutoConsoleCommandWithWorldArgsAndOutputDevice Command;
	};

	/** Shows this system's lines in "fa.Look". */
	FELONIOUSSIM_API void AddReadout(FReadoutFunction Readout);

	/**
	 * The system that owns the clock (the Game Clock) registers here, so "fa.SkipHours",
	 * "fa.NextOrder" and "fa.NextVisitor" move the clock instead of pushing each plant, jar
	 * and phone on its own.
	 */
	FELONIOUSSIM_API void SetTimeSkipper(FTimeSkipper Skipper);

	/** Writes a line to the console and shows it on screen. */
	FELONIOUSSIM_API void Say(FOutputDevice& Out, const FString& Line);
}

#endif
