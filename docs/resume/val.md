# Resume: Val's screen in the browser game

Status: built and tested on the branch; waiting for "offer less" to merge, then main in, pull request, one review.
Decisions: docs/to-review/val.md.
Done: core (`core/Val.cpp`), screen (`web/parts/tin.js`), her lines and rows, the switch, `val.test.mjs`, frozen save `2026-12-24-val-coming.save`, docs.
Open questions: none.
Next: 1) merge main (merge order: offer less, then Val). 2) `bash Tools/test-prototype.sh`, `node Tools/prototype/build/budget.mjs`, `bash Tools/check-repo.sh`. 3) pull request.
Risks: clashes in `core/Game.*`, `phone.js`, `goals.js`, `goals.test.mjs` with "offer less". The $12-a-gram job edits `DT_GameRules.csv`.
Not built: her picture (step 6), the pour (step 7), robots that sell to her (step 3), Unreal (step 9).
