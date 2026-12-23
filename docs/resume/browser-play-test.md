# Resume: play testing the browser prototype

**Status (23 December 2026):** second play test done: about 20 whole weeks by touch, keyboard, Sandbox extremes and reloads, then unpredictable play (two fingers, turning the phone, hidden page, odd saves, ten phone sizes at three text sizes). No crashes. Fixes are in pull request 217.

**Done:** overnight plant death in the summary (`Tools/prototype/core/Game.cpp`, `Sleep`), Continue opens where you were (`web/main.js`, `start`), screens make the room inert (`web/main.js`, `show`), keyboard pour ends on focus out and a held key is one press (`web/room.js`), the scale's buttons scroll (`web/style.css`, `.station`), the tester label is cleaned (`core/Game.cpp`, `NewRun`).

**Decisions:** matters of taste go to the developer as a list, not into code: accepting more than can be bagged, the "Nothing to sell yet" wording (it is also in `Data/UI/DT_ScreenText.csv`, the design pages and the German draft), weighing taps, quiet days, two tabs on one run.

**Next 3 actions:** 1. unpredictable play (mashing, wrong order, turning the phone). 2. after the merge, check an old save carries on (`upgrade.cjs` in the project folder's `prototype-checks/`), then publish `Saved/Prototype/web` to the prototype's page. 3. rebuild again once the ripeness and mold texts (pull request 203) are merged: the page reads `Data/Story` at build time, it has no copy of its own.

**Risks:** the page's scripts for these checks are scratch files in the project folder, not tests in the repository.
