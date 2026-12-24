Heat's report for an hour says the level an hour ago, but reads it after that hour's sales and visitors were counted. So when a sale at the door raises the level, the report shows no change to react to. Nothing reads it yet. Heat arrives with demo version 2 and isn't in the game yet. Fixed by remembering the level each report gave, also in the save.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Commit: 57995cb659cb
Title: The hourly heat report missed changes of level
Page: police

## What was broken

```diff
@@ HeatModel.cpp @@
- Report.PreviousLevel = LevelFor(HeatNow(Heat, Data), Data);
```

Every in-game hour the heat rules hand the game a report with two levels in it, the one before and the one now. If they differ, the game can react. `LevelFor(HeatNow(…))` works out the level for the heat there is at this moment, at the start of the hour's sum. But a sale five minutes ago had already raised that heat. So "before" was already the new level, "now" was the same one, and the report said nothing had changed. In random play about two in five changes were lost this way.

## What fixed it

```diff
@@ HeatModel.cpp @@
+ Report.PreviousLevel = Heat.LastLevel >= 0 && Heat.LastLevel < LevelCountOf(Data) ? Heat.LastLevel : LevelFor(HeatNow(Heat, Data), Data);

+ Heat.LastLevel = Report.Level;
```

The second line writes down the level each report gives, in `LastLevel`. The next report uses that note as "before", so whatever happened in between shows as a change, and shows once. `a ? b : c` means "if a, then b, otherwise c": without a usable note, as in an older save, it still works the level out as it used to.

```diff
@@ HeatSaveSections.cpp @@
+ Out.WriteString(LastLevel, LevelNames[static_cast<std::size_t>(Heat.LastLevel)]);
```

The note goes in the save too. Otherwise closing the game right after a sale would lose the change again.
