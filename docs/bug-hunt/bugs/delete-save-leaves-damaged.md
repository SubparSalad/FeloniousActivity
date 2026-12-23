If another program had one of the save's files open while you deleted the save for a new run, the game deleted the others anyway, and the next start could call the save damaged and refuse to save. Now it stops at the first file it can't delete, what is left still loads as the old run or a slightly older copy of it, and you can delete it once the other program lets go.

Found: 2026-12-22
Fixed: 2026-12-22
Where: saves
Link: https://github.com/SubparSalad/FeloniousActivity/pull/87
Commit: 6093ed6257c4
Title: Deleting the save could leave a damaged one behind
Page: saves-lost

## What was broken

```diff
@@ SaveStore.cpp @@
  for (const std::string& Name : { JournalName(), …, SnapshotName() })
  {
-   bAllGone = Storage.Remove(Name) && bAllGone;
  }
```

A save is a few files: a snapshot of the whole run, a journal of the changes made since, and the snapshot from before as a backup. This `for` loop deletes them one after another, and `bAllGone` keeps track of whether every delete has worked so far. `Storage.Remove` deletes one file and answers yes or no. It stood first on its line, so it ran for every file, even after one had failed. If another program held the journal, everything else went, and a journal with no snapshot looks like a damaged save.

## What fixed it

```diff
@@ SaveStore.cpp @@
+ bAllGone = bAllGone && Storage.Remove(Name);
```

`&&` means "and". C++ reads it from the left and stops as soon as one side is no, because the answer can't be yes any more. With `bAllGone` first, nothing else is deleted after the first failure. The journal is first in the list and the snapshot last, so what is left can always be loaded. An automated test pretends each file in turn is held, and checks that.
