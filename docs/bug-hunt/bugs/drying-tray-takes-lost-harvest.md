A drying tray whose saved buds couldn't be loaded, or that had no rules table while it was set to save, still took a harvest, which was then lost. Now it refuses, the plant stays in its pot, and a red message says what to set.

Found: 2026-12-23
Fixed: 2026-12-23
Where: saves
Link: https://github.com/SubparSalad/FeloniousActivity/pull/209
Commit: 06a99bd840fc
Title: A tray with a save problem took a harvest and lost it
Page: saves-lost

## What was broken

```diff
@@ ProductBatchComponent.cpp @@
! if (!HasServerAuthority() || bHasBatch)
  …
! if (!bSaveAndLoad || bKeepSaveUntouched || !HasServerAuthority())
```

The first line is the tray deciding whether to take a harvest, and all it asked about itself was whether it was already full (`||` means "or"). The second is the tray deciding whether to save. `bKeepSaveUntouched` is a note it makes when it can't load the buds in its save, so that they are never written over. So the tray took the new buds, the pot was saved as empty, and the new buds were never saved anywhere.

A tray without its `Rules Table` set did save them, but then it couldn't load them back.

## What fixed it

```diff
@@ ProductBatchComponent.cpp @@
+ if (bKeepSaveUntouched)
+ {
+   ReportProblem(TEXT("the buds saved here couldn't be loaded, …"));
+   return false;
+ }
  …
+ if (bSaveAndLoad && (RulesTable == nullptr || …))
```

Both checks are now made before the tray takes anything (`nullptr` means no table is set). `return false` tells the pot no, and the pot only empties itself after a yes, so the plant stays where it is. `ReportProblem` puts a red message on screen that says what to set.
