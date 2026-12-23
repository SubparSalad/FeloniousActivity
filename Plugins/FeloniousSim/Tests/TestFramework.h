// A very small test runner, so the plant model can be tested with nothing but a
// C++ compiler. Run every test with: bash Tools/test-sim.sh

#pragma once

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace SimTest
{
	struct FTestCase
	{
		const char* Name;
		void (*Run)();
	};

	inline std::vector<FTestCase>& AllTests()
	{
		static std::vector<FTestCase> Tests;
		return Tests;
	}

	inline int& FailuresInCurrentTest()
	{
		static int Failures = 0;
		return Failures;
	}

	struct FRegister
	{
		FRegister(const char* Name, void (*Run)())
		{
			AllTests().push_back({ Name, Run });
		}
	};

	inline void Fail(const char* File, int Line, const std::string& Message)
	{
		std::printf("    FAIL %s:%d: %s\n", File, Line, Message.c_str());
		++FailuresInCurrentTest();
	}

	// The memory-check build (Tools/stress-saves/run.sh suite) is several times slower on
	// purpose, so a stopwatch there says nothing about the game. It gets more room. So does a
	// build that doesn't optimize the tests (Tools/test-sim.sh), where they take up to twice as
	// long. Any other build holds every speed limit exactly.
#if defined(__SANITIZE_ADDRESS__)
	inline constexpr double SpeedAllowance = 20.0;
#elif defined(__has_feature)
#if __has_feature(address_sanitizer)
	inline constexpr double SpeedAllowance = 20.0;
#elif !defined(__OPTIMIZE__)
	inline constexpr double SpeedAllowance = 2.0;
#else
	inline constexpr double SpeedAllowance = 1.0;
#endif
#elif !defined(__OPTIMIZE__)
	inline constexpr double SpeedAllowance = 2.0;
#else
	inline constexpr double SpeedAllowance = 1.0;
#endif

	inline std::string Num(double Value)
	{
		char Buffer[64];
		std::snprintf(Buffer, sizeof(Buffer), "%.4g", Value);
		return Buffer;
	}
}

#define SIM_CONCAT_INNER(A, B) A##B
#define SIM_CONCAT(A, B) SIM_CONCAT_INNER(A, B)

// Declares a test. The name is a sentence that says what must be true.
#define SIM_TEST(Name)                                                        \
	static void SIM_CONCAT(SimTestBody_, __LINE__)();                          \
	static SimTest::FRegister SIM_CONCAT(SimTestRegister_, __LINE__)(Name,     \
		&SIM_CONCAT(SimTestBody_, __LINE__));                                  \
	static void SIM_CONCAT(SimTestBody_, __LINE__)()

#define EXPECT_TRUE(Condition, Message)                                        \
	do                                                                         \
	{                                                                          \
		if (!(Condition))                                                      \
		{                                                                      \
			SimTest::Fail(__FILE__, __LINE__, std::string(Message));           \
		}                                                                      \
	} while (false)

#define EXPECT_LT(A, B, What)                                                  \
	EXPECT_TRUE((A) < (B), std::string(What) + ": expected " + SimTest::Num(A) + " < " + SimTest::Num(B))

#define EXPECT_LE(A, B, What)                                                  \
	EXPECT_TRUE((A) <= (B), std::string(What) + ": expected " + SimTest::Num(A) + " <= " + SimTest::Num(B))

#define EXPECT_GT(A, B, What)                                                  \
	EXPECT_TRUE((A) > (B), std::string(What) + ": expected " + SimTest::Num(A) + " > " + SimTest::Num(B))

#define EXPECT_GE(A, B, What)                                                  \
	EXPECT_TRUE((A) >= (B), std::string(What) + ": expected " + SimTest::Num(A) + " >= " + SimTest::Num(B))

// How long something took. Use this for every speed limit, never EXPECT_LT.
#define EXPECT_SECONDS(Seconds, Limit, What) EXPECT_LT(Seconds, (Limit) * SimTest::SpeedAllowance, What)

#define EXPECT_NEAR(A, B, Tolerance, What)                                     \
	EXPECT_TRUE(std::fabs(static_cast<double>(A) - static_cast<double>(B)) <= (Tolerance), \
		std::string(What) + ": expected " + SimTest::Num(A) + " within " + SimTest::Num(Tolerance) + " of " + SimTest::Num(B))
