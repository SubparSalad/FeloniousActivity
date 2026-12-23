# Resume: move demo numbers into tables

**Status (23 December 2026):** done on the branch, pull request open, waits for checks and a review of the craft model's one new field.

**Decisions:**
- Product names stay 24 characters (`ProductNameMaxLength` in `DT_GameRules`). The 16 is the player's own name, in `DT_CreatorRules`.
- `SunsetHour` is the prototype's window-dark hour. Its orange hour (18) is a look of the page and stays in `Tools/prototype/tuning.csv`. `SunriseHour` is for week 4's sky; the prototype doesn't read it.
- The lamp chain is start, lowest, highest and one notch, in centimeters, on each lamp's row. Trim cuts are `Repeats` on the trim step.
- The page still sees the old names under `rules.tuning`, filled from the tables in `Tools/prototype/core/World.h`.

**Done:** tables, structs, checks and tests, prototype loader, guides for weeks 4, 8, 9 and 20.

**Next:** 1. Merge after checks and review. 2. Tell the coordinator and "Add the demo's missing data tables". 3. The demo-readiness page (pull request 206) can tick its "numbers only in the prototype" line.

**Risks:** "Balance the demo's first week" may change the same cells; bring in main before merging.
