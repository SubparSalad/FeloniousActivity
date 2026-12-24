# Choices from tidying GitHub (24 December 2026)

While other jobs were building, only safe things were changed. These were held back, or picked without you.

## 1. Sort the loose pages into folders: when nothing else is running

`docs/` has 29 loose pages, and their names are written out in more than 450 places. Moving them now would break open work.

**Picked:** do it at the end of a round, with no pull request open, in one script-made change that the docs check verifies.

| Folder | What moves into it |
| --- | --- |
| A `design` folder | The later-game designs: progression, crew, rivals, fronts, vehicles, products, street deputy, after the arrest |
| A `demo` folder | One-room demo, demo readiness, first ten minutes, people at the door, growing bigger |
| A `browser` folder | Mobile game, mobile quality |
| A `look` folder | Visual style (page, sheet and colors) |
| stays in `docs/` | The index, roadmap, status, content rules |
| stays in `docs/` until placed | Multiplayer, achievements, settings, translation, mods and cheats, builds and releases |

**Other option:** leave them where they are. The [index](../README.md) already finds every page.

## 2. Finished notes in `docs/resume/` (89 files)

**Picked:** leave them for now, then delete the finished jobs' notes in the same quiet change. Git keeps the old copies.
**Other option:** move them to a `done` folder inside it.

## 3. The scripts in `Tools/` (99 files and folders)

**Picked:** don't move them. Checks, GitHub's workflows and every running job call them by path, for little gain.
**Other option:** split them into folders by what they do, such as checking and making, in the same quiet change.

## 4. Generated pages

The [status page](../status.md) and the [bug hunt](../bug-hunt/README.md) lag until the weekly check on Tuesday 29 December remakes them. Pull requests are not allowed to commit the status page.

## 5. Settings only you can change (optional)

Open the repository on GitHub and click **Settings**, then **General**.

- Under **Features**, untick **Wikis** and **Projects** if you never use them. Their empty tabs disappear.
- Under **Pull Requests**, tick **Automatically delete head branches**. Merged branches then tidy themselves from now on. Old branches stay.
