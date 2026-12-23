# Resume: price haggling

**Status (23 December 2026):** the design is written, in [the price at the door](../mechanics/16-the-price-at-the-door.md). No game code yet.
**Decisions:** the developer picks the price of a bag that's off as it's handed over (card, 22:59 UTC). The other picks are in [To review](../to-review/price-haggling.md).
**Done:** research, a read of today's rules, starting numbers checked in a small copy of the selling rules, eleven build steps.
**Open:** none that stop the build.
**Next 3:** step 1, the price fixed at the yes; step 2, the bag says its weight; step 3, the rules by themselves. They share no files, except that nothing else may be changing `EconomyModel.cpp` during step 1.
**Risks:** all save changes belong to step 5. Week one's rent has to be measured again in step 10.
**The small copy** was a throwaway script, kept with the project's files as `haggling/selling-model.py`. The week test replaces it.
