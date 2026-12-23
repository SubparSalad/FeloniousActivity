The long game script stopped building after two lines of work were joined, so it couldn't write its report. The code for skills now ran the closet ahead, and the script wasn't building the files the closet runs on. Now it builds them.

Found: 2026-12-22
Fixed: 2026-12-22
Where: tools
Link: https://github.com/SubparSalad/FeloniousActivity/pull/130
Commit: 4ce81a0b14dd
Title: The long game stopped building when two branches were joined
Page: balance-tools

## What was broken

```diff
@@ long-game.sh @@
- for Model in … Growing/StrainGenetics Crafting/CraftModel … \
```

The long game first builds a program from a list of C++ files that is written by hand. The script and the closet were made in separate lines of work. Once they were joined, the skill code on the list looked ahead in the closet to spot trouble, using files that weren't listed. The build found calls with nothing to answer them, and stopped.

## What fixed it

```diff
@@ long-game.sh @@
+ for Model in … Growing/GrowRoom Growing/GrowProblems … \
```

`GrowRoom` and `GrowProblems`, the closet's air and its troubles, are on the list now. A list kept by hand is worth a look whenever two lines of work are joined, since both can be fine apart and still not fit together.
