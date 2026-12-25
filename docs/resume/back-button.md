# Resume: the Back button in the browser game (quality line R7)

**The browser game was closed on 24 December 2026:** its next steps below won't be done.

- Status: built and in review.
- Done: web/parts/back.js, build/back.test.mjs, change note, bug file, docs/to-review/back-button.md.
- Decisions: Back presses the screen's own way out; a room pauses; cards that wait for an answer stay.
- Not done here: docs/browser/mobile-quality.md R7 (the play-through job owns that file). Not tried on a real phone.
- Tried in Chromium: on a page of its own, with a page before it, Back leaves the title in one press; inside a sandboxed frame (the private play page) it takes two.
- Risk: Chrome skips history entries laid without a touch, so the spares are only laid on a touch.
