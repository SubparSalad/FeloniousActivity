# To review: the loupe in the game

Choices made without you (24 December 2026). Try it: grow a plant until it has buds, then tap the loupe hanging left of the closet.

| Choice | Picked | Why | The other way |
| --- | --- | --- | --- |
| Reading the resin | **Drag the glass** (way A of [the try-out](loupe-and-feeding.md)) | It was the try-out's pick | Hold steady to focus (way B, still in the try-out) |
| When the plant looks ready | Once **the last hair** has turned (`LooksReadyHairShare` 1, `Tools/prototype/tuning.csv`): the drawing shows ripe buds and Harvest loses "(early)" | The resin is then about 70% cloudy, and it is when the measured hair-reading player cuts | Half the hairs: more tempting, but that early a cut loses most of the weight |
| Does the game ever say it's ripe? | **No.** Only a plant past its peak is still called "late" | Judging it is the point | Say "ripe" at the peak, which makes the loupe a toy |
| The card in the case | Always on the loupe's screen | A first-time player needs the three colors | Behind a "?" button, for a bigger bud |
| Where it hangs | A nail on the room wall left of the closet, under the clock, once there are buds | Inside the closet it sat on the lamp timer, and a second pot stands there too | On the table with the scale |

Not built: the jar labels' "Loupe: mostly cloudy" lines, which would need a saved value of their own.

## What the new ripening changes, measured (24 December 2026)

| Finding | Numbers | Picked | The other way |
| --- | --- | --- | --- |
| A careful player earns a little less in two weeks | 40 computer runs of the built game, cutting at the peak: $449 of sales against $474 before | Leave it: it comes from the values as written in [week two](../balance/week-two.md) | A smaller `AmberPotencyLoss` or `RipeBudGrowthLoss` |
| The "Everybody Got Theirs" sticker is a bit harder | Earned in 34 of 40 such runs, against 40 of 40 before. "Fair Enough" went from 20 to 23 of 40 | Leave it | Lower its bar |
| Nobody is asked for a half bag if you always cut at the very peak | 12 computer runs of 30 days with the three starting seeds: 0 ever asked, against 6 before. Waiting until 40% of the heads are amber: 8 of 12 | Leave it: more weight for less strength is the loupe's choice | Fewer fair bags before a customer steps up (`BagsToStepUp`) |
| The careless player almost never pays the second rent | 1 of 100 quick runs, as in your pick of 23 December | Leave it | Lower the second rent |
| A seed whose hairs turn early says ready with small buds | Cut in the evening by the hairs, they can be over-dry by morning, though the pot says "Dry by morning" | Leave it: the loupe shows they are early | Say "Cut in the evening, check them early" |
| Cut at the very peak, then trim | The plant ripens on while you trim, so the bud can come out an ordinary price with more weight | Leave it | Count the hour you press Cut |
