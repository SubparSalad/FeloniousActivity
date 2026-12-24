The dialogue check (`Tools/story.py`) passed a line about a plant problem that doesn't exist, such as a made-up `Trouble_` line, when the line was on the wrong channel for its kind, so it never played and nobody was told. A wrong speaker got through the same way. The check now names the line, whoever says it and on whatever channel. Grow journal lines are still left alone, because the journal has pages about other things.

Found: 2026-12-23
Fixed: 2026-12-24
Where: tools
Link: https://github.com/SubparSalad/FeloniousActivity/pull/417
Commit: e0156a35ba82
Title: A made-up plant problem passed the dialogue check on the wrong channel
Page: checks-and-scripts

## What was broken

```diff
@@ story.py @@
- if (row["Speaker"], row["Channel"]) == (speaker, channel) and row["Situation"].startswith(start) and row["Situation"][len(start):] not in problems:
```

Every line of dialogue names a speaker, a channel (a thought, a text and so on) and a situation, such as `Trouble_BudRot`. The part after `Trouble_` has to be a plant problem from the table. The check only asked about that when the speaker and the channel were already the expected ones. `and` means every part has to be true, so a `Trouble_Aphids` line sent as a text was never looked at.

## What fixed it

```diff
@@ story.py @@
+ starts = {start for _, start, _, _ in PROBLEM_LINES} - {"Journal_"}  # a set, so "Advice_" is tried once
  for row in barks:
+     for start in starts:
+         if row["Situation"].startswith(start) and row["Situation"][len(start):] not in problems:
```

Now only the situation decides. `starts` collects the beginnings that always mean a plant problem (`Trouble_`, `Advice_`, `Summary_Trouble_`). The curly brackets make a set, which keeps one copy of each, so a line is named once. Who says it and how no longer matter.
