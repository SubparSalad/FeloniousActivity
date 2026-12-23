# Resume: strains, lineage and breeding

**Status (23 December 2026):** part 1 (breeding fixes and facts) is [pull request 273](https://github.com/SubparSalad/FeloniousActivity/pull/273). Part 2 (the real names in the game) has not started.
**Decided by d:** real strain names, make up as little as possible, look up real smells and effects.
**Picks:** `ShortNotice` = Blueberry Auto, `QuietNeighbor` = Northern Lights, `RentParty` = Lemon Skunk, `Bagseed` stays. Row ids never change, so saves keep working.
**Facts:** [strains and breeding](../research/cannabis-books.md#strains-and-breeding). **Choices:** [to review](../to-review/strain-lineage.md).
**Part 2 waits for** pull requests 264, 268 and 271, which use the old names.
**Next:**
1. Change `DisplayName` and `ShopBlurb` in `DT_Seeds` and `DT_PlantStrains`, and add `Lineage` and reported effects columns.
2. Change lines that say the old names: `DT_Barks`, `DT_StoryScenes`, `DT_Achievements`, `docs/story/demo-script.md`, the browser prototype, design pages, tests.
3. Allow real strain names in `docs/content-rules.md` rule 6 and `Data/README.md`.
**Risks:** old save fixtures must stay as they are. Effects are "people report", never a promise or a perk.
