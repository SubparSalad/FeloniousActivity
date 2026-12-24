# Resume: feeding and ripeness (rules half of slices 4 and 5)

**Status (24 December 2026):** rules half (PR 276) and "Hairs only hint" (PR 375) merged. d's card "ripening varies 15 hours" is built, in its own small PR.

**Decisions:** new numbers are `DT_PlantRules` columns, off on every row: new browser runs play `GrowersCut`. The page half puts in the tuned values (design doc; `SimTest::WithFeedingAndLoupe`, then delete it). Feeding stays deadly (d's card). Hair spread 9 h (the card's 3 did nothing), ripening spread 15 h (d's card).

**Done:** ripening hour, amber loss, creeping weight, brown hairs and their scatter, `FeedCapfuls`, soil food cap, stash jar, food-burn line, sweep players `flower=N` and `cloudy=N`.

**Open questions:** none.

**Next 3 actions:** merge the 15 h PR when checks pass; hand back; the page half (feed bottle and loupe, never feed a seedling) waits its turn on `web/main.js`.

**Risks:** other branches add fields to the same save files; take tags from `SaveSections.cpp`, never reuse one.
