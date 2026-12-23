# Save tests for the one-room demo

- **Status:** one pull request open from `claude/project-thread-6cvnow`, waiting for review and checks.
- **Decided:** a good `Run.fasave` beats a newer backup. Delete Save stops all saving until a level opens; tests use `ClearSave`. Change numbers above 2^62 are damage. Bill days are 1 to 365.
- **Done:** awkward-moment week test (9,311 loads, all identical); old week loaded in demo versions 1 to 5; pasted-over and half-copied folders; forged numbers; `bank-wont-reload-after-play` no longer reproduces (fixed earlier, already pinned).
- **Not built, handed to the coordinator:** tie each journal to its snapshot; one refused section makes the whole save read-only; caps on open orders, memories, row-name length and file size; the slow scan of a crafted journal.
- **Plan gaps for weeks 14 to 22** (in `Plugins/FeloniousSim/Saving.md`): the visitor at the door isn't rebuilt on load, the phone's history isn't saved, the lamp prop overrides the saved height. Settings and tutorial progress have no save yet.
- **Open question:** none for the person.
- **Next 3 actions:** answer the review; rebase on main if "Stop big saves from hitching" merges first (both touch `SaveStore.cpp` and `SaveGameSubsystem.cpp`); run the new Unreal test at build week 20.
- **Risks:** the Delete Save fix and its Unreal test were only compile-checked against stand-in headers.
