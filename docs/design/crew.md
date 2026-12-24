# The crew

**In one line:** every hire takes a chore off you and adds a person who knows.

| | |
| --- | --- |
| **Fits** | Update 2, the first stage with a crew (AI crew, #120 and #159, in the [roadmap](../roadmap.md#after-launch)) |
| **Builds on** | [Hours in the day](../mechanics/08-hours-in-the-day.md) (a hire is a rung on the chore ladder), [the skills and unlocks](progression.md), the case file, heat, and the four-player co-op plan |
| **What exists** | The numbers in [Data/Crew](../../Data/README.md#the-crew-update-2-switched-off-until-then), and the rules in plain C++ with tests, in the [simulation plugin](../../Plugins/FeloniousSim/README.md#how-the-crew-works-in-short) |
| **What doesn't** | Anything you can see. The crew is switched off in both one-room demo presets, and a test checks that both demos play exactly the same with it wired in |

## How it plays

You've been trimming until two in the morning for a week. The Plumber says he knows someone. She's 24, wants $140 a shift, and has done "a harvest or two."

The next harvest is trimmed when you wake up. It weighs 291 grams. You remember hanging what should have been about 300. That could be stems. It's probably stems.

Three weeks later she asks for a raise. You're short that week, so you say you'll think about it. The next count is 279.

Then police come through the door of the grow house one afternoon while you're out, and she's the one inside. Your phone says the bail is $2,500. If you pay it, she remembers that for a long time, and so does everyone else who works for you. If you don't, she is sitting in a room with someone who is asking her nicely what she does for a living.

She comes back the next morning. That's early. Sometimes nothing sticks and people come back early. Sometimes that isn't why.

You never see a loyalty bar. You see what people do, and [how they write to you](../story/crew-story.md).

## Who can be hired

Eighteen rows in `DT_CrewHires`: seven people you already know from the demo, and eleven kinds of person that a contact introduces. The people from the demo can be hired once each. The rest are a range, so two trimmers from the Plumber are two different people.

| Who | Age | Job | What they're like to work with |
| --- | --- | --- | --- |
| Kai | 26 | Runner | Loyal, knows everybody, tells everybody. The one who can grow into a manager, or turn if he stalls (#201, #123). |
| Lenny | 58 | Handyman | Good hands, bad weeks. His using never makes him better at anything ([content rule 3](../content-rules.md)). |
| Doreen | 67 | Lookout | Cheap, steady and honest. Hired as your lookout, she stops being a witness against you. |
| Wren | 33 | Runner | Careful, on time, and the first to crack if she's held. |
| Tobes | 29 | Runner | Friendly and full of questions. Left ambiguous on purpose. |
| Sal | 51 | Handyman | The best there is, and loyal to the money. |
| Mitch | 38 | Runner | Cheap, never late, never short, wants to meet everyone. He's an undercover officer from the first day, and the tell is that nothing ever goes wrong. |

The regulars and neighbors need to trust you first (`MinTrust`). Everyone else comes through a contact: the Plumber knows trimmers, the garden store clerk knows growers, the old head knows runners, lookouts and door hands, the accountant knows counter staff and bookkeepers, the electrician, the mechanic, the retired cook and the seed breeder each know their own kind. The routes are rows in [DT_Unlocks](../../Data/Progression/DT_Unlocks.csv), like every other unlock.

**Nobody joins before you have 100 customers.** That goes for every job, and for the people you already know. The director chose it on 22 December 2026, so the first hire comes near day 130, where [the climb](progression.md) puts the Operator rung. In [the long game's playthrough](../balance/long-game.md) no crew pays for itself yet, whenever it starts. A player who stays small, with 30 or 40 regulars, never has a crew. The number is `ReqAmount` in the `Runner_Hire` row, and the other rows' own requirements, such as a car for a driver, come on top.

**Nobody starts without a week's wage up front.** It's at the wage they ask, on top of their pay, and about $600 for a runner. Together with the price of [cutting somebody's pay](#what-moves-loyalty) it ends an easy trick: hiring a crew, dropping them to $1 a shift, and replacing whoever leaves. Somebody who pays fairly hardly notices ([the long game](../balance/long-game.md#two-loopholes-closed)).

**Who never works for you, and why.**

- **Nadia** is a paralegal who reads case files all day. She knows exactly what working for you would be called.
- **Mom** is the reason you're doing this. The game never lets you put her in the case file.
- **Mr. Pruitt** wants rent, and doesn't want to know.
- **Anyone under 18.** The data check refuses the row, and so does the game code ([content rule 5](../content-rules.md)).
- **Other players.** See [the crew in co-op](#the-crew-in-co-op).

## The jobs

Twelve rows in `DT_CrewRoles`. Wages are for a beginner and rise 6% per skill level. A shift is one day's work, and people start on five a week.

| Job | Takes over | Skill | Does per shift | Wage per shift | Where the risk is |
| --- | --- | --- | --- | --- | --- |
| Runner | Your front door | Charm | 20 orders | $120 | On the street with an ounce on them |
| Lookout | Watching the street | Street smarts | 8 hours | $80 | Sees who comes and goes |
| Trimmer | Trimming and bagging | Post-harvest | 300 g | $140 | Handles every gram |
| Grower | Watering, feeding, checking | Horticulture | 12 plants | $200 | Knows every room |
| Shop attendant | The front's counter | Charm | 8 till hours | $120 | Knows almost nothing |
| Bookkeeper | The front's books | Bookkeeping | 1 set of books | $250 | Knows the money side |
| Handyman | Repairs, wiring, stashes | Engineering | 2 jobs | $180 | Comes when there's a job |
| Driver | Runs between your places | Driving | 1 run | $250 | Has 4 ounces in the car |
| Cook | A lab station (invented chemistry) | Chemistry | 2 batches | $300 | Knows everything, and bail is $25,000 |
| Breeder | Mothers and cuttings | Breeding | 10 cuttings | $200 | Mislabels a tray once in a while |
| Enforcer | Standing by the door | Intimidation | 8 hours | $200 | Presence and firm words only |
| Manager | Running all of the above | Charm | 8 hours | $350 | Knows everything, and everyone |

The manager is a promotion, never a stranger: someone who reaches level 3 in their job, one at a time.

A worker's **post** is the house, front or block they work. Every property in [the town](../world/README.md) has a number of people who can come and go in a day before it looks odd (`CrewSlots` in `DT_Properties`): none in your studio, two in the house on Calder, eight in the Ropewalk warehouse. Past that, and at night anywhere, the street notices. Runners and lookouts give presence on their block, which counts toward [who holds it](rivals.md). Handymen and anyone else can be given less work than they could do, so a trimmer with nothing to trim costs a wage and does nothing, and that's your scheduling problem.

## Four things you're never told

Each person has four numbers from 0 to 100. The game keeps them on the server and never shows them. Every one of them can be read from what the person does.

| | What it does | How it shows |
| --- | --- | --- |
| **Loyalty** | Stealing, talking, leaving, taking a rival's offer. The only one you can change. | Raises asked for politely or not, who stays when it gets bad |
| **Nerve** | Whether they walk when there are patrols about, and how long they hold out when police ask | Who gets jumpy first |
| **Reliability** | Missed shifts. A completely unreliable person misses 3 in 10 | The shift that didn't happen |
| **Honesty** | Whether some of it goes home with them | A count that's short more often than it should be |

**Skill** is the fifth, and that one you can see. It uses the same curve as yours. A level makes someone 8% faster and 7% less likely to slip or be stopped, and it makes them worth 6% more. Once their pay is 10% under what they're worth, they ask. You can teach someone yourself, which is quicker than letting them practice (#159).

### What moves loyalty

Eighteen rows in `DT_CrewLoyalty`. These are the ones that matter most.

| What you do | Them | Everyone else |
| --- | --- | --- |
| Pay on time | +2 | |
| Miss payday (a day's grace), then each day after | -10, then -3 | |
| Give the raise they asked for | +8 | |
| Ignore it, each week | -4 | |
| Cut their wage | -40 for all of it, less for a smaller cut, and never less than -8 | |
| Cut it from what they're worth to under that, when they weren't asking for a raise | another -8 at once: two weeks of being ignored. Lowered in steps, it's still charged once | |
| Pay their bail | +20 | +3 |
| Send a lawyer | +8 | +1 |
| Leave them inside | -25 | -6 |
| Accuse someone who took nothing | -15 | -2 |
| Help with something that isn't work (#153) | +6 | |

Left alone, loyalty drifts back toward the person's own level, a point a week. Nobody stays grateful forever.

## Payday

Wages fall due on Friday at 18:00. You choose how to pay each person.

- **Cash** is dirty money leaving the building. There's no tax and no record. People notice someone with cash and no job, so cash workers let things slip half again as often.
- **Payroll** goes through a front: clean money, 8% tax on top (rounded up to the cent on each payment, so paying in small pieces never saves any), and a real job on paper. It also leaves a record that the person works for you, so if they're arrested, police don't have to work that out.

Someone counts as on paper only if none of their latest pay week was cash, however it was split up. Payroll puts them there once a week that has fallen due is all paid through it, and a missed payday ends it (assumptions you can reverse). A small payroll week can still stand in for a bigger cash week every other week, at the price of a worker who barely works.

Late wages are the fastest way to lose a crew. This is how many of four people are still with you two months after one late payday, once you've settled up:

| Wages late by | Still there |
| --- | --- |
| 3 days | All of them |
| 1 week | 8 in 10 |
| 2 weeks | 2 in 10 |
| 3 weeks | Almost nobody |

A first crew of four (two runners, a trimmer and a grower) costs about **$2,900 a week**. Adding a manager brings it to about $4,600 with one runner fewer.

## When work goes wrong

**Mistakes.** Twenty-four rows in `DT_CrewMistakes`, each with a line you read the next morning. "Missed a dead fan until the hallway smelled." "Left the lamp on with the curtain open." "Shouted the warning down the hallway." Some cost product and some add heat at that place, through the same heat events you can cause yourself. A crew of four makes about three mistakes every two weeks, and just under half of them add heat. A sixth shift in a week makes slips half again as likely, and the person resents it.

**Loss.** Trimming loses a little, tills are off by a little, and an honest worker's count is short by a small random amount every time.

**Theft hides inside the loss.** A dishonest, disloyal person sometimes takes some, never more than a set share of the shift. The game tells you what was handed over and what came back. It never says why. A single short count proves nothing. A month of counts does, because the honest loss evens out and theft doesn't.

You can **count** (compare what a person handled with what came back) and you can **confront** them. If you're right, they're ashamed and more careful from then on. If you're wrong, you've hurt someone who did nothing, and the others heard.

What makes theft worse: overdue wages (twice as often) and a boss who isn't there (twice as often). What makes it better: a manager watching (less than half as often).

## What they can tell police

This is the price of the crew, and it follows one rule: **a person can only tell what they know, and can only name who they've met.**

**What they know** grows each shift up to the job's limit. After four weeks a grower knows everything there is to know. A shop attendant never knows more than about a third, because they think it's a laundromat.

**Who they've met** is you, if you hired them, met them or dropped something off. If a manager did the hiring, they've met the manager. They can describe the house they work in. They can't say whose it is.

The crew sends the [case file](../../Plugins/FeloniousSim/README.md#how-the-case-file-works-in-short) four plain facts, and the case file decides what they're worth:

| Fact | When | What it adds to the case |
| --- | --- | --- |
| Seen with you | Once a week per person you've met, only while a case is open | 1 each, 8 at most |
| Arrested | Police pick them up | 6 each, once police know they work for you |
| Talked | They flip while held, or an officer on your crew reports in | Up to 30 each, 40 in all |
| Let it slip | Loose talk, or a tip from someone who left angry | Up to 20, and it fades in ten days |

For scale: a case opens at 10, and at 50 (probable cause) police can get a warrant, or arrest you if there is something to charge. Two limits keep it fair, and tests hold both:

- **One person talking is never enough.** However much they know and however often they repeat it, it needs something else beside it.
- **Someone who never met you counts for nothing** until police tie the place they work to you some other way.

With enough of it, an arrest in Update 2 can carry a new charge, Conspiracy: somebody's word, the company you were seen keeping, and a street case strong enough to stand behind them.

### When someone is arrested

Runners and drivers can be stopped on the street, and a raid picks up whoever is inside on shift. They're held for three days unless you do something. Each night they decide whether to talk. This is how many have talked by the time they're let go, by loyalty and nerve:

| | Nervous (20) | Middling (50) | Steady (80) | With a lawyer (middling nerve) |
| --- | --- | --- | --- | --- |
| **Bitter** (loyalty 20) | 68% | 60% | 53% | 24% |
| **New hire** (45) | 54% | 47% | 40% | 17% |
| **Well treated** (70) | 35% | 29% | 24% | 9% |
| **Devoted** (90) | 12% | 11% | 9% | 4% |

Bail gets them out the same day, before the first night. Someone who talks goes home early and back to work, and reports in every four days. Someone who got lucky also goes home early. An early return is a reason to wonder and never proof.

### When someone leaves

People quit when loyalty is low, walk when they're nervous and there are patrols about, drift off after you're caught, or take a rival's offer (usually half as much again, and only the loyal say no). Someone who leaves angry can call the tip line for two weeks. A full week's pay as severance (five shifts, even for someone who works fewer) prevents that every time. The week is counted at their wage or at the wage they'd ask for, whichever is more, so cutting someone's wage on the way out doesn't make it cheaper.

## How it adds up

These come from playing the real rules and tables 300 times each: a crew of four, paid in cash, with no other trouble than what's in the first column. "Treated well" means raises given and bail paid. "Only paid" means wages on time and nothing else.

Share of runs where police reach probable cause:

| Over 8 weeks | You met them all | A manager hired them |
| --- | --- | --- |
| Treated well, nothing else going on | 0% | 0% |
| Only paid, nothing else going on | 20% | 0% |
| Treated well, and you once sold to an undercover officer | 51% | 1% |
| Only paid, and you once sold to an undercover officer | 72% | 1% |

Over half a year, "only paid" with nothing else going on reaches 49%, and treated well stays at 0%.

So there are two ways to be safe. You can be good to people, or you can keep your distance, which costs a manager's wage and puts everything in one person's head. Never paying anyone doesn't last: all four are gone within eight weeks, and in half of the runs what they say opens a case.

## A manager

A manager does four things: keeps work moving while you're away, stops most theft, hires people who never meet you, and stands between you and everyone else.

They do them on the days they work: for a day from the hour each of their shifts begins. A manager with no shifts costs nothing and manages nothing, and a manager who works Monday to Friday isn't watching anyone you put to work on a Sunday. Their hours can't be changed while they're at work, because the others have had their day since it began. Change them after the shift.

They also know all of it. They're the best-paid person on the crew, the most tempting for a rival to hire away, and the worst one to leave inside. Kai is written for this job, and he's 26 and wants to be asked.

At three people, the State Bureau can take an interest, as the Operator rung in [the ladder](progression.md#the-ladder-broke-start-to-the-way-out) says.

## When you're the one who gets caught

**While you're away** (in a cell, in prison, or logged off on a server), the crew works at 60% speed, theft doubles, and nobody pays the wages unless a manager does. A manager adds back 4% per skill level and stops most of the theft.

**Who stays** follows the Crew row of `DT_CaughtCarryover`: 90% after a raid, 80% after bail, 75% after jail, 50% after prison. Those are averages. The loyal stay more often than that and the rest less, so how you treated people is what decides who's there when you get out.

Everything else about your arrest (the cell, bail, the hearing, the week you get to take the case apart) is in [after the arrest](after-the-arrest.md). What the crew told police is in the file you read there, and each of the four facts has a weak spot you can work on. The held days, bail prices and lawyer for a worker's own arrest are plain stand-ins until they use that design's tables too.

## The crew in co-op

- **Players are partners, not employees.** Another player never has a wage, loyalty, a skill cap or a boss. They take a cut that the players agree on (#51). Nothing here ever runs on a person.
- **One crew for the run.** (The multiplayer plan says "crew" for the players themselves. On this page it's the people who work for them.) The workers belong to the host's run, like the jar and the rent, and are saved with it ([saves belong to a crew](../multiplayer.md#saves-belong-to-a-crew)). Any player can hire, pay and talk to them.
- **Each worker remembers which players they've met.** That's the whole co-op rule. If two of you drop off product at the house and two never go near it, the grower can name two of you. Police keep one case per player, so the same arrest can sink one player and miss another.
- **So splitting the work means something.** One player can be the face the crew knows, and the others stay out of the room. That player carries the risk for everyone, and the cut should show it.
- **Bail and wages** come from the shared jar. Any player can post bail, and the worker remembers it as the crew's.
- **The boss is away** only when every player is inside or offline. One player at home keeps the crew at full speed.
- **The server decides everything.** A client asks to hire, pay, count or confront. The four hidden numbers, what someone took and who has talked are never sent to any client, because a cheat could read them.

## Building it, in order

Each step is a day or two to a week, in Update 2, and works without the ones after it.

1. **One trimmer.** Hire, a shift, wages, and the harvest trimmed by morning. **Done when** you'd rather pay her than do it yourself.
2. **Counting.** What was handed over, what came back, and the mistakes read out in the day's summary. **Done when** a short count makes you wonder.
3. **Payday and loyalty.** Raises, late wages, quitting. **Done when** someone leaves and you know why without being told.
4. **A runner and the street.** Orders leave your door for a block, and a runner can be stopped. **Done when** bail is a real decision.
5. **Talking.** The four facts reach the case file, and discovery shows CI-1. **Done when** a player rereads the last two weeks looking for who it was.
6. **A manager, and being away.** **Done when** you can be caught and come back to something.
7. **Co-op.** Two players, one house, one of them never goes in. **Done when** the same arrest builds two different cases.

A worker needs a body, a walk and a place to stand, which are the character and world designs' work. These rules only need to know that someone is on shift.

**In Unreal,** a crew component on the game state's server side keeps one `FCrew`, calls `AdvanceTo` once per in-game hour, and turns what comes back into shared game events: `Crew.Member.Hired`, `Crew.Shift.Done`, `Crew.Shift.Missed`, `Crew.Mistake.Made`, `Crew.Payday.Due`, `Crew.Payday.Missed`, `Crew.Raise.Asked`, `Crew.Member.Arrested`, `Crew.Member.Released` and `Crew.Member.Left`. Heat, the case file, the economy and the story each listen for the ones they care about. The rules never move money or product themselves.

## What the other designs own

| Subject | Who decides | What the crew gives them |
| --- | --- | --- |
| What evidence is worth | The case file | Four plain facts, with who was met and where they work |
| Blocks and rivals | [Rival crews](rivals.md) | Presence per block, and an answer when a rival makes an offer |
| Arrest, bail and prison | [After the arrest](after-the-arrest.md) | Who stays, and how the crew runs while you're away |
| Houses, fronts and blocks | [The town](../world/README.md) | Each worker's post, and a heat event when too many people come and go |
| Practice and teaching | [Progression](progression.md) | Workers use the same skills and the same curve |

## Later, not now

- Three smaller fixes from [issue 95](https://github.com/SubparSalad/FeloniousActivity/issues/95), before Update 2: nobody practices or makes mistakes on a shift with no work, a new name that nobody follows doesn't leave the undercover officer standing there alone, and a new shift hour starts tomorrow instead of cancelling today's.
- Workers' own story arcs (#153). Seven people have one small favor to ask so far, in [the crew's story](../story/crew-story.md).
- A front's schedules, sick days and bills in depth (#174), with [the front businesses](fronts.md#update-2-other-people-run-it).
- Prison friends who join the crew, with the prison game in Update 3.
- Player cops running informants of their own, in Update 5.

## Content rules

- **Rule 2.** The cook makes invented products, and no row names a reagent, a step or a quantity of one.
- **Rule 3.** Nobody works better for using. Lenny's bad weeks are bad.
- **Rule 5.** Everyone is 18 or older, checked twice.
- **Rule 10.** Enforcers stand there and speak firmly. What police do stays at the level of the news: people are held, some talk, and the game never explains how to get around it.

## Questions worth playing before deciding

- Is a crew of twelve (`MaxCrew`) fun, or a spreadsheet?
- Should the game ever confirm that someone talked, or only show CI-1 at discovery? The rules here only show it at discovery.
- Is one late week the right line? Now it costs you a person, and two weeks costs you most of the crew.
