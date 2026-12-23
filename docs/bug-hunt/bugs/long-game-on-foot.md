In the long game, a simulated player without a car never went out to deliver, although the vehicle design lets them go on foot. Now they take a few orders over on foot each evening, nearest first.

Found: 2026-12-22
Fixed: 2026-12-22
Where: tools
Link: https://github.com/SubparSalad/FeloniousActivity/pull/129
Commit: a2f3a6462adf
Title: Players in the long game couldn't deliver without a car
Page: balance-tools

## What was broken

```diff
@@ LongGame.cpp @@
- double CarRoom() const { return Car == 0 ? 0.0 : …; }

- if (Car == 0 || CarOrders.empty())
```

`CarRoom` says how many doors a simulated player can get to in an evening. `Car == 0` means they own no car, and `? :` picks the answer: no car, no doors. The code that does the run left at once for the same reason. Until a player bought a car, customers had to come to their door, unless a runner took the order.

## What fixed it

```diff
@@ LongGame.cpp @@
+ double RunRoom() … (Quiet() ? 0.0 : World.Get("FootDoors")) …

+ const float Speed = Driven != nullptr ? … : Data.WalkSpeedMps;
```

```diff
@@ long-game.csv @@
+ FootDoors,6,customers,Design,…
```

Without a car a run now has up to `FootDoors` doors, which the table sets to 6, and none while there is talk about the player, which a later fix narrowed to trouble with the police. `!=` means is not, and `nullptr` means there is no car to point at. In that case the run goes at walking speed and nothing gets driven.
