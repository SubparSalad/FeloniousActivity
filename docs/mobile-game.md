# The browser game as a mobile game

*Version 1, 23 December 2026. Research from the same day; store rules are research, not legal advice.*

| | |
| --- | --- |
| **Fits** | The [browser prototype](../Tools/prototype/README.md), from now on. It started as a test of the PC game's first week. It is now also a phone game of its own, and has to play like one |
| **What exists** | This page, and step 1 of [the build order](#the-build-order): the goal strip. The prototype already had the shape of a phone game: upright, one thumb, four big tabs, saves, sounds, a summary that ends each day |
| **What doesn't** | Steps 2 to 6 |
| **Not here** | The Unreal demo. It keeps its quiet room: no goal strip, no pop-ups ([achievements](achievements.md#when-you-see-one)). Nothing on this page changes it |

## The short version

The game already looks like a phone game. It doesn't yet *play* like one: you can't see your money or your goal while you play, nothing tells a new player what to do for the first minute, nothing happens between visits, and nothing asks you back tomorrow. The plan fixes those four first, in that order, and leaves out everything that sells something. The rules of the simulation stay the real ones, and the cannabis facts stay true to [the books](research/cannabis-books.md).

## What phone games do today

| What the numbers say | Where from | What it means here |
| --- | --- | --- |
| A typical sitting lasts 3 to 3.5 minutes. The best tenth of games reach 8. Players come back 4 to 6 times a day | GameAnalytics' 2026 report on 16,262 games, as told by [Innovecs](https://www.innovecsgames.com/blog/mobile-game-retention-benchmarks/) | One game day takes a little over 9 minutes of play. That is one long sitting. A day has to be worth leaving halfway and easy to pick up again |
| Idle games do better: sittings near 8 minutes, 5.3 a day | [GameAnalytics](https://www.gameanalytics.com/blog/how-to-keep-players-engaged-and-coming-back-to-your-idle-game) | A slow game about waiting for a plant is the right kind of game for a phone |
| Of 100 new players, 22 come back the next day, 4 after a week, fewer than 1 after a month. For the best tenth: 40, 12 and 4 | [GameAnalytics' 2026 report](https://investgame.net/wp-content/uploads/2026/01/2026-01-20-Mobile_retention_benchmarks_2026.pdf) | Most of the work is the first day |
| Players leave if the game hasn't shown its worth in the first 5 to 15 minutes | Same report | The first sale has to come inside the first sitting. Today the first text comes after 2.5 minutes and the first customer after 7.5 (the middle of 200 runs, range 6.9 to 8.8): too late for a short sitting |
| Start playing at once. No menus first. Teach one step at a time, by doing. Ask for nothing until the player knows the game | [Apple's advice for game makers](https://developer.apple.com/app-store/onboarding-for-games/) | Today a new player meets a menu of four buttons, then a silent room. The first hint comes after 60 seconds |
| Give a goal beyond the tutorial by day two or three, and a reason to come back tomorrow that belongs to the daily loop | Innovecs, above | Rent is the goal. It's only shown at bedtime |

## What fits, and what the player gets

Start from what the player does, feels and risks: **you check in on a plant and a phone, a few minutes at a time, and every visit moves you toward rent.**

| Phone-game habit | Fits? | Here it becomes |
| --- | --- | --- |
| The goal and the money always in sight | **Yes, first** | A strip across the top: the one thing to do next, and the jar against the rent with the days left |
| The first minute teaches by playing | **Yes, first** | One tap on the title, and the strip leads through closet, soil, seed, jar, phone, scale and door, lighting up the thing to tap. Everything can still be done out of order |
| Quick, juicy feedback | **Yes** | Cash flies from the door into the strip and the number counts up. A finished step ticks off with a sound and a buzz. A new plant stage gets a moment of its own |
| Goals that are always in sight | **Yes** | A list of jobs after the first steps, taken from the [achievements](achievements.md) already designed for version one, such as *To the Gram* and *From Scratch* |
| Collections | **Yes, small** | A sticker book of those jobs, and a page for every product name you made up, with its best batch |
| A reason to come back each day | **Yes** | The phone is the hook, and it is already in the fiction: texts that arrived while you were out, once per real day, and a line at bedtime about what tomorrow brings. A streak that never punishes a missed day |
| Things keep growing while you're away | **Yes, one night** | You go to bed, close the game, and it's morning when you come back: the card shows what grew ([the choice](#while-youre-away)) |
| Short sittings | **Yes, test first** | Try a 10-minute day with the Sandbox's day slider (6 minutes from waking to night, instead of 9) before changing any number. Leaving mid-day already loses nothing |
| Upgrades and unlocks | **Later** | They arrive with the demo's later versions (a better lamp, a second pot). When they exist, the next one always shows, locked, with its price |
| A run that's still there tomorrow, and an icon on the home screen | **Your choice** | An iPhone forgets the run when the browser closes, because the game lives inside another site's page. Its own web address would fix that and allow "Add to Home Screen". That makes the game public |

## What stays out

| Left out | Why |
| --- | --- |
| Ads, purchases, paid currency, loot boxes | How the game earns money is your choice. Nothing is built until you choose ([options](#how-it-could-earn-money)) |
| Energy bars and timers that stop you playing | They exist to sell the skip. Without a shop they're only friction |
| Notifications | A browser game can only send them once it's on the home screen, and asking early is the thing Apple says not to do |
| Leaderboards, guilds, chat | They need accounts and a server, and the game is played alone |
| Limited-time events | They need somebody running them every week |
| Starting over for a bonus ("prestige") | Losing the flat and starting again is already the game's own version of it |
| Helpers that play for you | Crew belongs to the PC game's later versions |
| Hints that read the plant for you | Reading the plant is the skill. The strip never says "water now" after the first time |
| Any reward for using drugs, and any real-world how-to | [Content rules](content-rules.md), and Google's store rule below |

## The build order

One small step per pull request, most noticeable first. Steps 1 to 3 only change what the page shows. Steps 4 to 6 change rules, so each gets a review and the balance sweep before it merges.

| | Step | Done when |
| --- | --- | --- |
| 1 | **The goal strip** and the guided first minute. *Built* | A new player reaches the first sale without reading anything but the strip, and the jar and the rent are on screen all day |
| 2 | **Juice** on cash, finished steps, sealed bags and plant stages. *Built* | A sale feels like a payday with the sound off |
| 3 | **Tomorrow, at bedtime** and a welcome back in the morning. *Built* | The summary says how the plant stands, when the knocks start and what the rent still needs, and the morning shows what grew overnight |
| 4 | **Jobs and the sticker book** | The game counts the version-one achievements, the save keeps them, and old saves still open |
| 5 | **Texts while you were out** and the streak | After a real day away, one regular has written. Computed: how much easier rent gets |
| 6 | **A shorter day and an earlier first customer**, if the slider test says so | Numbers in the tables, for the browser game only. The first sale lands inside 4 minutes |

**How each step is built.** The page shows and the game core decides, as now. The strip works out its line from what the game already reports, so step 1 saves nothing new and every saved run keeps working. A switch in Settings (Controls, Goal strip) turns it off, which gives back the quiet room for testing the PC feel. A playtest report doesn't say yet whether the strip was on, so write it on the sheet.

**Why the summary doesn't say who is coming tomorrow.** The first plan said it would. But a customer texts and visits on the same day (`OrderTextFirstHour` and `VisitFirstHour` in `DT_GameRules`), and over 558 simulated nights nobody was ever booked for the next day at bedtime. Customers who book a day ahead would be a stronger reason to come back. That's a change of rules, so it belongs with steps 5 and 6 and the balance sweep.

**Assumptions.** A phone player wants direction more than mystery in the first minute. Showing the jar's total all day doesn't spoil counting it by hand, which stays. Both are guesses until somebody new plays it.

## While you're away

**Chosen on 23 December 2026: the night passes while you're away.** However long you stay away, one night passes and no more, and leaving in the middle of a day stops the clock. The two ways, as they were weighed:

**What happens while you're away?** In most phone farming games the crops grow on the real clock. This plant needs water and a lamp at the right height every day, as the books say a plant in a pot does, so a plant left alone for real hours would wilt or the game would have to pretend somebody cared for it.

| Way | What you'd feel | Cost |
| --- | --- | --- |
| **The night passes while you're away** (chosen) | You play a day, go to bed, close the game. Next time, it's morning: the plant is taller, the phone has texts | Small. Almost only what the page shows. The tense week stays as it is |
| **The real clock** | The plant grows by the hour whether you play or not, and you drop in to water, bag and sell | A new set of rules and a new balance for watering, orders and rent. It becomes a calmer game, and a different one from the PC demo |

## After the fortnight

*Design version 1, 23 December 2026. Nothing here is built. It assumes the [grow cycle's eight slices](proposals/perfect-weed-simulator.md#built-and-played-in-the-browser-first) exist: prices that follow the bud, the line, the jars, two packets, the timer, seeds by text, and a result card after the second rent with a **Keep playing** button. This part is what that button leads to. It stays in the one room.*

### Measured first: buyers run out before seeds do

A careful and a careless robot player each played the browser's own game core 200 times for 56 days on today's version-one rules. The full tables and the scripts are in the project's files, under `past-week-two/`.

| | Careful | Careless |
| --- | --- | --- |
| **With the packet's three seeds:** last plant cut | day 12 | day 12 |
| Last bag sold | day 19 | day 12 (12 to 17) |
| Nothing left to do from | day 20 | day 13 (13 to 18) |
| Evicted | day 35 (28 to 35) | day 21 |
| **With seeds that never run out, weeks 2 to 8:** taken in a week | $214 | $204 |
| Left after rent, each week | $44 | $44 |
| Harvested in a week | about 40 g | 22 g |
| Unsold on day 56 | 134 g | 17 g |
| Days a week with nothing to do | 3 to 4 | 4 to 5 |
| Crumbs no order fits, on day 28 | 7.4 g | 6.5 g |

Three things follow, and they set the order of everything below.

1. **Seeds by text keep the run alive and change nothing else.** A careful grower already grows twice what three regulars buy. Lenny spends $143.60 of his $170 a week, Kai $35 of $60, Nadia $35 of $80. With every budget ten times larger a week takes $262; with every regular ordering twice as often, $249; with both, $356. So more bud, a second pot or a bigger lamp earn nothing until there are more buyers.
2. **Nothing is within reach on $44 a week.** Bought in order with the next rent always kept back, and seeds at $12, the careful player reaches the 200-watt lamp on day 111 and the careless one waits for the 100-watt lamp until day 82.
3. **The referral rule that exists can't carry it as it is.** It needs the whole trust system on, and it rolls dice. Switched on, the first friend buys on day 40, in 73 of 100 careful runs, and a week takes $33 more. Careless players take $18 *less*, and 7 of 100 lose the flat, because trust brings its other rules with it.

### What the player does, feels and risks

**Your name gets around. Every week there is one thing you're saving for, and every step up gives the room a new way to answer back.**

- **Does:** serves a growing book of regulars who each like something different, keeps two grows going to have the right jar for each, and chooses what the jar buys next.
- **Feels:** the phone filling with people who were told about you, and the closet turning into a grow room. Getting better shows: this fortnight's card beats your own best.
- **Risks:** rent never stops, and a bigger grow has troubles a one-pot grower never met: a jar going stale, damp air, a male among the seeds, a smell in the hallway. The first time each one bites it costs smell or money, never the run.

### What holds phone players past the first weeks

| What the sources say | Where from | Here |
| --- | --- | --- |
| Growing stronger, through upgrades that get dearer, so the player has to plan what to buy | [GameAnalytics on idle games](https://www.gameanalytics.com/blog/how-to-keep-players-engaged-and-coming-back-to-your-idle-game) | **The catalog:** one thing to save for, always on show with its price |
| New goals brought in a layer at a time, and the pleasure of finding out how a new part works | [GameAnalytics on games played for years](https://www.gameanalytics.com/blog/exploring-motivation-people-play-games-years) | Each step up switches on **one** new rule, a few mornings later. The nine specials are those rules |
| Collecting, and finishing every page | Same | The sticker book of step 4, a page per product name, the journal's records, and a book of regulars |
| Making something that is yours | Same | Your names on the jars, and a journal that is the story of your grows |
| Big goals cut into small steps with the next milestone in sight | [Google Play on games that retain](https://medium.com/googleplaydev/understanding-games-that-retain-1847b16c86a7) | The strip shows the next parcel beside the jar and the rent. The last line of the catalog is the far goal |
| Daily rewards, timed events, guilds | The idle-games page above | Still out, for the reasons in [What stays out](#what-stays-out). The parcel that comes tomorrow is the daily reason, and it belongs to the game |

### Four small parts

**The block grows who buys, the catalog grows what you can make, the room answers each step up, and the record shows you getting better.** All four rest on one mechanism. The grow cycle lets a table row into play when its version is low enough or its slice is on the preset's list. This adds one more place to look: **the run's own list of slices.** One function already answers "is this row in play" everywhere, so a special is what the grow cycle said it would be: one more slice name. A slice gets on a run's list in only two ways, and neither is luck: a parcel arrives, or a set number of mornings pass after another slice came on.

**1. The block.** From the morning after the first result card, every third sale to a regular that was fair (full weight, at a price they took without walking) sends that regular's friend, for certain: a new adult regular texts for the first time. At most one new number a week. It doesn't use trust, so it brings no credit, no fake bills and nobody who is watching. Each new regular has a budget and a scent of their own, so every new number raises what a week can take and asks a new question: which jar for whom. TBD-BLOCK

**2. The catalog.** The phone gets a second page. It lists what you can buy now: seeds stay with Plumber by text, everything else is a `DT_Equipment` row at the price it already has. Under the list is one greyed line and never more: the next parcel and its price. Parcels come in one fixed order, and the next shows once the last has arrived.

- **Ordered tonight, on the doormat in the morning.** The bedtime card says a parcel is coming, which is tomorrow's reason to come back.
- Once this week's rent is in the jar, the strip shows the next parcel beside it. The catalog warns once when an order would leave less than the rent due within two days. Buying anyway is the player's own risk.
- **The last greyed line is moving up:** Mr. Pruitt's cousin's rooms, for the sum the story already names (`MovingUpSavingsUSD`). So the far goal is one more thing to save for, and it can't be reached by sitting on the jar and buying nothing.

**3. The room answers.** A step up brings its trouble with it, a set number of mornings later, and never two new rules on one morning. The trouble comes from the size of the grow, not from buying its cure: the fan and the filter appear in the catalog when their trouble does, and leaving them unbought doesn't switch the trouble off.

**4. The record.** The result card comes back every 14 days and compares the fortnight with your own best: the heaviest plant, the best price per gram, the most regulars served, rents paid in a row. It needs no parcel. The journal (special S8, a notebook from the catalog) adds the page behind each number: what you did to each grow and what came of it. **Each card is also a bookmark:** a run that loses the flat can go back to its last card.

### Each step up, and how the room answers

**The order is my recommendation and an assumption: you haven't picked any specials, and any line can be moved or dropped.** It follows three rules. Buyers come before more bud. The cheapest thing comes first. A rule that takes something away arrives only after the thing that makes it fair.

| Step up | How you get it | What it's for | How the room answers, mornings later | What you do about it |
| --- | --- | --- | --- | --- |
| **The block** | Fair sales, from the first card on | The only thing that raises what a week can take | With the second new regular, **tastes (S9)**: regulars pay more for the scent they like, and say so. Then **old jars fade (S7)**. Then **the damp bag (S6)**: the bag no longer refuses damp buds | The right jar for each regular. Sell the old jar first. Bag it damp for a heavier bag tonight, and find out |
| **Rolling papers,** $3 | Parcel 1 | Crumbs and spare bud leave by the piece, for a regular's change | Nothing | |
| **A notebook** | Parcel 2 | **The journal (S8)** | Nothing | |
| **The tent and a second pot,** $85 | Parcel 3 | Two packets growing at once, so a jar for each taste. Fills the empty days. Doubles what a careless grower has to sell | **Air (S3):** damp, still air rots buds. Then **bag seed (S2):** Plumber sends a few free seeds found in a bag, and half are male | A clip fan, $18, and a meter, $11. Find the male and pull it before it seeds the pot beside it |
| **The 100-watt lamp,** $110 | Parcel 4 | Heavier, denser harvests | **Smell (S4):** a neighbor notices, first as a note under the door | The filter kit, $70 |
| **Soft ties,** then **the 200-watt lamp,** $190 | Parcels 5 and 6 | **Bending (S5):** a tall plant tied down to fit under a stronger lamp | Nothing: bending is the skill | |
| **Moving up** | The last line | The ending | Plumber's "then you and me talk", and a card that says this room is done and where the story goes on. **Keep playing** still works | |

After the last line nothing new comes, and the card says so: the room is complete, and what is left is your own records. The first cheap things to add then are the third packet, measured the way the second was, and more regulars.

### The slices

One pull request each, in this order, each playable alone in the browser. Rules are plain C++ in the simulation with tests, numbers are table columns, and the page only shows. "Target" is what the month has to measure before the slice counts as done, with the same robot players each time. Numbers in targets that aren't measurements are assumptions to tune.

| | Slice | Rules | Data | The save keeps | Target, measured |
| --- | --- | --- | --- | --- | --- |
| B1 | **The block** | New, small: the run's own slices, and a referral by counted fair sales with trust off. The simulation has referrals; they need trust and dice today | New adult regulars in `DT_Customers`, each `ReferredBy` one before them, with no credit and no fake bills. Their lines in `DT_PhoneLines`. Two numbers on the preset: fair sales per referral, days between new numbers | The run's slices, fair sales counted per regular, who has sent whom | TBD-B1 |
| B2 | **The catalog and the first parcel** | New: catalog rows, orders, the parcel, the warning. On: pre-rolls, with a recipe that takes any bud on this preset. The simulation has pre-rolls; the browser's game core doesn't call them yet | `DT_Unlocks` gets the catalog's rows and three columns: the order, the slice a row adds, the mornings it waits. `RollingPapers_50`. The page's own timings in `tuning.csv` | Open orders, parcels arrived, pre-rolls | No crumbs over 1 g left unsellable on day 28 (today 7.4 g). Pre-rolls add at least $25 a week for the careful player and never pay more per gram than a bag. No order leaves a run short of rent without the warning having shown |
| B3 | **The journal, the card every fortnight, and the bookmark** (S8) | New: the journal writes from the event list. The card repeats every `DemoLengthDays`. A second saved game at each card | A notebook row in `DT_Equipment`. `DT_TrackedStats` rows marked for the card | Journal pages, the best of each record, the bookmark | Every line on the card is true over 200 random fortnights. A careful player beats their own first fortnight on at least one record in 80 of 100 runs. A run sent back to its bookmark plays on exactly as a run saved there |
| B4 | **Tastes** (S9) | What a regular pays leans on their own scent and their weights for strength, smell and look. The wrong jar pays the usual, never less | `PreferredScent` and the three weights are in the rows already. New remarks in `DT_Barks` | Nothing new | The right jar for each regular takes at least a tenth more over a fortnight than the oldest jar first |
| B5 | **A second pot** (S1) | The core's one pot becomes a list of pots, and everything a pot does takes "which pot". Its own short spec first: where the pots stand, and how one lamp serves two heights (recommended: the shorter plant stands on the parcel's box) | `PlantSlots` on `GrowTent_2x4`, `Pot_11L` | Each pot's plant, as the one pot is kept today | Days with nothing to do fall from 3 or 4 a week to at most 1. With six or more regulars, the pot pays for itself within two harvests for the careless player. Neither plant burns or stretches only because the other is taller |
| B6 | **Old jars fade** (S7) | Strength and smell slide with a jar's age once the cure has done its work | New columns in `DT_PlantRules` | Each jar's age (kept already) | A jar loses nothing in its first week and no more than a fifth of its price per week after. Jars held for a month always take less than selling steadily |
| B7 | **The damp bag** (S6) | Bagging damp is allowed, weighs more, and can mold in the bag | The damp limits in `DT_PlantRules` | Each bag's damp | The damp bag takes more tonight and less over the fortnight in 95 of 100 runs. The first moldy bag costs a remark and a refund, not the regular |
| B8 | **Air** (S3) | On: the room's air and rot, without the grow room's other troubles (mites, mildew, root rot, pH). The fan and the meter go on sale | `Fan_Clip`, `Meter_ThermoHygro`, a rot-only row in `DT_GrowRoomRules` | The room's air, the fan's switch | A plant in flower beside wet branches in a closed room meets rot weather at least one night in three. With the fan, never. The first rot costs a branch, not the harvest |
| B9 | **Bag seed and the male** (S2) | On: a seed's sex. A male left in flower seeds the pot beside it. Plumber's gift by text | `Bagseed` in `DT_Seeds` (half female, and it flowers by the timer), `DT_GeneticsRules` | Each plant's sex, rolled when the seed goes in and kept | A male pulled the day its flowers show costs nothing but the pot's time. Left two more days it costs about a third of the other harvest's price. Over a month bag seed beats bought seed only for the player who checks |
| B10 | **The 100-watt lamp and the neighbor** (S4) | On: smell from the plants and the line. New: one neighbor, whose notice costs money and never the flat. A thin slice of version 2, with its own short spec first | `Lamp_SP100`, `Exhaust_FilterKit`, one neighbor's row and lines | What the neighbor has noticed | The lamp pays for itself in two or three harvests once the block can buy the extra. Under it, a flowering plant with no filter is noticed within a week. With the filter, never |
| B11 | **Bending and the 200-watt lamp** (S5) | New: a stem tied down grows sideways. Its own short spec first | `Lamp_SP200`, a ties row in `DT_Equipment`, columns in `DT_PlantRules` | Each tie | A tied plant under the big lamp gives at least 15 percent more than one that grew into it. A careless tie snaps one branch |

**What has to be in first.** The grow cycle's slice 1 (the preset's slices, and prices that follow the bud) before B1. Its slice 6 (two packets, the timer) before B4 and B5 mean anything. Its slice 8 (the result card) before B3. Holding Add at the scale before B5, or two harvests are twice 197 taps.

**Files.** Every slice touches the same three places, so they are built one after another, not side by side: the simulation (`Plugins/FeloniousSim`: `RegularsModel` for B1, a new small `LadderModel` from B2 on, then the model each rule lives in), the game core (`Tools/prototype/core`), and the page (`Tools/prototype/web`: `phone.js` for the catalog, `door.js` for the parcel, `goals.js` for the strip, `cards.js` and `morning.js` for the cards, `closet.js` and `plant.js` from B5 on). Each adds its commands to `interface.md`, a saved game to `build/old-saves`, a check to `Tools/test-prototype.sh`, and its measurement to the kept sweep. The words, the regulars' rows and the drawings can be made beside the code.

**The whole month, measured.** A month of play is taken as days 15 to 70: eight more rents. That is an assumption of two game days per real day, from sittings of 3 to 8 minutes, 4 to 6 times a day. TBD-MONTH

### Failure, saves, debug and links

- **Goes in:** what the player orders, which pot gets which seed, which jar goes to which regular, when a jar is sold. **Comes out:** grams, the report card's marks, the regulars' words, cash, new numbers on the phone, the next parcel, and the records.
- **Ways to fail, mildest first:** a parcel that leaves the jar short before rent (warned once); a jar gone stale; a moldy bag; a rotten branch; a seeded harvest; a note under the door; a missed rent. A missed rent still loses the flat. After the first card the run can go back to its last card, so the most it costs is a fortnight. **What a new run keeps:** the sticker book, the journal and the pages for your product names. Nothing that makes it easier, so it is not "starting over for a bonus".
- **Saves:** a slice only ever gets added to the run's list, so an old save opens as a run with an empty list and plays as it did. A run that passed the result card before B1 exists gets the block the next morning. Every chance in this part (a seed's sex) is rolled once and saved, so reopening the page never rolls it again. Each slice adds a saved game from before it to the old-saves check.
- **Debug:** the Sandbox's "Jump to" list gets: the morning after the result card, a new regular's first text, a parcel on the doormat, each answer on its first morning, two plants in flower, a jar past its best, the last line of the catalog. A Sandbox switch puts every slice on at once, to test rules together. A run started from the Sandbox writes no stickers and no records. The Unreal debug room gets the same as `fa.` commands when these rules reach Unreal, which is not now.
- **Links:** the [grow cycle](proposals/perfect-weed-simulator.md#one-grow-as-it-plays) (the preset's slices, the stations, the result card), steps 4 and 5 above (the sticker book, texts while you were out), [achievements](achievements.md), and [version 2](one-room-demo.md) for the neighbor. Pre-rolls are sold, never used, and every new regular is an adult ([content rules](content-rules.md)).

### Assumptions, yours to reverse

1. **The order,** and that all nine specials are in. Dropping one is deleting its row.
2. **Parcels come one at a time, in one order.** The other way, a shop with everything on sale from day 15, is simpler to build and reads as a price list, not a road.
3. **Each card is a bookmark.** The hard way, where a lost flat in week six means day 1 again, is how the first fortnight plays and stays so.
4. **Moving up is the catalog's last line,** an ending you can play past.
5. **New regulars are certain, not lucky:** every third fair sale, one new number a week at most.
6. **Two game days per real day** is the pace everything above is spread over.

### Ways not taken

- **The power bill.** The row exists (`Electricity`, version 2). Even burning all day and night, the 100-watt lamp would add $3.06 a week, while the row's baseline of 10 kWh a day costs $12.74 a week and has nothing to do with growing. A rule that small isn't worth its line on the summary here. It belongs with version 2, where a jump in the bill is something a watcher can see.
- **Deeds that open a rule** ("keep a jar ten days", "a day with more orders than bud"). The first draft had them. Played against, each could be farmed, missed for ever or left to luck, and one missed deed hid the rest of the game. A set number of mornings can't be gamed and never sticks.
- **Trust switched on for referrals.** Measured above: it helps the careful player a little and costs the careless one the flat.

### How this part was checked

TBD-CHECKED

## How it could earn money

Nothing here is built. Each store account costs money too (Apple $99 a year, Google $25 once), so none is opened without your yes.

- **Nothing: it's the advert.** Free, with a link to wishlist the PC game. Cheapest, and no store or ad rule applies.
- **Pay once.** A free first week, then one price for the rest. No ads, and it suits a game about a tense week.
- **Ads you choose to watch**, for a small in-game favour. The usual choice for idle games, worth 10 to 30 percent on top of purchases ([Adjust](https://www.adjust.com/blog/how-to-make-an-idle-game)). Ad networks restrict drug themes, so this needs its own check first.
- **Looks only.** Jars, lamps and room colours for sale, never an advantage.

## What the phone stores allow

| Store | What its rules say today | What that means |
| --- | --- | --- |
| **Apple** | No apps that "encourage consumption of tobacco and vape products, illegal drugs, or excessive amounts of alcohol". No "facilitating the sale of controlled substances", except licensed pharmacies and legal dispensaries ([guideline 1.4.3](https://developer.apple.com/app-store/review/guidelines/)) | A game isn't a shop, so the second part doesn't apply. The first is why drug use must never be rewarded, which is already a content rule. *Weed Inc: Idle Tycoon* is on sale there, rated 18+, updated this month ([listing](https://apps.apple.com/us/app/-/id1355866764)). Apple did remove *Weed Firm* in 2014 |
| **Google Play** | No apps that "facilitate the sale of marijuana or marijuana products, regardless of legality"; the examples are real ordering and delivery ([policy](https://support.google.com/googleplay/android-developer/answer/9878810)). The illegal-activities rule also lists "instructions for growing or manufacturing illegal drugs" ([policy](https://support.google.com/googleplay/android-developer/answer/9878877)) | Games aren't named. *Hempire* is on sale there, rated 18+ for drugs, with over 10 million downloads ([listing](https://play.google.com/store/apps/details?id=ca.lbcstudios.hempire)). The line to watch is growing instructions: this game is true to real growing books, so it has to stay a game and never read like a manual |

**So:** a store version looks possible on both, as an adults-only game, and other growing games live there today. It isn't safe: Apple has pulled one before, and both stores decide case by case. The browser needs nobody's approval, which makes it the place to start.

## Links

- Rules and data: the [prototype's README](../Tools/prototype/README.md) and [how its parts talk](../Tools/prototype/interface.md)
- The first week it was built to test: [one-room demo](one-room-demo.md), [first ten minutes](first-ten-minutes.md)
- Stores and ratings for the PC game: [age ratings and store rules](research/age-ratings-and-stores.md)
