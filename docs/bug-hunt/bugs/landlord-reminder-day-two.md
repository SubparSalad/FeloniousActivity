If the first rent had been due on day 2 instead of day 7, the landlord's reminder would never have come. It is sent at wake-up the day before, and a new game starts at that very minute, so it would have been skipped. Now it arrives as the game starts.

Found: 2026-12-22
Fixed: 2026-12-22
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/94
Commit: 54178c55deb3
Title: The rent reminder was skipped when rent was due on day 2
Page: people-and-words

## What was broken

```diff
@@ EconomyModel.cpp @@
  const FMinute Previous = Economy.Minute;

! if (Reminder > Previous && Reminder <= Economy.Minute && …)
```

This runs each time the game's clock moves on. `Previous` is where the clock was and `Economy.Minute` is where it is now, and the reminder goes out when its minute falls between them. `&&` means "and". Because `>` means "later than", the minute the clock starts on never counts. A new game starts at wake-up, the very minute of a day 2 reminder, so that one would have been lost.

## What fixed it

```diff
@@ EconomyModel.cpp @@
+ if (…NextDueDay == DayOf(Economy.Minute) + 1 && ReminderMinute(…) <= Economy.Minute)
+ {
+     OutEvents.push_back(ReminderFor(Economy, Setup, static_cast<int>(Index)));
+ }
```

Making a new game now asks its own question: is a bill due tomorrow, and has its reminder time already come? If so, the reminder is sent straight away. `==` means "is the same as", and `<=` means "at or before", so a game that starts on the reminder's own minute or later gets it. An automated test starts a game before, at and after that minute, and expects one reminder each time.
