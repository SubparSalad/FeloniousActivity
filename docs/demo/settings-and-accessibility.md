# Settings and accessibility

Every setting the one-room demo needs, which version it arrives in, where it is saved, and how to build the screen in Unreal 5.9. It also checks that a player who can't hear, can't tell colors apart, can't hold a button or gets motion sick can still play a game that shows its information through the room.

**Status:** the rules are built and tested as plain C++ ([`SettingsModel.h`](../../Plugins/FeloniousSim/Source/FeloniousSim/Public/UI/SettingsModel.h)); the screen is designed, not built. The settings are data: [`DT_Settings`](../../Data/UI/DT_Settings.csv), [`DT_SettingOptions`](../../Data/UI/DT_SettingOptions.csv) and [`DT_SoundCaptions`](../../Data/UI/DT_SoundCaptions.csv), checked by `python3 Tools/check-data.py`. There is no Unreal project here to try things in, so [the last section](#what-hasnt-been-tested) lists what still needs a look in the editor. Translation has its own page: [keeping the text translatable](../translation/README.md).

## The short version

- **Version one ships 21 settings**, most of them one or two nodes each. Three matter most: **text size**, **sound captions** and **hold to use**. They're cheap now and expensive to add once twelve screens exist.
- **Two things to do before the first widget (week 3),** because changing them later means redoing every screen: set Unreal's font resolution to 72 DPI, and make every piece of text through one shared text widget. Steps are [below](#week-3-before-the-first-widget).
- **FSR can't run in the Linux build.** AMD's Unreal plugin supports DirectX 12 on Windows only. Unreal's own upscaler, TSR, works on Linux and is already on. The director chose TSR on 21 December 2026 ([why](#fsr-doesnt-work-here-use-tsr)).
- **The room mostly passes.** Of the 15 things version one tells the player, 11 already work without sound and without color. Four needed a fix; three are fixed in this change (rent day, the greyed reasons, good and bad news in the summary) and one is a step of [build week 7](../guides/build-weeks/weeks-05-09.md#week-7-plant-health-you-can-see) (burnt tips curl up as well as turning brown).
- **Version 2's thirty seconds to hide is the biggest gap.** Its only clock is how loud the knocks are. The door has to shake harder too, and the captions have to say so.
- **No difficulty options in version one.** The fun check has to measure one game. They arrive in version 6 as rules of the run, not as settings.

## Where each setting is saved

There are four places, and mixing them up causes the classic bugs: a new run that wipes your key bindings, or a laptop that starts at the desktop's resolution.

| Saved in | What goes there | Why |
| --- | --- | --- |
| **`GameUserSettings.ini`**, Unreal's own file | Window, resolution, frame limit, vsync, render scale, quality, language | Unreal applies it before the first frame. It belongs to one PC: Valve asks games not to sync display settings between a Steam Deck and a desktop ([Steamworks](https://partner.steamgames.com/doc/steamhardware/recommendations)) |
| **`SG_Settings`**, a small save of ours in the slot `Settings` | Everything else on the settings screen, and which first-use hints this player has finished with | It belongs to the player, so it survives a new run and an eviction. It's the one thing a co-op guest's PC saves ([multiplayer plan](../multiplayer.md)) |
| **Enhanced Input's own save** | Changed keys (version 6) | Unreal's key-changing system keeps its own save file. Don't copy it into ours |
| **The run's save** | Difficulty and day length (version 6) | They change what the numbers mean, so they travel with the run, and in co-op the host's run decides |

**Keep `SG_Settings` simple:** one **Map** from the setting's row name to its value, both text (`TextSize` → `130`). A setting that isn't in the map uses its `DefaultValue` from the table. So a new setting in a later version needs no save upgrade, and **Defaults** is just "empty the map for this tab".

## Every setting

The tables hold the names, help lines, limits and defaults. Version 1 rows are the only ones to build now.

### Controls

| Setting | Choices | Default | Version | What it does in Unreal |
| --- | --- | --- | --- | --- |
| Look speed | 0.1× to 3× | 1× | 1 | Multiplies the mouse input before **Add Controller Yaw Input** and **Pitch Input** |
| Invert look up and down | On, Off | Off | 1 | Multiplies pitch by −1 |
| Field of view | 70° to 110° | 90° | 1 | **Set Field of View** on the player's camera |
| Camera movement | Full, Reduced | Full | 1 | Reduced: cut to close-ups (blend time 0), no sway or shake |
| Hold to use | Hold, Press on and off | Hold | 1 | See [hold to use](#hold-to-use) |
| Interaction hints | Always, First time only, Off | Always | 1 | The look-at prompt. The reason something *can't* be used shows even on Off |
| Countdown while hiding | On, Off | Off | 2 | A ring for the thirty seconds (#273) |
| Change keys | a page | | 6 | [Changing keys](#changing-keys) |
| Stick look speed, stick dead zone, controller vibration | sliders | 1×, 20%, 100% | 6 | With controller support (#104) |

Controller vibration was drawn on the version one screen. It moved to version 6 with the controller, since a setting that does nothing makes players doubt the rest. Camera movement took its place.

### Sound

Every sound belongs to exactly one group, and each group is one slider.

| Slider | Group | What's in it | Version |
| --- | --- | --- | --- |
| Everything | | All of it | 1 |
| Phone and knocks | Cues | Sounds that want an answer. Nothing else may use this group, so a player can turn everything down but these | 1 |
| Things you do | Effects | Pouring, snipping, the scale, sealing, cash, doors | 1 |
| Room and street | Background | The lamp's hum, the building, the weather | 1 |
| Music | Music | The radio, the neighbor's song, the score | 1 |
| Voices | Voices | Voicemail and anyone who speaks aloud | 3 |

The browser game also has **Mute**, a switch above the sliders that silences everything and leaves them where they are. A phone needs silence in one press; the PC game has the first slider. It has a **Music** switch too: off, the music isn't even downloaded.
| Mono sound, Mute in other windows | | For hearing in one ear, and for a second monitor | 6 |

If the first music or background sound lands after version one, change that row's `Version` so the slider doesn't show up with nothing behind it. Music ducks under Cues, so a knock is never buried.

### Display

| Setting | Choices | Default | Version | What it does in Unreal |
| --- | --- | --- | --- | --- |
| Window | Borderless, Window, Fullscreen | Borderless | 1 | **Set Fullscreen Mode** |
| Resolution | what the screen offers | the screen's own | 1 | **Set Screen Resolution**. Greyed out in Borderless, which always uses the desktop's resolution |
| Frame rate limit | 30, 60, 120, No limit | 60 | 1 | **Set Frame Rate Limit** (0 is no limit). 40 joins in version 6 for the Deck |
| Match the screen's refresh | On, Off | On | 1 | **Set VSync Enabled** |
| Brightness | 50% to 150% | 100% | 1 | [Not settled](#what-hasnt-been-tested): try the console command `gamma` first |
| Render scale | 50% to 100% | 100% | 1 | **Set Resolution Scale Value**; TSR fills in the rest |
| Quality | Low, Medium, High, Very high | picked by the PC | 6 | **Set Overall Scalability Level**. First launch: **Run Hardware Benchmark**, then **Apply Hardware Benchmark Results** |

All but Brightness come from **Get Game User Settings**, and nothing changes until **Apply Settings**. After a window or resolution change, show "Keep these settings?" for 10 seconds: **Confirm Video Mode** keeps it, **Revert Video Mode** then Apply puts the old one back.

### Captions and reading

| Setting | Choices | Default | Version | Notes |
| --- | --- | --- | --- | --- |
| Sound captions | On, Off | Off | 1 | Speech always shows, whatever this says. The words are in `DT_SoundCaptions` |
| Text size | Normal, Large, Largest | Normal | 1 | 100%, 130%, 160%. Applies to everything you read, not only captions |
| Caption background | 0% to 100% | 75% | 1 | |
| Caption time | Normal, Longer, Longest | Normal | 1 | 1, 1.5 or 2 times the reading time |
| Caption size, aiming dot, outline what you look at | | | 6 | Splits caption size from text size; a bigger dot, or none; a bright edge on the thing in reach |
| Language | the languages built in | the PC's | 6 | Only once a second language ships ([translation](../translation/README.md)) |

Settings opens from the title screen, so a deaf player can switch sound captions on before the first knock.

## Difficulty and pacing: rules of the run, not settings

| Option | Choices | When | Where |
| --- | --- | --- | --- |
| Difficulty (#218) | Relaxed, Normal, Realistic | Version 6 | One row each in `DT_GameRules`, picked on **New run** |
| Day length | 15, 24 or 30 real minutes | Version 6 | `RealMinutesPerGameDay` |
| Time to answer the door | the row's `DoorWaitMinutes`, or twice that | Version 6 | A longer day already stretches it in real seconds |
| Time to hide | 30 or 60 seconds, or until you answer | Version 6 | With version 2's hiding rules |

**Version one has none of these.** The fun check asks whether one game is fun, and mixed difficulties would blur the answer. A tester who needs more time can be given a longer day by changing one number.

**Day length is the safe one.** The [balance sweep](../balance/week-one.md) found it changes how long everything feels and not what happens, because growth, rent and orders all run on the game's clock. So a player who reads slowly, or plays with one hand, can take a 30-minute day without getting a different or easier game. Offer it on its own, not hidden inside "Relaxed".

The run's save already stores which `DT_GameRules` row it was started with ([Saving.md](../../Plugins/FeloniousSim/Saving.md)), so presets need no new save format. Day length does need a place there.

## What the room tells you, checked cue by cue

The design's best idea, information in the room and not in meters, is also its biggest accessibility risk: if a cue is only a sound or only a color, some players never get it. Rule 4 of [the first ten minutes](first-ten-minutes.md) already says every result shows twice, once for the eyes and once for the ears. This table checks version one against a harder rule: **each cue must work without sound, and without color.**

| The player needs to know | Without sound | Without color | In words | Verdict |
| --- | --- | --- | --- | --- |
| What time it is | Clock hands, daylight | Hands, and light against dark | The phone's status bar | Passes |
| How much money there is | How full the jar is | The fill height | Hold E: "You count it: $161." | Passes |
| The plant is thirsty | Leaves droop, soil goes pale | Droop, and pale soil is much lighter than wet soil for everyone | The night's plant line | Passes |
| The pot is full | Water drips and puddles | The puddle | *[Water drips from the pot]* | Passes |
| The plant is drowning | Dark, shiny soil, and droop | Darkness and shine | The night's plant line | Passes |
| **The tips are burnt** | Brown tips, a harsh pool of light | **Brown against green nearly disappears** for the two common kinds of color blindness | The night's plant line | **Fixed in the plan: burnt tips curl up and go dark brown,** and dark against pale still shows on a small or hanging leaf that hardly curls. Not built yet |
| The plant is stretching | Long, thin stems | Shape | The night's plant line | Passes |
| The plant is ready | The ripe look | Bud shape and size | "Harvest" instead of "Harvest (early)" | Passes |
| A text came in | The phone rattles, its screen lights up | Movement and light | *[Phone buzzes]* | Passes. From inside the closet a deaf player only gets the caption |
| Someone's at the door | The door rattles in its frame | Movement | A caption with that person's own knock | Passes |
| Who's talking | | Their name comes first, in capitals | Captions, always on | Passes |
| What the bag weighs | The scale's display | Digits | | Passes |
| **Why something can't be used** | | | A greyed reason | **Fixed: the grey was too dark to read** (contrast 3.0 to 3.9 on its panels, where 4.5 is the usual floor). Now 4.8 or more |
| **When rent is due** | The note, the summary's week of dots | **Was only an amber dot** | "Rent $160 is due in 3 days" | **Fixed: the rent dot is bigger and has a $** |
| **A good or bad day** | | **Was green against red** | Words, + and − signs | **Fixed: good news is blue** |

One more thing passes on purpose: a light bag looks like any other, for everyone. That's a secret the game keeps, not a missing cue.

**Two things to test when the plant is built (weeks 5 to 7):** look at it in a grayscale screenshot, and at **Low** quality. Unreal's Low setting turns Lumen off, so the light in the closet will look different, and the plant still has to read.

### Version 2 needs more

- **Thirty seconds to hide (#273)** is told only by knocks getting louder. A deaf player, or anyone playing muted, has no clock at all. Make the door do the same thing: it jumps, then shakes harder, then doesn't stop. Three captions say it in words (`Knock_Police`, `Knock_PoliceLouder`, `Knock_PoliceLast` in the table), and the **Countdown while hiding** setting adds a ring for anyone who wants one.
- **Smell** can't be seen or heard, so it always needs words. Ash's thoughts already do this.
- **Noise complaints** (`NoiseHour`) come from fans the player may not hear. The fan needs to visibly shake, or the prompt on it to say it's loud.
- **The patrol car** shows as red and blue light crossing the ceiling. Say it in a caption too, and see [flashing](#motion-and-flashing).

### The rule for every new sound

`DT_SoundCaptions` has a column called `SeenAs`: what the room shows at the same moment. The data check refuses a row that leaves it empty. So nobody can add a sound that carries news without deciding how a deaf player gets it. It also refuses a visitor whose knock has no caption, and a caption whose sound file is missing.

## Color

**Safe colors for everyone, no colorblind mode.** The [screens page](../ui/README.md) listed colorblind modes (#219) for stage 4. The recommendation is to meet #219 without one:

- Unreal's built-in correction (**Set Color Vision Deficiency Type**) tints the whole screen, room and all, and developers report that it works badly. Valve says plainly not to rely on full-screen filters for its Color Alternatives tag ([Steamworks](https://partner.steamgames.com/doc/accessibility_features?language=english)).
- The screens use very few colors, so they can be safe from the start.

These are the ones that carry meaning. [The visual style guide](../look/visual-style.md) has the rest, and `python3 Tools/make-style-sheet.py --check` measures them all.

| Color | Hex | Used for | Always comes with |
| --- | --- | --- | --- |
| Text | `#f3f1ec` | What you read | |
| Quiet text | `#a7adb6`, `#9299a6` | Timestamps, reasons, second lines | |
| Focus | `#f2b134` amber | The selected button, what you chose, rent day, a new text | A thicker border, a bar, a $, the number of texts |
| Good | `#6fb7e9` blue | Money in, Saved, done | A + or a ✓ |
| Bad | `#e8836b` red | A refusal, a close call | The words |

The old good color was green. For the two common kinds of color blindness, green and this red came out almost the same (a difference of 15 where normal vision sees 72, using the Machado 2009 simulation). Blue keeps them apart at 54 and 69.

## Text size

Everything is designed at 1920 × 1080. A Steam Deck's screen is 1280 × 800, so Unreal shrinks it all to about 74%.

| Size in the design | On a Steam Deck, a capital letter is | Good for |
| --- | --- | --- |
| 16 px | 8.6 px tall, **under Valve's 9 px floor** | Nothing |
| **20 px** | 10.8 px | The smallest text allowed: timestamps, key names, second lines |
| **24 px** | 12.9 px, over Valve's recommended 12 | Anything you're meant to read: texts, prompts, menus |
| **28 px** | 15.1 px | Captions |

Valve says the smallest character on screen must never drop below 9 px at 1280 × 800, and recommends 12 ([Deck compatibility](https://partner.steamgames.com/doc/steamhardware/compat?l=english)). The phone screens were drawn with text as small as 15 px, so they've been redrawn, and `Tools/make-ui-wireframes.py` now refuses to draw anything under 20.

**Largest (160%)** turns 24 px text into 38 px, which is what Steam asks for before a game can claim **Adjustable Text Size** (text that scales to 38 px at 1080p). The data check keeps it that way. At Large and Largest, the smallest text uses the same size as body text, so nothing is left behind at 32. Steam doesn't say whether it measures the font size or the letters themselves; check before claiming the tag.

**What has to give at 160%:** the phone keeps its size and its pages scroll. Buttons grow downward and wrap to two lines. No text box has a fixed height. Test each screen at Largest when it's built; it finds some of the problems another language would. [Text that's made longer on purpose](../translation/README.md#the-stretched-text-test) finds the rest: with that, 50 things didn't fit that did in English.

## Captions

Version one has no voices, so captions *are* the dialogue.

- **Length.** Guidelines ask for at most about 40 characters a line and two lines, three at a push ([Xbox guideline 104](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/104)). Version one's 38 door lines all fit in three (3 take one line, 29 take two, 6 take three). In the whole demo, 9 of 346 need four or more. `WBP_Captions` should split a long line into pages at a sentence end, not shrink it.
- **How long they stay.** Work it out from the line, never a fixed number of seconds: about one second, plus one for every 15 characters, times the **Caption time** setting. That gives Lenny's coupon line about 7 seconds. Keep both numbers as variables on `WBP_Captions` so they can be tuned.
- **Choices wait.** Hold your price or Meet in the middle has no timer. Keep it that way: Steam's **Playable at Your Own Pace** tag asks for exactly that.
- **Name first.** The speaker's name comes first, in capitals. A color per speaker is fine as an extra, never alone.
- **Look.** Inter (a plain sans-serif), 28 px, on a dark box whose darkness is a setting.
- **Ours, not Unreal's.** Unreal 5.9 has a Subtitles and Closed Captions plugin, but it shows one subtitle of each kind at a time and is built around voice files. Look at it again in version 3 when voicemails get voices.

## Motion and flashing

**Camera movement: Reduced** cuts instead of gliding to the scale and to notes, and turns off sway and shake. Version one has no head bob, and should stay that way. The steady dot in the middle of the screen also helps with motion sickness. When [nerve](../mechanics/09-nerve.md) makes the player's hands shake, Reduced has to stop the camera from shaking with them.

**Flashing is a rule, not a setting.** Nobody should have to find a toggle to avoid a seizure. Never more than three flashes a second across a large part of the screen, and no strong red flashes at all ([Xbox guideline 118](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/118)). Two places to watch:

- **The hallway's flickering tube** (version 2): a slow, uneven dip in brightness, not a strobe.
- **Police lights:** a soft sweep across the ceiling once, as the story already says. Not a red and blue strobe through the window.

## Hold to use

**Press on and off** changes two kinds of hold:

- **Long holds** (pouring, trimming): press to start, press to stop. Looking away or walking off also stops it, so nobody floods a pot by accident.
- **Safety holds** (seal, sleep, count the jar): press, and the prompt changes to "Again to seal". A second press within three seconds does it.

The server already times holds itself, so this changes nothing for it: the player's PC keeps sending "still using it" until the second press.

Everything in version one is possible with the keyboard and mouse together. Keyboard only (looking with keys) and mouse only aren't promised.

## Changing keys

Changing keys arrives in version 6 with the controller. The [roadmap](../roadmap.md) has it under accessibility (#219) in stage 4, but it's the same work as controller support (#104), which is in version 6 of the demo, so doing them together is cheaper than doing them twice.

**Do two small things from the start,** because they cost a minute each now and an afternoon later:

1. **Name every Input Action when you make it.** Open the `IA_` asset, set **User Settings** to **Player Mappable Key Settings**, and fill in **Name** (`Interact`, never changes) and **Display Name** ("Pick up, open, put down", what the player reads). For `IA_Move` do it on each of the four keys in the mapping context instead, so W, A, S and D can be changed one by one.
2. **Add the arrow keys to `IA_Move`** beside W A S D. It takes two minutes, and gives left-handed testers and anyone with a French keyboard a way to walk in version one.

**In version 6:** switch on **Project Settings → Engine → Enhanced Input → User Settings → Enable User Settings**. Then the page lists every mappable name, listens for a key, and calls **Map Player Key**, **Apply Settings** and **Save Settings**. **Reset Key Profile to Default** undoes it all. Warn when a key is already used, and always leave Esc working. Prompts must show the player's own key, so the prompt widget asks Enhanced Input which key an action has, and never has "E" typed into it.

## Graphics, on Linux and the Steam Deck

### FSR doesn't work here: use TSR

The first plan was AMD's FSR for upscaling. That can't be done in the build this project makes:

- AMD's Unreal plugin supports Unreal 5.3 to 5.8, on **Windows with DirectX 12 only** ([AMD](https://gpuopen.com/learn/ue-fsr4/)). The latest version still can't run through Vulkan ([OC3D](https://overclock3d.net/news/software/amd-brings-fsr-4-1-2-to-unreal-engine-5-with-an-official-plugin/)), and Vulkan is all there is on Linux. No version for 5.9 turned up.
- The one developer found trying to build it on Linux couldn't get it to compile ([Unreal forums](https://forums.unrealengine.com/t/bug-help-compiling-amd-fsr3-plugin-for-linux-on-ue-5-6-1-cascading-clang-linker-errors/2699974)).

**Temporal Super Resolution (TSR)** does the same job, comes with Unreal, runs on every brand of graphics card, and is already on by default. **Decided on 21 December 2026: TSR everywhere, and look at FSR again when Windows builds start.** [CLAUDE.md](../../CLAUDE.md) says so too.

### Quality presets (version 6)

Unreal's Low, Medium, High and Epic set everything at once, so there's little to build. What matters is what each does to the light, because the plant is read by its light:

| Preset | Lumen (Unreal's realistic light) | For |
| --- | --- | --- |
| Low | **Off.** Shadows and bounced light change a lot | Old PCs |
| Medium | A cheaper version made for handhelds and low-end PCs | **Steam Deck's starting point** |
| High | Aimed at 60 frames a second on consoles | Your RX 6700 XT, and most gaming PCs |
| Very high | Aimed at 30 frames a second on consoles | Screenshots |

That's from Epic's [Lumen performance guide](https://dev.epicgames.com/documentation/en-us/unreal-engine/lumen-performance-guide-for-unreal-engine), which doesn't mention the Deck or Vulkan.

### Steam Deck, when the demo gets there (stage 4)

Start with: 1280 × 800, Medium, 30 frames a second, render scale 67%. These are starting points to [measure](../guides/measuring-speed.md#on-a-steam-deck), not promises. Then the **Deck Verified** list ([Valve](https://partner.steamgames.com/doc/steamhardware/compat?l=english)):

| Valve asks for | Where we stand |
| --- | --- |
| Everything works with the built-in controls, with no setup by the player | Version 6 (#104). The keys are already designed for both |
| Button pictures match the controller in use | Designed: they follow the last device used |
| **The on-screen keyboard opens by itself for typing** | **A gap.** Naming your product relies on the player knowing Steam + X. It needs Steam's **Show Floating Gamepad Text Input**. "Suggest a name" already gives a way through without typing |
| Runs at 1280 × 800 or 1280 × 720 | Yes, once each screen has been tried in that shape: it's a little taller than 1080p, so anything anchored to the bottom moves |
| No text under 9 px, 12 recommended | Yes, with the sizes above |
| At least 30 frames a second on the default settings | To measure |
| No launcher, no "unsupported device" message | Yes |

Two more for that week. Don't sync `GameUserSettings.ini` through Steam Cloud, so the Deck keeps its own graphics. And Unreal 5.7 Linux builds opened the Deck's keyboard on every launch; the workaround was `SDL_ENABLE_SCREEN_KEYBOARD=0` in the start script ([Unreal forums](https://forums.unrealengine.com/t/steam-deck-linux-builds-always-open-on-screen-keyboard-ue-5-7/2713313)). Check whether 5.9 still does it.

## Building it, week by week

### Week 3, before the first widget

1. **Font size.** **Edit → Project Settings → Engine → User Interface → UMG Fonts → Font Resolution: 72.** Unreal's old default is 96, which draws size 24 text at 32 px, a third bigger than the pictures. Epic recommends 72 for new projects ([Font DPI scaling](https://dev.epicgames.com/documentation/en-us/unreal-engine/font-dpi-scaling-in-unreal-engine)). At 72, a 24 in the picture is a 24 in the widget.
2. **One text widget.** Make `WBP_Text` in `UI/Common/`: a **Text** block with a variable `Role` (an enum: `Small` 20, `Body` 24, `Caption` 28, `Title` 40). In its **Event Pre Construct** it sets the font and size for its role, times the text size setting. At Large and Largest, `Small` uses `Body`'s size. Every screen uses `WBP_Text`, never a plain Text block. Then **Text size** works everywhere, and changing the game's font is one edit.

   Don't use Unreal's **Application Scale** for this. It scales whole screens, and would push the phone off the edge.

Until the settings save exists (weeks 20 and 21), `WBP_Text` uses 100%.

### Weeks 20 and 21: the settings save

`SG_Settings` is made with the rest of the saving work: a **Save Game** object with a **Map** (Name → String) called `Values`, and a **Map** (Name → Integer) called `HintsSeen`. Put loading and one function, `Get Setting`, in the game instance, where every widget can reach it.

**The rules are already written,** in `UI/SettingsModel.h` in the simulation plugin, so the widgets don't work anything out themselves: the value in force (a saved value that no longer fits gives way to a slider's nearest step or the default), ‹ ›, Defaults, "Keep these settings?", hold or press on and off, which captions show and for how long, text size, hints, camera movement and volume. Blueprints can't call plain C++, so when the screen is built Claude adds a thin Blueprint function library that hands it the two tables, `SG_Settings`' maps and, for the rows Unreal saves itself, what **Get Game User Settings** says is in use.

### Week 22: sound groups

Each group is a **Sound Class** (`SC_Music`, `SC_Background`, `SC_Effects`, `SC_Cues`, `SC_Voices`), children of `SC_Master`. Set the right one on every sound as you import it. The sliders then move one **Sound Mix** with **Set Sound Mix Class Override**. A passive mix on `SC_Cues` can lower `SC_Music` while a knock plays.

Sound captions: the event that plays a sound also calls `Show Sound Caption` with the row's name. That looks up `DT_SoundCaptions`, and shows it if the setting is on.

### Week 23: the settings screen

Because the settings are a table, you build **one row widget, not 21 rows**.

1. Import `DT_Settings` and `DT_SettingOptions`, with the row types the simulation plugin brings: **Setting Row** and **Setting Option Row** ([where they live](../../Data/row-structs.md#settings-and-caption-rows-in-the-felonioussim-plugin)).
2. `WBP_SettingRow` has the name on the left, and on the right a **Widget Switcher** with three faces: slider, ‹ choice ›, and a button for pages. On and Off are just a choice of two.
3. `WBP_Settings` has the four tabs, a **Scroll Box**, one line of help text, **Defaults** and **Back**. Opening a tab clears the Scroll Box and adds one `WBP_SettingRow` for each table row with that **Tab** and a **Version** this build has.
4. Claude writes `Apply Setting`: one function with a **Switch on Name** that does the work for each row. A row nobody handles should print a red warning, so a setting can't silently do nothing.

What to paste to Claude is in [week 23](../guides/build-weeks/weeks-23-26.md#settings-before-the-testers-come).

### How to test it

| Try this | You should see |
| --- | --- |
| Change each setting | Something you can see or hear, straight away |
| Quit, start again, then **New run** | Everything as you left it |
| Pick a resolution and wait 10 seconds without touching anything | It goes back by itself |
| **Text size: Largest**, then open every screen | Nothing cut off, nothing overlapping |
| **Sound captions on**, mute your PC, and play a whole day | You never miss a text or a knock |
| A grayscale screenshot of a healthy, thirsty and burnt plant, and the day summary | You can still tell which is which |
| **Press on and off**: water the plant, seal a bag, go to sleep | No button held at any point |
| **Camera movement: Reduced**: use the scale, read the note | The view cuts, it doesn't glide |
| **Two players** (Play As Listen Server): change text size, captions and volume in one window | The other window doesn't change. In the editor both windows share one `Saved/` folder, so after a restart both have the last one saved. On two PCs each has its own |

## What Steam lets us claim

Steam shows accessibility tags on store pages, and players filter by them ([the list](https://partner.steamgames.com/doc/accessibility_features?language=english)). What this plan earns:

| Tag | When |
| --- | --- |
| Custom Volume Controls, Stereo Sound | Version 1 |
| Adjustable Text Size | Version 1 |
| Color Alternatives | Version 1, once the burnt tips curl |
| Playable without Quick Time Events | Version 1 |
| Playable at Your Own Pace | Version 1: no choice has a timer. Check it again after version 2's knock |
| Camera Comfort | Version 1, with field of view, Camera movement and no bob |
| Subtitle Options | Version 6, when caption size is split from text size |
| Adjustable Difficulty | Version 6 |
| Save Anytime | **Not yet.** Steam wants manual saves in separate slots as well as automatic ones. Version 6's three slots are one run each |
| Narrated Game Menus, Playable without Vision | No. Unreal's screen reader support is experimental and doesn't cover Linux |

## Decisions for the director

1. **Upscaling: Unreal's TSR instead of FSR?** Decided: TSR, on 21 December 2026.
2. **Safe colors instead of a colorblind mode?** Recommended and drawn in. Say so if you'd rather have a mode as well.
3. **Changing keys in version 6, not later?** Recommended, since controller support needs the same work.

Nothing is waiting on the last two: they are easy to change until version 6.

## What hasn't been tested

There's no Unreal where this was written. Each of these needs a few minutes in the editor before anyone relies on it:

- **Brightness.** Unreal has no brightness node in Game User Settings. The old way is the console command `gamma 2.2` (2.2 is normal), which people report working in finished builds and changing the menus too, but those reports are from Unreal 4 ([forum](https://forums.unrealengine.com/t/change-gamma-in-runtime/465054)). If it does nothing in 5.9, use the **Gamma** setting of a Post Process Volume that covers the whole level.
- **Fullscreen on KDE.** If it flickers or gives a black screen, delete the `WindowMode_Fullscreen` row. Borderless is enough.
- **TSR's cost on a Steam Deck**, and every Deck number on this page.
- **Which Steamworks version 5.9 ships with.** Valve renamed its "am I on a Deck?" functions in version 1.65 ([GamingOnLinux](https://www.gamingonlinux.com/2026/07/valves-steamworks-sdk-v1-65-brings-changes-for-steam-machine-steam-frame-and-steam-deck/page=1/)).
- **The two-press seal** and the caption timing numbers are guesses to tune with real people.

## Sources

Checked 21 December 2026.

- **Epic:** [Temporal Super Resolution](https://dev.epicgames.com/documentation/en-us/unreal-engine/temporal-super-resolution-in-unreal-engine), [Lumen performance](https://dev.epicgames.com/documentation/en-us/unreal-engine/lumen-performance-guide-for-unreal-engine), [Game User Settings](https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/GameUserSettings), [Enhanced Input user settings](https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/EnhancedInputUserSettings), [font DPI](https://dev.epicgames.com/documentation/en-us/unreal-engine/font-dpi-scaling-in-unreal-engine), [DPI scaling](https://dev.epicgames.com/documentation/unreal-engine/dpi-scaling-in-unreal-engine). Step by step: [changing keys, community tutorial](https://forums.unrealengine.com/t/community-tutorial-enhanced-input-key-rebinding/2654339).
- **Valve:** [Deck compatibility](https://partner.steamgames.com/doc/steamhardware/compat?l=english), [Deck recommendations](https://partner.steamgames.com/doc/steamhardware/recommendations), [accessibility tags](https://partner.steamgames.com/doc/accessibility_features?language=english), [on-screen keyboard](https://partner.steamgames.com/doc/api/isteamutils).
- **Guidelines:** Xbox [text](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/101), [captions](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/104) and [photosensitivity](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/118); [Game Accessibility Guidelines, basic list](https://gameaccessibilityguidelines.com/basic/).
- **Measured here:** caption lengths from `Data/Story/`, contrast by the WCAG formula, color differences with the Machado 2009 simulation of full protanopia and deuteranopia, letter heights from the Inter font file.
