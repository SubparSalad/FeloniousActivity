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

*Design version 1, 23 December 2026. Nothing here is built. It assumes the [grow cycle's eight slices](proposals/perfect-weed-simulator.md#built-and-played-in-the-browser-first) exist: prices that follow the bud, the line, the jars, seeds by text, and a result card after the second rent with a **Keep playing** button. This part is what that button leads to. It stays in the one room.*

### Measured first: why a run dies today

TBD-BASELINE

### What the player does, feels and risks

**You run a round that never stands still, you always know the next thing you're saving for, and every step up gives the room a new way to answer back.**

- **Does:** keeps two grows going at different ages, chooses what the jar buys next, and learns which jar suits which customer.
- **Feels:** the closet turning into a grow room and the phone filling with people who were told about you. Getting better shows: tonight's card beats your own best.
- **Risks:** rent never stops, and every step up has a running cost that a one-pot grower never met: a power bill, damp air, a jar going stale, a smell in the hallway. The first time each one bites it costs smell or money, never the run.

### What holds phone players past the first weeks

| What the sources say | Where from | Here |
| --- | --- | --- |
| Growing stronger, through upgrades that get dearer, so the player has to plan what to buy | [GameAnalytics on idle games](https://www.gameanalytics.com/blog/how-to-keep-players-engaged-and-coming-back-to-your-idle-game) | **The ladder:** one thing to save for, always on show with its price |
| New goals brought in a layer at a time, and the pleasure of finding out how a new part works | [GameAnalytics on games played for years](https://www.gameanalytics.com/blog/exploring-motivation-people-play-games-years) | Each rung switches on **one** new rule. The nine specials are the rungs |
| Collecting, and finishing every page | Same | The sticker book of step 4, a page per product name, and the journal's records |
| Making something that is yours | Same | Your names on the jars, and a journal that is the story of your grows |
| Big goals cut into small steps with the next milestone in sight | [Google Play on games that retain](https://medium.com/googleplaydev/understanding-games-that-retain-1847b16c86a7) | The strip shows the next rung beside the jar and the rent. A far goal, moving up, sits behind them |
| Daily rewards, timed events, guilds | The idle-games page above | Still out, for the reasons in [What stays out](#what-stays-out). The parcel that comes tomorrow is the daily reason, and it belongs to the game |

### Three small systems

Each is small alone. Together they are the loop: **the ladder grows what you can make, word of mouth grows who buys it, and the record shows you getting better at it.**

**1. The ladder.** The grow cycle lets a table row into play when its version is low enough or its slice is on the preset's list. This adds one more place to look: **the run's own list of slices.** A rung is a row that names what opens it and which slice it adds to the run. One function already answers "is this row in play" everywhere, so a rung costs no new comparisons, and a special is exactly what the grow cycle said it would be: one more slice name.

- A rung opens by **a parcel** (you buy the thing) or by **a deed** (you did something that shows you're ready). Rungs open strictly one at a time, in order, and the next can't open before the last one has been used. So a player who saves $500 can't buy five new rules in one evening.
- The phone gets a second page, **Catalog**. It lists what you can buy now: seeds stay with Plumber by text, everything else is a `DT_Equipment` row with the price it already has. Under the list is one greyed line and never more: the next rung, its price, and what opens it, in plain words.
- **Ordered tonight, on the doormat in the morning.** The bedtime card says a parcel is coming, which is tomorrow's reason to come back.
- Once this week's rent is in the jar, the strip shows the next rung beside it. The catalog warns once when an order would leave less than the rent due within two days. Buying anyway is the player's own risk.

**2. Word of mouth.** Three regulars can spend $310 a week between them, and rent is $160: that is the ceiling today, whatever you grow. The simulation already has a referral rule (`ReferralChancePerWeek` and `ReferredBy` in `DT_Customers`, switched off in version one). Switched on, a regular whose bag was praised may pass your number on, and a new adult regular texts for the first time. More buyers come only from better bud, at most one new number a week. Each new regular has a taste of their own (special S9), so the fourth customer is also a new question: which jar for whom.

**3. The record.** The result card comes back every 14 days and compares the fortnight with your own best: the heaviest plant, the best price per gram, the most praised batch, rents paid in a row. The journal (special S8) is where those come from. Behind them sits the far goal the story already has: **moving up** (`MovingUpSavingsUSD`). Reach that sum in the jar with the rent paid and Plumber's "then you and me talk" arrives, with a card that says this room is done and where the story goes on. **Keep playing** still works after it. The browser game never leaves the room.

### The ladder, rung by rung

**The order is my recommendation and an assumption: you haven't picked any specials, and any rung can be moved or dropped.** It follows three rules. The cheapest fix for a measured hole comes first. Buyers come before more bud. A rule that takes something away (fading, rot, smell) arrives only after the thing that makes it fair.

| Rung | Opens by | You get | The new rule | Is the rule there? | Why here |
| --- | --- | --- | --- | --- | --- |
| 1 | Parcel: rolling papers | Crumbs rolled and sold by the piece, to a customer with change left | Pre-rolls | Yes, off (`DT_PreRollRules`) | Fixes the crumbs nobody can buy. A cheap first parcel teaches the catalog |
| 2 | Deed: two praised bags in one week | A new regular, sent by an old one | Word of mouth | Yes, off (`RegularsModel`) | The phone is already too quiet for one pot |
| 3 | Parcel: the tent and a second pot, $80 | Two plants at different ages | **S1** a second pot | Rows only (`PlantSlots`, `SecondPlant_Tent`). The game core holds one pot | Fills the days with nothing to do |
| 4 | Parcel: a notebook | The journal, and the fortnight card with your records | **S8** the grow journal | No | Two grows are too much to remember, and it is where "better" becomes visible |
| 5 | Deed: a fourth regular | Regulars who say what they like, and pay for it | **S9** tastes | Rows only (the three taste weights) | Makes more buyers a choice, not only more knocks |
| 6 | Parcel: the 100-watt lamp, $110 | More bud per grow, and a weekly power bill | The bigger lamp, the `Electricity` bill | Yes: the lamp model reads the row. The bill is off | The first step up that costs something every week |
| 7 | Deed: a jar kept 10 days | A reason to sell the old jar first | **S7** stored buds fade | Not for strength | Only fair once there are buyers for it |
| 8 | Deed: a day with more orders than dry bud | The damp bag: heavier tonight, and it bites back | **S6** the damp bag | Partly | The cheat only tempts when the phone is busy |
| 9 | Parcel: clip fan $18 and meter $11 | Air you can read and move | **S3** air and bud rot | Yes, off (`GrowRoom`) | Two flowering plants make the damp that makes it matter |
| 10 | Deed: Plumber's ounce had seeds in it | Free seeds that might be male | **S2** bag seed and the male | Yes, off (`StrainGenetics`, `Bagseed`) | Needs the second pot, and a player who looks closely |
| 11 | Parcel: the filter kit, $70 | A neighbor who notices, and the way to stop it | **S4** smell with a consequence | Yes, off (`SmellReductionPercent`). The neighbor is new | The first taste of being watched, once the room really smells |
| 12 | Parcel: soft ties, then the 200-watt lamp, $190 | A tall plant bent to fit | **S5** bending and tying | No | The dearest to build, and it needs the big lamp to matter |

Rungs 2, 5, 7, 8 and 10 are not shown ahead. They are the room answering what you did, and each arrives with a line from a customer or from Plumber. The greyed line in the catalog always shows the next *parcel*.

### The slices

One pull request each, in this order, each playable alone in the browser. Rules are plain C++ in the simulation with tests, numbers are table columns, and the page only shows. "Target" is what the month has to measure before the slice counts as done, with the same robot players each time. Numbers in targets that aren't today's measurements are assumptions to tune.

| | Slice | Rules | Data | The save keeps | Target, measured |
| --- | --- | --- | --- | --- | --- |
| A1 | **The catalog and the first parcel** (rung 1) | New: the run's slices, rungs, deeds, orders and the parcel. On: pre-rolls | `DT_Unlocks` gets columns `Rung` and `Slice` and the twelve rows. `DT_Equipment` prices as they are. Wait and warning times in `tuning.csv` | The run's slices, rung reached, deed counts, open orders, pre-rolls | TBD-A1 |
| A2 | **Word of mouth** (rung 2) | On: referrals, and only after praise | Four new adult regulars in `DT_Customers`, their lines in `DT_PhoneLines` | Who referred whom, which regulars know the number | TBD-A2 |
| A3 | **A second pot** (rung 3, S1) | The core's one pot becomes a list of pots. Everything a pot does takes "which pot" | `PlantSlots` read from the tent's row | Each pot's plant, as the one pot is kept today | TBD-A3 |
| A4 | **The journal and the fortnight card** (rung 4, S8) | New: the journal writes from the event list. The card repeats every `DemoLengthDays`. Moving up | `DT_TrackedStats` rows marked for the card. `MovingUpSavingsUSD` on the preset | Journal pages, the best of each record, cards shown | Every line on the card is true over 200 random fortnights. A careful player beats their own first fortnight on at least one record in 80 of 100 runs |
| A5 | **Tastes** (rung 5, S9) | The price a regular pays leans on their own weights for strength, smell and look | The weights already in the rows. New remarks in `DT_Barks` | Nothing new | The right jar for the right regular takes at least a tenth more over a fortnight than oldest jar first. A wrong jar pays less and never makes a regular walk |
| A6 | **The bigger lamp and the power bill** (rung 6) | On: the `Electricity` bill, counted from what is plugged in | `Lamp_SP100` and the bill's row, as they are | The meter's count | The lamp pays for itself, bill included, in two or three harvests: never in one, never in more than four |
| A7 | **Old jars fade** (rung 7, S7) | Strength and smell slide with a jar's age after the cure has done its work | New columns in `DT_PlantRules`. `DT_ProductAging` is there for later versions | Each jar's age (kept already) | A jar loses nothing in its first week and no more than a fifth of its price per week after. Four jars held for a month always take less than selling steadily |
| A8 | **The damp bag** (rung 8, S6) | Bagging damp is allowed, weighs more, and can mold in the bag | The damp limits in `DT_PlantRules` | Each bag's damp | The damp bag takes more tonight and less over the fortnight in 95 of 100 runs |
| A9 | **Air** (rung 9, S3) | On: the room's air, a fan that moves it, rot in still damp air | `Fan_Clip`, `Meter_ThermoHygro`, `DT_GrowRoomRules` | The room's air, the fan's switch | Two flowering plants and no fan meet rot weather at least one night in three. With the fan, never. The first rot costs a branch, not the harvest |
| A10 | **Bag seed and the male** (rung 10, S2) | On: a seed's sex. A male left in flower seeds the pot beside it | `Bagseed` in `DT_Seeds`, `DT_GeneticsRules` | Each plant's sex (in its genes already) | A male pulled the day its flowers show costs nothing. Left two more days it costs about a third of the other harvest's price. Over a month bag seed beats bought seed only for the player who checks |
| A11 | **A neighbor who smells it** (rung 11, S4) | On: smell from the plants and the line. New: one neighbor, whose notice costs money and never the flat. A thin slice of version 2, with its own short spec first | `Exhaust_FilterKit`. One neighbor's row and lines | What the neighbor has noticed | Two flowering plants and no filter are noticed within a week. With the filter, never. The first notice is a note under the door |
| A12 | **Bending** (rung 12, S5) | New: a stem tied down grows sideways. Its own short spec first | `Lamp_SP200`, a ties row in `DT_Equipment`, columns in `DT_PlantRules` | Each tie | A tied plant under the big lamp gives at least 15 percent more than one that grew into it. A careless tie snaps one branch |

**Files.** Every slice touches the same three places, so they can't be built side by side: the simulation (`Plugins/FeloniousSim`, a new small `LadderModel` from A1 on, then the model each rule lives in), the game core (`Tools/prototype/core`), and the page (`Tools/prototype/web`: `phone.js` for the catalog, `door.js` for the parcel, `goals.js` for the strip, `cards.js` and `morning.js` for the cards, `closet.js` and `plant.js` from A3 on). Each adds its commands to `interface.md`, a saved game to `build/old-saves`, a check to `Tools/test-prototype.sh`, and its measurement to the kept sweep.

**The whole month, measured.** A month of play is taken as days 15 to 70: eight more rents. That is an assumption of two game days per real day, from sittings of 3 to 8 minutes, 4 to 6 times a day. TBD-MONTH

### Failure, saves, debug and links

- **Goes in:** what the player orders, which pot gets which seed, which jar goes to which customer, when a jar is sold. **Comes out:** grams, the report card's marks, the customers' words, cash, the next rung, and the records.
- **Ways to fail, mildest first:** a parcel that leaves the jar short before rent (warned once); a wrong jar for a regular, which pays less; a jar gone stale; a moldy bag; a rotten branch; a seeded harvest; a note under the door; a missed rent, which still ends the run. **What a lost flat keeps:** the sticker book, the journal and the pages for your product names. Nothing that makes the next run easier, so it is not "starting over for a bonus".
- **Saves:** a rung only ever adds to the run's list, so an old save opens as a run with an empty list and plays as it did. A run that passed the result card before A1 exists gets rung 1 the next morning. Each slice adds a saved game from before it to the old-saves check.
- **Debug:** the Sandbox's "Jump to" list gets: the morning after the result card, each rung just opened, a parcel on the doormat, a fourth regular's first text, a jar ten days old, two plants in flower. A Sandbox switch opens every rung at once, to test rules together. The Unreal debug room gets the same as `fa.` commands when these rules reach Unreal, which is not now.
- **Links:** the [grow cycle](proposals/perfect-weed-simulator.md#one-grow-as-it-plays) (the preset's slices, the stations, the result card), steps 4 and 5 above (the sticker book, texts while you were out), [achievements](achievements.md), and [version 2](one-room-demo.md) for the neighbor. Pre-rolls are sold, never used, and every new regular is an adult ([content rules](content-rules.md)).

### Assumptions, yours to reverse

1. **The order of the twelve rungs,** and that all nine specials are in. Dropping a rung is deleting its row.
2. **Rungs open one at a time.** The other way, a shop with everything on sale from day 15, is simpler to build and reads as a price list, not a road.
3. **A lost flat still ends the run** in week six as in week one. The softer way is a landlord who takes the gear and leaves the room.
4. **Moving up is an ending you can play past,** and the sum is tuned so a careful player gets there near the end of the month.
5. **Two game days per real day** is the pace everything above is spread over.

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
