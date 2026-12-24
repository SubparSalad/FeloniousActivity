# Resume: speed tests for shops and big saves

Status: everything is built, reviewed and measured (2026-12-24). Opening the pull request; merge when its checks pass.
Decisions: the full-size save is over budget (6 ms average, 12 ms slowest of a 12.5 ms frame); written down in docs/guides/simulation-speed.md.
Decisions: the save speed-up writes the same bytes (checked by a second helper). Next lever, not built: spread saving out or write only what changed.
Done: rows Shops, Save, Load recorded with g++ 15; Fronts/FrontModel has its benchmark; models.csv is in alphabetical order.
Open questions: none.
Next 1: watch the pull request's checks and merge.
Next 2: none after that; close the thread.
Risks: the save plan's work is changing the plugin's save code; if GitHub shows a clash, merge main and record Save and Load again.
