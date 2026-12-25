# Resume: the GitHub front page

**Status (25 December 2026):** the owner picked all four suggestions: the website link, the PC game first in "Where it stands", the About box, and AI-made concept art of the closet from the website. [What was picked along the way](../to-review/github-front-page.md).

**Before that (23 December):** made minimal in pull request 312; the quick links came back in the next one. The first freshen-up, from the same day, was too messy and busy for the owner.

**Decided by the owner:** the minimal mock-up, plus "Where it stands" without the colored labels and "Look around". Titles are centered with a line. The banner, the name and "Suspected of everything. Convicted of nothing." stay. Later the same day: a row of quick links back under the name, in plain text. Then "Look around" went again, and Claude was free to add what helps.

**Picked by Claude, easy to change:** "Who's at the door", with a crop of `SourceArt/Characters/Cast/lineup.jpg` as `docs/pictures/at-the-door.webp`. The people aren't in the game yet, and its caption says so: change it when they are. The line that says the game is for adults. the line is GitHub's own thin one under each title. The stage table stays, because the owner liked the percentages. The small print names Claude.

**Done:** `README.md`; `docs/pictures/closet-concept.webp`; the build steps and folder list moved to `CONTRIBUTING.md`, where `Tools/check-docs.py` now looks for the list; the four steps and four screens moved to `Tools/prototype/README.md`.

The roadmap and `Tools/status.py` say "Now", "Later" or "Only planned" in plain words instead of colored labels.

**24 December:** brought up to date (numbers from the script, the week's new touches, the door picture's caption).

**Waiting on the owner:** Claude can't change repository settings from here, so the owner fills in the About box: the gear beside **About** on the front page, then [this line and the website](../to-review/github-front-page.md). The link preview picture is GitHub's own, and only the owner can set another one.

**Next 3 actions:** none. The seven label pictures that nothing showed were taken out on 24 December 2026. To draw the page like GitHub does, use the scripts in the project's shared files, under `art/github/front-page/`.

**Risks:** the pictures come from Git LFS, so each visit counts against its monthly allowance.
