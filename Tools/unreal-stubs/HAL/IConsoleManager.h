// A stand-in for Unreal's HAL/IConsoleManager.h. See CoreMinimal.h in this folder.
// Module: Core

#pragma once

#include "CoreMinimal.h"

class UWorld;

enum EConsoleVariableFlags { ECVF_Default = 0x0, ECVF_Cheat = 0x1 };

struct FConsoleCommandWithWorldArgsAndOutputDeviceDelegate
{
	template <class Functor>
		requires std::is_invocable_r_v<void, Functor, const TArray<FString>&, UWorld*, FOutputDevice&>
	static FConsoleCommandWithWorldArgsAndOutputDeviceDelegate CreateLambda(Functor&&) { return {}; }
};

class FAutoConsoleCommandWithWorldArgsAndOutputDevice
{
public:
	FAutoConsoleCommandWithWorldArgsAndOutputDevice(const TCHAR* Name, const TCHAR* Help,
		const FConsoleCommandWithWorldArgsAndOutputDeviceDelegate& Command, uint32 Flags = ECVF_Default);
	FAutoConsoleCommandWithWorldArgsAndOutputDevice(const FAutoConsoleCommandWithWorldArgsAndOutputDevice&) = delete;
};
