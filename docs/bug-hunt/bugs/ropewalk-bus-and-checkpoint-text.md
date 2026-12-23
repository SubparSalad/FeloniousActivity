The Ropewalk bus stop's description said a checkpoint also stops the bus, but the travel table says the bus is
never stopped at one. Now the description says so too. The bus and the checkpoint come with a later update.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/247
Commit: 21e7d72fbd73
Title: The bus stop's description got the checkpoint backwards
Page: people-and-words

## What was broken

```diff
@@ DT_Places.csv @@
- BusStop_Ropewalk,…"The bus over the bridge, which a checkpoint also stops.",
```

This is the description of the bus stop. The table of ways to travel, `DT_TravelModes`, has a yes or no column
for being stopped at a checkpoint, and for the bus it says `False`, which means no.

## What fixed it

```diff
@@ DT_Places.csv @@
+ BusStop_Ropewalk,…"The bus over the bridge, which a checkpoint never stops.",
```

One word changed, from "also" to "never". The description now agrees with the travel table.
