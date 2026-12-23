A line of dialogue about a plant problem that doesn't exist never plays, and the dialogue check should catch it. It only did when the line was the player's first thought on seeing the problem, so advice or a day's summary about a made-up problem passed. Now it holds those lines against the table of plant problems too.

Found: 2026-12-22
Fixed: 2026-12-22
Where: tools
Link: https://github.com/SubparSalad/FeloniousActivity/pull/130
Commit: 7d396f5943c6
Title: Advice about a made-up plant problem passed the dialogue check
Page: checks-and-scripts

## What was broken

```diff
@@ story.py @@
- prefix = "Trouble_"
  …
- if in_table:
-     for row in barks:
-         if row["Situation"].startswith(prefix) and … not in tables[GROW_PROBLEMS].rows:
              problem(row["_where"], f"{row['Situation']} names no row of DT_GrowProblems, so it never plays")
```

Each line of dialogue says which situation it is for, such as `Advice_BudRot`, which is advice about bud rot. This part looked for lines about problems that aren't in the table, but `startswith` only picked out names that begin with `Trouble_`. Advice begins with `Advice_` and a day's summary with `Summary_Trouble_`, so nobody asked about either, and a line about a made-up problem slipped through.

## What fixed it

```diff
@@ story.py @@
+ problems = tables[GROW_PROBLEMS].rows
  …
  for row in barks:
+     for speaker, start, channel, _ in PROBLEM_LINES:
          if start == "Journal_":
              continue  # the grow journal has pages about other things too
+         if … row["Situation"].startswith(start) and … not in problems:
              problem(row["_where"], f"{row['Situation']} names no row of DT_GrowProblems, so it never plays")
```

Now the check looks for all three kinds of problem line: first thought, advice and summary. The list `PROBLEM_LINES` says how each kind begins, so `startswith(start)` now tries `Advice_` and `Summary_Trouble_` as well as `Trouble_`. `not in problems` asks whether the rest of the name, such as `BudRot`, is missing from the table. The journal is skipped, because it has pages about other things too. The table also joined the list of tables whose mistakes this check reports.
