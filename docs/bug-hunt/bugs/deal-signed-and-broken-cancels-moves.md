A rival crew shows a sign the day before each move. Signing the "keep to your side" deal called that move off for good, and nothing stopped you from breaking the deal a minute later and signing again at the next sign. In twelve weeks of that, none of their moves landed, and it cost no money. Now a deal only puts the move aside: keep the deal for its whole term and it's forgotten, break it and the move is on again, at its hour or at once, and once that hour has come they won't sign anything new until it has landed. These are the rivals of stage 3, which aren't in the game yet.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/239
Commit: f5e9ab28cf82
Title: Signing a deal and breaking it cancelled every rival move
Page: money

## What was broken

```diff
@@ RivalModel.cpp @@
  EResult SignDeal(…)

-     Rivals.Pending = FPending(); // whatever they had planned for tomorrow is off
```

A rival crew's next move waits in a slot called `Pending`, and `FPending()` is an empty one. So signing a deal threw the planned move away for good. Breaking the deal a minute later brought nothing back, because nothing was left to bring. The code assumed that whoever signs a deal means to keep it.

## What fixed it

```diff
@@ RivalModel.cpp @@
+ const bool bPending = … != EMove::Count && !Rivals.Deal.bOn; …

+ if (How != EEvent::DealBroken || bByThem)
+ {
+     Rivals.Pending = FPending();
+ }

+ if (… != EMove::Count && Rivals.Pending.At <= Rivals.Minute)
+ {
+     return EResult::NotNow;
+ }
```

Signing now leaves the move in `Pending`. `EMove::Count` stands for "no move", so `bPending` now means a move is waiting and no deal is holding it back (`!=` means "is not", `!` means "not", `&&` means "and" and `||` means "or"). When a deal ends, the move is forgotten unless you were the one who broke it. And once a waiting move's hour has come, signing answers `NotNow` until it has landed. A later change in the same pull request also forgets the move when a deal that renews itself has been kept for a whole term.
