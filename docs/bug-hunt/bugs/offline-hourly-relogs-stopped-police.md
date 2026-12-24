Hours away were rounded down every time you left, so coming back about once an hour stopped
police and your businesses from ever moving on. Now the part hours add up.

Found: 2026-12-23
Fixed: 2026-12-24
Where: game rules
Commit: 93aa05ce0911
Title: Coming back every hour stopped police and businesses
Page: police

## What was broken

```diff
@@ AwayModel.cpp @@
- int Take(FSec Ran, int& Done)
- const int Hours = static_cast<int>(Ran / SecondsPerHour);
```

`Take` turns the seconds you've been gone into whole game hours to run. Dividing whole numbers throws away the remainder, so 59 minutes is 0 hours. The next time you left, the count began again from nothing. Coming back every 59 minutes meant not one hour ever ran.

## What fixed it

```diff
@@ AwayModel.cpp @@
+ int Take(FSec Ran, FSec Carry, int& Done)
+ const int Hours = … Carry, 0, SecondsPerHour - 1) + Ran) / SecondsPerHour);
  …
+ Away.BusinessCarry = (… + Absence.Business) % SecondsPerHour;
+ Away.PoliceCarry = (… + Absence.Police) % SecondsPerHour;
```

`Carry` is the part of an hour left over from earlier absences, and it is added before dividing. The last two lines run when you come back. `%` gives the remainder of a division, which is exactly the part that didn't fill an hour. It is saved for next time, so two half hours now make one hour.
