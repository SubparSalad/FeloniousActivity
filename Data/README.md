# Game data

Every number you tune in the one-room demo lives in this folder: prices, rent, customers, gear and heat. Each CSV file becomes one Unreal **data table** (the `DT_` files), so you change the game by changing a number here and reimporting, with no code. The CSV files are the source of truth: edit them here, not inside Unreal.

The C++ row structs that Unreal needs to read these files, with a one-line meaning and unit for every column, are in [row-structs.md](row-structs.md). The structs of every table version one imports, and of every table a simulation reads, are real C++ in the Felonious Sim plugin; row-structs.md links to them, and holds the rest until their version is built.

## What's here

| File | What it holds | Rows in version one | Rows later |
| --- | --- | --- | --- |
| [Core/DT_GameRules.csv](Core/DT_GameRules.csv) | Whole-game numbers: day length, starting cash, the starter strain, your price limits and starting price, when order texts and knocks come, how soon a run's first customer knocks, how long a customer waits at the door, eviction. One row per preset. | `VersionOne`, and `Phone` for the browser game | `FullDemo`, `FullGame` |
| [Core/DT_RefusedNames.csv](Core/DT_RefusedNames.csv) | Names no player may give their product: real brands, and the stash jar's own name. `Match` says whether a row refuses only the whole name (`Whole`) or any name with its words in it (`Contains`, six letters or more). Capitals, accents, spaces, hyphens and apostrophes don't count. The server's check is in the Felonious Sim plugin (`Naming/ProductName.h`). | All 49 | More as they come up |
| [Core/DT_Onboarding.csv](Core/DT_Onboarding.csv) | The nudges for a player who stalls in [the first ten minutes](../docs/demo/first-ten-minutes.md#nudges-for-a-player-who-stalls): what finishes each step, how long the room waits, and the sound and small movement it then plays. | All 8 | |
| [Crafting/DT_Recipes.csv](Crafting/DT_Recipes.csv) | What you can make: inputs, output, the station and tool it needs, how long it takes and how much practice it gives. | Trim by hand, Bag it | Floorboard stash and aging it (v2), cash bricks (v3), smell-proof bags, pre-rolls, cleaning the scissors and calibrating two scales (v4), noodles, window foil, a fan box and four repairs (v5) |
| [Crafting/DT_RecipeSteps.csv](Crafting/DT_RecipeSteps.csv) | Each recipe's hands-on steps: the number you aim for, how close counts as perfect, and what happens if you overdo it. | 2 steps | 22 more (v2 to v5) |
| [Crafting/DT_RecipeLearning.csv](Crafting/DT_RecipeLearning.csv) | How each recipe is learned: known from the start, found in the room, or taught by somebody. | The two recipes, known from the start | The floorboard stash and how to age it, both from the creaky board (v2), smell-proof bags from the Plumber (v4), the rest known when they arrive (v3 to v5) |
| [Crafting/DT_CraftItems.csv](Crafting/DT_CraftItems.csv) | Things recipes use and make that aren't gear: buds, baggies, sealed bags, trim. | 4 items | 13 more (v2 to v5) |
| [Crafting/DT_CraftRules.csv](Crafting/DT_CraftRules.csv) | Handful, pinch and crumb sizes on the scale, what each skill level does for crafting, and the recipe notebook's numbers (version 4). One row per preset, named by `DT_GameRules`. | `VersionOne` | `Demo`, `Standard` |
| [Crafting/DT_StashRules.csv](Crafting/DT_StashRules.csv) | How much room product and loose cash take up in a hiding spot you built, and how long it looks new. The spot itself, with its size, its smell cut and how well it hides, is its row in `DT_Equipment`. One row, `Demo`. | not used | `Demo` (v2) |
| [Nerve/DT_NerveRules.csv](Nerve/DT_NerveRules.csv) | How long a fresh fright takes to settle, and how long a full night's sleep is. One row, `Demo`. | not used | `Demo` (v2) |
| [Nerve/DT_NerveEvents.csv](Nerve/DT_NerveEvents.csv) | What rattles the player: a part that lasts until they sleep, and a jolt that fades within the hour. Later versions add what calms them. | not used | A patrol car slowing down, police at the door (v2) |
| [Nerve/DT_NerveBands.csv](Nerve/DT_NerveBands.csv) | What Nerve does as it climbs: how steady the player's hands are, and how much a night's sleep helps. | not used | Steady, on edge, rattled, shaking (v2) |
| [Progression/DT_SkillRules.csv](Progression/DT_SkillRules.csv) | How every skill grows: the XP curve, repeats that count less, the self-taught cap, lessons, rust and practice inside. One row per preset, named by `DT_GameRules`. | `VersionOne` (no growth) | `Demo`, `Standard`, `Arcade`, `Hardcore` |
| [Economy/DT_Customers.csv](Economy/DT_Customers.csv) | Who buys: name, age, job, usual order, what they pay, how far they haggle and how likely they walk if you hold your price, how much a light bag bothers them, budget and payday. For haggling, too: how often they try for a discount, how often that is a bluff, whether they pay for extra or find a thin bag at home, and who never haggles. Nothing in the game reads those yet. | Lenny, Kai, Nadia | Undercover (v2), Stranger and Referral (v3), and Opal, Dusty, Winslow and Midge (v6), who come after the first fortnight |
| [Economy/DT_PackageSizes.csv](Economy/DT_PackageSizes.csv) | Bag sizes customers order, with the going street price of each. | Gram, Eighth, Quarter; Half and Ounce in the slice `GrowersCut` | Half (v2), Ounce (v4) |
| [Economy/DT_GradePrices.csv](Economy/DT_GradePrices.csv) | How much each quality grade multiplies the price. `AtScore` is the harvest score that multiplier is paid at exactly, in a preset whose price follows the score. | Good | Exotic, Loud, Mids, Shake (v4) |
| [Economy/DT_Seeds.csv](Economy/DT_Seeds.csv) | Strains as the shop sells them: real name, parents, what people report, price, seller, smell family. | Northern Lights Auto | Afghan Kush, Maui Wowie, Bagseed (v4) |
| [Economy/DT_Bills.csv](Economy/DT_Bills.csv) | Bills on a schedule. | Rent | Electricity (v2) |
| [Economy/DT_TrustEvents.csv](Economy/DT_TrustEvents.csv) | What regulars remember: how each thing you do changes their trust and word of mouth, how fast the memory fades, and which lines it colors while it's vivid. Row names are the memory's name in the code. | none | 21 memories (v3), 3 of them for orders you bring to people (stage 3) |
| [Economy/DT_TrustRules.csv](Economy/DT_TrustRules.csv) | How regulars remember, and what trust changes: how many memories they keep, when a memory colors a line, what counts as on time, how trust moves orders, prices, walk-outs, tips, referrals and credit, what counts as a free sample, and how far from a regular's starting trust their lines turn wary or loyal. One row, `Demo`. Memory is off until its version. | not used | `Demo` (v3) |
| [Economy/DT_CashRules.csv](Economy/DT_CashRules.csv) | Cash banded into bricks: how much room a brick takes, and how long it takes to count cash by hand, loose and in bricks. How much goes into a brick is the `Band_Cash` recipe. One row, `Demo`. | not used | `Demo` (v3) |
| [Economy/DT_BulkBuyers.csv](Economy/DT_BulkBuyers.csv) | Val, who buys the extra bud on Saturdays: her day and hours, how much you need to spare, what her tin takes, and the worst safety she accepts. Her price per gram is `ContactBuysPerGramUSD` in `Core/DT_GameRules`. One row, `Val`. No preset has her switched on yet. | not used | `Val` (v2) |
| [Economy/DT_PreRollRules.csv](Economy/DT_PreRollRules.csv) | Pre-rolls from Shake: the fixed price of one, and the most a customer takes per visit. How many come out of how much Shake is the `Roll_PreRolls` recipe. One row, `Demo`. | not used | `Demo` (v4) |
| [Economy/DT_HaggleReasons.csv](Economy/DT_HaggleReasons.csv) | Why a customer asks for less: when each reason is true, whether it can be a bluff, what they offer, how likely they leave if you hold and how often it's picked. Only used where a preset's `bDiscountTries` is True: `Phone` and `GrowersCut`. The design is [the price at the door](../docs/mechanics/16-the-price-at-the-door.md). | not used | 6 reasons, in the browser game first |
| [Economy/DT_HaggleRules.csv](Economy/DT_HaggleRules.csv) | The rest of the haggling numbers: how many pushes come by text, what a bluff does to the walk-out chance, and when a bag counts as thin or fat. One row, `Demo`. Only used where a preset's `bDiscountTries` is True: `Phone` and `GrowersCut`. | not used | `Demo`, in the browser game first |
| [Growing/DT_Equipment.csv](Growing/DT_Equipment.csv) | Every item of gear: the starter kit, room items and upgrades, with price, power, noise, light, how wide a lamp spreads it, and smell numbers. Crafting stations and tools are rows here too. | 10 starter items | 7 in v2, 1 in v3, 20 in v4, 6 in v5 |
| [Growing/DT_GearCatalog.csv](Growing/DT_GearCatalog.csv) | More grow gear for later: tents, lamps, pots, soil, feed, air, meters and tools, with real specs, shop prices and a source link. [The gear catalogue](../docs/proposals/gear-catalog.md) lists it. Nothing can be bought from it yet. | not used | 85 items, not in play |
| [Growing/DT_GrowSpots.csv](Growing/DT_GrowSpots.csv) | Where a pot can stand and where a lamp hangs, in the closet and the tent: how far each place is from the middle, and which hooks are for one lamp or a pair. Each space has as many pot places as its `PlantSlots`. Nothing in the game reads it yet; the long game does. | The closet's middle pot and single hook | 11 places (v4) |
| [Growing/DT_GrowRoomRules.csv](Growing/DT_GrowRoomRules.csv) | The air in the closet (heat, damp, how still it is), the soil's pH, and when a batch counts as bad. One row per `DT_PlantRules` row, with the same name. | `VersionOne` (no air, no problems) | `Demo`, `Standard` (v4) |
| [Growing/DT_GrowProblems.csv](Growing/DT_GrowProblems.csv) | The nine things that go wrong with a plant: the shape you see, what brings it on, how fast it grows and fades, and what it costs. | none | 9 problems (v4) |
| [Growing/DT_GrowRemedies.csv](Growing/DT_GrowRemedies.csv) | What the player can do about them, and the item each uses up. | none | 7 remedies (v4) |
| [Growing/DT_GearWear.csv](Growing/DT_GearWear.csv) | How long gear lasts, how it quits, what you notice first and how good a home repair can be. One row per piece of gear that wears. | None: nothing wears out | The trim scissors and both scales (v4). The clip fan, the filter fan, the outlet timer and the homemade fan box (v5) |
| [Audio/DT_SoundRules.csv](Audio/DT_SoundRules.csv) | The few sound numbers that aren't one row of the soundscape: the louder hum with a door open, how fast a hushed sound stops, the police knock's stages and how long a sound's caption stays. | 1 row (optional, with the soundscape) | |
| [Audio/DT_Soundscape.csv](Audio/DT_Soundscape.csv) | What music and background sound plays when: its hours, weather, heat, the place it comes from, how loud and how often. Explained in [the audio direction](../docs/audio/README.md). | 15 rows (optional, except the lamp hum) | 11 in v2, 14 in v5, 4 in v6 |
| [Hallway/DT_HallPeople.csv](Hallway/DT_HallPeople.csv) | How each person who comes to the door moves: walking speed, their own knock, how long until they knock again, where they wait when someone else is there, and what the peephole shows. How it plays is in [the people outside the door](../docs/demo/people-at-the-door.md). | Lenny, Kai, Nadia | 7 in v2, 2 in v3, 2 in v4, 4 in v6 |
| [Hallway/DT_HallRoutines.csv](Hallway/DT_HallRoutines.csv) | The neighbor's day, the landlord's rounds and the evening's patrol cars: who is where, on which days, between which hours, and from which heat level. | none | 12 (v2) |
| [Hallway/DT_HallVisits.csv](Hallway/DT_HallVisits.csv) | Every knock and note that isn't an order: what sets it off, when it comes, how long they wait, and what they do if nobody opens. | none | 17 in v2, 2 in v4, 4 in v5 |
| [Hallway/DT_HallReactions.csv](Hallway/DT_HallReactions.csv) | The signs people give when they notice something (smell, noise, a grow in sight, a long wait, a deputy). A sign shows heat that's already there and never adds any. | none | 25 in v2, 4 in v3 |
| [Heat/DT_HeatEvents.csv](Heat/DT_HeatEvents.csv) | What raises heat, by how much, and how fast it fades. Crafting hazards are rows here too. | none | 15 events (v2), 1 (v3), 2 (v5) |
| [Heat/DT_HeatLevels.csv](Heat/DT_HeatLevels.csv) | Heat bands from Calm to Raided and what each one can set off. | none | 6 levels (v2) |
| [Heat/DT_HeatRules.csv](Heat/DT_HeatRules.csv) | How the inspection and a police knock play out: when the inspector comes, how much smell fails it, the time to hide and what a clean door does to heat. One row, `Demo`. | not used | `Demo` (v2) |
| [Money/DT_MoneyRules.csv](Money/DT_MoneyRules.csv) | Money washing's rules for one mode: the laws' jurisdiction, starting bank balance, base Cover per month, when the meter turns red and when each week's books close. `DT_GameRules` names the row in `MoneyRules`. | not used | `Standard` (stage 3) |
| [Money/DT_MoneyLaws.csv](Money/DT_MoneyLaws.csv) | The money laws, one row per law and jurisdiction: the cash deposit report, the structuring rule, the cash purchase report and income tax, each with its limit, window or rate and an on/off switch. | not used | 4 laws (stage 3) |
| [Money/DT_FrontTypes.csv](Money/DT_FrontTypes.csv) | Kinds of front business: price, typical weekly sales, standard hours and machines, supplies, uncounted trade and fixed costs. | not used | `Laundromat` (stage 3) |
| [Law/DT_CaseRules.csv](Law/DT_CaseRules.csv) | How the police department works: the three lines, when a detective opens a case or lets it go cold, how much each extra source adds, confirming tips, the lab, warrants and searches, paperwork mistakes and street whispers. `DT_GameRules` names the row in `CaseRules`. | not used | `Stage2`, `Stage3`, `Update2` |
| [Law/DT_CaseEvidence.csv](Law/DT_CaseEvidence.csv) | Every kind of evidence: where it comes from, how strong it is and its cap, how fast it fades, lab days, and whether it needs a detective to confirm it, an open case, or a chain of custody. | not used | 15 kinds (stage 2), the seized notebook, 5 money kinds and the investigator's analysis (stage 3), 4 crew kinds (Update 2) |
| [Law/DT_CaseFeeds.csv](Law/DT_CaseFeeds.csv) | How each heat event, money signal and crew signal becomes evidence, and how much each point adds. | not used | 18 heat events (stage 2), 5 money signals (stage 3), 4 crew signals (Update 2) |
| [Law/DT_CaseWarrants.csv](Law/DT_CaseWarrants.csv) | What a judge needs to sign a search or arrest warrant, and how long one lasts. | not used | `Search`, `Arrest` (stage 2) |
| [Law/DT_CaseCharges.csv](Law/DT_CaseCharges.csv) | The charges an arrest can bring: the evidence and weight each needs, how serious it is and its bail. | not used | 5 street charges (stage 2), 3 money charges (stage 3), Conspiracy (Update 2) |
| [Law/DT_InvestigatorRules.csv](Law/DT_InvestigatorRules.csv) | The financial investigator: the money evidence that brings one in, how thin the drug evidence has to be, how long the records and the letter take, how far back the analysis looks, and what the accountant and a settlement cost. `DT_GameRules` names the row in `InvestigatorRules`. | not used | `Stage3` |
| [Crew/DT_CrewRules.csv](Crew/DT_CrewRules.csv) | How a crew works in one mode: payday and its grace, crew size, raises, theft, quitting, what makes people talk, being held, rivals' offers, and work while the boss is away. `DT_GameRules` names the row in `CrewRules`. | not used | `Update2` |
| [Crew/DT_CrewRoles.csv](Crew/DT_CrewRoles.csv) | The twelve jobs: the skill each uses, the work and hours in a shift, the wage, honest loss and theft, the chance of a mistake or a police stop, how much of the operation the job learns, and bail. | not used | 12 jobs (Update 2) |
| [Crew/DT_CrewHires.csv](Crew/DT_CrewHires.csv) | Who can be hired: people from the story by name, and kinds of person a contact introduces, with their age, skill, loyalty, nerve, reliability and honesty. | not used | 7 people, 11 kinds (Update 2) |
| [Crew/DT_CrewLoyalty.csv](Crew/DT_CrewLoyalty.csv) | What moves a worker's loyalty, and what the rest of the crew thinks of it. | not used | 18 events (Update 2) |
| [Crew/DT_CrewMistakes.csv](Crew/DT_CrewMistakes.csv) | What goes wrong on a shift: the line the player reads, the work it spoils and the heat it adds. | not used | 24 mistakes (Update 2) |
| [Road/DT_RoadRules.csv](Road/DT_RoadRules.csv) | How deliveries and traffic stops work in one mode: how near a patrol car has to be to see you, how suspicious an officer is and what adds to it, what can be smelled, how long a stop takes, and how early or late you can turn up. `DT_GameRules` names the row in `RoadRules`. | not used | `Stage3`, `Update1` |
| [Road/DT_Vehicles.csv](Road/DT_Vehicles.csv) | What the player can own and ride: what's wrong with it when you buy it, how long its tag lasts, and whether it's in your name. | not used | A bike, a private-sale car, a dealer's car (stage 3) |
| [Road/DT_CarryPlaces.csv](Road/DT_CarryPlaces.csv) | Where product and cash ride: how much fits, how quick it is at a door, how much smell gets out, and what a pat-down or a search finds. | not used | 4 places (stage 3), the compartment (Update 1) |
| [Road/DT_StopReasons.csv](Road/DT_StopReasons.csv) | Every reason an officer can have to stop you, in the order they name them: how often they act on it by day and by night, the ticket, what a repair costs, and the sign that gives it away. | not used | 8 reasons (stage 3), the checkpoint (Update 1) |
| [Road/DT_StopAnswers.csv](Road/DT_StopAnswers.csv) | What the player can say to the officer's three questions, and what it does to their suspicion. | not used | 9 answers (stage 3) |

**Progression** (the climb past the one-room demo; design in [docs/design/progression.md](../docs/design/progression.md)). Version one reads only `DT_SkillRules`. The skill model is built ahead and switched off until demo version 4 (see [the plugin's README](../Plugins/FeloniousSim/README.md#how-skills-work-in-short)); the rest is designed now and built from stage 3 on; every row has a `Release` (the roadmap stage or update that first uses it) and, where the demo loads it, a `Version`.

| File | What it holds |
| --- | --- |
| [Progression/DT_Skills.csv](Progression/DT_Skills.csv) | The 11 skills that improve by doing, what grows each one, what it gives and who teaches it. |
| [Progression/DT_SkillXp.csv](Progression/DT_SkillXp.csv) | Every source of practice: game events, recipes, study hours, lessons, teaching and the prison routines. |
| [Progression/DT_SkillMilestones.csv](Progression/DT_SkillMilestones.csv) | What each skill level gives, with the line the player reads. |
| [Progression/DT_Contacts.csv](Progression/DT_Contacts.csv) | The people who open doors or teach: how you meet them, what lessons cost and how likely they talk. |
| [Progression/DT_Unlocks.csv](Progression/DT_Unlocks.csv) | Routes to every room, car, front, crew member and path, through a person, practice, money or a milestone. |
| [Progression/DT_Rungs.csv](Progression/DT_Rungs.csv) | The ladder from the closet to the way out, with the money numbers `Tools/pacing.py` checks. |
| [Progression/DT_Pacing.csv](Progression/DT_Pacing.csv) | The two clocks and their targets for the first $1,000: Real pace, the default in every mode, and Game pace, the comparison and the 14-day demo's clock. |
| [Progression/DT_CaughtCarryover.csv](Progression/DT_CaughtCarryover.csv) | What you keep after a warning, a raid, bail, jail, prison, a new name, a new season or a new run. |
| [Progression/DT_Backgrounds.csv](Progression/DT_Backgrounds.csv) | Character creation's starting place, family money and ties (#82 to #94). |
| [Progression/DT_Traits.csv](Progression/DT_Traits.csv) | Perks and flaws (#207). |
| [Progression/DT_Titles.csv](Progression/DT_Titles.csv) | Titles others see, earned from how you work (#251). |
| [Progression/DT_TrackedStats.csv](Progression/DT_TrackedStats.csv) | The numbers the game keeps about how you play, where each one comes from in the simulation, and what's still missing ([achievements](../docs/design/achievements.md)). |
| [Progression/DT_Achievements.csv](Progression/DT_Achievements.csv) | Achievements: what earns each one, over one run or all of them, and which way of playing it rewards. |

**After an arrest** (stage 2 and later; design in [docs/design/after-the-arrest.md](../docs/design/after-the-arrest.md)). The rules in `Plugins/FeloniousSim` read all but the scenes, the routines and the trade, and nothing in the game runs them before stage 2. Every row has a `Release`, and `python3 Tools/caught.py` plays the numbers and prints how a week on bail ends.

| File | What it holds |
| --- | --- |
| [Custody/DT_CustodyRules.csv](Custody/DT_CustodyRules.csv) | The main numbers: days on bail, appointments a day, day-work pay, how bail adds up, the odds in court, strikes, court costs and late fees, when regulars come back, and prison time. One row for each row of `DT_CaseRules`, with the same name. |
| [Custody/DT_CustodyScenes.csv](Custody/DT_CustodyScenes.csv) | Every scene from the handcuffs on, in order, with its set and its minutes the first time and later. |
| [Custody/DT_PhoneCalls.csv](Custody/DT_PhoneCalls.csv) | Who the one phone call can reach, their number and what they do. |
| [Custody/DT_ReleaseRoutes.csv](Custody/DT_ReleaseRoutes.csv) | The ways out after the bail hearing and what each costs. |
| [Custody/DT_Conditions.csv](Custody/DT_Conditions.csv) | The rules, and which of bail, probation, house arrest and parole use each. |
| [Custody/DT_WeakSpots.csv](Custody/DT_WeakSpots.csv) | What a week's work can do to each kind of evidence in `DT_CaseEvidence`, and what from before the arrest helps. |
| [Custody/DT_DefenseWork.csv](Custody/DT_DefenseWork.csv) | Everything else an appointment buys, and what the judge notices by itself. |
| [Custody/DT_Lawyers.csv](Custody/DT_Lawyers.csv) | How much each lawyer has time for. |
| [Custody/DT_Deals.csv](Custody/DT_Deals.csv) | The prosecutor's offers: when they come, when they end and what they take off. |
| [Custody/DT_SentenceLadder.csv](Custody/DT_SentenceLadder.csv) | Every sentence as a rung, from dropped to fifteen years. |
| [Custody/DT_SentenceFactors.csv](Custody/DT_SentenceFactors.csv) | The rung a charge starts on, and every step up or down. |
| [Custody/DT_CustodyEvents.csv](Custody/DT_CustodyEvents.csv) | What happens during the week on bail, in county, in prison and on parole. |
| [Custody/DT_InsideRoutines.csv](Custody/DT_InsideRoutines.csv) | What to do with a block of time inside, what it pays and what it teaches. |
| [Custody/DT_InsideTrade.csv](Custody/DT_InsideTrade.csv) | What soup buys inside. |

More groups of tables join this folder from other parts of the work:

- **Plants:** `Growing/DT_PlantStrains.csv` (how each strain grows) and `Growing/DT_PlantRules.csv` (grow speed and the rules for watering, light, smell and [drying and jars](#drying-and-jars-the-growers-cut)) come with the plant simulation. `Strain` in `DT_Seeds` names the row in `DT_PlantStrains` that a seed grows into. Most rows share its name. A strain sold twice, as a feminized packet and a regular one, has two rows with one `Strain`.
- **Genetics:** `Growing/DT_GeneticsRules.csv` holds the rules of genes (how far each strain number spreads from seed to seed, males and seeded buds, clones, crossing), one row per `DT_PlantRules` row with the same name. Its row type is `PlantGeneticsRulesRow`. `VersionOne` has `bStrainGenetics` False; `Demo` and `Standard` switch it on from `Version` 4, the demo version of three strains, male plants and clones. `GrowersCut` has it on too, for seeds in the bud after broken nights, with `bTrueToType` True: every seed from a packet is female and grows and smells as the packet says. `AutoflowerYieldShare` is what flowering by age leaves of a harvest: a home-bred autoflower gives 0.35 of what its other genes promise, and a packet's numbers have that in them already. A row in `DT_Seeds` with `bMixed` True, loose or regular seed, takes its chances even there. Genetics also read `ScentFamily`, `HiddenScent` (the other smell a seed of the strain can carry, or `Any`) and `FemaleChancePercent` from `DT_Seeds`. A spread of 0.25 means plants of a strain with Stability 0 differ by about 25% (one standard deviation); a strain's own Stability narrows that. See [Plugins/FeloniousSim/README.md](../Plugins/FeloniousSim/README.md#how-strains-and-genetics-work-in-short). The plant simulation reads the lamp columns of `DT_Equipment` (`LightOutput`, `BestDistanceCm`, `BurnDistanceCm`).
- **Story:** `Story/` holds the characters, scenes and text lines, with its own notes in `Story/README.md`. A customer's row name here (`Lenny`, `Kai`, `Nadia`, `Stranger`, `Referral`, `Undercover`) is the same as their row in `Story/DT_Characters`, and their `DisplayName`, `Age` and `Version` must match it there. `DT_CaughtCast`, `DT_CaughtScenes` and `DT_CaughtLines` are what's said after an arrest, in stage 2, and `DT_CrewCast`, `DT_CrewScenes`, `DT_CrewLines` and `DT_CrewNames` are what the people you hire say, from Update 2.
- **Settings and captions:** `UI/` holds the settings screen as data: `DT_Settings` (one row per setting: its tab, limits, default, help line and where it's saved), `DT_SettingOptions` (the choices of each setting that has choices) and `DT_SoundCaptions` (the words shown for each sound that carries news, and what the room shows at the same moment). The design is in [Settings and accessibility](../docs/demo/settings-and-accessibility.md). A new setting is a new row here plus one case in `Apply Setting`.
- **Screen text:** `UI/DT_ScreenText.csv` holds the small words nobody says out loud: what a key does, why it can't right now, first-use hints, words a screen fills in ("Around 8 p.m.") and the loading tips. Each row's `Kind` says where it shows. The rules, and how long each kind may be, are in [the small words](../docs/ui/screen-text.md).
- **World:** `World/` holds the town past the one-room demo (districts, blocks, places, property, ways to travel, the rules for renting and buying, invented brands and the words on signs, first used from stage 2), with every column explained in `World/README.md`. The design and its maps are in [docs/world](../docs/world/README.md).
- **Radio:** `Radio/` holds what the two news stations can say and what makes them say it (demo version 5 and later), with every column explained in [Radio/README.md](Radio/README.md) and the design in [docs/audio/radio.md](../docs/audio/radio.md). The demo's radio lines are in `Story/DT_Barks`.
- **Phone:** `Phone/` holds how everybody writes on the phone, and every text and voicemail that isn't an order or part of a scene (demo version 3 and later), with every column explained in [Phone/README.md](Phone/README.md) and the design in [docs/story/phone.md](../docs/story/phone.md).
- **Characters:** `Character/` holds the character creator's tables (looks, parts, colors, pronouns, voices and sliders, first used in demo versions 5 and 6), with its own notes in `Character/README.md`. Its `DT_CreatorRules` has one row per preset in `DT_GameRules`, with the same row names.
- **Rivals:** `Rivals/` holds the rival crews, their moves and deals, and the rules for who holds a block (stage 3 and later), with every column explained in [Rivals/README.md](Rivals/README.md) and the design in [docs/design/rivals.md](../docs/design/rivals.md). `DT_GameRules` names the row of `DT_TurfRules` in its `RivalRules` column. The rules for the first crew are built and read the stage 3 rows; both demo presets say `None`, so nothing in the demo does. Later rows are read only by the tools so far.
- **The deputy test:** `Deputy/` holds the one-hour test after stage 2, played as the sheriff's deputy: its shifts, cards, lies, hiding places and what the judge says, with every column explained in [Deputy/README.md](Deputy/README.md) and the design in [the solo cop career](../docs/proposals/solo-cop-career.md#the-first-test-the-other-side-of-the-door). `DT_GameRules` names the row of `DT_DeputyRules` in its `DeputyRules` column, and every preset says `None`.
- **While you're away:** `Away/DT_AwayRules.csv` holds what happens to a crew's things on a community server while nobody in it is on (Update 4, switched off until then). [More below](#while-youre-away-update-4-switched-off-until-then).
- **Products:** `Products/` holds the invented product line (Update 1 and later): what each product is, who buys it and what it does to them, and how the lab makes it, with every column explained in [Products/README.md](Products/README.md) and the design in [docs/design/products.md](../docs/design/products.md). Only the tools read them so far.
- **Fronts:** `Fronts/` holds the day-to-day of a front business (stage 3 and later): customers by the hour, chores, what breaks, the regulars, the news, the investigator's visit, and first numbers for the fronts of Update 2. Every column is explained in [Fronts/README.md](Fronts/README.md) and the design is in [docs/design/fronts.md](../docs/design/fronts.md). What a front sells and costs stays in `Money/DT_FrontTypes.csv`. `DT_GameRules` names the row of `DT_FrontVisitRules` in its `FrontVisitRules` column. The laundromat's rules are built and read the stage 3 rows; both demo presets say `None`, so nothing in the demo does. Later rows are read only by the tools so far.

## Demo versions

The one-room demo is built in six versions ([docs/demo/one-room-demo.md](../docs/demo/one-room-demo.md)). Every row has a `Version` column saying which version first uses it, so the later rows can sit in the tables without getting in the way.

- `DT_GameRules` holds one row per preset. `VersionOne` is the stage 1 build and the fun check. `Phone` is `GrowersCut`'s week (the browser game's new runs) at a phone's pace: a 12-minute day (`RealMinutesPerGameDay`), a first customer who knocks two game hours after their first text (`FirstVisitHoursAfterText`, 0 for off in every other row) and 150 game minutes of waiting at the door (`DoorWaitMinutes`), which at that day length is the same 75 real seconds. Only the [browser prototype](../Tools/prototype/README.md#phone-pace) plays it, never the PC demo, and every other column has to equal `VersionOne`'s: `python3 Tools/check-data.py` stops if one differs, so a number the two share is changed in both rows ([why these three](../docs/browser/mobile-game.md#the-phones-pace)). `FullDemo` is the 14-day demo once versions 2 to 6 are built. `FullGame` is the whole game after the demo, with every later system switched on. No build uses it yet: it holds the numbers [the long game](../docs/balance/long-game.md) plays with, so tuning them never touches the demo.
- The game loads the preset's row, then only the rows of other tables whose `Version` is at or below the preset's `DemoVersion`, and the rows of the slices it lists. A slice is how one later piece comes in alone: a row's `Slice` column names it (`DT_Equipment`, `DT_Seeds`, `DT_PackageSizes`, `DT_GradePrices` and `DT_Barks` have one), and a preset's `Slices` lists it (`"GrowersCut"`, or `"GrowersCut + Another"`). One slice is on no preset's list: a run adds `Breeding` to its own list the morning after its second pot arrives, which isn't built yet (`RUN_SLICES` in `Tools/check-data.py`). A line meant only for a slice needs a `Version` of 2 or more, or version one plays it too.
- A preset with `bPriceFollowsScore` True prices by the harvest's score, point by point, instead of by grade: a regular pays their usual at Good's `AtScore` in `DT_GradePrices`, and between two grades' points the price moves in a straight line. If a bud is worth less than the price asked, and that price would have been fair for their usual, they name their price once. `GrowersCut` is the one preset that does this.
- A preset with `bDiscountTries` True lets customers push for a discount and notice a bag that's thin or fat, by the numbers in `DT_HaggleReasons`, `DT_HaggleRules` and five columns of `DT_Customers` ([the price at the door](../docs/mechanics/16-the-price-at-the-door.md)). It needs a reason and a customer who pushes in its demo version. `Phone` and `GrowersCut` have it on, for the browser game. Unreal leaves it out until it loads the haggling tables.
- A preset with `bCanOfferLess` True lets you answer an order text with a smaller bag when you're short ([offering less by text](../docs/proposals/cheap-buyer-and-offers.md#part-1-offering-less-by-text)). `TakesHalfChance` in `DT_Customers` is the chance that customer says yes to half of what they asked, and it falls in a straight line with a smaller offer. `GrowersCut` and `Phone` switch it on: the browser game's phone has the button.
- A preset with `BagsToStepUp` above 0 lets regulars go up to bigger bags from day `BiggerBagsFromDay` on: that many fair bags in a row bring the next size, up to `TopOrder` in `DT_Customers` (`None` stays on the usual), and a thin one they notice, or a bigger one they ask for and don't get, brings the size below ([regulars order bigger bags](../docs/proposals/lamps-and-gear.md#regulars-order-bigger-bags)). A bag above their usual size goes at `PriceShare` in `DT_PackageSizes` of the price a gram, yours and theirs, and their week's money covers `BagsAWeekCovered` bags of the size they're on. It is on in `GrowersCut` and `Phone`, which have the half and the ounce by their `Slice`, and 0 on every other preset: `Tools/check-data.py` stops a preset that switches it on without the sizes.
- `DT_GameRules` also holds the small numbers of a day that every build has to agree on: `SunriseHour` and `SunsetHour` for the window, `PassOutHour` (the hour after midnight when somebody still up falls asleep on the floor), `PriceStepCents` for the phone's price slider, `ProductNameMaxLength` (24; the player's own name has its own limit in `DT_CreatorRules`), `PhoneRebuzzGameMinutes` and `PhoneRebuzzTimes` for an unread text, and `BagTextDelayGameMinutes` for the text about a light or heavy bag. In `DT_Equipment`, a watering can's `PourPotSharePerSecond` is how fast it pours, and a lamp's `HangStartCm`, `HangMinCm`, `HangMaxCm` and `HangStepCm` are its chain: where it hangs on day 1, how low and high it goes, and one notch. In `DT_RecipeSteps`, `Repeats` is how many times a step asks for its move, which is the trim mini-game's 8 cuts. The browser prototype reads all of these from here.
- A preset can bring a second seed packet later in the run: `SecondStrain` (`None` for no packet), `SecondSeedCount`, the `SecondSeedsDay` and `SecondSeedsHour` it is on the door handle, and `SecondSeedsGear` for what comes with it. `GrowersCut` and `Phone` bring two Maui Wowie seeds and the timer at noon on day 3. The strain's row in `DT_Seeds` and the gear's in `DT_Equipment` have to be in play on that preset, by `Version` or by `Slice`.
- `SeedsPerEnvelope` and `EnvelopesKept` are for [your own cross](../docs/proposals/your-own-cross.md): how many ripe seeds of one harvest are kept, and how many envelopes the shelf holds. 0 in both means seeds can't be kept, as in version one. Nothing in the game reads them yet.
- In any column, 0 means "not used in this preset". For example `VersionOne` has `FrontedDebtUSD` 0, because the shady contact arrives in version 4.

Version one uses 36 rows in all: the `VersionOne` rules, the `VersionOne` grow room rules (no air, nothing that can go wrong with a plant), three regulars and how each of them knocks, three bag sizes, the Good grade, Northern Lights Auto seeds, rent and ten starter items, plus eleven crafting rows (the `VersionOne` crafting rules, four items, and the two recipes with one step each and a row that says you know them) and the `VersionOne` skill rules, which switch skill growth off. The 15 version-one rows of `DT_Soundscape` come on top and only play sound. The `Phone` row of `DT_GameRules` isn't counted, nor the row of the same name that `DT_CreatorRules` has to have for it: the PC's version one plays by neither.

## Import a table into Unreal

Do this once per table, after the plugin is switched on and the editor is built. The plugin brings every row struct version one needs; [row-structs.md](row-structs.md) says where each one lives.

1. In the Content Browser, open `Content/FeloniousActivity/Data/`.
2. Click **Import** and pick the CSV from this folder, for example `Data/Economy/DT_Customers.csv`.
3. In the window that opens, set **Import As** to **DataTable**, choose the row struct (for `DT_Customers` it is `CustomerRow`), and click **Apply**. The new asset keeps the file's name, `DT_Customers`.
4. Open the asset to check it: you should see one line per row, and no column should be all zeros or blank unless it is meant to be.
5. Click **Save All** and commit the new `.uasset` with the CSV.

| CSV | Row struct |
| --- | --- |
| `DT_GameRules` | `GameRulesRow` |
| `DT_CraftItems` | `CraftItemRow` |
| `DT_Recipes` | `RecipeRow` |
| `DT_RecipeSteps` | `RecipeStepRow` |
| `DT_RecipeLearning` | `RecipeLearningRow` |
| `DT_CraftRules` | `CraftRulesRow` |
| `DT_StashRules` | `StashRulesRow` |
| `DT_NerveRules` | `NerveRulesRow` |
| `DT_NerveEvents` | `NerveEventRow` |
| `DT_NerveBands` | `NerveBandRow` |
| `DT_SkillRules` | `SkillRulesRow` |
| `DT_Customers` | `CustomerRow` |
| `DT_PackageSizes` | `PackageSizeRow` |
| `DT_GradePrices` | `GradePriceRow` |
| `DT_Seeds` | `SeedRow` |
| `DT_Bills` | `BillRow` |
| `DT_TrustEvents` | `TrustEventRow` |
| `DT_TrustRules` | `TrustRulesRow` |
| `DT_CashRules` | `CashRulesRow` |
| `DT_BulkBuyers` | `BulkBuyerRow` |
| `DT_PreRollRules` | `PreRollRulesRow` |
| `DT_HaggleReasons` | `HaggleReasonRow` |
| `DT_HaggleRules` | `HaggleRulesRow` |
| `DT_PlantStrains` | `PlantStrainRow` |
| `DT_PlantRules` | `PlantRulesRow` |
| `DT_Equipment` | `EquipmentRow` |
| `DT_GrowSpots` | `GrowSpotRow` |
| `DT_GearWear` | `GearWearRow` |
| `DT_GrowRoomRules` | `GrowRoomRulesRow` |
| `DT_GrowProblems` | `GrowProblemRow` |
| `DT_GrowRemedies` | `GrowRemedyRow` |
| `DT_HallPeople` | `HallPersonRow` |
| `DT_HallRoutines` | `HallRoutineRow` |
| `DT_HallVisits` | `HallVisitRow` |
| `DT_HallReactions` | `HallReactionRow` |
| `DT_HeatEvents` | `HeatEventRow` |
| `DT_HeatLevels` | `HeatLevelRow` |
| `DT_HeatRules` | `HeatRulesRow` |
| `DT_Settings` | `SettingRow` |
| `DT_SettingOptions` | `SettingOptionRow` |
| `DT_SoundCaptions` | `SoundCaptionRow` |
| `DT_ScreenText` | `ScreenTextRow` |
| `DT_Soundscape` | `SoundscapeRow` |
| `DT_SoundRules` | `SoundRulesRow` |
| `DT_RefusedNames` | `RefusedNameRow` |
| `DT_Onboarding` | `OnboardingRow` |
| `DT_Characters` | `StoryCharacterRow` |
| `DT_Barks` | `BarkRow` |
| `DT_StoryScenes` | `StorySceneRow` |

**After you change a CSV:** run the check below, then right-click the table in the Content Browser and choose **Reimport**. If Unreal can't find the file (for example after cloning the repository to another folder), it asks you to pick it again.

**If you tuned numbers inside Unreal**, type the same numbers into the CSV before the next reimport overwrites them. Don't save Unreal's **Export as CSV** over a file in this folder: it rewrites every cell in Unreal's own style, and the check below stops on it.

To test a change in the editor: set `RealMinutesPerGameDay` in the `VersionOne` row to 2, reimport `DT_GameRules`, press **Play**, and the day should fly by. Set it back to 15 when you're done.

## Editing rules

- **Numbers** are plain, with a dot for decimals: `11.50`, never `$11.50`, `11,50` or `15%`. Dollars and percents are in the column names instead.
- **Every number and word cell needs a value.** Use 0 when a number isn't used and `None` when a reference points nowhere. An empty number cell would load as a silent zero.
- **True and False** for yes/no columns. Those columns start with a lowercase `b`, like `bIsUndercover`, which is how Unreal names them.
- **Row names** (first column) are one word of letters, digits and `_`, and are unique in their table. Other tables find rows by these names, so renaming one means updating every reference. Translations will find lines by them too, so once a line has shipped its row keeps its name ([why](../docs/translation/README.md#rules-for-writing-lines)).
- **Text with a comma** goes in double quotes: `"Fabric pot, 11 L"`.
- **Any editor works.** VS Code is fine. In a spreadsheet such as LibreOffice Calc (`sudo pacman -S libreoffice-fresh`), open the table cut at commas only, and save it as CSV with UTF-8 and commas: [the clicks](../docs/guides/changing-numbers.md#with-a-spreadsheet).
- **Check before you import:** `python3 Tools/check-data.py`. It reads every cell of every table and names the file, line, row and column of each mistake, with what to put instead. [Changing a number in the game](../docs/guides/changing-numbers.md) walks through a change click by click and explains its messages. `bash Tools/check-repo.sh` runs it too, and so does GitHub on every push.
- **What a column accepts** (its smallest and biggest number, its words, or the table whose rows it names) is written once, in `TABLES` in `Tools/check-data.py`. If the check refuses a value you want, ask Claude to widen that column. The game refuses what the check refuses, so both move together.
- **Adding a column or a table** means changing the CSV, its row struct (see [row-structs.md](row-structs.md) for where it lives), and its entry in `TABLES`, all in the same commit. `python3 Tools/check-structs.py` fails if `TABLES` and the struct don't match. If players read the column, it's Text (`FText`) in the struct, never String: `python3 Tools/check-text.py` checks.

## How the numbers were chosen

Numbers start from real-world figures, then get bent so the game feels right. The game wins every time it and reality disagree, and every number is meant to be retuned in the tuning week.

**Prices.** Street prices in the US averaged $7.14 a gram in states with legal dispensaries and $8.93 in states without, 2018 to 2024 ([Hebert, Joshi and Boehnke, from crowd-sourced PriceOfWeed data](https://www.researchsquare.com/article/rs-8950795/latest)). Corvale has no dispensaries and the player sells small bags, which cost more per gram, so the regulars pay $9 to $11.50 a gram. Bags get cheaper per gram as they grow: $12 for a gram, $35 for an eighth, $65 for a quarter. The grade multipliers (Shake 0.4 to Exotic 2.2) give a careful grower a clear payoff in version 4.

**Rent and bills.** Fair Market Rent for a studio in the cheaper big US cities is about $970 to $1,120 a month in HUD's 2026 figures (Louisville, Tucson, Little Rock, Birmingham, Indianapolis; [HUD Fair Market Rents](https://www.huduser.gov/portal/datasets/fmr.html)). A run-down studio rents for less: $160 a week, about $693 a month. Rent is weekly so the first rent day lands inside the first hour of play. Electricity costs 18.2 cents per kWh, the US home average that the [EIA forecasts for 2026](https://www.eia.gov/outlooks/steo/), plus 10 kWh a day of normal living.

**Gear.** Prices sit a little under 2026 retail prices for similar budget gear (100 watt LED panels for about $90 to $150, a 4-inch fan and carbon filter kit for about $68 that draws 28 watts at about 30 dB), rounded, with invented brands. `LightOutput` is the share of the light a flowering plant wants: the cheap starter lamp gives about a third, so the first upgrade feels like a real jump.

**Customers.** The three regulars cover the three buying habits (heavy, regular, occasional) and three kinds of judge: Lenny cares about weight, Kai about a fair deal, Nadia about smell and looks. Budgets let each one afford their usual order most weeks, except Lenny, whose money runs out before payday on purpose: in version 3 he asks for credit. If you hold your price at a customer's haggle limit, Lenny walks 1 time in 10, Kai 1 in 4 and Nadia 2 in 5 (`WalkAwayChanceAtLimit`): the less someone depends on you, the readier they are to leave. Just above their usual price the risk is close to nothing. Every customer is an adult, aged 26 to 58.

**Heat.** First tuned with a simple model of a 14-day run, then measured with the real plant and heat models (`bash Tools/test-sim.sh` plays 14-day runs with the demo's customers). The runs play the demo in its real order: the starter Northern Lights Auto, then the strain you picked. An unfiltered Maui Wowie second grow peaks at about 33 as it ripens on day 12 (People are talking, no patrol). The fan and carbon filter keep it near 14. Northern Lights Auto and Afghan Kush peak near 23. Two sales to the undercover buyer push heat to about 69, where patrols slow down outside; one sale stops at about 48, just short of that. An unfiltered Maui Wowie with those two sales reaches about 94, and the police knock in about six in ten of such runs. A raid needs several mistakes stacked together, so one bad call is a warning, not a game over. The tests check these as bands (for example "below People are talking"), so retuning a number only fails a test when it moves a run into another band.

**The inspection and the knock** (`DT_HeatRules`). The inspector comes two days after the notice, at 10:00. The odor limit of 3 sits between the two kinds of grow: an unfiltered Maui Wowie in late flower smells up to about 8.1 in the room, and with the fan and carbon filter it never passes about 1.6. In the 14-day demo smell alone reaches People are talking too late for a visit. One sale to the undercover buyer on day 9 brings the notice on day 10 and the inspector on day 12, while the second grow is in late flower. With the filter the room passes. An unfiltered Maui Wowie fails through a shut closet and heat reaches about 64: patrols, but not the police at the door. An open closet adds three times LandlordSmellsGrow (36) and takes it to about 88, which does bring them. When the police do knock, a clean door takes a quarter off all heat. That always drops it below the knock level in the demo, which ends that run's knocks. Staying quiet leaves heat where it was, and brings a second knock in about one in five of the runs that get a first, so the 25% and staying quiet are both worth a playtest.

A new heat event, witness (`NoticedBy`) or response (`ResponseEvent`) needs code before it does anything, so adding one is a job for Claude: its name goes into the heat model and into `HEAT_EVENTS`, `WITNESSES` or `RESPONSES` in `Tools/check-data.py`.

## Tuning checks

These are the targets from [docs/demo/one-room-demo.md](../docs/demo/one-room-demo.md) and what the simulations say about them. The first-week numbers come from the selling model's test, which plays 100 first weeks with the real plant model (`VersionOne` rules, Northern Lights Auto under the starter lamp), from planting to the morning after rent. `bash Tools/test-sim.sh` prints them again after any change to these tables.

This test's *careless* plant isn't the *careless* player of the week playthrough and the balance sweep, so their numbers differ. Here only the growing is careless: the plant still makes about 14 g, and every bag is weighed and sold well. The careless player also looks at the plant less, trims badly and rushes the scale, and harvests about 9 g.

To see what a number does before changing it, `bash Tools/balance-sweep.sh` plays the same first week with each of the main numbers moved up and down, alone and in pairs, and writes the results to [docs/balance/week-one.md](../docs/balance/week-one.md) and an interactive page. `bash Tools/balance-sweep.sh --try GrowSpeed=24 --try FirstText=4` tries one mix of numbers. The numbers it moves are listed in `Tools/balance/levers.csv`; add a row there to sweep another one. A row with `yes` under `Slider` also gets a slider in the [browser prototype](../Tools/prototype/README.md#try-a-different-number), to feel it instead of counting it.

| Target | What the numbers give |
| --- | --- |
| The first sale on day 1, and the first from your own harvest within 45 minutes | Days are 15 minutes. If you sleep at 10 p.m., each day is about 9½ minutes of play. The stash jar of Plumber's Choice in the closet (`FrontedProductGrams` 8) covers Lenny's quarter, so the first sale is his knock on the evening of day 1, about 7½ minutes in. The plant is ready late on day 4, so the first sale from your own harvest lands on day 5: about 44 minutes in if you stay up every day, about 15 if you sleep whenever there's nothing to do. The week playthrough measures both ([the proposal](../docs/proposals/opening-days.md)). |
| Stop at the first rent day or after an hour | Rent is due on day 7, about an hour in. |
| A first rent that is tight but payable | You start with $60 and rent is $160. A well-kept plant (23 g, cut the morning after it ripens) paid the rent in all 100 runs, with $104 left in a typical run when you meet hagglers halfway and $110 when you hold your price (one eviction in 100). A careless plant (14 g) paid it 66 times in 100, with about $2 left: properly tight. A neglected plant (10 g) never paid it. The careful player's margin is wider than the earlier estimate of $61, but rent is a poor lever for tightening it: at $170 the careless plant pays 0 times in 100 (it sells about three eighths, which only just covers $160), while the well-kept plant still keeps $94. Playtest before changing it. These numbers come from the selling model's own test, which has no stash jar. In the week playthrough, with the 8 g stash jar and `StartWater` 0.4, a careful player keeps about $171 and a careless one pays every time with about $69 left. |
| Lenny runs short before payday | At the starting price he buys 2.5 times a week and spends about 2 days a month wanting with no money left, the gap version 3's credit asks fill. |
| Full demo: time for a second grow, so what the first one taught pays off | `BiologySpeed` in the `Demo` row of `DT_PlantRules` is 18. A normal player cuts the first plant on day 5 or 6 and the second on day 10 to 13, depending on the strain, and sells some of it before the last night in every one of 360 runs, even after a slow start and a day's wait for the seed. 18 is the slowest speed that does: at 17 the slowest starters miss it, and at 10, the number until December 2026, nobody's second grow ripens. A careful second grow sells for $115 to $145 by the last night, against $68 for a careless first. |
| Full demo: the good ending takes effort | `MovingUpSavingsUSD` is $140, counted after day 14's rent. Normal play with no upgrades is left with about $65, and with no more than about $40 in the runs that paid both rents, so nobody playing that way reaches it. Careful play with the SP-100 lamp, Maui Wowie and the leftovers sold to Plumber is left with about $186, and all 50 of its runs reach it. It was $300 until 24 December 2026, picked with a test that left out day 14's rent: [nobody could have reached it](../docs/bug-hunt/bugs/good-ending-out-of-reach.md). |

## Equipment effects

The `Effect` column of `DT_Equipment` names one extra thing an item does, and `EffectAmount` says how strong it is.

| Effect | What it does | `EffectAmount` means |
| --- | --- | --- |
| `Airflow` | Moves air around the plant, lowering stress | 1 when on |
| `AutoLightSchedule` | Switches the lamp on a schedule by itself | 1 when on |
| `BlocksLightLeak` | Stops grow light showing through the window | Percent blocked |
| `Concealment` | Hides what's stored in it from a search | Concealment, 0 to 100, with a perfect build; the build's finish scales it down |
| `CoolingWatts` | Pulls lamp heat out of the room | Watts of heat removed |
| `CureCapacityGrams` | Holds product for curing, smell-proof | Grams it holds |
| `DoorSecurity` | Makes the door harder to force | Strength, 0 to 100 |
| `HangDrying` | Lets you hang branches to dry slowly | 1 when on |
| `PlantFood` | Feeds a pot | Not read for feeding: a capful is `FeedPerCapful` in `DT_PlantRules`, and a bottle holds `Uses` of them |
| `RevealsClimate` | Shows temperature and humidity | 1 when on |
| `RevealsPh` | Shows the water's pH | 1 when on |
| `RevealsTrichomes` | Shows ripeness up close | 1 when on |
| `ScaleStepGrams` | Sets how finely the scale reads | Grams per step |
| `SeesVisitor` | Shows who is at the door before you open it | 1 when on |
| `WaterQuality` | Improves water over tap | Quality points added |

A new effect needs code to do something, so adding one is a job for Claude, and its name gets added to `EFFECTS` in `Tools/check-data.py`.

## Crafting

Every crafting job is one recipe in `DT_Recipes` with one to four hands-on steps in `DT_RecipeSteps`. Each step ends in one number (grams on the pan, the share of clean cuts, how hard you levered), and the step scores it: 1 within `PerfectBand` of the `Target`, 0 at `Window`, and a straight line between. The steps add up to the job's finish, from 0 to 1. The full design is in the [crafting system design](https://claude.ai/artifact/9wghPWbD3Lj5Phyxz3LZoy).

- **Stations and tools are gear.** A recipe's `Station` and `Tool` are rows of `DT_Equipment`. The table (`Table`) is version one's only station.
- **Hazards are heat events.** A step that goes more than `HazardBeyond` past its target raises the `DT_HeatEvents` row named in `Hazard`. Only overdoing sets one off, never falling short.
- **Waste gives you away only in the building's bin (version 2).** `HeatIfBinned` in `DT_CraftItems` names the `DT_HeatEvents` row that one of an item raises there, or None. `TrimWaste` raises `GrowWasteInTrash`; left on the table or taken anywhere else, it raises nothing. Every one in the bin counts, so the data check refuses it on anything measured in grams or dollars.
- **Weighing is a measurement.** A `Weight` step aims at the grams the order asks for (`TargetSource` `Order`), or at the calibration weight (`Fixed`). Skill and the realism preset never stretch it, and it has no hazard.
- **Version one grows no skill.** `SkillXpScale` is 0 in the `VersionOne` row of `Progression/DT_SkillRules`; skills arrive in version 4, and the data check refuses a preset that switches them on earlier. The crafting model reads the curve from there (the row `DT_GameRules` names in `SkillRules`) and what a level does for crafting from `DT_CraftRules`.
- **Hiding spots are gear you build (version 2).** A row of `DT_Equipment` whose `Effect` is `Concealment` holds `SizeLiters`, keeps `SmellReductionPercent` of the smell in, and, built perfectly, makes a searcher miss what's inside `EffectAmount` times in 100. A rushed build is found more often. `DT_StashRules` says how much room a bag and $1,000 of loose cash take up in it: the floorboard stash holds 400 g (about 14 ounces) or about $33,000 in loose twenties. [How the stash works](../Plugins/FeloniousSim/README.md#how-the-stash-works-in-short) has the rest.
- **New work looks new (version 2).** The minute it's built, a hiding spot has only `FreshConcealmentPercent` of its concealment, and it gets the rest back evenly over `FreshDays` in-game days. Both are in `DT_StashRules`. `Age_FloorStash` takes the new look off sooner: it gives **the same stash** back, and its finish is how much came off. Put 0 in `FreshDays` to switch it off.
- **Close calls make hands shake (version 2).** `DT_NerveEvents` says how much each scare rattles the player, from 0 (calm) to 100. `Steadiness` in `DT_NerveBands` then narrows the windows of hands-on steps, such as trimming and building: 0.8 makes them a fifth smaller. It never touches a `Weight` step, so an exact bag is as easy as ever. To make a scare last longer, raise its `Jolt`, or `SettleMinutes` in `DT_NerveRules` for all of them. A row with `NerveChange` below 0 calms the player, and `python3 Tools/check-data.py` refuses one that names a product: only ordinary life calms (content rule 3). [How Nerve works](../Plugins/FeloniousSim/README.md#how-nerve-works-in-short) has the rest.
- **Cash goes into bricks (version 3).** `Band_Cash` takes $100 of loose cash and one rubber band. The cash stays in the pile, so the game must not take it out of the jar: only the band is used up. `Economy/DT_CashRules` says how much less room a neat brick takes and how much quicker it is to count, and a rushed one lies in between. The data check refuses a brick that takes as much room, or as long to count, as the same cash loose. [How cash bricks work](../Plugins/FeloniousSim/README.md#how-cash-bricks-work-in-short) has the rest.
- **Free samples (version 3).** `Bag_Sample` weighs out half a gram to give away at the door. What makes one worth giving is in two other tables: `WordOfMouth` of `LikedSample` in `Economy/DT_TrustEvents` is how much more likely that regular is to send a friend while they remember it, and its `TrustChange` and `HalfLifeDays` also decide how long until they'll take another. `SampleMinGrams` in `DT_TrustRules` is the least they'll take. The data check refuses a sample weighed out right that they would still turn down. [How regulars remember](../Plugins/FeloniousSim/README.md#how-regulars-remember-in-short-demo-version-3) has the rest.
- **The notebook remembers how you did (version 4).** It counts how often a player made each recipe, their best and their usual result, and lets them repeat one they've mastered without the hands-on steps. Its five numbers are in `DT_CraftRules`, and `NotebookVersion` is the switch. The first good one by hand can be luck; after it, `NotebookMasterMinutes` of good ones at the recipe's own `WorkMinutes` master it, so 45 makes it two plants trimmed or six bags sealed. A repeat comes out `NotebookLoss` below the usual. [How the notebook works](../Plugins/FeloniousSim/README.md#how-the-notebook-works-in-short) has the rest.
- **Shake goes into pre-rolls (version 4).** `Roll_PreRolls` turns 6 g of Shake and six papers into up to six pre-rolls, and nothing better than Shake can go in. They sell at the door for the fixed `PriceUSD` in `Economy/DT_PreRollRules`, whatever your phone's price is. The data check keeps that price above what the same Shake brings in a bag, or nobody would roll any, and below what Mids bring, or it would pay to grow bad buds on purpose. [How pre-rolls work](../Plugins/FeloniousSim/README.md#how-pre-rolls-work-in-short) has the rest.
- **The tests read these tables.** `bash Tools/test-sim.sh` weighs hundreds of bags with the real numbers and checks that a careful player hits an exact quarter in about 15 taps. If you change a grab size or a step's window, run it.

### Learning a recipe

A player can only make what they know, and they learn from the room and from people, never from a menu. `DT_RecipeLearning` has one row for each way to learn a recipe:

| `LearnedFrom` | What teaches it | What to fill in |
| --- | --- | --- |
| `Start` | Nothing: they know it from the first day of its version | `Event` and `Teacher` are None |
| `Room` | Something they find, such as the creaky board | `Event` is the `Room.` event it sends |
| `Person` | Somebody who shows them | `Teacher` is their `DT_Contacts` row, and `Event` starts with `Contact.` and that name. A line in `DT_StoryScenes` sends it |

- **A new recipe needs a row here,** in the same version, or nobody could ever make it. `python3 Tools/check-data.py` says which one is missing.
- **People here match `DT_Unlocks`.** Its People route for a recipe names the same teacher in the same version.
- **What somebody taught you, they know about you.** The game remembers which row taught each recipe.

### Cleaning the scissors (demo version 4)

Every plant you trim leaves resin on the scissors (`TrimKit` in `Growing/DT_GearWear.csv`), and sticky scissors make a clean cut harder: they narrow the `Trim` step's `PerfectBand` and `Window`, the way shaky hands do. `Clean_TrimKit` is one quick wipe that takes it off again.

- **`Life` is how many plants** until they are as sticky as they get, and `WornShare` is how much of the window is left then. They never quit (`Fails` is `None`).
- **It only costs looks.** Weight and potency stay the same, and careful hands on the worst scissors still beat casual ones on clean scissors.
- **Cleaning uses nothing up.** The same pair comes back, and `RepairsTo` 1 means a good wipe makes them as new. A lazy one helps less and never hurts.
- **Versions one to three have none of it.** Trimming there is the same as ever.

### Scales that drift (demo version 4)

A scale reads a little more with every day you use it. A bag that reads exact is then a little light, and sooner or later a regular says so. The $7 calibration weight (`Weight_Calibration`) on a clear pan sets it right: `Calibrate_Scale` for the pocket scale, `Calibrate_Jeweler` for the jeweler's.

| | Each day of use adds | At its worst | Looking at it gives it away | The first regular notices |
| --- | --- | --- | --- | --- |
| **Pocket scale** (`Scale_Pocket`) | 0.05 g | 0.4 g | 3rd day of use | 5th day of use (Lenny) |
| **Jeweler's scale** (`Scale_Jeweler`) | 0.002 g | 0.1 g | 19th day of use | Never, though bags stop being exact after about 25 days |

- **Two columns set it.** `DriftGrams` in `Growing/DT_GearWear.csv` is how far off it can get, and `Life` is how many days of use that takes. `WearsBy` `DaysUsed` counts a day once, however many bags you weigh on it, and days in the drawer don't count. The first day is free, when it's new and again after calibrating.
- **The readout never gives it away.** The scale sets itself to zero when it's empty. Looking at it does (`SignsLine`), and so does the weight: it should read 50.
- **The customer finds out, not the scale.** The bag keeps its true weight, so a light bag is a light bag. Even at its worst a bag that read right is never turned away as the wrong size.
- **Calibrating uses nothing up.** It is one step: the weight on the pan, aiming at 50 g. Buds left beside it count too, so a messy pan gives a poorer result, though never a worse scale than before.
- **Pay in care or in money.** The weight costs less than the jeweler's scale, which never needs it in a 14-day demo.
- **Versions one to three have none of it.** Scales there read true, always.

### Repairs (demo version 5)

From version 5 the clip fan, the filter fan and the outlet timer wear out. `Growing/DT_GearWear.csv` has a row for each, named after its `DT_Equipment` row. Gear without a row lasts forever, and so does all gear before its row's `Version`.

- **One condition.** Every piece runs from 1 (as new) down to 0 (worn out). `Life` is how many days of running, or uses, an average one gets, and `LifeVariation` how much one piece may differ from the next. `WornShare` is how much of its job it still does just before the end.
- **You can see it coming.** From `SignsFrom` down, looking at it gives `SignsLine`. At 0 it fails: `Stops` is a dead fan, `Sticks` is a timer that leaves the lamp on or off, whichever it was.
- **Repairs are recipes.** A `Repair` recipe takes the broken piece and some `SparePart`, and gives **the same piece** back. The game must not hand out a new one: `GearSim::Repair` sets its condition to `RepairsTo` times the finish.
- **Cheaper than new, and sooner to fail.** `python3 Tools/check-data.py` counts whole boxes of parts against the price of new gear, and refuses a `RepairsTo` so high that a lucky repair could outlast an unlucky new one.
- **Parts come from the pawn shop.** `Parts_Box` is the first row with `SoldBy` `PawnShop`. The shop isn't a place on the town map yet.
- **The lives fit a 14-day demo.** The full game will want longer ones.

### Homemade gear (demo version 5)

Two things the player can make instead of buy, each a `Build` recipe that gives an item whose `Kind` is `Built`. They cost a few dollars, work worse than the store's, and give something away.

| | Cost | What it does | What it gives away |
| --- | --- | --- | --- |
| **Foil over the window** (`Window_Foil`) | $4 | Blocks up to 90% of the light, against 100% for the $28 curtains | Every hour of daylight adds `FoilWindowHour` heat, and Doreen has something to say about it |
| **Homemade fan box** (`Exhaust_FanBox`) | About $15, then $3 a pad | Stops up to 60% of the smell, against 80% for the $70 kit | At 44 dB it is over the night limit, so it hums through the wall |

- **How well you build it stays with it.** The numbers in `DT_Equipment` are for a perfect build. The finish of the craft scales them down for as long as the piece lasts, and a new pad never makes a leaky box a better one.
- **The pad wears out and the fan doesn't.** The box's `DT_GearWear` row has `Fails` `None`: it never quits, it just stops less and less smell, down to a fifth of it after about five days. `Repair_FanBox` fits a new pad.
- **Built things are never sold.** `python3 Tools/check-data.py` wants a recipe for every `Built` row, by the version the row arrives in, and no price or shop.
- **The steps stay vague on purpose.** They say "put it together" and "close the gaps", never how a real one is made ([content rules](../docs/content-rules.md)).

## What goes wrong with a grow (demo version 4)

Three tables hold the closet's air, the nine problems and the seven remedies. What each problem looks like and what fixes it is in [what goes wrong with a grow](../docs/proposals/grow-problems.md); how the code works is in [the plugin's README](../Plugins/FeloniousSim/README.md#what-goes-wrong-with-a-grow-in-short-demo-version-4).

- **The switch.** `bGrowProblems` in `DT_GrowRoomRules`, together with the row's `Version`. With it off there is no air, no pest and no mold on the plant.
- **"From" and "Full".** `TempFromC` is where a problem starts to like it, and `TempFullC` where it likes it best. "From" can be the higher number, for something that likes it dry. Both 0 means it doesn't care.
- **Pests keep pace with plants.** The days in `DT_GrowProblems` and `DT_GrowRemedies` are for plants that grow 10 times faster than real. `ProblemSpeed` turns them into in-game days: 1.8 in `Demo` (`BiologySpeed` 18) and 0.4 in `Standard` (3.5). If you change `BiologySpeed`, move `ProblemSpeed`, `PhPerPot` and `ResidueFadePerDay` with it, and `FeedUseMultiplier` in `DT_PlantRules`. Too low and nothing ever shows before the harvest; too high and there's no time to act. A test plays the usual mistakes with two strains: the first sign has to come a day before harvest, and acting half a day after it has to save most of the plant.
- **To make it all gentler or harsher,** turn `ProblemPressure`, how well everything grows on the player's plants.
- **A damp jar gives you the night.** `JarMoldPace` slows mold in a closed jar, so a jar that smells damp goes bad after about 12 in-game hours, not 4.
- **A shape for every problem.** `ShapeSign` is one of nine shapes, and `None` isn't one of them. `ColorHelp` says what the color adds, for the artist.
- **A new remedy is a new row**, and `Item` is the gear it uses up, or `None` for work done by hand. A new problem or sign needs code.
- **A bad batch.** Below `BadBatchSafety` anyone can see that a batch is moldy. It can't be lower than `SickBelowSafety` in `DT_TrustRules`, or a batch could make people sick and look fine. A plant cut while its pot is soaked starts with `SoakedHarvestMoldDays` of mold, already from `SoakedHarvestVersion` 3.
- **Sick customers** (version 3) are in `DT_TrustRules`: how unsafe a bag has to be (`SickBelowSafety`), how long until it hits (`SickAfterHours`) and how long they stay in bed and don't order (`SickDays`).

`python3 Tools/check-data.py` refuses a problem that can't start or can't be cured, a remedy that does nothing and a closet the lamp would heat up without end.

## Drying and jars (the grower's cut)

The rules for [the grower's cut](../docs/demo/one-room-demo.md#the-growers-cut-what-makes-it-a-weed-simulator) remember how a harvest was hung, and make jarred buds sweat until their lid is lifted. Only the `GrowersCut` rows hold these numbers. The browser game plays that preset and has the drying line and the cure jars, so both switches are on: `WetMoisture` in its `DT_PlantRules` row is 0.75 (a harvest comes off wet) and `RefuseBelowSafety` is 70, which is what the numbers were measured with.

**The new `DT_PlantRules` columns.** Their days are the plant's days, like the other day columns: at `BiologySpeed` 20, 10 days on the line is 12 game hours. The other presets have numbers that leave drying and jars as they were.

- **The rail.** `RailDryingSpeed` is how fast the rail by the lamp dries, the line being 1. In `GrowersCut`, `HarshDryDays` is as long as `IdealDryDays`, so anything quicker than the line costs smoothness and smell, even for buds jarred or sold just before they're dry.
- **Touching branches.** `TouchingMoldPerDay` is how many days of mold each day brings while they're still damp, when all the branches touch. Half of them touching brings half.
- **Fat buds.** `UsualHarvestGrams` is the dry matter (the weight with the water out) of a usual harvest, whose buds take `IdealDryDays` on the line. `FatBudDrying` is how much longer a bigger harvest takes: 0.5 is half as much longer as it is bigger, and a smaller one is that much quicker.
- **The stem.** `SnapDays` is how many days past dry a bent stem still snaps, before the buds crumble.
- **The sweat.** `SweatAtSnap` is the damp still inside buds jarred at the snap, counted as how many times it can turn them soft. Wetter buds have more, and 0 means no sweat. `SweatRisePerDay` and `SweatAirPerDay` are how fast that damp reaches the surface, and how fast it leaves with the lid off, as shares a day. Lifting the lid also lets out `BurpExchange` of the surface damp at once.
- **Smell lost.** With the lid off, buds lose `LidOffAromaLossPerDay` of their smell a day. Under a closed lid, soft buds lose `SweatAromaLossPerDay` a day for each softening still inside.
- **Too damp.** `DampJarMoldPace` is how many days of mold each day brings in a closed jar that's too damp (1 in the other presets). Any jar can go back on the line, and curing starts over. `JarDryingPace` is the fastest that lifting the lid can dry a jar, the line being 1, so a jar can save a damp batch but never replace the line.

**The new `DT_GameRules` columns.**

- **Moldy bags.** A bag whose safety is below `RefuseBelowSafety` (70 once the page can show it; 0 means never) is turned down at the door and stays yours. Mold and leaf spray take safety down.
- **Plumber's branch.** `BranchGrams` is what one fresh-cut branch from Plumber weighs once dry (0 means no branch), and `BranchQuality` how well it was grown, 0 to 1.

## Money (stage 3, switched off in the demo)

The money tables belong to the stage 3 slice: one laundromat, the Cover meter and the money signals police notice, from the [economy, money and laundering design](https://claude.ai/artifact/VjzDHJ2m5LbtksPMfazeHk). They sit here, tested, and stay switched off in the one-room demo.

- **The switch.** `DT_GameRules` has a `MoneyRules` column. `None` switches money washing off; a row name of `DT_MoneyRules` switches it on. `VersionOne` and `FullDemo` say `None`, and `python3 Tools/check-data.py` refuses anything else for them. The slice will get a preset of its own.
- **Laws are rows.** Each row of `DT_MoneyLaws` is one law (`Rule`) in one place (`Jurisdiction`). The game uses the rows whose `Jurisdiction` matches the rules row and whose `bInForce` is True. To change a law in a patch, change its numbers or switch it off and add a new row; only one row per law and place may be in force. `AmountUSD`, `WindowHours` and `Percent` are 0 where a law doesn't use them. `Default` is the fictional state built on US federal rules.
- **A front's numbers.** A front's believable weekly takings are the least of what it could sell (`TypicalWeeklySalesUSD`, scaled by its opening hours and machines), what its supplies could produce (`SupplyCostPercent` of sales), and what its customers seen coming in could have paid plus `UncountedTradePercent` on top. The laundromat's sales come from the design doc; its price, machines, supplies, uncounted trade and fixed costs are tuning guesses.
- **The tests read these tables.** `bash Tools/test-sim.sh` plays the `Standard` row for months and prints a tuning readout: how much a growing laundromat can wash in its first twelve weeks and how much of it ends up clean.

A new law needs code before it does anything, so adding one is a job for Claude: its name goes into `ELaw` in `Plugins/FeloniousSim/Source/FeloniousSim/Public/Laundering/LaunderingModel.h` and into `MONEY_LAWS` in `Tools/check-data.py`.

## The case file (stage 2, switched off in the demo)

The law tables belong to stage 2, "Heat and AI cops": the case police build from evidence, from the law side design's "How police see heat" and "Evidence and building a case". They sit here, tested, and stay switched off in the one-room demo. How the case plays is in [the plugin's README](../Plugins/FeloniousSim/README.md#how-the-case-file-works-in-short).

- **The switch.** `DT_GameRules` has a `CaseRules` column. `None` switches the case file off; a row name of `DT_CaseRules` switches it on. `VersionOne` and `FullDemo` say `None`, and `python3 Tools/check-data.py` refuses anything else for them. Stage 2 will get a preset of its own that names `Stage2`.
- **Releases.** Every row has a `Release`. A row from a later release than the rules row's does nothing yet, so `Stage2` plays the street case, `Stage3` adds the money case (the money evidence, feeds and charges are `Stage3` rows) and `Update2` adds what the crew shows and tells police.
- **Strength is a score, not a percentage.** The lines are in `DT_CaseRules`: a case opens at 10, reasonable suspicion is 20, probable cause 50, beyond a reasonable doubt 85. A kind's `Strength` is what one item of it adds when police record it directly (an undercover buy adds 20, plain view 35); evidence made from heat or money gets its strength from `StrengthPerUnit` in `DT_CaseFeeds` instead, and its own `Strength` doesn't touch that. A tip, a witness, the bin and a patrol's sighting have a `Strength` too: what one is worth when a deputy goes out and gets it. Only [the deputy test](Deputy/README.md) does that, so changing those four never changes the case against you. `MaxStrength` caps what all items of a kind can add together.
- **Sources are what make a case.** Every source past the first that adds at least `SourceCountsFrom` makes the whole case count for `CorroborationPercent` more, up to `MaxCorroboratingSources`. With the starting numbers, smell complaints and tips alone top out at about 34, below probable cause; a test checks that this stays true.
- **Fading.** `FadeDays` is how long an item takes to fade to nothing, evenly, from its last report; 0 never fades (what police bought, saw or seized). Reports of one kind about one place within `MergeDays` merge into one item.
- **Charges are data only.** A new charge needs no code: name the evidence it needs, a weight (`MinGrams`, product seized and bought together) or a `MinTrackStrength`, its `Severity` from 1 to 5 and its `BailUSD`. Charges in one `Group` are one offense at different tiers, and only the most severe one the evidence carries is filed. There is no `Jurisdiction` column yet: the case file plays one fictional state until laws differ by place.
- **The tests read these tables.** `bash Tools/test-sim.sh` plays the heat model with the full demo's heat numbers for 30 to 40 days and feeds it into the `Stage2` case: a careful player never has a case opened, a smelly grow that goes quiet goes cold, a careless grow that sells to the undercover buyer is raided within 20 days, and a player who keeps the stash away from home is charged with the sales only. If a change moves one of those, the test says which.

A new kind of evidence, heat event, money signal or crew signal needs code before it does anything, so adding one is a job for Claude: its name goes into `CaseModel.h` in `Plugins/FeloniousSim/Source/FeloniousSim/Public/Case/` and into `CASE_EVIDENCE` (or `HEAT_EVENTS`, `CASE_MONEY_SIGNALS`, `CASE_CREW_SIGNALS`) in `Tools/check-data.py`.

## The crew (Update 2, switched off until then)

The crew tables belong to Update 2, "AI crew": the people who work for the player. The design is [docs/design/crew.md](../docs/design/crew.md), and how the rules use the numbers is in [the plugin's README](../Plugins/FeloniousSim/README.md#how-the-crew-works-in-short).

- **The switch.** `DT_GameRules` has a `CrewRules` column. `None` means there is no crew; a row name of `DT_CrewRules` switches it on. `VersionOne` and `FullDemo` say `None`, and `python3 Tools/check-data.py` refuses anything else for them.
- **0 to 100, and hidden.** `Loyalty`, `Nerve`, `Reliability` and `Honesty` in `DT_CrewHires` run from 0 to 100 and are never shown to the player. `Spread` is how far each new person may land from the row's numbers, so it is 0 for people from the story.
- **People and kinds of people.** A row with `bRepeats` False is one person and can be hired once. `Character` names their row in `Story/DT_Characters`, and the check wants the same name and age there. `Through` names the contact in `DT_Contacts` who introduces them.
- **Honest loss hides theft.** Each shift loses between nothing and twice `NormalLossPercent`, whoever does it. Someone who steals takes up to `SkimMaxPercent` more. The closer the two numbers are, the harder it is for a count to tell a thief from an honest worker.
- **Knowing is the risk.** `KnowsPerShift` is what a worker learns each shift, up to `KnowsMax`, from 0 to 1. It becomes the size of what they can tell police.
- **Chances are per day or per shift,** from 0 to 1, as each name says. `FlipChancePerDay` is for someone with no loyalty and no nerve; nobody in the table is that person.
- **The tests read these tables.** `bash Tools/test-sim.sh` plays years of payroll with them. A crew that is paid stays, a crew that isn't leaves, and one person talking is never probable cause. If a change moves one of those, the test says which.
- **Room for workers belongs to the place.** `CrewSlots` in `World/DT_Properties` says how many people can work at each property before it looks odd. `QuietWorkersPerPost` is only for a place without a number.

New people, mistakes and wages are data only. A new job, a new thing that moves loyalty or a new crew signal needs code, so ask Claude: the name goes into `CrewModel.h` or `CrewSignals.h` in `Plugins/FeloniousSim/Source/FeloniousSim/Public/Crew/` and into `CREW_ROLES`, `CREW_LOYALTY` or `CASE_CREW_SIGNALS` in `Tools/check-data.py`.

## While you're away (Update 4, switched off until then)

What happens to a crew's things on a community server while nobody in the crew is on. The design is [While you're away](../docs/mechanics/13-while-youre-away.md), which explains every column.

- **The switch.** The server switches the rules on only at the row's `Release`, and only where it stays on while players are away. Solo and co-op never use them: there the world stops when nobody plays.
- **Real time, not game time.** `Hours`, `Minutes`, `Seconds` and `Days` in this table are real ones, measured by the server's clock.
- **0 switches a rule off** in `PaperRaids`, `FullSearchIfSignedOnline` and `LogOffArrestSeconds`.
- **The check refuses** an `OfflineAfterMinutes` that isn't longer than `LoginGraceMinutes`, and a `DormantAfterDays` shorter than `RunWindowDays`.
- **The tests read this table.** `bash Tools/test-sim.sh` plays a crew leaving and coming back with it.

## The road (stage 3, switched off until then)

The road tables belong to stage 3, "one car": deliveries, what you ride, and what happens when police pull you over. The design is [docs/design/vehicles.md](../docs/design/vehicles.md), and how the rules use the numbers is in [the plugin's README](../Plugins/FeloniousSim/README.md#how-the-road-works-in-short).

- **The switch.** `DT_GameRules` has a `RoadRules` column. `None` means there are no deliveries, cars or stops; a row name of `DT_RoadRules` switches them on. `VersionOne` and `FullDemo` say `None`, and `python3 Tools/check-data.py` refuses anything else for them.
- **One place for each number.** A vehicle's `TravelMode` names the row of `World/DT_TravelModes` with its speed, room and plates, and its `Unlock` names the row of `Progression/DT_Unlocks` with its price. How long a customer waits is `MeetingWindowHours` in `Economy/DT_Customers`.
- **Suspicion is a percentage.** It runs from 0 to 100, and it's the chance that the officer asks to look. `SuspicionStart` is where everyone begins, and the other `Suspicion` columns and the answers add to it or take away.
- **`Liters` 0 means "whatever you travel with".** The trunk holds what the car holds, and the backpack what the `Walk` row of `DT_TravelModes` carries.
- **`SmellShare` and `SmellLimitGrams` go together.** An officer at the window notices once the grams times the share reach the limit. `SmellProofShare` is what a smell-proof bag still lets out.
- **The order of `DT_StopReasons` matters.** The officer names the first reason they act on. `Sign` is how the player could have known, so every reason needs one.
- **`ChancePerKm` is wear.** A light goes at a distance fixed when it was new, so driving further is the only thing that brings it closer.
- **The tests read these tables.** `bash Tools/test-sim.sh` plays eight weeks of deliveries on the town map. Careful drivers are left alone, ordinary ones are stopped about once in ten days, and careless ones are arrested in the second week. If a change moves one of those, the test says which.

New vehicles and answers are data only. A new place, reason, question or effect needs code, so ask Claude: the name goes into `RoadModel.h` in `Plugins/FeloniousSim/Source/FeloniousSim/Public/Road/` and into the `ROAD_` lists in `Tools/check-data.py`.

## Places to rent and buy (stage 3, switched off until then)

The house on Calder, and later a lock-up, a grow house, a stash house, a bungalow and a warehouse. The design is [Places you can hold](../docs/world/README.md#places-you-can-hold), every column is explained in [World/README.md](World/README.md), and how the rules use the numbers is in [the plugin's README](../Plugins/FeloniousSim/README.md#how-places-around-town-work-in-short).

- **The switch.** `DT_GameRules` has a `PropertyRules` column. `None` means there is only the studio; a row name of `World/DT_PropertyRules` switches the rest on. `VersionOne` and `FullDemo` say `None`, and `python3 Tools/check-data.py` refuses anything else for them.
- **A price lives in one place.** What a place costs is in `World/DT_Properties`, or in the `Progression/DT_Unlocks` row that its `Grant` names. The studio's rent is in `Economy/DT_Bills`, and a front's price in `Money/DT_FrontTypes`.
- **The rent sets the deposit.** `DepositPercent` of the money to move in comes back when you leave. The rest is rent paid ahead, so a new place always starts with a few weeks before its first bill.
- **The tests read these tables.** If a change lets somebody earn or wash money by trading houses, `bash Tools/test-sim.sh` says so.

## After an arrest (stage 2, switched off until then)

- **Try a change.** Edit a number in `Custody/`, then run `python3 Tools/caught.py`. It prints the time from handcuffs to the street, what each way out costs, how a week ends for four usual cases, and the sentence ladder. `--check` fails if a promise in the design breaks, such as a first arrest over 12 minutes, a broke player with no way out, or a choice that's never worth taking.
- **Weak spots follow the evidence.** `DT_WeakSpots` needs one row for each kind in `DT_CaseEvidence`. `KeepsShare` is how much of that evidence is left after the work, and `KeepsShareHelped` is how much when `HelpedByEvent` (a `Tag` in `Story/DT_StoryTags`) happened or `HelpedByItem` (a row of `DT_Equipment`) was in the room before the arrest. Evidence with no weak spot has 0 appointments and keeps all of its strength.
- **One step is one rung.** Sentences are rungs 0 to 10 with none missing. When two rows share a rung, the game uses the newest one the stage has that the player qualifies for: house arrest replaces the long weekend in stage 3, and time served stands in for the first-offender program when there's a record.
- **Words in braces** are filled in by the game: `{Day}` is the last day an offer is good for, `{Pays}` is the row's `PaysUSD`.
- **Phone numbers** come from 555-0100 to 555-0199, the block kept for fiction.

A new phone effect, sentence factor, place or kind of row needs code before it does anything, so adding one is a job for Claude: its name goes into the lists at the top of `Tools/check-data.py`.

## Content rules

These tables follow [docs/content-rules.md](../docs/content-rules.md):

- Strains are real: their names, parents (`Lineage`), smells and what people say they feel like (`PeopleReport`) are checked in [strains and breeding](../docs/research/cannabis-books.md#strains-and-breeding). Their row names are older, invented ones, kept so that saves still load. No seed company is named, and an effect is always "people report", never a promise.
- Brands, the city of Corvale and its power company are invented. A web search in December 2026 found no real grow-gear brand with these names.
- Every customer and every worker is 18 or over, and the check refuses a row that isn't.
- The gear numbers are tuned for the game, not taken from a grow guide, and no table gives a drug-use benefit.
- The money tables are game rules at the level the design uses: limits, rates and a front's believable takings. Nothing in them is a real-world method.
