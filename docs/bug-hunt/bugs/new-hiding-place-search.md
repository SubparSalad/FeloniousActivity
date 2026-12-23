The police search of your room and the rule that makes a fresh hiding place easier to find were written separately. When the two pieces of work met, the search didn't pass the time along, so the code no longer built. Now a fresh hiding place is found more often by that search too. Hiding places and arrests belong to later versions, which can't be played yet.

Found: 2026-12-22
Fixed: 2026-12-22
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/170
Commit: c50345de0e46
Title: The police search left out how new the hiding place was
Page: police

## What was broken

```diff
@@ CaughtKeeps.cpp @@
- FLost SearchHome(…, CaseSim::FSearch& Search, CraftSim::FRandom& Random, FHeard& OutHeard)
  …
- const StashSim::FFound Found = StashSim::Search(*Has.Stash, *Has.StashData, Random);
```

`SearchHome` is the police search of your room. It asks `StashSim::Search` whether your hiding place under the floor is found. Other work had taught `StashSim::Search` to find a fresh hiding place more easily, so it now needed to know the time, and this call didn't give it. The compiler, the program that turns the code into something the computer can run, stops at a call that doesn't match, so the code couldn't be built.

## What fixed it

```diff
@@ CaughtKeeps.cpp @@
+ FLost SearchHome(…, CaseSim::FSearch& Search, FMinute Minute, CraftSim::FRandom& Random, FHeard& OutHeard)
  …
+ const StashSim::FFound Found = StashSim::Search(*Has.Stash, *Has.StashData, Minute, Random);
```

`Minute` is the game's time now, counted in minutes. `SearchHome` asks for it and hands it on, so the search can tell how long ago the hiding place was built. A test now runs 400 searches a week after the hiding place was built and 400 an hour after, with the same luck, and finds it noticeably more often when it is new.
