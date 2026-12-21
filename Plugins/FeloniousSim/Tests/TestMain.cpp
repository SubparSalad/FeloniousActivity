// Runs every test the test files registered with SIM_TEST, in the order they were
// declared, and prints which passed. Run them with: bash Tools/test-sim.sh

#include "TestFramework.h"

#include <cstdio>

int main()
{
	int Failed = 0;
	for (const SimTest::FTestCase& Test : SimTest::AllTests())
	{
		SimTest::FailuresInCurrentTest() = 0;
		std::printf("%s\n", Test.Name);
		Test.Run();
		if (SimTest::FailuresInCurrentTest() > 0)
		{
			++Failed;
			std::printf("  FAILED\n");
		}
		else
		{
			std::printf("  ok\n");
		}
	}
	std::printf("\n%d of %zu tests passed.\n", static_cast<int>(SimTest::AllTests().size()) - Failed, SimTest::AllTests().size());
	return Failed == 0 ? 0 : 1;
}
