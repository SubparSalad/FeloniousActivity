# Resume: the city block around the demo room

Status: paused 26 December 2026 (usage limit). Pushed to branch claude/city-block, no pull request yet.
Decisions: docs/to-review/city-block.md. Street from docs/level/street-layout.csv, extras in docs/level/city-block.csv.
Done: C++ built clean; L_TallowStreet built (1258 rows) and hung on L_Studio; repository checks of the C++ rules passed.
Not done: the walk test's result and pictures are unread (Saved/Screenshots/CityBlock); the Opus review was stopped before reporting.
Next: 1. run and read CityBlockPlayTest.cpp (command at its top, -CityShots), then FeloniousActivity.Studio.
2. Opus review of the game logic. 3. Pull request, merge (d must allow it on the PC), walk steps for d.
Open questions: none.
Risks: the level is not walk-tested. If the sky or asset job changes L_Studio, rerun Tools/build-city-block.py.
