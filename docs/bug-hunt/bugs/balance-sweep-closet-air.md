The balance sweep, which shows what changing a number does to the first week, and the session replay, which plays a tester's sitting again, stopped building once the closet's air, mold and pests were saved with the game. Now both build again.

Found: 2026-12-22
Fixed: 2026-12-22
Where: tools
Link: https://github.com/SubparSalad/FeloniousActivity/pull/130
Commit: 6020d5a72843
Title: Saving the closet's air stopped two scripts from building
Page: balance-tools

## What was broken

```diff
@@ balance-sweep.sh @@
- for Model in Growing/PlantModel Crafting/CraftModel … \
-   … Saving/ProductSaveSections Saving/RegularsSave …
```

Before either script can play anything, it builds a program from the game's C++ files, following a list that is written by hand. A `\` at the end of a line means the command carries on below. The closet's air, mold and pests live in new files, and those weren't on the list. Save code that was on the list calls into the new file that saves the closet, so the last step of the build, which joins the pieces together, found calls with nothing to answer them and stopped.

## What fixed it

```diff
@@ balance-sweep.sh @@
+ for Model in Growing/PlantModel Growing/GrowRoom Growing/GrowProblems … \
+   … Saving/ProductSaveSections Saving/GrowRoomSaveSections …
```

The three new files are on the list now, two that run the closet and one that saves it, which needs the other two. The list in `replay-session.sh` got the same three.
