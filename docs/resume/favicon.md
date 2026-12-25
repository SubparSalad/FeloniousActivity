# Resume: the website's tab icon

- Status: live at feloniousactivity.com since 25 December 2026, after a yes on a card. Also in the two private designs' sources.
- Decisions: [docs/to-review/favicon.md](../to-review/favicon.md).
- Files: `Tools/make-favicon.py`, `docs/marketing/favicon/`. The finished set is in project files `website/favicon/`, with `apply.py`, which puts it into a page's folder.
- To change it: change the script, run it with `--set`, copy `Saved/Favicon/` over the icon files in project files `website/site/`, then `website/publish.sh <remote> --push`.
- Backup from before: project files `website/backups/live-2026-12-25-before-favicon/`.
- Risk: browsers keep old icons for days, so a missing icon may only be the browser's memory.
