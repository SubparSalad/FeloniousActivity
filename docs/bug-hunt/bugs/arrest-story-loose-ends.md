The arrest story could tell you your room had been searched after an arrest with no search, or have your neighbor act as if she had done all this before, right after doing it for the first time. Those scenes now check what really happened, and a few smaller slips are fixed with them. Arrests belong to a later version, which can't be played yet.

Found: 2026-12-22
Fixed: 2026-12-22
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/171
Commit: ec43ba24ffd6
Title: The arrest story told you things that had not happened
Page: police

## What was broken

```diff
@@ DT_CaughtScenes.csv @@
- Home_Searched_01,…,Custody.Home.Arrived,Case.Has.SearchRecord,…
- Doreen_NotesAgain_01,…,Custody.Week.DoreenKnows,Arrest.Again,…
```

Each row of this table is a line of the story. On the first line of a scene, two columns say when it may play: the moment that starts it, and then a condition. `Case.Has.SearchRecord` asks whether your case file holds the record of a search. The file can still hold one from an earlier day, so a later arrest with no search could still have you describing your searched room.

`Arrest.Again` asks only whether you've been arrested before. Your neighbor's repeat visit asked nothing else. If things between the two of you had changed since last time, you got her first visit for how things are now, and then the repeat straight after it.

## What fixed it

```diff
@@ DT_CaughtScenes.csv @@
+ Home_Searched_01,…,Custody.Home.Arrived,Arrest.Searched,…
+ Doreen_NotesAgain_01,…,Custody.Week.DoreenKnows,Doreen.NotesGiven,…
```

`Arrest.Searched` is true only if the police searched the room at this arrest. `Doreen.NotesGiven` is true only if her first visit for how things stand now already played at an earlier arrest. Each first visit plays once, so you now get one or the other. The same change lets the first check-in scene play at every arrest instead of once, stops one kind of true guess about your case being answered as a wrong one, and rewords a few lines so they fit.
