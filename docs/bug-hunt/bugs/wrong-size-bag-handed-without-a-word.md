A quarter could be handed to somebody who ordered an eighth, for the eighth's price, and nothing at the door said so. Now the Hand over prompt says which size they want whenever the bag in your hand is marked with another.

Found: 2026-12-23
Fixed: 2026-12-23
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/246
Commit: eed34db33e75
Title: A bag of the wrong size was handed over without a word
Page: browser-runs

## What was broken

```diff
@@ door.js @@
- list.push({ id: 'gap', … verb: 'Hand over', reason: page.heldBag ? '' : 'Bring a bag', … });
```

This line puts the gap in the door on the screen, the thing you tap to hand over the bag you hold. `page.heldBag` is the number of that bag, and the only question asked about it was whether there is one. The line never looked at the bag's size, and the game's rules only turn away a bag that is too light. So a quarter could go out for an order of an eighth without a word.

## What fixed it

```diff
@@ door.js @@
+ const held = view.bags.find((b) => b.number === page.heldBag);
+ const asked = held && held.size !== door.caller.package
+   ? `They …` : '';
+ list.push({ id: 'gap', warning: asked, …
```

`find` goes through your bags for the one with that number, and `!==` means "is not the same as". When the size written on the bag isn't the one the caller ordered, `asked` holds a short message naming the size they want, and `warning` shows it at the gap. It warns without stopping you. It reads the size marked on the bag and never the true weight, which you couldn't know.
