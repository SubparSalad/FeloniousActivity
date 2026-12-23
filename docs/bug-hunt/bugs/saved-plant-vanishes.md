A saved plant could have been gone when you opened the game again. If the lamp happened to start before the pot, the pot wrote itself down as empty before it had read its own save. Now the pot writes nothing until it has read its save. This was found before the first build in Unreal.

Found: 2026-12-22
Fixed: 2026-12-22
Where: saves
Link: https://github.com/SubparSalad/FeloniousActivity/pull/143
Commit: 16628dd5512c
Title: A saved plant could vanish when the lamp started before the pot
Page: saves-lost

## What was broken

```diff
@@ PlantGrowthComponent.cpp @@
      bLampOn = bInLampOn;
!     WriteToSave();

-     if (!bSaveAndLoad || bKeepSaveUntouched || !HasServerAuthority())
```

When the level starts, the lamp tells the pot about itself, and the pot then saves (`WriteToSave`). The last line is inside `WriteToSave` and lists the reasons for not saving. `||` means "or" and `!` in front of a name means "not". "I haven't read my save yet" wasn't one of the reasons. Things in a level start in no fixed order, so when the lamp went first, the pot had no plant yet. It wrote that empty pot over the saved one, and then loaded what it had written.

## What fixed it

```diff
@@ PlantGrowthComponent.cpp @@
      LoadRows();
+     bSaveRead = true;

+     if (!bSaveAndLoad || !bSaveRead || bKeepSaveUntouched || !HasServerAuthority())
```

`bSaveRead` is a new yes or no note that starts as no. It turns to yes in `BeginPlay`, the code the pot runs when the level starts, right before it reads its save. Until then `WriteToSave` now leaves at once. The same change also keeps what the lamp said, instead of putting the lamp from the save back over it.
