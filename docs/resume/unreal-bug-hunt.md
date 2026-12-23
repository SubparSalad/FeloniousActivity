# Resume: bug hunt in the demo's Unreal code (23 December 2026)

Status: SIX FIXES WRITTEN, PULL REQUEST AND REVIEW NEXT
Scope: only EconomyComponent and ProductBatchComponent. PlantGrowthComponent waits for PR 199; Saving/ and the models belong to other threads.
Decisions: fix only what reading shows wrong; no Unreal tests added, because nothing here can run them.
Done: tray refuses a harvest it can't save; tray problems on screen; Safety and minute checked; Debug Set Trust saved; guests no longer count as the server.
Passed on: Delete Save undone by the running level, and a save on every clock call (saves thread); the same guest fault and events before the look in PlantGrowthComponent (after PR 199).
Open questions: none for the person.
Next 1: review, then merge when checks pass.
Next 2: after PR 199 merges, the guest fix and events-after-look in PlantGrowthComponent.
Next 3: on the first real Unreal build, check that the save tests' game instance has a world.
Risks: never compiled in Unreal 5.9, only against Tools/unreal-stubs.
