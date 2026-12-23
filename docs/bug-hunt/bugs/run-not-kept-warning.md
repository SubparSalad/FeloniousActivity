In Safari, and in any browser on an iPhone, the pause screen said "Your run is saved as you play", but the run was gone once the browser was closed, because the game's page is shown inside another one. Now the page says that this browser forgets your run, and how to keep a copy.

Found: 2026-12-22
Fixed: 2026-12-22
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/168
Commit: 7eb2b3ff1c3d
Title: The page promised your run was saved, and an iPhone forgot it
Page: browser-runs

## What was broken

```diff
@@ core.js @@
- lasts: real !== null,
@@ cards.js @@
- <p class="dim small">Your run is saved as you play.</p>
```

`lasts` is the page's answer to "will this run still be here next time?". `real` is the browser's own storage and `null` means there is none, so any browser with storage got a yes. That took "I can write it down" for "it will still be there". Safari throws away what a page inside another site's page has stored as soon as it quits, and the pause screen printed its promise without asking anything.

## What fixed it

```diff
@@ core.js @@
+ function forgetsWhenItQuits() {
+   const { navigator, location } = globalThis;
+   return /^Apple/.test(navigator?.vendor) && Array.from(location?.ancestorOrigins ?? []).some(…);
+ }
  …
+ lasts: real !== null && !forgetsWhenItQuits(),
@@ cards.js @@
+ ${core.storageLasts ? '<p class="dim small">Your run is saved as you play.</p>' : FORGETS}
```

A `function` is a named set of steps, and this new one asks two things: is this one of Apple's browsers, and is the page shown inside a page from another site? `&&` means both must be true. `!` means "not", so `lasts` is now a yes only where there is storage and it isn't the forgetting kind. The pause screen now asks for that answer (`storageLasts`) and uses `? :` to show the promise on a yes, or the warning named `FORGETS` on a no. The title page shows the same warning.
