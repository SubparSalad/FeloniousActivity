# Choices from tidying GitHub (24 December 2026)

While other jobs were building, only safe things were changed. These were held back, or picked without you.

## 1. The loose pages are sorted into folders (done)

Every other job had merged, so the loose pages moved. Only the index, roadmap, status page, content rules and multiplayer page are left loose.

| Folder in `docs/` | What moved into it |
| --- | --- |
| `design` | Progression, crew, rivals, fronts, vehicles, products, street deputy, after the arrest, achievements, mods and cheats |
| `demo` | One-room demo, demo readiness, first ten minutes, people at the door, growing bigger, settings and accessibility |
| `browser` | Mobile game, mobile quality |
| `look` | Visual style (page, sheet and colors) |
| `guides` | Builds and releases |
| `translation` | The translation page, now that folder's front page |

**Picked:** the [multiplayer page](../multiplayer.md) stayed, because open issues link to it.
**Other option:** move it too and fix the links in those issues.

## 2. Finished notes in `docs/resume/` (89 files)

**Picked:** keep them all. Some belong to jobs on hold, and deleting them would save little.
**Other option:** delete the finished jobs' notes. Git keeps the old copies.

## 3. The scripts in `Tools/` (99 files and folders)

**Picked:** don't move them. Checks, GitHub's workflows and every running job call them by path, for little gain.
**Other option:** split them into folders by what they do, such as checking and making.

## 4. Generated pages

The [status page](../status.md) and the [bug hunt](../bug-hunt/README.md) lag until the weekly check on Tuesday 29 December remakes them. Pull requests are not allowed to commit the status page.

## 5. Settings only you can change (optional)

Open the repository on GitHub and click **Settings**, then **General**.

- Under **Features**, untick **Wikis** and **Projects** if you never use them. Their empty tabs disappear.
- Under **Pull Requests**, tick **Automatically delete head branches**. Merged branches then tidy themselves from now on. Old branches stay.
