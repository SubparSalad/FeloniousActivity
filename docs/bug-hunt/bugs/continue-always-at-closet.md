A run you came back to always opened at the closet, even with somebody waiting at the door in the middle of a haggle, or with buds on the scale. Now Continue opens at the door when it stands open with somebody there, and at the table when buds are on the scale.

Found: 2026-12-23
Fixed: 2026-12-23
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/217
Commit: 703beca8dd77
Title: A continued run always opened at the closet
Page: browser-runs

## What was broken

```diff
@@ main.js @@
- room.goTo('closet', true);
```

This line is in `start`, the code that opens a run, whether it is new, continued or pasted in. `room.goTo` turns your view to one of the four places, and `true` means at once, without sliding there. The place was written in as `'closet'`, so what you had been doing made no difference.

## What fixed it

```diff
@@ main.js @@
+ const at = … view.door.open && view.door.caller ? 'door' : … view.scale.reading > 0 ? 'table' : 'closet';
+ room.goTo(at, true);
```

Now the run itself picks the place. `a ? b : c` reads as "if a, then b, otherwise c", and `&&` means "and". With the door open and somebody there, you are at the door. If not, but the scale reads more than 0, there are buds on it, so you are at the table. Otherwise it is the closet, as before.
