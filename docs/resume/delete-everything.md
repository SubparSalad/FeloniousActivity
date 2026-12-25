# Resume: the "Delete everything" bugs

**The browser game was closed on 24 December 2026:** its next steps below won't be done.

**Status (24 December 2026):** all three fixed, reviewed once, review findings fixed and tried in Chromium. Pull request 435.
**Done:** `settings.js` deletes by stored names; other tabs start over (`cover.js`); a friends window leaves its room (`friends/`); the counter goes by the date.
**Decisions:** in [to-review](../to-review/delete-everything.md).
**Open:** one minor bug, `reload-after-deleting-counts-a-visit-again`. The counter is off. Not tried in Safari or Firefox.
**Test:** `Tools/prototype/build/delete-everything.test.mjs`, run by `bash Tools/test-prototype.sh`. `handover.test.mjs` stops at its 100 s limit on a slow cloud machine.
**Risk:** a tab restored by the Back button may miss that another tab deleted. Not tried.
