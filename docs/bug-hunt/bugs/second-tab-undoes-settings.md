With the game open in two tabs, changing any setting in one wrote that tab's whole old list of settings over what the
other had just changed, so a setting you had switched off came back on. Now a tab writes only what you changed in it.

Found: 2026-12-23
Fixed: 2026-12-23
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/284
Commit: 161892541c98
Title: A second tab undid your settings
Page: browser-controls

## What was broken

```diff
@@ settings.js @@
-   const keep = () => store.write(KEY, { values, uses });
```

`keep` saves the settings in the browser's storage, where every tab of the game reads and writes the same list. It
wrote `values`, this tab's own copy from when it was opened. A tab open since before you switched something off
still held the old answer, and put it back the next time it saved anything at all.

## What fixed it

```diff
@@ settings.js @@
+   const keep = (changed = {}) => {
+     const now = store.read(KEY) || {};
+     store.write(KEY, { values: { ...values, ...now.values, ...changed }, uses: { ...now.uses, ...uses } });
+   };
+       keep({ [key]: value });
```

It reads what is stored first, then lays three lists on top of each other: this tab's copy, then the stored one, then
only what was just changed. `...` pours one list into another, and the last one wins. So another tab's change stays,
and your newest change still counts.
