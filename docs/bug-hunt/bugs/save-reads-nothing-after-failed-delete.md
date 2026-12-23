When deleting the save for a new run couldn't quite finish, as on a full disk, the game would have gone on saving the new run but read nothing back until it was closed and opened again. If the room had loaded again before then, everything would have started from scratch, on top of what the new run had saved. Now what is saved after such a delete is found again.

Found: 2026-12-23
Fixed: 2026-12-23
Where: saves
Link: https://github.com/SubparSalad/FeloniousActivity/pull/230
Commit: baae4f4c167a
Title: After a delete went wrong, the new run couldn't be read back
Page: saves-lost

## What was broken

```diff
@@ SaveGameSubsystem.cpp @@
      LoadReport = SaveSim::FLoadReport();
-     if (bDeleted)
-     {
-         LoadReport.bLoaded = true;
-         LoadReport.bCanWrite = true;
-     }
```

This is the end of **Delete Save**, which clears the way for a new run. The first line throws away the old notes about the save, so `bLoaded`, which means "what is in the save may be read", goes back to no. `if` runs the lines between `{` and `}` only when its test is true, so it was set to yes again only if the delete finished completely. When the old files were gone but the fresh one couldn't be written, the game could still save but no longer read.

## What fixed it

```diff
@@ SaveGameSubsystem.cpp @@
+     LoadReport.bLoaded = Store->CanWrite();
+     LoadReport.bCanWrite = Store->CanWrite();
```

`Store` is the part that handles the save files, and `CanWrite` asks it whether it can still save. That answer now decides, instead of whether the delete finished. If new changes can be written, they can be read back too.
