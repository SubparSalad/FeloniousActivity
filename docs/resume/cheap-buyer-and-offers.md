# Resume: the cheap buyer, and offering less by text

**Status (24 December 2026):** offering less can be played in the browser game. Val's rule, words and save are built in the plugin, with no screen. [The design](../proposals/cheap-buyer-and-offers.md), [the picks to review](../to-review/cheap-buyer-and-offers.md), [Val](../story/characters.md#val).

**Decisions:** Val pays `ContactBuysPerGramUSD` (4), comes on Saturdays, takes 28 g at most and never haggles. This page owns how much is sold; the haggling design owns the price.

**Done:** steps 1a, 1b, 2 and 4a. Offering less is `EconomySim::OfferLess`, order state `Offered`, behind `bCanOfferLess`; its tests are in `OfferLessOrderTests.cpp`.

**Open:** nothing waits on the developer.

**Next:** 3 (robots that offer less for money: today's offering robot takes the smallest bag, for coverage), then 5 (Val at the door).

**For step 3:** measure bags of one gram. The lightest gram bag that sells is 0.5 g, half of it, and the lightest quarter is three quarters of one, so many small thin bags stretch bud further at the same price a gram.
