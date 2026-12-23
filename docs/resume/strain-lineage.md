# Resume: strains, lineage and breeding

**Status (23 December 2026):** merged: the breeding fixes and facts (pull request 273) and the real names (287). [The seed types](../research/cannabis-books.md#the-seed-types) are written, planned as steps B7 and B7b of [the browser game](../mobile-game.md#the-slices), and not built. Bags carry the strain's name, and [the naming box waits for a cross](../to-review/open-choices.md#naming-your-product).
**Decided by d:** real strain names, make up as little as possible. The demo starts with Northern Lights and Maui Wowie. A player names a product once they breed their own.
**Which is which:** `ShortNotice` = Northern Lights Auto, `RentParty` = Maui Wowie, `QuietNeighbor` = Master Kush (Claude's pick), `Bagseed` stays. Row ids never change, so saves keep working.
**Facts:** [strains and breeding](../research/cannabis-books.md#strains-and-breeding). **Choices:** [to review](../to-review/strain-lineage.md).
**Left with the old names on purpose:** test messages, save fixtures, the changelog and past bugs. Three design pages and the first ten minutes carry a note at the top.
**Next:**
1. When step B7 is built, set `bOwnCross` from the plant's parents and drop the test command `cross` (`Tools/prototype/core/Game.cpp`).
2. Before the game is sold: a lawyer confirms [the trademark check](../research/strain-name-trademarks.md). Master Kush is the open one.
**Risks:** effects are "people report", never a promise or a perk. Old saves with a typed name must keep it.
