<!-- Made by Tools/bugs.py from the files in docs/bug-hunt/bugs/. Don't edit this page: change a bug file instead. -->

# Balance tools, the long game and playtest logs

The scripts that play the game thousands of times to see whether its numbers are fair, and the ones that play a tester's sitting again.

[Home](../../../README.md) · [Project status](../../status.md) · [Roadmap](../../roadmap.md) · [Patch notes](../../patch-notes/README.md) · [Bug hunt](../README.md) · [How each bug was fixed](README.md) · [All docs](../../README.md)

**16 fixes, newest first.** Red lines were taken out, green lines were put in, and orange marks where the trouble was. New to reading code? [Start here](README.md#how-to-read-a-fix).

- [The long game kept its own parking and door talk times](#the-long-game-kept-its-own-parking-and-door-talk-times)
- [Closing the terminal could leave a build folder behind](#closing-the-terminal-could-leave-a-build-folder-behind)
- [Ctrl-C didn't stop the balance sweep or the long game](#ctrl-c-didnt-stop-the-balance-sweep-or-the-long-game)
- [Ctrl-C left the compilers running](#ctrl-c-left-the-compilers-running)
- [The example report named a log that was deleted as the script ended](#the-example-report-named-a-log-that-was-deleted-as-the-script-ended)
- [The long game said it had written a page that wasn't there](#the-long-game-said-it-had-written-a-page-that-wasnt-there)
- [The long game showed the bank too much pay](#the-long-game-showed-the-bank-too-much-pay)
- [Two logs could share a walk page, and one replaced the other](#two-logs-could-share-a-walk-page-and-one-replaced-the-other)
- [A damaged playtest log could freeze the report](#a-damaged-playtest-log-could-freeze-the-report)
- [A regular who stopped texting was logged as an unnamed event](#a-regular-who-stopped-texting-was-logged-as-an-unnamed-event)
- [Learned recipes stopped the sweep and the replay from building](#learned-recipes-stopped-the-sweep-and-the-replay-from-building)
- [Neighbors talking stopped every delivery on foot](#neighbors-talking-stopped-every-delivery-on-foot)
- [Players in the long game couldn't deliver without a car](#players-in-the-long-game-couldnt-deliver-without-a-car)
- [Saving the closet's air stopped two scripts from building](#saving-the-closets-air-stopped-two-scripts-from-building)
- [The balance page compared 40 games with 16](#the-balance-page-compared-40-games-with-16)
- [The long game stopped building when two branches were joined](#the-long-game-stopped-building-when-two-branches-were-joined)

## The long game kept its own parking and door talk times

The balance tool that plays months of the game kept its own figures for how long it takes to park and to talk at a customer's door. It now reads both from the game's tables, so changing a table changes what the tool measures. The game has no figure for stopping on foot, so the tool keeps its old 12 seconds for that in its own list.

*Found 23 December 2026, fixed 24 December 2026.* [Pull request 419](https://github.com/SubparSalad/FeloniousActivity/pull/419), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/4d43c5e5a164).

**What was broken**

```diff
@@ LongGame.cpp @@
- const double Seconds = Leg / static_cast<double>(Speed) + 12.0;
```

This works out how long one leg of a delivery run takes: the distance divided by the speed, plus time lost stopping. The `12.0` is typed straight into the code. The game's vehicle table, `DT_Vehicles.csv`, has its own `ParkSeconds` column, and nothing connected the two. The talk at the door was the same story: the tool read a `TalkSeconds` from its own list, not the one in `DT_RoadRules.csv`.

**What fixed it**

```diff
@@ LongGame.cpp @@
+ const double Stop = Driven != nullptr ? static_cast<double>(Data.Vehicles[Driven->Row].ParkSeconds) : World.Get("FootStopSeconds");
+ const double Seconds = Leg / static_cast<double>(Speed) + Stop;
```

`Driven` is the vehicle being used, and `nullptr` means there isn't one. The `?` and `:` read as "if there is a vehicle, take its `ParkSeconds` from the table, otherwise take the walking figure". The talk time is now read as `Data.Rules.TalkSeconds`, the same value the game uses. The car's 12 and the talk's 20 are what the tool had before, so its report came out identical.

## Closing the terminal could leave a build folder behind

Closing the terminal while the balance sweep or the long game was playing could leave its build folder behind in `/tmp`: the script removed the folder at once, while the part still playing was tidying up inside it. The scripts now wait for that part to finish before removing the folder. It also made GitHub's repo check fail now and then.

*Fixed 23 December 2026.* [Pull request 258](https://github.com/SubparSalad/FeloniousActivity/pull/258), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/b2d10453cda2).

**What was broken**

```diff
@@ long-game.sh @@
  trap 'rm -rf "$BUILD_DIR"' EXIT
  …
! TMPDIR="$BUILD_DIR" python3 "$REPO_ROOT/Tools/long-game.py" --binary "$BUILD_DIR/long-game" "$@"
```

`trap … EXIT` means "run this when the script ends": here, delete the build folder. Closing a terminal sends
every program in it a signal called `HUP`. The script then ran that cleanup at once, while the Python
program on the last line was still copying files into the same folder. A folder can't be deleted while
something is adding to it, so it stayed behind. `balance-sweep.sh` did the same.

**What fixed it**

```diff
@@ long-game.sh @@
+ trap ':' HUP
  TMPDIR="$BUILD_DIR" python3 "$REPO_ROOT/Tools/long-game.py" --binary "$BUILD_DIR/long-game" "$@"
```

`:` is a command that does nothing. Giving the script something to do on `HUP`, even nothing, makes it
wait for Python to finish before it goes on to the cleanup. Python still gets the signal and stops itself, so
nothing keeps playing. `balance-sweep.sh` has the same new line.

## Ctrl-C didn't stop the balance sweep or the long game

Ctrl-C didn't stop the balance sweep or the long game: only the games being played ended, and the hundreds still waiting were played anyway. Closing the terminal left the scratch copies of the tables behind in `/tmp`, and `kill` left the games being played running. Now all three end every game at once, start no new one and leave nothing behind.

*Fixed 23 December 2026.* [Pull request 244](https://github.com/SubparSalad/FeloniousActivity/pull/244), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/e85b74085169).

**What was broken**

```diff
@@ balance-sweep.py @@
- with concurrent.futures.ThreadPoolExecutor(max_workers=workers) as pool:
    futures = {pool.submit(play, …): setting for setting in settings}
```

A pool is a team of workers, one for each processor core, and `submit` adds a game to its queue, so this lined up every game at once. Ctrl-C leaves the `with` block, and on the way out this kind of pool waits until everything in its queue has been played. The games being played ended, and then the waiting ones were played anyway.

```diff
@@ balance-sweep.py @@
  if __name__ == "__main__":
!     try:
```

This is where the script starts running. Nothing here said what to do when the terminal was closed or somebody used `kill`. Left to itself, Python then stops on the spot and tidies nothing. So the scratch copies of the tables stayed, and after `kill` the games kept running.

**What fixed it**

```diff
@@ sidebyside.py @@
+ except BaseException:
+     stop()
+     threads.shutdown(wait=True, cancel_futures=True)
+     raise
```

Playing many games side by side now lives in one file that both the sweep and the long game use. If the `with` block is left because something went wrong, Ctrl-C included, `stop()` ends the games being played and lets no new one start. `cancel_futures=True` throws the waiting ones away, and `raise` passes the Ctrl-C on.

```diff
@@ sidebyside.py @@
+ def stop_now(number, frame):
+     raise KeyboardInterrupt

+ for name in ("SIGHUP", "SIGTERM"):
+     if hasattr(signal, name):
+         signal.signal(getattr(signal, name), stop_now)
```

A signal is a short message to a running program. `SIGHUP` says its terminal closed, and `SIGTERM` is what `kill` sends. Both now raise `KeyboardInterrupt`, which is what Ctrl-C raises, so all three leave by the same tidy way. The scratch copies also go inside the build's own folder, which the script removes as it ends.

## Ctrl-C left the compilers running

Ctrl-C while the balance sweep, the long game or the session replay was still building stopped the script and left its compilers running, which then printed errors into the terminal. Now the compilers stop with the script, and they are started one for each processor core at a time instead of all at once.

*Fixed 23 December 2026.* [Pull request 244](https://github.com/SubparSalad/FeloniousActivity/pull/244), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/e85b74085169).

**What was broken**

```diff
@@ balance-sweep.sh @@
- for Model in …
-   "$CXX" … -c "$SIM/Source/FeloniousSim/Private/$Model.cpp" … &
```

A compiler is the program that turns code into something the computer can run. `for` goes through a list of C++ files and runs the line under it for each one. The `&` at the end starts the compiler in the background and moves on at once, so they all ran together. A program started that way from a script pays no attention to Ctrl-C. The script stopped and the compilers carried on.

**What fixed it**

```diff
@@ balance-sweep.sh @@
+ # Nothing is started with "&". A program started that way ignores Ctrl-C, …
+ printf '%s\n' "${MODELS[@]}" \
+   | xargs -P "$(nproc)" -I{} "$CXX" … -o "$BUILD_DIR/{}.o" \
```

`printf` writes out the names of the files, one on each line, and `|` hands them to `xargs`. `xargs` runs the compiler once for each name, putting the name where `{}` is, and `-P "$(nproc)"` keeps as many going as the computer has processor cores. None of them is in the background, so Ctrl-C reaches them all. The long game and replay scripts got the same change.

## The example report named a log that was deleted as the script ended

The report of `bash Tools/replay-session.sh --example casual` named its log in a scratch folder that was gone by the time you read it. Now the example's log is kept in `Saved/Playtest/examples`, away from the logs of real sessions, and the example's walk page goes beside it.

*Fixed 23 December 2026.* [Pull request 244](https://github.com/SubparSalad/FeloniousActivity/pull/244), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/e85b74085169).

**What was broken**

```diff
@@ replay-session.sh @@
  trap 'rm -rf "$BUILD_DIR"' EXIT

- "$BUILD_DIR/replay-session" --example "$EXAMPLE" "$BUILD_DIR/example.log"
- LOGS=("$BUILD_DIR/example.log" "${LOGS[@]}")
```

`BUILD_DIR` is a scratch folder where the script builds its program. The `trap` line books a chore for later: when the script ends, delete that folder and everything in it. The example's log was written inside it, so the report named a file that was gone by the time you could open it.

**What fixed it**

```diff
@@ replay-session.sh @@
+ mkdir -p "$REPO_ROOT/Saved/Playtest/examples" # Git ignores Saved
+ EXAMPLE_LOG="$REPO_ROOT/Saved/Playtest/examples/$EXAMPLE.log"
+ "$BUILD_DIR/replay-session" --example "$EXAMPLE" "$EXAMPLE_LOG"
+ LOGS=("$EXAMPLE_LOG" "${LOGS[@]}")
```

`mkdir -p` makes the folder if it isn't there yet. The example's log now goes in a folder that stays. A walk page is saved beside its log, so the example's page lands there too, and the special rule that moved it somewhere else is gone.

## The long game said it had written a page that wasn't there

The long game script said it wrote the tables in `docs/balance/long-game.md` when that page wasn't there. Now it says the page is missing and that only the numbers were written.

*Fixed 23 December 2026.* [Pull request 244](https://github.com/SubparSalad/FeloniousActivity/pull/244), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/e85b74085169).

**What was broken**

```diff
@@ long-game.py @@
  if REPORT.is_file():
      fill_report(numbers)
- print(f"Wrote … and the tables in {REPORT.relative_to(REPO)}")
```

The script saves its numbers to a file, and then fills in the tables on the report page, if there is one. In Python, the spaces at the start of a line say what belongs to an `if`. The message sat further left than `fill_report`, outside the `if`, so it was printed whether or not any table had been written.

**What fixed it**

```diff
@@ long-game.py @@
  if REPORT.is_file():
      fill_report(numbers)
+     print(f"Wrote … and the tables in {REPORT.relative_to(REPO)}")
+ else:
+     print(f"Wrote … {REPORT.relative_to(REPO)} isn't there, …
```

The message moved in under the `if`, so it only shows when the tables were filled in. `else` covers the other case: the page isn't there, and the script says that its tables were not written.

## The long game showed the bank too much pay

The long game, the script that plays eleven months to see whether the numbers are fair, showed the bank everything a front paid its owner, without taking off the soap the owner had bought. That was about a fifth more pay than the game itself would count. Now the bank is shown the pay less the soap.

*Fixed 23 December 2026.* [Pull request 208](https://github.com/SubparSalad/FeloniousActivity/pull/208), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/73a40a9a166e).

**What was broken**

```diff
@@ LongGame.cpp @@
  if (Event.Type == LaunderingSim::EEventType::BooksClosed)
  {
-     PropertySim::RecordPay(Property, World.Property.Data, Event.Amount);
```

A front is a business the player owns, and it closes its books every week. `BooksClosed` is the message that says so, and its `Amount` is all that the front paid its owner. `RecordPay` tells the bank what to count as pay, which matters for a mortgage. The long game passed on `Amount` as it was, though part of it only made up for extra soap the owner had already paid for.

**What fixed it**

```diff
@@ LongGame.cpp @@
+ // What the bank counts is the pay less the soap the owner bought, …
+ PropertySim::RecordPay(…, LaunderingSim::CleanPay(Money.Fronts[…].LastWeek));
```

`CleanPay` is the game's own sum for this: what the front paid, less the extra soap in that week's books, and never below zero. The long game now uses it, so it counts pay the way the game's rules say to.

## Two logs could share a walk page, and one replaced the other

`bash Tools/replay-session.sh --walk F1.log F1` gave both logs the same page, so the second walk replaced the first. Now every log gets a page of its own, also when one log is given twice.

*Fixed 23 December 2026.* [Pull request 244](https://github.com/SubparSalad/FeloniousActivity/pull/244), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/e85b74085169).

**What was broken**

```diff
@@ replay-session.sh @@
  Page="$Folder/${Name%.*}.walk.html"
  if [[ -z "${Name%.*}" || " ${PAGES[*]} " == *" $Page "* ]]; then
!   Page="$Folder/$Name.walk.html" # …
  fi
```

This picks a name for each log's page. `${Name%.*}` is the file's name with its ending cut off, and `PAGES` holds the names already taken. If the name was taken, the script tried the whole file name, once. A log called `F1` has no ending to cut, so both tries gave `F1.walk.html`, and the second walk was written over the first.

**What fixed it**

```diff
@@ replay-session.sh @@
+ Count=2
+ while [[ " ${PAGES[*]} " == *" $Page "* ]]; do
+   Page="$Folder/$Name-$Count.walk.html" # …
+   Count=$((Count + 1))
+ done
```

`while` repeats the lines between `do` and `done` for as long as the name is taken. It tries `-2`, then `-3`, until it finds a free one. Checking until a name is free works however many logs share one, where a single spare name did not.

## A damaged playtest log could freeze the report

A damaged playtest log could freeze the report, because one line with a clock years out of place set the replay playing day after day towards it, for as long as the cash jar could pay the rent. Damaged supplies in a log were also passed over without a word. Now a line like that is named and left out, and a log whose starting clock or supplies can't be right is refused with the reason.

*Fixed 22 December 2026.* [Pull request 114](https://github.com/SubparSalad/FeloniousActivity/pull/114), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/97f129ff75f4).

**What was broken**

```diff
@@ SessionLog.cpp @@
! Log.Lines.push_back(std::move(Line));
```

This part reads a tester's log a line at a time, and `push_back` adds the line to the list the replay will play. Every line carries the time it happened, and nothing asked whether that time was believable. The replay runs the texts and the rent forward to the latest of those times, a day at a time, and stops early only if the player is evicted. So one damaged number added days nobody had played, and with enough cash in the jar it could go on for thousands of years.

```diff
@@ SessionReplay.h @@
- if (const SaveSim::FSection* Supplies = Find(SaveSim::Section::Supplies))
  {
-     SaveSim::ReadSupplies(*Supplies, R.Supplies, Why);
  }
```

`ReadSupplies` answers yes or no: whether it could read the seeds and items saved in the log. This code never looked at the answer, so damaged supplies were dropped and the replay carried on without them.

**What fixed it**

```diff
@@ SessionLog.cpp @@
+ … FromStart = … Line.GameMinute - Log.Lines.front().GameMinute;
+ if (Line.RealMs > MostRealMs || FromStart > MostGameMinutes || …)
+ {
+     Log.Problems.push_back("line " … too far from the start … ");
+     continue;
+ }
```

`FromStart` is how far this line's game clock is from the first line's, and `||` means or. A line past a month of real time, or more than a year of game time from the start, is reported, and `continue` skips to the next one. The first line has a check of its own, since the others are measured from it.

```diff
@@ SessionReplay.h @@
+ if (Supplies && !SaveSim::ReadSupplies(*Supplies, R.Supplies, Why))
+ {
+     R.Problems.push_back(Why);
+     return false;
  }
```

Now the answer counts. `&&` means and, and `!` means not. So when the log has supplies and they can't be read, the reason goes on the list of problems and `return false` gives up on the replay.

## A regular who stopped texting was logged as an unnamed event

When a regular stopped texting, the playtest log wrote it down as a nameless "Selling.Event" with a number, so whoever read the log had to work out what had happened. Now the log calls it "Regular.Stopped".

*Fixed 22 December 2026.* [Pull request 94](https://github.com/SubparSalad/FeloniousActivity/pull/94), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/54178c55deb3).

**What was broken**

```diff
@@ SessionLog.cpp @@
  case EType::Remembered: return "Regular.Remembered";
! default: return nullptr;
```

This part gives everything that happens while selling a name for the log. `switch` picks the `case` that matches, and `default` catches whatever has none, here with `nullptr`, which means no name. A regular going quiet was a new kind of thing to happen, and it had no `case`.

```diff
@@ SessionLogTests.cpp @@
- const int Known = static_cast<int>(EconomySim::EEventType::Remembered) + 1;
```

A test was there to catch a kind with no name. It counted the kinds up to `Remembered`, which used to be the newest, so it never looked at the one added after it.

**What fixed it**

```diff
@@ SessionLog.cpp @@
+ case EType::StoppedTexting: return "Regular.Stopped";
```

```diff
@@ SessionLogTests.cpp @@
+ #pragma GCC diagnostic error "-Wswitch"

+ const int Known = static_cast<int>(LastSellingEvent()) + 1;
```

The new kind has a `case` now. The test no longer names the newest kind by hand. It asks a small function that lists every kind, and the `#pragma` line tells the compiler to refuse to build while one is missing from that list. The next new kind can't slip past.

## Learned recipes stopped the sweep and the replay from building

The balance sweep and the session replay stopped building once some recipes had to be learned. With older data tables, the replay also had no list of recipes to go by, so its simulated players wouldn't know how to bag. Now both build, and older tables without a list are played with today's.

*Fixed 22 December 2026.* [Pull request 132](https://github.com/SubparSalad/FeloniousActivity/pull/132), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/31f23d08e42a).

**What was broken**

```diff
@@ replay-session.sh @@
- for Model in … Crafting/CraftModel Economy/EconomyModel … \
```

Both scripts build a program from a list of C++ files that is written by hand, and both programs include the code that plays a whole week. That code now asked whether the player knows how to bag. The code that answers is in a new file, `RecipeLearning.cpp`, which wasn't on either list, so neither script could build.

```diff
@@ replay-session.sh @@
  if ! git -C "$REPO_ROOT" archive "$TABLES" Data | …
    echo "Can't read the data tables of commit $TABLES" >&2
    exit 2
  fi
! page_parts "$DATA_ROOT"
```

With `--tables`, the replay plays a sitting with the data tables of an older commit, which this code copies into a scratch folder. Tables from before recipes had to be learned have no list of recipes, and nothing put one there. A tester's own log would still replay, but the simulated players shown beside it couldn't bag a thing.

**What fixed it**

```diff
@@ replay-session.sh @@
+ for Model in … Crafting/CraftModel Crafting/RecipeLearning … \

+ LEARNING="Data/Crafting/DT_RecipeLearning.csv"
+ if [[ -d "$DATA_ROOT/Data/Crafting" && ! -e "$DATA_ROOT/$LEARNING" ]]; then
+   cp "$REPO_ROOT/$LEARNING" "$DATA_ROOT/$LEARNING"
+ fi
```

The new file is on the list in both scripts. And when the old tables have a `Crafting` folder but no list of recipes, `cp` copies today's list in, where trimming and bagging are known from the start. `-d` asks whether a folder is there, `! -e` whether a file is missing, and `&&` means both have to be true.

## Neighbors talking stopped every delivery on foot

In the long game, simulated players stopped delivering on foot whenever the neighbors were talking, although only trouble with the police was meant to stop that. Small bags could also fill an evening before bigger ones got a turn. Now talk among neighbors only means fewer callers, and small bags are the first to be turned down.

*Fixed 22 December 2026.* [Pull request 129](https://github.com/SubparSalad/FeloniousActivity/pull/129), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/5609462216db).

**What was broken**

```diff
@@ LongGame.cpp @@
- double RunRoom() … (Quiet() ? 0.0 : World.Get("FootDoors")) …

- QuietUntil = std::max(QuietUntil, Day + 2);

- bool bTake = Taken < … CrewRoom() && Stock() - Promised >= Grams;
```

`Quiet()` is true while there is talk, and on foot it meant no doors at all. Neighbors gossiping and a whisper that police were asking around both wrote the same note, `QuietUntil`, so gossip alone kept a walker home. `bTake` says yes or no to a text. It asked whether there was room and enough stock, never whether a bigger order deserved the place more.

**What fixed it**

```diff
@@ LongGame.cpp @@
+ double RunRoom() … (LyingLow() ? 0.0 : World.Get("FootDoors")) …

+ LowUntil = std::max(LowUntil, Day + 2);

+ bool bTake = Taken < … && bWorth && Stock() - Promised >= Grams;
```

Trouble with the police (that whisper, or an arrest) has a note of its own now, `LowUntil`, and only that one stops the walking. `bWorth` comes from a new function that counts recent texts by bag size, and says no to a size when bigger orders alone would fill the evening. Gossip at an address the player doesn't live at no longer counts either.

## Players in the long game couldn't deliver without a car

In the long game, a simulated player without a car never went out to deliver, although the vehicle design lets them go on foot. Now they take a few orders over on foot each evening, nearest first.

*Fixed 22 December 2026.* [Pull request 129](https://github.com/SubparSalad/FeloniousActivity/pull/129), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/a2f3a6462adf).

**What was broken**

```diff
@@ LongGame.cpp @@
- double CarRoom() const { return Car == 0 ? 0.0 : …; }

- if (Car == 0 || CarOrders.empty())
```

`CarRoom` says how many doors a simulated player can get to in an evening. `Car == 0` means they own no car, and `? :` picks the answer: no car, no doors. The code that does the run left at once for the same reason. Until a player bought a car, customers had to come to their door, unless a runner took the order.

**What fixed it**

```diff
@@ LongGame.cpp @@
+ double RunRoom() … (Quiet() ? 0.0 : World.Get("FootDoors")) …

+ const float Speed = Driven != nullptr ? … : Data.WalkSpeedMps;
```

```diff
@@ long-game.csv @@
+ FootDoors,6,customers,Design,…
```

Without a car a run now has up to `FootDoors` doors, which the table sets to 6, and none while there is talk about the player, which a later fix narrowed to trouble with the police. `!=` means is not, and `nullptr` means there is no car to point at. In that case the run goes at walking speed and nothing gets driven.

## Saving the closet's air stopped two scripts from building

The balance sweep, which shows what changing a number does to the first week, and the session replay, which plays a tester's sitting again, stopped building once the closet's air, mold and pests were saved with the game. Now both build again.

*Fixed 22 December 2026.* [Pull request 130](https://github.com/SubparSalad/FeloniousActivity/pull/130), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/6020d5a72843).

**What was broken**

```diff
@@ balance-sweep.sh @@
- for Model in Growing/PlantModel Crafting/CraftModel … \
-   … Saving/ProductSaveSections Saving/RegularsSave …
```

Before either script can play anything, it builds a program from the game's C++ files, following a list that is written by hand. A `\` at the end of a line means the command carries on below. The closet's air, mold and pests live in new files, and those weren't on the list. Save code that was on the list calls into the new file that saves the closet, so the last step of the build, which joins the pieces together, found calls with nothing to answer them and stopped.

**What fixed it**

```diff
@@ balance-sweep.sh @@
+ for Model in Growing/PlantModel Growing/GrowRoom Growing/GrowProblems … \
+   … Saving/ProductSaveSections Saving/GrowRoomSaveSections …
```

The three new files are on the list now, two that run the closet and one that saves it, which needs the other two. The list in `replay-session.sh` got the same three.

## The balance page compared 40 games with 16

On the balance page, each "before the changes" step sat next to "now" numbers that came from far fewer games, so part of the gap between the two could be chance. Now both sides of every comparison come from the same number of games.

*Fixed 22 December 2026.* [Pull request 138](https://github.com/SubparSalad/FeloniousActivity/pull/138), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/2f33561b7cbb).

**What was broken**

```diff
@@ page.html @@
  … now = LONG.results.now, same = LONG.results.same_games;

- const a = same[p.id], b = got[p.id];
```

The balance page lets you pick a change and shows each simulated player's numbers with it, with the "now" numbers underneath. Here `b` is the number with the change and `a` is "now". `same` holds "now" worked out from only 16 games, which fits a change you try out, since that plays 16. A "before the changes" step plays 40, but it was set beside `same` like everything else.

**What fixed it**

```diff
@@ page.html @@
+ const a = (one.kind === "Step" ? now : same)[p.id], b = got[p.id]; // …
```

`? :` picks one of two things. If the change is one of those steps, the page takes `now`, which holds all 40 games. If it isn't, the page takes `same`, which holds 16. Each pair now comes from the same number of games.

## The long game stopped building when two branches were joined

The long game script stopped building after two lines of work were joined, so it couldn't write its report. The code for skills now ran the closet ahead, and the script wasn't building the files the closet runs on. Now it builds them.

*Fixed 22 December 2026.* [Pull request 130](https://github.com/SubparSalad/FeloniousActivity/pull/130), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/4ce81a0b14dd).

**What was broken**

```diff
@@ long-game.sh @@
- for Model in … Growing/StrainGenetics Crafting/CraftModel … \
```

The long game first builds a program from a list of C++ files that is written by hand. The script and the closet were made in separate lines of work. Once they were joined, the skill code on the list looked ahead in the closet to spot trouble, using files that weren't listed. The build found a call with nothing to answer it, and stopped.

**What fixed it**

```diff
@@ long-game.sh @@
+ for Model in … Growing/GrowRoom Growing/GrowProblems … \
```

`GrowRoom` and `GrowProblems`, the closet's air and its troubles, are on the list now. A list kept by hand is worth a look whenever two lines of work are joined, since both can be fine apart and still not fit together.

---

*A script makes this page from one small file for each bug, once a week. [How to explain a fix](../how-to.md#explain-the-fix).*
