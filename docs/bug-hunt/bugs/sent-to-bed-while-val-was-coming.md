After saying yes to Val, a quiet evening lit the mattress and said there was nothing left to do, though she was due an hour later. Lying down lost the visit without a warning. Found by the review of the change that added her, before it merged.

Found: 2026-12-24
Fixed: 2026-12-24
Where: browser prototype
Commit: dba387326111
Title: The game sent you to bed while Val was on her way
Page: browser-runs

## What was broken

```diff
@@ core/Game.cpp @@
-     return bPotsAreFine && bNoOrders && bTextsAreOver && Unread() == 0 && !R.bNaming && !Held(SeatSim::EThing::Trim);
```

This decides that nothing in the room needs you, which is what lights the mattress. It looks at the plants, the orders and your texts. Val's visit isn't an order, so it counted for nothing.

## What fixed it

```diff
@@ core/Game.cpp @@
+     return bPotsAreFine && bNoOrders && !ValExpected() && bTextsAreOver && Unread() == 0 && !R.bNaming && !Held(SeatSim::EThing::Trim);
```

`ValExpected()` is true from your yes until she leaves. `!` means "not", so while she's expected the answer is no. The mattress also names her now in its warning about who's coming.
