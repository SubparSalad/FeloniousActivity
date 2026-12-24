# Resume: the cheap buyer, and offering less by text

**Status (23 December 2026):** designed, nothing built. [The design](../proposals/cheap-buyer-and-offers.md), [the picks to review](../to-review/cheap-buyer-and-offers.md), [Val](../story/characters.md#val).

**Decisions:** offering less is built first, because it helps players who are short. Val pays `ContactBuysPerGramUSD` (4), comes on Saturdays, takes 28 g at most and never haggles. This page owns how much is sold; the haggling design owns the price.

**Done:** research with links, both rules measured on a scratch copy (100 runs of 14 days per robot), eleven build steps with their files, checked against the code by a helper.

**Open:** nothing waits on the developer.

**Next:** step 1a (the rule for offering less) with 1b (its lines) beside it, then 2, then 3.

**Risks:** steps 2 and 5 share the browser core, 1a and 4a share the save lists. `docs/balance/grower-cut.md` is older than today's tables (careful $654 there, $619 now), so make it again before comparing.
