Status: PULL REQUEST OPEN, WAITING FOR REVIEW
Decisions: random play lives in two test files (FuzzGrowTests.cpp, FuzzSellTests.cpp), a few fixed seeds each; big runs happen outside the repo with -DFUZZ_GROW_SEEDS / -DFUZZ_SELL_SEEDS.
Done: four bugs fixed with tests (empty harvest of a ripe plant, bag verdict at the scale's last weight, near-zero order rate, hallway path with no real length); hostile numbers and "cheaper, better or heavier never sells worse" checked by hand, nothing found.
Open questions: may a haggle end above a regular's budget left; should the door wait run past NightStartHour (VersionOne: last knock 21:00, wait 120 minutes).
Next 1: second reading of PR 223, then merge when checks pass.
Next 2: clear the scale pan when a batch dries or is burped under it (reachable from version 4).
Next 3: RecordTrustEvent should refuse after eviction (version 3).
Risks: later parts (heat, case file, stash, crew, road) have no random play yet.
