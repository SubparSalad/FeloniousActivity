Status: BUILT, pull request 221 open; review findings fixed; merge when checks pass.
Frozen decisions touched: Growing (new rule for photoperiod plants in flower; version one's numbers and saves unchanged).
Decisions: books over the note (a few nights, fewer if unstable; the coordinator's call, one number to change); a broken night is 24 in-game hours after the end of a whole night without finishing the next (design version 2); a plant that starts flowering in the dark is counted from its first light; one long day counts (books: uneven schedule); Demo row needs 1 night; seeding reuses bSeeded with the plant's own genome as feminized pollen.
Done: design (docs/proposals/broken-nights.md); PlantModel (NightTrouble, NightHours, male flowers, NightPassed, PickMaleFlowers, DarkHoursNow); StrainGenetics (SelfSeed, open male flowers shed pollen); four numbers in DT_PlantRules; save fields 25 to 28 of the plant; 18 new tests; component pick action, three signals, two debug keys; debug room commands fa.Flower, fa.Nights, fa.PickFlowers; two independent reviews and their findings, all fixed.
Open questions: none.
Next 1: merge when checks pass.
Next 2: demo version 4 gives the plant component its genes and calls SelfSeed every in-game hour.
Next 3: later: other stress feeding the same meter, a family tendency (Update 1), going back to leafy growth.
Risks: not tried in the Unreal editor; nothing draws the male flowers yet; a plant loaded with flowers already open gives no opened signal.
