# Resume: price haggling

**Status (24 December 2026):** [the price at the door](../mechanics/16-the-price-at-the-door.md), steps 1 to 6 are in main. Steps 7 to 11 are built on branch `claude/project-thread-sv4cj8`, except the browser screens for 7 to 9. No pull request yet.
**Decisions:** the developer picks the price of a bag that's off as it's handed over (card, 22:59 UTC). The other picks are in [To review](../to-review/price-haggling.md).
**Where it is:** `Economy/Haggle`, asked by `EconomyModel`; tests `HaggleTests`, `HagglePushTests`, `HaggleLaterTests`, `HaggleSaveTests`, `FuzzSellTests`. Measured in [the grower's cut](../balance/grower-cut.md#haggling-at-the-door) (`bash Tools/cut-sweep.sh`).
**Waiting on:** the shared files. Merge order: offer less, Val, bigger bags, breeding, then this.
**Next 3:** merge main once breeding is in; the browser part (`Game.cpp` verbs for a bag asked for by weight and for a push by text, `GameView.cpp`, `web/parts/haggle.js`, `phone.js`, `haggle.test.mjs`); one review, then the pull request.
**Risks:** Unreal code can't be compiled in the cloud. Text pushes must not reach main before the phone can answer them.
**Left over, a job of its own:** the browser's price lesson (`core/Lessons.cpp`) should come when the harvest is ready to sell.
