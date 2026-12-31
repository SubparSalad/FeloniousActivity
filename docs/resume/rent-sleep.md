# Rent, sleep and carrying on: resume

**Status (31 December 2026):** written; not compiled by Unreal or played. Local branch `claude/rent-sleep`, with `claude/combined` 48a2ab8d merged in. Not pushed.
**Decisions:** in [the choices](../to-review/rent-sleep.md).
**Done:** the bed (`Sleep/StudioBed`), the summary and eviction pages (`Sleep/NightUserComponent`, `Sleep/NightScreen`), rent from `DT_Bills`, the pot in the save, the late-start rent bug, `SleepPlayTest`, `TwoPlayerSleepTest`. The checks that need no Unreal pass.
**Open questions:** none.
**Next:** 1. When Unreal is free: build, then `Tools/build-studio-level.py bed grow`. Without `DT_Bills` from the bed's level the money doesn't start.
2. Run SleepPlay with pictures, SeedToJar, Weigh, Studio, Carry, DoorPlay and Phone, then `Tools/two-player-test.sh`.
3. Look at both pages, then commit the new assets.
**Risks:** starting over with a second player joined, and the keyboard after a page closes, have never run.
