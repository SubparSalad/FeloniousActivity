// What the play tests ask before they touch a save: whether it is the tests' own, in Saved/SaveGames/FeloniousTests.
// They play in, and delete, whatever save the game has open, so a wrong answer has to end the test at once.

#pragma once

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Saving/SaveGameSubsystem.h"

namespace TestSave
{
	/** Whether the open save is the tests' own. The test fails if not, and must stop there. */
	inline bool IsTheTests(FAutomationTestBase& Test, const UObject* InGame)
	{
		const USaveGameSubsystem* Save = USaveGameSubsystem::Get(InGame);
		return Test.TestTrue(TEXT("the save is the tests' own"), Save && Save->GetOpenFolder().EndsWith(TEXT("FeloniousTests")));
	}

	/** Deletes the open save, after asking once more. */
	inline bool Delete(FAutomationTestBase& Test, const UObject* InGame)
	{
		return IsTheTests(Test, InGame) && USaveGameSubsystem::Get(InGame)->DeleteSave();
	}
}

#endif
