# Felonious Sim

The game's simulation code: the plant and its strains and genetics, saving and loading, the heat that builds up around the player's home, selling and money, the people outside the door, crafting (trimming, weighing and bagging, and every later recipe), the recipe notebook for demo version 4 (how each recipe usually goes, and repeating it from your notes), the floorboard stash for demo version 2 (what fits in it, the smell it keeps in, how new it looks, and whether a search finds it), the player's Nerve for demo version 2 (close calls that make their hands shake for a while), cash banded into bricks for demo version 3 (less room, and quicker to count), pre-rolls for demo version 4 (a small fixed price for the worst buds), money washing for stage 3 (dirty and clean money, a front business, the Cover meter and the money signals police notice), the case file for stage 2 (the case police build from evidence, the warrants a judge signs, and what an arrest hands on to court), what comes after an arrest, also stage 2 (booking, the week on bail, the court morning, the sentence and what the player keeps), the skills that grow by doing for demo version 4, the crew for Update 2 (the people who work for the player), the road for stage 3 (deliveries, vehicles and traffic stops), the first rival crew for stage 3 (who else sells to your customers, and what they do about you), places around town for stage 3 (renting, buying, and losing them), and the one-hour deputy test that comes after stage 2 (one case, played from the other side of the door). It is a plugin inside the project, so it can grow on its own and be tested without opening Unreal.

<!-- One thing to a line, so that two branches which each add one don't collide. It reads as one paragraph on the page. -->
**Status:** the plant,
genetics,
save,
heat,
selling,
regulars' memory,
what plays when,
people at the door,
crafting,
recipe notebook,
stash,
Nerve,
cash bricks,
pre-rolls,
money-washing,
case file,
after-the-arrest,
skills,
gear wear,
grow room,
crew,
road,
rival,
property,
front and deputy-test code is written and tested (`bash Tools/test-sim.sh`, which says how many tests there are), a week-long playthrough plays them all together, and a playtest's log can be played again through them.
The Unreal parts (the components, the data table rows and the save subsystem) have not been built in Unreal yet, and crafting has no Unreal parts yet: its row structs are in [Data/row-structs.md](../../Data/row-structs.md), and its component comes in build weeks 10 to 12.
The plugin is switched off until build week 1, when the Unreal project first needs it, so it can't break the project before then.
Heat belongs to demo version 2 and genetics to demo version 4, so nothing in version one uses them; the economy component waits for build week 14, when the phone starts buzzing, and the people at the door for weeks 15 and 16.
Money washing belongs to the stage 3 slice and is switched off in every one-room demo preset; it has no Unreal parts yet.
The case file belongs to stage 2 and is switched off in every one-room demo preset too; its data rows are written, its component isn't.
What comes after an arrest is stage 2 as well, is switched off everywhere before it, and has no Unreal parts yet.
The stash and the trail crafting leaves behind belong to demo version 2, are switched off before then, and have no Unreal parts yet.
Cash bricks are the same for demo version 3, and pre-rolls for demo version 4.
Skills belong to demo version 4 and stage 3, are switched off before then, and have no Unreal parts yet.
The closet's air, mold and pests belong to demo version 4 and are switched off before then; their row types are written, their component isn't.
Gear wear and home repairs belong to demo version 5 (sticky trim scissors and drifting scales to version 4), are switched off before then, and have no Unreal parts yet.
The crew belongs to Update 2, is switched off everywhere before it, and has no Unreal parts yet.
The road, the first rival crew and running a front belong to stage 3, are switched off in every one-room demo preset, and have no Unreal parts yet.

## What's in it

| Part | File | What it does |
| --- | --- | --- |
| Plant model | `Source/FeloniousSim/Public/Growing/PlantModel.h` and `Private/Growing/PlantModel.cpp` | The rules of the plant in plain C++, with no Unreal code: growth stages, water, light, food, stress and health, harvest, drying, curing and the quality report card. Every in-game hour it moves the plant forward one step. |
| Data checks | `Public/Growing/PlantModelColumns.h` | Lists every number the model reads from the data tables, with a sensible range, and catches mistakes such as a comfort band that ends before it starts. |
| Data table rows | `Public/Growing/PlantDataRows.h` | The row types for the data tables `DT_PlantStrains` and `DT_PlantRules`, and the types Blueprints see. |
| Genetics model | `Public/Growing/StrainGenetics.h` and `Private/Growing/StrainGenetics.cpp` | Strains and genes in plain C++, with no Unreal code: seeds of one strain that each come out a little different, clones that copy their mother exactly, male plants, seeded buds, and crossing two plants. It turns a plant's genes into its own strain numbers for the plant model, which itself doesn't change. Demo version 4. |
| Genetics data checks and rows | `Public/Growing/StrainGeneticsColumns.h` and `Public/Growing/StrainGeneticsRows.h` | The same kind of checks for `DT_GeneticsRules`, and its row type for Unreal. |
| One air | `Public/Growing/ClosetPollen.h` and `Private/Growing/ClosetPollen.cpp` | Pollen in a closet, in plain C++: once an hour, a plant that sheds seeds every flowering female sharing its air that has no seeds yet. Demo version 4; does nothing while genetics are off. |
| Cross book | `Public/Growing/CrossBook.h` and `Private/Growing/CrossBook.cpp` | What the player bred, in plain C++: which seeds are one strain and how many generations on, the envelopes on the shelf, and the next seed out of each, always the same plant. Demo version 4; nothing calls it yet. |
| Light by place | `Public/Growing/GrowLights.h` and `Private/Growing/GrowLights.cpp` | Several pots under the same lamps, in plain C++: a plant to the side gets a share of the light, more lamps add up to full light, and a low lamp burns only the plants close to it. Right under one lamp nothing changes. Nobody uses it yet: the [lamps and gear plan](../../docs/proposals/lamps-and-gear.md) does from its step 5. |
| Places for pots and lamps | `Public/Growing/GrowSpotRow.h` | The row type of `DT_GrowSpots`: where pots stand and lamps hang in the closet and the tent. Nothing in the game reads it yet. |
| Grow room model | `Public/Growing/GrowRoom.h` and `Private/Growing/GrowRoom.cpp` | The air in the closet, in plain C++: how hot, damp and still it is, from the lamp, the fans, the door and the plants, and how fast soil and buds dry in it. Demo version 4; switched off before then. |
| Grow problems | `Public/Growing/GrowProblems.h` and `Private/Growing/GrowProblems.cpp` | Nine things that go wrong with a plant, their signs, the remedies, and how mold and pests follow a harvest into the jar. Demo version 4, except mold from a soaked pot in version 3. |
| Grow room data checks and rows | `Public/Growing/GrowRoomColumns.h` and `Public/Growing/GrowRoomRows.h` | The same kind of checks for `DT_GrowRoomRules`, `DT_GrowProblems` and `DT_GrowRemedies`, their row types for Unreal, and the signs Blueprints see. |
| Plant component | `Public/Growing/PlantGrowthComponent.h` | Goes on the pot Blueprint (`BP_Plant`). Runs the plant on the server and sends every player what the plant looks like. |
| Batch component | `Public/Growing/ProductBatchComponent.h` | Goes on whatever holds harvested buds (a drying line, a jar). Runs drying and curing, and hands out buds for bagging. |
| Saving | `Public/Saving/` and `Private/Saving/` | Saves the game as it changes and loads it back, safely, crashes included. The plain C++ part (`SaveStore.h`, `SaveSections.h`, `HeatSaveSections.h`, `ProductSaveSections.h`, `EconomySaveSections.h`, `RegularsSave.h`, `PlayerSaveSections.h`, and for the later versions `GrowRoomSaveSections.h`, `GearSaveSections.h`, `BankSaveSections.h`, `BrickSaveSections.h`, `PreRollSaveSections.h`, `CaseSaveSections.h`, `CrewSaveSections.h`, `CustodySaveSections.h`, `RoadSaveSections.h` and `RivalSaveSections.h`) is tested without Unreal; `SaveGameSubsystem.h` connects it to the game. A test and `Tools/check-saves.py` make sure no system's state is missing from the save. See [Saving.md](Saving.md). |
| Heat model | `Public/Heat/HeatModel.h` and `Private/Heat/HeatModel.cpp` | The rules of heat in plain C++, with no Unreal code: what raises suspicion (smell, light, noise, visitors, sales, the power bill and what people see), how it fades, and what each heat level sets off. Demo version 2. |
| Heat data rows | `Public/Heat/HeatDataRows.h` | The row types for `DT_HeatEvents`, `DT_HeatLevels` and `DT_HeatRules`, and the step that copies them into the heat model. |
| Selling model | `Public/Economy/EconomyModel.h` and `Private/Economy/EconomyModel.cpp` | Selling and money in plain C++, with no Unreal code: order texts, the knock at the door, your price and one round of haggling, the cash jar, weekly rent and the day's money. |
| Regulars' memory | `Public/Economy/RegularsModel.h` and `Private/Economy/RegularsModel.cpp` | Demo version 3, in plain C++: each regular's trust in you and a short diary of what you did, how memories fade, and how trust changes their orders, prices, tips, referrals, credit and lines. The selling model calls it at each step; it changes nothing until `DT_TrustRules` switches it on. Saved as section 33 (`Public/Saving/RegularsSave.h`), in the same save action as the money side. |
| Economy data rows | `Public/Core/GameRulesRow.h` and `Public/Economy/EconomyDataRows.h` | The row types for `DT_GameRules` and the economy tables, and the types Blueprints see of orders, events and the day's summary. |
| Economy component | `Public/Economy/EconomyComponent.h` | Goes on the game state. Runs selling and money on the server and sends every player the cash, the price, the open orders and what just happened. The server can ask it who is at the door at any moment. |
| People at the door | `Public/Hallway/HallwayModel.h` and `Private/Hallway/HallwayModel.cpp` | Who is in the hallway and when, in plain C++: the neighbor's day, visits that aren't orders, who may knock and who waits their turn, each person's knocks, and the signs they give when they notice something. Version one uses only the knocks and the line. |
| Customers' knocks | `Public/Hallway/HallwayEconomy.h` and `Private/Hallway/HallwayEconomy.cpp` | Turns the selling model's accepted orders into people walking down the hallway, on the selling model's own times. |
| Hallway data rows | `Public/Hallway/HallwayDataRows.h` | The row types for `DT_HallPeople`, `DT_HallRoutines`, `DT_HallVisits` and `DT_HallReactions`, and the step that copies them into the hallway model. |
| The day's own rules | `Public/Day/DayModel.h` and `Private/Day/DayModel.cpp` | What no other model owns, in plain C++: the jar of buds in the closet on the first morning, when a bag waits for the product's name, the phone buzzing again, bedtime and passing out, and which two lines the day's summary says. The browser prototype and the Unreal demo both call it. |
| Players in one room | `Public/Room/SeatModel.h` and `Private/Room/SeatModel.cpp` | Who is in the room, who holds which thing one player at a time can use, and who is asleep, in plain C++. A game alone is seat 1, and none of it changes anything. The browser game plays by it; Unreal will. |
| The day in the save | `Public/Saving/DaySaveSections.h` and `Private/Saving/DaySaveSections.cpp` | Section 3: the day's notes and the phone's light, so a game closed in the afternoon still knows about the light bag, and one closed after midnight still knows how long the player has been up. The closet door, the room's switch and the lamp's dial are in it too. |
| The phone's log | `Public/Phone/PhoneLog.h` and `Private/Phone/PhoneLog.cpp` | What the phone still shows, in plain C++: its newest texts with their read marks, each as the row of its line and the raw values that go in it, and a card for each order they are about with how it ended. It listens to the selling model's events, and `MatchOrders` makes it agree with the open orders after loading. The phone of build week 14 is built on it. |
| The phone in the save | `Public/Saving/PhoneSaveSections.h` and `Private/Saving/PhoneSaveSections.cpp` | Section 4: the phone's log, so a game closed and opened again shows the same texts, the same read marks and the same endings. |
| Crafting model | `Public/Crafting/CraftModel.h` and `Private/Crafting/CraftModel.cpp` | The rules of crafting in plain C++: a recipe's hands-on steps each score a number against a target window, add up to a finish from 0 to 1, can set off a hazard if overdone, and give practice toward a skill. Also version one's scale: handfuls, pinches and crumbs onto the pan, a reading rounded to the scale's step (plus its drift, once scales drift), and a sealed bag that keeps its true weight and the batch's report card. |
| Crafting data checks | `Public/Crafting/CraftModelColumns.h` | The same kind of checks for `DT_Recipes`, `DT_RecipeSteps` and `DT_CraftRules`, and for the skill curve the crafting model reads from `Data/Progression/DT_SkillRules`. |
| Crafting's trail | `Public/Crafting/CraftTrail.h` and `Private/Crafting/CraftTrail.cpp` | What a craft leaves behind for others to notice, in plain C++: a hazard the whole floor hears, and waste that somebody finds in the building's bin. It turns a finished craft into events and hands them to the heat model. Demo version 2; before then it adds no heat. |
| Known recipes | `Public/Crafting/RecipeLearning.h` and `Private/Crafting/RecipeLearning.cpp` | Which recipes each player knows and how they learned them, in plain C++. Version one's two are known from the start; the room and people teach the rest from demo version 2. |
| Stash model | `Public/Storage/StashModel.h` and `Private/Storage/StashModel.cpp` | The hiding spot the player builds under the floor, in plain C++: bags and cash going in and out, what still fits, how much smell it keeps in, how new the work looks, and whether a search finds it. Demo version 2; switched off before then. |
| Stash data checks | `Public/Storage/StashModelColumns.h` | The same kind of checks for `DT_StashRules`, and for the stash's own row in `DT_Equipment`. |
| Nerve model | `Public/Nerve/NerveModel.h` and `Private/Nerve/NerveModel.cpp` | How rattled the player is, in plain C++: what a close call does, how it settles over an hour and a night's sleep, and how steady it leaves their hands. Demo version 2; switched off before then. |
| Nerve data checks | `Public/Nerve/NerveModelColumns.h` | The same kind of checks for `DT_NerveRules`, `DT_NerveEvents` and `DT_NerveBands`. |
| What plays when | `Public/Audio/SoundscapeModel.h` and `Private/Audio/SoundscapeModel.cpp` | The background sounds, the music, the building's one-off noises, the knocks and the captions for sounds, in plain C++: from the hour, weather, tension step and what is open, how loud each row of `DT_Soundscape` should be and what plays now. Each PC runs its own; nothing is saved. The player that makes the noise in Unreal isn't built yet. |
| Sound data checks and rows | `Public/Audio/SoundscapeModelColumns.h` and `Public/Audio/SoundscapeRow.h` | The same kind of checks for `DT_SoundRules`, and the row types of both sound tables for Unreal. |
| Cash bricks | `Public/Economy/CashBricks.h` and `Private/Economy/CashBricks.cpp` | Cash with a rubber band around it, in plain C++: which part of a pile is banded, the room a brick takes, how long counting takes, and which bricks a payment opens. The stash reads it for its room. Demo version 3; switched off before then. |
| Cash brick data checks | `Public/Economy/CashBricksColumns.h` | The same kind of checks for `DT_CashRules`, and for the cash the `Band_Cash` recipe puts in a brick. |
| Pre-rolls | `Public/Economy/PreRolls.h` and `Private/Economy/PreRolls.cpp` | Shake rolled into something that sells, in plain C++: which buds can be rolled, how many hold together, who at the door takes how many, and the sale. Demo version 4; switched off before then. |
| Pre-roll data checks | `Public/Economy/PreRollsColumns.h` | The same kind of checks for `DT_PreRollRules`, and for the buds the `Roll_PreRolls` recipe takes. |
| Haggling | `Public/Economy/Haggle.h` and `Private/Economy/Haggle.cpp` | A customer pushing for a discount, with a reason that is true or a bluff, and the price of a bag that's thin or fat, in plain C++. It keeps nothing: each function is handed what it needs and says what the customer does. The selling model calls it where a preset's `bDiscountTries` is on, which none is yet. |
| Offering less | `Public/Economy/OfferLess.h` and `Private/Economy/OfferLess.cpp` | A smaller bag, offered by text when you're short: which sizes, what it costs, when they write back and whether they take it. It keeps nothing. The selling model asks it from `OfferLess` (`EconomyModel.h`), where `bCanOfferLess` is on, and no preset has it on yet. |
| Bigger bags | `Public/Economy/BiggerBags.h` and `Private/Economy/BiggerBags.cpp` | Regulars who go up a size after fair bags in a row, and down one after a thin bag they notice, or a bigger one they didn't get: which size they ask for, what it pays and how much money they have for it. The selling model asks it at every order, sale and payday and keeps what it has to remember in `FCustomerState::Bigger`. `BagsToStepUp` switches it on, in `GrowersCut` and `Phone`. |
| Haggling data checks | `Public/Economy/HaggleColumns.h` | The same kind of checks for `DT_HaggleReasons`, `DT_HaggleRules` and the haggling columns of `DT_Customers`. |
| Money-washing model | `Public/Laundering/LaunderingModel.h` and `Private/Laundering/LaunderingModel.cpp` | Dirty and clean money in plain C++: cash deposits and payments as the paper trail shows them, a front business whose believable takings cap how much cash it can wash, weekly books with tax and clean pay, and the Cover meter. Stage 3; switched off in the demo. |
| Money signals | `Public/Laundering/MoneySignals.h` | The facts the money model hands the case file: a big cash day, split deposits, a big cash purchase, a front's books that don't add up and a lifestyle gap. What police make of them is the case file's job. |
| Case file | `Public/Case/CaseModel.h` and `Private/Case/CaseModel.cpp` | The case the police build against the player, in plain C++: evidence items with a source, a strength, links and a chain of custody; how heat, sales to an undercover officer, searches and money signals add to it; the three lines (reasonable suspicion, probable cause, beyond a reasonable doubt); a detective who reviews it daily and asks a judge for warrants; what the player can do to weaken it; and the arrest report handed on to booking, bail and court. Also the glue that hands the money model's signals to it. Stage 2; switched off in the demo. |
| Case data rows | `Public/Case/CaseDataRows.h` | The row types for `DT_CaseRules`, `DT_CaseEvidence`, `DT_CaseFeeds`, `DT_CaseWarrants` and `DT_CaseCharges`, and the step that copies them into the case file. |
| Financial investigator | `Public/Investigator/InvestigatorModel.h` and `Private/Investigator/InvestigatorModel.cpp` | The detective who follows the money when the drug evidence is thin, in plain C++. Stage 3; switched off in the demo. [How it works](#how-the-financial-investigator-works-in-short). |
| After an arrest | `Public/Custody/CustodyModel.h` and `Private/Custody/CustodyModel.cpp` | From the handcuffs to the end of the sentence, in plain C++: booking, bail and the ways out, the week on bail with its appointments, rules and strikes, the rulings, the offers, the odds, the verdict and the ladder of sentences. It argues through the case file's own code. Stage 2; switched off before then. |
| Before an arrest | `Public/Custody/CustodyPast.h` and `Private/Custody/CustodyPast.cpp` | Reads what helps the player from the systems that already keep it: who'd speak for them, whether the rent was on time, a job on the books, a customer who owes them. |
| What an arrest takes | `Public/Custody/CaughtKeeps.h` and `Private/Custody/CaughtKeeps.cpp` | Applies `DT_CaughtCarryover` to the jar, the bags, the stash, the bank, the regulars and the crew, holds the rent and the landlords' letters while the player is inside, and pays bail and fines from whatever money there is. |
| End of a run | `Public/Progression/RunEnd.h` and `Private/Progression/RunEnd.cpp` | Whether a run is still going, finished or ended in eviction, and its result card: up to three stars for never paying the rent late, a good harvest of your own that is ready to sell, and money earned by the end of the last day, with the thresholds in `DT_RunCard`. The card is taken once, and only a later eviction replaces it. Not in the game yet, and its tally isn't saved. |
| Skill model | `Public/Progression/SkillModel.h` and `Private/Progression/SkillModel.cpp` | Eleven skills that grow by doing, in plain C++: practice from game events, recipes, study and teachers, repeats that count less, the self-taught cap, rust on Hardcore, prison routines, and what each level gives. Demo version 4 and stage 3; switched off before then. |
| Skill hooks | `Public/Progression/SkillHooks.h` and `Private/Progression/SkillHooks.cpp` | Joins the skills to the other models: practice for growing, crafting and selling, and what a level gives back (what a good grower sees coming, a harvest guess, a steadier craft, a better haggle). |
| What getting caught keeps | `Public/Progression/Carryover.h` and `Private/Progression/Carryover.cpp` | The percentages of `DT_CaughtCarryover`: what is left of cash, product, regulars and the rest after a warning, a raid, bail, jail, prison or a new start. Skills always stay. |
| Skill data checks | `Public/Progression/SkillModelColumns.h` | The same kind of checks for `DT_SkillRules`. |
| Gear model | `Public/Gear/GearModel.h` and `Private/Gear/GearModel.cpp` | How gear wears out, in plain C++: one condition per piece that running or using it wears down, signs before the end, a fan that stops or a timer that sticks, home repairs that never last as long as new, a scale that drifts until it's calibrated, and gear the player built, which is only as good as the work. Demo version 5, and the trim scissors and scales from version 4; switched off before then. |
| Gear data checks | `Public/Gear/GearModelColumns.h` | The same kind of checks for `DT_GearWear`. |
| Crew model | `Public/Crew/CrewModel.h` and `Private/Crew/CrewModel.cpp` | The people who work for the player, in plain C++: hiring, shifts, wages and raises, skill, loyalty, mistakes, theft and counting, quitting, being held and bailed out, talking, rivals' offers, a manager, and what happens while the boss is away or after they're caught. Update 2; switched off before then. |
| Crew signals | `Public/Crew/CrewSignals.h` | The facts the crew hands the case file: seen with you, arrested, talked, let it slip. Each says which players the worker has met. What police make of them is the case file's job. |
| Road model | `Public/Road/RoadModel.h` and `Private/Road/RoadModel.cpp` | Taking orders to people's doors, in plain C++: vehicles with parts that wear and a tag that runs out, deliveries with a time window, where product and cash ride, every reason an officer can have to stop the player, and the stop itself: the window, three questions, a search or a ticket. Stage 3; switched off in the demo. |
| Road and case file | `Public/Road/RoadCase.h` and `Private/Road/RoadCase.cpp` | Joins the two: what police know when they look at the player, and what a stop leaves in the file, through the case file's own search rules. |
| Road and selling | `Public/Road/RoadSales.h` and `Private/Road/RoadSales.cpp` | Joins the two for "bring it" orders: the selling model holds the order, the road holds the delivery, and the sale happens at the customer's door. |
| Rival model | `Public/Rivals/RivalModel.h` and `Private/Rivals/RivalModel.cpp` | The first rival crew, in plain C++: customers who choose between you and them, your share of each block and the notebook's words for it, the notice and the warning, three small moves with a sign the day before, and the deal to keep to your side. Stage 3; switched off in the demo. |
| Rivals and the street | `Public/Rivals/RivalStreet.h` and `Private/Rivals/RivalStreet.cpp` | Joins the crew to the rest: what each sale and visit does to your name, which regulars stop texting, and the landlord's inspection after a word from the crew. |
| Property model | `Public/Property/PropertyModel.h` and `Private/Property/PropertyModel.cpp` | Places around town, in plain C++: moving in, weekly bills, late fees and the letter with a date on it, grow rooms and labs, mortgages and selling, and what a search or a long sentence costs you. It says what each place gives you. Stage 3; switched off in the demo. |
| Property money | `Public/Property/PropertyMoney.h` and `Private/Property/PropertyMoney.cpp` | Pays for them from the jar or the bank, refuses the wrong kind of money, and tells the money-washing code, so a landlord's report reaches the case file. |
| Front model | `Public/Fronts/FrontModel.h` and `Private/Fronts/FrontModel.cpp` | Running the laundromat, in plain C++: customers by the hour, machines that break, how the place is kept and talked about, the Sunday page, the soap nobody used, what the seller is still owed, and the investigator's letter, visit and questions. It runs the money-washing model's books. Stage 3; switched off in the demo. |
| Deputy model | `Public/Deputy/DeputyModel.h` and `Private/Deputy/DeputyModel.cpp` | The one-hour deputy test, in plain C++: three shifts, two doors with a file each, legwork, a talk that can catch a lie, a judge, one search and the last page. The files, the judge and the court are the case file's own code. After stage 2; switched off everywhere. |
| While you're away | `Public/Away/AwayModel.h` and `Private/Away/AwayModel.cpp` | For Update 4's community servers, switched off until then, in plain C++: what runs while nobody in a crew is on and for how long, vacations, police with a warrant for an empty home, and the report when they're back. Only whole hours run, and a part hour carries over to the next absence. Whoever wires it in calls `Step` on every server tick. [The design](../../docs/mechanics/13-while-youre-away.md). |
| Away data checks | `Public/Away/AwayModelColumns.h` | The same kind of checks for `DT_AwayRules`. |
| Tests | `Tests/` | Each model's own tests: grows every strain for hundreds of in-game days, breeds thousands of seeds, clones and crosses, crashes the save at every byte, plays 14-day heat runs and 100 first weeks of selling, and trims and bags hundreds of times. |
| Tests inside Unreal | `Source/FeloniousSimTests/` | Tests of what the others can't see: the imported tables against their CSV files, a pot grown and harvested through its component, a pot and tray saved and loaded, and the mistakes that would make a save come back wrong. An editor-only module, left out of `FeloniousSim.uplugin` until build week 1, part 5. See [Tests inside Unreal](../../docs/guides/tests-in-unreal.md). |
| Week playthrough | `Tests/WeekPlaythroughTests.cpp` | Plays a whole first week of version one through every model at once, with five kinds of simulated player, and checks that no gram or cent goes missing between them and that saving and reloading changes nothing. It prints the week's balance numbers: when the first sale lands in real minutes, the rent, and how much of each day has nothing to do in it. |
| Demo playthrough | `Tests/DemoPlaythroughTests.cpp` | Plays all 14 days of the full demo with two grows: Plumber's ounce and his debt, both rents, the electric bill, and a second grow in each strain he sells. It checks that a normal player finishes and sells the second grow in time, that a careful second grow sells for clearly more than a careless first, and that the good ending takes effort but can be reached. |
| Whole game | `Tests/WholeGameTests.cpp` | Turns on every system of demo versions 2 to 5 at once and plays them badly and at random: two pots, the closet's air, trays, a drifting scale, the stash, cash bricks, repairs, homemade gear and customers. After everything the player does it checks that no cent, gram, brick or bag appeared or vanished, and that the same seed plays the same game. Give a new system a turn here when it is switched on. |
| Session log | `Public/Playtest/SessionLog.h` and `Private/Playtest/SessionLog.cpp` | The text file the game writes during a playtest, one line per thing that happened, with everything needed to play the session again. |
| Session replay | `Tests/SessionReplay.h` | Plays a session log again through the same models, checks that the two agree, and works out the facts for the report: `bash Tools/replay-session.sh`. |

The numbers live in CSV files at the top of the repository, never in the code. The plant reads two:

- `Data/Growing/DT_PlantStrains.csv`: one row per strain (how fast it grows, how big, how strong, how thirsty).
- `Data/Growing/DT_PlantRules.csv`: the rules of biology, one row per game mode. `VersionOne` is the first playable version (plants grow 20 times faster than real, no plant food, the harvest comes off dry). `Demo` is the full one-room demo (18 times faster, so a second grow fits in its 14 days). `Standard` is for the full game (3.5 times faster).
- `Data/Growing/DT_GeneticsRules.csv`: the rules of genes, one row per game mode with the same names. `VersionOne` has genetics off. `Demo` switches them on from demo version 4. `Standard` adds breeding on purpose. `GrowersCut` has them on from the start with `bTrueToType` on: a packet's seeds are all female, smell as the packet says and grow as the strain row says, number for number. Only loose and regular seed (`bMixed` in `DT_Seeds`) takes its chances there, spread as on `Demo` but for a smaller spread in height. (`CanTakeClone` would say yes there too; no screen offers cuttings.) Genetics also read five columns of `Data/Economy/DT_Seeds.csv`: `Strain`, `bMixed`, `ScentFamily`, `HiddenScent` and `FemaleChancePercent`. `HiddenScent` can say `Any`, which sets `bHidesAnyScent` on the strain line.
- `Data/Crafting/`: recipes, their steps, how each is learned, the items they use and make, the crafting rules (grab sizes and skill), and the room things take up in a stash and how long it looks new, described in [Data/README.md](../../Data/README.md#crafting).
- `Data/Nerve/`: what rattles the player, how it settles and what it does to their hands, described in [Data/README.md](../../Data/README.md#crafting).
- `Data/Economy/DT_CashRules.csv`: the room a brick of cash takes and how long counting takes, described in the same place.
- `Data/Economy/DT_PreRollRules.csv`: what a pre-roll sells for and how many a customer takes, described in the same place.
- `Data/Economy/DT_HaggleReasons.csv`, `DT_HaggleRules.csv` and five columns of `DT_Customers.csv`: why a customer asks for less, how a push plays out and what each person is like about it, described in [Data/row-structs.md](../../Data/row-structs.md#haggling-what-each-column-means).
- `Data/Growing/DT_GrowRoomRules.csv`, `DT_GrowProblems.csv` and `DT_GrowRemedies.csv`: the closet's air, what goes wrong in it and what the player can do, described in [Data/README.md](../../Data/README.md#what-goes-wrong-with-a-grow-demo-version-4).
- `Data/Growing/DT_GearWear.csv`: how gear wears out and how good a home repair can be, described in [Data/README.md](../../Data/README.md#repairs-demo-version-5).
- `Data/Money/`: the money rules (`DT_MoneyRules`), the laws (`DT_MoneyLaws`) and the kinds of front business (`DT_FrontTypes`), described in [Data/README.md](../../Data/README.md#money-stage-3-switched-off-in-the-demo).
- `Data/Progression/`: the skills, where practice comes from, what each level gives and what getting caught keeps, described in [Data/README.md](../../Data/README.md).
- `Data/Law/`: the case file's rules, evidence, feeds, warrants and charges, described in [Data/README.md](../../Data/README.md#the-case-file-stage-2-switched-off-in-the-demo).
- `Data/Crew/`: the crew's rules, jobs, people, loyalty and mistakes, described in [Data/README.md](../../Data/README.md#the-crew-update-2-switched-off-until-then).
- `Data/Road/`: the road's rules, vehicles, places to carry things, reasons to be stopped and what to say, described in [Data/README.md](../../Data/README.md#the-road-stage-3-switched-off-until-then).
- `Data/Rivals/`: the rival crew, where it sells, its steps, moves and deals, and the rules for shares, described in [its README](../../Data/Rivals/README.md). What a block's customers spend comes from `Data/World/DT_Blocks.csv`.
- `Data/World/DT_Properties.csv` and `DT_PropertyRules.csv`: the places, and how renting and buying them works, described in [Data/README.md](../../Data/README.md#places-to-rent-and-buy-stage-3-switched-off-until-then). The ways to get one are rows of `Data/Progression/DT_Unlocks.csv`.
- `Data/Fronts/`: how a front runs, who comes, what breaks, what turns up, the news and the visit, described in [its README](../../Data/Fronts/README.md).
- `Data/Deputy/`: the deputy test's shifts, cards, lies, hiding places and the judge's lines, described in [its README](../../Data/Deputy/README.md).

## How the plant works, in short

- **Two clocks.** Chores run on in-game time: a pot dries out in about a game day and a half whatever the grow speed. Growth runs on biological time, which is game time multiplied by `BiologySpeed`.
- **The worst condition sets the pace.** Water, food and light each get a score from 0 to 1, and the lowest one limits growth.
- **Stress, then damage.** A little out of the comfort band gives stress (slower growth, a worse report card). Far out of it costs health, which comes back slowly. At zero health the plant dies.
- **The lamp matters.** Too high: slow growth and long, thin stems. Too low: burnt leaf tips within a game day. Raising it stops the burn from spreading.
- **Broken nights.** A plant that flowers by light needs its dark hours left alone until harvest. A whole night is 12 unbroken dark hours (24 minus `FlowerTriggerLightHours`), and within 24 in-game hours of the end of each one the plant must finish the next. If it doesn't, that was a broken night, and so is every further 24 hours without one (`NightHours` keeps the count). So one lit hour anywhere in the dark, or a night cut short at either end, is one broken night; a longer night or a shorter day is none. Every night is judged at the hour it should be whole, which on 12 and 12 is when the lamp comes on, and the night a plant starts flowering in counts too. A lit hour is one with the lamp on or with the room's light let in (`FSurroundings::bRoomLight`, recorded as `RoomLightLevel`, which is too little to grow on). Broken nights fill a meter, `NightTrouble`, and good nights drain it. Three fill it for Afghan Kush and Maui Wowie and two for Bagseed, because unstable strains go sooner; on the fast `Demo` row one is enough, and on `GrowersCut` every strain takes two. While there is any trouble the look has new leaf among the buds (`bNightLeaves`). While the meter is full, buds fill at `FullNightTroubleBudGrowth` of their speed until a whole night passes, picked or not. A full meter grows male flowers, which show in the plant's look and open an in-game day later unless the player picks them off. What they do once open is under seeded buds below. Autoflowers ignore all of it. It is on for `VersionOne` too, the row the PC room's pot plays by, with the `GrowersCut` numbers: that row's plants have no genes, so there the open male flowers cost bud growth themselves (`OpenMaleFlowersBudGrowth`). For a plant that flowers by light, lamp hours past `FlowerLightHours` add nothing once it flowers, and one that is old enough but hasn't had its whole night says so with two white hairs (`bWaitingForNight`). [The design](../../docs/proposals/broken-nights.md) has the numbers and what the books say.
- **Harvest timing.** Cut early for less weight and potency, wait too long and potency fades.
- **Report card.** Potency, aroma, look, smoothness, safety and consistency make an overall score and a grade: Exotic, Loud, Good, Mids or Shake.

Version one's first plant, Northern Lights Auto under the starter lamp, is ready on game day 3.6. Kept well it weighs about 19 g on the scale, the weight the demo's prices were set for. Neglected, about 9 g.

A harvest remembers a few things about its grow. Its report card and every sealed bag carry two of them: how ripe it was cut (`CutRipeness`: 1 is anywhere in the ripe window, under 1 cut early, over 1 left standing too long) and the trouble that stressed the plant most, added up since it began to flower (`WorstTrouble`: a dry or soaked pot, hunger, burning, or too little light; `WorstTroubleStress` says how much). Too much food and a close lamp are both burning, and only the worse of the two counts. The harvest itself also knows how much light its buds got (`Light`), so weak light is only blamed when it was the light. An older save reads as not known. `Day/BudStory.h` turns all of it into what the player is told and what buyers say.

## How strains and genetics work, in short

Every strain row is the average plant of that strain. With genetics on, each plant gets its own genes and so its own numbers: a little more or less yield, potency, aroma, hardiness, height, vigor and flowering time. The plant model grows it from those numbers exactly as it grows a strain row, so the genes change growth, yield, smell and quality without the plant model changing at all.

- **Gene slots.** Each of those numbers is the average of 8 gene slots with two copies each, one from each parent. A strain's `Stability` is the share of slots where the copies match. Matching slots are the same in every plant of the strain; the others differ from seed to seed.
- **Real plants behind it.** [Strains and breeding](../../docs/research/cannabis-books.md#strains-and-breeding) checks every strain and rule here against the books and published studies, and lists what stays a game choice. [The seed types](../../docs/research/cannabis-books.md#the-seed-types) says what regular, feminized, autoflower, F1 and triploid seeds mean here.
- **Seeds differ, clones don't.** A seed pack of a stable strain grows plants that are alike; Bagseed (Stability 30) grows plants that are all different. A clone is an exact copy of its mother, so you find one great plant and keep it.
- **Consistency comes from the parents.** A parent hands on one of its two copies, so its seeds differ only where its copies differ, and by how much. `Evenness` adds that up for both parents, on the same scale as a packet's Stability. It becomes the plant's Consistency score at harvest and sets how soon broken nights bring male flowers. A first cross of Afghan Kush and Maui Wowie scores about 87, and the cross after that about 17. A test compares the score with how far real lots spread. `MatchingShare` is the other question: how true a plant breeds.
- **Males.** A seed's sex comes from the pack's `FemaleChancePercent`: feminized packs are 99% female, Bagseed half male. A male grows no buds. It shows pollen sacs from its first day of flowering but only sheds pollen a quarter of the way through (a little over a third in the demo, whose plants grow faster), which is the player's window of at least an in-game day to spot and remove it (#292).
- **Seeded buds.** Pollen reaching a flowering female makes her buds lighter and weaker and fills them with seeds. The earlier it happens, the worse. Nothing jumps the hour it happens: her buds only fill out more slowly from then on. Her seeds are crosses with that male. A female whose own male flowers opened after broken nights seeds herself the same way (`SelfSeed`), and sheds pollen for the females next to her. On the full game's numbers that costs Afghan Kush about a quarter of its weight and a fifth of its strength. Pollen a female made gives feminized seeds. **Grow a plant that has genes with `AdvancePlantHour`:** it is the plant model's hour on her own numbers and then her own pollen, in one call, so no game can forget the second half.
- **Clones and mothers.** Only a photoperiod plant kept in veg can give cuttings; autoflowers can't be mothers. A cutting roots in 10 biological days and skips most of the seedling stage. Each cutting tires the mother, cuttings from a tired mother start weaker, and she recovers with rest, so cloning in a loop doesn't give free plants.
- **Crossing.** A seed gets one copy of every slot from each parent. Two stable strains give alike seeds halfway between them; crossing those seeds again scatters the traits widely, and a few plants beat both grandparents. Inbreeding locks traits in, generation by generation, but costs vigor; a cross of two strains grows faster (hybrid vigor).
- **Autoflowering and scent.** Autoflowering is recessive: a plant needs it from both parents. One that has it stays small: it gives `AutoflowerYieldShare` (0.35) of the harvest its other genes would give, so no line you breed gets a big harvest without dark nights. Scent family is one gene, and the more dominant family shows: fruity-herbal is the least dominant, so it hides in a cross and comes back in a quarter of the next one. That makes a fruity Bagseed plant a rare find. Every unsettled seed of a strain can also carry the scent of the strain's other side (`HiddenScent` in `DT_Seeds`), and no other: about one Northern Lights Auto in 16 comes up fruity and one Afghan Kush in 13 peppery-citrus, while every Maui Wowie is fruity, because a strain that shows a hidden trait has nothing else to pass on. Bagseed's other side is `Any`.
- **Making feminized seeds waits for Update 1.** A simple cross, a male and a female in the same closet, joins the browser demo after week two ([step B7](../../docs/browser/mobile-game.md#the-slices)) and needs no switch. Spraying a female so she makes pollen for feminized seeds needs `bPlayerBreeding`, which only the full game's `Standard` row has.

- **The cross book.** `CrossBook.h` keeps track of what the player bred, by [rules 8 to 11 of your own cross](../../docs/proposals/your-own-cross.md). The same two strains are the same cross whichever was the mother, two plants of one cross give that cross a generation on (F2, F3), and any other pair is a new one. Ten ripe seeds of a harvest go in an envelope, the shelf holds three, and a fourth asks which one to tip out (`SeedsPerEnvelope` and `EnvelopesKept` in `DT_GameRules`). Every seed is settled when the pollen lands, so reloading never rolls it again. Its tests are `Tests/CrossBookTests.cpp` and `Tests/CrossBookSaveTests.cpp`.

With the demo numbers, seeds average to their strain row: Maui Wowie yields about 95 g ± 13 g (one standard deviation) at full potential, Afghan Kush 75 g ± 8 g and Bagseed 45 g ± 9 g. Twelve Bagseed females grown with the same care under a full lamp weighed from 28 g to 62 g dry. A cross of two fully stable strains varies only by each seed's own luck (about 3%); the next generation spreads about four times as far.

**Version one is unchanged.** Its `VersionOne` row has genetics off, and with genetics off a seed is exactly its strain row, female, and grows the very same plant, number for number, every hour: a test checks this for every strain. The `Demo` and `Standard` rows have `Version` 4, so a build of demo versions 1 to 3 can't switch genetics on, and a build that finds no genetics row has them off.

**In Unreal (demo version 4).** Nothing calls the genetics yet. When version 4 starts, the plant component keeps an `FPlantGenes` next to its plant, gets it from `SeedFromStrain` (or `TakeClone`, or `SeedFromSeededPlant`), and passes `Express(Genes, Rules)` to the plant model in place of the strain row, again after a cutting or pollen. The genes are plain numbers, so the save system can store them as they are; that is added to the save format with version 4. Beside the genes it keeps an `FPlantLine` from `CrossBook.h`, whose first lines say when to call what.

## What goes wrong with a grow, in short (demo version 4)

This is demo version 4 work, built ahead and switched off. The design page is [what goes wrong with a grow](../../docs/proposals/grow-problems.md), with the nine problems and what fixes each. The code is `GrowRoom.h` (the air) and `GrowProblems.h` (everything that lives in it).

- **The air, once an hour.** The lamp and the gear warm the closet, plants make it damp, and the door, the gaps and an exhaust fan carry both away. When the lamp goes off the closet cools and the same air is suddenly much damper: 62% with the starter lamp on, 86% three hours after it goes off. That is when mold starts.
- **No dice.** Every problem has a cause the player can find. Mites like it hot and dry, mold likes damp, still air, gnats and root rot like soil that never dries, and tap water slowly turns the soil until the roots can't feed.
- **Pests and mold are alive.** They grow slowly, then fast, spread to the room, and wait there for the next plant until somebody cleans.
- **A shape for every problem.** `SignsOf` gives nine shapes from 0 to 1, such as curled tips, webs or a sunken bud with fuzz. The server keeps the real numbers and sends a sign only once it can be seen. A loupe finds pests and mold earlier (`CanFind`).
- **Remedies are rows.** `UseRemedy` reads a row of `DT_GrowRemedies`. Leaf spray is the strongest and has to wear off before harvest. Cutting out rot only pays if the closet is aired as well.
- **Into the jar.** `HarvestFromRoom` lets mold, mites and spray come along, `AdvanceBatchInRoom` dries the buds in the closet's own air, `PickOver` throws the moldy buds away, and `JarSmellsDamp` warns before a jar goes bad.
- **Opening a jar takes time to help.** `Burp` lets damp air out, but however often it is called the buds stay at least as damp as if they had hung on the line for as long as they've been in the jar. A jar closed a little too soon is saved by opening it an hour or two later; one filled straight from the plant molds before it is ready.

What the tests measured with the demo numbers: a careful grower with an $18 clip fan, who leaves the closet open at night, sees nothing go wrong with any strain (the bigger ones also need filtered water). A shut, still closet watered every morning gives an 11 g Northern Lights Auto with a safety of 16 that makes people sick, worth about $62 once the moldy buds are thrown away. A careful second grow in the same closet sells for about $146, and a careful Maui Wowie for about $317. An exhaust that dies in early flower costs 30% to 40% of the harvest. With every usual mistake, planted at any hour, the first sign comes at least 16 hours before harvest, and acting half a day after it saves at least two thirds of the plant. The biggest lamp brings mites on purpose: the design page says why. That holds because `ProblemSpeed` moves with `BiologySpeed`: [Data/README.md](../../Data/README.md#what-goes-wrong-with-a-grow-demo-version-4) says which numbers go together.

**Earlier versions are unchanged.** A fingerprint of every plant and batch number was taken before this code was written, and a test checks it still matches. Version 3 gets one small thing: a plant cut while its pot is soaked gives a moldy batch, so the bad batch scene can happen.

**In Unreal (demo version 4).** Nothing calls it yet. The closet gets a component that owns an `FGrowRoom` and calls `AdvanceGrowRoom` once an hour with its pots, in place of each pot running itself. Four things for whoever builds it:

- **Fans that wear out.** Multiply each fan's `Airflow` and `CoolingWatts` by `GearSim::EffectShare`, and set `bLampOn` from `GearSim::OutletOn`. A test does exactly that: in version 5 a dead clip fan brings mold into a shut closet, and repairing it in time keeps most of it out.
- **Skills arrive in the same version.** Use `SkillSim::LookAheadInRoom` in place of `LookAhead`, or a hot, dry closet's warning comes hours too late, and give `PracticePlantHour` the plant's troubles from before and after the hour, so curing a pest counts as practice.
- **Events for the dialogue.** Send `Grow.Trouble.` plus the row name for each bit in `Appeared`, and `Grow.Plant.Recovered` once a plant's last sign is cured. Send `Product.Batch.Bad` the first time `IsBadBatch` is true, `Cure.Jar.Damp` the first time `JarSmellsDamp` is, and `Cure.Jar.Opened` when the player opens a jar.
- **Clients only get `FPlantSigns`,** never `FPlantTroubles`.

## How heat works, in short

Heat is version 2 of the one-room demo, "Someone is watching". Its goal: a player who gets caught can say what gave them away.

- **Marks that fade.** Each time somebody notices something, a mark goes on a list: what it was, how much heat it added and when. A sale at the door adds 1.5 and is forgotten in 3 days; a sale to the undercover buyer adds 25 and takes 30 days, because it is in a case file. Heat is the sum of what is left of every mark, so the list itself is the "what gave you away" screen.
- **Hourly leaks.** Every in-game hour the grow's smell in the hallway adds heat (the plant model reports the smell, and the closet door, a carbon filter or a jar each cut it). At night, a lit grow seen through the window and machines louder than the night limit add heat too. By day, foil over the window does (demo version 5). Sound adds up the way it does in real life: two 35 dB fans make 38 dB, not 70.
- **The door.** Every handover adds a little, a late-night visit and a new face add more, and too many visitors in one day add more again.
- **Crafting.** A step pushed too far is heard through the wall, and trim in the building's bin gets found. [Crafting's trail](#how-crafting-works-in-short) hands both over.
- **Levels and responses.** Heat sits in a level from `DT_HeatLevels`: Calm, Noticed, People are talking, Watched, Police at the door, Raided. Every morning the level can set off one thing for the day: the neighbor's comment, the inspection notice, a patrol car slowing down, a knock, the warning ending. At most one a day, and a warning can't be skipped: if heat jumps straight to the knock level, the inspection notice still comes first, and the knock can only come on a later day.
- **The inspection.** The inspection notice announces an inspection for two days later at 10:00 (`DT_HeatRules`), and the date is kept in the heat state so a save keeps it. When the inspector knocks, the game plays the visit and tells the model two things: could the inspector see the grow, and how strong is the smell in the room. A grow in sight is found (`GrowSeen`). Otherwise a room at or above the odor limit fails (`Failed`), and anything less passes (`Passed`). Smell adds landlord heat in proportion, so even a pass with a faint smell adds a little, and a grow in sight adds three times as much as a failed smell test.
- **The knock.** A knock gives the player 30 real seconds to hide (`KnockHideSeconds`; the game times it). Then the model takes two answers: did the door open, and was anything in sight. Staying quiet changes nothing, and the deputy leaves a card (`Ignored`). Opening on a clean room takes a quarter off all heat, every cause by the same share (`Passed`). Opening with anything in sight ends the run (`Caught`).
- **For the dialogue.** The game can ask for the first time each cause was noticed (`NoticedMask`, for `Heat.Noticed.` events), the biggest causes overall (`TopCauses`, for the deputy and the end card) and the biggest causes one witness noticed (`TopCausesNoticedBy`, for the neighbor's comment).
- **The day's summary.** The model keeps the day's log: the heat the day started with at midnight, what each cause added since, and the morning's visitors and close calls. When midnight passes, the hour report hands over the log of the day that ended (`bDayEnded`, `Yesterday`), so heat added in the hours slept counts in the next day's summary and none is left out. It also keeps a run-long total per cause for the ending.
- **Saved and repeatable.** The heat state is plain data, its random rolls come from a stream stored inside it, so a save can't re-roll a patrol, and the same seed with the same play gives the same run. The game hands the run's one seed to every system, and heat, the case file, selling, the regulars' memory, the road and the rival crew each make a stream of their own from it, so one system's luck never follows another's.

What the tuning tests measured with the real plants and the demo's customers over 14 days, with the starter Northern Lights Auto first and the strain in question as the second grow: an unfiltered Maui Wowie peaks at about 33 (People are talking, no patrol), the fan and carbon filter keep it near 14, and Northern Lights Auto and Afghan Kush peak near 23. Two sales to the undercover buyer reach about 69 (patrols); an unfiltered Maui Wowie plus those two sales reaches about 94, and the police knock in about six in ten of those runs. A raid at 100 needs more mistakes still. One undercover sale brings the inspector on day 12, while the second grow flowers: with the filter the room passes, an unfiltered Maui Wowie fails through a shut closet and heat reaches about 64, which brings patrols, and an open closet takes it to about 88. After a clean door, heat stays below the knock level for the rest of the demo; staying quiet brings a second knock in about one run in five.

### Heat in Unreal (demo version 2)

Only the data rows are written. The heat component comes when version 2 starts, because it hangs off things that don't exist yet: the game clock (build week 4), the shared event list and the selling code. It will hold the heat on the server, tick once per in-game hour (once for each hour skipped by sleeping, in order), take the plant's `On Smell` event and the gear in the room, hear the economy's `VisitorArrived` and `SaleCompleted` events, and turn each day's response into a Blueprint event the level can play. The dialogue listens for these event names (see "How heat plays" in `Data/Story/README.md`): `Heat.Noticed.` plus a `DT_HeatEvents` row the first time it adds heat, `Building.Inspection.Announced` with the notice, `Visitor.Arrived.Inspector` when the report says `bInspectionNow`, then `Building.Inspection.Passed`, `Failed` or `GrowSeen` from `ResolveInspection`, `Heat.Knock.Police` for a knock, then `Heat.Knock.Ignored`, `Heat.Knock.Passed` or `Demo.Ending.Caught` from `ResolveKnock`, and `Heat.Raid.Started` for the warning ending.

## How selling works, in short

The selling model reads `Data/Core/DT_GameRules.csv` (the `VersionOne` row) and `Data/Economy/`: `DT_Customers`, `DT_PackageSizes`, `DT_GradePrices` and `DT_Bills`. It plays features 11 to 16 of [the demo plan](../../docs/demo/one-room-demo.md).

- **Time and money.** Time is whole in-game minutes, with minute 0 at midnight starting day 1, the same count the save and heat systems use. Money is whole cents, and cash changes hands in whole dollars, so it never drifts.
- **Wanting to buy.** Each regular's wish to buy grows at their `OrdersPerWeek`, from their `FirstDay`. When it is full, and their budget covers their usual bag, they text an order during the day (`OrderTextFirstHour` to `VisitFirstHour`) for a knock on the hour that evening. A regular's very first text comes earlier in the day, before `FirstTextBeforeHour` (0 switches that off). Payday refills the budget.
- **The phone.** Accept and they come; decline and they try again tomorrow. An order nobody answers expires at its visit time.
- **The door.** They wait `DoorWaitMinutes`, and if nobody opens they leave and text you about it (`NoAnswer`). Open the door and they know you're in: leave them standing there after that and they go home without a text. Hand over a bag: at or below their usual price per gram they pay; up to their haggle limit they make one counter-offer; above it they walk. Hold your price and they may walk, more likely the closer you are to their limit (`WalkAwayChanceAtLimit`); meet in the middle and they pay. A bag that looks like a smaller size is refused; one a little light gets a grumble but is paid.
- **One offer at a time.** While a customer is still thinking over a counter-offer, offering a bag to another returns `AnswerFirst` and changes nothing. The model remembers a bag by its numbers, so one bag could otherwise be paid for twice.
- **The jar and rent.** Sales go into the jar. The phone reminds you the morning before rent, and rent comes out when its day ends. If the jar is short the run ends with an eviction (`EvictionDaysLate` 0 in version one).
- **Lines.** Every event names the situation in `Data/Story/DT_Barks.csv` to pick a line from, such as `Haggle` or `Thanks`.
- **Same seed, same week.** One random stream drives who texts when and who walks, and it is saved, so loading a save can't re-roll a customer walking away. Ticking the clock every minute, every hour or jumping a whole night gives exactly the same result.

## How regulars remember, in short (demo version 3)

Version 3's test is "a regular acts differently on day 5 because of day 2". The memory code reads `Data/Economy/DT_TrustRules.csv` (one row, `Demo`) and `DT_TrustEvents.csv` (one row per thing a regular can remember), plus the memory columns of `DT_Customers`. It is off unless the `Demo` row's Version is at or below the game's demo version, and while it is off, versions 1 and 2 play event for event as they did before it existed: a test plays 40 runs of 21 days of version one and checks a fingerprint of every event against one taken before the memory code was written.

- **Trust.** Each regular starts at their `StartingTrust` (0 to 100). At that trust they behave exactly as their `DT_Customers` row says. Higher or lower, trust moves them in a straight line toward the `AtZeroTrust` or `AtFullTrust` numbers of `DT_TrustRules`.
- **What they remember.** A fair or light or generous bag; opening the door on time (`OnTimeMinutes`), late, or not at all; being sent away; answering an order slowly (`ReplyWithinMinutes`) or never; paying more or less per gram than last time, and getting a better or worse grade; being given credit, or refused it. Each is a row of `DT_TrustEvents`: it changes trust by `TrustChange` once, the moment it happens, and goes in the regular's diary.
- **Fading.** A memory starts as vivid as its trust change and halves every `HalfLifeDays` in-game days. Fainter than `ForgetBelow` and it's forgotten, though the trust it changed stays changed. The diary holds `MaxMemories`; when it's full the faintest goes.
- **What they say.** While a memory is at least `LineMinStrength` vivid, it picks their next order text (`OrderLine`, such as `OrderAfterLightBag`) and their next hello at the door (`DoorLine`), in their own voice from `DT_Barks`. The same memory comes up again on the same channel at most every `LineCooldownDays`. Credit only comes up while they still owe it. The event still carries the usual line, for a regular who has no line for the memory.
- **How they feel.** More than `WaryBelowStart` trust points under their own `StartingTrust`, every line a regular says carries the trust level Wary; more than `LoyalAboveStart` over it, Loyal (8 points each in the version 3 tables). The game looks for the `DT_Barks` situation with `_Wary` or `_Loyal` added, such as `Order_Wary`, and falls back to the plain one. A memory line also carries the memory's number for the line to say: the bag's grams, the minutes they waited or the price per gram.
- **Orders.** Trust scales how often they want to buy (`OrdersAtZeroTrust` to `OrdersAtFullTrust`). Below `StopsOrderingBelowTrust` they stop texting, after one last text (`StopsTexting`) the moment their trust falls past it, and a text already planned for that day doesn't come. If trust climbs back and falls again, they say goodbye again.
- **Prices.** Trust scales what they pay without haggling and their haggle limit (`PayAtZeroTrust` to `PayAtFullTrust`), and how likely they walk if you hold your price (`WalkAwayAtZeroTrust` to `WalkAwayAtFullTrust`).
- **The door.** Left knocking `WaitingTextMinutes`, they text from outside (`Waiting`); if nobody opens they give up with a `GaveUp` text, in place of `NoAnswer`, and remember the missed meeting.
- **Credit.** Short of money, a regular with `AsksForCreditChance` and at least `CreditFromTrust` trust may ask to pay later, at most once a week. Accept and the bag goes on the book: no cash, the day's summary shows it as credit given. They pay it back from their next cash sale, before anything else.
- **Tips.** From `TipFromTrust`, a sale can come with a tip, more often the more they trust you (up to `TipChanceAtFullTrust` at 100): `TipPercent` of the price, in whole dollars, at least $1, and never more than they have left.
- **Friends.** A regular at `ReferralFromTrust` or above can send the friend whose row names them in `ReferredBy` (Nadia sends Wren, Kai sends Tobes), with their `ReferralChancePerWeek` scaled by trust and by the word of mouth of what they remember. The friend can text from the next day, and starts with a share (`ReferralTrustShare`) of the trust the regular gained or lost with you. Before being sent, a friend never texts. A story scene can send the friend at once with `IntroduceFriend` (Kai's plus-one scene sending Tobes): the same as a rolled referral, but the `Referred` event has no line, because the scene has its own words.
- **Its own dice.** Memory rolls its own random stream, so switching it on never moves version one's rolls, and it is saved with the regulars, so a reload can't re-roll a tip.
- **Bad bags.** Every bag carries its Safety to the sale. Below `SickBelowSafety` the buyer gets sick `SickAfterHours` later: they send their `BadBatch` text, cancel an order they had open, remember `SoldBadBatch`, add the `CustomerSick` heat event (from version 2's heat, when it's on) and don't order for `SickDays`. When it will hit is saved, so a reload can't undo it. The undercover buyer never gets sick: his bag goes into an evidence bag.
- **Free samples** (crafting idea C21). `GiveSample` hands half a gram to whoever is at the door, for nothing. They try it at home, off screen, and `SampleAfterHours` later they remember it. At least as good as the last bag they bought is `LikedSample`: a little trust, a thank-you in their next text (`OrderAfterSample`) and, for as long as they remember it, better odds that their next purchase brings a friend. Worse is `DislikedSample`, which costs a little trust and brings nobody. They take no other until they've forgotten the last one: about 10 days if they liked it, 4 if they didn't. Nobody takes one either while something of yours is about to make them sick, or while they remember that it did (a bad batch is remembered about 75 days with today's `DT_TrustEvents`). A moldy sample makes them sick like a moldy bag. The undercover buyer takes as many as you offer and never says what he thought of them, which is one of his tells. Giving one rolls no dice, and what's still in somebody's pocket is saved.
- **For other systems.** `RecordTrustEvent` lets another system add a memory.

What the tests measured on the version 3 tables: a 1 g light bag for Lenny on day 2 makes his next text, on day 4, bring it up, and the two runs play differently for him from then on. A light bag colors lines for about 12 days and is forgotten after 20. Over 10 four-week runs Nadia texts 60 times at trust 90, 40 at her starting 40 and 30 at 15. Holding $13 a gram, a trusting Nadia walks 11 times in 300 and a wary one 120. A steady player who is never late and bags exactly sees about one tip a run, in weeks 3 and 4, once trust has built up. The same player hears Kai's loyal lines from day 11 and once-a-week Nadia's from day 16, and a newcomer like Tobes starts with his usual lines.

**What a free sample is worth.** The same steady player, 200 runs with and without a sample for everybody who will take one:

| | No samples | Samples |
| --- | --- | --- |
| Kai has sent Tobes by day 14 | 48% | 59% |
| Nadia has sent Wren by day 14 | 0% | 31% |
| Cash in the jar on day 14 | $487 | $519 |
| Cash in the jar on day 28 | $989 | $1,097 |

The six samples given by day 14 are three grams, worth about $30, so they have only just paid for themselves by then, and they pay off in the second half of the month. Nadia is the big change: she starts out too careful to send anybody (`ReferralFromTrust`), and a good sample is part of what wins her over.

**Samples in Unreal (demo version 3).** Nothing calls them yet. For whoever wires it in: make one with the `Bag_Sample` recipe and `SealBag`, with the recipe's own `Target` as the target grams, and hand it over through `BagForSale`. Take it away from the player only when the answer is `Taken`. Handing one to the undercover buyer is a handover like any other, so report it to the heat model with `RecordSale`.

### Where the "regulars keep a diary" page would take this

[Mechanics page 7](../../docs/mechanics/07-regulars-keep-a-diary.md) isn't kept or cut yet. This is the plain version the demo plan needs, built so the page's ideas slot in without changing saves:

- **How much each regular cares** about each kind of memory (Nadia about weight and time, Lenny about credit): a per-regular multiplier on `TrustChange` and the line threshold, as a new `DT_Customers` column or a small table.
- **MadeItRight:** an exact bag after a light one could weaken the light-bag memory instead of only adding a fair one, so a regular stops bringing it up once you've made up for it.
- **Grudge floors:** a missed meeting or a bad batch could set a trust ceiling that only fades with the memory.
- **Story tags from memories:** a `Remembered` event already goes out for each memory; the story system could set a tag from it for later scenes.
- **Memories through word of mouth:** a friend sent by a regular could start with a faded copy of the referrer's strongest memories, not only a share of their trust.
- **Plus-ones (#295):** Kai bringing Tobes along to the door, instead of only sending him.
- `MeetingWindowHours` in `DT_Customers` waits for the meeting-window idea (#101); today the door wait is `DoorWaitMinutes` for everyone.

## How the people at the door work, in short

The hallway model reads the four tables in `Data/Hallway/`. What each person does and how to build it in Unreal is in [the people outside the door](../../docs/demo/people-at-the-door.md); its [planner section](../../docs/demo/people-at-the-door.md#the-planner-for-whoever-writes-the-code) lists every call.

- **It keeps no state.** Every time is worked out from the run's seed, the day and the row's name, so there is nothing to save and a reload gives the same day.
- **The selling model stays in charge of customers.** It decides when they knock and when they give up. This only adds the walk before the knock, the knocks after it and the line at the door, and it never rolls the selling model's dice.
- **One at a time.** First come, first served. The next person waits without knocking, in the hallway or on the stairs. While police are on the floor, everyone else goes back to the stairs, except someone whose own sign for a deputy (a `Police` row in `DT_HallReactions`) is something to be seen doing.
- **Visits have causes.** A heat response, a rent day, a story day, a burst pipe or another visit sets one off, and `PlanVisits` says who comes and at what minute.
- **Signs show heat, never add it.** A sign has a threshold that matches the rule it stands for, such as the inspector's pen and the smell that fails the inspection. `python3 Tools/check-data.py` fails if one moves without the other.

The tests play it beside the selling model for sixty days each of version one and the full demo, and refuse tables that send someone to your door while they're out, or put one person in two places at once.

## How a day in the room works, in short

`Day/DayModel.h` holds the rules of a day that belong to no other model. The browser prototype had them first, in its own code. They moved here so the Unreal demo doesn't have to write them a second time, and so the two can't drift apart: the prototype now calls these same functions.

- **The jar on the first morning.** `StartingJar` grows the starter strain the way a careful grower would, cuts it, and scales the buds to `FrontedProductGrams` from `DT_GameRules` (8 g in version one). Same strain and rules as the player's own plant, so it sells the same.
- **The name on the label.** A bag carries its strain's own name (`NameOnBag`), and bags from the jar keep the jar's. The player names only what they bred: `WaitsForName` says when sealing a bag has to wait for that, the first bag of a cross of their own. Whether a typed name is allowed is a different check.
- **The phone buzzing again.** A text nobody looked at buzzes again every `PhoneRebuzzGameMinutes`, `PhoneRebuzzTimes` times, then gives up. It is quiet while the player sleeps and buzzes when they wake or open a save. Picking the phone up stops it.
- **Bedtime and passing out.** `PassesOut` says when a player who is still up falls asleep where they stand: `PassOutHour` in the night after the day they woke on. `NextMorning` is when a sleep ends, and `SleepUntil` plays the night an hour at a time, stopping if the run ends on the way.
- **The summary's two lines.** `TakePlantLine` picks the plant's line at bedtime, most urgent first: it died, the pot is empty, it's ready, burned, soggy, thirsty, stretching. `MoneyLine` picks the money's line in the morning: passed out, rent tomorrow, rent paid, a light bag, a good day, the first day, no sales. Each is a `Situation` of `DT_Barks`, and a test checks that every one has words there.
- **In the save.** The day's notes and the phone's light are section 3 (`Saving/DaySaveSections.h`); its texts are section 4 (`Saving/PhoneSaveSections.h`). A save from before that section gets `DayWhenMissing`, awake since the day its clock says, and `DayFitsClock` checks a loaded day against the clock: not after today, and not so old that the player would have passed out already. The browser prototype keeps its own save, which holds the same notes as before; it keeps only the phone's light, so it starts a fresh round of buzzes after a load (`WokeUp`).
- **The debug room.** `LookLines` gives `fa.Look` the hour, when the player passes out, the phone, and the plant line a summary would say right now.

What the tests measured with version one's tables: a careful grow hears nothing until "ready" on night 4, an unwatered plant is called thirsty on the first night and dies on the third, a lamp hung far too high or too low is called out the first night, and a pot topped up every hour is called soggy from the second.

**The browser prototype plays the same as before.** Every answer to the 54,414 lines its test robot plays in seven weeks, with saves made by the old page opened on the way, is the same byte for byte.

## How naming a product works, in short

The player types a name once, on the first bag of [a cross they bred](../../docs/to-review/open-choices.md#naming-your-product), and the server decides (`Public/Naming/ProductName.h`, plain C++ like the rest). `NameSim::Check` tidies what was typed (spaces at the ends go, several spaces become one, a phone's curly apostrophe becomes a straight one) and answers with one of five verdicts, in this order: **Empty** (no letter and no digit), **TooLong** (more characters than the limit it is handed, counted as a player counts them), **BadCharacter** (anything but A to Z, the accented letters from À to ž, digits, spaces, hyphens and apostrophes, which is what the label's handwriting can draw), **Refused** (on the list) or **Accepted**, with the name to keep.

The list is `Data/Core/DT_RefusedNames.csv`: real brands, and the stash jar's own name. Names are compared by their **key**: small letters without accents, and digits, with spaces, hyphens and apostrophes left out, and letters that only look like a plain one (ĸ, ð, ß, ø) read as that one. So "Plumber's Choice", "PLUMBERS-CHOICE" and "p l u m b e r s choice" are one name. A `Whole` row refuses only that name by itself, for a brand that is also an everyday word; a `Contains` row refuses any name with its words in it, as whole words ("Red Bull Gold", never "Red Bullet"), and needs six letters or more. `ValidateList` reports a row that would refuse nothing, too much, or what another row already does.

In Unreal, `BuildRefusedNames` (`Public/Naming/NamingRows.h`) copies the table into the list, and `CheckProductName` runs the check on an `FString`. Nothing here keeps or logs what was typed.

What it doesn't try to stop: a digit in place of a letter, or a brand with another word stuck to it without a space. It keeps honest names honest; a filter for public servers belongs with community servers (Update 4).

What it leaves to later: the component that asks for the name and keeps it on the game state (build week 13), the length limit's column in `DT_GameRules`, and the table of suggested names.

## How crafting works, in short

- **One number per step.** Every hands-on step ends in one number: grams on the pan, the share of clean cuts, how hard you levered. Inside the perfect band it scores 1, at the window's edge 0, and a straight line between.
- **Finish.** The steps add up to a finish from 0 to 1. A clean trim gives the batch a better Look; a careful stash conceals better.
- **Hazards come from overdoing.** Lever the board too hard and it cracks loudly (heat); leave the noodles on and the smoke alarm goes off. Falling short only costs quality.
- **A craft leaves a trail (demo version 2).** `LeaveTrail` turns a finished craft into events: one for each hazard it set off, then the waste it left. A cracked board adds 2 heat and is forgotten in 3 days. Trim on the table is nobody's business. In the building's bin, one plant's trim adds 6 and takes a week to forget, and taken anywhere else it adds nothing.
- **The switch is in the tables.** `Hazard` in `DT_RecipeSteps` and `HeatIfBinned` in `DT_CraftItems` name the heat event, and until the demo reaches that event's `Version` it adds nothing. A test plays two weeks around one home with the whole trail wired in: before version 2, and for burnt noodles before version 5, every mark, dice roll and point of heat comes out the same as without it.
- **Weighing is honest.** The scale rounds to its step, but the bag remembers its true weight, so a light bag is found out by the customer, not by the scale. Skill never stretches weighing. From version 4 a scale can also be a little off itself ([how gear wears out](#how-gear-wears-out-in-short)).
- **The pan is part of its jar.** Buds on the pan stay in their batch until the bag seals, so whatever else shrinks the batch can leave less in it than the pan holds: another player's hands in the same jar, a burp, a day of drying. `SettlePan` lowers the pan to what is still there, and `AddToPan`, `TakeFromPan` (which takes the batch) and `ReadPan` do it themselves: read the scale with `ReadPan`. For whoever wires the scale in Unreal: the server calls it after every such change and before it sends the reading, and whoever else takes from the batch may take `GramsLeftOffPan` at most. `SealBag` settles the pan itself, and when that makes the scale show less than it did, it seals nothing and returns false with only the pan changed: show the new reading and let the player decide. It only sees what changed since the pan last settled, so the request to seal also carries the reading the player was looking at, and the server refuses it when its scale shows another ([the multiplayer plan](../../docs/multiplayer.md#the-scale-and-the-bags-feature-9)).
- **Dry before you bag (version 4).** `SealBag` refuses buds wetter than `SellableMaxMoisture`. Fresh off the plant they weigh four times what they do dry, and nobody pays for the water. Until version 4 the harvest comes off the plant dry.
- **You make what you know.** Each player has their own set of known recipes on the server. `CheckCanCraft` refuses the rest (`NotLearned`).
- **Skill from version 4.** Practice raises a skill that widens windows and speeds the work ([how skills work](#how-skills-work-in-short)). Version one grows none.

With the version one numbers, a careful player weighs an exact gram in about 9 taps, an eighth in about 11 and a quarter in about 15.

**The trail in Unreal (demo version 2).** Nothing sends it yet. For whoever wires it in, all on the server: call `LeaveTrail` right after `Craft`, and `PutInBin` when a player puts waste in the building's bin. Hand each trail to `ApplyHeat` once, because handing it over twice counts it twice. Waste is a thing in the room until somebody takes it out, so a save needs how much is lying there.

## How recipes are learned, in short

A player learns recipes from the room and from people, never from a menu. Each way to learn one is a row of `Data/Crafting/DT_RecipeLearning.csv` ([how to fill it in](../../Data/README.md#learning-a-recipe)). The switch is each row's `Version`. Version one's two recipes are known from the start, so nothing is ever refused there, and the week playthrough bags every order through the check and comes out the same.

- **From the start.** Trimming and bagging in version one. Wiping the scissors in version 4. In version 5 the hot plate brings its meal, and anybody can have a go at a repair or a homemade fan box. These come from the table, not the player's own set, so a run saved in an earlier version knows them too.
- **The room teaches.** In version 2, lifting the creaky board (`Room.Floorboard.Opened`) teaches the floorboard stash.
- **People teach.** In version 4 the Plumber shows you smell-proof bags by text (`Contact.Plumber.SmellProofBags`), once you've picked up a pack. `TaughtBy` lists what one person taught you, which is also what they know about you.
- **Nothing takes a recipe away.** An arrest keeps them all, and a new run starts with none (`Unlocks` in `DT_CaughtCarryover`).

**In Unreal.** Nothing calls this yet. The crafting component of build weeks 10 to 12 loads the rows with `LessonsInVersion`, keeps an empty `FKnownRecipes` for each player on the server, and sets `bKnowsRecipe` from `Knows` before each `CheckCanCraft`. It starts out false, so forgetting it refuses every craft instead of allowing them all. From version 2, call `LearnFromEvent` for each game event the player sets off, and show the `DisplayName` of what it returns. A station's list should only show recipes the player knows. The save keeps them with the player's skills, in section 50 (`FPlayerSave::Recipes`).

## How the notebook works, in short

This is demo version 4 work (crafting idea C11), built ahead and switched off. The switch is `NotebookVersion` in `Data/Crafting/DT_CraftRules.csv`. Until the demo reaches it, nothing is written down, nothing can be repeated and a search finds no book. A test plays the week with it attached for versions 1 to 3, with an empty book and with a full one, and every week comes out the same as without it.

- **A page for each recipe.** `WriteDown` after every craft keeps how often the player made it, their best, and their usual, which is about the average of the latest ten by hand. A ruined one counts as the nothing it made.
- **It asks instead of copying.** How they learned the recipe, how good they are at it and what shape its tool is in are asked for each time `PageOf` opens a page, so a page can't disagree with the systems that know.
- **Mastered by doing it well.** One good one, with a finish of 0.8 or better, can be luck. After it, 45 in-game minutes of good ones master a recipe, at the recipe's own `WorkMinutes`: two plants trimmed, or six bags sealed. In the 14-day demo a player who weighs well has bagging mastered around day 7, with about four bags still to sell.
- **From your notes.** `CraftFromNotes` skips the hands-on steps and comes out 0.05 below your usual. It takes as long, uses as much and leaves the same waste. It never sets off a hazard, never moves your best or your usual, and is no practice. A bag from the notes is a touch heavy, about 0.07 g on an eighth, so the customer has nothing to say and you have a little less to sell.
- **Hands and tools still count.** Shakier hands or stickier scissors than you usually have make a repeat worse. Better ones don't make it better. For better notes, do a better one by hand.
- **The notes only know what you saw.** A bag goes in the book as the scale showed it. So a scale that drifts makes light bags by hand and from the notes, and the page says every one was perfect.
- **Found, it's evidence.** A book with a page about product in it is `NotebookSeized` in the case file, as strong as a phone or a box of packaging and never enough for a warrant by itself. The player loses the book and has to master each recipe by hand again, but keeps every recipe and skill. Pages about dinner and repairs give nothing away.
- **It survives quitting.** The save keeps the book with the player's skills and learned recipes (section 50 in [Saving.md](Saving.md)). An empty book adds nothing, so a save without one is the same as ever.

**In Unreal (demo version 4).** Nothing calls the notebook yet. For whoever wires it in, all on the server:

1. Switch the crafting rules with `NotebookInVersion` once, when the tables load, and keep an `FNotebook` for each player.
2. Call `WriteDown` right after `Craft`. For a bag, hand it a `Craft` with `FBag::ShownGrams` as the step's value, not the true weight.
3. Offer "from my notes" at the station when `CheckCanRepeat` says `Ok`. Then call `CraftFromNotes` with the tool's `EffectShare` and the scale's `ScaleDrift`, and carry on as after any craft. For a bag, put the Weight step's value on the pan and call `SealBag`. A repeated repair is no practice either, so don't hand the skills its `Gear.Repaired`.
4. When a search finds the book, set `FSearch::bNotebookFound` from `IsEvidence`, and give the player an empty `FNotebook`.

The book itself is Ash's grow journal (#293), and its other pages are already written: `Journal_Strain_` and `Journal_` lines in `Data/Story/DT_Barks.csv`, named after the rows of `DT_PlantStrains` and `DT_GrowProblems`. When the page is drawn, show those from there.

What it leaves to later: the page on screen and its words, where in the room the book lies and how long a search takes to find it ([thirty seconds and a search](../../docs/mechanics/04-thirty-seconds-and-a-search.md)), and a line for a repeat in the playtest session log.

## How the stash works, in short

This is demo version 2 work (#116, the hiding spot under the loose board), built ahead and switched off. The switch is two `Version` cells: the `Demo` row of `DT_StashRules` and the `Stash_Floorboard` row of `DT_Equipment`. Until the demo has reached both, every stash call answers `Off` and changes nothing. A test plays version one for two weeks with a stash wired in, and every order, sale, rent day, dollar and point of heat comes out the same as without it.

- **The build decides how well it hides.** `Build` takes the finished craft of the `Build_FloorStash` recipe. Concealment is 70 times its finish, so a careful build is missed by 70 searchers in 100 and the test's rushed one by 50.
- **New work looks new (C17).** The minute it's built, a stash hides only 60% as well as it will: a careful one is missed by 42 searchers in 100, the rushed one by 30. It gets better every minute and is at its best after three in-game days. `Age`, with the finished craft of the `Age_FloorStash` recipe, takes the new look off early: a perfect job takes all of it, a rushed one some. Doing it again counts only if it goes better, and once the stash looks old `Age` answers `LooksOld`.
- **Four liters, shared.** 100 g in bags takes up a liter, the same as in a car, and $1,000 in loose twenties about 120 ml. That is room for about 14 ounces, or $33,000, or some of each. Room goes by what is really in a bag, not by its label. Cash in neat bricks takes half the room ([below](#how-cash-bricks-work-in-short)).
- **All or nothing.** What doesn't fit stays where it was, and not a gram or a cent is made or lost on the way in or out. Each bag gets a number when it goes in, so two players reaching in at once never take the same one.
- **30% less smell.** The stash is one more barrier for `SmellReachingHallway`, after the bag's own.
- **A search reads three numbers.** `SpotOf` gives the size, the smell cut and the concealment at a given minute. `Search` is one searcher checking the spot at that minute. If they find it, everything in it is gone, and its grams and cash go to the case file's `ResolveSearch`. If they miss it, everything is still there afterwards, and that is what `SecureStash` in `DT_CaughtCarryover` keeps.

**In Unreal (demo version 2).** Nothing calls the stash yet. For whoever wires it in: `FreshLook` runs from 1 (just built) to 0 (looks old), so show the sawdust and the bright screws by it, and offer the Age recipe only while it's above 0. That way a player can see why a new stash is a risk. Rent comes out of the jar only, so cash under the floor doesn't pay it, but count it with the jar for the savings that moving up needs. The stash is saved in section 25, with each bag's name and packaging next to the number the stash gave it (`Saving/GearSaveSections.h`). A search's dice belong to the visit: save them with it when it's built, so a reload can't roll again.

What it leaves to later: which spots an officer checks and in what order ([thirty seconds and a search](../../docs/mechanics/04-thirty-seconds-and-a-search.md)), a save section, and a component.

## How Nerve works, in short

This is demo version 2 work (C13, shaky hands, and the first slice of [M9, Nerve](../../docs/mechanics/09-nerve.md)), built ahead and switched off. The switch is the `Version` of the `Demo` row of `DT_NerveRules`. Until the demo has reached it, nothing is felt and hands are exactly steady, even for a save that holds the worst scare there is. A test plays 200 first weeks that way, each with a knock ten minutes before the harvest, and every one comes out the same as without the Nerve code.

- **Two parts.** A close call gives a jolt that fades in a straight line and is gone after an in-game hour, and a smaller part that stays until the player sleeps. Together they run from 0 (calm) to 100 (rattled). A second scare adds to what is left of the first and starts the hour again.
- **What it does.** `SteadinessAt` goes into `FCrafter::Steadiness`, which narrows the windows of hands-on steps. After a patrol car slows down, six clean cuts in ten make a finish of 0.53 instead of 0.65. A perfect trim is still perfect.
- **Weighing never shakes.** It's a measurement, so the scale and every bag are the same however rattled the player is.
- **How long.** With today's numbers a patrol car means 38 shaky in-game minutes and a knock 55. Heat sends at most one of them a day, so in version 2 a scare is always over within the hour, and a night's sleep normally clears the part that lasts. That part starts to matter once more things rattle the player.
- **Nobody gets stuck.** From as rattled as can be, six quiet nights bring it under 30, where hands are steady.
- **Only ordinary life calms.** A row with `NerveChange` below 0 takes away from the part that lasts. Version 2 has none, because sleep is enough. The data check refuses one that names product.

A crew member's nerve, in the crew model, is a different number: how brave a worker is, where high is good.

**In Unreal (demo version 2).** Nothing calls it yet. For whoever wires it in:

- Keep one `FNerve` per player, on the server. In co-op, everyone in the room feels a close call.
- Call `Feel` when the car or the knock happens, with the tag the hallway visit plays. Heat decides it that morning, and nobody knows yet.
- Read `SteadinessAt` once when a craft starts and use it for the whole craft: `SkillSim::CrafterFor(Skills, SkillData, SteadinessAt(...))`.
- Never send the number to a player's screen. Send how steady their hands are, for a small tremble. With Camera movement on Reduced, the camera doesn't shake with them.
- `GainTimes` is where the traits Cool head and Jumpy go in, once there are traits.

It is saved with the player's skills and recipes (`FPlayerSave::Nerve`, see [Saving.md](Saving.md)). A calm player adds nothing to the save, and a save without it reads as calm. `Feel` says when there is something new to save, and after `Sleep` there always may be.

## How cash bricks work, in short

This is demo version 3 work (crafting idea C20, next to #69, counting cash by hand), built ahead and switched off. The switch is two `Version` cells: the `Demo` row of `DT_CashRules` and the `Band_Cash` recipe. Until the demo has reached both, `Band` answers `Off`, counting takes no time and no brick goes under the floor. A test plays demo versions 1 and 2 for two weeks with bricks wired in, with cash under the floor in version 2, and every order, sale, rent day and cent comes out the same as without them.

- **A brick is a band around cash you already have.** A pile, such as the jar, stays one number of cents, and that number counts the bricks in it. `FBricks` only says which part is banded. So banding can't make or lose a cent, and sales, rent and the day's summary don't have to know about bricks.
- **$100 and one rubber band.** `Band_Cash` is a recipe like the others: four in-game minutes at the table and one step by hand, squaring up the stack. A rushed brick still holds, but it bulges. It gives no practice, or banding and opening the same $100 all night would be free levels.
- **Half the room.** $1,000 takes 120 ml loose and 60 ml in neat bricks, with messy ones in between. Under the floor that is $33,000 or $66,000.
- **A tenth of the counting.** `CountMinutes` for $1,000 is 20 in-game minutes loose and 2 in neat bricks. A messy brick has to be checked, so it takes longer.
- **Band what you keep, not what you spend.** Paying takes loose cash first, then opens bricks from the top, and every opened brick costs its band. A neat brick has paid back the time it took by the third count, so banding savings is worth it and banding this week's rent isn't.
- **Under the floor, a brick stays a brick.** `PutBrick` and `TakeBrick` move the top one, as neat as it was. `TakeCash` only takes loose cash. A search that finds the stash takes the bricks with the rest.

**In Unreal (demo version 3).** Nothing calls the bricks yet. For whoever wires it in: keep one `FBricks` next to the jar's cash. The recipe's $100 isn't spent, so don't take it out of the jar. Call `OpenToPay` whenever cash leaves the jar, whatever it paid for, before anyone can reach for a brick. The save keeps the jar's bricks in section 35, written in the same action as the money (`Saving/BrickSaveSections.h`), and the stash's with the stash.

In the one-room demo what the player feels is the counting: a good two weeks leaves hundreds of dollars in the jar, not thousands, so the room only starts to matter in stage 3. What it leaves to later: real bills in the jar ([making change](../../docs/mechanics/06-making-change.md)), a money counter, and cash in a car, where the road model only counts the room product takes.

## How pre-rolls work, in short

This is demo version 4 work (crafting idea C22, next to the lower grades, which arrive in the same version), built ahead and switched off. The switch is two `Version` cells: the `Demo` row of `DT_PreRollRules` and the `Roll_PreRolls` recipe. Until the demo has reached both, `Roll` answers `Off` and nobody at the door buys any. A test plays demo versions 1 to 3 for two weeks, twenty times over, with pre-rolls wired in, and every text, sale, rent day and cent comes out the same as without them.

- **Why they exist.** Your phone has one price per gram for everything, and regulars pay 0.4 times their usual for Shake. At $10 a gram all of them walk away from a bag of it. A pre-roll has its own price, so a harvest that went wrong is still worth something.
- **Six at a time.** `Roll_PreRolls` is a recipe like the others: 6 g of Shake, six papers, a quarter of an hour at the table and one step by hand. Its finish decides how many hold together: all six with care, five in a rush, three without trying. The buds are gone either way.
- **Only Shake.** Better buds are refused. $5 for a gram is more than Shake brings in a bag ($3.60 from Lenny) and less than Mids do ($6.30), so nobody has a reason to grow Shake on purpose. The data check holds the price to that.
- **Sold with an order, for change.** While somebody is at the door, before the bag, `SellAtDoor` offers them pre-rolls. They take up to three, at the fixed price and without haggling, and still want the bag they came for. They pay with money too little for another of their usual bags, after what they owe you. In 200 simulated runs of two weeks, bags brought in the same $746 with and without pre-rolls, and a player with more Shake than anyone would buy made about $150 on top.
- **No way around a bad batch.** A pile is as safe as the worst buds in it. Moldy ones make the buyer sick like a moldy bag does.
- **Only a product.** Nobody in the game uses one, and it gives the player nothing but the money (content rule 3).

**In Unreal (demo version 4).** Nothing calls them yet. For whoever wires it in: ask `CanRoll` before the craft starts, use up the papers like any other input, and let `Roll` take the buds. Tell the heat about a `PreRollsSold` event with an undercover buyer, as for a bag (`HeatSim::RecordSale`). The save keeps the pile, how many a customer has bought this visit and the day's count: [Saving.md](Saving.md) says which sections to write together. What it leaves to later: a line from the regulars when they take one.

## How gear wears out, in short

This is demo version 5 work, built ahead and switched off. The switch is the `Version` of each row in `Data/Growing/DT_GearWear.csv`: before it, `WearInVersion` gives gear that never wears. A test plays two weeks of a plant, its lamp and its heat with the gear code attached for versions 1 to 4, and each comes out the same as without it.

- **One condition per piece.** `FGear` runs from 1 (as new) to 0 (worn out). `Run` takes off hours of running, `Use` takes off uses, and both say when the signs start and when it quits.
- **What it does to the grow.** Multiply an item's effect by `EffectShare`: a worn filter lets the smell back bit by bit, and a dead one lets all of it through. `OutletOn` says what a timer really does with the lamp.
- **Luck is rolled once.** `NewGear` decides how long a piece will last when it's bought, so loading a save can't buy a better fan. A repair keeps the piece's luck.
- **Repairs go through crafting.** `CheckCanCraft`, `Craft`, then `Repair` with the result. A better finish lasts longer, and a poor one rattles from the start. When `Repair` says true, send `Gear.Repaired`, which is where the Engineering practice comes from.
- **Sticky scissors come first, in version 4.** Pass the trim kit's `EffectShare` to `Craft` as `ToolShare` when a plant is trimmed, then call `Use` once. It narrows the trim's window the way shaky hands do. `Clean_TrimKit` is the repair: craft it without a `ToolShare`, then call `Repair` as above. Five plants without a clean take the same casual hands from a finish of 0.88 to 0.53, and one good wipe brings it back.
- **Scales drift, in version 4 too.** Call `UseOn` with the in-game day before the first grab of a bag: only the first use of a day counts, and the first day after new or calibrated is free. Pass `ScaleDrift` to `ScaleReading` and to `SealBag`. The drift stays on the server; a client only gets the reading. To calibrate, craft `Calibrate_Scale` (or `Calibrate_Jeweler`) with 50 g plus whatever is still on the pan as the step's value, then `Repair` as above. A pocket scale used every day makes light bags from its second day, shows signs on its third and gets the first remark on its fifth.
- **Cheaper, but sooner.** With today's numbers a new clip fan is $18 and lasts about 9 days. Fixing it takes one $6 box of parts and gives at most half of that.
- **Homemade gear.** After a `Build` recipe, call `Build` with the craft's result instead of `NewGear`. It keeps the finish in `FGear::Finish`, and `EffectShare` counts it, so a badly built fan box leaks for good. Gear from a shop has a finish of 1. The foil has no wear row, so it only has its finish; also set `bFoilInWindow` in the heat model's hourly conditions while it is up.

The save keeps every piece in section 24, with the random stream new pieces come from (`Saving/GearSaveSections.h`, see [Saving.md](Saving.md#later-systems-in-the-save)). The scale on the table goes with its own section instead. Both use `WriteGear` and `ReadGear` (`Saving/ProductSaveSections.h`), which save a piece's five numbers: `Condition`, `LifeScale`, `bStuckOn`, `Finish` and `LastUsedDay`. Not built yet: anything in Unreal, and a line for calibrating in the playtest session log.

## How skills work, in short

This is demo version 4 and stage 3 work, from [the progression design](../../docs/design/progression.md), built ahead and switched off. The switch is `SkillXpScale` in the row of `DT_SkillRules` that `DT_GameRules` names: 0 for version one. At 0 every skill reads level 0, nothing gives practice and every number is an unskilled player's. A test plays 720 first weeks with the skills code attached and switched off, for demo versions 1, 2 and 3, and each comes out the same as the week without it, to the minute and the cent, even for a player whose save holds a master's skills. `python3 Tools/check-data.py` refuses a demo preset before version 4 that switches them on.

- **Practice comes from doing.** The game says what happened (`Grow.Plant.Watered`, a trimmed plant, a sale) and `DT_SkillXp` says which skill it trains and how much. A recipe's practice comes from the crafting model, so a botched bag still gives half.
- **Repeats count less.** The first five times a day a thing counts in full, then each repeat is worth 80% of the one before. Forty bags in one evening teach less than a third of what five a day for eight days do.
- **Teachers lift the cap.** Alone, practice counts in full up to level 7 and at a quarter above it. Each lesson moves that line up one level.
- **Levels give information, not power.** Horticulture 2 warns you 12 hours before the plant goes thirsty, level 4 guesses the harvest within a quarter of its weight, and level 6 sees burn, soaked roots and mold a day ahead. The warnings run the real plant model forward, so they name the exact hour. The guess for one plant is always the same, so looking twice can't sharpen it. Post-harvest feeds the crafting model's wider windows and faster bagging. Charm ends a haggle a little higher, never above your price, and regulars send friends more often.
- **Getting caught never takes a skill.** `ApplyOutcome` leaves them untouched for everything from a warning to a new name; a new season or run starts them again. `Keep` gives what is left of an amount, such as cash or regulars, and the case file's own words for what happened (`Warning`, `Raid`, `Bail`, `Jail`) pick the column.
- **Prison is practice.** Each year of a sentence counts as 40 days of the routine the player chose; a skipped sentence keeps half.
- **Plain data.** One `FSkills` per player, on the server only. Passing the days one by one or jumping them all gives the same result to the last bit, which is what a save needs.

With skills switched on, a careful player's first week ends at Horticulture 3, with Post-harvest and Charm still under level 1.

Each player's skills are saved whole in section 50, by skill and row name (`Saving/PlayerSaveSections.h`, see [Saving.md](Saving.md)). Not built yet: contacts, unlock routes and titles, the ledger's next steps and everything in Unreal. Events the other systems don't send yet (a wired circuit, a knock passed, a debt collected) already have their rows, and count as soon as something sends them.

## How money washing works, in short

This is stage 3 work (the playable slice's laundromat and Cover meter, from the [economy, money and laundering design](https://claude.ai/artifact/VjzDHJ2m5LbtksPMfazeHk)), built ahead and switched off. `DT_GameRules` names a row of `DT_MoneyRules` in its `MoneyRules` column; both one-room demo presets say `None`, so every money call does nothing there. `python3 Tools/check-data.py` refuses anything else for `VersionOne` and `FullDemo`, and a test plays version one's selling with the money layer attached and checks that every text, knock, sale and rent day comes out the same.

- **Two kinds of money.** Dirty cash is physical and lives in the jar or a stash, which other systems own. The model keeps the paper trail: the bank (clean money), each front's books, and the deposits, payments and spending people can see.
- **A front can only wash what it could earn (#27).** A laundromat's believable takings are the least of three numbers: what it could sell at its machines and opening hours, what its supplies could produce, and what the customers seen coming in, plus the trade nobody counts, could have paid. Real sales always explain themselves. Cash through the till up to that line blends in; past it, the books don't add up. No customers, no room at all.
- **Late hours cost a wage.** Every hour open past the front's usual ones costs `ExtraHourCostUSD` (`DT_FrontRules`), and new hours count from the next week, so they can't be changed for the books.
- **Tax is the price of clean.** Each Sunday night the books close: declared profit is taxed, real customers' supplies and the fixed costs are paid, and the rest goes to the bank as clean pay. With the starting numbers, washed cash keeps about half its value once tax and matching supplies are paid.
- **Cover.** The income the player's life can explain: a Broke start's $1,200 a month plus clean pay from fronts. The meter compares the last 30 days of cash deposits and visible cash spending with it: green, amber up to 50% over, red beyond.
- **The paper trail.** The model sends five money signals to the case file: a day's cash deposits over the report limit, deposits split so no day goes over it (worse than one big deposit), cash payments to a seller who reports, a front's books that don't add up, and a weekly lifestyle gap while spending is over Cover. Each is a plain fact with a size; the case file decides what police do with it.
- **Laws are data.** The report limits, the windows and the tax rate are rows of `DT_MoneyLaws`, one per law and jurisdiction, so a patch can change them the way real law changes.

Customers, chores, the weekly page and the investigator's visit are the front model's, [below](#how-running-a-front-works-in-short).

What it leaves to later: cash as a physical object (weight, rot, seizure), staff, schedules and bills in depth, other fronts, property, casinos and the other washing methods are Update 2 and later.

## How the case file works, in short

This is stage 2 work ("Heat and AI cops" in the [roadmap](../../docs/roadmap.md)), from the law side design's "How police see heat" and "Evidence and building a case", built ahead and switched off. `DT_GameRules` names a row of `DT_CaseRules` in its `CaseRules` column; both one-room demo presets say `None`, so every case call does nothing there, and `python3 Tools/check-data.py` refuses anything else for them.

- **Police never see the heat number.** They see evidence: a neighbor's tip, a smell complaint, a patrol that saw a grow light, the power company's records, a customer who talks, a sale to an undercover officer, what a search found, a bank's report. Each piece is an item with a kind, a source, a strength, what it's about (the player, the home, a car, a front), how police got it, its chain of custody and the item that led to it.
- **Heat turns into evidence.** Each heat event has a row in `DT_CaseFeeds` that names the evidence it becomes and how much each point of heat adds. Money signals from the money model feed in the same way, from stage 3.
- **Leads fade, and talk counts for less.** Tips and complaints fade in days unless something backs them up, and count for 60% until the detective confirms them. Lab tests take two days; until then seized product counts as a field test.
- **The whole case, not one piece.** Each kind of evidence adds up to a cap, and every extra independent source makes the whole case count for 25% more. Smell complaints and tips alone can never reach probable cause, however many there are; a test checks it.
- **Three lines.** Reasonable suspicion (20): police may follow and stop the player. Probable cause (50): they may arrest, with something to charge, and ask for a search warrant. Beyond a reasonable doubt (85): the plea offer gets harsh.
- **The detective.** Once a day, at 09:00, a detective reviews the case: opens it once the leads add up, confirms the strongest tips, lets it go cold if they dry up, and asks a judge for a warrant. A search warrant must name a place tied to the player, from fresh evidence about that place, from at least two sources. The judge's ruling and reasons are kept, for the screen that shows them later. A warrant is served at 06:00 the next morning and expires after five days. An arrest warrant waits until there is something to charge, and is dropped unserved if that goes. After a search that turns up nothing to charge, another search takes a wait and new evidence.
- **Street whispers.** There is no meter. Instead, signs reach the player: someone asking around, the same car parked outside twice, records pulled, a new customer who asks too many questions, a friend who hears police are about to move. Some are false.
- **Weakening the case.** Go quiet, and the leads fade until the case goes cold. Keep the stash somewhere police haven't tied to the player, and a raid on the home finds nothing, which cuts the case by 30% and costs the detective days. After an arrest, a lawyer can challenge any item with a weak chain of custody: one with a gap is thrown out, and so is everything that came from it.
- **The server checks every search.** A search on a warrant must use the active warrant for that place; with none, or on no legal basis at all, it is thrown out with everything it found.
- **Getting caught is a new chapter.** An arrest with probable cause and something to charge files the charges the evidence carries (one per offense, the most serious tier; weight tiers count product seized and bought), adds up bail, and hands on an arrest report: what gave the player away (the leads, not what the raid found), the warrant the judge signed and why, what was seized, what a lawyer can challenge, and discovery, the full case file with informants as CI-1, CI-2. The evidence goes to court with it, and a new case starts from new evidence only. Each search and arrest also names what getting caught means for what the player keeps (`ECaught`): a search is a Raid, a walk is a Warning, a booking is Bail, and `AfterBailHearing` makes it Jail when bail isn't posted. The names are the columns of [DT_CaughtCarryover](../../Data/Progression/DT_CaughtCarryover.csv), so the progression code picks its column by name; Prison waits for the court step in update 3.
- **The money case can win alone.** From stage 3, structured deposits, a front whose books don't add up and spending the player's income can't explain build a case of their own, with charges of their own, even with no street evidence at all.
- **A player can be the officer.** `HandToPlayer` gives a file to a player: from then on the hour does nothing to it by itself. `RecordLegwork` adds what they found, with who said it, and `ConfirmItem` and `WithdrawItem` are what following it up shows. The warrant code is the same one the detective uses. The deputy test uses it first; player cops in Update 5 can too.
- **The judge reads a set number of pages.** However long the list, only the first `MaxItems` of `DT_CaseWarrants` count.

### The case file in Unreal (stage 2)

Only the data rows are written (`Public/Case/CaseDataRows.h`; `BuildCaseData` copies the five tables into the case file and checks them). The case component comes with stage 2, because it hangs off things that don't exist yet: the heat component, the customers and the search scene. It will keep one `FCase` per player on the server, tie each new home, car or front to the player when police learn of it (`TieLink`), call `SyncHeat` with the heat model's `LifetimeAdded` and `AdvanceGameHour` once per in-game hour, call `RecordUndercoverBuy` for each sale to a customer with `bIsUndercover`, hand over the money model's signals with `RecordMoneySignals`, play a raid when the hour report says `bServeWarrant` and then call `ResolveSearch` with what police found, and call `Arrest` when the search says `bCanArrest` or an arrest warrant is served. Saves copy `FCase` as it is (a test checks it stays plain data).

## How the financial investigator works, in short

This is stage 3 work (the law side design's "Following the money"), built ahead and switched off. `DT_GameRules` names a row of `DT_InvestigatorRules` in its `InvestigatorRules` column: both one-room demo presets say `None`, and `FullGame` says `Stage3`. Nothing in Unreal is built for it yet.

- **Who they are.** A police detective who takes an open case once the money evidence has built up and the drug evidence is still thin. They work from records, never the Cover meter's number. Not Mr. Ledbetter, who visits the laundromat ([running a front](#how-running-a-front-works-in-short)).
- **What the player sees.** First, that somebody asked the bank about them. 7 days later the inquiry is dropped, or a letter names the unexplained money and a date to answer by, 14 days away. Unexplained means cash banked or openly spent in the last 12 weeks, beyond what their life and front pay explain. Takings a front could not have earned explain nothing.
- **Accountant.** $1,500 of clean money explains 30% of the letter's amount. One per letter. The case has to be open, or no money is taken.
- **Settle.** Pay 70% of what's still unexplained (30% tax, 40% penalty) in clean money. The case has to be open, or no money is taken. The inquiry ends and the case file drops the money meter's spending flags, except any a court already has. A net worth analysis already filed stays.
- **Say nothing.** Nothing reaches the case file before the date. Then, if $5,000 or more is still unexplained, it goes in as a net worth analysis. If less, it's dropped.
- **Go quiet.** If the case goes cold first, the inquiry goes with it. That takes months, so it doesn't stop a letter already sent. Time spent held by police doesn't count: the model's `LockedUp` call makes the bank records wait until the player is home, and gives a letter the days it had left. Nothing calls it yet. Stage 3 wires it in.

To tune it, change the numbers in the `Stage3` row of [DT_InvestigatorRules.csv](../../Data/Law/DT_InvestigatorRules.csv):

| Column | Now | What it changes |
| --- | --- | --- |
| `AssignAtMoneyStrength`, `DrugThinBelow` | 10, 35 | Money evidence that brings them in; street evidence that keeps them away |
| `RecordsDays`, `AnswerDays` | 7, 14 | The wait for the bank records; the time to answer the letter |
| `LookbackWeeks`, `MinUnexplainedUSD` | 12, 5000 | How far back they look; the smallest gap they care about |
| `AccountantFeeUSD`, `AccountantExplainsPercent` | 1500, 30 | The accountant's price and how much it explains |
| `SettleTaxPercent`, `SettlePenaltyPercent` | 30, 40 | What settling costs |
| `FindingUnitUSD`, `CooldownDays` | 10000, 30 | Unexplained money per unit of evidence; days before a new inquiry can start |

To test it, run `bash Tools/test-sim.sh` (no Unreal needed, a minute or two). Its last line should say that every test passed; this part's tests are in four files: `Tests/InvestigatorModelTests.cpp`, `Tests/InvestigatorAttackTests.cpp`, `Tests/InvestigatorBalanceTests.cpp` and `Tests/InvestigatorSaveTests.cpp`. After editing the CSV, run `python3 Tools/check-data.py` too.

## How it goes after an arrest, in short

This is stage 2 work, built ahead and switched off. The design is [After the arrest](../../docs/design/after-the-arrest.md). It works while a row of `DT_CustodyRules` has the same name as the `DT_CaseRules` row in play, and both one-room demo presets have none, so an arrest there books nobody.

- **It starts where the case file ends.** `CaseSim::Arrest` gives a report, `Book` opens a docket from it. If nothing the police have is a crime by itself, nobody is arrested and the file stays.
- **Booking.** A photo that stays this run's picture, three questions, one phone call and one guess at what gave the player away. Every one can be skipped. A lie is found at the rulings.
- **The bail is a sheet, one line at a time** (`BailSheet`), and every way out says what it costs or why it's closed (`RouteOffer`). Waiting inside is free and never closed, so nobody can be stuck.
- **The week.** Two appointments a day go on weak spots in the file, on what the judge thinks, on day work, or on what the rules ask for. Each takes `AppointmentHours`: move the clock to `BackAt` an hour at a time, and offer `AnswerBondCall` in the pocket when the bondsman calls on the way. A broken rule only counts when somebody notices. Three strikes, and the player waits for court inside.
- **The rulings are the case file's.** The lawyer argues the best spots that were worked, for whichever choice leaves the case weakest. The judge then weighs the search warrant again without them. If it wouldn't have been signed, the search and everything it found are gone.
- **What helps was decided before the arrest.** `PastOf` reads it once, at booking. Curtains hung during the week don't count.
- **Court has one roll.** The odds of losing are on screen first (`GuiltyChance`). A deal or a guilty plea rolls nothing. Every step to the sentence has a name (`FSentence::Steps`).
- **What it takes** follows `DT_CaughtCarryover`, and never the same thing twice: a stay inside after bail takes only what jail takes on top. Skills and the secure stash are never touched, and what was earned since the arrest is safe. The regulars who leave are the ones who trusted the player least, and they come back one a week with half their trust.
- **Being broke is never the end.** The rent waits while the player is inside, one week of it is owed however long the stay was, and day work with one eighth sold covers it: `DayWorkPerWeek` shifts for anybody with less than `BrokeBelowUSD`, arrested or not, so the game offers `DoWork` to a free player too. The tests play a broke player with one regular through both free ways out, and they keep the room each time.
- **Getting caught always costs something.** Every case ends with `CourtCosts`, a dropped one too. Costs, fines and what's left of a bond are owed in weekly parts: a missed part is a `FineCall` and a late fee, the next week it's `FineCollected`, from the bank first and the jar last, never below `BrokeBelowUSD`. A test plays the same player caught and never caught, one who saves and one who spends it all, and the caught one always ends with less.
- **A warrant can catch up with somebody who's already locked up.** It joins the case on the docket (`ChargesAdded`), or waits at the gate when they're serving a sentence in county.
- **Played whole.** The tests put 2,000 random players through arrests with the selling, bank, stash and crew code running, and check that every cent is accounted for. The verdicts, odds and sentences in the design's table are worked out twice, here and in `Tools/caught.py`, and have to agree.

What it leaves to later: the Unreal rows, component and scenes; what was said in the questions as evidence of its own; the moments, routines and soup inside county; winning back what was seized and the ankle monitor's charging (stage 3); and the trial, prison and parole (Update 3).

**In Unreal (stage 2).** One `FCustody` per player, on the server, next to their `FCase`. Call `AdvanceTo` with the game clock and hand every event to `Follow`, which takes what the arrest takes, holds the rent and brings people back. `PayWayOut` chooses a way out with the player's own money, and `Settle` puts bail back where it came from, the bank or the jar. Plants, loose buds and pre-rolls aren't in `FHoldings`: the game takes those itself. `Calendar` and `BondCall` start scenes. `HomeAgain` is sent the moment the player first gets home. `Revoked` and `SentenceBroken` name the rule that did it. Save both together (section 63 with section 60), because a ruling changes both.

## How the crew works, in short

This is Update 2 work ("AI crew" in the [roadmap](../../docs/roadmap.md)), built ahead and switched off; the design is [docs/design/crew.md](../../docs/design/crew.md). `DT_GameRules` names a row of `DT_CrewRules` in its `CrewRules` column; both one-room demo presets say `None`, so every crew call does nothing there, and `python3 Tools/check-data.py` refuses anything else for them. One test plays both demo presets with the crew wired in and checks that every order, sale, rent day and point of heat is the same. Another hands a busy crew's signals to the stage 2 and stage 3 case files and checks that nothing changes.

- **A shift is worked out as it ends.** Did they turn up, how much got done, what was lost, whether they took some, whether something went wrong, what they learned. The model says what was done and what is owed. The game moves the product and the cash.
- **Everyone has their own dice.** Hiring or firing one person never changes what happens to another, and one call for a month gives the same crew as a call an hour.
- **Cheap labor isn't free.** A pay cut costs loyalty at once, and `Hire` refuses anybody who isn't given a week's wage up front (`PayToStart`), so a crew on $1 a shift falls apart and replacing it costs more than it brings.
- **Hidden numbers stay on the server.** Loyalty, nerve, reliability, honesty, what someone took and who has talked must never be sent to a player. `CountStock` returns the honest answer instead: what was handled, what is missing, and what is normal.
- **They can only tell what they know, and only name who they've met.** `Knows` grows with each shift, and `Met` has one bit per player. `RecordCrewSignals` in the case file reads both, so in co-op the same arrest builds a different case against each player.
- **One person talking is never probable cause.** A test repeats a worker's statement every two days for a month and checks that no judge signs.
- **Heat goes through the heat model.** Mistakes and too many people coming and going raise the heat events that already exist, at the place it happened (`ApplyHeat`).
- **Being caught.** `BossCaught` takes the crew's share from `DT_CaughtCarryover`; the loyal stay more often than the rest. `bBossAway` slows the work while every player is inside or offline.

What it leaves to later: the row structs, a component and a save section, a body that walks to work, story scenes, and the held days and bail prices that courts will replace.

## How the road works, in short

This is stage 3 work ("one car" in the [roadmap](../../docs/roadmap.md)), built ahead and switched off; the design is [docs/design/vehicles.md](../../docs/design/vehicles.md). `DT_GameRules` names a row of `DT_RoadRules` in its `RoadRules` column; both one-room demo presets say `None`, so every road call does nothing there, and `python3 Tools/check-data.py` refuses anything else for them. One test plays both demo presets with the road wired in and checks that every order, sale, rent day and point of heat is the same.

- **No reason, no stop.** The game calls `MeetPatrol` once when a patrol car has a clear look at a player. `ReasonsNow` lists what that officer could act on, and with nothing on the list no dice roll. Every reason is something the player could have known. For `StopAgainHours` after a stop, a reason they were stopped for, or owned up to and got a ticket for, can't stop them again, but any other can, and each new stop restarts the clock. Owning up to something with no ticket, such as the hour, covers nothing.
- **A stop is a short state machine.** `OfficerArrives` once the officer has walked up, then `Answer` up to three times. `OfficerArrives` takes what the player has with them at that moment, after their `WindowSeconds` to put things away, and the stop keeps it and goes by it to its end: `Answer` takes no load, and moving things later changes nothing the model finds. The server must still not let anyone take, sell or stash what the player or the car carries until the stop ends: police take what they found, and a friend could have sold it by then. The call that ends the stop fills in an `FStopEnd`: the ticket, what was found and where, and how long it took. Until then the car can't be driven or sold and the player can't hand anything over (`NotNow`).
- **The model keeps no product and no money.** The server counts `FLoad` from the real items when the officer arrives. The model says what police found, and the game takes it away.
- **The case file decides what it's worth.** `LookUp` tells the officer what police already know, and `TellCase` hands over the end of the stop. A find goes through the same search rules as a find at home, so one made with no right to look is thrown out. A stop that finds nothing never ends in an arrest, and neither does something found with the player's permission, unless police suspected them before it.
- **Wear is decided when a part is new.** Each light gets the distance it will go at, so one long drive and a hundred short ones wear a car the same, and a reload can't mend it.
- **Deliveries are only times.** Who ordered what at which price stays in the selling model. `HandOver` says whether the player was early, on time or late, and `TrustEventName` gives the regulars' memory for it (`OnTime`, `BroughtLate` or `NeverBrought`), for a game that uses the road without `RoadSales.h`.
- **"Bring it" joins the two.** `RoadSales.h` changes the order and the delivery together. `AcceptToBring` answers their text, fixes the price as any yes does, and opens their window at the time they named (pass where they live and `MeetingWindowHours`). `ArriveAtTheirs`, on time or late, puts the order at their door, ready for `OfferBag`; more than `EarlyMinutes` early, nothing changes. If you never come, both models give up `LateMinutes` after the window closes, on the same minute when both are advanced together, and it's a missed meeting. `CallOffSale` before the window opens costs the sale and nothing else; after it opens it's a missed meeting too. `CallOffDropped` clears deliveries whose order ended another way: call it after advancing, and right after an arrest or anything else that clears orders. The selling model records what the regular remembers (`BroughtLate`, `NeverBrought`, `LeftTheirDoor`), so don't record it again.
- **Ask before each sale at their door.** The selling model doesn't know where anybody is. Ask `CanSellAtTheirs` before every `OfferBag`, `AnswerHaggle`, `GiveSample` or pre-roll sold on a "bring it" order: it says no until the player has reached that door, and while an officer has them. The server also checks that they're still standing there.
- **After loading,** call `RoadSim::AfterLoading` once, when both sections are in. An order whose delivery is gone, because the road was refused or switched off, turns into one they come and pick up, so nobody waits at home for a run that can't be made.
- **Away from home.** No knock is raised, a delivery never counts in the hallway, and the sale is marked `bAway`: the game must not count it as home heat. That goes for what the hallway sees and nothing else: a sale to the undercover buyer counts wherever it happens. Assumed: cash at their door goes in the jar like a sale at yours, and the run counts the drop as handed over on arrival, even if the sale then falls through.
- **Run times come from the tables.** `RunSeconds` adds the way at walking or vehicle speed, `ParkSeconds` (`DT_Vehicles`) at the end of each leg on anything you ride, and at each door the place's `HandOverSeconds` plus `TalkSeconds` (`DT_RoadRules`), less the share practice takes off.
- **Everyone has their own stop.** Up to four players share the cars and the orders, and each has their own run, their own stop and their own file. A car's plate comes back to one player, whoever did its paperwork, and `HandOver` can name the player who drove the seller there, so the run counts for both.
- **Clocks and seeds.** One call for a week gives the same events as a call a minute, the state is plain data that a save can copy, and a reload can't re-roll a stop.

What it leaves to later: the row structs, a component that calls all this and writes the road's save section, `bBringIt` and `bAway` in the order view, the Blueprint event and the session log, the patrol cars and the line of sight, the car itself, and trips a crew makes, which keep their own chances in `DT_CrewRoles`.

## How the first rival crew works, in short

This is stage 3 work (the Pressers, in the [roadmap](../../docs/roadmap.md)), built ahead and switched off; the design is [docs/design/rivals.md](../../docs/design/rivals.md). `DT_GameRules` names a row of `DT_TurfRules` in its `RivalRules` column; both one-room demo presets say `None`, so every rival call does nothing there, and `python3 Tools/check-data.py` refuses anything else for them. It is that one crew and nothing more: terms, tax, price wars, tips, robberies, raids on crews and a second crew belong to later releases, and the model plays only the rows of its own.

- **Customers choose once a day.** Every in-game morning at `DecisionHour` about 6% of a block's customers shop around, and pick by who they know, price and reliability. Your price is weighed by money, so a handful of tiny cheap bags wins nobody over. Your turf is your share of what the block spent in the last 14 days, so nobody hands a block over and a block you skip fades.
- **You say when you're taking new customers.** `TakeNewCustomers` is off until the player wants more than the regulars they have, so staying small is a choice and not an accident.
- **Named regulars don't roll dice.** Two bad days in 14 (late, light, or nobody home) and they buy elsewhere, with a warning at the first. One who trusts you over 70 never leaves. Nobody goes without that warning, not even somebody whose trust has only just run out. They come back after 14 days if you've become the more reliable of the two, and after 28 they try you once more whatever they've heard, or a seller with nobody left could never show they'd changed. `TellRegulars` makes them stop and start texting in the selling model.
- **Trouble climbs one step at a time:** they know your name, a notice, a warning. Grudge grows with every point of share above what they put up with, and they get used to you, so standing still settles it.
- **A sign, then the move.** From the warning on, at most one move a week, each announced the day before with `SignShown`. A story costs you 10% of your reliability for ten days, or until a loyal regular gets a fair bag. A courted regular shows you the text if they trust you. A word with the landlord puts up the same inspection notice that heat does, and never a second one. The game gives it a home the player rents: from Update 2 they can own one, and an owner has no landlord.
- **Nothing lands right after loading.** After loading, call `MatchRegulars` and `AfterLoading` once each. A move that was due waits `QuietMinutesAfterLoading` real minutes, and only once, so loading over and over can't hold it off.
- **The deal.** `SignDeal` holds you to 30% of the neighborhood for 28 days and calls off what was coming. With two or more players online a second one has to agree. Over the line gets a warning on the first day and breaks it after seven in a row. What you sold before signing counts as no more than the line, so whoever keeps to the deal keeps it. It renews itself unless `RenewDeal` says not to, and the morning after one is over `DealOffered` says it can be had again.
- **The crew keeps real books.** Their sales pay their rent and their moves. They never spend their last week's rent on a move, and two weeks with no money ends them.
- **Clocks and seeds.** One call for a week gives the same events as a call a minute, the state is plain data that a save can copy, and a reload can't re-roll the crew's morning.

What the tests measured over twelve weeks with the stage 3 tables, for the ordinary player of `Tools/turf.py`, 100 seeds each:

| Your answer | You keep | Of the neighborhood | Your case peaks at | Moves against you |
| --- | --- | --- | --- | --- |
| Stay small | $2,816 | 20% | 12 | none |
| Keep to your side | $7,810 | 30% | 19 | none |
| Say no | $12,410 | 47% | 28 | 5 |

Saying no gets the notice on day 21, the warning on day 27 and the first move on day 32. That's about a week later than `Tools/turf.py` says, because the model counts the share over a real 14-day window, which starts out empty.

What it leaves to later: the row structs, a component, the messages and their words, the notebook page on screen, and where each customer lives (`FResident`), which the game fills in from the town.

## How places around town work, in short

This starts in stage 3 (the house on Calder), built ahead and switched off; the design is [Places you can hold](../../docs/world/README.md#places-you-can-hold). `DT_GameRules` names a row of `DT_PropertyRules` in its `PropertyRules` column; both one-room demo presets say `None`, so every property call does nothing there, and `python3 Tools/check-data.py` refuses anything else for them.

- **Ask, then take.** `Quote` says what a deal comes to and what is still missing (customers, a contact, pay you can prove), so the screen can show both. `TakeAndPay` does it and takes the money, or changes nothing at all.
- **Bills add up on their own.** `AdvanceTo` adds each week's rent, or the upkeep and the loan, to what a place owes. The game pays with `PayBill`. Paying everything takes back the fee and the letter; paying a part doesn't.
- **Losing a place takes weeks and gives a date.** The letter's day is in the `NoticeServed` event and in `FPlace::OutDay`. Nobody is thrown out while they're locked up: the date moves to after they're home.
- **An arrest is followed for you.** Put the places in `CustodySim::FHoldings` and hand every event to `Follow`: it calls `LockedUp` at the booking, when the player goes inside and for house arrest, and `CameHome` when they're out. Bring the places up to today with `AdvanceTo` before the event that brings them home.
- **What it gives you is one call.** `Gives` has the plants there's room for, how many people can work there (`CrewSim::SetQuietWorkers` takes it), how good the stash is, the power, the parking and the rooms.
- **Tell it about searches.** `Searched` after every search of one of these places, with whether police found a grow. Finding one tears out the rooms, and the second time at the same place it's gone, however long ago the first was.
- **Houses never wash money.** A place bought with street money sells for street money, and every sale loses the fee. A test buys and sells every place every way and checks both. Buying the place you rent gives the deposit back in cash (`FQuote::Back`).
- **The bank only sees fronts.** `RecordPay` takes what a front paid its owner when the books closed, less the extra supplies in those books: `PaidToOwner` minus `ExtraSupplies`, which `LaunderingSim::CleanPay` works out. Nothing else counts as proven pay.
- **What it leaves alone.** The studio, whose rent and eviction are the selling code's. The fronts, which are the money-washing code's. Who holds a block, which sales decide.

What it leaves to later: the row structs, a component, tenants, prices that move with the block, and the first home's own rooms.

## How running a front works, in short

This starts in stage 3 (the laundromat), built ahead and switched off; the design is [Running a front business](../../docs/design/fronts.md). `DT_GameRules` names a row of `DT_FrontVisitRules` in its `FrontVisitRules` column; both one-room demo presets say `None`, so there's no shop to run there and only the books move, and `python3 Tools/check-data.py` refuses anything else for them.

- **One clock for the shop and the books.** Call `FrontSim::AdvanceTo` once per in-game hour in place of `LaunderingSim::AdvanceTo`, never both. One call for a whole week gives the same as a call an hour.
- **Buying it.** `Buy` takes the down payment from the bank and hands you the place with everything that's wrong with it. The seller's share leaves each week's takings before your pay, so it never explains street cash. `PaySeller` pays more, sooner. A front bought outright with `LaunderingSim::BuyFront` has no shop, and works as it did.
- **One on terms.** A second front of the same kind can't be bought on terms: `LaunderingSim::BuyFrontOnTerms` answers `AlreadyOwned`, and `Buy` answers `AlreadyYours`. Buying at the whole price is unchanged.
- **Your hands.** `Mop`, `ClearLint`, `FixMachine` or `CallRepairman`, `Fold`, `FillTable`, `SayHello`. Each says why when it can't be done. None of them has to be: the attendant keeps the place going.
- **What turns up.** It goes in your pocket. `ReturnFind` gives it back when its owner is in, and `KeepFind` keeps it.
- **The page.** `PageOf` is everything the Sunday screen shows, and holds the line back unless somebody has learned to see it. Take the cash out of the jar once `WritePage` says Done. Nobody has to write one: the attendant writes what was in the coin boxes.
- **A page that fit.** It stays forgiven only while the till holds exactly what was written. Cash put through the till any other way that week waits for the investigator, like a page that doesn't add up. Lorna's words go by the till too.
- **A bad page waits.** `AdvanceTo` keeps it from the case file until the investigator has been. The letter always comes at least a day before he does. Ask `QuestionNow`, then call `Answer`, and hand its signals to the case file as usual. If nobody answers, he leaves when his wash is done.
- **Locked up.** `CustodySim::Follow` calls `LockedUp` when the player is booked and `CameHome` when they're home. While they're inside the investigator doesn't write. A visit announced and due by the day they get home is put off (`Front.Visit.PutOff`), and a new letter comes once they're home. A visit already under way goes on. The day is `FFronts::AwayUntilDay`, saved as field 4 of section 66.
- **An old page still counts after an arrest.** What he writes on the day of his visit is new evidence. Dropping what waits at a sentence would make the week before court free ([decision N8](../../docs/design/fronts.md#decisions-for-the-director)).
- **Practice.** Two of its events are practice for Bookkeeping. Send them on with `SkillSim::PracticeEvent` under their names in `EventNames`: `Front.Week.Clean`, and from Update 2 `Front.Audit.Passed`.
- **It lands where the design says.** Seven kinds of owner play twelve weeks through this code, and their takings come out within a few percent of the design page's table. Those twelve weeks take less than a thousandth of a second.
- **A damaged save.** The shop's clock goes by the bank's clock, since they only ever move together. A shop with a day still to come is brought back to today when the shops next run.

What it leaves to later: the row structs, a component, the room, the words on screen, staff and the other fronts (Update 2), and the three things the design page lists as left for later.
## How the deputy test works, in short

This is one hour, for after stage 2: the player is the sheriff's deputy, working one case at the Halcyon. It's a test of whether that's fun, before anybody plans a cop career ([the design](../../docs/proposals/solo-cop-career.md#the-first-test-the-other-side-of-the-door), and [the roadmap](../../docs/roadmap.md#the-deputy-test-one-hour-as-a-cop)). `DT_GameRules` names a row of `DT_DeputyRules` in its `DeputyRules` column. Every preset says `None`, so every call does nothing.

- **Two doors that look alike.** 2C is growing. 1B brews beer and has done nothing wrong. Each has a file, and on the first morning both have a tip and one more card.
- **A block buys one thing.** Legwork (`Work`), going back to check a card (`FollowUp`) or a knock (`Knock`). Three blocks a shift, three shifts. Checking a card makes it count in full, or shows it was wrong and clears 1B.
- **A knock needs a true reason.** The player picks a card, and the server checks it: about this door, and still counting. With any other reason nothing that door gives can be used, and nothing that came from it either. At 1B it clears nobody: the block is gone, and you can come back with a better one.
- **Catching a lie.** 2C says a few things (`DT_DeputyClaims`), and one card breaks each lie. The right one becomes a card of its own. Wrong ones use up their patience, and a lawyer ends the talk for good.
- **2C notices.** Knocks, questions and a night with a signed warrant add up. `MoodOf` says how 2C looks from the street: easy, wary or dark. Dark means the plants and the cash are gone and the stash has moved, and the deputy can see that before spending a search on it.
- **The judge says why.** `AskJudge` takes at most six cards, and its answer has one note for each. "Come back with more" is for a page that's close. When she signs a page that one argument in court would undo, `bThin` says so, and coming back another shift with more replaces the warrant.
- **The clock on the wall is the shift.** A search gets `SearchSecondsPerBlock` for every block left, so asking early or waiting for the morning buys time. A spot can be missed, by the same roll the police make in the player's own home (`StashSim::Overlooked`), unless a lead gave it away. Deputy Coombs looks in one spot for free.
- **The last page.** `PageOf` says what was found, what was missed, and what held up. The defense takes away the kind of card that hurts most, by the same rules as the player's own lawyer, and a warrant that leaned on it falls with everything it found.
- **What the tests play.** Every order the hour can go in. There's never a warrant on the first shift, there are 15 different sets of leads that get one on the second, some without the bin and some without a knock, and 1B can never be raided. A second try never has the stash in the same place.

What it leaves to later: the row structs, a component, the search as a scene, voices, and everything in the wider career.

## The week playthrough, in short

`Tests/WeekPlaythroughTests.cpp` plays demo version one from planting to the morning after the first rent, the way a player would: every in-game hour the plant grows, and every ten in-game minutes the player looks up to water, move the lamp, cut and trim, bag an accepted order, answer a text or open the door. It plays each week 100 times with different random seeds, for five kinds of player:

| Player | Plant care | Trim and bags | Selling |
| --- | --- | --- | --- |
| careful | looks every hour, keeps the lamp at its best height | clean trim, exact bags | the phone's starting price, meets hagglers halfway |
| casual | looks every 3 hours, moves the lamp only when it's clearly wrong | so-so trim, bags within 0.2 g | the same |
| careless | looks twice a day, leaves the lamp hanging | sloppy trim, rushed bags | the same |
| impatient | looks every 2 hours, cuts before ripe, sleeps as soon as there's nothing to do | good | the same |
| pushy | like careful | like careful | $11 a gram and holds the price |

It also plays the changes weighed in [the quiet opening days proposal](../../docs/proposals/opening-days.md) (a faster grow, shorter days, a stash jar of product in the closet, sleeping through the wait and more), each 100 times for the careful, casual and careless players, on copies of the tables in memory, so trying one never changes a table.

It fails only if the systems disagree: a gram or a cent goes missing between the harvest, the bags, the sales and the jar, a bag the scale calls exact gets a remark at the door, a reload changes the week, or version one shows any heat. The balance numbers it prints are for tuning, and never fail a test.

The reloads go through the real save code, the way the game will use it. Each action writes what it changed in one save action: planting saves the pot and the seed count, sealing a bag saves the tray, the shelf of bags, the baggie count and the scale together (and names the product on the first bag), and each round of texts, knocks, sales and rent saves the cash jar, orders, bills and shelf together, so a sold bag leaves the shelf in the same action that puts its cash in the jar. With skills switched on, the player's skills go in the same save action as the work that gave the practice. Each night, and once in the middle of day 4, the test reopens the save, rebuilds every one of those from the file and plays on. Only the player's own memory is carried across by hand: which bag is for whom, and what is still to bag.

## The session log and its replay, in short

`Public/Playtest/SessionLog.h` and `Private/Playtest/SessionLog.cpp` are the format of the text file the game writes during a playtest: a copy of the save at the start, then one line for every call into a model and everything that came of it. `Tests/SessionReplay.h` reads one back and makes the same calls again, so it ends with the same plant, bags and cash, and it names the first line where the log and the replay part ways. `bash Tools/replay-session.sh` builds it into a report. The design, the list of lines and how to hook it up in build week 9 are in [the session log](../../docs/playtest/session-log.md).

The tests replay 200 weeks played by the five simulated players from the log's text alone: fresh runs, runs with a stash jar, runs carried on from a save on day 6 and runs with trays that dry. Each has to end with the same pot, trays, jar, bills and bags, byte for byte, and a line that goes missing or a table that changed has to be noticed. Writing the log never changes the week.

That found one bug in the selling model. The minute a regular's next text came depended, by a hair of rounding, on how often the clock ticked, so the same week could go differently in the game (which ticks every second) and in a replay. The order's minute is now worked out the same way however the clock moves.

## Run the tests on your PC

```fish
bash Tools/test-sim.sh
```

It needs a C++ compiler, which CachyOS has once `base-devel` is installed (`sudo pacman -S --needed base-devel`). It takes a minute or two and ends with a line that says how many tests passed: all of them. GitHub runs it on every push too.

## Switch it on in Unreal (build week 1)

These steps are written ahead of time and haven't been tried in the editor yet. Claude will help with any build errors.

1. **Enable the plugin.** Close the editor. In `FeloniousActivity.uproject`, add `{ "Name": "FeloniousSim", "Enabled": true }` to the `Plugins` list (or ask Claude to). Then run `bash Tools/generate-project-files.sh` and `bash Tools/build-editor.sh`, and open the editor with `bash Tools/open-editor.sh`. Under **Edit → Plugins**, **Felonious Sim** should now show as enabled.
2. **Import the data tables.** In the Content Browser, open `Content/FeloniousActivity/Data`, click **Import**, and pick `Data/Growing/DT_PlantStrains.csv`. Choose **DataTable** with the row type **Plant Strain Row**. Do the same for `DT_PlantRules.csv` with **Plant Rules Row**. Keep the names `DT_PlantStrains` and `DT_PlantRules`. After editing a CSV later, right-click the table and pick **Reimport**.
3. **Give the pot a plant.** Open `BP_Plant`, click **Add**, and add **Plant Growth**. In its Details panel set **Strain** to `DT_PlantStrains` / `ShortNotice` and **Rules** to `DT_PlantRules` / `VersionOne`. Then click **Class Defaults** and tick **Replicates**: a plain actor Blueprint doesn't replicate by default, and without it the plant never shows in the second window. Tick it on the tray Blueprint too when it comes.
4. **Try it with the test clock.** Still in the Details panel, tick **Run Own Clock** and set **Real Seconds Per Game Hour** to `0.5`. In the Event Graph, on **Event BeginPlay**, draw the plant once from the component's **Get Look** (scale the plant mesh by **Size** and print **Stage**), then bind **On Look Changed** to do the same. Unreal only sends a change, so in the second window **On Look Changed** never fires while the plant still looks like the default (an empty pot, say); drawing once at Begin Play makes the first frame right either way. The tray works the same way with **Get View** and **On View Changed**. Press **Play**: the plant should sprout, grow and turn Ripe in about 45 seconds. It needs light, so call **Set Lamp** on Begin Play with the starter lamp's numbers (Light Output `0.35`, Best Distance Cm `40`, Burn Distance Cm `25`), a height of `90` and Lamp On ticked. It also needs water: on Begin Play, add **Set Timer by Event** with **Time** `12` and **Looping** ticked, and have its event call **Add Water** with `0.5`. Without that it dries out and dies first. At 90 cm it ripens on a weak light, tall and thin with small buds. Try `45` too: the leaf tips burn as it grows into the lamp, and it dies after about three game days. Raising the lamp as the plant grows gives the best harvest; that comes with the lamp controls.
5. **Two players.** In the Play menu, set **Number of Players** to 2 and **Net Mode** to **Play As Listen Server**. Both windows should show the plant at the same stage and size. Only the server window changes it: a client calling **Add Water** directly does nothing, which is correct. Players will act through server-checked abilities later.

### Try broken nights in Unreal (demo version 4)

These steps are written ahead of time and haven't been tried in the editor yet. They need a strain that flowers by light and a rules row with the rule on. `VersionOne` has it on too, with two broken nights to male flowers.

1. **A plant that can have them.** On `BP_Plant`, set **Strain** to `DT_PlantStrains` / `QuietNeighbor` and **Rules** to `DT_PlantRules` / `Standard`. Press **Play** and open [the debug room's console](../../docs/guides/debug-room.md).
2. **Get it flowering.** Type `fa.Flower`. The plant grows, watered and fed, to the hour it starts flowering.
3. **Break its nights.** Type `fa.Nights 1`. It answers with the night trouble: each broken night adds 38% for Afghan Kush. After the third it says `Male flowers, open in 24 in-game hours unless picked off.`, **On Grew Male Flowers** fires, and **Get Look** has **Male Flowers** ticked. On a plant that isn't flowering, or on Northern Lights Auto, it says why nothing happened.
4. **Pick them off, or don't.** Type `fa.PickFlowers` within the day, or call **Pick Male Flowers** from a Blueprint: it returns true and **Male Flowers** is unticked. Left alone (`fa.SkipHours 24`), **Male Flowers Open** climbs to 1 and **On Male Flowers Opened** fires. After that the flowers can't be picked.
5. **The real way.** Without the commands, switch the lamp on for one of the dark hours three nights running. **On Night Broken** fires once for each of those nights, 24 in-game hours after the plant's last whole night ended, which on a steady timer is when the lamp comes on the next morning. Straight after `fa.Flower` the plant is still in the night it started flowering in, and that one counts like the rest. **Let Room Light In** on the component (`fa.RoomLight`) does the same as a lamp hour, but only for a rules row with a `RoomLightLevel`, such as `GrowersCut`. In a Blueprint, **Debug Break Nights** and **Debug Describe Nights** on the component do what `fa.Nights` does.

On `VersionOne` an open male flower makes the buds fill more slowly (`OpenMaleFlowersBudGrowth`). On the other rows the plant component doesn't keep genes yet, so in Unreal an open male flower changes nothing about the harvest there. The seeds, the lighter buds and the lower strength are in the simulation, and reach Unreal when demo version 4 gives the component its genes: call `AdvancePlantHour` there in place of `AdvanceGameHour`. It asks every in-game hour, because a plant loaded with its flowers already open fires no **On Male Flowers Opened**.

## Switch on selling in Unreal (build week 14)

These steps are also written ahead of time and haven't been tried in the editor yet. The plugin must be on (step 1 above).

1. **Import the tables.** Into `Content/FeloniousActivity/Data`, as in step 2 above. Keep the file names.

   | CSV | Row type |
   | --- | --- |
   | `Data/Core/DT_GameRules.csv` | **Game Rules Row** |
   | `Data/Economy/DT_Customers.csv` | **Customer Row** |
   | `Data/Economy/DT_PackageSizes.csv` | **Package Size Row** |
   | `Data/Economy/DT_GradePrices.csv` | **Grade Price Row** |
   | `Data/Economy/DT_Bills.csv` | **Bill Row** |

2. **Give the game an economy.** It belongs on the game state Blueprint, so every player gets it. Until the project has one, make a stand-in: in the Content Browser, **Add → Blueprint Class → Actor**, named `BP_EconomyTest`. In its **Class Defaults** tick **Replicates** and **Always Relevant**. Click **Add** and add **Economy**. In its Details panel set **Game Rules** to `DT_GameRules` / `VersionOne`, and **Customers**, **Package Sizes**, **Grade Prices** and **Bills** to the four economy tables. Set **Seed** to `1`, so the week below plays the same every time. Drag `BP_EconomyTest` into the level.
3. **Play a week with the test clock.** Tick **Run Own Clock** and set **Real Seconds Per Game Hour** to `0.5` (a game day every 12 seconds). In the Event Graph, select the Economy component and add its **On Economy Event**. Drag off **Event**, choose **Break Economy Event**, and add a **Switch on EEconomyEventType** on **Type**:
   - **Order Texted:** call **Answer Order** with the event's **Order Id** and **Accept** ticked.
   - **Visitor Arrived:** call **Debug Offer Bag** with the **Order Id**, **Grams** `7` and **Grade** Good. It's a test key that makes up a bag; the real handover passes the bag the player holds.
   - **Haggle Started:** call **Answer Haggle** with the **Order Id** and **Hold Price** unticked (meet in the middle).

   Before the switch, **Print String** the event's **Type**, **Customer**, **Line**, **Bag Line** and **Amount USD** (join them with an **Append** node). Also print **Get View**'s **Day** and **Cash USD** once on Begin Play, then add **On View Changed** and print the same. Press **Play**. With seed 1 you should see:
   - **Day 1:** Lenny's first text (line `FirstOrder`), a knock at 9 p.m., a counter-offer of $63 (`Haggle`), then a sale at $67 (`MetInMiddle`). The jar goes from $60 to $127.
   - **Days 2 and 3:** Kai, then Nadia, each pay $35 (`Thanks`, with `HeavyBag`: 7 g is twice the eighth they asked for). **Day 4:** Lenny again, $67.
   - **Day 6:** the rent reminder in the morning ($160), and Kai buys again. **Day 7:** Lenny buys again.
   - **When day 7 ends** (about 80 seconds in): `RentTaken`, $160 out of the jar, leaving $206.

   If the numbers differ, check that Seed is 1 and the tables were imported from the CSV files unchanged, then ask Claude.
4. **Miss the rent.** After **Event BeginPlay**, add a **Delay** of `75` seconds, then call **Debug Set Cash** with `0`. Play again: Lenny's $67 on day 7 isn't enough, so when day 7 ends you see `BillMissed`, then `Evicted` (line `EvictedPlain`), and after that no more events come: the run is over. Remove the Delay when you're done.
5. **Two players.** Set **Number of Players** to 2 and **Net Mode** to **Play As Listen Server**. Both windows should print the same events and the same cash, the server's lines starting with `Server:` and the other's with `Client 1:`. Only the server answers orders: in the client window, the Answer Order, Debug Offer Bag and Answer Haggle calls do nothing, which is correct. Players will act through the phone and the door, using server-checked abilities, later.

Selling isn't joined to the rest yet. The scale and the bags (build weeks 11 and 12) will hand the server's own sealed bag to `OfferSealedBag` in C++, so the customer always gets the bag's true weight and sealed grade, never a number from a player's game. The game clock (build week 4) will call **Advance To Minute** instead of the test clock. With **Save And Load** ticked (build week 20), the economy saves the jar, the regulars, the orders and the rent as they change, and a run carries on after a restart; see [Saving.md](Saving.md).

## Try regulars who remember in Unreal (demo version 3)

Also written ahead of time and not tried in the editor yet. Do the selling steps above first, with `BP_EconomyTest`.

1. **Import two more tables** into `Content/FeloniousActivity/Data`: `Data/Economy/DT_TrustRules.csv` as **Trust Rules Row** and `Data/Economy/DT_TrustEvents.csv` as **Trust Event Row**. Reimport `Data/Story/DT_Barks.csv` too, which gained the regulars' memory lines.
2. **Switch memory on.** On the Economy component, under **Regulars**, set **Trust Rules** to `DT_TrustRules` / `Demo` and **Trust Events** to `DT_TrustEvents`. There is no version 3 preset in `DT_GameRules` yet, so under **Debug** set **Play As Demo Version** to `3`: version one's rules with version 3's customers and memory. Set it back to `0` and memory is off again, even with the tables set.
3. **Short Lenny.** In the test Blueprint from step 3 above, change **Debug Offer Bag**'s **Grams** to `6`. Lenny orders a quarter (7 g), so his bags are light; Kai's and Nadia's eighths (3.5 g) are generous. Add the event's **Memory Line** and **Trust Event** to the Print String. With Seed `1` you should see:
   - **Day 1:** Lenny buys, with Bag Line `LightBag`, and a `Remembered` event with Trust Event `LightBag` and Trust Change `-8`.
   - **Days 2 and 3:** Kai, then Nadia, get `HeavyBag` and remember it (`+3`).
   - **Day 4:** Lenny's text has Memory Line `OrderAfterLightBag` ("I weighed the last one…"), and his knock has `DoorAfterLightBag`.
   - **Day 6:** Kai's text has `OrderAfterGoodBag`, and his knock `DoorAfterGoodBag`.
   - Set **Grams** back to `7` and play again: Lenny's day-4 text has no Memory Line. That difference is version 3's test.
4. **See what they remember.** After a few days, call **Debug Describe Regular** with `Lenny` and Print String the result: his trust, what he owes and each memory with how vivid it still is. **Debug Set Trust** sets a regular's trust, to try how trust changes orders, prices and tips without playing weeks.
5. **Bring a friend in.** Call **Introduce Friend** with `Stranger`: a `Referred` event from Kai follows, with no line, and Tobes texts from the next day on. A second call does nothing.
6. **Two players.** As before, both windows print the same events. The memory itself stays on the server: other players only see the events and, in the view's **Regulars**, who owes you what.

When the phone and the door show lines, they use **Memory Line** when it isn't None and the speaker has a line for it, and **Line** otherwise. When **Trust Level** is Wary or Loyal, try that situation with `_Wary` or `_Loyal` added first. **Memory Detail** is the memory's number in plain units, for tokens such as `{MemoryWeight}` or `{MemoryMinutes}`. A small "Lenny will remember that" hint can come from each `Remembered` event.

## What hasn't been tested in Unreal yet

Everything Unreal-specific: building the plugin, the data table import, the components in the editor and in play, and replication to a second player. The models those parts call are fully tested.

The Unreal-facing files are checked on every push without Unreal:

```bash
python3 Tools/check-unreal.py
```

It applies Unreal's rules for its own types, and compiles every file of the plugin against stand-in headers with the compiler version Unreal 5.9 uses. That catches most typing mistakes, missing includes, clashing names and wrong print codes. [What it can't see](../../Tools/unreal-stubs/README.md#what-it-cant-see) lists what is left for the first real build.

Two things to know when adding to the plugin:

- **Match a table's names with `FindModelName`** (`Public/Core/ModelNames.h`), not as text. Unreal's names ignore capitals, and a packaged game may give a name back in other capitals than the editor does.
- **The models are for this plugin only.** Their functions aren't marked `FELONIOUSSIM_API`, so calling one straight from the game's own module stops the build with *undefined symbol*. Go through a component, or add the mark to that function.
