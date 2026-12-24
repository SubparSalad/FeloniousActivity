The speed test that saves the game and opens it again counted a whole town of customers as read back even when the save had no part for them at all. So if the game had stopped saving its customers, the test would still have passed. Now it also looks for that part of the save, and fails when it isn't there.

Found: 2026-12-23
Fixed: 2026-12-24
Where: tools
Link: https://github.com/SubparSalad/FeloniousActivity/pull/363
Commit: c8bf43b35022
Title: A speed test passed with the customers missing from the save
Page: checks-and-scripts

## What was broken

```diff
@@ SimSpeed.cpp @@
  … Opened.Find(Section::Regulars, ""), Seller.Setup, Loaded, Notes, Problem);
! return bAll && bRead ? Back + static_cast<int>(Loaded.Regulars.size()) : 0;
```

This reads the town back from the save and then says how much came back: `return` hands that number to the test, and 0 means something was lost. `Loaded.Regulars` is the list of customers, and `.size()` is how many are on it. The list starts out already holding every customer in the game's tables, and a save with no customers in it leaves them as they are. So the count was a whole town either way.

## What fixed it

```diff
@@ SimSpeed.cpp @@
+ // The customers read back are a whole town even with no section for them, so look for it.
+ bAll = bAll && Opened.Find(Section::Regulars, "") != nullptr;
  return bAll && bRead ? Back + static_cast<int>(Loaded.Regulars.size()) : 0;
```

`Find` looks for one part of the save and gives back `nullptr`, which means "nothing here", when there is none. `bAll` is the test's note that everything so far came back, and `&&` means "and". Now a save with the customers missing turns `bAll` off, and the count is 0.
