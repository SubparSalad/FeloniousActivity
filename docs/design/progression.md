# Long-term progression

How the player grows across the whole game, from a broke start in one room to the way out: skills that improve by doing, what unlocks when, how getting caught feeds back into the climb, and how many real hours it all takes. Numbers like #206 are idea numbers in the [design doc](https://claude.ai/artifact/Ptj1GLUosdvbepAJHhhn6y); E, G and L numbers are decisions in the economy, growing and law designs.

**Status: design, with the skills code built ahead and switched off.** Stage 1 uses none of this. Version one only switches skill growth off (`SkillXpScale` 0 in `DT_SkillRules`), so the fun check measures the game and not a number going up, and a test plays whole weeks to prove it changes nothing. Skills by doing arrive with demo version 4 and stage 3 ([how the code works](../../Plugins/FeloniousSim/README.md#how-skills-work-in-short)); the rest arrives with the release named on each row. Every number lives in the tables in [`Data/Progression/`](../../Data/Progression/), and `Tools/pacing.py` checks the climb on every push.

## The short version

- **Three tracks, no character level.** Skills (what you can do), standing (who trusts you) and holdings (what you own). There is no XP bar for the character. Unlocks come from money, contacts and reputation (G30).
- **Skills grow by doing and give information, not power.** Eleven skills, 0 to 10. A level shows you something earlier or more clearly, opens a dialogue answer or a do-it-yourself route. It never makes a plant bigger or a sale safer by itself.
- **People or practice.** Everything you unlock has a route through a person, who costs money or a favor and might talk, and usually a route through practice, which is free but slow. Nothing waits on grinding alone; the data check refuses it.
- **Getting caught takes holdings, never skills.** A raid takes what it finds; prison takes most of your business but gives practice, contacts you can only meet inside, and a way back.
- **Realism lives in the dollars and in the clock.** Every mode runs on Real pace: E9's real-world dollars per in-game day, on a 48-minute day that nobody skips. The first $1,000 comes after about 18 real hours and the way out after about 240. Game pace, the 14-day demo's faster clock, stays in the tables as the comparison (about 6 and 75).
- **Decided:** Real pace by default in solo, co-op and on community servers, the director's choice on 21 December 2026 (decision P1 below). The one-room demo keeps its own clock and sleep.

## Three tracks

| Track | What it is | How it grows | What can take it away |
| --- | --- | --- | --- |
| **Skills** | 11 skills from 0 to 10, per player | Doing the work (#206), lessons from contacts (#202), study and prison routines | Only a new season or a new run. On Hardcore, a skill unused for 14 in-game days loses progress inside its level, never the level itself (#214). |
| **Standing** | Contacts who answer your call, a title others see (#251), your record, and later faction respect (#151) | Keeping promises, fair weight, keeping quiet in questioning | Time inside, talking, a bad title |
| **Holdings** | Cash, the secure stash, rooms, gear, cars, crew, fronts and blocks | Money spent through unlock routes | Raids and sentences, by [DT_CaughtCarryover](../../Data/Progression/DT_CaughtCarryover.csv) |

Late game changes the job (#96): the ladder below goes from doing everything yourself to managing people who do it, the way the time-card ladder in [M8 Hours in the day](../mechanics/08-hours-in-the-day.md) describes.

## Skills that improve by doing

| Skill | Grows by | Gives | Teacher | Arrives |
| --- | --- | --- | --- | --- |
| Post-harvest | Trimming, weighing, bagging, drying and curing | Readouts that show the window's edges, then the perfect band, and faster bagging | Plumber | Named in stage 1, grows from demo version 4 |
| Engineering | Building stashes, fixing gear and fitting upgrades | Fewer failed builds, then self-wired grow rooms and self-built compartments | Electrician | Named in stage 2, grows from version 4 |
| Horticulture | Watering, checking, feeding and harvesting | A plant's needs show earlier and harvest guesses land closer | Denise at the garden store | Version 4, stage 3 |
| Street smarts | Meeting new buyers, reading strangers, staying calm at a knock or a stop | Trouble shows earlier and wary answers open | Old head | Stage 3 |
| Charm | Haggling, keeping regulars happy, talking to neighbors | Better haggles, warmer neighbors, more referrals | Realtor | Stage 3 |
| Driving | Runs that end without incident | Faster runs, calmer stops, longer routes | Mechanic | Stage 3 |
| Bookkeeping | Closing the ledger, keeping a front's books | Fewer flags, and a clear view of what a front can wash (#27) | Accountant | Stage 3 |
| Breeding | Crossing strains, keeping mothers | Parent traits show on seeds; crosses come out true | Seed breeder | Update 1 |
| Chemistry | Cooking invented products at a lab station | Wider safe windows, fewer ruined batches (content rule 2) | Retired cook | Update 1 |
| Intimidation | Collecting debts and standing firm in tense talks, without a fight | Debts paid on time, firm answers that land | Lifer | Update 2 |
| Legal knowledge | Questioning, court, parole meetings, the prison library | Lower bail, shorter sentences, parole options, at the top clearing your record | Lawyer | Update 3 |

The skills come from the growing design's list (G30: horticulture, breeding, post-harvest, chemistry, engineering), the dialogue checks in #152 (street smarts, charm, intimidation, legal knowledge), the car (#50) and the ledger (#228). Crafting already names Post-harvest, Engineering and Chemistry in `DT_Recipes`; this design adds the other eight.

### How practice works

- **The curve is shared.** Reaching level *n* takes 40 × (1.6ⁿ − 1) / 0.6 practice: 40 for level 1, 104 for 2, 206 for 3, 632 for 5, 1,723 for 7 and 7,263 for 10. The crafting model already uses this curve; it now reads it from `DT_SkillRules`, so every skill climbs the same way.
- **Practice comes from doing.** Each row of [DT_SkillXp](../../Data/Progression/DT_SkillXp.csv) is one source: a game event (`Grow.Plant.Watered`), a recipe (its XP stays in `DT_Recipes`), an hour of study, a lesson, or teaching someone else. A botched craft still gives half (crafting design).
- **Repeats count less.** The same event gives full practice five times in an in-game day, then each repeat is worth 0.8 of the one before. Bagging forty eighths in a row isn't the way to get good; a varied day is. The count resets each morning.
- **The self-taught cap.** Practice alone takes a skill to level 7 at full pace. Above that, practice counts at a quarter unless a teacher has given you a lesson, and each lesson lifts the cap by one level. Mentors teach for cash or a favor (#202), so the top levels cost a relationship, not just time.
- **What a level gives.** [DT_SkillMilestones](../../Data/Progression/DT_SkillMilestones.csv) has one row per level that matters, with the line the player reads, such as "A thirsty plant shows you half a day before it droops." Effects are information (earlier warnings, closer estimates, readouts), small edges (a few percent on a haggle), dialogue answers, do-it-yourself routes and, at level 8, teaching crew. Crafting's own per-level bonuses stay in `DT_CraftRules`, and the reveal levels there and here are checked to match.
- **Gear or practice.** Some milestones give for free what a tool gives for money: at Horticulture 8 you can read the harvest day by eye, which the $9 loupe also does. Either way works.
- **Dialogue checks show their price.** A check (#152) shows the level it needs before you choose. There is no dice roll: you have the level or you don't. Nerve (M9) lowers your effective level for checks while you're shaken, by a composure penalty that M9's `DT_NerveBands` gets when the first check is built; this design proposes one level at 60 to 84 and two at 85 and over. Asking for a lawyer is open to everyone at any level.
- **Perks and flaws** at character creation multiply practice in one skill (see below).
- **Co-op.** Each player has their own skills, kept on their player state and saved under their ID inside the host's run ([multiplayer plan](../multiplayer.md)). Skills never travel between runs, so nothing earned in a friend's run comes back to yours. Skill only changes on the server, from server events; no client ever sends an XP number.
- **Content rule 3.** No practice comes from using product. The data check refuses any practice source in a product-use event family.

### How long skills take

From `python3 Tools/pacing.py --markdown`, for a player who does that work as their main job. Hours are real hours of play. "Self-taught / with lessons" splits where the self-taught cap matters.

**Real pace**

| Skill | XP per in-game day | Level 2 | Level 5 | Level 7 | Level 10 | A year inside |
| --- | --- | --- | --- | --- | --- | --- |
| Post-harvest | 25.6 | 3 | 20 | 54 | 746 / 227 | 480 XP, level 4 |
| Engineering | 12.7 | 7 | 40 | 109 | 1505 / 458 | 720 XP, level 5 |
| Horticulture | 26.8 | 3 | 19 | 52 | 714 / 217 | 720 XP, level 5 |
| Breeding | 6.8 | 12 | 75 | 204 | 2831 / 861 | nothing |
| Chemistry | 0 | | | | | no practice rows yet (its recipes come with its release) |
| Street smarts | 9.6 | 9 | 53 | 144 | 1990 / 605 | 480 XP, level 4 |
| Charm | 17.0 | 5 | 30 | 81 | 1124 / 342 | nothing |
| Driving | 19.5 | 4 | 26 | 71 | 980 / 298 | nothing |
| Bookkeeping | 10.1 | 8 | 50 | 136 | 1892 / 575 | 400 XP, level 4 |
| Intimidation | 11.5 | 7 | 44 | 120 | 1662 / 505 | 360 XP, level 3 |
| Legal knowledge | 2.0 | 42 | 253 | 689 | 9554 / 2905 | 960 XP, level 5 |

On Game pace every cell would be 3.2 times shorter (the same in-game days on a faster clock); `python3 Tools/pacing.py --markdown` prints both. What this says:

- Your main skill reaches level 2 in the first session or two, level 5 after about 20 hours (two weeks at 12 hours a week) and level 7 after about 55 (a month). Mastering it with a teacher takes about 220 hours, about as long as the whole climb (240). Over one run a player masters one skill, two at most, and leans on crew and contacts for the rest, which is what pushes them from doing to managing.
- Legal knowledge barely grows outside. It is the prison skill: a year in the library gives level 5.
- Chemistry has no practice rows yet because its practice is the Update 1 lab recipes. They're designed in [the invented product line](products.md#skills-and-teachers), with how many weeks each level takes, and join `DT_Recipes` when that update is built.

## Unlocks: people or practice

Every room, car, front, crew member, service and path in [DT_Unlocks](../../Data/Progression/DT_Unlocks.csv) has one or more routes. Rows with the same `Grants` value are different routes to the same thing.

| Thing | Through a person | Through practice | With money alone |
| --- | --- | --- | --- |
| Smell-proof bags | The Plumber shows you (version 4) | Post-harvest 4 | |
| A lawyer | Retainer, about $3,300 | Represent yourself at Legal 6 | The public defender, free |
| A car | | | $600 dirty from a private seller, or $4,000 clean from a dealer |
| A grow room | The electrician wires it for $2,500 | Engineering 6 and $600 of parts | |
| A hidden compartment | The mechanic, $3,000 | Engineering 8 and $800 of parts | |
| Breeding | The seed breeder | Horticulture 7 | |
| The lab | The retired cook, $5,000 | none: chemistry needs a teacher to start | |
| A trimmer on the crew | Through the Plumber | Train one yourself at Post-harvest 8 | |
| A stash house | The realtor, $20,000 clean | | $26,000 dirty, and the case file notes it |
| A second front | The accountant | Bookkeeping 6 | |
| A cleared record | The lawyer, $8,000 after 60 clean days | Legal 10 | |
| A block of your own | | | Half its sales, somebody posted there, and $45,000 saved. You keep the money |

The rules, all checked by `Tools/check-data.py`:

- **Nothing waits on grinding alone.** A thing reachable only by practice fails the check.
- **The player is told.** Every practice route has a milestone row whose text the player reads when they reach the level.
- **One price for one thing.** Equipment and fronts bought outright take their price from `DT_Equipment` and `Data/Money/DT_FrontTypes`, not from here. The stage 3 front is the [laundromat](fronts.md).
- **Money has a color.** A cost says whether it takes dirty money, clean money or either. Spending dirty money above your Cover (economy design) feeds lifestyle heat, so the cheap route is often the loud one.
- **A rung asks for the savings the ladder planned.** The $45,000 for a block is the Operator's `MoveUpUSD` in `DT_Rungs`, and the check fails if the two differ.

A `Cash` requirement counts cash and bank together, so washing your money never sets you back. `Clean` counts the bank alone.

### Contacts

[DT_Contacts](../../Data/Progression/DT_Contacts.csv) holds the people. Each has a way to meet them (three regulars for the Plumber, three visits to the garden store for the clerk, ten regulars before the old head trusts you), what they teach, what a lesson costs (cash or a favor such as "carry a message, no questions"), who introduces them, and a talk risk with the same meaning as a customer's. The more doors a contact opens, the more they know, so the people route is faster and riskier, and the practice route is slower and quieter.

The Plumber is the demo's character. The others are new; the story thread gives them names, ages (all adults) and voices, and links them through `DT_Characters`.

### What unlocks when

| Release | What opens |
| --- | --- |
| Stage 1 | Nothing new. The closet, the scale and the door. |
| Stage 2 | The lawyer and the public defender, the floorboard stash (Engineering is named), and getting caught: warnings, raids, bail and jail. |
| Stage 3 | Skills by doing, the house, [the car and delivery](vehicles.md), the first front, the Plumber's, garden clerk's and old head's lessons, titles, and the Broke and City block starts. |
| Stage 4 | The other backgrounds, perks and flaws. |
| Update 1 | Grow rooms, compartments, wholesale through the Connect, breeding, the lab. |
| Update 2 | [Crew](crew.md), stash houses, the second front, the launderer, intimidation. |
| Update 3 | The prison routines and the teachers inside, courts, parole, clearing your record. |
| Update 4 | Community servers, on the same Real pace as solo and co-op. |
| Later | Blocks and factions, and the licensed way out (#158). |

## The ladder: broke start to the way out

[DT_Rungs](../../Data/Progression/DT_Rungs.csv) is the climb in seven rungs. The ledger names the rung you're on; the numbers are what `Tools/pacing.py` simulates.

| Rung | The job | Starts when | Who builds the case | Arrives |
| --- | --- | --- | --- | --- |
| The closet | One plant, weighed and bagged by hand, sold to the first names in your phone | Day 1 | Sheriff | Stage 1 |
| The door | Regulars text and you answer the door: two plants, a tent, a lamp worth having | $140 left after day 14's rent, the demo's moving-up ending | Sheriff | Stage 2 |
| On the road | A car and a phone full of orders across the neighborhood | You own a car | City narcotics | Stage 3 |
| Supplier | Pounds instead of ounces: you sell to sellers | The Connect deals with you | City narcotics | Update 1 |
| Operator | Crew, fronts and stash houses; you manage more than you do | Your first runner | State Bureau | Update 2 |
| Boss | Blocks, rivals and a name people say quietly | You hold a block and have $45,000 saved | Federal task force | Later |
| The way out | Go legit, hand it over or walk away (#158) | A license, or the story's endings | none | Later |

Each rung has weekly sales that ramp from a start to a full figure, a margin (the share of sales kept after product), weekly upkeep, and a move-up cost that the step to the next rung spends. Supplier at full sales keeps about $2,300 a week before laundering, which matches the economy design's mid-level week.

## Two pacings

Every mode runs on Real pace. Game pace stays beside it as the comparison, and it is the 14-day demo's clock. Both use the same economy per in-game day: E9's real 2026 dollars at real-life rates. Only the clock differs.

| | Real pace, every mode | Game pace, for comparison |
| --- | --- | --- |
| An in-game day | 48 real minutes (E9) | 24 real minutes, the demo's day |
| Sleep | Nobody can skip, as on a server | Skips 10 pm to 7 am, so a day takes 15 real minutes |
| Plants | 3.5 biological days per in-game day (G29 Standard) | 7 (G29 Arcade) |
| First own crop of Northern Lights Auto | Day 21, about 16.5 hours | Day 10, about 2.6 hours |
| First $1,000 earned | Day 23, about **18.4 hours** | Day 23, about **5.8 hours** |
| The door | 11.2 hours | 3.5 hours |
| On the road | 28 hours | 8.8 hours |
| Supplier | 54 hours | 16.8 hours |
| Operator | 102 hours | 32 hours |
| Boss | 175 hours | 55 hours |
| The way out | **240 hours**, about 20 weeks at 12 hours a week | **75 hours**, about 8 weeks at 10 hours a week |

[DT_Pacing](../../Data/Progression/DT_Pacing.csv) holds both rows, and `RealPace` is the default for solo, co-op and servers. `python3 Tools/pacing.py` prints this table from the tables; `--check` fails if a rung starts more than 25% from its target day or the first $1,000 leaves its band (15 to 21 hours on Real pace, 4.5 to 6.5 on Game pace). `Tools/check-repo.sh` runs the check, so GitHub does too.

**One honest finding.** E9 estimated the first $1,000 at 8 to 11 real hours on the realistic clock. That estimate assumed about 20 regulars from the start. A broke start begins with the Plumber and three regulars (economy design), and these tables ramp to about 25 regulars over the first three in-game weeks, so on the same clock the first $1,000 lands at about 18 hours. Reaching 8 to 11 hours would need regulars to arrive about twice as fast, which skips the slow, tense opening the one-room demo is built on. The director kept the slower ramp (decision P2). If that changes, the change is two cells in `DT_Rungs` (the door's starting and full sales), and the check will say whether it holds.

**The decision.** The director chose Real pace in every mode on 21 December 2026, over the recommendation of Game pace in solo and co-op. What that means for play:

- **Sessions.** A solo or co-op session is usually an hour or two, so the first $1,000 comes in about the ninth session, and the first crop you grow yourself is ready after about 16 hours.
- **Nights.** In the full game nobody skips the night: the whole 48-minute day plays, night included. The co-op plan's rule that the night skips only when every player sleeps then applies only where a preset still has sleep, which today is the one-room demo.
- **One clock.** Solo, co-op and community servers feel the same, so a player who moves from solo to a server keeps their sense of time. A server season of 8 to 12 real weeks (economy design) takes a dedicated player to Operator and the most dedicated to Boss, which leaves room at the top.
- **The one-room demo keeps its own clock.** Version one's 15-minute day and the 14-day demo's 24-minute day in `DT_GameRules`, with sleep to skip a quiet stretch, stay as the director chose them for the first ten minutes. Moving the 14-day demo to Real pace would make it about 11 hours long; that is a separate choice for stage 4.

## Getting caught feeds the climb

Getting caught opens play instead of ending it (#215). Nothing is safe forever and nothing is lost instantly (#214). [DT_CaughtCarryover](../../Data/Progression/DT_CaughtCarryover.csv) says what percent of each holding you keep after each outcome; outcomes stack, so a raid followed by an arrest applies Raid and then Bail. What the player does in between, from booking to the end of a sentence, is in [After the arrest](after-the-arrest.md).

| Holding | Warning | Raid | Bail | Jail | Prison | New name | New season | New run |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Skills | 100 | 100 | 100 | 100 | 100 | 100 | 0 | 0 |
| The secure stash | 100 | 100 | 100 | 100 | 100 | 100 | 0 | 0 |
| Contacts | 100 | 100 | 100 | 90 | 50 | 25 | 0 | 0 |
| Regulars, who drift back one a week | 100 | 80 | 70 | 50 | 10 | 0 | 0 | 0 |
| Dirty cash | 100 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| Clean money | 100 | 100 | 100 | 90 | 75 | 75 | 10 | 0 |
| Rooms and gear | 100 | 25 | 100 | 100 | 25 | 0 | 0 | 0 |
| Crew | 100 | 90 | 80 | 75 | 50 | 0 | 0 | 0 |
| Fronts | 100 | 100 | 100 | 100 | 75 | 0 | 0 | 0 |

The full table also covers unlocks, standing, product, vehicles, blocks, the record and open cases. The data check holds two lines fixed: skills are never lost to getting caught, and the secure stash survives arrest (#116).

- **A raid takes what it finds.** Dirty cash at home, product and the grow go; skills, contacts and the secure stash stay. The lesson is where you keep things, not that you lost.
- **Discovery shows your case** (L6). After an arrest the lawyer reads you the case file, so you learn what gave you away. That knowledge is progress too.
- **Prison is a place to practice** (Update 3). A sentence plays at 10 real minutes per sentenced year with a 3-hour cap (L17), and you choose a routine: the library (Legal knowledge), the garden (Horticulture, #553), the workshop (Engineering, #551, #552), the kitchen (Post-harvest), the yard (Street smarts and Intimidation) or classes (Bookkeeping, and teaching a class, #556). Each sentenced year counts as 40 in-game days of that routine. One year in the library gives Legal knowledge 5; three years with the jailhouse lawyer's lessons make you one. The lifer (#561) teaches the top levels of Intimidation, and only people inside can introduce you to some contacts (L28).
- **Skipping the sentence** in solo (L28) keeps half the routine's practice and none of the inside contacts, and the outside clock moves on.
- **Parole is a level** (L22). Parole meetings give Legal practice. Sixty clean days let the lawyer clear your record, which opens the licensed way out.
- **A new name.** After prison you can start over in a new town with your skills and your stash, but not your record, contacts or holdings.
- **Seasons** on community servers keep a legacy (#117): up to 10% of clean money, capped at $50,000 in the season rules. Skills start again with the season.

### The endings

The story's six endings come out of the three tracks. **Kingpin** is the top of the ladder, and what comes after it. **Legit** is the license: no convictions and $50,000 of clean money. **Informant** trades standing for freedom. **Locked up** is a sentence you don't come back from. **Dead** is the street's own ending. **Walked away** is leaving after the second act with modest savings, which costs little because street selling pays little.

## Starting points: backgrounds, perks and flaws

Character creation picks one place, one family money and up to one tie (#82 to #94) from [DT_Backgrounds](../../Data/Progression/DT_Backgrounds.csv), and perks and flaws (#207) from [DT_Traits](../../Data/Progression/DT_Traits.csv). The character creator reads both tables by row name; the look lives in the character file, and background, traits and skills live in the world save.

| Choice | Options | What they set |
| --- | --- | --- |
| Place | Farm county, suburb, city block, port town | Rent, wholesale and lifestyle heat multipliers, a starting skill or two (economy design) |
| Family money | Broke, working class, comfortable, wealthy | Starting cash, trust and allowance, Cover per month, the safety net when you're arrested, starting contact and regulars |
| Tie | Older sibling in the game, relative on the force, family business, grandparent's farm | A contact, a front or land, and the trouble that comes with it |

- Stage 3 ships one start, Broke on a city block, as the roadmap says (#82). The rest belong with the full character creator; this design suggests adding them to stage 4 on the roadmap.
- No background starts a skill above level 3, so nobody skips the early game.
- A family money row's `CoverPerMonthUSD` replaces the base Cover in `Data/Money/DT_MoneyRules`, which holds the Broke start's $1,200 until backgrounds are built.
- **Perks and flaws.** One perk is free; a second perk needs a flaw. Perks multiply practice in one skill by 1.25 (green hands, gearhead, steady hands, easy talker, born driver, head for numbers), start a skill one level up (street raised), or change something outside skills (forgettable face, cool head, early riser). Flaws do the opposite (jumpy, memorable face, heavy sleeper, owes money, loudmouth, bad with money, known to police, clumsy). No trait touches using product (content rule 3).

## Titles others see

[DT_Titles](../../Data/Progression/DT_Titles.csv) gives a title from how you work, measured over a window (#251): **Fair weight** for bags that are never light, **Light hands** when a fifth of them are, **Clockwork** for being on time, **Green thumb** for good harvests, **Ghost** for staying quiet, **Loud** for not, **The plug** at 30 regulars, **Stands up** for keeping quiet in questioning, **Old head** after 200 days in business and **Licensed** at the end. Titles change how customers, crew or everyone treat you. Police never see titles; the case file is its own thing. The numbers behind the titles are rows in [DT_TrackedStats](../../Data/Progression/DT_TrackedStats.csv), shared with the [achievements](achievements.md).

## Short session goals

Every session should end near something (#220). The ledger shows three next steps: the next skill level ("Horticulture 3 in about four days of tending"), the next rung ("the door needs $140 saved"), and the nearest route ("the Plumber will show you Mylar bags once you have three regulars"). On Real pace a new level, contact or route comes about every one to two real hours early on, roughly one a session, and every few sessions later. That is why the ledger always shows the three closest steps: a session that ends without a new level should still end next to one.

## Build order

| When | What gets built | Done when |
| --- | --- | --- |
| Stage 1 (now) | Nothing but the switch: `SkillXpScale` 0 in the `VersionOne` row | The existing sim test passes: fifty perfect trims leave you at level 0 |
| Stage 2 | Warning, raid, bail and jail carryover; the lawyer routes | A raid in the playthrough test removes dirty cash and product, and every skill is unchanged |
| Demo version 4 and stage 3 | Built ahead, switched off: a plain C++ skill model with repeats, the cap, lessons, rust, prison routines and what getting caught keeps, joined to growing, crafting and selling, and its save section (section 50, player state: one entry per player's save id, each skill saved by its `DT_Skills` row name, never by position; see [Saving.md](../../Plugins/FeloniousSim/Saving.md)). Still to come: the Post-harvest, Engineering and Horticulture milestones; the street skills; contacts and routes for stage 3; titles; the ledger's next steps | A 100-day automated run with scripted play reaches each rung within 25% of its target day and each main skill within 25% of the hours above, in seconds, without graphics; a save and reload in the middle of it changes no skill |
| Stage 4 | Backgrounds, perks and flaws in character creation | A new player picks a start and reaches the first $1,000 inside Real pace's band (15 to 21 hours) |
| Update 1 to 3 | Each row's `Release` | Each update's routes open by person and by practice, and the check passes |
| Update 4 | Servers on the same Real pace, season carryover | A season reset keeps exactly the legacy share of clean money and nothing else |

## Data tables

All in [`Data/Progression/`](../../Data/Progression/), with every column explained in [row-structs.md](../../Data/row-structs.md#progressionprogressionrowsh).

| Table | What it holds |
| --- | --- |
| `DT_Skills` | The skills, what grows them, what they give, crew role and teacher |
| `DT_SkillRules` | The curve every skill shares, repeats, the self-taught cap, lessons, rust and prison practice, per preset. `DT_GameRules` names the row in its new `SkillRules` column, and the crafting model reads the curve from here. |
| `DT_SkillXp` | Every source of practice |
| `DT_SkillMilestones` | What each level gives |
| `DT_Contacts` | The people who open doors and teach |
| `DT_Unlocks` | Every route to every thing |
| `DT_Rungs` | The ladder and its money numbers |
| `DT_Pacing` | The two clocks and their targets |
| `DT_CaughtCarryover` | What you keep after each way of getting caught or starting over |
| `DT_Backgrounds` | Starting places, family money and ties |
| `DT_Traits` | Perks and flaws |
| `DT_Titles` | Titles others see |
| `DT_TrackedStats` | The numbers kept about how you play, for titles, achievements and the end card ([achievements](achievements.md)) |
| `DT_Achievements` | Achievements and what earns them |

Rows carry a `Release` (the roadmap stage or update that first uses them) and, in the tables the demo loads, a `Version` (the demo version, or 0 for rows the demo never loads). The check refuses a row that points at something arriving later, and a demo row whose release is earlier than the stage its version folds into.

**Tools.** `python3 Tools/check-data.py` checks columns, links and the design rules above. `python3 Tools/pacing.py` prints the climb and the skill hours; `--markdown` prints the tables in this doc; `--check` is what the repo check runs.

**New events** this design needs from the shared event list, for the systems that fire them: `Grow.Plant.Watered`, `Grow.Plant.Checked`, `Grow.Plant.Recovered`, `Grow.Strain.Crossed`, `Grow.Mother.Kept`, `Cure.Jar.Opened`, `Gear.Installed`, `Gear.Repaired`, `Power.Circuit.Wired`, `Customer.Met`, `Customer.Referred`, `Customer.Undercover.Refused`, `Sale.Haggled`, `Neighbor.Talked`, `Stop.Passed`, `Drive.Run.Clean`, `Drive.Stop.Passed`, `Ledger.Day.Closed`, `Front.Week.Clean`, `Front.Audit.Passed`, `Debt.Collected`, `Talk.Standoff.Won`, `Law.Questioning.Ended`, `Court.Day.Attended`, `Parole.Meeting.Kept` and `Crew.Lesson.Given`. The crew's own events are in [the crew design](crew.md#building-it-in-order). It reuses `Grow.Plant.StageChanged`, `Grow.Plant.Harvested`, `Heat.Knock.Passed` and `Sale.Completed` as they are.

## Content rules

- **Rule 2.** Chemistry trains invented chemistry only, and the lab can't be self-taught from nothing. No table names a reagent, step or quantity.
- **Rule 3.** No practice comes from using product, and the check refuses a source in a product-use event family. No perk or flaw is about using product.
- **Rule 5.** Every contact is an adult; the story thread casts them.
- **Rule 6.** The agencies are kinds (a sheriff, city narcotics, a state bureau, a federal task force); the story thread gives them fictional names.
- **Rule 10.** Compartments and "a watched street" are mechanics described at news level. Milestone text gives the player game information, never a real technique.

## Open questions

| # | Question | Recommendation |
| --- | --- | --- |
| P1 | Which pacing is the default? | Decided 21 December 2026: Real pace in solo, co-op and on servers |
| P2 | Should E9's 8 to 11 hours to the first $1,000 hold on the realistic clock? | Decided with P1: keep the slower, demo-shaped ramp (about 18 hours) |
| P3 | Should skill travel between runs? | No, as the multiplayer plan already has it |
| P4 | Add the other eleven backgrounds and the perks and flaws to stage 4 on the roadmap? | Yes |
| P5 | Nerve's effect on dialogue checks | One level at Nerve 60 to 84 and two at 85 and over, as a new `ComposurePenalty` column for M9's `DT_NerveBands` |
| P6 | M8's proposed `DT_Chores` has a `SkillName` column | It should name a row of `DT_Skills` |
