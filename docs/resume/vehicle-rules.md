# Resume: finish the vehicle and delivery rules

**Status (23 December 2026, 18:00 UTC):** paused at the developer's ask (a later version). Pushed on `claude/project-thread-otargv` with main merged at 150ff1d; no pull request.

**Decisions:** a stop keeps the load found at the window; only a reason not yet ticketed gets a second stop within the hours.

**Done:** both road bugs, `RunSeconds` from tables, "bring it" sales (`RoadSales`), design doc and README, three Opus reviews.

**Open questions:** none yet. **Assumed:** door cash goes to the jar; a drop counts even if the sale falls through.

**Review findings, none fixed:** full list and tried patches in the project files, `reviews/vehicle-rules/`. Worst: sales allowed away from the door or mid-stop; a bring-it order can lose its delivery on load; naming a free reason reopens the twelve-hour gap; delivery lateness remembered as your own door; docs dropped the hands-off rule during a stop.

**Next 3 actions:**
1. Apply the patches and the other fixes, with a test for each.
2. A bug file for each in `docs/bug-hunt/bugs/`; re-run tests and `Tools/check-repo.sh`.
3. Pull request, merge when checks pass.
