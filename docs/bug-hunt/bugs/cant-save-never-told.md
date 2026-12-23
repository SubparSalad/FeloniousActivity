If the disk filled up while you played, the game only noted it in its log, so nothing on screen could tell you that your progress had stopped being saved. Its other messages about the save were finished English sentences that couldn't be translated. Now every kind of save trouble has its own line of screen text for the menus to show, and the one for a full disk goes away by itself once saving works again. The menus aren't built yet, so nobody saw this happen.

Found: 2026-12-22
Fixed: 2026-12-22
Where: saves
Link: https://github.com/SubparSalad/FeloniousActivity/pull/172
Commit: b6c3ca421e42, 1587202c28e5
Title: A full disk stopped the saving without telling you
Page: saves-lost

## What was broken

```diff
@@ SaveGameSubsystem.cpp @@
- FString USaveGameSubsystem::GetProblem()
- return MayUseSave() ? FString(… LoadReport.Problem …) : FString();
  …
! UE_LOG(…, TEXT("Save: a change couldn't be written; …"));
```

`GetProblem` is what a menu would ask to find out what is wrong with the save. It handed back `LoadReport.Problem`, an English sentence that was mostly filled in while the save was loading. A write that failed later, on a full disk, never got into it. That failure only reached `UE_LOG`, which writes a line into a log file that a player doesn't read.

## What fixed it

```diff
@@ SaveStore.cpp @@
+ return bNeedsCompact ? ESaveProblem::CantWrite : ESaveProblem::None;
  …
+ case ESaveProblem::CantWrite:
+   return "Save_CantWrite";
```

```diff
@@ DT_ScreenText.csv @@
+ Save_CantWrite,1,Screen,The game can't save. Check that the disk isn't full.,…
```

The game now works out what is wrong at the moment a menu asks. `bNeedsCompact` is yes while the last change still isn't safely on the disk. `? :` is a short "if": yes picks the first answer and no picks the second. A `case` line means "when the answer is this one", and the `return` under it hands back the name of a row in the table of screen text, where the words can be translated. The same pull request also told the pause menu's guide to hide "Your run is saved as you play" while there is trouble.
