With the game open in two tabs, **Delete everything** in one used not to last: a new run in the other stored the old sticker book again, with the names in it. The other tab now starts over. With a run on, it first shows that the run was deleted, and reloads at the button.

Found: 2026-12-24
Fixed: 2026-12-24
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/435
Commit: c91188131deb
Title: A second tab brought the deleted sticker book back
Page: browser-runs

## What was broken

```diff
@@ cover.js @@
! window.addEventListener('storage', check); // another tab took the run, or deleted it
```

A `storage` event is the browser telling a tab that another tab changed what is stored. This line only used it to put a card over the game. The tab still held its own copy of the sticker book in memory, and its next run wrote that copy back, so names you had deleted came back.

## What fixed it

```diff
@@ cover.js @@
+ if (deletedElsewhere(event) && shown !== 'deleted') window.location.reload();
```

`reload` opens the page afresh, so nothing held in memory survives it. `deletedElsewhere` asks whether the change was a deletion of everything: it looks for the removal of things the game never removes otherwise, such as the sticker book. If the card that says the run was deleted is up, its button does the same reload, so you get to read the card first.
