# The browser game's quality bar

*Version 1.2, 23 December 2026: the owner lifted [the limit on the whole download](#the-old-phone-limits) and kept the two limits on the start, and the start got 50 KB lighter. Research and measurements from the same day. Prices are what each page said then. Nothing was bought.*

The browser game is to be finished to the standard of a top phone game. This page says what that means, line by line, how today's game scores, what a game in a browser can't reach, and the jobs that close the gap, in order.

| | |
| --- | --- |
| **Fits** | The [browser prototype](../Tools/prototype/README.md) as a phone game. How it *plays* is on [its own page](mobile-game.md). This page is about how finished it is |
| **What exists** | The checklist: 79 lines in 11 areas. Today's score: **30 pass**. The plan. Nothing in the game changed with this page |
| **What doesn't** | 43 lines fail, and 6 were never measured |
| **Not here** | The Unreal demo, and the rules of the game |

## The short version

**The game under the pictures is already good. The pictures, the movement and the sound aren't there yet.**

- **The finish of a top phone game, not its mood.** Most of them are bright and cheerful. This one stays [worn, cramped, lived-in, muted and lamp-lit](visual-style.md#the-look-in-five-words): dark overall, and bright only where the place earns it, such as the closet under its lamp.
- **Good today.** It starts in under 3 seconds on a slow phone, shows a press within 31 thousandths of a second, keeps the money right to the cent and loses nothing when you leave. One tap and you're playing.
- **Missing today.** Every room is flat shapes with no light or shadow. Of 40 things a player does, 23 made nothing move on 23 December. Since 24 December everything looks pressed and cards slide in, but most things in the rooms still don't move by themselves. A customer in the doorway stands perfectly still. Paying the rent, the win of the week, is one line in a list.
- **The first proof is in.** The graphics job's first picture of the closet, built in 3D with real light, already looks like a finished game's. That is the way for every room.
- **The order:** the look first, then movement, sound, people, one interface, the big moments, and the last rough edges. The first sitting (title, closet, table, phone, door, bed) gets finished before anything else is touched.
- **What it can't reach** by itself: people who act like a studio's drawn characters, a buzz on an iPhone, a run that survives on an iPhone, and proof on a real phone. [Each has a way and a price](#what-a-browser-game-can-and-cant-reach).

## How the score was taken

- **The build:** `main` at 19:18 UTC on 23 December (commit `5cb92b7`), built with `Tools/build-prototype.sh`. The sizes and the start time (L1 to L3) were measured again at 23:35 UTC (commit `b358271`, with the two changes to the start that came with version 1.2), when the owner had lifted the total limit.
- **The phone:** a 390 × 844 screen, and again at 320 × 568 and with the largest text, in Chromium with imitated fingers on a server, with its processor slowed four times. **It is not a real phone.** Nothing here says how the game feels in a hand, sounds from a phone's speaker, or behaves in Safari.
- **A line passes only if it was measured or watched to pass.** "Not measured" counts as not passed. "Read in the code" is said where nobody watched it happen.
- **ms** is a thousandth of a second. **px** is a point on the phone's screen, as a web page counts them. *Ours* marks a number set here because no source gives one.
- **The pictures** are the three sheets [at the end](#todays-game-in-pictures). A name such as `09-table` is a picture on a sheet. All 57 pictures at full size, the notes and the measuring scripts are in the project's files, in `aaa-polish/`.

## The score

| Area | Lines | Pass | Fail | Not measured | In a sentence |
| --- | --- | --- | --- | --- | --- |
| [Art and light](#art-and-light) | 8 | 0 | 8 | | Flat shapes. The closet's lamp is the only light |
| [Movement](#movement) | 8 | 3 | 5 | | Everything you do moves something. The rooms themselves still stand still when you don't touch them |
| [Touch](#touch) | 5 | 3 | 2 | | Fast, and everything gives way under your finger. Some buttons are too small |
| [Sound and music](#sound-and-music) | 7 | 7 | 0 | | Real sounds, loud enough, each place has its own, and there is music. Nobody has judged it by ear on a phone yet |
| [Interface and type](#interface-and-type) | 8 | 1 | 6 | 1 | Its own three fonts now. Still a web form's look, and too many sizes |
| [The first minute](#the-first-minute) | 6 | 3 | 3 | | Starts at once. Then a four-minute wait |
| [Pacing and rewards](#pacing-and-rewards) | 7 | 3 | 4 | | Fair and clear. The big moments are small |
| [Loading and speed](#loading-and-speed) | 8 | 5 | 2 | 1 | The strongest area |
| [Saves and offline](#saves-and-offline) | 7 | 3 | 4 | | Safe on Android. An iPhone forgets |
| [Access](#access) | 7 | 2 | 2 | 3 | Good settings, mostly untested |
| [No rough edges](#no-rough-edges) | 8 | 0 | 7 | 1 | Testers' tools and cut-off words show |
| **All** | **79** | **30** | **43** | **6** | |

## The checklist

### Art and light

| | Passes when | Today |
| --- | --- | --- |
| A1 | **One light.** Every room, thing and person is lit from the upper left by one warm light. Shadows are blue-gray, never black. No outlines. Rooms are dark and worn, and bright only where the place earns it | **Fail.** Flat colors everywhere. Only the closet's lamp throws light (`44-closet-ripe`) |
| A2 | **Everything stands on something.** Each thing that stands or hangs has a shadow where it touches | **Fail.** None has one. The stash jar hangs off the counter (`09-table`) |
| A3 | **Depth.** Each screen has a back, a middle and a front that differ in brightness, so the thing you use stands out (*ours*) | **Fail.** Only the open closet has it |
| A4 | **No bare screens.** The title, the day's cards, rent, eviction, naming and trimming each show the game's world, not a form | **Fail.** The title is words on black with a note about gray boxes (`01-title`). Rent paid and eviction are lists (`54-rent-paid`, `57-eviction`). Naming and trimming are half empty (`47-naming`, `45-trim`) |
| A5 | **The plant is the star.** At every stage it's drawn true to [the books](research/cannabis-books.md), and thirst, hunger, burn and ripeness show at a glance | **Fail.** The right shape, but flat and small. The ripe top bud draws as separate balls, an open bug |
| A6 | **People you'd know again.** Each has their own outline, face and clothes, and at least four expressions | **Fail.** Flat figures with one face each (`28-door-caller`, `42-haggle`) |
| A7 | **Nothing too small to read.** No word on a thing is under 11 px | **Fail.** Bag labels are 3 to 8 px and cut the name off. "BAGGIES" is 7 px (`49-table-bags`) |
| A8 | **One look everywhere.** Every room and thing is in the new look, and no screen mixes it with the old one | **Fail.** 0 of 4 rooms. The closet is first |

### Movement

| | Passes when | Today |
| --- | --- | --- |
| M1 | **No room is ever still.** With nobody touching, each of the four places has something moving: leaves, dust in the lamp's light, a curtain, light from the window. Counted as 2,000 changed px or more, 2 seconds apart, clock and hints aside (*ours*) | **Fail.** Door: 0. Bed by day: 0. Table: 99 to 332, the phone's clock. Closet: 179 to 312 with a seedling, and 2,400 to 2,950 with a tall plant, the one case that passes |
| M2 | **People are alive.** Anybody on screen breathes, blinks or shifts at least every 5 seconds (*ours*) | **Fail.** A caller in the doorway: 0 px change |
| M3 | **Everything you do makes something move.** All 40 actions and events on the list | **Pass** on 24 December 2026, with `moments.js`: 40 of 40, each filmed frame by frame. A plain cut, a change of color, a filling ring or a fade to black doesn't count as movement. It was 17 on 23 December, and 30 once the rendered closet and `motion.js` were in |
| M4 | **Nothing pops in.** Cards, panels, the phone's pages and messages arrive in 200 to 300 ms and leave faster, easing, never over 400 | **Pass** on 24 December 2026, with `motion.js`: 26 of 26 arrivals and exits watched frame by frame. Cards, the phone's pages, texts, messages and captions take 200 to 300 ms to come and 150 to go. The cards of a new day still come up behind the black |
| M5 | **Movement never makes you wait.** A tap during any movement lands within 100 ms | **Pass,** for turning between places: a second tap landed inside 50 ms. The cash flight and the stamps are built not to wait, and weren't timed |
| M6 | **Rewards are staged.** Cash, a sealed bag, a harvest, a sticker, the rent and the end of the day each wind up, fly to where they're counted and land, inside one second | **Fail.** 4 of 6. Cash flies to the strip and counts up, a sealed bag gets its stamp, the rent gets one too, and the day's money counts up on the card. A finished trim and a new sticker have a small movement and fly nowhere |
| M7 | **Things have weight.** Pouring, sealing, weighing, cutting and planting each give a little before they go and settle after, within 150 ms (*ours*) | **Fail.** Nothing tips, drops or settles |
| M8 | **You see the day pass.** Light from the window crosses the room from morning to night, and the closet changes with its lamp | **Fail.** The window has one picture for day and one for night |

### Touch

| | Passes when | Today |
| --- | --- | --- |
| T1 | **Everything looks pressed.** Each thing you can press changes clearly under your finger within 100 ms | **Pass** on 24 December 2026: 158 of 158 things on 26 screens change under the finger, against 44 of 156 the day before. A press shows in 26 ms, and 95 of 100 in 36, on the slowed processor |
| T2 | **A press shows at once.** Half of all presses show within 50 ms and 95 of 100 within 100, on the slowed processor | **Pass.** 31 and 70. The slowest, 172, is the first tap, when sound starts |
| T3 | **If it looks like a button it is one, and it's big enough.** Main buttons 48 px, nothing under 44 | **Fail.** 23 controls are under 44, most of them 42 high. Only one line of the goal strip can be pressed. Labels such as "Pick up" look like buttons and aren't, which is being fixed |
| T4 | **A dragged thing keeps up.** No frame over 34 ms while dragging | **Pass.** The lamp: 16.7 ms a frame, 16.8 at worst |
| T5 | **A buzz that means something.** Short for a touch, with its own pattern for done, careful and no. Never offered on a phone that can't buzz | **Fail.** 15 of 40 actions buzz, on Android. An iPhone can't buzz from a web page, and the game still shows the switch there |

### Sound and music

| | Passes when | Today |
| --- | --- | --- |
| S1 | **Everything is heard.** All 40 actions and events | **Pass.** 40 of 40 on 23 December 2026, after [the sound update](to-review/game-sound.md): `sound.test.mjs` fails if one loses its sound |
| S2 | **No bare tones.** Every sound is a recording or a designed sound | **Pass.** No tone is made by the page any more. 45 sounds, from 30 recordings and the project's own designed ones |
| S3 | **No repeats in a row.** A sound you hear often has 4 takes, never the same twice running, each a little different in pitch (*ours*) | **Pass.** 21 sounds you hear often have 4 takes each, and none plays twice running |
| S4 | **Each place has a voice:** the fridge by the table, the hall behind the door, the street through the window, the lamp in the closet | **Pass.** Each place is led by its own sound, and the evening and the night change it. Small things come by themselves, such as steps on the stairs or a car. `sound.test.mjs` holds it to that |
| S5 | **Music** for an ordinary day, a night and rent day, which steps back under a knock or a buzz and returns (*ours*: down 6 to 9 dB in 100 ms, back in 500). It loads last, has its own switch in Settings, and is skipped on a phone that says it's saving data | **Pass.** Four pieces of the project's own: an ordinary day, the evening, the night and rent day. One plays now and then, down 8 dB in 100 ms under a knock and back in half a second. `music.test.mjs` checks when |
| S6 | **Loud enough, and even.** Every file follows [the project's own loudness rule](audio/README.md#the-mix), and a minute of play comes out near -18 LUFS with no peak above -1, the level Sony asks of handheld games | **Pass.** A minute of play measures -19.0 LUFS with no peak above -1.3. It was -34.7. `sound-check.mjs` measures it |
| S7 | **Good manners.** Sound starts at the first touch, fades out when you leave and back in when you return, has one mute, and lets the music you were already playing carry on | **Pass** in Chromium: it fades out in 0.16 seconds and back in, and Mute is the first thing under Settings, Sound. An iPhone is told to let your own music play on, which nobody has tried on one |

### Interface and type

| | Passes when | Today |
| --- | --- | --- |
| U1 | **The [style guide's three fonts](visual-style.md#fonts) come with the game,** not left to the phone | **Pass** since 24 December. Inter, JetBrains Mono and Caveat Brush are in the page, cut down to the letters the game uses: 151 KB in eight files. A phone fetches two of them with the start, 28.6 KB, and the others when a screen first shows their letters. Played through 38 screens at three sizes and two text sizes, every letter was drawn by one of the three, and the name on a bag and the label off a jar are in Ash's hand. Seen in headless Chrome, not on a phone. The jars' close-up, which another job is building, still asks for the phone's own handwriting: it should use `var(--hand)` |
| U2 | **Few sizes, few shapes.** About five text sizes, four corner roundings and three kinds of button (*ours*) | **Fail.** About 13 text sizes on cards, 19 more inside drawings, and 24 roundings |
| U3 | **Nothing under 11 px,** body text 16 to 17, and **Text size** enlarges everything | **Fail.** 13 texts are under 12 px on a 390-wide phone and 22 on a 320. Text size doesn't reach words inside the drawings |
| U4 | **Readable contrast.** Text is 4.5 to 1 against what's really behind it, or 3 to 1 when large | **Fail,** twice: "4A" on the hall door and "BAGGIES", both 3.7 |
| U5 | **Nothing cut off or covered** at 320 × 568, at 390 × 844 and with the largest text | **Fail.** On a small phone a new order's Accept and Decline are below the edge. Captions cover the caller's face and three buttons. The largest text cuts the Set button and the morning card's rent line |
| U6 | **Menus belong to the game's world.** Sliders, switches, cards and lists are drawn for this game (*ours*, judged by eye) | **Fail.** Settings, Sandbox and the day's cards look like a form and a table (`03-settings`, `32-end-of-day`) |
| U7 | **Closes from the bottom.** What you use often is in reach of a thumb, and every card closes from its lower half | **Fail.** Settings, Sandbox, the playtest report and trimming close only from the top corner |
| U8 | **Clear of the notch and the home bar** | **Not measured.** The page asks the phone for its safe edges in 15 places (read in the code). Nobody has looked on a phone with a notch |

### The first minute

| | Passes when | Today |
| --- | --- | --- |
| F1 | **Playing in one tap.** Nothing to read or choose first | **Pass.** One press starts a run, and the second already gets a tick, a sound and a buzz |
| F2 | **Taught by doing, one line at a time** | **Pass.** The strip leads from the closet to a planted seed in 6 presses, and has said its part by press 8 |
| F3 | **The first sale inside 4 minutes,** [the build order's own bar](mobile-game.md#the-build-order) | **Fail.** 6.9 to 8.8 minutes in this build. Pull request 284 brings it to about 3 |
| F4 | **No dead air.** Never 30 seconds in the first ten minutes with nothing to do and nothing to watch (*ours*) | **Fail.** After the first yes to an order: 3.8 to 4.7 minutes with only the clock moving |
| F5 | **Help is never gone.** The goal and the controls can be read again at any time | **Pass.** The strip, and the list on the pause card |
| F6 | **Following the strip is enough for week one.** A player who does only what it says keeps the plant alive | **Fail.** In the third play test such a player lost the plant on day 5. [The lessons](mobile-game.md#the-strip-in-the-growers-cut) are designed for this |

### Pacing and rewards

| | Passes when | Today |
| --- | --- | --- |
| P1 | **Leave at any moment.** The day waits, and you come back to where you were | **Pass.** About 100 game days of play tests lost nothing |
| P2 | **Something new every day of the first week:** a person, a tool, a stage of the plant, a screen | **Fail.** Days 4 and 7 bring nothing new. The week goes 5 or 6, 1 or 2, 5, 0, 4, 3, 0 |
| P3 | **You see every reward land** where it's counted, counting up | **Fail.** Cash does. The day's card and the rent don't |
| P4 | **The big moments are big.** The first harvest, the first sale of your own bud, rent paid and eviction each fill the screen with a picture, movement and a sound of their own | **Fail.** 0 of 4. Rent paid is a line in italics on the usual card |
| P5 | **The next goal is always in sight** | **Pass.** The strip, with the jar against the rent |
| P6 | **A reason to come back tomorrow** that belongs to the story | **Fail** in this build. Texts while you were out merged later the same evening (pull request 274) and will pass at the next scoring |
| P7 | **Never punished for being away.** No energy, no timers that stop you, no streak to lose | **Pass,** by design |

### Loading and speed

| | Passes when | Today |
| --- | --- | --- |
| L1 | **Under 450 KB before the title,** zipped | **Pass.** 371, so 79 are left. It was 421 until the bud's drawing waited for the first touch and the game's core was built smaller: see [the old-phone limits](#the-old-phone-limits) |
| L2 | **The title within 4 seconds** on a slow phone and a slow connection | **Pass.** 2.6 |
| L3 | **Nothing that waits for the first touch is asked for before the title:** music, the close-up drawings and the rendered places | **Pass.** What loads later has no size limit: see [the old-phone limits](#the-old-phone-limits) |
| L4 | **Smooth.** On the slowed processor no frame takes over 34 ms, and nothing holds the page for over 50 | **Fail,** narrowly. Frames are 16.7 ms everywhere, but pouring once held the page for 86 ms and trimming for 60 to 73 |
| L5 | **30 frames a second on a real old phone** with 2 GB of memory, with no more than a quarter of the frames slower than 34 ms | **Not measured.** No real phone has been used |
| L6 | **No waiting between screens.** Every place, card and page opens within 100 ms, and a picture that arrives late fades in | **Pass.** 95 of 100 presses showed within 70 ms at the first score, when nothing loaded after the title. The recordings, the close-up drawings and the rendered closet arrive at the first touch now, so it is due to be measured again |
| L7 | **Memory stays flat** | **Pass.** 2.9 to 4.0 MB over ten minutes. Trimming and selling weren't in that run |
| L8 | **Resting costs nothing.** With nobody touching, the page is busy under a tenth of the time on the slowed processor (*ours*) | **Fail.** 15 to 28 percent |

### Saves and offline

| | Passes when | Today |
| --- | --- | --- |
| V1 | **Nothing is lost,** whenever the page closes or reloads | **Pass.** Halfway through a pour and a trim came back right. A half-typed name and a lamp in mid-drag weren't tried |
| V2 | **A run survives on an iPhone:** closing the browser, and a week away | **Fail,** and it can't be fixed where the game lives now. Inside another site's page an iPhone keeps a save for the visit only. It takes [the game's own address](#what-a-browser-game-can-and-cant-reach) |
| V3 | **Honest about saving.** If the phone won't keep the run, the title says so before you've played | **Fail.** An iPhone's title says how to keep a copy. But when the phone refuses to store, or is full, the warning is on the pause card only, and a private tab would still say "saved as you play" (read in the code) |
| V4 | **Plays without a signal** after the first visit, a reload included | **Fail.** Play carries on, but a reload shows the browser's error page |
| V5 | **On the home screen:** an icon, a name and the full screen | **Fail.** None of them. It takes the game's own address too |
| V6 | **A save can be copied out and back in** | **Pass** |
| V7 | **Old saves open after every update** | **Pass.** The tests open saves kept from earlier versions |

### Access

The settings themselves are designed in [settings and accessibility](settings-and-accessibility.md). These lines check the browser game against them.

| | Passes when | Today |
| --- | --- | --- |
| X1 | **The largest text loses nothing,** and text can be doubled | **Fail.** The largest is 160 percent, and it already cuts three screens |
| X2 | **Color is never the only sign.** In black and white every state still reads | **Not measured** |
| X3 | **Calm mode.** A phone set to reduce motion gets no sway, sliding or shake, without anybody opening Settings | **Pass.** Watched: the game starts calm and the fades take no time |
| X4 | **Every sound that matters has words** when Sound captions is on | **Not measured.** The switch is there, and speech always shows. Nobody has played a day with it on |
| X5 | **No holding or dragging without another way** | **Fail,** for one thing. Holding has "Press on and off". On a touch screen the lamp moves only by dragging |
| X6 | **A screen reader can play.** Every control has a name, and things in the rooms can be reached | **Not measured.** 28 names are in the code. Nobody has tried one |
| X7 | **One hand, upright.** Turned sideways it asks you to turn back, and the day waits | **Pass.** Tested by the small-phones job on 23 December |

### No rough edges

| | Passes when | Today |
| --- | --- | --- |
| R1 | **Nothing unfinished in reach.** No note about gray boxes, no file names, no testers' tools among the player's buttons | **Fail.** The title's note. The playtest report shows file paths and "impatient simulated player" (`34-playtest`). Eviction offers Sandbox and Playtest report. About ends in a wall of license text |
| R2 | **Every empty list says what to do next** | **Fail.** "No texts yet" stops there (`13-phone-empty`). The sticker book is rows of dashed circles |
| R3 | **Every no says why,** next to the thing | **Fail.** A caller who turns your price down just vanishes (`41-caller-refused-price`). Three refusals have no words at all (read in the code) |
| R4 | **No word cut off, and one name for each person and thing** | **Fail.** "Plumber's Cho…" on every bag. Nadia is "N." in one place and "Nadia" in another |
| R5 | **A hint never covers its own thing, or a button** | **Fail.** "Drag up or down" lies across the lamp, "Weigh and bag" over the fresh harvest (`46-table-harvest`), and a toast over Take back (`26-scale-nothing-left`) |
| R6 | **No open bug a player can see** | **Fail.** 21 are open for the browser game in [the Bug Hunt](bug-hunt/README.md) |
| R7 | **Nothing breaks it:** a call, a locked phone, a second tab, the Back button | **Fail,** for Back: it leaves the game, though the run is kept. A second tab and leaving are handled |
| R8 | **Every line has been read in one sitting,** against one list of words, by somebody who didn't write it | **Not measured.** Only samples were read |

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

Only the start has limits. **There is no total limit:** at 21:15 UTC on 23 December 2026 the owner picked "No total limit, keep fast start", which replaces the "up to about 7 MB" from earlier that day. [The size check](../Tools/prototype/build/budget.mjs) fails for four things, all about the start, and GitHub runs it on every pull request. Two of them are these limits:

| Limit | Today | Left | Will the plan fit? |
| --- | --- | --- | --- |
| 450 KB before the title, zipped | 426 | 24 | **Only just.** The fonts are in and cost 28.6 KB, where the plan had kept 47 for Inter alone. But the start was 396 KB without them: it grew by 25 KB in two hours from 371, where two steps of [job 10](#new-jobs-most-noticeable-first) had brought it from 421. It grows with every script that `main.js` brings in at its top and every line the game's core carries, whether the first minutes use it or not. So job 10 goes on, and a job that adds to the start measures it first |
| The title in 4 seconds | 2.8 | 1.2 | **Yes.** The fonts added 0.2 |

The third is a rule, not a size: **what waits for the first touch may not be asked for before the title.** That is the `music/` folder, the `closeups/` folder and the rendered places listed in [`first-touch.mjs`](../Tools/prototype/build/first-touch.mjs), however little they weigh.

The fourth is a rule too: **only the title's fonts may be asked for before the title.** A browser fetches a whole font for the first letter drawn in it, so one word in the handwriting on the title screen would cost every player 44 KB. The list beside the fonts, [`fonts.json`](../Tools/prototype/web/fonts/fonts.json), says which ones the title needs, and the check fails for any other.

**Pictures, sounds, fonts and music have no limit.** The check only prints their size and how long the slow phone takes to fetch them, on lines that start with `SIZE`. Today pictures, sounds and fonts are 3,461 KB, and that phone fetches them in about 18 seconds while you play: the pictures of the people at the door and of the places are 2,226 KB, the sounds 1,071 and the fonts 164 with their licenses. The music is 1,595 KB, which would take it 8 seconds more: four pieces of about 50 seconds, and a phone fetches only the ones it comes to.

Measured at 01:30 UTC on 24 December, on `main` (commit `add7015`) with the fonts. The 371 KB before it was measured at 23:35 UTC on 23 December (commit `b358271`), with the two changes to the start that came with that version: the bud's close-up drawing is fetched at the first touch, and the game's core is built smaller.

**"Before the title" means before the first touch.** The check counts every file the page asks for by itself, until it has been quiet for a second after the title is up. So a new file stays out of the start only when the page asks for it at a touch, as it does with the recordings. A script that `main.js` brings in at its top is in the start. So is anything fetched the moment the title is up. The bud's close-up drawing was, at 15.6 KB with its kit. It is now fetched at the first touch, which took 15 KB off the start. The check lists every file of the start on its line "All of them".

**What it costs a slow phone.** The test phone downloads 200 KB a second. Nothing changes before the title. After it, the plan's estimate of about 2.5 MB of pictures, sounds and fonts takes 13 seconds to arrive while you already play, the first room first. That is rooms and things 1.1 MB and people 0.5 MB (the graphics job's own split), fonts 0.13 MB (measured, and 0.15 as built) and sounds about 0.8 MB (an estimate: the 40 actions with their takes at today's average of 6.5 KB a clip, and five short room loops). The sounds have since come to 1.04 MB. The music came out smaller than the plan's 2.2 to 3.2 MB: it is 1.6 MB for four pieces of about 50 seconds. All four take 8 seconds more, and until a piece has arrived the game is simply without it.

**Music loads last, and the check holds it to that.** Music is whatever lies in the page's `music` folder. A file from it that the page asks for before the title fails the check, whatever its size. After the title the room's pictures and sounds come first, and then the music, one piece at a time, the piece for the day being played first.

**A phone that saves data.** Chrome and Samsung's browser on Android tell a page that the phone is saving data, and there the game skips the music. An iPhone tells a page nothing, and neither does Firefox ([MDN's table](https://developer.mozilla.org/en-US/docs/Web/API/NetworkInformation/saveData#browser_compatibility), read on 23 December 2026). There the Music switch in Settings is the only way to go without it, and Settings has no such switch yet: the sound job builds it. [The other way](to-review/aaa-polish.md) is in the review list.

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
| 4 | **One command that scores this page** | New: `build/quality.mjs`, made from the scripts in `aaa-polish/scripts/` | It prints pass or fail for every line a machine can judge, and the daily play runs it | Now. A new file |
| 5 | **One interface kit** | New: `kit.css` and a `fonts/` folder. Then `settings.js`, `sliders.js`, `book.js`, `about.js` | U1 to U7, X1 and X5 pass at all three sizes | **The fonts are in since 24 December,** and U1 passes: `fonts/`, the first lines of `kit.css`, and [the script that cuts them](../Tools/prototype/README.md#the-fonts). Next: U2's few sizes, corners and buttons into `kit.css`, then the four screens. About's first credit [runs off the screen](bug-hunt/bugs/about-credit-runs-off-the-screen.md) at every size, which belongs to this job too |
| 6 | **Make the big moments big** | `cards.js`, `resultcard.js`, `morning.js`, `bed.js` | P3, P4, M6 and A4 pass | Now. Pull requests 284 and 291 have merged |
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

The first two rows would leave about 98 KB spare and the third about 114, a little less in practice, because the code that fetches weighs something too. The job's bar is 100. Sending the core as a file of its own was measured as well, and it saves only 9 KB, so the core stays one file.

The round that was running on 23 December is finished before a new job starts, so jobs 5 to 8 wait with job 10 for the next one.

**The first sitting comes first.** A new player meets the screens in this order, and they are brought into the new look in this order: the closet and the plant (running), the title, the table with the scale and the bags, the door with the hall and the caller, the phone, the bed with the window and the day's two cards. Then trimming and naming (day 5), rent paid and eviction (day 7), and last the pause card, Settings, the sticker book and Sandbox. A screen goes live only when everything on it is in the new look, so nobody sees a rendered room with flat things in it.

## Keeping this page current

- **A job that lands** changes its lines here in the same pull request, with the number it measured.
- **The daily play test** scores the lines a play-through can judge and says which changed. Once job 4 has merged it runs that command.
- **A line marked *ours*** can be argued with. Change the number here, and say why in the pull request.
- **A new version of this page** when a line is added or dropped. A changed score isn't a new version.

## Today's game in pictures

`main` on 23 December 2026, at 390 × 844.

![Twelve screens: the title, the first minute, the door shut and with a caller, haggling, the table, the scale, and the closet empty, with a seedling, a half-grown and a ripe plant](pictures/mobile-quality/2026-12-23-rooms.jpg)

![Twelve screens: the phone's home, list, a thread and the price page, trimming, naming, the bed by day and by night, the end of the day, the morning card, rent paid and eviction](pictures/mobile-quality/2026-12-23-phone-and-cards.jpg)

![Twelve screens: Settings, Sandbox, the pause card, the sticker book empty and with one sticker, the playtest report, an empty phone, a fresh harvest on the table, a bag in hand at the door, a caller who turned the price down, an empty tray at the scale, and About](pictures/mobile-quality/2026-12-23-menus-and-the-rest.jpg)

## Where the bars come from

- **This project:** [mobile game](mobile-game.md), [visual style](visual-style.md), [sound](audio/README.md), [the interface](ui/README.md), [motions](animation/README.md), [settings and accessibility](settings-and-accessibility.md), and the limits in [`budget.mjs`](../Tools/prototype/build/budget.mjs).
- **Art:** light from the upper left is [the convention](https://en.wikipedia.org/wiki/Top-left_lighting). Shadows where things touch: [80 Level](https://80.lv/articles/building-environments-for-a-cartoon-game). Characters that never stand still: [Deconstructor of Fun on two merge games](https://www.deconstructoroffun.com/blog/just-dessert-vs-gossip-harbor-who-merged-it-better).
- **Movement:** how long things should take, [Nielsen Norman Group](https://www.nngroup.com/articles/animation-duration/). Easing, [Material's motion](https://github.com/material-components/material-components-android/blob/master/docs/theming/Motion.md). Never blocking a touch, [Apple](https://developer.apple.com/design/human-interface-guidelines/motion). Weight, [twelve principles for game animation](https://www.gamedeveloper.com/game-platforms/12-principles-for-game-animation). No loading between screens, [Deconstructor of Fun on Royal Match](https://www.deconstructoroffun.com/blog/2021/3/21/royal-match-the-new-king-from-turkey).
- **Touch:** 100 ms to answer and 50 to work, [RAIL](https://web.dev/articles/rail). Sizes, [WCAG 2.2](https://www.w3.org/WAI/WCAG22/Understanding/target-size-minimum.html) and [Android](https://support.google.com/accessibility/android/answer/7101858). Buzzes, [Android](https://developer.android.com/develop/ui/views/haptics/haptics-principles) and [Apple](https://developer.apple.com/design/human-interface-guidelines/playing-haptics).
- **Sound:** the handheld loudness level, [Sony's ASWG-R001](http://gameaudiopodcast.com/ASWG-R001.pdf). Takes: Unpacking planned ten for each thing on each surface, [Game Developer](https://www.gamedeveloper.com/marketing/auditory-tales-from-the-making-of-zen-puzzler-unpacking). The first touch, [MDN](https://developer.mozilla.org/en-US/docs/Web/API/Web_Audio_API/Best_Practices). Mixing with the player's own music, [the audio session](https://www.w3.org/TR/audio-session/).
- **Interface:** contrast, [WCAG 2.2](https://www.w3.org/WAI/WCAG22/Understanding/contrast-minimum.html). Text sizes, [Apple](https://developer.apple.com/design/human-interface-guidelines/accessibility). Safe edges, [MDN](https://developer.mozilla.org/en-US/docs/Web/CSS/env). The thumb's reach, [Smashing Magazine](https://www.smashingmagazine.com/2016/09/the-thumb-zone-designing-for-mobile-users/).
- **The first minute and pacing:** [GameAnalytics](https://gameanalytics.com/blog/tips-for-a-great-first-time-user-experience-ftue-in-f2p-games), [GameRefinery](https://www.gamerefinery.com/first-impression-seals-the-deal-onboarding-best-practices-part-1), [Deconstructor of Fun on Gossip Harbor](https://www.deconstructoroffun.com/blog/2024/8/19/finding-genre-success-the-case-of-gossip-harbor).
- **Loading:** [Core Web Vitals](https://web.dev/articles/defining-core-web-vitals-thresholds). What Google asks of web games: [GameSnacks](https://developers.google.com/gamesnacks/developer) and [YouTube Playables](https://developers.google.com/youtube/gaming/playables/certification/requirements_stability). Slow frames, [Android vitals](https://developer.android.com/topic/performance/vitals/slow-session). What loading costs in players, [Poki](https://poki.com/blog/what-makes-high-quality-browser-game).
- **Saves:** [WebKit on storage](https://webkit.org/tracking-prevention/), [the 7 days](https://webkit.org/?p=10218), [the home screen](https://developer.mozilla.org/en-US/docs/Web/Progressive_web_apps/Guides/Making_PWAs_Installable), [Poki's requirements](https://sdk.poki.com/requirements).
- **Access and finish:** [WCAG 2.2](https://www.w3.org/WAI/WCAG22/quickref/?levels=aa), [Game Accessibility Guidelines](https://gameaccessibilityguidelines.com/basic/), [Google's core quality](https://developer.android.com/develop/quality-guidelines/core-app-quality), [Apple's review guideline 2.1](https://developer.apple.com/app-store/review/guidelines/), [Nielsen Norman Group on error messages](https://www.nngroup.com/articles/error-message-guidelines/).
