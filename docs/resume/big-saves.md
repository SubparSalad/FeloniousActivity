# Resume: stop big saves from hitching (queue task 61)

Branch `claude/project-thread-f92ezu`, no pull request yet. Set aside on 23 December 2026 until the demo's jobs are done.

**Done and committed.** All 1,076 simulation tests pass, and 1,658 saves written by the old and the new code are the same byte for byte.
- The same save file is written faster: numbers go in whole, the checksum takes eight bytes at a time, objects are written in place, and a section is no longer copied on its way in. An hour with 200 plants and 600 customers went from about 9 ms to about 3 ms.
- `FSaveStore::Apply` writes each section once per action (the last one counts), and the journal may grow to 4 MB before it is tidied.
- Five new tests in `Tests/SaveTests.cpp`, among them a crash at every byte of a 200-pot hour.

**Left to do, in order.**
1. Tidy the journal at 1 MB or four times the last snapshot's size, whichever is more. `SetCompactAtJournalBytes` stays a fixed limit for the tests.
2. Unreal: the game clock rings each hour inside one `FSaveActionScope`, so an hour is one disk flush and not 200 (5.8 ms against 58 ms on the cloud machine). Write it into `Saving.md` (the clock's promise and rule 7), `SaveGameSubsystem.h` and the week 4 prompt in `docs/guides/build-weeks/weeks-01-04.md`, add a log warning in `USaveGameSubsystem::Commit` for many separate saves in one frame, and run `python3 Tools/check-unreal.py`.
3. Measure again with `Save 200 14` and `Load 200 14` of the SimSpeed program in pull request 189, and tell that thread to record its Save and Load rows again. Its fixes for my points 2 to 4 still need my second reading.
4. Finish `Saving.md` and `docs/changes/changed-big-saves-are-quick.md`, run `Tools/check-repo.sh` and `bash Tools/test-sim.sh`, open the pull request, merge when green, and ask for a second reader: it touches every write to the save.
5. Only if a real disk shows a hitch: move the hour's one flush off the game thread, or give a plant's genes (most of its 3.9 KB, and they never change) a section of their own.
