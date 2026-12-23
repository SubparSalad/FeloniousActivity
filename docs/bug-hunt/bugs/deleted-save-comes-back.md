Starting a new run after an eviction could bring the old run straight back. Between pressing Start over and the room opening again, the old room went on saving its money every in-game minute and its plant every in-game hour, so the new run began with the evicted run's money and orders and was evicted again. Now a deleted run can't save any more, however long its room stays open, and it can't write over the new run either. The fix is tested outside Unreal and hasn't been tried in Unreal yet.

Found: 2026-12-23
Fixed: 2026-12-23
Where: saves
Link: https://github.com/SubparSalad/FeloniousActivity/pull/224
Commit: b4d6551d4502, 87b7939873f1
Title: A new run after an eviction could bring the old run back
Page: saves-lost

## What was broken

```diff
@@ SaveGameSubsystem.cpp @@
! const bool bDeleted = Store->DeleteSave();
  …
! if (!MayUseSave() || !Store || !Store->CanWrite())
```

The first line is in `DeleteSave`. It deletes the files and starts an empty save, ready to be written to. The second is the gate that saves pass through later, in `Commit`. It asked whether this game may use the save, whether there is one and whether it can be written (`!` means "not" and `||` means "or"), and never who was asking. The old room keeps running until the next one opens, so its money and plant went straight into the new save.

## What fixed it

```diff
@@ SaveGameSubsystem.cpp @@
+ ++RunNumber;
  …
+ if (!IsThisRun(FromRun))
+ {
+   return false;
+ }
@@ EconomyComponent.cpp @@
+ SaveRun = Save->GetRunNumber(); …
  …
+ Save->WriteSection(SaveSim::Section::Money, …, SaveRun);
```

`DeleteSave` now raises a run number every time (`++` adds one). The money side, the pot and the tray note the number when they start and hand it back with every save. A save with an old number gets `return false`, which leaves before anything is written. A first try in the same pull request noted which level was open instead, but Unreal can carry some things from one level into the next, and those could still have written the old run back.
