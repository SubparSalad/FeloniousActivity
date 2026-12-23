The settings plan offered a day of 15, 22 or 30 real minutes, but the full demo's rules make a day 24 minutes,
so the length it starts with wasn't one of the choices. Now the choices are 15, 24 or 30. Picking a day length
isn't built yet.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/247
Commit: 21e7d72fbd73
Title: The day-length choices left out the full demo's own day
Page: people-and-words

## What was broken

```diff
@@ settings-and-accessibility.md @@
- | Day length | 15, 22 or 30 real minutes |…
@@ DT_ScreenText.csv @@
- Pace_Minutes,…15 or 22 or 30. Always more than one.
```

These lines are the settings plan and the note beside the words for a day length, and both listed 22. The rules
table `DT_GameRules` gives the full demo a day of 24 minutes, so no choice matched the day a full demo player would start with.

## What fixed it

```diff
@@ settings-and-accessibility.md @@
+ | Day length | 15, 24 or 30 real minutes |…
@@ DT_ScreenText.csv @@
+ Pace_Minutes,…15 or 24 or 30. Always more than one.
```

The middle choice is now 24 in both places, the same number the rules table holds. A list of choices that
repeats a number from somewhere else has to be checked against it.
