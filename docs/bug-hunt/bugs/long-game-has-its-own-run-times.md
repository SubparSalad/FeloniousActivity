The balance tool that plays months of the game kept its own figures for how long it takes to park and to talk at a customer's door. It now reads both from the game's tables, so changing a table changes what the tool measures. The game has no figure for stopping on foot, so the tool keeps its old 12 seconds for that in its own list.

Found: 2026-12-23
Fixed: 2026-12-24
Where: tools
Link: https://github.com/SubparSalad/FeloniousActivity/pull/419
Commit: 4d43c5e5a164
Title: The long game kept its own parking and door talk times
Page: balance-tools

## What was broken

```diff
@@ LongGame.cpp @@
- const double Seconds = Leg / static_cast<double>(Speed) + 12.0;
```

This works out how long one leg of a delivery run takes: the distance divided by the speed, plus time lost stopping. The `12.0` is typed straight into the code. The game's vehicle table, `DT_Vehicles.csv`, has its own `ParkSeconds` column, and nothing connected the two. The talk at the door was the same story: the tool read a `TalkSeconds` from its own list, not the one in `DT_RoadRules.csv`.

## What fixed it

```diff
@@ LongGame.cpp @@
+ const double Stop = Driven != nullptr ? static_cast<double>(Data.Vehicles[Driven->Row].ParkSeconds) : World.Get("FootStopSeconds");
+ const double Seconds = Leg / static_cast<double>(Speed) + Stop;
```

`Driven` is the vehicle being used, and `nullptr` means there isn't one. The `?` and `:` read as "if there is a vehicle, take its `ParkSeconds` from the table, otherwise take the walking figure". The talk time is now read as `Data.Rules.TalkSeconds`, the same value the game uses. The car's 12 and the talk's 20 are what the tool had before, so its report came out identical.
