Putting a kept copy of your save back by pasting it over the save folder could load neither the copy nor the run you had left. It loaded a third moment: the spare file the newer run had left in the folder. The same happened when only the main file was put back. Now the copy you put back is the run that loads, the game's log says which file it passed over, and that file is kept as `Run.fasave.other` in case it was the run you wanted.

Found: 2026-12-23
Fixed: 2026-12-23
Where: saves
Link: https://github.com/SubparSalad/FeloniousActivity/pull/224
Commit: 6faf600925b4, b39104cbfed3
Title: A save copy pasted back over the folder loaded a third moment
Page: saves-damaged

## What was broken

```diff
@@ SaveStore.cpp @@
  // .next file, so every candidate is read and the newest good one wins.
  …
  const std::string Candidates[] = { SnapshotName(), NextName(), BackupName() };
  …
! if (!bFoundGood || ReadSequence > Sequence)
```

A save is a few files: the main one, a spare that is the main file from one tidy-up earlier, and a journal of the newest changes. The loader read each copy it found and kept the one with the highest change number (`ReadSequence`), meaning the newest. That's right after a crash, but pasting a kept copy over the folder only replaces files with the same names. So when the copy had no spare of its own, or only the main file was put back, the newer run's spare stayed behind, and if its number was higher, it won.

## What fixed it

```diff
@@ SaveStore.cpp @@
+ if (Name == BackupName() && bMainGood)
+ {
+     if (ReadSequence > MainSequence)
+     {
+         …
+         Report.Notes.push_back(Name + " is from a later moment than " + SnapshotName() + …);
+     }
+     continue;
+ }
  …
+ if (bSparePassedOver && Storage.Rename(BackupName(), OtherCopyName()))
```

`bMainGood` notes that the main file was read and was fine. After that the spare is never chosen over it, because a spare that claims to be newer must come from another copy of the run, and `continue` skips the line that would pick it. The spare still counts when the main file is missing or damaged. A later change added the last line, which renames the passed-over file to `Run.fasave.other`, so a wrong guess can't throw anything away.
