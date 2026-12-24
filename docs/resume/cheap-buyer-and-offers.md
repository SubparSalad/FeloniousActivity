# Resume: the cheap buyer, and offering less by text

**Status (24 December 2026):** both rules, their words and their saves are built in the plugin, switched off. [The design](../proposals/cheap-buyer-and-offers.md), [the picks to review](../to-review/cheap-buyer-and-offers.md), [Val](../story/characters.md#val).

**Decisions:** Val pays `ContactBuysPerGramUSD` (4), comes on Saturdays, takes 28 g at most and never haggles. This page owns how much is sold; the haggling design owns the price.

**Done:** steps 1a, 1b and 4a. Offering less is `EconomySim::OfferLess`, order state `Offered`, behind `bCanOfferLess`; its tests are in `OfferLessOrderTests.cpp`.

**Open:** nothing waits on the developer.

**Next:** step 2 (the button in the browser game, when the browser core has a free turn), then 3 (robots that offer less), then 5 (Val at the door).

**For step 2:** the page shows an offered order as "Texted" today (`Game.cpp`), whose buttons would be refused. The session log has no replayable action for an offer yet.
**For step 3:** measure bags of one gram. The lightest gram bag that sells is 0.5 g, half of it, and the lightest quarter is three quarters of one, so many small thin bags stretch bud further at the same price a gram.
