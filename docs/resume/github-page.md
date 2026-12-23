# Resume: freshen up the GitHub page

**Status (23 December 2026):** one pull request, from `claude/project-thread-jlppxm`: the front page, the docs list, roadmap, patch notes page, project status, Contributing, the tools page and the issue forms.

**Decisions:** the name and "Suspected of everything. Convicted of nothing." stay at the top (the owner asked). The browser version leads on every page; Unreal is shown as later. Every page starts with a title, one sentence and the same row of links. Colour comes from label pictures, note boxes and coloured code blocks, because GitHub removes text colours.

**Done:** `README.md`; `docs/pictures/` (banner, seven labels, two pictures of the browser version); `Tools/make-github-pictures.py` and its tests; `Tools/README.md`; `Tools/status.py` draws the new status page.

**Open questions for the owner:** whether pull requests from other people are welcome (the license forbids changing the code). The description and topics in the repository's About box, and the share picture under Settings, General, Social preview: only the owner can set them, and the texts are in the thread.

**Next 3 actions:**
1. After the merge, `docs/status.md` keeps its old look until `python3 Tools/status.py` runs (the weekly checks, Tuesdays).
2. Link the bug hunt's new page, "How each bug was fixed", from the front page once its pull request has merged.
3. Take the front page's pictures again when the browser version changes: the steps are in the project's shared files, under `prototype-checks/front-page/`.

**Risks:** the two PNG pictures on the front page come from Git LFS, so every visit counts against its monthly download allowance. The pull request template still asks for tests in the Unreal editor.
