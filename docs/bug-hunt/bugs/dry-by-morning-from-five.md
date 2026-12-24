From 5 in the afternoon the pot said a harvest cut now would be dry by morning. A ripe one cut then had gone past dry and crumbled by 7. The pot now says it from 7 in the evening.

Found: 2026-12-24
Fixed: 2026-12-24
Where: browser prototype
Commit: f48e1776f459
Title: The pot said "Dry by morning" two hours too early
Page: browser-runs

## What was broken

```diff
@@ Tools/prototype/web/drying.js @@
! export const cutWarning = (hour) => (hour >= 17 || hour < 4 ? 'Wet when cut. Dry by morning' : 'Wet when cut. Cut in the evening');
```

`cutWarning` picks the words on the ripe pot by the hour of the day. A ripe harvest's branches snap about twelve hours after they are hung and crumble about two hours later. Hung at 17:00, that is crumbled by 7:00, when the next day starts.

## What fixed it

```diff
@@ Tools/prototype/web/drying.js @@
+ export const cutWarning = (hour) => (hour >= 19 || hour < 4 ? 'Wet when cut. Dry by morning' : 'Wet when cut. Cut in the evening');
```

A new test in `drying.test.mjs` cuts a ripe plant at the first hour the pot says "Dry by morning", sleeps, and checks that the branches snap. It failed with 17 and passes with 19.
