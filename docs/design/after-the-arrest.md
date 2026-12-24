# After the arrest

What you do once you're caught: booking, the night in the cell, bail, the week out on bail, court, county jail and, later, prison. This is a design with data tables and a checking tool, and from stage 2's rules the code is written and tested ([how it works](../../Plugins/FeloniousSim/README.md#how-it-goes-after-an-arrest-in-short)). It is switched off until stage 2, has nothing in Unreal yet, and changes nothing in version one. It builds on the [law side design](https://claude.ai/artifact/UHZ27bHP4M1QTcimAgqbcV) (L numbers), [the case file](../../Plugins/FeloniousSim/README.md) that stage 2 already has code for, [long-term progression](progression.md) and your ideas (# numbers). "List 312" means number 312 in the 500-idea list; those are still waiting for your pick, so the ones used here are suggestions until you say otherwise.

What everybody says along the way is [the arrest and court story](../story/caught-story.md). What the file, the bail, the ways out and court look like is [drawn screen by screen](../ui/README.md#stage-2-after-the-arrest). How to build the smallest version in Unreal is in [build weeks 48 to 52](../guides/build-weeks/weeks-48-52.md).

**This is a game, not legal advice.** The county, the court and its rules are invented. They borrow the shape of the real US system and bend it wherever that plays better.

## The idea in one paragraph

All game long the police build a case against you and you only see hints of it. The arrest turns that around. **For the first time you can open the file, and you have one week to take it apart.** You learn who noticed what, you find the weak spots, and most of those weak spots depend on how you lived before anyone knocked: whether Doreen likes you, whether you ever hung the curtains, whether you're the kind of person somebody would speak up for. It's a detective game about yourself.

## What it promises

Each promise has a way to check it. The ones marked *checked* fail the repository's check if a number breaks them.

| Promise | How it's kept |
| --- | --- |
| **Nobody waits.** From handcuffs to the street is 12 real minutes or less the first time, and 6 or less after that, with a choice every minute or so. | *Checked.* Now 11¾ and 5 minutes. The week on bail and any sentence served at home stay under 6 real hours of normal play on the full game's clock, also checked. |
| **You always learn why.** You see what gave you away before you decide anything. | The discovery scene comes before the bail hearing. The stage 2 test: 8 of 10 arrested testers can name what gave them away, and fewer than 2 in 10 call it random (law design). |
| **Being broke is never a dead end.** There's always a free way out, and honest work covers the rent and a new start. | *Checked,* for every kind of charge and any record. |
| **Getting caught always costs something.** Somebody who sells does worse than if they'd never been arrested, whatever they choose, even when the case is dropped. | *Tested* with simulated players who each play twelve weeks twice, once caught and once not ([the numbers](#what-an-arrest-costs)). |
| **Money buys fewer rules, not a better result.** | Paying in full, a bond and supervised release all lead to the same courtroom. |
| **Nothing is secret.** Every step in bail, the odds and the sentence is on screen as it's added. | The only roll that decides a sentence is the verdict, and you see the odds before you choose it. |
| **A first arrest never ends in prison,** unless the charge is as serious as trafficking. | *Checked* (`FirstArrestMaxRung`). |
| **You never lose who you are.** Skills, the secure stash, your home and your phone stay yours. | *Checked* for skills and the stash ([DT_CaughtCarryover](../../Data/Progression/DT_CaughtCarryover.csv)). |
| **There's no one right answer.** Taking the early deal, waiting and fighting are each the best move in some usual case. | *Checked* on four typical cases. |

## The shape of it

| Part | Stage | In the game | Real time |
| --- | --- | --- | --- |
| [Booking and the cell](#1-cuffs-to-street) | 2 | The rest of the day, one night, one morning | 12 minutes, then 5 on later arrests |
| [The week on bail](#2-the-week-on-bail) | 2 | 7 days, played as normal days with a file on the table | About 5½ hours of normal play on Real pace, under 2 on the demo's clock |
| [Court](#3-court) | 2 | One morning | About 4 minutes |
| [County jail](#4-county-jail) | 2 | 3, 10 or 30 days | 3, 6 or 10 minutes |
| House arrest and probation | 2 and 3 | 5 or 7 days at home | 4 to 5½ hours of normal play, with rules |
| [Prison](#5-prison-update-3) | Update 3 | Two years or more | 10 minutes a year, 3 hours at most (L17) |
| [Parole](#parole) | Update 3 | A level of its own (L22) | 30 to 60 minutes |

**What the clock does.** The full game runs on [Real pace](progression.md), a 48-minute day nobody skips. Being locked up is the one exception, in solo only: the night in the cell cuts to morning, and a stay in county or prison moves the world outside by its days. With friends the world never jumps. You're out when your scenes are over, whatever the hour.

## 1. Cuffs to street

Stage 2. Fourteen short scenes on one small set, Corvale County Jail: a booking hall, a holding cell and an interview room. Whoever arrests you, sheriff or city, you're booked here. The order and minutes are in [DT_CustodyScenes](../../Data/Custody/DT_CustodyScenes.csv).

**The arrest and the ride (1 minute).** Deputy Coombs reads the card in a voice that has read it before. You come quietly or say one thing, and whatever you say is written down. No fight and no chase in stage 2. Then a small window in a van, your own street going by, and a song you like on the radio.

**The tray (45 seconds).** You empty your pockets into a gray tray while a clerk names each thing out loud. It holds what you were really carrying. Then the choice that teaches the whole system: **read the sheet before you sign it, or just sign.** Reading takes a few seconds and can show a mistake in the paperwork, the same kind of gap that can break a chain of custody later.

**Ten fingers (30 seconds).** Roll each finger across the glass, slow and even. A smudge means again. It's the steady hand from trimming, on purpose: the first familiar control in a strange place.

**The photo (30 seconds).** Stand on the painted feet, face front, and hold a face for a count of three. Blank, tired, smiling, sorry. **That picture is this run's picture from now on:** on the load menu, on the court papers, and on page six of the Corvale paper, which Lenny cuts out (list 311).

**The questions (75 seconds).** A detective with a folder and all day. Three questions. Four answers each time: *I want a lawyer*, answer, dodge, or lie. The lawyer answer is first in the list, always there, for everyone, and it costs nothing. The others are tempting for a reason: a dodge can show you what they already know, because the next question gives it away. A lie is written down and checked during the week ([lies are inventory](../mechanics/10-lies-are-inventory.md)). Keeping quiet counts toward the Stand Up title.

**One phone call (75 seconds).** Your phone is in the tray, with everyone's number in it. **You dial by hand, from memory** (list 312, one of the list's own top picks). Two numbers are painted on the wall, the public defender and Night Heron Bail Bonds. For anyone else you have to know the number yourself: you, the player. A wrong digit gets a stranger who has a minute.

| Who | What the call does |
| --- | --- |
| The public defender | They come before breakfast, with time for one more question. The only call that isn't recorded. |
| Night Heron, "we never sleep" | The bond is ready the minute the judge says a number, and the first payment is a third smaller. |
| Kai | Waters what's left, takes in the mail, tells your regulars you're sick. |
| Mom (from stage 3) | Sends $100 she doesn't have. You can say no. She remembers either way. |
| Nadia, who's a paralegal | Tells you two things to ask about, then stops buying for a week, because you called her from *there*. |
| Mr. Pruitt | THIS NUMBER IS FOR EMERGENCIES. Four extra days on the rent. |
| Lenny | Stays on the line until the time runs out. It doesn't fix anything. |
| Plumber (from stage 3) | "wrong number" |

Writing one number on your hand in the days before is allowed, and it's the kind of thing players will tell each other. Settings has **Remember numbers for me**, for anyone who needs it or just wants it. The numbers and lines are in [DT_PhoneCalls](../../Data/Custody/DT_PhoneCalls.csv).

**The cell, in three beats (2½ minutes).** *Evening:* someone else is already here. Talk, listen or lie down. Some cellmates give good advice; one is fishing for a story to trade, and listening first is how you tell (list 313). Your tally marks from earlier arrests are still on the wall. *The small hours:* on your back, moments from your last weeks come back one at a time, a knock, the lamp in the window, a smell on the stairs, a buyer who never haggled. **You get one guess at what gave you away.** *Morning:* breakfast through a slot, and somebody who'd like your orange.

**Discovery (90 seconds).** Your lawyer opens the file on the table. First your guess is checked against the strongest thing in the file that you can do something about. When it's only sales to the undercover buyer, that's the answer. Guess right and you've saved yourself some digging: one extra appointment on your first day out. Then the file itself, **one line for each kind of evidence, three to five lines in a usual stage 2 case,** each with who, when and how much it weighs. A public defender has time to explain three lines, your own lawyer six. The whole file goes home with you either way, so nothing is ever lost by asking the wrong question.

> **A patrol.** *An officer saw a purple light, four floors up, from a moving car.*
> Weak spot: yes. "How long did he look? Could he see a plant, or a color?"

**The hearing (75 seconds).** By video link from the same interview room, so stage 2 needs no courtroom. The judge is slightly out of sync. Bail is added up in front of you, line by line: the charges, half again for each earlier arrest, double if you've ever missed court, and a tenth off for each tie to the town, up to three (rent paid on time, a job, someone who'd speak for you).

**The ways out (45 seconds).** Side by side, with today's price, the later price and the rules each one brings ([DT_ReleaseRoutes](../../Data/Custody/DT_ReleaseRoutes.csv), and today's deal from [DT_Deals](../../Data/Custody/DT_Deals.csv)). For a first raid, with bail at $15,000 before any ties:

| Way out | Now | Before court | Back afterwards | What it's like |
| --- | --- | --- | --- | --- |
| Pay all of it | $15,000 | $0 | All of it | Hardly any rules. |
| A bondsman | $375 | $1,125 | Nothing | They call every day, and you pick up. |
| Supervised release | $0 | $0 | | Curfew, check-ins, and deputies who can walk in. Not for the most serious charges or a third arrest. |
| Take the deal today | $0 | $0 | | One rung off and it's over. No week, and nothing else can help you. |
| Wait inside | $0 | $0 | | The week passes in 4 minutes. The case stays as strong as it is. Never closed to anyone. |

Later stages add friends (co-op, stage 3), family (stage 4, from your background) and the crew (Update 2).

**Your things in a bag (30 seconds).** Check it against the sheet. Your phone starts up and everything arrives at once. The door opens on early light. Until the walk home is built in stage 3, the game cuts to the bus stop on Tallow Street outside the Halcyon.

**The second time** it's five minutes: the ride, the small hours and the first-time lines are gone, the prints are two fingers, and the clerk knows your name.

## 2. The week on bail

Stage 2. This is the heart of it, and it's played in the room you already have. Seven normal days, because a rent day always falls inside them, then court on the morning of day 8. On Real pace that's three or four evenings of play, so the case hangs over you the way it should. You can still grow and sell. The difference is a file on the table, a list of rules on the fridge, and two appointments a day.

### Appointments

Each day holds two, one in the morning and one in the afternoon, and one on the day you get out: **13 in all, and always more you want to do than fit.** In stage 2 you pick one at your front door, the screen fades, and you play one short scene or read one line. From stage 3 they're places you go. Evenings are yours, which is when the customers come.

**Each takes two in-game hours,** there and back (`AppointmentHours`), four real minutes on Real pace. The plants grow, and texts wait on your phone until six, when the first knock can come. If the bondsman calls while you're out, the phone rings in your pocket, so going out never costs you a call. Two hours is the most that works: with three, a class you leave for just before eight would end after the ten o'clock curfew, and two appointments would eat more than half of the day before customers come.

What a slot buys ([DT_DefenseWork](../../Data/Custody/DT_DefenseWork.csv), [DT_WeakSpots](../../Data/Custody/DT_WeakSpots.csv)):

- **Work a weak spot** in the file, below.
- **Look better to the judge:** ask someone to speak for you, take a class, help paint the stairwell (some of the graffiti is about you), buy one decent jacket, write what you'll say.
- **Day work:** $70 for moving a couch or handing out flyers dressed as a tooth, four times at most in the week. That's $280, enough for the rent and a new start.
- **What your rules demand:** supervised release takes two for check-ins.

### Weak spots

Every kind of evidence says honestly whether it has one. Working it makes the judge count it for less, and **how much less depends on what you did before the arrest.** You can't fix that now. You can only find out.

| In the file | The week's work | It goes better if, before all this, |
| --- | --- | --- |
| A neighbor's tip | The lawyer's investigator talks to the neighbors | Doreen likes you. She'll say what she really saw: people. |
| A smell complaint | Photograph every drain in the building | The pipe leaked, and the landlord put it in writing. In capitals. |
| A patrol saw a light | Stand where the car was, at night, and take the same picture | You had blackout curtains up. |
| Power records | An electrician's letter, $40 | The building's power went out. The wiring is on record. |
| A customer talked | Lay out who owes you money | You'd given Lenny credit. Someone who owes you has a reason to want you gone. |
| Your trash | Count the apartments that share the bin | |
| A witness at the door | Time it with a stopwatch. "About a minute" was nine seconds. | |
| Your phone | Read the warrant for the word "phone" | |
| Seen through the door | Put the chain on, stand in the hallway, and look | |
| Someone who works for you talked (Update 2) | Ask what they were promised, and get it in writing | |
| Sales to the undercover buyer | **No weak spot, and the screen says so.** He's proud of the tape. | |
| What the search found | **No weak spot. Fight the search instead.** | |

**The big one: the search.** A warrant is built from the same lines you've been working on. When what's left of them would no longer get even a "come back with more" from the judge, the search falls, and everything it found goes with it: the product, the plant, the scale. In the tests that takes a typical raid's case from 220 to 42. It doesn't come from one clever trick. It comes from working two spots *and* having lived in a way that helps both.

Your lawyer also checks the paperwork for free. About one case in six has a real break in the chain of custody.

What you can't do is lean on a witness. People who gave a statement are on your stay-away list, and the lawyer's investigator does the talking.

### The judge's view

A sheet with your name on it, visible all week, with a point for each good mark and one off for each bad one. Rent paid, three shifts worked, every rule kept, a clean jacket, somebody who took a morning off for you. Broken rules, a lie from the questions, and a new complaint about the same hallway count against you. **Three points move the sentence down one rung, six move it two, and never more.** Below minus one, it goes up one.

### The rules

One list of rules covers bail, probation, house arrest and parole, so each is built once ([DT_Conditions](../../Data/Custody/DT_Conditions.csv)).

| Rule | Paid in full | Bond | Supervised | In play |
| --- | --- | --- | --- | --- |
| No new arrests, be in court, stay-away list | ✓ | ✓ | ✓ | A new arrest or missing court ends bail on the spot. |
| The bondsman calls | | ✓ | | Once a day at a random hour, four rings. During a sale more often than seems fair. |
| Check-ins | | | ✓ | Two appointments a week with an officer who has the wrong file. According to it you've been very good about your boat. |
| Curfew at ten | | | ✓ | You're home anyway. Your visitors are the problem. |
| Deputies stop by | | | ✓ | The thirty-second hide, without the right to say no. |

Broken rules only count when someone notices. One strike is a warning, two is a bad week, **three sends you back in until court.**

### The calendar

A few things always happen, so the week has a shape ([DT_CustodyEvents](../../Data/Custody/DT_CustodyEvents.csv)). Between them come smaller ones picked at random.

| Day | What happens |
| --- | --- |
| 1 | Home, the moment you walk in. Drawers out, one boot print on the mail, and under the radiator **one seed. Every raid misses something.** By noon the news has got around. |
| 2 | Doreen's at the door. She isn't judging. She has notes. |
| 4 | The prosecutor's office calls from a car. The offer is good until tomorrow night. |
| 5 | Plumber: "need a box kept warm one night. 300. you're the last place they'd look." The offer ends at midnight. |
| 6 | The rulings, one weak spot at a time. |
| 7 | The last night. No timer and no knock. Who gets the key? |
| 8 | Court, nine o'clock. The bus is late. |

The offer ends **the night before** the rulings, so taking it is a bet on your own work: how good are your weak spots really?

### A week, played

Ash is raided on a Tuesday. Two sales to Mitch, a smell complaint and one tip from 4A got the warrant, and it found a plant, product and a scale. The charges add up to $15,000 of bail. The rent's always been on time and Kai would speak up, so it's $12,000. The secure stash had $400 in it. That's enough for the bond's first $300, but not for the other $900, so Ash takes supervised release.

Day 1, Ash guesses right about the smell and has two appointments instead of one: a shift, then photographs of every drain in the building. Day 2, a check-in, then the investigator, who comes back to say Doreen talked for an hour and only ever said "visitors". Day 3, two shifts, because rent's coming, and that evening the deputies stop by while a seedling is under the sink. Day 4, the call: one rung off, which is probation if the rest of the week goes this well. Ash looks at the file. The smell was the leaking pipe, and the pipe is in the landlord's own text. Doreen's on side. Ash lets the offer go.

Day 6, the lawyer calls. The smell: cut to a quarter. The tip: out. "And without those, she wouldn't have signed that warrant. The search is gone. Everything they found is gone." What's left is two sales on tape. Court offers the first-offender program. Ash could make them prove it instead, at about 1 in 4 to lose, and lose a weekend. Either way it's Ash who chooses, and Ash knows exactly why it's come to this.

With no leaking pipe on record and a neighbor who can't stand you, the search stands. The right move is that midweek call, and the same week ends in probation. With no work at all it ends in county.

## 3. Court

Stage 2 plays court on the interview room set with the flag moved. The courthouse is its own set from stage 3.

1. **The morning.** Get dressed, be there at nine, sit on a bench and watch a door. Late is a strike.
2. **The last offer.** The prosecutor sits down with a folder and twelve other cases. **If your case is weak now, they take two rungs off to be rid of it. If it's strong, they offer nothing.** Weak means under the "beyond a reasonable doubt" line.
3. **Make them prove it.** The odds are on screen, worked out from what's left of the case: 35% to lose at probable cause, 90% at beyond a reasonable doubt. Win and you walk. Lose and it's one rung worse.
4. **The ladder.** The sentence is a marker on a ladder, and every step is named as it moves. Your last word comes from the lines you wrote in the week.

**The ladder** ([DT_SentenceLadder](../../Data/Custody/DT_SentenceLadder.csv)). The most serious charge sets the rung you start on (possession 1, a grow 3, selling 5, trafficking 7). [Every step](../../Data/Custody/DT_SentenceFactors.csv) from there is one rung: up for a second charge, each earlier conviction (three at most), being arrested while on bail, a bad week, and losing at trial. Down for the judge's view and for a deal.

| Rung | Sentence | From | In-game days | Real minutes inside |
| --- | --- | --- | --- | --- |
| 0 | Case dropped | Stage 2 | | |
| 1 | First-offender program: four days of rules, then no conviction. With a record: time served. | Stage 2 | 4, at home | |
| 2 | A $250 fine, in parts if you like | Stage 2 | | |
| 3 | Probation | Stage 2 | 7, at home | |
| 4 | A long weekend in county. **From stage 3: house arrest** | Stage 2, 3 | 3, or 5 at home | 3 |
| 5 | Ten days in county | Stage 2 | 10 | 6 |
| 6 | A month in county | Stage 2 | 30 | 10 |
| 7 to 10 | Two, five, eight or fifteen years | Update 3 | 80 to 600 | 20 to 150 |

Until Update 3 the ladder stops at rung 6, and anything higher becomes a month in county.

**The bill.** Every case ends with $300 in court costs, for the prints, the photo and the bus, even one that's dropped. It's paid like a fine, in five weekly parts. Miss a part and it's a phone call and 10% more. A week later somebody comes and takes it, from the bank first and the jar last, and never the last $260, so it doesn't cost you the rent. Whatever was left to pay on a bond is collected the same way. None of it is ever a new arrest.

**Your own lawyer** ($3,300, the route in [DT_Unlocks](../../Data/Progression/DT_Unlocks.csv)) argues four weak spots instead of two and takes 12 points off the chance of losing. The public defender is good at the job. What she hasn't got is time.

**Stage 3 adds** the walk home from the bus, the courthouse, house arrest, weak spots for the money evidence, and a hearing to win back what was seized. **Update 3 adds** the trial you play, five to ten minutes: pick from the jury pool, question two witnesses, choose when to object, and watch the odds move with each good question (list 576, 577). It also adds the hardest offer, giving someone up, which works on any case and follows you everywhere.

**House arrest (stage 3)** deserves its own line, since it's one of the list's own top picks (list 550). It's the one-room game again, five days, with an ankle monitor that has to charge two hours a day **from the wall socket your lamp uses.**

## 4. County jail

Stage 2, and short on purpose. Your stay is three to ten minutes: a handful of moments with the days sliding past between them, not days you sit through. At each stop you pick one thing ([DT_InsideRoutines](../../Data/Custody/DT_InsideRoutines.csv)):

- **Push the cart.** One tray through each slot, no spilling. People tell things to whoever brings the coffee.
- **The phone line.** Four recorded minutes to steer things at home.
- **Lie low.** The skip button, dressed for the part. It never costs anything.

In between, something happens: a man who lends soup, two for one by Friday. Four people, one deck, fifty-one cards. A face from your block with news that may be true. Soup is money in here, and the first lesson is what a debt feels like when you can't leave.

**Coming home.** Mr. Pruitt puts a tenant in 4B while you're gone. A TENANT WAS PLACED IN YOUR UNIT. HE IS GONE NOW. MOSTLY. You owe one week's rent however long you were away, with three days before it's late. Day work is there for anybody with less than $260, two shifts a week, **whether they were ever arrested or not.** That's $140, so the $160 rent is $20 short, and one eighth sold ($35) covers it. The week after pays for $98 of new gear. Somebody who sells nothing at all loses the room in the end, caught or not. If only an arrest brought day work, somebody broke would do better by getting caught.

**Your regulars.** The ones who trust you least stop texting: three in ten after an arrest, half after a stay, one in five after a raid alone. They come back one a week, the ones who trusted you most first, and with half the trust they had. Somebody who already buys from a rival crew (stage 3) isn't counted: they had gone before the arrest.

### What an arrest costs

Simulated players answered their regulars' texts for twelve weeks with free product, so whatever the raid took from the grow comes on top. Each played the same twelve weeks twice, once caught and once not. What they spent counts as theirs, and what they still owe the court counts against them. There were 2,880 arrests for each kind of player: every way out, by warrant and in the street, on five days of the rent week, with a clean record, two convictions and a dropped case.

| Player | Usual cost of an arrest | Came out ahead |
| --- | --- | --- |
| Five regulars, keeps their money | $1,508 | Nobody |
| Five regulars, spends nearly all of it every evening | $1,411 | Nobody |
| Three regulars, keeps or spends | $1,670 or $1,767 | 2 in 2,880, by $128 at most: luck with who texts |
| Two regulars, keeps or spends | $960 or $1,145 | About 1 in 40, all but one because their uncaught twin happened to lose the room |
| Sells nothing, lives on day work | $370 or $965 | Nobody |

By way out, for somebody with five regulars who keeps their money:

| Way out | Least it ever cost | Usual cost with a sentence | Usual cost if the case is dropped |
| --- | --- | --- | --- |
| Pay all of it | $76 | $3,678 | $664 |
| A bondsman | $802 | $5,170 | $1,845 |
| Supervised release | $356 | $1,071 | $774 |
| Wait inside | $714 | $1,583 | |

The first two look worst because those players had $30,000 in the bank, and a stay in county takes a tenth of it for lawyers. **Who loses the room.** Nobody who sells and keeps their money lost it because of an arrest, and neither did anybody with five regulars. One regular is enough: in 480 arrests of a player with a single regular and $300 or nothing saved, every one kept the room for twelve weeks. Two kinds of player do lose it:

- **Somebody who sells nothing.** Two shifts are $20 short of the rent every week. With $300 or more, and careful with it, they last the twelve weeks if they're never caught. After supervised release 1 in 6 lose the room, and after waiting inside more than half do. With nothing saved they lose it in the first week, unless an arrest gets in first.
- **Somebody with $30,000 in the bank,** two or three regulars, who spends down to $189 every night. That's too rich for day work, and these players never used the cash machine, which came later. Taking out the rent there saves them: in the [long game](../balance/long-game.md), 7 in 80 steady players and 33 in 80 hustlers lost the room after an arrest without it, and 0 and 2 with it.

The court only collects from somebody who holds more than $260. A player who sells little or nothing and never holds that much can be up to $300 ahead in hand after one arrest, with the court still owed. It doesn't build up: caught every three weeks for half a year, somebody who sells nothing always ends behind, and somebody with one regular was $15 ahead in hand at best.

## 5. Prison (Update 3)

The prison game (#5, #42 to #45, #77 to #79) is a later update, designed now so stage 2 doesn't paint it into a corner. Fallow Ridge State Prison is its own map, reached by a long bus ride that hides the loading.

**The clock.** Ten real minutes for each sentenced year, three hours at most (L17). A year is **two played days, one in summer and one in winter,** five minutes each. Two years is four days you remember, not two years of waiting.

**A day, block by block:**

| Block | What you do |
| --- | --- |
| **Count and breakfast** (30 seconds) | Stand at the door. The day sheet slides under it: who's on shift, what's for lunch, who's looking for you. |
| **Morning** (75 seconds) | Your pick. |
| **Midday** (75 seconds) | Your pick. |
| **Yard or evening** (75 seconds) | Your pick. |
| **Lights out** (45 seconds) | Trade, write one letter, or listen. Some nights the lights come back on, there's a whistle, and you have thirty seconds. You've done this one before, with a plant. |

**What you pick from.** Each routine is a hand skill you already have, opens a door nothing else opens, and gives the practice [progression](progression.md) set for it.

| Routine | In your hands | The door it opens |
| --- | --- | --- |
| Kitchen | Portion trays by eye on a scale that's a little off | The back hallway, and everyone's favor list |
| Garden | Six beds of vegetables, and nobody else who knows what a hungry leaf looks like | Outdoors |
| Workshop | Fix chairs to a tolerance while a guard counts screwdrivers | Tools and the loading dock |
| Library | Find the right page before the bell | Appeals and early parole |
| A class | Work a page of honest books, later teach it | A quiet room and a teacher's trust |
| The yard | Pick who to walk beside | Everyone. Groups go by neighborhood and crew, never race (L20). |
| The dog | Teach a shelter dog to sit, wait and come back. In a season it leaves with a family. | Nothing you can use. It's the one people pick twice. |
| The radio hour | Two songs, one dedication, ninety seconds of talking | The whole prison's ears (code talk, L21) |
| Work release | A van, a car wash, back by five | The gate, in your last year |

**Good days.** A good block takes up to nine days off. Fill all six blocks of a year and that's 54 days, the real federal limit the law design cites.

**Three ways to do time,** and you can change your mind:

1. **Get out early.** Library, classes, good days, a clean sheet, the parole hearing halfway through.
2. **Run it from inside.** The recorded phone line, visiting day, a man going home on Tuesday who'll carry one message word for word. He gets one word wrong. From Update 2 your crew's Manager keeps the business moving, slower and leakier than you would, and wages still have to be paid.
3. **Run the place.** Soup, favors, the kitchen's back hallway, and the rival you've been texting for months on the other side of the wall. He knocks. It's shave and a haircut.

**The world outside keeps going.** In solo it moves 40 in-game days for each sentenced year. In co-op it doesn't jump, because your friends are still in it.

**Skipping it** is always allowed in solo (L28): half the practice, none of the people, and the business pays for the time.

**One escape attempt** per sentence belongs to a later pass on Update 3. It's rare, it's loud, and most of them end back here.

### Parole

A storefront office on Calder Street, an officer with ninety cases, and a form with one small box and no room to explain (L22). It uses the same rules table as bail, so most of it is already built by then: check-ins, curfew, visits, and a job. A debt you owe to whoever looked after your family isn't about money (list 590). Sixty clean days opens the way to a cleared record. If you lost your home, a room in the halfway house by the courthouse is the new one.

## 6. Friends, crews and servers

- **Co-op (stage 3).** Your ten minutes inside are ten real minutes for your friends too, and the clock never jumps for you, so nobody waits for anybody. They can raise your bail, keep the plants alive or go through your drawers. Your one call can ring a friend's phone for sixty seconds of real talk. Until you're out, they see a chair with your jacket on it.
- **[The crew](crew.md) (Update 2).** The Manager role takes over while you're inside. A crew member's own arrest uses these same bail and deal tables, and whether they talk is up to how you treated them.
- **Community servers (Update 4).** Logging off in custody counts as an arrest (L26), skipping court puts a bounty on you (L16), and there's a fresh start after release (L27).
- **Player cops (Update 5)** get the other side of the same table: the questions, the offer and the witness stand.

## 7. What it never shows

- No strip search, no sexual violence, no beatings used as punishment or as a joke. Nobody dies for good.
- No race-based groups, and no jokes about bodies, accents or faith.
- Everyone in custody is an adult (content rule 5).
- Contraband and code talk stay at the level of a news story (content rule 10). How a phone got in happens off screen.
- Guards, officers, defenders and judges are people. One's kind, one's tired, one's bored. So is everybody in the cells.
- The [content toggles](../roadmap.md) (#226) planned for stage 4 can shorten custody to the file, the hearing and the ways out.

## 8. The tables

Fourteen tables in `Data/Custody/`, each row marked with the stage or update that first uses it. Column meanings are in [row-structs.md](../../Data/row-structs.md#custodycustodyrowsh).

| Table | What it holds |
| --- | --- |
| [DT_CustodyRules](../../Data/Custody/DT_CustodyRules.csv) | The main numbers: days on bail, appointments, day-work pay, how bail adds up, the odds in court, strikes, prison time. One row for each row of `DT_CaseRules`, same name. |
| [DT_CustodyScenes](../../Data/Custody/DT_CustodyScenes.csv) | Every scene in order, its set, its minutes the first time and later, and what you do, choose and change. |
| [DT_PhoneCalls](../../Data/Custody/DT_PhoneCalls.csv) | Who your one call can reach, their number and what they do. |
| [DT_ReleaseRoutes](../../Data/Custody/DT_ReleaseRoutes.csv) | The ways out and what each costs. |
| [DT_Conditions](../../Data/Custody/DT_Conditions.csv) | The rules, and which of bail, probation, house arrest and parole use each. |
| [DT_WeakSpots](../../Data/Custody/DT_WeakSpots.csv) | One row for every kind of evidence in the case file: the work, the cost, and how much of it is left afterwards. |
| [DT_DefenseWork](../../Data/Custody/DT_DefenseWork.csv) | Other uses of an appointment, and what the judge notices without being told. |
| [DT_Lawyers](../../Data/Custody/DT_Lawyers.csv) | What each lawyer has time for. |
| [DT_Deals](../../Data/Custody/DT_Deals.csv) | The offers, when they come and when they end. |
| [DT_SentenceLadder](../../Data/Custody/DT_SentenceLadder.csv) | The rungs. |
| [DT_SentenceFactors](../../Data/Custody/DT_SentenceFactors.csv) | Where a charge starts, and every step up or down. |
| [DT_CustodyEvents](../../Data/Custody/DT_CustodyEvents.csv) | What happens in the week, in county, in prison and on parole. |
| [DT_InsideRoutines](../../Data/Custody/DT_InsideRoutines.csv) | What to do with a block of time inside. |
| [DT_InsideTrade](../../Data/Custody/DT_InsideTrade.csv) | What soup buys. |

`python3 Tools/caught.py` plays the numbers and prints what they give; change one, run it again, and see how the weeks end. `--check` tests the promises above, and the repository check runs it on every push.

## 9. How the numbers were chosen

For the first draft, 2,500 stage 2 stories were played with the case file's own code: different amounts of smell, light, visitors and sales to the undercover buyer, all picked at random. 1,999 of them ended in an arrest. That's not how real players will play, so treat it as a first guess that the playtests replace. It showed three things that changed the design:

- **Every arrest had sales to the undercover buyer in it,** and in 71 of 100 those sales were the only charge. So that evidence has no weak spot, or most cases would melt.
- **Challenging paperwork would almost never have worked.** 83 cases in 100 had no break in the chain of custody. The week needed something better to do, which is where weak spots came from.
- **Taking out any one line of a warrant would have sunk nearly every search.** Most warrants clear the line by only a few points. That would make a raid meaningless, so the search only falls when what's left is under three quarters of the line, where the judge would have said a flat no.

With the finished numbers, a full week's work by a public defender on the 584 raids brought the search down in 68 of 100 when the past helped with both spots, and in 2 of 100 when it didn't.

How a week ends for four usual cases (bold is the best choice on average, and a percentage is the chance of losing at the end). "Some work" is two weak spots and three good marks; a "full week" is two weak spots and six. "It helped" means the past helped with both.

| Case | The week | Strength | After the rulings | Today | Midweek | Last offer | Make them prove it |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Two sales to Mitch | No work, bad week | 61 | 61 | A long weekend in county | Ten days in county | A long weekend in county | **53%: A month in county** |
| Two sales to Mitch | Some work | 61 | 45 | A long weekend in county | Probation | A fine | **28%: Ten days in county** |
| Two sales to Mitch | Full week, nothing helped | 61 | 45 | A long weekend in county | A fine | **First-offender program** | 28%: A long weekend in county |
| Two sales to Mitch | Full week, and it helped | 61 | 42 | A long weekend in county | A fine | First-offender program | **22%: A long weekend in county** |
| Two sales to Mitch | Full week, own lawyer | 61 | 42 | A long weekend in county | A fine | First-offender program | **10%: A long weekend in county** |
| Three sales to Mitch | No work, bad week | 86 | 86 | **A long weekend in county** | Ten days in county | A month in county | 90%: A month in county |
| Three sales to Mitch | Some work | 86 | 65 | A long weekend in county | Probation | **A fine** | 59%: Ten days in county |
| Three sales to Mitch | Full week, nothing helped | 86 | 65 | A long weekend in county | A fine | **First-offender program** | 59%: A long weekend in county |
| Three sales to Mitch | Full week, and it helped | 86 | 62 | A long weekend in county | A fine | **First-offender program** | 53%: A long weekend in county |
| Three sales to Mitch | Full week, own lawyer | 86 | 62 | A long weekend in county | A fine | **First-offender program** | 41%: A long weekend in county |
| First raid | No work, bad week | 220 | 220 | **Ten days in county** | A month in county | A month in county | 90%: A month in county |
| First raid | Some work | 220 | 213 | Ten days in county | **A long weekend in county** | Ten days in county | 90%: A month in county |
| First raid | Full week, nothing helped | 220 | 213 | Ten days in county | **Probation** | A long weekend in county | 90%: Ten days in county |
| First raid | Full week, and it helped | 220 | 42 (search fell) | Ten days in county | Probation | First-offender program | **23%: A long weekend in county** |
| First raid | Full week, own lawyer | 220 | 42 (search fell) | Ten days in county | Probation | First-offender program | **11%: A long weekend in county** |
| Second raid, one conviction | No work, bad week | 220 | 220 | A month in county | A month in county | A month in county | **90%: A month in county** |
| Second raid, one conviction | Some work | 220 | 213 | A month in county | **Ten days in county** | A month in county | 90%: A month in county |
| Second raid, one conviction | Full week, nothing helped | 220 | 213 | A month in county | **A long weekend in county** | Ten days in county | 90%: A month in county |
| Second raid, one conviction | Full week, and it helped | 220 | 42 (search fell) | A month in county | A long weekend in county | A fine | **23%: Ten days in county** |
| Second raid, one conviction | Full week, own lawyer | 220 | 42 (search fell) | A month in county | A long weekend in county | A fine | **11%: Ten days in county** |

`python3 Tools/caught.py --markdown` prints this table again after a change.

What the table says in words: with no work, take the deal today. After a raid, take the midweek offer unless your past helps you. When the case is only sales, wait for the last offer, because the week makes it weak. When the search has fallen, or there are only two sales, make them prove it.

**From the real world,** bent to fit a game: a bond costs a tenth of the bail and [you don't get it back](https://www.nolo.com/legal-encyclopedia/acceptable-forms-bail.html). A search falls when, [with the bad parts set aside](https://www.law.cornell.edu/supct/html/historics/USSC_CR_0438_0154_ZS.html), what remains couldn't have supported the warrant. Searching a phone [usually needs a warrant of its own](https://www.law.cornell.edu/supremecourt/text/13-132). Phone numbers come from [555-0100 to 555-0199](https://nanpa.com/numbering/555-line-numbers), the block kept for fiction. Real cases take months and real sentences don't pass in minutes. The numbers for bail, odds, points and rungs are tuning, not law. A web search in December 2026 found no real business called Night Heron Bail Bonds and no real prison called Fallow Ridge.

## 10. What to build, and when

| Stage | What's in it |
| --- | --- |
| **1, now** | Nothing. |
| **2** | The jail set, booking, the call, the cell, discovery, the video hearing, five ways out, the week with fades for appointments, street weak spots, the short court morning, rungs 0 to 6, county. |
| **3** | The walk home, the courthouse, appointments as places, house arrest and the ankle monitor, money weak spots, the seizure hearing, friends paying bail. |
| **4** | Family safety nets from your background, difficulty and content toggles. |
| **Update 2** | The Manager running things, the crew paying bail, crew arrests. |
| **Update 3** | The trial you play, giving someone up, defending yourself, prison, parole, appeals. |
| **Update 4 and 5** | Servers' custody rules and bounties, then the other side of the table. |

**Stage 2's size, as a guess: about 9 build weeks.** One for the rules and the scene order, one for the gray-box jail, two for booking and the call, one for the cell and the file, one for the hearing and the ways out, two for the week, and one for court and county. The rules are written already ([section 11](#11-what-the-code-has-and-what-it-still-needs)), so the first of those weeks should come down.

**Start with the smallest version, about 4 weeks.** Stage 2 also has to fit demo version 2, the first of the town, the patrol, the warrant and the raid, and there isn't room for all 9 weeks of this beside them. The rest waits for spare weeks. The smallest version that still delivers the idea is the photo, the guess, the file, a hearing with three ways out (bond, supervised, wait), a week with weak spots and three rules, and one screen for the offer and the ladder. Booking's tray, prints and questions, the phone call and the county moments come after it, in that order of value: the call first, the questions second.

**If time runs short, cut from the bottom:** county moments (play it as one line and a fade), the tray and prints, random week events, the judge's view. **Never cut** the file, the guess, or the week.

**How to know it works** (stage 2's "getting caught feels fair and opens new play", #215):

1. Get arrested on purpose. In 12 minutes you're on the street and can say, without looking, what gave you away.
2. Load a save with $0 in it and get arrested. You get out, pay the rent and have a seedling growing by the end of the week, without selling anything.
3. Two testers get the same raid. One is friendly with Doreen and has curtains, one isn't and doesn't. They end on different rungs and can both say why.
4. Ask testers afterwards whether they'd rather have reloaded. If more than 3 in 10 say yes, the week isn't good enough yet.

## 11. What the code has, and what it still needs

**Written, tested and switched off** (`Plugins/FeloniousSim`, the `Custody` and `Case` folders):

- **The case file** can make a whole kind of evidence count for less (`KeepsShare`), then weighs the search warrant again with what's left, using `ComeBackShare`.
- **The rules after an arrest:** booking, bail, the ways out, the week, strikes, the judge's view, the rulings, the offers, the odds and the ladder. The tests compare its results with `Tools/caught.py`.
- **What an arrest takes and what the past gives:** the jar, the bags, the stash, the bank, the regulars, the crew and the rent, and who'd speak for you.
- **Saves:** where you are in all this, the photo, convictions, your rules and strikes.

**Still to build:**

- **Stage 2:** the Unreal side (rows, component, scenes, the order they play in), the moments and routines inside county, and a new kind of evidence, a statement, for what you say in the questions, on the recorded phone or to the wrong cellmate. Until then a lie only counts with the judge.
- **Stage 3:** the hearing to win back what was seized.
- **Update 3:** the case file's `Prison` outcome.

Everything runs on the server like the rest. A client asks to work a weak spot or take an offer; it never says how strong the case is.

## 12. Choices you may want to change

None of these block anything, and each is a row or a cell to change.

- **A short court morning comes in stage 2,** while the roadmap keeps courts (#41) for Update 3. Without an ending to the week on bail, stage 2 would stop halfway. It's one screen for the offer, the odds and the ladder; the trial you play stays in Update 3.
- **Dialing the one call from memory** (list 312) is in, with a setting that turns it off.
- **The week on bail is seven days on any clock.** On Real pace that's about 5½ hours, in a climb that takes about 240. If playtests find it thin, raise `AppointmentsPerDay` or shorten `BailWeekDays` in the stage's row of `DT_CustodyRules`.
- **An appointment takes two hours,** `AppointmentHours`. The day already holds only two, so a longer one wouldn't make the choice harder. It would only leave less of the day to play.
- **Your guess in the cell** earns an extra appointment. It isn't from your lists: it was added here.
- **A first arrest can't reach prison.** Harder difficulty presets in stage 4 could lift that.
- **You can sell while on bail.** It's risky rather than forbidden, because a week without the core game would be a punishment.
- **Rent after a stay is one week,** however long the stay was.
- **The $300 in court costs, the late fee and the limits on day work** keep an arrest from paying. Without them, a broke player who was arrested earned more from day work than from selling. They were added here: `CourtCostsUSD`, `FineLateFeePercent` and `BrokeBelowUSD` in `DT_CustodyRules`, and `MaxTimes` for `OddJob`.
- **Day work for every broke player,** from stage 2 on, is `DayWorkPerWeek`. It's two shifts a week, so the rent stays a real threat: $140 against $160. One steady customer covers the rest, and somebody who sells nothing can lose the room. Three would cover the rent without selling. The [long-game report](../balance/long-game.md#what-id-change-next) asked for the same thing, because the rent and the first debt fall due before the first crop.
- **Regulars come back,** one a week with half their trust. `RegularBackDays` 0 makes them leave for good.
