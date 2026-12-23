If a save from a newer version of the game was damaged, an older game could carry on from the backup and write over the newer files. On a nearly full disk, the spare copy of a damaged change list could also take the room the save itself needed. Now the older game leaves every file alone and asks you to update, and the copy is made only after the save is written.

Found: 2026-12-22
Fixed: 2026-12-22
Where: saves
Link: https://github.com/SubparSalad/FeloniousActivity/pull/162
Commit: 14b606f3cf39
Title: An older game could write over a newer game's damaged save
Page: saves-damaged

## What was broken

```diff
@@ SaveStore.cpp @@
- // A journal is always written by the same version as its snapshot, which was
- // readable, so a journal that claims to be newer is damaged too.
- if (ReadHeader(Cursor, KindJournal) != EDecode::Ok)
```

The journal is the list of changes since the last full save. This code believed it always came from the same game version as the save loaded before it. But for a while after an update, the newer game's backup is still the older game's last save, and with the main file damaged, the backup is what gets loaded. So a newer journal was taken for a damaged one, and the older game tidied up over the newer files.

```diff
@@ SaveStore.cpp @@
- if (bKeepJournalCopy && Storage.Write(DamagedJournalName(), Journal))
  …
  Report.bCanWrite = Compact();
```

The second mistake was the order of the work. A copy of a damaged journal was written before `Compact` wrote the new save, so on a nearly full disk the copy could use up the room the save needed.

## What fixed it

```diff
@@ SaveStore.cpp @@
+ if (JournalHeader == EDecode::Newer && Report.SnapshotFile == BackupName())
+ {
+     RefuseNewer();
+     return Report;
+ }
```

`==` asks whether two things are the same, and `&&` means "and". When the save about to be loaded is the backup and the journal says a newer game wrote it, the game now stops here. `RefuseNewer` prepares a message asking you to update, and `return` leaves before anything is written.

```diff
@@ SaveStore.cpp @@
  Report.bCanWrite = Compact();
  if (!Report.bCanWrite)
  …
+ else if (bKeepJournalCopy)
+ {
+     // Only now: the save comes first, and emptying the journal has made the room its copy takes.
+     if (Storage.Write(DamagedJournalName(), Journal))
```

The copy now comes after the save has been written, and only if that worked. If there is no room for the whole copy, whatever part did fit is deleted.
