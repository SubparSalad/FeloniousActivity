# The first ten minutes

How version one of the one-room demo teaches itself: what the player sees when the game starts, how each control and system gets introduced, what happens to a player who ignores everything, and how a second player is brought in. The room does the teaching. The only on-screen help is the look-at prompt, which shows which key does what, and one line on the end-of-day summary.

Nothing here is a feature of its own. Each piece goes in with the build-order feature it belongs to ([what this adds to the build order](#what-this-adds-to-the-build-order)). Version one has no tutorial texts: Plumber's lessons by text (#217) and the short goal list (#220) arrive in version 3 and sit on top of this design, which stays the fallback underneath them.

**Who owns what.** This page covers *how* things are taught. *When* things happen (grow speed, when the regulars first text, anything added to fill the opening days) belongs to the pacing work in [The quiet opening days](proposals/opening-days.md). Every beat below starts from a game event, not a clock time, so it survives that tuning. The room's measurements come from the [studio layout](level/studio-layout.md), the screens from the [screens spec](ui/README.md), and the networking from the [multiplayer plan](multiplayer.md); where those differ from this page, they win.

## The short version

- **The room is the tutorial.** At 0:00 the player wakes facing a closet with light spilling out of it. Everything they'll use in the next hour is already in view, and anything they can't use yet says why when they look at it.
- **One new action at a time.** Open, pick up, use what you hold, pour, adjust the lamp, sleep. Each comes up once, somewhere safe, before it matters. The sprout pops up about two minutes after planting, which is the first payoff.
- **Safe defaults.** The lamp is already on, at a height that grows a sellable plant even if nobody touches it. The phone's price starts fair. Skipping a step gives a worse result, never a dead end.
- **The soil starts half wet:** the director lowered its starting water from 0.8 to 0.4 on 21 December 2026, so a first watering helps instead of drowning the seed. A first-timer who pours at planting and then waters whenever the leaves droop grew 0.2 g before and grows 12.0 g now. The measurements are [below](#measured-what-first-timer-habits-do-to-the-first-harvest).
- **The game speaks plainly once a day.** The end-of-day summary gets a second line about the plant ("The soil's gone pale and the leaves are hanging. Somebody's thirsty."). That's the safety net for a run that's going wrong. These lines are in `Data/Story/DT_Barks.csv`.
- **Check it early.** Hand the game to one person who's never seen it at Checkpoint A and again at Checkpoint B, rather than waiting for week 24.

## What "the first ten minutes" is

Version one's day is 15 real minutes long (`RealMinutesPerGameDay` in `DT_GameRules`), so one in-game hour is 37.5 real seconds. The player wakes at 7 a.m. (`WakeUpHour`), so the first ten minutes is all of day 1: morning, planting, the afternoon, sunset at 8 p.m. (8:07), bedtime at 10 p.m. (`NightStartHour`, at 9:22) and the first sleep.

| Real time | 0:00 | 1:00 | 2:00 | 3:00 | 4:00 | 5:00 | 6:00 | 6:52 | 8:07 | 9:22 | 10:00 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Game clock, day 1 | 7:00 a.m. | 8:36 | 10:12 | 11:48 | 1:24 p.m. | 3:00 | 4:36 | 6:00 | 8:00 | 10:00 | 11:00 |

The [week playthrough](../Plugins/FeloniousSim/README.md#the-week-playthrough-in-short) measured about one minute of chores in days 1 to 4, so the plant's chores fill only the start of this window. The pacing work recommended two things for the rest, and the director chose both on 21 December 2026: a small jar of product in the closet, so a whole sale can happen on the evening of day 1, and sleep as the way to skip a quiet stretch. Both paths are covered here: [without the jar](#beat-by-beat-without-a-starter-stash) and [with it](#if-the-starter-stash-goes-in), and the sleep hint is in [the nudges](#nudges-for-a-player-who-stalls).

The fun check tells testers only that rent is due and then watches without helping. The [similar-games research](research/similar-games.md) found a thin tutorial among the top complaints of a crime game with 33% positive reviews. So these ten minutes have to carry a stranger from a bare room to a planted, lit, watered seed and a first night's sleep with no help at all. If they don't, the fun check measures confusion instead of fun.

## Rules for teaching

1. **The room is the tutorial.** Things you can use are lit, placed in view and look like what they do. The light from the closet is the first thing the eye goes to.
2. **The prompt teaches keys, never goals.** The look-at prompt (`WBP_InteractPrompt` in the [screens spec](ui/README.md)) shows a key and a verb ("E  Open"), and only for something within reach that can be used right now. Something that can't be used yet shows a greyed reason ("Nothing to weigh yet"), so the player learns where the next step happens before it arrives. A second line explains a less obvious input until the player has done it once ("Wheel  Raise or lower"). The screens spec's **Interaction hints** setting (Always, First time only, Off) and **Hold to use: Toggle** apply to all of this.
3. **One new action at a time,** each tried somewhere safe before it matters.
4. **Every result shows twice:** once for the eyes and once for the ears. It also shows in the world, not only on your screen, so a second player can learn by watching. Doing both covers players who miss one cue, and it's most of the accessibility work too (#219 builds on it).
5. **Mistakes are slow and readable, and the first one is free.** A plant droops long before it dies, and it recovers after the fix. A single heavy pour drains out of the pot.
6. **Defaults are safe.** A skipped step costs grams or dollars, never the run on day 1.
7. **The game speaks plainly in one place:** the end-of-day summary. It names what went wrong in plain words, never as a number or a meter.
8. **Every beat starts from an event,** such as `Room.Closet.Opened` or `Grow.Seed.Planted`, never from the clock.

## The first frame

The player wakes on the mattress (the host's start point, tagged `Host`), sitting up and facing the closet. In view:

- **The closet door, ajar,** with the starter lamp's light spilling through the gap and a low hum. The empty pot is just visible inside. The lamp is already on, and it's the brightest thing in the room.
- **The table,** with the phone face up, the watering can, the trim tray and scissors, the pocket scale and the box of baggies. The player sees on day 1 where the whole loop will happen.
- **The wall clock,** readable from the mattress and from the closet.
- **The fridge,** with Pruitt's welcome note taped to it (`Pruitt_Welcome_01`). The note says rent is `{Rent}` cash every `{RentDay}`. The fridge is a gray box that doesn't open until version 5, but it's in the first view, so the note is too.
- **The window,** with morning light, which turns orange around 6 p.m. and dark at 8 p.m., so most knocks come after dark. This is the day's progress bar, without a bar.
- **The lamp's cord,** running from an outlet on the window wall along the floor and under the closet door, which leads the eye to the closet.
- **Out of frame, one turn away:** the front door, and the cash jar on the shelf by its latch side with the starting $60 (`StartingCashUSD`) in the bottom. Against the rent on the note, the jar shows how far there is to go.

The positions are in [the studio layout](level/studio-layout.md). The spawn faces the closet, with the door ajar about 70 degrees so the pot and the starter-kit box are in plain view, and the table and phone about 33 degrees to the left. The clock hangs on the closet's front wall, face-on from the mattress and in reach of a glance from the plant. The watering can starts at the table's closet end, about 2 m from the pot.

No text appears until the player looks at something they can use.

## Beat by beat, without a starter stash

Times are for a typical first-timer. A player who stalls on a step gets a nudge from the world, never a message; the [stall rules](#nudges-for-a-player-who-stalls) are below.

| # | When (real, game) | What happens | What it teaches | How the world teaches it | Prompt | Event |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | 0:00, 7:00 a.m. | Wake on the mattress facing the closet | Looking and moving | Light and hum from the closet; nothing else asks for attention | none | |
| 2 | 0:10 to 0:40 | Look around: the note on the fridge, the phone, the table, the jar | Rent is the goal; where the tools are | The note gives the rent and its day. Picking up the phone shows the time and the day, and no messages yet. The scale and tray say they're for later | "E  Read", "E  Pick up", greyed "Nothing to weigh yet" | |
| 3 | about 0:45 | Open the closet | Open | The door swings fully open and the light floods out; the hum gets louder | "E  Open" | `Room.Closet.Opened` |
| 4 | about 1:05 | Fill the pot | Pick up, then use what you hold | Soil bag and seed packet sit on the closet shelf beside the pot. The soil pours with a sound and the pot fills | "E  Pick up potting mix", "LMB  Fill pot" | |
| 5 | about 1:20, 9:10 a.m. | Plant a seed | The same verb again, reinforced | The seed packet only works on a filled pot. The soil gets a dimple and a soft pat sound. The packet goes back on the shelf with seeds left in it, ready for the next grow | "LMB  Plant a seed", greyed "Needs soil first" before the soil | `Grow.Seed.Planted` |
| 6 | about 1:45 to 2:30 | Water it | Holding to pour, and "enough" | The fresh soil looks pale and dry. Pouring darkens it. When the pot is full, water drips out of the bottom and puddles on the closet floor, with a drip sound: stop | "E  Pick up watering can", then "Hold LMB  Pour" | |
| 7 | about 2:30 to 3:00 | Look at the lamp | The lamp has a height | The light makes a pool on the soil. At the starter height it's wide and soft. Lowering it tightens the pool and brightens it. Too close, and the pool turns harsh white on the leaves | "Wheel  Raise or lower" (first time only) | |
| 8 | about 3:10, 12:10 p.m. | **The sprout** | It's alive, and it changes on its own | Two leaves push up through the soil with a small crack, 112 real seconds (3 game hours) after planting. The player is usually still at the closet to see it | none | `Grow.Plant.StageChanged` |
| 9 | 3:10 to 9:22 | The afternoon | Time passes, and the plant follows; sleep skips a wait | The clock moves, the window turns orange and then dark at 8 p.m. (8:07), the seedling grows from about 2 to 5 cm. Pouring again while the soil is still dark makes it drip almost at once, which says it's full. Once nothing is left to do, Ash yawns and a beam of light falls across the mattress: sleeping now moves on to tomorrow, and beats 10 to 12 come early | "Hold E  Sleep until morning" | |
| 10 | 9:22, 10 p.m. | Night | Sleep is how you move on | The window has been dark for two hours. Now the closet light falls across the mattress, which becomes the second-brightest thing in the room | "Hold E  Sleep" | |
| 11 | about 9:30 | Sleep, then the summary | The day has a result | The summary shows money in and out, bags, product and days to rent, then one money line and, when the plant needs something, one plant line. Day one: "Day one. You own a plant, a lamp and a small amount of hope." The game saves | | |
| 12 | about 9:45, day 2, 7 a.m. | The morning reveal | Sleeping grows the plant, and the lamp needs checking | The player wakes facing the closet again. The plant has roughly doubled overnight, from about 6 cm to 14 cm, and is visibly closer to the lamp | | |

Without the jar, a regular's first text still arrives between 10 a.m. and noon on day 1 (`OrderTextFirstHour` and `FirstTextBeforeHour`, 1:52 to 3:07 real), before there's anything to sell. The phone handles that as described [below](#if-the-starter-stash-goes-in).

Twelve beats, six new actions (open, pick up, use what you hold, pour, the lamp chain, sleep), two readings (the note, the phone) and one payoff (the sprout). Beat 12 repeats every morning: waking facing the plant and the lamp is how a player learns to re-check the lamp's height each day, which turns out to be worth 4 to 5 g at harvest ([measured](#measured-what-first-timer-habits-do-to-the-first-harvest)).

**Why the pot is already in the closet spot.** Placing it would teach carrying, but the watering can teaches that one beat later, and a pot in the wrong place is a mistake with no lesson in it. The single plant slot (#261) is the spot under the lamp, so the pot starts there.

**Why the lamp is already on.** In the measured runs, a lamp switched on 24 game hours late cut the harvest from 17.2 g to 5.7 g, and one never switched on killed the plant on day 2. In version one, switching it off has no benefit: there's no power bill until version 2 (#234), no light leak and no timer. So "turn on the lamp" is a step with only a downside, and the lit closet works better as the first frame's signpost. The switch becomes a lesson when the electric bill arrives in version 2.

## If the starter stash goes in

Version one has a stash jar of 8 g of product in the closet, from the `FrontedProductGrams` column of the `VersionOne` rules (`FrontedDebtUSD` stays 0, so nobody is owed for it), as [the pacing work](proposals/opening-days.md) recommended. Its label already says Plumber's Choice. In their runs Lenny's first text lands on day 1 and he knocks that evening, with a median first sale at 7.5 real minutes. Playing it in the [browser prototype](../Tools/prototype/README.md) showed that the text could still wait until almost 6 p.m., nearly seven real minutes with a silent phone. So a regular's very first text now comes before noon (`FirstTextBeforeHour` in the `VersionOne` rules): over 100 runs it buzzes 1.9 to 3.0 real minutes in, typically 2.5, and he still knocks that evening. So the scale and the door get taught on the evening of day 1, inside the first ten minutes. The director chose it on 21 December 2026. These beats slot into the afternoon and evening (beat 9). They also describe the first sale on any later day, because the same events start them whichever day it is.

| # | When (real, game) | What happens | What it teaches | How the world teaches it | Prompt | Event |
| --- | --- | --- | --- | --- | --- | --- |
| S1 | with beat 3 | The jar is in the closet, labelled Plumber's Choice | There's something to sell already | It sits on the starter-kit box, under the shelf with the seed packet, so it's found with the kit | "E  Pick up stash jar" | |
| S2 | late morning, 1:52 to 3:07; about 2:30 typically | **The phone buzzes** | Texts come to the phone on the table | The phone rattles on the table and its screen lights up. If nobody picks it up, it buzzes again once each game hour, up to three times | "E  Pick up phone" | `Order.Requested` |
| S3 | straight after | Read the order: Lenny's or Kai's first text, then Accept or Decline | Orders have an amount and a time | The phone opens straight to the newest unread text, with the amount ("one bag") and a time that evening. Accept shows that time again | Phone buttons | `Order.Accepted` |
| S4 | about 3:30 to 6:00 | Weigh and bag at the table | Bag sizes, the scale, sealing | With the stash jar carried to the table, the scale stops being greyed. Pick the bag size: the panel beside the scale shows the target weight for that size, and the scale's own display shows what's on the pan. Add and take pinches; the scale beeps when the number stops moving, on target or not. Hold to seal | "LMB  Add", "RMB  Take back", "1 to 3  Bag size", "Hold F  Seal" (from the HUD spec) | |
| S5 | the order's time, from 6 p.m. (6:52); about 7:30 typically | **The knock** | A knock is a customer | Each regular has their own knock (Lenny's knock-knock, knock). The door rattles in its frame. If nobody answers, they knock again every 15 to 30 game minutes, each in their own time (`KnockAgainMinutes` in `DT_HallPeople`), until they give up | "E  Open" | `Visitor.Arrived.Lenny` |
| S6 | straight after | The door opens to the chain | Sales happen through the gap | The door stops at the chain with a clank. The regular's first-visit lines play as captions (`Lenny_FirstDoor`). Holding the bag, looking at the gap and clicking hands it over | "LMB  Hand over" | |
| S7 | at the door | Price, and one haggle | Your price, holding or meeting in the middle | The phone's price starts at `StartingPricePerGramUSD` ($10 a gram). That's above Lenny's usual $9, so Lenny's first visit teaches the haggle, with two buttons: hold your price, or meet in the middle. Kai and Nadia pay $10 without a fuss | Choice buttons | `Sale.Completed` |
| S8 | straight after | The jar fills | Money lives in the jar | Cash comes through the gap, and the jar beside the door gets visibly fuller, with the counting sound. There's nothing to carry: the sale and the money are one step, so a crash can't lose either | none | |

**Naming waits for the player's own harvest.** The naming prompt ("Name your product...") is one of the best moments in the loop. Because the jar comes already named Plumber's Choice, the first product the player names is the one they grew.

**Without the jar**, the regulars still text from their `FirstDay`, before there's anything to sell (the week playthrough counted 9 texts turned down before the first harvest). Holding those texts back until there's product would cost money, the pacing work found, because a regular's wish to buy builds from their first day. So the phone teaches it instead: while there's nothing to sell, **Accept** is greyed with the reason "Not enough to sell yet", and only Decline works. The regular answers with their `Declined` line ("That's all right. I'll survive. Probably. LOL - Lenny") and texts again tomorrow. The player learns the phone and the regulars before the harvest, and S4 to S8 happen once the first bag is sealed.

## How each control is introduced

| Control | First seen | First used | Taught by | Feedback | The first mistake, and what it shows |
| --- | --- | --- | --- | --- | --- |
| Look and move | 0:00 | 0:00 | A small room with one bright spot | | none possible: the room is small and you can't get lost |
| Open (E) | 0:00, the closet ajar | about 0:45 | The gap and the light | The door swings, the light floods out | |
| Pick up and put down (E) | 0:00, the table | about 1:00 | The prompt on anything carryable | It's in your hand; your partner sees it move | Picking up the wrong thing costs nothing: put it down again |
| Use what you hold (LMB) | the closet shelf | about 1:05, soil | The prompt changes with what you hold and what you face | Soil pours, the pot fills | Seed before soil: greyed "Needs soil first" |
| Pour (hold LMB) | 0:00, the can on the table | about 2:00 | Pale soil, and the hold ring on the prompt | The soil darkens; at full, it drips and puddles | Pouring into wet soil: it drips almost at once |
| Lamp height (wheel on the chain) | 0:00, light from the closet | about 2:30, or never | The light pool on the soil | The pool tightens and brightens, or goes harsh white | Too close: harsh pool, then crispy tips within a game day. Too far: long, thin stems |
| The clock | 0:00 | always | The wall clock and the window | The light changes through the day | |
| Sleep (hold E on the mattress) | 0:00: you wake on it | about 9:30 | Darkness, and the closet light on the mattress | The summary, then the morning reveal | Never sleeping: you pass out at 2 a.m. ([below](#the-player-who-ignores-everything)) |
| Phone (E on the table) | 0:00, face up | 0:20 to look; the first text to use | Its rattle and lit screen | Opens to the newest unread text | Ignoring it: it buzzes again, up to three times, then the order expires. Not enough to sell yet: Accept is greyed and says so |
| Harvest and trim (LMB) | 0:00, tray and scissors on the table | day 4 or 5 | The ripe look, and the night's plant line: "The plant looks finished. Tomorrow it's inventory." | The snip sound; the buds land in the tray | Cutting early: allowed, with less weight. The prompt says "Harvest (early)" while it's still flowering |
| Scale and bags (LMB, RMB, 1 to 3, hold F) | 0:00, on the table, greyed | the first bag | The panel beside it, which shows the target once you pick a bag size | Taps, a beep when the number settles, the seal sound | A light bag: the regular grumbles at the door, Nadia by text |
| Naming | | the first sealed bag of your own harvest | The naming prompt (`Narrator_NamePrompt_01`) | The name is on the bag's label | A real brand: "That name belongs to somebody else." |
| Door and chain (E) | 0:00, one turn away | the first knock | Each regular's own knock, and the door rattling | The chain stops the door with a clank | Not answering: they knock again every 15 to 30 game minutes for 75 real seconds, then text to say they came ([new lines](#lines-this-page-added)) |
| Price and haggle | the phone's price page | the first visit | The regular's counter-offer and two buttons | They pay, or they leave | A silly price: they leave, and the summary says no sales |
| Cash jar (hold E to count) | 0:00, $60 inside | the first sale | The jar next to the door fills by itself when they pay | The jar fills in steps, with the counting sound | none possible: a sale's cash goes straight in |
| Rent | 0:00, the note on the fridge | day 7 | The note, MGMT's text the day before, the summary's days to rent | "RECEIVED." | Short on rent: the eviction screen |

## Measured: what first-timer habits do to the first harvest

These numbers come from the real plant model (`Plugins/FeloniousSim`, the `VersionOne` rules, Short Notice under the starter lamp), run hour by hour from planting to ripe with a scratch program that called the model directly. No table values were changed. "Waters when pale" means pouring until it drips whenever the pot is below 0.45 full, which is roughly when the soil would look pale. Every pour fills the pot, because a pour past full drains out.

**Watering habits, with the lamp kept 40 cm above the plant:**

| Habit | `StartWater` 0.8 (before) | 0.4 (now) |
| --- | --- | --- |
| Waters only when the soil is dry | 17.2 g | 17.1 g |
| Waters when the soil looks pale | 16.8 g | 16.8 g |
| One pour at planting, then only when dry | 15.6 g | 17.0 g |
| Pours whenever the leaves droop | **0.5 g** | 16.9 g |
| A full pour every morning | 4.7 g | 6.7 g |
| A full pour morning and evening | 1.9 g | 2.5 g |
| Never waters | 4.6 g, alive | dies around the morning of day 4 |

**A typical first-timer** pours right after planting, then waters whenever the leaves droop, and never touches the lamp at its starting height of 80 cm. That player grew **0.2 g at the old `StartWater` of 0.8, and grows 12.0 g at 0.4**, the value since 21 December 2026. The old soil started nearly soaked, so the first pour flooded it. The soaked roots made the leaves droop, the droop looked like thirst, and the player poured again.

**The lamp, never moved from where it starts,** with the soil watered when dry:

| Starting height above the soil | 50 cm | 60 cm | 70 cm | 80 cm | 90 cm | 100 cm | 120 cm | 150 cm |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Harvest | dies | dies | 11.6 g | **12.1 g** | 9.0 g | 4.6 g | 0.3 g | 0 g |

Two other lamp runs matter. Lowering the lamp close on day 1 and never raising it kills the plant, because it grows into the lamp. Re-hanging it about 35 cm over the top once each morning gets 16.5 g, almost as good as perfect.

What follows from this:

1. **`StartWater` 0.4 in the `VersionOne` row of `DT_PlantRules`, which the director chose on 21 December 2026.** Fresh soil from the bag starts damp, not soaked, so the first watering is the right thing to do and its feedback (dark soil, then the drip) teaches "enough". Careful players lose nothing. The natural first-timer goes from a lost run to a harvest that can pay rent. In the week playthrough's model (the pacing work ran it), 0.4 on its own takes the careless player from 0 to 66 of 100 first rents paid and leaves the careful player unchanged. With the 8 g jar as well, the careless player ends the first week with $69, so the two together make the first rent easier than "tight but payable". A never-waterer's plant now dies around the morning of day 4, which the existing line `Narrator_Summary_PlantDied_01` was written for ("You had one job, and it was mostly watering."). At 0.8 it survived at 4.6 g, too little to pay rent. With the change in, the week playthrough's tests all pass, and the [balance sweep](balance/week-one.md) was run again: with the jar, the careless player pays the first rent in 100 of 100 weeks with $69 left, and the careful player has $171 left.
2. **The lamp starts on, 80 cm above the soil.** That's the best height for a player who never touches it, and it leaves room for a careful player to gain 4 to 5 g. When the lamp is built (feature 7), this number goes in a data table, not in the Blueprint.
3. **The light pool follows the lamp's real numbers.** The cone is sized so its bright circle just covers the plant at the lamp's `BestDistanceCm` (40 cm for the starter lamp) and turns harsh white below `BurnDistanceCm` (25 cm). That way what the player sees is what the plant model uses.
4. **Watering by the clock is the mistake the room has to catch.** A pour every morning costs most of the harvest whatever the starting water. The soggy look has to read differently from the thirsty one: soaked is dark, shiny soil, a heavy pot and a damp ring under it; thirsty is pale, cracked soil and a light pot. The leaves droop either way, so the soil is what tells them apart. Pouring into a pot that's already wet drips straight away. If that isn't enough, the summary's plant line says it in words.

## The player who ignores everything

| What they do | What the world does | What the summary says | Where it ends |
| --- | --- | --- | --- |
| Never opens the closet | The light and hum never stop. After 60 awake seconds the door creaks a few centimetres wider. Each morning they wake facing it | "Day one. You own a lamp, a pot and a packet of seeds that are still seeds." | Evicted on rent day, about an hour in, or a few minutes in if they sleep straight through the days |
| Plants, then never waters | The soil goes pale and cracks, and the leaves hang | "The soil's gone pale and the leaves are hanging. Somebody's thirsty." | The plant dies around the morning of day 4: "You had one job, and it was mostly watering." |
| Waters every morning, by the clock | Dark, shiny soil, a damp ring under the pot, and drooping leaves | "The pot stayed soaked all day and the leaves are hanging. That's drowning, not thirst." | About 5 to 7 g: a short first rent unless they change habits |
| Never touches the lamp | Nothing goes wrong: the default height grows about 12 g | | A small harvest that can sometimes pay rent |
| Lowers the lamp onto the plant | A harsh white pool, then crispy tips within a game day | "The top leaves are going crispy. The lamp's too close." | Dies if never raised |
| Hangs the lamp far too high | Long, thin stems reaching up | "Long, thin stems, reaching for a lamp that's too far away." | A tiny harvest |
| Never sleeps | The window goes dark at 8 p.m. Half an hour of game time after 10 p.m., Ash yawns. At 2 a.m. they pass out where they stand | "You fell asleep on the floor. The mattress was right there." | The day ends as if they'd slept |
| Ignores the phone | It buzzes again once each game hour, up to three times, then the order expires at its visit time | No sales: "No sales. The plant grew. The rent didn't care." | |
| Doesn't answer the door | A knock again every 15 to 30 game minutes while they wait (120 game minutes, 75 real seconds), then they leave and text | Lenny: "I knocked. Then I did the knock. Nothing. I'll try another day - Lenny" | They want it again tomorrow |
| Ignores the haggle | The default price is fair, so most sales go through without one | | |

The summary's plant line only ever names one thing, the most urgent. Its order: the plant died, nothing planted, ready to harvest, burned, drowning, thirsty, stretching. With none of those it's left out. The night before rent day the money line looks in the jar: it worries when there's less than the rent, and says it's covered when there isn't. The rest of the money line stays as it is (first day, good day, no sales, shorted, rent paid), with one exception: the first-day and no-sales lines talk about a living plant, so when the plant line says the plant died or nothing is planted, those two stay off.

### Nudges for a player who stalls

A step counts as stalled when the player has been awake for its stall time without finishing it. The world then plays one nudge at the object that comes next. A nudge is a sound and a small movement, never text. Each nudge plays once per day unless its row says otherwise, and the timers start again after every sleep.

| Step | Done on | Stall after | Nudge |
| --- | --- | --- | --- |
| Open the closet | `Room.Closet.Opened` | 60 real s | The closet door creaks open a few centimetres and the lamp's hum swells for a moment |
| Fill the pot | the pot holds soil | 45 s after the closet opens | The soil bag slumps on the shelf with a soft thump |
| Plant a seed | `Grow.Seed.Planted` | 45 s after the soil | The seed packet slides on the shelf and rattles |
| First watering | the first pour | 90 s after planting | A single drip from the watering can's spout, plink |
| Skip a quiet stretch | sleep starts | 45 real s before 10 p.m. with nothing pending | Ash yawns, and a beam of sunlight falls across the mattress (after sunset, the closet's light). Once per quiet stretch |
| Go to bed | sleep starts | 30 game min after 10 p.m. | Ash yawns, and the closet light finds the mattress |
| Read a text | the phone opens | 1 game hour | The phone buzzes again (up to 3) |
| Answer the door | the door opens | 15 to 30 game min (`KnockAgainMinutes`) | The regular knocks again, until `DoorWaitMinutes` runs out |

**Sleeping through a quiet stretch.** The pacing work measured that a player who sleeps whenever nothing is pending has 4.8 quiet real minutes in days 1 to 4 instead of 33.6, and reaches the first sale of their own harvest at 15 real minutes instead of 44. The game teaches it in three ways, none of them text:

- **The prompt says what sleep does.** Before 10 p.m. the mattress reads "Hold E  Sleep until morning", and from then on "Hold E  Sleep". The verb is the lesson.
- **The nudge** in the table above plays when nothing is pending: no unread text, no order waiting at the door, no step from this table still open, and the plant not thirsty. A drowning plant doesn't count: all it needs is time, and sleeping gives it that. While there's enough to sell for one order, it also waits until 6 p.m. (`VisitFirstHour`), because texts can come until the first knocks. The measured player who sleeps when idle keeps to the same rule. Without it, the [browser prototype](../Tools/prototype/README.md) sent every player to bed on day 1 before Lenny's first text.
- **The morning reveal** (beat 12) pays it off: the plant has visibly grown overnight.

If an order is accepted and still to come, the prompt gains a second line, "Lenny's coming at 9 p.m.", and sleeping still works. The player decides, and misses the knock if they sleep through it.

Every number in this table is in a data table, [`Data/Core/DT_Onboarding.csv`](../Data/Core/DT_Onboarding.csv), one row per step: what finishes the step (`CompletesOn`), what starts its timer (`StartsAfter`), how long it waits (`StallFor`, in real seconds or game minutes as `Clock` says), how often it plays (`Plays`), and where, with which sound and which motion (`NudgeTarget`, `NudgeSound`, `NudgeMotion`). The last two rows keep no time of their own: the phone's and the door's numbers stay in their own tables. The nudges are wired in [week 22](guides/build-weeks/weeks-19-22.md#part-4-nudges-for-a-player-who-stalls). The pass-out hour (2 a.m.) belongs in `DT_GameRules` as `PassOutHour`, next to `NightStartHour`.

## A second player

This section follows the [multiplayer plan](multiplayer.md), which owns the networking and has the join flow, the late-join catch-up, per-player hints and the start points in detail. Where the two differ, the plan wins.

**In version one,** the only second player is the editor's two-player test (Play As Listen Server). Player 2 spawns at a second start point inside the front door, tagged `Guest`. The game mode picks the start by tag, because the default puts each player at a random free start. Player 2's first frame looks down the room at player 1 and the lit closet.

**Shared teaching is the world's.** The open closet, the planted pot, the stall timers, the nudges and story scenes all live on the server and happen once for the whole room. A step either player finishes is finished for both. Nobody gets a scene replayed.

**Prompts are each player's own.** The look-at prompt, the first-use second line and the "seen once" flags are kept on that player's machine with their settings, never in the run's save. So player 2 still gets "Wheel  Raise or lower" the first time they touch the chain, even if player 1 has adjusted it ten times.

**Teaching by watching.** Every feedback in this page happens in the world, where the other player can see it: the stream from the can and the soil darkening, the light pool, the scale's own display (a Text Render on `BP_Scale`, as the screens spec has it, so both players read the same number), the customer at the chain and the door lines as captions for anyone in earshot, and the jar's level. A player standing next to their partner learns the loop by watching it.

**One phone.** Version one has a single phone on the table. Whoever picks it up reads it. For everyone else its prompt is greyed "In use", and its lit screen is visible on the world model.

**Sleep waits for everyone.** The day ends when every player is in bed, or when each has passed out, and both see the same summary.

**Joining in the middle of a session** comes with co-op: in the browser game first ([friends in the demo](multiplayer.md#friends-in-the-demo-the-browser-game)), in Unreal in stage 3. Its first minute is decided here so nothing built now gets in the way:

- The joiner comes in through the front door with **keys in the lock**, never a knock, because in this game a knock always means a customer. If the chain is on, the server takes it off for them.
- A crewmate arriving never counts as a visitor for heat. If the door is busy (a customer at the chain, or the police knock with its thirty seconds to hide), the joiner waits in the hallway until it clears. A joiner who arrives during a sleep arrives awake, and the sleep waits until they're in bed too.
- The joiner catches up from what the world shows: the plant, the jar, the clock, and the last summary, which they're shown on arrival as a "while you were out" card. Text history will help once the phone keeps one. Today the selling code sends each text as a one-off event, so a late joiner or anyone after a reload sees an empty phone. The multiplayer plan asks for a phone log kept on the server and saved, which both selling and story write to ([issue 23](https://github.com/SubparSalad/FeloniousActivity/issues/23)). Until that exists, nothing in onboarding relies on reading old texts.

## What this adds to the build order

Small additions to features that are already in [the build order](one-room-demo.md). None of them needs a new week.

| Feature | What onboarding adds | Add to its **Done when** |
| --- | --- | --- |
| 1. The studio and its closet | Host start beside the mattress facing the closet; Guest start inside the door; the closet door starts ajar; the welcome note on the fridge in the first view; the jar visible from the door; the sink on the counter, for filling the can later (it never runs dry in version one so far; the leak under it stays a version 2 beat) | The first frame shows the closet's light, the table and the clock |
| 2. Pick up and use | The prompt with key and verb, the greyed reason and the first-use second line, each player's own. E picks up and puts down, LMB uses what you hold | Looking at the scale with nothing to weigh shows "Nothing to weigh yet". The second line shows until that player has done the action once |
| 3. Time passes | Waking facing the closet every morning; `PassOutHour`. Both are built with sleeping, in [weeks 20 and 21](guides/build-weeks/weeks-19-22.md#weeks-20-and-21-end-the-day-summary-sleep-and-save) | Staying up past 2 a.m. ends the day with the passed-out line |
| 4. One plant | Soil and seed as two uses; the sprout's crack and leaves; the leftover seeds on the shelf | The sprout appears about two real minutes after planting, with a sound |
| 5. Plant health | Soil color follows the pot's water. Soaked and thirsty look different in the soil, while the leaves droop for both | Standing at the closet door, a tester can tell a soaked pot from a dry one without picking it up |
| 6. Watering by hand | The drip and puddle at full; the pot starts half wet (`StartWater` 0.4), so the first pour is the right one | Pouring into a full pot drips straight away |
| 7. The lamp | Starts on at 80 cm above the soil, on a chain that travels 25 to 140 cm; the light pool sized from `BestDistanceCm` and `BurnDistanceCm` | The pool covers the plant at the best distance and turns harsh below the burn distance |
| 8. Harvest and trim | "Harvest (early)" while flowering; the "ready" plant line | |
| 9. The scale and the bags | The target for the picked bag size shown beside the reading; the beep when the reading has settled | Player 2 can read the weight off the scale model (already in the screens spec) |
| 10. Name your product | The prompt on the first sealed bag of the player's own harvest only | |
| 11. The phone | Rattle and lit screen; a buzz again each game hour, up to three times; Accept greyed with "Not enough to sell yet" while there isn't enough for an order | An unread text buzzes again, and stops after three. With nothing to sell, Accept says why it's greyed |
| 12. Three regulars at the door | Each regular's knock, the door rattling, a knock again every 15 to 30 game minutes (`KnockAgainMinutes` in `DT_HallPeople`), the chain's clank; the `NoAnswer` text when they give up on a door nobody opened. `DoorWaitMinutes` in the `VersionOne` rules was raised from 60 to 120 game minutes for this (37.5 to 75 real seconds), so a first-timer busy at the scale can get to the door. The pacing work measured that it changes nothing in the economy | A missed knock ends with that regular's text. A customer you opened the door to leaves without one |
| 13. Your price | The price starts at `StartingPricePerGramUSD` | |
| 14. The cash jar | The jar gets fuller, with the counting sound, the moment the customer pays | |
| 16. End the day | The plant line beside the money line, from the new summary situations | Each new situation shows its line when its condition is true at bedtime |
| 17. Sounds | [This page's own sounds](../SourceArt/README.md#sounds-for-the-first-ten-minutes): closet creak, soil pour, seed pat, sprout crack, overflow drip, can-spout drip, chain clank, door open and close, yawn. The nudges are built the same week ([week 22, part 4](guides/build-weeks/weeks-19-22.md#part-4-nudges-for-a-player-who-stalls)) | Every nudge and every first-time feedback makes a sound |

**A first-timer test at both checkpoints.** At Checkpoint A (week 9) and Checkpoint B (week 18), hand the game to one person who hasn't seen it. Tell them only that rent is due, and watch for 15 minutes without helping. Write down where they stall. It's a small rehearsal of the fun check that catches teaching problems months earlier. Use a different person each time, because someone who has played once can't be a first-timer again.

**A two-player check,** once features 1 to 7 are in. Set two players and Play As Listen Server, and put the windows side by side.

1. Window 2 starts inside the front door, looking down the room at player 1 and the lit closet.
2. Open the closet in window 1. Window 2 sees it open, and the closet's nudge never plays in either window afterwards.
3. Adjust the lamp chain in window 1, then look at it in window 2. Window 2 still shows the "Wheel  Raise or lower" line, because it hasn't used the chain yet.
4. Pour in window 1. Window 2 sees the stream, the soil darkening and the drip at full.
5. Lie on the mattress in window 1 only. The day doesn't end until window 2 is in bed too, and then both windows show the same summary.

## Measuring it at the fun check

From build week 9 the game can keep [a session log](playtest/session-log.md), and `bash Tools/replay-session.sh` turns it into a page that says how long each step took, against the targets below, and which nudges played. The [playtest kit](playtest/README.md) has the sheet to print, what to say, and what the checkpoints look for. The targets:

| Step | Target (real time from the start) | Worry if later than |
| --- | --- | --- |
| Closet opened | 0:45 | 2:00 |
| Seed planted | 1:30 | 3:30 |
| First watering | 2:30 | 5:00 |
| Saw the sprout | 3:15 | |
| First sleep | 9:30 | 11:00 |
| Lamp adjusted at least once | by day 2 | never |
| Looked at the plant on day 2 before any plant line in a summary | yes | |

The last row is the fun check's own first test ("they check on the plant without being told to").

## Lines this page added

Version one's rows in `Data/Story/DT_Barks.csv`, all checked by `Tools/story.py`:

| Row | Situation | Line |
| --- | --- | --- |
| `Narrator_Summary_NothingPlanted_01` | `Summary_NothingPlanted` | Day one. You own a lamp, a pot and a packet of seeds that are still seeds. |
| `Narrator_Summary_NothingPlanted_02` | `Summary_NothingPlanted` | Another day, and the seeds are still in the packet. The rent isn't waiting for them. |
| `Narrator_Summary_Thirsty_01` | `Summary_Thirsty` | The soil's gone pale and the leaves are hanging. Somebody's thirsty. |
| `Narrator_Summary_Soggy_01` | `Summary_Soggy` | The pot stayed soaked all day and the leaves are hanging. That's drowning, not thirst. |
| `Narrator_Summary_Burned_01` | `Summary_Burned` | The top leaves are going crispy. The lamp's too close. |
| `Narrator_Summary_Stretching_01` | `Summary_Stretching` | Long, thin stems, reaching for a lamp that's too far away. |
| `Narrator_Summary_PlantReady_01` | `Summary_PlantReady` | The plant looks finished. Tomorrow it's inventory. |
| `Narrator_Summary_PassedOut_01` | `Summary_PassedOut` | You fell asleep on the floor. The mattress was right there. |
| `Narrator_Summary_RentTomorrowCovered_01` | `Summary_RentTomorrowCovered` | Rent is due tomorrow. The cash jar knows. The cash jar has it covered. |
| `Lenny_NoAnswer_01` | `NoAnswer` | I knocked. Then I did the knock. Nothing. I'll try another day - Lenny |
| `Kai_NoAnswer_01` | `NoAnswer` | yo i was at ur door. knocked like a hundred times. text me when ur alive |
| `Nadia_NoAnswer_01` | `NoAnswer` | I was at your door at {Time}. You weren't. Noted. |

The plant lines come from the plant's state at bedtime:

- **Nothing planted:** no plant.
- **Thirsty:** the pot is drier than its comfort band (`WaterComfortMin`). A plant that got thirsty today and was watered before bed gets no line, because its player already knew.
- **Soggy:** more water went onto a pot that was still soaked. The roots were wetter than the comfort band (`WaterComfortMax`) in the morning, the plant was watered again that day, and at bedtime the pot and the roots are still wetter than that. One full pour never gets this line, however late it was and however early the next day ends. Somebody who fills the pot every day hears it on the second night, when the leaves are hanging too, and stops hearing it the day they leave the can alone.
- **Burned:** tip burn that rose today.
- **Stretching:** legginess rising with the lamp farther than its best distance.
- **Ready:** the `Ripe` stage.

The selling model's `VisitorLeft` event names `NoAnswer` as its line when nobody opened the door. It names no line when you opened it and they left with nothing: sent away, left standing there, or in the middle of a haggle.

## Content rules

- [x] Nothing works as real-world instructions (rules 1, 2 and 10). Growing hints stay at what the game shows: pale or dark soil, drooping leaves, crispy tips, long stems. Lamp distances live in the data tables, not in any line.
- [x] The player gains nothing from using product (rule 3). Nobody uses it in these ten minutes.
- [x] No betting (rule 4), no crypto (rule 7), no live AI dialogue (rule 9).
- [x] Everyone is an adult (rule 5): Lenny 58, Kai 26, Nadia 41, Ash 18.
- [x] Names, brands and places are invented (rule 6).

## Settled for now

Three small choices were made on 21 December 2026 so the pages agree. Each is cheap to change until its week is built, and the director can turn any of them around with a comment on its issue.

| Choice | Issue |
| --- | --- |
| The window goes dark at 8 p.m. Night's rules, such as bedtime and late visitors, still start at 10 p.m. (`NightStartHour`) | [47](https://github.com/SubparSalad/FeloniousActivity/issues/47) |
| The end-of-day summary has a plant line, only when something is wrong with the plant or it's ready | [48](https://github.com/SubparSalad/FeloniousActivity/issues/48) |
| A sale's cash goes straight into the jar | [49](https://github.com/SubparSalad/FeloniousActivity/issues/49) |

## Open questions and who has them

| Question | Who decides |
| --- | --- |
| The server-side phone log ([issue 23](https://github.com/SubparSalad/FeloniousActivity/issues/23)) | The multiplayer plan |
| The lamp starts on in version one. When the electric bill (version 2), Plumber's lamp text (version 3) and strains that need dark hours (version 4, see [hours in the day](mechanics/08-hours-in-the-day.md)) give the switch a reason, should it start off again? Plumber's `Tut_Water` starts on `Grow.Lamp.On`, which never fires if the lamp is already on | Whoever builds version 3's tutorial texts |
