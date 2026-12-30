# Dark nights: choices made without you

**1. Switch the rule on in the PC room now, or wait for the timer job.**
Picked: now. The room's second strain (Maui Wowie) flowers by light, and nothing happened however you lit it.
The catch: the room doesn't show the warning or the male flowers yet, and you can't pick them off until the timer
and dark nights job builds that. Until then `fa.Nights` in the console shows where the plant stands.
Other option: leave it off until that job. To undo: set `BrokenNightsToMaleFlowers` to 0 on the `VersionOne` row
of `Data/Growing/DT_PlantRules.csv`, then run `Tools/build-studio-level.py` in Unreal so the room reads it.

**2. What open male flowers cost in the room.**
Picked: 35% slower bud growth from then on (`OpenMaleFlowersBudGrowth` 0.65), the same share seeds take where
plants have genes. Weight only: no strength lost and no seeds to plant, because the room's plants have no genes.
Other option: wire genes into the room first, which is a much bigger job.

**3. How many broken nights.**
Picked: the grower's cut's numbers. One warns, two in a row grow male flowers, two good nights forgive one.
Other option: three, as real growing books suggest, which a plant that flowers for about three game nights can
barely fit.
