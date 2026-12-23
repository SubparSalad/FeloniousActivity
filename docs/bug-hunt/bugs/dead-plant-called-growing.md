Tapping the seed packet while a dead plant was in the pot said "Something is growing already", right
beside the words "Clear it out". Now the packet and the pot both say "Clear it out first". A living plant
still gets "Something is growing already".

Found: 2026-12-23
Fixed: 2026-12-23
Commit: a4660fb3b0e9
Title: A dead plant was called growing
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/291
Page: browser-controls

## What was broken

```diff
@@ closet.js @@
- if (page.held === 'seeds') return { ...base, verb: 'Plant a seed', reason: reasonText(view.can.seed), hintKey: 'seed', onTap: () => game.plantSeed() };
```

`reason` is the grey prompt that says why something can't be done. `view.can.seed` is what the game rules
answered, and they have one name, `AlreadyPlanted`, for any pot with a plant in it, dead or alive. The page
turned that name straight into "Something is growing already". The packet on the shelf did the same.

## What fixed it

```diff
@@ closet.js @@
+ const takenText = (pot) => reasonText(pot.stage === 'Dead' ? 'DeadPlant' : 'AlreadyPlanted');
+ if (page.held === 'seeds') return { ...base, verb: 'Plant a seed', reason: view.can.seed === 'AlreadyPlanted' ? takenText(pot) : reasonText(view.can.seed), hintKey: 'seed', onTap: () => game.plantSeed() };
```

`takenText` is a small function, a named piece of code that hands back an answer. It looks at the plant's
`stage` and picks the words to match: "Clear it out first" for a dead one. The `?` asks a yes or no question:
the part after it is used for yes, the part after the `:` for no. The shelf and the pot both use `takenText`,
so they can't disagree.
