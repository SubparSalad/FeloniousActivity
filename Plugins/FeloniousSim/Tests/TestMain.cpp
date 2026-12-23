// Runs every test the test files registered with SIM_TEST, in the order they were
// declared, and prints which passed. Run them with: bash Tools/test-sim.sh
// "sim-tests --count" prints how many there are and "sim-tests 12" runs only the twelfth,
// so Tools/stress-saves/run.sh can run them side by side.

#include "TestFramework.h"

#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <string>

int main(int ArgumentCount, char** Arguments)
{
	// Line by line, so a test that crashes still leaves its name and what it printed.
	std::setvbuf(stdout, nullptr, _IOLBF, BUFSIZ);

	const std::size_t Count = SimTest::AllTests().size();
	std::size_t First = 1;
	std::size_t Last = Count;
	if (ArgumentCount > 1)
	{
		if (std::string(Arguments[1]) == "--count")
		{
			std::printf("%zu\n", Count);
			return 0;
		}
		First = Last = std::strtoul(Arguments[1], nullptr, 10);
		if (First < 1 || First > Count)
		{
			std::printf("There is no test %s: they are numbered 1 to %zu.\n", Arguments[1], Count);
			return 1;
		}
	}

	int Failed = 0;
	for (std::size_t Number = First; Number <= Last; ++Number)
	{
		const SimTest::FTestCase& Test = SimTest::AllTests()[Number - 1];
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
	const int Ran = static_cast<int>(Last - First + 1);
	std::printf("\n%d of %d tests passed.\n", Ran - Failed, Ran);
	return Failed == 0 ? 0 : 1;
}
