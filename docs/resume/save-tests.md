# Save tests for the one-room demo

- **Status:** the save tests are merged (pull request 224). The lamp's height after loading is fixed and merged in a second one (238). An independent second read found nothing wrong in its code; its six smaller points are answered.
- **Decided:** a good `Run.fasave` beats a newer backup, which is kept as `Run.fasave.other`. Delete Save gives the save a new run number, and a component passes the number it took at Begin Play with every write. Change numbers stop at 2^62: above is damage, at it every write is refused out loud. Bill days are 1 to 365. Has Loaded Save means the save holds a run.
- **Done:** awkward-moment week test (9,311 loads, all identical); old week loaded in demo versions 1 to 5; pasted-over and half-copied folders; forged numbers; a save with no run; `fa.DeleteSave` and save lines in `fa.Look`; `bank-wont-reload-after-play` no longer reproduces (fixed earlier, already pinned).
- **The lamp:** it needs no section of its own. On Begin Play `BP_GrowLamp` asks the pot (`GetLampStartNotch`), which reads the height from its own saved section, so either may start first. A saved 0 cm means no lamp was ever hung, not the lowest notch. No change to the save's format.
- **Checked how:** every new test was run against the code with its fix taken out and failed. The in-editor save tests pass on the bug hunt's stand-in engine (`unreal-run` in the project's shared folder), which is not Unreal.
- **Not built, handed to the coordinator:** one refused section makes the whole save read-only; caps on open orders, memories, row-name length and file size; the slow scan of a crafted journal.
- **Since then:** the journal is tied to its snapshot, the visitor at the door is shown again after loading and the phone's history has a section ([open-save-bugs.md](open-save-bugs.md)). Settings and tutorial progress have no save yet. The week test seals a bag in one piece, so a bag half weighed is only covered by the bagging test.
- **Open question:** none for the person.
- **Next action:** none here.
- **Risks:** nothing here has run in Unreal. Run the in-editor save tests there at build week 20.
