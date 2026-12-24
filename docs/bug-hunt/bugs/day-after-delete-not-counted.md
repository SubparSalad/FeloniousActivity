With the visitor counter on, pressing **Delete everything**, leaving the page open on the title and starting a run the next day didn't count that day's visit. It does now. The counter is switched off today.

Found: 2026-12-24
Fixed: 2026-12-24
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/435
Commit: c91188131deb
Title: The counter missed the day after Delete everything
Page: browser-runs

## What was broken

```diff
@@ count.js @@
! forget() { if (days) days = 1; },
! if (!on() || now <= days) return;
```

The counter counts a visit when your number of days has gone up. After deleting, the game's own number of days starts again at 1, and the counter also set its memory to 1. The next day the number was 1 again, which is not higher than 1, so `return` left without counting.

## What fixed it

```diff
@@ count.js @@
+ if (deletedOn && dayOf(clock()) > deletedOn) {
+   days = 0;
+   deletedOn = '';
+ }
```

`deletedOn` is the date you pressed **Delete everything**, kept only while the page is open. Once the calendar shows a later date, the counter lowers its memory to 0, so day 1 counts as higher. On the same date it stays at 1, so one day is never counted twice. The mistake was to think a day number alone can tell two days apart.
