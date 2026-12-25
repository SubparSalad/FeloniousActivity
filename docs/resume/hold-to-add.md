# Resume: hold Add at the browser game's scale

**The browser game was closed on 24 December 2026:** its next steps below won't be done. **Status (23 December 2026):** built, checked and merged (pull request 236).

**Decisions:** page side only. A tap is one grab; a hold goes on at one steady beat of 0.3 seconds and never stops at the right weight by itself. Take back, the tray and the pan work the same way. The setting **Hold to use** doesn't change it: with "press on and off", a press on Add is still one grab.

**Done:** `wireRepeat` in `Tools/prototype/web/dom.js`, used by `web/station.js`; `HoldGrabDelayMs` and `HoldGrabEveryMs` in `tuning.csv`; `build/repeat.test.mjs`, run by `Tools/test-prototype.sh`.

**Measured:** 17.6 presses a bag before and 7.8 after (24 bags each). Harvest day, two weeks by touch: 122 and 115 taps before, 87 and 88 after. The play test's 34 a bag and 197 a day were too high: its robot went on tapping Add up to 90 times on an empty tray.

**Open question for the owner:** idea D1 in [similar games](../research/similar-games.md), exact bags as a hand skill. If it's picked, it replaces what `onStep` does in `station.js`, and the holding can stay or go.

**Next 3 actions:** 1. done: merged. 2. build from main and update the private page on top of its live version, old saves checked first. 3. ask how the beat feels on a real phone.

**Risks:** checked in Chromium only, not on an iPhone or in Firefox. The beat was worked out for a player who needs a third of a second to react.
