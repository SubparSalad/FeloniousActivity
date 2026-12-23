The seed packet holds three, and when they were gone nothing said so: the closet, the goal strip and the end of the day stayed quiet while the run went on to eviction. Now all three say there are no seeds left. The goal strip still puts other jobs first, and also a rent that is nearly due and not yet covered.

Found: 2026-12-23
Fixed: 2026-12-23
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/246
Commit: eed34db33e75, 443eaf20c378
Title: When the seeds ran out, nothing said so
Page: browser-runs

## What was broken

```diff
@@ closet.js @@
- … name: 'Seed packet', … view.pot.seeds < 1 ? reasonText('NoSeeds') : '', …
@@ morning.js @@
- if (!pot.planted) return 'Nothing planted';
@@ goals.js @@
! return goal('rent', days <= 0 ? 'Rent is due today' : …);
```

The packet on the closet shelf knew why it couldn't be picked up, but a reason like this one only appeared when you tapped. The card at the end of the day asked whether anything was planted and never how many seeds were left. The goal strip, the line that says what to do next, had nothing for an empty packet, so when nothing else came first it went on telling you about the rent.

## What fixed it

```diff
@@ closet.js @@
+ … showReason: !view.pot.planted && view.pot.seeds < 1, …
@@ morning.js @@
+ if (!pot.planted) return seeds === 0 ? 'No seeds left' : 'Nothing planted';
@@ goals.js @@
+ const rentPressing = view.rent.daysUntil <= 1 && view.jar.cents < view.rent.cents;
+ if (!pot.planted && pot.seeds === 0 && !rentPressing) return goal('noseeds', 'No seeds left to plant');
```

`showReason` puts the words on the shelf without waiting for a tap, here when the pot is empty and so is the packet. `!` means "not", `&&` means "and", `===` asks whether two things are exactly the same, and `? :` picks the first phrase on a yes and the second on a no. `return` hands back an answer and stops there, so with an empty pot and no seeds the strip doesn't reach the rent line. The `rentPressing` test, added by a second commit, lets the rent line through when rent is due within a day and the jar is short.
