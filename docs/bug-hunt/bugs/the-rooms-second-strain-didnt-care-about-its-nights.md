In the PC room, a plant that flowers by light could have its lamp switched on in the dark every night and nothing
happened: no male flowers, no lost weight. The room's pot plays by the `VersionOne` row of the plant rules, where
the broken nights rule was switched off.

Found: 2026-12-30
Fixed: 2026-12-30
Where: game rules
Commit: 36303e8e3482
Title: Broken nights did nothing to the plant in the PC room
Page: growing

## What was broken

```diff
@@ DT_PlantRules.csv @@
! BrokenNightsToMaleFlowers = 0
! UnstableStrainNightShare = 0
! MaleFlowersOpenGameDays = 0
```

These are three columns of the `VersionOne` row. The table holds the plant's numbers, one row for each way of playing. `0` broken nights switches the whole rule
off. That was right while the room only grew an autoflower, which flowers by age and never minds its nights.
It stopped being right once the room was to grow a strain that flowers by light.

## What fixed it

```diff
@@ DT_PlantRules.csv @@
+ BrokenNightsToMaleFlowers = 2
+ UnstableStrainNightShare = 1
+ MaleFlowersOpenGameDays = 0.5
```

One broken night now only warns, and a second close behind grows male flowers that open half a game day later.

```diff
@@ PlantModel.cpp @@
+ const bool bSeededItself = HasOpenMaleFlowers(Plant) && BrokenNightGain(Strain, Rules) > 0.f;
+ return Clamp01(Strain.BudGrowthShare) * (bSeededItself ? Clamp01(Rules.OpenMaleFlowersBudGrowth) : 1.f);
```

Switching the rule on wasn't enough. What open male flowers cost was worked out only for plants with genes, and
the room's plants have none, so leaving the flowers cost the same as picking them. These lines ask whether the
plant's own male flowers are open, and if so let its buds fill more slowly. `? :` picks the first value when the
question before it is true and the second when it isn't.

The room reads its own copy of this table, which Unreal makes from the file when `Tools/build-studio-level.py` runs.
So the room plays the new numbers from the next time that script runs, not before.
