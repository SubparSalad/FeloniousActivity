# Resume: make the browser game play like a mobile game

**Status (23 December 2026):** step 1, the goal strip, is merged (pull request 215). Step 2, the rewards, is built and in a pull request from `claude/project-thread-s4z0u4`.

**Decisions:** the Unreal demo keeps its quiet room, and nothing here changes it. No ads, purchases, paid currency or loot boxes are built. Steps 1 to 3 change only the page (`Tools/prototype/web`); steps 4 to 6 change rules and need a review and the balance sweep. The strip and the rewards read the view only and save nothing. Ripe, overripe and dead get no reward: reading them stays the grower's job.

**Done:** research, the design page, the store rules row, the goal strip (`web/goals.js`), the rewards (`web/juice.js`, plus `goals.js`, `main.js`, `sound.js`, `closet.js`, `station.js`), both tested by `Tools/prototype/build/goals.test.mjs`.

**Open questions for the owner:** what happens while you're away (asked; my pick: the night passes), how the game earns money, and whether it gets its own public web address.

**Next 3 actions:**
1. After step 2 merges, publish `main`'s build to the private page (artifact KLX8QZreUabJNdqifxfs9Z), on top of whatever version is live then.
2. Step 3, "tomorrow" at bedtime and a welcome back in the morning (page only), once the owner answers the card about being away.
3. Step 6 needs numbers first: the first customer comes 7.5 minutes in (200 runs); find table values that bring the first sale inside 4.

**Risks:** other threads change `Tools/prototype/web` (play test fixes in pull request 217, numbers into tables). Merge `main` before each pull request. The new sounds have no caption rows in `DT_SoundCaptions`; each has a picture that says the same.
