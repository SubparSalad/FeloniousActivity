A plant that died in the night could still be promised a harvest by the morning's summary, because the summary's line about the plant was picked at bedtime. Now the summary you wake up to says the plant died.

Found: 2026-12-23
Fixed: 2026-12-23
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/217
Commit: 703beca8dd77
Title: The summary promised a harvest from a plant that had died
Page: browser-runs

## What was broken

```diff
@@ Game.cpp @@
  R.Summary = FSummary();
! WritePlantLine();
  …
  while (Now() < Morning && !R.Economy.bEvicted)
  {
      Advance(…);
  …
          HourPassed();
```

This runs when you go to bed. `WritePlantLine` picks the summary's one sentence about your plant, and it ran before the night had happened. Only then does the `while` loop, which repeats for as long as its test is true, move the clock on an hour at a time until morning. A plant can die in one of those hours, and nothing picked the sentence again. So a plant that was ripe at bedtime was still called ready in the morning, and the news of its death waited a whole day for the next summary.

## What fixed it

```diff
@@ Game.cpp @@
+ if (R.Today.bPlantDied)
+ {
+     // It died in the night. The line from bedtime may promise a harvest, …
+     WritePlantLine();
+ }
  WriteMoneyLine(bPassedOut);
```

`if` runs the lines between the braces only when the thing in the brackets is true. `bPlantDied` is a yes or no note that the game sets when the plant dies, and `//` starts a note for whoever reads the code, which the computer skips. Once the night is over, a death now makes the game pick the sentence a second time, so the summary says what happened. The automated tests check this.
