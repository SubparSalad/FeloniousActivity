After an arrest, the money investigator ignored everything you spent for the rest of that day.
Spending flags about money from before the arrest, even money you had already settled, could also
turn up again in the next case. Now only what was spent before the investigator hears of the arrest
is set aside. The investigator is switched off until a later stage.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/252
Commit: 6d7f81edf72c
Title: Money spent after an arrest went unnoticed for the rest of the day
Page: money

## What was broken

```diff
@@ InvestigatorModel.cpp @@
  if (Case.CaseNumber != File.CaseNumber)
  {
    …
-   File.UsedThroughDay = Today;
-   File.SettledMinute = 0;
```

This runs when the investigator sees that the case has a new number, which is how they learn of an arrest. `UsedThroughDay` means that days up to this one are dealt with and aren't counted again, so setting it to `Today` wrote off the whole day, including hours that hadn't happened yet. `SettledMinute` remembers that some money is already dealt with while the Cover meter, the game's tally of unexplained spending, still shows it. Setting it to 0 forgot that, so old money could be flagged again.

## What fixed it

```diff
@@ InvestigatorModel.cpp @@
+ if (File.TrailCount > 0 && File.Trail[File.TrailCount - 1].Day == Today)
+ {
+   File.Trail[File.TrailCount - 1].Shown = 0;
+   File.Trail[File.TrailCount - 1].Pay = 0;
+ }
+ File.UsedThroughDay = Today - 1;
+ // The Cover meter still shows that money for a month, and it mustn't come back.
+ File.SettledMinute = std::max<std::int64_t>(File.Minute, 1);
```

The trail is the investigator's list of days, and `TrailCount - 1` is its last line, because counting starts at 0. If that line is today's, what is on it so far is wiped, and today stays open for anything spent later. The arrest is now remembered in `SettledMinute`, so for a month, while nothing new worth a case shows, flags about the old money are taken back out of the case file. An automated test arrests the player, buys three cars the same day and checks that the money counts.
