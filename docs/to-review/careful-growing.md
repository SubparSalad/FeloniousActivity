# To review: careful growing

Job C1 of the build queue asked to make careful growing pay better. It already does, so no number was changed. Measured on 30 December 2026, 100 runs for each player, in the typical run:

| Player | Money from sales, two weeks | Cash at the end |
| --- | --- | --- |
| Careful | $614 | $354 |
| Cuts corners (careful with the plant, dries by the lamp, no jars) | $374 | $113 |
| Careless | $222 | $122 |

Version one's one week agrees: the careful player ends with $171 and the careless one with $69. The finding that care didn't pay was older than the rule that makes the price follow the bud.

| Choice | Picked | Why | The other option |
| --- | --- | --- | --- |
| What to do with a job that was already done | Change no number; add a test that guards it | Retuning a working balance could only undo measured targets | Raise the pay for good bud further |
| The later full demo's numbers (`FullDemo`), where the price doesn't follow the score | Leave them until versions 2 to 6 are built | Nobody can play that row yet, and switching it on moves its whole money balance | Switch `bPriceFollowsScore` on there now and retune it |

**For job 15, "The bud tells its story":** the price only follows the bud on the `GrowersCut` rows. The closet plant loads the `VersionOne` plant rules today (`Tools/build-studio-level.py`), so that job has to switch the room to the `GrowersCut` rows of both `DT_PlantRules` and `DT_GameRules`.
