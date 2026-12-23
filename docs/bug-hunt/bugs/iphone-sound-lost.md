On an iPhone, the browser prototype could stay silent after you left the page and came back. Now your next touch starts the sound again.

Found: 2026-12-22
Fixed: 2026-12-22
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/168
Commit: 7eb2b3ff1c3d
Title: The sound was lost when you left the page on an iPhone
Page: browser-controls

## What was broken

```diff
@@ sound.js @@
- hush(quiet) {
    if (!audio) return;
-   if (quiet) audio.suspend();
-   else audio.resume();
  },

@@ main.js @@
- document.addEventListener('pointerdown', () => { … sound.unlock(); }, true);
```

`hush` paused the sound with `suspend` when you left the page, and asked for it back with `resume` when you returned. An iPhone takes a page's sound away when you leave, and often never gives the same one back. A finger also counts for starting sound only as it lifts, and the last line here asked as the finger landed.

## What fixed it

```diff
@@ sound.js @@
+ function wake() {
+   if (!audio) begin();
+   if (audio && audio.state !== 'running') audio.resume().catch(() => {}); …
+ }

+ for (const type of [… 'pointerup', 'touchend', …]) target.addEventListener(type, wake, true);

+ stop() {
    if (!audio) return;
+   audio.close().catch(() => {});
+   audio = null;
+   hum = null;
+   pour = null;
  },
```

The new `stop` runs when you leave the page. It closes the old sound for good and puts `null`, which means nothing, in `audio`. At your next touch, `!audio` means "there is none", so `begin` makes a new one and `resume` asks it to start. The page also listens for the finger lifting, not only landing, so the iPhone accepts the request. An automated test plays this through with a pretend iPhone.
