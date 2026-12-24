# Rivals and territory

Who else sells in Corvale, how you compete with them for customers and blocks, what a fight looks like in a game about evidence, and how all of it works with friends. Numbers like #203 are idea numbers in the [design doc](https://claude.ai/artifact/Ptj1GLUosdvbepAJHhhn6y); O numbers are decisions in the economy design.

**Status: the first crew's rules are built and switched off until stage 3.** That is the three stage 3 rows of [the build order](#build-order), as tested C++ with nothing on screen yet ([how it works, in short](../../Plugins/FeloniousSim/README.md#how-the-first-rival-crew-works-in-short)). Everything from Update 1 on is design. Stages 1 and 2 use none of it, and the demo only teases it, with the index card in [the demo script](../story/demo-script.md#rival_note): *THIS BUILDING IS SPOKEN FOR.* The first rival arrives in stage 3, and every part below names its release. The numbers live in the tables in [`Data/Rivals/`](../../Data/Rivals/README.md), and `Tools/turf.py` plays twelve weeks beside each crew to check them.

## The short version

- **Be second.** Police work the loudest case first. A noisy rival next door is a shield, and every way of getting rid of them makes you the loudest. That one rule turns "beat the rival" into a real question.
- **Fights happen to your business, not to a health bar.** Rivals spread stories, court your regulars, undercut you, file complaints, tip off the police and rob stashes. The ugly ones leave evidence against whoever did them.
- **Each crew is a different kind of problem.** A quiet one, a loud one, a supplier, a homeowners' committee and an old club that only collects. What works against one is wrong for the next.
- **Turf is customers, not a flag.** Your turf is your share of a block's sales over the last 14 days. Nothing gets captured, and a block you stop working fades by itself.
- **Trouble climbs one step at a time.** A notice, a warning, terms, a squeeze, a robbery. No step is ever skipped, every move has a sign the day before, and there is always a peaceful answer.
- **No gunfights before the Later list,** and then only in high-risk districts, off screen by default. Shooting is always the worst choice on the table.

## What arrives when

| Release | What the player gets | What stays out |
| --- | --- | --- |
| Stage 2 | Nothing. The case file it builds is what rivals plug into later. | |
| **Stage 3** | The Pressers sell in the same neighborhood as you. Customers choose between you by trust, price and reliability. Notices and warnings, three small moves (a rumor, a courted regular, a word with the landlord) and one deal, *Keep to your side*. Each block's page in the notebook says in words how you stand there. Three of the eight blocks aren't walkable until stage 4, so there you hear about it by phone. | Money demands, robberies, price wars, tips |
| Stage 4 | A content toggle for robbery and violence (#226), ready before Update 1 needs it. | |
| **Update 1** | The port town with the Twofers and Slip Nine. Terms, the squeeze and stash robberies (#178). Price wars (#124), anonymous tips in both directions (#161), police raids on rivals and the droughts they cause (#25), wholesale deals. | Posted crew, upkeep |
| **Update 2** | The suburb with the Carpool. Your own crew holds corners, blocks cost upkeep, rivals hire your people away and break front windows (#154). The city map shades each block by who leads it (#211). | |
| **Update 3** | Rivals in court and in prison: a boss who goes down leaves splinter crews behind (#125), an arrested rival can talk, and so can you. | |
| **Update 4** | Community servers: player crews use the same shares and rules as the rivals, turf fades on real days, and downtown's Bellwether Club taxes everyone. | |
| Update 5 | Player cops work rivals' cases as well as players'. | |
| Later | Holding a block and collecting street tax, the war step (#97, #115), buying a rival out, joining the Bellwether Club, suppliers who split (#140), faction depth (#151). | |

## Who they are

| Crew | Boss | Where | What kind of problem | Release |
| --- | --- | --- | --- | --- |
| **The Pressers** | Billie Marsh, 30 | Marsh & Daughter Dry Cleaning, Calder | **Quiet.** Fair weight, clean jackets, never late. They fight with manners and a word to your landlord. | Stage 3 |
| **The Twofers** | Dez Halloran, 27 | The Second Sardine, a bar in Ropewalk | **Loud.** Two for one, every night. Cheap, unreliable, almost six times as noisy as the Pressers, and quick to rob. | Update 1 |
| **Slip Nine** | Mags Dunne, 52 | The customs shed on the Ropewalk docks | **Supply.** A supplier first and a rival second. They set the wholesale price, let the Twofers sell cheap, and close the tap on whoever crosses them. | Update 1 |
| **The Carpool** | Gretchen Vail, 45 | The Pellmoor Residents' Association | **Civic.** Suburban sellers who never raise a hand. They file complaints until an inspector comes (#247). | Update 2 |
| **A splinter crew** | Whoever is loudest this week | What a fallen boss left behind | **Desperate.** Broke, bold and careless. Two of them share the old crew's blocks and rarely last long (#125). | Update 3 |
| **The Bellwether Club** | Fred Askew, 71 | The Bellwether Social Club, downtown | **Tax.** They haven't sold a thing in twenty years. Everybody who does pays them. | Update 4 |

**The first one is already in the story.** The demo's index card is neat block capitals, tells you to *finish your little semester*, and makes Plumber go quiet, because he knows who has neat handwriting. That's Billie Marsh, a former student of Plumber's who runs her mother's dry cleaning shop and writes a threat the way she writes a ticket. Who she is, why she does it and how it goes is in [the rival crews' story](../story/rival-story.md), with a face and a voice for each of the other bosses.

**Each crew keeps real books.** A crew has cash, a margin, fixed costs and people. A move costs money, so a broke crew can't make one, and a crew that stays broke for two weeks folds. The economy design asks for this (NPC gangs run real books), and it means you can beat a rival by outlasting them.

## How customers choose

Every in-game day about 6 in 100 customers on a block shop around. The rest text whoever they texted last week. Those who look pick by three things:

1. **Who they know.** You start with the regulars you bring along, and it takes about four weeks of selling before a whole neighborhood has heard of you.
2. **Price,** squared. Selling 25% under the usual price makes you about 1.8 times as likely to be picked.
3. **Reliability,** squared. Late, light or out of stock costs you more than a dollar on the price ever will.

So the way to take customers from the Twofers (60% reliable) is to turn up. The way to take them from the Pressers (90%) is much slower. Named regulars like Kai use the trust they already have ([M7](../mechanics/07-regulars-keep-a-diary.md)) in place of the dice: a rival can court them, and a regular who trusts you over 70 shows you the text instead of answering it.

## Turf

### How it's counted

> **Your turf on a block** = your share of its sales over the last 14 in-game days, plus up to a fifth more for people you've posted there, plus up to a tenth more for respect.

If a block's shares pass 100% together, everyone's is scaled down to fit. Posted people count from Update 2, and the crew design decides how much each one is worth: a street seller 1, a lookout half. Two points on a block give the whole bonus. A block is one of the 24 on [the town map](../world/README.md), such as `Calder_Market`.

| Your share | The notebook says | What it gives you | What it costs | Release |
| --- | --- | --- | --- | --- |
| 0% | Nobody here | | | Stage 3 |
| 5% | A name people know | One in twenty new customers comes to you first | A tenth of the block's patrol attention | Stage 3 |
| 20% | Working the block | One in five | A quarter of it. This is also where the crew here starts counting. | Stage 3 |
| 35% | The one to call | Two in five, and a two-minute warning when a patrol turns in | Almost half, and weekly upkeep. Needs someone posted. | Update 2 |
| 50% | Your block | Three in five, four minutes' warning, and street tax from other sellers | Most of it. Everything that happens there is yours. | Later |

### How it's gained, held and lost

- **Gained** by selling. Nobody hands over a block and there's no button to take one.
- **Held** by coming back. The window is 14 days, so a block you skip for seven loses half your share and one you skip for fourteen loses all of it. On community servers those are real days, as in the economy design. In solo and co-op they're in-game days, because nobody should lose a neighborhood by going on holiday (T6).
- **Lost** to a rival's better price, a rumor, a raid that empties your shelves, or simply more blocks than you can visit.
- **Upkeep outgrows it.** From Update 2 each block you lead costs money, and the cost grows faster than the count: $100 a week for one, $417 for three, $810 for five and $1,995 for ten, on top of wages. That's the economy design's power of 1.3. Some small blocks cost more to lead than they bring in, so taking everything is never the plan. On a server the first block costs $300, and it's why the biggest crew there can still be beaten.
- **Block heat is shared** (O28, #122). Every seller's noise lands on the same number, from 0 to 100, and it uses the same thresholds as your own heat levels. The Twofers' home block runs more than five times hotter than the Pressers'. Selling there means selling in their weather.

## Be second

The police department has one detective in solo and co-op. Each morning the detective reviews the strongest open case: that one gets its tips confirmed, its warrants requested and a car outside. Every other case still collects evidence, but its tips and statements stay at 60% until someone has time for them, the `UnconfirmedShare` in `DT_CaseRules`.

Rivals have cases too. The Twofers sell loudly, so theirs is usually the strongest, and it stands between you and the detective for as long as you're clearly quieter than they are. This is how often a player who says no to everything gets raided in twelve weeks:

<!-- turf:loud -->
| How loud you are | Beside the Pressers (0.4) | Beside the Twofers (2.3) | Beside the Carpool (0.3) | Beside the Twofers, with a detective for each case |
| --- | --- | --- | --- | --- |
| Ordinary (0.8) | 0.0 | 0.0 | 0.0 | 0.0 |
| Sloppy (1.2) | 0.1 | 0.0 | 0.1 | 0.2 |
| Careless (1.6) | 1.1 | 0.0 | 0.8 | 1.5 |
| Reckless (2) | 2.7 | 1.0 | 2.0 | 3.0 |
<!-- /turf:loud -->

An ordinary player is fine anywhere. A careless one is raided about once beside a quiet crew and hardly ever beside the Twofers. Get close to the Twofers' own noise and the cover is gone, because now you're first.

This gives the player real decisions with no obvious answer:

- **Tip the police about the Twofers** and you take their customers and lose your cover when they fall.
- **Warn them about the car outside** and you keep the cover, and they owe you.
- **Beside a quiet crew there is no cover,** so you have to be quieter than people who are very good at it.

The player learns this from people and never from a rules screen. Plumber can say it: *"the trick isn't being good. it's being second."* Community servers have several detectives, so the rule is off there (T2).

## How trouble climbs

A crew keeps two numbers about you, as in the economy design. **Grudge** grows by how far your share is above what they put up with, and fades on its own. **Respect** grows when you keep your word and stand your ground. A crew can respect you and hate you at once.

| Step | What you see | What you can do | Release |
| --- | --- | --- | --- |
| **They know your name** | A new face at the bus stop, twice. Maybe a buyer who asks too much: the Rival Scout of [M5](../mechanics/05-who-sent-you.md). | Nothing needed | Stage 3 |
| **A notice** | A card, a text, or a very polite stranger. It says whose block this is. | Slow down, keep going, or ask who wrote it | Stage 3 |
| **A warning** | The second message knows something: a regular's name, or when you go to bed | Ask for a sit-down, keep to your side, or carry on. Small moves start. | Stage 3 |
| **Terms** | A number, a day of the week and a place to bring it | Pay, bargain, offer something else, or say no | Update 1 |
| **The squeeze** | The messages stop. Then things start going wrong. | Settle late, squeeze back, or outlast them | Update 1 |
| **A robbery** | The day before: a car that sits, a wrong number, a dog that won't stop | Move the stash, be home, post a lookout, or pay | Update 1, medium and high-risk districts |
| **A war** | Shutters down at noon | Truce, or lose the block with everyone else on it | Later, high-risk districts only |

**The best line in the demo pays off here.** Plumber's advice about the index card is *"worry when they stop writing."* The cards come with the notice, the warning and the terms. At the squeeze they stop.

Rules that keep it fair, the first three checked on every push:

- **No step is skipped,** each needs days on the one before, and the notice costs you nothing.
- **Every move has a sign the day before.** No sign, no move.
- **At most one hostile move a week** from a crew, one more with three or four players. A move that was due when you closed the game waits ten minutes after you load, once.
- **Nothing happens while you're away.** Solo and co-op stop when nobody plays.
- **They get used to you.** What a crew puts up with rises by two points a week once they've noticed you, so a standoff ends if both sides let it.
- **Not every crew goes all the way.** The Pressers and the Carpool stop at the squeeze, always. Learning who means it is part of learning the town.

## The moves

| Move | What it does | What it leaves behind | What stops it | Release |
| --- | --- | --- | --- | --- |
| Spread a story | You look 10% less reliable for ten days | Nothing, unless it's traced | Fair weight. A regular with a kitchen scale kills it. | Stage 3 |
| Court a regular | Up to 3% of the block, or one named regular | Nothing | Trust over 70 | Stage 3 |
| A word with the landlord | The inspection from demo version 2, with its two days' notice | A witness statement, only if there's something to see | A boring apartment | Stage 3 |
| A price war | Their price drops 25% for two weeks | Block heat | Hold your price and wait, or match it and bleed together | Update 1 |
| Call it in | An anonymous tip about you | A tip, at 60% until confirmed | A quiet week and nothing to confirm | Update 1 |
| Close the tap | Your wholesale costs 30% more, or stops, for two weeks | Nothing | A second supplier, or your own grow | Update 1 |
| Rob a stash | About a third of what isn't hidden | A witness statement against whoever did it | A lock, a lookout, somebody home, two hiding places | Update 1 |
| File a complaint | One more reason for an inspector to come | A neighbor's tip | Turn up to the meeting. Neighbors who like you take their names off. | Update 2 |
| Hire someone away | An offer to one of your people at half as much again | Nothing | Pay on time. Loyalty decides, by the crew design. | Update 2 |
| Break a window | A front closes for three days | A witness statement against them | A camera, a dog, a friendly neighbor (#154) | Update 2 |
| Collect street tax | A cut of every seller's week | A line in somebody's notebook | Pay it, bargain it down with respect, or cost more than you bring in | Update 4 |
| Shots fired | Demand drops 30% for everyone on the block | The strongest street evidence there is, against whoever fired | A truce, before | Later |

You can use most of these yourself, at the same prices and with the same evidence. Three are worth a closer look:

**A robbery is a scene at your door.** You get the sign the day before. If you're home that night, you hear them at the lock and have the same thirty seconds as at a police knock. You can hide what's out, talk through the chain, or hand something over and hope it's enough. You can also call the police, and the phone says what a friend would: *Think about what they'll see.* If you're out, you come back to an open door. Either way they take about a third of what isn't hidden and never find a proper stash. There's no fighting in it: nerve and preparation decide how it goes.

**An anonymous tip is the cheapest move and the worst one to be caught at.** It costs nothing and works both ways. One time in seven it's traced, and then every crew's respect for you collapses and some of your regulars stop texting for a month. Beside the Twofers it pays a quiet player best of all, with more police attention as the price. For a careless one it's the worst idea there is: it leads to raids on them, and the case it closes was the one in front of yours.

**A price war has no winner.** In the runs below it costs you a sixth to a fifth of what you'd have kept, and the crew's cash hardly moves, because arguing with you was already costing them. It's a way to pay for hurting somebody. The 25% comes from a real gang's books (see the end).

## Deals

A deal is a text or a sit-down with a clear offer. The game never enforces one. It just makes sure everyone hears when somebody breaks it.

Signing puts aside whatever move they had planned. Keep the deal for its whole term and that move is forgotten. Break it and the move is on again: at the hour it was planned for, or at once if that hour has gone by, and they won't sign anything new until it has landed. So a deal can't be signed and torn up just to dodge tomorrow's move.

| Deal | What it is | The catch | Release |
| --- | --- | --- | --- |
| **Keep to your side** | There's a line. They leave your regulars alone, and you stay on your side of it | You can't grow past 30% of the neighborhood without breaking it | Stage 3 |
| **Pay the tax** | 10 to 25% of what you sell on their blocks, by crew, same day every week | Respect bargains it down, to nothing at 80. Each envelope is a meeting someone can photograph. | Update 1 |
| **A truce** | Everything stops for two weeks | $500, and both sides use the time | Update 1 |
| **Supply them** | You grow it, they sell it. Pounds, not bags. | If they fall, you're the name they give | Update 1 |
| **Buy from them** | Stock without growing it | Their quality and their price | Update 1 |
| **Tip them off** | You saw the car outside their shop, twice | A favor, not a contract | Update 1 |
| **Buy them out** | $25,000 and they stop | Their people may not agree | Later |
| **Work for them** | Your block, their name | Their case becomes your case | Later |

*Supply them* is how the Supplier rung of [the ladder](progression.md) can start: the rival who wanted you gone becomes your best customer.

## Rivals and the police

- **Every crew has a case file** in the same system as yours. Their sales feed it by how loud they are, and at probable cause they get raided.
- **A raid on a rival changes your week.** They lose about 60% of their cash and 40% of their share. Prices rise 20% for two weeks (#25), half their loose customers come your way, and you may have just become first.
- **They go quiet too.** A crew that hears police are close sells less and makes less noise, by its `Caution`. The Pressers nearly vanish. The Twofers hardly change a thing, which is why they get raided.
- **They can name you.** An arrested rival who has dealt with you may trade your name (`TalkRisk`, from 10% for the Bellwether Club to 70% for a splinter crew). It arrives as an informant's statement and discovery calls them CI-1. Sometimes it's wrong (#244).
- **Being seen counts.** While a crew has an open case, a sit-down or an envelope can be photographed. The danger is meeting people the police are already watching.
- **You can talk too** (Update 3). Naming a rival after an arrest helps your sentence, and they read it in discovery the way you would. Keeping quiet is worth 25 respect with everyone.
- **Arresting a boss makes things worse first** (#125). From Update 3 the fallen crew's blocks split between two splinter crews with no money and no manners. The research behind this is at the end.

Four new kinds of evidence come with this: a rival's tip, a rival's statement, being seen with a crew, and a tax ledger. They wait in `DT_RivalEvidence` with the same columns as `DT_CaseEvidence`. Each moves there when the case file's code learns it.

## Twelve weeks beside each crew

`python3 Tools/turf.py` plays 120 runs of twelve in-game weeks for each crew and each way of answering it, on the blocks of [the town map](../world/README.md). The player is the ladder's delivery dealer, arriving with about a fifth of a neighborhood's customers. The money is what that neighborhood adds: people spend $8,074 a week around Calder, $4,753 in Ropewalk and $2,588 in Pellmoor. Each cell shows what you keep and where your case peaks; 20 is reasonable suspicion and 50 is probable cause.

<!-- turf:ordinary -->
| Your answer | The Pressers, Stage3 | The Pressers, Update1 | The Twofers, Update1 | The Carpool, Update2 |
| --- | --- | --- | --- | --- |
| Stay small | $2,829 / 7 | $2,829 / 7 | $2,554 / 9 | $551 / 7 |
| Keep your side | $7,772 / 18 | $7,772 / 18 | $5,341 / 15 | $2,028 / 15 |
| Pay the tax |  | $10,424 / 28 | $6,159 / 27 | $2,882 / 28 |
| Say no | $11,587 / 28 | $11,930 / 35 | $7,502 / 19 | $3,576 / 32 |
| Price war |  | $9,583 / 34 | $6,308 / 20 | $2,912 / 32 |
| Call it in |  | $11,075 / 33 | $8,610 / 35 | $3,347 / 30 |
<!-- /turf:ordinary -->

**What this shows.** No answer is best at both money and police risk, beside any crew. *Keep your side* always stays under suspicion and pays more than twice what staying small does, so peace is a real choice and not a consolation. Saying no pays best beside the quiet crews and puts the police on you. Beside the Twofers, saying no pays well *and* stays just under suspicion, though they rob you in most runs.

The same weeks for a careless player, twice as loud, with how often they're raided:

<!-- turf:careless -->
| Your answer | The Pressers, Update1 | The Twofers, Update1 | The Carpool, Update2 |
| --- | --- | --- | --- |
| Stay small | $2,829 / 0.0 | $2,554 / 0.0 | $551 / 0.0 |
| Keep your side | $7,772 / 0.0 | $5,341 / 0.0 | $2,028 / 0.0 |
| Pay the tax | $2,435 / 1.1 | $1,831 / 0.7 | -$1,434 / 0.9 |
| Say no | $3,413 / 1.1 | $7,454 / 0.0 | -$110 / 0.8 |
| Price war | $503 / 1.2 | $5,941 / 0.1 | -$1,755 / 1.0 |
| Call it in | $4,539 / 0.9 | $680 / 1.4 | $813 / 0.6 |
<!-- /turf:careless -->

For that player the right answer flips. Beside the Pressers or the Carpool, keep to your side. Beside the Twofers, say no and leave them standing.

**How solid this is.** *Keep to your side* works at every setting tried. The cover beside the Twofers needs a margin, because the detective turns to whoever is ahead: with the Twofers only a little louder than you, small changes swing it either way. So they're set clearly louder. `python3 Tools/turf.py --shake` moves their numbers up and down one at a time, and the careless player who leaves them alone is raided at most 0.6 times in twelve weeks, against 1.1 beside the Pressers. What a tip is worth swings much more, because it depends on whether it ends in a raid. Treat that number as open until a playtest.

When each step lands for a player who says no:

<!-- turf:steps -->
| Crew | A notice | A warning | Terms | The squeeze | A robbery | First move |
| --- | --- | --- | --- | --- | --- | --- |
| The Pressers, Stage3 | day 14 | day 20 |  |  |  | day 27 |
| The Pressers, Update1 | day 14 | day 20 | day 27 | day 34 |  | day 27 |
| The Twofers, Update1 | day 12 | day 18 | day 25 | day 32 | day 42 | day 20 |
| The Carpool, Update2 | day 13 | day 19 | day 26 | day 33 |  | day 22 |
<!-- /turf:steps -->

At the default 48-minute day a week is about 5.6 hours of play, so the first notice comes about 11 hours into a neighborhood, the first move after 16 to 22, and a robbery after about 34. If a playtest finds that slow, `GrudgePerPointPerDay` is the number to raise.

**The built rules agree.** The tests play the same twelve weeks beside the Pressers with the real model: staying small keeps $2,816, keeping to your side $7,810 and saying no $12,410. The steps land about a week later there, with the notice on day 21, the warning on day 27 and the first move on day 32, because your share is counted over a 14-day window that starts out empty. Go by those days for stage 3.

**What the simulation leaves out:** named regulars, posted crew, respect's bonus to turf, poaching, broken windows, supply squeezes, street tax and shootings. Its police are a simple stand-in for the real case file, good for comparing answers and not for exact strengths. All of it needs a playtest before anyone calls it balanced.

## With friends

- **Turf and standing belong to the crew,** which is the host's run. There's one share, one grudge and one respect for all of you.
- **Evidence is personal.** Whoever was seen at the sit-down is in the photo. A friend with a clean record is the right person to send.
- **Small things need one of you.** Anyone online can answer a card, walk away from a stranger or talk through the chain.
- **Big things need two.** Deals, price wars, tips and robberies wait for a second player to agree when two or more are online, so nobody starts a war while a friend is trimming.
- **Rivals notice there are more of you.** One extra hostile move a week at three or four players. You also cover more blocks, and tip each other off.
- **Splitting up is the co-op game.** Somebody has to be home, and somebody has to be on the block.
- **On community servers** (Update 4) player crews sit in the same share table as the rivals, under the same rules. Truces, turf splits and supply deals between players are written in game and never enforced, and breaking one is broadcast. Rivals fill the blocks nobody plays on, and their moves never land on someone who's offline. Offline turf fades by the real-day clock and nothing else.

## What the code needs

Everything here is a plain C++ model with no Unreal in it, like the plant and the case file, so it can play 100 days in a test. For stage 3 that's `RivalModel`, which holds the shares, the crew's books, grudge, respect and the current step, and `RivalStreet`, which joins it to the regulars, the sales and the landlord. It plays one crew. The points about crews' cases, posted people and crew offers come with their releases.

- **It steps once per in-game hour for sales and once a day for decisions** (at 10:00, `DecisionHour`), on the server only. 24 blocks and six crews is a few hundred numbers.
- **It runs without the player.** Crews sell, get raided and fold whether or not you're near. That also makes a crew the kind of suspect the [solo cop proposal](../proposals/solo-cop-career.md) needs: somebody with a business of their own who leaves the same evidence you do.
- **Each crew gets a case of its own** from the existing case file code. The new piece is the detective's morning: pick the strongest open case, and only that one gets confirmations and warrants.
- **It asks the crew model** whether someone who gets an offer leaves, and adds up who is posted on each block.
- **It saves** the shares' 14 daily buckets per block, each crew's cash, step, grudge, respect and running deal, and any sign already shown, so reloading never cancels a robbery.
- **Two rows of dice, as an assumption.** The crew's row (the moves they plan, a deal they break) moves on once a day and by nothing else. Yours covers whether somebody new picks you. Whether a move of yours is traced is settled by when you last made that move, so neither one re-rolls the other after a reload.
- **Clients see** the notebook's words for a block, the messages and the offers. Grudge, respect and cash never leave the server.

**New shared events:** `Rival.Step.Changed`, `Rival.Sign.Shown`, `Rival.Move.Made`, `Rival.Deal.Offered`, `Rival.Deal.Signed`, `Rival.Deal.Broken`, `Rival.Poach.Offered`, `Rival.Crew.Raided`, `Rival.Crew.Folded`, `Rival.Boss.Arrested`, `Turf.Level.Changed` and `Market.Drought.Started`. It listens to `Sale.Completed`.

## Build order

One feature at a time, each with a test. Sizes are guesses in build weeks for one person, to show what each line on the [roadmap](../roadmap.md) costs.

| Release | Build | Done when | Size |
| --- | --- | --- | --- |
| Stage 3, first | Shares and customers who choose, with the Pressers selling and never reacting | A 100-day test runs in under a second. In play, being late twice loses you a customer you can name. | 1 |
| Stage 3, second | The notebook's block page, the notice and the warning | A new player can say whose block it is and what the card wants, without help | 1 |
| Stage 3, third | The three small moves with their signs, and *Keep to your side* | Playtesters who lose a regular know why. Nobody calls a move random. | 1 to 2 |
| Update 1 | The Twofers and Slip Nine, terms, the squeeze, price wars, tips and the shared detective | In a playtest, at least one player decides to leave the Twofers alone and says why | 3 |
| Update 1 | The robbery scene | Players get through one without a weapon and want to tell someone about it | 2 |
| Update 2 | The Carpool, posted crew, upkeep, poaching, the shaded map | Holding five blocks feels like a job | 3 |
| Update 3 | Splinters, rivals in court and inside | A boss goes down and the block is worse for two weeks | 2 |
| Update 4 | Player crews in the same table, the Bellwether Club, the real-day clock | 32 players for a week, and the top crew has lost a block | 4 |

**The three stage 3 rows have their rules and tests.** A hundred days play in well under a fifth of a second. What's left of each is Unreal: the component, the messages, the notebook page and a playtest for the "Done when". Choices the design left open: a named regular leaves after two bad days in two weeks, never without a warning first. They try you again after two weeks if you've become the more reliable one, and after four whatever they've heard. Going 3 points over the line of a deal for a week breaks it, and what you sold before you signed isn't held against you.

If stage 3 runs late, build only the first row. Customers who choose make the neighborhood feel alive, and the Pressers can stay a name on a card until Update 1.

## Data tables

All in [`Data/Rivals/`](../../Data/Rivals/README.md), where every column is explained.

| Table | What it holds |
| --- | --- |
| `DT_RivalCrews` | The crews: boss, front, prices, books, temper and how far they go |
| `DT_RivalBlocks` | Which blocks each crew starts on, with what share |
| `DT_RivalSteps` | The steps, what the player sees and when each can happen |
| `DT_RivalMoves` | Every move: cost, effect, evidence, sign and counter |
| `DT_RivalDeals` | What each deal gives and what breaking it costs |
| `DT_RivalStanding` | What changes grudge and respect, and who hears about it |
| `DT_RivalEvidence` | The four new kinds of evidence |
| `DT_TurfLevels` | What a share of a block gets you |
| `DT_TurfRules` | Windows, limits, upkeep and raids, one row per release |

`python3 Tools/check-data.py` checks the columns, the links and the rules a table can show: adults only, no step out of order, a counter for every move, evidence for every robbery, a peaceful deal from stage 3 on. `python3 Tools/turf.py --check` plays the runs and fails if one answer becomes best at everything.

## Content rules

- **Rule 2 and 3.** Nobody cooks or uses anything here.
- **Rule 5.** Every boss is an adult, and the check refuses a boss under 21. No crew uses anyone under 18, and the story can't hint that one does (T7).
- **Rule 6.** The crews, fronts and names are invented. A web search on 21 December 2026 found no real gang by these names.
- **Rule 10.** Robberies, tips and tax are described at the level of a news report: what was taken, never how. The scene shows no lock being beaten.
- **Violence** is never shown as a win (#97), stays off screen by default and sits behind the content toggle (#226).

## Decisions for the director

T1 is decided. The others have a recommendation, and the tables already follow it.

| # | Decision | Recommendation |
| --- | --- | --- |
| T1 | Put rivals on the roadmap, starting in stage 3? | **Decided on 21 December 2026: yes, from stage 3.** The [roadmap](../roadmap.md) has one quiet crew in stage 3, and more crews in updates 1 and 2. Stage 3 grew by a month to fit it, so stage 4 now starts in month 26. |
| T2 | One detective for the whole town in solo and co-op, so being second protects you? | Yes. It's what makes a rival worth keeping. |
| T3 | No gunfights before Later? | Yes. Robbery is as far as Update 1 goes. |
| T4 | The five crews and their names | Keep them |
| T5 | Is Billie Marsh the hand behind the demo's index card and a former student of Plumber's? Is Tobes her scout? | Yes to Billie, and no to Tobes. Stage 3's story is written, and in it Tobes isn't one of hers: the shop cleans the jacket, and Tobes pays in things he's seen. What else he is stays open. |
| T6 | Turf fades on in-game days in solo and co-op, real days only on servers? The economy design says real days. | Yes |
| T7 | The story research has a rival recruiting local kids in Act 2 | Cut it, for content rule 5. Have them recruit your regulars. |

## Where the numbers come from

- **A real gang's accounts.** Levitt and Venkatesh studied four years of one Chicago gang's books ([NBER](https://www.nber.org/papers/w6592)). In war months revenue fell from about $19,000 to $10,900, with 29% fewer sales at 25% lower prices, and it sometimes sold below cost. That's the 25% in a price war and the 30% demand drop after shooting. It paid its own leaders 9 to 17% of revenue, the range behind `TributePercent`.
- **Taking out leaders.** A UK government review of studies found that most of those on removing a drug gang's leaders linked it with more violence afterwards, not less ([GOV.UK](https://gov.uk/government/publications/drug-related-law-enforcement-activity-and-serious-violent-crime/the-impact-of-drug-related-law-enforcement-activity-on-serious-violence-and-homicide-a-systematic-review)). That's the splinter crews.
- **The economy design** gives the 14-day window, half a share gone after 7 idle days, the power of 1.3, the 30% ceiling on street tax and the order of the steps.
- **The rest is tuned by simulation:** 6% of customers shopping around a day, how fast grudge grows, and each crew's cash and costs. They're starting points for a playtest.
