Nadia's text about weak bud said it was cut too early or too late, whatever had gone wrong with it, so a rough
trim, poor care or a fast dry got the same blame. Now she says it was grown or handled badly. The words that
name each cause are written, and will show once the grow cycle is built.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/249
Commit: 548c29f771a9
Title: Nadia blamed all weak bud on the day it was cut
Page: people-and-words

## What was broken

```diff
@@ DT_Barks.csv @@
- Nadia_LowQuality_01,…"This was cut too early or too late. Either way, it wasn't cut right.",…
```

`LowQuality` names the moment this line answers, and the guide to the story tables says it is for either of the
two lower grades of bud. A grade doesn't say why the bud came out that way, so naming one cause was a guess.

## What fixed it

```diff
@@ DT_Barks.csv @@
+ Nadia_LowQuality_01,…"This was grown badly or handled badly. Either way, it wasn't done right.",…
```

The new words are true whatever the cause was. A line can only blame something the game knows when it picks the
line.
