A delivery that was never made could stay on the road for good. Its customer gives up an hour after they stopped expecting you, but the rules only noticed when the clock stood on that exact minute. A game loaded with the clock already past it never gave the delivery up, so that customer couldn't be brought anything again. No player could meet this: driving belongs to a later update and isn't in the game yet.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Commit: 9e481335c1ab
Title: A missed delivery could wait forever
Page: people-and-words

## What was broken

```diff
@@ RoadModel.cpp @@
- const bool bGaveUp = Next == Delivery.Until + Data.Rules.LateMinutes + 1;
```

This runs through the deliveries whenever the road's clock moves. `Next` is the minute the clock has reached, and the right side is the minute the customer gives up. `==` means "is exactly the same as". If the clock ever went past that minute without stopping on it, the answer was no, and it stayed no for good.

The cause was an assumption: that the clock always stops on every minute that matters. It does while you play. It doesn't have to after loading.

## What fixed it

```diff
@@ RoadModel.cpp @@
+ const bool bGaveUp = Next >= Delivery.Until + Data.Rules.LateMinutes + 1;
```

`>=` means "is the same as or later than". A minute that was passed now counts too, so the delivery is given up at the next look. Asking "is it time yet, or past it?" is safer than "is it exactly time?" wherever a clock can jump.
