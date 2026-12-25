# Resume: the website's tab icon

- Status: drawn, checked in a real Chrome tab, and added to the two private designs' sources. Going live waits on a yes (card sent 25 December 2026).
- Decisions: [docs/to-review/favicon.md](../to-review/favicon.md).
- Files: `Tools/make-favicon.py`, `docs/marketing/favicon/`. The finished set is in project files `website/favicon/`, with `apply.py`, which puts it into a page's folder.
- Next, after a yes: `python3 apply.py ../site .` in `website/favicon/`, then `website/publish.sh <remote> --push`, then look at the tab on the live site.
- Backup from before: project files `website/backups/live-2026-12-25-before-favicon/`.
- Risk: browsers keep old icons for days, so a missing icon may only be the browser's memory.
