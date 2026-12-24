In the Sandbox you could take a pot away while a plant was in it. It stayed on screen, but after saving and coming back it was gone, and the next save wrote an empty pot over it. A pot with soil or a plant in it now stays.

Found: 2026-12-24
Fixed: 2026-12-24
Where: saves
Link: https://github.com/SubparSalad/FeloniousActivity/pull/464
Commit: 5f47eecdd506
Title: Taking a pot away lost its plant at the next reload
Page: saves-lost

## What was broken

```diff
@@ Closet.cpp @@
  StopPouring();
  LetGoOfLamp();
! R.Gear[Row] = Words[2][0] - '0';
```

This line sets how many extra pots are owned, and nothing asked whether the pot being given up was empty. The game kept the plant on screen, but loading a save only opens as many pots as are owned.

## What fixed it

```diff
@@ Closet.cpp @@
+ if (R.Pots[Index].bPlanted || R.Pots[Index].bSoil)
+ {
+   Refuse("PotInUse"); // a pot with something in it isn't taken away
+   return;
+ }
```

Before the number changes, the game now looks at every pot that would go. If one has soil or a plant, it says no and stops there.
