# The perfect weed simulator, in one room

**Status: decided on 23 December 2026.** You chose all eight must-haves. They are now [the grower's cut](../one-room-demo.md#the-growers-cut-what-makes-it-a-weed-simulator) in the one-room demo build order, built after version one. The specials are still yours to pick, any time. This page stays as the record of why.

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

- **Nothing runs in Unreal yet.** The Unreal project is made in session 5 of your first month. See "What the demo still lacks" ([pull request 206](https://github.com/SubparSalad/feloniousactivity/pull/206)).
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
| 9 | Flowering | Switches to long nights and watches the stretch, then the first flowers in one to three weeks (Rosenthal, Horticulture) | **On** for the autoflower, by age. **Off** by light. The rule the book check found wrong is fixed: a plant now needs one long unbroken night to start flowering. What broken nights do to a plant already in flower is being designed now, in its own pull request | You turn the timer and the plant answers. Break the nights and it answers that too |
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
| M7 | A light switch, the outlet timer, the true flowering rule and broken nights | Steps 3 and 9. Indoors, the light cycle is the grower's main lever | Off. The flowering rule is fixed; broken nights are still being designed | 3 |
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

## What this costs, honestly

- **Time.** Version one is 26 build weeks. The must-haves make it about 38 before a proper demo could be called a weed simulator, and [version 6's sharing pieces](../one-room-demo.md#later-versions) (endings, save slots, a feedback button, about 6 weeks) still stand between that and a release.
- **Order.** The must-haves are mostly version 4's growing ideas, pulled ahead of version 2 (someone is watching) and version 3 (customers who remember). If nothing else moves, the hallway and police slip by about three months. The [roadmap order](roadmap-order.md) you decided would need a look.
- **A longer first grow.** A light-flowering plant takes about a game day longer than the autoflower, and hanging the buds dry adds about 14 in-game hours on the demo rules (measured in the book check). The opening week's money was tuned without either, so it must be measured again with the week playthrough before any number changes.
- **More to break.** Every hands-on step is one more thing to test in two windows and one more guide written ahead of the editor.

## The road there

1. **Version one as written, build weeks 1 to 26.** It ends with the fun check. This is the early playable build: private, for you and your testers at Checkpoints A and B. Nothing is released.
2. **The grower's cut: the must-haves, about 12 weeks.** Harvest side first (M1, M2, M3, M4), because it needs no new plant behavior and each week ends in something you can play. Then M5. Then M6 and M7 together, once the broken-nights rule is settled. A private build after each.
3. **The specials you picked.**
4. **Only then** the pieces a release needs.

## What was not checked

- The plugin's tests were not run again for this page. "What the demo still lacks" ([pull request 206](https://github.com/SubparSalad/feloniousactivity/pull/206)) counted 1,109 of 1,109 passing on 23 December.
- **Off** was judged from the rules, tables and test names, not by playing. **Missing** rests on searches of the growing code, not a full read.
- Nothing has been compiled by Unreal, and what picks the room and genetics rules at run time in Unreal is not wired yet.
- The last five points under "What other games teach" come from a newer round of the similar-games research that is still in its own pull request (214). They were taken from its summary, not checked against its sources here.
