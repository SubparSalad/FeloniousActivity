Once the jar holds the rent, the goal strip says "Rent is covered. The rest is yours". It used to go on saying "Make rent by Sunday" right above the words "rent covered".

Found: 2026-12-23
Fixed: 2026-12-23
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/280
Commit: e12a43b34ca2
Title: "Make rent" with the rent already made
Page: browser-runs

## What was broken

```diff
@@ goals.js @@
! return goal('rent', days <= 0 ? 'Rent is due today' : days === 1 ? 'Rent is due tomorrow' : `Make rent by ${weekday}`);
```

This is the strip's last line, for when there is nothing else to do. It looks at how many days are left (`days`) and picks one of three sentences. `a ? b : c` means "b if a is true, otherwise c". All three ask for money, and none of them looks at how much is in the jar. The bar below does, so the two disagreed.

## What fixed it

```diff
@@ goals.js @@
+ if (rentProgress(ui).made) return goal('rent', 'Rent is covered. The rest is yours');
```

`rentProgress` is what draws the bar, and its `made` says whether the jar covers the rent. The line above now asks it first, so the words and the bar come from the same answer and can't disagree.
