# The browser game as a mobile game

*Version 2, 23 December 2026: adds [After the fortnight](#after-the-fortnight). Research from the same day; store rules are research, not legal advice.*

| | |
| --- | --- |
| **Fits** | The [browser prototype](../Tools/prototype/README.md), from now on. It started as a test of the PC game's first week. It is now also a phone game of its own, and has to play like one |
| **What exists** | This page, and steps 1 to 4 of [the build order](#the-build-order): the goal strip, the rewards, tomorrow at bedtime, and the jobs with the sticker book. The prototype already had the shape of a phone game: upright, one thumb, four big tabs, saves, sounds, a summary that ends each day |
| **What doesn't** | Steps 5 and 6 |
| **Not here** | The Unreal demo. It keeps its quiet room: no goal strip, no pop-ups ([achievements](achievements.md#when-you-see-one)). Nothing on this page changes it |

## The short version

The game already looks like a phone game. It doesn't yet *play* like one: you can't see your money or your goal while you play, nothing tells a new player what to do for the first minute, nothing happens between visits, and nothing asks you back tomorrow. The plan fixes those four first, in that order, and leaves out everything that sells something. The rules of the simulation stay the real ones, and the cannabis facts stay true to [the books](research/cannabis-books.md).

What keeps a player once the first two weeks are over is its own part, further down: [After the fortnight](#after-the-fortnight). Measured, a run doesn't run out of seeds so much as buyers, so that part grows the list of regulars first and puts gear on sale when the phone can pay for it.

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
| Upgrades and unlocks | **Yes, after the fortnight** | A catalog on the phone, with the next thing always on show, greyed, with its price. Each step up switches on one of the grower's cut's specials ([After the fortnight](#after-the-fortnight)) |
| A run that's still there tomorrow, and an icon on the home screen | **Your choice** | An iPhone forgets the run when the browser closes, because the game lives inside another site's page. Its own web address would fix that and allow "Add to Home Screen". That makes the game public |

## What stays out

| Left out | Why |
| --- | --- |
| Ads, purchases, paid currency, loot boxes | How the game earns money is your choice. Nothing is built until you choose ([options](#how-it-could-earn-money)) |
| Energy bars and timers that stop you playing | They exist to sell the skip. Without a shop that takes real money they're only friction |
| Notifications | A browser game can only send them once it's on the home screen, and asking early is the thing Apple says not to do |
| Leaderboards, guilds, chat | They need accounts and a server, and the game is played alone |
| Limited-time events | They need somebody running them every week |
| Starting over for a bonus ("prestige") | Losing the flat and starting again is already the game's own version of it, and a new run keeps nothing that makes it easier |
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
| 4 | **Jobs and the sticker book**. *Built* | The game counts the version-one achievements, the save keeps them, and old saves still open |
| 5 | **Texts while you were out** and the streak. *Built* | After a real day away, one regular has written. Computed: how much easier rent gets |
| 6 | **A shorter day and an earlier first customer**, if the slider test says so | Numbers in the tables, for the browser game only. The first sale lands inside 4 minutes |

**How each step is built.** The page shows and the game core decides, as now. The strip works out its line from what the game already reports, so step 1 saves nothing new and every saved run keeps working. A switch in Settings (Controls, Goal strip) turns it off, which gives back the quiet room for testing the PC feel. A playtest report doesn't say yet whether the strip was on, so write it on the sheet.

**How the sticker book works.** The twelve jobs are version one's rows in `DT_Achievements`, counted by the game core (`core/Stickers.cpp`), so a count is the same for every player of the same run. A star and a count on the goal strip open the book, and so does the pause menu. A sticker goes in when the day ends, on the summary card, and gives nothing. The book stays on the device through New run and losing the flat, and travels inside a copied save. A save from before the book keeps opening and gets what it can prove: sales, harvests, the product's name and rents paid. The page keeps those even when a New run or a pasted save takes the old save's place. A damaged book is put aside and recovered from the save where it can be, and a book from a newer page is left alone. A Sandbox run with changed numbers earns nothing. A name's best batch is its heaviest harvest, because version one shows no grade.

**Why the summary doesn't say who is coming tomorrow.** The first plan said it would. But a customer texts and visits on the same day (`OrderTextFirstHour` and `VisitFirstHour` in `DT_GameRules`), and over 558 simulated nights nobody was ever booked for the next day at bedtime. Customers who book a day ahead would be a stronger reason to come back. That's a change of rules, so it belongs with steps 5 and 6 and the balance sweep.

**Assumptions.** A phone player wants direction more than mystery in the first minute. Showing the jar's total all day doesn't spoil counting it by hand, which stays. Both are guesses until somebody new plays it.

## While you're away

**Chosen on 23 December 2026: the night passes while you're away.** However long you stay away, one night passes and no more, and leaving in the middle of a day stops the clock. The two ways, as they were weighed:

**What happens while you're away?** In most phone farming games the crops grow on the real clock. This plant needs water and a lamp at the right height every day, as the books say a plant in a pot does, so a plant left alone for real hours would wilt or the game would have to pretend somebody cared for it.

| Way | What you'd feel | Cost |
| --- | --- | --- |
| **The night passes while you're away** (chosen) | You play a day, go to bed, close the game. Next time, it's morning: the plant is taller, the phone has texts | Small. Almost only what the page shows. The tense week stays as it is |
| **The real clock** | The plant grows by the hour whether you play or not, and you drop in to water, bag and sell | A new set of rules and a new balance for watering, orders and rent. It becomes a calmer game, and a different one from the PC demo |

### Texts while you were out

Come back after a day and a regular has written. It's the next order that was coming that day anyway, arriving at once instead of late in the morning, with its knock at the same hour and as long as ever to answer. If nobody was going to order, somebody with nothing open says hello. There is at most one a real day (`AwayTextHours`, 20, so an evening player gets one though the hour drifts) and one a game day, and none before you're up.

The streak is a count of the days you've dropped in, on the morning card. It only goes up, and it pays nothing.

**Computed: rent gets no easier.** `bash Tools/balance-sweep.sh --comes-back --weeks 500` plays every simulated player back after a day before every game morning. None of 4,000 weeks ended differently, at $160 or at $200.

Because the text and the count are worth nothing, setting the phone's clock gains nothing. **Assumption:** a text that is sometimes only a hello is still worth coming back for. Watch for it when somebody new plays.

## After the fortnight

*Design version 1, 23 December 2026. Nothing here is built. It is for the browser game only: the Unreal demo's versions keep their order, which is decided at the fun check. It assumes the [grow cycle's eight slices](proposals/perfect-weed-simulator.md#built-and-played-in-the-browser-first) exist: prices that follow the bud, the line, the jars, two packets, the timer, seeds by text, and a result card after the second rent with a **Keep playing** button. This part is what that button leads to. It stays in the one room.*

### Measured first: what a run is short of

Two robot players, a careful one and a careless one, played the browser's own game core on today's version-one rules: 200 runs each for 56 days, then 100 runs each for 70 days with new regulars added to the customer table. They accept every order they can fill, ask one price and never miss a knock. The full tables and the scripts are in the project's files, under `past-week-two/`.

| | Careful | Careless |
| --- | --- | --- |
| **With the packet's three seeds:** last plant cut | day 12 | day 12 |
| Last bag sold | day 19 | day 12 (12 to 17) |
| Nothing left to do from | day 20 | day 13 (13 to 18) |
| Evicted | day 35 (28 to 35) | day 21 |
| **With seeds that never run out, weeks 2 to 8:** taken in a week | $214 | $204 |
| Left after rent, each week | $44, about $20 once seeds cost $12 | the same |
| Harvested in a week | about 40 g | 22 g |
| Unsold on day 56 | 134 g | 17 g |
| Days a week with nothing to do | 3 to 4 | 4 to 5 |
| Crumbs no order fits, on day 28 | 7.4 g | 6.5 g |

| New regulars, one a week from day 17 | none | 1 | 2 | 3 | 4 to 6 |
| --- | --- | --- | --- | --- | --- |
| Careful: taken a week, weeks 5 to 9 | $204 | $239 | $274 | $408 to $475 | $341 to $545 |
| Careful: what stops it | budgets, and how often they order | the same | the same | the same | more and more, the bud running out |
| Careless: taken a week | $204 | $204 to $207 | the same | the same | the same |

Five things follow, and they set the order of everything below.

1. **Seeds by text keep the run alive and change nothing else.** The two players take the same money for opposite reasons. The careful one grows twice what three regulars buy: Lenny spends $143.60 of his $170 a week, Kai $35 of $60, Nadia $35 of $80, and even with every budget ten times larger and every regular ordering twice as often a week takes $356. The careless one sells every gram: 22 g a week is all there is.
2. **New regulars double a careful week and do nothing for a careless one.** Three more take a careful week from $204 to $408. The careless player gets the same texts and can't fill them: texts nobody fills rise from 4 a week to 35.
3. **So gear pays only once both are there.** One pot carries a careful player to about $370 a week, which the fourth new regular passes. A second pot before then grows bud nobody buys and doubles the seed bill.
4. **Prices alone can't pace it.** With two new regulars the careful robot buys four parcels in five days and the last by day 34. The careless one, whose gear adds nothing in today's core, reaches the 100-watt lamp on day 89. With its harvest doubled, as a stand-in for a second pot, it has everything by day 40.
5. **The referral rule that exists can't carry it as it is.** It needs the whole trust system on, and it rolls dice. Switched on with Nadia's friend, the first new buyer comes on day 40, in 73 of 100 careful runs, and a week takes $33 more. Careless players take $18 less, and 7 of 100 lose the flat, because trust brings its other rules with it.

### What the player does, feels and risks

**Your name gets around. Every week somebody new texts, there is one thing you're saving for, and every step up gives the room a new way to answer back.**

- **Does:** serves a growing list of regulars who each like something different, keeps two grows going to have the right jar for each, and chooses what the jar buys: the next step up, the cure for the last one, or nothing yet.
- **Feels:** the phone filling with people who were told about you, and the closet turning into a grow room. Getting better shows: this fortnight's card beats your own best.
- **Risks:** rent never stops, and a bigger grow has troubles a one-pot grower never met: a jar going stale, damp air, a male among the seeds, a smell in the hallway. The first time each one bites it costs smell or money, never the batch and never the run.

### What holds phone players past the first weeks

| What the sources say | Where from | Here |
| --- | --- | --- |
| Growing stronger, through upgrades that get dearer, so the player has to plan what to buy | [GameAnalytics on idle games](https://www.gameanalytics.com/blog/how-to-keep-players-engaged-and-coming-back-to-your-idle-game) | **The catalog:** the next thing to save for is always on show with its price |
| New goals brought in a layer at a time, and the pleasure of finding out how a new part works | [GameAnalytics on games played for years](https://www.gameanalytics.com/blog/exploring-motivation-people-play-games-years) | New rules come one at a time, each a few mornings after the step up that earns it. The nine specials are those rules |
| Collecting, and finishing every page | Same | The sticker book of step 4, a page per product name, and the journal's pages |
| Making something that is yours | Same | Your names on the jars, and a journal that is the story of your grows |
| Big goals cut into small steps with the next milestone in sight | [Google Play on games that retain](https://medium.com/googleplaydev/understanding-games-that-retain-1847b16c86a7) | The strip shows the next parcel beside the jar and the rent. Behind them, on every card, is the far goal: moving up |
| Timed events and guilds | The idle-games page above | Still out ([What stays out](#what-stays-out)). The daily reason to come back is step 5's texts. A new number and a parcel on its way add to it, and both belong to the game |

### Four small parts

**The block grows who buys, the catalog grows what you can make, the room answers each step up, and the record shows you getting better.** All four rest on one mechanism. The grow cycle's design lets a table row into play when its version is low enough or its slice is on the preset's list, with one function to answer that everywhere (designed, not built yet). This adds one more place for that function to look: **the run's own list of slices.** So a special is what the grow cycle said it would be: one more slice name. A slice gets on a run's list in only two ways, and neither is luck: a parcel arrives, or a set number of mornings pass after something else happened.

**1. The block.** From the morning after the first result card, a regular who has had two fair bags from you since they last sent anybody passes your number on, and a new adult regular texts for the first time. A fair bag is one within that regular's own tolerance for weight, sold and not refunded. A light bag sets their count back to nothing, and pre-rolls don't count. One new number a week at most, six in all. Nobody leaves for good, so the chain can't break.

- The first two are in the story already: Tobes, Kai's friend, and Wren, Nadia's. Here they come without fake bills, credit, or anybody they vouch for. Four are new rows, and at least one buys quarters.
- It doesn't use trust. Computed from the robots' own sales, counted from day 15: a new number every seven days for both players, the first on day 21 (careful) or 24 (careless). With the first fortnight's bags counted too, the first comes the morning after the card.
- **The phone says why it is quiet.** A regular whose week's money is gone says so ("that's me till Friday"). One who is about to send somebody says that too. Without those lines a quiet phone and full jars teach the wrong lesson: grow more.

**2. The catalog.** The phone gets a second page. In the story the gear comes from Denise at the garden store, in version 4, with a driver at the door. The browser borrows her shop as a plain list and a parcel on the mat. Her lines, and the driver who can see the grow, stay with version 4.

- Seeds stay with Plumber by text. Everything else is a row in `DT_Equipment`, at the price it has there. A notebook and soft ties are new rows.
- **A line opens when the phone has enough numbers on it,** which is when the thing starts to pay. The catalog shows what is open, and one greyed line: the next thing, its price, and how many numbers it is waiting for. `DT_Unlocks` already has the words for that (`Route` Purchase, `ReqKind` Customers with an amount).
- **Ordered tonight, on the doormat in the morning.** The bedtime card says a parcel is coming.
- Once this week's rent is in the jar, the strip shows the next line beside it. The catalog warns once when an order would leave less than the rent due within two days. Buying anyway is the player's own risk.

**3. The room answers.** A step up brings its trouble with it, a set number of mornings later, and never two new rules on one morning. The trouble comes from the size of the grow, not from buying its cure. The cure is on sale from the morning the step up arrives, so a player who thinks ahead is ready, and it cuts the trouble down without ending it. Money the room takes, a refund or a fee, never falls due on a rent day: it waits until the morning after.

**4. The record.** The result card comes back every 14 days and compares the fortnight with your own best: the most taken, the most fair bags, the best mark a harvest got. It needs no parcel.

- **Moving up is a check on that card, not something you buy.** Every rent paid and the sum in the jar, and Plumber makes the offer the story already has: two rooms and a basement on Calder Street. The card says the browser game is complete and where the story goes on. **Keep playing** still works, and nothing new comes after it.
- **The card is a bookmark.** The last two are kept, and a run that loses the flat can go back to either, whole, with its records as they stood. The card for a lost flat says which rent failed and by how much.
- The journal (special S8, a notebook from the catalog) adds the page behind each number. It is Ash's grow journal, which version 4 already plans, with its pages already written.

### Each step up, and how the room answers

**The order is my recommendation and an assumption: you haven't picked any specials, and any line can be moved or dropped.** It follows three rules. A thing goes on sale when the phone can pay for it. The cheapest comes first. A rule that takes something away arrives only after the thing that makes it fair. As specials that is S8, S9, S1 with S2, S3, S7, S6, S4, S5.

| Step up | Opens | What it's for | How the room answers, mornings later | What you do about it |
| --- | --- | --- | --- | --- |
| **The block** | The morning after the first card: one new number a week | Buyers: the only thing a careful grower is short of | 4 mornings after the first new number, **tastes (S9)**: a regular scores a jar by their own weights for strength, smell and look, and tips for the scent they like. 3 mornings after the seventh number, **old jars fade (S7)**. 3 mornings after the eighth, **the damp bag (S6)**: the bag no longer refuses damp buds | The right jar for each regular. Sell the old jar first, or roll it. Bag it damp for a heavier bag tonight, and find out |
| **Rolling papers,** $3 | With the first card | Crumbs and spare bud leave one gram at a time, for a regular's change | Nothing | |
| **A notebook,** $4 | With the first card | **The journal (S8)** | Nothing | |
| **The tent kit:** tent, pot and a second lamp, $130 | Six numbers | Two pots, each under its own lamp and dial. All a careless grower is short of is bud, and the kit doubles it. Two packets growing at once. It fills the empty days | The next morning, **bag seed (S2):** Plumber sends a few free seeds found in a bag, and half are male. 5 mornings on, **air (S3):** damp, still air rots buds | Find the male and pull it before it seeds the pot beside it. A clip fan, $18, and a meter, $11 |
| **The 100-watt lamp,** $110 | Seven numbers | Heavier, denser harvests from a packet that can use the light | 5 mornings on, **smell (S4):** a neighbor notices, first as a note under the door | The filter kit, $70 |
| **Soft ties,** $4, and **the 200-watt lamp,** $190 | Eight numbers | **Bending (S5):** a tall plant tied down to fit under a stronger lamp | Nothing: bending is the skill | |
| **Moving up** | A check on every card from day 28 | The ending | Plumber's offer, and a card that says the game is complete | |

For a player who keeps pace that is something new every three to seven days: numbers on days 16, 23, 30, 37, 44 and 51, tastes on day 20, the kit on day 31 with bag seed the day after and air on day 36, the lamp on day 38, fading on day 40, smell on day 43, bending on day 45, the damp bag on day 47, and the cards on days 28, 42, 56 and 70. Every wait is a number in the table.

### The slices

One pull request each, in this order, each playable alone in the browser. Rules are plain C++ in the simulation with tests, numbers are table columns, and the page only shows. "Target" is what the month has to measure before the slice counts as done, with the same robot players each time. Numbers in a target that aren't measurements from above are assumptions to tune.

| | Slice | Rules | Data | The save keeps | Target, measured |
| --- | --- | --- | --- | --- | --- |
| B1 | **The block** | New, small: the run's own slices, and a friend sent by counted fair bags with trust off. The simulation has referrals, but they need trust and dice. A sale already records what a fair bag needs; nothing counts them per regular yet | Six regulars in `DT_Customers`: Tobes and Wren without fake bills or credit, and four new adults. Their lines in `Data/Story/DT_Barks.csv`, with the two that say why the phone is quiet. Two numbers on the preset: fair bags per friend, days between new numbers | The run's slices, fair bags counted per regular, who has sent whom | The careful robot takes at least $400 a week by week 5 (computed with plain rows: $408; today $204), and days with no order fall from 4 a week to about 2. The careless robot's week doesn't fall below today's $204. A robot that only sells light bags gets no new number |
| B2 | **The catalog and the first parcel** | New: catalog lines, orders, the parcel, the warning. On: pre-rolls, changed for this preset to take any bud, one gram and one paper at a time from any tray. The simulation has pre-rolls for shake only, six grams at a time, and the browser's game core doesn't call them yet | The catalog's rows in `DT_Unlocks`, with a new kind of grant for a slice and a wait in mornings. `RollingPapers_50`. The page's own timings in `tuning.csv` | Open orders, parcels arrived, pre-rolls | No crumbs over 1 g left unsellable on day 28 (today 7.4 g). Pre-rolls bring the careful robot $25 to $60 a week: $60 is the most that three a visit allows, by arithmetic on the measured visits, not by play. Rolling never beats bagging the same bud for a regular who would have bought the bag. No order leaves a run short of rent without the warning having shown |
| B3 | **The card every fortnight** | The card repeats on a new preset number of days; `DemoLengthDays` stays the first card's day. Records, two bookmarks, the moving-up check and its card | `MovingUpSavingsUSD` on the browser's preset (0 there today; $300 is the full demo's). `DT_TrackedStats` rows for the records. The ending's words | The best of each record, cards shown, the two bookmarks | Every line on the card is true over 200 random fortnights. No record rises in a fortnight of only watering and sleeping. A run sent back to a bookmark plays on exactly as a run saved there. The careful robot passes the moving-up check on day 56 or 70 and never on day 42 |
| B4 | **The journal** (S8) | New: the journal writes from the event list, and only what the player did and saw. A page shows once the player has met the thing it is about | A notebook row in `DT_Equipment`. The `Journal_` lines already in `DT_Barks` | Journal pages | No page shows a number the room hides, checked against a list of what a page may show. A run replayed from its session log writes the same pages |
| B5 | **Tastes** (S9) | A regular scores a jar by their own weights, and a liked scent adds a tip on top of your price. A wrong scent takes nothing off. What each regular said goes on their page in the journal | `PreferredScent` and the three weights are in the rows already. One preset number for the tip. New remarks in `DT_Barks` | Nothing new | The right jar for each regular takes at least a tenth more over a fortnight than the oldest jar first, for a robot that never changes its price |
| B6 | **A second pot** (S1) | The core's one pot becomes two, and everything a pot does takes "which pot", its lamp and dial included. Its own short spec first (below) | `GrowTent_2x4`, `Pot_11L`, `Lamp_GC75` | Each pot's plant and lamp, as the one pot is kept today | Days with nothing to do fall to at most 1 a week (today 3 to 4). With six numbers on the phone the kit pays for itself within three harvests for the careless robot, seeds included. The busiest day stays under 130 taps (a one-pot harvest day is 87 today), and the robot misses no knock for chores |
| B7 | **Bag seed and the male** (S2) | On: a seed's sex. A male left in flower seeds the pot beside it. Plumber's gift by text. Needs the grow cycle's slice 7, which gives the plant its genes | `Bagseed` in `DT_Seeds`: free, half female, and it flowers by the timer. `DT_GeneticsRules` | Each plant's sex | A male pulled the day its flowers show costs nothing but the pot's time. Left two more days it costs about a third of the other harvest's price. Over a month bag seed beats bought seed only for the player who checks |
| B8 | **Air** (S3) | On: the room's air, as the simulation already models it, with bud rot alone from its list of troubles. Today one switch turns on all of them, so that needs a new column. The air takes over from "how it was hung" on the line | `Fan_Clip`, `Meter_ThermoHygro`, `DT_GrowRoomRules`, `DT_GrowProblems` | The room's air, the fan's switch | Two plants in a closed tent with no fan meet rot weather at least one night in three. With the fan, at most one in ten. The first rot costs a branch, not the harvest |
| B9 | **Old jars fade** (S7) | Strength and smell slide with a jar's age. The count starts the morning the rule comes on, so no jar drops overnight | New columns in `DT_PlantRules` | When each jar's count began | A jar loses nothing in its first week and no more than a fifth of its price per week after. Jars held for a month always take less than selling steadily |
| B10 | **The damp bag** (S6) | Bagging damp is allowed, weighs more, and can mold in the bag | The damp limits in `DT_PlantRules` | Each bag's damp | The damp bag takes more tonight and less over the fortnight in 95 of 100 runs. A moldy bag costs a refund and that regular's next order, never the regular |
| B11 | **The 100-watt lamp and the neighbor** (S4) | Measured first, per packet: what the lamp adds. On: smell from the plants and the line. New: one neighbor. A thin slice of version 2, with its own short spec first. Recommended: a note under the door, then a fee from Mr. Pruitt on the next rent, never the flat | `Lamp_SP100`, `Exhaust_FilterKit` (its row cuts smell by a share), the neighbor's row and lines | What the neighbor has noticed | The lamp pays for itself within three harvests for a player whose bud runs out before the texts do. Under it, a flowering plant with no filter is noticed within a week. With the filter, two plants are not, and a room hung full still can be |
| B12 | **Bending, and the 200-watt lamp** (S5) | New: a stem tied down grows sideways. Its own short spec first. The lamp goes on sale only with a packet that can use it: Short Notice tops out at 28 g under any lamp | `Lamp_SP200`, a ties row in `DT_Equipment`, columns in `DT_PlantRules` | Each tie | A tied plant under the big lamp gives at least 15 percent more than one that grew into it. A careless tie snaps one branch |

**What has to be in first.** The grow cycle's slice 1 (the preset's slices, prices that follow the bud, and the kept sweep these targets are measured with) before B1. Its slice 6 (two packets, the timer) before B5 and B6 mean anything, and its slice 7 before B7. Its slice 8 (the result card) before B3; until then B1 starts on day 15. And a run has to still be there next week: on an iPhone that needs the game's own web address, which is your open choice in [What fits](#what-fits-and-what-the-player-gets).

**What B6's spec has to settle.** Where the two pots stand, and that there are two in all, not three. Whether each has its own lamp and dial (recommended: no rule for sharing light exists, and one dial can't suit an autoflower and a plant that flowers by the timer) or they share. What a male can seed when the other pot is empty. Whether seeds found in a seeded harvest can be planted.

**Files.** Every slice touches the same three places, so they are built one after another, not side by side: the simulation (`Plugins/FeloniousSim`: `RegularsModel` for B1, a new small model for the catalog from B2 on, then the model each rule lives in), the game core (`Tools/prototype/core`), and the page (`Tools/prototype/web`: `phone.js` for the catalog, `door.js` for the parcel, `goals.js` for the strip, `cards.js` and `morning.js` for the cards, `closet.js` and `plant.js` from B6 on). Each adds its commands to `interface.md`, a saved game to `build/old-saves` and a check to `Tools/test-prototype.sh`. Rows that only this part uses come into play by slice alone, so the full demo doesn't pick them up by version, and `Tools/check-data.py` has to learn that a run can add a slice. The page has to stay under 1,200 KB before the game opens and stands close to that, so each slice says what it adds and makes room first. The words, the regulars' rows and the drawings can be made beside the code.

**The whole month, measured.** A month of play is taken as days 15 to 70: eight more rents. That is an assumption of two game days per real day, from sittings of 3 to 8 minutes, 4 to 6 times a day. The targets for the whole: something new at least every seven days up to day 56, and never two rules on one morning; a careful robot takes $400 a week by week 5 and moves up on day 56 or 70; a careless one has the tent kit by day 35 and never loses the flat to a parcel it was warned about; and growing the room reaches the ending at least a fortnight sooner than buying nothing.

### Failure, saves, debug and links

- **Goes in:** what the player orders, which pot gets which seed, which jar goes to which regular, when a jar is sold. **Comes out:** grams, the report card's marks, the regulars' words, cash, new numbers on the phone, the next line of the catalog, and the records.
- **Ways to fail, mildest first:** a light bag that sets a regular's count back; a parcel that leaves the jar short before rent (warned once); a jar gone stale; a moldy bag; a rotten branch; a seeded harvest; a note under the door; a missed rent. A missed rent still loses the flat. After the first card the run can go back to one of its last two cards, so the most it costs is a fortnight or two. **What a new run keeps:** the sticker book, the journal and the pages for your product names. Nothing that makes it easier, so it is not "starting over for a bonus".
- **Saves:** a slice only ever gets added to the run's list, so an old save opens as a run with an empty list and plays as it did. A run that passed the result card before B1 exists gets the block the next morning. Every chance in this part (a seed's sex) is drawn from the run's own number, so going back to a card, reopening the page or a second tab never rolls it again. Each slice adds a saved game from before it to the old-saves check.
- **Debug:** the Sandbox's "Jump to" list gets: the morning after the result card, a new regular's first text, a parcel on the doormat, each answer on its first morning, two plants in flower, a jar past its best, a card that passes the moving-up check. A Sandbox switch puts every slice on at once, to test rules together. A Sandbox run with changed numbers or a jump earns no stickers and no records. The Unreal debug room gets the same as `fa.` commands when these rules reach Unreal, which is not now.
- **Links:** the [grow cycle](proposals/perfect-weed-simulator.md#one-grow-as-it-plays) (the preset's slices, the stations, the result card), steps 4 and 5 above (the sticker book, texts while you were out), [achievements](achievements.md), the [story](story/demo-story.md) for Tobes, Wren, Denise and the moving-up ending, and [the one-room demo](one-room-demo.md), whose versions 2 to 6 own these rules in Unreal. Pre-rolls are sold, never used, and every regular is an adult ([content rules](content-rules.md)). The journal is a diary of what happened and never a manual.

### Assumptions, yours to reverse

1. **The order,** and that all nine specials are in. Dropping one is deleting its row.
2. **The catalog is paced by the phone,** not by price alone and not by a fixed order of parcels. The other way, a shop with everything on sale from day 15, is simpler to build, and measured it is either bought out in a week or out of reach.
3. **New regulars are certain, not lucky:** two fair bags, one new number a week at most, six in all.
4. **Each pot has its own lamp and dial,** so the tent kit is $130, the three rows' prices added.
5. **The card is a bookmark.** The hard way, where a lost flat in week six means day 1 again, is how the first fortnight plays and stays so.
6. **Moving up at $1,000,** as a start. With two new regulars and one pot the careful robot's jar passes that on day 69, and $300 on day 48, before half the room's answers have shown. The sum has to be measured again once the block and the second pot exist.
7. **Two game days per real day** is the pace everything above is spread over.

### Ways not taken

- **The power bill.** The row exists (`Electricity`, version 2). Even burning all day and night, the 100-watt lamp would add $3.06 a week, while the row's baseline of 10 kWh a day costs $12.74 a week and has nothing to do with growing. A rule that small isn't worth its line on the summary here. It belongs with version 2, where a jump in the bill is something a watcher can see.
- **Deeds that open a rule** ("keep a jar ten days", "a day with more orders than bud"). The first draft had them. Played against, each could be farmed, missed for ever or left to luck, and one missed deed hid the rest of the game. A count of fair bags and a set number of mornings can't be gamed and never stick.
- **Parcels in one fixed order, with moving up as the last thing to buy.** The second draft. It made a player buy a tent they had no buyers for, and it left them poorer in the same room at the end.
- **Trust switched on for referrals.** Measured above: it helps the careful player a little and costs some careless ones the flat.

### How this part was checked

- **Measured twice** on the browser's own game core, built for the PC: 200 runs of each player for 56 days, then 14 setups of 100 runs for 70 days. Both tables above are from those runs.
- **Attacked twice as a player** hunting shortcuts, boredom and broken rules: 21 findings on the first draft, 19 on the second. The gates changed both times because of them.
- **Every claim about a table, the code or another page was checked,** 94 in all, and the 19 that were wrong or half right are corrected here. The pages around this one were read for contradictions, and 18 were settled.
- **Not measured:** what the gear does (today's core has one pot and one lamp, so the second pot is a stand-in: the harvest doubled); the friend rule itself (the days come from the robots' sale logs); pre-rolls, tastes, fading, air and smell in play. The robots ask one price and never miss a knock, which a person will. Nobody has played any of it.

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
