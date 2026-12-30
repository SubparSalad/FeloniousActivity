# Broken nights

> **Strain names changed on 23 December 2026.** This page uses the old ones. Short Notice is now Northern Lights Auto, Quiet Neighbor is Afghan Kush and Rent Party is Maui Wowie ([why](../research/cannabis-books.md#strains-and-breeding)).

**Status: design version 3, 23 December 2026, built and tested in the simulation, with the numbers of the grower's cut in the tables. It fits the rule to [the grower's cut](perfect-weed-simulator.md#two-packets-a-dial-and-a-switch-slices-6-and-7), where a plant flowers for about three game days. It adds five things: light from the room, a first sign that costs nothing, buds that fill slower while the trouble lasts, long days in flower that add nothing, and every night judged the hour the lamp comes on. The closet door, the room's switch and the dial are rules too, saved with the day (`DaySim::FCloset`). So are the seeds: `AdvancePlantHour` grows a plant with genes for an hour and seeds it from its own open flowers, on the cut's own genetics row. Still to come: the screens. The browser game's closet door opens once and stays open, it has no room switch and no timer dial, and nothing in Unreal draws the male flowers or knows the closet door yet.** Every number is a first guess until somebody plays it. It only touches strains that flower by light, so an autoflower grows as it always did. Since 30 December 2026 the PC room's row (`VersionOne`) has it on too, because the room grows a second strain that flowers by light. How the code works is in [the plugin's README](../../Plugins/FeloniousSim/README.md#how-the-plant-works-in-short).

## The idea

Once a plant is flowering, its dark hours are not to be touched. A lamp left on, a timer set to long days, or a light switched on in the dark hours breaks the night. Break it a few times and the plant grows a few male flowers among its buds. Leave those for a day and they open, and the plant seeds itself: lighter, weaker buds full of seed.

- **What the player does:** turns the timer to 12 on and 12 off, chooses which 12 hours are dark, and then leaves the dark alone until harvest. On the cut that means shutting the closet for the plant's night, doing the pot's chores before lights-out, and switching the room's light off before opening the closet after dark.
- **What the player feels:** the closet has a rule now. Checking on the plant at the wrong hour is a risk, and the mistake shows on the plant the next morning, in time to stop.
- **What the player risks:** nothing the first time. After that a part of the harvest's weight, a lit day in which to find and pick the male flowers, and weaker buds with seeds in them if those are left. What they gain by accident: seeds that are nearly all female (not plantable on the cut).

## The rule

1. **Who it applies to.** A plant that flowers by light (`Photoperiod`), from the hour it starts flowering until it is ripe. Autoflowers ignore it, as the books say they should. Males ignore it too: they have pollen sacs anyway.
2. **A broken night.** A whole night is `24 - FlowerTriggerLightHours` unbroken dark hours (12 today). Within 24 in-game hours of the end of each whole night the plant must finish the next one. If it doesn't, that was a broken night, and so is every further 24 hours without one. So a lamp on for one hour anywhere in the dark, a night cut short at either end, and a timer left on 18 hours all count, each once per night. A steady 12 on, 12 off never counts, whatever hour it starts, and neither does a longer night or a shorter day.
3. **Night trouble.** Each broken night adds to a meter from 0 to 1 called night trouble, and each good night takes a little off. A stable strain needs `BrokenNightsToMaleFlowers` broken nights to fill it. An unstable one needs fewer, down to `UnstableStrainNightShare` of that at Stability 0.
4. **Male flowers.** When the meter is full the plant grows male flowers. They show on the plant and they take `MaleFlowersOpenGameDays` in-game days to open.
5. **Picking them off.** Before they open the player can pick them off. That saves the buds, but the meter stays full, so the next broken night brings them back. Only good nights bring the meter down.
6. **Seeded.** When they open, the plant is seeded with its own pollen. This is the seeded-buds rule the game already has for pollen from a male: from that hour on `SeededYieldLoss` of the bud growth goes into seeds, strength drops by up to `SeededPotencyLoss` (less the later it happens), and the buds hold `SeedsPerSeededGram` seeds per gram grown since. An open male flower sheds pollen like a male does, so it can seed other flowering females too.
7. **The seeds.** The pollen came from a female, so her seeds are female as often as feminized seed is (`FeminizedFemaleChancePercent`). They are her own genes crossed with themselves, which costs vigor as inbreeding already does.

### New in version 3

8. **Light from the room.** The lamp is no longer the only light. A game hour also counts as lit when the closet door stood open onto a lit room at any moment of that hour. The room is lit while its switch is on, or while the window is light (`SunriseHour` to `SunsetHour`, 6 a.m. to 8 p.m. today). There is no stopwatch and no brightness: an hour had light or it didn't, so a slow hand and a quick one are judged the same. The hour goes into the plant's 24-hour light record at a level far too low to grow on (`RoomLightLevel`, 0.001), so nothing new is saved and the plant can't tell room light from a lamp. It breaks a flowering plant's night, and it also keeps a leafy plant from starting to flower. A shut door keeps everything out, and an open door onto a dark room breaks nothing.
9. **The first sign.** While night trouble is above zero and not yet full, the plant is *unsettled*: new leaf pushes out among the buds, where the day before there were only hairs (`bNightLeaves` in the plant's look). It costs nothing. It shows the hour the night is judged, which rule 12 makes the hour the lamp comes on, and it stays until good nights have brought the meter back to zero.
10. **Slower buds while the trouble is full.** While night trouble is full, buds fill at `FullNightTroubleBudGrowth` of their usual speed, whether or not the male flowers have been picked. Only whole nights bring the meter down (rule 5), so picking saves the harvest from seeds and not from the lost growth.
11. **Long days in flower add nothing.** For a plant that flowers by light and is flowering, only the `FlowerLightHours` brightest hours of the last 24 count toward its daily light. Measured before this rule, turning the dial back to long days once flowering had started was the best play in the game: nearly twice the harvest with the lamp on all day, and a better score. By the books such a plant goes back to leafy growth and stops making bud. The game has no way back from flowering, so the extra hours grow nothing, and each such night still counts as broken. Autoflowers and leafy plants are untouched.
12. **Every night is judged the hour the lamp comes on.** Version 2 counts the first night's 24 hours from the hour the plant started flowering. So, depending on the hour a seed went in, a broken night could be judged up to 23 hours after it ended, and a second night could be broken before the first sign could be seen. Version 3 checks each night as the lamp comes back on. In the code's terms it counts from the end of the last whole night on the plant's light record, or, for a plant that starts flowering in the dark, up to the hour that night would be whole. On 12 and 12 every night is then judged as it ends, and on any other steady timer every night but the one it starts flowering in ([a known edge](#data-debug-saves-and-links)).

So the one meter has three states the player can see: **settled** (nothing), **unsettled** (new leaf among the buds, free), and **full** (male flowers, and lighter buds until a whole night passes).

## Numbers

| Number | Table | VersionOne | Demo | Standard | GrowersCut | Why |
| --- | --- | --- | --- | --- | --- | --- |
| `BrokenNightsToMaleFlowers` | `DT_PlantRules` | 2 | 1 | 3 | 2 | Horticulture says two or three broken nights in a row change the plant. Demo plants flower in about 3 in-game nights, so each night is a third of flowering: with 2, the flowers opened the hour the plant was ripe and nothing was lost. The cut takes 2 all the same, so that the first can warn, and rule 10 is what makes the second cost. |
| `UnstableStrainNightShare` | `DT_PlantRules` | 1 | 0.25 | 0.25 | 1 | Assumption. Gives Quiet Neighbor and Rent Party 3 nights and Bagseed 2 on the Standard row. On the Demo row every strain needs 1. On the cut every strain needs 2: one that needed 1 would lose its warning. |
| `GoodNightFade` | `DT_PlantRules` | 0.5 | 0.5 | 0.5 | 0.5 | Assumption: two good nights forgive one broken one. On the cut, two broken nights with a good one between never fill the meter. |
| `MaleFlowersOpenGameDays` | `DT_PlantRules` | 0.5 | 1 | 1 | 0.5 | The same in-game day the player gets to spot a male. On the cut they show as the lamp comes on and open as it goes off: one lit day to find them. Measured with 0.75 and 1, the plant is sometimes cut before the flowers open, so leaving them costs nothing more than picking them. |
| `FullNightTroubleBudGrowth` | `DT_PlantRules`, new | 0.6 | 1 | 1 | 0.6 | Rule 10. Measured from 0.5 to 0.75: 0.6 is the only value at which two broken nights in a row, with the flowers picked, cost between 8% and 20% of the dry weight whether the plant is cut the hour it is ripe or at the end of its ripe window. |
| `RoomLightLevel` | `DT_PlantRules`, new | 0 (off) | 0 | 0 | 0.001 | Rule 8. What an hour of room light is recorded as. Measured with this much light in every dark hour of a grow, Rent Party grew no heavier and a Short Notice at most 0.03 g. 0 means the room's light never reaches the record. |
| `OpenMaleFlowersBudGrowth` | `DT_PlantRules`, new | 0.65 | 1 | 1 | 1 | How fast buds fill once male flowers have opened, on a row whose plants have no genes: the same 0.35 that seeds take on the other rows (`SeededYieldLoss`). Measured in the PC room on a Maui Wowie with two broken nights: 75.3 g with the flowers picked, 65.6 g with them left, 87.3 g unbroken. |

`0` in `BrokenNightsToMaleFlowers` switches the rule off, and `1` makes a single broken night enough for every strain. The seeded-bud numbers stay in `DT_GeneticsRules` and are not changed. The cut's row there, `GrowersCut`, has the Demo row's three (0.35 of bud growth lost, up to 0.3 of strength, 2 seeds a gram), the noise at 0, and `bTrueToType` on, a new switch: every seed from a packet is female, and grows and smells as its packet says. (Its spreads were 0 too, until [loose and regular seed](your-own-cross.md) came. They change nothing about a packet.) So the cut's plants stay as alike as version one's, and seeds are the only thing genes add there. (The rules would also allow a cutting from a leafy Rent Party. No screen offers one, and the page half shouldn't.) Rules 11 and 12 are not numbers: they change how the plant model reads its light record, on every row.

### What it costs

Computed by the test "broken nights cost weight and strength" in `StrainGeneticsTests.cpp`: one seed of each strain grown twice with the same care, once with every night whole and once with the lamp switched on for an hour in the dark on the first nights of flowering, which is the worst time for it.

| Row | Strain | Broken nights | Seeded this far into flowering | Dry weight | Strength | Seeds |
| --- | --- | --- | --- | --- | --- | --- |
| Standard | Quiet Neighbor | 3 | 21% | 46.8 g, was 66.3 g | 14.0%, was 18.3% | 74 |
| Standard | Rent Party | 3 | 18% | 71.3 g, was 102.3 g | 15.5%, was 20.6% | 117 |
| Standard | Bagseed | 2 | 14% | 18.9 g, was 27.5 g | 10.2%, was 13.7% | 32 |
| Demo | Quiet Neighbor | 1 | 48% | 58.3 g, was 71.8 g | 15.4%, was 18.3% | 61 |
| Demo | Rent Party | 1 | 42% | 87.5 g, was 110.8 g | 16.9%, was 20.5% | 102 |
| Demo | Bagseed | 1 | 47% | 23.8 g, was 29.3 g | 11.5%, was 13.7% | 25 |

One broken night fewer costs nothing at all, and so does picking the flowers off and fixing the timer: both crops weigh and test exactly as the unbroken one does. Later in flowering the same mistake costs less, because less of the plant's growth is still ahead of it.

They cost a little more than they did under version 2, for two reasons. The first night is judged as it ends, so the flowers show and open sooner. And the hour of lamp light that breaks a night no longer grows any bud (rule 11). The cut's own costs are in the next part.

## On the grower's cut: three nights

On the cut a game day is 15 real minutes and plants grow at version one's speed. The cut's light-flowering packet is Rent Party ([why, and with which numbers](perfect-weed-simulator.md#two-packets-a-dial-and-a-switch-slices-6-and-7)). Put on 12 and 12 the day it is planted, it starts flowering 33 game hours later and is ripe 76 hours after that, so three of its nights are judged before it is ripe (four for some planting hours). Version 2's Demo row answers a flowering that short by making one broken night enough, which leaves no room for a warning: the "night broken" signal and the male flowers arrive in the same hour. The cut's row takes two, and rules 8 to 12 are what make that fair.

What broken nights cost, with the flowers picked and with them left to open, is what the built rules give, checked by `BrokenNightsTests.cpp` on the real tables: the cut's own feeding and its seeds that ripen early or late, 288 grows for each set of broken nights, over every waking hour to plant in, three lamp timings, two ways to use the dial and an early, a middle and a late seed. The hunger and the ripening hours are the tuned ones (`WithFeedingAndLoupe` in the tests), which the live row keeps off until the page has the feed bottle and the loupe. On the live row as it is, the first two nights cost 12.7% to 15.9% picked and 16.3% to 29.0% left to open. The rest of this part was computed on a scratch copy before those rules were built (68,040 grows). Its tables and code are in the project's files (`grow-cycle/slices-6-7-nights-round-2.md`), not in this repository.

### What breaks a night on the cut

| What the player did | Counts? |
| --- | --- |
| Opened the closet in the plant's dark hours with the room's switch on, or with daylight in the window (6 a.m. to 8 p.m.) | Yes, that hour |
| Opened it with the switch off and the window dark | No |
| Left the closet open overnight | Yes, from the first lit hour: the evening if the room's light is on, sunrise if it isn't |
| Turned the dial in flower so that a day runs long or a night short | Yes, once for each night it shortens. Moving a 12-and-12 by one to three hours costs one broken night or none, by the hour it is done |
| Turned the dial back to long days once it flowers | Every night, and the extra light grows nothing (rule 11) |
| Lit the closet in the dark the plant ripens in, to read the resin and cut | Not judged. A plant's nights stop counting when it is ripe |
| Used the phone in the dark | No. The phone's screen is not a light (assumption) |
| Any of it on a Short Notice | No |
| Any of it on a Rent Party that isn't flowering yet | No meter and no male flowers. But a plant that never gets a whole night never starts flowering (below) |

### What the dark allows

With the room dark and the closet open the player can lift the pot and pour by feel. They can't read the leaves, hold the loupe to a bud or find male flowers: those need light, so they belong to the lamp's hours. A plant that droops at night can be watered safely by anyone who thinks to flick the switch first. Working in a dark room is the game's own way. The books' way is a green bulb to work by (Horticulture), which is left for later.

### Which twelve hours

The room's clock is fixed: up at 7 a.m., sunrise at 6, sunset at 8 p.m., bed at 10. A 12-hour night can't fit inside the 10 hours the window is dark, so every setting has a waking hour in which the closet has to stay shut:

| Lamp on | The plant's night | Shut, whatever the switch says | Open only with the room dark |
| --- | --- | --- | --- |
| 6 a.m. to 6 p.m. | 6 p.m. to 6 a.m. | 6 to 8 p.m. | 8 to 10 p.m. |
| 7 a.m. to 7 p.m. | 7 p.m. to 7 a.m. | 7 to 8 p.m. | 8 to 10 p.m. |
| 8 a.m. to 8 p.m. | 8 p.m. to 8 a.m. | 7 to 8 a.m. | 8 to 10 p.m. |
| 10 a.m. to 10 p.m. | 10 p.m. to 10 a.m. | 7 to 10 a.m. | no such hour |

None is free, and that is the choice: the player lays the plant's night over their own and lives with the hour it costs. The first time the dial is turned off always-on, its dark half starts at 7 p.m. (assumption), the setting that leaves the mornings free.

### The three nights, worked

A Rent Party seed planted at 7 a.m. on day 1, on 12 and 12 from planting, lamp on from 8 a.m. to 8 p.m. It starts flowering at 4 p.m. on day 2 and a middle seed peaks at 9 p.m. on day 5. Night 1 ends on the morning of day 3, night 2 on the morning of day 4 and night 3 on the morning of day 5, and each is judged at 8 a.m., as the lamp comes on. A broken night here is one hour of room light in the middle of the night. Unbroken, the harvest weighs 34.5 g on the scale once it is dry, cut at its peak, 15.9% strong, with a score of 67.3 before any cure.

| Nights broken | What shows, and when | Flowers picked that day | Flowers left |
| --- | --- | --- | --- |
| Any one, or the first and the third | New leaf among the buds at 8 a.m. after the first of them | 34.5 g: nothing lost | There are none |
| The first two | Day 3, 8 a.m.: leaf. Day 4, 8 a.m.: male flowers, 37 hours before its peak. They open at 8 p.m. | 29.7 g: 4.8 g lighter, as strong, the same score | 26.2 g: 8.3 g lighter, 14.4% strong, 15 seeds, score 65.4 |
| The last two | Day 4, 8 a.m.: leaf. Day 5, 8 a.m.: male flowers, 13 hours before its peak. They open as it ripens | 31.8 g: 2.7 g lighter | 31.7 g, and one seed to find: they opened an hour before its peak |
| All three | As the first two, and the flowers are back at 8 a.m. on day 5 | 27.0 g: 7.5 g lighter | 24.5 g: 10 g lighter, 14.4% strong, 14 seeds, score 65.4 |

Over every way of planting and setting the dial:

- **One broken night costs nothing,** in every case. So do two with a good night between.
- **The first two in a row, flowers picked, cost 10.9% to 16.3% of the dry weight,** 13% on average. Picked an hour after the lamp comes on or ten hours after, the cost is the same: it is the slow growth, about a day of it. A picked harvest is as strong as an unbroken one and scores the same, so its whole cost is on the scale. All of the first three broken cost up to 27%.
- **Left to open, the first two cost 12.7% to 29.4%,** 21% on average, and all three up to 38%. The buds are also weaker (13.8% to 15.3% strong, against 15.9%), score 0.8 to 2.6 points less and hold 3 to 21 seeds, about one in every second gram. Flowers that only show on the last day open too late to seed much: 0 to 6 seeds, and none at all in 205 of 288 grows.
- **A second break late in flowering is cheap:** the second and third night cost anything from 0.3% to 13%, by how many hours the plant has left when the meter fills.
- **Time to act.** From the flowers showing to their opening the player has 11 lit, waking game hours in the worst case, which is about 7 real minutes.
- **The sign stays.** One broken night fades over two good ones. On the cut that happens before harvest when the first night was the broken one, and rarely otherwise (47 of 384 grows for the second night, never for a later one). Otherwise the leaf is still there when the plant is cut.

### A plant that never flowers

A plant that flowers by light needs one whole night to start, and room light counts there too (rule 8). Measured: with room light in every dark hour, or with only one lit look in the middle of every night, Rent Party never starts flowering. It was 115 to 118 cm tall by day 5, with long gaps between its leaves, and after 60 days it was still leafy and healthy. No meter runs before flowering, so this has a sign of its own: a plant old enough to flower that hasn't had its whole night shows two white hairs where a leaf meets the stem, and goes on showing them (`bWaitingForNight` in the look). The same sign tells a player who kept the lamp on all day that it is time to turn the dial. Each night spoiled before flowering costs a day and nothing else.

### Once it is ripe

Nights are judged only while a plant is flowering. Once it is ripe, a full meter stays full, so the buds go on filling slower through the whole ripe window, and waiting for weight is a worse deal for a plant with night trouble. Male flowers still shut when it ripens go on swelling and open, but they seed nothing. No new night counts. This is what was measured, and the cut keeps it.

## What the player sees, in time to act

| When | Sign | What they can do |
| --- | --- | --- |
| A leafy plant that flowers by light is old enough and hasn't had a whole night (new in version 3) | Two white hairs where a leaf meets the stem (`bWaitingForNight` in the plant's look) | Turn the dial to 12 and 12, and keep its nights dark |
| 24 in-game hours after its last whole night ended. With rule 12 that is the hour the lamp comes on after the broken night, on 12 and 12 (rule 12 has the one exception on other timers) | A signal from the plant (`NightBroken`), for a line on the phone or the notebook. New in version 3: while the meter is short of full, new leaf among the buds (`bNightLeaves`). The meter is read from the plant (`NightTrouble`); in the debug room `fa.Nights` shows it | Find what let the light in. Good nights bring the meter down |
| The meter fills | Male flowers on the plant (`bMaleFlowers` in the plant's look, and `MaleFlowersOpen` from 0 to 1 as they swell) and a signal (`GrewMaleFlowers`). New in version 3: the buds fill slower from here until a whole night passes | Pick them off before they open: within an in-game day on the Demo and Standard rows, within the lit day on the cut. Or pull the plant |
| They open | A signal (`MaleFlowersOpened`). The buds fill out more slowly still from here, and hold seeds | Nothing for this plant. Move other flowering females away (the cut has one pot) |

Nothing is a dice roll: the same nights always give the same result, so the player can find the cause.

## What the books say, and where this differs

The facts are in [the cannabis books page](../research/cannabis-books.md), idea 9.

- **Agrees:** flowering needs unbroken dark (Botany, Grow Bible, Horticulture). Light in the dark hours or an uneven schedule can make a female grow a few male flowers, and one of those can seed most of a crop (Horticulture). Growers check daily and pick them off, or pull the plant (Rosenthal). Unstable, hybrid and tropical strains do it most (Rosenthal, Horticulture). Seed fathered by a female's own stress flowers comes out nearly all female (Botany).
- **Differs from "any more light than 12 hours typically causes it":** Horticulture says a few minutes of light once or twice does nothing, and that it takes repeated broken nights. That is why this rule needs a few nights and forgives a slip. It is one number, `BrokenNightsToMaleFlowers`: at 1, a single broken night does it on every strain.
- **Left out, going back to leafy growth:** by the books, two or three broken nights in a row first send a flowering plant back to leafy growth for four to six weeks. The game has no way back from flowering (idea 11 on the books page), so here the plant keeps flowering.
- **Left out, other causes:** the books also blame feed burn, hunger, wrong acidity, heat swings, switching to flowering too young, damage and old age, and say it runs in families. This change wires only nights. The meter is one number, so heavy stress can feed the same meter later without a second rule. A family tendency belongs with breeding, in Update 1.
- **Game choice:** a night is an in-game night. Plants grow many times faster than real ones, so one in-game night stands for several of the plant's own. That is why the fast Demo row needs only one.

- **Agrees, new in version 3:** one brief break is forgiven and two or three in a row bite (Horticulture p. 361). Repeated breaks give small, leafy, airy buds (Rosenthal p. 39-40, who carries it over from flower trials). A room lamp or a light leak is enough (Grow Bible p. 211, Botany p. 111, Horticulture p. 858). A flowering plant put back on long days goes back to leaf (Rosenthal p. 45, Grow Bible p. 38, Horticulture p. 238-240). A plant old enough to flower shows two white hairs where a leaf meets the stem (Rosenthal p. 38, Horticulture p. 72-74). Male flowers are small balls on stalks, like tiny bunches of grapes (Rosenthal p. 38, Grow Bible p. 86, Horticulture p. 828). Seeded buds stop swelling and put their energy into seed (Botany p. 16, Horticulture p. 194), and pollinated hairs dry from the tip (Rosenthal p. 39), which is the sign that picking came too late.
- **Game choices in version 3, which the books don't give:**
  - *Leaf after one broken night.* The books give no visible sign after a single break, and Horticulture says once or twice does nothing. On the cut one game night stands for about twenty of the plant's own, so the game shows the books' sign for repeated breaks, leafy buds, after the first night, and takes weight only after the second. The player needs a sign in time to act, and this is the nearest true one.
  - *Half a game day from showing to open.* The books give no time for a female's stress flowers. For male plants it runs from a day to weeks.
  - *Picking every flower saves the crop.* By the books it lowers the risk, and removing the plant is safest. The game is kinder.
  - *Daylight through an open closet counts.* The books name lamps, leaks and a street lamp. Daylight is brighter than all of them.
  - *Long days in flower add nothing (rule 11).* The books don't say what 13 or 14 lit hours do to a flowering plant. They say long days send it back to leaf.
  - *A dark room is safe to work in, and the phone's screen isn't a light.* The books' way to work at night is a green bulb (Horticulture p. 360-361), and they call dim green light low risk, not none.
- **Words to keep honest:** light "can" bring male flowers, because strains differ: by Rosenthal strict equatorial strains go back to leaf while early indicas and hybrids throw male flowers (p. 40). Don't print that a plant on long days "never" flowers: "stays leafy while its days are long" is true of Rent Party in the game, and by the books a few strains only stall (Botany p. 11). Don't print that late pollen makes few seeds: the books say that of early pollen, and that only fresh white hairs take it.

## Data, debug, saves and links

- **Inputs:** the light the plant got in each of the last 24 in-game hours (already kept), the strain's flowering type and Stability, the numbers above.
- **Outputs:** on each plant, `NightTrouble`, `bMaleFlowers`, `MaleFlowersOpen` and the hour count `NightHours`; three signals; the male flowers and how swollen they are in the look.
- **Failure states:** the rule is off when `BrokenNightsToMaleFlowers` is 0, or the plant is an autoflower, a male or not flowering. Male flowers that showed before the plant was ripe go on swelling after it is. Numbers out of range in a save are put back in range the next hour. A plant with no light on record, as a save without its light history loads, waits for its first light like a plant that has just started flowering. A whole night is 23 hours at most, the longest a 24-hour record can tell, and a row that lets plants flower under 24 lit hours has no night to break. A plant with genetics off can grow male flowers but can't be seeded, because seeded buds live in its genes.
- **Known edges:**
  - *The night a plant starts flowering in.* A plant usually starts flowering partway through its first long night, and that night is judged like every other (rule 12): it has to be whole at the hour it would be. A lamp check in it, or a lamp that comes on early, is a broken night. That includes the few changes of timer that make the first dark stretch short, 21 of the 576 a player can make from 18 and 6 to 12 and 12. It is one broken night, so it shows the sign and costs nothing. On a dial with fewer than 12 lit hours that first night is judged 12 hours after dark, before the lamp comes on, so a look early in a 16-hour night counts even when 12 whole hours follow it. Later nights on such a dial are judged right.
  - *One long day counts.* A timer moved so that the lamp stays on longer than `FlowerTriggerLightHours` once is a broken night, even though the night after it is whole. The books name an uneven light schedule as a cause (Horticulture), so this stays.
  - *The signal for open flowers.* A plant loaded with its male flowers already open gives no `MaleFlowersOpened` signal. Whatever seeds plants should ask `SelfSeed` every in-game hour, not wait for the signal. `AdvancePlantHour` does.
- **Debug room:** `fa.Flower` grows the plant to the hour it starts flowering, `fa.Nights 3` breaks three nights through the same rule and says where the meter stands and how long until the flowers open, `fa.PickFlowers` picks them off, `fa.RoomLight` lets the room's light in for the hour that is passing, and `fa.Look` shows the hairs, the leaf and the flowers. [The debug room guide](../guides/debug-room.md) has the steps. On the plant component the same things are **Debug Break Nights**, **Debug Describe Nights** and the player's action, **Pick Male Flowers**.
- **Save and load:** the meter, the hours since the last whole night and the male flowers are saved with the plant, and only for a plant that has any, so nothing else changes in any other save, except that a plant's list of troubles is two entries longer. An older save loads with no night trouble. A test saves and loads a plant every hour through four broken nights and checks it against one that was never saved. The hour count is refused outside -1 to 23 (-1 is a plant with nothing to count from yet). The closet door, the switch, the look of the hour that is running and the dial are saved with the day, and only once one of them has moved, so older saves stay as they were too.
- **Links:** the seeded-buds and feminized-seed rules in `StrainGenetics`, the outlet timer (`Timer_Outlet`), and later the storm and power cut, which would break a night through no fault of the player.
- **New in version 3, for whoever builds the screens:**
  - *Inputs.* For each game hour, whether room light reached the plant: the closet door open, and either the room's switch on or the hour between `SunriseHour` and `SunsetHour`. `DaySim::FCloset` keeps count. The page calls `TakeHour` at every whole hour, asleep or awake, before the plant's hour and before any hand moves a thing: it answers for the hour that just ended, whether the dial had the lamp on and whether light got in (`FSurroundings::bRoomLight`). It calls `SetClosetDoor` and `SetRoomSwitch` when a hand moves one, and `TurnDial` when the hand lets go of the dial. A look of a few seconds is caught, and so are the sun and the switch with the door open, and a lamp turned on in the dark and off again. The plant records `RoomLightLevel` for a lamp-off hour that had it. In Unreal the plant component takes it with **Let Room Light In**. Two new numbers, `FullNightTroubleBudGrowth` and `RoomLightLevel`.
  - *Outputs.* `bNightLeaves` and `bWaitingForNight` in the plant's look. Self-seeding asked every in-game hour by `AdvancePlantHour`, which reports `SeededItself` the hour it happens. The browser game switches to it with its page half of slice 7.
  - *Failure states, mildest first.* A sign and nothing else. A day lost before flowering. A lighter harvest. A lighter, weaker harvest with seeds in it. A plant that never flowers.
  - *Debug.* In the browser the Sandbox's "Jump to" list gets: a Rent Party old enough and waiting for its night; one flowering with one broken night behind it; one with male flowers showing and the lit day ahead; one at dusk with the closet open. Each sets the plant's hour and the room's clock together, because the judging depends on both. `fa.Nights` breaks nights through the rule but knows nothing of the room's clock, so the debug room needs the same jumps once its room has a switch.
  - *Save.* Nothing new on the plant: room light goes into the 24-hour light record, which is saved already. The closet is `FDaySave::Closet`, in the day's section.
  - *Edge, a dial moved just before flowering.* Rule 12 counts from the last whole night on the light record. So a dial moved in the 30 game hours before a plant starts flowering can be judged as one broken night once it flowers: 30,360 of 397,440 such grows measured (7.6%), never more than one each. It shows the sign and costs nothing. Version 2's promise that a plant is never blamed for the timer it had before no longer holds in full. Two ways around it were measured and are worse: one still judges nights late, the other delays flowering by up to 23 hours.
  - *Edge, once it is ripe.* See [Once it is ripe](#once-it-is-ripe).

## What a broken-night harvest hears at the door

[Every mistake arrives at the door](perfect-weed-simulator.md#every-mistake-arrives-at-the-door), so these two need a cause the harvest remembers and a remark of their own.

| The harvest | Seen when you look closely | Who says it | What it costs at the door |
| --- | --- | --- | --- |
| Had a full meter in flower, flowers picked | Loose, airy buds with leaf grown through them | Door: a word about airy bud | Nothing per gram. It scores the same as an unbroken one, so the cost is the grams that are missing |
| Male flowers opened | Hairs dried from the tips, seeds when a bud is broken open | Door or text: there are seeds in it | Up to 2.6 points of score, through strength: 0.8 to 2.6 when they opened early in flowering, under 1 on the last day. Whether seeds should cost more than that is for the price rule |

Slower buds change none of the six marks, only the weight, and a harvest doesn't keep how full its buds were. So the remark hangs on the harvest's worst trouble in flower (`FBatch::WorstTrouble`), which has two more causes: `BrokenNights` and `Seeded`. A seeded harvest names seeds before anything else. Broken nights take their turn with thirst, hunger and burn, by how much each held the plant back: a full meter counts for each hour the share of growth it takes. A harvest called seeded always has a seed to find.

The page half has three things to settle here. The browser's page about a bud names a trouble only when it cost 1.5 points of score (`BudRemarkPoints`). Broken nights with the flowers picked cost none, so their name, "Airy", never shows there yet, and seeds are named in only 108 of 288 grows after the first two nights and in none after the last two. Name both by the trouble alone. A seeded bud still gets the words for a loose one and needs its own word and line in `DT_Barks`. And the browser's save writes only the starter strain's seeds; it has to write the whole list, or the second packet comes again after every reload.

## How version 3 was measured and attacked

- **Round 1** ran the draft on the rules as they stand and found three holes. Turning the dial back to 24 hours once flowering had started gave 54% more weight and 8.6 points more score even with buds at half speed. In 44 to 57 of every 96 grows a second night could be broken before the first sign could show, because nights were judged up to 23 hours late. And a night broken by the lamp made the harvest 1.2% to 2.7% heavier.
- **Round 2** patched rules 11 and 12 into the scratch copy and ran it all again. Of 8,100 grows with the dial turned back in flower, none is heavier or scores higher than leaving it on 12 and 12; the best of them is 9.6% lighter (on a 14-hour day; with the lamp on all day, 15.0%). Of 480 grows over every planting hour and four lamp schedules, no night is judged late. Steady 12-and-12 grows are the same hour by hour as before, apart from the night counter, and Short Notice is untouched.
- **Attacked** by a helper playing for shortcuts: 25 findings, among them the three holes above, the hour of daylight no 12-hour night can avoid, the silent plant that never flowers, and a harvest with no remark. All are answered on this page or in [the proposal](perfect-weed-simulator.md#two-packets-a-dial-and-a-switch-slices-6-and-7).
- **Checked against the book notes** by a third helper: fifteen claims, of which the leaf sign after one night and the effect of long days in flower had no support. Both are labelled above as game choices.
- **Built** the same day, with the cut's ripeness and feeding in. The numbers held without a change: the first two nights cost 10.9% to 16.3% where the scratch copy gave 8.1% to 16.0%. Two tests in `PlantModelTests.cpp` expected version 2's first-night count and were changed on purpose, as the scratch copy had said.
- **Not measured:** the hand games, which no number can judge; a real player; anything in Unreal; more than one plant. A broken night was always one lit hour in the middle of the night.

