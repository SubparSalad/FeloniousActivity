// Finds a name from a data table among a model's own names.
//
// The names are compared as FNames, never as text. An FName ignores capitals, and in a
// packaged game it may give its text back in other capitals than the table has: if
// Unreal met "door" before our "Door", both read "door" from then on. Comparing the text
// would work in the editor and break only in the packaged game.

#pragma once

#include "CoreMinimal.h"

/** The place of Name in Names, or INDEX_NONE if the model has no such name. */
inline int32 FindModelName(const char* const* Names, int32 Count, const FName& Name)
{
	for (int32 Index = 0; Index < Count; ++Index)
	{
		if (Name == FName(UTF8_TO_TCHAR(Names[Index])))
		{
			return Index;
		}
	}
	return INDEX_NONE;
}
