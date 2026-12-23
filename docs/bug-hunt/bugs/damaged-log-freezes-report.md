A damaged playtest log could freeze the report, because one line with a clock years out of place set the replay playing day after day towards it, for as long as the cash jar could pay the rent. Damaged supplies in a log were also passed over without a word. Now a line like that is named and left out, and a log whose starting clock or supplies can't be right is refused with the reason.

Found: 2026-12-22
Fixed: 2026-12-22
Where: tools
Link: https://github.com/SubparSalad/FeloniousActivity/pull/114
Commit: 97f129ff75f4
Title: A damaged playtest log could freeze the report
Page: balance-tools

## What was broken

```diff
@@ SessionLog.cpp @@
! Log.Lines.push_back(std::move(Line));
```

This part reads a tester's log a line at a time, and `push_back` adds the line to the list the replay will play. Every line carries the time it happened, and nothing asked whether that time was believable. The replay runs the texts and the rent forward to the latest of those times, a day at a time, and stops early only if the player is evicted. So one damaged number added days nobody had played, and with enough cash in the jar it could go on for thousands of years.

```diff
@@ SessionReplay.h @@
- if (const SaveSim::FSection* Supplies = Find(SaveSim::Section::Supplies))
  {
-     SaveSim::ReadSupplies(*Supplies, R.Supplies, Why);
  }
```

`ReadSupplies` answers yes or no: whether it could read the seeds and items saved in the log. This code never looked at the answer, so damaged supplies were dropped and the replay carried on without them.

## What fixed it

```diff
@@ SessionLog.cpp @@
+ … FromStart = … Line.GameMinute - Log.Lines.front().GameMinute;
+ if (Line.RealMs > MostRealMs || FromStart > MostGameMinutes || …)
+ {
+     Log.Problems.push_back("line " … too far from the start … ");
+     continue;
+ }
```

`FromStart` is how far this line's game clock is from the first line's, and `||` means or. A line past a month of real time, or more than a year of game time from the start, is reported, and `continue` skips to the next one. The first line has a check of its own, since the others are measured from it.

```diff
@@ SessionReplay.h @@
+ if (Supplies && !SaveSim::ReadSupplies(*Supplies, R.Supplies, Why))
+ {
+     R.Problems.push_back(Why);
+     return false;
  }
```

Now the answer counts. `&&` means and, and `!` means not. So when the log has supplies and they can't be read, the reason goes on the list of problems and `return false` gives up on the replay.
