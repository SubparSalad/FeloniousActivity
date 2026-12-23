A warning has to come before what it warns of, but the police could knock before the inspection notice went up. It happened when the notice was tuned to come on only some mornings instead of every morning: on a morning it didn't come, a knock could, if heat was high enough for one. With heat held that high, and both the notice and the knock at one morning in two, the knock came first in about a third of runs. Now nothing overtakes a warning that is still to come. Today's numbers put the notice up the first morning it can, so nobody would have seen this yet.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/229
Commit: 8b0258970be9
Title: The police could knock before the inspection notice went up
Page: police

## What was broken

```diff
@@ HeatModel.cpp @@
! if (Roll(Heat, Row.ChancePerDay))
  {
      Heat.OnceFired |= Bit;
      OutLevel = Index;
      return Row.Response;
  }
  …
  const FLevelRow& Current = Data.Levels[Level];
  if (!Current.bOnlyOnce && … && Roll(Heat, Current.ChancePerDay))
```

Each morning this picks at most one thing to happen. It looks first for a once-only warning that heat has reached and that hasn't happened yet, such as the inspection notice. `Roll` is the dice, true with the chance it is given. When the notice's roll came up true, `return` ended the picking there. When it came up false, nothing stopped the code from carrying on to the current level's own answer, which can be the police knock.

## What fixed it

```diff
@@ HeatModel.cpp @@
+ if (Row.ChancePerDay > 0.f)
+ {
+     // It didn't come this morning, and it still comes first: no later warning
+     // and no knock may overtake it. A row with no chance at all is switched
+     // off, and holds nothing up.
+     return EResponse::None;
+ }
```

These lines sit right after that roll. If the warning didn't come this morning, `return` leaves with `None`, which means a quiet morning, and the warning gets another turn tomorrow. `> 0.f` means a warning that has been switched off in the table holds nothing up. A new test plays 400 runs with the notice at one morning in two and checks that nothing gets ahead of it.
