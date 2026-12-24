# While you're away

**The rules are built and tested as plain C++, and switched off until Update 4's server exists.** They're only for community servers, which stay on when you leave. Solo and co-op still stop when nobody plays. Nothing you can play today uses any of this.

**In one line:** your crew's things run for a while without you, police keep working, and a report tells you what happened.

| | |
| --- | --- |
| **Fits** | Update 4, community servers |
| **Builds on** | [The case police build](../../Plugins/FeloniousSim/README.md#how-the-case-file-works-in-short), [the stash](../../Plugins/FeloniousSim/README.md#how-the-stash-works-in-short), [the crew](../design/crew.md) and [rival crews](../design/rivals.md) |
| **New here** | A real-time clock for a crew that's gone, a raid done on paper, vacation, and a report |

A **crew** is the players who share a run. If one of you is on, the crew isn't away. When the last one logs out, or loses the connection, you **count as on for 15 more minutes**. After that you're away. In those 15 minutes rivals and other players can still act as if you were home.

After a server crash or restart nobody is home, so a crew that was on counts as away at once. The time the server was down is nobody's time away, and a search that was waiting for you isn't served on paper until you have had 15 minutes to come back.

## What you find when you come back

One report. It stays until you read it. If you're away again before reading it, the next absence adds to it.

- How long you were gone, and whether it was a vacation.
- How many hours your businesses ran, and how many hours police worked.
- Whether your businesses shut, and whether your property went dormant.
- How many of your regulars went to rivals.
- How much of your blocks you still hold.
- Whether police searched, and if so: whether it was a full search, the cash, bags, grams and plants they took, and whether they found your hiding spot.

If police came while you were gone, the detective may also have an arrest warrant. It has been waiting for you.

## Before you go

The game can show you what is at risk and what is safer. It only shows what you know, never anything from a police file.

| At risk in a search | Safer |
| --- | --- |
| Cash in the jar | Cash in your hiding spot |
| Bags out in the room | Bags in your hiding spot |
| Plants in the room | Money in the bank |

Things you can do:

1. **Pay the rent you owe.** Overdue rent doesn't wait for you, and you can lose the room.
2. **Put cash and bags away,** or bank the money. A hiding spot is safer, not certain.
3. **Leave a dealer** to serve your regulars.
4. **Declare a vacation** if you'll be gone a long time.
5. **Don't leave in trouble.** If you're in cuffs, in a chase or in sight of police when you disconnect, after 60 seconds you count as arrested.

## What runs, and for how long

With nobody on, **one real hour is one in-game hour** of your crew's world, counted from the moment the last one leaves. It goes on for up to **7 days**, in two separate counts: one for your businesses, staff and bills, and one for police work on your case. After 7 days both stand still.

Only whole hours run. A part hour, and any hours the server hadn't run yet when you came back, carry over to your next absence. So short absences add up, and dodge nothing.

| Thing | While you're away |
| --- | --- |
| Your own room, with no staff | Frozen. Plants don't grow, nothing spoils, nothing burns |
| Staff and shops | Work for up to 7 days, staff at 60% of their usual speed. Then they shut |
| Regulars | Your dealers serve them while the businesses run. Unserved regulars wait 3 days, then 10% drift to rivals each day, never more than half |
| Rent and wages | Run for those 7 days, then stop |
| Your blocks | Your share halves every 7 days |
| Stash and safehouse | Other players can't rob them |
| Corners with staff | Can still be robbed, only of what is on them, while they run |
| Rival crews | Make no move against you |
| Your police case | Police keep working on it for up to 7 days |
| Property | With nobody home for 14 days, it goes dormant |

**Regulars' waiting time adds up** from one absence to the next, and a vacation counts too. Only a sale to a regular, or dealers you left working while the businesses ran, starts it over. Logging in to look around doesn't.

### Rent

- **If you left with the rent paid up, you aren't evicted while away.** Rent that came due is due the night you're back, with no nights counted late.
- **If it was already overdue when you left, it doesn't wait.** Its nights keep counting, and you can lose the room while you're gone. Once the jar pays it, you're sheltered again.
- **Rent you came back to and didn't pay** counts as overdue if you leave again.
- A drop of under 15 minutes is ordinary time: nothing is forgiven.

### The way back

When somebody logs in, your crew's clock catches up with the server's. **Whole days your world stood still are skipped**, and every due date and every time in your case file moves by the same days. Your rent has as long left as it did, and evidence is no older.

What's left of a day is **run, not skipped**. Rent is taken at midnight and the detective reads your file at nine in the morning, so timing your logout can't jump over either one.

## Police

**Leaving never dodges a case.**

- **Nobody is arrested while away.** An arrest warrant waits for the player it names, even if the rest of the crew is on.
- **A search warrant waits 24 real hours from when it was signed.** Then, if nobody is home, police serve it on an empty home. That happens **at most once each time you're away**. Each raid needs a warrant of its own that has waited its day, so logging out again doesn't bring a second one any sooner.
- **Signed while you were away, it's a paper raid.** Police take what's in plain view: the jar, the bags, and plants they can see. They open your hiding spot only if the case file already points at it. Nobody is arrested. The bank isn't touched. Like any raid, it can still scare off some regulars and cost you crew.
- **Signed while you still counted as on, it's a full search:** every spot, with the usual chance of finding your hiding spot. Logging out doesn't make it lighter. The same goes if your 10 minutes back were up and police were on their way: log out then and they search in full, at once.
- **If you're back first, police come in person,** but only after **10 minutes of your own time on**. For an arrest that's the wanted player's time. For a search it's anybody in the crew. The minutes add up over visits, so logging out and in doesn't start them again.
- **A dropped connection changes nothing about an arrest.** Police only start waiting once the wanted player has been gone 15 minutes, so a quick drop neither buys 10 minutes nor brings police early.
- **A dropped connection isn't an empty home.** If you were back and your 10 minutes weren't up, police wait until your crew counts as away, 15 minutes, before they search on paper. If nobody has been back at all since the warrant began waiting, a day-old warrant is served the moment nobody is on, so stepping in for a second every quarter of an hour doesn't hold it off.
- **When somebody leaves the crew for good,** police stop holding a warrant for them here (`Forget`).
- **A waiting warrant doesn't run out.** Up to 64 can wait at once, one for each suspect, and a new one never pushes an old one out.

A case worked by a player cop (Update 5) is theirs to serve. These rules leave it alone.

## Vacation

Declare one while you're on the server, for 1 to 30 days. You can call it off before you go, at no cost. It takes hold once your crew counts as away, and its days are counted from when you left. Stepping out for a few minutes freezes nothing, and a server crash doesn't start it.

- Your staff, shops and bills stop.
- Your blocks are let go.
- Nobody can rob your corners.
- Your hiding spot is **sealed**: a search on the empty home can't touch it.
- **Police keep working.** A paper raid can still happen.
- The seal doesn't cover a warrant signed before you left. That one finds the spot as it is.
- Unserved regulars still drift, but you win them back twice as fast.

**Anybody in the crew logging in ends it.** After a vacation, you wait 14 days before the next one. If you stay away longer than you said, the ordinary rules start then.

## The stash floor

A raid on an empty home never takes your last **$500 of hidden cash** or your last **2 hidden bags**, even if police find the spot. A raid while you're there has no such floor.

## The numbers

They live in [`Data/Away/DT_AwayRules.csv`](../../Data/Away/DT_AwayRules.csv), in one row, `CommunityServer`. The staff's 60% speed is `AwaySpeedPercent` in [the crew's rules](../../Data/Crew/DT_CrewRules.csv).

| Column | Now | What it is |
| --- | --- | --- |
| `PaperRaids` | 1 | 1: a waiting search warrant is served on an empty home. 0: it waits for you |
| `FullSearchIfSignedOnline` | 1 | 1: a warrant signed while you were on becomes a full search |
| `OfflineAfterMinutes` | 15 | Minutes after the last one leaves before you count as away |
| `RunWindowDays` | 7 | Real days your side of the world runs |
| `RegularsWaitDays` | 3 | Days unserved regulars wait |
| `RegularsDriftPercentPerDay` | 10 | Share that leaves each day after that |
| `RegularsDriftMostPercent` | 50 | The most that leaves |
| `WinBackTimes` | 2 | How much faster you win them back after a vacation |
| `TurfHalfLifeDays` | 7 | Days until your share of a block halves |
| `VacationMostDays` | 30 | Longest vacation |
| `VacationCooldownDays` | 14 | Days after coming back before the next |
| `DormantAfterDays` | 14 | Days with nobody home before property shuts |
| `WarrantWaitHours` | 24 | Hours after signing before a search is served on an empty home |
| `LoginGraceMinutes` | 10 | Minutes on, added up over visits, before a waiting warrant is played |
| `LogOffArrestSeconds` | 60 | Gone this long while in trouble counts as arrest. 0: off |
| `SecureCashUSD` | 500 | Hidden cash a raid on an empty home leaves |
| `SecureBags` | 2 | Hidden bags it leaves |

## Cheats it shuts out

| Trick | What happens |
| --- | --- |
| Logging off in the middle of a robbery | You count as there for 15 more minutes |
| Logging off to dodge a warrant | It waits, then it's served on the empty home |
| Logging off to turn a search into a lighter paper raid | It's still a full search |
| Peeking in and leaving to restart the 24 hours | The clock runs from when the warrant was signed |
| Logging out and in to restart the 10 minutes | The minutes add up |
| Lots of short absences to lose police hours | They carry over and add up |
| Timing a logout to skip midnight or the detective's morning | What's left of a day is run |
| Looking in now and then with rent owed, to keep the room | Owed rent keeps counting while you're gone |
| Logging in without selling, to keep your regulars | Their wait adds up |
| Declaring a vacation after a warrant is signed | No seal |
| Vacations back to back | One at a time, then a 14-day wait |
| Getting the same hours of work twice | Every hour runs once |
| Changing your computer's clock | Only the server's clock counts |

## Saving and loading

Only the server keeps this. It goes [in the save](../../Plugins/FeloniousSim/Saving.md) as section 68, "Away", version 1: who is on, when the crew left, what has already run, the vacation, the waiting warrants and your unread report. Its times are in real seconds on the server's clock. A save without the section loads as a crew that never left. Solo and co-op saves don't have it.

The code is in [`AwaySaveSections.cpp`](../../Plugins/FeloniousSim/Source/FeloniousSim/Private/Saving/AwaySaveSections.cpp). It's tested by [`AwaySaveTests.cpp`](../../Plugins/FeloniousSim/Tests/AwaySaveTests.cpp), with [`Away.h`](../../Plugins/FeloniousSim/Tests/SaveSystems/Away.h) describing what must be saved.

## Trying it

There's nothing to press in the editor, and no debug-room command (`fa.`) yet, because nothing in Unreal uses these rules. The automated tests play crews leaving and coming back:

```fish
bash Tools/test-sim.sh
```

## Links

- The rules: [`AwayModel.h`](../../Plugins/FeloniousSim/Source/FeloniousSim/Public/Away/AwayModel.h), whose top comment says how a server uses them, and the [rule tests](../../Plugins/FeloniousSim/Tests/AwayModelTests.cpp) and [cheat tests](../../Plugins/FeloniousSim/Tests/AwayExploitTests.cpp)
- [What happens after an arrest](../design/after-the-arrest.md), [the crew](../design/crew.md), [rival crews](../design/rivals.md) and [multiplayer](../multiplayer.md)
- The economy design and the law side design, listed in [docs/README.md](../README.md)

## Not built yet

The server's job, for Update 4:

- **Switching the rules on** and telling them who joins and leaves, one player at a time, plus a sign of life on every tick.
- **Running the away hours**, asking about police on every tick, and bringing the crew's clocks forward on the way back.
- **The crew's other clocks:** staff, fronts and property have to catch up the same way, whole days skipped and the rest run.
- **Acting on the results:** regulars, blocks, dormant property, robberies, the arrest for leaving in trouble, and saving a raid together with its case file in one go.
- **The screens:** the report, the "before you go" list and declaring a vacation.
- **A vacation warning on the join screen,** since logging in ends it for the whole crew.
- **Debug-room commands** to make time pass while nobody is on.

Prison time that passes while you're offline (**L17**) isn't part of these rules.

## Content rules

Passes [the content rules](../content-rules.md). Police are a game rule at the level of a news report: when they come and what they take. Nothing is advice about real police or real hiding places. No drug use gives a benefit.

## Assumptions

The base comes from the offline table in the economy design and from **L15** in the law side design. **L15, L26 and O22 are still marked Pending** there. Everything below comes from somewhere else, so check it and change what you don't like.

From other parts of the designs:

- One real hour away is one in-game hour (the economy design's two clocks).
- Vacation up to 30 days, blocks let go, and property going dormant after 14 days (the economy design, under its table).
- Leaving in cuffs, in a chase or in police sight counts as arrest after 60 seconds (**L26**).
- A small secure stash survives a raid (**O22**). The amounts, $500 and 2 bags, are guesses, and only raids on an empty home use them.
- Rivals make no move on somebody who is away ([rival crews](../design/rivals.md)).
- A raid costs some regulars and crew, as any raid does (`DT_CaughtCarryover`).

First guesses, made while building:

- Regulars drift 10% a day, at most half. The table only says they drift.
- Vacation: you win regulars back twice as fast (the design says "faster"), the next one waits 14 days, calling it off is free, and the ordinary rules start when its days run out.
- Vacation days don't count toward the businesses' 7 days or the property's 14.
- Your share of a block keeps halving every 7 days you're gone, even if staff work there.
- Police stop working your case after 7 days. The table says cases keep building.
- A warrant signed while you were on becomes a full search.
- A paper raid opens the hiding spot if the case file points at it.
- At most one raid on an empty home each time.
- Logging out once police are on their way makes it a full search, whatever the table says about paper raids.
- Rent paid up when you leave waits for you. Rent already owed doesn't.
