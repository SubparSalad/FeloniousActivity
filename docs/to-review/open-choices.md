# Answers from the cards

What the developer picked on the cards of 23 December 2026, and the ideas they typed instead. Nothing here is built yet.

## Prices, discounts and fat bags

**The developer's own idea,** in their words: "You should set a price, but every now and again customers will try to get a discount out of you due to various reasons in game. When they get to the door, in text or call or in person they'll agree to the price and later possibly switch it up. We need a Random Number Generator system if we don't have one already to deal with that sort of thing. You should be able to over charge or undercharge depending on how fat the bags are."

**The rule, as read from that:**

1. You set the price. The customer agrees by text, on a call or in person, and that is the deal.
2. Now and then a customer tries for less, when they order or at the door after agreeing. You hold your price, meet in the middle or give it to them. If you hold, they may walk.
3. The bag's real weight counts. A fat bag can be sold for more, or at the agreed price to keep a customer happy. A skinny bag at full price is overcharging, and the customer may notice.
4. Raising the price at the door without a fatter bag goes away. The third play test found it was the best way to make money.

**What the game has now.** The economy already has one seeded random stream, so the same save plays out the same way (`Economy/EconomyModel.cpp`). It decides who texts when and who walks. A customer haggles only when your price is above their usual one, and a bag is priced by its size, not by what it really weighs. So the new parts are the discount tries and the price by weight.

**Reasons a customer can give** (assumptions, each a row in a table):

| Reason | When it is true | Where it comes from |
| --- | --- | --- |
| Short on cash | Just before their payday, or their weekly budget is nearly spent. `DT_Customers` has both | [The Week](https://theweek.com/articles/453341/secret-logic-drug-deals), on interviews with St. Louis dealers |
| "I always buy from you" | They're a regular | [Vice](https://www.vice.com/sv/article/how-not-to-treat-weed-dealers-according-to-weed-dealers/), where dealers complain about it |
| Can I pay you later? | Already planned for version 3 as `AsksForCreditChance` | The same article |
| This looks small, or not as good as last time | The bag is light or the bud is weak | [Money Talks News](https://www.moneytalksnews.com/slideshows/selling-your-stuff-dont-fall-for-these-5-negotiating-tricks/), on ordinary private sales |
| Somebody else is cheaper | Never checkable before rivals exist | The same article |
| I only have big bills | A coin toss | The same article |

**My picks, easy to change:** most reasons are true and some are a bluff, so knowing a customer's payday and habits pays off. Each customer has their own chance of trying it. The roll belongs to the order, so closing and opening the game never rolls it again.

**For the job that builds it:** the chances and reasons are table rows, not code. Measure the first two weeks again afterwards, because haggling moves week one's rent. The row about the price in the third play test's list is answered by this.

**Worked out in full** in [the price at the door](../mechanics/16-the-price-at-the-door.md), with the numbers and the steps to build it. Where that page and the lines above differ, the page is newer.

## Picked on the cards

| Question | Picked | What it means |
| --- | --- | --- |
| What happens to bud your regulars don't buy in the first two weeks? | **Someone buys the extra cheap** | A new buyer takes leftovers by weight at a low price, so a big harvest always pays something. `ContactBuysPerGramUSD` is already a game rule, 0 on version one's row and 4 on the full demo's, and the economy model doesn't use it yet |
| Can friends keep playing your shared game when you're away? | **Yes, anyone you invited** | [The friends design](../multiplayer.md) stays as it is: any member can open the room again and carry on |
| What does losing your room cost after the first two weeks? | **Go back to an earlier result card** | [The plan after the fortnight](../browser/mobile-game.md#after-the-fortnight) stays as it is: a card every two weeks is a save point. The first two weeks still start over from day 1 |
| What does the game add first after your first two weeks? | **New customers** | [The order of the steps](../browser/mobile-game.md#each-step-up-and-how-the-room-answers) stays as it is: new regulars, then the journal, tastes and a second pot |
| What can you do when a customer wants more than you have? | **Offer them less by text** | New: you answer that you can do an eighth instead of a quarter, and they say yes or no. It answers the row about Lenny's quarters in [the third play test's list](play-test-3.md) |
| How do you charge for a fat or thin bag? | **I pick the price as I hand it over** | Picked at 22:59 UTC on 23 December. A bag that's off shows two prices: the one you agreed, or one for what it weighs. A thin bag at the agreed price is a cheat they may catch. [The rules](../mechanics/16-the-price-at-the-door.md#5-fat-bags-and-thin-bags) |
| May the phone game download more, for sharper pictures and music? | **No total limit, keep fast start** | Picked at 21:15 UTC on 23 December. It replaces "Yes, up to about 7 MB" from earlier that day. What loads before the title stays under 450 KB, and the title still comes within 4 seconds on a slow phone. Pictures, sound and music that load after it have no limit. [The size check](../browser/mobile-quality.md#the-old-phone-limits) follows since the same evening: it only prints what loads later, and fails for the start alone |
| What happens if you cut a plant far too early? | **Warn me once, then let me** | New: the game says it's mostly leaf and asks if you're sure. Cut anyway and you get next to nothing. It answers the row about eight snips and 0.04 g in [the third play test's list](play-test-3.md) |
| Where do players learn how each strain feels? | **Customers tell you** | New lines for the regulars after they've bought some, such as "that one put me right to sleep", from what people really report about each strain. The packet keeps to parents, smell and size. It never gives the player anything, as the [content rules](../content-rules.md) ask |
| How much cash does it take to move out and finish the game? | **No ending, keep playing** | Moving out is a sticker you earn, and the run goes on. [The phone game's plan](../browser/mobile-game.md#after-the-fortnight) says so now. My pick, easy to change: the sticker still takes $1,000 today, and [the design for growing bigger](lamps-and-gear.md) asks for $4,000. The PC demo's story keeps its endings until you say otherwise |
| How does the phone game make money? | **It's free and sells the PC game, with real ads too** | Nothing to buy, a link to wishlist the PC game, and ads. The developer added those in words after the card: "I want that to also actually implement ads. It'll be nice for analytics to see if it's actually being seen." Which ad networks take this theme, which account it needs and how to count plays are in [ads and visitor counts](../research/ads-and-visitor-counts.md). [The phone game's plan](../browser/mobile-game.md#how-it-could-earn-money) says so now |
| Where does the phone game go online, for player counts and ads? | **Own website, count, then Google ads** | Later. The developer said to hold off on ads and get the groundwork ready. Nothing is bought, signed up for or put online until they say go. The steps are in [When we're ready](../research/ads-and-visitor-counts.md#when-were-ready) |
| What does one player's arrest do to a friend still at home? (a later version) | **They carry on, shared cash pays** | Today's orders stay, your friend can still sell, and getting you out comes from the cash you share. It confirms what the rules already assumed, and settles who pays ([the co-op plan](../multiplayer.md)) |
| Should one giant cash deposit be enough to start a police case? (a later version) | **No, but it goes on file** | As now: the bank reports it, and it counts heavily once police look at you for something else |
| When can players start buying gear to grow bigger? | **Any time, if they can pay** | Picked at 23:23 UTC on 23 December. Pots, lamps and the tent are on sale from the first morning, one by one, and money is the only gate. It replaces gear that opened with the numbers on the phone. [The design](../proposals/lamps-and-gear.md) |
| Who buys the bud once your grow outgrows your regulars? | **Regulars order bigger bags** | Picked at 23:37 UTC on 23 December. As your name grows, regulars ask for halves and ounces at a lower price per gram. Val stays at 28 g a week for $4. [The rule and its numbers](../proposals/lamps-and-gear.md#regulars-order-bigger-bags) |
| What does the jar push against once the room is full? | **Moving up costs its $4,000** | Picked at 00:13 UTC on 24 December. A careful player has thousands from about day 57 and nothing left to buy, so the sum is paid out of the jar once, as the deposit on the next place, and the run goes on. Not picked: a weekly bill that grows with the room, or leaving the jar to fill. [The ladder](../demo/growing-bigger.md#after-the-room) |
| What does going back to a result card give the player? | **Go back with new luck** | Picked at 00:29 UTC on 24 December. Going back draws fresh chances for the days after that card, so nobody replays a fortnight knowing which seed is a male or who will haggle. Closing and opening the game still changes nothing. It answers finding 5 of [the exploit hunt](../research/exploit-hunt.md#5-result-cards-are-an-undo-that-knows-the-future), and [the phone game's plan](../browser/mobile-game.md#four-small-parts) says so now. The other ways were leaving it free with the same luck, and letting each card work once |
| Should the brown hairs tell you exactly when to cut? | **Hairs only hint** | Picked at 00:55 UTC on 24 December. **The number moved:** the card said the last hair browns up to 3 hours early or late, but played, 3 hours changes nothing, so it is 9. Counting hours after the last brown hair now takes at best $596 in two weeks against $604 with the loupe ([measurements](../balance/week-two.md#cutting-without-the-loupe)). It is one number, `HairsSpreadGameHours`, off in the live game |
| How should counting days from first flower stop beating the loupe? | **Ripening varies more: 15 hours** | Picked at 01:48 UTC on 24 December. Seeds of one strain finish up to 15 game hours early or late, where it was 6. Counting from first flower now takes at best $590 in two weeks against $601 with the loupe ([measurements and what else it moves](../balance/week-two.md#cutting-without-the-loupe)). The other ways were 18 hours, or leaving it |
| Is hitting the exact weight on the scale a skill? | **Yes, but after the growing steps** | [Bud by bud](../mechanics/01-bud-by-bud.md) is built once drying, curing and the rest are done, and before the demo goes out. It is idea D1 in [similar games](../research/similar-games.md), and it replaces holding Add |

## The two strains the demo starts with

**The developer's pick,** in their words: "Start with OG strains: Northern Lights, Maui Wowie".

| Plant | Strain | Facts looked up |
| --- | --- | --- |
| The quick first one (`ShortNotice`) | **Northern Lights,** the autoflowering version | [Thai and Afghani crossed with ruderalis](https://homegrowncannabis.com/northern-lights-autoflower-marijuana-seeds), 8 to 10 weeks from seed. [Sensi Seeds](https://sensiseeds.com/en/feminized-seeds/sensi-seeds/northern-lights-autoflowering?page=4) says 11 to 13 weeks and 80 to 130 cm. Earthy, pine, woody, and easy for a beginner |
| The big one with the timer (`RentParty`) | **Maui Wowie** | [Hawaiian crossed with an unknown strain](https://www.leafly.com/strains/maui-wowie), pineapple and citrus, about 19% THC. [About 9 weeks of flowering, tall and easy](https://ilovegrowingmarijuana.com/strains/maui-wowie). [No single breeder is credited](https://beardbrospharms.com/articles/strain-spotlight-maui-wowie-and-the-preservation-of-hawaiian-sativa-heritage): growers on Maui refined it in the 1960s and 70s |

**My pick, easy to change:** which strain is which plant, and that Northern Lights is the autoflowering version. The ordinary one needs long dark nights before it flowers, so a new player would need the timer on day 1. The other way is to teach the timer from the first plant.

## Lighting more than one plant

**The developer's own idea,** in their words: "As for lighting the second pot, follow real world rules: You can put as many plants under a light but the lights foot print is mainly efficient in the middle and get less on the outsides of the foot print. The name of the game is buy the equipment and grow a bigger opperation".

**The rule, as read from that:**

- No rule says one lamp for each plant. Put as many under a lamp as you like.
- A plant in the middle of the lamp's patch of light gets the most. One at the edge gets less, so it gives less.
- To grow more you buy more: a stronger lamp, a second lamp, more pots, more space.

**What real growers see:**

| In real life | In the game |
| --- | --- |
| In one shop's [example of a light map](https://www.ledgrowlightsdepot.com/blogs/blog/canopy-ppfd-uniformity) the middle reads 960 and the edges about 600, so the edge gets roughly 60% of the middle. A bad room reads 1,300 and 350 | Where a pot stands sets its share of the light |
| Plants in the dim part stretch, make looser buds and finish later (same page) | The plant at the edge looks different, so you can see why it gave less |
| Hanging the lamp higher spreads the light wider and makes it weaker (same page) | The lamp's height, which you already set, now also decides how many plants it suits |
| [Two lamps side by side](https://www.ledgrowlightsdepot.com/blogs/blog/overlap-grow-light-footprints) fill in each other's dim edges | A second lamp helps every plant between them |

**My picks, easy to change:**

- The edge starts at 60% of the middle's light. It becomes a number in the equipment table, one for each lamp. (The design found a better way to say it: half the light as far to the side as the lamp hangs high.)
- Plants under one lamp share its timer. An autoflower [still flowers on 12 hours of light but gives less](https://ilovegrowingmarijuana.com/growing/best-light-schedule-for-autoflowers), so growing both kinds well is a reason to buy the tent, which has its own timer. (Two lamps in the closet share one: a lamp left on breaks the night for the plant beside it.)
- The tent, the pot and the lamp are sold one by one, so each is its own step up.

**The design is written:** [lamps, pots and buying gear](../proposals/lamps-and-gear.md), with twelve small steps to build it and [its own list of picks](lamps-and-gear.md). Being built; nothing you can play has it yet. Today's game has one pot, and works out light from the lamp's height alone. The note on the 200-watt lamp's row in `DT_Equipment.csv`, "Lights both plants in the tent. LightOutput is per plant", has to change with it.

## Naming your product

**The developer's own idea,** in their words: "You get to name your product when you start breeding different strains." In the same message they list the seed types they want: regular, feminized, autoflower, and F1 diploid and triploid. The strain job researches those.

**The rule, as read from that:** a strain that already exists sells under its own name. A cross you bred yourself gets the name you type.

**What it changed, done in the browser game and the simulation's rules:**

- Your harvest's bags seal at once, with the strain's name on the label. The naming box is still there, waiting for the first cross.
- Regulars ask for the strain by name from your first harvest on. Until then they ask for the jar, as before.
- The sticker book's page of names fills when you breed. The achievement for the name Kevin moved from version one to demo version 4, so version one has eleven.
- A name typed in an older saved game stays on its bags.
- In the story, Plumber says the strain already has a name, and that you can pick one when you breed your own.

**Still to do:** [week 13 of the Unreal guide](../guides/build-weeks/weeks-10-13.md#week-13-name-your-product) says what to skip for now.


**Breeding in the demo: yes, a simple version after week two.** Picked on a card the same day. A male plant can pollinate another, you plant the seeds, and the cross you grow gets your name. It joins [step B7, bag seed and the male](../browser/mobile-game.md#the-slices), after the second pot. It reverses one assumption in [the grow plan](../proposals/perfect-weed-simulator.md): that seeds from a seeded harvest can't be planted.

## Cutting in the evening

**Claude's pick, 24 December 2026, easy to change:** the ripe pot says "Dry by morning" from 19:00, not 17:00. A ripe harvest cut from then on snaps on the line at 7:00; one cut at 17:00 had crumbled. A plant cut before it is ripe has thinner branches and can still be over-dry after a night.

The other ways, if you'd rather forgive an early cut:

- **A slower line** (`IdealDryDays` in `DT_PlantRules`): covers 17:00, but a ripe harvest cut at 19:00 would no longer be ready at 7:00.
- **A wider snap** (`SnapDays`, now about two game hours): covers 17:00 and keeps the morning, but the test for how long a stem snaps changes with it, and taking it down takes less care. Smell is still lost for each hour past dry.
