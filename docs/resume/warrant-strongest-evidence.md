# Resume: warrants ignoring strong evidence

**Status (23 December 2026):** fixed and in a pull request, waiting for review and merge.

**Decisions:** `BuildAffidavit` (CaseModel.cpp) picks the choice of items that counts for most with the judge, exactly, not "strongest first": kinds have caps and a source only counts from 5 points, so strongest first can miss. No table numbers changed.

**Done:** two failing tests first (one case, and 300 made-up cases checked against trying every choice); the fix; `docs/balance/long-game.md` played again and its short version and "who gets caught" rewritten. Unchanged main reproduces the old report exactly, so every difference is the fix.

**Open question:** sellers now keep much less (Hustler $43,000, was $94,000) and the laundromat comes about 9 hours late. Stage 2 police numbers may need another pass. Not tried here.

**Next 3:** 1. review, then merge. 2. Replay the hand-written parts of the long-game report not played again ("who is worth hiring", loopholes). 3. A balance job for the police numbers, if the director wants one.

**Risks:** PR 189 (speed checks) and PR 190 (deputy test) touch nearby code; bring in main before merging.
