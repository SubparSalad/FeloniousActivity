# Resume: a new plant starts with no cuts

**The browser game was closed on 24 December 2026:** its next steps below won't be done.

**Status (24 December 2026):** fixed in `Tools/prototype/web/trim.js` (commit 3995c5e5b6fe), pull request 414 open.
**Decisions:** the plant is told apart by the run's seed, the number of harvest trays and the seeds left, so the game's core is untouched.
**Done:** the fix, `build/trimcuts.test.mjs`, the bug file.
**Open questions:** none.
**Next 3 actions:** 1. merge pull request 414 when the checks pass.
**Risks:** a plant that dies and is sown again after more seeds arrive keeps the old cuts.
