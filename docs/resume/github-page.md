# Resume: the GitHub front page

**Status (23 December 2026):** made minimal in pull request 312; the quick links came back in the next one. The first freshen-up, from the same day, was too messy and busy for the owner.

**Decided by the owner:** the minimal mock-up, plus "Where it stands" without the colored labels and "Look around". Titles are centered with a line. The banner, the name and "Suspected of everything. Convicted of nothing." stay. Later the same day: a row of quick links back under the name, in plain text. Then "Look around" went again, and Claude was free to add what helps.

**Picked by Claude, easy to change:** "Who's at the door", with a crop of `SourceArt/Characters/Cast/lineup.jpg` as `docs/pictures/at-the-door.webp`. The people aren't in the game yet, and its caption says so: change it when they are. The line that says the game is for adults. the line is GitHub's own thin one under each title. The stage table stays, because the owner liked the percentages. The small print names Claude.

**Done:** `README.md`; `docs/pictures/closet.webp`; the build steps and folder list moved to `CONTRIBUTING.md`, where `Tools/check-docs.py` now looks for the list; the four steps and four screens moved to `Tools/prototype/README.md`.

The roadmap and `Tools/status.py` say "Now", "Later" or "Only planned" in plain words instead of colored labels.

**Open questions for the owner:** the About box and the link preview are only the owner's to set.

**Next 3 actions:** nothing shows the seven label pictures now, so they, their part of `Tools/make-github-pictures.py` and its tests can go in a later clean-up. To take the closet picture again or draw the page like GitHub does, use the scripts in the project's shared files, under `art/github/front-page/`.

**Risks:** the pictures come from Git LFS, so each visit counts against its monthly allowance.
