Two different lines were both named `Plumber_Buyback_01`, one among the repeating texts and one in a story
scene, so anything that looked a line up by name alone could have found the wrong one. Now the scene's line is
called `Plumber_Buyback_04`.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/247
Commit: 21e7d72fbd73
Title: Two of Plumber's lines shared one name
Page: people-and-words

## What was broken

```diff
@@ DT_StoryScenes.csv @@
- Plumber_Buyback_01,Plumber_Buyback,…
```

The first cell of a row is its name, and the table of repeating lines, `DT_Barks`, already had a
`Plumber_Buyback_01`. The check for repeated names looks at one table at a time, so it didn't see two tables
using the same one.

## What fixed it

```diff
@@ DT_StoryScenes.csv @@
+ Plumber_Buyback_04,Plumber_Buyback,…
```

The scene's line got the next free number, since 02 and 03 were taken. Only the name changed, and the words
stayed the same.
