# The perfect weed simulator, in one room

> **Strain names changed on 23 December 2026.** This page uses the old ones. Short Notice is now Northern Lights Auto, Quiet Neighbor is Afghan Kush and Rent Party is Maui Wowie ([why](../research/cannabis-books.md#strains-and-breeding)).

**Status: decided on 23 December 2026.** You chose all eight must-haves. They are now [the grower's cut](../demo/one-room-demo.md#the-growers-cut-what-makes-it-a-weed-simulator) in the one-room demo build order, built after version one. The specials are still yours to pick, any time. This page stays as the record of why.

**Design version 2, the same day:** [how the eight play as one grow](#one-grow-as-it-plays), measured, and cut into slices for the browser game. Measured as the numbers stand, careful growing pays nothing, so the price is built first.

You set the bar: the one-room demo has to be the perfect weed simulator, and no proper demo is released before it is. This page says what that means for one room, follows the plant from seed to sale, and gives the finish line. Nothing is built by this page.

*This is game design research, not a growing guide. It leaves out amounts, recipes and methods, like the [book check](../research/cannabis-books.md) it builds on.*

## What "perfect" means here

Perfect does not mean every idea. It means that one grow, in one room, is true from the first seed to the last sale. Five tests, each one you can check:

1. **Every step is done by hand.** Each of the 17 steps below is something the player does in the room with an object they can pick up. No step is skipped, and none happens in a menu alone.
2. **Every step shows a true sign.** What a real grower notices is what the player notices: a drooping leaf, a burnt tip, a stem that snaps, a jar that sweats. Signs live on the plant and the bud, never in a bar or a percentage.
3. **Every mistake arrives at the door.** Each step can go wrong the way the books say it goes wrong, and the result can be seen, smelled or weighed later. At the latest, a customer says it in their own words.
4. **Nothing is false.** Every rule and every line of text about the plant passes the [book check](../research/cannabis-books.md). Plant speed is the only thing bent on purpose.
5. **Care pays.** A careful second grow sells for clearly more than a careless first, and the player can say why.

**How we tell it is reached:**

- A first-time player finishes one grow and can name two true things they learned without being asked.
- Somebody who has grown the real plant plays one grow and marks nothing as wrong on the [playtest sheet](../playtest/README.md).
- The week playthrough test, which already plays a careful, a casual and a careless player 100 times each, shows the careful grower earning clearly more. That one is computed, not judged.
- Every step in the table below reads **On**.

## Where the game stands today

- **The work is on the PC game now.** Decided on 24 December 2026: the browser game is closed, and nothing more is built or polished in it. What it proved carries over, because it runs on the same rules and tables. This replaces the decision of the day before, that the browser game goes first.
- **Nothing runs in Unreal yet.** For now the PC game's code, data and content are made in this repository. The Unreal project comes after that, when you say go, in session 5 of your first month. See "What the demo still lacks" ([pull request 206](https://github.com/SubparSalad/feloniousactivity/pull/206)).
- **The rules are far ahead of the room.** Drying, curing, feeding, the loupe, light-flowering strains, male plants, pollen, clones, air, mold and pests are all written in plain C++ in `Plugins/FeloniousSim` and covered by its tests. Version one switches them off.
- **Most gray-box models and sounds for them exist too:** the drying line and clips, curing jars, loupe, outlet timer, plant food, clip fan, carbon filter, a male plant, a second pot, and the leaf signs (tip curl, lower leaf drop, fuzzy bud).

Three words are used below:

| Word | Means |
| --- | --- |
| **On** | In version one's rules today |
| **Off** | The rule is written and tested, and version one switches it off |
| **Missing** | No rule exists yet |

**What "simply comes in" really means.** Switching a rule on is a table change that Claude makes. It costs you nothing. What costs you is the room side of every step: placing the model, building its Blueprint, laying out its screen, and testing it in two windows. That is about one build week (20 hours) per hands-on step, the same size as watering or the lamp in version one. So **Off** means "half done", never "free".

| Switch | Where | What it brings |
| --- | --- | --- |
| Plant rules row `Demo` in place of `VersionOne` | `Data/Growing/DT_PlantRules.csv` | Buds come off wet, so drying and curing matter. Feeding matters |
| Genetics rules row `Demo` | `Data/Growing/DT_GeneticsRules.csv` | Male and female plants, pollen, seeded buds, clones |
| Room rules row `Demo` | `Data/Growing/DT_GrowRoomRules.csv` | The closet's air, mold, pests, pH |
| Rows marked version 2, 3 or 4 | Seeds, equipment, customers, grades | The other strains, the timer, loupe, line and jars, customers who notice quality |

One catch: items are let in by a single version number, so today the loupe (version 4) can't come in without the hallway's things (version 2). The must-haves need their own preset row and a small rules change to let them in alone. That is a job for Claude, about a day.

## Seed to sale, step by step

Book names are the short names from the [book check](../research/cannabis-books.md).

| # | Step | A real grower does and notices | The game today | To feel right in the hands |
| --- | --- | --- | --- | --- |
| 1 | Choosing seeds | Picks a strain and a source. Firm, dark seeds are good; pale or cracked ones are not. About half of ordinary seed is male (Botany, Rosenthal) | **On:** one autoflower, three seeds in the starter kit. **Off:** two light-flowering strains and cheap bag seed that is half male | A real choice between two packets that each say true things: quick and small, or slower, bigger and yours to steer |
| 2 | Sprouting | Keeps the seed moist and warm and checks it daily. A seedling that collapses at the soil line was kept too wet (Horticulture) | **On:** planted by hand, sprouts after a set time. **Missing:** a seed that fails | Good as it is. Overwatering already hurts; the collapsed-seedling look would make it read true |
| 3 | Light and its timer | Raises and lowers the lamp, sets a timer, hunts for light leaks at night. Weak light stretches stems, close light burns tops (Rosenthal, Horticulture) | **On:** lamp height, burn and stretch. **Off:** the outlet timer. Version one has no light switch at all | A switch you flick and a timer dial you turn, with a click. The room goes dark, and the dark matters |
| 4 | Water | Lifts the pot to feel its weight, pours, lets it drain. Too dry and too wet both droop the leaves (Grow Bible) | **On:** drying out, wilting, overwatering, slow recovery | Good as it is. Lifting the pot to judge its weight would be the true tell |
| 5 | Feeding | Reads the leaves and decides to feed or hold back. Overfeeding burns the tips; hunger yellows the lower leaves (Rosenthal, Horticulture) | **Off:** feeding, overfeeding, the leaf signs. See [what goes wrong with a grow](grow-problems.md) | A bottle, a choice each watering, and leaves that answer a few days later |
| 6 | Air and smell | Runs a fan, vents the room, sniffs at the door. Stale damp air brings mold. Smell peaks at ripeness and cutting (Handbook, Horticulture) | **On:** the plant's smell is worked out, but nothing in version one reacts to it. **Off:** fan, filter, temperature, damp | A fan you aim, and a smell you can see hanging in the room that grows through flowering |
| 7 | Training | Bends and ties a branch or pinches the top for a shorter, wider plant. It costs recovery time, and the books dispute how much it gains (Horticulture, Grow Bible) | **Missing.** Models of a topped plant exist, the rule doesn't | In a closet with a lamp on a chain, bending is how a real grower makes a tall plant fit |
| 8 | Sexing | Inspects the joints. Males show small balls on stalks, females two pale hairs. One open male cluster can seed a room (Grow Bible, Rosenthal) | **Off:** males, pollen, seeded buds that are lighter and weaker. **Missing:** a stressed female growing male flowers | Looking closely at a joint, deciding, and pulling the plant before it opens |
| 9 | Flowering | Switches to long nights and watches the stretch, then the first flowers in one to three weeks (Rosenthal, Horticulture) | **On** for the autoflower, by age. **Off** by light. The rule the book check found wrong is fixed: a plant now needs one long unbroken night to start flowering. What broken nights do to a plant already in flower is written and tested: [broken nights](broken-nights.md), design version 2. On the cut's numbers it does nothing yet ([measured](#measured-first-on-todays-numbers-care-doesnt-pay)) | You turn the timer and the plant answers. Break the nights and it answers that too |
| 10 | Harvest | Puts a magnifier on the resin heads: clear, cloudy, amber. Hair color is weak evidence. The window is days, not weeks (Horticulture, Rosenthal) | **On:** a ripe window, and strength that depends on when you cut. **Off:** the loupe | The loupe in your hand, and a judgment call. The naked eye misleads, as it really does |
| 11 | Trimming | Snips leaf from bud. Slow, sticky work, and rough handling sheds resin (Botany, Horticulture) | **On:** trim quality changes how the bud looks. The hold-and-click trim is in the browser prototype | Good as planned for build week 10 |
| 12 | Drying | Hangs branches somewhere dark and airy, bends a stem to test. Ready when it snaps. Rushed is harsh, slow and damp is mold. Fresh buds weigh about four times their dry weight (Botany, Horticulture) | **Off.** Version one cuts buds already dry, a gray-box shortcut | Clipping branches to the line, and bending a stem each day until it snaps |
| 13 | Curing | Jars the dried buds, opens the lid now and then, squeezes and sniffs. Smoother, not stronger (Handbook, Rosenthal) | **Off:** jars, opening them, mold if jarred damp | Lifting a lid. The jar that sweats is the one you jarred too early |
| 14 | Storage | Seals in glass somewhere cool and dark. Light, heat, air and handling fade smell and strength (Botany, Horticulture) | **Off:** smell fades in a jar kept too dry. **Missing:** strength fading over time | A jar forgotten for two weeks is worth a little less, and you can smell why |
| 15 | Weighing | Sets buds on the scale and bags them. Damp buds weigh more, feel spongy and can mold in the bag (Handbook, Botany) | **On:** scale, pinch, bag, a light bag is remembered. Damp buds are refused, which is a design choice, not a fact | Wet weight showing on the scale after harvest, falling as the buds dry |
| 16 | Smoking or testing | Squeezes and smells a sample and looks for seeds, stems and mold. Overfed bud crackles and tastes of chemicals; rushed bud is harsh (Botany, Horticulture) | **Off:** quality grades, free samples, liked and disliked. **Missing:** the player testing or smoking | Looking closely at your own bud and seeing what you did to it. No character's use ever gives a perk |
| 17 | Selling | Takes the order, shows and weighs, hands over. Buyers differ in the strength they like (Science, Health) | **On:** orders by text, haggling, a light bag bothers a regular. **Off:** grades changing the price, regulars who remember | The customer names the cause in their own words, so the player can trace "bit harsh" back to the drying line |

## What other games teach

From [similar games](../research/similar-games.md):

- **Deep growing works, then runs out.** Reviews of Weedcraft Inc call perfecting a plant satisfying, and then "there's nothing to do but click on timers". Signs you read with your eyes and hands stay interesting longer than timers.
- **Numbers get looked up.** Schedule I's best mixes are found on fan websites, not in play. A sign on a leaf can't be pasted into a calculator the same way.
- **Every chore needs a good and a bad way to do it.** Schedule I's liked steps are small hand games with timing (pouring soil, watering, trimming, bagging). Its least liked step is "put it in and press a button". That is test 1 and test 3 above, from a reviewer's mouth.
- **Nobody praises the wait.** Other games fill it with picking up trash. The sleep skip and the stash jar are the right answers, and drying must be something you check with your hands, not a longer wait.
- **Exact weight is open ground.** Schedule I packs by count. A scale that matters, with orders that ask for varied weights, is ours.
- **The customer has to push back and say how the price landed.** A reviewer of Schedule I felt "a constant worry that I'm undervaluing my own product", and haggling in Dealer's Life 2 felt "lifeless after a couple of hours" once wild offers cost nothing. Must-have M4 answers both.
- **Drying and curing as steps you play were not found in any game looked at.** That is a gap in the sources, not proof, but it may be where this demo stands alone.
- **The audience is not loyal to one game,** and it complains most about grind and bugs. A short, true, finished grow is the opening.

## The finish line

Sizes are build weeks of about 20 hours, **for you in the editor**. They are estimates, measured against version one's own weeks, and nobody has built one yet, so any of them could be off by half either way. Claude's side (rules, tables, guides, tests) is not counted, because it doesn't cost you evenings.

### Must have (all accepted)

Without these, a grower would say "that's not how it goes" inside one grow.

| # | What | Why it is needed | Rule today | Your weeks |
| --- | --- | --- | --- | --- |
| M1 | Drying on the line, with the stem snap and true wet weight on the scale | Steps 12 and 15. No real harvest skips it, and it is where most real crops are spoiled | Off | 2 |
| M2 | Curing in jars | Step 13. The books and your own note agree it follows drying | Off | 1 |
| M3 | The loupe at harvest | Step 10. Turns "wait for the ripe look" into a judgment | Off | 1 |
| M4 | The bud tells its story: look closely at it, and customers react and pay by quality | Steps 16 and 17, and tests 3 and 5. Without it careful growing earns the same as careless | Off | 2 |
| M5 | Feeding, with leaves that answer | Step 5. The other half of daily care beside water | Off | 2 |
| M6 | Two seed packets: the autoflower and one strain that flowers by light | Steps 1 and 9. Gives the first real choice | Off | 1 |
| M7 | A light switch, the outlet timer, the true flowering rule and broken nights | Steps 3 and 9. Indoors, the light cycle is the grower's main lever | Off. The flowering rule is fixed, and broken nights are written and tested as design version 2. [Design version 3](broken-nights.md) fits them to the cut's speed and is not built: see [the jobs](#the-jobs-before-each-slice) | 3 |
| M8 | A fact pass over every plant line on screen | Test 4 | Claude only | 0 |

**Total: about 12 build weeks, roughly three months of evenings, on top of version one's 26.**

### Would make it special

| # | What | Rule today | Your weeks |
| --- | --- | --- | --- |
| S1 | A second pot, to compare two grows side by side | Off | 1 |
| S2 | Bag seed: spot the male and pull it, or it seeds the plant beside it (needs S1) | Off | 2 |
| S3 | Air: a clip fan, a climate meter, and bud rot in stale damp air | Off | 2 |
| S4 | Smell with a consequence: a carbon filter and one neighbor who notices. A thin slice of version 2, not all of it | Off | 3 |
| S5 | Bending and tying a tall plant to fit under the lamp | Missing | 3 |
| S6 | The damp bag cheat that bites back (book idea 1) | Partly: the weight is right, bagging is refused | 1 |
| S7 | Stored buds slowly fade (book idea 4) | Missing for strength | 1 |
| S8 | A grow journal that writes down what you did and what came of it | Missing in the growing code (idea 293) | 1 |
| S9 | Customers who differ in the strength they like (book idea 2) | Missing | 1 |

All nine come to about 15 weeks. My picks if you want two: **S1 with S2** (the classic beginner's lesson) or **S4** (the first taste of being watched).

### Leave for later

Each of these is true to life, and each either muddies the basics for a first-time player or needs more than one room.

| What | Why it waits | Rule today |
| --- | --- | --- |
| pH and water quality | The books say hunger signs are often really pH. True, but it makes every leaf sign a puzzle before the player has learned the signs | Off |
| Pests | Same reason. Mold already comes in with drying, jars and air | Off |
| Clones and mother plants, breeding | Need several pots and many grows | Off |
| Topping | The books dispute what it gains, and bending (S5) does the closet's job | Missing |
| A second, smaller crop from a cut plant (book idea 11) | A second-grow idea | Missing |
| Pot size and repotting (book idea 8), seeds that fail, soil choices | Small truths with little to do in the hands | Missing |
| The player smoking, lab tests | Content rules: use never gives a perk, so it needs careful design first | Missing |
| Upgrades and a skill that grows with practice | Progression, not simulation | Off |

## One grow, as it plays

*Design version 2, 23 December 2026. Version 1 of this page said what the eight must-haves are and why. This part says how they play together as one grow cycle, what was measured when they were switched on, and what has to change before they are worth playing. It is built and played in the browser game first; the Unreal side is a short note at the end. Every number marked "assumption" is a first guess until it is computed or played. Version 2.1, the same day: the second packet and the nights (slices 6 and 7) were measured and settled, in [Two packets, a dial and a switch](#two-packets-a-dial-and-a-switch-slices-6-and-7) and in [broken nights, design version 3](broken-nights.md).*

### What the player does, feels and risks

- **Does:** keeps one plant alive, and then finishes what they cut. They hang it, bend a stem, jar it, lift the lid, look closely at what they made, and sell it to people who say what they think of it.
- **Feels:** the room always holds something at a different point. Something growing, something hanging, something in glass, something on the scale. Patience has a sign you can touch, and hurry has a price you hear at the door.
- **Risks:** every shortcut is open. Cut on the hairs, dry it by the lamp, jar it damp, look in on the plant in its dark hours. Each one saves time today and costs weight, smell, smoothness or a customer's good word later. The rent decides how tempting the shortcut is.

### Measured first: on today's numbers, care doesn't pay

**This has since been fixed, so don't read it as today's state.** It was measured before the price followed the score. On today's `GrowersCut` numbers the careful player takes about 2.8 times the careless player's money over two weeks ([the grower's cut over two weeks](../balance/grower-cut.md), checked again on 30 December 2026), and a test keeps it that way. The heading and the figures below are the record of why the rule was built.

Before any design, the opening week was played again with the eight switched on: version one's week, with buds cut wet, feeding on, cure jars, prices by grade, and Quiet Neighbor as a second seed. 100 weeks per kind of player, on the real simulation, the same random weeks in every row. Version one's own row came out exactly as [the balance report](../balance/week-one.md) has it, week for week, so the rows can be compared.

| Player, first week | Version one today | The eight switched on |
| --- | --- | --- |
| Careful: dries on the line, cures in a jar | Rent paid 100 of 100, $171 left, first sale of their own harvest on day 5 | 100 of 100, **$104 left**, first sale on **day 6**, 10 g unsold |
| Shortcut: careful with the plant, dries by the lamp, sells off the line | The same as careful | 100 of 100, **$151 left**, first sale on day 5. Between $104 and $171, by what is assumed about buds left hanging |
| Careless, asking a price that matches the grade | 100 of 100, $69 left | 100 of 100, $39 left, $17 in the worst week |
| Careless, leaving the phone's price alone | 100 of 100 | **Evicted in 100 of 100**, $1 short, because the regulars walk away from weak bud at $10 |

Five things make it so. Each was read off the real rules, and the grows were run twice, by two helpers working apart.

1. **No amount of care changes the price.** Prices move only when a harvest crosses into another grade. Under the starter lamp the best Short Notice that can be grown scores 72.7, and the next grade up starts at 75. Careless bud scores 52, lamp-dried 60, line-dried 65, cured 71: all but the first are "Good" and sell for the same money. A day in the jar lifts the score from 65.1 to 71.4 and earns $0.
2. **Drying costs a selling day and gives nothing back.** That is the $67.
3. **Two shortcuts are free.** Drying up to two thirds faster than the line costs nothing at all, so crowding the branches beside the lamp is the best way to hang. And a plant left in the pot until morning is 3.5 g heavier and just as strong, so the loupe's "cut at the first amber" is the losing play.
4. **Feeding is never right.** A plant that is never fed stays just above hungry until it is ripe (0.277 against a line of 0.25), and one capful with every watering halves the harvest.
5. **Quiet Neighbor loses to Short Notice.** Under the starter lamp on 12 hours of light it gives 27 g against 23 g, scores 62 against 71, and the careless player's lamp kills it in 100 of 100 weeks. Its real strength is low smell, and nothing in the cut reacts to smell. (Settled since: the second packet is Rent Party, [measured below](#the-second-packet-is-rent-party).)

Also measured: one broken night changes nothing, because nothing in the game yet tells a plant with male flowers to seed itself, and the cut has no genetics rules for it. Over two weeks the careful player ends $70 ahead of the shortcut player ($215 against $145), but only because the measured shortcut player leaves buds hanging until they sell. Days with nothing to do but water, lamp and sleep fall from 4 of 7 to 3 of 7, and to 4 of 14 over the fortnight.

So the design below does not start with the drying line. It starts with the price.

### The round

The eight must-haves are not eight more chores on one long line. They are stations, and a grow moves from one to the next:

| Station | Holds | The check, by hand | The sign | The call |
| --- | --- | --- | --- | --- |
| The pot | One plant | Lift the pot, pour, feed, move the lamp, hold the loupe to a bud | The pot's weight, the leaves, the resin heads | Water? Feed? Cut tonight? |
| The line | Cut branches | Bend a stem, or weigh a branch | It bends or snaps; the grams fall | Leave it, or take it down |
| The cure jars | Dried buds | Lift the lid, squeeze a bud | Crisp or soft, and the smell | Air it, close it, or sell from it |
| The scale | What is ready | Weigh and bag | Grams | Which jar for which customer |
| The door | Bags | Hand one over | Their face and their words | Hold the price, or meet them |

**The rule that makes it a round: the pot is free the moment the plant is cut, so the next seed goes in the same day.** From the first harvest on, the pot, the line and the jars hold different grows. Waiting on one is working on another.

**The rhythm that keeps it calm: cut in the evening.** A branch cut at night snaps on the line the next morning, when the day starts at the stations anyway. A branch cut in the morning snaps in the evening, when the knocks come. The game never says so; a player who gets it wrong once has a busy evening and learns it.

### Every step has a good way and a shortcut

Similar games' best-liked chores are small hand games with a good and a bad way to do them, and the least liked is "put it in and press a button". Each step below has a good way, a shortcut that saves time, a moment when the shortcut tempts, and a sign afterwards. **The last column is what has to change before that is true**, from the measurements above; the jobs are listed further down.

| Step | With your hands | The good way | The shortcut, and when it tempts | To make it true |
| --- | --- | --- | --- | --- |
| Sell (M4) | Bag and hand over, as in version one | Look closely first and price it for what it is | One price for everything | The price follows the bud, point by point |
| Hang (M1) | Clip each branch: where, and how far apart | On the line, branches not touching | The rail by the lamp, when a knock is due tonight. Crowding, when the line is full | Anything quicker than the line costs smoothness. Touching branches mold |
| Bend a stem, or weigh a branch (M1) | Bend a stem. Or weigh a branch when it goes up and again later | Take it down at the snap. A dry branch weighs a little over a quarter of what it did wet | Take it down early to free the line. Or forget it | Fat buds dry slower than thin ones, so the clock can't replace the stem |
| Jar (M2) | Fill a jar, close it, lift the lid | Jar at the snap. When the buds feel soft again, leave the lid off a while | Jar it while the stems still bend, to clear the line before bed | The sweat, as its own number. A first mistake costs smell, not the jar |
| Cure (M2) | Leave it in glass | Hold it a day: most of the gain comes in the first game day | Sell tonight. It tempts every time the phone buzzes | The price follows the bud |
| Read the resin (M3) | Hold the loupe over a bud | Strongest at all cloudy; heaviest a few hours on, as the amber spreads. Choose | Cut on the hairs, which turn first, with an order waiting | Strength slides as amber spreads. No two seeds ripen on the same hour |
| Feed (M5) | Tip a capful into the can before a pour | Feed when the lower leaves pale. Hold back when the tips brown. Never a seedling | A capful in every can "to be safe" | The soil has to run low once in a grow. A smaller capful |
| Choose a packet (M6) | Pick up one of two packets and read it | Short Notice only wants the lamp on all day. Rent Party gives nearly twice the weight, stronger and louder, a day later, and only if its nights are kept | Rent Party because bigger sounds better, with the dial left alone | Rent Party's row retuned so the starter lamp can't burn it. Measured: it wins on weight and strength and is a draw in money ([below](#two-packets-a-dial-and-a-switch-slices-6-and-7)) |
| Set the timer and keep the dark (M7) | Turn the dial. Shut the closet. Switch the room light off before opening it at night | Lay the plant's night over your own sleep, and do the pot's chores before lights-out | One look with the light on, to water a drooping plant or to read the resin | The room's light has to reach an open closet. A broken night has to warn before it costs. Long days in flower must grow nothing |
| Pick the male flowers (M7) | Find each one among the buds and pinch it off | All of them, the day they show | Leaving them | Something has to seed the plant. Buds fill slower while the trouble lasts, so picking is no way out of keeping the dark |

### Every mistake arrives at the door

Test 3 says each mistake has to reach a customer in words the player can trace. So each cause gets one sign on the bud and one kind of remark, through one of two channels. **At the door** the customer looks and smells, as a real buyer can. **In a text about 20 game minutes later** (`BagTextDelayGameMinutes`) they have smoked it. Regulars forget it by next week: remembering is version 3.

| What went wrong | Seen when you look closely | Who says it, and how |
| --- | --- | --- |
| Cut early | Small buds, thin frost, clear heads under the loupe | Text: weak |
| Cut late | Mostly amber heads | Text: weaker than it looks |
| Thirsty, hungry or burnt in flower | Loose, pale buds | Door: a look and a shrug |
| Rough trim | Leaf left on the bud | Door: "leafy" |
| Dried too fast | Dry outside, a green smell | Text: harsh |
| Left too long on the line | Crumbles when squeezed, faint smell | Door: "I can hardly smell it" |
| Sold uncured | Nothing to see | Text: fine, a bit harsh. The same bud a day later: smooth |
| Jarred damp | Buds still soft after an airing, a sharp smell | Door: it smells of ammonia, and there's no mold yet |
| Overfed | Brown, crisp tips, which the lamp can do too | Text: it crackles and tastes of chemicals |
| Mold | Grey fuzz, a musty smell | Door: refused, below a set safety mark (assumption: 70 of 100). Nobody gets sick from a bag before version 3 |
| Nights broken, flowers picked | Loose, airy buds with leaf grown through them | Door: a word about airy bud. The scale says the rest |
| Seeded | Hairs dried from the tips, seeds when you break a bud open | Door or text: there are seeds in it. Measured, about one in every gram or two, so not "full of seeds" |

Two things the harvest has to remember for this, which it doesn't today: how ripe it was when cut, and which trouble in flower was the worst. Today it keeps one care number, and the starter lamp alone pulls that down, so a remark built on it would blame a flawless grow. Remarks are measured against what the lamp allows. The words are rows in `DT_Barks`, one situation per cause in place of today's `LowQuality` and `HighQuality`. They are written: [which situation is which](../../Data/Story/README.md#the-grow-cycles-lines).

### How the clocks fit

On the cut's preset a game day is 15 real minutes, so **a game hour is about 38 real seconds**, and sleep jumps to 7 a.m. Hours below are game hours, from the measured curves.

- **Ripe.** Short Notice is ripe around 10 p.m. on day 4 and stays at its best for about 10 hours. Measured: cut that night it gives 19.4 g, cut at 6 the next morning 22.9 g at the same strength, and from about 8 a.m. the strength fades.
- **The line.** A well-hung branch is dry 12 to 13 hours after it is cut. Left hanging 9 hours past that, it has lost a quarter of its smell and 2 points of 100.
- **The jar.** The cure's gain: 3.5 points after 8 hours, 6.3 after a day, 7.2 after two.
- **Sleep.** The line dries while you sleep, and so does a damp jar's trouble. The mattress prompt gains a line while any jar has not been aired since it was filled.
- **The plant's night and yours.** A flowering plant that goes by light needs 12 dark hours, and you sleep 9. At least three of its dark hours are hours you are awake, and the timer lets you choose which. The window is light from 6 a.m. to 8 p.m., so in at least one of them the closet has to stay shut ([which twelve hours](broken-nights.md#which-twelve-hours)).
- **The day's shape.** Orders text from 10 a.m. and knocks start at 6 p.m. Mornings belong to the pot, the line and the jars, afternoons to the scale, evenings to the door.
- **How wide a window is, honestly.** The snap is about two game hours wide, which is 75 real seconds awake. Missing it must cost smell and never the batch, and nothing may spoil in less than a night.

### Two weeks, day by day

A run on the cut is two weeks and two rents. This is a Short Notice run played well, by the hour, with the changes in the last column of the steps table made.

| Day | Morning, at the stations | Afternoon and evening | New this day |
| --- | --- | --- | --- |
| 1 | Plant, water. One packet on the shelf: the slow one comes on day 3 ([why](../demo/first-ten-minutes.md#what-appears-when)) | Lenny, from the stash jar | As version one |
| 2 | Seedling: water, lamp, no food | About 6 p.m. Plumber's branch is on the door handle. Hang it | Hanging |
| 3 | The branch snaps. Jar it. Within the hour the buds feel soft: lid off a while. About noon a second packet and a timer are on the door handle | Sell it rough tonight, or hold it | The stem, the jar, the lid. Two packets to read |
| 4 | The hairs turn. Through the loupe the resin is still clear | "Smooth", from whoever gets the branch. About 10 p.m. the resin is cloudy: cut tonight for strength, then choose a packet and plant seed 2 (if it is Rent Party, turn the dial), or sleep for weight | The loupe. The packets and the dial |
| 5 | If cut last night: the harvest snaps late morning; jar it | First sale of your own harvest, uncured, or hold it. With Rent Party in the pot, shut the closet when the lamp goes off | The same steps on your own bud. The dark |
| 6 | Plant 2's lower leaves pale: one capful. Lid. Look closely, and price it | Sell | Feeding. What it is worth |
| 7 | Jars | Sell. Rent tonight | Rent |
| 8 to 14 | Grow 2 is cut around day 8 (a Rent Party around day 10, after three nights kept dark) and grow 3 around day 12, or day 14 behind a Rent Party. The last seed in a packet brings Plumber's text about more | Jars from two grows, side by side, each at the price it earns | Seeds by text. Two grows compared. The result card after rent 2 |

**How it is taught.** On which day each tool is first met, what the goal strip says about it and what a returning player sees are in [the first ten minutes](../demo/first-ten-minutes.md#after-day-one-learning-the-growers-cut). That part moved three things in the table above: the first choice of packet from day 1 to the first replant, feeding from the first plant to the second, and the first look through the loupe from the night of day 4 to its morning. It also moved Plumber's branch from slice 3 to slice 2 and asks for it to dry to 4 g, because a branch that dries to an eighth weighs 3.48 g and can't fill an eighth bag. Two things it found for the jobs below: the feeding lesson needs the pot to remember that its soil has been used, and today's Rent Party outgrows the starter lamp, which the seed choice job's change to its row fixes.

**What it does not fix.** With one pot, some days are still only water, lamp and a sale: measured, 3 of the first 7 without the branch, 1 of 7 with it, and 4 of 14 over the fortnight. Those are what sleep is for, or what a second pot (special S1) would fill. And the third harvest is cut too late to be cured and sold inside the run; the result card shows it as what is still in the room.

### What this answers from play test 2

| Finding | Answer |
| --- | --- |
| Four or five days of a week have nothing to do (7) | Measured above: 4 of 7 becomes 3, or 1 with Plumber's branch |
| The seeds run out and nothing says so (10) | Each packet shows what is left. Planting the last seed brings Plumber's text, and more can be ordered by text at the price in `DT_Seeds`, on the door handle the next morning |
| 16 days with nothing to do (10) | The run ends after the second rent with a result card. Keep playing is one button, and seeds by text keep it alive |
| The phone goes quiet when you have the most to sell (4) | Not solved here, and drying makes it worse: 10 g unsold in week one against 3.5 g. A regular stops texting when their budget is below their usual bag, about $310 between paydays for the three together. The jars turn waiting bud into better bud, which only helps once the price follows the bud |
| You can accept an order you can't fill (1) | It bites harder here, because buds on the line can't be bagged. The accept screen should say what is ready to bag tonight |

### The jobs before each slice

Each is a small job for Claude in the plain C++ simulation and the tables, with tests, and each ends with the week measured again. None changes version one. The targets are what "done" means for the numbers; the numbers themselves are computed, not guessed here.

| Job | What changes | Target | Book |
| --- | --- | --- | --- |
| **The price follows the bud** | What a regular will pay moves with the harvest's score point by point, around the stash jar's score as "the usual". Grade names stay as words, re-cut on the preset so they fit what the starter lamp can grow. A regular who finds the bud worse than its price names theirs once before walking. So does one you ask more than their most, up to double it (`NamesPriceUpToShare` in [the haggle rules](../../Data/Economy/DT_HaggleRules.csv)): they offer a little under their usual price (`NamedPriceShare`), so asking high pays worse than asking fairly | Over two weeks the careful player takes at least a quarter more than the shortcut player (assumption for "clearly more"). A careless first week at the phone's own price still pays rent in 95 of 100 | Buyers judge dryness, smell, seeds, stems and mold (Botany, Handbook) |
| **How it was hung** | The spot sets the speed, and anything quicker than the line costs smoothness in proportion. Touching branches hold damp and mold instead of drying slower. Fat buds dry slower than thin ones | The lamp rail is never better than the line over two weeks, and always quicker tonight | Rushed or heated is harsh; slow and damp is mold; longer for fat buds (Handbook, Rosenthal, Horticulture) |
| **The sweat** | A jarred harvest gets one new number for damp on the surface, apart from its weight. It rises in the first hours and falls while the lid is off. Soft buds are the usual sweat; buds still soft after an airing were jarred too damp, and those go back on the line. A jar opened often no longer dries buds as fast as the line | A jar filled at the snap needs its lid lifted two or three times in two days. A first night slept on a damp jar costs smell, not the jar | Jarred buds feel damp again within hours; jars are opened often at first (Horticulture, Grow Bible, Botany). Rosenthal says seal and leave, so the books differ |
| **Ripeness worth reading** | Strength peaks at all cloudy and slides as the amber spreads, while weight creeps on. Hairs turn before the resin. Each seed ripens a few hours early or late | Cutting on the hairs loses a third of the weight. Neither "tonight" nor "in the morning" wins every grow | Cloudy is the peak, amber fading; hair color is weak evidence (Horticulture, Rosenthal) |
| **Hunger that comes** | Starting food, how fast it is used, and the capful's size on the preset | A Short Notice never fed shows pale lower leaves about a day before it is ripe and loses about a fifth of its weight. One capful at the sign fixes it. One with every can still burns | Hunger yellows the lower leaves, overfeeding burns the tips (Rosenthal, Horticulture) |
| **A second packet worth planting** | Measured on 23 December: Rent Party, with two numbers of its row changed ([below](#two-packets-a-dial-and-a-switch-slices-6-and-7)). Built in the rules: the row, its tests and the packet's arrival on day 3. Left to build: the page that hands it over | The second packet beats Short Notice at weight or strength by enough to pay for its extra day, and a careless player's lamp doesn't kill it every time. Measured: it beats it at both and the lamp no longer kills it, but in money it is a draw, and none of the rows tried changes that | Autoflowers are quicker and much smaller (the two trials) |
| **Nights that can break** | Designed and measured on 23 December: [broken nights, design version 3](broken-nights.md#on-the-growers-cut-three-nights). Built in the rules: its five (room light, the leaf sign, slower buds, long days in flower that grow nothing, every night judged as the lamp comes on) and the cut's genetics row, so a plant can seed itself. Left to build: the page. A Short Notice left under a 12-hour dial already shows it, taller and thinner with small buds, so that sign is the page's to draw | The first broken night warns and the second costs weight that the scale shows. Opening the closet with the room dark breaks nothing. Measured on the scratch rules: the first costs 0.000 g, and the second 8% to 16% of the harvest even with the flowers picked (less when it comes in the last half day before the plant is ripe) | One or two breaks may do nothing (Horticulture); Rosenthal disagrees |

Smaller ones, with the slice that needs them: seeds by text; a harvest's last line in the day's summary, saying what it weighed, what it made per gram and the two remarks heard most; the run's end on day 14 (`DemoLengthDays`) with its result card.

### Two packets, a dial and a switch (slices 6 and 7)

*Settled on 23 December 2026 by measuring and by attack. The nights, the closet, the dial and Rent Party's two new numbers are now in the rules and tables, and so are the packet's arrival and the seeds. The numbers below come from the scratch copy that settled it, before the cut's own ripeness and feeding were in. The price that follows the bud (slice 1) is being built now, so every dollar below is on a stand-in for it, and [what depends on it](#what-depends-on-slice-1s-final-prices) is listed.*

**What the player does, feels and risks.** They read two packets and pick one. They turn a dial that decides when the lamp is on. And from the day a Rent Party seed goes in, they keep its dark hours dark. The feeling is the first real plan in the game: this plant's nights are laid over my own. The risk is a plant that never flowers, one that comes in light, or one with seeds in it because somebody looked in.

#### The second packet is Rent Party

Measured under the starter lamp in careful hands, with the lamp on all day while the plant is leafy and the dial turned to 12 and 12 when it is old enough. Weight is dry, cut the hour it is ripe, with the end of the ripe window in brackets.

| | Short Notice | Quiet Neighbor | Rent Party as the table has it | Rent Party retuned |
| --- | --- | --- | --- | --- |
| Ripe after | 3.6 days | 4.7 days | 5.0 days | 5.0 days, or 4.5 on 12 and 12 from planting |
| Height when ripe | 69 cm | 100 cm | 137 cm. The lamp's chain stops at 140, so it burns in any hands | 112 cm, no burn |
| Dry weight | 19.4 g (23.4 g) | 28.9 g (33.8 g) | 31.2 g (34.5 g) | 36.6 g (43.6 g) |
| Strength | 12.7% | 13.7% | 15.0% | 16.1% |
| Smell mark, of 100 | 48 | 26 | 60 | 63 |
| Score, cured a day | 71.6 | 65.1 | 70.7 | 73.4 |
| A careless player's lamp, never moved | Lives, 11.1 g | Dead in 100 of 100 weeks | Dead in 100 of 100 | Lives, 16 to 19 g |

**Why not Quiet Neighbor.** Its selling point is low smell. On the cut, smell is a mark that buyers pay for and nothing punishes, so its bud scores 65.1 against Short Notice's 71.6, and any price that follows the bud pays it less. Retuned so the lamp can't kill it, and even with its strength raised to Rent Party's, it scores 68.1. Planted second by a careful player it takes $7 to $27 less over two weeks than Short Notice three times, and still $4 to $16 less in that stronger version. Its place is special S4, the neighbor who smells it.

**The retune is two numbers** on Rent Party's row in `DT_PlantStrains`: `HeightAtFullFrameCm` from 110 to 90, and `Hardiness` from 45 to 75. Height, because under the starter lamp anything taller than 115 cm burns. Hardiness, because a careless player never raises the lamp: left at 70 cm, it kills the plant in every week measured below 72, and at 72 the plant is cut nearly dead. It is still as tall as any strain in the shop and its smell is unchanged, so "Big, loud and peppery-citrus" stays true. One printed line stops being true and has to change: "Gets sick if you look at it wrong", in the `DT_Barks` line that begins "Huge." Rent Party is version 4 content that nobody has played, and its row is shared with the later versions, so two tests ("a tall strain outgrows a closet", "the biggest lamp pays") and a few numbers on [the grow problems page](grow-problems.md) change with it.

#### What it is worth, honestly

*Measured again on 23 December with the real prices of slice 1, the packet arriving on day 3 and seeds in the rules.* Two weeks and two rents, 100 runs for each cell. The first plant is cut at the last look before bed, on day 4. Money is what all sales bring in over both weeks, with the two rents not taken off. Two sets of rules: the tables as they are today, and everything on (hunger, amber, and buds cut wet that dry in their own time), which the page halves of slices 2 to 5 switch on.

| Player | The three seeds | Money, today's tables | Both rents paid | Slow bud first sold by day 10 | Money, everything on | Both rents paid | Slow bud first sold by day 10 |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Careful | Short Notice three times | $612 | 100 | | $584 | 99 | |
| Careful | Short Notice, Rent Party on 12 and 12 from planting, Short Notice | $617 | 100 | 100 | $499 | 99 | 65, all by day 12 |
| Careful | The same, dial turned at the white hairs | $515 | 100 | 59 | $393 | 99 | 0, all by day 12 |
| Careful | The same, dial never turned | $275 | 100 | never | $265 | 79 | never |
| Casual | Short Notice three times | $453 | 100 | | $441 | 100 | |
| Casual | Rent Party second, 12 and 12 from planting | $479 | 100 | 86, all by day 12 | $435 | 100 | 100 |
| Careless | Short Notice three times | $262 | 54 | | $246 | 18 | |
| Careless | Rent Party second, 12 and 12 from planting | $288 | 96 | 100 | $267 | 80 | 100 |
| Takes shortcuts | Short Notice three times | $378 | 100 | | $371 | 100 | |
| Takes shortcuts | Rent Party second, 12 and 12 from planting | $397 | 100 | 100 | $324 | 100 | 100 |

On today's tables Rent Party is a draw or a little better for everybody who turns the dial at planting, and it gets a careless player to the second rent far more often. With everything on it costs a careful player about $85 and a shortcut player about $47: most likely because a big harvest now dries slower, so for a day or two there is nothing to sell. Waiting for the white hairs costs a day, and a dial that is never turned costs the grow. Cutting the first plant the next morning instead changes a careful player's money by a dollar on today's tables. With everything on it brings $306 against $483 for three Short Notice, and the slow bud first sells on day 12.

**What to watch when the page switches the rest on.** The teaching design counts on the first slow sale by day 10 and on both rents. With everything on that is no longer true of every run: a careful player sells it by day 10 in 65 of 100, and a careless one pays the second rent in 80 of 100. Both come from the drying and hunger numbers and not from the nights, so whoever switches those on measures this again and settles it there.

What it does give: nearly twice the weight in the jar, stronger and louder bud that a customer can name, a careless player's best harvest (16 to 19 g against 11 g), and the only grow in which the dial, the dark and the male flowers exist.

The job's target was a second packet that "beats Short Notice at weight or strength by enough to pay for its extra day". It beats it at both and the lamp no longer kills it. It does not pay more. None of the rows tried changes that, and it would take a far stronger strain to, because the cut pays for score and Rent Party's is only 1.8 points higher: 15 points better on strength and on smell, and 24 worse on look, since a plant on 12 hours gets half the light of one on 24. Two things would make it pay, and neither belongs to slice 6: somebody who buys by weight, and regulars who differ in what they want. Both are in [where the ideas not picked would fit](#where-the-ideas-not-picked-would-fit).

#### How the packet arrives

**Rent Party and the timer come to the door handle on day 3, not in the starter kit** (an assumption, yours to reverse). The table above is why. With both packets there on day 1, a new player can plant Rent Party first, and unless they turn the dial that same day, every casual and careless player measured has no harvest in time for the first rent. On day 3 it can't be planted first, it is there when the pot first comes free on the night of day 4, and day 1 stays exactly version one's. The day itself is the teaching design's choice (pull request 264): it is one number on the preset, where 1 would put the packet in the kit. Two seeds (assumption), and more come by text like any seeds.

*Built, the rules half (23 December):* five columns on the preset in `DT_GameRules`, from `SecondStrain` on, and `DaySim::TakeSecondPacket`, which hands the seeds and the timer over once. The strain's entry in the saved seed count is what remembers it, so there is nothing new in the save, and a run from before this gets the packet at its next look at the clock. Until the packet has been taken in, nothing else may put Rent Party on that list: not a seed ordered by text, and not a 0. The packet would count as come, and the timer with it.

*Built, the browser game's core (24 December):* it hangs on the handle until the player takes it in, with the command `packet`, and `seed RentParty` plants from it. The dial, the closet's door, the room's switch and the nights are in the core too since the same day, so a Maui Wowie flowers. Their screens come next: [what they can call](../../Tools/prototype/interface.md).

#### The dial

A ring of 24 hours with a lit arc: the hour the lamp comes on and the hour it goes off, in whole hours. It starts on always-on, which is what version one's lamp does, so nothing changes until the player turns it. The timer sits between the outlet and the lamp, so on the cut the lamp has no switch of its own (assumption).

| | One way | The other | Measured |
| --- | --- | --- | --- |
| Rent Party: when to give it long nights | 12 and 12 from the day it is planted. Nothing to remember | Lamp on all day while it is leafy, then 12 and 12 when two white hairs show where a leaf meets the stem | A real choice, not a shortcut: 34.5 g ripe in 4.5 days against 36.6 g in 5.0. Over two weeks the first takes as much or more ($509 against $503) and is the safe one for anybody who forgets |
| Rent Party: never turning it | | Leaving the dial where Short Notice had it | It stays leafy and tall. A careless player's lamp kills it; in careful hands it just never flowers, and the pot is never free again. The second rent is paid by the careful player and missed by every other kind |
| Short Notice after it | Back to always-on when the seed goes in | Leaving the dial on 12 and 12 | Half the harvest and weaker: 11.7 g against 23.4 g, 11.3% against 12.7%, score 64.0 against 71.6. The sign is a taller, thinner plant with small buds, all three of which the plant model reports already. In the two-week run this costs no money, because a third harvest is never sold in it |
| Which 12 hours | | Any 12 | Every setting has a waking hour in which the closet has to stay shut: [which twelve hours](broken-nights.md#which-twelve-hours) |
| Once it flowers | Leave the dial alone | Back to long days, for more light | Never better. With the lamp on all day the harvest is at best 15% lighter, and every night counts as broken |

The goal strip names each of these once, the first time it matters, and never says when: the dial when a Rent Party seed goes in, the closet door the first time the lamp goes off with the door open, and always-on when a Short Notice seed goes in under a 12-hour dial.

#### The switch and the door

The room is lit by its switch, or by the window from 6 a.m. to 8 p.m. The scale, the bags, the close look, the loupe, the packets and the front door all need light. Sleeping, the phone, lifting the pot and pouring don't. Lying down switches the light off.

The closet door, which today opens once and stays open, becomes a door: a tap opens it, a tap shuts it, and it stays where it was left. Shut, the plant can't be seen or reached. In a dark room the page shows shapes and the window, and an action that needs light says so. The hand rule on a selling evening, once the window is dark at 8 p.m., is *switch off, open, pour, shut, switch on*. The mattress prompt gains a line while the closet is open, a Rent Party is in the pot and the dial is off always-on.

The stash jar is carried to the table on day 1, as today, and the cure jars stand on the shelf, so a sale never opens the closet. The rail by the lamp is inside it, so checking branches there in the plant's dark hours breaks its night like any other look.

#### Then the nights

All of it is in [broken nights, design version 3](broken-nights.md#on-the-growers-cut-three-nights). In short, for a Rent Party that would have given 34.5 g:

| Nights broken | The next morning | The harvest |
| --- | --- | --- |
| One | New leaf among the buds | 34.5 g. The first one is free |
| Two in a row | Male flowers, and a lit day to pick them | 29.7 g with every flower picked. 26.1 g, weaker and with 17 seeds, if they are left |
| All three | The flowers come back | 26.9 g picked, 24.3 g left |

Turning a night into a warning first and a cost second took three changes to the plant model, each found by measuring the draft: long days in flower grow nothing, every night is judged the hour the lamp comes on, and room light is recorded as a lit hour that grows nothing.

#### What depends on slice 1's final prices

Slice 1's prices are in, and this is what they gave.

- **What broken nights cost in money.** With everything on, one broken night costs nothing. Two with the flowers picked cost a careful player $6 of $499. Two with the flowers left open cost them $104, since a bag of the seeded bud sells for less ($67 against $74) and a day later on average, and cost a casual player $11 and a careless one $9. A careless player then also pays the second rent less often: 51 of 100 with the flowers picked and 42 with them left, against 80.
- **What a seeded harvest loses at the door.** Its score is 0.8 to 2.6 points lower when the flowers opened early in flowering and under 1 point when they opened on the last day, through strength alone.
- **The remarks.** They hang on the harvest's worst trouble in flower. A seeded harvest says seeds first. Broken nights take their turn with thirst, hunger and burn.

#### How slices 6 and 7 were checked

- **Measured twice.** Round 1 on the rules as they stand: the three strains, the planting plans over two weeks, the nights. Round 2: the nights again, with the three changes patched into a scratch copy (68,040 single grows), and, on the rules as they stand, a grid of 30 Rent Party rows and the two weeks again. The two-week runs charge nothing for broken nights. The tables and the scratch code are in the project's files (`grow-cycle/slices-6-7-measurements.md`, `slices-6-7-packet-round-2.md`, `slices-6-7-nights-round-2.md`), not in this repository.
- **Attacked** by a helper playing for shortcuts: 25 findings (`grow-cycle/red-team-slices-6-7.md`). Most are answered here or on the broken nights page. Three suggestions to cut were not taken. Dropping the room's switch: it is the hand game these slices exist for, and it is needed from 8 to 10 p.m. on three of the four settings in the table. Shrinking the dial to one hour and an on-off choice: a day that is too short or too long is a mistake the books name, and the touch try-out will show whether two tabs are too fiddly. Picking the flowers all at once: finding each one is the other hand game the try-out is testing.
- **Checked against the book notes** by a third helper (`grow-cycle/book-check-slices-6-7.md`): fifteen claims. What the notes don't support is labelled as a game choice on the broken nights page.
- **Not measured:** the hand games; a real player; whether a new player finds the dial in time, which the goal strip's three lines are a guess at; anything in Unreal. Seeds, power and the timer are not charged for. Every number will move as slices 1 to 5 land, which is what measuring the week again after each slice is for.

### The preset: how the eight come in alone

Today a row of a table is in play when its `Version` is at or below the preset's `DemoVersion`. The loupe is a version 4 row, so it can't come in without version 2's hallway. The simulation compares version numbers in 19 places across 11 files.

**Recommended: slices.** Rows get one new text column, `Slice`, empty on almost all of them and `GrowersCut` on the cut's rows. A preset gets a column `Slices`, a list. A row is in play when its version is low enough **or** its slice is on the preset's list. One function answers that in all 19 places, and `Tools/check-data.py` refuses a slice name that no row or no preset uses.

- `DT_GameRules` gets a new row, `GrowersCut`: a copy of `VersionOne` with `Slices` set to `GrowersCut`, its plant rules set to a new `GrowersCut` row, and `DemoLengthDays` 14.
- `DT_PlantRules` gets a new row of the same name: version one's numbers, with buds cut wet (`WetMoisture` 0.75) and each job's numbers as it lands. Grow speed and day length stay version one's.
- Rows that get the slice: the drying line, the cure jars, the loupe, the outlet timer and the plant food in `DT_Equipment`; the second strain in `DT_Seeds`; `DT_GradePrices`; the new customer lines.
- `VersionOne` has no slices, so it plays exactly as it does today and its saved fingerprints don't change. `FullDemo` reaches the same rows by version, as before.
- A special picked later is one more slice name, such as a thin slice of version 2 for S4.

Two other ways were weighed. Giving the cut its own version number between 1 and 2 means renumbering versions 2 to 6 everywhere they are named. A list of row names on the preset keeps the item tables untouched, but a renamed row silently drops out.

### Data, failure, debug, saves and links

- **Goes in:** what the player's hands do (which packet, capfuls, the dial, the room light, the cut hour, clip spots, take-down hour, jar hour, lid lifts, the price). **Comes out:** grams, the six marks of the report card the model already keeps (strength, smell, look, smoothness, safety, sameness), the customers' words, and cash.
- **Data:** every number is a column in `DT_PlantRules`, `DT_GameRules`, `DT_Seeds`, `DT_Equipment`, `DT_GradePrices` or `DT_Barks`. The page's own hand-game timings go in the prototype's `tuning.csv`.
- **Ways to fail, mildest first:** a rough batch that sells for less; a batch nobody praises; a seeded harvest; a moldy jar thrown out; a dead plant; a missed rent, which ends the run. Before the first rent the next harvest is four days off, so a lost first harvest can lose the run. That is why the first mistake at each new step has to cost smell or money and never the batch, as [the first ten minutes](../demo/first-ten-minutes.md) already asks of version one.
- **Debug:** in the browser, the Sandbox gets a "Jump to" list: a plant ripe tonight, branches an hour from the snap, a jar in its sweat, a Rent Party old enough and waiting for its night, a flowering one with one broken night, one with male flowers showing, one at dusk with the closet open, the last seed. In Unreal the same list becomes `fa.` commands in the debug room, beside `fa.Flower`, `fa.Nights` and `fa.PickFlowers`, which exist.
- **Saves:** the plant's and the harvest's numbers are saved by the simulation already. New to save: where each branch hangs and what its clip tag says, which jar holds which harvest and whether its lid is off, the sweat, how ripe a harvest was cut and its worst trouble, each seed's own ripening hour, seeds left per packet, the dial, the room's switch and the closet door, the food left in the bottle, and each harvest's tally for its last line. A save names its preset, so a version one run stays a version one run after the page updates, and every slice adds one save from before it to the old saves that must still open.
- **Links:** selling (the score changes what a regular pays), [the first ten minutes](../demo/first-ten-minutes.md) (day 1 is untouched), [broken nights](broken-nights.md), [what goes wrong with a grow](grow-problems.md) (its air, pests and pH stay off), [the browser game's plan](../browser/mobile-game.md) (the goal strip names a new step once and never says when).

### Built and played in the browser first

**Closed on 24 December 2026:** no more slices are built in the browser, and what was built stays as it is. The rest of the cut is played in Unreal. This part is kept for its order, its rules and what was measured.

Decided on 23 December 2026: nothing is built in Unreal until this side is much further on. So the cut is built in the [browser game](../../Tools/prototype/README.md), on the real rules, one slice at a time. Each slice is one pull request, leaves the game playable, and ends with something for you to try on your phone. Claude builds them; your part is to play each and say what felt wrong. They start once the pull request that moves the game's logic out of the prototype (234) has merged.

**The bud's story comes first.** The road further down this page put the drying line first. Measured, a line without prices that follow the bud teaches that the lamp wins. Version one already has three causes a customer can name: the trim, the plant's care and the hour it was cut. So slice 1 builds the close look, the remarks and the price on those, and every later slice adds its own causes to a loop that already answers.

| Slice | You can now | Rules | The page | The save | Try this |
| --- | --- | --- | --- | --- | --- |
| 1. The bud tells its story (M4) | Look closely at a bud, hear what each customer thought, and be paid for what it is | The preset and slices. The price follows the bud. A harvest's last line. Seeds left show on the packet | The close look. Door remarks and after-texts by cause | The run's preset, how ripe a harvest was cut and its worst trouble, each harvest's tally | Sell one rough harvest and one careful one, and name what the customers noticed |
| 2. The line (M1) | Cut wet, hang, bend a stem, weigh a branch, take it down. Plumber's branch on day 2 (an assumption you can reverse) | Buds cut wet. How it was hung. The branch's weight on the preset, 0 for none | A line across the room and a rail in the closet. Clip, bend and weigh by hand. Damp buds refused at the bag, with the reason | Where branches hang, clip tags | Dry one harvest on the line and one by the lamp, and sell both |
| 3. The cure jars (M2) | Jar, lift the lid, hold or sell | The sweat. A moldy bag is refused | Jars on the shelf, the squeeze, the smell. The mattress's line about a jar not yet aired | Jars, lids, the sweat | Sleep on a damp jar once |
| 4. The loupe (M3) | Read the resin and choose the hour to cut | Ripeness worth reading | The loupe view. The plant looks ready early | Each seed's own ripening hour | Cut one plant on the hairs and one on the resin |
| 5. Feeding (M5) | Feed or hold back | Hunger that comes | The bottle and the cap. Pale leaves, burnt tips | Food left | Burn the tips, then bring the next leaves in clean |
| 6. Two packets and the timer (M6, M7) | Choose a seed, turn the dial, shut the closet, flick the room's switch | A second packet worth planting: Rent Party's row, and the packet and timer on the door handle on day 3. Seeds by text. Room light in the plant's light record, long days in flower that grow nothing, and the sign of a plant waiting for its night | Two packets to read. The dial, the room's switch, a closet door that shuts, a dark room. The cure jars stay on the shelf, outside the closet, so an evening sale never opens it | The dial, the switch, the closet door, seeds per packet | Make a Rent Party flower by turning the timer. Then grow a Short Notice with the dial forgotten |
| 7. Broken nights (M7) | Break a night, see the leaf, find the flowers, pick them and weigh the loss | Nights that can break: the leaf sign, slower buds, every night judged as the lamp comes on, the cut's numbers and genetics row, self-seeding each hour | New leaf among the buds. Male flowers on the plant, picked one by one. Seeds in the bud. Two remarks at the door | The plant's genes | Open the closet with the light on once, and lose nothing. Do it two nights running, and weigh what it cost |
| 8. The run (M8) | Play two weeks to a result card | The run ends on day 14. The fact pass | The result card. Keep playing | The run's end | Play a careless run and a careful one |

**Slices 2 and 3, rules half: built 23 December 2026** (the page half is built too, 24 December). It switched them on: `WetMoisture` 0.75 in the `GrowersCut` plant rules and `RefuseBelowSafety` 70 on the preset. Measured on the real simulation, Short Notice under the starter lamp: the line is dry in 12 to 13 game hours and the rail by the lamp in about 6, at a lower score; the stem snaps for about 2 game hours; a jar filled at the snap needs its lid left off twice in two days; one night on a damp jar costs smell and leaves it sellable; a whole line hung crowded stays just above the door's safety mark, and a heavier one fails it. A quick lift of the lid doesn't clear the sweat: it has to stay off a while.

After every slice the week is measured again with the same players, and a slice whose good way doesn't beat its shortcut over two weeks is not finished. After slice 8 the five tests at the top of this page can be checked in the browser.

**Slices 4 and 5, the rules half, are built (23 December)** (**the bottle is on the page since 24 December**: hunger is on in the `GrowersCut` row of `DT_PlantRules`, the bottle is free and never runs out yet, and a food-left count waits for a shop). **The loupe is on the page since 24 December** (`web/parts/loupe.js`), and with it the rest: `AmberPotencyLoss` 0.35, `RipeBudGrowthLoss` 0.6, `RipeningSpreadGameHours` 15, `HairsTurnRipeness` 0.3, `HairsBrownRipeness` 0.7, `HairsSpreadGameHours` 9 . With them each seed ripens up to 15 game hours early or late (raised from 6 on 24 December, the director's card, so that [counting from the first flower](../balance/week-two.md#cutting-without-the-loupe) stops beating the loupe; the figures that follow were measured at 6), hairs start to brown 30% of the way through flower and are all brown at 70% (each seed's hairs running up to 9 game hours early or late of its resin, so they [only hint](../balance/week-two.md#cutting-without-the-loupe)), amber heads cost up to 35% of the strength while a ripe plant still adds weight at 40% of its speed, and plants eat 4.5 times as fast from soil that starts with 0.45 of food, where a capful adds 0.4. Over two weeks at the new prices (2,000 runs a player), reading the resin ends with $389 of cash and unsold bud against $300 for cutting once the hairs are brown, and feeding at the first pale leaf with $389 against $259 for never feeding and $256 for a capful with every can. Cutting every plant in the morning does as well as the loupe ($391): two weeks sell at most about 49 g, so extra weight is only unsold bud. The page calls `RollRipening` at planting, feeds with `FeedCapfuls` (at most one capful a filled can, before the pour), and draws a plant as ready once half its hairs have turned, so only the loupe says when it is. The food left in the bottle isn't saved yet: the bottle never runs out. Unreal's plant doesn't roll a seed's hour yet, and nothing in the demo room shows ripeness or soil food: that waits with the rest of Unreal's work.

**Slices 6 and 7, the rules half, are being built in parts (23 December).** In the rules now: the closet door, the room's switch and the lamp's dial (`DaySim::FCloset`), light from the room, the leaf after a first broken night, slower buds after a second, long days in flower that add nothing, every night judged as the lamp comes on, and the shorter, hardier Rent Party. On the built rules one broken night costs nothing and the first two in a row cost 10.9% to 16.3% of the weight with every male flower picked. The second packet is in too: two Rent Party seeds and the timer, at noon on day 3. So are seeds in the bud: male flowers left to open cost 12.7% to 29.4% and leave 3 to 21 seeds. Those ranges were measured before seeds finished 15 hours apart: now two broken nights cost 6.3% to 17.6% picked, up to 29.6% left, and an early seed can finish before any seeds form. Still to come is everything the player sees and touches (the page halves).

### Ways this could have gone

1. **Switch the eight on in the build order and stop.** The least work. Measured above: careful growing pays less than it does in version one.
2. **The round, with the price first (this design).** The pot is replanted the day it is cut, so the stations overlap, and nothing is built before the feedback that makes it matter. No new object beyond the must-haves.
3. **A second pot** (special S1). Two plants at different ages fill the quiet days and let two grows be compared side by side. It is not picked, and it would sit on top of the round, not replace it.

### Assumptions that are yours to reverse

**Plumber's branch on day 2 is in the design.** You haven't been asked yet: it was put in as the recommended choice so the work could go on, and it is kept easy to take out. It is one number on the preset (the branch's weight, where 0 means no branch) and one text from Plumber. One thing leans on it: the order the tools are taught in, which [changes without it](../demo/first-ten-minutes.md#without-plumbers-branch). Say the word and it goes.

Day 2 is the emptiest day of the first week. That evening a text says there is something on your door handle: one fresh-cut branch from Plumber's own plant, a little over an eighth once dry (4 g, so it fills an eighth bag), to finish yourself. The player learns the line, the stem, the jar and the lid on somebody else's bud while their own seed grows, and does it again on their own harvest on day 5. Measured with a larger branch (10 g dry): quiet days in week one fall from 3 to 1, the careful player's money doesn't change, and more bud is left unsold. Without it, the line and the jars are first met on the player's own first harvest, where a mistake costs the most.

**Six more came in with slices 6 and 7.** Each is the recommended choice, put in so the work could go on, and each is small to take out:

| Assumption | Why | To reverse it |
| --- | --- | --- |
| Rent Party and the timer come to the door handle on day 3, not in the starter kit | Measured: planted first, with the dial not turned that same day, it gives every casual and careless player no harvest in time for the first rent. And day 1 stays version one's | One number on the preset: the day the second packet arrives, where 1 puts it in the kit |
| Two Rent Party seeds with it | Room for one mistake | One number on the preset |
| Once the timer is plugged in, the lamp has no switch of its own | One control fewer. The same mistake is still there to make at the closet door | The page's choice. The rules already count a lamp switched on by hand |
| The phone's screen is not a light, and there is no torch | The phone has to be answerable in the dark | A rule of the page |
| Seeds found in a seeded harvest can't be planted in the first two weeks | A simple cross comes after week two, [picked on 23 December 2026](../to-review/open-choices.md#naming-your-product) | Later |
| The first time the dial is turned, its dark half starts at 7 p.m. | The setting that leaves the mornings free | One number in the page's `tuning.csv` |

### Where the ideas not picked would fit

| Idea | It would join at |
| --- | --- |
| S1, a second pot, and S2, bag seed and the male | The pot. The round treats one pot as a choice, not a limit |
| S3, air and a clip fan | The line: the room's air takes over from "how it was hung" |
| S4, a neighbor who smells it | The line and harvest day, when smell peaks, and Quiet Neighbor's reason to exist. One more slice name on the preset |
| S5, bending a tall plant | The pot, between the timer and the loupe |
| S6, the damp bag | The scale: buds between the snap and too damp to bag |
| S7, stored buds fade | The cure jars: gives holding a jar a far end |
| S8, a grow journal | A harvest's last line is its first page |
| S9, customers who differ in strength | The door: the regulars' own weights for strength, smell and look are in their rows already. It is also where Rent Party's stronger, louder bud could earn more than Short Notice's (not measured) |
| Somebody who buys by weight (new, from measuring slices 6 and 7) | The scale: what the regulars leave. The cut sells about 49 g in two weeks and a careful player's one pot grows 70 g or more, so weight alone is worth nothing at the till. `ContactBuysPerGramUSD` is a game rule already, 0 on version one's row and 4 on the full demo's, and the economy model doesn't use it yet. It is what would make Rent Party's weight pay, and what would make every mistake that only costs weight show in money |
| A green bulb to work by (new) | The room's switch: the books' own way to see into the closet at night (Horticulture). Left out because a dark room teaches the same rule with nothing to buy |
| D1, an exact bag as a skill | The scale. Nothing here depends on it |

### Unreal, later

Nothing in this part needs Unreal to be judged. When the room is built, the rules, the tables and the preset carry over unchanged, each slice becomes one of the grower's cut build weeks in the [build order](../demo/one-room-demo.md#the-growers-cut-what-makes-it-a-weed-simulator), and the hand games have to be judged again in 3D, as bagging does.

### How this part was checked, and what wasn't

- **Measured:** seven setups, 100 weeks each for five kinds of player, plus curves for the cut hour, the drying speed, the jar and the cure, on a scratch copy of the tables and the week playthrough's own code. The real tables were not changed. The scratch code and the full tables are in the project's files under `grow-cycle/`, not in this repository; making it a kept sweep beside `Tools/balance-sweep.sh` is the first job of slice 1.
- **Attacked:** a second helper read this design against the rules, the books and play test 2, and compiled the plant model to check single grows. Its 24 findings are folded in above; the five in "Measured first" were found by both.
- **Not measured:** a player who stays up to cut on the evening the plant is ripe; anything in the jobs table, whose targets are still to be met; the hand games, which no number can judge.
- **Simplified in the measurement:** the shortcut and careless players leave buds on the line until they sell, and a jar's sweat doesn't exist yet, so every jar filled at the snap was perfect.
- **Slices 6 and 7** were measured, attacked and checked against the books again, on their own: [how slices 6 and 7 were checked](#how-slices-6-and-7-were-checked).

## What this costs, honestly

- **Time.** Version one is 26 build weeks. The must-haves make it about 38 before a proper demo could be called a weed simulator, and [version 6's sharing pieces](../demo/one-room-demo.md#later-versions) (endings, save slots, a feedback button, about 6 weeks) still stand between that and a release.
- **Order.** The must-haves are mostly version 4's growing ideas, pulled ahead of version 2 (someone is watching) and version 3 (customers who remember). If nothing else moves, the hallway and police slip by about three months. The [roadmap order](roadmap-order.md) you decided would need a look.
- **A longer first grow.** A light-flowering plant takes about a game day longer than the autoflower, and hanging the buds dry adds about 14 in-game hours on the demo rules (measured in the book check). The opening week's money was tuned without either, so it had to be measured again before any number changes. It was: [the careful grower's first sale moves from day 5 to day 6, and $67 of the first week's cushion goes](#measured-first-on-todays-numbers-care-doesnt-pay).
- **More to break.** Every hands-on step is one more thing to test in two windows and one more guide written ahead of the editor.

## The road there

1. **Version one as written, build weeks 1 to 26.** It ends with the fun check. This is the early playable build: private, for you and your testers at Checkpoints A and B. Nothing is released.
2. **The grower's cut: the must-haves.** Played in the browser game first, in [eight slices](#built-and-played-in-the-browser-first): M4 first, because measured without it the shortcuts win, then M1, M2, M3, M5, then M6 and M7 together. The about 12 build weeks in the room come after, in the same order, and count only what the browser can't judge: the hands.
3. **The specials you picked.**
4. **Only then** the pieces a release needs.

## What was not checked

- The plugin's tests were not run again for this page. "What the demo still lacks" ([pull request 206](https://github.com/SubparSalad/feloniousactivity/pull/206)) counted 1,109 of 1,109 passing on 23 December.
- **Off** was judged from the rules, tables and test names, not by playing. **Missing** rests on searches of the growing code, not a full read.
- Nothing has been compiled by Unreal, and what picks the room and genetics rules at run time in Unreal is not wired yet.
- The last five points under "What other games teach" come from a newer round of the similar-games research that is still in its own pull request (214). They were taken from its summary, not checked against its sources here.
