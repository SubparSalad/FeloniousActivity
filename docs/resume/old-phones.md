# Resume: make the browser game run well on old phones

**Status (23 December 2026):** tested and reviewed, main merged in, pull request open from `claude/project-thread-ynadgn`.
**Decisions:** preload the scripts and build the game core small (`-Os`) instead of bundling (no new tool); the budgets live at the top of `Tools/prototype/build/budget.mjs` (450 KB before the title, 4 s on a slow phone, and 3 MB of pictures and sounds and 4 MB of music, which can both go: the owner picked "No total limit, keep fast start" on 23 December at 21:15 UTC).
**Done:** goal ring on its own layer, trim blades moved not rebuilt, room hidden under full cards, sounds fetched at the first touch, `build/preload.py`, `build/budget.mjs` in `test-prototype.sh`. Sound and art threads told the budget.
**Open:** whether claude.ai sends the page zipped (if it doesn't, the slow phone waits about twice as long).
**Next 3 actions:** 1. merge when checks pass. 2. publish main's build to the private page (artifact KLX8QZreUabJNdqifxfs9Z), checking its live version first (with `git lfs pull` first, or the sounds are placeholders). 3. close the two bugs found in testing (mattress hold, pour chip).
**Risks:** other threads change `Tools/prototype/web`; merge `main` before merging.
