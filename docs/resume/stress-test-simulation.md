Status: PULL REQUEST OPEN, WAITING FOR REVIEW
Decisions: random play lives in two test files (FuzzGrowTests.cpp, FuzzSellTests.cpp), a few fixed seeds each; big runs happen outside the repo with -DFUZZ_GROW_SEEDS / -DFUZZ_SELL_SEEDS.
Done: three bugs fixed with tests (bag verdict at the scale's last weight, near-zero order rate, hallway path with no real length); hostile numbers and "cheaper, better or heavier never sells worse" checked by hand, nothing found.
Open questions: may a haggle end above a regular's budget left; should the door wait run past NightStartHour (VersionOne: last knock 21:00, wait 120 minutes).
Next 1: after PR 201 merges, make CanHarvest need buds when ripe (PlantModel.cpp), then harden FuzzGrowTests' empty-harvest count into a rule.
Next 2: clear the scale pan when a batch dries or is burped under it (reachable from version 4).
Next 3: RecordTrustEvent should refuse after eviction (version 3).
Risks: later parts (heat, case file, stash, crew, road) have no random play yet.
