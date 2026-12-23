// A stand-in for Unreal's UObject/UObjectIterator.h. See CoreMinimal.h in this folder.
// Module: CoreUObject

#pragma once

#include "CoreMinimal.h"

template <class T>
class TObjectIterator
{
public:
	TObjectIterator();
	explicit operator bool() const;
	TObjectIterator& operator++();
	T* operator*() const;
	T* operator->() const;
};
