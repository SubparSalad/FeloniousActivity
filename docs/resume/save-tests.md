# Save tests for the one-room demo

- **Status:** one pull request (224) from `claude/project-thread-6cvnow`. The independent review's seven findings are answered in it.
- **Decided:** a good `Run.fasave` beats a newer backup, which is kept as `Run.fasave.other`. Delete Save gives the save a new run number, and a component passes the number it took at Begin Play with every write. Change numbers stop at 2^62: above is damage, at it every write is refused out loud. Bill days are 1 to 365. Has Loaded Save means the save holds a run.
- **Done:** awkward-moment week test (9,311 loads, all identical); old week loaded in demo versions 1 to 5; pasted-over and half-copied folders; forged numbers; a save with no run; `fa.DeleteSave` and save lines in `fa.Look`; `bank-wont-reload-after-play` no longer reproduces (fixed earlier, already pinned).
- **Checked how:** every new test was run against the code with its fix taken out and failed. The in-editor save tests pass on the bug hunt's stand-in engine (`unreal-run` in the project's shared folder), which is not Unreal.
- **Not built, handed to the coordinator:** tie each journal to its snapshot (open bug `other-copys-journal-mixed-in`); one refused section makes the whole save read-only; caps on open orders, memories, row-name length and file size; the slow scan of a crafted journal.
- **Plan gaps for weeks 14 to 22** (open bugs, and in `Plugins/FeloniousSim/Saving.md`): the visitor at the door isn't shown again after loading, the phone's history isn't saved, the lamp's own height beats the saved one. Settings and tutorial progress have no save yet. The week test seals a bag in one piece, so a bag half weighed is only covered by the bagging test.
- **Open question:** none for the person.
- **Next 3 actions:** merge when checks pass; run the in-editor save tests at build week 20; tell the Unreal bug hunt if `WriteSection` changes again.
- **Risks:** nothing here has run in Unreal. The hitch warning ("more than 20 separate saves in one frame") fires in every in-editor save test, because a test plays days in one frame.
