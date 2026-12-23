The save tests that run in the editor never read the journal, the file that holds what changed since the last tidy-up: they still passed when it was never written. A new test reads a save back from the journal alone, as after a crash.

Found: 2026-12-23
Fixed: 2026-12-23
Where: tools
Link: https://github.com/SubparSalad/FeloniousActivity/pull/230
Commit: baae4f4c167a
Title: The save tests in the editor never read the journal
Page: checks-and-scripts

## What was broken

```diff
@@ SaveGameSubsystem.cpp @@
  void USaveGameSubsystem::Deinitialize()
  {
      …
      if (Store && Store->CanWrite())
      {
!         Store->Compact();
      }
```

`Deinitialize` runs when the game closes, and `Compact` is the tidy-up: it writes the whole save into the main file and empties the journal. That is right for the game. The trouble was in the tests, which always closed their pretend game properly before opening the next one. Every save they read back had been freshly tidied, so they never needed the journal.

## What fixed it

```diff
@@ SaveHardCasesTest.cpp @@
+ SimTests::FRoom Crashed;
  …
+ SimTests::FRoom::LookAfter(*Crashed.Pot, 50);
+ const FPlantLook Left = Crashed.Pot->GetLook();
  …
+ SimTests::FRoom NextLaunch;
  …
+ TestTrue(TEXT("The plant comes back from the journal alone"), SamePlant(NextLaunch.Pot->GetLook(), Left));
```

A `FRoom` is the tests' little pretend game, with a pot and a tray in it. The new test looks after the plant in `Crashed` for 50 in-game hours and notes how it looks. Then it leaves that room open and opens `NextLaunch` on the same save, the way a game starts after a crash or a power cut. The plant can only come back from the journal.
