On the page for playing with friends, **Delete everything** used to say "Everything is deleted" and delete only the friends run, leaving your own run, sticker book, settings and logs on the device. It now deletes all of it, from either page.

Found: 2026-12-24
Fixed: 2026-12-24
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/435
Commit: c91188131deb
Title: Delete everything left your own run behind on the friends page
Page: browser-runs

## What was broken

```diff
@@ settings.js @@
! for (const key of keys) if (key.startsWith(OURS) || key.startsWith('crew/')) localStorage.removeItem(key); …
```

This line deletes what the game keeps: it goes through the names of everything stored for the page and removes the game's. The friends page changes what those functions do, so that a friends run never touches your own. It shows your own run under other names, so the deleting never recognized it. The message said everything was gone when half of it was still there.

## What fixed it

```diff
@@ settings.js @@
+ for (const key of Object.keys(localStorage)) if (OURS.some((start) => key.startsWith(start))) delete localStorage[key];
```

`Object.keys` lists the names exactly as they are stored, and `delete` removes one by that name. The friends page doesn't change either of them, so this line sees every run from both pages. `OURS` is the list of beginnings the game's names have, and `some` asks whether the name starts with any one of them.
