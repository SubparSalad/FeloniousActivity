The goal strip said "Nobody's due. Look around, or bed", which isn't a sentence. It now says "Look around, or go to bed".

Found: 2026-12-24
Fixed: 2026-12-24
Where: browser prototype
Commit: 4e4ea99d3ca7
Title: "Look around, or bed" wasn't a sentence
Page: browser-controls

## What was broken

```diff
@@ goals.js @@
-  … waiting ? "Nobody's due. Look around, or bed" : 'Nothing left today. Go to bed', …
```

This line picks one of two hints. `waiting ? a : b` means: if something is still drying, show `a`, otherwise `b`. The first had lost its verb.

## What fixed it

```diff
@@ goals.js @@
+  … waiting ? "Nobody's due. Look around, or go to bed" : 'Nothing left today. Go to bed', …
```

`go to` was added. The first text sits in double quotes because it holds an apostrophe, which would end a single-quoted text early.
