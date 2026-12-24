# Resume: same-game audit (thread "Audit that every player's game matches")

- **Status (24 December 2026):** done and in one pull request: the report `docs/research/same-game-audit.md`, the test `Tools/prototype/build/samegame.test.mjs` with its crew robot `crew-robot.mjs`, four bug notes, and `docs/to-review/same-game-audit.md`. Read on `main` at `ac731644`. No game code was changed.
- **Decisions:** two games are "the same" when every answer and the save, hidden numbers, view, log and book match. Known gaps show as `open` in the test and fail nothing. Fixes are left to the jobs that hold the files.
- **Done:** three helpers read the demo's models, the later models and the page; every finding in the report was checked in the code. Crew weeks were replayed on two browser builds, six PC builds, under valgrind, with number traps, and the maths library was compared over 2.2 million calls. One-off scripts and a README are in the project's files under `same-game-audit/`.
- **Sent to the friends job through the coordinator:** refused lines change the game, core.js's own lines, the room emptying at another pace, the safe "everybody resumes, then the joins" way, automatic lines, no build check.
- **Open questions:** whose sticker book counts in a crew run, and whether a crew run may use Sandbox numbers (both in the to-review note).
- **Next 3 actions:** 1. Friends step 3 closes gaps 1 to 6 and moves each closed check up in the test. 2. Before the first Windows build: `FPSemantics` in `FeloniousSim.Build.cs` and a Windows check on GitHub. 3. Before a PC download plays with browsers: the game's own `exp2`, `exp`, `pow` and `log`.
- **Risks:** nothing ran on a real phone, in Safari or Firefox, on Windows or in Unreal. The friends job's unmerged step 3 was not read.
