# Playing the law, alone: a design for a solo cop career

**Status: decided on 21 December 2026.** You chose option B: [one hour as the deputy](#the-first-test-the-other-side-of-the-door) after stage 2, then decide about the career. The test is on the [roadmap](../roadmap.md#the-deputy-test-one-hour-as-a-cop), and the career itself isn't. The rules of the one-hour test are built ahead and switched off ([how they work, in short](../../Plugins/FeloniousSim/README.md#how-the-deputy-test-works-in-short)); nothing of the career is, and none of it belongs to stage 1. The rest of this page is as it was when you chose, with a note where the test changed something.

Numbers like #32 are idea numbers in the design doc, and L30 is an idea in the law side design. "I" is Claude.

## The short version

**The idea.** You start as a sheriff's deputy in Kilnside, the run-down side of Corvale where the Halcyon stands. Someone in the building is growing. You have a few hours a shift, a town full of people who know a little each, and a judge who reads every word. It's the crime game's case file, played from the other side of the desk.

**Why it could work.** Solo cop games sell, and the same complaint follows them: it gets repetitive. It's the top one for two of the three games I checked, and third for the other. Their crimes are random events that vanish when the shift ends. Ours would be people who live in the town, keep going when you aren't looking, and change their habits when you spook them.

**What it costs.** About 54 build weeks for the whole career, somewhere between 34 and 90. That's a year at 20 hours a week, and larger than stage 3. A complete first part, the deputy's career, is about 28 weeks (18 to 47). A little over half of all that work is also needed for player cops in Update 5.

**What I'd do.** Don't move the career yet. After stage 2, spend about 5 weeks on [one small test](#the-first-test-the-other-side-of-the-door): work a single case at the Halcyon as the deputy. If that hour is fun, plan the career between Update 3 and Update 4. If it isn't, you've lost a month instead of a year.

## Why solo cop games, and what's wrong with them

The [similar-games research](../research/similar-games.md#the-law-and-prison-side) found that The Precinct and Contraband Police each made around $10M as single-player games. I looked at what their players say.

| Game | Price | Steam reviews, in English | What players complain about most |
| --- | --- | --- | --- |
| The Precinct (May 2025) | $29.99 | 89% of 4,228 ([Steam](https://store.steampowered.com/app/490110/The_Precinct/)) | Repetition, then a thin story ([Vaporlens](https://vaporlens.app/app/490110/the_precinct)) |
| Contraband Police (March 2023) | $29.99 | 95% of 10,737 ([Steam](https://store.steampowered.com/app/756800/contraband_police/)) | Repetition ([Vaporlens](https://vaporlens.app/app/756800/contraband_police)) |
| Police Simulator: Patrol Officers (November 2022) | $29.99 | 74% of 10,650 ([Steam](https://store.steampowered.com/app/997010/Police_Simulator_Patrol_Officers/)) | Bugs, then paid add-ons over fixes, then repetition ([Vaporlens](https://vaporlens.app/app/997010/police_simulator_patrol_officers)) |

*Review counts are from store pages saved between October and December 2026. Vaporlens sorts reviews into themes automatically, so treat its order as a guide.*

- **What The Precinct's players love is the procedure.** "Realistic police procedures" is one of its most praised themes. The same procedure becomes the chore: [PCGamesN](https://www.pcgamesn.com/the-precinct/review) (4/10) says patrol "soon grows dull as the same scenarios repeat", and that arrests are "a test of patience" when you do dozens in a shift. It found the larger cases more compelling, but spread thin.
- **The detective board is the other half of the appeal.** PC Gamer called the red-string board in [Shadows of Doubt](https://pcgamer.com/games/sim/shadows-of-doubt-review) "catnip", while its generated cases reuse the same clues and text.

None of these games joins the two: hands-on procedure, on a case about people who keep living. The systems planned for the crime side already point that way.

### Five rules against repetition

1. **Nobody is random.** Every person you stop lives or works somewhere on the map, and can turn up in a case later.
2. **At most two calls a shift.** Each one either feeds a case, clears someone, or tells you about a person.
3. **By hand, then by habit.** You do each piece of paperwork by hand the first three times. After that it's one key, unless you want to do it.
4. **Few suspects, deep.** Three to six files at a time, never a queue of forty.
5. **Every chapter changes the job.** First you learn the street, then you build cases, then you follow the money.

## What already exists

The law side design set one rule from day one: build every police action so an AI or a player can use it. Here's how far that gets us.

| The cop's job | Comes from | State today |
| --- | --- | --- |
| The file: evidence, how strong it is, the judge, custody, court review | The case file code (`CaseSim`) | Written and tested, switched off until stage 2 |
| Smell, light, visitors and power bills that give a grower away | The heat code | Written and tested |
| Money that doesn't add up | The laundering code and its signals | Written and tested, for stage 3 |
| What the neighbors saw | [The grapevine](../mechanics/03-the-grapevine.md) (Doreen's notebook) | Designed, demo version 2 |
| Searching a room against the clock | [Thirty seconds and a search](../mechanics/04-thirty-seconds-and-a-search.md) | Designed, demo version 2 |
| Undercover buys | [Who sent you](../mechanics/05-who-sent-you.md) | Designed, demo version 2 |
| Interviews | [Lies are inventory](../mechanics/10-lies-are-inventory.md): what someone told each person, and what breaks it | Designed, one lie in demo version 5 |
| Streets, residents, a car, a phone, the day's summary | Stage 3 | Planned |
| **Suspects who run their own business, react and go quiet** | Rival bosses and AI crew (#203, #120, #159) | **Doesn't exist. The biggest new piece** |
| **Harmless people who look guilty** | Nothing yet | **New. Without them there's no mystery** |
| **A detective's limited hours, and more than one file open** | Nothing yet: today one detective with endless time works each file | **New** |

### I tried it from the detective's chair

I wrote a throwaway program (not in the repository) that plays the real case file and heat code as a detective: six suspects at once, 60 in-game days, 150 times for each setting. Four are guilty: a careful grower, a smelly one, one who sells to strangers and one who does everything wrong. Two are harmless, and one of those brews beer at home, so the hallway smells, friends come by late and a lamp for the tomatoes glows at night. Each outing had a 1 in 10 chance of tipping a guilty suspect off, and a suspect who notices stops everything for ten days.

The detective's own legwork needed made-up strengths, because today's tables give it none. Read these as shapes, not as balance.

| How the detective works, 3 outings a day | Arrests, of 4 guilty | First arrest (typical) | Outings spent on the home brewer, of up to 180 |
| --- | --- | --- | --- |
| Always the strongest file | 1.2 | day 9 | 145 |
| A little on every file | 2.0 | day 11 | 59 |
| Strongest file, but drop it when it stalls | **2.4** | day 10 | 98 |

What that says:

- **Choosing which file to work is already a game.** The best of these three gets about twice the arrests of the worst with the same hours, and nobody tuned it for that.
- **Suspects who notice are the difficulty dial.** When an outing never tips anyone off, the third detective makes 3.0 arrests. At a 1 in 10 chance it's 2.4, and at 1 in 4 it's 1.8, with the first arrest slipping from day 6 to day 32.
- **A false lead costs hours, not a wrong door.** In 1,950 simulated runs nobody harmless was ever raided, because the judge wants two independent sources. So a wrong door has to come from a cause the player can see, such as an informant who lied (#244) or an address nobody checked.
- **The careful grower is never caught.** Their file never gets past 2 points out of the 50 a warrant needs. Someone like that needs an informant or the money trail, which is what the later chapters are for.
- **The first arrest comes too late.** Day 10 is about four hours of play. So the career hands you a half-finished file on your first shift, and the first arrest lands inside the first hour.
- **It's cheap to run.** 200 suspects living and being investigated for 60 days took under a second.

### Changes the case file code would need

None of these are urgent, and none belong in stage 1. The first four are done, for the one-hour test. The department belongs to the career.

| Today | Needed |
| --- | --- |
| The AI detective reviews every file each morning, confirms tips and asks for warrants | A switch per file: worked by the AI, or by a player |
| Confirming a tip happens only inside that review | A "follow this up" action a player can take |
| A statement, a patrol's sighting or a bag from the bin only counts when the heat code reports it. Recorded by hand it adds 0 | Strengths for a cop's own legwork, as columns in `DT_CaseEvidence` |
| The table says an affidavit (the page that asks for a warrant) holds at most 6 items, but the judge counts everything it's handed. In my test 30 small buys scored 60 where the first 3 scored about 40 | The server cuts the list at the table's limit before the judge reads it. Worth fixing before any player or AI can send its own list |
| One detective per file, with no limit on hours | A department: hours per shift, open files, and other AI detectives working theirs |

## How it plays

**A shift is the whole unit of play.** It runs 8 a.m. to 6 p.m. at two real minutes an hour, so 20 real minutes, and about 25 with reading and talking, because the clock stops while you read the board, write to the judge or sit in an interview. The night skips. You get four blocks of about two hours, and every block goes to one thing.

| System | What you do | What makes it a decision |
| --- | --- | --- |
| **Patrol** | Drive or walk Kilnside between blocks. You notice things: a lit window, a new padlock, a face you know | What you wrote down with a time counts later. What you only remember doesn't |
| **Stops** (#36, L24) | Pick your reason from what you've actually seen: *the smell from this door*, *matches the file*. The server checks it's true | No good reason, no stop. You can do it anyway, and then nothing it turns up can be used |
| **Inspections** | Ride along with Ms. Varga, the county inspector, or knock and ask | It's her inspection, not your search. You may use what's in plain sight. Open a cupboard and the case is spoiled |
| **Legwork** (#33) | Talk to neighbors, watch a window, check the bin, ask for power records, pull a shop's camera | Each costs a block, and each can be seen. A second report of the same rumor counts once |
| **The board** (#32) | One card per item, tied to people and places with string. Three marks along the top: *worth a look*, *enough for the judge*, *enough for a jury* | Words and marks, never a percentage. Cards curl and gray as they go stale |
| **The judge** (#31) | Pick up to six cards, name the place, send it | She signs, says *come back with more*, or refuses, and always says why |
| **The search** (#31, M4) | Walk the room with a time budget and check spots in the order you choose. Your partner takes one spot for you | What you don't find weakens the file, and they know you were there |
| **Interviews** (#74, M10) | Everyone has a story they've told other people. Put a card on the table that contradicts it | A card you show is spent: they learn what you have, and maybe who told you. Asking for a lawyer ends it, always |
| **Arrest and booking** (#118) | Bag, label and sign for each item | A skipped step is a gap the defense can use weeks later |
| **Court** (#41) | A few days on, one page: what held up, what was thrown out, and why | You're judged on what holds up, not on arrests (L4) |

**Clearing someone is a win.** Prove the home brewer is only a brewer and the file closes in green, the building trusts you a little more, and your hours come back.

**They play back.** Suspects read the same street whispers the crime player gets (L5). Spook one and they go quiet for days, move the stash, warn a friend or change their hours. You see it as a window that's suddenly dark.

**Getting it wrong is a chapter, not a game over** (#215). A wrong door brings a complaint with the paperwork attached (L25), a repair bill, a neighbor who won't talk to you again and a shift at the desk, which plays as a quiet shift with old files to read.

## A day in the life: shift 6

You're a deputy at the county road substation, and Deputy Coombs is your partner. He's polite, tired, and has seen everything twice. This case's numbers come from the real case file code, with the same made-up legwork strengths as above. The player sees only the words.

| Clock | Real time | What happens | The file on 2C |
| --- | --- | --- | --- |
| **8:00** Briefing | 1 min | Three lines on the whiteboard: your open file on apartment 2C at the Halcyon, a third complaint about 1B, and Ms. Varga's wiring inspection at two. You have four blocks. You already hold Mr. Pruitt's statement about a smell on the second floor, and your own note from last night: *11:10 p.m., 2C, bright light through the curtain.* | About 22 of the 50 it needs. *Worth a look* |
| **8:30** Block 1, the bin | 4 min | Behind the Halcyon, before the truck comes: empty soil bags and a lamp box. You try the judge. "Three good reasons, Deputy. Bring me a fourth." | 39. *Come back with more* |
| **10:30** Block 2, a knock | 4 min | 1B opens, and it does smell. Forty liters of homemade beer and an apology. You could write a ticket. You drink a glass of water, note it down and clear the file. On the stairs Doreen from 4A has watched all of it. She has a notebook, and today she decides you may see one page: who visits 2C, and when | No change. Doreen heard about the smell from Pruitt, so it isn't a new source. But now you know when 2C is home |
| **12:30** Lunch | 2 min | Coombs has opinions about soup. You ask the power company for 2C's records, through the proper form | |
| **1:30** Block 3, the inspection | 4 min | Ms. Varga does the second floor. Mm-hm. You may stand in the hall. 2C's closet is shut, and a towel is pushed along the bottom of it. You could "accidentally" open it. You don't | No change. If you'd opened it, the judge would refuse everything it led to |
| **3:30** Block 4, the judge | 4 min | The records are in: three times the building's normal. You pick four cards, name 2C and send it. Signed, good for five days. **Go now** with what's left of the shift and a short search, or **wait for 6 a.m.** with a full one, and hope Doreen's friend on the second floor doesn't talk? | 60. *Enough for the judge* |
| **5:30** End of shift | 1 min | The day's page: *Case work 4 h. Calls 2 h. Riding along 2 h. One person cleared.* You chose to wait. The light in 2C is on. Good | |

**The next morning.** You and Coombs, one room, three minutes. You already know the closet, so you send Coombs there and spend your own time on the places people think are clever. The scale is in the cereal box. The cash you don't find, and the page at the end of the shift says so.

**Four shifts later,** a page from the courthouse. The defense went after the light in the window. You'd written down the time and where you stood, so it holds. *Convicted.* On the stairs, Doreen says "Took you long enough" and gives you a better page.

**The same four cards eight days later** would have been worth 7 to the judge, not 60. Waiting isn't free.

## Progression

Three chapters, about 40 shifts and roughly 17 hours. That's a target to test, not a promise. As on the crime side, [skills give you information, not power](../design/progression.md), and powers come from people trusting you (L2).

| Chapter | Where | New things you do | What moves you on |
| --- | --- | --- | --- |
| **1. The street** (about 10 shifts) | Kilnside, for the Corvale County Sheriff's Office | Stops, knocks, legwork, the board, the judge, searches | Two cases that held up, and a neighborhood that talks to you |
| **2. The case** (about 18 shifts) | Calder and the port, on loan to Corvale City Police | Undercover buys, stakeouts, informants, interviews, the lab's queue | A crew brought down from the bottom up: each person you turn points to the next |
| **3. The money** (about 12 shifts) | Downtown, for the State Bureau, then a federal task force | Bank reports, front businesses that sell more than they could, spending that income can't explain (L31). You lead three AI officers | One last case against someone who never touches product: the careful one |

- **Three kinds of trust.** The neighborhood's opens doors and notebooks (L7). The judge and prosecutor's gets your cases read first (L13). The department's gets you hours, a second partner and the good car (L10).
- **Four skills, by doing.** Eyes (you notice more on patrol), Paper (the board warns you about a weak card), People (you can tell a half-truth from a lie) and Money (which number is wrong).
- **Pay is for your own life.** You're paid a wage, with a bonus for convictions that hold. It buys an apartment and furniture, never evidence.

**The dirty path** (#39). From chapter 2 the job offers you things: an envelope at a stop, a card nobody would miss, a drawer of cash you counted alone. Each one makes tonight easier and leaves a mark in the server's log. Internal Affairs builds a case on you with the same case file code, and you hear whispers of it as a criminal would. You can come clean, get out, or get caught.

**Endings.** The last case holds up in court. Or it falls apart over a corner you cut in chapter 1. Or you hand in the badge. Or Internal Affairs knocks at 6 a.m., with a warrant for a place you know well.

## What it would take to build

These are build weeks of about 20 hours, and they assume stages 2 and 3 work. They're my guesses, with no measured pace behind them: the stage 1 fun check gives the first real one. If stage 1 takes half as long again as planned, add half to these too.

| Piece | Low | Likely | High | Needed anyway? |
| --- | --- | --- | --- | --- |
| **Part one: the deputy** | | | | |
| Case code: who works a file, hours, the limits above | 1 | 1.5 | 2.5 | Update 5 |
| Legwork: neighbors, the bin, records, watching a window | 1.5 | 2 | 3.5 | Update 5 |
| The board, the affidavit and the judge's answer | 2 | 3 | 5 | Update 5 |
| The search from the officer's side | 1 | 2 | 3 | Update 5 |
| Stops, knocks and inspections, with a reason the server checks | 1.5 | 2.5 | 4 | Update 5 |
| Arrest, booking, prosecutor and the court page | 1 | 1.5 | 3 | Update 5 |
| The shift: briefing, blocks, the day's page, trust, a separate save | 2 | 3 | 4 | |
| Suspects who live, react and go quiet, and harmless neighbors | 3 | 4.5 | 8 | Rivals (#203) |
| The substation's inside, a patrol car, the kit | 1.5 | 2.5 | 4 | Update 5 |
| Writing: four cases, calls, Coombs | 1.5 | 2 | 4 | |
| Teaching it, tuning, a two-player check, fixes | 2 | 3.5 | 6 | |
| *Part one* | *18* | *28* | *47* | |
| **Part two: the detective** | | | | |
| Interviews and informants | 2 | 3.5 | 6 | Update 5 |
| Undercover buys and stakeouts | 1.5 | 2.5 | 4 | Update 5 |
| The case maker, which mixes who, what, habits, witnesses and false leads | 2 | 3 | 5 | |
| Writing four cases, tuning, fixes | 2.5 | 4 | 7 | |
| *Part two* | *8* | *13* | *22* | |
| **Part three: the money** | | | | |
| Money cases | 1.5 | 2.5 | 4 | Update 5 |
| Leading a team of AI officers (#119) | 1.5 | 2.5 | 4 | Update 5 |
| The dirty path and Internal Affairs | 2 | 3 | 5 | Update 5 |
| The last case, endings, tuning, fixes | 3 | 4.5 | 8 | |
| *Part three* | *8* | *12.5* | *21* | |
| **The whole career** | **34** | **53.5** | **90** | |

- **As a check:** stage 3, a whole neighborhood with residents, a car, a phone, a front, a rival crew and co-op, is planned at ten months, or about 43 weeks. This is a year. It's a second game's worth of content on the first game's systems.
- **About 29 of the 54 likely weeks are work Update 5 needs too.** Update 5 still has to make it all work between players, so the saving is real but not one for one.
- **Not counted:** voice acting, final art, a second player as your partner, and new districts. Chapters 2 and 3 use whichever districts the crime game has by then.

### The first test: the other side of the door

**One hour, one case, one building.** After stage 2, the Halcyon has a hallway, a door on a chain, a search and a working case file. You play the deputy for three short shifts: a tip, a bin, two neighbors (one of them wrong), a judge and one search of a studio you know by heart, because you built it.

| Piece | Low | Likely | High |
| --- | --- | --- | --- |
| A player can work the file | 0.5 | 0.75 | 1.5 |
| Two kinds of legwork | 0.5 | 0.75 | 1 |
| The affidavit as a plain list on a clipboard | 0.5 | 1 | 1.5 |
| Searching the studio as the officer | 0.5 | 1 | 1.5 |
| One conversation that can catch a lie | 0.25 | 0.5 | 1 |
| The case itself, with a wrong lead, and tuning | 0.75 | 1 | 1.5 |
| **Total** | **3** | **5** | **8** |

**Done when:** three people who haven't seen it play the hour. At least two ask for another case without being prompted, all three can say why the judge said no, and a second try with the stash somewhere else doesn't feel the same.

**What's built so far:** the rules of the hour, in code that runs without Unreal, with [its numbers and its words](../../Data/Deputy/README.md) in tables. Simulated deputies play it in every order. There's never enough for a warrant on the first shift, there are 15 different ways to have one by the second, and the neighbor who did nothing can't be raided. What's left is everything you see and touch: the clipboard, the talk at the door and the search. Whether it's fun is still for three people to say.

**Before that, for almost nothing:** the case file code already runs without Unreal. Claude could wrap it in a text version of the detective's desk that you play in a terminal: a list of leads, three outings a day and a judge. It can't show whether the search is fun, but it can show whether choosing leads is, and it would cost none of your build weeks.

## Content rules check

| Rule | How this passes |
| --- | --- |
| 2. Cooked products stay fictional | The lab names product by its in-game name only |
| 3. Drug use never pays | Neither side gains from using, and seized product is evidence, never loot |
| 5. Adults only | Suspects, informants, witnesses who take part and officers are all adults |
| 6. The world is fictional | The sheriff's office, city police, State Bureau and task force are all invented |
| 9. Disclose AI dialogue | Interviews use written lines. If live AI text is ever used, it goes in the Steam survey |
| 10. News level only | Legwork, buys and searches work as rules and choices. No real technique is explained |

Rules 1, 4, 7 and 8 aren't touched. Three more rules, just for this mode:

- **Police attention comes from evidence and places, never from how someone looks.** The game has no button that lets you stop someone for who they are, and the stop screen lists only things you saw.
- **The people you police are people.** The home brewer, the landlord and the grower with rent due get the same writing as the crime side gives them. Clearing someone counts as much as catching someone.
- **Crooked policing always has a victim you know by name.** It's never just an extra payout.

## What could go wrong

| Risk | How we'd know | What we'd do |
| --- | --- | --- |
| Two games, neither finished | Crime updates slip because of cop work | Part one ships as a complete career by itself, or not at all |
| The board feels like homework | Testers send the judge everything they have | Fewer cards, better reasons. The first test looks for exactly this |
| AI suspects look stupid up close | Testers stop believing the person behind the door | Fewer suspects with written routines before generated ones |
| Crime players feel it isn't for them | Few who own the game start it | Keep it short, and let both sides share people and places |

**Three bigger ideas, not counted above:**

- **Your last run is the case.** The game already keeps the file police built on your crime character. The career could open it: same apartment, same neighbors, your own mistakes on the board.
- **A partner in co-op.** The server is in charge even in solo, so a second deputy is mostly screens and permissions.
- **A career in the free demo.** The first test is one room and one hour, which is the size of a demo.

## The roadmap options

The roadmap has player cops in Update 5, after community servers, because player cops need many players. A solo career doesn't, so that reason doesn't hold it back. What holds it back is time.

| Option | What happens | What it costs | What you give up |
| --- | --- | --- | --- |
| **A. Leave the order as it is** | Player cops stay in Update 5. The solo career stays a "later milestone" | Nothing now | The gap in the market may be filled by someone else, and Update 5 is the first time anyone plays a cop |
| **B. Test it after stage 2, then decide** *(recommended)* | One hour as the deputy at the Halcyon, right after stage 2. You choose A or C with that hour in front of you | About 5 weeks (3 to 8). Stage 3 and everything after it move by about a month | A month of the crime game, though most of what's built carries over |
| **C. Plan it now, between Update 3 and Update 4** | Part one becomes an update of its own once crew, laundering and courts exist. Parts two and three follow as later updates | About 28 weeks for part one (18 to 47), so servers and player cops move by about 6 months. The other two parts are about 26 weeks more | Community servers arrive later, for a mode nobody has tested yet |
| **D. Put part one in the Early Access launch** | The game launches with both sides playable | The same 28 weeks, before launch, so month 36 becomes about month 42 | Half a year without income or player feedback, and neither side gets full attention |

**I recommend B.** Sales show people want to play the law alone. They don't show that *this* version is fun, and five weeks is the cheapest honest way to find out, at a moment when almost everything it needs has just been built. Most of the test carries over into option C, and into Update 5 if you stop there.

**What would change my mind:** if stage 2 runs more than two months late, skip the test and take option A until after launch. If early players keep asking to be the cop, go straight to C.

**Decided on 21 December 2026: B.** The roadmap has the test after stage 2, and the dates after it moved by a month. The months in the table above are from before that. The next choice, A or C, comes after the hour has been played.
