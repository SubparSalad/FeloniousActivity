Plumber can no longer text "tuition. 1 days": his reminder names the day instead. These reminders belong to demo version 4, which can't be played yet.

Found: 2026-12-21
Fixed: 2026-12-21
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/59
Commit: aafd9207ba97
Title: Plumber's debt reminder could say "1 days"
Page: people-and-words

## What was broken

```diff
@@ DT_Barks.csv @@
- Plumber_DebtReminder_02,…,tuition. {DaysLeft} days,4,
```

This row is one of Plumber's reminders about money you owe him. A word in curly brackets is a blank that the game fills in, and `{DaysLeft}` is the number of days left to pay. The word after it was always "days", so with one day left the text would read "tuition. 1 days".

## What fixed it

```diff
@@ DT_Barks.csv @@
+ Plumber_DebtReminder_02,…,tuition. day {DebtDueDay},4,
```

`{DebtDueDay}` is the number of the day the money is due. Nothing is being counted any more, so no word has to change with the number. No other line used `{DaysLeft}`, so the same change took it off the story's list of blanks.
