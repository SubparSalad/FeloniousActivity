The balance sweep and the session replay stopped building once some recipes had to be learned. With older data tables, the replay also had no list of recipes to go by, so its simulated players wouldn't know how to bag. Now both build, and older tables without a list are played with today's.

Found: 2026-12-22
Fixed: 2026-12-22
Where: tools
Link: https://github.com/SubparSalad/FeloniousActivity/pull/132
Commit: 31f23d08e42a
Title: Learned recipes stopped the sweep and the replay from building
Page: balance-tools

## What was broken

```diff
@@ replay-session.sh @@
- for Model in … Crafting/CraftModel Economy/EconomyModel … \
```

Both scripts build a program from a list of C++ files that is written by hand, and both programs include the code that plays a whole week. That code now asked whether the player knows how to bag. The code that answers is in a new file, `RecipeLearning.cpp`, which wasn't on either list, so neither script could build.

```diff
@@ replay-session.sh @@
  if ! git -C "$REPO_ROOT" archive "$TABLES" Data | …
    echo "Can't read the data tables of commit $TABLES" >&2
    exit 2
  fi
! page_parts "$DATA_ROOT"
```

With `--tables`, the replay plays a sitting with the data tables of an older commit, which this code copies into a scratch folder. Tables from before recipes had to be learned have no list of recipes, and nothing put one there. A tester's own log would still replay, but the simulated players shown beside it couldn't bag a thing.

## What fixed it

```diff
@@ replay-session.sh @@
+ for Model in … Crafting/CraftModel Crafting/RecipeLearning … \

+ LEARNING="Data/Crafting/DT_RecipeLearning.csv"
+ if [[ -d "$DATA_ROOT/Data/Crafting" && ! -e "$DATA_ROOT/$LEARNING" ]]; then
+   cp "$REPO_ROOT/$LEARNING" "$DATA_ROOT/$LEARNING"
+ fi
```

The new file is on the list in both scripts. And when the old tables have a `Crafting` folder but no list of recipes, `cp` copies today's list in, where trimming and bagging are known from the start. `-d` asks whether a folder is there, `! -e` whether a file is missing, and `&&` means both have to be true.
