Doreen's podcast was set to play behind her door from 9 a.m. to 9 p.m., including hours when her routine has
her out of the building. Now it plays from 2:15 to 9 p.m., when she is home every day. The sound comes with a
later version.

Found: 2026-12-23
Fixed: 2026-12-23
Where: art and sound
Link: https://github.com/SubparSalad/FeloniousActivity/pull/247
Commit: 21e7d72fbd73
Title: Doreen's podcast played while Doreen was out
Page: guides-and-art

## What was broken

```diff
@@ DT_Soundscape.csv @@
- DoreenPodcast,…Door_4A,9,21,…
```

The two numbers after the door are the hour the sound starts and the hour it stops. Her routine table,
`DT_HallRoutines`, has her walking her old mail route on weekdays and at her sister's on Sundays, and the
podcast was set to play through both.

## What fixed it

```diff
@@ DT_Soundscape.csv @@
+ DoreenPodcast,…Door_4A,14.25,21,…
```

14.25 means a quarter past two, after both outings have ended. The sound has one start hour for every day, so it
now stays quiet on some mornings when she is home.
