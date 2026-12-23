Lenny's hiring description said forty years of bus engines, while the lines Lenny says earlier in the story
say thirty. Now both say thirty.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/247
Commit: 21e7d72fbd73
Title: Lenny's years on the buses didn't add up
Page: people-and-words

## What was broken

```diff
@@ DT_CrewHires.csv @@
- Lenny,…"Forty years of bus engines. Good hands, bad back, bad weeks.",…
```

This row holds what the game knows about hiring Lenny, including a short description for the player to read.
Lines in the story tables already counted thirty years, such as a text order where Lenny says "I fixed buses
for thirty years".

## What fixed it

```diff
@@ DT_CrewHires.csv @@
+ Lenny,…"Thirty years of bus engines. Good hands, bad back, bad weeks.",…
```

The description now matches the older lines. When the same fact is written in two places, changing one of them
has to mean looking for the other.
