// Stand-in for Unreal's Containers/Ticker.h. See Tools/unreal-stubs/README.md.
#pragma once

#include "CoreMinimal.h"

// Only what the settings use: a function called once, a while from now.
class FTickerDelegate
{
public:
	template <typename UserClass, typename FunctorType>
	static FTickerDelegate CreateWeakLambda(UserClass* InUserObject, FunctorType&& InFunctor)
	{
		(void)InUserObject;
		(void)static_cast<bool>(InFunctor(0.f));
		return FTickerDelegate();
	}
};

class FTSTicker
{
public:
	struct FDelegateHandle
	{
		bool IsValid() const;
		void Reset();
	};

	static FTSTicker& GetCoreTicker();
	FDelegateHandle AddTicker(const FTickerDelegate& InDelegate, float InDelay = 0.0f);
	static void RemoveTicker(FDelegateHandle Handle);
};
