# While you're away

**The rules are part built and switched off. Some of this page is ahead of the code:** see [the resume note](../resume/offline-rules.md). They belong to Update 4 and only to community servers, which stay on when you leave. Solo and co-op still stop when nobody plays. Nothing you can play today uses any of this.

**In one line:** your crew's things run for a while without you, police keep working, and a report tells you what happened.

| | |
| --- | --- |
| **Fits** | Update 4, community servers |
| **Builds on** | [The case police build](../../Plugins/FeloniousSim/README.md#how-the-case-file-works-in-short), [the stash](../../Plugins/FeloniousSim/README.md#how-the-stash-works-in-short), [the crew](../crew.md) and [rival crews](../rivals.md) |
| **New here** | A real-time clock for a crew that's gone, a raid done on paper, vacation, and a report |

A **crew** is the players who share a run. If one of you is on, nobody is away. When the last one leaves, or loses the connection, the game treats you as still there for 15 minutes. After that you are away. In those 15 minutes, police, rivals and other players can still act as if you were home.

## What you find when you come back

One report. It stays until you read it. If you leave again before reading it, the next absence adds to it.

- How long you were gone, and whether it was a vacation.
- How many hours your businesses ran, and how many hours police worked.
- Whether your businesses shut, and whether your property went dormant.
- How many of your regulars went to rivals.
- How much of your blocks you still hold.
- Whether police searched, and if so: cash, bags, grams and plants taken, and whether they found your hiding spot.

If police came while you were gone, the detective may also have an arrest warrant. It has been waiting for you.

## Before you go

The game can show you what is at risk and what is safer. It only shows what you know, never anything from a police file.

| At risk in a search | Safer |
| --- | --- |
| Cash in the jar | Cash in your hiding spot |
| Bags out in the room | Bags in your hiding spot |
| Plants in the room | Money in the bank |

Things you can do:

1. **Put cash and bags away,** or bank the money. A hiding spot is safer, not certain.
2. **Leave a dealer** to serve your regulars.
3. **Declare a vacation** if you'll be gone a long time.
4. **Don't leave in trouble.** If you're in cuffs, in a chase or in sight of police when you disconnect, after 60 seconds you count as arrested.

## What runs, and for how long

One real hour away is one in-game hour. Your side of the world runs for up to 7 real days, then stops. Only whole hours run. Part of an hour that hasn't finished when you come back is kept and counts toward the next time you're away, for your businesses and for police alike. So short visits lose no work, and shake off no police time.

| Thing | While you're away |
| --- | --- |
| Your own room, with no staff | Frozen. Plants don't grow, nothing spoils, nothing burns |
| Staff and shops | Work for up to 7 days, staff at 60% of their usual speed. Then they shut |
| Regulars | Your dealers serve them while the businesses run. Unserved regulars wait 3 days, then 10% drift to rivals each day, never more than half |
| Rent and wages | Run for those 7 days, then stop. Rent that fell due in them is due the day you're back, and isn't late. Rent that was already late stays exactly as late as it was |
| Your home | Nobody is evicted while you're away |
| Your blocks | Your share halves every 7 days |
| Stash and safehouse | Other players can't rob them |
| Corners with staff | Can still be robbed, only of what is on them, while they run |
| Rival crews | Make no move against you |
| Your police case | Police keep working on it for up to 7 days |
| Property | With nobody home for 14 days, it goes dormant |

## Police

**Leaving never dodges a case.**

- **A search warrant signed while you're away** waits up to 24 real hours for somebody to log in. If somebody does and stays, police come for real during that visit, but not until your 10 minutes of grace are used up. The grace is counted in total, over all your visits since police began waiting. Leaving and coming back doesn't start it again.
- **If nobody does, it's a paper raid.** Police take what's in plain view: the jar, the bags, and plants they can see. They open your hiding spot only if the case file already points at it. Nobody is arrested. The bank isn't touched. Like any raid, it can still scare off some regulars and cost you crew.
- **A warrant signed while you were on** doesn't get lighter because you left. If it isn't played, and nobody is back 24 hours after it was signed, police do a **full search**: every spot, with the usual chance of finding your hiding spot.
- **An arrest never happens while you're away.** An arrest warrant waits. When the wanted player is back, police come after 10 minutes of their time on, counted the same way: in total over their visits.
- **A waiting warrant doesn't run out.**
- **At most one raid on an empty home** each time you're away.

A case worked by a player cop (Update 5) is theirs to serve. These rules leave it alone.

## Vacation

Declare one while you're on the server, for 1 to 30 days. It starts when your crew leaves. You can call it off before you go, at no cost.

- Your staff, shops and bills stop.
- Your blocks are let go.
- Nobody can rob your corners.
- Your hiding spot is **sealed**: a search can't touch it.
- **Police keep working.** A paper raid can still happen.
- The seal only counts for a warrant signed during the vacation. One signed before you left finds the spot as it is.
- Unserved regulars still drift, but you win them back twice as fast.

Coming back ends it. If you're back within 15 minutes, it never started and is still declared. If you stay away longer than you said, the ordinary rules start then. After a vacation, you wait 14 days before the next one.

## The stash floor

A raid on an empty home never takes your last **$500 of hidden cash** or your last **2 hidden bags**, even if police find the spot.

## The numbers

They live in [`Data/Away/DT_AwayRules.csv`](../../Data/Away/DT_AwayRules.csv), in one row, `CommunityServer`.

| Column | Now | What it is |
| --- | --- | --- |
| `PaperRaids` | 1 | 1: a waiting search warrant is served on paper. 0: it waits for you |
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
| `WarrantWaitHours` | 24 | Hours a search warrant waits for you |
| `LoginGraceMinutes` | 10 | Minutes back on, added up over visits, before a waiting warrant is served |
| `LogOffArrestSeconds` | 60 | Gone this long while in trouble counts as arrest. 0: off |
| `SecureCashUSD` | 500 | Hidden cash a raid on an empty home leaves |
| `SecureBags` | 2 | Hidden bags it leaves |

## Cheats it shuts out

| Trick | What happens |
| --- | --- |
| Logging off in the middle of a robbery | You count as there for 15 more minutes |
| Logging off to dodge a warrant | It waits, then it's served on paper |
| Logging off to turn a search into a lighter paper raid | It becomes a full search |
| Peeking in and leaving to restart the 24 hours | The clock runs from when the warrant was signed |
| Logging out and in to restart the 10 minutes of grace | The minutes add up |
| Popping in to lose a half-finished hour of police work | It carries over |
| Leaving to get out of an eviction, or to make late rent on time again | Nobody is evicted while you're away, and late rent stays just as late |
| Declaring a vacation after a warrant is signed | No seal |
| Vacations back to back | One at a time, then a 14-day wait |
| Getting the same hours of work twice | Every hour runs once |
| Changing your computer's clock | Only the server's clock counts |

## Saving and loading

Only the server keeps this. It goes [in the save](../../Plugins/FeloniousSim/Saving.md) as section 67: who is on, when the crew left, what has already run, the vacation, the waiting warrants and your unread report. After a restart or a crash, whoever the save had as on counts as having left when the server last saw them. Solo and co-op saves don't have this section.

## Trying it

For whoever wires it into Unreal later: the server asks the rules what police do (`Step`) on every tick, not only when an hour has passed, so the minutes of grace are counted properly.

There is no debug-room command (`fa.`) for this yet, because there is no Unreal work for it yet. The rules are plain C++ in `Plugins/FeloniousSim`, and the automated tests play a crew leaving and coming back:

```fish
bash Tools/test-sim.sh
```

## Links

- The rules: [`AwayModel.h`](../../Plugins/FeloniousSim/Source/FeloniousSim/Public/Away/AwayModel.h) and its [tests](../../Plugins/FeloniousSim/Tests/AwayModelTests.cpp)
- [What happens after an arrest](../after-the-arrest.md), [the crew](../crew.md), [rival crews](../rivals.md) and [multiplayer](../multiplayer.md)
- The economy design and the law side design, listed in [docs/README.md](../README.md)

## Not built yet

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
- Rivals make no move on somebody who is away ([rival crews](../rivals.md)).
- A raid costs some regulars and crew, as any raid does (`DT_CaughtCarryover`).

First guesses, made while building:

- Regulars drift 10% a day, at most half. The table only says they drift.
- Vacation: you win regulars back twice as fast (the design says "faster"), the next one waits 14 days, calling it off is free, the seal covers only warrants signed during it, and the ordinary rules start when its days run out.
- Vacation days don't count toward the 7 or the 14 days.
- Your share of a block keeps halving every 7 days you're gone, even if staff work there.
- Police stop working your case after 7 days. The table says cases keep building.
- A warrant signed while you were on becomes a full search.
- At most one raid on an empty home each time.
- The 10 minutes of grace add up over visits, for a search as for an arrest.
- Unfinished hours carry over between visits, for businesses and police.
- Nobody is evicted while away, and rent already late stays as late as it was.
- A waiting warrant never runs out.
- Rent that fell due while you were away is due the day you're back.
- Corners can't be robbed once they've shut.
- After a crash, you left when the server last saw you.
