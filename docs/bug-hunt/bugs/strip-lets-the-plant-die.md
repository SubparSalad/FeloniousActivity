Somebody who did only what the line at the top said lost their first plant within the week. After the first watering
the line never spoke of the plant again, so it dried out while the line talked about texts, rent and bed. Now the line
speaks up once the leaves hang, and once the buds are past their best.

Found: 2026-12-23
Fixed: 2026-12-24
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/388
Commit: 64e1b285d65d
Title: Following the line at the top lost the plant
Page: browser-controls

## What was broken

```diff
@@ goals.js @@
  const lesson = lessonGoal(view);
  if (lesson) return lesson;
```

`nextGoal` makes the line at the top. It asks one question after another and stops at the first that gives an answer.
None of the questions after the first watering looked at the plant. That was on purpose, because reading the plant is
the skill of the game, but it left out the player who trusts the line and nothing else: their plant hung on day 4 and
the line said nothing.

## What fixed it

```diff
@@ goals.js @@
+  const rescue = rescueGoal(view, page, goal);
+  if (rescue) return rescue;
+
  const lesson = lessonGoal(view);
  if (lesson) return lesson;
```

`rescueGoal` is one more question, asked after customers, texts and bags and before everything that can wait. It
answers in two cases only:

```diff
@@ goals.js @@
+  if (pot.soilLook === 'pale' && pot.droop >= HANGS) {
+    if (page.held === 'can') return goal('wilt', 'Pour until the soil turns dark', 'closet', 'pot');
+    return goal('wilt', 'The leaves hang. Fetch the watering can', page.canAt, 'can');
+  }
+  return pot.harvest === 'late' ? goal('late', 'The buds are past their best. Harvest', 'closet', 'pot') : null;
```

`droop` says how far the leaves hang, from 0 (up) to 1 (all the way down), and `HANGS` is 0.3, where anybody can see
it. The soil has to be pale as well, because leaves also hang from too much water, and more water would make that worse.
Both lines come late on purpose: the plant has already lost some of its harvest, so reading it yourself is still better.
