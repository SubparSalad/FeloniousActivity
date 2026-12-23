# Resume: feeding and ripeness (rules half of slices 4 and 5)

**Status (23 December 2026):** rules, tuning, tests and notes done on current main; 1,372 sim tests and the browser check pass.

**Decisions:** numbers are `DT_PlantRules` columns, on for `GrowersCut` only (design doc, "Built and played in the browser first").

**Done:** `RipenShift` (saved, tag 30), amber loss, creeping weight, brown hairs, `RollRipening`, `FeedCapfuls`, soil food cap, stash jar fed, food-burn line.

**Open questions:** the loupe ties with "always cut in the morning" over two weeks, because demand is capped (your call if that's enough).

**Next 3 actions:** last review; open and merge the pull request; hand the page half its list.

**Risks:** the drying pull request edits the same `GrowersCut` row, so whichever merges second resolves it.
