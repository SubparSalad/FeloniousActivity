# Resume: feeding and ripeness (rules half of slices 4 and 5)

**Status (23 December 2026):** rules, tuning, tests and notes done; merged with drying/curing and main; 1,431 sim tests and the browser check pass.

**Decisions:** new numbers are `DT_PlantRules` columns, off on every row: new browser runs play `GrowersCut`. The page half puts in the tuned values (design doc; `SimTest::WithFeedingAndLoupe`, then delete it).

**Done:** `RipenShift` (plant tag 30), amber loss and `FBatch::AmberLoss` (tag 49, bud story sets it aside), creeping weight, brown hairs, `RollRipening`, `FeedCapfuls`, soil food cap, stash jar fed and dried, food-burn line.

**Open questions:** over two weeks the loupe ties with "always cut in the morning", because demand is capped.

**Next 3 actions:** merge PR 276 when green; hand off the page half; nothing else.

**Risks:** other branches add fields to the same save files; take tags from `SaveSections.cpp`, never reuse one.
