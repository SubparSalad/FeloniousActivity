The save only worked out once, when the game started, whether there was a run to continue. A run you started after that and left for the title screen would have had no Continue button, and New run would have deleted it without asking. The title screen isn't built yet, so nobody lost a run. Now the save answers for what it holds at that moment.

Found: 2026-12-23
Fixed: 2026-12-23
Where: saves
Link: https://github.com/SubparSalad/FeloniousActivity/pull/230
Commit: baae4f4c167a
Title: A run started after the game opened got no Continue button
Page: saves-lost

## What was broken

```diff
@@ SaveGameSubsystem.cpp @@
  bool USaveGameSubsystem::HasLoadedSave()
  {
      EnsureLoaded();
-     return MayUseSave() && LoadReport.bLoaded && LoadReport.bFoundSave;
  }
```

`HasLoadedSave` answers the title screen's question: is there a run to continue? `LoadReport` is a note written when the game first opens the save, and `bFoundSave` in it means a save was there at that moment. `&&` means "and", so a no there made the whole answer no. Playing and saving never changed that note.

## What fixed it

```diff
@@ SaveGameSubsystem.cpp @@
+     return MayUseSave() && Store && LoadReport.bLoaded && SaveSim::HoldsRun(Store->All());
@@ SaveSections.cpp @@
+ bool HoldsRun(const FSections& Sections)
+ {
+     for (const auto& Each : Sections)
+     {
+         if (Each.first.Type != Section::RunInfo)
+         {
+             return true;
+         }
+     }
+     return false;
+ }
```

The save is made of sections, such as one for the clock and one for each pot. `Store` is the part of the game that handles the save files, and `Store->All()` is every section as it is right now. `HoldsRun` looks at them one at a time (`for` repeats the lines inside it for each one) and says yes at the first one that isn't run info. `!=` means "is not". Run info is a small note about which build opened the save, which the game writes by itself, so on its own it isn't a run.
