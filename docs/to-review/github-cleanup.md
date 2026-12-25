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

# Choices from bringing GitHub up to date (25 December 2026)

## 6. Friends in the demo, now that the browser game is closed

On 23 December you said friends belong in the demo, and that was being built in the browser game. In Unreal, co-op was planned for stage 3.

**Picked:** leave the Unreal plan as it is. Version one is solo, and every feature still passes the two-player test, so friends can be switched on later.
**Other option:** bring joining a friend's game forward, into the Unreal demo. It would make version one longer.

## 7. The browser game's pages

**Picked:** keep them all, each marked closed at the top. The rules, prices and tests in them still count for the PC game.
**Other option:** move them into one folder of their own. Many links would change, for little gain.

## 8. The folders

**Picked:** move nothing this time. The pages were sorted on 24 December, and every one of them is found from [the list of all docs](../README.md).
**Other option:** the bigger moves in 2 and 3 above.

## 9. The status page and the bug hunt, four days early

**Picked:** remade them now instead of on Tuesday, because you asked for everything up to date and no other job was running. Tuesday's check still runs.
**Other option:** leave them to the weekly check, as usual.

## 10. The front page

**Picked:** not touched, as you asked. Its table still says 95% for the first stage and the status page now says 100%. The weekly check changes that one number on Tuesday 29 December.
**Other option:** change the number now.

## 11. AI-made sounds, pictures and models

**Picked:** only a list of them is here ([made, and waiting](../../SourceArt/README.md#made-and-waiting-outside-this-repository)). The files stay in the project's private files, because this repository is public.
**Other option:** make the repository private, then add them.
