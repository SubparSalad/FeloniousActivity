# Save stress test

This tries hard to break the save files and the session log, so a player never meets what it finds. It damages good saves in ways the checksum can't catch, plays random runs with crashes, full disks and held files, and checks that the game either refuses a save with a reason or plays on safely. It is a tool for whoever works on the save code, and no part of the game.

You never have to run it yourself. GitHub runs the first one on every pull request.

```
bash Tools/stress-saves/run.sh suite       # every simulation test under memory and number checks, about 4 minutes
bash Tools/stress-saves/run.sh damage      # damaged saves, read and then played on from, about a minute
bash Tools/stress-saves/run.sh store       # random saves and random whole runs with new seeds, a few minutes
bash Tools/stress-saves/run.sh log         # damaged session logs, read and played again, about a minute
bash Tools/stress-saves/run.sh fuzz        # damaged saves again, steered towards code not reached yet (run damage first)
bash Tools/stress-saves/run.sh compilers   # every simulation test in twelve compiler builds, up to 20 minutes
```

Each one ends with "Nothing found", or with what it found and the file that caused it. `damage`, `log` and `fuzz` take a number of seconds, and `store` a number of times over: `run.sh damage 600` runs for ten minutes. It needs Clang (on CachyOS: `sudo pacman -S --needed clang compiler-rt`), and everything it builds goes in `/tmp/felonious-stress`.

## When to run it

- After changing what a save holds or how it is read: `damage`, then `store`.
- After changing the session log or its replay: `log`.
- A new kind of saved section needs adding to `common.h`, `exercise.h` and `make_seeds.cpp` here, or the damaged saves won't reach it.

If `store` finds something, the seed it prints plays the same rounds again. The quick versions of its tests are in [SaveStressTests.cpp](../../Plugins/FeloniousSim/Tests/SaveStressTests.cpp) and run with `bash Tools/test-sim.sh`.

## What it has found so far

All of these are fixed, and each has a test of its own now.

- Numbers at the very top of their range loaded as good, and the next sale or hour overflowed.
- Plant and bud weights far beyond anything that grows loaded, and a few hours later were no number at all.
- Some damaged parts of the money side loaded as fresh ones instead of being refused.
- A save that could only be half deleted was called damaged.
- After a damaged main file, a change that had been left out could come back into the save the backup started.
- A regular could pay more for a gram than the save let them remember, and a shop's week could close on books too big to load, so a damaged save loaded once and then never again.
- A traffic stop could load with no reason for it, and the game looked past the end of the list of reasons when the stop ended. Such a stop is over now, and the drive goes on.
- A session log line with a wild clock would have been played for a thousand years, and a log whose supplies couldn't be read was played without them.

## What held up

- **Damaged saves:** over 200,000, read and played on from. No crash, no memory error, and no save that loads and is refused the next time. The systems after version one are in it too, played on by the same scripts their save tests use.
- **The save files on disk:** 640,000 random rounds of saving, crashing, full disks, held files and damage. No finished change was lost, and nothing loaded that had never been saved.
- **Random whole runs:** over 100,000 restarts in the middle of play, each exactly where it was.
- **Compilers:** the same numbers in ten builds of GCC and Clang, slow and fast. The two slow builds with fused multiply-add were stopped before they finished.

## Left as a choice

Three questions about saves that are already damaged wait in [issue 99](https://github.com/SubparSalad/FeloniousActivity/issues/99). None of them loses progress in a healthy save.
