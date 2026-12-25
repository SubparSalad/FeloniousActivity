# The browser prototype

Version one of the one-room demo, playable in a phone browser before any of it exists in Unreal. It's a design tool: play a week, and find out whether growing, bagging, haggling and making rent is fun while changing it is still cheap. It isn't the game, and nothing here ends up in the game.

**It is finished:** since 24 December 2026 no new work goes into it, and the [PC game](../../docs/roadmap.md#now-groundwork-for-the-pc-game) comes next. It still builds and its tests still run, because they check that the rules it shares with the PC game stay right.

**The rules are the real ones.** The page runs the same C++ simulation the game will run (`Plugins/FeloniousSim`), compiled for the browser, and reads the same data tables in `Data/`. The plant, the scale, the regulars, their texts, the haggling, the knocks and the rent behave here as they will in Unreal. Only the hands and the pictures are different, and one thing you can switch off: the browser game's own pace, a shorter day and an earlier first customer ([below](#phone-pace)).

<p align="center">
  <picture>
    <source media="(max-width: 700px)" srcset="../../docs/pictures/browser-game-narrow.png">
    <img src="../../docs/pictures/browser-game.png" width="100%" alt="Four screens of the browser version: a flowering plant under a lamp in the closet, a text from Lenny with an order, buds on a scale that reads exactly 7.0 grams, and Lenny haggling through the door chain">
  </picture>
  <br>
  <em>December 2026, in the first drawings. The closet has rendered pictures since.</em>
</p>

1. **Grow.** Water, light and patience. You read the plant by looking at it.
2. **Answer.** A regular texts an order and a time. Say yes and you have to have it.
3. **Weigh.** Bag it to the tenth of a gram. Customers notice a light bag.
4. **Sell.** They haggle through the door chain, the cash goes in the jar, and the rent comes out on Sunday.

## Play it

- **On your phone:** open the page's private link from the project. It needs no install, and your run is kept in that browser. Safari and every browser on an iPhone forget it when they close: the title page there says how to keep a copy.
- **Hold a phone upright.** Sideways, the page asks you to turn it and the day waits. One tab plays a run at a
  time: open it in a second one and the first stops and says so.
- **On your PC:** build it, serve the folder, and open `http://localhost:8000`. These lines work in fish, from the project's folder:

  ```
  bash Tools/build-prototype.sh
  python3 -m http.server 8000 --directory Saved/Prototype/web
  ```

  The first build needs Emscripten, the compiler that turns C++ into something a browser can run. `Tools/prototype/build/emsdk-env.sh` says how to install it.

From waking up to bedtime takes seven and a half minutes, and sleep skips the rest, at any hour. The first customer knocks around the third minute, and the first rent comes within the hour.

### Phone pace

Those times are the browser game's own. It plays its week at a phone's pace, so that the first sale fits a short sitting:

| | Phone pace off | Phone pace on |
| --- | --- | --- |
| A game day | 15 real minutes, a little over nine of them awake | 12 minutes, seven and a half awake |
| The first customer of a run | Knocks in the evening, about five minutes after their text | Knocks about two game hours after their text, which is about one real minute |
| Everybody after them | Knocks in the evening | The same |
| A customer waits at the door | 75 real seconds | The same |

- **To switch it off:** **Settings, Controls, Phone pace.** It counts from your next new run. A run keeps the pace it started with, so **Continue** goes on as it was, and so does a run from before there was a phone pace.
- **Where the numbers are:** the `Phone` row of `Data/Core/DT_GameRules.csv`, beside `GrowersCut`, the rules a new run plays by with the switch off. Only three columns may differ between the two: `RealMinutesPerGameDay`, `DoorWaitMinutes` and `FirstVisitHoursAfterText`. `python3 Tools/check-data.py` stops if any other does.
- **To test the week at the PC demo's pace**, switch Phone pace off first. The pause screen and the report under For testers say so when a run is at phone pace.

Why these numbers, what was measured and what to watch for when you play: [the phone's pace](../../docs/browser/mobile-game.md#the-phones-pace).

## Kept quick on old phones

`bash Tools/test-prototype.sh` ends by weighing the built page, and GitHub runs it too. It fails for four things only, all about the start: when what a phone downloads before the title screen passes 450 KB zipped, when the title takes over 4 s on a slow phone (1.6 Mbps with 150 ms waits, a processor four times slower, as headless Chrome plays it), when a file that has to wait for the first touch is asked for before the title, and when a [font](#the-fonts) is asked for before the title that the title doesn't need. The files that wait are the `music/` folder, the `closeups/` folder, and the rendered places and the screens no title needs (the phone, the scale, Settings and the like), listed in [first-touch.mjs](build/first-touch.mjs). What loads after the first touch has no limit: the check only prints it, on lines that start with `SIZE`. The budgets are at the top of [budget.mjs](build/budget.mjs). Recordings are fetched at the first touch, and a drawing that keeps moving should move with `transform` or `opacity`, not be rebuilt: rebuilding is what drains an old phone.

## The fonts

The page brings the [style guide's three fonts](../../docs/look/visual-style.md#fonts), so it looks the same on every phone. They are in [`web/fonts/`](web/fonts/), each with its license beside it, and the first lines of [`web/kit.css`](web/kit.css) tell the browser about them. A screen asks for one by its name in the style sheet: `var(--ui)` is Inter, the game's own voice; `var(--mono)` is JetBrains Mono, the landlord and the machines; `var(--hand)` is Caveat Brush, Ash's handwriting, which has one weight.

| File | What is in it | When a phone fetches it |
| --- | --- | --- |
| `inter.woff2` | Inter in every weight from 400 to 900: the letters and signs of an English keyboard, and the game's own marks | With the start |
| `inter-italic.woff2` | The slanted Inter, the same letters | With the start, for the title's tagline |
| `inter-more.woff2`, `inter-italic-more.woff2` | Inter's letters with accents and its rarer signs, upright and slanted | When such a letter first shows, in a strain's name for one |
| `jetbrains-mono-regular.woff2`, `jetbrains-mono-bold.woff2` | JetBrains Mono, all its Latin letters | When a text from the landlord or a readout first shows |
| `caveat-brush.woff2`, `caveat-brush-more.woff2` | The handwriting, split the way Inter is | When a bag or a jar's label first shows |

**They are made, not typed.** `python3 Tools/prototype/build/make-fonts.py` cuts them from the whole fonts in [`SourceArt/UI/Fonts/`](../../SourceArt/UI/Fonts/) and writes the list beside them, `fonts/fonts.json`, and the rules in `kit.css`. It needs the real fonts (`git lfs pull`) and fontTools (`sudo pacman -S python-fonttools python-brotli`), and two runs give the same bytes. `python3 Tools/prototype/build/make-fonts.py --check` needs neither: it says whether the folder still holds what the list describes, and the tests run it.

**A build without `git lfs pull` has no fonts.** Git LFS leaves a few lines of text in each font's place. The page can't read those, and it writes in whatever font the phone has without a word, so the page looks right on a PC that has Inter installed. The build's last lines count the fonts, sounds and other files that were never downloaded: read them before a build goes anywhere.

**A new sign in the game's words,** such as another arrow: add it to `GAME_MARKS` at the top of the script, run the script and commit what it wrote. A letter with an accent is in the "more" files already. A sign that no file holds is drawn in the phone's own font, which looks out of place.

**The title's two fonts stay small,** because every player waits for them: 118 letters and signs, 28.6 KB together. The size check fails when the page asks for any other font before the title, and `build/fonts.test.mjs` fails when the two pass 32 KB.

## Friends in one room (two windows so far)

The first steps of [friends in the demo](../../docs/multiplayer.md#friends-in-the-demo-the-browser-game). They work between windows of one browser on one PC, not yet between PCs.

1. Build and serve the page as in [Play it](#play-it).
2. Open `http://localhost:8000/friends.html` and press **New run**.
3. Press **Copy invite link**, open a new window, and paste the link into its address bar. Put the two windows side by side. In the new one, type a name and press **Ask to come in**. In the first, press **Let in**.
4. What one window does, the other shows. The pause menu of the first window no longer stops the clock while somebody else is in the room.

The first window is the host. The room itself runs apart from it, in a shared browser worker, so closing the host's window doesn't end the game: the other window takes over after a few seconds, exactly where the room was. Keep at least one window open. A room's run is kept apart from your solo run. It is all in [`web/friends/`](web/friends), and `build/friends.test.mjs` and `build/handover.test.mjs` check it.

Who does what, to try with the two windows:

1. In one window, pick up the watering can or go to the scale. The other window's top line says who has it, and pressing it there answers **Somebody else has it**. **Step away** frees the scale.
2. Cut a plant or seal your own first bag: the trim and the naming box open only for the player who started them.
3. Lie down in one window: the line says **1 of 2 asleep**. The night passes when both have lain down, or when the other has done nothing for five minutes.
4. **Pause for everyone** on the top line stops the clock for both, until either presses **Carry on**.
5. Close the host's window while the other stays open, or press **Drop me for 10 s** in it. The other one hosts, at once after a close and after a few seconds after a drop, with the same jar, plant and clock. What the old host did in the last second or two may be missing.
6. Press **Make me host** in the window that isn't hosting. The hosting moves over once nothing is held and nobody is at the door.

A line in the core says whose it is (`as 2 pour 250`); `build/seats.test.mjs` has two robots share a run that way.

**On two PCs at home.** `bash Tools/play-with-friends.sh` builds the page and runs the room program, so a friend on the same Wi-Fi can join. It is built and not yet tried on two real PCs. The steps are in [Play with a friend on your Wi-Fi](../../docs/guides/friends-at-home.md).

## Try a different number

**On the page, right away.** The Sandbox is under **Settings, About, For testers, Open the Sandbox**. It has a slider each for the rent, the price your phone starts on, how late a first text can come, how fast plants grow and how long a day lasts. The small mark on a slider is the game's own number, at the pace Settings is on: the day's mark sits at 12 minutes with Phone pace on and at 15 with it off. A run you start there plays by yours for as long as it lasts, and the pause screen and the report under For testers say what was changed. Nothing in the project changes.

**To keep one,** press **Copy my numbers** and paste it to Claude, or change it yourself:

1. Change the value in `Data/`. What you copied says which file, row and column. Where it names more than one row of the game rules, such as `VersionOne`, `GrowersCut` and `Phone`, the number goes into each of them.
2. Run `bash Tools/build-prototype.sh` again and reload the page. Every new run plays by the new number.
3. Unreal will read the same file, so the change is already in the game. A number that is only in the `Phone` row, such as its day length, stays the browser game's.

For a question about odds, such as "how often does a careless player make rent?", ask `bash Tools/balance-sweep.sh`. It plays hundreds of weeks, at the PC demo's pace whatever pace your run had, and what you copied ends with the line that asks it about your numbers. The prototype answers the other kind of question: how it feels.

**For another slider,** put `yes` under `Slider` in that number's row of [levers.csv](../balance/levers.csv) and build the page again. It has to be a row that sets one cell of one table.

**To change how loud a sound is,** change its `loud` in [sound-picks.js](web/sound-picks.js), from 0 to 1, and build again. That file holds every number about the sounds, with what each one does at the top.

**To change a sound itself,** change its lines in [make-sounds.py](listen/make-sounds.py) and run it. It cuts the takes from [the recordings](../../SourceArt/Audio/Recorded) and our own sounds, sets them all equally loud, and writes [where each came from](web/sounds/CREDITS.md). `node Tools/prototype/build/sound-check.mjs` then plays the built game for a minute and measures it. The [listening page](listen/index.html) plays every sound by itself; to publish it, put `listen/`, `web/sound*.js`, `web/samples.js`, `web/music-takes.js`, `web/sounds/` and `web/music/` in one folder.

**The music** is our own songs, cut into loops by [make-music.py](listen/make-music.py), which also writes [which song each piece is](web/music/CREDITS.md). `web/soundmusic.js` plays them: a piece now and then, by the hour and the day, with quiet in between. How loud each is stands in `MUSIC_LOUD` in `web/sound-picks.js`.

## Putting it on a website

Nothing goes online by itself. This only makes a folder on your PC, ready to drag into Cloudflare Pages. In fish, from the project's folder:

```fish
git lfs pull
bash Tools/package-web.sh
```

`git lfs pull` fetches the sounds, pictures and fonts, which the folder can't do without. The folder is `Saved/Prototype/upload`, and the script ends by saying what is in it and what to do next. To get a zip for itch.io as well, add `--zip`.

- **The switches** for a counter and ads are in [website.json](website.json), all off. The script writes them into the folder's copy of `online.js`, never into the one in the repository. This repository is public, so whatever you commit in that file can be read by anybody.
- **The title and the picture for shared links** go in by themselves once `site` in that file has an address. [What they say](../../docs/marketing/phone-game-page.md).
- **The privacy page** goes in by itself when the counter is on: `privacy.html`, made from [the notice](../../docs/legal/privacy-notice.md#on-its-own-website-with-the-counter-on) with your name (`maker`) and `contact` filled in. Change its words there, and read the page before you upload it.
- **If it stops,** it says why and what to do, and the folder from last time stays as it was.
- **Don't add or change files in the upload folder.** The script only replaces a folder whose files are as it left them.
- **Going public** is your own step: [the order to do it in](../../docs/research/ads-and-visitor-counts.md#your-own-website-the-picked-route).

## Let somebody else play

Each sitting writes the same [session log](../../docs/playtest/session-log.md) the game will write from build week 9 on. **Settings, About, For testers** (Settings is on the title and pause screens) turns it into the page of facts that `bash Tools/replay-session.sh` makes from a real playtest, ready to copy: how long each first step took, how the plant was kept, the bags, the haggling and the time with nothing in it. **Step through it**, on the same screen, goes through a run [one moment at a time](../../docs/playtest/step-through.md), and **Copy the log** takes a run to the PC. The log holds no names and nothing anybody typed, and it stays on that phone until somebody copies it. The [playtest kit](../../docs/playtest/README.md) has the words to say and what to look for.

## How it differs from the planned 3D game

Judge the loop here: whether you want to check on the plant, whether a text makes you look at the clock, whether the haggle is a real choice, whether rent day is tense. Leave these for Unreal:

| In the planned game | Here |
| --- | --- |
| You have a body in a room. Walking, turning and carrying take time, and you only see what you face | One tap turns you to the door, the table, the closet or the bed. Chores are quicker, and a knock while your hands are full costs less |
| You read the plant by walking around it under a real light | A flat drawing made from the same numbers: height, droop, yellowing, burned tips |
| You pour, pinch, seal and hand over with the mouse on real objects | Holds, drags and big buttons. How good bagging feels has to be judged again in 3D |
| The scale beeps every time its number settles, on target or not | It beeps only when the bag is exact |
| One press is one grab at the scale | Holding **Tap or hold to add**, **Take back**, the tray or the pan goes on grabbing until you let go, as phone games do. Nothing stops it at the right weight but you |
| Trimming is a short hold-and-click action, still to be designed | A timing game made for this page. The simulation turns your clean cuts into quality, but the timing is a guess |
| The can is filled at the sink | The can never runs dry |
| Two players in the same room | One player on `index.html`. [`friends.html`](#friends-in-one-room-two-windows-so-far) shares a run between windows of one browser; [the rest is being built](../../docs/multiplayer.md#friends-in-the-demo-the-browser-game) |
| The room is quiet: nothing on screen says what to do, and you learn what's in the jar by counting it | A strip at the top says what to do next and shows the jar against the rent, as phone games do ([why](../../docs/browser/mobile-game.md)). **Settings, Controls, Goal strip** turns it off |
| Nothing keeps score until a later demo | Version one's eleven [achievements](../../docs/design/achievements.md) are counted as jobs in a sticker book, with a page for the strains you bred and named. A star on the strip and the pause menu open it. A sticker goes in when the day ends and gives nothing. A Sandbox run earns none |
| A sale is cash through the gap and the jar | The cash flies on to the strip and the sum counts up, a finished step gets a tick, a sealed bag a stamp and a plant in a new stage a glint. None of it waits for a touch, and **Camera movement** on Reduced keeps it still |
| The morning starts at the bed | Straight after sleeping, the plant grows in the closet from last night's height to this morning's. Whoever closed the game at bedtime comes back to a morning card first, with the day stopped behind it until **Get up** |
| A day is 15 real minutes, and the first customer of a run knocks in the evening like everybody after them | A day is 12 minutes, and the first customer of a run knocks about a minute after their first text, so the first sale fits a short sitting ([Phone pace](#phone-pace)). **Settings, Controls, Phone pace** turns it off for your next new run |
| Version one pays the same for every bag of a grade | A new run plays by the [grower's cut](../../docs/demo/one-room-demo.md#the-growers-cut-what-makes-it-a-weed-simulator)'s first slice: the price follows the bud. Look closely at a harvest and it says what went well, what didn't and what each mistake costs a bag. Customers say it at the door too. A run started before that goes on by the rules it began with |
| The project's sound files | Free recordings and the project's own sounds, cut for a phone ([what each is made from](web/sounds/CREDITS.md)). The music is our own ([which song is which](web/music/CREDITS.md)) |
| A product name on the block list, such as a real brand, is refused | Only the name already on the stash jar is refused |

A few numbers have no column in the game's tables, because they belong to this page and not to the game: how long a stuck player waits for a nudge, how long a button is held, how much time one message may claim. They are in [tuning.csv](tuning.csv), and each row says what it's for. Numbers the game needs too are in `Data/`: the pour speed and the lamp chain's travel in `DT_Equipment`, the trim's cuts in `DT_RecipeSteps`, and the pass-out hour, sunset, price step, longest product name, phone re-buzz and bag-text delay in `DT_GameRules`. The phone's pace is in that table too, as a row of its own, `Phone`, which the PC demo doesn't play by.

## How it's made

| Part | Folder | What it is |
| --- | --- | --- |
| The game core | `core/` | A one-player server in C++ around the simulation: the clock, the pot and the lamp, the trays, the scale and the bags, the phone, the door, the jar, sleep, saves and the session log. `core/core.js` is the thin JavaScript side of it: it finishes the sentences and keeps the save and the logs in the browser. |
| The screens | `web/` | The touch page: plain HTML, CSS and JavaScript, drawn in code, with [its own fonts](#the-fonts). It shows what the core says and sends what the player does. It never changes a number itself. [`web/closeups/`](web/closeups/README.md) holds the close-up drawings for the coming slices, not in the game yet. |
| The build and its test | `build/` | The scripts behind `Tools/build-prototype.sh` and `Tools/test-prototype.sh`. `page-tables.py` picks the tables a phone downloads: those the code names, without the rows of later versions, except in the few tables a loader reads whole. `lean.mjs` then takes the comments out of the built scripts and styles, so a phone downloads less; no line moves, so an error still names the line of the source. |

**Which rules a run plays by.** `Presets` in `core/World.h` lists the rows of `DT_GameRules` the page can play, and `NewRunPreset` the one a new run gets. A save keeps the row it was started with, so changing what new runs play never changes a run somebody is in the middle of. What a bud tells about itself is worked out in the simulation (`Day/BudStory.h`), put into words in `core/BudTalk.cpp`, and drawn by `web/bud.js` (the close look) and `web/receipt.js` (the door).

[interface.md](interface.md) lists every command the page can send and everything the core sends back. [names.csv](names.csv) holds the stash jar's name and the names **Suggest a name** can offer.

## The line and the jars, not in the game yet

The hand games for [the grower's cut](../../docs/proposals/perfect-weed-simulator.md#built-and-played-in-the-browser-first)'s slices 2 and 3 are built and can be tried by themselves, on stand-in numbers: hang a branch, bend its stem, weigh it, take it down, fill a jar, squeeze a bud, lift the lid. Each action has two ways, and ★ marks the one picked until a phone says otherwise. In fish, from the project's folder, with no compiler needed:

```fish
bash Tools/prototype/hands/build.sh
python3 -m http.server 8000 --directory Saved/Hands
```

- **The screens** are `web/line.js` and `web/jars.js`, with their `.css` and `web/handsounds.js`. Each is made like the trim game: `createLine(game)` and `createJars(game)` draw what `view` says and call `game.send`, `sound`, `buzz` and `refuse`. Give `game` a `back` and they show a Back button.
- **The pretend core** is `hands/standin.js`. Its `view` and commands are what a slice's C++ has to offer, or the screens have to be taught the real ones.
- **The game doesn't ship them yet.** `Tools/build-prototype.sh` leaves them out. Together they are about 125 KB, more than the page has left under its 1200 KB limit, so the slice that mounts them has to make room.
- **Their tests** drive real touches at three phone sizes: `node Tools/prototype/hands/test-line.cjs` and `test-jars.cjs`.

## Hand games being tried

`hands.html` is a page of its own for the hand work of slices 6 and 7: seed packets, the outlet timer, the wall switch, the dark room and picking male flowers, two ways each. The modules are in `web/hands/`, made the way `web/trim.js` is: the page plays the hands, sends a command, and reads what the core says. Nothing in the game loads them yet. The choices still open are in [to review](../../docs/to-review/light-timer-and-flower-picking.md). To run it here, then open `http://localhost:8000/hands.html`:

```
python3 -m http.server 8000 --directory Tools/prototype
```

Wiring one in takes, besides loading it and its styles:

- **Commands the core doesn't have yet:** `seed <row>` (today `seed` ignores a row), `timer <on> <off>`, `light on|off`, `closet shut` (and `closet open` meaning open now), `flower pick <i>`.
- **What the page reads:** `view.seeds` and `view.chosen`, `view.room.light`, `view.timer`, `view.closet.open`, `view.clock.hour`, `view.pot.soilWater`, `view.plant` (`byLight`, `dark`, `broken`, `males`, `picked`), and `rules.tuning` `NightHoursNeeded`, `WindowLightFrom`, `WindowLightTo`, `MaleFlowers`. `hands-page.js` stands in for all of it, and its numbers are stand-ins.
- **Rules belong to the core.** Whether a night broke is read from `view.plant.broken`. The core should also say where the male flowers sit and which are gone, or a reload moves them, and should shut the closet on sleep and on load.

## What is checked

`bash Tools/test-prototype.sh` takes about a minute, and GitHub runs it when the simulation, the tables or the prototype change:

1. **The browser and the PC agree.** A robot plays five weeks as five kinds of player, one of them pressing everything at random, then one week with every slider at its lowest, one with every slider at its highest and one at phone pace. The same commands go to the browser build, its plain JavaScript twin and a program built for the PC, and every answer has to match, byte for byte. In the two slider weeks the PC reads tables that the balance sweep changed, so a slider does exactly what changing the table does. The phone week is closed and opened again twice, and each time its save has to bring its own pace back.
2. **The session logs tell the truth.** Each sitting is played again from its log alone, by the same replay a real playtest uses, and has to end with the same plant, trays, bags, money and rent. A log names the row of the game rules it was played by, and the replay plays by that row.
3. **The moments a normal week skips go as the design says:** staying up until 2, losing the flat, a dead plant, light and heavy bags, a customer nobody answered, two at the door at once, and saves opened halfway through a sale.
4. **A new page keeps your run.** [Games saved by earlier pages](build/old-saves/README.md) open in this one and play on.
5. **The page's playtest report and the PC's are the same text,** and so are the steps that [the page that walks through a run](../../docs/playtest/step-through.md) shows. That page's words are checked on every run the robot played.
6. **The goal strip says the right thing** at each step of a first day, and after that day never says anything about water, light or when to cut. A tick is only for a step you finished, and the sum counts up without going back and ends exact.
7. **The morning is true.** The heights on the bedtime and morning cards add up, closing the game passes one night and never two, a run without a remembered evening still opens, and no line gives away that a plant is ripe.
8. **Holding Add never adds behind your back.** Every way to press it, by finger, mouse and keyboard: a tap is one grab, a hold goes on at one beat, and lifting, sliding off, leaving the page or closing the scale ends it.
9. **The sticker book counts what happened.** The robot's weeks earn what they should and nothing they shouldn't. The book outlasts a new run, an eviction and a copied save, opening an older save counts nothing twice, two tabs take nothing from each other, and only a new run takes over the book's streak of exact bags. A save from before the book gets what it can prove, and its counts and names are kept when a New run or a pasted save takes its place. A damaged book is put aside and recovered from the save where it can be, and a book from a newer page is left alone.
10. **Phone pace does what it says, and no more.** The first knock of a run comes about two game hours after the first text and inside four real minutes, and the next customer knocks in the evening as before. A customer waits the same 75 real seconds at the door. A saved run goes on at the pace it started with, whatever the page was playing, a run from before there was a phone pace opens at the PC demo's, and the playtest report plays a run by the row its log names.
11. **A phone isn't kept waiting.** Everything that comes down before the game opens has to stay under 1,200 KB, about six seconds on a weak connection.

What no test can say is whether it's fun. That part is yours.
