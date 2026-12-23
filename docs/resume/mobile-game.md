# Resume: make the browser game play like a mobile game

**Status (23 December 2026):** steps 1 (goal strip, pull request 215) and 2 (rewards, 227) are merged. Step 3, tomorrow at bedtime and the morning card, is built and in a pull request from `claude/project-thread-5q9qcg`.

**Decisions:** the Unreal demo keeps its quiet room. No ads, purchases, paid currency or loot boxes. Steps 1 to 3 change only the page (`Tools/prototype/web`); steps 4 to 6 change rules and need a review and the balance sweep. The owner chose "the night passes while you're away" on 23 December: one night, never more. The page never says a plant is ripe.

**Done in step 3:** `web/morning.js` (words and growth), the cards in `web/cards.js`, the closet's growth in `web/closet.js`, `AwayMinutes` in `tuning.csv`, `build/morning.test.mjs`. A save made at bedtime opens awake at 7 AM, so the card lies over a stopped day; the plant's bedtime height is kept in the browser as `fa.evening`, and a run without it only leaves the growth out.

**Open questions for the owner:** how the game earns money, and whether it gets its own public web address (an iPhone forgets the run without one).

**Next 3 actions** (merge `main` before each pull request, because other threads change `Tools/prototype`)**:**
1. After step 3 merges, publish `main`'s build to the private page (artifact KLX8QZreUabJNdqifxfs9Z), on top of whatever version is live then.
2. Step 4, jobs and the sticker book: changes the save, so old saves have to open.
3. Step 6 needs numbers first: the first customer comes 7.5 minutes in (200 runs); find table values that bring the first sale inside 4. Customers who book a day ahead would fit there too.
