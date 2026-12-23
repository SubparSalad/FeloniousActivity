Starting a new run after an eviction could bring the old run straight back. Between the button and the room opening again, the old room went on saving its money every minute and its plant every hour, so the new run began with the evicted run's money and orders and was evicted again. Now a deleted run can't save any more, however long its room stays open, and it can't write over the new run either. The fix is tested outside Unreal and hasn't been tried in Unreal yet.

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

The first line is in `DeleteSave`. It deletes the files and starts an empty save, ready to be written to. The second is the gate that saves pass through later, in `Commit`. It asked whether there is a save and whether it can be written (`!` means "not" and `||` means "or"), and never who was asking. The old room keeps running until the next one opens, so its money and plant went straight into the new save.

## What fixed it

```diff
@@ SaveGameSubsystem.cpp @@
+ EndedInWorld = GameInstance ? GameInstance->GetWorld() : nullptr;
  …
+ if (RunHasEnded())
  …
+   return false;
```

`DeleteSave` now notes which room was open when you deleted it, as a `World`, Unreal's word for a level that is running. `RunHasEnded` says yes while that same room is still the open one, and `return false` leaves before anything is written. A level opened afterwards is a new `World`, so it saves as usual.

Unreal can carry some things from one level into the next, so a second change in the same pull request tied this to a run number instead of the room. Every delete raises the number, and anything still holding an old one is turned away.
