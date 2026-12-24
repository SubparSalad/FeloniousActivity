# Resume: price haggling

**Status (24 December 2026):** the design is [the price at the door](../mechanics/16-the-price-at-the-door.md). Steps 1 to 6 are built. The price is fixed at your yes in every version, and the browser game's bag says its weight in your hand. Pushes at the door, with three answers and their save, are on for `Phone` and `GrowersCut` (`bDiscountTries` in `DT_GameRules`).
**From the exploit hunt (24 December):** paid extra uses up wanting, a refused extra earns no thanks, gifts are counted against their usual order, bluffers always pay, one price dial covers every size.
**Decisions:** the developer picks the price of a bag that's off as it's handed over (card, 22:59 UTC). The other picks are in [To review](../to-review/price-haggling.md).
**Where it is:** the rules in `Economy/Haggle`, asked by `EconomyModel` in `OfferBag` and `AnswerHaggle`; the save in `Saving/HaggleSave` (one object at 200 on the order and one on the customer); tests in `HaggleTests`, `HagglePushTests`, `HaggleSaveTests` and the random play in `FuzzSellTests`. On screen: `web/parts/haggle.js`, `Answer` and `Advance` in `Game.cpp`, tested by `haggle.test.mjs`.
**Open:** none that stop the build. Unreal leaves pushes out until step 11 hands the haggling tables to `BuildSetup`. There, `UEconomyComponent::AdvanceToMinute` has to take a bag that sold in silence off the shelf.
**Next 3:** step 7, two prices for a bag that's off; step 8, they remember; the price lesson, moved to when the harvest is ready to sell.
**Measured (step 6):** a careful player earns $469 in two weeks with pushes, $474 without. A silent hold gets no `FCharm`, so no referral bonus.
**Risks:** week one's rent has to be measured again in step 10.
**The small copy** was a throwaway script, kept with the project's files as `haggling/selling-model.py`. The week test replaces it.
