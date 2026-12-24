# Build weeks 48 to 52: after the arrest

**By the end of week 52** getting caught is no longer the end of the game. You have your photo taken. You lie awake and guess what gave you away. You read what they wrote, get out, and spend a week taking the case apart from the same room you grew it in. Then court, and life goes on.

These steps were written ahead, without an editor to test them in. See [the note on the index page](README.md).

[← Weeks 44 to 47](weeks-44-47.md) · [Build weeks](README.md) · [Spare weeks →](weeks-53-and-later.md)

---

## Before week 48

- [ ] Weeks 44 to 47 are merged, and a warrant ends in an arrest
- [ ] You've read [After the arrest](../../design/after-the-arrest.md), sections 1 to 3. It's the design for everything here
- [ ] You've read [what must never be shown](../../design/after-the-arrest.md#7-what-it-never-shows). Read it again before week 49

**This is the smallest version, on purpose.** The design has fourteen scenes and about nine weeks of work. [Its own advice](../../design/after-the-arrest.md#10-what-to-build-and-when) is to start with the parts you'd never cut: the photo, the guess, the file, a hearing, the week, and one screen for the end. The rest is in [the spare weeks](weeks-53-and-later.md), in order of value. In `DT_CaughtScenes` these are the rows marked `Smallest`.

**The screens of weeks 50 to 52 are drawn.** Six pictures, with the rules and the keys for each, are under [After the arrest](../../ui/README.md#stage-2-after-the-arrest) on the screens page. What people say on them is written too. The drawings haven't been tried in Unreal.

**About the money.** What day work pays and how often you can do it may still change, so these pages never say how much. It's `OddJobPayUSD`, `DayWorkPerWeek` and `BrokeBelowUSD` in [DT_CustodyRules](../../../Data/Custody/DT_CustodyRules.csv), and the `OddJob` row of [DT_DefenseWork](../../../Data/Custody/DT_DefenseWork.csv).

---

## Week 48: The jail set

*Idea #35.*

**Goal:** three gray rooms: a booking hall, a holding cell and an interview room. They have no outside. You never see a building, only a fade.

**Before you start:** the list above. Branch `mcp/jail-set`.

### A set, not a place

It's a **sublevel**: a second level, `L_Jail`, that's open at the same time as `L_Studio`, a hundred meters away and under the ground, where nobody can walk or see it. A Level Instance like the hallway isn't meant for people and things with rules. A sublevel is, and it keeps the jail out of your way while you work on the room. It's always loaded. So nobody waits for a loading screen, and in a two-player game one player can be in the cell while the other waters the plants.

### Part 1: Ask Claude for the plan

1. Paste:

   > Build week 48 of docs/guides/build-weeks. Plan the county jail set: a booking hall, a holding cell and an interview room, from the scenes in Data/Custody/DT_CustodyScenes.csv and section 1 of docs/design/after-the-arrest.md. Give me a new page in docs/level with a floor plan to the 10 cm grid and a table of every box: name, size and location, as docs/level/studio-layout.md does. Rooms next to each other with doors that lead nowhere, walls 20 cm thick, ceilings 2.6 m. Mark where each scene's camera or chair is. Everybody who's held there is an adult, and nothing on the plan is a real jail's layout. Tell me before you build anything.

2. Walk the plan with your finger, scene by scene: *photo, cell, table, screen, tray, out.* If a scene has no place to stand, say so now.

### Part 2: Build the gray boxes

1. **File → New Level → Empty Level → Create.** Then **File → Save Current Level As…**, `L_Jail` in `Content/FeloniousActivity/Maps/`.
2. Open `L_Studio`. **Window → Levels**, then **Levels → Add Existing…** in that window, and pick `L_Jail`. Right-click it → **Change Streaming Method → Always Loaded**.
3. Right-click `L_Jail` in that window → **Make Current**: its name turns blue. Everything you place now goes in there. **When you're done for the evening, make the Persistent Level current again,** or tomorrow's lamp ends up in jail.

   *Epic keeps this window for older and smaller projects: big worlds use World Partition instead. `L_Studio` doesn't use that, so it works here. If your version has moved it, build the jail straight in `L_Studio`, in an Outliner folder named `Jail`. Nothing else on this page changes.*
4. Build the plan's boxes with **Cube Grid** or cubes. All of it starts at **X** `10000`, **Z** `-3000`: that's 100 m away and 20 m below the street. At the height of your room it would be a gray box in the sky for anybody on Tallow Street.
5. **Thick walls.** The sun and the sky don't know this is an inside. A thin wall leaks light at the edges, and 20 cm doesn't. Close the ceiling too.
6. **Three moods, three lights:**

   | Room | Light | Color |
   | --- | --- | --- |
   | Booking hall | Two rows of tubes. Bright, flat, no shadows to hide in | A cold white with a little green |
   | Holding cell | One tube behind a grille. It never goes off, and it hums | The same, dimmer |
   | Interview room | One lamp over the table | Warm. The only warm light in the building |

   Every light **Movable**, with a **Max Draw Distance** of `2500`, so they cost nothing while you're at home.

7. **The few things that matter:** two painted feet on the floor, a wall with height lines, a camera on a post, a counter, a bench, a bunk, a table with two chairs, a screen on a trolley, a flag in a stand. Boxes are fine for all of them.
8. **Empty, not cruel.** Count what you'd be embarrassed to explain to a tester's mother. Take it out.

### Part 3: Getting there and back

1. `L_Jail` is still blue in the **Levels** window. Place a **Target Point** at each scene's spot, named `Jail_Photo`, `Jail_Bunk`, `Jail_Table`, `Jail_Screen` and `Jail_Counter`. Give each one a **Tag** with the same name: in **Details**, find **Actor → Tags**, click **+** and type it.
2. Right-click the **Persistent Level** → **Make Current**. Now place `Spot_BusStop` on Tallow Street, by the shelter, with its Tag. It's part of the street, not of the jail.
3. Ask Claude:

   > Add a server-only Send To Spot on FAPlayerController: it fades that player's screen to black over a second with Start Camera Fade and Should Fade Audio, moves the character to the actor with that tag, turns the camera the right way, sits them down if the spot is a chair, and fades in. Movement off, looking around still on, until the scene lets go. For testing: fa.Jail with a spot's name, and fa.Home.

4. `fa.Jail Jail_Bunk`. Lie there for a minute with headphones. The hum is most of this room. If you haven't got one, ask Claude to make it, like the other sounds in `SourceArt/`: *a light that has a sound*.
5. `fa.Home`. The lamp, the dripping pipe, Doreen's TV through the wall. It should feel good.

**If it doesn't work:**

| You see | Try |
| --- | --- |
| Lines of daylight along the floor | A gap or a thin wall. Overlap the boxes at the corners, and give the ceiling 20 cm too |
| You fall for a second, and then you're there | Start Camera Fade ended before the move. The move belongs in the black |
| `fa.Jail` fades out and in, and you haven't moved | The Target Point has a name and no **Tag**, or the two are spelled differently |
| The other player's screen fades as well | The fade must run on the arrested player's own PC only |
| At home it's slower than last week | `stat unit` with the jail hidden (the eye in **Levels**) and shown. A light without a draw distance is the usual reason |

**Done when:**

- [ ] From your bed to the cell and back without a loading screen
- [ ] You can tell the three rooms apart by their light, with your eyes half shut
- [ ] No daylight anywhere
- [ ] Two players: one's inside, one's at home, and neither notices the other's fade
- [ ] It passes [every feature's network check](README.md#every-features-network-check)

**Commits:** `art: the county jail as gray boxes`.

---

## Week 49: The photo and the guess

*Ideas #35, #311 and #313.*

**Goal:** the first half of a bad night. A short ride in the dark, a photo you'll see again, and three in the morning on a hard bunk, going back over your last few weeks.

**Before you start:** week 48 is merged. Branch `mcp/arrest`.

### Part 1: Ask Claude for the docket

1. Paste:

   > Build week 49 of docs/guides/build-weeks, part 1, following "In Unreal (stage 2)" under after an arrest in the plugin README. The custody component on BP_GameState, server only: one FCustody per player next to their FCase, filled from the 14 tables in Data/Custody. An arrest goes to Book with PastOf. AdvanceTo with the game clock. Every event goes to Follow, and the plants, loose buds and pre-rolls it can't see are taken by you: tell me what the player loses, in one list. Save section 63 with 60.
   >
   > Then the story. The story player has read the arrest story's three tables since week 44. Start scenes on the events in "What the game tells the story" in docs/story/caught-script.md. Play only rows whose Build is Smallest, unless a console variable, fa.ArrestFull, is 1.
   >
   > Demo.Ending.Caught, on the StageTwo preset, no longer shows the end card: it starts the arrest. VersionTwo keeps its card. For testing: fa.Arrest with raid, door or warrant fills a believable case and arrests me; fa.Custody prints the docket, the phase, the rules and the strikes. Then tell me what's left.

2. Import the tables from the repository's `Data/Custody` into `Content/FeloniousActivity/Data`. Claude's list says which row type goes with which. The three story tables, `DT_CaughtCast`, `DT_CaughtScenes` and `DT_CaughtLines`, are in since week 44: right-click each → **Reimport**, so you have the newest lines.
3. **Read the list of what you lose.** The skills in your hands stay. The secure stash stays. The jar, the bags and the plants don't.

### Part 2: The photo

1. **The camera.** In `Jail/`, right-click → **Blueprint Class → Actor**, named `BP_MugshotCamera`. **Add → Scene Capture Component 2D.** In its **Details**:
   - Untick **Capture Every Frame** and **Capture on Movement**. It takes one picture, when it's asked.
   - **Capture Source: Final Color (LDR) in RGB**, the picture as you'd see it on the screen.
   - In the **Event Graph**, add a **Custom Event** named `TakePicture`. Drag the capture component in, drag off it, and call **Capture Scene**. This is the asking.
2. **The film.** In `Jail/`: right-click → **Textures → Render Target**, named `RT_Mugshot`. Double-click it: **Size X** `512`, **Size Y** `640`. Back in the camera, set the capture's **Texture Target** to it.
3. **The print.** Right-click → **Material**, named `M_Mugshot`. In its **Details**: **Material Domain** `User Interface`. Drag `RT_Mugshot` into the graph and connect **RGB** to **Final Color**. Now any **Image** in a widget can show your face: that's the material to pick.
4. **Let the player see it coming.** On the photo spot, a small monitor by the camera shows the same picture: a plane with a second material, this one the normal kind (**Surface**, **Unlit**, into **Emissive Color**). While the player stands on the feet it's a mirror. Claude makes that work in step 6.
5. **Four faces.** `Blank`, `Tired`, `Smiling`, `Sorry`: `WBP_DoorChoices` shows them. Your character has a gray box for a head, so ask Claude for *"four simple faces on the player's own head, a decal or a flat texture each, neutral and drawn, not a real person"*. The player holds one while the clerk counts to three. A click, a light, and that's the photo.
6. **Who presses the button, and where the photo lives.** Ask Claude:

   > In week 49's photo scene, on the arrested player's own PC: while they stand on Jail_Photo, call BP_MugshotCamera's TakePicture ten times a second, so the monitor is a mirror. When the server says TakePhoto succeeded, call it once more and stop. That picture is this run's photo.
   >
   > The save holds only which face it was. Beside the save, on that player's own PC, write the picture as one small PNG with no transparency. After a load, and on the title screen, draw that file back into RT_Mugshot, so M_Mugshot shows it everywhere. If the file is missing, show the height lines with nobody in front of them and carry on. New run deletes it with the save.

   **Why a file?** On the title screen there's no jail and no you to photograph, and after a load you're usually at home. If the little file is lost, you've lost a picture and not a run.
7. **Where it turns up.** On the title screen by **Continue**, small: open `WBP_TitleMenu`, drag an **Image** next to the button, set its **Brush → Image** to `M_Mugshot`, and name it `Mugshot`. Ask Claude to hide it when there's no photo. On the court papers in week 52. It's this run's face from now on.

### Part 3: Three in the morning

1. Fade. You're on `Jail_Bunk`, on your back, looking at the light. Two lines. Then the memories.
2. **A memory is one line and one sound,** four seconds each, with the picture going almost black: a door closing gently, a car slowing down, somebody breathing in on the stairs. The lines are the `Player_Memory_…` rows. Use sounds you have.
3. Ask Claude:

   > For SmallHours: one memory for each kind of evidence in this player's file, plus one or two that aren't in it, in an order that doesn't give it away. The client gets the list of memories and never which are real. Then a list of the same memories, one guess, GuessWhy. Holding E skips the whole scene, guess included, and a skipped guess is no guess.

4. **The list** is `WBP_Guess`: the prompt, then one `WBP_Button` for each memory, in a **Scroll Box**. No timer. No right or wrong yet: you find out in the morning.

### Part 4: Test it

1. `fa.Arrest raid`. From your door to the bunk, with the coffee you made beside you. Time it: under four minutes the first time.
2. All four faces, four runs. Look at **Continue** on the title screen after each.
3. `fa.Arrest warrant` at the door, with nothing found: one line that doesn't fit a raid? Tell Claude which. The scenes know the difference (`Arrest.Raid`, `Arrest.Door`, `Arrest.Warrant`).
4. **Save on the bunk,** quit, load. You're on the bunk, and the list has the same memories in the same order.
5. **Two players:** one's arrested, the other isn't. The clock doesn't jump for either. The one at home can water, sell and open the door all night.

**If it doesn't work:**

| You see | Try |
| --- | --- |
| The photo is black, or nothing changes when the clerk clicks | Did anybody call `TakePicture`? Put a **Print String** after it. Then check the capture's **Texture Target**, and that there's a light on the player's face |
| The photo's colors are washed out or burnt | **Capture Source** isn't **Final Color (LDR) in RGB** |
| The photo is of the wall | The camera looks along its red arrow. Turn the actor, and make sure the capture isn't turned as well |
| The game's slower while you stand there | **Capture Every Frame** is on. A capture draws the room a second time |
| After loading, the photo's of an empty room | The camera took a new one. After a load the game reads the small file and never calls `TakePicture`. Tell Claude |
| The title screen shows no photo, and the court papers do | The file is only read in `L_Studio`. It has to be read in `L_Title` too |
| Every memory is something from the file | The one or two false ones are missing. Without them it isn't a guess |

**Done when:**

- [ ] The photo is yours, and it's there after a load and on the title screen
- [ ] The guess makes you think back over the last few days
- [ ] Nothing you saw would upset a careful reader of [section 7](../../design/after-the-arrest.md#7-what-it-never-shows)
- [ ] It passes [every feature's network check](README.md#every-features-network-check)

**Commits:** `feature: getting caught starts a new part of the story`, `feature: your photo stays with you`, `feature: one guess at what gave you away`.

---

## Week 50: The file and the ways out

*Ideas #35 and #38.*

**Goal:** Ms. Abara turns the folder round on the table. For the first time you see what the police saw, one line for each kind of evidence. A judge adds up your bail out loud. Then every door out, side by side, with its price.

**Before you start:** week 49 is merged. Branch `mcp/the-file`.

### Part 1: Look at the pictures first

1. Open [After the arrest](../../ui/README.md#stage-2-after-the-arrest) on your phone and look at three of the six pictures: [the file](../../ui/wireframes/s2-01-case-file.svg), [the bail sum](../../ui/wireframes/s2-03-bail.svg) and [the ways out](../../ui/wireframes/s2-04-ways-out.svg). They're what you're building this week. The numbers in pink are explained under each picture.
2. If a screen is too full for you, or you'd leave something out, say so now. Changing a picture takes Claude a few minutes. Changing a finished screen takes you an evening.

### Part 2: Ask Claude for the wiring

> Build week 50 of docs/guides/build-weeks from three pictures in docs/ui/wireframes, s2-01-case-file, s2-03-bail and s2-04-ways-out, and from "Stage 2: after the arrest" in docs/ui/README.md. WBP_CaseFile, WBP_BailSheet, WBP_WaysOut and WBP_WayOutCard, each full screen a C++ child of FAScreen with Shows Cursor on, and the keys from the table there. WBP_BailSheet and WBP_WaysOut have Can Close off: there's no way back from them. Of the ways out, only Bondsman, Supervised and WaitInside: three cards in the middle of the screen. Pay all of it and Take it today come later.
>
> The server sends each player a view of their own file. Per kind: its name, how many times, the day and hour of the last one, a word for the weight, whether it has a weak spot, whether the judge read it before signing, and whether it falls with the search. Never the raw strength or a total, and never another player's file. FileNote, YouDo and CostUSD come from DT_WeakSpots. Where Medium and Heavy begin are two new columns in DT_CustodyRules, with their check in Tools/check-data.py. Start from the first guess in docs/ui/README.md under "What the screens need from other code". The weight words, the weak spot words and a reason for each way out that's closed are new rows in DT_ScreenText.
>
> A C++ parent for my BP_CaseFile, with BPI_Usable: E on the folder, with the words of Verb_ReadNote, opens WBP_CaseFile for the player who pressed it. Opening it is Custody.File.Open. Closing it, or using up the questions, is Custody.File.Closed.
>
> Requests, all checked on the server: AskAbout, ChooseRoute, PayBond. The scenes in order: LawyerVisit, BailHearing, WaysOut, then Send To Spot with Spot_BusStop. The bail lines come from BailSheet, and each has its Bail_ line. The last line on screen is Custody.Bail.Added. BailSheet only has one sum for all the ties to the town, so keep which ones counted, and show a line for each: rent paid on time, a job, somebody who'd speak. WaysOut shows what RouteOffer says, and a closed way out stays on screen with its reason. In solo the night cuts to morning. With two players the clock never jumps.
>
> And a model, SM_CaseFolder: a plain paper folder 24 cm wide and 31 cm high with sheets in it, lying open side up, made as SM_Gift_Folder is in Tools/make-later-models.py but without the 4B on its tab. A row in the asset log.

### Part 3: Your parts

1. **The room does half the work.** The warm lamp. Two chairs. She sits across from you, with the file on the table between you.
   1. When Claude's part builds, reimport `DT_ScreenText` and `DT_CustodyRules`: right-click each → **Reimport**.
   2. Import `SM_CaseFolder`.
   3. In `Jail/`, right-click → **Blueprint Class**. Under **All Classes**, type the name of the parent Claude made for the folder, click it, then **Select**. Name it `BP_CaseFile`.
   4. Open it. **Add → Static Mesh**, and in **Details** set **Static Mesh** to `SM_CaseFolder`. **Compile**, **Save**.
   5. Drag it onto the table, turned so the player could read it.

   Look at the folder and press E: the file opens as a screen of its own, the way the note on the fridge does. **Esc** closes it, and that ends her visit. Nothing's lost, because the whole file goes home with you.
2. **Your guess, checked first.** The file opens on the line that matters most: the strongest one with a weak spot. If that's the one you guessed, you get to be pleased for a second. If it isn't, that's how you find out.
3. **Which lines to ask about.** She has time for a few: `QuestionsAtVisit` in `DT_Lawyers`. The button says how many are left. Each question is one short answer, her own. Then *"Take it home. Take all of it home."*
4. **The hearing** is the same table with the trolley screen rolled in. The judge's half a second late: her mouth moves before the voice. Give the line's sound a delay of `0.5` seconds, and skip the mouth: she's a gray box in a robe with a very good chair.
5. **The sum.** Each line of the bail lands with a small sound, and the total changes after it. The lines that go down have an arrow, a minus and a color, so you can tell without the color. They're what tells a player that rent paid on time meant something. A line that doesn't apply to you isn't there at all. When the sum is done she asks if you'd like to say anything: three answers, on the same buttons as at the door.
6. **The ways out.** Your bail and your money at the top, and under them three cards of the same size. On each: the price today, the price later, and only the rules this one adds. No recommended one, no color for good and bad. **Wait inside** is always open. The picture has two more, **Pay all of it** and **Take it today**. They belong to the full version, so there's room for them and nothing else yet.
7. **The bus stop.** Early light, the lamps still on. Your phone buzzes, eight times in a row. The doorstep, the lobby, four flights, your own door.

### Part 4: Test it

1. `fa.Arrest raid`, and play from the photo to your own door. Then, without looking: **what gave you away?** That's the first of stage 2's four tests. It should take about 12 minutes.
2. `fa.Cash 0`, arrested, and out again. There has to be a way.
3. Each of the three ways out, with `fa.Custody` after each: do the rules match the card?
4. **Wait inside.** The week goes by in a few lines and you're in week 52's court. Until that's built, stop here.
5. **The file, read by somebody else.** Hand a friend the mouse and say nothing. Can they tell you which line to work on first, and why? Then once more with the largest text size, from the sofa.
6. **An arrest with nothing in the file worth a charge** (`fa.Arrest warrant` with an empty case). They let you go, with a small scene of its own.
7. **The room at home,** in the state they left it. Find the seed.

**If it doesn't work:**

| You see | Try |
| --- | --- |
| The file has one line when you know there are four | One line is one *kind*. Four smell complaints are one line, and under its name it says how many times. If it doesn't, tell Claude |
| E on the folder does nothing | Open `BP_CaseFile` and look at the top right for **Parent class**. If it isn't the one Claude made: **File → Reparent Blueprint**, pick it, **Compile** |
| The file opens and there's no mouse cursor | Open `WBP_CaseFile`: **Graph → Class Defaults**, and tick **Shows Cursor** |
| Nearly every line says *Heavy*, or none does | The two numbers for where *Medium* and *Heavy* begin are a first guess. Tell Claude which lines feel wrong |
| A box says `Weight_Heavy`, or nothing, where a word should be | `DT_ScreenText` wasn't reimported after Claude added the rows |
| A way out is closed and doesn't say why | `RouteOffer`'s reason isn't shown. A gray button without a reason is a bug here |
| You come home and the door's locked or somebody's in the way | The visitors' schedule didn't stop during the arrest. Ask Claude to send everybody home when it starts |

**Done when:**

- [ ] A tester reads their file and says *"oh, the bin"*, and knows which line to work on first
- [ ] Broke players get out
- [ ] Every number on a card is the number that's charged
- [ ] It passes [every feature's network check](README.md#every-features-network-check)

**Commits:** `feature: read the file the police made about you`, `feature: bail, and three ways out`.

---

## Week 51: The week on bail

*Ideas #35, #315 and #550.*

**Goal:** seven days in the room you know, with a file on the table, a list of rules on the fridge, and two appointments a day. There's always more to do than fits.

**Before you start:** week 50 is merged. Branch `mcp/bail-week`. This is the heart of it. If it takes two weeks, let it.

### Part 1: Ask Claude for the week

1. Paste:

   > Build week 51 of docs/guides/build-weeks. The week on bail, server first: appointments (AppointmentsLeft, WorkSpot, DoWork, KeepDuty), the rules that apply (RuleApplies), the calendar's fixed days as scenes, and strikes. Skip the picked-at-random events for now.
   >
   > BP_CaseFile from week 50, now on my own table too, and only while I'm on bail: E opens WBP_CaseFile as in docs/ui/wireframes/s2-02-file-at-home. The button for the chosen line says Work on it, with the appointments left today under it. When it can't be pressed it's greyed and says why: a new row in DT_ScreenText for each reason that has none. A line I've worked says Done, with a tick. Leave out the county's offer, which comes in week 52. BP_RuleList on the fridge, a BP_Note with a Look, filled from the rules that apply to this player. WBP_Appointments at the front door: when I'm on bail or broke, holding E on the inside of the front door is Go out, and a tap still opens and shuts it as always. The prompt shows both lines. Go out lists what's left today, what each costs and pays, from the tables, and what my rules want this week, with its last day. Choosing one fades out, plays its scene or its one line, and moves the clock an hour at a time to what BackAt says, so nothing on the way is skipped. If a BondCall comes while I'm out, the phone rings in my pocket and I can answer it there. The cards read OddJob's pay and the shifts left from the data and never have a number of their own.
   >
   > The three rules: BondCalls rings the phone, four rings, Answer or not. CheckIn is an appointment. DeputyVisits is the thirty-second knock with no way to keep them out. A visitor after curfew is BreakRule. For testing: fa.BailDay with a number, fa.BondCall, fa.DeputyVisit, fa.Strike.

2. **How long is an appointment?** Two in-game hours, there and back, and the plants grow while you're out. The number is `AppointmentHours` in `DT_CustodyRules`. Think twice before you raise it: with three, a class you leave for just before eight ends after the ten o'clock curfew.

### Part 2: Your parts

1. **The file on the table.** Drag a second `BP_CaseFile` into your room and lay it by the scale, where bags go. It's in the way. That's right. It opens [the same screen as at the lawyer's table](../../ui/wireframes/s2-02-file-at-home.svg), with **Work on it** where **Ask** was. A line you've worked says *Done*, so one look at the page tells you how the week's going.
2. **The list on the fridge.** One sheet, four or five lines, a magnet. It's `BP_Note` with a `Look` of its own.
3. **The door's card.** Lay out `WBP_Appointments` like the price page: big rows, one button each. At the top, *"2 left today"* or *"Nothing more today"*. The rows that your rules need come first, with their last day.
4. **Weak-spot scenes** are one line and a black screen. That's enough for now. For two of them you have the place: **the smell complaint** is a walk down your own hallway past each door, and **the patrol's light** is standing on Tallow Street at night looking up at your window. For those, let the player really go, and press E where the drain is, or where the car was.
5. **The phone.** Night Heron calls at any hour in the day. Four rings, about twelve seconds. Play it during a sale: it's meant to be a bad moment. Answer: one line, and it's over.
6. **The visit.** Everything from [week 37](weeks-34-38.md), without the choice. Deputy Coombs says so himself. Whatever's in sight counts more now, because there's a strike in it.

### Part 3: Test it

1. **The whole week on supervised release,** at the demo's clock. The first time you go out, look at the clock before and after: two hours, and the plants have grown for both. Write down every evening whether you'd rather have had one more appointment. You should want one, every day.
2. **The second of the four tests:** `fa.Cash 0`, the jar empty, arrested. By the end of the week you're out, the rent's paid and there's a seedling. No selling. Day work and one bag of soil. If it can't be done, that's a number: tell Claude, with your day-by-day notes, and don't fix it in the steps.
3. **Miss things on purpose.** Let the phone ring. Then go out just before a call is due: it rings in your pocket, and picking up there counts. Skip a check-in. Leave a bag on the table for the visit. Three strikes and you're back inside until court. Each strike says what it was for.
4. **Broke and never arrested:** the door offers day work to that player as well.
5. **Work the same spot twice.** The second time it doesn't offer. Work one that costs money with an empty jar: it says why not.
6. **Reload in the middle of the week, right before a call and a visit.** They still come.
7. **Two players:** you're on bail, your friend isn't. They can water, sell and open the door. A visit is still for you.

**If it doesn't work:**

| You see | Try |
| --- | --- |
| Going out opens the door, or opening the door sends you out | A tap and a hold on the same key. Tap is `Interact`, hold is `HoldInteract`. Tell Claude which one went wrong |
| Every appointment is gone by nine in the morning | The clock doesn't move when you go out. Each one has to cost its two hours: `BackAt` says when you're home |
| The phone rings when nobody's asked you to pick up | You paid some other way. Only the bond has that rule: `RuleApplies` |
| A strike for something nobody could have seen | Only a `RuleBroken` event is a strike. `BreakRule` by itself is a chance |
| The rent man comes while you're in the cell | The rent is held while you're inside. `Follow` does it: is it being called? |

**Done when:**

- [ ] There's always one more thing you wanted to do
- [ ] You can say which rule costs you what, without opening a menu
- [ ] A broke player comes through the week with a room and a seedling
- [ ] Selling during the week feels like a risk, not like a rule against it
- [ ] It passes [every feature's network check](README.md#every-features-network-check)

**Commits:** `feature: a week on bail, with a file to take apart`, `feature: rules, and people who check`, `feature: day work for anybody who's broke`.

---

## Week 52: Court, and is stage 2 done?

*Ideas #41, #38 and #215.*

**Goal:** a phone call with an offer, the rulings, a bus that's late, and one screen that shows your odds and your sentence before you choose. Then home. After that, stage 2's own test.

**Before you start:** week 51 is merged. Branch `mcp/court`.

### Part 1: Ask Claude for the last three days

1. Paste:

   > Build week 52 of docs/guides/build-weeks, part 1. TheOffer on its day by phone, with DealOffer and what I'd get, and an answer that stays open until its last evening: from the Phone, any time. Until then it's also on the file's page, as in s2-02-file-at-home. RulingsCall: the Argued events one at a time, each with its line in the file changing while I watch, as in the strip at the bottom of that picture, with new rows in DT_ScreenText for Cut down, Out and Stands; SearchFell and CaseDropped have their own scenes. Court morning: a reminder, then Go out on the front door offers Court. Late and missed as the model says.
   >
   > WBP_Court from docs/ui/wireframes/s2-05-court and s2-06-sentence, a C++ child of FAScreen with Can Close off and the keys from docs/ui/README.md, in the interview room with the flag moved. The ladder on the left, with a tag on each rung where a button would put me. Three buttons: Take the offer, Plead guilty, Make them prove it. On each, what it gives, from DealOffer and SentenceIf, before I choose. On the third, GuiltyChance as a number and in words, and both ends of it. The words for the odds are new rows in DT_ScreenText, picked from that number. Then the sentence on the same ladder: one marker that moves a rung a second while each of FSentence's steps comes in beside it with its own line, and a dotted ring on every rung where it stopped. County is one line, a fade, and the days gone by; the room follows DT_CaughtCarryover. Fines and court costs in parts, with PayFine on the phone. For testing: fa.Court, fa.Sentence with a rung.

2. The flag, the lamp and the chairs: ask for `Jail_Table` to have two dressings, `Interview` and `Court`, and a node that swaps them in the black.

### Part 2: Your parts

1. **The rulings are the payoff.** Slow it down. The file's open on the table, the phone's at your ear, and each line you worked gets a pencil stroke through some of it, or all of it. The strip at the bottom of [the picture](../../ui/wireframes/s2-02-file-at-home.svg) shows how a line can end: cut down, out, or still standing. If the search falls, everything that hangs off it goes in one breath, and there's a silence before she speaks.
2. **The ladder** is a picture, not a table. Look at both of its moments: [before you choose](../../ui/wireframes/s2-05-court.svg), with a tag for each button, and [the sentence](../../ui/wireframes/s2-06-sentence.svg), with one marker that moves a rung a second. The player should be able to add it up.
3. **The odds.** A number *and* words, such as *About one in four*. Never only a bar. When Claude's part builds, reimport `DT_ScreenText`, because the words are in it.
4. **Three buttons, the same size.** On each: what you'd get if you press it. On *Make them prove it*, both. With no offer on the table, *Take the offer* is grey and says so.
5. **County.** For now: the bunk, one line, black, and *"Ten days later"*. The bus stop again.
6. **Home.** The plant, if somebody watered it. The rent. The regulars who stayed. It has to be possible to start again tonight, so check that there's a seed and a cup in reach.

### Part 3: Play one whole

From `New run` on the `StageTwo` preset, without a single `fa.` command, until you've been caught, been to court and sold a bag again afterwards. It's three or four evenings. Keep a page of notes, and mark each moment you'd have skipped.

### Part 4: Stage 2's test

These are [the four from the design](../../design/after-the-arrest.md#10-what-to-build-and-when), and [the roadmap's](../../roadmap.md) *"getting caught feels fair and opens new play"*:

- [ ] **Twelve minutes** from the cuffs to the street, and you can say what gave you away
- [ ] **From nothing:** broke, arrested, and by the end of the week out, paid up and growing, without a sale
- [ ] **Two testers, the same raid,** one who's on good terms with Doreen and has curtains, one who isn't and hasn't. They end on different rungs, and both can say why
- [ ] **Ask them all: would you rather have reloaded?** If more than three in ten say yes, the week isn't good enough yet. Go back to it before anything else

**If it doesn't work:**

| You see | Try |
| --- | --- |
| The ladder ends on a rung it never named | A step without a line. Every row of `DT_SentenceFactors` has a `YouRead` |
| The offer's gone before you saw it | It ends the evening before the rulings. The call, the phone's badge and the file should all say until when |
| "Make them prove it" shows a different chance after you press it | It's worked out twice. The server sends one number, and rolls on that one |
| After county, the room's empty | It's meant to be, mostly. But the skills, the secure stash and the gear you own by then follow the carryover table. Compare line by line |
| Testers would rather reload | Ask what they'd have reloaded *to*. If it's "before the raid", the case was unfair. If it's "before the week", the week is dull. Those are different weeks of work |

**Done when:**

- [ ] The four boxes above
- [ ] Every choice shows its result before it's made
- [ ] A run goes on after court, and people want it to
- [ ] It passes [every feature's network check](README.md#every-features-network-check)
- [ ] `docs/status.md` is up to date and everything's merged

**Commits:** `feature: the offer, the rulings and a day in court`, `feature: a sentence you can add up yourself`. Then tick **Weeks 48 to 52** on the [roadmap](../../roadmap.md).

**That's stage 2.** Take a week off before you read stage 3. If you have weeks left over instead, the next page has the scenes that didn't fit.

---

[← Weeks 44 to 47](weeks-44-47.md) · [Build weeks](README.md) · [Spare weeks: the rest of the arrest →](weeks-53-and-later.md)
