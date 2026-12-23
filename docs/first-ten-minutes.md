# The first ten minutes

How version one of the one-room demo teaches itself: what the player sees when the game starts, how each control and system gets introduced, what happens to a player who ignores everything, and how a second player is brought in. The room does the teaching. The only on-screen help is the look-at prompt, which shows which key does what, and one line on the end-of-day summary.

Nothing here is a feature of its own. Each piece goes in with the build-order feature it belongs to ([what this adds to the build order](#what-this-adds-to-the-build-order)). Version one has no tutorial texts: Plumber's lessons by text (#217) and the short goal list (#220) arrive in version 3 and sit on top of this design, which stays the fallback underneath them.

**After day one.** How the browser game teaches the grower's cut (drying, curing, the loupe, feeding, two seed packets, the timer and broken nights) is [a part of its own](#after-day-one-learning-the-growers-cut) further down, written on 23 December 2026. It builds on the rules here and changes nothing about version one's day 1.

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

**Without the jar**, the regulars still text from their `FirstDay`, before there's anything to sell (the week playthrough counted 9 texts turned down before the first harvest). Holding those texts back until there's product would cost money, the pacing work found, because a regular's wish to buy builds from their first day. So the phone teaches it instead: while there's nothing to sell, **Accept** is greyed with the reason "Nothing to sell yet", and only Decline works. The regular answers with their `Declined` line ("That's all right. I'll survive. Probably. LOL - Lenny") and texts again tomorrow. The player learns the phone and the regulars before the harvest, and S4 to S8 happen once the first bag is sealed.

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
| Phone (E on the table) | 0:00, face up | 0:20 to look; the first text to use | Its rattle and lit screen | Opens to the newest unread text | Ignoring it: it buzzes again, up to three times, then the order expires. Nothing to sell yet: Accept is greyed and says so |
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

**Joining in the middle of a session** is stage 3 co-op, not version one, but its first minute is decided here so nothing built now gets in the way:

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
| 11. The phone | Rattle and lit screen; a buzz again each game hour, up to three times; Accept greyed with "Nothing to sell yet" while there's no product | An unread text buzzes again, and stops after three. With nothing to sell, Accept says why it's greyed |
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

## After day one: learning the grower's cut

*Teaching design version 1, 23 December 2026. For the browser game, where the cut is built first. Nothing here is built. It covers the eight slices of [one grow, as it plays](proposals/perfect-weed-simulator.md#one-grow-as-it-plays) and answers one question: how does somebody who has never grown anything learn to dry, cure, read the resin, feed, choose a seed, set a timer and keep a night dark, by playing? The strip's own lines, with what each one lights, are in [the browser game's plan](mobile-game.md#the-strip-in-the-growers-cut). Anything marked "assumption" has not been computed or played.*

### The short version

- **One new station a day for four days, each on bud that isn't the rent:** the close look on day 1 (the stash jar), the line on day 2 (Plumber's branch), the jars on day 3 (the same branch), the loupe and the bottle on day 4 (the player's own plant).
- **Days 5 to 7 bring nothing new.** The first harvest is hung, bent, jarred and aired with no line on the strip. That is the lesson being used. Then rent.
- **The slow packet, the timer and the dark come in week two,** after the first rent is paid. A first run starts with one packet.
- **The strip names each tool once:** the check and its sign. It never says when. The answer is a word at the thing: Bends, Snaps, Crisp, Soft, Clear, Cloudy, Amber.
- **Every mistake comes back in a customer's words,** plainly the first time, and every jar has a label that says what was done to it. The player joins the two.
- **Counted by script for nine kinds of first run.** A careful run never opens more than one station on a day. Two runs do: a player who sleeps through the branch, and a run without the branch.

### What the learner does, feels and risks

- **Does:** meets one new tool at a time, tries it first on bud that isn't the rent, and hears how it went from a customer.
- **Feels:** "I worked that out." The game names a tool and its sign once. The timing is theirs to find.
- **Risks:** the first mistake at every step costs smell or dollars. It never costs the batch, and never the run.

### Five more rules for teaching

They carry on from the eight [rules above](#rules-for-teaching).

9. **Name the check once. The sign gives the answer.** The goal strip says "Bend a stem. Dry ones snap" one time, and never says "take it down now". After the first time it has nothing to say about that tool for the rest of the run. What the hand finds comes back as one word at the thing (Bends, Snaps), because a phone can't pass on a feel.
10. **Show "not yet" first.** A new tool is offered before its answer is yes. The stem is bent the evening the branch is hung, and it bends. The loupe is held up when the hairs turn, while the resin isn't ready. The bottle stands on the shelf for three days beside a green plant. The next morning's snap means something because the player has felt the other thing.
11. **First on something cheap.** The close look is first used on the stash jar, and the line, the stem, the jar and the lid on Plumber's branch. The stash jar is also the answer key: it is what "the usual" looks, feels and smells like, and the customers judge every later bud against it. Its label is written the way the player's own will be, so the good way is on show from the first minute as something Plumber did.
12. **One station a day.** The stations are the door (the close look and the price), the line, the jars, the pot (the loupe and the bottle), the packets, and the timer with the room's switch. A careful first run opens no more than one of them on any game day, and none on a day rent is due. Counted [below](#what-appears-when), with the two runs where it doesn't hold.
13. **Said plainly the first time, and written on the jar.** The first time a customer meets a cause, their line points back at the step, as a guess a buyer could make: "Did you dry this on a radiator?" After that their lines only say what they notice, and each cause keeps one clue that no other cause has, so "weak" from cutting early never sounds like "weak" from cutting late. And every jar carries a label in the player's own hand: what it is, when it was cut, where it hung and for how long, and whether the stems bent or snapped when it went in. A bag carries its jar's label. The label says what was done, never how it turned out. The customer's words and the label are the two halves of the trace, and the player joins them.

### What appears when

The worry was eight new systems in two weeks. They aren't met as eight. **Week one is the bud. Week two is the light.**

Three things are decided here. Each is one number on the cut's preset and cheap to turn around.

**1. The slow packet comes after the first rent.** A first run starts with the quick packet only. On the evening the first rent is paid, Plumber texts, and the slow packet is on the door handle the next morning. The number: how many rents are paid before it comes, 1 here, and 0 for "on the shelf from the start".

- *Why.* A first-time player has nothing to choose by on the first tap. A plant that goes by light never flowers unless the dial is turned, so the wrong pick in week one can leave nothing to sell, which breaks "never the run". And the other order puts the packets, the timer and the dark into days 4 to 6, on top of the first harvest and the first rent.
- *What it buys.* Days 5 to 7 are practice on the player's own harvest with nothing new. Week two has something new on three days, where it had none. The first choice has no wrong answer: with six days to the second rent, either packet is in time.
- *What it costs.* The slow harvest comes late in the run. Counted from today's strain rows, with the dial turned the morning it can be: a player who cuts at night has it dry on day 13, and one who cuts in the mornings on day 14 itself. A day's wait on the dial puts its first sale after the result card, where Keep playing picks it up. If the slow harvest has to sell well inside the run, the lever is the strain's speed or the run's length, which belong to [the second packet's job](proposals/perfect-weed-simulator.md#the-jobs-before-each-slice), not the order of teaching.
- *The other order, counted too.* With the slow packet offered at the first replant, a player who cuts at night gets the packets on the same day as the loupe and the bottle, the dial at 3 p.m. on day 5 and the first dark evening three hours later. That is six stations in five days with no day of practice, and nothing new in week two. Its slow harvest is dry on day 9 or 10.

**2. Plumber's branch comes at 5 p.m. on day 2, an hour before the knocks can start.** At 6 it would come with the first knock. Hung at 5, it snaps about 5:30 the next morning and is found on waking, inside the two game hours the snap lasts. On day 2 the nudge to sleep through a quiet stretch waits until the branch has come.

**3. Two lines start from signs the plant doesn't give yet.** Both are targets for [the jobs](proposals/perfect-weed-simulator.md#the-jobs-before-each-slice) that tune them:

- *The loupe waits for the hairs.* Short Notice shows its first flowers at 7 p.m. on day 2, on the real plant rules, which is the evening of the branch. So `loupe` doesn't start from the first flowers. It starts when the hairs begin to turn, which is also when the plant starts to look ready and "Harvest" loses its "(early)". Assumption: 16 game hours before ripe, about 6 a.m. on day 4, where the ripeness job's own target leaves a third of the weight still to come.
- *The leaves pale in the night before day 4.* On today's rules an unfed Short Notice never goes hungry. For the pale lower leaves to be found on waking on day 4, and not on day 3 with the jars, the plant has to use its food four to five times as fast as it does today (counted by turning up food use alone; the feeding job may change the starting food or the capful instead).

A careful first run, with those in place:

| Day | New station | First-time lines | Tried on | Why then |
| --- | --- | --- | --- | --- |
| 1, evening | The door: the close look | `look`, about 7:30 p.m. | The gram left in the stash jar after Lenny's quarter | Day 1 stays version one's. Lenny's text about his bag has just come |
| 2, 5 p.m. | The line | `handle`, `hang`, `bend`, and `drying` waits | Plumber's branch | The emptiest day of the week, and somebody else's bud |
| 3, morning | The jars | `snapped` on waking, `squeeze` about an hour later | Plumber's branch | It hung overnight, and it goes soft again while the player is still in the room |
| 4, morning | The pot: the loupe and the bottle | `loupe`, then `feed` | The player's own plant | Both start from the plant. The loupe goes first, because a cut can't be taken back |
| 5 and 6 | None | `price`, when the first bag of their own is sealed | Their own first harvest | It is hung, bent, jarred and aired with no line at all |
| 7 | None | | | Rent |
| 8 | The packets | `handle`, `choose` | The empty pot | The reward for the rent, and the first choice |
| 9 | The timer and the switch | `dial` in the morning, `dark` that evening | The slow plant, before it has a flower | The first dark evening comes before the flowers, so a slip costs a day and no seeds (assumption, for broken nights' version 3) |
| 10 to 12 | None, unless a night was broken | `pinch` | | The nights that count |
| 13 and 14 | None | | | The slow harvest, the second rent, the result card |

A player who replants the quick packet on day 8 meets none of week two's tools in that run. The result card says which packet is still unopened.

**Counted.** A script walks each kind of first run through the hours measured for the proposal and the hours a helper got from the real plant rules, and counts the first-time lines by day. It is in the project's files as `learning-design/first-time-lines-by-day.py`.

| First run | Days 1 to 3 | Day 4 | Later | Most new stations on one day |
| --- | --- | --- | --- | --- |
| Careful, with the branch | `look` 7:30 p.m. Day 2: `hang`, `bend` 5 p.m. Day 3: `snapped` 7 a.m., `squeeze` 8 a.m. | `loupe`, `feed` 7 a.m. | Day 6: `price` | 1 |
| The same, cutting on the morning of day 5 | The same | The same | The same | 1 |
| Careful, and plants the slow packet | The same | The same | Day 8: `choose` 1 p.m. Day 9: `dial` 7 a.m., `dark` 6 p.m. Cutting in the mornings, each is a day later | 1 |
| Careless: cuts on the hairs, dries by the lamp, sells off the line | The same, without `squeeze` | `loupe`, `feed`, then `price` at 12:30 p.m. | | 1 |
| Sleeps through the branch | `look`. Day 3: `hang`, `bend` 7 a.m. | `loupe`, `feed`, `snapped`, `squeeze` | Day 6: `price` | **2, on day 4** |
| No branch | `look` | `loupe`, `feed` 7 a.m. `hang`, `bend` 10 p.m. | Day 5: `snapped` 10:30 a.m., `squeeze` 11:30. Day 6: `price` | **2, on day 4** |
| The other order: slow packet at the first replant | As the careful run | `loupe`, `feed`, then `choose` 10 p.m. | Day 5: `dial` 3 p.m., `dark` 6 p.m. Day 6: `price` | **2, on day 4** |

No run has a first-time line on a rent day, and none has more than four in any 24 game hours.

**If a line's moment never comes,** it never shows. A player who feeds before the leaves pale has used the bottle, so `feed` is done. A player who sells Plumber's branch off the line gets no `squeeze` until their own harvest. Every line starts from an event, as rule 8 asks, so none depends on the day's length.

### Slice by slice

For each slice: where the tool is first met, the mistake a first-timer is most likely to make, what it costs the first time, where it comes back, and what it leaves the player knowing. The costs are the targets in [the jobs](proposals/perfect-weed-simulator.md#the-jobs-before-each-slice): a slice whose first mistake costs more than this isn't finished.

| Slice | First met on | The likely first mistake | What it costs, the first time | Where it comes back | What they now know |
| --- | --- | --- | --- | --- | --- |
| 1. The bud tells its story | The stash jar, then the first bag of their own | Leaving the phone's price alone for bud that is better or worse than the usual | A few dollars a bag, or one regular who names their own price before walking | The haggle at the door, then the text | Customers notice. The stash jar is what they compare with |
| 2. The line | Plumber's branch | Hanging it on the rail by the lamp because a knock is due tonight. Or forgetting it on the line | Smoothness. Or a quarter of the smell after 9 hours too long | Text: harsh, with a green taste. Door: "I can hardly smell it" | Quick costs something. The stem says when, and the clock doesn't |
| 3. The cure jars | Plumber's branch | Jarring it while the stems still bend, then sleeping on it. Or selling it the hour it's jarred | Smell, and not the jar. Or nothing but a milder word | Fog on the glass in the morning, and the summary's line that night. Door: the smell is off. Text: "a bit harsh", against "smooth" for the same bud a day later | The jar finishes what the line began. A day in glass can be heard |
| 4. The loupe | Their own first plant | Cutting when the hairs turn, because the plant looks ready | A third of the weight, and strength | The scale. Text: weak, and thin to look at | The hairs turn first. The resin is the sign |
| 5. Feeding | Their own first plant | A capful in every can after the first one worked | Brown tips, then lighter and looser buds. Never the plant | The summary's plant line that night. Door: a look and a shrug | The leaves ask. More isn't safer |
| 6. Two packets and the timer | The first empty pot after the first rent | Planting the slow one and leaving the dial alone | Days: a big green plant with no flowers | The summary's line on the second such night. Regulars asking when | The dial is the lever. What the packet says is true |
| 7. Broken nights | The slow plant's nights | Opening the closet with the room light on, to water or to use the loupe | Before the flowers: a day. The first night in flower: a warning and nothing else. The second: weight | The summary's line that night. Then pods among the buds. Then "it's full of seeds" | The dark is part of the plant's day |
| 8. The run | Day 14 | A careless first run | Nothing: it is the comparison | The result card: each harvest's grams, dollars a gram and its two most-heard remarks | Care pays, and why |

**Three things on the pot change with these slices,** because each would read the plant for the player:

- The plant's verb reads "Harvest (early)" only until the hairs turn, and never "(late)". The reason is in [the strip's part](mobile-game.md#the-strip-in-the-growers-cut) (slice 4).
- The summary's "The plant looks finished. Tomorrow it's inventory." is not said on the cut. With a loupe in the room it would be false as often as true. Its place is taken by a line for a plant left a full day past its best, which is a run going wrong (slice 4).
- The bottle is never greyed out for a seedling. Its label says not to, and a fed seedling shows it on its leaves (slice 5).

**The printed words in the room** are the only reading matter: the backs of the two packets, the bottle's label, the card in the loupe's case and the labels on the jars. They belong to the room and can be read at any time. The loupe's card shows whenever the loupe is used, and its first words say that this is how to choose when to cut. The slow packet says in plain words that it will not flower until the timer gives it long nights. There is no grow guide book in the cut, so nothing here needs the `Book_GrowGuide` study row in `DT_SkillXp`.

### Without Plumber's branch

The branch is [the director's to reverse](proposals/perfect-weed-simulator.md#one-assumption-that-is-yours-to-reverse). Without it:

- Days 2 and 3 stay quiet, as measured: three days of the first seven with only water, lamp and a sale, against one.
- The line, the stem and the jars are first met on the player's own first harvest. Counted: `loupe` and `feed` on the morning of day 4, `hang` and `bend` at the cut that night, `snapped` and `squeeze` the next morning. Day 4 opens two stations, and four first-time lines fall in the 24 game hours from the cut, five if the first bag is priced on day 5.
- Rule 11 has nothing cheap to offer for those, so the jobs' targets carry all of it. A first hang by the lamp, a first missed snap and a first night on a damp jar each have to cost smell and never the batch, on the one harvest that pays the first rent.
- The stash jar is still the answer key, and its label still shows the good way.

**Recommended: keep it.** It is what lets the first four days open one station each.

### A player who comes back

Phone players stop in the middle and come back, sometimes days later. [The night passes while you're away](mobile-game.md#while-youre-away) and no more, so nothing dries, sweats, ripens or spoils while the game is closed. If that choice changes, the lines below still hold.

| Who | What they see |
| --- | --- |
| Back in the same run, at the next sitting | The morning card gains **where things are**: one line for each station that holds something, saying where and since when, never how it is. "On the line since last night: your first harvest. In a jar since yesterday: Plumber's branch, lid on." It follows the card's own rule, which is to say no more than eyes would |
| Back after a real day or more | The same lines, shown on reopening at whatever hour of the game's day, and each with its station's sign said again: "On the line since last night: your first harvest. Dry stems snap." Once, on that card only. The strip stays silent |
| Back after an update that added a slice | The card says **new in the room** once, with the object's name: "A bottle of plant food, on the shelf." Its first-time line comes on its own event, as for anyone. A run saved on version one stays version one |
| Starting a second run, after the result card or an eviction | Every first-time line can show again, because the strip only reads the run. Each goes the moment its step is done, so a player who knows the round never waits on one. The result card's last line names any tool the last run never used |

**Assumptions.** A second run teaches again, and brings the slow packet after its first rent again, rather than remembering what the player has done before. Remembering needs the sticker book's save (step 4 of the browser plan). When that exists, a line whose tool has a sticker can be skipped, and a player who has paid a rent before can start with both packets. And a new run starts on the cut once slice 1 is in, with version one's preset still reachable from the Sandbox.

### Testing each slice with somebody new

One way for all eight, on top of [the playtest kit](playtest/README.md). **The first time with the line, the second time without, then one question.** Hand over the phone at the slice's start from the Sandbox's "Jump to" list, say only that rent is due, and don't help. The slice has taught if the tester does the check the second time unasked, and answers the question in their own words.

| Slice | Start from | Watch for, the second time | Ask afterwards | Worry if |
| --- | --- | --- | --- | --- |
| 1 | Day 1, after the first sale | They look closely at their own first bud before pricing it | "Why did Lenny pay what he paid?" | They say the price is random |
| 2 | A branch on the door handle | They bend a stem on their own harvest with no line up | "How did you know when to take it down?" | They name the clock, or never went back to the branch |
| 3 | Branches an hour from the snap | They lift a lid on their own harvest's jar unasked, and shut it again | "What was the jar for?" | They sold from the line and never opened a jar again, or left the lid off for good |
| 4 | A plant whose hairs have just turned | They use the loupe on the second plant before cutting | "What were you looking for in there?" | They cut both plants on the hairs |
| 5 | A plant with pale lower leaves | They hold back the bottle on a green plant | "When does it want feeding?" | A capful in every can on the second grow too |
| 6 | The morning after the first rent, the slow packet on the handle | They read both packets. With the slow one, they turn the dial | "Which packet, and why?" | They can't say what the slow one needs |
| 7 | A flowering plant with one broken night | They switch the room light off before the closet, on a later night | "What happened to that plant?" | They blame the customer |
| 8 | Two full runs, a week apart | The second run earns more | "What did you do differently?" | They can't name two true things, which is [the proposal's own mark](proposals/perfect-weed-simulator.md#what-perfect-means-here) |

Write on the sheet whether the goal strip was on. The same run with the strip off is the first look at how the room teaches alone, which is what the Unreal demo will have. There, each first-time line becomes the look-at prompt's second line and a stall nudge in [`DT_Onboarding`](../Data/Core/DT_Onboarding.csv), built when the cut reaches Unreal.

### Lines this part needs

The strip's lines are written, in [the browser game's plan](mobile-game.md#the-strip-in-the-growers-cut). The lines below are for the job that writes the grow cycle's words. Each row is a situation. Who says it and in how many ways is that job's call, and so is every word in the third column: those are what a line has to get across, not the line. Every one passes the [book check](research/cannabis-books.md) and the [content rules](content-rules.md).

| Situation | Who, and where | Has to get across | The clue no other cause has | Plain the first time? |
| --- | --- | --- | --- | --- |
| `Bud_Usual` | A regular, by text | Same as always. The baseline, heard about the stash jar | | |
| `Bud_Right` | A regular, at the door and by text | One thing that was right, named: the smell through the bag, how smooth it was | | |
| `Bud_CutEarly` | By text | Weak | It looked thin too | Guesses it was pulled early |
| `Bud_CutLate` | By text | Weaker than it looks | It looked better than it was | Guesses it sat too long on the plant |
| `Bud_PoorFlower` | At the door | A look and a shrug | Loose and pale | |
| `Bud_Leafy` | At the door | Leafy | Leaf in the bag | |
| `Bud_DriedFast` | By text | Harsh | A green taste | Guesses at heat or hurry |
| `Bud_Overdried` | At the door | Can hardly smell it | It crumbles | Guesses it hung too long |
| `Bud_JarredDamp` | At the door | The smell is off, and it isn't mold yet. New here: without it a first night on a damp jar can't be traced | A shut-in smell | Guesses it was shut away wet |
| `Bud_Uncured`, `Bud_Cured` | By text | "Fine, a bit harsh", and "smooth" for the same bud a day later | Nothing else wrong with it | The cured one names the wait |
| `Bud_Moldy` | At the door | Refused | | |
| `Bud_Seeded` | At the door or by text | Full of seeds | | |
| `Plumber_Branch` | Plumber, by text, 5 p.m. on day 2 | Something is on the door handle, and it is the player's to finish and sell. It names the order, the line and then glass, and nothing about when | | |
| `Plumber_Packet` | Plumber, by text, the evening the first rent is paid | A slower seed will be on the handle in the morning. Read the packet | | |
| `Summary_Hungry`, `Summary_FoodBurn` | The summary's plant line | Pale lower leaves want feeding. Brown tips are the bottle, not the lamp | | |
| `Summary_PastBest` | The summary's plant line | A plant a full day past its best. Takes the place of `Summary_PlantReady` on the cut | | |
| `Summary_JarFogged` | The summary | Fog inside a jar: it went in too wet | | |
| `Summary_NoFlowers` | The summary's plant line | Big, green, no flowers: it is waiting for longer nights. From the second such night | | |
| `Summary_NightBroken` | The summary's plant line | Light reached the plant in its night. Once is forgiven | | It is the warning |
| `Summary_MaleFlowers` | The summary's plant line | Something among the buds that isn't a bud | | |
| The mattress | Its prompt's second line | A jar hasn't been aired since it was filled. A jar is standing open | | |
| The morning card | Where things are, new in the room | A station, what it holds and since when. The object's name and where it stands | | |
| Printed in the room | Two packet backs, the bottle's label, the loupe's card, the dial's marks, the jar labels and the stash jar's label | What each object truly says. The slow packet: no flowers until the timer gives it long nights. The card: this is how to choose when to cut. A label: what was done, never how it turned out | | |
| The word at the thing | Where the finger is | Bends, Creaks, Snaps. Crisp, Soft. Clear, Cloudy, Amber | | |
| Reasons on a greyed prompt | The look-at prompt | "The pot's taken." "Too damp to bag. The stems still bend." | | |

### For the day's length

A shorter day for phones changes none of the order above, because every line starts from an event. Four gaps are in game time and are felt in real seconds, so they are worth a look when the day's length changes. On today's 15-minute day and on a 10-minute day:

| Gap | Game time | Real seconds, 15-minute day | 10-minute day |
| --- | --- | --- | --- |
| A sale to the text about the bag | 20 minutes | 12.5 | 8.3 |
| The branch on the handle to the first knock | 1 hour | 37.5 | 25 |
| How long the snap lasts | About 2 hours | 75 | 50 |
| The plant's dark hours spent awake | 3 hours | 112.5 | 75 |

The pace of new stations goes up with it. A player is awake 15 game hours a day, so days 1 to 4 bring a new station about every 9 real minutes of play on a 15-minute day, and about every 6 on a 10-minute day.

### What this adds to the build

Each goes in with the slice named, in the browser game.

| Job | With slice | Done when |
| --- | --- | --- |
| First-time lines on the strip, with the order they go in and the tallies they read | 1, then its rows with each slice | The scripted first runs test in [the browser game's plan](mobile-game.md#the-strip-in-the-growers-cut) passes |
| The word at the thing, and its sound | 2, then with each check | Every check answers with its word, and none says what to do |
| The jar label, the bag's copy of it and the stash jar's own | 1 for the stash jar, 2 and 3 for the rest | A jar shows what was done to its bud, and a save keeps it |
| The plain first remark and the clue each cause keeps | 1, then with each cause | The first remark about a cause is the plain one, once a run |
| "Harvest (early)" until the hairs turn | 4 | A plant that has only just flowered still says "(early)", and one with turned hairs doesn't |
| The branch's hour and the slow packet's rent on the preset, with Plumber's two texts | 3 and 6 | A first run starts with one packet, and the second is on the handle the morning after the first rent |
| "Where things are" and "new in the room" on the morning card | 3, when two stations can hold something | A tester handed a half-played run can say what is where without opening anything |
| The cut's pages for the playtest sheets | 8 | One sheet per slice with the table above |

### How this was checked, and what wasn't

- **Read as a first-timer.** A helper walked the first draft as somebody who has never grown anything and found fifteen places to get lost. The worst: after one bend the strip went quiet and nothing brought the player back to the branch; the lid's line could be skipped by the squeeze that needs the lid off; one look at the dial ended its line; and nothing said what the loupe was for. All fifteen are answered above.
- **Timed on the real plant rules.** A second helper ran Short Notice and the two slow strains on the simulation. It found the first flowers on the evening of day 2, two days before the first draft offered the loupe, and that an unfed plant never pales on today's numbers.
- **Counted.** The script named above gives the table of runs.
- **Not checked.** Nobody new has played any of it, so every line's wording is a first draft. The costs in the slice table are the jobs' targets, not today's numbers: today a damp jar and a crowded line cost nothing or everything. The hairs' hour, the pale leaves' hour and what a broken night costs before the flowers are targets for jobs that aren't done. The slow strain's days are from today's rows, which the second packet's job will change.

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
| In the grower's cut: the slow packet after the first rent, or at the first replant ([the two orders, counted](#what-appears-when)) | The director. After the first rent is in the design until then |
| In the grower's cut: Plumber's branch on day 2 ([without it](#without-plumbers-branch)) | The director. The branch is in the design until then |
| The server-side phone log ([issue 23](https://github.com/SubparSalad/FeloniousActivity/issues/23)) | The multiplayer plan |
| The lamp starts on in version one. When the electric bill (version 2), Plumber's lamp text (version 3) and strains that need dark hours (version 4, see [hours in the day](mechanics/08-hours-in-the-day.md)) give the switch a reason, should it start off again? Plumber's `Tut_Water` starts on `Grow.Lamp.On`, which never fires if the lamp is already on | Whoever builds version 3's tutorial texts |
