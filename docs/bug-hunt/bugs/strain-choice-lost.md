Before the story for versions 4 and 5 was merged, an earlier fix moved the choice of strain ahead of the first seed, so the first rent could hang on a pick made before you had grown anything. Some lines also promised a number of days, in a demo where plants live many times faster than real ones. Now the first plant is always the starter strain, the three strains are offered the morning after the first harvest, and those lines no longer promise a number of days.

Found: 2026-12-22
Fixed: 2026-12-22
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/123
Commit: e1f780f7f383
Title: A fix moved the strain pick and made the first rent depend on it
Page: growing

## What was broken

```diff
@@ DT_StoryScenes.csv @@
- Plumber_Strains_01,…"three packets on the shelf. pick one. …,Room.Closet.Opened,,…
- Tut_Dry_01,…,"hang it upside down, like a bat. it needs a few days",…
```

The first row came from the earlier fix: it offered three strains as soon as the closet opened, so even the first seed was a choice, and the first rent could hang on it. The second row promises a few days of drying. In the game each hour moves a hanging harvest on by many hours (`BiologySpeed`), so drying is over much sooner than that.

## What fixed it

```diff
@@ DT_StoryScenes.csv @@
+ Plumber_Strains_01,…"next one's your pick. …,Time.Morning,Story.Tutorial.Harvested,…
+ Tut_Dry_01,…,"hang it upside down, like a bat. it takes as long as it takes",…
```

The offer is back on the morning after the first harvest, so everybody's first plant is the starter strain. Whether the second seed ripens before the demo ends hangs on `BiologySpeed`, how fast plants grow, which is 18 in the demo today, up from 10. The lines about drying, curing, topping and mites no longer name a number of days, so they stay true however `BiologySpeed` is tuned.
