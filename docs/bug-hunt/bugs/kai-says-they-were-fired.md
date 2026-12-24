In one haggle Kai said "we got fired by the same robot", when the story says laid off. They now say "laid off".

Found: 2026-12-24
Fixed: 2026-12-24
Where: browser prototype
Commit: 4e4ea99d3ca7
Title: Kai said they were fired, not laid off
Page: browser-controls

## What was broken

```diff
@@ DT_Barks.csv @@
- Kai_Haggle_01,Kai,Haggle,Door,… we got fired by the same robot,1,,
```

`DT_Barks.csv` is the table of single lines people say, one per row. Fired means you did something wrong; laid off means the job went away.

## What fixed it

```diff
@@ DT_Barks.csv @@
+ Kai_Haggle_01,Kai,Haggle,Door,… we got laid off by the same robot,1,,
```

Only the row's text changed. Its name at the start, `Kai_Haggle_01`, is how the game finds it, so that stays.
