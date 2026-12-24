# What eight cannabis books say, checked against the game

*Read and checked on 23 December 2026. This is game design research, not a growing guide: it leaves out amounts, recipes and methods. The books are the developer's own copies and are not in this repository. Everything here is in our own words. The part on [strains and breeding](#strains-and-breeding) also uses published studies, seed shops and strain sites.*

**The short version.** The game's picture of growing is mostly sound. One rule is wrong (what makes a plant flower). The most useful things still missing are on the selling side: customers who differ in how much strength they can take, buds that weaken in storage, and a way to cheat with damp buds that comes back to bite.

## The books

| Book | Short name below |
| --- | --- |
| Tommy McCarthy, *The Marijuana Grower's Handbook* (2014) | Handbook |
| Ed Rosenthal, *Marijuana Growers Handbook* (1980s) | Rosenthal |
| Greg Green, *The Cannabis Grow Bible*, 4th edition | Grow Bible |
| Robert Connell Clarke, *Marijuana Botany* | Botany |
| Jorge Cervantes, *Marijuana Horticulture*, 5th edition | Horticulture |
| Leslie Iversen, *The Science of Marijuana* | Science |
| National Academies, *The Health Effects of Cannabis and Cannabinoids* (2017) | Health |
| Martin Booth, *Cannabis: A History* (2003) | History |

The growing books are old or written for growers, and they disagree with each other. Where they do, this page says so. All the pages of text were read. Some charts that are only pictures were not, and neither were the history book's index and back pages.

## Your two notes

**Wet buds weigh more.** You're right. Botany and Horticulture both put fresh buds at about four times their dry weight, and the Handbook says sellers do sell damp bud because it weighs more. The game has the weight right, but it refuses to bag buds that are still damp. That was a choice to stop free money, not a fact. See idea 1 below for bringing it back with a price.

**Jarring is curing, and pollen is from males.** Both match the books. Curing follows drying and doesn't replace it, and the game's stages say the same. Everywhere the game says pollen it means male pollen, which makes seeds and nothing else.

A worry was that opening a jar again and again could stand in for drying. It was measured with the game's own plant model, opening the jar every in-game hour:

| Rules | Hung until dry, then jarred | Jarred fresh and opened every hour |
| --- | --- | --- |
| Demo | ready in about 14 hours, safety 100 | ready in about 18 hours, safety 0 |
| Standard | ready in about 69 hours, safety 100 | ready in about 66 hours, safety 0 |

Jarring early saves little or no time and ruins the batch with mold. Buds that are nearly dry lose less (safety 44 to 82 out of 100). That is how the books describe it, so **nothing needs fixing here**. Version one has no drying stage at all: buds are cut already dry.

## Fact check: times, sizes and strengths

The rule from the developer: the game uses facts. Plant speed is the exception, because real grows take months. So the test is whether the proportions are true, not the hours.

| In the game (strain rows, in plant days) | The books and trials | Verdict |
| --- | --- | --- |
| Sprouting 2 days | Usually 2 to 14 days (Grow Bible, Horticulture) | True, at the quick end |
| Seedling 10 to 12 days | 1 to 6 weeks (Grow Bible, Handbook) | True |
| Leafy growth 14 to 18 days before flowering can start | 1 to 5 months, as long as the grower chooses (Grow Bible) | Short on purpose. The grower still chooses when to end it on the strains that flower by light |
| Flowering 42 days (autoflower), 56 and 63 days (the others) | Commonly 6 to 10 weeks (Horticulture) | True |
| Autoflower ripe 72 days from seed, the others about 85 to 91 | Autoflowers about 60 days against 74 to 85 (greenhouse trial) | True in proportion |
| Best window to cut: 8 to 12 days | Perhaps 5 to 7 days (Horticulture) | A little kind |
| Drying: gentle from 6 days, best at 10, mold after 16 | 5 to 7 days (Horticulture), at least a week (Handbook). The books differ; the game sits between them | True |
| Curing: half the gain in the first 7 days | Days to 2 weeks (Horticulture), up to 8 weeks (Grow Bible) | True, following Horticulture |
| Fresh buds are three quarters water | Dry weight is about a quarter of fresh (Botany, Horticulture) | True |
| Autoflower harvest 28 g against 45 to 95 g | A third to a ninth per plant (the two trials) | True |
| Strength 13 to 20% | Street average about 12% in 2014, the best past 25% (Health) | True |
| Bought seed 99% female, loose bag seed 50% | About half of ordinary seed is male (Botany, Rosenthal) | True |
| Cut early: half strength. Cut late: strength fades | Early is weaker, late is fading and sleepier (Botany, Horticulture) | True |

**The proportions hold, so no speed or balance numbers need to change**, and the demo's first week stays as tuned.

**Bent on purpose, and kept:** plants live about 18 to 20 times faster than real ones. Version one cuts buds already dry, because it has no drying step yet. Damp buds can't be bagged (idea 1).

**Game text that contradicts the books** (demo version 4 lines; a text fix has been handed on):

- The contact says to cut when "the little hairs go from white to amber", and the journal says "hairs mostly amber". Hairs turn from white to orange-brown. It is the resin heads, seen through the magnifier, that go from clear to cloudy to amber, and the game's own model puts the peak at cloudy with amber only starting (Horticulture; Rosenthal prefers amber, so the books differ and the game follows Horticulture).
- The sick-customer messages describe a stomach illness. See the smaller notes below.

## One rule that is wrong

**A plant flowers because of one long, unbroken night.** Botany and Rosenthal both say this. The game counts the lit hours in the last day instead, so two short nights add up to one long one, and a lamp switched on and off twice a day makes a plant flower. The fix is small: look for the longest dark stretch. A steady timer would flower at the same hour as today. It only affects the strains that flower by light, not version one's.

## Autoflowers

An autoflower flowers when it reaches an age, whatever the light does. Version one's only strain is one. The books say little: Botany, Rosenthal, the Grow Bible and History describe the small wild type it is linked to, and Horticulture says autoflowers make poor mother plants. So this part also uses recent studies from the web, read in summary on 23 December 2026.

| What is known | How sure | In the game |
| --- | --- | --- |
| It can't be held in leafy growth, so ordinary cuttings don't work ([preprint](https://www.biorxiv.org/content/10.1101/2024.09.19.613882v1.full.pdf), Horticulture) | Fairly. A lab can do it | Cuttings are refused: right |
| One form of the trait is hidden unless both parents pass it on. Two plants that carry it give about one autoflower in four ([study](https://www.frontiersin.org/journals/plant-science/articles/10.3389/fpls.2022.991680/pdf)). A second form needs only one parent ([study](https://3crbio.com/wp-content/uploads/2024/05/The-Plant-Journal-2024-Dowling-A-FLOWERING-LOCUS-T-ortholog-is-associated-with-photoperiod%E2%80%90insensitive-flowering-in.pdf)) | High | Breeding uses the hidden form only: a fair simplification |
| Quicker and much smaller than plants that wait for long nights ([field trial](https://journals.ashs.org/horttech/view/journals/horttech/33/1/article-p138.xml), [greenhouse trial](https://pmc.ncbi.nlm.nih.gov/articles/PMC13374136/)) | Fairly high, from few varieties | Smallest harvest and quickest: right. One you breed yourself stays small too (`AutoflowerYieldShare` in `DT_GeneticsRules`) |
| Early ones were weak. The gap has narrowed, though the greenhouse trial still found about 10% strength against 15 to 18% | Low to medium | 14%, against 13 to 20%: reasonable |
| It runs on a fixed clock, so lost growth is not made up by waiting | A reasonable inference, not tested | Stress costs size and never delays flowering: right |
| "Easy for beginners" and "doesn't smell" are mostly seed sellers talking | Unproven either way | The seed packet calls it forgiving, which is fine as a sales line |

The link to the wild "ruderalis" type is likely but not proven, and botanists disagree that it is a species of its own. **Nothing about autoflowers needs fixing.** An idea for later: the second, dominant form as a surprise in breeding.

## Strains and breeding

The developer asked on 23 December 2026 whether the strains make sense for lineage and breeding, then asked for real strains and as little invention as possible. So this part uses the books, published studies, and what seed shops and strain sites say about each strain, read that day.

**How far to trust it.** Names are loose: in one DNA study only 4 of 30 strain names matched in every sample ([study](https://pmc.ncbi.nlm.nih.gov/articles/PMC7815053/)). Horticulture says many packets are crosses of crosses that somebody named (p. 856). Family trees are breeders' stories, shops' yields and strengths are advertising, and smells and effects are what users report. "Indica" and "sativa" describe a plant's shape fairly well and its effect poorly.

### The real strains behind the rows

The row names in the tables stay, so saves and other work don't break. What the player reads is the real name.

The developer picked the demo's two seeds, both old classics: Northern Lights and Maui Wowie. Neither one flowers by age, so the quick first plant is Northern Lights **Auto**, a real seed that many shops sell. The third strain, for later, is Afghan Kush. It was Master Kush first. The developer changed it, because Master Kush is [registered for seeds](strain-name-trademarks.md).

| Row | Real strain | Parents on record | Smells | People report |
| --- | --- | --- | --- | --- |
| `ShortNotice` | **Northern Lights Auto** | [Northern Lights and a wild autoflower](https://seedfinder.eu/en/strain-info/northern-light-automatic/royal-queen-seeds) | Pine and earth, a little fruit and lemon ([one seller](https://royalqueenseeds.es/semillas-autoflorecientes/125-northern-light-automatic.html), [another](https://sensiseeds.com/en/autoflowering/northern-lights-autoflowering?page=7)) | [Sleepy, relaxed, hungry](https://www.leafly.com/strains/northern-lights) |
| `RentParty` | **Maui Wowie** | [Hawaiian and unknown](https://www.leafly.com/strains/maui-wowie) | Pineapple, tropical fruit, citrus, with some pine and earth under it | Energetic, uplifted, happy |
| `QuietNeighbor` | **Afghan Kush** | [Plants from the Hindu Kush mountains](https://weedmaps.com/strains/afghan-kush), [Afghani](https://www.leafly.com/strains/afghan-kush) | Earth and wood, with pine, pepper and a little citrus ([Leafly](https://www.leafly.com/strains/afghan-kush), [Weedmaps](https://weedmaps.com/strains/afghan-kush)) | Relaxed, sleepy, hungry |
| `Bagseed` | None, which is the fact | Unknown, by definition (Horticulture p. 883) | Anything | Anything |

```text
Afghani ──── with Thai ──── Northern Lights ──── with a wild autoflower ──── Northern Lights Auto
Afghani, from the Hindu Kush mountains ──── Afghan Kush
Hawaiian, before that unknown ──── Maui Wowie
```

The Handbook names Maui Wowie among the real strains (p. 29 to 30). Botany describes Hindu Kush plants as early, broad-leaved and dense, and skunky even as seedlings.

**Where the record is disputed**

- **Northern Lights:** Afghani only, or with some Thai. [Weedmaps](https://weedmaps.com/strains/northern-lights) calls the early breeding partly undocumented.
- **Northern Lights Auto:** the seller says Northern Lights and an autoflower. [One shop](https://www.zamnesia.com/122-royal-queen-seeds-northern-light-automatic.html) lists quite different parents for the very same packet.
- **Maui Wowie:** nobody wrote its parents down. Leafly says Hawaiian and unknown, [Weedmaps](https://weedmaps.com/strains/maui-wowie) lists a Jamaican plant and says the starting point is lost. It comes from growers on Maui in the 1970s.
- **Afghan Kush:** every page read puts it in the Hindu Kush. [Weedmaps](https://weedmaps.com/strains/afghan-kush) calls it a landrace, a local plant that growers there selected for generations, and [Seedfinder](https://seedfinder.eu/en/strain-info/afghan-kush/white-label) lists an original strain from Afghanistan. The seed [one seller](https://sensiseeds.com/en/regular/afghan-kush) offers is "almost pure indica (90%)", so no packet is sure to be the pure landrace. [Leafly](https://www.leafly.com/strains/afghan-kush) gives Afghani as its parent. It is sold as [regular seed](https://sensiseeds.com/en/regular/afghan-kush), and [its sheet](https://seedfinder.eu/en/strain-info/afghan-kush/white-label) says that maker never offered it feminized.
- **How strong they smell:** two shops put Northern Lights on their lists of quiet strains. No page read says Afghan Kush smells little, and one buyer at [a seller](https://sensiseeds.com/en/regular/afghan-kush) calls it strong and sharp. Its low smell in the game is a game choice.

### Do the numbers fit?

| | In the game | On record for the real strain | A second source | Verdict |
| --- | --- | --- | --- | --- |
| Northern Lights Auto, seed to ripe | 72 plant days | 70 to 85, and 11 to 13 weeks at another seller | About 60 after planting out, other autoflowers ([greenhouse trial](https://pmc.ncbi.nlm.nih.gov/articles/PMC13374136/)) | Fits |
| Height | 60 cm | 80 to 130 cm | About 65 cm (same trial) | **Too short for this strain.** Measured at 80 cm, every careless player loses the first plant and the rent, so it stays 60 |
| Best harvest | 28 g | About 90 g indoors in good conditions | 20 to 29 g on average for the two kinds in the same trial, weighed whole and dry | Fits the trial. Version one's prices are set on it |
| Strength | 14% | 14% | About 10% (same trial) | Fits the seller exactly, generous by the trial |
| Maui Wowie, flowering | 63 days | 56 to 77, and up to 105 at one seller | 34 to 50 across 121 kinds, counted differently ([study](https://pmc.ncbi.nlm.nih.gov/articles/PMC8235858/)) | Fits |
| Height | 110 cm, and 90 once [the cut's packet](../proposals/perfect-weed-simulator.md#the-second-packet-is-rent-party) is built | "Tall": [120 to 180 cm](https://seedfinder.eu/de/strain-info/maui-wowie/the-landrace-team), or [180 to 220 cm](https://www.msnlseeds.com/maui-wowie-feminized-seeds) | None found | **Shorter than life.** A small pot and long nights from early on keep a plant shorter, and the closet's lamp allows no more. A game choice |
| Best harvest | 95 g | [300 to 400 g](https://www.msnlseeds.com/maui-wowie-feminized-seeds) per square meter | 15 to 210 g across 121 kinds | Fits |
| Strength | 20% | [18](https://www.msnlseeds.com/maui-wowie-feminized-seeds), [19](https://www.leafly.com/strains/maui-wowie), [20](https://ilovegrowingmarijuana.com/strains/maui-wowie), and [16 to 24%](https://weedmaps.com/strains/maui-wowie) | None found | Fits |
| How easy it is | Hardiness 45, and 75 once the cut's packet is built | "Easy" at two sellers, one adds high resistance to disease | None found | The cut's number fits better |
| Afghan Kush, flowering | 56 days | [45 to 55](https://sensiseeds.com/en/regular/afghan-kush), and [47 to 55](https://seedfinder.eu/en/strain-info/afghan-kush/white-label) | [50 to 60](https://weedmaps.com/strains/afghan-kush), and [5 to 7 weeks](https://www.leafly.com/news/growing/how-to-grow-afghan-kush-marijuana) | At the long end of the record |
| Height | 80 cm | [About 1 m](https://sensiseeds.com/en/regular/afghan-kush) | [100 to 140 cm](https://seedfinder.eu/en/strain-info/afghan-kush/white-label) | **Shorter than life,** though short for its kind ([Weedmaps](https://weedmaps.com/strains/afghan-kush)) |
| Best harvest | 75 g | [Over 500 g](https://sensiseeds.com/en/regular/afghan-kush) per square meter, and [up to 110 g](https://seedfinder.eu/en/strain-info/afghan-kush/white-label) | 6 to 177 g across 176 kinds | Fits |
| Strength | 17% | About 15% ([seller](https://sensiseeds.com/en/regular/afghan-kush), [Leafly](https://www.leafly.com/strains/afghan-kush)) | [21 to 26%](https://weedmaps.com/strains/afghan-kush) | Fits, between the two |

Smell strength, Stability, Hardiness, water and food have no number on record to match. They stay game choices, listed with the rest in [to review](../to-review/strain-lineage.md).

### Do the breeding rules hold?

| Rule in the game | What the books and studies say | Verdict |
| --- | --- | --- |
| Yield, strength, height and the like come from many genes, half from each parent | Height, taste and strength blend (Rosenthal p. 41). Strength is mostly inherited | True, simplified |
| Two steady strains give alike seeds, and those seeds' own seeds scatter | Botany p. 51 to 52, Horticulture p. 854 to 855, and a [2026 breeding study](https://doi.org/10.1093/hr/uhag038) | True. **The score for it was backwards, now fixed** |
| Inbreeding makes a line even and costs growth. A cross of two lines grows faster | Botany p. 53 to 57, Horticulture p. 863. The study saw it as fewer seeds and odd flowers, and lost weight in two lines of four | True by the books |
| A hidden trait vanishes in the first cross and returns in a quarter of the next | Rosenthal p. 41, Horticulture p. 847 to 849 | True |
| Autoflowering is hidden unless both parents pass it on | [Study](https://doi.org/10.3389/fpls.2022.991680), and see [autoflowers](#autoflowers) | True. Plants with one copy flower a little early in life, not in the game |
| Scent is one trait with a stronger and a weaker form | Smell blends and is easily lost in a cross (Rosenthal p. 41, Botany p. 75). It comes from whole groups of genes ([study](https://doi.org/10.1038/s41477-021-01003-y)) | Simplified on purpose, so a player can follow it. **Seeds also got smells from no parent at all, now fixed** |
| Ordinary seed is half male. Seed made with a female's own pollen is 99% female | Botany p. 65 to 66, and [seedlings tested in a study](https://doi.org/10.3389/fpls.2020.00718) were all female | True |
| Bagseed is half male and all different | Its father is unknown (Botany p. 47). If the pollen came from a stressed female, most would be female instead (p. 65 to 66) | True for a room with a loose male |
| Crossing back to a parent needs no rule of its own | It's a cross like any other | True |

The studies were found through PubMed. Only the [2026 breeding study](https://doi.org/10.1093/hr/uhag038) was read closely. The others were checked for the facts used here, not read in full, and the scent study only in its summary.

### The seed types

The developer asked on 23 December 2026 what regular, feminized, autoflower and F1 seeds (diploid and triploid) are, and what they mean to the game. Studies and books come first here. Where only shops say something, it says so.

**What they really are**

| Seed | What it is | What is known | Sources |
| --- | --- | --- | --- |
| **Regular** | An ordinary seed: a male plant pollinated a female | About half come up male. A male makes no buds and seeds the females near it, so growers find it and pull it. It is also what breeders start from. The cheapest kind | Botany p. 65, Rosenthal, [one seller on breeding](https://sensiseeds.com/en/blog/choose-variety-cannabis), [a state shop's guide](https://ocs.ca/blogs/choosing-cannabis-products/the-ocs-guide-to-cannabis-seeds) |
| **Feminized** | Both parents are female: one was made to grow pollen | Nearly every plant is female. The Grow Bible calls these seeds rare and risky. That's out of date: every shop read for this page sells them beside regular ones | Botany p. 65 to 66, [study](https://doi.org/10.3389/fpls.2020.00718) |
| **Autoflower** | Flowers at an age, whatever the light does | Small, quick, and can't be kept as a mother plant. [One seller](https://sensiseeds.com/en/blog/choose-variety-cannabis) says its autoflowers are all feminized too. See [autoflowers](#autoflowers) | Horticulture p. 125, [study](https://doi.org/10.3389/fpls.2022.991680) |
| **F1, diploid** | The first cross of two lines that were each inbred until steady. Diploid means the usual two sets of chromosomes, like every seed above | The plants are nearly alike, and grow faster and stronger than their parents. Seeds saved from them come up mixed, so the grower has to buy again. Dear, because both parent lines have to be kept up. On sale for cannabis since 2023 | Horticulture p. 854 to 855 and 863, [gardeners' society](https://www.rhs.org.uk/vegetables/f1-hybrids), [2026 study](https://doi.org/10.1093/hr/uhag038), [launch](https://cannabissciencetech.com/view/royal-queen-seeds-launches-the-first-ever-f1-hybrid-seeds-into-the-cannabis-market) |
| **Triploid** | A plant with four sets of chromosomes crossed with one that has two. The seed gets three | Almost no seeds, even with pollen in the room: under 2% of the usual number in [one study](https://doi.org/10.3390/genes12060923), 77 to 87% fewer in [another](https://doi.org/10.1002/agj2.21618). It can't be bred from. For home growers since 2024 | The two studies, [a university's hemp page](https://hemp.ces.ncsu.edu/news/whats-up-with-new-seedless-hemp-varieties/), [launch](https://prnewswire.com/news-releases/humboldt-seed-company-debuts-first-high-potency-triploid-cannabis-seeds-302047925.html) |

"F1" gets used loosely. Any first cross of two strains is an F1 to a breeder, so the player's own first cross is one too. What a shop sells as an F1 hybrid is the first cross of two *steady* lines, and that is why its plants match.

**Where the record is thin**

- **Does a triploid grow bigger?** The first study found more weight than in diploids from the same parents, and seed sellers wrote it. The second found no difference unless there was pollen about. Horticulture says both yes (p. 905) and no (p. 869). Neither study found stronger buds.
- **Are regular plants tougher?** [Sellers say so](https://www.zamnesia.com/cannabis-grow-guide/227-what-are-regular-cannabis-seeds). No study found.
- **Cost for each seed.** Prices read on 23 December 2026, so they move. The ratios come from a strain one seller has all three ways, Master Kush, in packs of ten: [regular](https://sensiseeds.com/en/regular/master-kush-2) 1.84 euros, [feminized](https://sensiseeds.com/en/feminized-seeds/whitelabel/master-kush) 3.49, [autoflower](https://sensiseeds.com/en/feminized-seeds/whitelabel/master-kush-autoflowering) 3.86. The same seller has [regular Afghan Kush](https://sensiseeds.com/en/regular/afghan-kush) at 2.65 euros a seed at full price. Autoflowers in packs of three from one shop: [Northern Lights](https://www.zamnesia.com/us/122-royal-queen-seeds-northern-light-automatic.html) 7.67 euros, [an F1](https://www.zamnesia.com/us/9503-epsilon-f1-auto-royal-queen-seeds-feminized.html) 12.67, [a triploid](https://www.zamnesia.com/us/13697-humboldt-seed-company-og-triploid-auto.html) 23.33. So feminized costs about twice as much as regular, and half of the regular seeds are male: **a female plant costs the same either way.** An F1 is about 1.7 times an ordinary autoflower, a triploid three times.

**What each means in the game**

| Seed | Price | Males | When it flowers | Consistency | If you keep its seeds | When you meet it |
| --- | --- | --- | --- | --- | --- | --- |
| **Autoflower:** Northern Lights Auto | $12 | 1 in 100 | By age, under any light | 75 | The first cross with another strain always needs the timer. A quarter of the one after flowers by age again | Day 1 |
| **Feminized:** Maui Wowie | $20 | 1 in 100 | When the nights turn long, so by your timer | 70 | You need pollen from another plant | The second packet, day 3 |
| **Bag seed** | Free | Half | By your timer | 30 | Anything | After week two, [step B7](../browser/mobile-game.md#the-slices) |
| **Regular:** Afghan Kush | $8 | Half | By your timer | 85 | This is what it's for: a male of a strain you know | Step B7 |
| **F1:** Northern Lights x Maui Wowie | $20 | 1 in 100 | By your timer | 100 | They grow, but no two alike | Step B7b, once you've bred a cross of your own |
| **Triploid:** the same F1 | $36 | 1 in 100 | By your timer | 100 | There are hardly any | Step B7b |

Each kind asks the player one new question, in an order where the last answer helps with the next:

1. **Autoflower:** can you keep a plant alive?
2. **Feminized:** can you give it real nights?
3. **Bag seed and regular:** can you spot the male, and do you pull him or use him?
4. **F1:** you've seen how mixed your own second cross is. Would you pay for plants that match?
5. **Triploid:** would you pay double to stop worrying about pollen?

**Measured, not guessed.** The simulation already crosses plants this way, so nothing about a normal F1 needs a new rule. With the demo's rules and 3,000 seeds for each line:

| | Best harvest, average and usual spread | Lowest to highest |
| --- | --- | --- |
| Maui Wowie, bought | 95 g, give or take 13 | 49 to 146 |
| Your first cross, Maui Wowie and an Afghan Kush male | 84 g, give or take 12 | 38 to 127 |
| Seeds from that cross | 84 g, give or take 19 | 13 to 149 |
| The F1, Northern Lights x Maui Wowie | 62 g, give or take 2 | 56 to 67 |
| Seeds saved from the F1 | 61 g, give or take 13, and a quarter of them flower by age | 19 to 104 |

That F1 is also 85 cm tall, 17% strong and grows about a fifth faster than its parents do on average. A Maui Wowie that catches pollen a third of the way through flowering loses 23% of its weight and a fifth of its strength, and holds about 90 seeds. At the first study's 2%, a triploid would hold two.

**What has to be built**

- **Before step B7: nothing new.** `FemaleChancePercent` and the strain's way of flowering already say what a packet is, so the packet can print "feminized" or "regular, half are male" from them.
- **Step B7:** a second Afghan Kush row in `DT_Seeds` with 50% females at $8, and what [its own spec](../proposals/your-own-cross.md) lists.
- **Step B7b:** two parents on a seed's row, both treated as fully steady, and one number for how much seed a plant sets (1 for everything, 0.02 for the triploid).
- **Making feminized seeds yourself** stays in Update 1 with the full breeding lab, where the simulation has it now.

**Game choices, not facts:** which strain comes as which type, the dollar prices (real ratios on our own price for Northern Lights Auto and Afghan Kush), the order, and that a triploid weighs the same as its sister. "Northern Lights x Maui Wowie" isn't a packet anybody sells. Real F1 hybrids and triploids carry one company's product names, which we keep out, so ours is named the way breeders write a cross: by its two parents. Every choice is in [to review](../to-review/strain-lineage.md).

## Ideas to pick from

None of these are built. "Size" is a guess at the work: small is a day or so, medium a few days, large a system of its own.

### Selling and customers

| # | Idea | What the books say | In the game today | Size |
| --- | --- | --- | --- | --- |
| 1 | **The damp bag cheat.** Sell it damp for more grams, and risk a short weight later, a harsh smoke and mold | Handbook: sellers do it, and damp bud molds in the bag | Bagging is refused | Medium. Changes prices, so the first fortnight must be rebalanced and honest play must still earn more |
| 2 | **Strength comfort and tolerance.** New customers can be overwhelmed by strong product; heavy ones hardly notice weak | Science and Health: both happen | Stronger is always better | Medium |
| 3 | **A few big regulars carry the income** | Science and Health: a small group buys most of it | Customers have weekly budgets; the spread was not checked | Small, mostly numbers |
| 4 | **Stored buds slowly weaken** | Botany and others: strength and smell fade with age, faster in light and heat | Strength is fixed at harvest and never changes | Small to medium |
| 5 | **Lenny shows what heavy use costs:** a cough, lost threads, bad sleep, failed breaks. Never a perk, never slapstick | Health and Science | Not looked for | Small, writing |
| 6 | **Trouble has other causes than mold:** sprays, or padding put in by someone upstream | Health and History | Sprays already cost safety; padding does not exist | Small to medium |

### Growing

| # | Idea | What the books say | In the game today | Size |
| --- | --- | --- | --- | --- |
| 7 | **Early ripeness sign you can see without a loupe:** the hairs turn from pale to brown, and can mislead | Handbook, Rosenthal, Horticulture | The loupe shows ripeness; no hair color was found | Small, mostly art |
| 8 | **Pot size.** A small pot stalls a big plant, and repotting costs a few days | Handbook, Rosenthal, Horticulture | One pot size | Medium |
| 9 | **Stress can make a female grow male flowers,** which the player has to catch | Most growing books | Broken nights do it, in the simulation: see [broken nights](../proposals/broken-nights.md). Other stress doesn't yet | Medium |
| 10 | **Cutting back and bending** for a shorter, wider plant, at a cost in time. The books dispute how much it gains | Botany, Grow Bible | Does not exist | Medium |
| 11 | **A second, smaller crop** from a cut plant put back under long days | Rosenthal, Grow Bible | Does not exist | Medium |
| 12 | **Flowering need differs by strain** | Rosenthal, Horticulture | One setting for all | Small |

### The town and the police

| # | Idea | What the books say | In the game today | Size |
| --- | --- | --- | --- | --- |
| 13 | **Loose talk and rubbish as leaks:** a friend who was shown the plants, soil in the bin | Handbook, Grow Bible, Rosenthal, History | Partly built (the bin, customers who talk) | Small |
| 14 | **A slighted customer or a rival calls it in** | History | Not checked against the case rules | Medium |

**The ones to take first**, if asked: 2 and 4, because they make selling a choice instead of "strongest wins", and then 1.

## Smaller notes

- **The sick messages after a bad bag** talk about the bathroom floor. Health says mold in cannabis mostly causes chest illness, and serious cases are mainly in people who were already ill. Coughing and fever would be truer.
- **Don't copy the books' strength figures.** The ones they give are years out of date, and some sums in them don't add up.
- **What the books back up already:** males shed pollen only partway into flowering, so there is time to pull them; late harvests weaken; pests and mold have causes the player can find; drying too fast costs smell and a too-dry jar loses it; police have steps between ignoring you and arresting you.

## Left out on purpose

The books also cover extracts, hiding and smuggling tricks, and children and pregnancy. None of that belongs in the game ([content rules](../content-rules.md)). Medical claims stay out of the game's own voice, and using never gives anyone an advantage.
