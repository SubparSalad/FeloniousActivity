# Resume: feeding and ripeness (rules half of slices 4 and 5)

**Status (23 December 2026):** the rules are in on branch `claude/project-thread-bw5e5n`; all 1,256 tests pass. Table values for the grower's cut are not set yet.

**Decisions:** new numbers are `DT_PlantRules` columns, 0 (off) on every row today. `FeedPerCapful` is the preset's capful. Soil food stops at 10.

**Done:** ripeness less the seed's own offset (`RipenShift`, saved), amber costs strength, creeping weight after ripe, brown hairs in the look, `RollRipening`, `FeedCapfuls`, food cap.

**Open questions:** waiting on "Make better bud sell for more" for the `GrowersCut` rows and the price (the "tonight or morning" target needs it).

**Next 3 actions:** tests for the new rules; set and measure the `GrowersCut` values after that branch is in; Opus second read, then merge.

**Risks:** the drying thread and the pricing thread edit the same table rows, so the merge needs care.
