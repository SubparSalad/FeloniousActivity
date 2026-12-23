# Resume: make the browser game play like a mobile game

**Status (23 December 2026):** design page (`docs/mobile-game.md`) and step 1, the goal strip, are in one pull request, 215.

**Decisions:** the Unreal demo keeps its quiet room, and nothing here changes it. No ads, purchases, paid currency or loot boxes are built. Steps 1 to 3 change only the page (`Tools/prototype/web`); steps 4 to 6 change rules and need a review and the balance sweep. The strip reads the view only and saves nothing.

**Done:** research, the design page, the store rules row, the goal strip (`Tools/prototype/web/goals.js`, tested by `Tools/prototype/build/goals.test.mjs`).

**Open questions for the owner:** what happens while you're away (asked; my pick: the night passes), how the game earns money, and whether it gets its own public web address.

**Next 3 actions:**
1. Step 2, juice on cash, finished steps, sealed bags and plant stages (page only).
2. Step 3, "tomorrow" at bedtime and a welcome back in the morning (page only).
3. Step 6 needs numbers first: the first customer comes 7.5 minutes in (200 runs); find table values that bring the first sale inside 4.

**Risks:** two other threads change `Tools/prototype/web` (play test fixes, numbers into tables). Merge `main` before each pull request. The private page still shows the old version until somebody publishes this build.
