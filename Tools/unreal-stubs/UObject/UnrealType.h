// A stand-in for the part of Unreal's UObject/UnrealType.h (and UObject/Field.h) that reads
// a struct's values by name. See CoreMinimal.h in this folder.
// Module: CoreUObject

#pragma once

#include "CoreMinimal.h"
#include "UObject/ObjectMacros.h"

class FField
{
public:
	virtual ~FField();
	FString GetName() const;
	FName GetFName() const;
};

class FProperty : public FField
{
public:
	bool Identical_InContainer(const void* A, const void* B, int32 ArrayIndex = 0, uint32 PortFlags = 0) const;
};

class FTextProperty : public FProperty
{
public:
	const FText& GetPropertyValue_InContainer(const void* A, int32 ArrayIndex = 0) const;
};

template <typename FieldType>
FieldType* CastField(FField* Src);
template <typename FieldType>
const FieldType* CastField(const FField* Src);

template <class T>
class TFieldIterator
{
public:
	explicit TFieldIterator(const UStruct* InStruct);
	explicit operator bool() const;
	bool operator!() const;
	void operator++();
	T* operator*() const;
	T* operator->() const;
};
