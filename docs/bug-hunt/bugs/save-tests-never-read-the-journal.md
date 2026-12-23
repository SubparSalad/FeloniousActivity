The save tests that run in the editor never read the journal, the file that holds what changed since the last tidy-up: they still passed when it was never written. A new test reads a save back from the journal alone, as after a crash.

Found: 2026-12-23
Fixed: 2026-12-23
Where: tools
