# Selling the extra cheap, and offering less by text

**Status: designed on 23 December 2026. Offering less can be played in the browser game since 24 December; Val is not built yet.** The developer picked both ideas [on the cards](../to-review/open-choices.md#picked-on-the-cards): somebody buys the extra bud cheap, and you can offer a customer less than they asked for. Everything I chose without asking is in [the review list](../to-review/cheap-buyer-and-offers.md).

- **Every starting number here is an assumption** unless it says "measured" or has a source. All of them go in data tables.
- **What this page doesn't cover:** discounts, and fat or thin bags at the door. That is mechanic M16, *The price at the door*. This page decides *how much* is sold. That one decides *for how much*. [Where the two meet](#where-this-meets-haggling-at-the-door) is below.
- **Where it's played first:** the browser game, on the presets `GrowersCut` and `Phone`. Version one stays as it is. The PC game gets the same rules when its phone and door are built.

## In short

| | Offering less | Val, who buys the extra |
| --- | --- | --- |
| **You feel** | Honest and a bit exposed: you admit you're short, then wait for the reply | Relief, then a small sting: it's gone, and it was worth three times that |
| **You do** | Tap a smaller size on an order text | Say yes to her Saturday text, then pour bud into her tin until you want to stop |
| **You get** | Part of a sale you'd have lost | $4 a gram for bud nobody ordered, where regulars pay about $9 to $11.50 |
| **You risk** | They'd rather wait, and you've told them you're short | Selling her what Lenny asks for on Sunday |

## How it really goes

| What sources say | Where from | What the game takes from it |
| --- | --- | --- |
| A broker in Humboldt County paid growers about $1,300 to $1,700 a pound in 2013 ($2.90 to $3.70 a gram) and kept about $300 of the $1,800 she got for it. Growers with nobody else to sell to take the going rate. She asks what they want, and picks something else if it's too much | [Lost Coast Outpost](https://lostcoastoutpost.com/2013/sep/1/loco-pot-grower-and-broker) | One low price, take it or leave it, and she never haggles |
| Growers left with a glut in Oregon were offered $800 for a pound that had fetched over $2,300 a year before | [Rolling Stone](https://www.rollingstone.com/culture/culture-features/oregons-weed-glut-what-happens-to-excess-pot-697985/) | Extra bud is worth much less than ordered bud |
| More weight means a lower price per gram. In US self-reports the price per gram falls by about 0.24% for each 1% more bought. By that rule an ounce costs about 39% less per gram than an eighth (my arithmetic) | [Munksgaard and others, 2024](https://vbn.aau.dk/ws/portalfiles/portal/742802313/Conference_submission.pdf) | An ordinary ounce deal would be about $6 where regulars pay $10. Val's $4 is below even that, because nobody else is asking |
| In legal shops an eighth costs about 16% less per gram than a single gram | [Smart and others, 2017](https://pmc.ncbi.nlm.nih.gov/articles/PMC5673542) | A customer who wanted an eighth has a reason to turn down one gram |
| Most people get theirs from somebody they know: 89% from a friend or relative | [Caulkins and Pacula](https://www.ojp.gov/ncjrs/virtual-library/abstracts/marijuana-markets-inferences-reports-household-population) | Regulars would rather take less from you than start again with a stranger. And Val hears about you through Kai |
| When a shop is out of something, 19% of shoppers take another size, 26% another brand, 31% go to another shop, 15% wait and 9% give up | Gruen and others, 2002, as quoted by [the University of Regensburg](https://epub.uni-regensburg.de/21309/1/Diskussionsbeitrag_Stock-out__management.pdf) | Two answers a customer can give: take less, or wait. Going elsewhere was the third, until [it was dropped](#the-answers-a-customer-can-give) |

**Not found:** any study of what a customer says when a dealer offers less by text. The chances below are my assumptions, built from the last two rows. They're higher than the shop's 19% because you know each other, and because you make the offer yourself.

---

## Part 1: offering less by text

### What the player does

Lenny texts for a quarter. You have 5 grams. Today you can say yes and disappoint him at the door, or say no and get the same text tomorrow. Now there is a third answer.

1. The order card says **Not enough bud for this one yet**, as it does today. Under Accept and Decline there's a new button: **Offer less**.
2. Tapping it shows one button for each smaller bag you could fill right now, with its price: **An eighth · $35**. With only one size to offer, the button says it straight away and saves a tap.
3. Your text goes out: *"Short this week. I can do an eighth."*
4. Three dots while they think. The answer comes after that person's usual reply time (`ReplyMinutes` in `DT_PhoneContacts`: Kai 1 game minute, Nadia 2, Lenny 12), or straight away if that would run past the time they said they'd knock.
5. Their answer settles it. One offer an order: no second try with a smaller bag.

**Accept stays.** There may be a plant to cut before the knock. The button only shows when you're short, so an ordinary order still has two buttons.

### The answers a customer can give

| Answer | What happens | What it means for later |
| --- | --- | --- |
| **"That'll do"** | The order becomes the smaller bag, already accepted. They knock at the time they first said | They're still partly short, so they text again **sooner** |
| **"I'll wait"** | The order is off, as if you had said no. They try again another day | Nothing lost, nothing earned |

**Changed on 24 December 2026: nobody buys elsewhere because you offered less.** There was a third answer, "I'll ask around". [The exploit hunt](../research/exploit-hunt.md#dead-options) worked out that it made the button a mistake with Kai ($12.00 worse than Decline each time) and Nadia ($3.05 worse), because Decline is free and they text again tomorrow. Without it, counted one order at a time, offering less comes out 45 cents ahead of Decline with Lenny, 15 with Nadia and level with Kai.

**How much sooner:** each regular has a want that fills up over the days and empties when they buy. A half-size bag empties it half way. So Lenny, who wants a quarter about every three days, is back in about a day and a half after an eighth. Nobody ends up buying less in a week: they buy in smaller pieces.

**The chance of a yes** starts from each person's own number for half of what they asked, and falls in a straight line with the size of the offer:

> chance of yes = their number × (offered grams ÷ asked grams) ÷ 0.5, and never more than 1

| Asks, and is offered | Takes it | Waits | Why (all assumptions) |
| --- | --- | --- | --- |
| **Lenny:** a quarter, offered an eighth | 90% | 10% | You're the only door he has |
| Lenny: offered one gram | 26% | 74% | A gram is under half a day for him |
| **Kai:** an eighth, offered one gram | 43% | 57% | Half of it was for his friends anyway |
| **Nadia:** an eighth, offered one gram | 20% | 80% | She asked for 3.5 and she meant 3.5 |

**The dice.** One roll decides an order's answer. It comes from the simulation's own random numbers, in a stream of its own that is saved, the way the regulars' memory already has one. So closing the game and opening it again never changes an answer, and adding this never changes who texts when.

**The price doesn't move.** A smaller bag costs the same per gram as the one they asked for. That matters once [regulars order ounces](lamps-and-gear.md#regulars-order-bigger-bags), which are cheaper per gram: a quarter at the small-bag price would bring nearly twice the money for the same want. A discount is a different conversation.

### What they say

Draft lines. The full set needs at least three of each, and goes in `DT_Barks`.

| Who | Takes it | Waits |
| --- | --- | --- |
| Lenny | *That's fine. I'll make it last. I won't, but it's good to have a plan - Lenny* | *That's all right. Write to me when there's a whole one. I'm not going anywhere, that's my whole situation - Lenny* |
| Kai | *works. it was gonna be half my friends anyway* | *nah ill hold out for a real one* |
| Nadia | *That will do. Thank you for saying so before I was on the stairs.* | *No, thank you. I'll wait for the right amount.* |

### What goes in, what comes out

- **In:** an order with status `Texted`, the bag sizes in `DT_PackageSizes`, what you hold that isn't promised yet, and the customer's new number.
- **Out:** two new events, `OfferedLess` and `OfferAnswered`, which the phone turns into bubbles, and an order that is smaller or off.
- **The phone's history** keeps the size they asked for and the size they took.

### When something goes wrong

| What | What the game does |
| --- | --- |
| They had asked to pay later | A yes keeps that, unless they can pay for the smaller bag: then it's cash. An "I'll wait" isn't you refusing them credit, so it costs no trust |
| Rounding to whole dollars moves the price a gram | A regular who remembers prices takes half a dollar on the bag as the same price |
| You sell the bud before they answer | Nothing special. It's a promise you can't keep, exactly like Accept today |
| You go to bed while they're thinking | They answer, and a yes means a knock at the time they said. Sleep through it and it's a missed order, as it is today |
| You hand over a fuller bag than agreed | Today's rule for a heavy bag, measured against the size you agreed, not the first one they asked for |
| Their text was the run's very first order | The button is there too. The stash jar has 8 grams, so it shouldn't come up |
| Version 3, where regulars remember | Offering less costs no trust. Saying yes and having nothing still does |
| Two players tap at once | The server takes the first answer and tells the second it's been answered |

### Data

| Where | New | Starting value |
| --- | --- | --- |
| `Data/Economy/DT_Customers.csv` | `TakesHalfChance`: chance they accept half of what they asked | Lenny 0.90, Kai 0.75, Nadia 0.35, everybody later 0.60 |
| `Data/Core/DT_GameRules.csv` | `bCanOfferLess`: the switch, per preset | True on `GrowersCut` and `Phone`, which the browser game plays. On the rest when the PC phone has the button |

---

## Part 2: Val, who buys the extra

### Who she is

**Val, 61. House clearances.** When somebody in Corvale dies, moves in a hurry or stops paying, Val empties the rooms and sells what's in them from a folding table on Sundays. She cleared 4B before you moved in. She left the mattress.

She buys your extra the way she buys a dead man's records: by weight, one price, sold as seen. She never asks why you're selling, and she's one of the few people who have seen your room with nothing in it.

Her past, her secret, how she talks and what she looks like are in [Who everybody is](../story/characters.md#val), with the rest of the cast. She isn't based on anybody real.

**Why a new person and not Plumber.** Plumber already offers to take a whole harvest in demo version 4, to settle what you owe him. He's a teacher who wants you to need him. Val wants nothing from you at all, which is colder, and it lets her come every week without wearing out his story. Both start from the same price per gram. Plumber pays it for anything, and Val pays less for poor bud.

### What the player does

1. **Saturday morning, a text.** *"Val. House clearances. Kai says you've got more than you can shift. Four a gram, any condition short of mold. Tonight?"* Buttons: **Come by** and **Not this week**.
2. **Saturday evening, a knock.** Not a customer's knock: the bump of a trolley wheel against the door.
3. **The pour.** She holds a biscuit tin up to the chain, hanging from a little spring scale. You pick a jar and tip it. The needle climbs, and the price on her sticker climbs with it. Let go and it stops. You choose how much, with your thumb.
4. **Under the tin, one line** about what you'd have left: *"You'd have 9 g left. Lenny usually takes 7."*
5. **She presses the lid on, sticks a round orange price sticker on it and pays.** The trolley squeaks away down the hall.

**No bagging and no weighing.** It's the least work in the game, and it pays like it.

### When she shows up

| Rule | Starting value | Why |
| --- | --- | --- |
| Her day | Saturday, once a week | Her table is on Sundays. The rent is due on Sunday too, so she stands there the night before it |
| Her text | Between 10 in the morning and noon | Time to decide, and time to trim or jar something first |
| Her knock | On a quarter hour between 7 and 9 in the evening, never within half an hour of a regular's | The door has one caller at a time |
| She only texts if you have enough extra | 7 grams or more of dry bud, not counting what's promised to an accepted order | A text you can't use is noise. The story's reason: Kai talks |
| She takes at most | 28 grams a visit | It's a biscuit tin. Even full it pays $112, less than the $160 rent, so nobody can live off Val |
| If you say no, or don't open | She comes back next Saturday. It costs nothing | She has other rooms to empty |

The exact minutes of the text and the knock are the only things rolled, from a saved stream of her own. **Her price is never a dice roll.**

### What she pays

$4.00 a gram for bud that scores 64 or more, which is where regulars pay their full usual price. Below that, her price falls exactly as theirs does (`DT_GradePrices`). It never rises above $4. The table shows the price at each grade's own point in that table:

| The bud | Lenny pays | Kai | Nadia | **Val** |
| --- | --- | --- | --- | --- |
| Exotic | $19.80 | $22.00 | $25.30 | **$4.00** |
| Loud | $13.50 | $15.00 | $17.25 | **$4.00** |
| Good | $9.00 | $10.00 | $11.50 | **$4.00** |
| Mids | $6.30 | $7.00 | $8.05 | **$2.80** |
| Shake | $3.60 | $4.00 | $4.60 | **$1.60** |

- **She never beats a regular,** whatever the bud. A flat $4 would have: it's more than Lenny pays for Shake.
- **Good care is wasted on her.** So the best jar goes to Nadia and the worst goes in the tin, and learning which is which is part of the game.
- **Several jars in one tin:** each jar's grams are priced for that jar's bud, added up exactly, and rounded down to the dollar **once, when the tin closes**. Rounding every pour would let a player tip in a pinch at a time and earn over $6 a gram.
- **Wet bud is refused too:** her tin takes only bud that's dry enough to seal in a bag. Fresh bud weighs 3.52 times what it does dry, so by weight alone her $4 would be $14 for a dry gram, more than any regular usually pays ([the exploit hunt](../research/exploit-hunt.md), finding 6).
- **Moldy bud is refused:** anything under her own `RefuseBelowSafety`. The regulars' line of the same name is 0, never, on every preset today.

### What it risks

1. **Now, in the browser game: you sell what you needed.** She comes before you know what next week's texts will ask for. Measured: a careful player who sells her everything turns away about three more texts in two weeks, and makes about one sale fewer. The line under the tin is there so it's a choice and not a trap.
2. **Once haggling is built: cheap bags around.** What Val buys on Saturday is on a table on Sunday. If she took 14 grams or more, *"somebody else is cheaper"* is true for a week, so a regular who tries for a discount can use it. Until rivals exist, she's what makes that reason honest.
3. **From demo version 2: another caller in the hallway,** counted like any other visitor. And people in this building know what her trolley means. Doreen: *"4B? Who's gone?"*
4. **From stage 2: strangers.** Your regulars know you. Val's customers don't, so a bag with your product's name on it can turn up on somebody you've never met. `TalkRisk` 0.25, between Kai (0.15) and Lenny (0.30).

### When something goes wrong

| What | What the game does |
| --- | --- |
| You said yes, then sold it all to regulars | She looks in the tin, says so, and goes. No cost |
| Two callers at once | The regular is served first. Val waits on the stairs, up to the usual time at the door |
| You pour in the wrong jar | Nothing is sold until you press **Close the tin**. Until then, **Tip it back** returns all of it |
| The game closes in the middle of a pour | The tin was never closed, so the bud is still in your jars |
| You're evicted before Saturday | She doesn't text. A later version may send her to clear the room |
| Two players at the tin | One pours at a time, as with the scale. The server checks the grams and does the sum |

### Data

A new table in `Data/Economy/`, `DT_BulkBuyers`. One row, `Val`:

| Column | Starting value |
| --- | --- |
| `Version`, `Slice` | 2, `GrowersCut` |
| `Character` | `Val` |
| `Weekday` | Saturday |
| `FirstDay` | 6 |
| `TextFirstHour`, `TextLastHour` | 10, 12 |
| `VisitFirstHour`, `VisitLastHour` | 19, 21 |
| `MinSpareGrams` | 7 |
| `MostGramsPerVisit` | 28 |
| `RefuseBelowSafety` | 50 |
| `CheapTalkGrams`, `CheapTalkDays` | 14, 7 (used once haggling is built) |
| `TalkRisk` | 0.25 (used from stage 2) |

**The price** is `ContactBuysPerGramUSD` in `DT_GameRules`, which exists already: from 0 to **4** on `GrowersCut` and `Phone`, and 4 on the full demo as now. Plumber's version 4 scene reads the same number.

**The switch** is a new column beside it, `bBuysExtra`: False everywhere until step 5 turns it on for `GrowersCut` and `Phone`. The price can't be the switch, because the full demo's is 4 already and she'd turn up there before her door exists.

---

## Measured

The numbers were tried on a scratch copy of the simulation: 100 runs of 14 days for each kind of robot player, on today's tables. The scratch code isn't in the repository. Rent 1 was paid in all 100 runs everywhere, so only rent 2 is shown.

**As the grower's cut plays today** (typical run, money over both weeks)

| Robot | Today | Offers less | Val gets everything | Val, 7 g kept back | Both, everything | Both, 7 g kept back |
| --- | --- | --- | --- | --- | --- | --- |
| Careful | $619, 28 g left over | $632 | $647, nothing left | $704, 7 g left | $650 | **$717** |
| Casual | $553 | $562 | $570 | $612 | $571 | **$621** |
| Careless, rent 2 paid | 65 of 100 | **92** | 65 | 65 | 92 | 92 |
| Shortcut | $398 | $387 | $441 | $454 | $446 | $443 |

**With every growing step switched on** (wet buds, drying, feeding, night rules)

| Robot | Today | Offers less | Val gets everything | Val, 7 g kept back | Both, everything | Both, 7 g kept back |
| --- | --- | --- | --- | --- | --- | --- |
| Careful | $638 | $650 | **$572** | $638, she never comes | $583 | $650 |
| Casual | $425 | **$395** | $532 | $504 | $496 | $489 |
| Careless, rent 2 paid | 56 of 100 | **84** | 52 | 56 | 76 | 84 |
| Shortcut | $393 | $380 | $428 | $436 | $435 | $437 |

**These don't match [the committed table](../balance/grower-cut.md),** which has careful at $654 and careless paying rent 2 in 99 of 100. That page was made before later changes to the growing rules. Step 3 makes it again first, and compares with the new one.

**What that says**

- **Offering less helps most where it hurts most.** A careless player is short of bud, and it saves about 27 runs in 100 from eviction.
- **It can cost money.** A casual player loses about $30 with every step on: some customers go elsewhere who would have come back the next day, when there was bud. *These numbers are from before that answer was dropped. Step 3 measures it again.*
- **For the careful player, Val rewards keeping some back.** Selling her everything earns them $28 over two weeks. Keeping 7 grams back earns $85. With every step on, selling her everything leaves them $66 worse off than with no Val at all.
- **For the casual player, she's simply good.** With every step on they end each fortnight with a whole harvest unsold, and she turns it into about $100.
- **In the first two weeks she can miss your last harvest.** With every step on it's cut on day 13 and still wet that evening. She takes it the Saturday after, and the run goes on after the result card, so it still pays.
- **She doesn't rescue anybody.** A careless player rarely has extra to sell. When they do and sell it, it can cost them the rent: 52 of 100 pay, against 56 without her.
- **One target needs watching.** Careful play should earn at least 25% more than the shortcut. It holds everywhere except when both players sell Val everything with every step on, measured against the shortcut player who takes the buds down when dry: 20%, with or without offering less. A 14-gram tin makes that worse (16%). When both keep 7 grams back it's 31%. So the build is held to the players who keep some back, and the warning line under the tin is what teaches it.

**Not measured:** the browser game itself, more than two weeks, new regulars after week two, haggling, and any price but $4 with every step on.

## Where this meets haggling at the door

| Question | Answer |
| --- | --- |
| Which comes first on one order? | The amount, by text. If the order has a push for a discount in it, that's then about the smaller bag |
| Does offering less make a push likelier? | No. The two never share a dice roll |
| What is a fat or thin bag measured against? | The size you agreed |
| Does anybody haggle with Val? | No. One price |
| What does this page hand over? | One fact, "cheap bags are around until day N", for the reason *somebody else is cheaper* (`CheaperElsewhere`). M16 leaves that reason out until rivals exist in stage 3. This fact would let it in sooner |

## How to see it in the demo room

| Command (new) | What it does |
| --- | --- |
| `fa.Val` | She texts now, whatever day it is and however little you have |
| `fa.OfferAnswer Takes` or `Waits` | The next offer gets that answer |
| `fa.Look` | Two new lines: spare grams and her next visit, and for each regular how full their want is |

Step 9 builds them. In the browser game, the playtest page's list gets the same two commands in steps 2 and 5.

## What the save keeps

- **On an order:** the size first asked for, and whether you're waiting for their answer. The new status and the new ending go **last** in their lists, so old saves read the same.
- **For Val:** her next visit, whether she's been told yes, the grams she took last time and on which day, and her random stream.
- **An old save** opens with no offer waiting and Val due on the next Saturday. The two new streams, hers and the one for offers, start from the save's own number, so opening it twice gives the same game.

## Building it: small pull requests, smallest first

Each works alone. **Offering less goes first:** it's smaller, and it helps the players who are struggling. 1a and 1b share no files, and neither do 4a and 4b, so helpers can do each pair side by side.

| Step | What the player gets | Files | Done when |
| --- | --- | --- | --- |
| **1a. The rule for offering less** *Built, behind a switch that is off* | Nothing yet: no button calls it | `Economy/EconomyModel.h` and `.cpp`, `Economy/EconomyDataRows.h` and `.cpp`, `Core/GameRulesRow.h`, `Phone/PhoneLog.h` and `.cpp`, `Saving/EconomySaveSections.cpp`, `Saving/PhoneSaveSections.cpp`, `Data/Economy/DT_Customers.csv`, `Data/Core/DT_GameRules.csv`, `Data/row-structs.md`, `Tools/check-data.py`, `Tools/status/systems.toml`, `Tests/EconomyData.h` (it loads customers for the tests and the browser), new `Tests/OfferLessTests.cpp`, `Tests/SaveCoverageLists.h`, `Tests/SaveExamples.h`, `Tests/Fixtures/SaveRanges.txt` | Over 10,000 offers each answer comes within 2 points of its chance. With the switch off, a run plays event for event as before. A save made while they're thinking gives the same answer after loading |
| **1b. The answers' words** *Built* | Nothing yet | `Data/Story/DT_Barks.csv` | Three lines for each answer each regular can give, and the data check passes |
| **2. The button in the browser game** *Built* | Offer less, dots, an answer | `Tools/prototype/core/Game.h`, `Game.cpp`, `GameView.cpp`, `GameSave.cpp`, `World.h` (nothing reads `ReplyMinutes` yet), `web/phone.js`, `web/goals.js`, `web/words.js`, `interface.md`, `build/goals.test.mjs`, `build/scenarios.mjs`. `WhyNotAccept` and `HasEnoughForAnOrder` change too: today under 3.5 g counts as nothing to sell, so a one-gram offer would be refused | On a phone, from the text to the answer in two or three taps. The button never shows a size you can't fill. No answer ever comes after the knock |
| **3. Robots that offer less** | Nothing: it's the measuring | `Tests/WeekPlaythroughTests.cpp`, `Tools/balance/CutSweep.cpp`, `docs/balance/grower-cut.md`, made again on today's tables before anything changes | Careful still earns at least 25% more than the shortcut, and careless players pay rent 2 more often than without it |
| **4a. Val's rule** *Built* | Nothing by itself: step 5 turns her on | New `Economy/BulkBuyers.h` and `.cpp` (beside `PreRolls`), new table `DT_BulkBuyers` and its row struct, `Core/GameRulesRow.h`, `Data/Core/DT_GameRules.csv`, new `Saving/BulkBuyerSaveSections.cpp`, `Saving/SaveSections.h` and `.cpp`, `Data/row-structs.md`, `Data/README.md`, `Tools/check-data.py`, `Tools/check-docs.py`, `Tools/check-loaders.py`, `Tools/speed/models.csv`, `Tools/status/systems.toml`, new `Tests/BulkBuyersTests.cpp` and `Tests/BulkBuyerData.h`, and step 1a's three save files in `Tests/` | She never pays more than the cheapest regular would for the same bud, at any score from 0 to 100 and however small the pours. No bud appears or vanishes over 1,000 random visits |
| **4b. Val's words and row** *Built. Her cast-looks and cast-clothes rows come with step 6* | Nothing yet | `Data/Story/DT_Characters.csv` and `Data/Phone/DT_PhoneContacts.csv` (both rows as version 1, or the browser won't load her name), `Data/Story/DT_Barks.csv`, `SourceArt/Characters/cast-looks.csv` and `cast-clothes.csv`, then `Tools/cast_sheets.py` makes `SourceArt/prompts/cast-demo.md` | The data check passes, and with the name covered nobody mistakes a line for Nadia's |
| **5. Val in the browser game, plain** *Built ([what was picked](../to-review/val.md)). The robots gain her with step 3* | Her text, her knock, a slider for how much, and the line about what's left. `bBuysExtra` turns True and the price goes from 0 to 4 on `GrowersCut` and `Phone` | `Tools/prototype/core/Game.h`, `Game.cpp`, `GameView.cpp`, `GameSave.cpp`, `World.h`, `web/phone.js`, `web/door.js`, new `web/tin.js`, `Data/Core/DT_GameRules.csv`, and step 3's three files so the robots gain her | A run sells her 20 grams, and the jar, the tin and the cash agree. The 25% target holds for robots that keep 7 grams back |
| **6. Her picture** | A person at the door instead of a gray shape | `SourceArt/Characters/Cast/`, `Tools/prototype/web/pictures/`, `web/people.js`, `docs/legal/credits.md` | You know who it is at thumb size, by the trolley and the orange sticker |
| **7. The pour** | Tipping the jar, the needle, the sticker, the sounds | `web/tin.js`, `web/handsounds.js`, `web/sounds/` | Stopping within half a gram of what you meant, four times in five, with one thumb |
| **8. Cheap bags around** | A regular mentions the table on Sunday | `Economy/BulkBuyers.cpp`, and M16's table of reasons | Only after haggling is built. The reason is never used in a week when Val took under 14 grams |
| **9. The same in Unreal** | The button on the PC phone in build week 14, Val at the door in weeks 15 and 16 | `Economy/EconomyComponent.h` and `.cpp`, `Debug/DebugRoom.cpp` for the `fa.` commands, `docs/guides/debug-room.md`, `docs/guides/demo-screens/phone.md`, and the switches in `Data/Core/DT_GameRules.csv` | Two players: one offers less while the other accepts, and the phone shows one answer to both |

`Economy/`, `Core/`, `Phone/`, `Saving/` and `Debug/` are folders of the simulation plugin (`Plugins/FeloniousSim/Source/FeloniousSim/`, headers in `Public/`, code in `Private/`), and `Tests/` is its test folder. `web/` and `build/` are in `Tools/prototype/`.

- **What gets in whose way:** steps 2 and 5 both change the browser game's core, 1a and 4a both change the save lists, and 1b and 4b both add to `DT_Barks`, so none of those pairs runs at the same time.
- **Later, if the first version is fun:** a **"Got your quarter now"** button for a customer who said they'd wait, and Val clearing the room after an eviction.
