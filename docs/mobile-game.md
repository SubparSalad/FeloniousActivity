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

*Design version 1, 23 December 2026. Not built. Each line goes in with its slice of [the grower's cut](proposals/perfect-weed-simulator.md#built-and-played-in-the-browser-first). On which day each tool is first met, what each first mistake costs and how to test it with somebody new are in [the first ten minutes](first-ten-minutes.md#after-day-one-learning-the-growers-cut).*

The cut adds a dozen tools to a strip that was made for seven steps. Five rules keep it to one line that never plays the game for you.

1. **A first-time line names the check and its sign, never the answer.** "Bend a stem. Dry ones snap." It shows when the tool can first be tried. Wherever the game allows, that is before the answer is yes, so the first thing the player feels is "not yet".
2. **Once a run, then silence.** The line goes the moment its step has been done once, and it doesn't come back in that run. The strip still keeps nothing of its own. It reads the run's tallies (branches hung, stems bent, jars filled, lids lifted, looks through the loupe, capfuls, turns of the dial), which the game keeps anyway for a harvest's last line and the result card.
3. **No line gets stuck.** Every first-time line has a second way to go: when the thing it is about is no longer there. A branch that came down unbent, a jar that was emptied, a plant that was cut. A player who does it all another way never waits behind a line.
4. **People first, then the plant, then the rest, one at a time.** A caller, a knock, a text and a bag with a time on it come before any first-time line, as they do today. Among first-time lines, one that starts from the living plant (`loupe`, `feed`, `dial`, `dark`, `pinch`) comes before one about cut bud, because the plant can't wait and the bud can. Two never share the strip.
5. **The light is on the tool, never on the answer.** The loupe lights, not the bud that is ready. The dial lights, not the 12. One exception: the first branch lights the line and not the rail by the lamp, because the good way is shown once and the shortcut is found.

| Slice | Key | The line | Lights | Shows, the first time that | Goes when |
| --- | --- | --- | --- | --- | --- |
| 1 | `look` | Look closely at what's left in the jar | The stash jar | The run's first text about a bag has been read, and there is bud left to look at | A bud has been looked at closely, or no loose bud is left |
| 1 | `price` | Look at it, then name your price | The phone | The first bag of your own harvest is sealed | The price page has been opened, or that bag is sold |
| 2 | `handle` | Something's on your door handle | The door | Plumber has left something there. Not a first-time line: it shows every time | The handle is empty |
| 2 | `hang` | Clip the branch to the drying line | The branch, then the line once it's in hand | A cut branch is in the room and none has been hung yet | A branch is clipped, on the line or the rail |
| 2 | `bend` | Bend a stem. Dry ones snap | The hung branch | The first branch has just been clipped. It bends | A stem has been bent, or the branch is down |
| 2 | `drying` | It bends: not dry. Try it again later | Nothing | A first bend didn't snap. A waiting line: it sits below everything but the rent line | A stem snaps, or the branch is down |
| 2 | `snapped` | It snapped: dry. Take it down | The branch | A bend snaps for the first time | The branch is down. From slice 3 the line reads "It snapped: dry. Take it down and jar it", lights an empty jar next, and goes when the buds are in a jar or on the tray |
| 3 | `squeeze` | Squeeze a bud: soft, lid off. Crisp, lid on | The jar | The buds in the first jar have gone soft again, about a game hour after it was closed | A lid has been lifted and a bud squeezed, or the jar is empty |
| 4 | `loupe` | Look at a bud through the loupe | The loupe | The hairs on the first plant begin to turn. The resin is not ready yet | The loupe has been used, or the plant is cut |
| 5 | `feed` | Pale lower leaves are hungry. Try the bottle | The bottle, then the can | The lower leaves pale for the first time, on a plant past seedling | A fed can has been poured on the pot, or the plant is cut |
| 6 | `choose` | Two packets now. Read both, plant one | Both packets | The pot is empty and both packets hold seed | A seed is planted |
| 6 | `dial` | This one flowers by the dial. Read its packet | The outlet timer | The first plant from the slow packet is past seedling | The dial has been turned, or the morning after it was first looked at |
| 6 | `dark` | Its night. Room light off, then the closet | The room's light switch | The timer has switched the lamp off for the first time with you awake, the room lit and the closet shut | The closet has been opened with the room dark, or that night ends |
| 6 | `reorder` | No seeds left. Text Plumber for more | The phone | Every packet is empty. Not a first-time line: it takes the place of "No seeds left to plant" | Seeds are ordered |
| 7 | `pinch` | Those small pods aren't buds. Pinch them all | The plant, never the pods on it | Male flowers have shown and the closet is open | None are left, or the day ends |
| 8 | | No new line. The result card opens by itself after the second rent | | | |

**`drying` is the only waiting line.** It says "later" and never "now". Without it a first-timer bends the stem once, sees the strip go quiet and has no reason to come back to the branch.

**The answer comes as a word at the thing, never on the strip.** A phone can't pass on what a hand feels, so every check answers with one word where the finger is: Bends, Creaks, Snaps. Crisp, Soft. Clear, Cloudy, Amber. The word says what the hand or the eye found, and the sound says the same. Neither says what to do about it.

**Lines that change on the cut's preset.** Version one keeps today's.

- `seed` ("Plant a seed in the pot") lights the shelf, not a packet, once there are two.
- `bed` reads "Nobody else is coming. Look around, or bed" while the line or a jar holds bud, in place of "Nothing left today. Go to bed". It names no station and no state.
- The plant's verb today is "Harvest (early)", "Harvest" or "Harvest (late)". On the cut it reads "Harvest (early)" only until the hairs begin to turn, which anybody can see, and plain "Harvest" from then on. "(late)" is never shown. The first word still stops a first-timer from cutting a plant that has only just flowered, which would cost the batch. After it, the resin is the player's to read. The trimming screen's own help follows the same rule.
- With bud only on the line, the scale's own reason carries the lesson: "Too damp to bag. The stems still bend."

**What the strip never says in the cut:** when to water, when to feed again, when to take a branch down, when to air a jar again, when to cut, which packet, or what to set the dial to. Those are the game.

**Done when,** for the strip in each slice: a test plays scripted first runs and fails if two first-time lines are up together, if one shows twice in a run, if one is up while a caller is at the door, if one is still up after its thing is gone, or if a careful first run opens more than one new station on a game day.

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
