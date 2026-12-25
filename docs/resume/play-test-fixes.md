# Resume: fix what the third play test found

**The browser game was closed on 24 December 2026:** its next steps below won't be done.

**Status (23 December 2026):** done. All 17 bugs, the two older ones and Lenny's two "regular customer" lines are fixed and merged (pull requests 280 and 291, and a one-word third). The private play page has them.
**Decisions:** what was picked, and what is left for the developer, is in [the review list](../to-review/play-test-3.md). The price is fixed at the knock, in the order's own saved price, so the save format didn't change. *Changed 24 December 2026: it's now fixed at your yes to the text ([step 1 of the price at the door](../mechanics/16-the-price-at-the-door.md#build-it-small)). Only a yes from an older save, with no price on it, still gets one at the knock.*
**Next 3 actions:** 1. the daily play checks each fix by hand. 2. the "Read every word" job takes the touch sizes and texts that [the quality page](../browser/mobile-quality.md) still counts. 3. nothing else here.
**Open questions:** the "yours to decide" half of the review list.
**Risks:** other threads change `goals.js`, `room.js`, `closet.js` and `Game.cpp`; merge `main` before merging. The scripts that press every label are in the project folder, `prototype-checks/play-test-3/` (`labels.cjs`, `repro.cjs`, `evict.cjs`).
