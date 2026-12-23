# Resume: make the browser game play like a mobile game

**Status (23 December 2026):** design page written, `docs/mobile-game.md`; its pull request is open. Building step 1 next.

**Decisions:** the Unreal demo keeps its quiet room, and nothing here changes it. No ads, purchases, paid currency or loot boxes are built. Steps 1 to 3 change only the page (`Tools/prototype/web`); steps 4 to 6 change rules and need a review and the balance sweep.

**Done:** research (sessions, retention, onboarding, store rules), the design page, the store rules row in `docs/research/age-ratings-and-stores.md`.

**Open questions for the owner:** what happens while you're away (my pick: the night passes), how the game earns money, and whether it gets its own public web address.

**Next 3 actions:**
1. Step 1, the goal strip: a new goals script in `Tools/prototype/web`, drawn from the view only, with a Settings switch.
2. Step 2, juice on cash, finished steps and plant stages.
3. Step 3, "tomorrow" at bedtime and a welcome back in the morning.

**Risks:** two other threads change `Tools/prototype/web` (play test fixes, numbers into tables). Merge `main` before each pull request.
