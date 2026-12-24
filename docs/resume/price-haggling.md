# Resume: price haggling

**Status (24 December 2026):** the design is [the price at the door](../mechanics/16-the-price-at-the-door.md). Steps 1 to 5 are built. The price is fixed at your yes in every version, and the browser game's bag says its weight in your hand. Pushes at the door, the third answer and their save sit behind `bDiscountTries` in `DT_GameRules`, off in every preset.
**From the exploit hunt (24 December):** paid extra uses up wanting, a refused extra earns no thanks, gifts are counted against their usual order, bluffers always pay, one price dial covers every size.
**Decisions:** the developer picks the price of a bag that's off as it's handed over (card, 22:59 UTC). The other picks are in [To review](../to-review/price-haggling.md).
**Where it is:** the rules in `Economy/Haggle`, asked by `EconomyModel` in `OfferBag` and `AnswerHaggle`; the save in `Saving/HaggleSave` (one object at 200 on the order and one on the customer); tests in `HaggleTests`, `HagglePushTests`, `HaggleSaveTests` and the random play in `FuzzSellTests`.
**Open:** none that stop the build. Unreal can't switch it on until step 11 hands the haggling tables to `BuildSetup`.
**Next 3:** step 6, pushes on screen with three buttons (`web/parts/haggle.js`), and the switch goes on for `Phone` and `GrowersCut`; step 7, two prices for a bag that's off; the price lesson, moved to when the harvest is ready to sell.
**For step 6:** `Game.cpp` needs the third answer, the situations `ThinBag` and `GotDiscount`, and `SkillHooks` and `Stickers` have to decide whether giving in counts as a haggle. A push nobody answers ends in `AdvanceTo`, so the browser's `Advance` has to take the offered bag off the shelf and clear `OfferedBag`, or it can be sold twice (step 11: the same in `UEconomyComponent::AdvanceToMinute`). A silent hold gets no `FCharm`, so no referral bonus.
**Risks:** week one's rent has to be measured again in step 10.
**The small copy** was a throwaway script, kept with the project's files as `haggling/selling-model.py`. The week test replaces it.
