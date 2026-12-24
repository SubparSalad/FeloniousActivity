# To review: does every player's game match?

The findings and the fixes are in [the audit](../research/same-game-audit.md). These are the choices made on the way. Nothing waits on them.

| Choice | Picked | Why | The other way |
| --- | --- | --- | --- |
| What the new test does with a gap it knows about | **It shows the gap as `open` and fails nothing.** Only what must hold can fail | The gaps are in files other jobs are changing right now. A red check on `main` would stop every pull request for something each of them can't fix | **Fail until fixed.** Stronger, and right once friends step 3 has merged: then each closed gap moves up to the checks that must hold |
| How strict "the same game" is | **Every answer, and the save, the hidden numbers, the whole view, the session log and the sticker book at the end** | A looser check would have missed three of the seven gaps, which only show in the view, the log or the book | **Only the save.** Quicker, and blind to who is in the room and to the log |
| Whose sticker book counts in a crew run (recommended, not built) | **The host's, as a line in the list like any other. A friend's own book is not added to the run. What the run earns goes into each device's own book when it ends** | It needs no change to the rules, and every game still matches | **No book in a crew run,** so a run with friends earns no stickers |
| Sandbox numbers in a crew run (recommended, not built) | **Not for now:** a crew run starts only by the game's own numbers | The Sandbox writes its numbers straight into the rules' files, where no list sees them | **Send the numbers with the start,** when the lobby is built (friends step 5) |
| Proving Windows | **Not in this job.** One more check on GitHub that builds the PC program on Windows and compares its answers, when the PC download starts | It needs a Windows machine, and GitHub lends one for free to a public repository. The checks' files belong to another job right now | **Now,** before anything depends on it |
| The maths library | **Leave it for now, and keep new results as 4-byte numbers.** Write the game's own `exp2`, `exp`, `pow` and `log` before a PC download plays with browsers | The browser game can't be touched by it: every browser runs the same library | **Write them now,** 17 places in 12 files |
