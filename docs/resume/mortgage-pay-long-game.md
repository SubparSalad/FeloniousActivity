# Resume: mortgage pay in the long game

**Status (23 December 2026):** done, in one pull request.

**Done:** `Tools/balance/LongGame.cpp` passes `LaunderingSim::CleanPay` of the front's closed books to `PropertySim::RecordPay`. The report's tables came out the same. `docs/world/README.md` has the numbers from 80 careful games with `BuyHouse=1`: mortgage possible from day 204 (middle game day 218), way out at day 323 in the middle game, 28 of 80 not there.

**Decision:** the paragraph keeps "about day 220". Before and after the fix give the same days for every kind of player, because the down payment binds, not proven pay.

**Open questions:** none.

**Next:** bring in `main` before merging, since another thread may replay the same report. If the tables change then, run `bash Tools/long-game.sh` again.

**Risk:** the world page's numbers come from a run by hand (`long-game 80 only=careful BuyHouse=1`), not from the script.
