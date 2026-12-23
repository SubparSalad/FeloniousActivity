In the browser prototype, "Copy the save" copied nothing if you pressed it before Continue, and still said "Copied". A save that a message app had broken into lines would not open, and "Copy the report", pressed too soon, copied the words "Working it out…". Now the save is copied even before Continue, a broken-up save opens, and the report button waits for the report.

Found: 2026-12-22
Fixed: 2026-12-22
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/153
Commit: e7c96633f15d
Title: Copy the save copied nothing, yet said Copied
Page: browser-runs

## What was broken

```diff
@@ core.js @@
- exportSave: () => numbers.join(ask('save').save, playing),
- importSave: (text) => open(String(text).trim()),
```

```diff
@@ cards.js @@
- copy: (button) => copyText(at('report').textContent, button, at('report')),
```

`exportSave` gives "Copy the save" its text by asking the running game for its save. Before you press Continue no game is running yet, so the text was empty, and copying empty text counts as working. `importSave` opens a pasted save. `trim` only cuts spaces and line breaks off the two ends, so one in the middle stayed and spoiled the save. The report button copied whatever the box showed at that moment.

## What fixed it

```diff
@@ core.js @@
+ exportSave() {
+   const { save } = ask('save');
+   return save ? numbers.join(save, playing) : storage.get('save') ?? '';
+ },
+ importSave: (text) => open(String(text).replace(/\s+/g, '')),
```

```diff
@@ cards.js @@
+ at('copy').disabled = true; // until there is something to copy
  …
+ at('copy').disabled = !report;
```

With no game running, `exportSave` now takes the save stored on the device, the one Continue would open. `a ? b : c` reads as "if a, then b, otherwise c", and `??` means "if there is nothing there, use this instead". `replace(/\s+/g, '')` removes every space and line break, wherever it sits. The report button is switched off (`disabled`) until there is a report to copy.
