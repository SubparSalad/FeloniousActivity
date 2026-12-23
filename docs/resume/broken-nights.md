Status: BUILT, pull request open, waiting on review and checks before merge.
Frozen decisions touched: Growing (new rule for photoperiod plants in flower; version one's numbers and saves unchanged).
Decisions: books over the note (a few nights, fewer if unstable; the coordinator's call, one number to change); nights are in-game nights counted from the hour flowering starts; Demo row needs 1 night because its plants flower in about 3; seeding reuses bSeeded with the plant's own genome as feminized pollen.
Done: design (docs/proposals/broken-nights.md); PlantModel (NightTrouble, male flowers, NightPassed, PickMaleFlowers); StrainGenetics (SelfSeed, open male flowers shed pollen); four numbers in DT_PlantRules; save fields 25 to 28 of the plant; 11 new tests; component pick action, three signals, two debug keys; debug room commands fa.Flower, fa.Nights, fa.PickFlowers.
Open questions: none.
Next 1: review of the system logic, then merge when checks pass.
Next 2: demo version 4 gives the plant component its genes and calls SelfSeed on OnMaleFlowersOpened.
Next 3: later: other stress feeding the same meter, a family tendency (Update 1), going back to leafy growth.
Risks: not tried in the Unreal editor; a light across the plant's day boundary counts twice; nothing draws the male flowers yet.
