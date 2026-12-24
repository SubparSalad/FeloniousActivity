With a friend in the room, the cuts of a trim you stopped half way are kept on your own device. If your friend harvests that plant and a new one grows, your next trim may start with the old plant's cuts already made. It was read from the code, and a test then showed
it. Now the trim screen notes which plant the cuts came from, and a new plant starts with none.

Found: 2026-12-23
Fixed: 2026-12-24
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/414
Commit: 3995c5e5b6fe, 0b54c0a0a532
Title: A new plant could start half trimmed
Page: browser-runs

## What was broken

```diff
@@ trim.js @@
  const saved = store.read(TRIM_DRAFT);
- if (!results.length && Array.isArray(saved)) results = saved.slice(0, total);
```

The cuts of a trim you stopped half way are kept, so they are still there when you come back. The code that brought
them back never asked which plant they were cut from. They were thrown away when your own window sowed a seed or
finished a trim. With friends, somebody else's window can do both, and yours was never told.

## What fixed it

```diff
@@ trim.js @@
+ const plantIn = (view, run) => ({
+   run,
+   harvests: view.trays.filter((t) => t.key.startsWith('Tray')).length,
+   seeds: view.packets ? view.packets.kinds.reduce((sum, kind) => sum + kind.left, 0) : view.pot.seeds,
+ });
+ const newPlant = (was, now) => was.run !== now.run || was.harvests !== now.harvests || now.seeds < was.seeds;
  …
+ const now = plantIn(ui.view, ui.core.truth().seed);
+ if (plant && newPlant(plant, now)) forget();
```

The game gives a plant no number, so `plantIn` notes three things. Every harvest adds a tray. Sowing uses up a
seed, which covers a plant that died and was cleared. The run's own number (the seed its dice start from) covers a
run somebody else started. The trim screen keeps the three beside the cuts, and when it opens it compares them with
what they are now. `||` means "or": if any one says this is
a new plant, `forget` throws the old cuts away. One case still slips through: a plant that dies and is sown again
after more seeds have arrived in between.
