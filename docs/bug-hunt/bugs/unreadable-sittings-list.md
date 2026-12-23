One unreadable value in what the browser prototype keeps on your device, its list of sittings, left the page on "Starting…" for good. Now a list that can't be read counts as an empty one, and the page opens.

Found: 2026-12-23
Fixed: 2026-12-23
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/231
Commit: edec5f57c5fc
Title: One damaged value left the page on Starting for good
Page: browser-runs

## What was broken

```diff
@@ core.js @@
- const logIndex = () => JSON.parse(storage.get('logs') ?? '[]');
```

`logIndex` reads the list of your past sittings from the browser's storage, and `??` hands it an empty list to read when nothing is saved. `JSON.parse` turns the saved text back into a list. Given text it can't read, it raises an error, which stops whatever was running. The title page asks for this list while the game is still starting, so the start stopped halfway, before "Starting…" was taken off the screen. Reloading met the same value again.

## What fixed it

```diff
@@ core.js @@
+ function logIndex() {
+   try {
+     const list = JSON.parse(storage.get('logs') ?? '[]');
+     return Array.isArray(list) ? list.filter(…) : [];
+   } catch (error) {
+     return [];
+   }
+ }
```

`try` runs the lines inside it, and if one of them raises an error, `catch` takes over and the page carries on. Text that can't be read now gives `[]`, an empty list. Text that can be read but isn't a list gives the same, and `filter` drops any entry that doesn't look like a sitting. The automated tests try several damaged values.
