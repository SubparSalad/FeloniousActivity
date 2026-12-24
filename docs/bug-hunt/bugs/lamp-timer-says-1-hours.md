The lamp timer said "1 hours of light" when you turned it down to a single hour. It now says "1 hour of light".

Found: 2026-12-24
Fixed: 2026-12-24
Where: browser prototype
Commit: 4e4ea99d3ca7
Title: The lamp timer said "1 hours of light"
Page: browser-controls

## What was broken

```diff
@@ dialscreen.js @@
-      : `${lit} hours of light, ${24 - lit} of dark`;
```

This line builds the sentence under the timer. `${lit}` drops the number of lit hours into the text. The word after it was always `hours`, even when the number was 1.

## What fixed it

```diff
@@ dialscreen.js @@
+      : `${lit} ${lit === 1 ? 'hour' : 'hours'} of light, ${24 - lit} of dark`;
```

`lit === 1 ? 'hour' : 'hours'` asks a question: is the number exactly 1? If so it takes the word before the colon, and if not the one after it.
