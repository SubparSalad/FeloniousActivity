# Build weeks 23 to 26: tuning, the fun check and spare weeks

**By the end of week 26** version one has been played at normal speed and tuned by changing only numbers, three people who'd never seen it have played it while you watched, and you know whether selling the first harvest is fun. That's stage 1's finish line on the [roadmap](../../roadmap.md).

Apart from the settings screen, nothing new gets built in these weeks. That's the point: the fun check tests what's there.

[← Weeks 19 to 22](weeks-19-22.md) · [Build weeks](README.md) · [Weeks 27 to 29 →](weeks-27-29.md)

---

## Week 23: Tuning

**Goal:** play at normal speed and change only data-table numbers. Three targets from the [demo plan](../../demo/one-room-demo.md): **the first sale on day 1, from the stash jar**, **the first sale from your own harvest within 45 minutes of play**, and **a first rent that is tight but payable**.

**Before you start:** weeks 1 to 22 are merged. In `BP_GameState`, set the Economy component's **Seed** back to `0`, so every run is a different week. Check `RealMinutesPerGameDay` is `15`. Branch `balance/tuning-week`.

### What the numbers already say

The plugin's week playthrough test plays version one's first week 100 times for five kinds of player, and prints the balance numbers each time you run `bash Tools/test-sim.sh`: when the first sale lands in real minutes, how the rent goes, and how much of each day has nothing to do in it. Run it now and keep the output: it's your starting point. [Data/README.md](../../../Data/README.md#tuning-checks) has the targets and what a quick model of version one said about each.

These are predictions from code. Your job this week is to see whether playing it feels the same.

### The knobs

Every one of these is a number in a CSV in `Data/`. Change one at a time, check, reimport, play. [Findings](../../playtest/findings.md#from-a-finding-to-a-number) has a longer list, with what to check in a session's report before you change anything.

| If… | Try changing | In |
| --- | --- | --- |
| Your own harvest's first sale comes too late | `RealMinutesPerGameDay`, or `BiologySpeed` in the `VersionOne` row | `Core/DT_GameRules.csv`, `Growing/DT_PlantRules.csv` |
| The stash jar sale gets a bigger reaction than your own harvest, or rent is too loose | `FrontedProductGrams` in the `VersionOne` row (8 now; 4 moves the first sale to day 2) | `Core/DT_GameRules.csv` |
| The first rent is never in reach | `StartingCashUSD` (the data notes suggest 70 if careless players get evicted too often), or the rent's `FixedAmountUSD` | `Core/DT_GameRules.csv`, `Economy/DT_Bills.csv` |
| Rent is too easy | Rent up, or the regulars' `WeeklyBudgetUSD` or `OrdersPerWeek` down | `Economy/DT_Bills.csv`, `Economy/DT_Customers.csv` |
| Haggling never happens, or always does | `StartingPricePerGramUSD`, or each regular's `PaysPerGramUSD` and `HaggleLimitPerGramUSD` | `Core/DT_GameRules.csv`, `Economy/DT_Customers.csv` |
| Weighing is fiddly | `HandfulGrams`, `PinchGrams`, `CrumbGrams` | `Crafting/DT_CraftRules.csv` |
| The trim is too hard or too easy | `Trim_Hand_1`'s `PerfectBand` and `Window` | `Crafting/DT_RecipeSteps.csv` |
| The plant needs water too often | `SoilDryingPerGameDay`, the pour speed | `Growing/DT_PlantRules.csv`, `Growing/DT_Equipment.csv` |
| Days drag with nothing to do | `OrderTextFirstHour`, `VisitFirstHour`, or the day length. If it's the wait for the very first text, `FirstTextBeforeHour` | `Core/DT_GameRules.csv` |

### Do it

1. **Play once, fresh, at normal speed,** from 7 a.m. on day 1 to the first rent, without skipping, with [a session log](../../playtest/session-log.md#start-a-log) labelled `D1`. Keep a note open for every moment you were bored or confused. The log keeps the real time of each first for you, and `bash Tools/replay-session.sh` prints your week beside the simulated player you were most like.
2. **Pick the single biggest problem.** Ask Claude:

   > Tuning week, docs/guides/build-weeks. Here are my notes from a full first week: (paste them). Which one number in Data/ would you change first, by how much, and what will the week playthrough test say afterwards? Don't change it yet.

3. **Change that one number** in the CSV, run `python3 Tools/check-data.py` and `bash Tools/test-sim.sh` (its balance numbers should move the way Claude said), reimport the table, and play again.
4. **Commit each change on its own**, with what it's for: `balance: start with $70 so a half-kept plant can still make rent`. One number per commit makes it easy to undo the one that made things worse.
5. Repeat for the week. Stop when a fresh run hits all three targets for you three times in a row.

**Two players:** play one evening with a friend as the client (or two windows on your PC). It isn't part of the fun check, but it catches anything that only goes wrong with two.

### Settings, before the testers come

Testers will want to change the look speed and the volume, and some will need bigger text or captions for sounds. The [settings screen](../../ui/README.md#11-settings) is built now, on its own branch, `mcp/settings`, so it doesn't mix with the balance commits. The whole list, with what each one does in Unreal, is in [Settings and accessibility](../../demo/settings-and-accessibility.md#every-setting).

The settings are rows in a table, so you build one row widget, not 21 rows.

1. Ask Claude:

   > Build the version one settings screen from docs/demo/settings-and-accessibility.md and docs/ui/README.md screen 11. The row structs for DT_Settings and DT_SettingOptions are in the plugin's UI/SettingsRows.h. WBP_Settings has four tabs and adds one WBP_SettingRow for each row of DT_Settings with that Tab whose Version is no higher than DemoVersion in DT_GameRules; WBP_SettingRow shows a slider, a choice or a button depending on Kind. Every change applies at once through one Apply Setting function with a case for each row, and prints a red warning for a row it doesn't know. Values are saved where the Store column says: in SG_Settings from weeks 20 and 21, or in Get Game User Settings, never in the run's save. A window or resolution change undoes itself after 10 seconds unless I keep it. TextSize changes every WBP_Text at once, and the five volumes move their Sound Classes from week 22. For upscaling leave Unreal's own TSR on, as the doc explains; nothing NVIDIA-only. Make the parts work and leave the layout to me.

2. Import `DT_Settings` (row type `SettingRow`) and `DT_SettingOptions` (`SettingOptionRow`) from `Data/UI/`.
3. Lay out `WBP_Settings` and `WBP_SettingRow` from the picture, [piece by piece](../demo-screens/settings.md), and show **Settings** on the pause menu and the title screen: it's already on both, so click it and set **Visibility** to **Visible**.
4. **Test it** with [the settings doc's list](../../demo/settings-and-accessibility.md#how-to-test-it). The ones not to skip:
   - Each setting changes something you can see or hear, and survives a restart and a **New run**.
   - Pick another resolution and touch nothing: it goes back after 10 seconds.
   - **Text size: Largest**, then open every screen. Nothing is cut off and nothing overlaps.
   - **Press on and off**: water the plant, seal a bag and go to sleep without holding a button.
   - Two players: changing a setting in one window leaves the other alone.
5. Now that every menu exists, run [the ten-minute translation check](../../translation/README.md#week-14-a-ten-minute-check-that-everything-has-a-key) again, and once [play the game stretched](../../translation/README.md#week-23-play-it-stretched), in made-up text as long as another language gets.

**If it doesn't work:**

| You see | Try |
| --- | --- |
| A red warning naming a setting | `Apply Setting` has no case for that row. Give Claude the name |
| The music, or room and street, slider does nothing | No sound uses that group yet: they come with [week 22's optional Part 6](weeks-19-22.md#week-22-satisfying-sounds). Until then, set that row's `Version` to 2 in `Data/UI/DT_Settings.csv` and reimport, and the slider goes away |
| Brightness does nothing | Expected: it's the one setting nobody has been able to confirm in 5.9. The doc has [a second way to try](../../demo/settings-and-accessibility.md#what-hasnt-been-tested) |
| Fullscreen flickers or goes black | Delete the `WindowMode_Fullscreen` row from `Data/UI/DT_SettingOptions.csv` and reimport. Borderless is enough |
| One piece of text ignores Text size | It's a plain Text block. Swap it for `WBP_Text` |

**Done when:**

- [ ] A fresh run at normal speed makes the first sale on day 1, and the first sale from your own harvest within 45 minutes, three times in a row
- [ ] The first rent is tight but payable
- [ ] Every change was a number in `Data/`, each in its own `balance:` commit, with `bash Tools/test-sim.sh` still passing
- [ ] The settings screen works, and its settings survive a restart and a new run (commit `feature: a settings screen for look speed, sound, display and captions`)

---

## Week 24: The fun check

**Goal:** three people who haven't seen the game play it one at a time from a fresh save, while you watch without helping. It passes when they check on the plant without being told to, the first sale gets a reaction, and at least two of the three want to start a second grow and name bagging or selling among the best moments.

**Before you start:** week 23's tuning is merged into `main`, and you've done a practice hour with your co-op friend. Read [the fun check](../../playtest/fun-check.md) the evening before: it says what counts for each check, which sessions don't count, and what to do with a near miss.

### Get ready (an evening)

1. **A packaged build.** Follow [Making a build, Part 4](../making-a-build.md#part-4-a-build-for-somebody-else): it's version 0.1.0, made with `bash Tools/package-game.sh --shipping`. It has to be that kind. A test build keeps its saves inside its own folder, so step 2 would clear nothing and the second tester would start on the first one's run. Play it once yourself to check it starts, plays, and saves to `~/.config/Epic/FeloniousActivity/Saved/SaveGames/Felonious/`. The sim readout, the test keys and the console should be gone in it: check. Then [measure its speed](../measuring-speed.md). It runs on a Steam Deck too.
2. **A fresh save for each tester:** before each one, delete `~/.config/Epic/FeloniousActivity/Saved/SaveGames/Felonious/`, and `Settings.sav` beside it. The settings file also remembers which first-use hints were seen, so without this the second tester gets none. Then open Settings with them for a minute before they start: text size, sound captions and look speed are theirs to choose.
3. **The sheets,** printed from `docs/playtest/sheets.html` (open it in a browser and press Ctrl+P): one for the time of each first and the four checks (the first asks whether they had looked at the plant before the day summary's first line about it), a page for notes, and the tester's survey. The [checklist](../../playtest/README.md#before-every-session-with-someone-else) has the rest.
4. **The testers:** three adults who haven't seen the game or heard you describe it in detail. They don't need to play many games. Have a fourth ready, in case a session [doesn't count](../../playtest/fun-check.md#which-sessions-count).

### Run it (about an hour each)

The [session script](../../playtest/running-a-session.md) has the exact words for all of this, and what to say when they ask for help.

1. Tell them only this: *"Rent is due. That's all I can tell you."*
2. Watch without helping. If they're stuck, write down where and for how long, and keep quiet. Being stuck is the finding.
3. Stop at the first rent day, or after an hour, whichever comes first.
4. Give them the survey to fill in alone, then ask, and write down their words:
   - What was the best moment?
   - Where were you bored?
   - Could you tell what the plant needed?
   - If you had another hour right now, what would you do?
   - Did you want to grow the next one?

### Did it pass?

| Check | Tester 1 | Tester 2 | Tester 3 |
| --- | --- | --- | --- |
| Checked on the plant without being told (before the summary's first plant line) | | | |
| Reacted to the first sale | | | |
| Wants to start a second grow | | | |
| Named bagging or selling among the best moments | | | |

It passes when every tester checks on the plant on their own and reacts to the first sale, and at least two of the three both want a second grow and name bagging or selling. If it's one yes short, that's a near miss: fix that one thing and test it with two new people ([why](../../playtest/fun-check.md#what-three-testers-can-tell-you)).

### If it doesn't pass

From the demo plan: **fix the selling before anything else**: the price, the haggle, the feel of bagging and the sounds. These are numbers in `Data/`, the sounds from week 22, and how bagging feels at the scale station, so most fixes are tuning, not building. Then run the fun check again with new testers.

If testers ask for something to spend money on, two ideas are first in line to pull forward from later versions: **#259** (one early upgrade, the SP-100 lamp already in `DT_Equipment`) and **#276** (a second plant slot). Both are version 4 ideas: add them to the roadmap and decide there, don't build them in the fun check week.

**Done when:**

- [ ] Three testers played from a fresh save, and you have their answers and times
- [ ] You know whether it passed, and if not, the one thing to fix first

---

## Weeks 25 and 26: Spare weeks

Every plan needs slack, and this one has two weeks of it. Use them in this order:

1. **Anything that ran over** from weeks 1 to 24.
2. **Fixes from the fun check,** then a second fun check with new testers if the first didn't pass.
3. **Bugs** filed as GitHub issues during the build weeks.
4. **The first build's notes.** Version one is the game's first playable build. If the build the testers played is the one you're keeping, it's 0.1.0. If you fixed something since, make [a new build](../making-a-build.md#part-4-a-build-for-somebody-else): `python3 Tools/versions.py` says what it can be called. The same page has the changelog, the [patch notes](../../patch-notes/README.md) and [the tag on GitHub](../making-a-build.md#mark-it-on-github).
5. **Decide what comes next.** The [roadmap](../../roadmap.md) says the later demo versions are decided at the fun check: fold each into the roadmap stage it matches (the recommendation, so stage 2 stays on time), or build them straight after version one. Ask Claude:

   > Version one passed the fun check. Here are the testers' notes: (paste). Read docs/roadmap.md and docs/demo/one-room-demo.md and lay out both options for the later versions, with what each does to the dates. Recommend one.

**Done when:**

- [ ] Version one is in the changelog, with patch notes and a tag on GitHub
- [ ] The last stage 1 boxes are ticked on the roadmap
- [ ] You've decided where versions 2 to 6 go, and the roadmap says so

When the fun check passes, stage 1 is done: *selling the first harvest is fun.*

---

[← Weeks 19 to 22](weeks-19-22.md) · [Build weeks](README.md) · [Weeks 27 to 29 →](weeks-27-29.md)
