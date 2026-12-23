# Resume: make the browser game play like a mobile game

**Status (23 December 2026):** steps 1 (goal strip, 215), 2 (rewards, 227) and 3 (bedtime and morning, 233) are merged; step 4, jobs and stickers, is pull request 248. Step 5, texts while you were out and the streak, is built and reviewed on `claude/project-thread-o5vnkg`, on top of 248.

**Decisions:** the Unreal demo keeps its quiet room. No ads, purchases, paid currency or loot boxes. The owner chose "the night passes while you're away" on 23 December. The page never says a plant is ripe. Stickers give nothing, go in at the end of the day, and Sandbox runs earn none. A later book format takes a new storage key and merges `book` in.

**Done in step 4:** `core/Stickers.cpp` (counting, the book, save section 60001), `web/book.js`, a star on the goal strip, `build/stickers.test.mjs`. The book is also kept on the device as `felonious-prototype.book`, so it outlasts the run. Old saves get what they prove.
**Open questions for the owner:** how the game earns money, and whether it gets its own public web address (an iPhone forgets the run without one).

**Next 3 actions** (merge `main` before each pull request, because other threads change `Tools/prototype`)**:**
1. After 248 merges: merge `main`, rerun checks, open and merge step 5, publish `main`'s build to the private page (artifact KLX8QZreUabJNdqifxfs9Z) over the live version.
2. Step 5 computed: rent no easier (0 of 4,000 simulated weeks changed). Watch in a playtest whether a hello is worth coming back for.
3. Step 6 needs numbers first: the first customer comes 7.5 minutes in (200 runs); find table values that bring the first sale inside 4.
**Risk:** the page is near its 1,200 KB budget; it's linked for size (-Os) and leaves table notes out.
