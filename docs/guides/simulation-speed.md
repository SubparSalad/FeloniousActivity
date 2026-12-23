# The simulation's speed

The game does its sums while you play: every plant grows, every customer decides whether to text you, police add things up. Today that is one plant and a few customers. By the later updates it's a town of 600, a crew of 12 and a warehouse of plants, and a small mistake in the code that nobody would notice now would make the game jerk then.

So a script plays each part at the size it will grow to and checks that it hasn't become much slower. You don't need Unreal for it, and GitHub runs it by itself on every pull request.

[Measuring speed](measuring-speed.md) is about something else: how fast the whole game runs on a real PC, pictures included.

## Run it

1. Open the terminal: press the **Windows key**, type `konsole`, press **Enter**.
2. Go to the game's folder. If yours is somewhere else, use its name:

   ```fish
   cd ~/Dev/FeloniousActivity
   ```

3. Type this and press **Enter**:

   ```fish
   bash Tools/sim-speed.sh
   ```

It takes under a minute. It changes nothing. If it says `g++ not found`, type `sudo pacman -S --needed base-devel python`, press **Enter**, and do step 3 again.

## Read what it says

```
                             steps        recorded   busiest hour     recorded
✓ Town                 108,235,714     108,235,714      2,206,035    2,206,035
✗ Warehouse does 1.9 times the work it did
                       466,068,116     250,490,516        366,118      205,718
```

- **Each line is one part of the game,** such as the whole town buying for four weeks. The table [Tools/speed/simulation.csv](../../Tools/speed/simulation.csv) says what each one plays.
- **Steps** are how much work it was. The script counts them instead of using a clock, because a clock gives a different answer each time and a count doesn't. That's why this check never fails by bad luck.
- **Recorded** is how many it was when somebody last wrote it down.
- **Busiest hour** is the most work in one in-game hour. The game does an hour's work at once, so one heavy hour is a jerk on the screen even when the rest is quick.

A ✓ means it's about the same. A ✗ means one of these:

| It says | What happened |
| --- | --- |
| *does 1.9 times the work it did* | A change made this part much slower. It fails from one and a half times on |
| *… in its busiest hour* | The same, for one hour. It fails from two times on |
| *doesn't play its part any more* | The benchmark sells, grows or saves much less than it did, so its numbers mean nothing. Usually a rule changed, and the player in the benchmark has to learn it |
| *has no recorded numbers yet* | It's new. Record it (below) |

## When there's a ✗

**Ask first: is the extra work meant to be there?**

**No, or you don't know.** Nothing is broken yet, so don't worry. Tell Claude:

> The simulation speed check says Warehouse does 1.9 times the work it did. Find what made it slower.

The cause is in the change you just made, and it's nearly always one of three: something looks through a whole list again for each thing in that list, something copies a big thing when it only wanted to look at it, or something runs every minute that only had to run every hour.

**Yes.** A new feature costs something, and that's fine. Write the new numbers down:

```fish
bash Tools/sim-speed.sh --record
```

It changes one file, `Tools/speed/simulation.csv`. Commit it together with the change, and say in the message why the game does more. To write down only one line, add its name: `bash Tools/sim-speed.sh --record Warehouse`.

## How long is that really?

```fish
bash Tools/sim-speed.sh --time
```

This one uses a clock, and shows milliseconds on your own PC. Close the editor and the browser first. It's only for looking: it never says ✓ or ✗. A whole picture on your screen has 12.5 milliseconds ([the targets](../builds-and-releases.md#speed)), so an hour of work should stay far below that.

What it said on the computer Claude works on, in December 2026:

| Part | An average hour | The slowest hour |
| --- | --- | --- |
| The town: 600 customers | 0.05 ms | 0.8 ms |
| Four times that town | 0.5 ms | 8 ms |
| Heat in 19 places | 0.1 ms | 0.4 ms |
| The police case, hearing from all of them | 0.4 ms | 1 ms |
| A warehouse of 200 plants | 0.08 ms | 0.5 ms |
| The crew, the rival crew, the shops, the places, the road, the hallway | under 0.03 ms each | under 0.1 ms each |
| Everything written to the save | **10 ms** | **15 ms** |
| Opening that save | 20 ms | 25 ms |

Three things to know from it:

- **The rules are quick.** At the size the game ends up, the slowest hour of any part is about a millisecond.
- **Saving is the slow one, later.** Of those 10 ms, writing 200 plants takes about 7 and writing 600 customers about 2. With one plant it's nothing, so there's nothing to do now. Before the first warehouse is in the game, saving has to be spread over a few moments or written only for plants that changed.
- **The town mustn't grow much past 600.** Four times the customers is ten times the work, because each thing that happens looks at every customer.

## For Claude: add a benchmark

When a new model comes in, or the game gets a new thing it has many of:

1. Write a function in [Tools/speed/SimSpeed.cpp](../../Tools/speed/SimSpeed.cpp) that plays it at its biggest size, and add it to `Benchmarks` at the bottom. Return a count of what got done, so a benchmark that quietly stops doing its job is noticed.
2. Add its row to `Tools/speed/simulation.csv`, with 0 for `Work`, `Busiest` and `Did`, and where the size comes from in `About`.
3. Run `bash Tools/sim-speed.sh --record` with its name, then slow the model down on purpose and see that the check notices.

**What the count can't see.** Time in the C++ library's own maths, and time spent waiting for memory. Use `--time` before and after a change that is about those. The count needs g++, because Clang counts other things. The recorded numbers are from g++ 15, which GitHub has. From g++ 12 to 16 they differ by a few percent, and `Fronts` by a fifth, so numbers recorded with another version are fine.
