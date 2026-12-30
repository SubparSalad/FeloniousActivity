# Resume: strains, lineage and breeding

**Status (24 December 2026):** merged: the breeding fixes and facts (pull request 273), the real names (287), [the seed types](../research/cannabis-books.md#the-seed-types) (297), names on bags (299) and [the trademark check](../research/strain-name-trademarks.md) (318). Step B7 has its spec, [your own cross](../proposals/your-own-cross.md), design version 2: its rules R1 to R5 are built, in the simulation only.
**Decided by the developer:** real strain names, make up as little as possible. The demo starts with Northern Lights and Maui Wowie. A simple breeding version comes after week two, and a player names only what they bred. A home-bred autoflower stays small and quick, like real ones (24 December).
**Which is which:** `ShortNotice` = Northern Lights Auto, `RentParty` = Maui Wowie, `QuietNeighbor` = Afghan Kush (the developer's pick, in place of Master Kush), `Bagseed` stays. Row ids never change, so saves keep working.
**Picks waiting for the developer:** [to review](../to-review/strain-lineage.md#your-own-cross). **Left with the old names on purpose:** test messages, save fixtures, the changelog and past bugs.
**Next 3 actions:**
1. The rules half is done: R4 and R5 are the cross book, `Growing/CrossBook.h` (its first lines say when to call what), and its save, section 13.
2. The page half, one step after another: P1 and P2 after the page halves of slices 6 and 7, P3 after B1 and B6 (the second pot). P5 drops the test command `cross`.
3. Before the game is sold: a lawyer confirms the trademark check. Afghan Kush had no live entry where we looked, and B7 brings it into the demo.
**Risks:** two plants under one lamp aren't measured, because B6 decides how light is shared. Two pots give a named cross within 12 days in half the runs at best. The page's start is close to its 450 KB. Old saves with a typed name must keep it.
