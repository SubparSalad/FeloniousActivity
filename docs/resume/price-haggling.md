# Resume: price haggling

**Status (24 December 2026):** the design is [the price at the door](../mechanics/16-the-price-at-the-door.md). Step 1 is built: the price is fixed at your yes. Steps 3 and 4 are built, the rules by themselves (`Economy/Haggle.h`) and the lines (`DT_Barks`), and nothing in the game uses them yet.
**From the exploit hunt (24 December):** paid extra uses up wanting, a refused extra earns no thanks, gifts are counted against their usual order, bluffers always pay, and one price dial covers every size. In the rules and the design, with `PriceShare` for the bigger bags' build.
**Decisions:** the developer picks the price of a bag that's off as it's handed over (card, 22:59 UTC). The other picks are in [To review](../to-review/price-haggling.md).
**Done:** step 1 (its Unreal test isn't compiled yet), research, the design, the reasons, rules and customer numbers as tables, the model with its tests, 107 lines for Lenny, Kai and Nadia.
**Open:** none that stop the build. Unreal's phone log still shows today's price on a card that ends with no sale ([the bug](../bug-hunt/bugs/phone-card-forgets-agreed-price.md)); step 5 fixes it.
**Next 3:** step 2, the bag says its weight; step 5, pushes in the selling model; the price lesson, moved to when the harvest is ready to sell ([under the steps](../mechanics/16-the-price-at-the-door.md#build-it-small)). They wait until no other job is changing the selling model, the browser game's files or the save files.
**Risks:** all save changes belong to step 5. Week one's rent has to be measured again in step 10.
**The small copy** was a throwaway script, kept with the project's files as `haggling/selling-model.py`. The week test replaces it.
