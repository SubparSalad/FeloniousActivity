<!-- Made by Tools/bugs.py from the files in docs/bug-hunt/bugs/. Don't edit this page: change a bug file instead. -->

# Heat, police and arrests

The rules for how much the police notice, and for what happens when they come. Most of this is for later versions.

[Home](../../../README.md) · [Project status](../../status.md) · [Roadmap](../../roadmap.md) · [Patch notes](../../patch-notes/README.md) · [Bug hunt](../README.md) · [How each bug was fixed](README.md) · [All docs](../../README.md)

**13 fixes, newest first.** Red lines were taken out, green lines were put in, and orange marks where the trouble was. New to reading code? [Start here](README.md#how-to-read-a-fix).

- [A deputy sent even those meant to stay back to the stairs](#a-deputy-sent-even-those-meant-to-stay-back-to-the-stairs)
- [A sentence with no end could cost you your place](#a-sentence-with-no-end-could-cost-you-your-place)
- [Changing the wake-up hour gave a save two mornings, or none](#changing-the-wake-up-hour-gave-a-save-two-mornings-or-none)
- [Heat picked up after midnight was on no day's summary](#heat-picked-up-after-midnight-was-on-no-days-summary)
- [One player's arrest sent away the other player's customer](#one-players-arrest-sent-away-the-other-players-customer)
- [The police could knock before the inspection notice went up](#the-police-could-knock-before-the-inspection-notice-went-up)
- [A knock at 10 p.m. sharp could count as an evening visit](#a-knock-at-10-pm-sharp-could-count-as-an-evening-visit)
- [An arrest scared off a regular who had already left you](#an-arrest-scared-off-a-regular-who-had-already-left-you)
- [Heat and the case file rolled the same dice as the selling](#heat-and-the-case-file-rolled-the-same-dice-as-the-selling)
- [Losing a place made police forget they had searched it](#losing-a-place-made-police-forget-they-had-searched-it)
- [The arrest story had nothing to say to some players](#the-arrest-story-had-nothing-to-say-to-some-players)
- [The arrest story told you things that had not happened](#the-arrest-story-told-you-things-that-had-not-happened)
- [The police search left out how new the hiding place was](#the-police-search-left-out-how-new-the-hiding-place-was)

## A deputy sent even those meant to stay back to the stairs

While a deputy is on the floor, every caller went back to the stairs, including the two who are meant to stay where they are. One page and the tables said they stay, another page and the code said everyone goes. The choice is made: the tables are right. A caller whose own sign for a deputy is something other than waiting on the stairs now stays in view, and everyone else still goes back to the stairs. That is easy to change later, in the reactions table. For demo version 2, which can't be played yet.

*Fixed 23 December 2026.* [Pull request 243](https://github.com/SubparSalad/FeloniousActivity/pull/243), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/f3de541d6506).

**What was broken**

```diff
@@ HallwayModel.cpp @@
- return bPoliceHere && Person.IfBusy == EWait::Behind ? EWait::Stairs : Person.IfBusy;
```

This works out where somebody who isn't at the door waits. `IfBusy` is where that person waits on a normal day, such as behind whoever is at the door. The line says: if a deputy is here (`bPoliceHere`) and (`&&`) this person would stand behind, send them to the stairs, and if not, leave them their usual place. `a ? b : c` means b if a is true and c if it isn't. It never looked at what each person does about a deputy, which is written in a table of reactions, so people whose sign is meant to be seen were sent out of sight too.

**What fixed it**

```diff
@@ HallwayModel.cpp @@
+ if (!bPoliceHere || Person.IfBusy != EWait::Behind)
+ {
+     return Person.IfBusy;
+ }
+ bool bOwnSign = false;
+ for (const FReaction& Reaction : Setup.Reactions)
+ {
+     if (Reaction.Person == Who && Reaction.Trigger == ETrigger::Police)
+     {
+         if (Reaction.bWaitsOnStairs)
+         {
+             return EWait::Stairs;
+         }
+         bOwnSign = true;
+     }
+ }
+ return bOwnSign ? Person.IfBusy : EWait::Stairs;
```

With no deputy, or for somebody who wouldn't stand behind anyway, nothing changes (`!` means "not" and `||` means "or"). Otherwise `for` goes through the reaction rows one at a time, looking for this person's rows about the police. A row that says to wait on the stairs sends them there. A police row with any other action sets `bOwnSign`, and unless a stairs row turns up too, they stay in their usual place. With no police row at all, they go to the stairs as before.

```diff
@@ HallwayDataRows.cpp @@
+ Out.bWaitsOnStairs = FindModelName(&HallwaySim::WaitsOnStairsAction, 1, Row.Action) == 0;
```

This is where the table is read in. The rules never saw its `Action` column before, and now each row arrives with a yes or no: does it say to wait on the stairs?

## A sentence with no end could cost you your place

With a release day too far away to count (a sentence with no end, or a damaged number), a notice to leave kept its old date, and the place was taken while you were still locked up. Now the last day anybody can be locked up until is day 1,000,000, and the notice comes after it. Renting and buying places starts in stage 3, so this isn't in the game yet.

*Fixed 23 December 2026.* [Pull request 239](https://github.com/SubparSalad/FeloniousActivity/pull/239), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/4c7f1200bc26).

**What was broken**

```diff
@@ PropertyModel.cpp @@
! Property.InsideUntilDay = std::max(Property.InsideUntilDay, HomeDay);
  …
  else if (Place.OutDay > 0)
  {
!     Place.OutDay = std::max(Place.OutDay, HomeDay + (…));
  }
```

`HomeDay` is the day you're due out, which the first line stores unchecked, and `OutDay` is the date on an eviction notice. While you're locked up the notice is moved to a while after `HomeDay`, and `std::max` keeps the later of the two dates. But an `int`, the kind of number used here, stops at about 2 billion. C++ makes no promise about what adding past that gives, and in practice it wraps round to about minus 2 billion. That date is earlier than any real one, so `std::max` kept the old date, and you lost the place on that day.

**What fixed it**

```diff
@@ PropertyModel.h @@
+ inline constexpr int LastHomeDay = 1'000'000;
```

```diff
@@ PropertyModel.cpp @@
+ HomeDay = std::min(HomeDay, LastHomeDay); // a stay with no end is the last day there is, not a date that wraps around
```

`std::min` keeps the smaller of the two, so a release day is now never later than day 1,000,000 (the `'` marks only make the number easier to read). Adding a few weeks to that still fits easily, so the notice's date comes after you're due out. A new test locks somebody up with the biggest number an `int` can hold and checks that the place waits.

## Changing the wake-up hour gave a save two mornings, or none

If an update moved the wake-up hour later, a game saved between the old hour and the new one got the same morning twice: heat's log of the day started over, and the police could knock on the very day the inspection notice went up. Moved earlier, one day got no morning at all. Now every day has one morning, whatever the hour and whenever the save was made. Heat belongs to demo version 2, which can't be played yet.

*Fixed 23 December 2026.* [Pull request 229](https://github.com/SubparSalad/FeloniousActivity/pull/229), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/8b0258970be9).

**What was broken**

```diff
@@ HeatModel.cpp @@
  const std::int64_t LastWake = …;
- if (LastWake > From)
  {
-     StartDay(Heat, Data, DayOf(LastWake));
```

`LastWake` is the latest wake-up time so far, and `From` is where heat's clock was an hour ago. So this asked whether the wake-up hour had passed in the last hour, and never which day the log was already on. If an update moved the hour from 7 to 9 after a morning had started, 9 came along and the same day started again, with a fresh log and another chance of a knock. Moved earlier, the new time could already be behind a loaded save, and that day got no morning.

**What fixed it**

```diff
@@ HeatModel.cpp @@
+ const int WakeDay = DayOf(LastWake);
+ if (WakeDay > Heat.Today.Day || (LastWake > From && WakeDay < Heat.Today.Day))
  {
+     StartDay(Heat, Data, WakeDay);
```

`Heat.Today.Day` is the day the log is on, and now the log decides. If the latest wake-up belongs to a later day, that day starts. If the log is already on that day, nothing happens, whatever the hour says. The part after `||`, which means "or", puts right a broken save whose log claims a day in the future. A new test moves the hour both ways between a save and its load.

## Heat picked up after midnight was on no day's summary

The day's summary couldn't show the heat picked up between midnight and waking up. Heat's log of the day started over at wake-up, after the summary had been made at midnight, so what came in between was on no summary at all: a lamp that shone through the window all night showed as a quarter of what it added, less than one sale at the door. The choice was where that heat should show, and it is made: it counts in the next day's summary. That is easy to change later. Now the log's heat runs from midnight to midnight and the finished day is handed over as midnight passes, so every bit of heat is on one summary. Heat belongs to demo version 2, which can't be played yet.

*Fixed 23 December 2026.* [Pull request 243](https://github.com/SubparSalad/FeloniousActivity/pull/243), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/764af0a69e01).

**What was broken**

```diff
@@ HeatModel.cpp @@
- void StartDay(FHeat& Heat, const FData& Data, int Day)
  {
-     Heat.Today = FDayLog{};
      Heat.Today.Day = Day;
  …
-     StartDay(Heat, Data, WakeDay);
```

`Today` is heat's log for the day: how much heat each thing added, how many visitors came and which close calls happened. `FDayLog{}` is a brand-new, empty log, so this line threw the old one away. `StartDay` ran at the wake-up hour, but the game makes the day's summary at midnight. Anything added between midnight and waking up went into a log that was emptied before a summary could show it.

**What fixed it**

```diff
@@ HeatModel.cpp @@
+ if (DayOf(Heat.Minute) != DayOf(From))
+ {
+     Report.bDayEnded = true;
+     Report.Yesterday = Heat.Today;
+     StartSummary(Heat, Data);
+ }
```

`DayOf` gives the day number of a time, so the two differ (`!=`) only when midnight passed in this hour. Then the report carries a copy of the finished log, `Yesterday`, and `StartSummary` starts the heat part afresh for the new day. `StartDay` still runs at wake-up, but it now clears only the visitors and close calls. A new test plays six days, with a lamp showing through the window one night, and checks that every bit of heat lands on a summary.

## One player's arrest sent away the other player's customer

With two players, one player's arrest was done to the whole room: it sent away the customer the other player was serving and cancelled tonight's order, though somebody was still home. Now, when the rules are told somebody is still home, the customer at the door or haggling stays, and so do today's orders that were already texted, and those customers aren't scared off. An arrest before the day's texts go out still costs that day's orders, because every regular holds off while somebody is inside. The jar, the bags, the regulars who hold off and the rent are still shared and still taken or changed as before: who pays for an arrest is an open choice in the multiplayer plan. Co-op with arrests comes with stage 3.

*Fixed 23 December 2026.* [Pull request 255](https://github.com/SubparSalad/FeloniousActivity/pull/255), every line of the change in 2 parts: [1](https://github.com/SubparSalad/FeloniousActivity/commit/370afc405caf), [2](https://github.com/SubparSalad/FeloniousActivity/commit/06eb795f263b).

**What was broken**

```diff
@@ CaughtKeeps.cpp @@
  Economy.Orders.erase(std::remove_if(Economy.Orders.begin(), Economy.Orders.end(),
-   [Customer](const EconomySim::FOrder& Order) { return Order.Customer == Customer; }), …
  …
- Economy.Orders.clear();
```

An order is the game's note of somebody who has texted, is coming over or stands at the door. After an arrest, some regulars are scared off, and the first piece removed every order of each of them (`==` asks whether two things are the same). `clear` then emptied the whole list once somebody was taken inside. Neither line could ask whether anybody was still at home, because nothing told this code about a second player.

**What fixed it**

```diff
@@ CaughtKeeps.cpp @@
+ const bool bAtTheDoor = Order.Status == EOrderStatus::AtDoor || Order.Status == EOrderStatus::Haggling;
+ const bool bTonight = (Order.Status == EOrderStatus::Texted || Order.Status == EOrderStatus::Accepted)
+   && CaseSim::DayOf(Order.VisitMinute) <= CaseSim::DayOf(Has.Economy->Minute);
+ return Has.bSomebodyStillHome && (bAtTheDoor || bTonight);
  …
+ Economy.Orders.erase(std::remove_if(Economy.Orders.begin(), Economy.Orders.end(),
+   [&Has](const EconomySim::FOrder& Order) { return !StaysForWhoeverIsHome(Has, Order); }), …
```

`bSomebodyStillHome` is a new yes or no note that says another player was not arrested. The first four lines are the new question asked about each order. It stays when somebody is home (`&&` means "and") and its customer is at the door, haggling, or expected today (`||` means "or"). `remove_if` now removes only the orders that don't stay, because `!` means "not". The removal for scared-off regulars asks the same question.

```diff
@@ CaughtKeeps.cpp @@
+ else if (!Regular.bElsewhere && !IsServedByWhoeverIsHome(Has, static_cast<int>(Index))) // …
```

A second change, in the same pull request, was about who gets scared. Keeping the order was not enough, as the same customer could still stop texting and say goodbye while standing at the other player's door. Now anybody with an order that stays is left off the list of people to scare. An automated test arrests one player with a partner at home, then serves the customers who stayed. Nothing in the game sets the new note yet.

## The police could knock before the inspection notice went up

A warning has to come before what it warns of, but the police could knock before the inspection notice went up. It happened when the notice was tuned to come on only some mornings instead of every morning: on a morning it didn't come, a knock could, if heat was high enough for one. With heat held that high, and both the notice and the knock at one morning in two, the knock came first in about a third of runs. Now nothing overtakes a warning that is still to come. Today's numbers put the notice up the first morning it can, so nobody would have seen this yet.

*Fixed 23 December 2026.* [Pull request 229](https://github.com/SubparSalad/FeloniousActivity/pull/229), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/8b0258970be9).

**What was broken**

```diff
@@ HeatModel.cpp @@
! if (Roll(Heat, Row.ChancePerDay))
  {
      Heat.OnceFired |= Bit;
      OutLevel = Index;
      return Row.Response;
  }
  …
  const FLevelRow& Current = Data.Levels[Level];
  if (!Current.bOnlyOnce && … && Roll(Heat, Current.ChancePerDay))
```

Each morning this picks at most one thing to happen. It looks first for a once-only warning that heat has reached and that hasn't happened yet, such as the inspection notice. `Roll` is the dice, true with the chance it is given. When the notice's roll came up true, `return` ended the picking there. When it came up false, nothing stopped the code from carrying on to the current level's own answer, which can be the police knock.

**What fixed it**

```diff
@@ HeatModel.cpp @@
+ if (Row.ChancePerDay > 0.f)
+ {
+     // It didn't come this morning, and it still comes first: no later warning
+     // and no knock may overtake it. A row with no chance at all is switched
+     // off, and holds nothing up.
+     return EResponse::None;
+ }
```

These lines sit right after that roll. If the warning didn't come this morning, `return` leaves with `None`, which means a quiet morning, and the warning gets another turn tomorrow. `> 0.f` means a warning that has been switched off in the table holds nothing up. A new test plays 400 runs with the notice at one morning in two and checks that nothing gets ahead of it.

## A knock at 10 p.m. sharp could count as an evening visit

A knock at exactly 10 p.m. could count as an evening visit instead of a night visit, because the customers went before heat on the hour. The order is written down now, heat first and then the customers, and the test of the whole game plays it that way. Customers only knock from 6 to 9 p.m. today, and heat is for demo version 2, which isn't in the game yet.

*Fixed 22 December 2026.* [Pull request 162](https://github.com/SubparSalad/FeloniousActivity/pull/162), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/c4361797ed0e).

**What was broken**

```diff
@@ WholeGameTests.cpp @@
- EconomySim::AdvanceTo(Economy, Tables.Selling, Next, Events);
- CashSim::OpenToPay(JarBricks, Economy.Cash);
- HearEvents();
  if (Next == NextHour)
  {
-     RunHour();
  }
```

This comes from the test that plays every part of the game together, taking the place of the game's clock. `AdvanceTo` lets the customers act up to the time `Next`, `HearEvents` tells the other parts what happened, and `RunHour` moves heat into the new hour. Customers knock on the hour, so a knock was heard while heat's own clock was still an hour behind. Heat asks that clock whether it is night, so a knock at 10 p.m. would have counted as one at 9 and missed a night visit's extra heat.

**What fixed it**

```diff
@@ WholeGameTests.cpp @@
  if (Next == NextHour)
  {
+     Sell(Next - 1);
+     RunHour(Next);
  }
+ Sell(Next);
```

`Sell` holds the three selling lines from before. On the hour, the customers now go only up to the minute before, then heat runs its hour, and then the customers get 10:00 itself. A note in `HeatModel.h` asks for the same order in the real clock, and a new test knocks on both sides of 10 p.m. with time jumping by 1, 7, 60 and 480 minutes.

## An arrest scared off a regular who had already left you

After an arrest, a regular who had already left you for a rival crew could be scared off all over again, with a goodbye text and less trust in you, and they threw off the count of regulars you lose. Now only the people who still text you are counted. Arrests and rival crews belong to later stages, which can't be played yet.

*Fixed 22 December 2026.* [Pull request 178](https://github.com/SubparSalad/FeloniousActivity/pull/178), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/7dccc774c452).

**What was broken**

```diff
@@ CaughtKeeps.cpp @@
  if (Regular.WellDay > Today)
  {
      ++Waiting;
  }
- else
  {
      Texting.push_back(Index);
  }
```

When you're arrested, this goes through the regulars who still trust you enough to text. `Waiting` counts the ones who are away for now, scared off before or sick (`++` means add one), and `push_back` puts everybody else on the `Texting` list. The arrest then scares off part of that list, the least trusting first. `else` means "in every other case", so a regular who had gone over to a rival crew went on the list too, although they weren't texting you at all.

**What fixed it**

```diff
@@ CaughtKeeps.cpp @@
  if (Regular.WellDay > Today)
  {
      ++Waiting;
  }
+ else if (!Regular.bElsewhere) // whoever buys from a rival crew has already gone
  {
      Texting.push_back(Index);
  }
```

`bElsewhere` is true while a regular buys from somebody else, and `!` means "not". Somebody who left for a rival crew now stays off the list, so they keep their trust, send no goodbye and aren't counted. A new test hands two regulars to the crew and checks that nothing about them changes.

## Heat and the case file rolled the same dice as the selling

Selling, heat and the case file rolled the same random numbers in the same order, so their luck was linked: the third roll in one was the very same number as the third roll in the others. Heat and the case file now each have dice of their own. Neither is in the game yet, so no run changes.

*Fixed 22 December 2026.* [Pull request 78](https://github.com/SubparSalad/FeloniousActivity/pull/78), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/4970008009e2).

**What was broken**

```diff
@@ HeatModel.cpp @@
- Heat.RandomState = Seed;
```

```diff
@@ CaseModel.cpp @@
- Case.RandomState = Seed;
```

A computer doesn't roll real dice. Each part of the game keeps a number, its random state, and every roll does a sum with it that moves it on to the next one. `Seed` is the one number a new run starts from, and the selling code already started its dice there. These two lines started heat and the case file there as well, so all three got the same numbers in the same order.

**What fixed it**

```diff
@@ HeatModel.cpp @@
+ constexpr std::uint64_t HeatStream = 0xE7037ED1A0B428DBull;
  …
+ Heat.RandomState = Seed ^ HeatStream;
```

```diff
@@ CaseModel.cpp @@
+ constexpr std::uint64_t CaseStream = 0x8EBC6AF09C88C6E3ull;
  …
+ Case.RandomState = Seed ^ CaseStream;
```

`^` mixes two numbers into a third one. Heat and the case file now each mix the seed with a big fixed number of their own (`constexpr` means it never changes), so each starts somewhere else. The same seed still gives the same run. A new test checks that no two of the dice come within thousands of rolls of each other.

## Losing a place made police forget they had searched it

If you lost a place to a debt or a long sentence, police forgot they had ever searched it, and buying a place you rented took your deposit off the price, so street money could end up in a clean purchase. Now police remember the address, and the deposit comes back in cash. These places belong to stage 3 and later updates, which aren't in the game yet.

*Fixed 22 December 2026.* [Pull request 176](https://github.com/SubparSalad/FeloniousActivity/pull/176), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/c73af19c1e45).

**What was broken**

```diff
@@ PropertyModel.cpp @@
  const int Row = Place.Row;
! Place = FPlace{};
  Place.Row = Row;
  …
- if (bRenting) // the landlord takes your deposit off the price
- {
-     Out.Now = std::max<FCents>(0, Out.Now - (Had->bHoles ? 0 : Had->Deposit));
- }
```

The first lines run when a place is taken from you. `FPlace{}` is a brand-new, empty record, so every note about the place was wiped, including `Searches`, the number of searches that found a grow there, so the next one counted as the first. Moving out on your own already kept that number, but this didn't. The last block took your old deposit off the price of buying (`Out.Now` is what you pay today). That price can ask for clean money, and the deposit may have been street money.

**What fixed it**

```diff
@@ PropertyModel.cpp @@
+ const int Searches = Why == ELost::Search ? 0 : Place.Searches;
  Place = FPlace{};
  Place.Row = Row;
+ Place.Searches = Searches;
  …
+ Out.Back = bRenting && !Had->bHoles ? Had->Deposit : 0;
```

```diff
@@ PropertyMoney.cpp @@
+ TakeBack(Out.Back, EMoney::Dirty, Purse); // apart from the price, or a street deposit would come out clean
```

The count is now noted before the record is wiped and put back afterwards. `a ? b : c` means b if a is true and c if not, so when a search is what took the place, the count starts at zero as before. Buying now costs the full price, and unless the place has holes in it, the deposit comes back separately as street cash. The same change gives older saves their studio, counts a notice from the day you get home if you're let out early, and writes down that a booking has to put a notice on hold too, or it could run out in the cell.

## The arrest story had nothing to say to some players

The arrest story left some players out: somebody who never got to know their neighbor Doreen, or who waited out the week in jail, reached moments with nothing written for them, and a second arrest could replay parts of the first word for word. Those players now get scenes of their own. Arrests belong to a later version, which can't be played yet.

*Fixed 22 December 2026.* [Pull request 171](https://github.com/SubparSalad/FeloniousActivity/pull/171), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/a18bbefcc296).

**What was broken**

```diff
@@ DT_CaughtScenes.csv @@
- Doreen_Outside_01,…,Custody.Week.DoreenKnows,,…
- Doreen_NotesWarm_01,…,Custody.Week.DoreenKnows,Story.Doreen.Friendly,…
- Doreen_NotesCold_01,…,Custody.Week.DoreenKnows,Story.Doreen.Cold,…
- Home_File_01,…,Custody.Week.HomeAgain,,…
- Cell_Dawn_01,…,Custody.Scene.CellDawn,,…
```

Each row of this table is a line of the story, and the first line of a scene names the moment that starts it and then a condition. The first row quoted has no condition, so it played for everybody. The neighbor's visit after it had a version for a friend and one for when things had turned cold, and none for a neighbor you hadn't got to know. You heard somebody outside your door, and then nothing.

Coming home waited for `Custody.Week.HomeAgain`, an event set on the clock for 7 on the first morning of the week. A hearing can run later than that, and somebody waiting in jail wasn't going home that week at all. The cell breakfast had an empty condition (the two commas with nothing between them), so it played the same way at every arrest.

**What fixed it**

```diff
@@ DT_CaughtScenes.csv @@
+ Doreen_NotesNew_01,…,Custody.Week.DoreenKnows,Doreen.Stranger,…
+ Home_File_01,…,Custody.Home.Arrived,,…
+ Home_Later_01,…,Custody.Home.Later,,…
+ Cell_Dawn_01,…,Custody.Scene.CellDawn,Arrest.First,…
+ Cell_DawnAgain_01,…,Custody.Scene.CellDawn,Arrest.Again,…
```

`Doreen.Stranger` is a third condition, for when the neighbor is neither a friend nor cold. Coming home now starts when you walk in through your own door, and `Custody.Home.Later` is for somebody who had no week out. `Arrest.First` and `Arrest.Again` give the breakfast one version each. The same change gives later check-ins a scene too, and a new test takes the stranger's visit away to make sure the story checker complains.

## The arrest story told you things that had not happened

The arrest story could tell you your room had been searched after an arrest with no search, or have your neighbor act as if she had done all this before, right after doing it for the first time. Those scenes now check what really happened, and a few smaller slips are fixed with them. Arrests belong to a later version, which can't be played yet.

*Fixed 22 December 2026.* [Pull request 171](https://github.com/SubparSalad/FeloniousActivity/pull/171), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/ec43ba24ffd6).

**What was broken**

```diff
@@ DT_CaughtScenes.csv @@
- Home_Searched_01,…,Custody.Home.Arrived,Case.Has.SearchRecord,…
- Doreen_NotesAgain_01,…,Custody.Week.DoreenKnows,Arrest.Again,…
```

Each row of this table is a line of the story. On the first line of a scene, two columns say when it may play: the moment that starts it, and then a condition. `Case.Has.SearchRecord` asks whether your case file holds the record of a search. The file can still hold one from an earlier day, so a later arrest with no search could still have you describing your searched room.

`Arrest.Again` asks only whether you've been arrested before. Your neighbor's repeat visit asked nothing else. If things between the two of you had changed since last time, you got her first visit for how things are now, and then the repeat straight after it.

**What fixed it**

```diff
@@ DT_CaughtScenes.csv @@
+ Home_Searched_01,…,Custody.Home.Arrived,Arrest.Searched,…
+ Doreen_NotesAgain_01,…,Custody.Week.DoreenKnows,Doreen.NotesGiven,…
```

`Arrest.Searched` is true only if the police searched the room at this arrest. `Doreen.NotesGiven` is true only if her first visit for how things stand now already played at an earlier arrest. Each first visit plays once, so you now get one or the other. The same change lets the first check-in scene play at every arrest instead of once, stops one kind of true guess about your case being answered as a wrong one, and rewords a few lines so they fit.

## The police search left out how new the hiding place was

The police search of your room and the rule that makes a fresh hiding place easier to find were written separately. When the two pieces of work met, the search didn't pass the time along, so the code no longer built. Now a fresh hiding place is found more often by that search too. Hiding places and arrests belong to later versions, which can't be played yet.

*Fixed 22 December 2026.* [Pull request 170](https://github.com/SubparSalad/FeloniousActivity/pull/170), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/c50345de0e46).

**What was broken**

```diff
@@ CaughtKeeps.cpp @@
- FLost SearchHome(…, CaseSim::FSearch& Search, CraftSim::FRandom& Random, FHeard& OutHeard)
  …
- const StashSim::FFound Found = StashSim::Search(*Has.Stash, *Has.StashData, Random);
```

`SearchHome` is the police search of your room. It asks `StashSim::Search` whether your hiding place under the floor is found. Other work had taught `StashSim::Search` to find a fresh hiding place more easily, so it now needed to know the time, and this call didn't give it. The compiler, the program that turns the code into something the computer can run, stops at a call that doesn't match, so the code couldn't be built.

**What fixed it**

```diff
@@ CaughtKeeps.cpp @@
+ FLost SearchHome(…, CaseSim::FSearch& Search, FMinute Minute, CraftSim::FRandom& Random, FHeard& OutHeard)
  …
+ const StashSim::FFound Found = StashSim::Search(*Has.Stash, *Has.StashData, Minute, Random);
```

`Minute` is the game's time now, counted in minutes. `SearchHome` asks for it and hands it on, so the search can tell how long ago the hiding place was built. A test now runs 400 searches a week after the hiding place was built and 400 an hour after, with the same luck, and finds it noticeably more often when it is new.

---

*A script makes this page from one small file for each bug, once a week. [How to explain a fix](../how-to.md#explain-the-fix).*
