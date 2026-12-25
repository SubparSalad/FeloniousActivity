# Resume: the line and jar hand games (try-out page)

**The browser game was closed on 24 December 2026:** its next steps below won't be done.

**Status (23 December 2026):** built and tested by touch, try-out page up, pull request 265. Picks to check later: [to review](../to-review/hanging-and-jarring.md).

**Decisions:** page side only, not wired into the game or its save. Stand-in numbers in `Tools/prototype/hands/standin.js`. Two ways per action, one marked as the pick; squeeze picks one thumb (phone games are one-handed).

**Done:** `web/line.js`, `web/jars.js`, `web/handsounds.js`, `hands/` (page, pretend core, two touch tests).

**Not verified:** feel, sound and vibration on a real phone. An iPhone has no vibration in a web page.

**Next:** (1) the developer goes through the picks at the end; (2) slices 2 and 3 mount the screens and map `clip`, `weigh`, `down`, `fill`, `lid` to the C++ rules (`HangBatch`, `StemSign`, `WeightGrams`, `MoveToJar`, `SetLid`, `JarSign`, being built in the grow cycle work); (3) swap in the close-up art when it lands.

**Risks:** the rules hold one harvest as one batch, and these screens show single branches and three jars. The screens add about 125 KB, over the game page's 1200 KB limit, so the build leaves them out until a slice makes room.
