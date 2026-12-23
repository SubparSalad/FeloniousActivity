# Measuring speed

A game gets slow one small thing at a time, and nobody notices until it's too late to say which. So measure the same three spots every week or two, and after anything big. The numbers to reach, and where they come from, are in [Builds and releases](../builds-and-releases.md#speed).

This page says *whether* the game is slow. [When the game is slow](when-the-game-is-slow.md) finds out what makes it slow, and what to do. The game's sums, such as growing and selling, have [a check of their own](simulation-speed.md) that needs no build.

There are two ways:

| | A quick look | A real measurement |
| --- | --- | --- |
| Where | The editor, or a test build | A packaged build |
| Tells you | Which part is slow | Whether it's fast enough |
| Takes | A minute | Ten minutes, plus making the build |

The editor itself uses a lot of the PC, so a number from the editor is never the real one.

**Written ahead.** The recording has been tried with a simple test program, not with the game.

## The three spots

Always the same ones, or the numbers can't be compared.

1. **Waking up:** where the game puts you when it starts. Don't touch the mouse.
2. **The closet:** closet door open, standing in the doorway, the lamp and the plant in the middle of the screen. Use the biggest plant you have.
3. **The table:** looking down at the table with everything you own on it, the whole room behind it.

From demo version 2 on, add the busiest moment there is, such as somebody at the door at night.

## A quick look

1. Start the game: in the editor press **Play**, or start a test build.
2. Press the key left of **1** (`` ` ``) to open the console. Type `stat unit` and press Enter.
3. Numbers appear at the top right. Stand in each spot for ten seconds and read them:

   | Line | Is the time spent on |
   | --- | --- |
   | **Frame** | Everything together. 16.7 is 60 fps, 12.5 is 80 fps |
   | **Game** | The game's own logic, Blueprints and code |
   | **Draw** | Working out what to draw |
   | **GPU** | The graphics card drawing it |

4. Whichever of the last three is closest to **Frame** is the slow one. [What to do next](when-the-game-is-slow.md#step-2-which-of-the-three-is-slow).
5. Type `stat unit` again to turn it off.

To see it at the size that counts, type `r.SetRes 1920x1080f` in the console of a test build, and `t.MaxFPS 0` to remove the speed limit.

## A real measurement

### Once: install MangoHud

MangoHud draws a small display over any game and can write down how long every frame took.

1. Open the terminal: press the **Windows key**, type `konsole`, press Enter.
2. Type this and press Enter. It asks for your password. Nothing shows while you type it, which is normal:

   ```fish
   sudo pacman -S mangohud
   ```

3. When it asks *Proceed with installation?*, press Enter.

### Every time

1. Make a test build: [Making a build, Part 2](making-a-build.md#part-2-a-test-build-for-yourself). Note its folder's name, such as `test-2027-03-14-1530`.
2. Close everything else, above all the editor and the browser. They use the graphics card too.
3. In the terminal, with your own folder's name at the end:

   ```fish
   cd ~/Dev/FeloniousActivity
   python3 Tools/measure-speed.py ~/Dev/Builds/test-2027-03-14-1530
   ```

   The game opens with a small display in the top left corner.
4. **Set the size and the look,** so the numbers can be compared. Open the console with the key left of 1 and type these one at a time, with Enter after each:
   - `r.SetRes 1920x1080f`
   - `scalability 2` (that's High)
   - `r.ScreenPercentage 100` (every pixel; [High probably lowers it](when-the-game-is-slow.md#step-1-rule-out-the-false-alarms))
   - `t.MaxFPS 0`

   From build week 23 all but `scalability 2` are also in the game's own Settings, under **Display**: Window **Window**, Resolution **1920 × 1080**, Render scale **100%**, Frame rate limit **No limit**, and Match the screen's refresh **off**.
5. Go to the first spot. Wait ten seconds, so everything has loaded.
6. **Tap Left Shift and F2 together.** Tap, don't hold: holding the keys stops the recording again. It records for one minute and stops by itself.
7. For that minute, turn slowly all the way around once, then stand still.
8. Do the same at the second and third spots.
9. Quit the game. The answer appears in the terminal, one block for each recording:

   ```text
   FeloniousActivity_2027-03-14_15-52-10.csv: 5,412 frames in 60 seconds, on AMD Radeon RX 6700 XT
     ✓ Average:                 90 fps                  (target: 80 fps or more)
     ✗ Slowest 1 in 100 frames: 51 fps                  (target: 60 fps or more)
     ✓ Freezes:                 none                    (target: none over 100 ms)
     ✓ Video memory:            4.1 GB                  (target: 6 GB or less)
     ✓ Game's memory:           2.3 GB                  (target: 4 GB or less)
     The graphics card was busy 98% of the time, so it decides the speed: light, shadows, resolution.
   ```

The recordings stay in a `Speed` folder inside the build, so keep a build from each month to compare with. To judge an old recording again, give the script the file: `python3 Tools/measure-speed.py` and the file's path.

A Shipping build works the same way, but it has no console: use the game's Settings in step 4.

## When a line has a ✗

Change one thing, measure again, and keep it only if the number moved. Start with what the last line says.

| What decides the speed | Do this |
| --- | --- |
| The graphics card | [Switch things off one at a time](when-the-game-is-slow.md#step-3-switch-things-off-one-at-a-time) until you know which part of the picture costs the most. It has a fix for each: the lamps, the bounced light, the dust, the screens |
| The processor | [Look for Blueprints that run every frame](when-the-game-is-slow.md#blueprints-and-the-simulation) |
| Only the slowest frames | Something happens now and then. Note what: a sale, a text, a door. That's the clue for [jerks and freezes](when-the-game-is-slow.md#jerks-and-freezes) |
| Only freezes | Often the first time something is drawn. Play the same minute twice. If the second time is clean, it's [shaders being prepared](when-the-game-is-slow.md#the-first-time-only) |

Commit what helped as `performance:`, with the numbers: `performance: closet spot from 70 to 92 fps by shrinking the lamp's shadow`.

## On a Steam Deck

1. Give the Deck a build: [Making a build, Part 5](making-a-build.md#part-5-give-it-to-somebody).
2. In the normal Deck screen, start the game.
3. Press the **…** button on the right side of the Deck, then go down to the battery picture (**Performance**).
4. Move **Performance Overlay Level** to **2**. The frame rate shows at the top. Press **…** again to close.
5. In the game's Settings choose Medium quality when it exists (demo version 6), and a render scale of 70%.
6. Stand in the three spots for a minute each. Write down the usual number and the lowest.

It should stay at 36 or more with no limit, and never drop under 30. If somebody has recorded a log on a Deck, `python3 Tools/measure-speed.py --target Deck` and the file judges it by the Deck's numbers.

## If it doesn't work

| You see | Try |
| --- | --- |
| *Nothing was recorded* | Click in the game first, then tap Left Shift + F2. If that does nothing: `SDL_VIDEODRIVER=x11 python3 Tools/measure-speed.py …` |
| *…too short to judge* | The keys were held, or tapped twice. Tap once and wait the whole minute |
| *This looks like a 60 fps limit* | The game or the screen is holding it back. Step 4 |
| *There's no packaged game* | Check the folder's name. Type `ls ~/Dev/Builds` to list them |
| No small display in the game | MangoHud isn't reaching it. Paste everything in the terminal to Claude |
| Very different numbers every time | Something else is using the PC. Restart it, and measure before opening anything |

**Done when:**

- [ ] All three spots have a recording, and every line has a ✓
- [ ] Anything with a ✗ is written down as an issue, with the spot and the number

---

[← Making a build](making-a-build.md) · [Builds and releases](../builds-and-releases.md) · [Windows builds →](windows-builds.md)
