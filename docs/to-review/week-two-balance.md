# To review: week two's balance

The numbers behind every line are in [week two's balance](../balance/week-two.md). Nothing here is switched on, and no table changed.

## Your pick

| Choice | Your pick | When | What it means | The other ways |
| --- | --- | --- | --- | --- |
| How often a careless player still makes the second rent once every waiting rule is on | **Rarely, let the rules bite** | Card, 23 December 2026, 23:39 UTC | No price changes. A careless player pays the second rent in 1 of 100 two-week runs (65 today), or 38 of 100 if they plant Maui Wowie (1 of 100 if they also cut the first plant the night of day 4; the card said 30 to 38, measured before the dusk seed fix), and is evicted on day 14 | "Most weeks, like today": so-so bud (Mids) pays 0.85 of the usual price, not 0.70, which gives 65 of 100. "Nearly always": 0.90, which gives 82. Each is one number in `DT_GradePrices` |

## Choices made without you

| Choice | My pick | Why | The other way |
| --- | --- | --- | --- |
| The values the waiting rules switch on with | Leave all ten as they wait | Careful and casual players pay both rents in 100 of 100, and the loupe is worth $150 over cutting by the hairs | Softer ripeness values. They save the careless player in 9 of 100 at best and make the loupe matter less |
| The first Maui Wowie sale "by day 10" | Read it as: day 10 for a player who cuts the first plant on the night of day 4 as the lesson teaches (100 of 100), day 11 for everybody else (100 of 100) | The pot is the limit, and no table value frees it sooner. Both rents are paid either way | Make Maui Wowie half a day quicker. It's meant to be the slow, big one |
| Drying's cost to a casual player, a fifth of their money | Leave it | It's one habit to learn, cut in the evening, and they still clear the second rent by $190 | Quicker drying. One night is already the least that reads as drying |
| When the second packet comes, and what's in it | Leave it: noon on day 3, two seeds | It's there before the pot first comes free in every run | Another day or count |
| Maui Wowie earning less than quick seeds in the first two weeks ($539 against $613 for a careful player) | Leave it, and say so | The regulars only buy about 45 g in two weeks. The Saturday buyer, "Offer less" and a stronger lamp are what make it pay, and they're designed | Bigger budgets for the regulars now. That would also lift every other player |
| How hard a capful too many hits, once plant food is on | **Keep it deadly** (d's card, 24 December 2026, 00:55 UTC). Nothing changed: the capful waits at 0.4 and burn is total at 1.25 | Played over two weeks, two capfuls on a seedling kill it, and a player who does it every time is evicted at the first rent. The bottle's screen has to warn of it. [The numbers](../balance/week-two.md#one-capful-too-many) | Claude's pick was a gentler burn (`FeedBurnMax` 3): every mistake costs money, none costs the run. A smaller capful, 0.25, was the exploit hunt's: extra capfuls then cost nothing, and a casual player who doses seedlings still loses the run in 44 of 100 |
| Whether the hairs alone can tell when to cut | **Hairs only hint** (d's card, 24 December 2026, 00:55 UTC): the last hair browns up to 3 hours early or late, seed by seed. Not built yet: a job of its own in the plant rules | A player who counts 12 hours from the last brown hair makes $622 where the loupe makes $613, so today the loupe isn't needed. It follows the books: the resin heads show the peak, not the hairs. [The numbers](../balance/week-two.md#cutting-without-the-loupe) | Leave the hairs an exact clock, as a trick for players who learn it |
| A seed planted at dusk was counted as starved of light | Fixed in its own small pull request, 24 December 2026: a new plant is allowed one night on its first day, and no more | It punished the lesson's own advice, plant Maui Wowie that night. The fix leaves every plant whose lamp never goes off exactly as it was | Not judging any plant on its first day (tried first: it also forgave a lamp hung far too high and moved today's game). Leaving out only the dark before the first light (tried second: a seed planted an hour before lights-out was still starved) |
| How the simulated players set a price by the bud | Before the knock, since the price is fixed at the knock. *Note, 24 December 2026: it's now fixed at the yes, and they set it just before the yes* | They set it at the door and lost sales no real player would. It moved today's numbers: careful $619 to $641, casual $553 to $574 | Leave them pricing at the door |
