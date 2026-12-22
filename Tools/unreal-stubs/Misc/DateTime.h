// A stand-in for Unreal's Misc/DateTime.h. See CoreMinimal.h in this folder.
// Module: Core

#pragma once

#include "CoreMinimal.h"

struct FDateTime
{
	FDateTime();
	explicit FDateTime(int64 InTicks);
	static FDateTime Now();
	static FDateTime UtcNow();
	int64 GetTicks() const;
	int64 ToUnixTimestamp() const;
	FString ToString() const;
};
