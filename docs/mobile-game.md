# The browser game as a mobile game

*Version 2, 23 December 2026: step 6 is built and measured ([the phone's pace](#the-phones-pace)). Research from the same day; store rules are research, not legal advice.*

| | |
| --- | --- |
| **Fits** | The [browser prototype](../Tools/prototype/README.md), from now on. It started as a test of the PC game's first week. It is now also a phone game of its own, and has to play like one |
| **What exists** | This page, and steps 1, 2, 3 and 6 of [the build order](#the-build-order): the goal strip, the rewards, the morning after and [the phone's pace](#the-phones-pace). The prototype already had the shape of a phone game: upright, one thumb, four big tabs, saves, sounds, a summary that ends each day |
| **What doesn't** | Steps 4 and 5: the jobs and the sticker book, and texts while you were out |
| **Not here** | The Unreal demo. It keeps its quiet room and its 15-minute day: no goal strip, no pop-ups ([achievements](achievements.md#when-you-see-one)). Nothing on this page changes it |

## The short version

The game already looks like a phone game. When this plan was written it didn't yet *play* like one: you couldn't see your money or your goal while you played, nothing told a new player what to do for the first minute, nothing happened between visits, and nothing asked you back tomorrow. The plan fixes those four first, in that order, and leaves out everything that sells something. The rules of the simulation stay the real ones, and the cannabis facts stay true to [the books](research/cannabis-books.md). The one thing the browser game has to itself is its pace, a shorter day and an earlier first customer, and Settings can switch that off ([the phone's pace](#the-phones-pace)).

## What phone games do today

| What the numbers say | Where from | What it means here |
| --- | --- | --- |
| A typical sitting lasts 3 to 3.5 minutes. The best tenth of games reach 8. Players come back 4 to 6 times a day | GameAnalytics' 2026 report on 16,262 games, as told by [Innovecs](https://www.innovecsgames.com/blog/mobile-game-retention-benchmarks/) | From waking to bedtime, one game day takes 7.5 minutes of play at the phone's pace, and 9.4 at the PC's. That is still one long sitting. A day has to be worth leaving halfway and easy to pick up again |
| Idle games do better: sittings near 8 minutes, 5.3 a day | [GameAnalytics](https://www.gameanalytics.com/blog/how-to-keep-players-engaged-and-coming-back-to-your-idle-game) | A slow game about waiting for a plant is the right kind of game for a phone |
| Of 100 new players, 22 come back the next day, 4 after a week, fewer than 1 after a month. For the best tenth: 40, 12 and 4 | [GameAnalytics' 2026 report](https://investgame.net/wp-content/uploads/2026/01/2026-01-20-Mobile_retention_benchmarks_2026.pdf) | Most of the work is the first day |
| Players leave if the game hasn't shown its worth in the first 5 to 15 minutes | Same report | The first sale has to come inside the first sitting. At the PC's pace the first text comes after 2.5 minutes and the first customer after 7.5 (the middle of 200 runs, range 6.9 to 8.8): too late for a short sitting. At [the phone's pace](#the-phones-pace) the text comes after 2.0 minutes, the knock after 2.9 and the sale after 3.1 |
| Start playing at once. No menus first. Teach one step at a time, by doing. Ask for nothing until the player knows the game | [Apple's advice for game makers](https://developer.apple.com/app-store/onboarding-for-games/) | When this plan was written a new player met a menu of four buttons, then a silent room, and the first hint came after 60 seconds. Since step 1 the strip leads from the first tap |
| Give a goal beyond the tutorial by day two or three, and a reason to come back tomorrow that belongs to the daily loop | Innovecs, above | Rent is the goal. It was only shown at bedtime; since step 1 the strip shows it all day |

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
| Short sittings | **Yes** | A 12-minute day: seven and a half minutes from waking to night instead of almost nine and a half, with the first sale around the third ([the phone's pace](#the-phones-pace)). The Sandbox's day slider still goes down to 10, to feel a shorter one. Leaving mid-day already loses nothing |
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
| 6 | **A shorter day and an earlier first customer.** *Built* | Numbers in the tables, for the browser game only. The first sale lands inside 4 minutes. Measured: it does in every careful run and in 98% of casual ones ([the phone's pace](#the-phones-pace)) |

**How each step is built.** The page shows and the game core decides, as now. The strip works out its line from what the game already reports, so step 1 saves nothing new and every saved run keeps working. A switch in Settings (Controls, Goal strip) turns it off, which gives back the quiet room for testing the PC feel. A playtest report doesn't say yet whether the strip was on, so write it on the sheet.

**Why the summary doesn't say who is coming tomorrow.** The first plan said it would. But a customer texts and visits on the same day (`OrderTextFirstHour` and `VisitFirstHour` in `DT_GameRules`), and over 558 simulated nights nobody was ever booked for the next day at bedtime. Customers who book a day ahead would be a stronger reason to come back. That's a change of rules, so it belongs with step 5 and the balance sweep. Step 6 didn't add it: it moves one knock and books nobody ahead.

**Assumptions.** A phone player wants direction more than mystery in the first minute. Showing the jar's total all day doesn't spoil counting it by hand, which stays. Both are guesses until somebody new plays it.

## While you're away

**Chosen on 23 December 2026: the night passes while you're away.** However long you stay away, one night passes and no more, and leaving in the middle of a day stops the clock. The two ways, as they were weighed:

**What happens while you're away?** In most phone farming games the crops grow on the real clock. This plant needs water and a lamp at the right height every day, as the books say a plant in a pot does, so a plant left alone for real hours would wilt or the game would have to pretend somebody cared for it.

| Way | What you'd feel | Cost |
| --- | --- | --- |
| **The night passes while you're away** (chosen) | You play a day, go to bed, close the game. Next time, it's morning: the plant is taller, the phone has texts | Small. Almost only what the page shows. The tense week stays as it is |
| **The real clock** | The plant grows by the hour whether you play or not, and you drop in to water, bag and sell | A new set of rules and a new balance for watering, orders and rent. It becomes a calmer game, and a different one from the PC demo |

## The phone's pace

**Built on 23 December 2026, as step 6.** The browser game plays the first week at a pace of its own. The PC demo keeps its numbers and never reads these.

**What you feel.** The phone still buzzes late in the first morning, which is now about two minutes in. Say yes, and the knock comes about a minute later instead of five, so the first sale lands around the third minute, inside a first short sitting. Days are a little shorter: seven and a half minutes from waking to bedtime instead of almost nine and a half, so a week up to rent day takes 53 minutes of play instead of 66. A customer at the door still waits 75 real seconds. Nothing else about the week moves: every later customer knocks in the evening, the first plant is cut on the same day at the same weight, and the rent is the same.

**The three numbers.** They have a row of their own, `Phone`, in `Data/Core/DT_GameRules.csv`, next to the PC demo's `VersionOne`.

| Column | PC demo | Phone | What it does |
| --- | --- | --- | --- |
| `RealMinutesPerGameDay` | 15 | 12 | Real minutes in one game day. You're awake from 7 a.m. to 10 p.m., which is 9.4 minutes at 15 and 7.5 at 12 |
| `DoorWaitMinutes` | 120 | 150 | Game minutes a customer waits at the door. Raised so that it stays 75 real seconds |
| `FirstVisitHoursAfterText` | 0, which means off | 2 | Game hours from the first text of a run to that customer's knock, on a quarter hour: 53 to 60 real seconds. Only the run's very first customer. Everybody after them knocks from 6 p.m. |

Every other column of the `Phone` row has to equal `VersionOne`'s, and `python3 Tools/check-data.py` stops if one doesn't, so the two weeks can't drift apart. A number they share, such as the starting price, is changed in both rows.

**Turning it off.** **Settings, Controls, Phone pace.** Off is the PC game's pace: a 15-minute day and a first knock in the evening.

- **It counts from your next new run.** A run keeps the pace it started with, because its save remembers which row it plays by. **Continue**, a save pasted in from another phone and a run begun before this change all go on as they were.
- **The game says when a run is at phone pace:** on a card on the pause screen, and at the top of the playtest report. The report's target times and its simulated players are still the PC demo's, whatever the pace.
- **The Sandbox follows the switch.** Its sliders move the numbers of the row the next run plays by, so with Phone pace on the day slider's own mark sits at 12 minutes.
- **It is checked on every change** by `bash Tools/test-prototype.sh`: [what is checked](../Tools/prototype/README.md#what-is-checked), number 9.

**Measured.** Robots played the real game core, the same code the page runs: 200 runs as a careful player and 200 as a casual one, each from day 1 to day 7. Times are real minutes from the start of a run, in the middle run of the 200.

| | PC pace | Phone pace |
| --- | --- | --- |
| First text | 2.5 | 2.0 |
| First knock | 7.5 (6.9 to 8.8) | 2.9 |
| First sale, careful player | 7.7 | 3.1, and by 3.6 in 19 runs of 20 |
| First sale, casual player | 7.8 | 3.3, and by 3.7 in 19 runs of 20 |
| First sales inside 4 minutes | none | 100% careful, 98% casual |

The 2% that miss are casual players who held their price when the customer haggled, and lost that sale. A careful player had a bag sealed before the first knock in every run. The plant is untouched: its first harvest is 23.2 g on day 5 at either pace. Worked out from the tables, not measured: the first text comes between 10 a.m. and noon, so the first knock can't come later than 3.4 minutes in.

**Why it took a new number.** The first try was to move numbers the tables already had.

| Tried | First sales inside 4 minutes |
| --- | --- |
| The PC's numbers: a 15-minute day, knocks from 6 p.m. | none |
| The best of 96 mixes of day length (15, 12, 10 or 8 minutes), first knock hour (6, 4 or 2 p.m., or noon) and text hours: an 8-minute day with knocks from noon | 73% |
| A 12-minute day, and the run's first customer 2 hours after their text | 100% careful, 98% casual |

Even with knocks from noon, one can still fall as late as 9 p.m. Moving every knock earlier was turned down as well, for what it did to the rest of the week: the players who go to bed early lost $39 to $77 a week in missed sales. So one customer moved, the first of a run, and the week after them is the one that was already balanced.

**The money didn't move.** Eight kinds of robot player, [the balance sweep's](balance/week-one.md#the-players), played 500 weeks each at every day length from 15 minutes down to 8. Rent was paid as often as at 15 minutes, and the money left after rent in a typical week was the same at every length.

| Player | Left after rent |
| --- | --- |
| careful, casual, slow | $171 |
| careless | $69 |

**Why not shorter.** [The grow cycle](proposals/perfect-weed-simulator.md#one-grow-as-it-plays) will add drying, jars and feeding to a day. Counted at 3 seconds an action:

| Game day | Awake | A cutting day's 72 actions take | A normal day's 30 take |
| --- | --- | --- | --- |
| 15 minutes | 9.4 minutes | 38% of the waking day | 16% |
| **12 minutes** | **7.5 minutes** | **48%** | **20%** |
| 10 minutes | 6.3 minutes | 58% | 24% |
| 8 minutes | 5.0 minutes | 72% | 30% |

12 is the shortest day that leaves room: the chores of the busiest day take under half of it.

**Assumptions,** each a guess until somebody plays:

- **The action counts.** 72 actions on a cutting day and 30 on a normal one, at 3 seconds each, are an estimate. The grow cycle isn't built yet, so nobody has counted a real day of it. Its design also sized its windows for a 15-minute day: the stem snap is two game hours wide, which is 75 real seconds at 15 and 60 at 12.
- **Four minutes** is the build order's line for a first sitting. A typical sitting lasts 3 to 3.5 minutes, so a first sale at 3.1 only just fits one.
- **A robot knows where everything is.** A new player reads, looks around and taps the wrong thing, so their first sale will come later than a robot's.
- **The money robots work by the game's clock,** so a shorter day can't hurry them. Their result shows that a shorter day leaves the week's money alone. It can't show whether a thumb keeps up, which is what the action count stands in for.

**What to watch when you play.** Start a new run with Phone pace on, and keep a real clock beside it.

- **Is a minute enough?** The text's card says "Knocks around" and the hour, and the strip repeats it. The knock comes 53 to 60 real seconds after the text, and that customer waits 75 more at the door. Is the first bag weighed and sealed by the knock, or does somebody stand there while you learn the scale?
- **Is the text answered in time?** A text nobody has said yes to by its knock time runs out: nobody knocks, and that customer texts again another day. The early knock is only for the first text of a run, so after a missed one the next customer comes in the evening.
- **Does the text cut into the planting?** It can come a minute and a half in.
- **What happens after the sale?** Only one customer comes on day 1, and now they've been and gone by early afternoon. Does a new player go to bed, or wait for a knock that isn't coming?
- **Does anything feel rushed?** The day, at seven and a half minutes, and the 75 seconds at the door.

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
- The pace's numbers: the `Phone` row of [the game rules](../Data/Core/DT_GameRules.csv), and [what each row of that table is for](../Data/README.md#demo-versions)
- The first week it was built to test: [one-room demo](one-room-demo.md), [first ten minutes](first-ten-minutes.md)
- Stores and ratings for the PC game: [age ratings and store rules](research/age-ratings-and-stores.md)
