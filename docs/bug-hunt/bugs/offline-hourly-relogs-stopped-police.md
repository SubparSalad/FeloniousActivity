Hours away were rounded down every time you left, so coming back about once an hour stopped
police and your businesses from ever moving on. Now the part hours add up.

Found: 2026-12-23
Fixed: 2026-12-24
Where: game rules
Commit: 93aa05ce0911, b8c18cdaf803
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
