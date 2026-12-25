# The browser game as a mobile game

*Version 3.2, 24 December 2026: [a quiet room has thoughts](#thoughts-in-a-quiet-room). Version 3.1: the strip has [two rescue lines](#the-two-rescue-lines) for a plant that already hangs or is past its best. Version 3: step 6 is built and measured ([the phone's pace](#the-phones-pace)). Version 2 added [After the fortnight](#after-the-fortnight). Research from the same day; store rules are research, not legal advice.*

| | |
| --- | --- |
| **Status** | [Closed on 24 December 2026](../proposals/perfect-weed-simulator.md#where-the-game-stands-today). What is built stays as it is, and nothing more on this page will be built |
| **Fits** | The [browser prototype](../../Tools/prototype/README.md), from now on. It started as a test of the PC game's first week. It is now also a phone game of its own, and has to play like one |
| **What exists** | This page, and all six steps of [the build order](#the-build-order): the goal strip, the rewards, tomorrow at bedtime, the jobs with the sticker book, texts while you were out, and [the phone's pace](#the-phones-pace). The prototype already had the shape of a phone game: upright, one thumb, four big tabs, saves, sounds, a summary that ends each day |
| **What doesn't** | [After the fortnight](#after-the-fortnight) |
| **Not here** | The Unreal demo. It keeps its quiet room and its 15-minute day: no goal strip, no pop-ups ([achievements](../design/achievements.md#when-you-see-one)). Nothing on this page changes it |

## The short version

The game already looks like a phone game. When this plan was written it didn't yet *play* like one: you couldn't see your money or your goal while you played, nothing told a new player what to do for the first minute, nothing happened between visits, and nothing asked you back tomorrow. The plan fixes those four first, in that order, and leaves out everything that sells something. The rules of the simulation stay the real ones, and the cannabis facts stay true to [the books](../research/cannabis-books.md). The one thing the browser game has to itself is its pace, a shorter day and an earlier first customer, and Settings can switch that off ([the phone's pace](#the-phones-pace)).

What keeps a player once the first two weeks are over is its own part, further down: [After the fortnight](#after-the-fortnight). Measured, a run doesn't run out of seeds so much as buyers, so that part grows the list of regulars first and puts gear on sale when the phone can pay for it.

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
| Goals that are always in sight | **Yes** | A list of jobs after the first steps, taken from the [achievements](../design/achievements.md) already designed for version one, such as *To the Gram* and *From Scratch* |
| Collections | **Yes, small** | A sticker book of those jobs, and a page for every product name you made up, with its best batch |
| A reason to come back each day | **Yes** | The phone is the hook, and it is already in the fiction: texts that arrived while you were out, once per real day, and a line at bedtime about what tomorrow brings. A streak that never punishes a missed day |
| Things keep growing while you're away | **Yes, one night** | You go to bed, close the game, and it's morning when you come back: the card shows what grew ([the choice](#while-youre-away)) |
| Short sittings | **Yes** | A 12-minute day: seven and a half minutes from waking to night instead of almost nine and a half, with the first sale around the third ([the phone's pace](#the-phones-pace)). The Sandbox's day slider still goes down to 10, to feel a shorter one. Leaving mid-day already loses nothing |
| Upgrades and unlocks | **Yes, after the fortnight** | A catalog on the phone, with the next thing always on show, greyed, with its price. Each step up switches on one of the grower's cut's specials ([After the fortnight](#after-the-fortnight)) |
| A run that's still there tomorrow, and an icon on the home screen | **Your choice** | An iPhone forgets the run when the browser closes, because the game lives inside another site's page. Its own web address would fix that and allow "Add to Home Screen". That makes the game public |

## What stays out

| Left out | Why |
| --- | --- |
| Ads, purchases, paid currency, loot boxes | Ads: yes, [picked on 23 December 2026](#how-it-could-earn-money), for later. Nothing to buy |
| Energy bars and timers that stop you playing | They exist to sell the skip. Without a shop that takes real money they're only friction |
| Notifications | A browser game can only send them once it's on the home screen, and asking early is the thing Apple says not to do |
| Leaderboards, guilds, chat | They need accounts and a server, and the game is played alone |
| Limited-time events | They need somebody running them every week |
| Starting over for a bonus ("prestige") | Losing the flat and starting again is already the game's own version of it, and a new run keeps nothing that makes it easier |
| Helpers that play for you | Crew belongs to the PC game's later versions |
| Hints that read the plant for you | Reading the plant is the skill. After the first time, the strip only says water [once the leaves hang](#the-two-rescue-lines) |
| Any reward for using drugs, and any real-world how-to | [Content rules](../content-rules.md), and Google's store rule below |

## The build order

One small step per pull request, most noticeable first. Steps 1 to 3 only change what the page shows. Steps 4 to 6 change rules, so each gets a review and the balance sweep before it merges.

| | Step | Done when |
| --- | --- | --- |
| 1 | **The goal strip** and the guided first minute. *Built* | A new player reaches the first sale without reading anything but the strip, and the jar and the rent are on screen all day |
| 2 | **Juice** on cash, finished steps, sealed bags and plant stages. *Built* | A sale feels like a payday with the sound off |
| 3 | **Tomorrow, at bedtime** and a welcome back in the morning. *Built* | The summary says how the plant stands, when the knocks start and what the rent still needs, and the morning shows what grew overnight |
| 4 | **Jobs and the sticker book**. *Built* | The game counts the version-one achievements, the save keeps them, and old saves still open |
| 5 | **Texts while you were out** and the streak. *Built* | After a real day away, one regular has written. Computed: how much easier rent gets |
| 6 | **A shorter day and an earlier first customer.** *Built* | Numbers in the tables, for the browser game only. The first sale lands inside 4 minutes. Measured: it does in every careful run and in 98% of casual ones ([the phone's pace](#the-phones-pace)) |

**How each step is built.** The page shows and the game core decides, as now. The strip works out its line from what the game already reports, so step 1 saves nothing new and every saved run keeps working. A switch in Settings (Controls, Goal strip) turns it off, which gives back the quiet room for testing the PC feel. A playtest report doesn't say yet whether the strip was on, so write it on the sheet.

**How the sticker book works.** The eleven jobs are version one's rows in `DT_Achievements`, counted by the game core (`core/Stickers.cpp`), so a count is the same for every player of the same run. A star and a count on the goal strip open the book, and so does the pause menu. A sticker goes in when the day ends, on the summary card, and gives nothing. The book stays on the device through New run and losing the flat, and travels inside a copied save. A save from before the book keeps opening and gets what it can prove: sales, harvests, the product's name and rents paid. The page keeps those even when a New run or a pasted save takes the old save's place. A damaged book is put aside and recovered from the save where it can be, and a book from a newer page is left alone. A Sandbox run with changed numbers earns nothing. A name's best batch is its heaviest harvest, because version one shows no grade.

**Why the summary doesn't say who is coming tomorrow.** The first plan said it would. But a customer texts and visits on the same day (`OrderTextFirstHour` and `VisitFirstHour` in `DT_GameRules`), and over 558 simulated nights nobody was ever booked for the next day at bedtime. Customers who book a day ahead would be a stronger reason to come back. That's a change of rules, so it belongs with step 5 and the balance sweep. Step 6 didn't add it: it moves one knock and books nobody ahead.

**Assumptions.** A phone player wants direction more than mystery in the first minute. Showing the jar's total all day doesn't spoil counting it by hand, which stays. Both are guesses until somebody new plays it.

### The strip in the grower's cut

*Design version 1, 23 December 2026. Built in the browser so far: slice 1's two rows, `look` and `price`. The other rows are not built. Each lesson goes in with its slice of [the grower's cut](../proposals/perfect-weed-simulator.md#built-and-played-in-the-browser-first). On which day each tool is first met, what each first mistake costs and how to test it with somebody new are in [the first ten minutes](../demo/first-ten-minutes.md#after-day-one-learning-the-growers-cut). On this part of the page "the drying line" is the thing in the room, and a "strip line" is what the strip says.*

The cut adds eighteen lines to the strip, for ten lessons. A lesson is one tool's round: the drying line's has four lines and the loupe's three. Six rules keep it to one line at a time that never plays the game for you.

1. **A first lesson is a whole round, said out loud.** The check ("Bend a stem. Dry ones snap"), a waiting line while the room does its part ("It didn't snap. Try it again later"), and the line when the answer turns ("It snapped: dry. Jar it and close the lid"). The first round may say the answer and what to do with it, as today's strip does for the first watering. Wherever the game allows, the check is offered before the answer is yes, so the first thing the player feels is "not yet".
2. **After the first round, silence.** The strip never speaks of that tool again in the run. The game keeps one saved mark for each lesson in a run (shown, done), so a finished lesson can't come back after a reload, and a step only counts if it was done after its line showed. A curious tap on the loupe on day 2 doesn't use up the loupe's lesson. This is new: today the strip keeps nothing and the game counts none of this.
3. **No line gets stuck.** Every lesson's line has a second way to go: when the thing it is about is gone (a branch sold off the drying line, a jar emptied, a plant cut or dead), when there is nothing left for it to ask (the pot is planted, the closet is shut, the balls are gone), the next morning for the lines that can wait, and for any line a full game day after it first showed. A line that goes that way gets no tick and no sound, because nothing was finished. Its lesson hasn't been had either: it is offered again the next time its moment comes, and not before. So in the table "the first" means the first since the lesson was last offered, and every lesson shows only until it has been had.
4. **The door first, then the plant, then the phone, then the bud.** A caller or a knock comes before everything, and day 1's first chores keep their place. Then a lesson that starts from the living plant (`loupe`, `ripe`, `feed`, `dial`, `dark`, `pinch`), because a plant can't wait. Plant lessons go ahead of the phone for one game hour at most, counted from the first of them. Then texts and bags with a time on them, as today. Then `handle`, then the other lessons, with `price` and `look` last. Then the day's chores, where `choose` sits in `seed`'s place, a customer's hour and `bed`, as today. Then the waiting lines, and last the rent. One line shows at a time. When two lessons are due together, the newer one shows: the older has had its time on the strip.
5. **The light is on the tool, never on the answer.** The loupe lights, not the bud that is ready. The dial lights, not a number on it. One exception: the first branch lights the drying line and not the rail by the lamp, because the good way is shown once and the shortcut is found.
6. **A waiting line says "later", never "now".** There are three, one for each round that takes time: `drying`, `airing` and `ripening`. They light nothing. One holds the strip from its check until the player turns away from that spot, so the middle of the round is always seen. A caller, a text, a bag with a time on it and `bed` still come first. After that it shows only when nothing but the rent would, and it goes a game day after its check at the latest.

| Slice | Key | What the strip says | Lights | Shows when | Done when | Goes without a tick when |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | `look` (*built*) | It's what they're used to. Look closely | The stash jar | The run's first text about a bag has been read and bud is left in the stash jar itself. Every later one read is its next moment | The stash jar has been looked at closely | The stash jar is empty, or the next morning |
| 1 | `price` (*built*) | Look at your bud, then name a price | Your own jar or bag, then the phone | A bag of your own harvest is sealed | The price page has been opened after a close look | That bag is sold, or the next morning |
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

**In the room from the first minute.** Once its slice is in, each tool is in view from day 1 of a run: the drying line, the empty cure jars, the loupe, the bottle. One that can't be used yet says why when it is tapped ("Nothing to hang yet"), as the scale does today. The slow packet joins them on day 3 ("The pot's taken"), and the timer comes with it. A phone game shows the next thing locked. Here the lock is a reason.

**The lamp gets no new line.** Version one teaches the chain on day 1, and every morning starts facing the plant and the lamp. The slow plant is where that habit is first needed, because it grows past a metre: its packet says it grows tall, the summary already has its line for a lamp too close, and what a lamp left alone costs is [counted](../demo/first-ten-minutes.md#what-appears-when).

**Lines that change on the cut's preset.** Version one keeps today's.

- `seed` ("Plant a seed in the pot") lights the shelf, not a packet, once there are two. Today the strip can light one thing only, so lighting two at once is part of slice 6.
- `bed` reads "Nobody's due. Look around, or go to bed" while the drying line or a cure jar holds bud, in place of "Nothing left today. Go to bed". It names no place and no state.
- The plant's verb today is "Harvest (early)", "Harvest" or "Harvest (late)". On the cut it reads "Harvest (early)" only until the hairs begin to turn, which anybody can see, and plain "Harvest" from then on. "(late)" is never shown. The first word still stops a first-timer from cutting a plant that has only just flowered, which would cost the batch. After it, the resin is the player's to read. The trimming screen's own help follows the same rule. Turning hairs are new: the plant's picture has to show them, and a number says how long before ripe they turn.
- With bud only on the drying line, the scale's own reason carries the lesson: "Too damp to bag. The stems still bend."
- At the two largest text sizes the strip takes up to three lines. Today it takes two, and its longest line already clips on a phone 320 pixels wide.

**What the strip never says twice:** when to water, when to feed, when to take a branch down, when to air a jar, when to cut, when to raise the lamp. It never says at all which packet to plant or what to set the dial to. Those are the game.

#### The two rescue lines

*Built, 24 December 2026.* Somebody who did only what the strip said lost their first plant on day 4, because it had nothing more to say about it. So it speaks once more, when the harm is done and anybody can see it:

| Key | What the strip says | Lights | Shows when |
| --- | --- | --- | --- |
| `wilt` | The leaves hang. Fetch the watering can. With the can in hand: Pour until the soil turns dark | The can, then the pot | The soil is pale and the leaves hang 30% of their way down or more. Never over dark soil: leaves hang from too much water too, and then there is only waiting |
| `late` | The buds are past their best. Harvest | The pot | The plant is past ripe, which its own button says as well: "Harvest (late)" |

- **Late on purpose.** By then growth or strength is lost, so somebody who reads the plant is always ahead of the strip. Played on the first plant: 12.6 g for doing only what it says, 15.3 g for watering when the soil turns pale, and 22.1 g for also moving the lamp and cutting when ripe. It never says when the soil starts to dry or when the buds are ripe.
- **Their place:** after the door, the texts and the bags with a time on them, and before the lessons, the chores and bed. A plant that starts to hang lives about two days more.
- **They can come back,** every time it happens. They aren't lessons, so nothing is saved, and neither ticks off what stood there before it.

#### Thoughts in a quiet room

*Built, 24 December 2026.* Every morning before the first text, and on an afternoon with nobody due, the strip had nothing to ask and nothing happened for up to 88 seconds. Now your character thinks something, in the box where they already speak: "Somebody downstairs is sawing something. I've decided it's wood."

- **When:** after 20 seconds in which nothing could be seen or heard. Something you do holds a thought back for 8 seconds, so it doesn't talk over your hands. Both numbers are in [`tuning.csv`](../../Tools/prototype/tuning.csv).
- **Never while something waits for you:** the closet, soil or seed on day 1, a text you haven't read, a knock or a caller, the scissors, a batch to name, or the bed once it lights up.
- **Each line once in a run,** in the order of the table, with its own lines for the morning, the afternoon and the evening. When a part of the day has none left, it is silent. Most are gone in the first days, which is when a new player wonders whether anything is happening.
- **It changes nothing else.** It rolls no dice and gives no advice. Eighteen robot sittings gave the same money, sales and plants with and without it.

The words are in `DT_Barks`: [what a line may say](../../Data/Story/README.md#lines-for-a-quiet-room). The longest silence in the first ten minutes went from 88 seconds to 21.

**Done when,** for the strip in each slice: a test plays scripted first runs and random ones, and fails if two lessons are up together, if one comes back after it was done, if one is up while a caller is at the door, if one is still up after its thing is gone, or if a lesson's line stays up for more than a game day. The table was played twice by random two-week players in a model. The first draft's 20,400 players found nine holes, each closed by a cell in the last column. This draft's 20,520 never had two lessons up together, a lesson back after it was done, or a lesson up with a caller at the door. They found a second set of holes: a step done before its line showed, a jar left open, "first" moments that could never come again, and a waiting line that hid a text or `bed`. Each is closed in rules 3, 4 and 6 above, and those fixes have not been replayed. The model is in the project's files as `learning-design/strip_model_v3.py`.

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

## The phone's pace

**Built on 23 December 2026, as step 6.** The browser game plays the first week at a pace of its own: the [grower's cut](../demo/one-room-demo.md#the-growers-cut-what-makes-it-a-weed-simulator), which new runs play by, on a shorter day. The PC demo keeps its numbers and never reads these.

**What you feel.** The phone still buzzes late in the first morning, which is now about two minutes in. Say yes, and the knock comes about a minute later instead of five, so the first sale lands around the third minute, inside a first short sitting. Take your time and nothing is lost: that first text waits until the evening, and a late yes gets an hour's notice. Days are a little shorter: seven and a half minutes from waking to bedtime instead of almost nine and a half, so a week up to rent day takes 53 minutes of play instead of 66. A customer at the door still waits 75 real seconds. Nothing else about the week moves: every later customer knocks in the evening, the first plant is cut on the same day at the same weight, and the rent is the same.

**The three numbers.** They have a row of their own, `Phone`, in `Data/Core/DT_GameRules.csv`, next to `GrowersCut`, the rules it copies.

| Column | GrowersCut | Phone | What it does |
| --- | --- | --- | --- |
| `RealMinutesPerGameDay` | 15 | 12 | Real minutes in one game day. You're awake from 7 a.m. to 10 p.m., which is 9.4 minutes at 15 and 7.5 at 12 |
| `DoorWaitMinutes` | 120 | 150 | Game minutes a customer waits at the door. Raised so that it stays 75 real seconds |
| `FirstVisitHoursAfterText` | 0, which means off | 2 | Game hours from the first text of a run to that customer's knock, on a quarter hour: 53 to 60 real seconds. A text nobody has answered waits until 6 p.m., and a yes with less than an hour to go moves the knock to an hour after the yes. Only the run's very first customer. Everybody after them knocks from 6 p.m. |

Every other column of the `Phone` row has to equal `GrowersCut`'s, and `python3 Tools/check-data.py` stops if one doesn't, so the two weeks can't drift apart. A number they share, such as the starting price, is changed in both rows.

**Turning it off.** **Settings, Controls, Phone pace.** Off is the PC demo's pace: a 15-minute day and a first knock in the evening.

- **It counts from your next new run.** A run keeps the pace it started with, because its save remembers which row it plays by. **Continue**, a save pasted in from another phone and a run begun before this change all go on as they were.
- **The game says when a run is at phone pace:** on a card on the pause screen, and at the top of the playtest report. The report's target times and its simulated players are still the PC demo's, at either pace.
- **The Sandbox follows the switch.** Its sliders move the numbers of the row the next run plays by, so with Phone pace on the day slider's own mark sits at 12 minutes.
- **It is checked on every change** by `bash Tools/test-prototype.sh`: [what is checked](../../Tools/prototype/README.md#what-is-checked), number 10.

**Measured.** Robots played the real game core, the same code the page runs: 200 runs as a careful player and 200 as a casual one, each from day 1 to day 7. Times are real minutes from the start of a run, in the middle run of the 200.

| | PC pace (`GrowersCut`) | Phone pace (`Phone`) |
| --- | --- | --- |
| First text | 2.5 | 2.0 |
| First knock | 7.5 (6.9 to 8.8) | 2.9 |
| First sale, careful player | 7.7 | 3.1, and by 3.6 in 19 runs of 20 |
| First sale, casual player | 7.8 | 3.3, and by 3.7 in 19 runs of 20 |
| First sales inside 4 minutes | none | 100% careful, 98% casual |

The 2% that miss are casual players who held their price when the customer haggled, and lost that sale. A careful player had a bag sealed before the first knock in every run. The plant is untouched for those two: their first harvests are the same at either pace, on day 5 (23.2 g careful, 20.6 g casual). A player twice as slow cuts 2% less, 20.2 g instead of 20.6, because their slow taps take more of the shorter day. Worked out from the tables, not measured: the first text comes between 10 a.m. and noon, so the first knock can't come later than 3.4 minutes in.

**Why it took a new number.** The first try was to move numbers the tables already had.

| Tried | First sales inside 4 minutes |
| --- | --- |
| The PC's numbers: a 15-minute day, knocks from 6 p.m. | none |
| The best of 96 mixes of day length (15, 12, 10 or 8 minutes), first knock hour (6, 4 or 2 p.m., or noon) and text hours: an 8-minute day with knocks from noon | 73% |
| A 12-minute day, and the run's first customer 2 hours after their text | 100% careful, 98% casual |

Even with knocks from noon, one can still fall as late as 9 p.m. Moving every knock earlier was turned down as well, for what it did to the rest of the week: the players who go to bed early lost $39 to $77 a week in missed sales. So one customer moved, the first of a run, and the week after them is the one that was already balanced.

**The money didn't move.** Eight kinds of robot player, [the balance sweep's](../balance/week-one.md#the-players), played 500 weeks each at every day length from 15 minutes down to 8. Rent was paid as often as at 15 minutes, and the money left after rent in a typical week was the same at every length.

| Player | Left after rent |
| --- | --- |
| careful, casual, slow | $171 |
| careless | $69 |

**Why not shorter.** [The grow cycle](../proposals/perfect-weed-simulator.md#one-grow-as-it-plays) will add drying, jars and feeding to a day. Counted at 3 seconds an action:

| Game day | Awake | A cutting day's 72 actions take | A normal day's 30 take |
| --- | --- | --- | --- |
| 15 minutes | 9.4 minutes | 38% of the waking day | 16% |
| **12 minutes** | **7.5 minutes** | **48%** | **20%** |
| 10 minutes | 6.3 minutes | 58% | 24% |
| 8 minutes | 5.0 minutes | 72% | 30% |

12 is the shortest day that leaves room: the chores of the busiest day take under half of it.

**Assumptions,** each a guess until somebody plays:

- **The action counts.** 72 actions on a cutting day and 30 on a normal one, at 3 seconds each, are an estimate. The grow cycle's hand work isn't in the game yet (its rules are built), so nobody has counted a real day of it. Its design also sized its windows for a 15-minute day: the stem snap is two game hours wide, which is 75 real seconds at 15 and 60 at 12.
- **Four minutes** is the build order's line for a first sitting. A typical sitting lasts 3 to 3.5 minutes, so a first sale at 3.1 only just fits one.
- **A robot knows where everything is.** A new player reads, looks around and taps the wrong thing, so their first sale will come later than a robot's.
- **The money robots work by the game's clock,** so a shorter day can't hurry them. Their result shows that a shorter day leaves the week's money alone. It can't show whether a thumb keeps up, which is what the action count stands in for.

**What to watch when you play.** Start a new run with Phone pace on, and keep a real clock beside it.

- **Is a minute enough?** The text's card says "Knocks around" and the hour, and the strip repeats it. Say yes within about 20 seconds and the knock comes 53 to 60 real seconds after the text; that customer waits 75 more at the door. Is the first bag weighed and sealed by the knock, or does somebody stand there while you learn the scale?
- **Do you answer the first text late?** It waits until 6 p.m., and a late yes brings the knock an hour after your yes (30 real seconds). Does an hour feel like enough to weigh and bag? In the robot runs, saying yes within 30 seconds still made a sale inside four minutes every time, and after a minute, two times in three. Every later text runs out at its knock time, as on the PC.
- **Does the text cut into the planting?** It can come a minute and a half in.
- **What happens after the sale?** Only one customer comes on day 1, and now they've been and gone by early afternoon. Does a new player go to bed, or wait for a knock that isn't coming?
- **Does anything feel rushed?** The day, at seven and a half minutes, and the 75 seconds at the door.

## After the fortnight

*Design version 1, 23 December 2026. Nothing here is built. It is for the browser game only: the Unreal demo's versions keep their order, which is decided at the fun check. It assumes the [grow cycle's eight slices](../proposals/perfect-weed-simulator.md#built-and-played-in-the-browser-first) exist: prices that follow the bud, the line, the jars, two packets, the timer, seeds by text, and a result card after the second rent with a **Keep playing** button. This part is what that button leads to. It stays in the one room.*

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
| Big goals cut into small steps with the next milestone in sight | [Google Play on games that retain](https://medium.com/googleplaydev/understanding-games-that-retain-1847b16c86a7) | The strip shows the next parcel beside the jar and the rent. Behind them, on every card, is the far goal: moving up, a sticker the run goes on after |
| Timed events and guilds | The idle-games page above | Still out ([What stays out](#what-stays-out)). The daily reason to come back is step 5's texts. A new number and a parcel on its way add to it, and both belong to the game |

### Four small parts

**The block grows who buys, the catalog grows what you can make, the room answers each step up, and the record shows you getting better.** All four rest on one mechanism. The grow cycle's design lets a table row into play when its version is low enough or its slice is on the preset's list, with one function to answer that everywhere (designed, not built yet). This adds one more place for that function to look: **the run's own list of slices.** So a special is what the grow cycle said it would be: one more slice name. A slice gets on a run's list in only two ways, and neither is luck: a parcel arrives, or a set number of mornings pass after something else happened.

**1. The block.** From the morning after the first result card, a regular who has had two fair bags from you since they last sent anybody passes your number on, and a new adult regular texts for the first time. A fair bag is one within that regular's own tolerance for weight, sold and not refunded. A light bag sets their count back to nothing, and pre-rolls don't count. One new number a week at most, six in all. Nobody leaves for good, so the chain can't break.

- The first two are in the story already: Tobes, Kai's friend, and Wren, Nadia's. Here they come without fake bills, credit, or anybody they vouch for. Four are new rows, and at least one buys quarters.
- It doesn't use trust. Computed from the robots' own sales, counted from day 15: a new number every seven days for both players, the first on day 21 (careful) or 24 (careless). With the first fortnight's bags counted too, the first comes the morning after the card.
- **The phone says why it is quiet.** A regular whose week's money is gone says so ("that's me till Friday"). One who is about to send somebody says that too. Without those lines a quiet phone and full jars teach the wrong lesson: grow more.

**2. The catalog.** The phone gets a second page. In the story the gear comes from Denise at the garden store, in version 4, with a driver at the door. The browser borrows her shop as a plain list and a parcel on the mat. Her lines, and the driver who can see the grow, stay with version 4.

- Seeds stay with Plumber by text. Everything else is a row in `DT_Equipment`, at the price it has there. A notebook and soft ties are new rows.
- **Everything is on sale from the first morning, if you can pay.** The developer picked this on a card on 23 December 2026, in place of lines that opened with the numbers on the phone. A line you can't pay for yet is greyed, with its price. [Lamps, pots and buying gear](../proposals/lamps-and-gear.md) has what each piece gives and when players can afford it.
- **Ordered tonight, on the doormat in the morning.** The bedtime card says a parcel is coming.
- Once this week's rent is in the jar, the strip shows the next line beside it. The catalog warns once when an order would leave less than the rent due within two days. Buying anyway is the player's own risk.

**3. The room answers.** A step up brings its trouble with it, a set number of mornings later, and never two new rules on one morning. The trouble comes from the size of the grow, not from buying its cure. The mornings are counted from the parcel, or from the first card if that is later. The cure is always on sale, so a player who thinks ahead is ready, and it cuts the trouble down without ending it. Money the room takes, a refund or a fee, never falls due on a rent day: it waits until the morning after.

**4. The record.** The result card comes back every 14 days and compares the fortnight with your own best: the most taken, the most fair bags, the best mark a harvest got. It needs no parcel.

- **Moving up is an offer on that card, it costs its sum, and it doesn't end the game** ([picked on 23 and 24 December 2026](../to-review/open-choices.md#picked-on-the-cards)). Every rent paid and the sum in the jar, and Plumber makes the offer the story already has: two rooms and a basement on Calder Street. Say yes and the sum leaves the jar as the deposit. Not yet is an answer too, and the offer is on the next card again. It earns a sticker, and the run goes on for as long as you like ([the ladder](../demo/growing-bigger.md)). What there is to do after that, once every step up is in: breeding and naming your own strains, better records on each card, and the jobs still open in the sticker book.
- **The card is a bookmark.** The last two are kept, and a run that loses the flat can go back to either, whole, with its records as they stood. The card for a lost flat says which rent failed and by how much.
- **Going back draws new luck** ([picked on a card, 24 December 2026](../to-review/open-choices.md#picked-on-the-cards)). Every chance in the days after that card is drawn afresh: who pushes for a discount, who walks, and what a seed that hasn't shown itself yet turns out to be. So nobody replays a fortnight with the answers known, which [the exploit hunt](../research/exploit-hunt.md#5-result-cards-are-an-undo-that-knows-the-future) found was a free undo. What the card already shows stays as it was. Closing and opening the game still changes nothing.
- The journal (special S8, a notebook from the catalog) adds the page behind each number. It is Ash's grow journal, which version 4 already plans, with its pages already written.

### Each step up, and how the room answers

**The order is my recommendation and an assumption: you haven't picked any specials, and any line can be moved or dropped.** It follows three rules. Gear is on sale at any time, and its price sets the order. The cheapest comes first. A rule that takes something away arrives only after the thing that makes it fair. As specials that is S8, S9, S1 with S2, S3, S7, S6, S4, S5.

| Step up | Opens | What it's for | How the room answers, mornings later | What you do about it |
| --- | --- | --- | --- | --- |
| **The block** | The morning after the first card: one new number a week | Buyers: the only thing a careful grower is short of | 4 mornings after the first new number, **tastes (S9)**: a regular scores a jar by their own weights for strength, smell and look, and tips for the scent they like. 3 mornings after the seventh number, **old jars fade (S7)**. 3 mornings after the eighth, **the damp bag (S6)**: the bag no longer refuses damp buds | The right jar for each regular. Sell the old jar first, or roll it. Bag it damp for a heavier bag tonight, and find out |
| **Rolling papers,** $3 | With the first card | Crumbs and spare bud leave one gram at a time, for a regular's change | Nothing | |
| **A notebook,** $4 | With the first card | **The journal (S8)** | Nothing | |
| **More pots, a second lamp and the tent,** sold one by one, $5 to $80 | Any time | More pots under the lamps you own, by [the light rule](../to-review/open-choices.md#lighting-more-than-one-plant): strongest in the middle, weaker toward the edge. The second lamp lights the edge, or gives a plant its own hours. All a careless grower is short of is bud, and this adds it. Two packets growing at once. It fills the empty days | The next morning, **bag seed (S2):** Plumber sends a few free seeds found in a bag, and half are male. 5 mornings on, **air (S3):** damp, still air rots buds | Find the male and pull it before it seeds the pot beside it. A clip fan, $18, and a meter, $11 |
| **The 100-watt lamp,** $110 | Any time | Heavier, denser harvests from a packet that can use the light | 5 mornings on, **smell (S4):** a neighbor notices, first as a note under the door | The filter kit, $70 |
| **Soft ties,** $4, and **the 200-watt lamp,** $190 | Any time | **Bending (S5):** a tall plant tied down to fit under a stronger lamp | Nothing: bending is the skill | |
| **Moving up** | An offer on every card from day 28, paid out of the jar | A sticker, not an ending | Plumber's offer, and the run goes on with what is left in the jar | |

For a player who keeps pace that is something new every three to seven days: numbers on days 16, 23, 30, 37, 44 and 51, tastes on day 20, the kit on day 31 with bag seed the day after and air on day 36, the lamp on day 38, fading on day 40, smell on day 43, bending on day 45, the damp bag on day 47, and the cards on days 28, 42, 56 and 70. Every wait is a number in the table. Those days are from when gear waited for numbers on the phone. Now that it's on sale at any time, [the new ledger](../proposals/lamps-and-gear.md#does-it-pay-computed) has the days for pots, lamps and the tent.

### The slices

One pull request each, in this order, each playable alone in the browser. Rules are plain C++ in the simulation with tests, numbers are table columns, and the page only shows. "Target" is what the month has to measure before the slice counts as done, with the same robot players each time. Numbers in a target that aren't measurements from above are assumptions to tune.

| | Slice | Rules | Data | The save keeps | Target, measured |
| --- | --- | --- | --- | --- | --- |
| B1 | **The block** | New, small: the run's own slices, and a friend sent by counted fair bags with trust off. The simulation has referrals, but they need trust and dice. A sale already records what a fair bag needs; nothing counts them per regular yet | Six regulars in `DT_Customers`: Tobes and Wren without fake bills or credit, and four new adults, already written: [Opal, Dusty, Winslow and Midge](../story/characters.md#opal) are in the tables as Version 6, asleep. Their lines are in `Data/Story/DT_Barks.csv`, with the two that say why the phone is quiet. Two numbers on the preset: fair bags per friend, days between new numbers | The run's slices, fair bags counted per regular, who has sent whom | The careful robot takes at least $400 a week by week 5 (computed with plain rows: $408; today $204), and days with no order fall from 4 a week to about 2. The careless robot's week doesn't fall below today's $204. A robot that only sells light bags gets no new number |
| B2 | **The catalog and the first parcel** | New: catalog lines, orders, the parcel, the warning. On: pre-rolls, changed for this preset to take any bud, one gram and one paper at a time from any tray. The simulation has pre-rolls for shake only, six grams at a time, and the browser's game core doesn't call them yet | The catalog's rows in `DT_Unlocks`, with a new kind of grant for a slice and a wait in mornings. `RollingPapers_50`. The page's own timings in `tuning.csv` | Open orders, parcels arrived, pre-rolls | No crumbs over 1 g left unsellable on day 28 (today 7.4 g). Pre-rolls bring the careful robot $25 to $60 a week: $60 is the most that three a visit allows, by arithmetic on the measured visits, not by play. Rolling never beats bagging the same bud for a regular who would have bought the bag. No order leaves a run short of rent without the warning having shown |
| B3 | **The card every fortnight** | The card repeats on a new preset number of days; `DemoLengthDays` stays the first card's day. Records, two bookmarks, the moving-up offer, its payment and its card | `MovingUpSavingsUSD` on the browser's preset (0 there today; $140 is the full demo's). `DT_TrackedStats` rows for the records. The sticker and Plumber's words | The best of each record, cards shown, the two bookmarks | Every line on the card is true over 200 random fortnights. No record rises in a fortnight of only watering and sleeping. A run sent back to a bookmark plays on exactly as a run saved there. The careful robot can pay for moving up on day 56 or 70 and never on day 42 |
| B4 | **The journal** (S8) | New: the journal writes from the event list, and only what the player did and saw. A page shows once the player has met the thing it is about | A notebook row in `DT_Equipment`. The `Journal_` lines already in `DT_Barks` | Journal pages | No page shows a number the room hides, checked against a list of what a page may show. A run replayed from its session log writes the same pages |
| B5 | **Tastes** (S9) | A regular scores a jar by their own weights, and a liked scent adds a tip on top of your price. A wrong scent takes nothing off. What each regular said goes on their page in the journal | `PreferredScent` and the three weights are in the rows already. One preset number for the tip. New remarks in `DT_Barks` | Nothing new | The right jar for each regular takes at least a tenth more over a fortnight than the oldest jar first, for a robot that never changes its price |
| B6 | **A second pot** (S1) | The core's one pot becomes two, and everything a pot does takes "which pot". Lamps are counted apart from pots: a plant gets light by where it stands ([the light rule](../to-review/open-choices.md#lighting-more-than-one-plant)). Has its own spec: [lamps, pots and buying gear](../proposals/lamps-and-gear.md), in twelve small steps | `GrowTent_2x4`, `Pot_11L`, `Lamp_GC75` | Each pot's plant and lamp, as the one pot is kept today | Days with nothing to do fall to at most 1 a week (today 3 to 4). The days in [the spec's ledger](../proposals/lamps-and-gear.md#does-it-pay-computed) hold. The busiest day stays under 130 taps (a one-pot harvest day is 87 today), and the robot misses no knock for chores |
| B7 | **Bag seed, the male, and your own cross** (S2) | Has its own spec: [your own cross](../proposals/your-own-cross.md), in eleven small pull requests. On: a seed's sex, and pollen in the closet. New: seeds that need time to ripen, an envelope of ten, and [the cross you grow gets the name you type](../to-review/open-choices.md#naming-your-product). Plumber's gift by text. Its rules half waits for nothing. Its page half needs the grow cycle's slices 6 and 7, and from the pollen on it needs B1 and B6 | Bag seed and a regular Afghan Kush in `DT_Seeds`: half male, free and $8 ([why](../research/cannabis-books.md#the-seed-types)). `DT_GeneticsRules` | The crosses and their names, the envelopes, each plant's genes | A male pulled within a game day of showing costs nothing but the pot's time. Left in, he costs the plant beside him about a third of its price. A first cross sells for about an eighth less than the bought strain it came from |
| B7b | **The F1 packets** | New, small: a packet made from two steady parent strains, which the simulation can already cross, and one number for how much seed a plant sets. On sale once you have bagged a cross of your own | Two rows in `DT_Seeds`, Northern Lights x Maui Wowie as an F1 ($20) and as its seedless triploid ($36). [What they are](../research/cannabis-books.md#the-seed-types) | Nothing new | Under the same care, two F1 plants land within a tenth of each other. Seeds saved from one spread at least four times as wide (measured on the demo's rules: seven times). Beside a loose male, the triploid loses under 2 percent of its weight |
| B8 | **Air** (S3) | On: the room's air, as the simulation already models it, with bud rot alone from its list of troubles. Today one switch turns on all of them, so that needs a new column. The air takes over from "how it was hung" on the line | `Fan_Clip`, `Meter_ThermoHygro`, `DT_GrowRoomRules`, `DT_GrowProblems` | The room's air, the fan's switch | Two plants in a closed tent with no fan meet rot weather at least one night in three. With the fan, at most one in ten. The first rot costs a branch, not the harvest |
| B9 | **Old jars fade** (S7) | Strength and smell slide with a jar's age. The count starts the morning the rule comes on, so no jar drops overnight | New columns in `DT_PlantRules` | When each jar's count began | A jar loses nothing in its first week and no more than a fifth of its price per week after. Jars held for a month always take less than selling steadily |
| B10 | **The damp bag** (S6) | Bagging damp is allowed, weighs more, and can mold in the bag | The damp limits in `DT_PlantRules` | Each bag's damp | The damp bag takes more tonight and less over the fortnight in 95 of 100 runs. A moldy bag costs a refund and that regular's next order, never the regular |
| B11 | **The 100-watt lamp and the neighbor** (S4) | Measured first, per packet: what the lamp adds. On: smell from the plants and the line. New: one neighbor. A thin slice of version 2, with its own short spec first. Recommended: a note under the door, then a fee from Mr. Pruitt on the next rent, never the flat | `Lamp_SP100`, `Exhaust_FilterKit` (its row cuts smell by a share), the neighbor's row and lines | What the neighbor has noticed | The lamp pays for itself within three harvests for a player whose bud runs out before the texts do. Under it, a flowering plant with no filter is noticed within a week. With the filter, two plants are not, and a room hung full still can be |
| B12 | **Bending, and the 200-watt lamp** (S5) | New: a stem tied down grows sideways. Its own short spec first. Northern Lights Auto can't use the lamp's full strength, so it is for Maui Wowie | `Lamp_SP200`, a ties row in `DT_Equipment`, columns in `DT_PlantRules` | Each tie | A tied plant under the big lamp gives at least 15 percent more than one that grew into it. A careless tie snaps one branch |

**What has to be in first.** The grow cycle's slice 1 (the preset's slices, prices that follow the bud, and the kept sweep these targets are measured with) before B1. Its slice 6 (two packets, the timer) before B5 and B6 mean anything, and its slice 7 before B7. Its slice 8 (the result card) before B3; until then B1 starts on day 15. And a run has to still be there next week: on an iPhone that needs the game's own web address, which is your open choice in [What fits](#what-fits-and-what-the-player-gets).

**What B6's spec settled.** [Lamps, pots and buying gear](../proposals/lamps-and-gear.md): three pots in the closet and four more in a tent. A plant as far to the side as the lamp hangs above it gets half the middle's light, and two lamps add up. Plants under one lamp share its hours, so an autoflower beside a plant that flowers by the timer gives something up. Every piece is sold by itself. The closet and the tent are two airs, so a male seeds only the plants beside him. Seeds found in a seeded harvest can be planted from B7 on.

**What B7's spec settled.** [Your own cross](../proposals/your-own-cross.md): an envelope holds ten seeds and the shelf holds three envelopes. Two seeds are the same cross when they have the same two parent strains, so one name covers it and all its generations. A label names both parents until you do. Measured on the way: bag seed never beats bought seed, so its job is to be the first male and not to pay.

**Files.** Every slice touches the same three places, so they are built one after another, not side by side: the simulation (`Plugins/FeloniousSim`: `RegularsModel` for B1, a new small model for the catalog from B2 on, then the model each rule lives in), the game core (`Tools/prototype/core`), and the page (`Tools/prototype/web`: `phone.js` for the catalog, `door.js` for the parcel, `goals.js` for the strip, `cards.js` and `morning.js` for the cards, `closet.js` and `plant.js` from B6 on). Each adds its commands to `interface.md`, a saved game to `build/old-saves` and a check to `Tools/test-prototype.sh`. Rows that only this part uses come into play by slice alone, so the full demo doesn't pick them up by version, and `Tools/check-data.py` has to learn that a run can add a slice. The page has to stay under 1,200 KB before the game opens and stands close to that, so each slice says what it adds and makes room first. The words, the regulars' rows and the drawings can be made beside the code.

**The whole month, measured.** A month of play is taken as days 15 to 70: eight more rents. That is an assumption of two game days per real day, from sittings of 3 to 8 minutes, 4 to 6 times a day. The targets for the whole: something new at least every seven days up to day 56, and never two rules on one morning; a careful robot takes $400 a week by week 5 and earns the moving-up sticker on day 56 or 70; a careless one has the tent kit by day 35 and never loses the flat to a parcel it was warned about; and growing the room earns that sticker at least a fortnight sooner than buying nothing. The run itself has no last day.

### Failure, saves, debug and links

- **Goes in:** what the player orders, which pot gets which seed, which jar goes to which regular, when a jar is sold. **Comes out:** grams, the report card's marks, the regulars' words, cash, new numbers on the phone, the next line of the catalog, and the records.
- **Ways to fail, mildest first:** a light bag that sets a regular's count back; a parcel that leaves the jar short before rent (warned once); a jar gone stale; a moldy bag; a rotten branch; a seeded harvest; a note under the door; a missed rent. A missed rent still loses the flat. After the first card the run can go back to one of its last two cards, so the most it costs is a fortnight or two. **What a new run keeps:** the sticker book, the journal and the pages for your product names. Nothing that makes it easier, so it is not "starting over for a bonus".
- **Saves:** a slice only ever gets added to the run's list, so an old save opens as a run with an empty list and plays as it did. A run that passed the result card before B1 exists gets the block the next morning. Every chance in this part (a seed's sex) is drawn from the run's own number, so reopening the page or a second tab never rolls it again. Going back to a card is the one exception, by the developer's pick: the run keeps a count of its trips back, saved with the run, and that count is mixed into the run's number, so the fortnight after the card plays with new luck. An old save opens with a count of 0, and friends in a shared room share the count, so their games still match. Each slice adds a saved game from before it to the old-saves check.
- **Debug:** the Sandbox shows the run's count of trips back, and its "Jump to" list gets: the morning after the result card, a new regular's first text, a parcel on the doormat, each answer on its first morning, two plants in flower, a jar past its best, a card that makes the moving-up offer. A Sandbox switch puts every slice on at once, to test rules together. A Sandbox run with changed numbers or a jump earns no stickers and no records. The Unreal debug room gets the same as `fa.` commands when these rules reach Unreal, which is not now.
- **Links:** the [grow cycle](../proposals/perfect-weed-simulator.md#one-grow-as-it-plays) (the preset's slices, the stations, the result card), steps 4 and 5 above (the sticker book, texts while you were out), [achievements](../design/achievements.md), the [story](../story/demo-story.md) for Tobes, Wren, Denise and the moving-up ending, and [the one-room demo](../demo/one-room-demo.md), whose versions 2 to 6 own these rules in Unreal. Pre-rolls are sold, never used, and every regular is an adult ([content rules](../content-rules.md)). The journal is a diary of what happened and never a manual.

### Assumptions, yours to reverse

1. **The order,** and that all nine specials are in. Dropping one is deleting its row.
2. **Decided by the developer, 23 December 2026: gear is on sale at any time, if you can pay.** It replaces my pick, a catalog paced by the numbers on the phone. Measured, a careful player can own the full closet on day 1 and the tent on day 8. The tent starts to pay when regulars order bigger bags, which the developer picked the same day ([the rule and the ledger](../proposals/lamps-and-gear.md#regulars-order-bigger-bags)).
3. **New regulars are certain, not lucky:** two fair bags, one new number a week at most, six in all.
4. **Decided by the developer, 23 December 2026: plants share a lamp,** by real light rules, and the game is about buying equipment and growing bigger ([the light rule](../to-review/open-choices.md#lighting-more-than-one-plant)). The days and money above were measured as if a kit doubled the harvest. [Lamps, pots and buying gear](../proposals/lamps-and-gear.md) measured them again.
5. **The card is a bookmark.** The hard way, where a lost flat in week six means day 1 again, is how the first fortnight plays and stays so. A seed that hasn't shown what it is by the card is drawn afresh on going back too, even one already in an envelope: my pick, because otherwise the lost fortnight still tells which seed is the male.
6. **Moving up at $4,000,** up from $1,000, paid out of the jar as the deposit on the next place (the developer's pick, 24 December 2026). It's no longer the end of the game. With the gear on sale from day 1 and bigger bags from day 15, a careful player has $1,000 by day 27 to 33, and passes $4,000 between the cards of day 42 and day 56 ([the ledger](../proposals/lamps-and-gear.md#does-it-pay-computed)). The number is set when that gear is built.
7. **Two game days per real day** is the pace everything above is spread over.

### Ways not taken

- **The power bill.** The row exists (`Electricity`, version 2). Even burning all day and night, the 100-watt lamp would add $3.06 a week, while the row's baseline of 10 kWh a day costs $12.74 a week and has nothing to do with growing. A rule that small isn't worth its line on the summary here. It belongs with version 2, where a jump in the bill is something a watcher can see.
- **Deeds that open a rule** ("keep a jar ten days", "a day with more orders than bud"). The first draft had them. Played against, each could be farmed, missed for ever or left to luck, and one missed deed hid the rest of the game. A count of fair bags and a set number of mornings can't be gamed and never stick.
- **Parcels in one fixed order, with moving up as the last thing to buy.** The second draft. It made a player buy a tent they had no buyers for, and it left them poorer in the same room at the end. The fixed order stays out. Paying for moving up came back on 24 December 2026 as the developer's pick, because a jar with nothing to push against was the worse problem, and it comes as an offer that can wait.
- **Trust switched on for referrals.** Measured above: it helps the careful player a little and costs some careless ones the flat.

### How this part was checked

- **Measured twice** on the browser's own game core, built for the PC: 200 runs of each player for 56 days, then 14 setups of 100 runs for 70 days. Both tables above are from those runs.
- **Attacked twice as a player** hunting shortcuts, boredom and broken rules: 21 findings on the first draft, 19 on the second. The gates changed both times because of them.
- **Every claim about a table, the code or another page was checked,** 94 in all, and the 19 that were wrong or half right are corrected here. The pages around this one were read for contradictions, and 18 were settled.
- **Not measured:** what the gear does (today's core has one pot and one lamp, so the second pot is a stand-in: the harvest doubled); the friend rule itself (the days come from the robots' sale logs); pre-rolls, tastes, fading, air and smell in play. The robots ask one price and never miss a knock, which a person will. Nobody has played any of it.

## How it could earn money

**Picked on 23 December 2026: free, a link to the PC game, and real ads.** There is nothing to buy. The link goes to the PC game's wishlist once that page exists. The ads are there partly so the numbers show whether anybody sees the game. No ad ever covers a knock or a hand game (my pick, easy to change). Which ad companies and game sites take a cannabis theme, what each needs from you, how to count players without ads and where an ad may show are in [ads and visitor counts](../research/ads-and-visitor-counts.md). In short: Google limits this theme instead of banning it, the money is tiny, and counting players needs no ads at all. You picked the game's own website, with a counter first and Google ads after, **for later**. The [groundwork](../research/ads-and-visitor-counts.md#groundwork-that-can-be-built-now) can be built now, switched off.

Nothing here is built. Each store account costs money too (Apple $99 a year, Google $25 once), so none is opened without your yes.

- **Nothing: it's the advert.** Free, with a link to wishlist the PC game. Cheapest, and no store or ad rule applies.
- **Pay once.** A free first week, then one price for the rest. No ads, and it suits a game about a tense week.
- **Ads you choose to watch**, for a small in-game favour. The usual choice for idle games, worth 10 to 30 percent on top of purchases ([Adjust](https://www.adjust.com/blog/how-to-make-an-idle-game)). Not picked: a reward in game money would bend the balance.
- **Looks only.** Jars, lamps and room colours for sale, never an advantage.

## What the phone stores allow

| Store | What its rules say today | What that means |
| --- | --- | --- |
| **Apple** | No apps that "encourage consumption of tobacco and vape products, illegal drugs, or excessive amounts of alcohol". No "facilitating the sale of controlled substances", except licensed pharmacies and legal dispensaries ([guideline 1.4.3](https://developer.apple.com/app-store/review/guidelines/)) | A game isn't a shop, so the second part doesn't apply. The first is why drug use must never be rewarded, which is already a content rule. *Weed Inc: Idle Tycoon* is on sale there, rated 18+, updated this month ([listing](https://apps.apple.com/us/app/-/id1355866764)). Apple did remove *Weed Firm* in 2014 |
| **Google Play** | No apps that "facilitate the sale of marijuana or marijuana products, regardless of legality"; the examples are real ordering and delivery ([policy](https://support.google.com/googleplay/android-developer/answer/9878810)). The illegal-activities rule also lists "instructions for growing or manufacturing illegal drugs" ([policy](https://support.google.com/googleplay/android-developer/answer/9878877)) | Games aren't named. *Hempire* is on sale there, rated 18+ for drugs, with over 10 million downloads ([listing](https://play.google.com/store/apps/details?id=ca.lbcstudios.hempire)). The line to watch is growing instructions: this game is true to real growing books, so it has to stay a game and never read like a manual |

**So:** a store version looks possible on both, as an adults-only game, and other growing games live there today. It isn't safe: Apple has pulled one before, and both stores decide case by case. The browser needs nobody's approval, which makes it the place to start.

## Links

- How finished it is, line by line, and the jobs that finish it: [the quality bar](mobile-quality.md)
- Rules and data: the [prototype's README](../../Tools/prototype/README.md) and [how its parts talk](../../Tools/prototype/interface.md)
- The pace's numbers: the `Phone` row of [the game rules](../../Data/Core/DT_GameRules.csv), and [what each row of that table is for](../../Data/README.md#demo-versions)
- The first week it was built to test: [one-room demo](../demo/one-room-demo.md), [first ten minutes](../demo/first-ten-minutes.md)
- Stores and ratings for the PC game: [age ratings and store rules](../research/age-ratings-and-stores.md)
