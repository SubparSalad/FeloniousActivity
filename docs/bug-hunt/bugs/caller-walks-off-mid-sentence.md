When a deal fell through at the door, the caller turned and left about two seconds later, while their line about why was still being read. It looked as if they just vanished. Now they stand there until the line has been said.

Found: 2026-12-23
Fixed: 2026-12-24
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/421
Commit: afc7220de905
Title: A caller you turned down left in the middle of their sentence
Page: browser-controls

## What was broken

```diff
@@ callerscript.js @@
- return [{ head: 'letdown1', ms: 170 }, { head: 'letdown2', body: 'slump', ms: 900, key: true }, ...walkOff()];
```

This is the list of what somebody does when there is no deal: make a disappointed face for 0.9 seconds, then walk off. `ms` is thousandths of a second. It didn't know how long their line was, and the longest takes about 7 seconds to say.

## What fixed it

```diff
@@ callerscript.js @@
+ if (how === 'WalkedAway') return [{ head: 'letdown1', ms: 170 }, { head: 'letdown2', ms: 900, key: true, hear: true }, { body: 'slump', ms: 460, key: true }, ...walkOff()];
@@ callerstage.js @@
+ function heard() {
+   if (!held || said < owed) return;
+   clearTimeout(stepTimer);
+   stepTimer = setTimeout(next, Math.max(held, quietAt - performance.now()));
```

`hear: true` marks the step that has to wait. `said` counts the lines that have come up at the top of the screen, and `owed` is the count at which this person's own lines are all up. `quietAt` is the moment their mouth will stop. Until both have happened, the next step (slump, then walk) isn't started. The slump moved after the talking, so it reads as turning to go.
