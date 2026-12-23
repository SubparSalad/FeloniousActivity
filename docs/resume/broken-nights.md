Status: IN PROGRESS. Design written (docs/proposals/broken-nights.md), rule being built on top of PR 201's branch (merged into this branch).
Decisions: nights are in-game nights; a meter (NightTrouble) fills with broken nights and fades with good ones; full meter grows male flowers; a day later they open and the plant is seeded with its own pollen through the existing bSeeded; four tunables in DT_PlantRules; 0 switches it off (VersionOne).
Done: design page.
Open questions: the person was asked how strict it should be (books: a few nights, by strain; their note: any broken night). Building the books version meanwhile; it is one number.
Next 1: FPlant.NightTrouble and MaleFlowers, the daily check in PlantModel.cpp, events, look, PickMaleFlowers.
Next 2: SelfSeed in StrainGenetics, save fields, check-data, tests, component debug functions.
Next 3: compute what a broken night costs, review, save check, open the pull request once PR 201 has merged.
Risks: save code is changing in "Test the demo's saves" and PR 200, so bring in main before the save fields; the day is counted from planting hour, so a light across that hour counts twice.
