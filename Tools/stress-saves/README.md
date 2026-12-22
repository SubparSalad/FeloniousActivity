# Save stress test (paused, not finished)

This takes good saves, damages them in ways the checksum can't catch, and checks that the game either refuses them or plays on safely. It is a tool for whoever works on the save code, and no part of the game.

```
bash Tools/stress-saves/run.sh damage     # about a minute
bash Tools/stress-saves/run.sh failing    # the tests for the bugs below
bash Tools/stress-saves/run.sh compilers  # the whole test suite in twelve compiler builds, up to 20 minutes
```

## Bugs found and not fixed yet

Each one has a test in [failing-tests.cpp](failing-tests.cpp) that fails today (checked on main at `9d59d89`). The checksum already catches ordinary disk damage, so a player could only meet the first three through a save edited by hand or a bug that writes a wrong number. The first three are for the save readers to fix, and the last for `SaveStore`.

1. **Numbers at the very top of their range load as good.** Times, cash, order numbers, visits, the day's counts, bill dates, debts and heat's visitors are checked for "not below 0" and nothing above. One more sale or hour then overflows. The number usually turns negative, and the next time the game starts it refuses its own save ("The cash jar in the save is damaged"). Loading can hang too: with the clock on the last days a number can hold and a bill missing from the save, the loop in `ReadEconomy` that moves a new bill to its next due day was still going after 40 seconds in a build without optimization, and took 1.3 seconds in an optimized one.
2. **Plant and bud numbers only have to be real numbers.** 3.4e38 loads, a few hours of growing turn it into no number at all, and the next load refuses the save.
3. **Some damaged parts of the money side load as fresh ones.** A garbled day, customer or bill inside sections 30 to 32 is skipped or reset without refusing the save, though the heat, bag and regulars readers do refuse theirs. The bytes of a whole other section load as a fresh cash jar, fresh orders or fresh bills.
4. **A save that can only be half deleted is called damaged.** If another program holds the journal open while the player deletes the save, `DeleteSave` still deletes the snapshots. The next start finds a journal with no snapshot and says the save files are damaged. Stopping at the first file that can't be deleted would leave the old save whole.

Limits for the first two should be far above anything in the game, such as a million in-game days: refusing a good save is much worse than letting an odd one in.

## Seen while reading the code, not tested yet

- Damage in the middle of the journal drops every change after it, but the note to the player says only the last change was cut off.
- When the newest good copy is the half-finished `.next` file, the tidy-up at the end of loading writes over that same file.
- The session replay steps one day at a time, so a log line with a huge game minute could run for a very long time. It also ignores a supplies list it couldn't read.
- A single damaged bit in the file's version number makes the game say the save is from a newer version, and it doesn't try the backup. This one is a choice: falling back could write over a save that really is newer.

## What held up

- **Crashes:** no crash and no memory error in over 100,000 damaged saves under Clang's memory and number checks. For most of them only the readers ran; for the rest the game was also played on from whatever loaded.
- **Compilers:** the suite printed the same numbers in ten builds (GCC and Clang, slow and fast, with and without fused multiply-add, and Clang with its own standard library), and all 410 tests of the day passed in each. The two slow builds with fused multiply-add were stopped before they finished.

## Still to do

- The file store itself: random writes, crashes, locked files and full disks in any order, checked against a plain list of what should be there. Two cases to include: a file that can't be read on one start and can on the next while a tidy-up is half done, and storage that can read a file it says doesn't exist.
- The session log reader and the replay. A log has no checksum, so damaged numbers there are more likely.
- Long random runs saved and loaded all the way, to show that no state the game can reach is refused.
- Two things the simulation review asked about: heat marks saved out of order, and a day log whose day doesn't match the clock.
- Then the tests move into `Plugins/FeloniousSim/Tests`, and `.github/workflows/sim-tests.yml` gets a job that runs the suite under the memory checks.
