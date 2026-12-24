Nobody is stopped twice within twelve hours, which is meant to keep one patrol from nagging you. It also covers a car that gives a new reason. A player who gets stopped empty on purpose (about $35 in tickets) and then drives the load was stopped in 0 of 500 nights, past 36 patrols that each saw a suspect's known car speeding with its lights off; without the first stop it was stopped in all 500 and lost everything. Which reasons should break the twelve hours is the developer's choice, so nothing was changed at the time. These are the traffic stops of the first update, which aren't in the game yet. Fixed by letting a patrol stop you again within those hours for a reason that isn't already on a ticket.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Commit: 9101bbbf8234, 9e481335c1ab
Title: One empty traffic stop made a car safe for twelve hours
Page: police

## What was broken

```diff
@@ RoadModel.cpp @@
- if (!Data.Rules.bEnabled || Traveler == nullptr || BeingStopped(*Traveler) || Road.Minute < Traveler->NoStopBefore)
```

`MeetPatrol` decides if a patrol car that sees you pulls you over. `||` means "or", and `NoStopBefore` is the minute twelve hours after your last stop. This line sent every patrol away until then, without looking at what you were doing. It was there so one broken light isn't a ticket on every corner, but it covered speeding with your lights off just as well.

## What fixed it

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
