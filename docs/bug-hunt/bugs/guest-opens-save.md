A guest's game could open the save the way the host's does. In the editor's two-player test, where both windows share one save folder, that meant the guest's window could write over the host's run or delete it, and two copies of the game on one computer could write over each other the same way. Now a guest's game never opens the save, and when two copies open it, only the one that opened it last keeps saving.

Found: 2026-12-21
Fixed: 2026-12-21
Where: saves
Link: https://github.com/SubparSalad/FeloniousActivity/pull/40
Commit: 1eb2d596e5bf
Title: A second window or copy of the game could write over the save
Page: saves-lost

## What was broken

```diff
@@ SaveGameSubsystem.cpp @@
- if (bLoadAttempted)
  …
- if (!Store)
```

The first line guards the opening of the save, which happens the first time anything asks for it. The second is in `DeleteSave`, which went ahead whenever a save was open (`!` means "not"). This part of the game runs on every player's computer, the guest's too, and neither line asked which kind it was on.

```diff
@@ SaveStore.cpp @@
- if (!bCanWrite)
```

And before tidying up the save files, the game only asked whether it may write at all. It had no way to notice that another copy had opened the same files since.

## What fixed it

```diff
@@ SaveGameSubsystem.cpp @@
+ return World != nullptr && World->GetNetMode() != NM_Client;
  …
+ if (bLoadAttempted || !IsServerCopy())
  …
+ if (!IsServerCopy() || !Store)
```

`GetNetMode` says what part this copy of the game plays, and `NM_Client` means a guest. The new `IsServerCopy` is yes only when a level is running and this copy is not a guest (`&&` means "and", `!=` means "is not" and `nullptr` means nothing). The ways into the save now ask it first (`||` means "or"), so for a guest the save is never opened.

```diff
@@ SaveStore.cpp @@
+ if (!bCanWrite || !StillOwnsSave())
```

Each copy now writes a number of its own into a small file beside the save when it opens it. `StillOwnsSave` reads that file back before writing. If another copy's number is there, this copy stops saving and says so.
