# Resume: price haggling

**Status (23 December 2026):** the design is [the price at the door](../mechanics/16-the-price-at-the-door.md). Step 3, the rules by themselves, is built (`Economy/Haggle.h`). Nothing in the game calls them yet.
**Decisions:** the developer picks the price of a bag that's off as it's handed over (card, 22:59 UTC). The other picks are in [To review](../to-review/price-haggling.md).
**Done:** research, the design, the reasons, rules and customer numbers as tables, the model with its tests.
**Open:** none that stop the build.
**Next 3:** step 4, the lines in `DT_Barks`; then step 1, the price fixed at the yes, and step 2, the bag says its weight. Steps 1, 2 and 5 wait until no other job is changing the selling model, the browser game's files or the save files.
**Risks:** all save changes belong to step 5. Week one's rent has to be measured again in step 10.
**The small copy** was a throwaway script, kept with the project's files as `haggling/selling-model.py`. The week test replaces it.
