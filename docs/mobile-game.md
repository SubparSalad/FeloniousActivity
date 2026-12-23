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

### The strip in the grower's cut

*Design version 1, 23 December 2026. Not built. Each lesson goes in with its slice of [the grower's cut](proposals/perfect-weed-simulator.md#built-and-played-in-the-browser-first). On which day each tool is first met, what each first mistake costs and how to test it with somebody new are in [the first ten minutes](first-ten-minutes.md#after-day-one-learning-the-growers-cut). On this part of the page "the drying line" is the thing in the room, and a "strip line" is what the strip says.*

The cut adds eighteen lines to the strip, for ten lessons. A lesson is one tool's round: the drying line's has four lines and the loupe's three. Six rules keep it to one line at a time that never plays the game for you.

1. **A first lesson is a whole round, said out loud.** The check ("Bend a stem. Dry ones snap"), a waiting line while the room does its part ("It didn't snap. Try it again later"), and the line when the answer turns ("It snapped: dry. Jar it and close the lid"). The first round may say the answer and what to do with it, as today's strip does for the first watering. Wherever the game allows, the check is offered before the answer is yes, so the first thing the player feels is "not yet".
2. **After the first round, silence.** The strip never speaks of that tool again in the run. The game keeps one saved mark for each lesson in a run (shown, done), so a finished lesson can't come back after a reload, and a step only counts if it was done after its line showed. A curious tap on the loupe on day 2 doesn't use up the loupe's lesson. This is new: today the strip keeps nothing and the game counts none of this.
3. **No line gets stuck.** Every lesson's line has a second way to go: when the thing it is about is gone (a branch sold off the drying line, a jar emptied, a plant cut or dead), when there is nothing left for it to ask (the pot is planted, the closet is shut, the balls are gone), the next morning for the lines that can wait, and for any line a full game day after it first showed. A line that goes that way gets no tick and no sound, because nothing was finished. Its lesson hasn't been had either: it is offered again the next time its moment comes, and not before. So in the table "the first" means the first since the lesson was last offered, and every lesson shows only until it has been had.
4. **The door first, then the plant, then the phone, then the bud.** A caller or a knock comes before everything, and day 1's first chores keep their place. Then a lesson that starts from the living plant (`loupe`, `ripe`, `feed`, `dial`, `dark`, `pinch`), because a plant can't wait. Plant lessons go ahead of the phone for one game hour at most, counted from the first of them. Then texts and bags with a time on them, as today. Then `handle`, then the other lessons, with `price` and `look` last. Then the day's chores, where `choose` sits in `seed`'s place, a customer's hour and `bed`, as today. Then the waiting lines, and last the rent. One line shows at a time. When two lessons are due together, the newer one shows: the older has had its time on the strip.
5. **The light is on the tool, never on the answer.** The loupe lights, not the bud that is ready. The dial lights, not a number on it. One exception: the first branch lights the drying line and not the rail by the lamp, because the good way is shown once and the shortcut is found.
6. **A waiting line says "later", never "now".** There are three, one for each round that takes time: `drying`, `airing` and `ripening`. They light nothing. One holds the strip from its check until the player turns away from that spot, so the middle of the round is always seen. A caller, a text, a bag with a time on it and `bed` still come first. After that it shows only when nothing but the rent would, and it goes a game day after its check at the latest.

| Slice | Key | What the strip says | Lights | Shows when | Done when | Goes without a tick when |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | `look` | It's what they're used to. Look closely | The stash jar | The run's first text about a bag has been read and loose bud is left | A bud has been looked at closely | No loose bud is left, or the next morning |
| 1 | `price` | Look at your bud, then name a price | Your own jar or bag, then the phone | A bag of your own harvest is sealed | The price page has been opened after a close look | That bag is sold, or the next morning |
| 2 | `handle` | Something's on your door handle | The door | Plumber has left something there. Not a lesson: it shows every time | The handle is empty | A game day has passed. The thing stays there |
| 2 | `hang` | Clip the branch to the drying line | The branch, then the drying line once it's in hand | A cut branch is in the room | A branch is clipped, on the drying line or the rail | No unhung branch is left |
| 2 | `bend` | Bend a stem. Dry ones snap | A hung branch | A branch has just been clipped | A stem has been bent | Nothing is hanging |
| 2 | `drying` | It didn't snap. Try it again later | Nothing | Waiting: the last bend didn't snap, and none has snapped yet in this run | A bend snaps | Nothing is hanging |
| 2 | `snapped` | It snapped: dry. Take it down | That branch, then an empty cure jar | A bend snaps | The branch is down. From slice 3 the strip says "It snapped: dry. Jar it and close the lid", and it is done when those buds are in a closed jar | None of that bud is left on the drying line, in hand or in an open jar |
| 3 | `squeeze` | Squeeze a bud: soft, lid off. Crisp, lid on | That jar | Buds in a closed cure jar have gone soft again, about a game hour after it was closed | A bud has been squeezed and the lid is off | That jar is empty |
| 3 | `airing` | Lid's off. Lid back on when they're crisp | Nothing | Waiting: the jar from `squeeze` stands open | Its lid is back on | That jar is empty |
| 4 | `loupe` | Magnify a bud with the loupe. Cloudy: ripe | The loupe | The hairs on a plant begin to turn. The resin heads are still clear | The loupe has been used on that plant | That plant is cut or dead |
| 4 | `ripening` | Still clear. Look again later | Nothing | Waiting: that first look found the resin heads mostly clear | A look finds them mostly cloudy | That plant is cut or dead |
| 4 | `ripe` | Cloudy. Cut for strength, or wait for weight | Nothing: the choice is the player's | A look through the loupe finds the heads mostly cloudy | The plant is cut | The plant is dead, or the next morning |
| 5 | `feed` | Pale lower leaves are hungry. Try the bottle | The bottle, then the can | The lower leaves pale on a plant that is still building | A fed can has been poured on the pot | That plant is cut or dead |
| 6 | `choose` | Two packets now. Read both, plant one | Both packets | The pot is empty with soil in it, both packets hold seed, and no such choice has been made in this run. It takes the place of "Plant a seed in the pot" | A seed is planted | A game day has passed: the strip goes back to "Plant a seed in the pot" |
| 6 | `dial` | It flowers on long nights. Turn the dial | The outlet timer | A seed from the slow packet has just been planted and the dial hasn't been turned for it | The dial has been turned | That plant is gone, or the next morning |
| 6 | `dark` | Lamp's off: its night. Keep it dark | The closet door and the room's light switch | A slow plant's lamp is off on its timer, the closet is open in a lit room and you are awake | The closet is shut or the room is dark | That night ends, or the plant is cut or dead |
| 6 | `reorder` | No seeds left. Text Plumber for more | The phone | Every packet is empty. Not a lesson: it takes the place of "No seeds left to plant" | Seeds are ordered | |
| 7 | `pinch` | Little balls among the buds? Pinch each one | The plant, never the balls on it | Male flowers are on a plant and the closet is open | A visit to the closet ends with none left | That plant is cut or dead |
| 8 | | No new line. The result card opens by itself after the second rent | | | | |

**The word at the thing.** A phone can't pass on what a hand feels, so the two checks done by feel answer with a word where the finger is: Bends or Snaps for a stem, and Soft, Crisp or Crumbles for a bud. The word says what the hand found, and the sound says the same. It never says what to do about it. One more word says what a small screen might hide: Touching, where two hung branches touch. The loupe needs no word. It shows the resin heads, and the card from its case is in view beside them.

**In the room from the first minute.** Once its slice is in, each tool is in view from day 1 of a run: the drying line, the empty cure jars, the loupe, the bottle, the timer on the outlet. One that can't be used yet says why when it is tapped ("Nothing to hang yet"), as the scale does today. The slow packet joins them on day 3 ("The pot's taken"). A phone game shows the next thing locked. Here the lock is a reason.

**The lamp gets no new line.** Version one teaches the chain on day 1, and every morning starts facing the plant and the lamp. The slow plant is where that habit is first needed, because it grows past a metre: its packet says it grows tall, the summary already has its line for a lamp too close, and what a lamp left alone costs is [counted](first-ten-minutes.md#what-appears-when).

**Lines that change on the cut's preset.** Version one keeps today's.

- `seed` ("Plant a seed in the pot") lights the shelf, not a packet, once there are two. Today the strip can light one thing only, so lighting two at once is part of slice 6.
- `bed` reads "Nobody's due. Look around, or bed" while the drying line or a cure jar holds bud, in place of "Nothing left today. Go to bed". It names no place and no state.
- The plant's verb today is "Harvest (early)", "Harvest" or "Harvest (late)". On the cut it reads "Harvest (early)" only until the hairs begin to turn, which anybody can see, and plain "Harvest" from then on. "(late)" is never shown. The first word still stops a first-timer from cutting a plant that has only just flowered, which would cost the batch. After it, the resin is the player's to read. The trimming screen's own help follows the same rule. Turning hairs are new: the plant's picture has to show them, and a number says how long before ripe they turn.
- With bud only on the drying line, the scale's own reason carries the lesson: "Too damp to bag. The stems still bend."
- At the two largest text sizes the strip takes up to three lines. Today it takes two, and its longest line already clips on a phone 320 pixels wide.

**What the strip never says twice:** when to water, when to feed, when to take a branch down, when to air a jar, when to cut, when to raise the lamp. It never says at all which packet to plant or what to set the dial to. Those are the game.

**Done when,** for the strip in each slice: a test plays scripted first runs and random ones, and fails if two lessons are up together, if one comes back after it was done, if one is up while a caller is at the door, if one is still up after its thing is gone, or if a lesson's line stays up for more than a game day. The table was played twice by random two-week players in a model. The first draft's 20,400 players found nine holes, each closed by a cell in the last column. This draft's 20,520 never had two lessons up together, a lesson back after it was done, or a lesson up with a caller at the door. They found a second set of holes: a step done before its line showed, a jar left open, "first" moments that could never come again, and a waiting line that hid a text or `bed`. Each is closed in rules 3, 4 and 6 above, and those fixes have not been replayed. The model is in the project's files as `learning-design/strip_model_v3.py`.

## While you're away

**Chosen on 23 December 2026: the night passes while you're away.** However long you stay away, one night passes and no more, and leaving in the middle of a day stops the clock. The two ways, as they were weighed:

**What happens while you're away?** In most phone farming games the crops grow on the real clock. This plant needs water and a lamp at the right height every day, as the books say a plant in a pot does, so a plant left alone for real hours would wilt or the game would have to pretend somebody cared for it.

| Way | What you'd feel | Cost |
| --- | --- | --- |
| **The night passes while you're away** (chosen) | You play a day, go to bed, close the game. Next time, it's morning: the plant is taller, the phone has texts | Small. Almost only what the page shows. The tense week stays as it is |
| **The real clock** | The plant grows by the hour whether you play or not, and you drop in to water, bag and sell | A new set of rules and a new balance for watering, orders and rent. It becomes a calmer game, and a different one from the PC demo |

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
