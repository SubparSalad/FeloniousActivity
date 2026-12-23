The drying rules, before they reached the main copy of the game, switched on cutting buds wet in the grower's cut. The browser game plays that preset and has no line to dry them on, so every harvest would have come off wet: heavier on the scale and much rougher to smoke, with no way to fix it. A test on main caught it before the merge, and the switch now stays off until the page can dry buds.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Commit: a1e56508fdc7
Title: A harvest would have come off wet with nowhere to dry it
Page: growing

## What was broken

```diff
@@ DT_PlantRules.csv @@
- the GrowersCut row: WetMoisture 0.75, DryMoisture 0.12
```

`WetMoisture` is how much water buds hold when they're cut, and `DryMoisture` is how much they hold once dry. With 0.75 and 0.12, a harvest comes off wet and has to hang. The browser game plays this row but has no line yet, so its buds would have stayed wet for good.

## What fixed it

```diff
@@ DT_PlantRules.csv @@
+ the GrowersCut row: WetMoisture 0.12, DryMoisture 0.12
```

With the two numbers the same, buds come off the plant already dry, as they did before. The change that puts the drying line on the page sets `WetMoisture` to 0.75. A table number like this works as a switch: the rule is built, and nobody meets it until there's a way to play it.
