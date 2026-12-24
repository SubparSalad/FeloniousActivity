# M16. The price at the door

**The director's idea, 23 December 2026,** worked out in full. This page is the design. All the steps of [Build it small](#build-it-small) are built. Step 1, the price fixed at the yes, is for every version, and the selling model and the browser game do it now. Steps 3 to 6, the pushes at the door with their lines, their save and three answers on screen, sit behind `bDiscountTries` in `DT_GameRules`. It is on for `Phone` and `GrowersCut`, the two presets the browser game plays. Unreal has them once the haggling tables are set on the economy, and version one (the `VersionOne` row) keeps its plain haggle. Steps 7 to 9 add the price of a bag that's off, what regulars remember and pushes by text. The director's words and the picks behind this page are in [Answers from the cards](../to-review/open-choices.md#prices-discounts-and-fat-bags) and [To review: price haggling](../to-review/price-haggling.md).

**In one line:** you name a price and they say yes, and now and then somebody tries to change it anyway; and because you filled the bag, you know better than they do whether they have a point.

| | |
| --- | --- |
| **Fits** | The browser game first (the `Phone` and `GrowersCut` rows), then the same rules in Unreal |
| **Builds on** | The built haggle (one offer, hold or meet in the middle), the built scale and sealed bag, each regular's payday, budget and usual price |
| **New here** | A deal that sticks at the yes, pushes for a discount with a reason that is true or a bluff, a third answer, a price for what the bag really weighs, and what a thin bag costs you later |
| **Size** | Eleven small pull requests, [listed below](#build-it-small). The first is a few lines |

Every number on this page is an **assumption** to start from, unless a source or a measurement is named beside it. All of them live in data tables.

## The player fantasy

*I know what's in the bag, and I know when you get paid.*

Selling should feel like reading a person, not like closing a menu. Lenny says his check is late. Is it Thursday? Then it's probably true, because he's paid on Fridays. Kai says the bag looks small. You weighed it, so you know. The skill is in paying attention, and the risk is that you were the one who made the bag thin.

What the player should feel, in order: sure of the deal, caught off guard at the door, then clever, generous or guilty depending on the answer.

## The core loop

1. **Set a price** on the phone, per gram, as today.
2. **Say yes to a text.** Your answer names the price: "An eighth, $35. Come at six." That's the deal, and it stays the deal.
3. **Fill the bag.** The scale shows the weight. Stopping early or adding a bit is up to you.
4. **Hand it over.** If the bag is off, you choose: the agreed price, or a price for what it weighs.
5. **Now and then, they push.** By text just after the yes, or at the door with your bag in their hand. They give a reason.
6. **Answer.** Hold your price, meet in the middle, or let them have it.
7. **Live with it.** A thin bag they notice brings them back later, and with a grudge. A fat one brings them back sooner.

## What we know from the real world

The rules lean on these. Most of the research isn't about sales at an apartment door, so it sets the shape of a rule, not its exact number.

| What was found | Source | What the game takes from it |
| --- | --- | --- |
| In 99 bags bought in New York in 2005, the weight ran from 24% under to 11% over what was claimed. Bags sold by weight were 5% light on average | [Sifaneck and others, 2007](https://pmc.ncbi.nlm.nih.gov/articles/PMC2077843) | Thin and fat bags are both normal, and thin is more common. The range a bag can be off in the game matches |
| Lifting two weights of around 50 g, people notice a gap of about 9 to 10% | [Brodie and Ross, 1984](https://link.springer.com/content/pdf/10.3758/BF03207502.pdf) | Nobody feels a bag that is 0.3 g short |
| At 5 g it takes a gap of about a third in the palm of a hand | [Brodie's thesis, Stirling](https://dspace.stir.ac.uk/bitstream/1893/32355/1/Brodie-thesis.pdf) | At the door only a very thin bag shows. The rest is found on a scale at home |
| 46 cannabis users guessed weights 67% too high on average | [Study in *Cannabis*, 2022](https://pmc.ncbi.nlm.nih.gov/articles/PMC10212248) | Somebody without a scale can be wrong, so "this looks small" can be said about a fair bag |
| 25 dealers said who they short: strangers, people low on cash, people who don't know prices. Regulars are treated fairly and sometimes get extra | [Jacques, Allen and Wright, 2014](https://andreaallen.pubpub.org/pub/drug-dealers-rational-choices-on-which-customers-to-rip-off/release/1) | Cheating works best on whoever can't check, and regulars are the ones it hurts to cheat |
| A buyer praised a seller who "always gives me a fat bag" (44 people interviewed) | [Belackova and Vaccaro](https://bibliography.maps.org/resources/download/18688) | A fat bag at the agreed price buys goodwill |
| Shorted buyers complain, send a photo of the scale, or quietly go elsewhere (stories, not counted) | [MEL Magazine](https://melmagazine.com/en-us/story/how-to-confront-your-drug-dealer-if-they-short-you) | The complaint comes later, by text, and the next order comes later too |
| In 25 million eBay haggles about 45% ended in a deal, and offers to split the difference were accepted more often than others | [Backus and others, 2018](https://www.nber.org/papers/w24306.pdf) | Meeting in the middle is the sure answer. Holding is the gamble |
| Retail prices are usually round, so nobody has to make change | [Reuter and Caulkins, 2004](https://reuter.it-prod-webhosting.aws.umd.edu/sites/default/files/reuter/files/Working%20Papers/Illegal%20Lemons.pdf) (mostly other drugs) | "Call it thirty" is a real push |
| Changing the terms after somebody has said yes works because they already said yes | [The low-ball effect](https://en.wikipedia.org/wiki/Low-ball), after Cialdini and others, 1978 | They wait until they're at the door |

**Looked for and not found:** how often cannabis buyers push for a discount at the door, how many own a scale, and how many leave after a thin bag. Those numbers are guesses here, and the game's own feel decides them.

## The rules

### 1. The deal is made at the yes

- When you say yes, the order keeps the price: your price per gram, times the size they asked for, in whole dollars.
- Changing your price later only counts from the next yes. Raising it just before the knock was the best trick in [the third play test](../to-review/play-test-3.md), and that stops working. You can still change it between one yes and the next, and [Risks](#risks) says what that earns.
- When offering a customer less by text gets built, the deal is for the size you both agreed.
- **One price dial, for every size.** You name one price per gram. When regulars start [ordering halves and ounces](../proposals/lamps-and-gear.md#regulars-order-bigger-bags), those two go at half of it, and half of what they usually pay and of the most they'd pay, so $10 on the phone is right or wrong in the same way for every bag. The half is a new column in `DT_PackageSizes`, `PriceShare`: 1 up to a quarter, 0.5 above it. A half of Good bud is then $63 for Lenny, $70 for Kai and $81 for Nadia, and an ounce $126 and $140, which averages out to that page's $72 and $132.
- A call, or a deal made in person, ends in the same place: one order with one agreed price. Only texts are in the demo.

- By text they only agree to a number. They haven't seen the bud, so a price that's too much for it is settled at the door, as today.

This rule has no switch. It holds in every version, because it closes a trick rather than adding a feature.

### 2. Now and then, they push

An order gets **one push for a discount at most**, by text or at the door, never both.

How likely a push is:

- **At or below what they usually pay:** the customer's own chance, `DiscountTryChance`. It is 0 on their very first order.
- **Above what they usually pay:** the same chance, plus how far your price is on the way from their usual to their limit. Halfway adds 50%, and at the limit they always push. Today everyone above their usual pushes every single time, so at the starting price of $10 a gram Lenny haggles over ordinary bud at every visit.
- **After a thin bag they noticed:** plus `AfterThinBag`, until you've made up for it.

About a third of the pushes come by text right after your yes, judged against ordinary bud. The rest come at the door, after they agreed, judged against the bud in the bag. A price above what they usually pay is only pushed at the door, once they can see whether the bud is worth it.

**At the door, the game checks in this order and stops at the first that fits:**

1. The bag is far too thin, or moldy: refused, and the deal stands. Built, though no bag is refused for mold yet, because `RefuseBelowSafety` is 0 in every version.
2. You charged for the extra and they say no: back to the agreed price ([rule 5](#5-fat-bags-and-thin-bags)).
3. The price is over their limit for this bud: one last offer, or they leave. Built.
4. The bag shows it's thin and you're charging the agreed price: they say so. This isn't a push, so it can come after one.
5. They already pushed by text, or they're buying on credit: they pay. The same when you charged by weight, unless the price is above their usual: shaving a little off a bag is no way around that.
6. The dice say they push: above their usual price that's the reason, otherwise one from the table.
7. They pay.

**What a price is compared with:** their usual price and limit for the grams you're charging for. So a fat bag at a fat price isn't "dear", and the dice and the table see the same thing.

**Closing the door** in the middle of a push counts as holding and losing them. Today it's free, and they come back the next day.

Mitch skips steps 4 and 6 altogether: he never haggles and never checks.

### 3. Every push has a reason

If your price is above what they usually pay, that is the reason, and they offer their usual price, as today. Otherwise the reason comes from the table below. Most are true: the game looks at who they are and picks one that fits. A share of each customer's pushes, their `BluffShare`, is a bluff instead: a reason that isn't true, from the rows where `bCanBluff` allows it. If nothing fits, they don't push.

| Reason | They say, more or less | It's true when | They offer | How the player can tell |
| --- | --- | --- | --- | --- |
| `ShortOnCash` | "Could you do $28? My check comes Friday" | Payday is one or two days away, or they've already bought from you since the last one | 20% less | Their payday, which their lines have to give away (step 4), and what you've sold them this week |
| `Regular` | "I always come to you" | They've come to your door three times or more | 10% less | You know how often they've come |
| `LooksSmall` | "This looks small" | Never, as a push: a bag that really shows it's thin is step 4 above. Said about a fair bag, it's a bluff | 15% less | You weighed it |
| `LastWasLight` | "The last one was light" | Their last bag was thin, and you haven't made up for it | 15% less | You remember doing it |
| `NotAsGood` | "It's not as good as last time" | This bud scores at least 10 points under the last one they got, or a whole grade under where the price goes by grade | 15% less | The grade on the two bags |
| `RoundBills` | "I've got three tens. Call it thirty?" | The price is $3 or more over a round ten | The round ten | You can see the price |
| `CheaperElsewhere` | "I know a place that does it for less" | Rivals exist (stage 3) and one sells cheaper on this block | The rival's price | Nothing to check before stage 3, so it has no row in the table yet |

**Not in the table, on purpose.** "Can I pay you later?" is credit, already built for demo version 3. "Knock some off, I'm buying more" is a real one too, and waits until customers order different sizes.

**True or bluff matters when you hold.** Somebody who really is short may leave. Somebody who tried their luck always pays.

### 4. Three answers

| Answer | What happens | What it's good for |
| --- | --- | --- |
| **Hold your price** | They pay the agreed price or they leave. The chance they leave is below | You think it's a bluff |
| **Meet in the middle** | Always a sale, halfway between, in whole dollars, plus the seller's Charm later on | You're not sure |
| **Let them have it** (new) | Always a sale, at their price. If a reason from the table was true, they come back a little sooner | You know it's true, or you owe them one |

**The chance they leave when you hold** is their own `WalkAwayChanceAtLimit`, times a push strength: the reason's `WalkPush` when it's true, nothing when it's a bluff, or, for a price above their usual, how far it is toward their limit (the built rule). It never goes over 90%.

**A bag that shows it's thin is different.** There's no middle, because they're holding the proof. You charge what it weighs, or you hold, with the push strength at `CaughtWalkPush`: about four in ten Lennys leave, and nearly every Kai and Nadia. If your price is above their usual, what the bag weighs is counted from their usual price. Otherwise a dear price on a thin bag would pay better than on a full one.

A push by text works the same way. If you haven't answered by the hour they come, silence counts as holding your price. **So does silence at the door:** when their wait runs out in the middle of a push, you held, and the same roll says whether they pay for the bag you offered or leave. Today a haggle left alone ends with nothing lost, which would make waiting the free way out.

### 5. Fat bags and thin bags

**Picked by the director on a card, 23 December 2026:** you choose the price as you hand the bag over.

The bag in your hand says what the scale said, such as "3.1 g, 0.4 under". Within 0.1 g it's a fair bag and nothing changes. Otherwise there are two buttons:

| | The agreed price | A price for what it weighs |
| --- | --- | --- |
| **Thin bag** | You're overcharging. They may notice, now or at home | An honest discount. They thank you, and nobody is cheated |
| **Fat bag** | A gift. They come back sooner | You ask for the extra. They say yes or no |

**Will they pay for the extra?** Only if it's at most a quarter more than they asked for, their budget covers it, they aren't buying on credit, and the roll is under their `TakesExtraChance`. After a no, the two of you are back at the agreed price: hand the fat bag over anyway, or go and fill another while they wait. Handing it over then earns no "sooner", because you asked money for it first. It still makes up for a thin bag.

**Extra they pay for fills them up too.** A bag with a quarter more in it uses up a quarter more of what they want, so the next order comes a little later. Without this, filling every bag over and asking for the extra was free money: $562 in two weeks against $513.

**Do they notice a thin bag?**

- **At the door:** everybody does once it's a fifth short (`EyeNoticeShare`), such as 2.8 g for an eighth. Every bag that shows it gets a word, whatever the dice say, unless you already charged by weight.
- **At home:** once it's short by more than their own tolerance (0.2 g for Lenny, 0.3 g for the others), they may find it on a scale and text you about it. Lenny and Nadia always do. Each customer has a `NoticesAtHomeChance`.
- **Perhaps not:** Kai only has a kitchen scale, meant for pasta, and catches it about one time in three. This is the temptation, and the player finds it by knowing the customers.
- **What changes from today:** Lenny and Kai now remark on a thin bag right at the door, from 0.2 and 0.3 g, which no hand can feel. With the switch on, those lines are for a bag that shows it, and Lenny and Kai get new ones by text. Nadia's text stays as built.
- **A gift is always noticed,** because you say there's extra in it.
- **Far too thin:** a bag under the halfway mark to the next size down is still refused, as today.

The price uses **the scale's reading**, because that is what you both can see. Noticing uses **the true weight**. So a scale that has drifted makes you a cheat without knowing it, and the drift model for that is already built.

**Where trust is on,** the trust event for a light bag (`LightBag`) follows the same answer: no trust is lost over a bag they never found out about.

### 6. What they do about it afterwards

| What happened | How soon they order again | Next time |
| --- | --- | --- |
| A thin bag at the agreed price, and they found out | Half an order later | `LastWasLight` is true, and they're likelier to push |
| A thin bag they saw at the door, then paid for by weight | No change | They still remember, so they're likelier to push |
| A fat bag at the agreed price | Up to a quarter of an order sooner. The whole quarter when the extra is a quarter of their usual order, less below, nothing within their tolerance | Forgives a thin one, past their tolerance |
| A fat bag they paid the extra for | Later, by the share of their usual order that the extra was | Forgives a thin one |
| A fat bag at the agreed price, after they turned down paying for the extra | No change | Forgives a thin one, past their tolerance |
| You let them have it, and the reason was true | A quarter of an order sooner | Forgives a thin one |
| A fair bag, or a thin one you priced by weight yourself | No change. If your scale read too much, it counts as a thin bag | Forgives a thin one |
| A thin bag they never noticed | No change | No change: it makes up for nothing |

This uses the number the game already keeps for how much each customer wants to buy (`Urge`), so it needs no new system. Where trust is on, from demo version 3, trust does this job instead and the `Urge` changes are off, so nothing counts twice. Extra they paid for is the exception: it fills them up with trust on or off.

- **Buying never leaves them wanting more than before.** Whatever the thanks add up to, they stop at the size of the order they just had filled.
- **What they want is counted in their usual order,** the way offering a customer less counts it: half of their usual bag uses up half.
- **The weekly budget is a gate, not a cap.** They text when what's left covers their usual bag. What they pay then comes off it, and it stops at zero, so a dear bag can cost a few dollars more than was left. Paying for extra is stricter: only when the budget covers all of it.
- **What a fair bag is,** wherever another page counts them, such as the two in a row that bring [a bigger order](../proposals/lamps-and-gear.md#regulars-order-bigger-bags): any bag that forgives a thin one in the table above. A thin one they found out about starts the count over. One they never noticed doesn't count and doesn't start it over.

### 7. Who does what

| | Pushes when the price suits them | Bluffs | Finds a thin bag at home | Takes the extra | Why |
| --- | --- | --- | --- | --- | --- |
| **Lenny** | 25% | Now and then (0.15) | Always | 70% | He takes what you've got and says thank you. His scale was a wedding present |
| **Kai** | 35% | Often (0.4) | 35% | 20% | Money is tight, and Kai enjoys trying |
| **Nadia** | 10% | Never | Always | 40% | She weighs everything, and she doesn't say what she can't prove |
| **Tobes** (version 3) | 50% | Nearly always (0.8) | 20% | 30% | He haggles hard, and always knows a cheaper place |
| **Wren** (version 3) | 10% | Never | 20% | 40% | Can't bluff, and apologizes for asking |
| **Mitch** (version 2) | Never, whatever the price | Never | Never says so | 100% | He's a police officer. **A buyer who never argues about money is a clue** |

## The dice

**The game already has the random numbers this needs, and nothing here adds a second set.**

- They live in the simulation's `EconomyModel.cpp`: `NextRandom`, `RandomUnit` and `RandomBetween`, a small generator called SplitMix64. Its whole state is one number, `FEconomy::RandomState`, set from the run's seed and kept in the save.
- The browser game compiles that same C++, so it has the same dice. `Tools/test-prototype.sh` already checks that the browser and the PC give the same answers, line for line.

**How a push uses them.** When an order is planned, `PlanDay` draws the minute of the text and the hour of the visit. It then draws **one more number and keeps it on the order**, as `HaggleDice`. Everything about that order comes out of it, by running `NextRandom` on a copy and taking the results in this fixed order:

1. `Push`: do they try?
2. `Where`: by text or at the door?
3. `Bluff`: a true reason or a bluff?
4. `Reason`: which row?
5. `Hold`: if you hold, do they leave?
6. `Extra`: do they pay for the extra?
7. `Notice`: do they find a thin bag at home?

A new roll later goes at the end of the list, so older ones never change. The shops in `FrontModel.cpp` already split one roll this way.

**Why keep it on the order?**

- Closing the game and trying again gives the same answer. So does doing something else first.
- Your answer takes no number from the shared stream, which today's hold roll does. What you sell still changes who wants to buy when, as it should, but not through the dice.
- The number is drawn whether or not it ends up used, so replays stay in step.

**Switched off, nothing moves.** Without the switch the extra number isn't drawn and the hold roll stays where it is, so version one plays exactly as it does now.

## Inputs and outputs

| In | From |
| --- | --- |
| Price per gram, agreed price, size asked for | The phone and the order |
| True weight, scale reading, bud score | The sealed bag |
| Usual price, limit, payday, budget left, visits so far | The customer |
| `HaggleDice` | The order |

| Out | Who reads it |
| --- | --- |
| `HaggleStarted`, now with the reason and whether it came by text | Phone, door screen, session log |
| `SaleCompleted`, with how it ended and the bag's weight, as today | Jar, day summary, trust, achievements (`HagglesMet`, `HagglesHeld`) |
| `WalkedAway`, as today | Day summary |
| A new line for each reason, and one for turning down the extra | Texts and door talk |

The player is **never told** whether a reason was true. The game may hint after the fact, such as Kai paying at once with a shrug.

## Data it needs

Starting values. All are assumptions.

**`DT_HaggleReasons`** (new), one row for each reason:

| Row | Version | Where | TrueWhen | Amount | bCanBluff | Offer | OfferOff | WalkPush | Weight |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| `ShortOnCash` | 1 | Either | `PaydayNear` | 2 | True | `Share` | 0.20 | 1.0 | 3 |
| `Regular` | 1 | Either | `VisitsAtLeast` | 3 | False | `Share` | 0.10 | 0.3 | 2 |
| `LooksSmall` | 1 | Door | `BagLooksThin` | 0 | True | `Share` | 0.15 | 1.0 | 1 |
| `LastWasLight` | 1 | Either | `LastBagThin` | 0 | False | `Share` | 0.15 | 1.0 | 4 |
| `NotAsGood` | 1 | Door | `WorseBud` | 10 | True | `Share` | 0.15 | 0.8 | 2 |
| `RoundBills` | 1 | Door | `OverRoundTen` | 3 | False | `RoundTen` | 0 | 0.3 | 1 |

`Amount` is how much of `TrueWhen` it takes: days before payday, visits, points of score, or dollars over a round ten. A `Share` offer takes `OfferOff` off the price, and a `RoundTen` offer is the round ten under it. A bag that really shows it's thin gets its own word, so `BagLooksThin` as a push is only ever a bluff, about a fair bag.

`CheaperElsewhere` has no row yet, because the demo's `Version` numbers can't say "stage 3". It is added when rivals exist, along with the check and the offer it needs in the code.

`Weight` says how often a row is picked against the others that fit. "Bought since payday" needs nothing new: their budget is below its full size.

**`DT_HaggleRules`** (new), one row, the way `DT_TrustRules` does it:

| Column | Start | Meaning |
| --- | --- | --- |
| `TextShare` | 0.35 | Share of pushes that come by text |
| `AfterThinBag` | 0.35 | Added to the chance of a push after a thin bag they noticed |
| `BluffWalkShare` | 0 | How much of the walk chance is left when it was a bluff. At 0, a bluffer you hold always pays |
| `CaughtWalkPush` | 4 | The push strength when a bag is thin enough to see and you hold |
| `MostWalkChance` | 0.9 | The walk chance never goes above this |
| `FairBagGrams` | 0.1 | On the scale's reading: this close is a fair bag |
| `EyeNoticeShare` | 0.2 | This much short shows at the door |
| `MostExtraShare` | 0.25 | More extra than this, and nobody pays for it |
| `ThinBagUrge` | -0.5 | Added to how much they want to buy, in orders, when they find out |
| `FullGiftShare` | 0.25 | This much of their usual order as extra earns the whole `FatBagUrge` |
| `FatBagUrge` | 0.25 | The same, after a gift |
| `KindUrge` | 0.25 | The same, after you give in to a true reason |

**`DT_Customers`**, five new columns: `DiscountTryChance`, `BluffShare`, `TakesExtraChance`, `NoticesAtHomeChance` and `bNeverHaggles` (True for Mitch only), with the values in [Who does what](#7-who-does-what).

**`DT_GameRules`**, one new switch: `bDiscountTries`. True for `Phone` and `GrowersCut`. False for `VersionOne`, whose test says a fair price simply gets paid. False for `FullDemo` and `FullGame` until the trust numbers have been measured with it.

**`DT_Barks`**: about four lines for each reason and customer, for the door, and two for texts, plus texts about a thin bag for Lenny and Kai. The lines each regular has for `Haggle` stay for prices above their usual. Some of them already give one of these reasons in passing, such as Lenny's late check. They stay too, because version one uses them.

## Checking the numbers

A small copy of the selling rules played 1,500 fortnights for each row: three regulars, $10 a gram, day by day. It leaves out growing, being out, and the hour of the day, so read the differences, not the dollars. **The real check is step 10, with the week test the game already has.**

**With plenty to sell** (8 g to start and two harvests of 23 g):

| How they play | Money in 14 days | Pushes | Left without buying |
| --- | --- | --- | --- |
| Today's rules, meets in the middle | $475 | 5.0 in 9 orders | 0 |
| New rules, meets in the middle | $478 | 4.4 in 9 orders | 0 |
| New rules, always holds | $477 | 4.4 in 9 orders | 0.25 |
| New rules, always lets them have it | $461 | 4.4 in 9 orders | 0 |
| Every bag 11% thin, agreed price | $409 | 4.2 in 8 orders | 0 |
| Only Kai's bags 11% thin, agreed price | $477 | 4.5 in 9 orders | 0 |
| Every bag 23% thin, charges by weight when caught | $365 | At every handover | 0 |
| Every bag 23% thin, holds when caught | $254 | At every handover | 5.1 |

**After a bad harvest** (8 g and two harvests of 10 g):

| How they play | Money in 14 days |
| --- | --- |
| Fair bags | $273 |
| Every bag 11% thin, agreed price | $307 |
| Only Kai's bags 11% thin, agreed price | $272 |
| Every bag 23% thin, holds when caught | $253 |

What that says:

- **The new rules hardly move the money**: $478 against $475. So the $160 rent should still be safe, which step 10 has to prove.
- **Holding and meeting in the middle come out even.** Always giving in costs about $17 at $10 a gram. At each customer's own usual price it earns 1% more, because they come back sooner.
- **Cheating doesn't pay as a habit, and does when you're short.** That's the temptation the idea needs. Being greedy enough to be seen never pays, and shorting only Kai changes nothing you'd notice in two weeks.
- **At $9 a gram, where nobody finds it dear,** there were 1.3 pushes in 9 orders, and a third of them were bluffs. That is "every now and again".
- **Gifts of extra** cost money when bud is scarce ($445 against $478). With more bud than orders they brought in $581 against $513, about $5 a gram. The buyer who will take leftovers is set to pay $4 in the full demo's row, and isn't built. A generous seller with too much is right to be generous.

**Measured again on 24 December 2026,** after [the exploit hunt](../research/exploit-hunt.md) found ways to earn for nothing. Same small copy, with step 5's newest rules, plenty to sell, $10 a gram:

| How they play | Before the fixes | Now |
| --- | --- | --- |
| Fair bags, meets in the middle | $513 | $513 |
| Every bag a quarter over, asks money for the extra, gives it away after a no | $618 | $549 |
| Every bag 11% over, as a gift | $616 | $581 |
| Always holds | $510 | $510 |
| Reads every bluff right | $513 | $514 |

- **A gift is now the best thing to do with too much bud,** ahead of asking money for it. The 7% that asking still earns is mostly weekly budget that nobody was spending.
- **Reading the person is a small moment, not a way to get rich.** Every bluff read right is worth a few dollars, and there are one or two pushes in two weeks, so it adds up to about a dollar. No walk chance changes that: even with every push paid in full the fortnight is only 2% better. What makes it worth doing is that being right always works now.
- **Measured with step 6 in the browser game** (a careful test player, 30 runs of two weeks, 24 December): $469 earned with pushes against $474 without, 9 bags sold either way, and nobody lost the flat. Of 180 haggles before, 147 are left, because a price a little over their usual is now often just paid. A push with a reason comes up in 23 of those 270 sales.

**Measured with the built rules (step 10, 24 December 2026).** The week test's players, over 100 runs of the grower's cut's two weeks: [the table](../balance/grower-cut.md#haggling-at-the-door).

- **Holding and meeting in the middle come out close:** $681 against $662.
- **A new price before every yes** earns 9 to 10% more and means a haggle at every sale.
- **An 11% short bag** earns less with plenty to sell ($509 against $662) and about the same when short of bud ($248 against $249). The hope that it would pay when short isn't met.
- **The first rent is paid in every run.** The careless player's second is paid 53 times in 100, from 57.

## Failure states

| What goes wrong | What the game does |
| --- | --- |
| No reason fits | No push. They pay |
| Their offer rounds to the same price | No push |
| Your answer to a text push never comes | Silence is holding. It's settled when they're due |
| They're pushing at the door and another customer knocks | The built rule: nobody else gets a bag until this one is settled |
| The bag you offer is refused | The deal stands. Fill another while they wait |
| You close the door in the middle of a push | You held, and you lost them |
| You don't answer a push at the door | When their wait runs out, you held. The same roll as pressing the button says whether they pay |
| The run is lost, or you're caught, in the middle of a haggle | The order ends with the run, as today |
| An old save has orders without a `HaggleDice` | Those orders never push, and holding uses the old roll. New orders are normal |
| An old save has a yes without a price | The price is fixed at the knock, as it was before step 1 |
| A row is missing or a number is nonsense | The table check fails before it ships. In play, that reason is never picked |
| Two players answer the same push | The server takes the first and tells the second it's settled |

## In the demo and debug room

| Command | What it does |
| --- | --- |
| `fa.Push Lenny ShortOnCash` | Lenny's next order pushes with that reason, true or not |
| `fa.HandBag 3.1` | Puts a sealed bag of that true weight in your hand |
| `fa.Look` at a caller | Agreed price, usual and limit, the seven rolls and what each decided, and whether the reason is true |

In the browser game, `DiscountTryChance` and `TextShare` become sliders in the sandbox, through `Tools/balance/levers.csv`. The automated tests start a run from a fixed seed and send the same commands the buttons do.

## Save and load

- **On each order:** `HaggleDice`; which kind of offer is open (over their usual, a last offer, a discount, or a thin bag); the reason, by its name in the table, and whether it was true; whether a text push was made and settled; the scale's reading of the bag; whether you're charging by weight; and whether they turned down the extra.
- **On each customer:** whether they remember a thin bag, and the grade and score of the last bud they got.
- One new order state, for a text push that waits for your answer. It goes last in its list.
- `Urge` can now go a little below 0, down to -1, so that a thin bag can put off the next order. The model and the save's allowed range both stop at 0 today.
- Each value is written only when it isn't at its default, so an old save loads and is written back unchanged. That's how the bag's score was added.
- Saving in the middle of a push and loading gives the same reason, the same offer and the same result.
- **The kind of offer has to be stored.** Today the game works out a last offer from the middle price being the same as theirs. A thin bag has no middle either, so it would play the wrong line and lose the customer.
- **The session log** writes a haggle's answer as yes or no. It needs the third answer and the price you picked, or a replay goes wrong.

## How it connects

- **Exact bags ([M1](01-bud-by-bud.md)):** M1 decides how hard an exact weight is to hit. This page decides what a weight does to the money. This page doesn't need M1.
- **Making change ([M6](06-making-change.md)):** M6 owns real bills, counting and paying short. Here `RoundBills` is only a price. M6 says price by weight; this page says by the agreed size, or by weight if you choose.
- **The diary ([M7](07-regulars-keep-a-diary.md)):** M7 owns memory and trust. This page keeps one yes or no for each customer, and M7's `MadeItRight` replaces it later.
- **Nerve ([M9](09-nerve.md)):** "haggle one step further" when you're rattled can become a plus on the chance of a push.
- **Who sent you ([M5](05-who-sent-you.md)):** a stranger who never argues about price is worth noticing.
- **Charm:** its better middle price works as it does now.
- **Extra bud bought cheap, and offering a customer less by text:** both picked on cards and neither is built. The first sets the floor a fat bag competes with. The second changes the size in the deal before the price is fixed.

## Build it small

Smallest first. "Waits for" is the only order that matters, so steps that don't wait for each other can run side by side. In the simulation, `EconomyModel.cpp` and the save files are shared by many jobs, so only one of steps 1, 5, 7, 8 and 9 runs at a time, and **all the save changes are in step 5**, including the ones later steps use.

| Step | What the player gets | Files it touches | Waits for | Size |
| --- | --- | --- | --- | --- |
| 1. The deal sticks *Built* | The price is fixed at the yes. The price page says "from your next yes" | `EconomyModel.cpp`, `EconomyModelTests.cpp`, `FuzzSellTests.cpp`; browser: `Game.cpp` (the order card and the sale use the phone's price today), `phone.js`, `scenarios.mjs` | Nothing | Easy |
| 2. The bag says its weight *Built* | "3.1 g, 0.4 under" on the bag in your hand | Browser only: `hand.js`, `words.js`, `bagweight.test.mjs`, and the weight in `GameView.cpp` | Nothing | Easy |
| 3. The rules by themselves *Built* | Nothing yet: the reasons, rolls and prices as a small model with tests | New `Haggle.h`, `Haggle.cpp`, `HaggleColumns.h`, `HaggleRows.h`, `HaggleTests.cpp`, `HaggleData.h`, `DT_HaggleReasons`, `DT_HaggleRules`; columns in `DT_Customers`; `EconomyDataRows`, `Data/README.md` | Nothing | Medium |
| 4. The lines *Built* | Nothing yet: what each regular says for each reason | `DT_Barks.csv`, `Data/Story/README.md` | Nothing | Medium |
| 5. Pushes at the door, in the rules *Built* | Nothing visible, because the switch is still off everywhere: the dice on the order, the third answer, the scale's reading, and every save change on this page | `EconomyModel`, `HaggleSave`, `HagglePushTests.cpp`, `HaggleSaveTests.cpp`, a few lines in `EconomySaveSections.cpp`, the save lists and samples, `PhoneLog.cpp`, `SessionLog`, `SessionReplay.h`, `CaughtKeeps.cpp` and `EconomyDataRows` (the new order state), `DT_GameRules.csv`, `GameRulesRow.h`, `Tools/check-data.py` | 1, 3 | Hard |
| 6. Pushes at the door, on screen *Built* | A caller pushes with a reason, and there are three buttons, or two when the bag shows it's thin. **The switch is on** for `Phone` and `GrowersCut` together | `DT_GameRules.csv`; browser: `Game.cpp`, `GameView.cpp`, `parts/haggle.js`, `goals.js`, `haggle.test.mjs` | 2, 4, 5 | Medium |
| 7. You pick the price *Built* | Two prices for a bag that's off, and a caller who can turn down the extra | `EconomyModel`, `HaggleTests.cpp`, `SessionLog`, `SessionReplay.h`; browser: `Game.cpp`, `GameView.cpp`, `main.js`, `door.js` | 6 | Medium |
| 8. They remember *Built* | Thin bags cost you later, and fat ones pay you back | `EconomyModel.cpp`, `HaggleTests.cpp` | 7 | Easy |
| 9. Pushes by text *Built* | They try it on the phone, right after your yes | `EconomyModel.cpp`, `PhoneLog.cpp`; browser: `Game.cpp`, `phone.js` | 6 | Medium |
| 10. Measure it *Built* | Week one still pays its rent, with the numbers to show it | `WeekSweep.cpp`, `players.csv` (one who holds, one who cheats, one who sets a new price before every yes), `levers.csv`, `docs/balance/week-one.md`, then the tables | 8, 9 | Medium |
| 11. The same in Unreal *Built* | The door and phone screens in the editor, with the two debug commands | `EconomyComponent`, `DebugRoom.cpp`, the build guide for weeks 14 to 18 | 9 | Medium |

Steps 1 to 4 can all start at once. A step that adds a column or a save value also updates the lists the checks read (`row-structs.md`, `SaveCoverageLists.h`, `SaveRanges.txt`).

**A small job of its own, left over from step 1:** the browser's price lesson, "Look at your bud, then name a price" (`core/Lessons.cpp`), comes when the first bag of your own bud is sealed, which is now after that order's yes. It should come when the harvest is ready to sell instead.

## Done when

- Changing your price after the yes changes nothing for that customer.
- At a price nobody finds dear, a fortnight has none to three pushes, usually one or two, and more of them are true than not.
- A player who knows who gets paid when can explain why they held or gave in.
- Thin bags at the agreed price earn less than fair ones over a fortnight with plenty to sell, and more after a bad harvest.
- The same seed and the same answers give the same fortnight, in the browser and on the PC, saved and loaded or not.
- With the switch off, version one's tests pass unchanged, apart from the price fixed at the yes.
- Every kind of player in the week test that pays the rent today still pays it.

## Risks

- **It gets annoying.** Being asked every time is the thing to avoid, so there is one push for each order at most, and `DiscountTryChance` is the first number to turn down.
- **Bluffs feel unfair if you can't check them.** Every reason in the table can be checked by something the player has seen. If testers can't say how they'd know, the reason goes.
- **Setting a new price before every yes is still the best plan.** Asking each customer their limit and meeting in the middle made $522 against $478 in the small copy, with a haggle at every order. The built rules pay the same. If step 10 finds it too good, the fix to try first is that a new price starts the next morning.
- **Cheating becomes the best plan.** The numbers above say it isn't, but they come from a small copy of the rules. Step 10 plays it for real.
- **Two buttons at every handover.** They only show for a bag that's off by more than 0.1 g. If that's still too often, widen `FairBagGrams`.

**Content rules:** passes. Everyone here is an adult, all money is game money, nothing gives the player anything for using product, and short bags stay at the level of news and published research (rules 3, 4, 5 and 10).
