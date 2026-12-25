# The browser game's quality bar

*Version 1.3, 24 December 2026: [one command](#how-the-score-was-taken) now scores this page. Research from 23 December. Prices are what each page said then. Nothing was bought.*

**Closed on 24 December 2026.** No more work goes into the browser game ([why](../proposals/perfect-weed-simulator.md#where-the-game-stands-today)), so the lines that still fail stay that way. The page is kept because much of it holds for any game.

The browser game was to be finished to the standard of a top phone game. This page says what that means, line by line, how today's game scores, what a game in a browser can't reach, and the jobs that close the gap, in order.

| | |
| --- | --- |
| **Fits** | The [browser prototype](../../Tools/prototype/README.md) as a phone game. How it *plays* is on [its own page](mobile-game.md). This page is about how finished it is |
| **What exists** | The checklist: 79 lines in 11 areas. Today's score: **33 pass**. The plan. Nothing in the game changed with this page |
| **What doesn't** | 42 lines fail, and 4 were never measured |
| **Not here** | The Unreal demo, and the rules of the game |

## The short version

**The game under the pictures is already good. The pictures, the movement and the sound aren't there yet.**

- **The finish of a top phone game, not its mood.** Most of them are bright and cheerful. This one stays [worn, cramped, lived-in, muted and lamp-lit](../look/visual-style.md#the-look-in-five-words): dark overall, and bright only where the place earns it, such as the closet under its lamp.
- **Good today.** It starts in under 3 seconds on a slow phone, shows a press within about 30 thousandths of a second, keeps the money right to the cent and loses nothing when you leave. One tap and you're playing, and the first sale comes in about three minutes. Everything looks pressed, all 40 things you do make something move (17 did on 23 December), cards slide in, and the people at the door breathe and blink. A player who does only what the goal strip says keeps the plant alive.
- **Missing today.** Most of what you see is still flat shapes with no light or shadow. With nobody touching, the table, the door and the bed stand perfectly still. Of six rewards only cash flies to where it's counted. Paying the rent, the win of the week, is one line in a list.
- **The first proof is in.** The graphics job's first picture of the closet, built in 3D with real light, already looks like a finished game's. That is the way for every room.
- **The order:** the look first, then movement, sound, people, one interface, the big moments, and the last rough edges. The first sitting (title, closet, table, phone, door, bed) gets finished before anything else is touched.
- **What it can't reach** by itself: people who act like a studio's drawn characters, a buzz on an iPhone, a run that survives on an iPhone, and proof on a real phone. [Each has a way and a price](#what-a-browser-game-can-and-cant-reach).

## How the score was taken

- **The command** measures the 63 lines a machine can judge, all or in part, on the game as it is in your folder. It takes about 12 minutes, because what is timed has to run by itself:

  ```
  node Tools/prototype/build/quality.mjs
  ```

  It prints what passed, what failed, what wasn't measured and which lines changed since this page was last updated. `--write` puts the results into this page. `--only T2,L4` measures just those lines. [What else it can do](../../Tools/prototype/build/quality.mjs) is at the top of the file.
- **Last measured by the command:** 51 lines at 14:26 UTC on 24 December 2026, on commit `66b34122`. 22 passed and 29 failed. On that commit the robot that plays for the command never hung its branches up, so 14 lines couldn't be measured. This run gave it a temporary change to `quality/stages.mjs` that hangs them and takes them down, which isn't committed. The lines that take eyes were judged in a play by touch on `17539592`.
- **What it never guesses:** 16 lines need a person's eyes or a real phone (A1 to A6, A8, M7, M8, U6, F2, P4, L5, V2, X2 and R8). In some others a machine can find a fault but can't say that all is well, such as whether a menu's empty list really helps. Those lines keep what the last person wrote, which was on 23 December, for `main` at 19:18 UTC (commit `5cb92b7`), unless the line says otherwise.
- **The phone:** a 390 × 844 screen, and again at 320 × 568 and with the largest text, in Chromium with imitated fingers on a server, with its processor slowed four times. **It is not a real phone.** Nothing here says how the game feels in a hand, sounds from a phone's speaker, or behaves in Safari.
- **A line passes only if it was measured or watched to pass.** Where the page gives no number, the command uses the first score's. "Not measured" counts as not passed. "Read in the code" is said where nobody watched it happen.
- **ms** is a thousandth of a second. **px** is a point on the phone's screen, as a web page counts them. *Ours* marks a number set here because no source gives one.
- **The pictures** are the three sheets [at the end](#todays-game-in-pictures). A name such as `09-table` is a picture on a sheet. All 57 pictures at full size, the notes and the measuring scripts are in the project's files, in `aaa-polish/`.

## The score

| Area | Lines | Pass | Fail | Not measured | In a sentence |
| --- | --- | --- | --- | --- | --- |
| [Art and light](#art-and-light) | 8 | 0 | 8 | | The closet, table and people are rendered. The rest is flat |
| [Movement](#movement) | 8 | 3 | 5 | | Everything you do moves something, and the people at the door breathe and blink. The empty rooms stand still |
| [Touch](#touch) | 5 | 3 | 2 | | Fast, and everything gives way under your finger. Some buttons are too small |
| [Sound and music](#sound-and-music) | 7 | 7 | 0 | | Real sounds, loud enough, each place has its own, and there is music. Nobody has judged it by ear on a phone yet |
| [Interface and type](#interface-and-type) | 8 | 1 | 6 | 1 | Its own three fonts now. Still a web form's look, and too many sizes |
| [The first minute](#the-first-minute) | 6 | 6 | 0 | | Starts at once, and the first sale comes in about three minutes. Quiet stretches have short thoughts now |
| [Pacing and rewards](#pacing-and-rewards) | 7 | 3 | 4 | | Fair and clear. The big moments are small |
| [Loading and speed](#loading-and-speed) | 8 | 4 | 3 | 1 | A quick start. Some moments still hold the page up |
| [Saves and offline](#saves-and-offline) | 7 | 3 | 4 | | Safe on Android. An iPhone forgets |
| [Access](#access) | 7 | 2 | 3 | 2 | Good settings. The largest text cuts things off, and two sounds have no words |
| [No rough edges](#no-rough-edges) | 8 | 1 | 7 | | Testers' words show, hints cover buttons, and the Back button isn't handled |
| **All** | **79** | **33** | **42** | **4** | |

## The checklist

### Art and light

| | Passes when | Today |
| --- | --- | --- |
| A1 | **One light.** Every room, thing and person is lit from the upper left by one warm light. Shadows are blue-gray, never black. No outlines. Rooms are dark and worn, and bright only where the place earns it | **Fail.** The closet, the kitchen table, the people at the door and the end of the day are rendered and lit. The front door, the bed corner, the jars, the drying line and trimming are flat colors (seen 24 December) |
| A2 | **Everything stands on something.** Each thing that stands or hangs has a shadow where it touches | **Fail.** Things in the closet and on the table have shadows. The front door and the bed corner have none (seen 24 December) |
| A3 | **Depth.** Each screen has a back, a middle and a front that differ in brightness, so the thing you use stands out (*ours*) | **Fail.** The closet and the table have it. The front door, bed corner, jars and drying line don't (seen 24 December) |
| A4 | **No bare screens.** The title, the day's cards, rent, eviction, naming and trimming each show the game's world, not a form | **Fail.** The title, rent paid, eviction and the end of the day show the game's world. Trimming is still a drawing on a bare screen (seen 24 December), and so was naming when last looked at (`47-naming`) |
| A5 | **The plant is the star.** At every stage it's drawn true to [the books](../research/cannabis-books.md), and thirst, hunger, burn and ripeness show at a glance | **Fail.** The right shape, but flat and small. The ripe top bud draws as separate balls, an open bug |
| A6 | **People you'd know again.** Each has their own outline, face and clothes, and at least four expressions | **Fail.** Six people at the door are rendered, each with their own build, face and clothes and four faces (everyday, asking, pleased, let down). Dusty is still drawn flat. Lenny, Kai and Nadia seen 24 December, the rest read in the code |
| A7 | **Nothing too small to read.** No word on a thing is under 11 px | **Fail.** 11 words drawn on things are under 11 px: "BAGGIES" 3.7 px (320 wide), "A quarter" 3.9 px, "7:14 AM" 4.2 px (320 wide) and more. |
| A8 | **One look everywhere.** Every room and thing is in the new look, and no screen mixes it with the old one | **Fail.** 2 of 4 rooms are in the new look: the closet and the table. The front door and the bed corner aren't (seen 24 December) |

### Movement

| | Passes when | Today |
| --- | --- | --- |
| M1 | **No room is ever still.** With nobody touching, each of the four places has something moving: leaves, dust in the lamp's light, a curtain, light from the window. Counted as 2,000 changed px or more, 2 seconds apart, clock and hints aside (*ours*) | **Fail.** Changed px 2 s apart, least to most: door 0 to 0, table 163 to 1725, closet 80 to 91, bed 0 to 0. Needs 2000 every time. |
| M2 | **People are alive.** Anybody on screen breathes, blinks or shifts at least every 5 seconds (*ours*) | **Pass.** Lenny, Kai, Nadia never stand still in the doorway for more than 0.4 s, against 5. |
| M3 | **Everything you do makes something move.** All 40 actions and events on the list | **Pass.** 40 of 40 move. |
| M4 | **Nothing pops in.** Cards, panels, the phone's pages and messages arrive in 200 to 300 ms and leave faster, easing, never over 400 | **Pass.** 22 cards, pages and messages watched: each comes in 200 to 300 ms, eased, and leaves no slower. |
| M5 | **Movement never makes you wait.** A tap during any movement lands within 100 ms | **Fail.** 5 of 6 movements take a tap inside 100 ms. A tap during the fade to black is thrown away. |
| M6 | **Rewards are staged.** Cash, a sealed bag, a harvest, a sticker, the rent and the end of the day each wind up, fly to where they're counted and land, inside one second | **Fail.** 1 of 6 rewards wind up, fly to a counter and land inside 1 s: cash. Not: a sealed bag, a harvest, a sticker, the rent, the end of the day. |
| M7 | **Things have weight.** Pouring, sealing, weighing, cutting and planting each give a little before they go and settle after, within 150 ms (*ours*) | **Fail.** Nothing tips, drops or settles |
| M8 | **You see the day pass.** Light from the window crosses the room from morning to night, and the closet changes with its lamp | **Fail.** The window has one picture for day and one for night |

### Touch

| | Passes when | Today |
| --- | --- | --- |
| T1 | **Everything looks pressed.** Each thing you can press changes clearly under your finger within 100 ms | **Pass.** All 71 things tried change at least a tenth of their points within 100 ms. |
| T2 | **A press shows at once.** Half of all presses show within 50 ms and 95 of 100 within 100, on the slowed processor | **Pass.** 39 presses: middle 34 ms, 95 of 100 within 50 and 97 within 100. Slowest: pause card, 3000 ms. |
| T3 | **If it looks like a button it is one, and it's big enough.** Main buttons 48 px, nothing under 44 | **Fail.** 33 controls too small (under 44 px, or 48 for a main button): "the goal strip's line" 306x17, "Sticker book, 3 of 11" 58x20, "Controls" 88x42 and more. |
| T4 | **A dragged thing keeps up.** No frame over 34 ms while dragging | **Pass.** The lamp: 16.7 ms a frame, 16.8 at worst |
| T5 | **A buzz that means something.** Short for a touch, with its own pattern for done, careful and no. Never offered on a phone that can't buzz | **Fail.** The Vibration switch shows on a phone that cannot buzz. A no gives no buzz. "careful" buzzes the same as a touch. |

### Sound and music

| | Passes when | Today |
| --- | --- | --- |
| S1 | **Everything is heard.** All 40 actions and events | **Pass.** Every action in sound.test.mjs's list has a sound and a file, and all 44 sounds are asked for by the page. |
| S2 | **No bare tones.** Every sound is a recording or a designed sound | **Pass.** No script in the game makes a tone, and a minute of play started no oscillator. |
| S3 | **No repeats in a row.** A sound you hear often has 4 takes, never the same twice running, each a little different in pitch, unless it's a machine's beep (*ours*) | **Pass.** 22 often-heard sounds have 4 takes, never twice running, and each changes pitch, all but the scale's beep, which is a machine's. |
| S4 | **Each place has a voice:** the fridge by the table, the hall behind the door, the street through the window, the lamp in the closet | **Pass.** Each place has its own bed: table fridge, door hall, window street-day, closet lamp-hum. |
| S5 | **Music** for an ordinary day, a night and rent day, which steps back under a knock or a buzz and returns (*ours*: down 6 to 9 dB in 100 ms, back in 500). It loads last, has its own switch in Settings, and is skipped on a phone that says it's saving data | **Pass.** Music for day, night and rent day; it ducks, loads last, has a switch and is skipped when saving data. |
| S6 | **Loud enough, and even.** Every file follows [the project's own loudness rule](../audio/README.md#the-mix), and a minute of play comes out near -18 LUFS with no peak above -1, the level Sony asks of handheld games | **Pass.** A minute of play measures -19.0 LUFS with no peak above -1.3. It was -34.7. `sound-check.mjs` measures it |
| S7 | **Good manners.** Sound starts at the first touch, fades out when you leave and back in when you return, has one mute, and lets the music you were already playing carry on | **Pass** in Chromium: it fades out in 0.16 seconds and back in, and Mute is the first thing under Settings, Sound. An iPhone is told to let your own music play on, which nobody has tried on one |

### Interface and type

| | Passes when | Today |
| --- | --- | --- |
| U1 | **The [style guide's three fonts](../look/visual-style.md#fonts) come with the game,** not left to the phone | **Pass.** All 3 fonts (Inter, JetBrains Mono, Caveat Brush) come with the game and load, and every word on the tour uses one of them. |
| U2 | **Few sizes, few shapes.** About five text sizes, four corner roundings and three kinds of button (*ours*) | **Fail.** 18 text sizes on cards and panels, 12 in drawings, 11 corner roundings and 15 looks of button, where about 5, 4 and 3 are wanted. |
| U3 | **Nothing under 11 px,** body text 16 to 17, and **Text size** enlarges everything | **Fail.** 12 texts under 11 px ("BAGGIES" 3.7, "A quarter" 3.9 and more), Text size leaves 17 no bigger ("A quarter", "BAGGIES" and more). |
| U4 | **Readable contrast.** Text is 4.5 to 1 against what's really behind it, or 3 to 1 when large | **Fail.** 7 texts too faint: "4A" 1.1 at haggling, "7:14 AM" 2.1 at the harvest on the table, "FOOD" 2.2 at a ripe plant and more. |
| U5 | **Nothing cut off or covered** at 320 × 568, at 390 × 844 and with the largest text | **Fail.** 1 main button below the edge, 34 things covered: This is your price is below the edge at the price page (largest text); a caption covers "Read" (320 wide); a toast covers the Handful button. |
| U6 | **Menus belong to the game's world.** Sliders, switches, cards and lists are drawn for this game (*ours*, judged by eye) | **Fail.** Settings, Sandbox and the day's cards look like a form and a table (`03-settings`, `32-end-of-day`) |
| U7 | **Closes from the bottom.** What you use often is in reach of a thumb, and every card closes from its lower half | **Fail.** 8 of 20 screens and cards have no way out in the lower half: sandbox, settings, pause, playtest report, step through, trim and 2 more. |
| U8 | **Clear of the notch and the home bar** | **Not measured.** The page asks the phone for its safe edges in 15 places (read in the code). Nobody has looked on a phone with a notch |

### The first minute

| | Passes when | Today |
| --- | --- | --- |
| F1 | **Playing in one tap.** Nothing to read or choose first | **Pass.** 1 tap on "New run" starts the game with no card in the way, and the next tap (Open Closet door) works. |
| F2 | **Taught by doing, one line at a time** | **Pass.** The strip leads from the closet to a planted seed in 6 presses, and has said its part by press 8 |
| F3 | **The first sale inside 4 minutes,** [the build order's own bar](mobile-game.md#the-build-order) | **Pass.** First sale after 2.9 to 3.2 minutes of clock time in 3 runs, against 4. The robot's taps take no time. |
| F4 | **No dead air.** Never 30 seconds in the first ten minutes with nothing to do and nothing to watch (*ours*) | **Pass.** Longest stretch with no tap asked and nothing new to see: 21 s (day 1, "Customers text. Listen for the phone"), against 30. |
| F5 | **Help is never gone.** The goal and the controls can be read again at any time | **Pass.** From all 4 places the controls are 1 tap away on the pause card, and the goal can be read on the strip. |
| F6 | **Following the strip is enough for week one.** A player who does only what it says keeps the plant alive | **Pass.** Doing only what the strip says, the plant is alive after 7 days in all 3 runs. |

### Pacing and rewards

| | Passes when | Today |
| --- | --- | --- |
| P1 | **Leave at any moment.** The day waits, and you come back to where you were | **Fail.** 1 of 8 leavings come back wrong. with the phone open, closed: you're at the closet, not the table. |
| P2 | **Something new every day of the first week:** a person, a tool, a stage of the plant, a screen | **Pass.** Every day of week one brings something new. New things on days 1 to 7: 9, 4, 2, 1, 3, 4, 1. |
| P3 | **You see every reward land** where it's counted, counting up | **Fail.** 1 of 6 rewards are seen landing where a number counts up: cash. Not: a sealed bag, a harvest, a sticker, the rent, the end of the day. |
| P4 | **The big moments are big.** The first harvest, the first sale of your own bud, rent paid and eviction each fill the screen with a picture, movement and a sound of their own | **Fail.** All 4 now fill the screen with a picture and movement (filmed 24 December). 2 of 4 have a sound of their own: rent paid and eviction. The first harvest shares its sound with weighing, and the first sale of your own bud sounds like any sale |
| P5 | **The next goal is always in sight** | **Pass.** The strip, with the jar against the rent |
| P6 | **A reason to come back tomorrow** that belongs to the story | **Fail** in this build. Texts while you were out merged later the same evening (pull request 274) and will pass at the next scoring |
| P7 | **Never punished for being away.** No energy, no timers that stop you, no streak to lose | **Pass.** Thirty real days away, tried 10 ways: money, plant, rent day, bags and orders are untouched, and no count of days is reset. |

### Loading and speed

| | Passes when | Today |
| --- | --- | --- |
| L1 | **Under 450 KB before the title,** zipped | **Pass.** 392.5 KB zipped before the title, budget 450.0 KB. |
| L2 | **The title within 4 seconds** on a slow phone and a slow connection | **Pass.** 2.75 s to the title on a slow phone and connection, budget 4.00 s. |
| L3 | **Nothing that waits for the first touch is asked for before the title:** music, the close-up drawings and the rendered places | **Pass.** Music, the close-up drawings and the rendered places all wait for the first touch. |
| L4 | **Smooth.** On the slowed processor no frame takes over 34 ms, and nothing holds the page for over 50 | **Fail.** The game's own work holds the page up to 167 ms (limit 50, a frame 34), in 2 of 6 moments: first touch 167 ms, phone 52 ms. Couldn't play: trimming, a sale. |
| L5 | **30 frames a second on a real old phone** with 2 GB of memory, with no more than a quarter of the frames slower than 34 ms | **Not measured.** No real phone has been used |
| L6 | **No waiting between screens.** Every place, card and page opens within 100 ms, and a picture that arrives late fades in | **Fail.** 83 of 100 openings show within 100 ms. Over 100 ms: pause card 3000, bud close-up 3000, run walk-through 134 and 2 more. Late pictures fade in. Couldn't open: back to the room, title screen, settings and 3 more. |
| L7 | **Memory stays flat** | **Pass.** Flat over 40 rounds with 40 harvests and 40 sales: script memory 5.6 to 5.8 MB, page parts 3335 to 3451 (rounds 11-20 to 31-40, limit +15%). |
| L8 | **Resting costs nothing.** With nobody touching, the page is busy under a tenth of the time on the slowed processor (*ours*) | **Fail.** Busy with nobody touching: door 5%, table 15%, closet 14%, bed 4% (must be under 10%). |

### Saves and offline

| | Passes when | Today |
| --- | --- | --- |
| V1 | **Nothing is lost,** whenever the page closes or reloads | **Pass.** 6 moments (a pour, a trim, a half-typed name, a lamp drag, a haggle, a sale): closing or reloading loses nothing. Only a browser that crashes on the spot loses the water just poured (mid-pour), the new lamp height (a lamp drag). |
| V2 | **A run survives on an iPhone:** closing the browser, and a week away | **Fail,** and it can't be fixed where the game lives now. Inside another site's page an iPhone keeps a save for the visit only. It takes [the game's own address](#what-a-browser-game-can-and-cant-reach) |
| V3 | **Honest about saving.** If the phone won't keep the run, the title says so before you've played | **Fail.** On a first visit the title gives no warning with full storage or a private tab. 1 of 3 such phones are warned before playing. |
| V4 | **Plays without a signal** after the first visit, a reload included | **Fail.** Play goes on without a signal, but a reload brings up no game: the browser shows its own error page. |
| V5 | **On the home screen:** an icon, a name and the full screen | **Fail.** No manifest: the page gives a phone no icon, no name and no full screen for the home screen. |
| V6 | **A save can be copied out and back in** | **Pass.** Copied out and pasted into a new phone by the game's own buttons: day 1, money, plant, bags, orders and texts all match. |
| V7 | **Old saves open after every update** | **Pass.** All 11 saves kept from earlier versions open with Continue and play two more days. |

### Access

The settings themselves are designed in [settings and accessibility](../demo/settings-and-accessibility.md). These lines check the browser game against them.

| | Passes when | Today |
| --- | --- | --- |
| X1 | **The largest text loses nothing,** and text can be doubled | **Fail.** Text stops at 160 percent, not 200, and at 160 percent 27 things are cut, covered or gone (This is your price is below the edge at the price page; "Take their offer, ..." at haggling is gone). |
| X2 | **Color is never the only sign.** In black and white every state still reads | **Not measured** |
| X3 | **Calm mode.** A phone set to reduce motion gets no sway, sliding or shake, without anybody opening Settings | **Pass.** Watched: the game starts calm and the fades take no time. A day played by the command had no sway, slide or shake either, except the trim blades, which are the trimming game itself |
| X4 | **Every sound that matters has words** when Sound captions is on | **Fail.** Captions on, day 1: no words for the water drip (PotDrips), cash (Cash). |
| X5 | **No holding or dragging without another way** | **Fail.** No other way by touch for: moving the lamp (drag only). |
| X6 | **A screen reader can play.** Every control has a name, and things in the rooms can be reached | **Not measured.** 28 names are in the code. Nobody has tried one |
| X7 | **One hand, upright.** Turned sideways it asks you to turn back, and the day waits | **Pass.** Turned sideways on 3 phone sizes, and with the phone or scale up, it asks you to turn upright and the clock stands still until you do. |

### No rough edges

| | Passes when | Today |
| --- | --- | --- |
| R1 | **Nothing unfinished in reach.** No note about gray boxes, no file names, no testers' tools among the player's buttons | **Fail.** Testers' words or tools in reach: "playtest report" (settings About +7), "simulated player" (pause playtest +1), "prototype" (the tab title +5), "gray boxes" (title +2) and 1 more. |
| R2 | **Every empty list says what to do next** | **Fail.** Empty lists that don't say what to do next (3): texts: "No texts yet", scale orders: "No orders to fill", an emptied tray at the scale: no words. |
| R3 | **Every no says why,** next to the thing | **Fail.** No words for NoPacket. |
| R4 | **No word cut off, and one name for each person and thing** | **Fail.** No word is cut off, but 1 person has two names: Nadia is also "N.". |
| R5 | **A hint never covers its own thing, or a button** | **Fail.** 3 hints lie across their own thing and 13 buttons are covered: "Harvest / Wet when cut. Cut in the evening" hides 51% of its pot (largest text), "Drag up or down" hides 45% of its lamp (largest text), a toast covers the Handful button, the hint "Harvest /... |
| R6 | **No open bug a player can see** | **Fail.** 37 open in the browser version (about-credit-runs-off-the-screen, carried-tray-can-be-replaced and 35 more), and 40 more in rules, saves or art. |
| R7 | **Nothing breaks it:** a call, a locked phone, a second tab, the Back button | **Fail.** Broken by the Back button. 3 of 4 are handled (call, locked phone, second tab, Back). |
| R8 | **Every line has been read in one sitting,** against one list of words, by somebody who didn't write it | **Pass.** Every line was read in one sitting on 24 December, against [the word list](word-list.md), by a session that didn't write them. It found 11 mistakes, filed in [the bug hunt](../bug-hunt/README.md) and not fixed yet |

## What a browser game can and can't reach

**It can reach** the look of a 3D game, as still pictures with real light that the page moves: rooms, things and the plant. It can move everything at 60 frames a second, because only places and fades change. It can have real recordings, a voice for each room, and music. And it starts faster than any game from a store: 2.6 seconds, with nothing to install.

**It can't reach these by itself:**

| Out of reach | Why | What would close it | Price read on 23 December |
| --- | --- | --- | --- |
| **People who act:** a face that changes smoothly, hands, a turn of the body | The people are still pictures with small patches for the eyes and mouth. That gives blinks and moods, not acting | An artist who draws and rigs each person, in Spine or Rive | Asking prices: a stylized character $500 to $2,000, an animation $200 to $600 ([an outsourcing guide](https://www.gamedevoutsourcing.com/blog/game-art-outsourcing-costs-and-studios), which found no data on what buyers really paid). [Spine](https://esotericsoftware.com/spine-purchase) $379 once. [Rive](https://rive.app/docs/account-admin/pricing.md) is free with its own splash screen on what you export, or $17 a month without (page stored 28 October) |
| **A buzz on an iPhone** | Safari gives a web page no vibration ([who supports it](https://caniuse.com/vibration)). The one known trick was mostly closed in iOS 26.5, by developers' reports | Sound and movement carry it there. Otherwise a store app | Apple $99 a year, Google $25 once ([stores](mobile-game.md#how-it-could-earn-money)), and the stores' rules on this theme |
| **A run that survives on an iPhone,** the home screen, play without a signal | Inside another site's page an iPhone keeps storage [for the visit only](https://webkit.org/tracking-prevention/). Even at its own address Safari clears it after [7 days of use without a visit](https://webkit.org/?p=10218), unless the game is on the home screen | The game's own web address, then "Add to Home Screen" | $0 on GitHub Pages, because the repository is public. **It makes the game public,** so it's the owner's choice |
| **Music written for this game** | Somebody has to write it | The free pieces already picked. Or a composer | Indie games paid a median of $407 a minute in 2025, most often $400 ([GameSoundCon's survey](https://www.gamesoundcon.com/post/gamesoundcon-game-audio-industry-survey-2025)). Five minutes is about $2,000 |
| **Growing without steps** | Each state of the plant is its own picture. The graphics job moves the plant leaf by leaf, which hides most steps | Nothing to buy. More parts, which load after the title, where there is no size limit | |
| **Proof on a real phone** | Everything here was measured in Chromium on a server | Ten minutes on the owner's phone with a one-page list, and an old phone if there is one | $0 |

Not found, so not claimed: what a sound designer charges for each sound, a license for bought sounds that allows a public repository, and how many taps or seconds the named games take to their first reward. The lines above lean on the phone makers' own guidelines and a handful of published breakdowns of games, not on a survey of every top game.

## The old-phone limits

Only the start has limits. **There is no total limit:** at 21:15 UTC on 23 December 2026 the owner picked "No total limit, keep fast start", which replaces the "up to about 7 MB" from earlier that day. [The size check](../../Tools/prototype/build/budget.mjs) fails for four things, all about the start, and GitHub runs it on every pull request. Two of them are these limits:

| Limit | Today | Left | Will the plan fit? |
| --- | --- | --- | --- |
| 450 KB before the title, zipped | 406 | 44 | **Yes, for now.** The build strips the comments out of the page's scripts and styles, which took 40 KB off. The fonts are in and cost 28.6 KB, where the plan had kept 47 for Inter alone, and the tables' rows of later versions have left the start, which took 7 KB off. But the start was 396 KB before the fonts went in: it grew by 25 KB in two hours from 371, where two steps of [job 10](#new-jobs-most-noticeable-first) had brought it from 421. It grows with every script that `main.js` brings in at its top and every line the game's core carries, whether the first minutes use it or not. So job 10 goes on, and a job that adds to the start measures it first |
| The title in 4 seconds | 2.8 | 1.2 | **Yes.** The fonts added 0.2 |

The third is a rule, not a size: **what waits for the first touch may not be asked for before the title.** That is the `music/` folder, the `closeups/` folder and the rendered places listed in [`first-touch.mjs`](../../Tools/prototype/build/first-touch.mjs), however little they weigh.

The fourth is a rule too: **only the title's fonts may be asked for before the title.** A browser fetches a whole font for the first letter drawn in it, so one word in the handwriting on the title screen would cost every player 44 KB. The list beside the fonts, [`fonts.json`](../../Tools/prototype/web/fonts/fonts.json), says which ones the title needs, and the check fails for any other.

**Pictures, sounds, fonts and music have no limit.** The check only prints their size and how long the slow phone takes to fetch them, on lines that start with `SIZE`. Today pictures, sounds and fonts are 3,461 KB, and that phone fetches them in about 18 seconds while you play: the pictures of the people at the door and of the places are 2,226 KB, the sounds 1,071 and the fonts 164 with their licenses. The music is 1,595 KB, which would take it 8 seconds more: four pieces of about 50 seconds, and a phone fetches only the ones it comes to.

Measured at 04:40 UTC on 24 December, on `main` with drying and the rendered table, with the comments stripped. The 371 KB before it was measured at 23:35 UTC on 23 December (commit `b358271`), with the two changes to the start that came with that version: the bud's close-up drawing is fetched at the first touch, and the game's core is built smaller.

**"Before the title" means before the first touch.** The check counts every file the page asks for by itself, until it has been quiet for a second after the title is up. So a new file stays out of the start only when the page asks for it at a touch, as it does with the recordings. A script that `main.js` brings in at its top is in the start. So is anything fetched the moment the title is up. The bud's close-up drawing was, at 15.6 KB with its kit. It is now fetched at the first touch, which took 15 KB off the start. The check lists every file of the start on its line "All of them".

**What it costs a slow phone.** The test phone downloads 200 KB a second. Nothing changes before the title. After it, the plan's estimate of about 2.5 MB of pictures, sounds and fonts takes 13 seconds to arrive while you already play, the first room first. That is rooms and things 1.1 MB and people 0.5 MB (the graphics job's own split), fonts 0.13 MB (measured, and 0.15 as built) and sounds about 0.8 MB (an estimate: the 40 actions with their takes at today's average of 6.5 KB a clip, and five short room loops). The sounds have since come to 1.04 MB. The music came out smaller than the plan's 2.2 to 3.2 MB: it is 1.6 MB for four pieces of about 50 seconds. All four take 8 seconds more, and until a piece has arrived the game is simply without it.

**Music loads last, and the check holds it to that.** Music is whatever lies in the page's `music` folder. A file from it that the page asks for before the title fails the check, whatever its size. After the title the room's pictures and sounds come first, and then the music, one piece at a time, the piece for the day being played first.

**A phone that saves data.** Chrome and Samsung's browser on Android tell a page that the phone is saving data, and there the game skips the music. An iPhone tells a page nothing, and neither does Firefox ([MDN's table](https://developer.mozilla.org/en-US/docs/Web/API/NetworkInformation/saveData#browser_compatibility), read on 23 December 2026). There the Music switch in Settings is the only way to go without it, and Settings has no such switch yet: the sound job builds it. [The other way](../to-review/aaa-polish.md) is in the review list.

## The plan

### Jobs already running

| Job | Lines it should turn | What it gets from this page |
| --- | --- | --- |
| Raise the browser game's graphics | A1 to A5, A7, A8, M1, M7, M8 | The order of the screens, below |
| Give characters personality and lore | A6, M2 | Captions cover the caller's face on small phones (U5). "N." against "Nadia" (R4) |
| Fix what today's play test found (pull request 291 has merged and isn't scored yet) | T3, R3 to R6 | The 15 worst points of the interface notes |
| Shorten the day for phones (pull request 284 has merged and isn't scored yet) | F3, part of F4 | The wait after the first yes, measured |
| The grower's cut and its lessons | F6, P2 | |
| Bring players back with daily texts (merged) | P6 | |
| The daily play test | It scores this page | The lines a play-through can judge, and the scripts |
| Find free assets that match | It feeds S2 to S5 | |

### New jobs, most noticeable first

| | Job | Its files | Done when | Can start |
| --- | --- | --- | --- | --- |
| 1 | **Spread the new look, scene by scene.** Help for the graphics job, which holds up the most lines: ten | One scene and one new stylesheet each: `door.js`, `table.js` with `station.js`, `bed.js`, the title | A1 to A5, A7, A8, M1, M7 and M8 pass on that scene, inside the limits | When the closet's pull request has merged and its rules are in the style guide. Then up to four at once |
| 2 | **Make everything answer a touch** | New: `motion.css`, `motion.js`, `moments.js`. And `juice.js` | T1, M3 and M4 pass: 40 of 40 look pressed, 40 of 40 move something, and no card, panel, page, toast or message pops | **Done on 24 December.** The end-of-day card, the rent and the eviction move by `moments.js`; their pictures and sounds are job 6 |
| 3 | **Give the game its sound** | `sound.js`, `samples.js`, `sound-picks.js`, `handsounds.js`, `sounds/`, `listen/`, and a new `music/` | S1 to S7 pass, measured by a script. The music is in `music/`, loads last, has its switch in Settings, and is skipped on a phone that says it's saving data | Running |
| 4 | **One command that scores this page** | `build/quality.mjs` and the files in `build/quality/` | It prints pass or fail for every line a machine can judge, and the daily play runs it | Done on 24 December: [how to run it](#how-the-score-was-taken) |
| 5 | **One interface kit** | New: `kit.css` and a `fonts/` folder. Then `settings.js`, `sliders.js`, `book.js`, `about.js` | U1 to U7, X1 and X5 pass at all three sizes | **The fonts are in since 24 December,** and U1 passes: `fonts/`, the first lines of `kit.css`, and [the script that cuts them](../../Tools/prototype/README.md#the-fonts). Next: U2's few sizes, corners and buttons into `kit.css`, then the four screens. About's first credit [runs off the screen](../bug-hunt/bugs/about-credit-runs-off-the-screen.md) at every size, which belongs to this job too |
| 6 | **Make the big moments big** | `cards.js`, `resultcard.js`, `morning.js`, `bed.js` | P3, P4, M6 and A4 pass | Pictures and movement done on 24 December (`bigmoments.js`). Still open: two sounds (P4), rewards that fly to a counting number (P3, M6), naming and trimming (A4) |
| 7 | **Never lose a run, and say so** | `core/core.js`, `main.js`. A home-screen file, icons and an offline file, all switched off | V3 passes. V2, V4 and V5 are one switch away | Now. Pull requests 284 and 291 have merged. The switch needs the owner's yes |
| 8 | **Read every word** | `words.js`, `captions.js`, `about.js`, `cover.js` | R1 to R5, R7, R8 and X4 pass | Now. Pull request 291, the play-test fixes, has merged |
| 9 | **Hold it in a hand** | None. A one-page list for a real phone | L5, U8, X2 and X6 are answered, and so is how it feels and sounds | When the first sitting is finished. It needs the owner's phone |
| 10 | **Keep the start small** | `build-prototype.sh`, `build/compile.sh`, `build/preload.py`, and the way `main.js` brings in the other scripts | L1 passes with 100 KB to spare on that day's game. The title still shows within 4 seconds, a tab whose script arrived late still answers a tap within 50 ms, and the size check lists what loads before the title, which it now does | Started. Two steps are done: 421 to 371 KB, so 79 are spare. What is left is listed below the table |

Jobs 2 to 6, 8 and 10 are building. Job 7 touches saves, so it gets the save review before it merges. Whatever the title doesn't need is fetched at a touch, which keeps it out of the start.

**Job 10 is the least noticeable, and it is the first job of the next round.** Once the start is over 450 KB, GitHub's checks fail for every pull request that changes the game. **Two steps are done,** and together they took the start from 421 KB to 371. First, `main.js` fetched the bud's close-up drawing as soon as the title was up, though nobody sees a bud before a run is under way. It is fetched at the first touch now (15 KB). Second, the game's core is built with the compiler's smallest-code setting, `-Oz` where it was `-Os` (35 KB). The core still answers the same as the PC's, byte for byte, in every test that compares the two, and a playtest report took as long as before. Nobody has timed it on a real phone. The size check also lists every file of the start, on its line "All of them".

**What is left of job 10.** The core is 234 KB of the 371. The other 137 are the page's 36 scripts and styles, and 35 KB of them belong to screens that only a tap opens. The first three rows come from reading the code on 23 December and haven't been tried. The last one was measured.

| Step | Saves | What could break |
| --- | --- | --- |
| The page that walks through a playtest (`walk.js`, `walk.css`) is fetched when "Step through it" is tapped | 15 KB | The playtest screen loses its layout before the tap, unless the ten lines of `walk.css` that it uses move to `style.css` |
| The sandbox's sliders and the About page are fetched when they are opened | 4 KB | A slow fetch lands after the player has moved on, so a late screen must not pop over the new one |
| Trimming, the phone, the bagging station and the bud screen are fetched at the first touch, with `bud.css` | 16 KB | The first touch can be "Continue", so a screen can be asked for before it has arrived |
| Three more compiler settings together (`-flto`, `--closure=1` and a smaller memory allocator) | 10 KB | The tests pass with them. Errors from the core's wrapper become hard to read, and the build gains three settings to keep working |

**Done since,** on 24 December: the phone, the bagging station, Settings with its About and testers' pages, the sandbox's sliders and the sticker book are fetched at the first touch, and `walk.css` with the testers' page. Trimming and the bud screen are still in the start. One opened before it has arrived shows a card with a way back and fills in by itself ([later.js](../../Tools/prototype/web/later.js)). That took 17 KB off.

The first two rows would leave about 98 KB spare and the third about 114, a little less in practice, because the code that fetches weighs something too. The job's bar is 100. Sending the core as a file of its own was measured as well, and it saves only 9 KB, so the core stays one file.

The round that was running on 23 December is finished before a new job starts, so jobs 5 to 8 wait with job 10 for the next one.

**The first sitting comes first.** A new player meets the screens in this order, and they are brought into the new look in this order: the closet and the plant (running), the title, the table with the scale and the bags, the door with the hall and the caller, the phone, the bed with the window and the day's two cards. Then trimming and naming (day 5), rent paid and eviction (day 7), and last the pause card, Settings, the sticker book and Sandbox. A screen goes live only when everything on it is in the new look, so nobody sees a rendered room with flat things in it.

## Keeping this page current

- **A job that lands** measures its own lines in the same pull request: `node Tools/prototype/build/quality.mjs --only T1,M4 --write`. Lines that take eyes it changes by hand.
- **The daily play test** runs the command with `--write`, judges the lines that take eyes, and says which changed.
- **A line that changes its meaning** changes its measure too, in the same pull request. A new line needs a measure, or a reason why a machine can't judge it: a test says so.
- **A line marked *ours*** can be argued with. Change the number here, and say why in the pull request.
- **A new version of this page** when a line is added or dropped. A changed score isn't a new version.

## Today's game in pictures

`main` on 23 December 2026, at 390 × 844.

![Twelve screens: the title, the first minute, the door shut and with a caller, haggling, the table, the scale, and the closet empty, with a seedling, a half-grown and a ripe plant](../pictures/mobile-quality/2026-12-23-rooms.jpg)

![Twelve screens: the phone's home, list, a thread and the price page, trimming, naming, the bed by day and by night, the end of the day, the morning card, rent paid and eviction](../pictures/mobile-quality/2026-12-23-phone-and-cards.jpg)

![Twelve screens: Settings, Sandbox, the pause card, the sticker book empty and with one sticker, the playtest report, an empty phone, a fresh harvest on the table, a bag in hand at the door, a caller who turned the price down, an empty tray at the scale, and About](../pictures/mobile-quality/2026-12-23-menus-and-the-rest.jpg)

## Where the bars come from

- **This project:** [mobile game](mobile-game.md), [visual style](../look/visual-style.md), [sound](../audio/README.md), [the interface](../ui/README.md), [motions](../animation/README.md), [settings and accessibility](../demo/settings-and-accessibility.md), and the limits in [`budget.mjs`](../../Tools/prototype/build/budget.mjs).
- **Art:** light from the upper left is [the convention](https://en.wikipedia.org/wiki/Top-left_lighting). Shadows where things touch: [80 Level](https://80.lv/articles/building-environments-for-a-cartoon-game). Characters that never stand still: [Deconstructor of Fun on two merge games](https://www.deconstructoroffun.com/blog/just-dessert-vs-gossip-harbor-who-merged-it-better).
- **Movement:** how long things should take, [Nielsen Norman Group](https://www.nngroup.com/articles/animation-duration/). Easing, [Material's motion](https://github.com/material-components/material-components-android/blob/master/docs/theming/Motion.md). Never blocking a touch, [Apple](https://developer.apple.com/design/human-interface-guidelines/motion). Weight, [twelve principles for game animation](https://www.gamedeveloper.com/game-platforms/12-principles-for-game-animation). No loading between screens, [Deconstructor of Fun on Royal Match](https://www.deconstructoroffun.com/blog/2021/3/21/royal-match-the-new-king-from-turkey).
- **Touch:** 100 ms to answer and 50 to work, [RAIL](https://web.dev/articles/rail). Sizes, [WCAG 2.2](https://www.w3.org/WAI/WCAG22/Understanding/target-size-minimum.html) and [Android](https://support.google.com/accessibility/android/answer/7101858). Buzzes, [Android](https://developer.android.com/develop/ui/views/haptics/haptics-principles) and [Apple](https://developer.apple.com/design/human-interface-guidelines/playing-haptics).
- **Sound:** the handheld loudness level, [Sony's ASWG-R001](http://gameaudiopodcast.com/ASWG-R001.pdf). Takes: Unpacking planned ten for each thing on each surface, [Game Developer](https://www.gamedeveloper.com/marketing/auditory-tales-from-the-making-of-zen-puzzler-unpacking). The first touch, [MDN](https://developer.mozilla.org/en-US/docs/Web/API/Web_Audio_API/Best_Practices). Mixing with the player's own music, [the audio session](https://www.w3.org/TR/audio-session/).
- **Interface:** contrast, [WCAG 2.2](https://www.w3.org/WAI/WCAG22/Understanding/contrast-minimum.html). Text sizes, [Apple](https://developer.apple.com/design/human-interface-guidelines/accessibility). Safe edges, [MDN](https://developer.mozilla.org/en-US/docs/Web/CSS/env). The thumb's reach, [Smashing Magazine](https://www.smashingmagazine.com/2016/09/the-thumb-zone-designing-for-mobile-users/).
- **The first minute and pacing:** [GameAnalytics](https://gameanalytics.com/blog/tips-for-a-great-first-time-user-experience-ftue-in-f2p-games), [GameRefinery](https://www.gamerefinery.com/first-impression-seals-the-deal-onboarding-best-practices-part-1), [Deconstructor of Fun on Gossip Harbor](https://www.deconstructoroffun.com/blog/2024/8/19/finding-genre-success-the-case-of-gossip-harbor).
- **Loading:** [Core Web Vitals](https://web.dev/articles/defining-core-web-vitals-thresholds). What Google asks of web games: [GameSnacks](https://developers.google.com/gamesnacks/developer) and [YouTube Playables](https://developers.google.com/youtube/gaming/playables/certification/requirements_stability). Slow frames, [Android vitals](https://developer.android.com/topic/performance/vitals/slow-session). What loading costs in players, [Poki](https://poki.com/blog/what-makes-high-quality-browser-game).
- **Saves:** [WebKit on storage](https://webkit.org/tracking-prevention/), [the 7 days](https://webkit.org/?p=10218), [the home screen](https://developer.mozilla.org/en-US/docs/Web/Progressive_web_apps/Guides/Making_PWAs_Installable), [Poki's requirements](https://sdk.poki.com/requirements).
- **Access and finish:** [WCAG 2.2](https://www.w3.org/WAI/WCAG22/quickref/?levels=aa), [Game Accessibility Guidelines](https://gameaccessibilityguidelines.com/basic/), [Google's core quality](https://developer.android.com/develop/quality-guidelines/core-app-quality), [Apple's review guideline 2.1](https://developer.apple.com/app-store/review/guidelines/), [Nielsen Norman Group on error messages](https://www.nngroup.com/articles/error-message-guidelines/).
