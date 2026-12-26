# One-room demo: version one and build order

The one-room demo holds 109 kept ideas from the [design doc](https://claude.ai/artifact/Ptj1GLUosdvbepAJHhhn6y), far more than a first playable needs. This file orders them into six versions. **Version one** is stage 1 of the [roadmap](../roadmap.md): 17 small features that make one loop, grow a plant, harvest and trim it, weigh and bag it, name it, sell it at the door to a regular who texted, pay the rent and sleep. Nothing is cut; the other ideas wait for versions 2 to 6.

The readable version with the reasoning, a picture of the build order and every idea's version is the [one-room demo plan](https://claude.ai/artifact/QtYfhRUJ9hmutfghk7j1SW) (private to the project's owner). When the two disagree, the design docs win and this file is updated to match.

The demo's room, `L_Studio`, is also the [debug room](../guides/debug-room.md): the place to jump to a situation and try it by hand.

## How to use this file

- Build the features in order, one at a time. Each one is small enough for one or two weeks and leaves the game playable.
- A week is about 20 hours: weekday evenings of about 2 hours and two 5-hour weekend days.
- **Done when** says what to press or try in the editor to check a feature.
- **The two-player test:** next to the Play button, open the options, set the number of players to 2 and the net mode to Play As Listen Server, then check that the second window sees the same thing. Solo is a server with one player, so this catches anything living on the wrong side.
- Gray boxes and placeholder sounds until the fun check passes. Every tunable number (day length, grow speed, prices, rent, customer limits) lives in a data table.
- **Play it before you build it:** the [browser prototype](../../Tools/prototype/README.md) is version one's whole loop on a phone, on the same simulation and tables, with pictures in place of the 3D room. Use it to judge the pacing and the numbers; the feel of the room still has to be built.
- **Teaching the loop:** version one has no tutorial texts, so the room does the teaching. [The first ten minutes](first-ten-minutes.md) lists what each feature adds for that (a look-at prompt, a nudge, a summary line) and what to add to its **Done when**.

## Version one: First harvest, first sale

Week 1 starts when the learning months end: the Unreal project is committed, a character walks a gray-box space and a second player can connect. The browser game is closed and the work is on this demo now ([decided on 24 December 2026](../proposals/perfect-weed-simulator.md#where-the-game-stands-today)): its code, data and content first, then the Unreal project when the developer says go.

| Weeks | Feature | Ideas |
| --- | --- | --- |
| 1 | Groundwork | |
| 2 | 1. The studio and its closet | #260, #261 |
| 3 | 2. Pick up and use | groundwork for #195 |
| 4 | 3. Time passes | #263, #286 |
| 5 and 6 | 4. One plant that changes every day | #2 kept simple, #253, #267 |
| 7 | 5. Plant health you can see | #255 |
| 8 | 6. Watering by hand | #254, #268 |
| 9 | 7. The lamp and its height, then **Checkpoint A** | #269 |
| 10 | 8. Harvest and trim by hand | #195 |
| 11 and 12 | 9. The scale and the bags | #68, #195 |
| 13 | 10. Name your product | #229 |
| 14 | 11. The phone buzzes with orders | #22, #157 |
| 15 and 16 | 12. Three regulars at the door | #256, #8 |
| 17 | 13. Your price and one line of haggling | #270, #256 |
| 18 | 14. The cash jar, then **Checkpoint B** | #258 |
| 19 | 15. Weekly rent | #275 |
| 20 and 21 | 16. End the day: summary, sleep and save | #230, #265 |
| 22 | 17. Satisfying sounds | #277 |
| 23 | Tuning week | |
| 24 | **The fun check** | |
| 25 and 26 | Spare weeks | |

### The features

**Week 1, groundwork.** The game rules run on the server even in solo, the shared event list exists, the version one data tables are imported, and the first tests inside Unreal run. Push-model replication is switched on with `net.IsPushModelEnabled=1` under `[SystemSettings]` in `Config/DefaultEngine.ini` ([#24](https://github.com/SubparSalad/feloniousactivity/issues/24)), along with the rest of [the groundwork week](../multiplayer.md#the-groundwork-week) in the multiplayer plan.
- Done when: the two-player test spawns both players, the console command `net.IsPushModelEnabled` prints 1, and the editor's automation test window shows those tests passing.

**1. The studio and its closet** (#260, #261). A gray-box studio with a front door and chain lock, a window, a mattress, a table, a shelf and a closet with one spot for a pot.
- Done when: in the two-player test, both players walk the whole room, open and close the door, and nobody falls through the floor.

**2. Pick up and use** (the groundwork for #195). Look at an object, press the use key, carry it, put it down, or use it on something. The server approves every request (a Gameplay Ability System ability).
- Done when: you carry the watering can from the table to the closet and player 2 sees it move. Grabbing something across the room does nothing.

**3. Time passes** (#263, #286). An in-game clock, a wall clock you read, and daylight through the window that turns to night.
- Done when: you set the day length to 2 minutes in its data table, press Play, and the window goes dark as the wall clock passes 8 p.m. (Night's rules start later, at 10 p.m.) You set it back without touching code.

**4. One plant that changes every day** (#2 kept simple, #253, #267). You start with the starter kit: a pot, soil, a cheap lamp and seeds of one strain. A planted seed moves through seedling, growing, flowering and ready, and looks different each in-game day. The plant simulation is plain C++ that ticks every in-game hour on the server.
- Done when: the automated test grows a plant for 100 in-game days in a few seconds and passes, and in game a well-kept plant reaches ready with every stage looking different.

**5. Plant health you can see** (#255). Leaf color and droop show how the plant is doing. No meters. It comes before water and light so their effects show.
- Done when: a test key sets stress to none, some and a lot, and the plant looks healthy, tired and sick. Player 2 sees the same plant.

**6. Watering by hand** (#254, #268). Pick up the can and hold to pour. Too little and the plant droops; too much hurts it too.
- Done when: watering darkens the soil and extra water drains out, two dry in-game days make the leaves droop, and watering again before the soil dries, so it stays soaked for most of a day, makes the leaves droop within a game day. After the fix, the plant recovers slowly.

**7. The lamp and its height** (#269). Raise or lower the lamp on its chain. Too high and the plant stretches and grows slowly; too low and the top leaves burn.
- Done when: the lamp at its lowest notch shows burn within an in-game day, and raising it stops the burn spreading.
- **Checkpoint A:** grow one plant to ready with good care and let another die of neglect. Both should be obvious just by looking. Then hand the game to one person who hasn't seen it, tell them only that rent is due, and watch 15 minutes without helping. Note where they stall ([what to look for](../playtest/README.md#checkpoint-a-week-9)).

**8. Harvest and trim by hand** (#195). Cut the ripe plant and trim the buds over a tray with a short hold-and-click action. The buds go into a container that knows its weight.
- Done when: a harvested, trimmed plant fills the container with the weight the test readout says it grew. A plant cut early gives less.

**9. The scale and the bags** (#68, #195). Put buds on the scale, add or take a pinch to hit the order's weight, and seal the bag. A light or heavy bag is remembered. A stash jar in the closet holds a quarter's worth of Plumber's Choice from day 1 (`FrontedProductGrams` in `DT_GameRules`, free in version one), so the first bag can be weighed and sold while the plant grows ([why](../proposals/opening-days.md)). It is never called just "the jar", which is the cash jar's name.
- Done when: you make one exact bag, one light and one heavy, and the readout shows each true weight. The server decides the weight, not the screen.

**10. Name your product** (#229). *Changed on 23 December 2026: [you name a strain when you breed it yourself](../to-review/open-choices.md#naming-your-product), not at the first harvest.* Until then the strain's own name goes on every bag label and into order texts. The first cross you grow asks for a name, and that name takes its place.
- Done when: a bag from a bought seed shows the strain's name on the label and in the next order text, with nothing to type, and a bag from your own cross shows the name you typed. A name on the block list, such as a real brand, is refused. From week 21 it survives a restart. Breeding itself comes to the demo after week two.

**11. The phone buzzes with orders** (#22 and #157, in their smallest form). A phone on the table buzzes. Pick it up to read a regular's text, with the amount, the product's name and a time, then accept or decline.
- Done when: an order arrives at its set time, the phone buzzes, and accept and decline both work. Order texts come from a data table, so new lines need no code.

**12. Three regulars at the door** (#256, and #8 in its smallest form). After you accept, the regular knocks that evening. Open the door to the chain, hand over the bag and take the cash. Each regular is one data row: name, usual amount, what they pay and how much a light bag bothers them.
- Done when: an accepted order brings a knock and a bag-for-cash swap through the chain, and a light bag gets a grumble. Nobody knocks without an order. Player 2 sees the door and the customer.

**13. Your price and one line of haggling** (#270, #256). Set your price per gram on the phone. Each regular pays, haggles once, or leaves. Haggling is one choice: hold your price or meet in the middle.
- Done when: a high price gets a haggle, a fair price gets paid, and a silly price sends them away. Their limits come from the data table.

**14. The cash jar** (#258). A sale's cash goes straight into a jar on the shelf, which fills up as you earn. The money itself lives on the server.
- Done when: three sales fill the jar in steps and player 2 sees the same level. A test that adds cash from the player's side is refused.
- **Checkpoint B:** seed to cash in one sitting, sped up through the day-length table if needed. Repeat the first-timer test from Checkpoint A with someone new ([what to look for](../playtest/README.md#checkpoint-b-week-18)).

**15. Weekly rent** (#275). Rent is due every 7 in-game days. The phone reminds you the day before, and you pay from the jar.
- Done when: on day 7 the rent comes out of the jar, and with too little cash a plain eviction screen ends the run. The amount comes from a data table.

**16. End the day: summary, sleep and save** (#230, #265). Lie on the mattress to end the day, at any hour: sleep is how you skip a wait, and when nothing needs doing the mattress shows it ([how](first-ten-minutes.md#nudges-for-a-player-who-stalls), [why](../proposals/opening-days.md)). A summary shows money in and out, bags sold, product left and days to rent, plus a line about the plant when something is wrong with it or it's ready. The game saves and the next morning starts. Saves record changes as they happen, and get two weeks because they must never break (#95).
- Done when: after a day, a sleep and a quit, a fresh start shows the plant, jar, product, name and day exactly as you left them.

**17. Satisfying sounds** (#277). Placeholder sounds for the phone buzz, pouring, snipping, the scale, the knock and counting cash.
- Done when: every core action makes its sound, and the loop played with sound off feels flatter than with it on.

**Week 23, tuning.** Play at normal speed and change only data-table numbers. A target to try: the first sale on day 1, from the stash jar; the first sale from your own harvest within 45 minutes of play; and a first rent that is tight but payable.

### The fun check (week 24)

Three people who have not seen the game play one at a time from a fresh save. Tell them only that rent is due, watch without helping, and stop at the first rent day or after an hour. Then ask: What was the best moment? Where were you bored? Could you tell what the plant needed? Did you want to grow the next one?

It passes when they check on the plant without being told to (before the summary's first plant line), the first sale gets a reaction, and at least two of three want to start a second grow and name bagging or selling among the best moments.

If it fails, fix the selling before anything else: the price, the haggle, the feel of bagging and the sounds. If testers ask for something to spend money on, #259 (one early upgrade) and #276 (a second plant slot) are the first ideas to pull forward.

The [playtest kit](../playtest/README.md) has everything for it: [how to judge each part and what a near miss means](../playtest/fun-check.md), the [words to say](../playtest/running-a-session.md), sheets to print, and [which number each problem points to](../playtest/findings.md#from-a-finding-to-a-number).

### What version one leaves simple on purpose

| In version one | Comes back in |
| --- | --- |
| One strain, with seeds already in the starter kit | The grower's cut (a second strain), version 4 (the rest) |
| No drying or curing: trimmed buds go straight to the scale (a gray-box shortcut) | The grower's cut |
| One plant slot, no upgrades | Version 4 |
| No heat, police, landlord or neighbors; the summary shows money, not heat or close calls | Version 2 |
| Regulars forget yesterday | Version 3 |
| Eviction is a plain end screen; one save, no slots | Version 6 |
| No light switch or timer, no feeding, no loupe, and customers pay the same for any bud | The grower's cut |
| No hands on screen; no other switches, blinds, radio or fridge | Version 5 |

## The grower's cut: what makes it a weed simulator

Decided on 23 December 2026: the demo has to be the perfect weed simulator, and no proper demo is released before it is. [What that means, step by step from seed to sale](../proposals/perfect-weed-simulator.md) gives five tests and the reasons. These eight must-haves are built **after version one's fun check**, so version one stays the early build you and your testers play in private.

About 12 build weeks. The rules for all of them are written and tested in `Plugins/FeloniousSim` and switched off in version one; the weeks are the room side. The sizes are estimates until the first build weeks have been tried in the editor.

| Order | Must-have | Your weeks | Done when |
| --- | --- | --- | --- |
| 1 | Drying on the line, with the stem snap and true wet weight on the scale | 2 | A branch dried by the lamp gives harsh buds, branches hung touching mold, and the scale shows the weight falling as it dries |
| 2 | Curing in jars | 1 | Buds jarred too damp sweat and spoil, and buds cured well are called smoother by a customer |
| 3 | The loupe at harvest | 1 | A tester cuts by the resin heads, and can say why the hairs alone misled them |
| 4 | The bud tells its story: look closely at it, and customers react and pay by quality | 2 | A customer's words let the player name the step that went wrong, and a careful grow sells for clearly more |
| 5 | Feeding, with leaves that answer | 2 | A tester sees burnt tips, holds back, and the next leaves come in clean |
| 6 | Two seed packets: the autoflower and one strain that flowers by light | 1 | A tester can say what each packet promises and which they would plant next |
| 7 | A light switch, the outlet timer and nights that must stay dark | 3 | A plant flowers because the player turned the timer, and a player who breaks its nights sees what that did |
| 8 | A fact pass over every plant line on screen | 0 (Claude) | No line disagrees with the [book check](../research/cannabis-books.md) |

**Tried in the browser, up to 24 December 2026.** Much of the cut was built and played in the [browser prototype](../../Tools/prototype/README.md), in [eight slices](../proposals/perfect-weed-simulator.md#built-and-played-in-the-browser-first). That game is closed now, so these build weeks are where the cut goes on, with the part a browser can't judge: the hands.

**The week has been measured again,** with the eight switched on as the numbers stand: [careful growing pays nothing](../proposals/perfect-weed-simulator.md#measured-first-on-todays-numbers-care-doesnt-pay). The careful grower ends the first week with $104 in place of $171, sells a day later, and is paid the same for cured bud as for bud dried by the lamp. So in the browser must-have 4 is built first, and the same order is recommended for these weeks when they come: 4, 1, 2, 3, 5, then 6 and 7. [How a rules preset lets the eight in without the hallway and police](../proposals/perfect-weed-simulator.md#the-preset-how-the-eight-come-in-alone) is designed and not built.

**Feature 7:** the [broken-nights rule](../proposals/broken-nights.md) is written, tested and merged (design version 2). Measured on the cut's numbers it does nothing yet, and it needs a version 3 for this speed before the timer is built.

**Reached when** the five tests on the proposal page pass: a first-time player names two true things they learned, somebody who has grown the plant marks nothing as wrong, and the careful grower earns clearly more in the week playthrough.

The moved ideas are #17 (drying and curing), #16 (the magnifier), #288 (starter strains, one of them) and feeding. Versions 2 to 6 below keep their themes; version 4's size and the roadmap's dates will be counted again when the cut is planned.

## Later versions

About 44 build weeks in all. Recommended: fold each into the roadmap stage it matches, so the roadmap's dates hold; built straight after version one they move stage 2 to about month 19. Decide at the fun check. Version 2 has its walkthroughs already, [build weeks 27 to 38](../guides/build-weeks/README.md#stage-2-heat-police-and-what-comes-after).

| Version | Theme | Size | Fits with | Done when |
| --- | --- | --- | --- | --- |
| 2 | Someone is watching | about 12 weeks | Stage 2 | A player who gets caught can say what gave them away |
| 3 | Customers who remember | about 8 weeks | Stage 3 | A regular acts differently on day 5 because of day 2 |
| 4 | A better grower | about 10 weeks | Stage 3 and Update 1 | A careful second grow sells for clearly more than a careless first |
| 5 | A room that feels lived in | about 8 weeks | Stage 3 | A tester calls the room "my place" unprompted |
| 6 | Ready to share | about 6 weeks | Stage 4 | A stranger plays to an ending and sends you a note |

- **Version 2, someone is watching:** #272 peephole, #257 window to the street, #271 the landlord, #165 the neighbor (suspicious, nosy, a lookout), #231 smell in the hallway, #14 a small fan, #234 a climbing electric bill, #156 too many visitors, #6 patrols that rise with heat, #217 a first close call as a patrol car slows, #34 an undercover buyer, #273 thirty seconds to hide, #116 the floorboard hiding spot, #274 a warning ending, #287 the trash can be searched, #302 a police flyer, #300 an inspection notice, #299 a broken pipe, #154 a break-in if the lock is cheap, #203 a rival's note, #301 hold a package, and heat and close calls on the day's summary (#230).
- **Version 3, customers who remember:** #101 orders with requested times, #21 complaints and word of mouth, #24 a customer who wants credit, #228 a notebook of who owes what, #69 counting cash note by note, #179 a fake bill, #295 a plus-one, #204 a customer in visible trouble, #133 a bad batch, #297 voicemails, #217 a tutorial through texts, #220 a short goal list, #303 a calendar.
- **Version 4, a better grower:** #266 one shady contact, #294 the delivery driver, #296 a supplier who squeezes, #288 three starter strains, #289 water quality, #290 a pH test kit, #291 topping and training, #292 male plants, #15 pests and mold, #16 a magnifier and harvest timing, #17 drying and curing jars, #13 clones, #293 a grow journal, #276 a second plant slot, #259 upgrades, #206 a skill that grows with practice.
- **Version 5, a room that feels lived in:** #262 hands-on room controls, #279 pull to open, #280 inspect anything, #195 hands visible for every action, #283 footsteps by floor, #264 the street outside, #170 a radio, #168 a fridge and hot plate, #28 posters and clutter, fixing up the studio (#260), #250 a rent increase after new furniture, #282 a mirror, #285 sticky notes, #298 a power outage, #281 candles and a lighter, #284 a flashlight, #201 a friend who drops by, #164 a family member who calls, #108 a legal part-time job.
- **Version 6, ready to share:** #304 two demo endings (plus one for a player who neither moves up nor loses the place, [how they play](../../Data/Story/README.md#how-the-endings-play)), #278 a closing scene, #230 end-of-demo stats, #95 three save slots, #218 three difficulty levels, #104 graphics presets and controller support, #305 a feedback button, #306 a wishlist prompt once the Steam page exists, #307 a hidden secret. Picked on 23 December 2026, on top of these and about 1 week more: [M12, the last tenant was you](../mechanics/12-the-last-tenant-was-you.md).

## Asked for, not started

Wishes written down for later, in the developer's words.

- **26 December 2026:** "You should be able to also walk out of the apartment through the building and unlock your chain lock. Buy a door stopper that'll seal the door as well."
