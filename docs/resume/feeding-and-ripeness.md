# Resume: feeding and ripeness (rules half of slices 4 and 5)

**Status (24 December 2026):** rules half merged (PR 276). "Hairs only hint" built on top: `HairsSpreadGameHours`, in its own small PR.

**Decisions:** new numbers are `DT_PlantRules` columns, off on every row: new browser runs play `GrowersCut`. The page half puts in the tuned values (design doc; `SimTest::WithFeedingAndLoupe`, then delete it). Feeding stays deadly (d's card). Hair spread is 9 hours, not the card's 3: 3 did nothing when played (`docs/balance/week-two.md`).

**Done:** ripening hour, amber loss, creeping weight, brown hairs and their own scatter (from `RipenShift`, nothing new saved), `FeedCapfuls`, soil food cap, stash jar, food-burn line.

**Open questions:** none for this job.

**Next 3 actions:** merge the hairs PR when checks and the second read pass; hand back; the page half (feed bottle and loupe, never feed a seedling) waits its turn on `web/main.js`.

**Risks:** other branches add fields to the same save files; take tags from `SaveSections.cpp`, never reuse one.
