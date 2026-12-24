# Running a front business

What it's like to own the laundromat: who comes in, what your hands do, how you write a page nobody questions, what an investigator sees when he does his laundry in your shop, and why it never turns into a second job. Then the fronts that come after it. Numbers like #29 are idea numbers in the [design doc](https://claude.ai/artifact/Ptj1GLUosdvbepAJHhhn6y), and M numbers are [mechanics](../mechanics/README.md).

**Status: the rules are written and tested, and switched off until stage 3,** when the laundromat opens ([how they work](../../Plugins/FeloniousSim/README.md#how-running-a-front-works-in-short)). Nothing you could see or press is built: no room, no page on a screen. The numbers live in the tables in [`Data/Fronts/`](../../Data/Fronts/README.md), and `Tools/fronts.py` plays twelve weeks of owning the place through the game's own money code to check them.

## The short version

- **It pays you in what crime can't:** calm, news, and a true answer when Mom asks what you do.
- **Drop by, never clock in.** Three short visits a week, about 12 real minutes out of 336. Stay away and it still pays its own way.
- **A full shop can't hide anything, and neither can an empty one.** You can hide the most at about three quarters full. A full, honest week pays exactly what the best lie does.
- **The soap nobody used.** To write in customers who don't exist, you have to buy the soap they would have used. It's real soap, in real boxes, and it piles up in the back room.
- **One decision a week.** On Sunday you write the week's page. That's the only paperwork there is.
- **Nobody shows you the line.** Lorna, who sold you the place, reads the page on Monday, and her face tells you.
- **The investigator brings his own laundry.** The visit lasts exactly one wash, always goes the same way round, and ends with the two of you folding a sheet.

## What a visit feels like

Wednesday, just after seven, your ninth week. Number Nine has gray water halfway up the door and a sock going round very slowly. You put the bucket under it and open the trap. Out comes the sock, and then a ring. Inside it says *O and D, 2011*.

You mop. Ruthanne from the Towers is folding dust sheets, and she's holding the end of one out at you, so you take it. Three folds, a step closer each time. By the third you know that the boiler at the Towers comes out on Monday. Two hundred apartments, and not a drop of hot water. Every machine you've got will be running, and a shop like that has nothing to hide behind. So on Sunday you order no soap, and next week's page will be the best true one you've written.

You've been in there three and a half minutes. On Monday a nurse called Odette comes in with her scrubs, and you have her ring in your pocket.

That's the loop: something small to fix, something odd inside it, somebody to talk to, and one thing worth knowing on Sunday.

## What arrives when

| Release | What the player gets | What stays out |
| --- | --- | --- |
| Stage 2 | Nothing. The case file it builds is what a bad page ends up in. | |
| **Stage 3** | Bright Side Laundry, sold to you by Lorna Bright and paid off out of the takings. Customers by the hour, machines that break, the mop, the Sunday page, the soap, six regulars, news, the letter, and Mr. Ledbetter. | Staff, rotas, opening hours, other fronts |
| **Update 2** | People you hire to run it (#174), a bookkeeper who does the page, late opening, a card reader, and up to seven more fronts (#7, #137). Rivals can [break a window](rivals.md#the-moves). | |
| Update 3 | It keeps going while you're inside. Lorna or a manager writes only what really came in. | |
| Update 4 | On community servers the same shop, sharing the block's customers with everybody else's. | Pages written for you while you're offline |
| Update 5 | A player cop can do the visit: the same walk, the same three questions. | |

## What makes a page believable

A visitor can count four things. The money code already works from the same four (#27), so this only gives each of them something to look at.

| What they can count | What it says | What you do about it |
| --- | --- | --- |
| **The machines that work,** and the hours on the door | How much the place could sell | Fix machines |
| **The soap on the shelf** | How much laundry it could have done | Order soap |
| **The people in the chairs** | What the customers could have paid | Fill the shop |
| **The bags on the drop-off shelf** | Work from customers nobody saw sitting there: up to 35% on top | Nothing. This is where the lie lives. |

The lowest of the three totals is the most the page can say. What's left between that and what really came in is what the week can hide:

<!-- fronts:room -->
| How full | Real sales | It can hide | Soap for that | Clean money, nothing hidden | Clean money, everything hidden |
| --- | --- | --- | --- | --- | --- |
| 40% | $1,320 | $462 | 5 boxes | −$10 | $236 |
| 50% | $1,650 | $578 | 6 boxes | $166 | $469 |
| 60% | $1,980 | $693 | 7 boxes | $340 | $703 |
| 70% | $2,310 | $808 | 8 boxes | $513 | $937 |
| 80% | $2,640 | $660 | 7 boxes | $686 | $1,032 |
| 90% | $2,970 | $330 | 3 boxes | $859 | $1,032 |
| 100% | $3,300 | $0 | 0 boxes | $1,032 | $1,032 |
<!-- /fronts:room -->

Two things in this table are the whole design, and the money code already does both.

- **Both ends hide the least.** An empty shop has nobody to point at. A full one has no machine left that could have washed your invisible customers' clothes.
- **Without a letter, a lie can't take the page past a full week, and with 24 machines a full week leaves $1,032, whoever earned it.** So filling the place doesn't add to the lie. It replaces it, a dollar at a time, until there's nothing left to hide and nothing to be afraid of. The game never tells you to stop. It just stops being worth it.

### The soap nobody used

One box costs $25 and washes $100 of takings. Real customers' soap comes with the ordinary deliveries. For customers who don't exist you order extra boxes on Sunday, and they come on Monday's truck. **No box, no lie:** the page won't take more than the soap could have washed.

So hiding $600 a week means six boxes a week that nobody opens. They stack up in the back room, up to the ceiling if you let them. You can see how big your lie is by whether you can still reach the mop.

You get rid of it by giving it away. A table by the door says **TAKE ONE**. It holds four boxes, somebody takes about one a day, and you fill it when you come by. That's seven a week if you look after it, which is about what a careful owner needs. A greedy one has a wall of soap by spring. People like you for the free soap, and more of them come. The lie turns into clean laundry for half the neighborhood, which is a strange thing to feel good about, and it's meant to be.

How many to order is the week's real question, because you order before you know. Too few, and there's no lie to tell. Too many, and there's the pile. News helps: before a boiler week, a shop that's doing well orders none.

### The Sunday page

Two numbers and a stamp. It takes about two real minutes, it's the only paperwork, and you carry the cash there yourself.

```
  BRIGHT SIDE LAUNDRY                          Sunday, week 6

  In the coin boxes ............................... $2,280
  And the drop-offs ............................... $  600   < turn the dial
                                                    ------
  The week's takings                                $2,880

  Soap for next week   [ 7 boxes ]     washes $700    $175
  In the back: 2 boxes nobody opened

                                       [ CLOSE THE BOOK ]
```

*And the drop-offs* is the lie, and the page is polite enough not to say so. Whatever you write there goes into the till in cash, out of your own pocket. If you don't come on Sunday, Lorna writes down what's in the coin boxes and nothing else.

The first page you ever write is an honest one, because the first soap hasn't come yet.

A page that fits when you write it stays forgiven only while the till holds exactly what you wrote. If more cash goes through the till another way that week, the page counts as one that doesn't add up, and the cash waits for his visit. Lorna's words go by what is in the till, too.

### Finding the line

Nothing on the page says how far you can go. Lorna does, on Monday, by how she reads it back.

<!-- fronts:words -->
| What you wrote in | On Monday she says |
| --- | --- |
| Only what came in, a quiet week | *That's about what I counted.* *Quiet one. We've had quieter. We had a flood once.* *It's an honest page, that. Thin, but honest.* |
| Only what came in, a busy week | *I had to ask a man to stand up so I could mop. Standing room!* *I haven't seen a page like that since my knees worked.* *You did that. I just want you to know that I know that.* |
| Up to 50% of what the week could hide | *Better than it felt. Good.* *The drop-offs do add up, don't they.* *I'd have said a bit less. But I nap.* |
| More than that, up to the line | *Huh. Must have been the evenings.* *Well. I wasn't here the whole time, was I.* *That's every last thing this place could do. Isn't it.* |
| Past the line | *I was here, hon. It wasn't that week.* *Who were they, then? I'd have liked to meet them.* *She reads it twice and gives you back your own pen.* |
| More than 2 times the line | *She closes the book and puts the kettle on.* *She doesn't say anything. She counts the chairs. There are twelve.* |
<!-- /fronts:words -->

That's enough to go on. In the twelve weeks below, somebody who can't see the line and only watches her face hides about three quarters of what they could have, and gets about one letter doing it. After roughly five weeks of closing books, Bookkeeping reaches level 4 and the line appears on the page, as [progression](progression.md) already promises.

## The people

**Lorna Bright,** 71, ran it for thirty years and can't do the floors anymore. She sells it to you and stays on behind the counter. She doesn't know what you do, she never lies, and she isn't stupid. Late in stage 3 she asks you, once: *I'm going to ask you one thing, once. Is that soap for washing?* You can tell her, not tell her, or say you'd rather not answer. Half of what the shop has made since you came went to her, so it's her money you'd be telling her about.

**The customers** come by the hour: evenings on weekdays, late mornings at weekends, Sunday most of all. A visit is about $11 and holds two machines for two hours, so a full week is about 300 visits. The game counts them once per in-game hour, and the bodies in the chairs are only a picture of the count. If nothing's free, they leave.

**Six regulars** come on the same day at the same time every week, with a reason to know something early:

<!-- fronts:regulars -->
| Who | When | What's in the bag | What they know early |
| --- | --- | --- | --- |
| **Odette Pell**, 44 | Monday, 8 a.m. | Six sets of scrubs and one good dress. | A stomach bug |
| **Walt Amory**, 58 | Tuesday, 6 p.m. | Five blue shirts, all the same. | The street is dug up |
| **Ruthanne Cobb**, 61 | Wednesday, 7 p.m. | Dust sheets from the Towers. | No hot water at the Towers |
| **Teo Marin**, 33 | Thursday, 9 a.m. | Aprons. Nine of them. | The street fair |
| **Priya Nand**, 27 | Friday, 7 p.m. | One bag, mostly black. | The college is back |
| **Harold Bing**, 70 | Saturday, 10 a.m. | Fourteen choir robes. | A holiday |
<!-- /fronts:regulars -->

So who you meet depends on which days you drop by, and so does what you hear.

**News** is why next week isn't this week. About half the weeks are ordinary, and the first two always are.

<!-- fronts:events -->
| The week | Customers | How often | You hear it from | What the room looks like |
| --- | --- | --- | --- | --- |
| An ordinary week | As usual | 50 in 100 | Nobody | The usual faces at the usual hours. |
| No hot water at the Towers | +35% | 5 in 100 | Ruthanne Cobb | A line at the door by nine. |
| A stomach bug | +20% | 5 in 100 | Odette Pell | Sheets. Everybody has sheets. Nobody looks well. |
| The street fair | +18% | 4 in 100 | Teo Marin | Mustard, mostly. |
| The college is back | +25% | 4 in 100 | Priya Nand | Pink shirts, and a young man reading the back of a soap box. |
| Rain all week | +12% | 7 in 100 | The radio | Every dryer going, and the windows steamed white. |
| A heatwave | −16% | 6 in 100 | The radio | The whole block's laundry is hanging out of its windows. Two people in the chairs, for the fan. |
| The street is dug up | −24% | 6 in 100 | Walt Amory | A trench, a plank and one determined woman with a cart. |
| A holiday | −26% | 5 in 100 | Harold Bing | Paper chains, and nobody under them. |
| Payday | +8% | 8 in 100 | The radio | People doing two loads who usually do one. |
<!-- /fronts:events -->

## How a shop fills up

Three things hold it back, in this order, and each one hands over to the next.

1. **Machines.** Nine of the 24 are dead when you buy it. Each one you bring back takes half a minute, has something in it, and takes $250 off what you owe Lorna.
2. **How it's kept.** Lorna alone keeps it so-so. Mopping and clearing the lint make it good, and it slides back within three days. People talk, and about a quarter of the talk catches up each week. It's never a bar on the screen. The floor shines or it doesn't.
3. **Its size.** Once it's good, there are more people than machines on a Sunday, and that's when buying machines 25 to 36 starts to mean something.

This is the owner the design is built for, dropping by on Wednesday, Friday and Sunday, averaged over 150 tries:

<!-- fronts:weeks -->
| Week | How full | Machines that work | Soap ordered for it | Cash written in | Clean money | Lorna's half | Still owed to Lorna |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 1 | 39% | 15 | 0 boxes | $0 | −$30 | $10 | $7,950 |
| 2 | 45% | 18 | 5 boxes | $460 | $320 | $160 | $7,250 |
| 3 | 54% | 20 | 5 boxes | $490 | $480 | $240 | $6,500 |
| 4 | 58% | 22 | 6 boxes | $560 | $600 | $300 | $5,750 |
| 5 | 64% | 23 | 6 boxes | $600 | $730 | $360 | $5,200 |
| 6 | 69% | 24 | 7 boxes | $640 | $820 | $410 | $4,800 |
| 7 | 69% | 24 | 7 boxes | $660 | $830 | $410 | $4,350 |
| 8 | 71% | 24 | 7 boxes | $650 | $860 | $430 | $3,900 |
| 9 | 73% | 24 | 7 boxes | $640 | $880 | $440 | $3,500 |
| 10 | 75% | 24 | 7 boxes | $590 | $890 | $440 | $3,050 |
| 11 | 74% | 24 | 7 boxes | $620 | $880 | $440 | $2,600 |
| 12 | 74% | 24 | 7 boxes | $610 | $890 | $440 | $2,150 |
<!-- /fronts:weeks -->

And this is that owner beside seven others:

<!-- fronts:owners -->
| Who | Real minutes a week | How full by week 12 | Clean money a week, by then | Cash washed a week | Boxes in the back | Letters in 12 weeks | Worst it got in the case file |
| --- | --- | --- | --- | --- | --- | --- | --- |
| You never come | 0 | 47% | $120 | $0 | 0 | None | Nothing |
| Sundays only | 6 | 56% | $530 | $520 | 15 | None | Nothing |
| Three visits a week | 12 | 74% | $880 | $610 | 2 | None | Nothing |
| Every day | 23 | 80% | $930 | $520 | 0 | None | Nothing |
| Three visits, going by Lorna's face | 12 | 73% | $800 | $470 | 0 | 0.9 | 4 points |
| Three visits, only real sales | 12 | 72% | $530 | $0 | 0 | None | Nothing |
| Three visits, only real sales, every upgrade | 12 | 85% | $740 | $0 | 0 | None | Nothing |
| Three visits, all the soap on the truck | 13 | 74% | $1,370 | $1,500 | 87 | 11.0 | 30 points |
<!-- /fronts:owners -->

**What this shows.**

- Never coming pays a little. One visit a week is worth more than half of three. Coming every day takes almost twice the time and pays about 6% more, so nobody should feel they have to.
- An honest owner who buys every upgrade makes about five sixths of what a careful liar makes, with no soap, no letters and nothing in the back room.
- Greed pays best of all. It also fills the back room with soap, brings a letter nearly every week, and holds the case file at the most a front can put there. Whether that scares anyone off is the first thing to ask in a playtest.

**What it leaves out:** the finds, the upgrades, rivals, and anything going wrong in the street with the cash on you. All of it needs a playtest before anyone calls it balanced.

## What your hands do

<!-- fronts:chores -->
| Job | Real time | When | What it does | Who else does it | When you can stop |
| --- | --- | --- | --- | --- | --- |
| Say hello to Lorna | 10 s | Any visit | Her words about last week's page, and any news | Nobody has to | Whenever you like |
| Mop the floor | 25 s | Any visit | The biggest help there is to how the place looks | Lorna, badly. Her knees. | A floor polisher (10 seconds), then an attendant in Update 2 |
| Clear the lint | 15 s | Any visit | Helps how it looks, and the dryers dry | Lorna, on Thursdays | An attendant in Update 2 |
| Fix a machine | 35 s | Any visit | One more machine runs. $250 off what you owe Lorna for each old one. | The repairman, for $80 to $140 | All 24 work. New faults are Lorna's to call in. |
| Empty the coin boxes | 20 s | Once a week | Quarters into the till. Later, how you'd notice somebody skimming. | Lorna, if you don't come | A card reader, or a manager in Update 2 |
| Fold a sheet with somebody | 25 s | Any visit | Calm, and three lines of talk | Nobody. That's the point of it. | Never: it's the reason to come |
| Fill the TAKE ONE table | 15 s | Any visit | The pile in the back gets smaller, and people like you for it | Nobody: it's your soap | You stop buying soap for customers who don't exist |
| Write the week's page | 120 s | Once a week | What to write, and how many boxes to order | The bookkeeper in Update 2. Until then only real sales get written. | You hire a bookkeeper |
<!-- /fronts:chores -->

- **No chore is worth doing twice in a day,** and none is yours forever. Each has a hands-on version, somebody who'll do it instead, and a point where you stop.
- **A broken machine is a small puzzle, never a timer.** It won't drain, it eats quarters, the drum won't turn, the door won't lock, or it leaks. Look, find out which, fix it. Or pay the repairman $80 to $140 and wait.
- **What's inside is the reason to fix the next one.** Twelve finds, and none repeats until they've all turned up: teeth, a harmonica, a letter whose ink ran, somebody's wedding ring. Some have an owner, and giving it back is worth more than keeping it.
- **Folding does nothing for the business.** It calms you down ([M9](../mechanics/09-nerve.md)) and somebody talks to you. It's also the move the investigator's visit ends on, so the scariest scene in the shop uses the coziest thing in it.

## The investigator's visit

Mr. Ledbetter is from the **Office of Small Takings.** He's sixty, unfailingly polite, and he's there to see whether your shop looks like your page. He always brings a load of laundry, because you see more when you're waiting for something.

**You always know he's coming.** The first visit is in your second week. It's routine, it can't hurt you, and it teaches you the way round. After that he looks in about every eight weeks. If a page didn't add up, a letter comes two days later and he comes three days after that. Never twice in two weeks.

**He goes round the same way every time,** and it takes about three real minutes:

<!-- fronts:stops -->
|  | Real time | What he does | What he's reading | What you can do |
| --- | --- | --- | --- | --- |
| 1. In he comes | 20 s | In with a bag of laundry. He asks which machine is good. |  | Point him at one that works. If they all do, say so. |
| 2. The door | 15 s | Reads the card on the door, then his watch. | Hours | Nothing. The card says what it says. |
| 3. The machines | 30 s | Walks the row with his lips moving. He is counting. | Machines | Get ahead of him and finish the one you were fixing. |
| 4. The soap | 25 s | Looks at the shelf, then past you into the back. | Supplies | Fill the TAKE ONE table. Shut the back door before he gets there, or be glad it's empty. |
| 5. The chairs | 20 s | Sits down. Counts who's waiting and the bags on the shelf. | Customers | Sit with him, or fold with somebody else. |
| 6. The page | 15 s | Asks for last week's page, if it's handy. | Books | Hand it over. It's always handy. |
| 7. The sheet | 60 s | His sheet comes out of the dryer. He holds up one end and waits. | Sheet | Take the other end. Three folds, a step closer each time, a question on each. |
| 8. The card | 10 s | Leaves a card on the counter: In order, or Noted. |  | Read it when he's gone. Everybody waits until he's gone. |
<!-- /fronts:stops -->

```
   the alley
  +-----------------------+-----------------+
  |  BACK ROOM            |  OFFICE         |
  |  the pile, the mop    |  the page       |
  +----------------- door +------- door ----+
  |                                         |
  |  dryers   [][][][][][]        4  SOAP   |
  |                                         |
  |  washers  [][][][][][]     +---------+  |
  |  washers  [][][][][][]  3  | COUNTER |  |
  |                            |  Lorna 6|  |
  |  dryers   [][][][][][]     +---------+  |
  |                               the bags  |
  |  7  folding table                       |
  |                                         |
  |  5  o o o o o o  chairs    room for 12  |
  |     o o o o o o            more machines|
  |                                         |
  +--- window ----- 1 DOOR 2 --- TAKE ONE --+
   Laundry corner              12 m by 14 m
```

You can get ahead of him. Finish the machine you were fixing before he counts it. Fill the table before he looks at the soap. Anything illegal in the back room is in plain view from the shelf, so don't keep it there.

**Then the sheet.** His whites come out of the dryer, and he holds up one end and waits. You take the other. With each fold you're a step closer, and he asks one question. He asks about the weakest things on your page, and one of the three goes to Lorna, who tells him the truth.

<!-- fronts:questions -->
| He asks | The truth | It helps when | Or a story | It holds when | What gives it away |
| --- | --- | --- | --- | --- | --- |
| *Do they all run?* | Every one. I fixed most of them. | They all do | They broke this morning. | The old ones are fixed | He blows the dust off an OUT OF ORDER sign. |
| *How often does one of these go round in a day?* | Four times, on a good one. | Last week was busy | They never stop. | People are sitting there | He puts his hand on a drum. It's cold. |
| *You get through a lot of soap.* | We give it away. Take one. | There's soap on the table by the door | We used every box of last week's. | The back room is nearly empty | He looks past you into the back. It goes up to the ceiling. |
| *What do you do with what's left over?* | The church kitchen has it. | The back room is nearly empty | There's never any left over. | The back room is nearly empty | A box slides off the pile behind you, all by itself. |
| *Quiet today. Where does everybody sit?* | Half of it never sits. That's the shelf. | There are bags on the shelf | You just missed them. Sunday you couldn't get a chair. | Last week was busy | The night nurse lowers her magazine. This Sunday? |
| *What brought them all in, last week?* | Something in the news did. | Something did happen last week | The boiler went, at the Towers. | Something did happen last week | I live at the Towers, he says. |
<!-- /fronts:questions -->

Two more, about late nights, wait for Update 2. Each answer is the truth or a story. **The truth never hurts. It helps, or it does nothing.** A story works if the room backs it up, and the room is what you did all week: the pile, the empty chairs, the dust on an old sign. If it doesn't, something in the room gives you away, out loud, and he writes it down very slowly. There are no dice. A player who looked round before answering always knows.

He leaves a card on the counter, *In order* or *Noted*, and everybody waits until he's gone to read it.

**What it does.** What didn't add up isn't in your case file yet when he walks in. It waits for him. He passes it on at its full size, less a fifth for each good answer, plus a fifth for each story the room gives away:

<!-- fronts:visit -->
| You wrote in | Nothing helps | One good answer | Two | Three | One lie the room gives away | Two |
| --- | --- | --- | --- | --- | --- | --- |
| Everything the week could hide | 0 | 0 | 0 | 0 | 0 | 0 |
| 1.5 times what the week could hide | 2.6 | 2.1 | 1.6 | 1.0 | 3.1 | 3.6 |
| 2 times what the week could hide | 5.2 | 4.1 | 3.1 | 2.1 | 6.2 | 7.3 |
| 3 times what the week could hide | 10.4 | 8.3 | 6.2 | 4.1 | 12.4 | 14.5 |
<!-- /fronts:visit -->

Those are points in [the case file](../../Plugins/FeloniousSim/README.md#how-the-case-file-works-in-short). A case opens at 10, police can stop you at 20, and an arrest needs 50. Pages can never add more than 30 between them, so **the front alone can't get you arrested. It decides what you're charged with:** at 30, any arrest brings money laundering with it.

**A story you tell him is one you now own** ([M10](../mechanics/10-lies-are-inventory.md)). He remembers it next time.

**Off duty.** Once he's written *In order* twice and the shop is three quarters full, he turns up on a Saturday. *It's Saturday. I'm nobody on a Saturday. Is that one free?* The best thing that can happen to a laundromat in this town is that the investigator does his laundry there.

**Locked up.** While you're inside, he doesn't write. A visit that was announced and falls due by the day you get home is put off, and a new letter comes once you're home. A visit already under way goes on, so getting booked takes back no answer you gave.

## Why it isn't a second job

Games about running a shop get praised for the first ten hours and called a grind after that. So these are rules, and `Tools/fronts.py --check` holds the ones a script can:

- At most 5% of a week's real time for the owner it's built for.
- Stay away and it slides back to half full and still pays its way. Nobody phones you about it, and no customer ever waits for the player.
- One decision a week that matters.
- Coming every day never pays more than a quarter better than three visits.
- What it pays has a ceiling, so there's nothing to squeeze.
- Every visit has something new in it: a fault, a find, a face or a piece of news.

**Cut on purpose:** a cash register minigame, stocking shelves, a price for every item, satisfaction bars, stars and reviews, and rotas before there's a crew.

## Buying it

Lorna wants $9,000, which is over seven months of the income a new player can explain. So she sells it the way people sell to somebody they like: **$500 down, and then half of what each week leaves after tax, until the rest is paid.** Each dead machine you fix takes $250 off.

With three visits a week she's paid in about 17 weeks, sooner if you put in extra clean money. She won't take cash. *I'd rather it came through the book, hon.*

You can have only one of these on terms. A second one on terms is refused. Buying at the whole price is unchanged.

**When it comes.** In [the long game's playthrough](../balance/long-game.md) a player with $1,200 a month to explain has the $500 after about 46 to 58 real hours, where the economy design hoped for 40 to 55. That also needs the quicker start it plays with: the Plumber's ounce at $120 and a first car at $600. If either of those changes, the down payment needs another look.

You get your first clean pay in the second week, there's a number that goes down every Sunday, and the day it reaches zero, she gives you the keys she's been carrying.

## Upgrades

Each one says what it saves, what it costs besides money and how it fails, by the rule in [M8](../mechanics/08-hours-in-the-day.md). The sign and the shelf don't save time. They bring people in.

<!-- fronts:upgrades -->
| Upgrade | Price | Customers | What it saves | What else it costs | How it fails | Release |
| --- | --- | --- | --- | --- | --- | --- |
| Floor polisher | $250 |  | 15 seconds of every mop | Loud enough that nobody hears the door | The belt snaps mid-floor, and there's a line where it stopped | Stage 3 |
| A new sign | $400 | +8% | Nothing: it brings people in | Light on the street all night, on your door too | A letter goes out. BRIGHT SI E. | Stage 3 |
| Change machine | $700 | +10% | Half the coin run | A box full of cash by the door | Jams on a folded bill, and a small crowd forms | Stage 3 |
| A longer drop-off shelf | $300 | +8% | Nothing: it makes work, and room | Somebody has to fold it, so Lorna's paid for more hours | The wrong bag goes home with the wrong person | Stage 3 |
| Card reader | $600 | +10% | The whole coin run | Every sale on it is counted by somebody else | The line goes down on a Sunday | Update 2 |
<!-- /fronts:upgrades -->

**The card reader is the interesting one.** It brings customers, and every sale on it is counted by somebody else. It's better business and worse cover: the choice between the two games, in one box on the wall.

**Customers replace a lie, and machines make room for a bigger one.** With 24 machines no lie gets a week past $1,032 without a letter, so the sign and the shelf are worth most to an honest owner. New machines raise the ceiling, for a shop that's already popular:

<!-- fronts:size -->
| People who want to come | 15 machines | 24 machines | 30 machines | 36 machines |
| --- | --- | --- | --- | --- |
| 60% of a full week | 55% full, 8% turned away, $380 | 60% full, 0% turned away, $690 | 60% full, 0% turned away, $700 | 60% full, 0% turned away, $700 |
| 75% of a full week | 65% full, 13% turned away, $430 | 74% full, 1% turned away, $1,030 | 75% full, 0% turned away, $1,050 | 75% full, 0% turned away, $1,050 |
| 90% of a full week | 74% full, 18% turned away, $580 | 87% full, 3% turned away, $1,030 | 90% full, 1% turned away, $1,400 | 90% full, 0% turned away, $1,400 |
| 105% of a full week | 81% full, 23% turned away, $700 | 99% full, 5% turned away, $1,030 | 103% full, 2% turned away, $1,470 | 105% full, 0% turned away, $1,740 |
| 120% of a full week | 86% full, 28% turned away, $800 | 110% full, 9% turned away, $1,200 | 116% full, 3% turned away, $1,470 | 118% full, 1% turned away, $1,900 |
<!-- /fronts:size -->

## Update 2: other people run it

- **An attendant** ([the crew](crew.md)) works 8-hour shifts and does the floors. Lorna's own hours are in the $1,000 of weekly costs. Hired hands are extra, and like any crew they only join once you have 100 customers.
- **A rota** is seven days by two shifts on one page. Somebody's sick now and then, and you cover it, close early, or pay double.
- **A bookkeeper** does the page to the line, every week, and knows exactly what it is.
- **Skimming** is found by hand. If you do the coin run yourself one week and there's more in the boxes than usual, now you know.
- **The first bill you didn't expect.** The $1,000 splits into rent, power, water and wages, so a price rise in one of them is news.

### Opening late

[Issue #96](https://github.com/SubparSalad/FeloniousActivity/issues/96) found that opening around the clock was free, so the right answer was always 168 hours. Now it isn't:

1. **In stage 3 the hours are fixed** at 7 to 9, seven days a week. Lorna goes home. There's nothing to exploit.
2. **From Update 2, every hour past those 98 costs an attendant's wage,** $16.20 with the payroll tax. That's `ExtraHourCostUSD` in `DT_FrontRules`, and the money code charges it. The weekly costs in the table cover the usual hours and no more.
3. **A new card on the door counts from next Monday,** so changing it a minute before the books close does nothing.

What a week leaves, with everything hidden that can be. "If free" is what it left before the rule:

<!-- fronts:late -->
| Open until | Hours a week | More customers | Three quarters full, if free | Three quarters full | Full, if free | Full |
| --- | --- | --- | --- | --- | --- | --- |
| 9 p.m. | 98 | 0.0% | $1,032 | $1,032 | $1,032 | $1,032 |
| 10 p.m. | 105 | 1.4% | $1,079 | $999 | $1,156 | $1,077 |
| 11 p.m. | 112 | 2.4% | $1,096 | $938 | $1,280 | $1,121 |
| midnight | 119 | 3.0% | $1,108 | $870 | $1,404 | $1,166 |
| around the clock | 168 | 5.2% | $1,144 | $351 | $1,759 | $966 |
<!-- /fronts:late -->

So staying open until midnight is worth it for a shop that's already full, and only for that one. It gives a full shop a few empty machines again, which is the one thing it's short of. All night never pays: hardly anybody does their laundry at four in the morning, and he'd ask.

## The fronts after it

Seven more are on [the map](../world/README.md#the-fronts) for Update 2. They run on the same rules and the same books, but none of them is a laundromat with a different sign. What makes each one its own is this:

> **Every front has its own soap.** To write in a customer who never came, you have to use up what they would have used, and it leaves something behind that a visitor can see.

| Front | What a "machine" is | Its soap | What a visit is like |
| --- | --- | --- | --- |
| **Nail salon** | A chair | Names. It runs on an appointment book, and every invented customer needs one. | Steady hands: one nail, without touching the skin |
| **Food truck** | A hot plate | Buns. You bought them, nobody ate them, and there are a lot of pigeons behind your truck. | The lunch rush, for ninety seconds, if you feel like it |
| **Car wash** | A bay | Water. The meter has to turn, so the same clean car goes through again and again. | Hosing down, and watching the sky |
| Corner store | A fridge or a shelf | Stock nobody bought, going out of date in the back | Somebody you used to work with wants to put it on the tab |
| Bar | A table | Empties. The bottle bin is counted every Thursday. | Late, loud, and somebody has to be asked to leave |
| Custom garage | A bay | Parts for cars that never came, rusting in the yard | One long job with your hands |
| Used car lot | A parking space | Papers. The same hatchback has been sold four times. | One big sale a day, and somebody reports the biggest |

And the visit works the same way at each of them: the investigator always buys something, and stays exactly as long as it lasts. He gets his nails done (*Clear. Just clear.*). He eats a hot dog, slowly. His car goes through twice.

### Nail salon: everybody talks

The empty shop on Calder Street. The best place in town to hide money, because nearly half of what it takes is tips nobody writes down, and the worst place to keep a secret, because four people are holding hands and talking all day.

- **The page is a book of names.** You turn a wheel to pick them. Mr. Ledbetter reads them back to you. *Mrs. Sunday. Again?*
- **News comes from here first:** who's behind on rent, who's hiring, who has a new boyfriend with a badge.
- **You rent one chair first** and buy the shop later, so it can be a small step.
- **What goes wrong:** the best nail artist in town gets a better offer, and her customers go with her.

### Food truck: the front that moves

The cheapest one, and nearly honest: people can count buns. What it's good for is standing somewhere.

- **Where you park decides the week.** Office doors, the docks, outside the bar at midnight. Each block has its own hungry hours.
- **It sees things.** A truck on a corner is the most ordinary thing in the world, and you're in it. What it notices goes to [the grapevine](../mechanics/03-the-grapevine.md) and the crew.
- **What goes wrong:** a parking ticket, an empty propane tank, and another truck in your spot, whose owner has been there for twenty years.

### Car wash: money that needs the sun

Quarry Road. Big takings, big bills, and a line of witnesses sitting in their cars with nothing to look at but you.

- **The weather writes your page.** Four dry days and there's a line round the corner. A week of rain and there's nobody, and no page in the world says otherwise.
- **To hide money you run the wash with nothing in it.** Your own car is the cleanest in the county.
- **It has a past.** Three fake twenties in the demo came out of a car wash. Somebody there was using it before you.
- **What goes wrong:** it takes your car, and it doesn't give it back.

First guesses, run through the real money code at each front's usual size. Nobody has played them:

<!-- fronts:plans -->
| Front | Sells in a full week | Price | Pays its way at | Hides at most, a week | Kept of $100 washed | Clean money, a full week | Weeks to earn its price |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Laundromat | $3,300 | $9,000 | 40% full | $860 | $52 | $1,030 | 9 |
| Food truck | $2,000 | $4,000 | 55% full | $180 | $48 | $430 | 9 |
| Nail salon | $3,000 | $7,500 | 63% full | $930 | $63 | $700 | 11 |
| Corner store | $8,000 | $14,000 | 68% full | $1,040 | $24 | $630 | 22 |
| Custom garage | $8,000 | $18,000 | 69% full | $1,850 | $45 | $1,120 | 16 |
| Car wash | $17,000 | $40,000 | 80% full | $2,830 | $59 | $2,060 | 19 |
| Bar | $20,000 | $35,000 | 83% full | $4,000 | $54 | $1,680 | 21 |
| Used car lot | $30,000 | $45,000 | 58% full | $1,430 | $14 | $1,750 | 26 |
<!-- /fronts:plans -->

*Pays its way at* is how full it has to be before an honest week makes money. *Kept of $100 washed* is after its soap and tax. No front is as good as another at everything, and the script checks that.

## With friends

- **The shop belongs to the crew,** like [turf](rivals.md#with-friends) does. **One name is on the license,** and that's who Mr. Ledbetter talks to and whose case file it lands in.
- **Anybody can drop by.** A floor that's been mopped can't get cleaner, so four players don't make four times as much. They each just have to come less.
- **The visit is a two-person scene.** While one of you is folding, a friend can go ahead of him and fix the machine he hasn't counted yet, fill the table, or sit in a chair and look like a customer.
- **Anybody can turn the dial on Sunday,** and everybody sees the number before the book closes.

## What the code needs

The money model does the books, the tax and what's believable. The front model, in plain C++, does the rest: customers by the hour, machines and faults, how the place is kept, what people say, the soap, the news and the visits. It steps once per in-game hour, on the server only, and hands the week's sales to the money model. Both are built. The room, the page and the visit still need their Unreal side.

- **It saves** the talk, the state of each machine, the finds already seen, the pile, the order, what's owed to Lorna, and what's waiting for the visit. So reloading never takes back a letter.
- **Two rows of dice, as an assumption.** The world's row (news, new faults, customers, questions) moves on once an hour and by nothing else. Yours covers what was broken when you bought and what turns up when you clean or fix. The order you do your own chores in can still change what they turn up.
- **Clients see** the room, the page and the card. The line stays on the server until Bookkeeping 4. On Sunday evening it leaves room for whoever is still to come before closing, and a page that fits when you write it never brings a letter.
- **New shared events:** `Front.Customer.Left`, `Front.Machine.Broke`, `Front.Machine.Fixed`, `Front.Soap.Came`, `Front.Find.Returned`, `Front.Page.Closed`, `Front.Seller.PaidOff`, `Front.Letter.Sent`, `Front.Visit.Started`, `Front.Visit.Answered`, and the two the skills were waiting for, `Front.Week.Clean` and `Front.Audit.Passed`. `Front.Visit.PutOff` comes when you're locked up on the day he was due: he writes again once you're home.
- **Left for later:** Mr. Ledbetter doing his own washing on a Saturday, the one thing Lorna asks you, and the lines each regular has already told you.
- `DT_CaughtCarryover` keeps 75% of fronts after prison, and no code reads it before Update 3.

**Changes the money model needed.** The first five are made. The last two aren't yet, because they change the money rules for everybody and not only for fronts:

| # | Before | Now, or proposed |
| --- | --- | --- |
| 1 | You buy a front outright | Done, beside it: a down payment, then a share of each week to the seller. Her share never counts as the player's income, or it would help explain more street cash. |
| 2 | Every machine you own counts | Done: only the ones that work, averaged over the week |
| 3 | Longer hours cost an attendant's wage for each hour past the usual ones, from next Monday (#96) | Done |
| 4 | What doesn't add up reaches the police when the books close | Done: it waits for the visit, and goes on at the size the visit leaves |
| 5 | Trade nobody counts is one number for every laundromat | Done: each front keeps its own, so an upgrade can change it |
| 6 | The Cover meter looks back 30 days, so it holds five Sundays of pay on some days and four on others (#96) | Proposed: 28 days, always four weeks of pay |
| 7 | The bank's report on a day over $10,000 goes out at once, and more cash the same day adds nothing to it (#96) | Proposed: it goes out when the day ends, with the whole day's total |

**And three numbers in other tables that don't fit yet:**

- **A new machine costs $1,500** and takes 20 to 25 weeks to earn it. $750 would make it a real choice.
- **A second front costs $15,000** whatever it is, in `DT_Unlocks`. It should cost what its own row says.
- **Passing a visit counts as practice from Update 2** in `DT_SkillXp`. The visits start in stage 3.

## The smallest version

One feature at a time, each with a test. The rules under all six are written, so what's left is the room, the screens and the words, and the sizes below should come down a little. Sizes are guesses in build weeks for one person, on top of the week [the town design](../world/README.md#every-item) gives the room itself.

| # | Build | Done when | Weeks |
| --- | --- | --- | --- |
| 1 | Customers by the hour, machines that work or don't, and the week's sales going into the books that exist | A 100-day test runs in under a second. In play, you can tell a Sunday from a Tuesday by looking. | 0.5 |
| 2 | Lorna behind the counter, the mop, and one repair (the drain) with its finds | A player who didn't have to fixes a second machine to see what's in it | 0.5 |
| 3 | The Sunday page, the cash, the order, the boxes and the pile, and Lorna's Monday words | Going only by Lorna, a player finds the line within a month, and can say why the week that went wrong did | 0.75 |
| 4 | The letter, and the visit as text: his three questions on the phone screen | A player whose page didn't add up says "I wrote too much", not "it caught me" | 0.25 |
| 5 | The visit as a scene: his way round, and the sheet | Somebody wants to tell a friend about it | 1 |
| 6 | The regulars and their folds, the TAKE ONE table, the other four faults, lint, upgrades | A player goes in on a day they had no reason to | 1 |

**The first four are the smallest version: 2 weeks.** With the scene it's 3, and with everything on this page for stage 3 it's 4. If stage 3 runs late, stop after the fourth. The visit works as text, and the shop still has somebody in it.

The table holds a first set of lines, one fold for each regular. Everything in the last row needs about four each, which is an evening of writing and not a build week.

**Stage 3 doesn't have these weeks spare.** The town design already suggests moving demo version 5 to stage 4, which frees eight. That decision can wait until the fun check.

## Data tables

All in [`Data/Fronts/`](../../Data/Fronts/README.md), where every column is explained.

| Table | What it holds |
| --- | --- |
| `DT_FrontRules` | How one kind of front runs: visits, talk, care, faults, soap, and the seller's terms |
| `DT_FrontHours` | Customers by hour and day |
| `DT_FrontChores`, `DT_FrontFaults`, `DT_FrontFinds` | What your hands do, what breaks, and what's inside |
| `DT_FrontRegulars`, `DT_FrontWeeks` | Who comes when, and what each week brings |
| `DT_FrontLines` | What Lorna, the letters and Mr. Ledbetter say |
| `DT_FrontVisitRules`, `DT_FrontVisit`, `DT_FrontQuestions` | When he comes, his way round, and what he asks |
| `DT_FrontUpgrades` | What you can buy for it |
| `DT_FrontPlans` | The later fronts, in the money table's own columns, until Update 2 moves them there |

`python3 Tools/check-data.py` checks the columns, the links and the rules a table can show: a full week adds up to a full week, every bit of news comes from somebody who's really in that day, the visit's order has no gaps, and only the player ever lies. `python3 Tools/fronts.py --check` plays the twelve weeks and fails if a rule on this page stops holding.

## Content rules

- **The front is a game system, never a how-to.** Four things to count, one dial, and soap. It names no real office, form or method, and what the visit looks at stops at what anybody could count from a chair.
- **Rule 5.** Every regular is an adult, and the check refuses one under 21. The college brings students back, not children.
- **Rule 6.** Bright Side Laundry, the Office of Small Takings and everybody in here are invented. A web search on 22 December 2026 found no office or laundromat by those exact names.
- **Rule 10.** Mr. Ledbetter counts chairs. The page doesn't describe how a real audit works.

## Decisions for the director

Each has a recommendation, and the tables already follow it.

| # | Decision | Recommendation |
| --- | --- | --- |
| N1 | Lorna sells on terms: $500 down, then half of each week? | Yes. $9,000 up front is seven months of a new player's clean money. |
| N2 | Soap as real boxes that pile up? | Yes. It's the lie made visible, and the best idea on this page. |
| N3 | No line on the page until Bookkeeping 4, only Lorna's face? | Yes |
| N4 | Does Lorna ever find out? | One scene, late in stage 3. She asks once, and you decide. |
| N5 | The visit as text first, and a scene only if there's time? | Yes |
| N7 | New machines at $750 instead of $1,500? | Yes, once the money across the whole game has been checked with it |
| N8 | Does an old page still count after an arrest? | Yes. What he writes on the day of his visit is new evidence, and the owner can answer it. Dropping what waits at a sentence would make the week before court free. |

## Where the numbers come from

- **The money code.** Every dollar on this page went through the game's own laundering model by way of `Tools/fronts.cpp`. Sales, supplies, uncounted trade and fixed costs are `DT_FrontTypes` as they stand.
- **Real laundromats,** for the shape of a week. A trade magazine's April 2026 reader poll has a top loader at $3.00 and 3.8 to 5.1 loads a machine a day ([American Coin-Op](https://americancoinop.com/node/132609)). An economics podcast's owners clear lint daily and collect coins once or twice a week, and say people come at the same day and time, and many stay to talk ([Freakonomics](https://freakonomics.com/podcast/laundromats/)). That's the regulars. Sunday as the busiest day and $10 to $15 a visit come from a weaker source ([Dojo Business](https://dojobusiness.com/blogs/news/laundromat-daily-customers)).
- **Other games.** In Schedule I a laundromat costs $4,000 and washes $2,000 a day from a desk in the back room ([PC Gamer](https://www.pcgamer.com/games/sim/schedule-1-money-laundering)). Ours should be a place and not a box. Supermarket Simulator's reviews turn from praise to "too grindy" after about 5 to 10 hours ([Vaporlens](https://vaporlens.app/app/2670630/supermarket_simulator.md)), which is where the 5% comes from.
- **The rest is tuned by simulation:** how fast people talk, what a mop is worth, how often things break. They're starting points for a playtest.
