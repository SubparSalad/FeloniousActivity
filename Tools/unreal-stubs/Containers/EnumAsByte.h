// A stand-in for Unreal's Containers/EnumAsByte.h. See CoreMinimal.h in this folder.
// Module: Core

#pragma once

#include "CoreMinimal.h"

// An old-style enum kept in one byte.
template <class InEnumType>
class TEnumAsByte
{
public:
	constexpr TEnumAsByte();
	constexpr TEnumAsByte(InEnumType InValue);
	constexpr operator InEnumType() const;
};
