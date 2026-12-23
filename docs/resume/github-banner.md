# Resume: the banner on the GitHub page

**Status (23 December 2026):** the new banner is merged (pull request 282). The owner likes it "a million times better", but the two fingers looked weird without a hand. A second pull request, from the same branch, draws the whole hand and lowers the light.

**Decisions:** the lit 3D scene is on the page, dark and dreary, with a whole hand. A flat drawing and an ink print are the runners-up, and bent slats without a hand were tried: [to review](../to-review/github-banner.md). The name and its line on the page stay as they are. The store art and the logo are unchanged.

**Done:** `Tools/draw-banner.py` (needs Blender 5); `docs/pictures/banner.webp` and `banner-narrow.webp` for phones; `SourceArt/Marketing/GitHub/share-background.jpg`; the link preview from `Tools/make-github-pictures.py --share`; tests.

**Open questions for the owner:** the link preview has to be uploaded by hand under Settings, General, Social preview.

**Next 3 actions:** none after the merge, unless the owner picks another version.

**Risks:** the banner comes from Git LFS, so each visit counts against its monthly allowance.
