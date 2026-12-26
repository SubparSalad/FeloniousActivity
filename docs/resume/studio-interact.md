# Resume: jumping and using things in the studio

- **Status:** built and play-tested without a window (26 Dec 2026); branch `claude/studio-interact`, on top of pull request 492.
- **Decisions:** [to-review](../to-review/studio-interact.md).
- **Done:** jump, E prompt and HUD (`IFeloniousUsable`), closet door, front door and peephole, two lights, the pot (soil, seed, water, growth).
- **Test:** the command at the top of `Source/FeloniousActivity/Private/Tests/StudioPlayTest.cpp` (add `-StudioShots` for pictures).
- **Open questions:** none.
- **Next 3 actions:** review and merge; harvest from the pot; a day clock instead of the demo's 5-second hour.
- **Risks:** two-player play is untried. In a standalone `-game` run some imported materials show Unreal's gray checks (no Nanite flag); the editor's Play button is fine.
