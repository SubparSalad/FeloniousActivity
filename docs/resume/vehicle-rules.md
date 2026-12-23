# Resume: finish the vehicle and delivery rules

**Status (23 December 2026):** paused at the developer's ask (a later version). Built and pushed on `claude/project-thread-otargv`; no pull request, not merged.

**Decisions:** a stop keeps the load found at the window (the design allows 15 seconds to put things away); only a reason not yet ticketed gets a second stop within the hours.

**Done:** both road bugs fixed; `RunSeconds` with `TalkSeconds` and `ParkSeconds` in tables; "bring it" sales (`RoadSales`); change notes.

**Open questions:** none for the developer. Assumed: door cash goes to the jar; a drop counts as handed over even if the sale falls through.

**Next 3 actions:**
1. Merge main in, then an Opus read, save/load included.
2. Describe the two stop rules and "bring it" in [vehicles](../vehicles.md) and the plugin README; then pull request and merge.
3. Later: Unreal calls it; home heat skips `bAway` sales; `Tools/balance/LongGame.cpp` could use `RunSeconds`.

**Risks:** the selling model and its save also serve version one; its fingerprint tests must stay green.
