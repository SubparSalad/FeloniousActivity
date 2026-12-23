The search after an arrest was written before new hiding places got easier to find, so when the two pieces of work met, it didn't pass the time along and the code no longer built. Now a fresh hiding place is found more often by that search too. Hiding places and arrests belong to later versions, which can't be played yet.

Found: 2026-12-22
Fixed: 2026-12-22
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/170
Commit: c50345de0e46
Title: The arrest search left out how new the hiding place was
Page: police

## What was broken

```diff
@@ CaughtKeeps.cpp @@
- FLost SearchHome(…, CaseSim::FSearch& Search, CraftSim::FRandom& Random, FHeard& OutHeard)
  …
- const StashSim::FFound Found = StashSim::Search(*Has.Stash, *Has.StashData, Random);
```

`SearchHome` is the search of your room after an arrest. It asks `StashSim::Search` whether your hiding place under the floor is found. Newer work had taught that search to find a fresh hiding place more easily, so it now needed to know the time, and this call didn't give it. The compiler, the program that turns the code into something the computer can run, stops at a call that doesn't match, so the code couldn't be built.

## What fixed it

```diff
@@ CaughtKeeps.cpp @@
+ FLost SearchHome(…, CaseSim::FSearch& Search, FMinute Minute, CraftSim::FRandom& Random, FHeard& OutHeard)
  …
+ const StashSim::FFound Found = StashSim::Search(*Has.Stash, *Has.StashData, Minute, Random);
```

`Minute` is the game's time now, counted in minutes. `SearchHome` asks for it and hands it on, so the search can tell how long ago the hiding place was built. A test now searches 400 hiding places a week after they were built, then again an hour after, with the same luck, and finds them noticeably more often when they are new.
