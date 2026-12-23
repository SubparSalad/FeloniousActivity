After the main save file was damaged, changes from the lost save could slip into the new one on a later start, so a bag you had sold might turn up again. It only happened when another program kept hold of the save files while you played on. Now new changes are numbered after the leftover ones, so the leftovers are never used.

Found: 2026-12-22
Fixed: 2026-12-22
Where: saves
Link: https://github.com/SubparSalad/FeloniousActivity/pull/108
Commit: 4c3e7c09b194
Title: A bag you had sold could come back after a damaged save
Page: saves-damaged

## What was broken

```diff
@@ SaveStore.cpp @@
- if (Record.Sequence != Sequence + 1)
  {
      …
      Report.Notes.push_back("The newest changes couldn't be used because the main save file …");
-     break;
  }
```

The journal lists every change since the main file was written, each numbered one higher than the last. With the main file damaged, the game fell back to the older spare, saw that the next change in the journal skipped some numbers, and rightly used none of them. But `break` left the loop right there, so the game forgot how high those numbers went and numbered new changes from the spare's count again. If another program held the files, the old journal couldn't be emptied, and at a later start an old change could carry exactly the number that came next.

## What fixed it

```diff
@@ SaveStore.cpp @@
+ if (LeftOut > 0 || Record.Sequence != Sequence + 1)
  {
      …
+     LeftOut = std::max(LeftOut, Record.Sequence);
+     continue;
  }
  …
+ Sequence = std::max(Sequence, LeftOut);
```

`continue` moves on to the next change instead of leaving the loop, so the leftovers are read but never used, and `LeftOut` keeps the highest number among them. `std::max` picks the bigger of two numbers, and the last line moves the save's count past the leftovers. New changes now get numbers none of them has, so an old change can never pass for the next one.
