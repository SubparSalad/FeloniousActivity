# Resume: price haggling

**Status (24 December 2026):** [the price at the door](../mechanics/16-the-price-at-the-door.md), steps 1 to 6 are in main. Steps 7 to 11 are built, reviewed and fixed on branch `claude/project-thread-sv4cj8`. No pull request yet.
**Decisions:** the developer picks the price of a bag that's off as it's handed over (card, 22:59 UTC). The other picks are in [To review](../to-review/price-haggling.md).
**Where it is:** `Economy/Haggle` and `EconomyModel`; `core/Game.cpp` (`reply`, `offer N weighed`), `GameView.cpp`, `web/parts/haggle.js`, `web/phone.js`; tests `HaggleLaterTests` and `haggle.test.mjs`.
**Waiting on:** the shared files. Merge order: offer less (in), Val, bigger bags, breeding, then this.
**Next 3:** merge main once breeding is in; run `Tools/test-sim.sh`, `Tools/test-prototype.sh` and `build/budget.mjs`; open the pull request and merge when green (the one review is done, so only check what the merge changed).
**Risks:** Unreal code can't be compiled in the cloud. Text pushes must not reach main before the phone can answer them.
**Left over, a job of its own:** the browser's price lesson (`core/Lessons.cpp`) should come when the harvest is ready to sell.
