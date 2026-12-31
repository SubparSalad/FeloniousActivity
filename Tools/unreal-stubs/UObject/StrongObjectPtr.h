// A stand-in for Unreal's UObject/StrongObjectPtr.h. See CoreMinimal.h in this folder.
// Module: CoreUObject

#pragma once

#include "CoreMinimal.h"
#include "UObject/ObjectMacros.h"

// Keeps an object from being cleaned up for as long as this pointer is around, for code
// that isn't in a UPROPERTY.
template <typename ObjectType>
class TStrongObjectPtr
{
public:
	TStrongObjectPtr();
	explicit TStrongObjectPtr(ObjectType* InObject);
	TStrongObjectPtr(const TStrongObjectPtr&);
	TStrongObjectPtr(TStrongObjectPtr&&) noexcept;
	TStrongObjectPtr& operator=(const TStrongObjectPtr&);
	TStrongObjectPtr& operator=(TStrongObjectPtr&&) noexcept;
	~TStrongObjectPtr();

	void Reset(ObjectType* InNewObject = nullptr);
	ObjectType* Get() const;
	bool IsValid() const;
	explicit operator bool() const;
	ObjectType* operator->() const;
	ObjectType& operator*() const;
};
