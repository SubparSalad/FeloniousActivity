# Resume: feeding and ripeness (rules half of slices 4 and 5)

**Status (23 December 2026):** rules in, pricing branch merged, `GrowersCut` values set; 1,267 tests pass.

**Decisions:** new numbers are `DT_PlantRules` columns, 0 (off) on every row today. `FeedPerCapful` is the preset's capful. Soil food stops at 10.

**Done:** ripeness less the seed's own offset (`RipenShift`, saved), amber costs strength, creeping weight after ripe, brown hairs in the look, `RollRipening`, `FeedCapfuls`, food cap.

**Open questions:** the pricing thread will still add fields to `FPlant` and the plant save: keep its tags first, move `RipenShift` after them.

**Next 3 actions:** helpers check tuning, fuzz and second read; fix what they find; merge after the pricing branch.

**Risks:** the drying thread and the pricing thread edit the same table rows, so the merge needs care.
