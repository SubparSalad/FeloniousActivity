When the device's storage filled up while you played, what no longer fit was kept only in the page's memory and was lost once the page closed, while the pause screen still said "Your run is saved as you play". Now the logs of older sittings make room for the run, oldest first. Where even that isn't enough, the pause and title screens say the run won't be kept and how to keep a copy.

Found: 2026-12-23
Fixed: 2026-12-23
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/231
Commit: edec5f57c5fc
Title: Full storage lost progress while the page said your run was saved
Page: browser-runs

## What was broken

```diff
@@ core.js @@
  set(name, value) {
    if (real) {
      try {
        real.setItem(KEY + name, value);
        …
      } catch (error) {
-       // Full: keep it for as long as the page is open.
      }
    }
!   memory.set(name, value);
```

```diff
@@ core.js @@
- lasts: real !== null && !forgetsWhenItQuits(),
  …
- storageLasts: storage.lasts,
```

`set` writes one thing to the device. When the device refused because it was full, it tucked the thing into `memory`, which empties when the page closes, and told nobody. `lasts`, the page's answer to "will my run still be here later?", was worked out once, as the page opened. So the pause screen went on promising that the run was saved.

## What fixed it

```diff
@@ core.js @@
  set(name, value) {
+   let full = false;
    …
+       return true;
      } catch (error) {
+       full = isFull(error); …
    …
+   return !full;
```

```diff
@@ core.js @@
+ const put = (name, text) => {
+   while (!storage.set(name, text())) {
+     const oldest = others.findIndex((entry) => !storage.waits(`log.${entry.id}`));
+     if (oldest < 0) break;
+     storage.remove(`log.${others.splice(oldest, 1)[0].id}`);
+   }
+ };
```

```diff
@@ core.js @@
+ lasts: (name) => !forgets && !memory.has(name),
  …
+ get storageLasts() { return storage.lasts('save'); }, // false too once storage is too full for the run
```

`set` now answers `false` when the device is full, because `!` means "not" and `full` is yes only then. `put` is new. `while` repeats for as long as there is no room for the write. Each round finds the oldest session log the device really holds, deletes it and tries again, and `break` stops when none is left. `lasts` is now asked again every time, so the pause and title screens can warn you when the run is only in memory.
