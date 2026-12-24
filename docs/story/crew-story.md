# The crew's story

*What the people who work for you say, from Update 2.*

The rules are in [The crew](../design/crew.md). They keep four numbers about each person and never show you one. This page is about the only thing you get instead: how somebody talks. Every line is in [the crew script](crew-script.md), and the tables behind it are in [Data/Story](../../Data/Story/README.md#what-the-crew-says). None of it is in the game yet.

## What it's about

**You find out who's leaving by reading.** There's no loyalty bar and no warning sign. But everybody on the crew has a habit in how they write, and it goes before they do. Lenny signs every text *- Lenny*. One Tuesday he signs one *- Leonard*. Nothing else happens that day.

A player who notices has time to do something about it. A player who doesn't can scroll up afterward and find the exact message. Both are good.

Three rules hold it together:

- **Nobody says a number, or that they're loyal, or that somebody talked.** The check refuses the words.
- **The habit never slips by accident.** Every ordinary text has it and the cold one doesn't, and the check reads all of them. If a habit could be missing on a good day, its absence would mean nothing.
- **People are funny because of who they are,** never about being poor, ill or arrested. A bad week of Lenny's is a bad week.

## Who they are, and what changes

Seven people the player already knows, and eleven who come through a contact. All are adults.

| Who | Age | Job | How they write | When it's slipping |
| --- | --- | --- | --- | --- |
| **Kai** | 26 | Runner | Small letters, a joke in front of anything that matters, no full stop at the end | Full stops. |
| **Lenny** | 58 | Handyman | Whole polite sentences, signed *- Lenny* | *- Leonard* |
| **Doreen** | 67 | Lookout | Notes on paper, *4B.* to *- D.* | *- 4A* |
| **Wren** | 33 | Runner | Starts with Hi, then an apology, then something lovely | No Hi, and not sorry |
| **Tobes** | 29 | Runner | Hey hey! And a question in every text | He stops asking |
| **Sal** | 51 | Handyman | He didn't see it. Forgetting is on the bill | He starts remembering |
| **Mitch** | 38 | Runner | `!!` and buddy | Nothing, ever |
| **Juno** | 22 | Runner | Numbers, always as digits | No numbers |
| **Tansy** | 24 | Trimmer | Sort of, kind of, or two | She becomes exact |
| **Ivo** | 31 | Grower | Passes on what the plants said | "The plants are watered." |
| **Odell** | 45 | Lookout | A ship's log, with a kindness hidden in it | One word |
| **Bonnie** | 28 | Shop attendant | Exclamation marks! She thinks it's a laundromat! | Full stops |
| **Ansel** | 47 | Bookkeeper | Never shortens a word, and never asks | He asks |
| **Rhonda** | 40 | Handyman | Twenty minutes, and the van | She says how long it takes |
| **Cabot** | 35 | Driver | Lefts, rights and street names | He doesn't say which way he went |
| **Dario** | 39 | Cook | Calls you chef | He stops |
| **Etta** | 29 | Breeder | LABELS: in capitals. The last one is ME | No ME |
| **Clement** | 36 | Enforcer | Good evening | None |

**Mitch is the exception on purpose.** He's an undercover officer from the first day. The rules never let him miss a shift, make a mistake, get scared or quit, so he has no lines for any of it, and he sounds exactly as delighted after a pay cut as before. That's the only tell the game gives.

**Tobes stays unexplained.** His questions are the kind an informant asks and also the kind a friendly person asks. No line settles it, and none should be added that does.

**The second person of a kind.** Trimmers and runners can be hired more than once, and two people can't both be Tansy. The first of each kind is the person above. Everybody after that gets a name from `DT_CrewNames` and one of three spare voices: someone with a very large family, someone who complains about everything, and someone studying for a realtor's exam. They have fewer lines, and the same rules.

## The moments they speak

Being hired is a short talk in person, and it ends in paying the week up front or not. Everything else is one line, because it comes in the middle of a working day.

| | |
| --- | --- |
| **The job** | The first shift, a good shift, their own words for each mistake their job can make, a missed shift |
| **Money** | Asking for a raise, getting it, a pay cut, pay that's late, pay that finally came |
| **Counting** | Being accused, when they did it and when they didn't |
| **Police** | The call from the station, then one of four ways home: you paid, you sent a lawyer, nobody came, or they were let out early |
| **Leaving** | Because they've had enough, because of the patrols, for a rival's money, let go, or let go kindly |
| **You're caught** | They leave, or they're still here |
| **Going up** | Being made manager, and being one |

Seven of the people a player meets first also **ask for something that isn't work,** once each: to come along to a reunion, to be written on a form, to carry a cat to the vet, to clap. Helping is the `HelpOut` row of [the loyalty table](../design/crew.md#what-moves-loyalty). Saying no costs nothing, and they're nice about it.

## Three lines to be careful with

- **Home early.** `OutEarly` plays when somebody comes back before the end. Some of them were lucky and some of them talked, and the game must never let the player know which. It's one line for both, it's a little odd for both, and the check doesn't let anybody add a second.
- **Accused.** `Guilty` and `Innocent` are the player's only answer after a count, and both can sound upset. Jobs where nothing goes through somebody's hands (lookouts, bookkeepers, handymen, enforcers) have no `Guilty` line, because the rules never let them take anything.
- **A stranger.** Somebody a manager hired, who has never met you, says nothing to you at all. Don't give them a line that explains it. Keeping your distance is supposed to feel like distance.

## What the game has to do

In the order [the crew is built](../design/crew.md#building-it-in-order).

1. **Which voice.** A person from `DT_CrewHires` speaks as the row of `DT_CrewCast` with the same name. The second and later people from a row that repeats take a spare voice nobody on the crew is using, or the one that has gone unused longest, and the next name in `DT_CrewNames`.
2. **The meeting.** Send `Crew.Meet.` and the voice when the player sits down with them. `Crew.Hire.Yes` comes back when the player pays. If there isn't enough in the jar, show the choice grayed out. `Not yet` ends the talk and the offer stays open. On a second meeting start at the row with the choices, so nobody introduces themselves twice.
3. **One line at a time.** When a rule's event fires, play a line of that person with that `Situation`. If there are several, take the first one in the table that they haven't said yet. An offer they turn down has no event of its own: play `TurnedDownOffer` when `OfferFromRival` comes back with `OutLeaves` false. A mistake uses `Mistake_` and its row in `DT_CrewMistakes`, or `Mistake` for a spare voice. The day's summary says what went wrong. This is how they put it.
4. **Not too often.** At most one text a day about a good shift from the whole crew, and at most one every two weeks from each person. A missed shift gets a text until they've used up their lines for it, and after that only the day's summary says it. Somebody like Lenny misses about twenty in half a year, and no line survives that. Everything else (money, police, leaving) always comes through.
5. **Cold and warm.** Somebody has gone cold when their loyalty is `SlipsAfter` points under where they started, or halfway down from there to `QuitBelowLoyalty`, whichever comes first. So the cold text can always come before they'd leave, also for a hire who starts low. The next shift with no mistake in it plays `GoodShift_Cold`, without waiting for its turn, and after it they stop writing about good shifts until they're back over that line. While they're cold, use `AsksRaise_Cold`. `GoodShift_Warm` can come up once they're `WarmsAfter` points over their start. A 0 means never.
6. **A manager** says `GoodShift_Manager`, and nothing about good shifts once they're cold.
7. **The favor.** Send `Crew.Favor.` and the voice once, at a quiet time, a few weeks after they're hired and never while they're cold, held or owed money. `Crew.Favor.Done` means the player helped.
8. **Mitch isn't always on offer.** Once the case file has named him, or he's sat in court with his badge on, he can't be hired.
9. **After an arrest of your own,** if Kai left with `CaughtLeft`, the arrest story counts him as `Kai.Away`.

The hidden numbers stay on the server. A client gets the name of a row, and never why it was picked.

## To check with a real tester

1. After somebody quits, ask: did you see it coming? Where? Let them scroll back.
2. Can they tell who sent a text with the name covered up?
3. Does anybody grow suspicious of Mitch, and what gave it away? "Nothing ever goes wrong" is the right answer.
4. When somebody comes home early, does the player look twice at them? Do they accuse the wrong person?
5. Is anybody's habit tiring by week ten? Cut that one down first.
