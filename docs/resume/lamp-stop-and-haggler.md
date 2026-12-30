# Resume: lamp stop and walked-off haggler

- Status: both bugs handled, one pull request. Lamp fix in `core/Game.cpp`, `GameView.cpp`, `web/main.js`.
- The haggler bug was already fixed by pull request 403 (`FGame::Advance`); `lamp-and-bag.test.mjs` now guards it.
- Proof of no balance change: robot's 24 sittings end the same; only the random presser's lamp heights differ.
- Picks for the developer: `docs/to-review/lamp-stop.md`.
- Next: merge when checks pass; the coordinator updates the developer's play page.
