# Resume: feeding and ripeness (slices 4 and 5)

**Status (24 December 2026):** rules (PR 276), hairs hint (PR 375) and ripening spread (PR 383) merged. The browser game's plant-food bottle is built in its own PR.

**Decisions:** feeding stays deadly (the developer's card). Hunger is on for `GrowersCut`; the loupe's six values stay off until its screen. The bottle is free and never runs out (assumption: a food-left count and price wait for a shop). A capful in the can isn't saved.

**Done:** `feed` in the browser core, `web/parts/feed.js`, `capfuls` in the session log and replay, the food-burn line in the day's summary, hunger in the bud's story, `build/feed.test.mjs`.

**Open questions:** none.

**Next 3 actions:** merge when checks pass; update the developer's play page; hand back.

**Risks:** the loupe's screen is the other half of slice 5 and isn't built here.
