// A stand-in for Unreal's Misc/AutomationTest.h: the tests under Tools > Test Automation.
// See CoreMinimal.h in this folder.
// Module: Core

#pragma once

#include "CoreMinimal.h"

enum class EAutomationTestFlags : uint32
{
	None = 0,
	EditorContext = 1 << 0,
	ClientContext = 1 << 1,
	ServerContext = 1 << 2,
	CommandletContext = 1 << 3,
	SmokeFilter = 1 << 24,
	EngineFilter = 1 << 25,
	ProductFilter = 1 << 26,
	PerfFilter = 1 << 27,
	StressFilter = 1 << 28
};

constexpr EAutomationTestFlags operator|(EAutomationTestFlags A, EAutomationTestFlags B)
{
	return static_cast<EAutomationTestFlags>(static_cast<uint32>(A) | static_cast<uint32>(B));
}

namespace EAutomationExpectedMessageFlags
{
	enum MatchType
	{
		Exact,
		Contains,
	};
}

namespace EAutomationExpectedErrorFlags
{
	enum MatchType { Exact, Contains };
}

class FAutomationTestBase
{
public:
	FAutomationTestBase(const FString& InName, const bool bInComplexTask);
	virtual ~FAutomationTestBase();

	// Unreal fails a test that logs an error, unless the test said it was coming. The text is a
	// pattern (a "regular expression"), and 0 means any number of times, but at least once.
	void AddExpectedError(FString ExpectedErrorPattern, EAutomationExpectedErrorFlags::MatchType InCompareType = EAutomationExpectedErrorFlags::Contains, int32 Occurrences = 1);

	void AddExpectedMessage(FString ExpectedPatternString, ELogVerbosity::Type ExpectedVerbosity,
		EAutomationExpectedMessageFlags::MatchType CompareType = EAutomationExpectedMessageFlags::Contains, int32 Occurrences = 1);

	void AddError(const FString& InError, int32 StackOffset = 0);
	void AddInfo(const FString& InLogItem, int32 StackOffset = 0);

	bool TestTrue(const TCHAR* What, bool Value);
	bool TestTrue(const FString& What, bool Value);
	bool TestFalse(const TCHAR* What, bool Value);
	bool TestFalse(const FString& What, bool Value);
	bool TestEqual(const TCHAR* What, int32 Actual, int32 Expected);
	bool TestEqual(const TCHAR* What, float Actual, float Expected, float Tolerance = 1.e-4f);
	bool TestEqual(const TCHAR* What, double Actual, double Expected, double Tolerance = 1.e-4);
	bool TestEqual(const TCHAR* What, const FString& Actual, const FString& Expected);
	bool TestEqual(const FString& What, const FString& Actual, const FString& Expected);

protected:
	virtual bool RunTest(const FString& Parameters) = 0;
};

// The name is what the test window shows, with a dot between each folder.
#define IMPLEMENT_SIMPLE_AUTOMATION_TEST(TClass, PrettyName, TFlags) \
	class TClass : public FAutomationTestBase \
	{ \
	public: \
		explicit TClass(const FString& InName) : FAutomationTestBase(InName, false) {} \
		static constexpr EAutomationTestFlags FlagsStandIn = TFlags; \
		static constexpr const char* NameStandIn = PrettyName; \
	\
	protected: \
		virtual bool RunTest(const FString& Parameters) override; \
	}; \
	namespace \
	{ \
		TClass TClass##AutomationTestInstance(TEXT(#TClass)); \
	}
