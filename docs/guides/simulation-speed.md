# The simulation's speed

The game does its sums while you play: every plant grows, every customer decides whether to text you, police add things up. Today that is one plant and a few customers. By the later updates it's a town of 600, a crew of 12 and a warehouse of plants, and a small mistake in the code that nobody would notice now would make the game jerk then.

So a script plays each part at the size it will grow to and checks that it hasn't become much slower. You don't need Unreal for it, and GitHub runs it by itself after every merge into main, and on a pull request that changes the simulation, the data tables or their scripts.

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
✓ Town                 107,692,360     107,692,360      1,029,580    1,029,580
✗ Warehouse does 1.9 times the work it did
                       466,068,116     251,542,623        366,118      206,521
```

- **Each line is one part of the game,** such as the whole town buying for four weeks. The table [Tools/speed/simulation.csv](../../Tools/speed/simulation.csv) says what each one plays.
- **Steps** are how much work it was. The script counts them instead of using a clock, because a clock gives a different answer each time and a count doesn't. However busy your PC is, the count is the same.
- **Recorded** is how many it was when somebody last wrote it down.
- **Busiest hour** is the most work in one in-game hour. The game does an hour's work at once, so one heavy hour is a jerk on the screen even when the rest is quick. The first two days don't count.

A ✓ means it's about the same. A ✗ means one of these:

| It says | What happened |
| --- | --- |
| *does 1.9 times the work it did* | A change made this part much slower |
| *… in its busiest hour* | The same, for one hour. It fails from two times on |
| *doesn't play its part any more* | The benchmark sells, grows or saves much less than it did, so its numbers mean nothing. Usually a rule changed, and the benchmark has to learn it. Ask Claude, and don't record |
| *has no recorded numbers yet* | It's new. Record it (below) |

How much more is too much depends on the size of the part. A small part may grow a lot before it fails (5,000 steps an hour is nothing anybody notices). Most fail at one and a half times. The biggest ones fail sooner, from about a millisecond more an hour.

The same check runs on GitHub under the name **Simulation speed**. On a pull request, click **Checks** and then **Simulation speed** to see its lines.

## When there's a ✗

**Ask first: is the extra work meant to be there?**

**No, or you don't know.** Nothing is broken yet, so don't worry. Tell Claude:

> The simulation speed check says Warehouse does 1.9 times the work it did. Find what made it slower.

The cause is in the change you just made, and it's nearly always one of three: something looks through a whole list again for each thing in that list, something copies a big thing when it only wanted to look at it, or something runs every minute that only had to run every hour.

**Yes.** A new feature costs something, and that's fine. Write the new numbers down for the line that failed, by its name:

```fish
bash Tools/sim-speed.sh --record Warehouse
```

It changes one file, `Tools/speed/simulation.csv`. Commit it together with the change, and say in the message why the game does more. Without a name, it writes only the lines that are outside their limits and leaves the rest alone, so a small second slow-down isn't written away with it. It won't write a benchmark that stopped doing its job, or one that suddenly does much less work, unless you name it: less work can mean that a part of the game quietly stopped. It never writes one that did nothing at all.

## How long is that really?

```fish
bash Tools/sim-speed.sh --time
```

This one uses a clock, and shows milliseconds on your own PC. Close the editor and the browser first. It's only for looking: it never says ✓ or ✗. A whole picture on your screen has 12.5 milliseconds ([the targets](../builds-and-releases.md#speed)), so an hour of work should stay far below that.

What it said on the computer Claude works on, in December 2026:

| Part | An average hour | The slowest hour |
| --- | --- | --- |
| The town: 600 customers | 0.03 ms | 0.2 ms |
| Four times that town | 0.3 ms | 2 ms |
| Heat in 19 places | 0.1 ms | 0.2 ms |
| The police case, hearing from all of them | 0.3 ms | 0.5 ms |
| A warehouse of 200 plants | 0.05 ms | 0.2 ms |
| The crew, the rival crew, the shops, the places, the road, the hallway | under 0.02 ms each | under 0.1 ms each |
| Everything written to the save, a full warehouse's stock and all | **6 ms** | **12 ms** |
| Opening that save | 37 ms | 40 ms |

Three things to know from it:

- **The rules are quick.** At the size the game ends up, the slowest hour of any part is under a millisecond.
- **Saving is the slow one, later, and it's over budget.** The save here is the worst case: 200 plants with their drying and curing batches, a shelf of 3,800 bags, jars and cash bricks, and every other part at full size. Writing it takes about half of one picture on an average hour and nearly all of one on the slowest. About a quarter of it is the bags on the shelf and a quarter the plants. With one plant it's nothing, so there's nothing to do now. Before the first warehouse is in the game, saving has to be spread over a few moments or written only for what changed.
- **The town mustn't grow much past 600.** Four times the customers is ten times the work, because each thing that happens looks at every customer.

## For Claude: add a benchmark

When a new model comes in, or the game gets a new thing it has many of:

1. Write a part in [Tools/speed/SimSpeed.cpp](../../Tools/speed/SimSpeed.cpp) that plays it at its biggest size, and add it to `Benchmarks` at the bottom. `Did` counts what the model got done, never what the benchmark asked for, so a benchmark that quietly stops doing its job is noticed. If the game saves it, add it to `FRun` too.
2. Add its row to `Tools/speed/simulation.csv`, with 0 for `Work`, `Busiest` and `Did`, and where the size comes from in `About`.
3. Say in [Tools/speed/models.csv](../../Tools/speed/models.csv) which rows play each new model, or why it needs none. A test fails until every model is there.
4. Run `bash Tools/sim-speed.sh --record` with its name, then slow the model down on purpose and see that the check notices.

**What the count can't see.** Time in the C++ library's own maths, and time spent waiting for memory. Use `--time` before and after a change that is about those. The count needs g++, because Clang counts other things. The recorded numbers are from g++ 15, which GitHub has, and the table keeps the compiler's version with each row. From g++ 12 to 16 they differ by a few percent, and `Fronts` by about a fifth. When a row fails on a PC with another version, the check says so: if **Simulation speed** passes on GitHub, nothing is slower.
