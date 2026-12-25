<!-- Made by Tools/bugs.py from the files in docs/bug-hunt/bugs/. Don't edit this page: change a bug file instead. -->

# Heat, police and arrests

The rules for how much the police notice, and for what happens when they come. Most of this is for later versions.

[Home](../../../README.md) · [Project status](../../status.md) · [Roadmap](../../roadmap.md) · [Patch notes](../../patch-notes/README.md) · [Bug hunt](../README.md) · [How each bug was fixed](README.md) · [All docs](../../README.md)

**31 fixes, newest first.** Red lines were taken out, green lines were put in, and orange marks where the trouble was. New to reading code? [Start here](README.md#how-to-read-a-fix).

- [A long server crash could turn a waiting search into a full one](#a-long-server-crash-could-turn-a-waiting-search-into-a-full-one)
- [A piece of music, once started, played over everything](#a-piece-of-music-once-started-played-over-everything)
- [A search signed late in the police week never came](#a-search-signed-late-in-the-police-week-never-came)
- [After a power cut, the room would have stayed silent](#after-a-power-cut-the-room-would-have-stayed-silent)
- [Coming back every hour stopped police and businesses](#coming-back-every-hour-stopped-police-and-businesses)
- [Logging out restarted the police-free minutes](#logging-out-restarted-the-police-free-minutes)
- [The score faded out slowly while you had to hide](#the-score-faded-out-slowly-while-you-had-to-hide)
- [Time away used up the police-free minutes before an arrest](#time-away-used-up-the-police-free-minutes-before-an-arrest)
- [A deputy sent even those meant to stay back to the stairs](#a-deputy-sent-even-those-meant-to-stay-back-to-the-stairs)
- [A missing homecoming was taken to be the first event](#a-missing-homecoming-was-taken-to-be-the-first-event)
- [A sentence with no end could cost you your place](#a-sentence-with-no-end-could-cost-you-your-place)
- [An arrest with nothing to charge wiped your case file](#an-arrest-with-nothing-to-charge-wiped-your-case-file)
- [An inspection could be ordered with heat switched off](#an-inspection-could-be-ordered-with-heat-switched-off)
- [Changing the wake-up hour gave a save two mornings, or none](#changing-the-wake-up-hour-gave-a-save-two-mornings-or-none)
- [Heat picked up after midnight was on no day's summary](#heat-picked-up-after-midnight-was-on-no-days-summary)
- [Heat sagged after months of the same smell](#heat-sagged-after-months-of-the-same-smell)
- [Moving product during a traffic stop hid it](#moving-product-during-a-traffic-stop-hid-it)
- [One empty traffic stop made a car safe for twelve hours](#one-empty-traffic-stop-made-a-car-safe-for-twelve-hours)
- [One player's arrest sent away the other player's customer](#one-players-arrest-sent-away-the-other-players-customer)
- [Police could search an empty home before the search was due](#police-could-search-an-empty-home-before-the-search-was-due)
- [The highest heat level could be one the game never showed](#the-highest-heat-level-could-be-one-the-game-never-showed)
- [The hourly heat report missed changes of level](#the-hourly-heat-report-missed-changes-of-level)
- [The police could knock before the inspection notice went up](#the-police-could-knock-before-the-inspection-notice-went-up)
- [The police flyer came a day before the inspection notice](#the-police-flyer-came-a-day-before-the-inspection-notice)
- [A knock at 10 p.m. sharp could count as an evening visit](#a-knock-at-10-pm-sharp-could-count-as-an-evening-visit)
- [An arrest scared off a regular who had already left you](#an-arrest-scared-off-a-regular-who-had-already-left-you)
- [Heat and the case file rolled the same dice as the selling](#heat-and-the-case-file-rolled-the-same-dice-as-the-selling)
- [Losing a place made police forget they had searched it](#losing-a-place-made-police-forget-they-had-searched-it)
- [The arrest story had nothing to say to some players](#the-arrest-story-had-nothing-to-say-to-some-players)
- [The arrest story told you things that had not happened](#the-arrest-story-told-you-things-that-had-not-happened)
- [The police search left out how new the hiding place was](#the-police-search-left-out-how-new-the-hiding-place-was)

## A long server crash could turn a waiting search into a full one

If the server crashed and stayed off for more than a day, a search warrant that was waiting could be served as a full search as soon as it came back, before anyone had a chance to log in. Now the time the server was off doesn't count.

*Found 23 December 2026, fixed 24 December 2026.* every line of the change in 2 parts: [1](https://github.com/SubparSalad/FeloniousActivity/commit/93aa05ce0911), [2](https://github.com/SubparSalad/FeloniousActivity/commit/b8c18cdaf803).

**What was broken**

```diff
@@ AwayModel.cpp @@
- void AfterLoad(FAway& Away, const FRules& Rules)
- if (!Rules.bEnabled || Away.Online <= 0)
```

`AfterLoad` runs when the server has started again and read its save. It was never told what time it was, so it couldn't know how long the server had been off. And with nobody marked as on, `return` left at once. A waiting search counts real seconds from the moment it was signed, so the hours the server was dead counted too, and the wait was over before anyone could log in.

**What fixed it**

```diff
@@ AwayModel.cpp @@
+ void AfterLoad(FAway& Away, const FRules& Rules, FSec Now)
+ const FSec Down = Away.SeenAt > 0 ? Since(Away.SeenAt, Now) : 0;
  …
+ Away.LeftAt = Away.LeftAt > 0 ? Later(Away.LeftAt, Down) : 0;
+ Away.VacationFrom = Away.VacationFrom > 0 ? Later(Away.VacationFrom, Down) : 0;
+ Away.VacationAgainAt = … Later(Away.VacationAgainAt, Down) : 0;
  …
+ Held.SignedAt = Later(Held.SignedAt, Down);
+ Held.GoneAt = Held.GoneAt > 0 ? Later(Held.GoneAt, Down) : 0;
```

Now it is given the server's clock. `Down` is how long ago the server was last up. Every saved moment is moved later by that much: when you left, your vacation, when each warrant was signed and, for an arrest, when its suspect was first seen gone. It is as if the clock had stopped with the server. The short form `a > 0 ? b : 0` means "if there is a time here, use b, otherwise keep nothing".

For this to work the server now notes the time on every tick, even with nobody on:

```diff
@@ AwayModel.cpp @@
+ Now = Clock(Now);
+ Away.SeenAt = Now;
```

A later review also changed what happens to anybody who was on when the server crashed:

```diff
@@ AwayModel.cpp @@
+ const bool bCutOff = Away.Online > 0;
  …
+ Away.VacationFrom = 0;
  …
+ Away.LeftAt = std::max<FSec>(Now - Seconds(Rules.OfflineAfterMinutes, 60), 1);
```

`bCutOff` is a yes-or-no value (a `bool`): was anybody on when the server stopped? If so, they count as away as soon as it is back. Somebody who logs out is treated as still there for 15 minutes, and can be raided live or robbed in that time. That isn't fair to somebody the server threw off. A vacation they had declared doesn't start either, because they didn't leave. It stays declared for when they do.

## A piece of music, once started, played over everything

In the PC game's sound rules, a daytime piece of music that had started could not be stopped: turning the radio on a few seconds later would have played both at once, and a card or the police knock would not have stopped it either. The rules now say when to stop it. Nobody heard this: the Unreal player isn't built.

*Fixed 24 December 2026.* [Pull request 459](https://github.com/SubparSalad/FeloniousActivity/pull/459), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/680be7186a25).

**What was broken**

```diff
@@ SoundscapeModel.cpp @@
  if (Sound.Kind == EKind::Loop)
  {
!     OutLoops.push_back({ Index, bHeard ? Level(Index, Moment) : 0.f, Fade });
      continue;
  }
```

`OutLoops` is the list of how loud each running sound should be. Only loops were on it. The daytime piece is started once, like a creak, so after it began the rules never mentioned it again.

**What fixed it**

```diff
@@ SoundscapeModel.cpp @@
+ const bool bMusicSpot = Sound.Kind == EKind::Spot && IsMusicThatRuns(Sound);
+ if (Sound.Kind == EKind::Loop || bMusicSpot)
```

A piece of music that is started once is now on the list too. A volume of 0 there tells the game to stop it.

## A search signed late in the police week never came

A search signed late in the police week could be forgotten, because the server stopped asking what police should do about it. Now the server asks on every tick, so it isn't missed.

*Found 23 December 2026, fixed 24 December 2026.* every line of the change in 2 parts: [1](https://github.com/SubparSalad/FeloniousActivity/commit/93aa05ce0911), [2](https://github.com/SubparSalad/FeloniousActivity/commit/b8c18cdaf803).

**What was broken**

```diff
@@ AwayModel.h @@
- //   3. After every hour of a case file, … it calls Step for that
```

This comment is the header's set of instructions for the server: when to call which function. `Step` is the one that says whether police come now. The server was told to ask only after an hour of police work. Police stop working after a week away, and a search waits a day after it is signed. One signed near the end of the week was still waiting when the asking stopped, and nobody asked again.

A later review found another way to put a search off for good:

```diff
@@ AwayModel.cpp @@
- && !CountsOnline(Away, Rules, Now) && Away.Online == 0 && …
```

A crew still counts as on for 15 minutes after the last one leaves, and a search of an empty home waited for that to end. Stepping in for a second every quarter of an hour started those 15 minutes again, every time.

**What fixed it**

```diff
@@ AwayModel.h @@
+ //   3. On every tick, … and after every case hour it runs, it
+ //      calls Step, which says when police come: … Every tick, not
+ //      only after a case hour: police stop working after the window, …
+ //      late in it is still served.
```

The code inside `Step` was right. The mistake was the assumption that nothing about a case can change once police stop working. The instruction now says to call it on every tick, which is each small step of the server's clock. A test signs a search late in the week and asks the same way:

```diff
@@ AwayExploitTests.cpp @@
+ bCame = Step(…) != EServe::Wait || bCame; // every tick, …
```

`!=` means "is not". `bCame` turns true once police have come, and the test fails if it never does.

The line that put searches off for the first 15 minutes changed too:

```diff
@@ AwayModel.cpp @@
+ && Away.Online == 0 && Away.LeftAt > 0 && Since(Held.SignedAt, Now) >= …
```

A waiting search no longer asks whether the crew still counts as on. It asks that nobody is on and that its day is up. `&&` means "and". Stepping in for a moment no longer starts another 15 minutes of safety. A later change (commit 8faf36b54ed1) put one case back: if somebody was home since the warrant began waiting, and their ten minutes weren't up, police wait until the crew counts as away, so a dropped connection isn't treated as an empty home.

## After a power cut, the room would have stayed silent

In the PC game's sound rules, the game's own event for the power coming back did nothing, so the room would have stayed silent after an outage. Both power events are now understood. Nobody heard this: the Unreal player isn't built.

*Fixed 24 December 2026.* [Pull request 459](https://github.com/SubparSalad/FeloniousActivity/pull/459), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/680be7186a25).

**What was broken**

```diff
@@ SoundscapeModel.h @@
! inline constexpr const char* PowerOutageEvent = "Power.Outage";
```

The rules knew the name of the power cut, but not `Power.Restored`, the name the game uses when the power returns.

**What fixed it**

```diff
@@ SoundscapeModel.cpp @@
+ if (Event == PowerRestoredEvent)
+ {
+     Ended(PowerOutageEvent);
+ }
```

When the game says the power is back, the outage is now taken off the list of things going on.

## Coming back every hour stopped police and businesses

Hours away were rounded down every time you left, so coming back about once an hour stopped police and your businesses from ever moving on. Now the part hours add up.

*Found 23 December 2026, fixed 24 December 2026.* every line of the change in 2 parts: [1](https://github.com/SubparSalad/FeloniousActivity/commit/93aa05ce0911), [2](https://github.com/SubparSalad/FeloniousActivity/commit/b8c18cdaf803).

**What was broken**

```diff
@@ AwayModel.cpp @@
- int Take(FSec Ran, int& Done)
- const int Hours = static_cast<int>(Ran / SecondsPerHour);
```

`Take` turns the seconds you've been gone into whole game hours to run. Dividing whole numbers throws away the remainder, so 59 minutes is 0 hours. The next time you left, the count began again from nothing. Coming back every 59 minutes meant not one hour ever ran.

**What fixed it**

```diff
@@ AwayModel.cpp @@
+ int Take(FSec Ran, FSec Carry, int& Done)
+ const int Hours = … Carry, 0, MaxDays * SecondsPerDay) + Ran) / SecondsPerHour);
```

`Carry` is time left over from earlier absences, and it is added before dividing. `std::clamp` keeps it between nothing and ten years, so a damaged number can't break the sum.

```diff
@@ AwayModel.cpp @@
+ FSec Unrun(FSec Carry, FSec Ran, int Done, FSec Window)
  …
+ … + Ran - static_cast<FSec>(std::max(Done, 0)) * SecondsPerHour, 0,
+ std::max<FSec>(Window, 0));
  …
+ Away.BusinessCarry = Unrun(Away.BusinessCarry, Absence.Business, …
+ Away.PoliceCarry = Unrun(Away.PoliceCarry, Absence.Police, …
```

`Unrun` works out what to keep when you come back: the old leftover plus this absence, less the hours the server did run (`Done`). What remains is the part hour, and any whole hours the server hadn't got round to. It never keeps more than `Window`, the 7 days your crew's world can run without you. So two half hours now make one hour.

## Logging out restarted the police-free minutes

Logging out and back in started the ten police-free minutes over, for an arrest or a search, so you could keep putting police off. Now logging out doesn't start them again.

*Found 23 December 2026, fixed 24 December 2026.* every line of the change in 2 parts: [1](https://github.com/SubparSalad/FeloniousActivity/commit/93aa05ce0911), [2](https://github.com/SubparSalad/FeloniousActivity/commit/b8c18cdaf803).

**What was broken**

```diff
@@ AwayModel.cpp @@
- Away.BackAt = Now;
  …
- const FSec Here = bArrest ? … : Since(Away.BackAt, Now);
- return Here >= Seconds(Rules.LoginGraceMinutes, 60) ? …
```

After you log in, police wait a few minutes before they come. For a search, those minutes were measured from `BackAt`, the last time the crew came back from being away. Every new return wrote a new `BackAt`, so the wait began again. Arrests had already been given their own running total in an earlier fix, kept in a separate set of notes.

**What fixed it**

```diff
@@ AwayModel.h @@
+ FSec SeenAt = 0; …
+ FSec TimeOn = 0; …
@@ AwayModel.cpp @@
+ void BeginWaiting(FHeld& Held)
+ if (!Held.bWaiting)
  …
+ Held.TimeOn = 0;
```

Each waiting warrant now keeps its own total, `TimeOn`: how long its target has been on since police began waiting. The target is the suspect for an arrest, and anybody in the crew for a search. `BeginWaiting` sets the total to 0 only once. The `!` means "not", so a warrant that is already waiting is left alone.

```diff
@@ AwayModel.cpp @@
+ Held.TimeOn = … + Since(Held.SeenAt, Now), MaxDays * SecondsPerDay);
  …
+ return Held.TimeOn >= Seconds(Rules.LoginGraceMinutes, 60) ? …
```

`Step` adds the time since it last saw the target, visit after visit. Police come when the total reaches the grace. Logging out keeps what you already used up.

A later review changed when an arrest starts waiting, which is when its total starts:

```diff
@@ AwayModel.h @@
+ FSec GoneAt = 0; …
@@ AwayModel.cpp @@
+ if (bArrest ? !bSuspectOnline && Since(Held.GoneAt, Now) >= … : !bCounted)
  …
  BeginWaiting(Held);
```

`a ? b : c` means "if a, ask b, otherwise ask c". A search still starts waiting once the crew counts as away. An arrest now waits to see that its suspect has been gone 15 minutes, counted from `GoneAt`. So a dropped connection doesn't win you ten police-free minutes, or bring police sooner. Nobody is arrested while they're gone, however briefly.

## The score faded out slowly while you had to hide

In the PC game's sound rules, the night score kept playing for up to twelve seconds after the police knocked, when you have thirty to hide and need to hear the hallway. It also lingered under the radio. It now stops at once. Nobody heard this: the Unreal player isn't built.

*Fixed 24 December 2026.* [Pull request 459](https://github.com/SubparSalad/FeloniousActivity/pull/459), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/680be7186a25).

**What was broken**

```diff
@@ SoundscapeModel.cpp @@
! else if (!bHeard && (Moment.bQuiet || Now < Row.HushedUntil))
  {
      Fade = std::min(Fade, Data.Rules.HushFadeSeconds);
  }
```

A sound that must stop gets a fade time. This line picked the short one for a card on screen and for a hushed sound, but forgot the police knock and the radio. Those faded as slowly as the table says for an ordinary change, which is twelve seconds for the score.

**What fixed it**

```diff
@@ SoundscapeModel.cpp @@
+ else if (!bHeard && (Moment.bQuiet || bGivesWay || Now < Row.HushedUntil || (IsMusicThatRuns(Sound) && Now < MusicQuietUntil)))
```

`||` means "or". The short fade is now used for any of the four reasons. `std::min` takes the smaller of two numbers, so a sound that was already quicker stays quicker.

## Time away used up the police-free minutes before an arrest

Time you spent away counted toward the ten police-free minutes before an arrest, so police could come sooner than they should after you got back. Now only your time on counts.

*Found 23 December 2026, fixed 24 December 2026.* [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/93aa05ce0911).

**What was broken**

```diff
@@ AwayModel.cpp @@
- if (Held.SuspectBackAt > 0)
- Held.SuspectSpent += Since(Held.SuspectBackAt, Now);
```

`SuspectSpent` was how much of the police-free time the suspect had used. When the server noticed they were gone, it added everything from the start of their visit up to `Now`, the moment it noticed. `+=` means "add to what is there". If it noticed late, the time they had already been away was added too.

**What fixed it**

```diff
@@ AwayModel.cpp @@
+ for (FHeld& Held : Away.Held)
+ TargetGone(Held, Now);
  …
+ Held.SeenAt = 0; // they left since the last tick: …
```

The first two lines run at the moment the last member leaves. `for` goes through every warrant the server is holding, and `TargetGone` adds the time on up to that moment and no further. The last line is for a suspect who leaves while others stay on. `SeenAt = 0` means "not here", and nothing is added for the part nobody saw. The most this can lose is one tick, one small step of the server's clock.

A later review changed when an arrest starts waiting: its suspect now has to be gone 15 minutes first. The count begins at nothing then, and still only time on is added.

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

## A missing homecoming was taken to be the first event

If the `HomeAgain` row was missing from `Data/Custody/DT_CustodyEvents.csv`, the game didn't notice. It took the first event in the table to be the day you come home. It now refuses the table and says which row it needs. Not tried in Unreal.

*Fixed 23 December 2026.* [Pull request 279](https://github.com/SubparSalad/FeloniousActivity/pull/279), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/a048f8d54513).

**What was broken**

```diff
@@ Custody/CustodyModel.h @@
- int Calendar[CalendarCount] = { -1, -1, -1 }; // index into Events
```

This is a row of four numbered places, one for each day the game acts on by itself. Each holds which event it is, and
-1 means none. Only three values were written for four places, and C++ fills the rest with 0. 0 isn't "none": it is
the first event, so the check for a missing row found one.

**What fixed it**

```diff
@@ Custody/CustodyModel.h @@
+ int Calendar[CalendarCount] = { -1, -1, -1, -1 }; // index into Events, -1 for a row that is missing
```

All four places now start at -1. The check that was already there sees the empty one and refuses the table.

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

## An arrest with nothing to charge wiped your case file

When the police had enough to hold you but nothing they could charge you with, the arrest still sent your case file to court, and you walked home with an empty one. Getting arrested with nothing on you was a free way to start over. Now nobody is arrested without something to charge them with, and the file stays. Arrests belong to a later stage, which can't be played yet.

*Fixed 23 December 2026.* [Pull request 330](https://github.com/SubparSalad/FeloniousActivity/pull/330), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/1cfc287d615b).

**What was broken**

```diff
@@ CaseModel.cpp @@
  FArrestReport Report = BuildReport(Case, Data, LiveView(Case), Data.Rules.ProbableCauseAt);
  if (Enabled(Data))
  {
      Report.Caught = Report.bHeld ? ECaught::Bail : ECaught::Warning;
```

`Arrest` asks `BuildReport` what the police can do with your file. `bHeld` says whether they hold you, and it only asked whether the file was strong enough (probable cause), not whether anything in it was a crime. When it was true, the code below moved everything in the file to court and started a new, empty one, even with no charges at all.

**What fixed it**

```diff
@@ CaseModel.cpp @@
  FArrestReport Report = BuildReport(Case, Data, LiveView(Case), Data.Rules.ProbableCauseAt);
+ Report.bHeld = Report.bHeld && Report.ChargeCount > 0;
  if (Enabled(Data))
```

`&&` means "and": police now hold you only if the file is strong enough and there's at least one charge. If not, `Arrest` stops early, nothing goes to court and the file stays as it was. The detective also waits for a charge before asking a judge for an arrest warrant. A new test tries an arrest, a warrant and a search with plenty of witnesses and no crime.

The first version of this fix had two holes, found in review before it was merged. After a search that turned up nothing to charge, police never acted again: they searched a case only once, and now could not arrest either. And an arrest warrant was still served if the charge had gone by the morning. Now they can ask for another search after such a raid, but only after a few days and only on what has turned up since, so old sightings are never used twice. A warrant with nothing left to charge is dropped.

## An inspection could be ordered with heat switched off

With heat switched off, as in version one, an inspection can still be ordered and its day comes, and a power bill over the limit says it added heat when it added none. Nothing in version one asks for either, so nobody would see it today. Fixed by asking first if anybody could notice anything.

*Fixed 23 December 2026.* [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/57995cb659cb).

**What was broken**

```diff
@@ HeatModel.cpp @@
- if (!(Data.Responses.InspectionOdorLimit > 0.f) || Heat.InspectionAtMinute != 0)

- AddMark(Heat, Data, EHeatEvent::PowerBillSpike, EventRowOf(Data, EHeatEvent::PowerBillSpike).HeatAdded);
- return true;
```

The first line decides if an inspection has to be refused. `||` means "or", and `!` means "not". It refused when there were no rules for inspections, or when one was already announced. Version one has the rules in its tables, but heat itself is switched off, and that was never asked.

The other two lines are for a power bill far over the normal amount. They added heat and then answered "yes, it added heat". With heat switched off, `AddMark` adds nothing, but the answer was still yes.

**What fixed it**

```diff
@@ HeatModel.cpp @@
+ if (!(Data.Responses.InspectionOdorLimit > 0.f) || !EventRowOf(Data, EHeatEvent::LandlordSmellsGrow).bActive || Heat.InspectionAtMinute != 0)

+ return RecordMark(Heat, Data, EHeatEvent::PowerBillSpike, EventRowOf(Data, EHeatEvent::PowerBillSpike).HeatAdded) > 0.f;
```

An inspector comes to notice something, so the first line now also asks if that is switched on (`bActive`). And the bill no longer assumes its answer: `RecordMark` says how much heat it really added, and only more than nothing (`> 0.f`) is a yes.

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

## Heat sagged after months of the same smell

Heat can sag by up to two fifths and climb back with nothing changed in the room. It happens when a cause of heat is set to linger for weeks: the list of marks fills, the oldest are merged into one, and that one runs out all at once. Today's numbers never fill the list (smell lasts five days), so it only shows if a cause is tuned to last much longer. Heat arrives with demo version 2 and isn't in the game yet. Fixed by merging the two marks closest in time.

*Fixed 23 December 2026.* [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/57995cb659cb).

**What was broken**

```diff
@@ HeatModel.cpp @@
- for (int Older = 0; Older < Heat.MarkCount; ++Older)

- for (int Newer = Older + 1; Newer < Heat.MarkCount; ++Newer)

- if (Into.Event != From.Event)
```

Heat is a list of marks. Each mark says what somebody noticed and when, and gets weaker every day until it's gone. The list holds 512 of them. When it's full, two marks of the same kind are added together to make room for a new one.

These lines look for the two to add together. `for` repeats what's below it, counting up from the start of the list, where the oldest marks are. So it always found the very oldest mark and added it to the next one. The next time, that swollen mark was the oldest again. After a few weeks one mark held a large part of all the heat, and on the day it ran out, all of that went at once.

**What fixed it**

```diff
@@ HeatModel.cpp @@
+ const std::int64_t Apart = std::abs(Heat.Marks[Index].AddedAtMinute - Heat.Marks[LastOf[Event]].AddedAtMinute);
+ if (Older < 0 || Apart < Closest)
+ {
+   Older = LastOf[Event];
+   Newer = Index;
+   Closest = Apart;
+ }
```

`Apart` is how many minutes lie between a mark and the one of its kind before it. The code now goes through the whole list once and remembers the pair with the least time between them. Two marks made an hour apart fade almost together, so one mark can stand in for both and nobody can tell. The adding up is spread over the list, and no single mark grows out of proportion. In a test of 200 days with the same smell, heat was up to 42% too low before and less than 1% off now.

## Moving product during a traffic stop hid it

During a traffic stop the rules look again at what you carry with every answer you give, instead of going by what was there when the lights came on. Twenty grams in a jacket were found in 500 of 500 stops; moved to the trunk after the first answer, in 140 of 500. Whether a player can reach the trunk during a stop is up to the room side, so this is written down for when it is built: either the stop remembers the load it began with, or moving things during a stop is itself seen. These are the traffic stops of the first update, which aren't in the game yet. Fixed by the stop remembering what you had when the officer arrived and going by that to its end.

*Fixed 23 December 2026.* [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/9101bbbf8234).

**What was broken**

```diff
@@ RoadModel.cpp @@
- EResult Answer(FRoad& Road, const FData& Data, int Player, int Row, EReason Named, int Level, const FLoad& Load, FStopEnd& OutEnd)
```

`Answer` runs each time you reply to the officer. `Load` is the list of what you have with you and where it is, and the game had to hand over a fresh list with every reply. So the officer always went by where things were *now*. Move the bag from your jacket to the trunk between two questions, and the next list said the jacket was empty.

**What fixed it**

```diff
@@ RoadModel.cpp @@
+ Stop.Load.At[Place] = { Clamp(Held.Grams, 0.f, MaxGrams), Clamp(Held.ProofGrams, 0.f, MaxGrams),

+ EResult Answer(FRoad& Road, const FData& Data, int Player, int Row, EReason Named, int Level, FStopEnd& OutEnd)

+ const FLoad Load = Stop.Load; // a copy: ending the stop clears it
```

The list is now written down once, in the stop itself, when the officer reaches your window. `Clamp` keeps a number between a lowest and a highest value, so a broken one can't get in. `Answer` no longer takes a list at all: it reads the one in the stop. Nothing you move afterwards can change it, because nobody asks again.

## One empty traffic stop made a car safe for twelve hours

Nobody is stopped twice within twelve hours, which is meant to keep one patrol from nagging you. It also covers a car that gives a new reason. A player who gets stopped empty on purpose (about $35 in tickets) and then drives the load was stopped in 0 of 500 nights, past 36 patrols that each saw a suspect's known car speeding with its lights off; without the first stop it was stopped in all 500 and lost everything. Which reasons should break the twelve hours is the developer's choice, so nothing was changed at the time. These are the traffic stops of the first update, which aren't in the game yet. Fixed by letting a patrol stop you again within those hours for a reason that isn't already on a ticket.

*Fixed 23 December 2026.* every line of the change in 2 parts: [1](https://github.com/SubparSalad/FeloniousActivity/commit/9101bbbf8234), [2](https://github.com/SubparSalad/FeloniousActivity/commit/9e481335c1ab).

**What was broken**

```diff
@@ RoadModel.cpp @@
- if (!Data.Rules.bEnabled || Traveler == nullptr || BeingStopped(*Traveler) || Road.Minute < Traveler->NoStopBefore)
```

`MeetPatrol` decides if a patrol car that sees you pulls you over. `||` means "or", and `NoStopBefore` is the minute twelve hours after your last stop. This line sent every patrol away until then, without looking at what you were doing. It was there so one broken light isn't a ticket on every corner, but it covered speeding with your lights off just as well.

**What fixed it**

```diff
@@ RoadModel.cpp @@
+ const std::uint32_t Covered = Road.Minute < Traveler->NoStopBefore ? Traveler->Ticketed : 0u;

+ if ((Reasons & ~Covered & Bit(Reason)) == 0 || !Roll(Road, bNight ? Row.ChanceNight : Row.ChanceDay))
```

The game now remembers *which* reasons you were stopped for, in `Ticketed`. Each reason is one switch in a row of on and off switches. `~` flips a row and `&` keeps only the switches that are on in both, so `Reasons & ~Covered` is "everything the officer can see, except what you already have a ticket for". Anything left can stop you again.

One gap was still open. The officer asks if you know why you were stopped, and any true reason you owned up to went on the list too:

```diff
@@ RoadModel.cpp @@
+ const std::uint32_t Owned = Stop.Reasons & Bit(Named) & ~Traveler->Ticketed;
+ Stop.OnTicket |= Owned;
+ Traveler->Ticketed |= Data.Reasons[static_cast<int>(Named)].Ticket > 0 ? Owned : 0u;
```

Some reasons, such as driving late at night, cost nothing. Naming one bought twelve quiet hours for free. Now only a reason with a ticket goes on the list. And something you already have a ticket for isn't written down a second time.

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

## Police could search an empty home before the search was due

In the rules for while you're away, police could search an empty home on paper before that search was due. Now it only happens once the wait is over.

*Fixed 23 December 2026.* every line of the change in 2 parts: [1](https://github.com/SubparSalad/FeloniousActivity/commit/93aa05ce0911), [2](https://github.com/SubparSalad/FeloniousActivity/commit/b8c18cdaf803).

**What was broken**

```diff
@@ AwayModel.cpp @@
- || … || Away.bRaidedThisAbsence || Away.Online > 0 || …
- || !Found->bWaiting || … || How != OnEmptyHome(Rules, *Found))
```

`ServeWhileAway` carries out the search of an empty home. Before doing it, this long `if` lists the reasons to stop. `||` means "or", so any one of them is enough. It checked many things but never the time, so it went ahead even when the wait wasn't over.

**What fixed it**

```diff
@@ AwayModel.cpp @@
+ || !SearchWaits(Rules, Away, *Found, Now) || How != OnEmptyHome(…
```

`SearchWaits` is the same question `Step` asks before it says a search is due, and it includes "has it waited long enough". The `!` means "not": if the search isn't ready, stop. Asking one function in both places means the two can't disagree. `ServeWhileAway` is now also given `Now`, the server's clock, so it can ask.

This is what the question asks now:

```diff
@@ AwayModel.cpp @@
+ bool SearchWaits(const FRules& Rules, const FAway& Away, …
  …
+ && Away.Online == 0 && Away.LeftAt > 0 && Since(Held.SignedAt, Now) >= …
```

`&&` means "and", so every part has to be true. Two of them: nobody is on, and a day has passed since the warrant was signed. A later review took out one more condition, that the crew no longer counted as on, because popping in every quarter of an hour could hold a search off for good. The change after that (commit 8faf36b54ed1) asks it again in one case only: somebody was home since the warrant began waiting and their ten minutes weren't up, so a dropped connection isn't treated as an empty home.

## The highest heat level could be one the game never showed

The run's record of the highest heat level can sit one level above anything the game ever showed. The hour's smell and light leaks are counted at full strength, before the hour's fading. Only the save reads the record so far. Heat arrives with demo version 2 and isn't in the game yet. Fixed by leaving the hour's leaks out until its report.

*Fixed 23 December 2026.* [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/57995cb659cb).

**What was broken**

```diff
@@ HeatModel.cpp @@
  Mark.AddedAtMinute = Heat.Minute;
- UpdateHighestLevel(Heat, Data);
  return Amount;
```

`UpdateHighestLevel` looks at the heat right now and writes its level down if it's the highest so far. It ran every time a mark was added. That's right for a sale, because the game shows the new heat at once. But the smell that leaks during an hour is added first, then the whole hour of fading is taken off, and only then does the hour's report show the heat. In between it could go over a line that nobody ever saw it cross.

**What fixed it**

```diff
@@ HeatModel.cpp @@
+ float RecordMark(FHeat& Heat, const FData& Data, EHeatEvent Event, float Amount)
+ {
+   const float Added = AddMark(Heat, Data, Event, Amount);
+   if (Added > 0.f)
+   {
+     UpdateHighestLevel(Heat, Data);
+   }
+   return Added;
+ }
```

There are now two ways to add a mark. `AddMark` only adds it, and the hour's smell, light and noise use that: the end of the hour looks at the level, after the fading. `RecordMark` adds it and looks at once, for what happens at one moment, such as a sale or a visitor.

## The hourly heat report missed changes of level

Heat's report for an hour says the level an hour ago, but reads it after that hour's sales and visitors were counted. So when a sale at the door raises the level, the report shows no change to react to. Nothing reads it yet. Heat arrives with demo version 2 and isn't in the game yet. Fixed by remembering the level each report gave, also in the save.

*Fixed 23 December 2026.* [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/57995cb659cb).

**What was broken**

```diff
@@ HeatModel.cpp @@
- Report.PreviousLevel = LevelFor(HeatNow(Heat, Data), Data);
```

Every in-game hour the heat rules hand the game a report with two levels in it, the one before and the one now. If they differ, the game can react. `LevelFor(HeatNow(…))` works out the level for the heat there is at this moment, at the start of the hour's sum. But a sale five minutes ago had already raised that heat. So "before" was already the new level, "now" was the same one, and the report said nothing had changed. In random play about two in five changes were lost this way.

**What fixed it**

```diff
@@ HeatModel.cpp @@
+ Report.PreviousLevel = Heat.LastLevel >= 0 && Heat.LastLevel < LevelCountOf(Data) ? Heat.LastLevel : LevelFor(HeatNow(Heat, Data), Data);

+ Heat.LastLevel = Report.Level;
```

The second line writes down the level each report gives, in `LastLevel`. The next report uses that note as "before", so whatever happened in between shows as a change, and shows once. `a ? b : c` means "if a, then b, otherwise c": without a usable note, as in an older save, it still works the level out as it used to.

```diff
@@ HeatSaveSections.cpp @@
+ Out.WriteString(LastLevel, LevelNames[static_cast<std::size_t>(Heat.LastLevel)]);
```

The note goes in the save too. Otherwise closing the game right after a sale would lose the change again.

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

## The police flyer came a day before the inspection notice

When an inspection was ordered late in the morning, as the rival crew's is at 10, the police flyer came under the door a day before the inspection notice, and the notice left one day to get ready instead of two. Now the notice comes the day the inspection is ordered, whatever the hour from 7 in the morning to 11 at night, with the flyer after it. The inspection that heat sets off by itself, at 7, plays as before. Full game only.

*Fixed 23 December 2026.* [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/a292514f526c).

**What was broken**

```diff
@@ HallwayModel.cpp @@
! while (Soonest > StartOfDay(Day) + Row.ToMinute)
! {
!   if (Row.bTodayOnly)
  …
!   ++Day;
! }
```

This picks the day a visit happens. `Soonest` is the earliest minute it could, and `Row.ToMinute` is when its hours end: 8:30 for the landlord's notice, 10:00 for the flyer. `++Day` adds one to the day, and `while` repeats that until the hours are still ahead. At 10 o'clock the notice's hours were over, so it moved to tomorrow, while the flyer's weren't, so it came today. The heat rules had already set the inspection for two days after today, so tomorrow's notice left only one.

**What fixed it**

```diff
@@ HallwayModel.cpp @@
+ if (Row.Cause == ECause::InspectionNotice && Soonest > StartOfDay(Day) + Row.ToMinute)
+ {
+   return Soonest;
+ }
```

`Cause` says what set the visit off, and `&&` means "and". So: if these are papers about an inspection and today's hours have gone, `return` hands back `Soonest` right away and nothing below runs. Every other visit still waits for tomorrow.

The flyer's row in `DT_HallVisits.csv` also got 5 in `AfterMinutes`, so that when both papers are late it slides under the door 5 minutes after the notice, not in the same minute. The mistake was an assumption: that an inspection is only ever ordered early in the morning.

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
