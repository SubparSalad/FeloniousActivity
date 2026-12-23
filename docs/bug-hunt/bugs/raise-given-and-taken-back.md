Someone who asks for a raise minds being ignored, a little more every week. Giving the raise and cutting the wage back a minute later made them glad once, cost no wages, and wiped the slate: every payday after that they asked as if for the first time, which costs nothing. Over half a year they ended up fonder of you than of a boss who had only said nothing. Now the cut that takes someone from what they're worth to under it costs two weeks of being ignored at once, so a raise given and taken back is never better than no raise at all. This is the crew of Update 2, which isn't in the game yet.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/239
Commit: f5e9ab28cf82
Title: A raise given and taken back beat giving no raise at all
Page: money

## What was broken

```diff
@@ CrewModel.cpp @@
!     if (Worker.Asking > 0)
      {
          ChangeLoyalty(Crew, Data, Worker, ELoyalty::Underpaid);
      }

  if (Found->Asking > 0 && PerShift >= Found->Asking)
  {
!     Found->Asking = 0;
      ChangeLoyalty(Crew, Data, *Found, ELoyalty::RaiseGiven);
```

`Asking` holds the raise somebody has asked for, and 0 means none. On payday, only a person who was already asking minds being underpaid, so the first ask costs nothing. Giving the raise set `Asking` back to 0, and cutting the wage right after cost only about what the raise had earned. The next payday was a first ask all over again.

## What fixed it

```diff
@@ CrewModel.cpp @@
+ else if (bCut && Found->Asking == 0 && PaidUnderWorth(Data, *Found))
+ {
+     ChangeLoyalty(Crew, Data, *Found, ELoyalty::Underpaid);
+     ChangeLoyalty(Crew, Data, *Found, ELoyalty::Underpaid);
+ }
```

`else if` means "otherwise, if", and `&&` means "and". A cut that leaves somebody who wasn't asking paid under what they're worth now costs two weeks of being ignored on the spot, one for this week and one for the free first ask to come. `PaidUnderWorth` is the payday's own test, moved into a function so both places use it. A later change in the same pull request limited this to the cut that takes them under, so a wage lowered in steps pays it once.
