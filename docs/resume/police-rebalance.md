# Resume: rebalance stage two police after the warrant fix

**Status (23 December 2026):** built and tested; the pull request merges when its checks pass.
**Decided by the director:** no charge, no arrest.
**Picks (reversible):** `WhisperChancePerDay` 0.6, `RetryWarrantDays` 8, Search `FreshDays` 8; after a search with nothing to charge, another takes 8 days and new evidence.
**Done:** tables, rule and tests in `CaseModel.cpp` and `CaseModelTests.cpp`, long game replayed, hiring replayed.
**Open (none block):** `docs/to-review/police-balance.md`, "Still short, or for later".
**Next 3:** 1. merge. 2. tell the coordinator. 3. crew pay as its own job.
**Risks:** the save-file and heat jobs waiting on this merge touch `CaseModel.h`.
