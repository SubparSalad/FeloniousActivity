The next time the game started, the title screen would have offered Continue with nothing to continue: after a first launch that was closed at the title, or after deleting the save without beginning a new run. The game took the save's files for a run, and those are written at every start. Now Continue is only offered when the save holds a run. The title screen isn't built yet, so nobody saw this happen.

Found: 2026-12-23
Fixed: 2026-12-23
Where: saves
Link: https://github.com/SubparSalad/FeloniousActivity/pull/224
Commit: 87b7939873f1, b39104cbfed3
Title: Continue would have been offered with nothing to continue
Page: saves-lost

## What was broken

```diff
@@ SaveGameSubsystem.cpp @@
  Store->Put(SaveSim::Section::RunInfo, "", SaveSim::WriteRunInfo(Info));
  …
- return MayUseSave() && LoadReport.bLoaded && LoadReport.bFoundSave;
```

Every time the game opens its save, the first line writes a note there saying which version of the game opened it. The second line is how `HasLoadedSave` answered the question that Continue goes by. `bFoundSave` means "there were save files", and after any start there are. So a run that nobody had started counted as one.

## What fixed it

```diff
@@ SaveSections.cpp @@
+ for (const auto& Saved : Sections)
+ {
+   if (Saved.first.Type != Section::RunInfo)
+   {
+     return true;
+   }
+ }
+ return false;
```

```diff
@@ SaveGameSubsystem.cpp @@
+ return MayUseSave() && … && SaveSim::HoldsRun(Store->All());
```

The first block is inside `HoldsRun`, which is new. A `for` loop goes through the parts of the save one at a time. `!=` means "is not", so as soon as it meets a part other than `RunInfo`, where that note lives, it answers `true`: there is a run here. If there is no such part the answer is no. Continue now needs a yes from `HoldsRun` (`&&` means "and"), where it used to ask whether there were files.
