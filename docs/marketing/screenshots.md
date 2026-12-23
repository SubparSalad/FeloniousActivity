# Screenshots and clips: the shot list

*Written on 22 December 2026, ahead of the build. The camera spots come from the measured room, and nothing here has been tried in Unreal yet.*

**The short version.** At the end of every build week, take **the same four pictures from the same four spots**. It takes about two minutes and you'll never be able to go back for them. Take one more picture of whatever is new that week. The store's screenshots come much later, after the room has its real art, and there's a list for those too.

- [Two kinds of picture](#two-kinds-of-picture)
- [The four marks](#the-four-marks), every week
- [Week by week](#week-by-week), what else to take
- [Taking a picture, click by click](#taking-a-picture-click-by-click)
- [Saving a clip](#saving-a-clip)
- [The store's screenshots](#the-stores-screenshots)
- [Every file the store asks for](#every-file-the-store-asks-for)

## Two kinds of picture

| | **Progress pictures** | **Store screenshots** |
| --- | --- | --- |
| When | Every week, from build week 2 | Once, after demo version 2 works and the room has its art |
| What the room looks like | Gray boxes, and that's the point | Finished |
| Where they go | Devlogs, clips, the weekly test on somebody nearby, and the "one year apart" post | The Steam page and the press kit |
| Size | Whatever your game window is | Exactly 1920x1080 or bigger |

**Don't skip the gray pictures because they look unfinished.** A picture of a gray closet next to the same closet a year on is one of the few posts that needs no explaining, and you can only make it if you took the first one.

## The four marks

![The four marks, drawn from the measured room: from the bed, the closet, the front door and the whole room](storyboard/marks.png)

You type a line into the game's console, and it puts you on the spot, looking the right way.

| Mark | What it shows | Type this | From |
| --- | --- | --- | --- |
| **1. From the bed** | The first thing the player ever sees | `BugItGo -120 130 100 -6 5 0` | Week 2 |
| **2. The closet** | The pot, the plant and the lamp | `BugItGo 130 140 100 -29 14 0` | Week 2, and it gets good in week 5 |
| **3. The front door** | The door, the chain and the cash jar's shelf | `BugItGo -120 -60 100 -10 -112 0` | Week 2 |
| **4. The whole room** | Everything at once, from beside the front door | `BugItGo -120 -190 100 -14 50 0` | Week 2 |

The six numbers are where you stand (X, Y, Z), then how far you look down, which way you face, and tilt. **After each one, type `Walk`.** `BugItGo` leaves you floating like a ghost, and `Walk` puts your feet back on the floor.

**Keep these the same every time:**

- **The closet door wide open.** Press E on it once before you start.
- **Six in the evening.** From build week 4, type `fa.Time 18 0`. The clock keeps running, so type it again before mark 3.
- **Your settings.** The same field of view and brightness as last week.

**Which ones can go anywhere?** Marks 1, 2 and 4 look into the closet, so they show the plant from week 5 on. For a version without product, shut the closet, clear the table and take 1, 3 and 4 again. None of the four shows a hiding place.

**If you'd rather type one word,** paste this to Claude once build week 4 is done:

> Add a console command `fa.Mark`, for test builds only. `fa.Mark 1` to `fa.Mark 4` put the player on the marks in `docs/marketing/screenshot-marks.csv`, standing on the floor, at 18:00, with on-screen debug messages off. `fa.Mark 0` turns the messages back on. Tell me how to try it.

## Week by week

The clips, with their dates and captions, are in the [calendar](calendar.md#january-to-july-2027-demo-version-1). This table is the picture that goes with each. **In view** means product is on screen: those stay off TikTok.

| Build week | Besides the four marks, take | Stand at, or open | In view | You'll want it for |
| --- | --- | --- | --- | --- |
| Sessions 1 to 20 | The first room you can walk in, from the bed | Mark 1 | No | The oldest picture you'll have |
| 1 | Nothing | | | |
| 2 | The front door stopped on its chain | `BugItGo -122 -196 100 -14 -122 0` | No | [Playtest week 2](../playtest/README.md): show somebody mark 1 and ask what they'd look at first |
| 3 | The landlord's note on the fridge | `BugItGo 180 -20 100 -14 -18 0` | No | A post that's only his capital letters |
| 4 | Mark 1 twice: `fa.Time 12 0`, then `fa.Time 20 0` | Mark 1 | No | Playtest week 4: *"What time of day is it?"* |
| 5 to 6 | Mark 2 at **each of the four stages** | Mark 2 | Yes | Playtest weeks 5 and 6, and [devlog 4](devlogs/04-the-plant-that-drowned.md) |
| 7 | Mark 2 three times: healthy, tired, sick | Mark 2 | Yes | Playtest week 7 |
| 8 | Dry soil, then wet soil | Mark 2 | Yes | Devlog 4 |
| 9 | Night, closet **shut**, the light leaking out around the door | Mark 1, `fa.Time 22 0` | No | The best gray picture of the year. Take several. |
| 10 | The tray with a bud half trimmed | `BugItGo 10 112 100 -55 -90 0` | Yes | |
| 11 to 12 | The scale at 3.4 g | The scale | Yes | A rehearsal for store shot 2 |
| 13 | The name prompt, with a good name half typed | The name screen | No | Asking people what they'd call theirs |
| 14 | Lenny's first order text | The phone | No, but it names product | A rehearsal for store shot 5 |
| 15 to 16 | A customer behind the chain, looking at you | `BugItGo -122 -196 100 -6 -122 0` | No, before the bag goes out | The first picture with a person in it |
| 17 | The price, while they think about it | The haggle screen | Yes | |
| 18 | The cash jar almost empty, then nearly full | `BugItGo -65 -170 100 -10 -90 0` | No | [Devlog 5](devlogs/05-four-empty-days.md) |
| 19 | The eviction screen. You'll see plenty of it while testing. | The end screen | No | "I lost my apartment to a spreadsheet" posts |
| 20 to 21 | The day's summary, on a day worth telling | The summary screen | No | A rehearsal for store shot 8 |
| 22 | Nothing new to see. Record the four marks as clips, with sound. | All four | Yes | The "sound on" clip |
| 23 | Whatever broke in the funniest way | Wherever it happened | | |
| 24 | The four marks in the build the testers play. **No pictures of testers** unless they said yes. | All four | Yes | The "before" of the art pass |
| 25 to 26 | The four marks, plus gray versions of store shots 2, 5, 6 and 8 | As below | Mixed | Finding out which store shots don't work, before anybody paints anything |

**If a week goes badly,** do the four marks and skip the rest. If a month goes badly, do the four marks on the last day of it.

## Taking a picture, click by click

### In the editor, for progress pictures

1. **Hide the test readouts.** Do this once, when each appears:
   - The numbers floating over the plant (from build week 5): open `BP_Plant`, click **DebugText** in the Components panel, and in Details, under **Rendering**, tick **Hidden in Game**. Untick it when you need the numbers.
   - The simulation readout (from build week 10): close it with the same console command that opened it.
2. Next to **Play**, click the **⋮** menu and choose **New Editor Window (PIE)**. The game opens in its own window. Click inside it.
3. Press **`** (left of **1**). The console opens. Type `DisableAllScreenMessages` and press Enter. That hides the colored test messages in the corner. `EnableAllScreenMessages` brings them back.
4. Open the closet door with E, and set the clock (from week 4): `fa.Time 18 0`.
5. Type mark 1's line and press Enter. Type `Walk` and press Enter. Compare what you see with the drawing above.
6. Close the console with **`**, and press **F9**. That saves a picture with the game's own screens and captions in it.
   - Click inside the game first. In the Blueprint editor, F9 sets a breakpoint instead.
7. Do the same for marks 2, 3 and 4.
8. Press **Shift+Esc** to stop playing (**Esc** before build week 3).

**Where they are:** in your project folder, under `Saved/Screenshots/`, in a folder with a name like `LinuxEditor`. In Dolphin, go to the project folder, then **Saved**, then **Screenshots**.

**Move them out.** The project's `Saved` folder isn't kept on GitHub and it may get cleaned out.

1. The first time, make a folder. In the terminal: `mkdir -p ~/Dev/Marketing/pictures`
2. In Dolphin, drag the new pictures there and choose **Move Here**.
3. Rename each with **F2**: date, week, mark. For example `2027-03-15_week07_mark2.png`. Named like this, they sort themselves into a year.

**Don't put them in the repository.** Every version of a picture counts toward [GitHub's free space](../guides/saving-your-work.md#big-files-and-githubs-free-space). The [weekly backup](../guides/backups-and-recovery.md#the-weekly-backup) copies `~/Dev/Marketing` instead.

### In a test build, for store screenshots

A build looks like the finished game and fills the screen, so the size comes out right.

1. Make one with [Making a build, part 2](../guides/making-a-build.md#part-2-a-test-build-for-yourself), and start it.
2. Open the console and type `r.SetRes 1920x1080f`. The `f` means full screen. If your screen is bigger, `r.SetRes 2560x1440f` gives you room to trim the edges.
3. In the game's settings, turn captions on and leave text at its normal size. Leave the HUD on.
4. Set up the shot, close the console, press **F9**.
5. The pictures are in the build's own `Saved/Screenshots/`. The build script prints where that is, after **It saves in:**.
6. **Check the size.** In the terminal, type `file ` with a space, drag the picture into the window, and press Enter. It should say `1920 x 1080` or more. Steam turns away anything smaller.

**Take ten of each and keep one.** Move a step, wait for the car, let the lamp swing. Choosing is most of the work.

### If it doesn't work

| You see | Try |
| --- | --- |
| The console says the command isn't recognized | Check the spelling. `BugItGo` works in the editor and in test builds, not in a shipping build. |
| You're floating, or sinking into something | Type `Walk`. If you're inside furniture, something moved since the marks were measured: stand where the drawing was taken from and type `BugIt`, which prints where you are now. Tell Claude the new numbers. |
| The marks don't work at all | Move the **Player Start** to the X and Y, turn it to the fifth number, and press Play, [as for the trailer](trailer.md#how-to-film-it) |
| F9 does nothing | Click inside the game and try again. Or press **Print Screen** and pick the window in Spectacle, which is fine for progress pictures. |
| The picture is black, or much too bright | The room's `Exposure` is off for that hour. Try `fa.Time 18 0` first. |

## Saving a clip

GPU Screen Recorder can keep the last half minute in memory all the time, so you save the good accident after it happened.

1. If you haven't yet: `sudo pacman -S gpu-screen-recorder gpu-screen-recorder-ui kdenlive`
2. Open **GPU Screen Recorder** from the application menu. Pick **Replay**, choose your screen, 60 frames a second, and 30 seconds. Turn it on whenever you sit down to test.
3. In its settings, look up which keys save the replay, and write them on a note next to your screen.
4. When something good happens, press them. Then type one line in a notes file: what it was, and the week.
5. On Friday, open the best one in **Kdenlive**. Cut to 10 to 30 seconds, starting on the moment and not before it. Add one line of text. Export at 1920x1080.
6. For an upright clip, crop the middle third. [Keep the subject there](trailer.md#short-vertical-clips) when you film.

Your whole screen may be in the recording. Before you post, watch it once looking only for names, messages and folder paths.

## The store's screenshots

The [store page's brief](steam-store-page.md#screenshot-brief) has eight shots in order. This adds how to take each, and two spares.

| # | Shot | Where | Set the room up like this | All ages? | Ships in |
| --- | --- | --- | --- | --- | --- |
| 1 | **The knock** | Through the peephole | Evening. The deputy's hand still up from the second knock. | Yes | Demo version 2 |
| 2 | **The scale** | The scale screen | Buds going onto the pan, 3.4 g of a 3.5 g order | No | Version 1 |
| 3 | **What gave you away** | The file, after an arrest | A case with four or five clues from different people | Yes | Stage 2 |
| 4 | **The street** | `BugItGo -110 225 100 -50 90 0` | Night, room dark, the car slowing under a streetlight. Don't step back: farther than 35 cm from the window, the near lane is gone. | Yes | Demo version 2 |
| 5 | **The order** | The phone in hand | A regular's text with an amount, your product's name and a time | No | Version 1 |
| 6 | **The grow** | Mark 2 | Night, plant in flower, lamp low | No | Version 1, after the art |
| 7 | **The crew** | `BugItGo 20 40 100 -6 122 0` | One at the window, one counting cash, closet shut | Yes | Stage 3 |
| 8 | **The day's end** | The summary screen | A believable day: some money, one close call | Yes | Demo version 2 |
| 9 | **Nadia at the chain** (spare) | `BugItGo -122 -196 100 -6 -122 0` | Her sleeve over her nose, the caption on: *"I could smell your door from the stairwell."* | Yes | Demo version 2 |
| 10 | **The landlord's text** (spare) | The phone in hand | *"ARE YOU RUNNING A TANNING SALON."* in the middle of the screen | Yes | Demo version 2 |

**Why the spares.** Steam asks you to mark at least four screenshots as suitable for all ages. If the page goes up early, with only the one-room demo, shots 3 and 7 don't exist yet, and only three of the other six are free of product. Shots 9 and 10 make it five.

| Page | Use, in this order | All ages |
| --- | --- | --- |
| **Early page,** one-room demo only | 1, 9, 2, 4, 6, 10, 5, 8 | 1, 9, 4, 10, 8 |
| **Early Access page** | 1 to 8, as in the brief | 1, 3, 4, 7, 8 |

The first few are all most people see, so they alternate: the threat, a person, what your hands do, the threat again.

**Before you upload any of them:**

- [ ] It's from the build people will play, with nothing painted in afterward. No captions, logos, quotes or concept art: Steam wants the game itself.
- [ ] 1920x1080 or more, wide, and not blown up from something smaller
- [ ] No test numbers, no `stat fps`, no mouse pointer
- [ ] Nobody is using product, everyone is an adult, and no hiding place shows ([content rules](../content-rules.md))
- [ ] No real brand on anything, including textures from bought packs
- [ ] The ones marked all ages show no product, no jar of it, and no text naming it
- [ ] Shrunk to the size of a phone, you can still tell what's going on
- [ ] Somebody who doesn't know the game looked at the first four for ten seconds and could say what you do in it

## Every file the store asks for

Sizes were read on Valve's own pages on 22 December 2026. **A picture that's one pixel off gets turned away**, so export at the exact size.

| File | Size | Needed? | Who makes it, and from what |
| --- | --- | --- | --- |
| Screenshots | 1920x1080 or bigger, wide | At least 5, and 4 marked all ages | You, from this page |
| Trailer | 1920x1080 | Yes for a good page | [Trailer page](trailer.md) |
| Header, small, main and vertical capsules | 920x430, 462x174, 1232x706, 748x896 | Yes | Drafts are drawn. [The blinds is picked](logo-and-capsules.md) |
| Library capsule, hero and logo | 600x900, 3840x1240, and 1280 wide or 720 tall | Yes | The logo is drafted (the blinds). The other two are still to draw |
| Library header | 920x430 | Optional | Steam uses the header capsule without it |
| Shortcut icon | 512x512 or 256x256 | Yes | Drafted with the logo. It's what sits on a desktop. |
| App icon | 184x184, .jpg | Yes | Drafted with the logo. It shows small in the library and in chat. |
| Page background | 1438x810 | Optional | The hallway at night, dark |
| Event cover | 800x450 | For each Steam post, once the page is up | A crop of a store screenshot, with no small text |
| Event header | 1920x622 | Optional | Mark 4, cropped |

**What costs money: nothing on this page,** unless you decide to pay an artist for the capsule. The [store page draft](steam-store-page.md#capsule-art-brief) suggests it, and it's your decision when the time comes.

## What we couldn't check

- **None of the commands have been tried in Unreal 5.9 on Linux.** `BugItGo`, `Walk`, `DisableAllScreenMessages` and F9 are Unreal's own and long-standing. The marks were checked by drawing them from the floor plan, where the closet door, the table and the walls are all clear of where you stand.
- Whether the real field of view matches the drawings. They use 90 degrees, Unreal's normal one.
- The name of the folder inside `Saved/Screenshots/` on Linux
- Which keys GPU Screen Recorder uses. It shows them in its own settings.

## Changing the marks

They're in [screenshot-marks.csv](screenshot-marks.csv). Change a number there and in the table above, then run `python3 Tools/make-storyboard.py --marks` to draw them again. It tells you if the two don't match. **Try not to.** The point of a mark is that it never moves.

## Sources

Read on 22 December 2026.

- Valve: [every store picture](https://partner.steamgames.com/doc/store/assets?l=english), [standard assets](https://partner.steamgames.com/doc/store/assets/standard?language=english) and [library assets](https://partner.steamgames.com/doc/store/assets/libraryassets?l=english)
- Epic: [taking screenshots](https://dev.epicgames.com/documentation/en-us/unreal-engine/taking-screenshots-in-unreal-engine) and [the cheat commands](https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Engine/UCheatManager), which `BugItGo` and `Walk` belong to
- Forum: [F9 takes a picture with the screens in it](https://forums.unrealengine.com/t/disable-keyboard-shortcut-for-screen-capture-after-packaging/380860/6)
- [Hiding the on-screen messages](https://kumquat-chameleon-a2p4.squarespace.com/blog/quick-dev-tip-64-ue4-ue5-hide-all-screen-messages)
