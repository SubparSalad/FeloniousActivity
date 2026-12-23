Shutting the door on a waiting customer no longer gets the green tick and the cheerful sound of a finished step. Neither does losing one who walks away over the price.

Found: 2026-12-23
Fixed: 2026-12-23
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/280
Commit: e12a43b34ca2
Title: A green tick for shutting out a customer
Page: browser-runs

## What was broken

```diff
@@ goals.js @@
- export function stepDone(from, to) {
-   if (!from || !to || from === to) return false;
```

`stepDone` decides whether you finished something when the strip's line changes. It got the line before (`from`) and the line after (`to`), and nothing else. "Weigh an eighth for Kai" followed by "Make rent by Sunday" looks the same whether you sold the eighth or shut the door, so both got the tick.

## What fixed it

```diff
@@ goals.js @@
+ const turnedAway = lastCaller !== 0 && caller !== lastCaller && ui.view.jar.cents <= lastCents;

+ export function stepDone(from, to, turnedAway = false) {
+   if (!from || !to || from === to || turnedAway) return false;
```

The strip now remembers who stood at the door and how much was in the jar. If that customer is gone and there isn't more in the jar, they left without buying, and `turnedAway` is true. `||` means "or": any one of these is reason enough for no tick.
