# Resume: play testing the browser prototype

**Status (23 December 2026):** second play test done: about 20 whole weeks by touch, keyboard, Sandbox extremes and reloads, then unpredictable play (two fingers, turning the phone, hidden page, odd saves, ten phone sizes at three text sizes). No crashes. Fixes are in pull request 217.

**Done:** overnight plant death in the summary (`Tools/prototype/core/Game.cpp`, `Sleep`), Continue opens where you were (`web/main.js`, `start`), screens make the room inert (`web/main.js`, `show`), keyboard pour ends on focus out and a held key is one press (`web/room.js`), the scale's buttons scroll (`web/style.css`, `.station`), the tester label is cleaned (`core/Game.cpp`, `NewRun`).

**Decisions:** matters of taste go to the developer as a list, not into code: accepting more than can be bagged, the "Nothing to sell yet" wording (it is also in `Data/UI/DT_ScreenText.csv`, the design pages and the German draft), weighing taps, quiet days, two tabs on one run.

**Open for the developer:** 18 points of taste, in the project folder at `prototype-checks/play-test-2/findings.md`. First: may an order be accepted that can't be filled.

**Next 3 actions:** 1. merge pull request 217 when its checks pass on the last commit. 2. publish `Saved/Prototype/web`, built from main, to the prototype's page, with the live version as the base, and tell "Add juicy feedback to browser game". 3. rebuild again once the ripeness and mold texts (pull request 203) are merged: the page reads `Data/Story` at build time, it has no copy of its own.

**Risks:** the scripts for these checks are scratch files in the project folder (`prototype-checks/play-test-2/scripts/`), not tests in the repository. `fit.cjs` (every screen at ten sizes and three text sizes) is the one worth running after any change to the page's layout.
