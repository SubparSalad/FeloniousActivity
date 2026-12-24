# Resume: the browser game's graphics

- **Status (24 Dec):** title merged (PR 351). The table (render scripts, pictures, game side, tests, docs) is on `claude/project-thread-7n1dsn` with its pull request. The bed waits for the next round (d, 02:29 UTC: finish, start nothing new).
- **Decisions:** the table uses no WebGL: a whole picture of the room for each hour, faded into each other, and a sheet of things for each hour. Words are laid on the pictures from the corners the render reports (`faces`). The things are lit with a 55 W bulb (`table_things.py`), the room with 38 W (`table.py`).
- **Done:** 20 tests in `table.test.mjs`; one review, both faults fixed; start 441.6 of 450 KB (+2 KB).
- **Open:** for the coordinator: `labelLines` is copied from `art.js` (a test holds them together). The start has 8 KB left.
- **Next 3 actions:** (1) merge the pull request when checks are green, then update the play page and show d pictures; (2) next round: the bed, the same way as the table; (3) then the door, after the characters job.
- **Risks:** GitHub's checks see pictures as LFS pointers; measure the start here with real files.
- **Where things are:** looking scripts in the project's files, `browser-graphics/scripts/` (`table-compose.py` shows the table without the game); lessons in project memory, `topics/rendered-places.md`.
